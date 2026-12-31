// ioAmp60W firmware. Core 0: USB, sound, console. Core 1: power, amps, LEDs.
#include "hardware/clocks.h"
#include "hardware/watchdog.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "audio.h"
#include "board.h"
#include "console.h"
#include "control.h"
#include "settings.h"
#include "shared.h"
#include "usb_audio.h"

shared_t g = { .led_percent = 60, .strip_leds = STRIP_LEDS };

int main(void) {
    control_pins_safe();
    bool crashed = watchdog_enable_caused_reboot();
    set_sys_clock_pll(PLL_VCO_HZ, PLL_POSTDIV1, PLL_POSTDIV2);

    console_init();
    audio_init();               // the amps need BCLK and FSYNC before they start
    usb_init();
    multicore_launch_core1(control_core1);
    watchdog_enable(250, true); // resets the chip, which turns the amps off

    console_printf("\nioAmp60W firmware, built %s\n", __DATE__);
    if (crashed) console_printf("Restarted by the watchdog\n");
    console_printf("Type help for commands\n> ");

    uint32_t seen = 0, seen_ms = to_ms_since_boot(get_absolute_time());
    for (;;) {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        usb_poll(now);
        usb_keys_task();
        audio_task();
        console_task();
        if (g.beat1 != seen) { seen = g.beat1; seen_ms = now; }
        if (now - seen_ms < 250) watchdog_update();   // only while core 1 is alive too. It never needs over about 100 ms
    }
}
