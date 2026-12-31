// Core 1: 20 V supply, eFuse, both amps, charger contract, temperatures, LEDs.
#include "control.h"
#include <math.h>
#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"
#include "audio.h"
#include "board.h"
#include "buttons.h"
#include "leds.h"
#include "limits.h"
#include "power_fsm.h"
#include "settings.h"
#include "shared.h"
#include "tas2780.h"

#define AMP_I2C i2c0
#define PD_I2C  i2c1

static const uint8_t AMP_ADDR[2] = { AMP1_ADDR, AMP2_ADDR };
static const uint8_t AMP_SDZ[2]  = { PIN_AMP1_SDZ, PIN_AMP2_SDZ };

static bool amp_write(uint8_t a, uint8_t reg, uint8_t v) {
    uint8_t m[2] = { reg, v };
    return i2c_write_timeout_us(AMP_I2C, a, m, 2, false, 2000) == 2;
}
static bool amp_read(uint8_t a, uint8_t reg, uint8_t *v) {
    return i2c_write_timeout_us(AMP_I2C, a, &reg, 1, true, 2000) == 1 &&
           i2c_read_timeout_us(AMP_I2C, a, v, 1, false, 2000) == 1;
}
static const amp_bus_t BUS = { amp_write, amp_read, sleep_ms };

void control_pins_safe(void) {
    static const uint8_t low[] = { PIN_AMP1_SDZ, PIN_AMP2_SDZ, PIN_AMP_PWR_EN };
    for (unsigned i = 0; i < sizeof low; i++) {
        gpio_init(low[i]);            // output value starts at 0
        gpio_set_dir(low[i], GPIO_OUT);
    }
}

static float read_volts(uint pin) {
    uint32_t sum = 0;
    adc_select_input(pin - 26);
    for (int i = 0; i < 16; i++) sum += adc_read();
    return (float)sum * (3.3f / (16 * 4096));
}

// The PD controller sends a byte count first, then the data. It may hold the clock low.
static bool pd_read32(uint8_t reg, uint32_t *out) {
    uint8_t b[5];
    if (i2c_write_timeout_us(PD_I2C, PD_ADDR, &reg, 1, true, 5000) != 1) return false;
    if (i2c_read_timeout_us(PD_I2C, PD_ADDR, b, 5, false, 5000) != 5) return false;
    if (b[0] < 4 || b[0] == 0xFF) return false;
    *out = (uint32_t)b[1] | (uint32_t)b[2] << 8 | (uint32_t)b[3] << 16 | (uint32_t)b[4] << 24;
    return true;
}

static void amps_off(void) {
    g.amps_playing = false;
    if (gpio_get(PIN_AMP1_SDZ) || gpio_get(PIN_AMP2_SDZ)) {
        if (gpio_get(PIN_AMP_PWR_OK)) {
            sleep_ms(5);              // audio stops within a few ms
            for (int i = 0; i < 2; i++) tas2780_play(&BUS, AMP_ADDR[i], false);
            sleep_ms(10);             // software shutdown first, then SDZ (p.87)
        }
        gpio_put(PIN_AMP1_SDZ, 0);
        gpio_put(PIN_AMP2_SDZ, 0);
        sleep_ms(7);                  // the amps take up to 6 ms to obey SDZ (p.40)
    }
    for (int i = 0; i < 2; i++) g.amp_temp[i] = g.amp_pvdd[i] = NAN;
}

static bool amps_start(void) {
    for (int i = 0; i < 2; i++) gpio_put(AMP_SDZ[i], 1);
    sleep_ms(5);                      // at least 1 ms before I2C (p.87)
    for (int i = 0; i < 2; i++)
        if (!tas2780_setup(&BUS, AMP_ADDR[i], (unsigned)i)) return false;
    for (int i = 0; i < 2; i++)
        if (!tas2780_play(&BUS, AMP_ADDR[i], true)) return false;
    sleep_ms(20);
    // Anything latched while starting is cleared once. If it comes back, it is real.
    for (int i = 0; i < 2; i++) {
        amp_status_t s;
        if (!tas2780_clear_faults(&BUS, AMP_ADDR[i])) return false;
        sleep_ms(2);
        if (!tas2780_status(&BUS, AMP_ADDR[i], &s)) return false;
        g.amp_faults[i] = s.faults;
        if (s.faults || s.mode != 0) return false;
    }
    return true;
}

// Returns false if an amp has a fault or stopped answering.
static bool amps_check(void) {
    static unsigned missed;
    for (int i = 0; i < 2; i++) {
        amp_status_t s;
        if (!tas2780_status(&BUS, AMP_ADDR[i], &s)) return ++missed < 3;
        g.amp_temp[i] = s.temp_c;
        g.amp_pvdd[i] = s.pvdd_v;
        if (s.faults || s.mode != 0) { g.amp_faults[i] = s.faults; missed = 0; return false; }
    }
    missed = 0;
    return true;
}

static pd_contract_t contract;
static float trim = 1;

