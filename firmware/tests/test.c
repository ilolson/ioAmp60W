// Runs on your computer, no board needed: ./tests/run.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "buttons.h"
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
    c = pd_decode(fixed(20000, 5000), rdo(5000));  CHECK(c.valid && c.ma == 5000);
    c = pd_decode(fixed(20000, 3000), rdo(5000));  CHECK(c.ma == 3000);   // 3 A charger, board set to 5 A
    CHECK(!pd_decode(0, 0).valid);
    CHECK(!pd_decode(fixed(20000, 3000), 0).valid);
    CHECK(!pd_decode(0xFFFFFFFF, 0xFFFFFFFF).valid);
}

static void test_budget(void) {
    pd_contract_t none = {0}, w45 = {true, 20000, 2250}, w60 = {true, 20000, 3000}, w100 = {true, 20000, 5000};
    float n = audio_budget_w(none, 20, RAIL_5V_RESERVE_W), a = audio_budget_w(w45, 20, RAIL_5V_RESERVE_W), b = audio_budget_w(w60, 20, RAIL_5V_RESERVE_W);
    CHECK(n > 5 && n < a && a < b);
    float d = audio_budget_w(w100, 20, RAIL_5V_RESERVE_W);
    CHECK(b < d && d / AMP_EFFICIENCY + RAIL_5V_RESERVE_W <= 100 && d / AMP_EFFICIENCY / 20 <= EFUSE_MIN_A + 0.001f);
    CHECK(a / AMP_EFFICIENCY + RAIL_5V_RESERVE_W <= 45);
    CHECK(b / AMP_EFFICIENCY + RAIL_5V_RESERVE_W <= 60);
    CHECK(a / AMP_EFFICIENCY / 20 <= EFUSE_MIN_A && b / AMP_EFFICIENCY / 20 <= EFUSE_MIN_A);
    CHECK(audio_budget_w((pd_contract_t){true, 5000, 500}, 5, RAIL_5V_RESERVE_W) == 0);
    CHECK(temperature_derate(25) == 1 && temperature_derate(150) == 0.25f && temperature_derate(NAN) == 0.25f);
}

// Both channels at full scale into 4 ohm. Returns the highest current asked of the 20 V rail
// over any 2 ms, about as long as the eFuse waits before it acts. Ignores the first 50 ms
// and any help from the capacitors.
static float bass_amps(pd_contract_t c, float hz) {
    limiter_t l; limiter_reset(&l);
    float worst = 0, was = 1, last[96] = {0}, sum = 0;
    for (int ms = 0; ms < 1000; ms++) {
        float asked[2] = {0}, p[48];
        for (int i = 0; i < 48; i++) {
            float v = TAS2780_FULL_SCALE_VPK * sinf(6.2831853f * hz * ((float)ms + (float)i / 48) / 1000);
            p[i] = v * v / 4;
            asked[0] += p[i] / 48; asked[1] += p[i] / 48;
        }
        float now = limiter_step(&l, asked, (power_limits_t){audio_budget_w(c, 20, rail_5v_w(0)), 16}, 0.001f);
        for (int i = 0; i < 48; i++) {
            float g = was + (now - was) * (float)(i + 1) / 48, a = 2 * p[i] * g * g / AMP_EFFICIENCY / 20;
            int k = (ms % 2) * 48 + i;
            sum += a - last[k]; last[k] = a;
            if (ms >= 50) worst = fmaxf(worst, sum / 96);
        }
        was = now;
    }
    return worst;
}

static void test_bass(void) {
    pd_contract_t w60 = {true, 20000, 3000}, w100 = {true, 20000, 5000};
    float a = 0, b = 0;
    for (float hz = 20; hz <= 200; hz += 5) { a = fmaxf(a, bass_amps(w60, hz)); b = fmaxf(b, bass_amps(w100, hz)); }
    printf("loudest bass: %.2f A with a 60 W charger, %.2f A with 100 W\n", (double)a, (double)b);
    CHECK(a + RAIL_5V_RESERVE_W / 20 < 3.3f);     // charger: short overshoot under 10 %
    CHECK(b < 4.9f && b + RAIL_5V_RESERVE_W / 20 < 5.2f);
}

