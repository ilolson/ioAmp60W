// The two cores share only this. Core 0: USB, audio, console. Core 1: power, amps, LEDs.
// Each field is one aligned word with one writer, so no locks are needed.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    // written by core 1
    volatile uint32_t beat1;
    volatile bool     amps_playing;      // sound may be sent
    volatile uint32_t state, fault, fault_count;
    volatile uint32_t v20_mv;
    volatile bool     pd_answers, pd_valid;
    volatile uint32_t pd_mv, pd_ma;
    volatile uint32_t typec_ma;          // offered at 5 V without a contract
    volatile uint32_t led_max_ma;        // 0 until the charger has been checked
    volatile uint32_t strip_max_ma;      // the same for the LED strip
    volatile uint32_t strip_ma;          // worked out from the picture, not measured
    volatile float    buck_temp;         // beside the 5 V converter, NAN if the sensor is missing
    volatile uint32_t keys[4];           // volume key presses so far, by vol_key_t
    volatile float    budget_w, channel_w;
    volatile float    amp_a, amp_a_max;  // eFuse current in A, and its peak since the last "status"
    volatile bool     isns_bad;          // current reading does not fit, until "reset"
    volatile float    amp_temp[2], amp_pvdd[2];
    volatile uint32_t amp_faults[2];     // from the last problem
    // written by core 0
    volatile uint32_t beat0;
    volatile bool     reset_faults;      // core 1 clears it
    volatile bool     want_off;          // "off" command
    volatile bool     clear_peak;        // core 1 clears it
    volatile bool     streaming;
    volatile float    level[2];          // 0..1 peak, for the LED meter
    volatile uint32_t led_percent;
    volatile uint32_t strip_leds;
} shared_t;

extern shared_t g;
