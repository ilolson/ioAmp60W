#include "tas2780.h"
#include <stddef.h>

typedef struct { uint8_t reg, val; } rv_t;

static bool send(const amp_bus_t *b, uint8_t a, const rv_t *s, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (!b->write(a, s[i].reg, s[i].val)) return false;
    return true;
}
#define SEND(...) do { static const rv_t s_[] = { __VA_ARGS__ }; \
        if (!send(b, a, s_, sizeof s_ / sizeof s_[0])) return false; } while (0)

#define MODE_PLAY 0x80   // PVDD monitored, current and voltage sense on
#define MODE_OFF  0x82   // same, software shutdown

bool tas2780_setup(const amp_bus_t *b, uint8_t a, unsigned slot) {
    // Reset sequence, exactly as printed (p.84)
    SEND({0x00, 0x01}, {0x37, 0x3A}, {0x00, 0xFD}, {0x0D, 0x0D}, {0x06, 0xC1},
         {0x00, 0x01}, {0x19, 0xC0}, {0x00, 0xFD}, {0x0D, 0x0D}, {0x06, 0xD5},
         {0x00, 0x00}, {0x7F, 0x00}, {0x01, 0x01});
    b->delay_ms(2);
    SEND({0x00, 0x01}, {0x37, 0x3A}, {0x00, 0xFD}, {0x0D, 0x0D}, {0x06, 0xC1}, {0x06, 0xD5});

    // PWR_MODE2: PVDD is the only supply, VBAT1S is made inside the amp (p.85)
    SEND({0x00, 0x01}, {0x17, 0xC0}, {0x19, 0x00}, {0x21, 0x00}, {0x35, 0x74},
         {0x00, 0xFD}, {0x0D, 0x0D}, {0x3E, 0x4A}, {0x0D, 0x00},
         {0x00, 0x00}, {0x03, 0xE8}, {0x04, 0xA1});

    SEND({0x71, 0x11},    // stop below 7.5 V on PVDD; TI wants more than 7.3 V (p.70, p.87)
         {0x05, 0x49},    // thermal foldback on, 115 C default threshold (p.40, p.76)
         {0x08, 0x08},    // frame starts on FSYNC rising, sample rate detected (p.41)
         {0x09, 0x02},    // first bit one clock after FSYNC, sampled on BCLK rising (p.41)
         {0x0A, 0x1E},    // one slot, 32-bit words in 32-bit slots (p.41, p.42)
         {0x15, 0x08},    // ICC pin off, gain alignment is not used (p.44)
         {0x38, 0x43},    // weak pull-down on ICC so it does not float (p.58)
         {0x41, 0x3F},    // IRQ: leave out brown-out notices (p.60)
         {0x02, MODE_OFF});

    const rv_t mine[] = {
        {0x0C, (uint8_t)(slot << 4 | slot)},          // audio slot (p.42)
        {0x0D, (uint8_t)(slot == 0 ? 0x33 : 0x13)},   // Hi-Z when unused, one bus keeper (p.42)
        {0x0E, (uint8_t)(0x40 | (slot * 4 + 2))},     // voltage sense, 8-bit slots (p.42)
        {0x0F, (uint8_t)(0x40 | (slot * 4))},         // current sense (p.43)
        {0x5C, 0x1D},                                 // clear old faults (p.66)
    };
    if (!send(b, a, mine, sizeof mine / sizeof mine[0])) return false;
    for (uint8_t r = 0x3D; r <= 0x45; r++) {          // SDOUT_HIZ: never drive unused slots (p.71)
        if (r == 0x3D && !b->write(a, 0x00, 0x01)) return false;
        if (!b->write(a, r, 0x00)) return false;
    }
    if (!b->write(a, 0x00, 0x00)) return false;

    // Read back what matters most. A wrong mode here could damage the amp.
    static const rv_t check[] = { {0x03, 0xE8}, {0x04, 0xA1}, {0x71, 0x11}, {0x0A, 0x1E} };
    for (size_t i = 0; i < sizeof check / sizeof check[0]; i++) {
        uint8_t v;
        if (!b->read(a, check[i].reg, &v) || v != check[i].val) return false;
    }
    return true;
}

bool tas2780_play(const amp_bus_t *b, uint8_t a, bool on) {
    return b->write(a, 0x02, on ? MODE_PLAY : MODE_OFF);
}

bool tas2780_clear_faults(const amp_bus_t *b, uint8_t a) { return b->write(a, 0x5C, 0x1D); }

bool tas2780_status(const amp_bus_t *b, uint8_t a, amp_status_t *s) {
    uint8_t l0, l1, l10, l2, l3, hi, lo, t, m;
    if (!b->read(a, 0x02, &m) || !b->read(a, 0x49, &l0) || !b->read(a, 0x4A, &l1) ||
        !b->read(a, 0x4B, &l10) || !b->read(a, 0x4F, &l2) || !b->read(a, 0x50, &l3) ||
        !b->read(a, 0x54, &hi) || !b->read(a, 0x55, &lo) || !b->read(a, 0x56, &t)) return false;
    s->mode   = m & 7;
    s->pvdd_v = (float)(hi << 4 | lo >> 4) / 64.0f;   // (p.65)
    s->temp_c = (float)t - 95.0f;
    s->faults = 0;
    if (l0 & 0x02) s->faults |= AMP_FAULT_OVERCURRENT;
    if ((l0 & 0x01) || (l3 & 0x80)) s->faults |= AMP_FAULT_OVERTEMP;
    if ((l0 & 0x04) || (l10 & 0x80)) s->faults |= AMP_FAULT_CLOCK;
    if (l2 & 0x01) s->faults |= AMP_FAULT_PVDD_LOW;
    if ((l10 & 0x20) || (l2 & 0x0E)) s->faults |= AMP_FAULT_INTERNAL_SUPPLY;
    if (l1 & 0x40) s->faults |= AMP_FAULT_OTP;
    return true;
}