static void update_limits(void) {
    uint32_t pdo = 0, rdo = 0;
    g.pd_answers = pd_read32(0x34, &pdo) && pd_read32(0x35, &rdo);
    pd_contract_t c = g.pd_answers ? pd_decode(pdo, rdo) : (pd_contract_t){0};
    contract = c;
    g.pd_valid = c.valid; g.pd_mv = c.mv; g.pd_ma = c.ma;
    uint32_t status = 0;
    g.typec_ma   = typec_ma(g.pd_answers && pd_read32(0x40, &status) ? status : 0);
    uint32_t strip = g.strip_leds;
    g.buck_temp  = ntc_celsius(read_volts(PIN_BUCK_TEMP) / 3.3f);
    g.led_max_ma = led_budget_ma(c, g.typec_ma, strip);
    g.strip_max_ma = strip_budget_ma(c, g.typec_ma, strip, g.buck_temp);
    float k = fminf(temperature_derate(g.amp_temp[0]), temperature_derate(g.amp_temp[1]));
    g.channel_w = AMP_CONTINUOUS_W * k;
}

void control_core1(void) {
    adc_init();
    adc_gpio_init(PIN_V20_SENSE);
    adc_gpio_init(PIN_AMP_ISNS);
    adc_gpio_init(PIN_BUCK_TEMP);
    adc_gpio_init(PIN_BTN_ADC);
    i2c_init(AMP_I2C, 400000);
    i2c_init(PD_I2C, 100000);
    static const uint8_t i2c_pins[] = { PIN_AMP_SDA, PIN_AMP_SCL, PIN_PD_SDA, PIN_PD_SCL };
    for (unsigned i = 0; i < 4; i++) gpio_set_function(i2c_pins[i], GPIO_FUNC_I2C);  // pull-ups are on the board
    static const uint8_t inputs[] = { PIN_AMP_PWR_OK, PIN_AMP_PWR_FLT_N, PIN_AMP_IRQ_N };
    for (unsigned i = 0; i < 3; i++) gpio_init(inputs[i]);
    leds_init();
    amps_off();

    pwr_fsm_t fsm;
    pwr_init(&fsm, to_ms_since_boot(get_absolute_time()));
    uint32_t next_limits = 0, next_check = 0, next_leds = 0;
    int init_result = 0;
    bool amp_fault = false;
    button_state_t buttons = {0};
    float strip_ma = 0, amp_avg = 0;
    uint32_t isns_ok_ms = 0;

    for (;;) {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        g.beat1++;
        g.v20_mv = (uint32_t)(read_volts(PIN_V20_SENSE) * 1000 * V20_DIVIDER);
        g.amp_a = read_volts(PIN_AMP_ISNS) / AMP_ISNS_V_PER_A;
        if (g.clear_peak) { g.amp_a_max = 0; g.clear_peak = false; }
        g.amp_a_max = fmaxf(g.amp_a_max, g.amp_a);
        // Power the strip uses comes off what the amps may use. It is given back over
        // about 2 s, so the volume does not move with every flicker.
        strip_ma = fmaxf((float)g.strip_ma, strip_ma - strip_ma * 0.0005f);
        float rail = rail_5v_w((uint32_t)strip_ma);
        trim = current_trim(trim, g.amp_a, amp_current_allowed(contract, rail));
        float budget = audio_budget_w(contract, (float)g.v20_mv / 1000.0f, rail) * trim;
        // A dead current sensor reads low, which would switch the check above off unnoticed
        amp_avg += (g.amp_a - amp_avg) * 0.01f;
        if (current_plausible(amp_avg, (float)g.v20_mv / 1000.0f, audio_speaker(0).watts + audio_speaker(1).watts)) isns_ok_ms = now;
        else if (now - isns_ok_ms > 500) g.isns_bad = true;
        g.budget_w = g.isns_bad ? fminf(budget, ISNS_LOST_W) : budget;
        vol_key_t key = buttons_step(&buttons, read_volts(PIN_BTN_ADC) / 3.3f, now);
        if (key != KEY_NOTHING) g.keys[key]++;

        if (g.reset_faults) {
            pwr_init(&fsm, now);
            g.isns_bad = false;
            isns_ok_ms = now;
            g.reset_faults = false;
        }
        pwr_in_t in = {
            .v20_mv = g.want_off ? 0 : g.v20_mv,
            .pwr_ok = gpio_get(PIN_AMP_PWR_OK),
            .efuse_fault = !gpio_get(PIN_AMP_PWR_FLT_N),
            .amp_init = init_result,
            .amp_fault = amp_fault,
        };
        pwr_step(&fsm, &in, now);
        if (!pwr_amps_on(&fsm)) amps_off();
        gpio_put(PIN_AMP_PWR_EN, pwr_efuse_on(&fsm));
        g.state = fsm.state; g.fault = fsm.fault; g.fault_count = fsm.faults;

        if (fsm.state == PWR_AMP_INIT) {
            if (init_result == 0) init_result = amps_start() ? 1 : -1;
        } else {
            init_result = 0;
        }
        if (fsm.state != PWR_RUN) amp_fault = false;
        else if ((int32_t)(now - next_check) >= 0 || !gpio_get(PIN_AMP_IRQ_N)) {
            next_check = now + 50;
            amp_fault = !amps_check();
        }
        if ((int32_t)(now - next_limits) >= 0) { next_limits = now + 250; update_limits(); }
        g.amps_playing = fsm.state == PWR_RUN && !amp_fault;
        if ((int32_t)(now - next_leds) >= 0) { next_leds = now + 33; leds_task(now); }
        sleep_ms(1);
    }
}
