// Runs on your computer, no board needed: ./tests/run.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "led_limit.h"
#include "limits.h"
#include "pdm.h"
#include "power_fsm.h"
#include "settings.h"
#include "tas2780.h"

static int failed, checks;
#define CHECK(x) do { checks++; if (!(x)) { failed++; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)

static uint32_t fixed(uint32_t mv, uint32_t ma) { return mv / 50 << 10 | ma / 10; }
static uint32_t rdo(uint32_t ma) { return 4u << 28 | ma / 10 << 10 | ma / 10; }

static void test_contract(void) {
    pd_contract_t c = pd_decode(fixed(20000, 3000), rdo(3000));
    CHECK(c.valid && c.mv == 20000 && c.ma == 3000);
    c = pd_decode(fixed(20000, 3250), rdo(3000));  CHECK(c.ma == 3000);   // what was agreed, not offered
    c = pd_decode(fixed(20000, 2250), rdo(3000));  CHECK(c.ma == 2250);
    CHECK(!pd_decode(0, 0).valid);
    CHECK(!pd_decode(fixed(20000, 3000), 0).valid);
    CHECK(!pd_decode(0xFFFFFFFF, 0xFFFFFFFF).valid);
}

static void test_budget(void) {
    pd_contract_t none = {0}, w45 = {true, 20000, 2250}, w60 = {true, 20000, 3000};
    float n = audio_budget_w(none, 20), a = audio_budget_w(w45, 20), b = audio_budget_w(w60, 20);
    CHECK(n > 5 && n < a && a < b);
    CHECK(b <= 2 * AMP_CONTINUOUS_W + 0.01f);
    CHECK(a / AMP_EFFICIENCY + RAIL_5V_RESERVE_W <= 45);
    CHECK(b / AMP_EFFICIENCY + RAIL_5V_RESERVE_W <= 60);
    CHECK(a / AMP_EFFICIENCY / 20 <= EFUSE_MIN_A && b / AMP_EFFICIENCY / 20 <= EFUSE_MIN_A);
    CHECK(audio_budget_w((pd_contract_t){true, 5000, 500}, 5) == 0);
    CHECK(temperature_derate(25) == 1 && temperature_derate(150) == 0.25f && temperature_derate(NAN) == 0.25f);
}

static void test_limiter(void) {
    limiter_t l; limiter_reset(&l);
    power_limits_t lim = {30, 16};
    float quiet[2] = {1, 1}, loud[2] = {31, 31}, g = 0;
    for (int i = 0; i < 100; i++) g = limiter_step(&l, quiet, lim, 0.001f);
    CHECK(g == 1);
    for (int i = 0; i < 30; i++) g = limiter_step(&l, loud, lim, 0.001f);
    CHECK(g * g * 62 < 30.5f);                                  // total limited within 30 ms
    for (int i = 0; i < 15000; i++) g = limiter_step(&l, loud, lim, 0.001f);
    CHECK(g * g * 31 < 16.2f && g * g * 62 < 30.5f);
    float one[2] = {31, 0};                                     // one channel alone: heat limit
    limiter_reset(&l);
    for (int i = 0; i < 20000; i++) g = limiter_step(&l, one, lim, 0.001f);
    CHECK(fabsf(g * g * 31 - 16) < 0.3f);
    for (int i = 0; i < 20000; i++) g = limiter_step(&l, quiet, lim, 0.001f);
    CHECK(g > 0.99f);
    CHECK(limiter_step(&l, loud, (power_limits_t){0, 0}, 0.001f) == 0);
}

static pwr_fsm_t f;
static uint32_t now;
static pwr_in_t in;
static void run(uint32_t ms) { while (ms--) pwr_step(&f, &in, now++); }
static void test_power(void) {
    now = 0xFFFFFF00u;                          // also covers the timer wrapping round
    in = (pwr_in_t){ .v20_mv = 5000 };
    pwr_init(&f, now);
    run(1000);  CHECK(f.state == PWR_WAIT_20V && !pwr_efuse_on(&f) && !pwr_amps_on(&f));
    in.v20_mv = 20000;
    run(100);   CHECK(f.state == PWR_WAIT_20V);  // not steady for long enough yet
    in.v20_mv = 9000; run(1); in.v20_mv = 20000;
    run(150);   CHECK(f.state == PWR_WAIT_20V);
    run(100);   CHECK(f.state == PWR_EFUSE && pwr_efuse_on(&f) && !pwr_amps_on(&f));
    in.pwr_ok = true;
    run(2);     CHECK(f.state == PWR_AMP_INIT && pwr_amps_on(&f));
    in.amp_init = 1;
    run(1);     CHECK(f.state == PWR_RUN);
    in.v20_mv = 15000;
    run(1);     CHECK(f.state == PWR_WAIT_20V && f.faults == 0 && !pwr_efuse_on(&f));
    in.v20_mv = 24000; run(1000); CHECK(f.state == PWR_WAIT_20V);
    in = (pwr_in_t){ .v20_mv = 20000, .pwr_ok = true, .amp_init = 1 };
    run(300);   CHECK(f.state == PWR_RUN);
    in.amp_fault = true;                        // a short that never goes away
    run(1);     CHECK(f.state == PWR_COOLDOWN && !pwr_amps_on(&f) && !pwr_efuse_on(&f));
    run(1900);  CHECK(f.state == PWR_COOLDOWN);
    run(30000); CHECK(f.state == PWR_LOCKED && !pwr_efuse_on(&f));
    pwr_init(&f, now);
    in = (pwr_in_t){ .v20_mv = 20000 };
    run(1500);  CHECK(f.state == PWR_COOLDOWN && f.fault == FAULT_EFUSE_TIMEOUT);
    pwr_init(&f, now);
    in = (pwr_in_t){ .v20_mv = 20000, .pwr_ok = true, .amp_init = -1 };
    run(210);   CHECK(f.state == PWR_COOLDOWN && f.fault == FAULT_AMP_INIT);
}

