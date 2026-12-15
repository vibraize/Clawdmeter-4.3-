# Waveshare ESP32-S3-Touch-LCD-4.3 — `waveshare_lcd_43`

Hardware notes for this board. Shared firmware rules are in `firmware/CLAUDE.md`.

Waveshare ESP32-S3-Touch-LCD-4.3 (ST7262 800×480 RGB parallel, GT911 touch, CH422G IO expander, ESP32-S3N16R8: 16 MB flash, 8 MB octal PSRAM). Build env: `waveshare_lcd_43`. Not the 4.3B, which has a different expander map and PWM backlight. Pins and timings come from Waveshare's own `ESP32_Display_Panel` board file (`BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_4_3.h`) and wiki pin table; the Amazon listing's "8 MB flash" is wrong for this board.

- **The ST7262 takes no init commands**: there is no SPI bus, only the RGB bus (16 MHz PCLK, falling edge, porches 8/4/8 both ways). The scan-out reads a PSRAM framebuffer through `LCD_WIDTH * 10` bounce buffers, and every flush ends in a cache writeback (`display.cpp`), as on the 4848S040.
- **The CH422G is addressed by function**, not register: a one-byte write to 0x24 sets the mode (0x01 = IO0..7 push-pull outputs), a one-byte write to 0x38 sets the levels. EXIO1 = TP_RST, EXIO2 = backlight enable, EXIO3 = LCD_RST, EXIO4 = SD_CS (kept high), EXIO5 = USB_SEL (**kept low**: high switches the "USB" port's data lines to CAN). Waveshare's demo writes 0x1E for "backlight on". `io_expander_init()` runs in `board_init()` and resets the panel, then the GT911 with GPIO 4 (INT) held low so it latches 0x5D; 0x14 is probed as a fallback.
- **The backlight is on/off only** (EXIO2 enables the MP3302 boost; no PWM). Any brightness above 0 is on; the idle fade turns it off at 0. The expander is written only when the level changes.
- **No readable buttons.** BOOT is GPIO 0, which is display G3 once the panel runs; RESET is hardware. `button_count = 0`, `has_pwr_button = false`: pair from the computer or with the 5 s touch hold on the pairing hint.
- **Serial is the "UART" USB-C port** (CH343, UART0), as in Waveshare's demos, so `ARDUINO_USB_CDC_ON_BOOT=0`. The "USB" port flashes too but prints nothing.
- A CS8501 charger runs the board from a cell on the PH2.0 header, but nothing reports its state or voltage to the ESP32: `has_battery = false`, and `power_hal_is_vbus_in()` returns true so the panel never idles off on a guess.
- No IMU, no audio. GPIO 15/16 (CAN/RS485), the TF card and the sensor ADC header are unused.
