// USB sound card. The computer adjusts its speed to this board, using the
// feedback endpoint, which reports how full the receive buffer is.
#include "usb_audio.h"
#include "hardware/gpio.h"
#include "tusb.h"
#include "audio.h"
#include "board.h"
#include "buttons.h"
#include "settings.h"
#include "shared.h"
#include "usb_host_guess.h"

static uint8_t bytes;            // per sample, 0 = the computer is not playing
static bool    filled, mic_on, cable, connected;

void usb_init(void) {
    gpio_init(PIN_VBUS_DET);
    gpio_disable_pulls(PIN_VBUS_DET);  // the chip's own pull-down would lower what R75 and R76 give
    tusb_init();
    tud_disconnect();            // until VBUS_DET shows a cable
}

void usb_poll(uint32_t now) {
    static uint32_t since;
    if (gpio_get(PIN_VBUS_DET) == cable) since = now;
    else if (now - since >= 50) { cable = !cable; since = now; }
    if (cable != connected) {
        connected = cable;
        if (cable) tud_connect();
        else { tud_disconnect(); bytes = 0; mic_on = false; }
    }
    tud_task();
}
bool usb_cable(void) { return cable; }
bool usb_mic_open(void) { return mic_on; }
void usb_mic_write(const int16_t *pcm, unsigned n) { tud_audio_write(pcm, (uint16_t)(n * 2)); }

bool usb_audio_read(float (*out)[2], unsigned frames) {
    static uint8_t raw[BLOCK_FRAMES * 2 * 3];
    unsigned need = frames * 2 * bytes, have = bytes ? tud_audio_available() : 0;
    if (!filled && bytes && have >= CFG_TUD_AUDIO_FUNC_1_EP_OUT_SW_BUF_SZ / 2) filled = true;
    if (have < need || !bytes) filled = false;
    if (!filled || tud_audio_read(raw, (uint16_t)need) != need) {
        for (unsigned i = 0; i < frames; i++) out[i][0] = out[i][1] = 0;
        return false;
    }
    const uint8_t *p = raw;
    for (unsigned i = 0; i < frames; i++)
        for (int c = 0; c < 2; c++, p += bytes) {
            uint32_t v = bytes == 2 ? (uint32_t)p[0] << 16 | (uint32_t)p[1] << 24
                                    : (uint32_t)p[0] << 8 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 24;
            out[i][c] = (float)(int32_t)v * (1.0f / 2147483648.0f);
        }
    return true;
}

// With a computer the buttons act as its volume keys, and it then sets the volume here.
// Without one they change the volume directly.
void usb_keys_task(void) {
    static uint32_t done[4];
    static bool down;
    static const uint16_t code[4] = { 0, HID_USAGE_CONSUMER_VOLUME_DECREMENT, HID_USAGE_CONSUMER_VOLUME_INCREMENT, HID_USAGE_CONSUMER_MUTE };
    bool computer = cable && tud_mounted();            // TinyUSB takes an unplugged cable for sleep
    if (!computer) down = false;
    else if (tud_suspended()) {                        // asleep: forget the presses
        for (int k = KEY_VOL_DOWN; k <= KEY_MUTE; k++) done[k] = g.keys[k];
        return;
    }
    else if (!tud_hid_ready()) return;                 // the last report has not been collected yet
    else if (down) { uint16_t none = 0; if (tud_hid_report(0, &none, 2)) down = false; return; }
    for (int k = KEY_VOL_DOWN; k <= KEY_MUTE; k++) {
        if (done[k] == g.keys[k]) continue;
        if (computer) { if (!tud_hid_report(0, &code[k], 2)) return; down = true; }
        else if (k == KEY_MUTE) audio_set_mute(!audio_muted());
        else audio_set_volume(audio_volume() + (k == KEY_VOL_UP ? BUTTON_STEP_DB : -BUTTON_STEP_DB));
        done[k]++;
        return;
    }
}
uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t id, hid_report_type_t type, uint8_t *buf, uint16_t len) {
    (void)itf; (void)id; (void)type; (void)buf; (void)len;
    return 0;
}
void tud_hid_set_report_cb(uint8_t itf, uint8_t id, hid_report_type_t type, uint8_t const *buf, uint16_t len) {
    (void)itf; (void)id; (void)type; (void)buf; (void)len;
}

