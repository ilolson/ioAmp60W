#include "power_fsm.h"
#include "settings.h"

#define SETTLE_MS        200    // 20 V must be steady this long
#define EFUSE_TIMEOUT_MS 1000   // charging 940 uF takes 50 to 300 ms
#define INIT_TIMEOUT_MS  500
#define EFUSE_FAULT_MS   50     // shorter is only current flowing back from C40 and C41 (tps25947.pdf p.38)
#define COOLDOWN_MS      2000   // the amps need 1.5 s after overcurrent or overheating
#define FAULT_WINDOW_MS  60000
#define MAX_FAULTS       5

static void enter(pwr_fsm_t *f, pwr_state_t s, uint32_t now) { f->state = s; f->since_ms = now; }

void pwr_init(pwr_fsm_t *f, uint32_t now) {
    *f = (pwr_fsm_t){ .state = PWR_WAIT_20V, .since_ms = now, .window_ms = now };
}

static void fail(pwr_fsm_t *f, pwr_fault_t why, uint32_t now) {
    f->fault = why;
    if (now - f->window_ms > FAULT_WINDOW_MS) { f->window_ms = now; f->faults = 0; }
    f->faults++;
    enter(f, f->faults >= MAX_FAULTS ? PWR_LOCKED : PWR_COOLDOWN, now);
}

bool pwr_step(pwr_fsm_t *f, const pwr_in_t *in, uint32_t now) {
    pwr_state_t before = f->state;
    uint32_t t = now - f->since_ms;
    if (in->efuse_fault != f->flt_low) { f->flt_low = in->efuse_fault; f->flt_ms = now; }
    bool efuse_fault = f->flt_low && now - f->flt_ms >= EFUSE_FAULT_MS;

    // Losing the charger is normal, not a fault: go back and wait.
    if (pwr_efuse_on(f) && (in->v20_mv < V20_OFF_MV || in->v20_mv > V20_MAX_MV)) {
        f->fault = FAULT_V20;
        enter(f, PWR_WAIT_20V, now);
        return true;
    }
    switch (f->state) {
    case PWR_WAIT_20V:
        if (in->v20_mv < V20_ON_MV || in->v20_mv > V20_MAX_MV) f->since_ms = now;
        else if (t >= SETTLE_MS) enter(f, PWR_EFUSE, now);
        break;
    case PWR_EFUSE:
        if (in->pwr_ok && !efuse_fault) enter(f, PWR_AMP_INIT, now);
        else if (t >= EFUSE_TIMEOUT_MS) fail(f, efuse_fault ? FAULT_EFUSE : FAULT_EFUSE_TIMEOUT, now);
        break;
    case PWR_AMP_INIT:
        if (!in->pwr_ok || efuse_fault) fail(f, FAULT_EFUSE, now);
        else if (in->amp_init > 0) enter(f, PWR_RUN, now);
        else if (in->amp_init < 0 || t >= INIT_TIMEOUT_MS) fail(f, FAULT_AMP_INIT, now);
        break;
    case PWR_RUN:
        if (!in->pwr_ok || efuse_fault) fail(f, FAULT_EFUSE, now);
        else if (in->amp_fault) fail(f, FAULT_AMP, now);
        break;
    case PWR_COOLDOWN:
        if (t >= COOLDOWN_MS) enter(f, PWR_WAIT_20V, now);
        break;
    case PWR_LOCKED:
        break;
    }
    return f->state != before;
}

const char *pwr_state_name(pwr_state_t s) {
    static const char *const n[] = { "waiting for 20 V", "amp supply starting", "setting up amps", "running", "retrying after fault", "locked after faults" };
    return n[s];
}
const char *pwr_fault_name(pwr_fault_t s) {
    static const char *const n[] = { "none", "20 V lost or out of range", "eFuse fault", "amp supply did not start", "amp did not answer", "amp fault" };
    return n[s];
}
