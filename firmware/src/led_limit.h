// Keeps all LEDs together under a current limit. No hardware access.
#pragma once
#include <stdint.h>
typedef struct { uint8_t r, g, b; } rgb_t;
// Scales every LED by the same amount if needed. Returns the current afterwards, in mA.
uint32_t led_limit(rgb_t *px, unsigned count, uint32_t ma_per_colour, uint32_t max_ma);