static void test_current(void) {
    pd_contract_t w60 = {true, 20000, 3000}, w100 = {true, 20000, 5000}, none = {0};
    CHECK(amp_current_allowed(w60, RAIL_5V_RESERVE_W) < 3 && amp_current_allowed(w60, RAIL_5V_RESERVE_W) > 2.5f);
    CHECK(amp_current_allowed(w100, RAIL_5V_RESERVE_W) == EFUSE_MIN_A && amp_current_allowed(none, RAIL_5V_RESERVE_W) < 1);
    float t = 1;
    for (int i = 0; i < 1000; i++) t = current_trim(t, 2.0f, 2.7f);
    CHECK(t == 1);                                              // inside the limit: untouched
    t = current_trim(1, 3.0f, 2.7f);            CHECK(fabsf(t - 0.9f) < 0.001f);
    CHECK(current_plausible(0, 20, 0) && current_plausible(0, 20, 4));     // too quiet to tell
    CHECK(current_plausible(1.75f, 20, 30) && current_plausible(1.2f, 20, 30));
    CHECK(!current_plausible(0, 20, 30) && !current_plausible(0.1f, 20, 10));
    for (int i = 0; i < 100; i++) t = current_trim(t, 5, 2.7f);
    CHECK(fabsf(t - 0.1f) < 0.001f);                            // never fully silent, never zero
    for (int i = 0; i < 5000; i++) t = current_trim(t, 1, 2.7f);
    CHECK(t > 0.98f);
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
    // The eFuse's fault pin also goes low for a moment when current flows back. Only a long low counts.
    pwr_init(&f, now);
    in = (pwr_in_t){ .v20_mv = 20000, .pwr_ok = true, .amp_init = 1 };
    run(300);   CHECK(f.state == PWR_RUN);
    for (int i = 0; i < 100; i++) { in.efuse_fault = true; run(25); in.efuse_fault = false; run(1); }
    CHECK(f.state == PWR_RUN && f.faults == 0);
    in.efuse_fault = true;
    run(50);    CHECK(f.state == PWR_RUN);
    run(1);     CHECK(f.state == PWR_COOLDOWN && f.fault == FAULT_EFUSE && f.faults == 1 && !pwr_efuse_on(&f));
    run(30000); CHECK(f.state == PWR_LOCKED && f.fault == FAULT_EFUSE);
    pwr_init(&f, now);
    in.efuse_fault = false;
    run(300);   CHECK(f.state == PWR_RUN);
    in.pwr_ok = false;                          // the other pin counts at once
    run(1);     CHECK(f.state == PWR_COOLDOWN && f.fault == FAULT_EFUSE);
}

static void test_weak_port(void) {
    pd_contract_t none = {0}, w100 = {true, 20000, 5000}, w15 = {true, 5000, 3000}, tiny = {true, 5000, 100};
    CHECK(typec_ma(0) == 500 && typec_ma(1 << 2) == 500 && typec_ma(2 << 2) == 1500 && typec_ma(3 << 2) == 3000);
    CHECK(typec_ma(0xFFFFFFF3) == 500);                         // other bits are ignored
    CHECK(led_budget_ma(none, 500, 0) + BOARD_MA <= 500 && led_budget_ma(none, 500, 0) > 0);
    CHECK(led_budget_ma(none, 1500, 0) == LED_MAX_MA && led_budget_ma(none, 3000, 0) == LED_MAX_MA);
    CHECK(led_budget_ma(w15, 500, 0) == LED_MAX_MA && led_budget_ma(w100, 500, 0) == LED_MAX_MA);
    CHECK(led_budget_ma(tiny, 3000, 0) == 0);
    rgb_t px[36];
    memset(px, 255, sizeof px);
    CHECK(led_limit(px, 36, LED_MA_PER_COLOUR, led_budget_ma(none, 500, 0)) + BOARD_MA <= 500);
    CHECK(led_limit(px, 36, LED_MA_PER_COLOUR, 0) == 0);        // dark until the charger is known
}

