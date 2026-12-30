// Three rows of 12 WS2812B. Left meter on top, right meter at the bottom.
#include "leds.h"
#include <math.h>
#include <string.h>
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "pico/time.h"
#include "board.h"
#include "led_limit.h"
#include "leds.pio.h"
#include "power_fsm.h"
#include "settings.h"
#include "shared.h"

static uint sm[LED_ROWS];

void leds_init(void) {
    PIO p = pio2;
    uint off = (uint)pio_add_program(p, &leds_program);
    for (uint r = 0; r < LED_ROWS; r++) {
        uint pin = PIN_LED_DATA1 + r;
        sm[r] = (uint)pio_claim_unused_sm(p, true);
        pio_sm_config c = leds_program_get_default_config(off);
        sm_config_set_sideset_pins(&c, pin);
        sm_config_set_out_shift(&c, false, true, 24);
        sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
        sm_config_set_clkdiv_int_frac8(&c, 15, 0);
        pio_gpio_init(p, pin);
        pio_sm_set_consecutive_pindirs(p, sm[r], pin, 1, true);
        pio_sm_init(p, sm[r], off, &c);
        pio_sm_set_enabled(p, sm[r], true);
    }
}

static rgb_t dim(rgb_t c, float k) {
    return (rgb_t){ (uint8_t)((float)c.r * k), (uint8_t)((float)c.g * k), (uint8_t)((float)c.b * k) };
}

void leds_task(uint32_t now) {
    static const rgb_t RED = {255, 0, 0}, AMBER = {255, 90, 0}, GREEN = {0, 200, 40};
    static rgb_t px[LED_ROWS][LED_COLS];        // [row][column from the left]
    memset(px, 0, sizeof px);
    float pulse = 0.5f - 0.5f * cosf((float)(now % 2000) * 3.14159e-3f);

    if (g.state == PWR_RUN) {
        for (int c = 0; c < 2; c++) {
            // 4 dB per LED, all 12 lit at full scale
            float lit = LED_COLS + 20 * log10f(fmaxf(g.level[c], 1e-5f)) / 4;
            for (int i = 0; i < LED_COLS; i++) {
                float k = fminf(1, fmaxf(0, lit - (float)i));
                px[c ? 2 : 0][i] = dim(i >= 11 ? RED : i >= 9 ? AMBER : GREEN, k);
            }
        }
        px[1][0] = dim(GREEN, 0.25f);
    } else {
        rgb_t c = g.state == PWR_COOLDOWN || g.state == PWR_LOCKED ? RED : AMBER;
        for (int i = 0; i < LED_COLS; i++) px[1][i] = dim(c, 0.15f + 0.45f * pulse);
    }
    float k = (float)g.led_percent / 100.0f;
    for (int r = 0; r < LED_ROWS; r++)
        for (int i = 0; i < LED_COLS; i++) px[r][i] = dim(px[r][i], k);
    led_limit(&px[0][0], LED_ROWS * LED_COLS, LED_MA_PER_COLOUR, g.led_max_ma);

    // The first LED on each line is the right-most one
    for (int i = LED_COLS - 1; i >= 0; i--)
        for (int r = 0; r < LED_ROWS; r++)
            pio_sm_put_blocking(pio2, sm[r], (uint32_t)px[r][i].g << 24 | (uint32_t)px[r][i].r << 16 | (uint32_t)px[r][i].b << 8);
}
