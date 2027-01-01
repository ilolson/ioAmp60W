// Decides when the amps may run. No hardware access, tested in tests/.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PWR_WAIT_20V,    // everything off, waiting for a steady 20 V
    PWR_EFUSE,       // eFuse on, waiting for the amp supply
    PWR_AMP_INIT,    // amps out of reset, being set up
    PWR_RUN,
    PWR_COOLDOWN,    // off after a fault, will retry
    PWR_LOCKED,      // too many faults, needs the "reset" command or a power cycle
} pwr_state_t;

typedef enum { FAULT_NONE, FAULT_V20, FAULT_EFUSE, FAULT_EFUSE_TIMEOUT, FAULT_AMP_INIT, FAULT_AMP } pwr_fault_t;

typedef struct {
    uint32_t v20_mv;
    bool     pwr_ok;        // AMP_PWR_OK is high
    bool     efuse_fault;   // AMP_PWR_FLT_N is low
    int      amp_init;      // 0 = not finished, 1 = done, -1 = failed
    bool     amp_fault;     // an amp reported a fault
} pwr_in_t;

typedef struct {
    pwr_state_t state;
    pwr_fault_t fault;      // the last one
    uint32_t    since_ms;
    uint32_t    window_ms;
    unsigned    faults;     // in the current window
    bool        flt_low;    // the eFuse's fault pin
    uint32_t    flt_ms;     // and when it last changed
} pwr_fsm_t;

void pwr_init(pwr_fsm_t *f, uint32_t now_ms);
// Returns true when the state changed.
bool pwr_step(pwr_fsm_t *f, const pwr_in_t *in, uint32_t now_ms);

static inline bool pwr_efuse_on(const pwr_fsm_t *f) { return f->state >= PWR_EFUSE && f->state <= PWR_RUN; }
static inline bool pwr_amps_on(const pwr_fsm_t *f)  { return f->state == PWR_AMP_INIT || f->state == PWR_RUN; }
const char *pwr_state_name(pwr_state_t s);
const char *pwr_fault_name(pwr_fault_t s);
