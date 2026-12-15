#include "../../hal/board_caps.h"
#include "board.h"

static const BoardCaps caps = {
    .name         = BOARD_NAME,
    .width        = LCD_WIDTH,
    .height       = LCD_HEIGHT,
    .round_panel = false,
    .button_count = 0,       // BOOT is GPIO 0, which is display G3 at run time
    .has_rotation = false,
    .has_battery  = false,   // CS8501 charger has no fuel gauge or ADC sense
    .has_imu      = false,
    .minimal_ui   = false,
    .has_pwr_button = false, // RESET only: pair from the computer / touch hold
    .has_touch = true,
    .rgb_panel = true,       // USB updates only for now (board_caps.h)
};

const BoardCaps& board_caps(void) { return caps; }
