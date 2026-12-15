#include "../../hal/sound_hal.h"

// No speaker, buzzer or codec on this board. Every sound call is a no-op.

void sound_hal_init(void) {}
void sound_hal_tick(void) {}
void sound_hal_chime(void) {}
void sound_hal_tune(float, int) {}
