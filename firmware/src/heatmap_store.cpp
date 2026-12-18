#include "heatmap_store.h"
#include "ui.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

static Heatmap shown = {};

void heatmap_store_init(void) {
    Preferences prefs;
    prefs.begin("clawdmeter", true);
    Heatmap h = {};
    // A blob from another build of the struct is ignored, not misread.
    const bool ok = prefs.isKey("heat") && prefs.getBytes("heat", &h, sizeof h) == sizeof h;
    prefs.end();
    if (ok && h.valid && h.n <= HEAT_DAYS) {
        shown = h;
        ui_set_heatmap(&shown);
    }
}

void heatmap_receive(const char* json) {
    Heatmap h = {};
    if (!heatmap_parse(json, &h)) {
        Serial.println("Usage grid: malformed write, ignored");
        return;
    }
    if (heatmap_equal(&h, &shown)) return;   // the same grid again
    shown = h;
    ui_set_heatmap(&shown);
    // Saved only on a change: the app resends it on every connect.
    Preferences prefs;
    prefs.begin("clawdmeter", false);
    prefs.putBytes("heat", &shown, sizeof shown);
    prefs.end();
    Serial.printf("Usage grid: %u days to day %ld, %u active, streak %u, best %u%% (%s)\n",
                  (unsigned)shown.n, (long)shown.last_day, (unsigned)shown.active_days,
                  (unsigned)shown.streak, (unsigned)shown.best_pct, shown.best_label);
}

void heatmap_store_clear(void) {
    if (!shown.valid) return;
    shown = Heatmap{};
    ui_set_heatmap(&shown);
    Preferences prefs;
    prefs.begin("clawdmeter", false);
    prefs.remove("heat");
    prefs.end();
}
