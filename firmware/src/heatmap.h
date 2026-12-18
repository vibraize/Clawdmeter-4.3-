#pragma once
#include <stdint.h>
#include <stdbool.h>

// The usage grid: how much of the weekly limit went each day, as shades, for
// the last HEAT_WEEKS weeks (GitHub-style squares). The app works the days out
// and sends them as their own write, apart from the usage payload, so it never
// replaces the meters' numbers:
//
//   {"hm":"0012…","hd":20805,"ha":97,"hs":23,"hb":14,"hl":"Wed 12 Nov"}
//
//   hm  one shade per day, '0' (none) to '4' (most), oldest first; the last
//       character is day hd. At most HEAT_DAYS; extra old days are dropped.
//   hd  that last day, as days since 1970-01-01 in the computer's time zone
//   ha  days with any use in the grid     hs  longest run of such days
//   hb  the best day's share of the weekly limit, in percent
//   hl  the best day's date as the app writes it (ASCII, cut to 15 bytes)
//
// Pure: no Arduino, no LVGL, so the native tests run it.

#define HEAT_WEEKS     26
#define HEAT_DAYS      (HEAT_WEEKS * 7)
#define HEAT_LEVELS    5
#define HEAT_LABEL_LEN 16

struct Heatmap {
    bool     valid;               // a grid has arrived (now or before a reboot)
    uint8_t  n;                   // days in level[], the last one is last_day
    uint8_t  level[HEAT_DAYS];    // 0..HEAT_LEVELS-1, oldest first
    int32_t  last_day;            // days since 1970-01-01, local
    uint16_t active_days;
    uint16_t streak;
    uint16_t best_pct;
    char     best_label[HEAT_LABEL_LEN];
};

// The write is a grid (its first key is "hm"), not a usage payload.
bool heatmap_is_write(const char* json);

// Parse a grid write. False (and `out` untouched) on malformed JSON, a missing
// or empty `hm`, or a missing `hd`; a shade outside '0'..'4' reads as 0.
bool heatmap_parse(const char* json, Heatmap* out);

// Field by field (no padding bytes compared).
bool heatmap_equal(const Heatmap* a, const Heatmap* b);

// Calendar for a day number (days since 1970-01-01).
void heat_civil(int32_t day, int* year, int* month, int* mday);   // month 1..12
int  heat_weekday(int32_t day);                                   // 0 Monday .. 6 Sunday

// Where day `i` of the grid (0 = oldest) sits: weeks run in columns, oldest
// on the left, Monday at the top; the last day is in the last column. False
// when the day falls before the first column.
bool heat_cell(const Heatmap* h, int i, int* col, int* row);

// The month labels: for each column, the month (1..12) that starts in it, or
// 0. A month starting in a column whose Monday is past the 7th still counts
// (its first day is lower in the column); a label too close to the previous
// one (fewer than 3 columns) is dropped.
void heat_month_cols(int32_t last_day, uint8_t month_at_col[HEAT_WEEKS]);