static bool set_stream(tusb_control_request_t const *r, bool closing) {
    uint8_t itf = tu_u16_low(r->wIndex), alt = tu_u16_low(r->wValue);
    if (itf == ITF_SPEAKER) { bytes = closing || alt == 0 ? 0 : (uint8_t)(alt + 1); filled = false; }
    if (itf == ITF_MIC) mic_on = !closing && alt == 1;
    return true;
}
bool tud_audio_set_itf_cb(uint8_t port, tusb_control_request_t const *r) { (void)port; return set_stream(r, false); }
bool tud_audio_set_itf_close_EP_cb(uint8_t port, tusb_control_request_t const *r) { (void)port; return set_stream(r, true); }

void tud_audio_feedback_params_cb(uint8_t func, uint8_t alt, audio_feedback_params_t *p) {
    (void)func; (void)alt;
    p->method = AUDIO_FEEDBACK_METHOD_FIFO_COUNT;
    p->sample_freq = USB_RATE;
}
bool tud_audio_feedback_format_correction_cb(uint8_t func) {
    (void)func;
    return quirk_os_guessing_get() == QUIRK_OS_GUESSING_OSX;
}

#define REPLY(x) tud_audio_buffer_and_schedule_control_xfer(port, r, &(x), sizeof(x))

bool tud_audio_get_req_entity_cb(uint8_t port, tusb_control_request_t const *r) {
    audio_control_request_t const *a = (audio_control_request_t const *)r;
    bool cur = a->bRequest == AUDIO_CS_REQ_CUR, range = a->bRequest == AUDIO_CS_REQ_RANGE;
    if (a->bEntityID == ID_CLOCK && a->bControlSelector == AUDIO_CS_CTRL_SAM_FREQ) {
        if (cur) { audio_control_cur_4_t v = { .bCur = USB_RATE }; return REPLY(v); }
        if (range) {
            audio_control_range_4_n_t(1) v = { .wNumSubRanges = 1, .subrange[0] = { USB_RATE, USB_RATE, 0 } };
            return REPLY(v);
        }
    }
    if (a->bEntityID == ID_CLOCK && a->bControlSelector == AUDIO_CS_CTRL_CLK_VALID && cur) {
        audio_control_cur_1_t v = { .bCur = 1 };
        return REPLY(v);
    }
    if (a->bEntityID == ID_VOLUME && a->bControlSelector == AUDIO_FU_CTRL_MUTE && cur) {
        audio_control_cur_1_t v = { .bCur = audio_muted() };
        return REPLY(v);
    }
    if (a->bEntityID == ID_VOLUME && a->bControlSelector == AUDIO_FU_CTRL_VOLUME) {
        if (cur) { audio_control_cur_2_t v = { .bCur = (int16_t)(audio_volume() * 256) }; return REPLY(v); }
        if (range) {
            audio_control_range_2_n_t(1) v = { .wNumSubRanges = 1, .subrange[0] = { MIN_VOLUME_DB * 256, 0, 256 } };
            return REPLY(v);
        }
    }
    return false;
}

bool tud_audio_set_req_entity_cb(uint8_t port, tusb_control_request_t const *r, uint8_t *buf) {
    (void)port;
    audio_control_request_t const *a = (audio_control_request_t const *)r;
    if (a->bRequest != AUDIO_CS_REQ_CUR || a->bEntityID != ID_VOLUME) return false;
    if (a->bControlSelector == AUDIO_FU_CTRL_MUTE && a->wLength == 1) {
        audio_set_mute(buf[0] != 0);
        return true;
    }
    if (a->bControlSelector == AUDIO_FU_CTRL_VOLUME && a->wLength == 2) {
        audio_set_volume((float)(int16_t)tu_unaligned_read16(buf) / 256.0f);
        return true;
    }
    return false;
}
