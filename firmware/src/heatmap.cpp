#include "heatmap.h"
#include <ArduinoJson.h>
#include <string.h>

bool heatmap_is_write(const char* json) {
    if (!json) return false;
    while (*json == ' ' || *json == '\t' || *json == '\r' || *json == '\n') json++;
    if (*json++ != '{') return false;
    while (*json == ' ' || *json == '\t' || *json == '\r' || *json == '\n') json++;
    return strncmp(json, "\"hm\"", 4) == 0;
}

static uint16_t clamp_u16(JsonVariant v) {
    if (!v.is<int32_t>()) return 0;
    const int32_t n = v.as<int32_t>();
    return (uint16_t)(n < 0 ? 0 : n > 9999 ? 9999 : n);
}

bool heatmap_parse(const char* json, Heatmap* out) {
    JsonDocument doc;
    if (deserializeJson(doc, json)) return false;
    const char* hm = doc["hm"] | "";
    const size_t len = strlen(hm);
    if (len == 0 || !doc["hd"].is<int32_t>()) return false;

    Heatmap h = {};
    h.valid = true;
    h.last_day = doc["hd"].as<int32_t>();
    // Keep the newest HEAT_DAYS: the grid can't show older ones.
    const size_t skip = len > HEAT_DAYS ? len - HEAT_DAYS : 0;
    h.n = (uint8_t)(len - skip);
    for (size_t i = 0; i < h.n; i++) {
        const char c = hm[skip + i];
        h.level[i] = (c >= '0' && c < '0' + HEAT_LEVELS) ? (uint8_t)(c - '0') : 0;
    }
    h.active_days = clamp_u16(doc["ha"]);
    h.streak = clamp_u16(doc["hs"]);
    h.best_pct = clamp_u16(doc["hb"]);
    const char* hl = doc["hl"] | "";
    size_t o = 0;
    for (; *hl && o < HEAT_LABEL_LEN - 1; hl++) {
        const unsigned char c = (unsigned char)*hl;
        if (c >= 0x20 && c < 0x7f) h.best_label[o++] = (char)c;   // the fonts are ASCII
    }
    h.best_label[o] = '\0';
    *out = h;
    return true;
}

bool heatmap_equal(const Heatmap* a, const Heatmap* b) {
    return a->valid == b->valid && a->n == b->n && a->last_day == b->last_day
        && memcmp(a->level, b->level, a->n) == 0 && a->active_days == b->active_days
        && a->streak == b->streak && a->best_pct == b->best_pct
        && strcmp(a->best_label, b->best_label) == 0;
}

// Howard Hinnant's days-to-civil: exact for any day in the proleptic
// Gregorian calendar.
void heat_civil(int32_t day, int* year, int* month, int* mday) {
    int32_t z = day + 719468;
    const int32_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int32_t doe = z - era * 146097;
    const int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int32_t y = yoe + era * 400;
    const int32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int32_t mp = (5 * doy + 2) / 153;
    const int32_t d = doy - (153 * mp + 2) / 5 + 1;
    const int32_t m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) y++;
    *year = (int)y;
    *month = (int)m;
    *mday = (int)d;
}

int heat_weekday(int32_t day) {
    // 1970-01-01 was a Thursday (3 with Monday = 0).
    int32_t w = (day + 3) % 7;
    return (int)(w < 0 ? w + 7 : w);
}

bool heat_cell(const Heatmap* h, int i, int* col, int* row) {
    if (!h || i < 0 || i >= h->n) return false;
    const int32_t day = h->last_day - (h->n - 1 - i);
    const int32_t last_monday = h->last_day - heat_weekday(h->last_day);
    const int32_t monday = day - heat_weekday(day);
    const int32_t weeks_back = (last_monday - monday) / 7;
    if (weeks_back >= HEAT_WEEKS) return false;
    *col = HEAT_WEEKS - 1 - (int)weeks_back;
    *row = heat_weekday(day);
    return true;
}

void heat_month_cols(int32_t last_day, uint8_t month_at_col[HEAT_WEEKS]) {
    const int32_t last_monday = last_day - heat_weekday(last_day);
    int last_label = -99;
    for (int c = 0; c < HEAT_WEEKS; c++) {
        month_at_col[c] = 0;
        const int32_t monday = last_monday - 7 * (HEAT_WEEKS - 1 - c);
        // A month starts in this column if one of its drawn days is the 1st
        // (the last column stops at last_day).
        const int rows = c == HEAT_WEEKS - 1 ? heat_weekday(last_day) + 1 : 7;
        for (int r = 0; r < rows; r++) {
            int y, m, d;
            heat_civil(monday + r, &y, &m, &d);
            if (d == 1) {
                if (c - last_label >= 3) {
                    month_at_col[c] = (uint8_t)m;
                    last_label = c;
                }
                break;
            }
        }
    }
}