static void test_leds(void) {
    rgb_t px[36];
    memset(px, 255, sizeof px);
    CHECK(led_limit(px, 36, 12, 400) <= 400 && px[0].r > 60);
    memset(px, 10, sizeof px);
    led_limit(px, 36, 12, 400);
    CHECK(px[5].g == 10);
}

// A pretend amp with paged registers
static uint8_t regs[256][256], page;
static int writes, fail_at;
static uint8_t order[512][3];
static bool w(uint8_t a, uint8_t r, uint8_t v) {
    if (a != 0x39 || (fail_at && writes >= fail_at)) return false;
    order[writes][0] = page; order[writes][1] = r; order[writes++][2] = v;
    if (r == 0) page = v; else regs[page][r] = v;
    return true;
}
static bool r(uint8_t a, uint8_t reg, uint8_t *v) { *v = regs[page][reg]; return a == 0x39; }
static void wait_ms(uint32_t ms) { (void)ms; }

static void test_amp(void) {
    amp_bus_t b = {w, r, wait_ms};
    CHECK(tas2780_setup(&b, 0x39, 1));
    CHECK(page == 0);
    CHECK(regs[0][0x02] == 0x82);                               // still shut down
    CHECK((regs[0][0x03] >> 6) == 3 && (regs[0][0x04] & 0x80)); // PWR_MODE2, VBAT1S made inside
    CHECK(1.753f + 0.337f * (float)(regs[0][0x71] & 0x3F) > 7.3f);
    CHECK((regs[0][0x0C] & 15) == 1);
    CHECK(regs[0][0x0F] == 0x44 && regs[0][0x0E] == 0x46);      // second 32-bit word: byte slots 4 and 6
    int total = writes;
    for (int i = 0; i < total; i++) if (order[i][0] == 0 && order[i][1] == 2) CHECK((order[i][2] & 7) == 2);
    for (fail_at = 1; fail_at < total; fail_at++) { writes = 0; page = 0; CHECK(!tas2780_setup(&b, 0x39, 1)); }
    fail_at = 0; writes = 0; page = 0;
    CHECK(tas2780_play(&b, 0x39, true) && regs[0][0x02] == 0x80);
    amp_status_t s;
    regs[0][0x54] = 0x50; regs[0][0x55] = 0x00; regs[0][0x56] = 120; regs[0][0x49] = 2; regs[0][0x4F] = 1;
    CHECK(tas2780_status(&b, 0x39, &s) && s.pvdd_v == 20 && s.temp_c == 25);
    CHECK(s.faults == (AMP_FAULT_OVERCURRENT | AMP_FAULT_PVDD_LOW));
    CHECK(!tas2780_setup(&b, 0x38, 0));                         // no answer
}

// Second-order sigma-delta, like the microphone. Returns the output tone level.
static float mic_level(float hz, float amp) {
    static uint32_t bits[2];
    pdm_init();
    double i1 = 0, i2 = 0, y = 1, c = 0, s = 0;
    const double rate = 3072000.0;
    long n = 0;
    int count = 9600, skip = 4800;
    for (int k = 0; k < count + skip; k++) {
        bits[0] = bits[1] = 0;
        for (int b = 0; b < 64; b++, n++) {
            double x = amp * sin(2 * M_PI * hz * (double)n / rate);
            i1 += x - y; i2 += i1 - y;
            y = i2 >= 0 ? 1 : -1;
            if (y > 0) bits[b / 32] |= 0x80000000u >> (b % 32);
        }
        int16_t o;
        pdm_decimate(bits, &o, 1);
        if (k >= skip) {
            double p = 2 * M_PI * hz * k / 48000;
            c += o * cos(p); s += o * sin(p);
        }
    }
    return (float)(2 * sqrt(c * c + s * s) / count / 32768);
}
static float db(float x) { return 20 * log10f(x); }
static void test_mic(void) {
    float ref = mic_level(1000, 0.1f);
    CHECK(fabsf(db(ref / 0.1f) - 12.04f) < 0.2f);               // +12 dB as set
    CHECK(fabsf(db(mic_level(100, 0.1f) / ref)) < 0.5f);
    float hi = db(mic_level(18000, 0.1f) / ref);
    printf("mic: 18 kHz %.2f dB, 30 kHz (heard as 18 kHz) %.1f dB\n", (double)hi, (double)db(mic_level(30000, 0.1f) / ref));
    CHECK(fabsf(hi) < 1);
    CHECK(db(mic_level(30000, 0.1f) / ref) < -50);
    CHECK(db(mic_level(170000, 0.1f) / ref) < -50);
}

int main(void) {
    test_contract(); test_budget(); test_limiter(); test_power(); test_leds(); test_amp(); test_mic();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
