// Power budget and loudness limiter. No hardware access, tested in tests/.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     valid;      // an explicit USB PD contract exists
    uint32_t mv;
    uint32_t ma;
} pd_contract_t;

// Decode the TPS25730A Active PDO and Active RDO registers (4 bytes each, little endian).
pd_contract_t pd_decode(uint32_t pdo, uint32_t rdo);

// What a USB-C port without a PD contract offers, in mA at 5 V, from the PD Status
// register. Anything unclear counts as basic USB, 500 mA.
uint32_t typec_ma(uint32_t pd_status);

// LED current allowed, so that a weak 5 V port is not overloaded. The LEDs on the board come
// first, up to LED_MAX_MA. The strip gets what is left, up to STRIP_MAX_MA, less when hot.
uint32_t led_budget_ma(pd_contract_t contract, uint32_t typec, uint32_t strip_leds);
uint32_t strip_budget_ma(pd_contract_t contract, uint32_t typec, uint32_t strip_leds, float buck_celsius);

// Temperature from the thermistor's share of 3.3 V. NaN if it is missing or shorted.
float ntc_celsius(float share);

// Input power to keep back for everything on 5 V, in watts.
float rail_5v_w(uint32_t strip_ma);

// Speaker power allowed for both channels together, in watts.
float audio_budget_w(pd_contract_t contract, float v20, float rail_w);

// Backstop using the measured amp current. Call every millisecond with the last
// result. Below 1.0 the budget is turned down because the amps draw more than allowed.
float amp_current_allowed(pd_contract_t contract, float rail_w);
float current_trim(float trim, float amps, float allowed);
// False if the measured current is far too low for the power the amps say they put out.
// Both values are averages over about 100 ms.
bool current_plausible(float amps, float v20, float speaker_w);

// 1.0 when cool, falling to 0.25 when hot. Unknown (NaN) counts as hot.
float temperature_derate(float celsius);

typedef struct {
    float total_w;       // both channels together, short term
    float channel_w;     // each channel, long term
} power_limits_t;

typedef struct {
    float fast[2];       // short average of the power asked for, W
    float slow[2];       // long average, W
    float gain;
} limiter_t;

void  limiter_reset(limiter_t *l);
// Call once per audio block with the power each channel would make without
// limiting. Returns the gain (0..1) to reach by the end of this block.
float limiter_step(limiter_t *l, const float asked_w[2], power_limits_t lim, float block_s);
