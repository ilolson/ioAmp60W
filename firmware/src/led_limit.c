#include "led_limit.h"

static uint32_t sum(const rgb_t *p, unsigned n) {
    uint32_t s = 0;
    for (unsigned i = 0; i < n; i++) s += (uint32_t)p[i].r + p[i].g + p[i].b;
    return s;
}
uint32_t led_limit(rgb_t *px, unsigned n, uint32_t ma, uint32_t max_ma) {
    uint32_t s = sum(px, n), limit = max_ma * 255 / ma;
    if (s > limit) {
        for (unsigned i = 0; i < n; i++) {
            px[i].r = (uint8_t)(px[i].r * limit / s);
            px[i].g = (uint8_t)(px[i].g * limit / s);
            px[i].b = (uint8_t)(px[i].b * limit / s);
        }
        s = sum(px, n);
    }
    return (s * ma + 254) / 255;
}
