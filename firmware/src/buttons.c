#include "buttons.h"

#define DEBOUNCE_MS  20
#define MIN_SAMPLES  5
#define CHORD_MS     60     // time to get the second finger down for mute
#define REPEAT_AFTER 500
#define REPEAT_EVERY 120

// 10 k to 3.3 V. Down = 43 k to ground, up = 10 k, both = 8.1 k.
// The shares are 1.00, 0.81, 0.50 and 0.45. Each border is halfway between two of them.
buttons_t buttons_decode(float s) {
    return s > 0.905f ? BTN_NONE : s > 0.656f ? BTN_DOWN : s > 0.474f ? BTN_UP : BTN_BOTH;
}

static vol_key_t key_for(buttons_t b) { return b == BTN_DOWN ? KEY_VOL_DOWN : KEY_VOL_UP; }

vol_key_t buttons_step(button_state_t *b, float share, uint32_t now) {
    buttons_t raw = buttons_decode(share);
    if (raw != b->raw) { b->raw = raw; b->raw_since = now; b->samples = 0; }
    b->samples++;
    uint32_t steady = now - b->raw_since;
    bool settled = steady >= DEBOUNCE_MS && b->samples >= MIN_SAMPLES;

    if (settled && raw != b->held) {
        buttons_t was = b->held;
        b->held = raw;
        if (raw == BTN_NONE) {
            bool tap = !b->fired && !b->wait_release;    // let go before CHORD_MS
            b->fired = b->wait_release = false;
            return tap ? key_for(was) : KEY_NOTHING;
        }
        if (raw == BTN_BOTH) {
            bool first = !b->wait_release;
            b->wait_release = true;
            return first ? KEY_MUTE : KEY_NOTHING;
        }
        b->fired = false;
    }
    if (!settled || b->held == BTN_NONE || b->wait_release) return KEY_NOTHING;
    if (!b->fired && steady >= CHORD_MS) {
        b->fired = true;
        b->next_repeat = now + REPEAT_AFTER;
        return key_for(b->held);
    }
    if (b->fired && (int32_t)(now - b->next_repeat) >= 0) {
        b->next_repeat = now + REPEAT_EVERY;
        return key_for(b->held);
    }
    return KEY_NOTHING;
}
