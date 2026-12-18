#pragma once
#include "heatmap.h"

// The usage grid on the device: kept in NVS so it shows from boot, before the
// app's next grid write arrives.
void heatmap_store_init(void);            // after ui_init(): load the saved grid and show it
void heatmap_receive(const char* json);   // a grid write from the app (heatmap_is_write)
void heatmap_store_clear(void);           // forget it (pairing cleared): "No history yet"
