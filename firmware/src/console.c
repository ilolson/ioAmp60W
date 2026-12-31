// Text console on J15 (115200 baud) and on the USB serial port. Both show the same.
#include "console.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "hardware/watchdog.h"
#include "pico/bootrom.h"
#include "pico/time.h"
#include "tusb.h"
#include "audio.h"
#include "board.h"
#include "power_fsm.h"
#include "settings.h"
#include "shared.h"
#include "usb_audio.h"

// Output waits here, so printing never holds up the sound. Oldest text is kept.
static char     buf[4096];
static uint32_t head, tail_uart, tail_usb;

void console_init(void) {
    uart_init(uart0, 115200);
    gpio_set_function(PICO_DEFAULT_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(PICO_DEFAULT_UART_RX_PIN, GPIO_FUNC_UART);
    gpio_pull_up(PICO_DEFAULT_UART_RX_PIN);      // J15 may be empty
}

static void put(char c) {
    if (!tud_cdc_connected()) tail_usb = head;   // nobody is reading the USB side
    uint32_t used = head - tail_uart, usb = head - tail_usb;
    if (used >= sizeof buf || usb >= sizeof buf) return;
    buf[head++ % sizeof buf] = c;
}
void console_printf(const char *fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    for (const char *p = line; *p; p++) {
        if (*p == '\n') put('\r');
        put(*p);
    }
}
#define P console_printf

static void status(void) {
    P("State:    %s%s\n", pwr_state_name(g.state), g.want_off ? " (turned off)" : "");
    P("Last fault: %s, %lu in the last minute\n", pwr_fault_name(g.fault), (unsigned long)g.fault_count);
    P("20 V rail: %.2f V\n", (double)g.v20_mv / 1000);
    if (g.pd_valid) P("Charger:  %.1f V, %.2f A\n", (double)g.pd_mv / 1000, (double)g.pd_ma / 1000);
    else if (g.pd_answers) P("Charger:  no USB PD contract, port offers 5 V %.1f A\n", (double)g.typec_ma / 1000);
    else P("Charger:  PD chip does not answer, assuming 5 V 0.5 A for the LEDs, %.0f W for the amps\n", (double)NO_CONTRACT_W);
    if (g.v20_mv < V20_OFF_MV) P("          Too low for the amps. Everything else works\n");
    P("Amps draw: %.2f A, peak %.2f A since the last status (LEDs not included)\n", (double)g.amp_a, (double)g.amp_a_max);
    if (g.isns_bad) P("          This reading is far too low for the speaker power. Power is limited until reset\n");
    g.clear_peak = true;
    P("Limits:   %.1f W total, %.1f W per speaker, limiter at %.1f dB\n",
      (double)g.budget_w, (double)g.channel_w, (double)audio_limiter_db());
    P("LEDs:     up to %lu mA\n", (unsigned long)g.led_max_ma);
    if (g.strip_leds) P("Strip:    %lu LEDs, about %lu mA now, up to %lu mA of light\n",
        (unsigned long)g.strip_leds, (unsigned long)g.strip_ma, (unsigned long)g.strip_max_ma);
    else P("Strip:    none\n");
    if (isnan(g.buck_temp)) P("5 V converter: temperature sensor does not answer\n");
    else P("5 V converter: %.0f C beside it\n", (double)g.buck_temp);
    P("Volume:   %.0f dB%s, USB audio %s, %lu late blocks\n", (double)audio_volume(), audio_muted() ? " (muted)" : "",
      !usb_cable() ? "unplugged" : g.streaming ? "playing" : "idle", (unsigned long)audio_underruns());
    for (int i = 0; i < 2; i++) {
        speaker_t s = audio_speaker(i);
        P("Amp %d:    ", i + 1);
        if (isnan(g.amp_temp[i])) P("off\n");
        else {
            P("%.0f C, %.1f V supply, %.2f V %.2f A %.2f W out", (double)g.amp_temp[i], (double)g.amp_pvdd[i],
              (double)s.volts_rms, (double)s.amps_rms, (double)s.watts);
            if (s.amps_rms > 0.1f) P(", about %.1f ohm", (double)(s.volts_rms / s.amps_rms));
            P("\n");
        }
        uint32_t f = g.amp_faults[i];
        if (f) P("  last amp fault bits: 0x%02lx (1 overcurrent, 2 too hot, 4 clock, 8 low 20 V, 16 internal supply, 32 memory)\n", (unsigned long)f);
    }
}

static void command(char *line) {
    char *arg = strchr(line, ' ');
    if (arg) *arg++ = 0;
    float v = arg ? strtof(arg, NULL) : 0;
    if (!strcmp(line, "status") || !strcmp(line, "s")) status();
    else if (!strcmp(line, "vol")) {
        if (arg) audio_set_volume(v);
        P("Volume %.0f dB\n", (double)audio_volume());
    }
    else if (!strcmp(line, "mute")) { audio_set_mute(!audio_muted()); P("Mute %s\n", audio_muted() ? "on" : "off"); }
    else if (!strcmp(line, "tone")) {
        float hz = arg && v >= 20 && v <= 20000 ? v : 440;
        audio_tone(hz, 2);
        P("%.0f Hz for 2 s at %.0f dB\n", (double)hz, (double)audio_volume());
    }
    else if (!strcmp(line, "led")) {
        if (arg && v >= 0 && v <= 100) g.led_percent = (uint32_t)v;
        P("LEDs %lu%%\n", (unsigned long)g.led_percent);
    }
    else if (!strcmp(line, "strip")) {
        if (arg && v >= 0 && v <= STRIP_LEDS_MAX) g.strip_leds = (uint32_t)v;
        P("Strip with %lu LEDs, until the next restart\n", (unsigned long)g.strip_leds);
    }
    else if (!strcmp(line, "off")) { g.want_off = true; P("Amps off\n"); }
    else if (!strcmp(line, "on")) { g.want_off = false; P("Amps on\n"); }
    else if (!strcmp(line, "reset")) { g.reset_faults = true; P("Faults cleared, starting again\n"); }
    else if (!strcmp(line, "bootsel")) {
        g.want_off = true;                      // let core 1 shut the amps down properly
        g.led_percent = 0;                      // LEDs keep their last colour, so make it black
        uint32_t until = to_ms_since_boot(get_absolute_time()) + 100;
        while ((int32_t)(to_ms_since_boot(get_absolute_time()) - until) < 0) { watchdog_update(); audio_task(); tud_task(); }
        rom_reset_usb_boot(0, 0);
    }
    else if (*line) P("Commands: status, vol -20, mute, tone 440, led 50, strip 60, off, on, reset, bootsel\n");
}

static void input(int port, char c) {
    static char line[2][64];
    static unsigned len[2];
    if (c == '\r' || c == '\n') {
        P("\n");
        line[port][len[port]] = 0;
        len[port] = 0;
        command(line[port]);
        P("> ");
    } else if (c == 8 || c == 127) {
        if (len[port]) { len[port]--; P("\b \b"); }
    } else if (c >= ' ' && len[port] < sizeof line[0] - 1) {
        line[port][len[port]++] = c;
        put(c);
    }
}

void console_task(void) {
    static uint32_t state = 99, fault_count;
    if (g.state != state) {
        state = g.state;
        P("\n[%s]\n", pwr_state_name(state));
        if (g.fault_count != fault_count) P("Fault: %s\n", pwr_fault_name(g.fault));
        fault_count = g.fault_count;
    }
    while (uart_is_readable(uart0)) input(0, uart_getc(uart0));
    while (tud_cdc_available()) {
        int32_t c = tud_cdc_read_char();
        if (c >= 0) input(1, (char)c);
    }
    while (tail_uart != head && uart_is_writable(uart0)) uart_putc_raw(uart0, buf[tail_uart++ % sizeof buf]);
    if (tud_cdc_connected()) {
        while (tail_usb != head && tud_cdc_write_available()) tud_cdc_write_char(buf[tail_usb++ % sizeof buf]);
        tud_cdc_write_flush();
    } else tail_usb = head;
}
