//! Daily usage history for the device's usage grid (wide panels: the
//! firmware's `heatmap.h`).
//!
//! The usage endpoint has no history, only the weekly window's percent so
//! far. Every reading of it is compared with the one before: the rise is that
//! much of the weekly limit used, booked to the computer's local day of the
//! reading. A new window (its reset moved on) books what it shows, since it
//! started at 0. The weekly limit counts every surface (Claude Code local
//! and cloud, the desktop and mobile apps, claude.ai), so the grid does too,
//! with whole-percent resolution. Each day's shade is its share of the
//! busiest day in the grid.
//!
//! The first reading only sets the mark: what was used before it can't be
//! placed on a day. A reading after a gap books its rise to its own day.

use chrono::{DateTime, Datelike, NaiveDate, Utc};
use serde::{Deserialize, Serialize};
use std::collections::BTreeMap;
use std::path::{Path, PathBuf};

/// Weeks the device shows (`HEAT_WEEKS` in `firmware/src/heatmap.h`).
pub const GRID_WEEKS: i64 = 26;
/// Days sent: every day the device's grid can hold.
pub const GRID_DAYS: i64 = GRID_WEEKS * 7;
/// Days kept on disk: the grid's, and some to spare.
const KEEP_DAYS: i64 = 400;
/// Two resets this close are the same window (the endpoint's reset time
/// can move by seconds between answers).
const SAME_WINDOW_SECS: i64 = 3600;

/// A drop this large with no reset time to go by is a new window.
const RESET_DROP: u32 = 5;

/// The keys of the grid write, which the firmware reads in `heatmap.cpp`.
pub const GRID_KEYS: &[&str] = &["hm", "hd", "ha", "hs", "hb", "hl"];

/// The last weekly reading, the mark the next one is compared with.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize)]
struct Mark {
    pct: u32,
    /// The window's reset, unix seconds; `None` when the reading had none.
    resets_at: Option<i64>,
}

/// One account's history.
#[derive(Debug, Clone, Default, PartialEq, Serialize, Deserialize)]
pub struct History {
    /// Percent of the weekly limit used, per local day (days since
    /// 1970-01-01: chrono here has no serde).
    days: BTreeMap<i64, u32>,
    mark: Option<Mark>,
}

impl History {
    /// Book a weekly reading taken on local day `day`. True when a day's
    /// total changed.
    pub fn record(&mut self, pct: u32, resets_at: Option<DateTime<Utc>>, day: NaiveDate) -> bool {
        let now = Mark { pct, resets_at: resets_at.map(|t| t.timestamp()) };
        let used = match self.mark {
            None => 0,
            Some(m) => {
                let new_window = match (m.resets_at, now.resets_at) {
                    (Some(a), Some(b)) => b - a > SAME_WINDOW_SECS,
                    // No reset times to go by: a drop of more than rounding
                    // is a reset.
                    _ => pct + RESET_DROP <= m.pct,
                };
                if new_window {
                    pct
                } else {
                    // Measured from the window's highest reading, so a drop
                    // (sources rounding apart, or a reset whose time we
                    // didn't see) and the rise back book nothing.
                    let used = pct.saturating_sub(m.pct);
                    self.mark = Some(Mark { pct: pct.max(m.pct), resets_at: now.resets_at.or(m.resets_at) });
                    return self.book(used, day);
                }
            }
        };
        self.mark = Some(now);
        self.book(used, day)
    }

    fn book(&mut self, used: u32, day: NaiveDate) -> bool {
        if used == 0 {
            return false;
        }
        let n = day_number(day);
        *self.days.entry(n).or_insert(0) += used;
        self.days.retain(|d, _| *d > n - KEEP_DAYS);
        true
    }

    /// A reading has been booked: the account has a history to show, even
    /// one with no use in it yet.
    pub fn started(&self) -> bool {
        self.mark.is_some()
    }

    /// Percent used on `day`.
    pub fn on(&self, day: NaiveDate) -> u32 {
        self.days.get(&day_number(day)).copied().unwrap_or(0)
    }

