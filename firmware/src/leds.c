// Three rows of 12 WS2812B. Left meter on top, right meter at the bottom.
#include "leds.h"
#include <math.h>
#include <string.h>
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "pico/time.h"
#include "board.h"
#include "led_limit.h"
#include "leds.pio.h"
#include "power_fsm.h"
#include "settings.h"
#include "shared.h"

static uint sm[LED_ROWS + 1];            // the last one is the strip
static uint dma;

void leds_init(void) {
    PIO p = pio2;
    uint off = (uint)pio_add_program(p, &leds_program);
    for (uint r = 0; r <= LED_ROWS; r++) {
        uint pin = r < LED_ROWS ? PIN_LED_DATA1 + r : PIN_LED_DATA4;
        sm[r] = (uint)pio_claim_unused_sm(p, true);
        pio_sm_config c = leds_program_get_default_config(off);
        sm_config_set_sideset_pins(&c, pin);
        sm_config_set_out_shift(&c, false, true, 24);
        sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
        sm_config_set_clkdiv_int_frac8(&c, 16, 0);
        pio_gpio_init(p, pin);
        pio_sm_set_consecutive_pindirs(p, sm[r], pin, 1, true);
        pio_sm_init(p, sm[r], off, &c);
        pio_sm_set_enabled(p, sm[r], true);
    }
    dma = (uint)dma_claim_unused_channel(true);
    dma_channel_config d = dma_channel_get_default_config(dma);
    channel_config_set_dreq(&d, pio_get_dreq(p, sm[LED_ROWS], true));   // 32 bits, reading forwards
    dma_channel_configure(dma, &d, &p->txf[sm[LED_ROWS]], NULL, 0, false);
}

static rgb_t dim(rgb_t c, float k) {
    return (rgb_t){ (uint8_t)((float)c.r * k), (uint8_t)((float)c.g * k), (uint8_t)((float)c.b * k) };
}

static const rgb_t RED = {255, 0, 0}, AMBER = {255, 90, 0}, GREEN = {0, 200, 40};

static uint32_t wire(rgb_t c) { return (uint32_t)c.g << 24 | (uint32_t)c.r << 16 | (uint32_t)c.b << 8; }

// The same meter on the strip, from the middle outwards: left channel towards the
// board, right channel away from it. A DMA channel sends it, so nothing waits.
static void strip_task(float pulse) {
    static rgb_t px[STRIP_LEDS_MAX];
    static uint32_t out[STRIP_LEDS_MAX];
    static uint32_t shown = STRIP_LEDS_MAX;      // LEDs keep their colour through a restart: clear them all once
    uint32_t n = g.strip_leds;
    if (n > STRIP_LEDS_MAX) n = STRIP_LEDS_MAX;
    if (dma_channel_is_busy(dma)) return;

    float k = (float)g.led_percent / 100.0f;
    memset(px, 0, sizeof px);
    uint32_t half = (n + 1) / 2;
    for (int c = 0; c < 2; c++) {
        float lit = (float)half * (1 + 20 * log10f(fmaxf(g.level[c], 1e-5f)) / 48);
        for (uint32_t i = 0; i < half; i++) {
            uint32_t at = c ? n - half + i : half - 1 - i;
            if (g.state == PWR_RUN) {
                float on = fminf(1, fmaxf(i ? 0 : 0.1f, lit - (float)i)), pos = (float)i / (float)half;
                px[at] = dim(pos >= 0.92f ? RED : pos >= 0.75f ? AMBER : GREEN, on * k);
            } else {
                px[at] = dim(g.state == PWR_COOLDOWN || g.state == PWR_LOCKED ? RED : AMBER, (0.03f + 0.1f * pulse) * k);
            }
        }
    }
    g.strip_ma = led_limit(px, n, STRIP_MA_PER_COLOUR, g.strip_max_ma) + n * STRIP_IDLE_MA;
    uint32_t send = n > shown ? n : shown;       // a shorter setting turns the rest off
    shown = n;
    if (!send) return;
    for (uint32_t i = 0; i < send; i++) out[i] = wire(px[i]);
    dma_channel_transfer_from_buffer_now(dma, out, send);
}

void leds_task(uint32_t now) {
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
            pio_sm_put_blocking(pio2, sm[r], wire(px[r][i]));
    strip_task(pulse);
}
