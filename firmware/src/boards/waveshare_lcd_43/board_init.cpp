#include "board.h"
#include "io_expander.h"
#include <Arduino.h>
#include <Wire.h>

extern "C" void board_init(void) {
    Wire.begin(IIC_SDA, IIC_SCL, 400000UL);
    // Releases the panel and touch resets (the panel must be out of reset
    // before display_hal_init()); the backlight stays off until
    // display_hal_begin() has cleared the frame.
    io_expander_init();
}