static void test_strip(void) {
    pd_contract_t none = {0}, w45 = {true, 20000, 2250}, w60 = {true, 20000, 3000}, w100 = {true, 20000, 5000};
    static rgb_t px[STRIP_LEDS_MAX];
    CHECK(strip_budget_ma(none, 500, 60, 25) == 0);             // basic USB: strip stays dark
    CHECK(strip_budget_ma(w100, 500, 0, 25) == 0);
    pd_contract_t src[] = {none, none, none, w45, w60, w100};
    uint32_t port[] = {500, 1500, 3000, 500, 500, 500};
    for (int i = 0; i < 6; i++)
        for (uint32_t n = 0; n <= STRIP_LEDS_MAX; n += 30) {
            memset(px, 255, sizeof px);
            uint32_t light = strip_budget_ma(src[i], port[i], n, 25), board = led_budget_ma(src[i], port[i], n);
            uint32_t strip = led_limit(px, n, STRIP_MA_PER_COLOUR, light) + n * STRIP_IDLE_MA, all = BOARD_MA + board + strip;
            CHECK(strip <= STRIP_MAX_MA && all <= 3000);
            if (!src[i].valid && board) CHECK(all <= port[i]);
        }
    CHECK(strip_budget_ma(w60, 500, 60, 25) == STRIP_MAX_MA - 60);
    CHECK(strip_budget_ma(w60, 500, 60, 85) < 730 && strip_budget_ma(w60, 500, 60, 85) > 700);
    CHECK(strip_budget_ma(w60, 500, 60, 100) == 0);
    CHECK(strip_budget_ma(w60, 500, 60, NAN) == 432);
    // Strip at its limit: amps and strip together stay inside the charger
    pd_contract_t c[] = {w45, w60, w100};
    for (int i = 0; i < 3; i++) {
        float rail = rail_5v_w(STRIP_MAX_MA), watts = (float)c[i].ma * 0.02f;
        CHECK(audio_budget_w(c[i], 20, rail) / AMP_EFFICIENCY + rail <= watts * CHARGER_USE + 0.01f);
        CHECK(amp_current_allowed(c[i], rail) * 20 + rail <= watts + 0.01f);
        CHECK(audio_budget_w(c[i], 20, rail) > 15);
    }
}

static void test_ntc(void) {
    // NCP15XH103F03RC: B is 3380 up to 50 C, 3434 up to 85 C, 3455 up to 100 C
    static const float t[] = {25, 50, 85, 100}, bk[] = {3380, 3380, 3434, 3455};
    for (int i = 0; i < 4; i++) {
        float k = 10 * expf(bk[i] * (1 / (t[i] + 273.15f) - 1 / 298.15f));
        CHECK(fabsf(ntc_celsius(k / (k + 10)) - t[i]) < 1.0f);
    }
    CHECK(isnan(ntc_celsius(0)) && isnan(ntc_celsius(1)));
}

static button_state_t bs;
static uint32_t bt;
static int got[4];
static void press(float share, uint32_t ms) {
    while (ms--) { got[buttons_step(&bs, share, bt++)]++; }
}
#define KEYS(d, u, m) (got[KEY_VOL_DOWN] == (d) && got[KEY_VOL_UP] == (u) && got[KEY_MUTE] == (m))
#define NEXT() (press(1, 100), memset(got, 0, sizeof got))
static void test_buttons(void) {
    // 1 % resistors at their worst, all four states
    for (int m = 0; m < 8; m++) {
        float a = m & 1 ? 10.1f : 9.9f, d = m & 2 ? 43.43f : 42.57f, u = m & 4 ? 10.1f : 9.9f, both = d * u / (d + u);
        CHECK(buttons_decode(1) == BTN_NONE && buttons_decode(d / (d + a)) == BTN_DOWN);
        CHECK(buttons_decode(u / (u + a)) == BTN_UP && buttons_decode(both / (both + a)) == BTN_BOTH);
    }
    const float DN = 0.811f, UP = 0.5f, BOTH = 0.448f;
    bt = 0xFFFFFF80u;                                           // timer wraps on the way
    press(1, 200); CHECK(KEYS(0, 0, 0));
    press(UP, 40);  press(1, 100); CHECK(KEYS(0, 1, 0)); NEXT();    // quick tap
    press(DN, 200); press(1, 100); CHECK(KEYS(1, 0, 0)); NEXT();    // normal press
    press(UP, 1500); CHECK(got[KEY_VOL_UP] >= 8 && got[KEY_VOL_UP] <= 10 && !got[KEY_VOL_DOWN]); NEXT();
    for (int i = 0; i < 30; i++) { press(UP, 3); press(1, 3); }     // bouncing contact
    CHECK(KEYS(0, 0, 0)); NEXT();
    press(0.95f, 1); press(DN, 2); press(0.6f, 1); press(UP, 200); press(0.7f, 1); press(0.85f, 1); press(1, 100);
    CHECK(KEYS(0, 1, 0)); NEXT();                               // passing through the levels on the way
    press(DN, 30); press(BOTH, 800); press(UP, 200); press(1, 100); CHECK(KEYS(0, 0, 1)); NEXT();   // mute only
    press(BOTH, 25); press(1, 100); CHECK(KEYS(0, 0, 1)); NEXT();
    press(BOTH, 100); press(DN, 100); press(BOTH, 100); press(1, 100); CHECK(KEYS(0, 0, 1)); NEXT();
    press(DN, 100); CHECK(KEYS(1, 0, 0));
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
    test_contract(); test_budget(); test_bass(); test_current(); test_limiter(); test_power(); test_weak_port(); test_strip(); test_ntc(); test_buttons(); test_leds(); test_amp(); test_mic();
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
