// Two volume buttons on one ADC pin. No hardware access, tested in tests/.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum { BTN_NONE, BTN_DOWN, BTN_UP, BTN_BOTH } buttons_t;
typedef enum { KEY_NOTHING, KEY_VOL_DOWN, KEY_VOL_UP, KEY_MUTE } vol_key_t;

typedef struct {
    buttons_t raw, held;
    uint32_t  raw_since, samples, next_repeat;
    bool      fired;        // this press already did something
    bool      wait_release; // after "both", nothing until all are let go
} button_state_t;

buttons_t buttons_decode(float share);     // share of 3.3 V on the pin
// Call about every millisecond. Returns a key once per step.
vol_key_t buttons_step(button_state_t *b, float share, uint32_t now_ms);
