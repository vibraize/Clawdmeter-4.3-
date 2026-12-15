#include "../../hal/input_hal.h"

// No button the firmware can read: BOOT is GPIO 0, which the RGB bus uses as
// G3 once the panel runs, and RESET is a hardware reset. Touch is the only
// input path.

void input_hal_init(void) {}
bool input_hal_is_held(InputButton btn) { (void)btn; return false; }
