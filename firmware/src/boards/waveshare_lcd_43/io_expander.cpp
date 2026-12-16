#include "io_expander.h"
#include "board.h"
#include <Arduino.h>
#include <Wire.h>

// The CH422G is addressed by function, not by register: a one-byte write to
// 0x24 sets the mode, a one-byte write to 0x38 sets IO0..7. Waveshare's
// ESP-IDF demo (waveshare_rgb_lcd_port.c) writes 0x01 to 0x24 (push-pull
// outputs) and 0x1E to 0x38 for "backlight on": TP_RST, BL, LCD_RST and
// SD_CS high, USB_SEL low.

// Boot state: panel held in reset, touch out of reset (so the reset below is
// a real pulse), backlight off, SD deselected, USB_SEL low so the "USB" port
// keeps native USB.
static uint8_t out = (1u << EXIO_SD_CS) | (1u << EXIO_TP_RST);

static bool write1(uint8_t addr, uint8_t v) {
    Wire.beginTransmission(addr);
    Wire.write(v);
    return Wire.endTransmission() == 0;
}

static bool write_out(void) { return write1(CH422G_ADDR_WR_IO, out); }

bool io_expander_init(void) {
    bool ok = false;
    for (int i = 0; i < 5 && !ok; i++) {
        ok = write1(CH422G_ADDR_WR_SET, 0x01) && write_out();
        if (!ok) delay(10);
    }
    if (!ok) {
        Serial.println("CH422G init failed");
        return false;
    }
    delay(10);

    // Panel reset pulse (the board file's LCD pre-begin: low 10 ms, high, 100 ms).
    io_expander_set(EXIO_LCD_RST, true);
    delay(100);

    // GT911 reset with INT held low, so it latches address 0x5D.
    pinMode(TOUCH_INT, OUTPUT);
    digitalWrite(TOUCH_INT, LOW);
    delay(10);
    io_expander_set(EXIO_TP_RST, false);
    delay(100);
    io_expander_set(EXIO_TP_RST, true);
    delay(200);
    pinMode(TOUCH_INT, INPUT);

    Serial.println("CH422G init OK");
    return true;
}

bool io_expander_set(uint8_t bit, bool high) {
    if (bit > 7) return false;
    uint8_t next = high ? (out | (1u << bit)) : (out & ~(1u << bit));
    if (next == out) return true;
    // Cache the level only once the write lands, so a failed write is retried
    // by the next call instead of being skipped as "already set".
    if (!write1(CH422G_ADDR_WR_IO, next)) return false;
    out = next;
    return true;
}