    /// The grid for the [`GRID_DAYS`] days ending on `today`.
    pub fn grid(&self, today: NaiveDate) -> Grid {
        let first = today - chrono::Days::new((GRID_DAYS - 1) as u64);
        let values: Vec<u32> = first.iter_days().take(GRID_DAYS as usize).map(|d| self.on(d)).collect();
        let active = values.iter().filter(|v| **v > 0).count() as u32;
        // Shades by share of the busiest day: a quarter of it or less is the
        // lightest, the busiest day the darkest.
        let max = values.iter().copied().max().unwrap_or(0);
        let levels: String = values
            .iter()
            .map(|&v| if v == 0 { '0' } else { char::from(b'0' + (4 * v).div_ceil(max).clamp(1, 4) as u8) })
            .collect();
        let (mut streak, mut run) = (0u32, 0u32);
        for v in &values {
            run = if *v > 0 { run + 1 } else { 0 };
            streak = streak.max(run);
        }
        // The best day; the latest of equals.
        let best = values
            .iter()
            .enumerate()
            .filter(|(_, v)| **v > 0)
            .max_by_key(|(i, v)| (**v, *i))
            .map(|(i, v)| (first + chrono::Days::new(i as u64), *v));
        Grid {
            hm: levels,
            hd: day_number(today),
            ha: active,
            hs: streak,
            // A day can pass 100 % (a reset that day); the device's stats
            // column is sized for 100.
            hb: best.map_or(0, |(_, v)| v.min(100)),
            hl: best.map(|(d, _)| day_label(d)).unwrap_or_default(),
        }
    }
}

/// Days since 1970-01-01.
fn day_number(d: NaiveDate) -> i64 {
    (d - NaiveDate::from_ymd_opt(1970, 1, 1).expect("epoch")).num_days()
}

/// "Wed 12 Nov".
fn day_label(d: NaiveDate) -> String {
    format!("{} {} {}", d.format("%a"), d.day(), d.format("%b"))
}

/// The device's grid write (`heatmap.h`): its own write, never mixed into
/// the usage payload.
#[derive(Debug, Clone, PartialEq, Eq, Serialize)]
pub struct Grid {
    /// One shade per day, '0'..'4', oldest first.
    pub hm: String,
    /// The last day, days since 1970-01-01, local.
    pub hd: i64,
    /// Days with any use.
    pub ha: u32,
    /// Longest run of such days.
    pub hs: u32,
    /// The best day's percent of the weekly limit.
    pub hb: u32,
    /// The best day's date ("Wed 12 Nov"), empty without one.
    pub hl: String,
}

impl Grid {
    /// The write: compact JSON, `hm` first (the device tells a grid write
    /// from a usage payload by it).
    pub fn to_json(&self) -> String {
        serde_json::to_string(self).expect("grid serializes")
    }
}

/// Every account's history, kept in the state folder.
#[derive(Debug, Clone, Default, PartialEq, Serialize, Deserialize)]
pub struct Histories(pub BTreeMap<String, History>);

impl Histories {
    /// The account's history (empty when it has none).
    pub fn get(&self, dir: &Path) -> History {
        self.0.get(&dir.display().to_string()).cloned().unwrap_or_default()
    }

    /// Book an account's weekly reading; true on a change to its days.
    pub fn record(&mut self, dir: &Path, pct: u32, resets_at: Option<DateTime<Utc>>, day: NaiveDate) -> bool {
        self.0.entry(dir.display().to_string()).or_default().record(pct, resets_at, day)
    }

    /// Load the file; missing or unreadable reads as no history.
    pub fn load(path: &Path) -> Self {
        std::fs::read_to_string(path).ok().and_then(|s| serde_json::from_str(&s).ok()).unwrap_or_default()
    }

