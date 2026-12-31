#include "limits.h"
#include <math.h>
#include "settings.h"

pd_contract_t pd_decode(uint32_t pdo, uint32_t rdo) {
    pd_contract_t c = {0};
    if (pdo == 0 || (rdo >> 28) == 0) return c;
    if ((pdo >> 30) != 0) return c;          // only fixed supplies: this board needs 20 V
    uint32_t offered = (pdo & 0x3ff) * 10;
    uint32_t agreed  = ((rdo >> 10) & 0x3ff) * 10;
    c.mv = ((pdo >> 10) & 0x3ff) * 50;
    c.ma = agreed && agreed < offered ? agreed : offered;
    c.valid = c.mv && c.ma;
    return c;
}

uint32_t typec_ma(uint32_t pd_status) {
    switch (pd_status >> 2 & 3) {            // CC Pullup, TPS25730A register 0x40
        case 2:  return 1500;
        case 3:  return 3000;
        default: return 500;
    }
}

static float led_light_ma(pd_contract_t c, uint32_t typec, uint32_t strip_leds) {
    float watts = c.valid ? (float)c.mv * (float)c.ma * 1e-6f : (float)typec * 5e-3f;
    return watts * CHARGER_USE * 200 - BOARD_MA - (float)(strip_leds * STRIP_IDLE_MA);   // 1 W is 200 mA at 5 V
}

uint32_t led_budget_ma(pd_contract_t c, uint32_t typec, uint32_t strip_leds) {
    float ma = led_light_ma(c, typec, strip_leds);
    return ma <= 0 ? 0 : ma < LED_MAX_MA ? (uint32_t)ma : LED_MAX_MA;
}

uint32_t strip_budget_ma(pd_contract_t c, uint32_t typec, uint32_t strip_leds, float t) {
    float ma = fminf(led_light_ma(c, typec, strip_leds) - LED_MAX_MA, STRIP_MAX_MA - (float)(strip_leds * STRIP_IDLE_MA));
    if (isnan(t)) ma *= 0.3f;                // sensor missing: stay careful
    else ma *= fminf(1, fmaxf(0, (STRIP_OFF_C - t) / (STRIP_OFF_C - STRIP_HOT_C)));
    return strip_leds && ma > 0 ? (uint32_t)ma : 0;
}

float ntc_celsius(float s) {
    if (!(s > 0.02f && s < 0.98f)) return NAN;
    // TH1: 10 k at 25 C, B = 3434 between 25 and 85 C, with 10 k to 3.3 V
    return 1 / (1 / 298.15f + logf(s / (1 - s)) / 3434) - 273.15f;
}

float rail_5v_w(uint32_t strip_ma) {
    return RAIL_5V_RESERVE_W + (float)strip_ma * 5e-3f / BUCK_EFFICIENCY;
}

float audio_budget_w(pd_contract_t c, float v20, float rail_w) {
    float input = c.valid ? (float)c.mv * (float)c.ma * 1e-6f : NO_CONTRACT_W;
    float amps  = input * CHARGER_USE - rail_w;
    float fuse  = EFUSE_MIN_A * v20;
    if (!(amps < fuse)) amps = fuse;
    float out = amps * AMP_EFFICIENCY;       // heat is limited per channel in limiter_step
    return out > 0 ? out : 0;
}

float amp_current_allowed(pd_contract_t c, float rail_w) {
    float total = c.valid ? (float)c.ma * 1e-3f : NO_CONTRACT_W / 20;
    float a = total - rail_w / 20;
    if (a > EFUSE_MIN_A) a = EFUSE_MIN_A;
    return a > 0 ? a : 0;
}

float current_trim(float trim, float amps, float allowed) {
    if (amps > allowed) trim *= fmaxf(0.8f, allowed / amps);   // down within a few ms
    else trim += (1 - trim) * 0.001f;                          // back up over about a second
    return fmaxf(trim, 0.1f);
}

bool current_plausible(float amps, float v20, float speaker_w) {
    return !(speaker_w > 5) || amps * v20 > speaker_w * 0.5f;   // really at least 1.1 times
}

float temperature_derate(float t) {
    if (t <= TEMP_START_C) return 1.0f;
    if (!(t < TEMP_END_C)) return 0.25f;     // also catches NaN
    return 1.0f - 0.75f * (t - TEMP_START_C) / (TEMP_END_C - TEMP_START_C);
}

void limiter_reset(limiter_t *l) {
    *l = (limiter_t){ .gain = 1.0f };
}

static float gain_for(float limit, float asked) {
    if (!(limit > 0)) return 0;
    return asked > limit ? sqrtf(limit / asked) : 1.0f;
}

float limiter_step(limiter_t *l, const float asked[2], power_limits_t lim, float dt) {
    // Deep bass draws its power in pulses of up to twice the average, too long for the
    // 940 uF to cover. At 0.5 ms the limiter follows the pulses and keeps the
    // charger and eFuse inside their limits (test_bass). Heat is slow: the long average takes 3 s.
    const float kf = dt / (0.0005f + dt), ks = dt / (3.0f + dt);
    for (int i = 0; i < 2; i++) {
        l->fast[i] += kf * (asked[i] - l->fast[i]);
        l->slow[i] += ks * (asked[i] - l->slow[i]);
    }
    float want = gain_for(lim.total_w, l->fast[0] + l->fast[1]);
    want = fminf(want, gain_for(lim.channel_w, l->slow[0]));
    want = fminf(want, gain_for(lim.channel_w, l->slow[1]));
    if (want < l->gain) l->gain = want;                       // down at once
    else l->gain += (want - l->gain) * dt / (0.4f + dt);      // back up slowly
    return l->gain;
}
