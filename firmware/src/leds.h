#pragma once
#include <stdint.h>
void leds_init(void);
void leds_task(uint32_t now_ms);     // core 1, about 30 times a second
