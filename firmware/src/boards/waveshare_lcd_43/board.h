#pragma once

#define BOARD_NAME  "Waveshare ESP32-S3-Touch-LCD-4.3"

// ---- Display geometry (landscape, native orientation) ----
#define LCD_WIDTH   800
#define LCD_HEIGHT  480

// ---- ST7262: RGB parallel pixel interface, no command bus ----
// Pins and timings from Waveshare's ESP32_Display_Panel board file
// (BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_4_3.h) and the wiki pin table.
#define TFT_DE      5
#define TFT_VSYNC   3
#define TFT_HSYNC   46
#define TFT_PCLK    7
// Red channel R3..R7 (bit 0 = LSB of the 5-bit RGB565 field)
#define TFT_R0      1
#define TFT_R1      2
#define TFT_R2      42
#define TFT_R3      41
#define TFT_R4      40
// Green channel G2..G7
#define TFT_G0      39
#define TFT_G1      0
#define TFT_G2      45
#define TFT_G3      48
#define TFT_G4      47
#define TFT_G5      21
// Blue channel B3..B7
#define TFT_B0      14
#define TFT_B1      38
#define TFT_B2      18
#define TFT_B3      17
#define TFT_B4      10

#define TFT_HSYNC_POLARITY      0
#define TFT_HSYNC_FRONT_PORCH   8
#define TFT_HSYNC_PULSE_WIDTH   4
#define TFT_HSYNC_BACK_PORCH    8
#define TFT_VSYNC_POLARITY      0
#define TFT_VSYNC_FRONT_PORCH   8
#define TFT_VSYNC_PULSE_WIDTH   4
#define TFT_VSYNC_BACK_PORCH    8
#define TFT_PCLK_ACTIVE_NEG     1
#define TFT_PREFER_SPEED        16000000L

// ---- I2C bus: CH422G expander, GT911 touch, external I2C header ----
#define IIC_SDA     8
#define IIC_SCL     9

// ---- CH422G IO expander ----
// The CH422G has no register pointer: each function is its own I2C address.
#define CH422G_ADDR_WR_SET  0x24    // mode: bit 0 = IO0..7 are outputs
#define CH422G_ADDR_WR_IO   0x38    // IO0..7 output levels
// EXIO bits
#define EXIO_TP_RST   1   // touch reset, active low
#define EXIO_LCD_BL   2   // backlight enable (on/off only, no PWM)
#define EXIO_LCD_RST  3   // panel reset, active low
#define EXIO_SD_CS    4   // TF card CS, active low: keep high
#define EXIO_USB_SEL  5   // low = native USB on the "USB" port, high = CAN

// ---- Touch: GT911 ----
#define TOUCH_INT   4
#define GT911_ADDR_PRIMARY  0x5D    // latched by holding INT low through reset
#define GT911_ADDR_ALT      0x14

// ---- Capability flags ----
#define BOARD_HAS_SECONDARY_BUTTON  0
#define BOARD_HAS_ROTATION          0
#define BOARD_HAS_IMU               0
#define BOARD_HAS_BATTERY           0
#define BOARD_HAS_IO_EXPANDER       1
