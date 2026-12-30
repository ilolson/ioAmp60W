// TAS2780 speaker amp driver. Page numbers in the .c file are PDF pages of TI's SLOSE75B.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Supplied by the caller, so the register sequence can be tested on a PC.
typedef struct {
    bool (*write)(uint8_t addr, uint8_t reg, uint8_t value);
    bool (*read)(uint8_t addr, uint8_t reg, uint8_t *value);
    void (*delay_ms)(uint32_t ms);
} amp_bus_t;

typedef struct {
    float   pvdd_v, temp_c;
    uint8_t mode;             // 0 = playing, 2 = shut down
    uint8_t faults;           // AMP_FAULT_ bits
} amp_status_t;

enum {
    AMP_FAULT_OVERCURRENT = 1, AMP_FAULT_OVERTEMP = 2, AMP_FAULT_CLOCK = 4,
    AMP_FAULT_PVDD_LOW = 8, AMP_FAULT_INTERNAL_SUPPLY = 16, AMP_FAULT_OTP = 32,
};

// slot 0 = left amp, 1 = right amp. Leaves the amp set up but silent.
// Audio clocks must already be running before tas2780_play(true) (p.31).
bool tas2780_setup(const amp_bus_t *bus, uint8_t addr, unsigned slot);
bool tas2780_play(const amp_bus_t *bus, uint8_t addr, bool on);
bool tas2780_status(const amp_bus_t *bus, uint8_t addr, amp_status_t *out);
bool tas2780_clear_faults(const amp_bus_t *bus, uint8_t addr);

#define TAS2780_FULL_SCALE_VPK 15.87f  // 21 dBV sine at 0 dBFS (p.6, p.39)
#define TAS2780_VSENSE_VPK     16.0f   // (p.8)
#define TAS2780_ISENSE_APK     5.0f    // (p.8)
