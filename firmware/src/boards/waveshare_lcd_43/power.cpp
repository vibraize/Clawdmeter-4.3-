#include "../../hal/power_hal.h"
#include <Arduino.h>

// No PMU and no PWR button. The CS8501 charger runs the board from a cell on
// the PH2.0 header, but nothing on the ESP32 reads its state or voltage, so
// has_battery = false. power_hal_is_vbus_in() returns true so the idle fade
// never sleeps the panel on a guess.

void power_hal_init(void) {}
void power_hal_tick(void) {}

int  power_hal_battery_pct(void)  { return -1; }
bool power_hal_is_charging(void)  { return false; }
bool power_hal_is_vbus_in(void)   { return true; }
bool power_hal_pwr_pressed(void)       { return false; }
bool power_hal_pwr_long_pressed(void)  { return false; }
bool power_hal_pwr_released(void)      { return false; }
