#pragma once
#include <stdint.h>

// CH422G on the LCD-4.3: TP_RST, backlight, LCD_RST, SD_CS and USB_SEL.
// io_expander_init() runs in board_init(), before the panel and touch.

bool io_expander_init(void);
// Sets one EXIO output and writes the port only when the level changes.
bool io_expander_set(uint8_t bit, bool high);
