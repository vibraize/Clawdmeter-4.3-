#include "../../hal/display_hal.h"
#include "board.h"
#include "io_expander.h"
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// ST7262 800x480 on a 16-bit RGB parallel bus. The ST7262 needs no init
// commands, so there is no SPI bus: Arduino_RGB_Display only runs the DMA
// scan-out from a PSRAM framebuffer, which LVGL's flushes write into
// directly (the 4848S040 pattern). That memory is cacheable, so every write
// ends in a cache writeback before the scan-out can see it.
//
// The backlight is the CH422G's EXIO2, a plain on/off enable for the boost
// converter: no dimming, so any level above 0 is on.

// Declared in the ESP32-S3 ROM headers (Arduino_GFX declares it the same way).
extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);

static Arduino_ESP32RGBPanel* panel = nullptr;
static Arduino_RGB_Display*   gfx   = nullptr;

void display_hal_init(void) {
    panel = new Arduino_ESP32RGBPanel(
        TFT_DE, TFT_VSYNC, TFT_HSYNC, TFT_PCLK,
        TFT_R0, TFT_R1, TFT_R2, TFT_R3, TFT_R4,
        TFT_G0, TFT_G1, TFT_G2, TFT_G3, TFT_G4, TFT_G5,
        TFT_B0, TFT_B1, TFT_B2, TFT_B3, TFT_B4,
        TFT_HSYNC_POLARITY, TFT_HSYNC_FRONT_PORCH, TFT_HSYNC_PULSE_WIDTH, TFT_HSYNC_BACK_PORCH,
        TFT_VSYNC_POLARITY, TFT_VSYNC_FRONT_PORCH, TFT_VSYNC_PULSE_WIDTH, TFT_VSYNC_BACK_PORCH,
        TFT_PCLK_ACTIVE_NEG, TFT_PREFER_SPEED,
        false /* useBigEndian */,
        0 /* de_idle_high */, 0 /* pclk_idle_high */,
        // Required: without them the LCD DMA fetches scanlines straight from
        // PSRAM, and a starved line FIFO makes the picture shift and roll.
        // 800*10 divides 800*480 an even number of times (48), as the
        // driver requires.
        LCD_WIDTH * 10 /* bounce_buffer_size_px */);

    gfx = new Arduino_RGB_Display(
        LCD_WIDTH, LCD_HEIGHT, panel,
        0 /* rotation */, false /* auto_flush: LVGL drives flushing */);
}

void display_hal_begin(void) {
    gfx->begin(GFX_NOT_DEFINED);    // speed ignored for RGB panel
    gfx->fillScreen(0x0000);
    uint16_t* fb = gfx->getFramebuffer();
    if (fb) Cache_WriteBack_Addr((uint32_t)fb, (uint32_t)(LCD_WIDTH * LCD_HEIGHT * 2));
    io_expander_set(EXIO_LCD_BL, true);
}

void display_hal_set_brightness(uint8_t level) {
    // On/off only. io_expander_set() writes only on a change, so a fade
    // costs one I2C write at the bottom and one at the top.
    io_expander_set(EXIO_LCD_BL, level > 0);
}

void display_hal_draw_bitmap(int32_t x, int32_t y, int32_t w, int32_t h,
                             const uint16_t* pixels) {
    if (!gfx) return;
    uint16_t* fb = gfx->getFramebuffer();
    if (!fb) return;
    for (int32_t row = 0; row < h; row++) {
        memcpy(&fb[(y + row) * LCD_WIDTH + x],
               &pixels[row * w],
               (size_t)w * sizeof(uint16_t));
    }
    // Mandatory with auto_flush=false and this direct write path: nothing else
    // flushes the framebuffer, and unwritten cache lines leave the panel
    // scanning stale pixels until they evict on their own.
    Cache_WriteBack_Addr((uint32_t)&fb[(size_t)y * LCD_WIDTH],
                         (uint32_t)(LCD_WIDTH * h * 2));
}

void display_hal_tick(void) {}

void display_hal_round_area(int32_t* x1, int32_t* y1, int32_t* x2, int32_t* y2) {
    (void)x1; (void)y1; (void)x2; (void)y2;
}
