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

// Speaker power allowed for both channels together, in watts.
float audio_budget_w(pd_contract_t contract, float v20);

// 1.0 when cool, falling to 0.25 when hot. Unknown (NaN) counts as hot.
float temperature_derate(float celsius);

typedef struct {
    float total_w;       // both channels together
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