    /// Save, through a temporary file.
    pub fn save(&self, path: &Path) -> std::io::Result<()> {
        if let Some(dir) = path.parent() {
            std::fs::create_dir_all(dir)?;
        }
        let tmp: PathBuf = path.with_extension("json.tmp");
        std::fs::write(&tmp, serde_json::to_string(self).expect("history serializes"))?;
        std::fs::rename(tmp, path)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn day(s: &str) -> NaiveDate {
        NaiveDate::parse_from_str(s, "%Y-%m-%d").unwrap()
    }
    fn at(s: &str) -> Option<DateTime<Utc>> {
        Some(DateTime::parse_from_rfc3339(s).unwrap().with_timezone(&Utc))
    }

    #[test]
    fn rises_are_booked_to_their_day() {
        let mut h = History::default();
        let reset = at("2026-12-20T05:00:00Z");
        assert!(!h.record(30, reset, day("2026-12-14")), "the first reading only marks");
        assert!(h.record(34, reset, day("2026-12-14")));
        assert!(h.record(35, reset, day("2026-12-14")));
        assert!(!h.record(35, reset, day("2026-12-15")), "no rise, no change");
        assert!(h.record(40, reset, day("2026-12-15")));
        assert_eq!(h.on(day("2026-12-14")), 5);
        assert_eq!(h.on(day("2026-12-15")), 5);
    }

    #[test]
    fn a_new_window_books_what_it_shows() {
        let mut h = History::default();
        h.record(90, at("2026-12-20T05:00:00Z"), day("2026-12-19"));
        // The reset passed; the new window already has 3 %.
        assert!(h.record(3, at("2026-12-27T05:00:00Z"), day("2026-12-20")));
        assert_eq!(h.on(day("2026-12-20")), 3);
        // The same window's reset, a few seconds off, is no new window.
        assert!(h.record(5, at("2026-12-27T05:00:09Z"), day("2026-12-20")));
        assert_eq!(h.on(day("2026-12-20")), 5);
    }

    #[test]
    fn without_reset_times_a_big_drop_is_a_new_window() {
        let mut h = History::default();
        h.record(90, None, day("2026-12-19"));
        assert!(!h.record(89, None, day("2026-12-19")), "rounding");
        assert!(h.record(4, None, day("2026-12-20")));
        assert_eq!(h.on(day("2026-12-20")), 4);
    }

    #[test]
    fn a_drop_in_the_same_window_books_nothing() {
        let mut h = History::default();
        let reset = at("2026-12-20T05:00:00Z");
        h.record(40, reset, day("2026-12-15"));
        assert!(!h.record(39, reset, day("2026-12-15")));
        assert!(!h.record(40, reset, day("2026-12-15")), "back up to the high mark books nothing");
        assert!(h.record(41, reset, day("2026-12-15")));
        assert_eq!(h.on(day("2026-12-15")), 1, "measured from the window's highest reading");
    }

    #[test]
    fn the_grid_ends_today_with_shades_and_stats() {
        let mut h = History::default();
        h.days.insert(day_number(day("2026-12-18")), 14);
        h.days.insert(day_number(day("2026-12-17")), 2);
        h.days.insert(day_number(day("2026-12-16")), 6);
        h.days.insert(day_number(day("2026-12-12")), 14);
        h.days.insert(day_number(day("2026-06-01")), 50); // before the grid
        let g = h.grid(day("2026-12-18"));
        assert_eq!(g.hm.len() as i64, GRID_DAYS);
        assert_eq!(g.hd, 20805);
        // 6 %, 2 % and 14 % of the weekly limit, the busiest day 14 %.
        assert_eq!(&g.hm[g.hm.len() - 7..], "4000214");
        assert_eq!(g.ha, 4);
        assert_eq!(g.hs, 3);
        assert_eq!(g.hb, 14);
        assert_eq!(g.hl, "Fri 18 Dec", "the latest of equal days");
        assert!(g.to_json().starts_with("{\"hm\":\""));
    }

    #[test]
    fn an_empty_history_is_an_empty_grid() {
        let g = History::default().grid(day("2026-12-18"));
        assert!(g.hm.chars().all(|c| c == '0'));
        assert_eq!((g.ha, g.hs, g.hb, g.hl.as_str()), (0, 0, 0, ""));
    }

    #[test]
    fn old_days_are_dropped() {
        let mut h = History::default();
        h.days.insert(day_number(day("2025-01-01")), 9);
        h.record(1, None, day("2026-12-18"));
        h.record(2, None, day("2026-12-18"));
        assert_eq!(h.on(day("2025-01-01")), 0);
        assert_eq!(h.on(day("2026-12-18")), 1);
    }

    #[test]
    fn histories_survive_a_round_trip() {
        let dir = std::env::temp_dir().join(format!("cm-history-{}", std::process::id()));
        let _ = std::fs::remove_dir_all(&dir);
        let path = dir.join("usage-history.json");
        assert_eq!(Histories::load(&path), Histories::default());
        let mut hs = Histories::default();
        let acct = Path::new("/home/me/.claude");
        hs.record(acct, 10, at("2026-12-20T05:00:00Z"), day("2026-12-18"));
        hs.record(acct, 12, at("2026-12-20T05:00:00Z"), day("2026-12-18"));
        hs.save(&path).unwrap();
        let back = Histories::load(&path);
        assert_eq!(back, hs);
        assert_eq!(back.get(acct).on(day("2026-12-18")), 2);
        let _ = std::fs::remove_dir_all(&dir);
    }
}
