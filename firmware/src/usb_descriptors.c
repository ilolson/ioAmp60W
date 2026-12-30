// What the computer sees: a stereo speaker, a microphone, a serial port and volume keys.
#include <string.h>
#include "pico/unique_id.h"
#include "tusb.h"
#include "usb_host_guess.h"

// 0xCAFE is a test ID for private use. Get a real one before selling boards.
#define USB_VID 0xCAFE
#define USB_PID 0x4A60

#define EP_OUT      0x01
#define EP_FEEDBACK 0x81
#define EP_MIC      0x82
#define EP_CDC_NOTE 0x83
#define EP_CDC_OUT  0x04
#define EP_CDC_IN   0x84
#define EP_KEYS     0x85

static const tusb_desc_device_t device = {
    .bLength = sizeof(tusb_desc_device_t), .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0201,                     // 2.01 makes computers ask for the BOS descriptor
    .bDeviceClass = TUSB_CLASS_MISC, .bDeviceSubClass = MISC_SUBCLASS_COMMON, .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = USB_VID, .idProduct = USB_PID, .bcdDevice = 0x0110,
    .iManufacturer = 1, .iProduct = 2, .iSerialNumber = 3, .bNumConfigurations = 1,
};
uint8_t const *tud_descriptor_device_cb(void) {
    quirk_os_guessing_desc_device_cb();
    return (uint8_t const *)&device;
}

static const uint8_t keys_report[] = { TUD_HID_REPORT_DESC_CONSUMER() };   // one 16-bit key code
uint8_t const *tud_hid_descriptor_report_cb(uint8_t itf) { (void)itf; return keys_report; }

#define ISO_ASYNC (uint8_t)((uint8_t)TUSB_XFER_ISOCHRONOUS | (uint8_t)TUSB_ISO_EP_ATT_ASYNCHRONOUS | (uint8_t)TUSB_ISO_EP_ATT_DATA)

#define STREAM(_itf, _alt, _eps, _term, _ch, _bytes, _ep, _size) \
    TUD_AUDIO_DESC_STD_AS_INT(_itf, _alt, _eps, 0), \
    TUD_AUDIO_DESC_CS_AS_INT(_term, AUDIO_CTRL_NONE, AUDIO_FORMAT_TYPE_I, AUDIO_DATA_FORMAT_TYPE_I_PCM, _ch, AUDIO_CHANNEL_CONFIG_NON_PREDEFINED, 0), \
    TUD_AUDIO_DESC_TYPE_I_FORMAT(_bytes, (_bytes) * 8), \
    TUD_AUDIO_DESC_STD_AS_ISO_EP(_ep, ISO_ASYNC, _size, 1), \
    TUD_AUDIO_DESC_CS_AS_ISO_EP(AUDIO_CS_AS_ISO_DATA_EP_ATT_NON_MAX_PACKETS_OK, AUDIO_CTRL_NONE, AUDIO_CS_AS_ISO_DATA_EP_LOCK_DELAY_UNIT_UNDEFINED, 0)

#define TOTAL_LEN (TUD_CONFIG_DESC_LEN + USB_AUDIO_DESC_LEN + TUD_CDC_DESC_LEN + TUD_HID_DESC_LEN)

#define CONFIGURATION(_fb_size) { \
    TUD_CONFIG_DESCRIPTOR(1, ITF_COUNT, 0, TOTAL_LEN, TUSB_DESC_CONFIG_ATT_SELF_POWERED, 100), \
    TUD_AUDIO_DESC_IAD(ITF_AUDIO, 3, 0), \
    TUD_AUDIO_DESC_STD_AC(ITF_AUDIO, 0, 2), \
    TUD_AUDIO_DESC_CS_AC(0x0200, AUDIO_FUNC_DESKTOP_SPEAKER, USB_AUDIO_CTRL_LEN, 0), \
    TUD_AUDIO_DESC_CLK_SRC(ID_CLOCK, AUDIO_CLOCK_SOURCE_ATT_INT_FIX_CLK, (AUDIO_CTRL_R << AUDIO_CLOCK_SOURCE_CTRL_CLK_FRQ_POS), 0, 0), \
    TUD_AUDIO_DESC_INPUT_TERM(ID_USB_IN, AUDIO_TERM_TYPE_USB_STREAMING, 0, ID_CLOCK, 2, AUDIO_CHANNEL_CONFIG_NON_PREDEFINED, 0, 0, 0), \
    TUD_AUDIO_DESC_FEATURE_UNIT_TWO_CHANNEL(ID_VOLUME, ID_USB_IN, \
        (AUDIO_CTRL_RW << AUDIO_FEATURE_UNIT_CTRL_MUTE_POS | AUDIO_CTRL_RW << AUDIO_FEATURE_UNIT_CTRL_VOLUME_POS), 0, 0, 0), \
    TUD_AUDIO_DESC_OUTPUT_TERM(ID_SPEAKER, AUDIO_TERM_TYPE_OUT_DESKTOP_SPEAKER, 0, ID_VOLUME, ID_CLOCK, 0, 0), \
    TUD_AUDIO_DESC_INPUT_TERM(ID_MIC, AUDIO_TERM_TYPE_IN_GENERIC_MIC, 0, ID_CLOCK, 1, AUDIO_CHANNEL_CONFIG_NON_PREDEFINED, 0, 0, 0), \
    TUD_AUDIO_DESC_OUTPUT_TERM(ID_USB_OUT, AUDIO_TERM_TYPE_USB_STREAMING, 0, ID_MIC, ID_CLOCK, 0, 0), \
    TUD_AUDIO_DESC_STD_AS_INT(ITF_SPEAKER, 0, 0, 0), \
    STREAM(ITF_SPEAKER, 1, 2, ID_USB_IN, 2, 2, EP_OUT, USB_OUT_EP_16), \
    TUD_AUDIO_DESC_STD_AS_ISO_FB_EP(EP_FEEDBACK, _fb_size, 1), \
    STREAM(ITF_SPEAKER, 2, 2, ID_USB_IN, 2, 3, EP_OUT, USB_OUT_EP_24), \
    TUD_AUDIO_DESC_STD_AS_ISO_FB_EP(EP_FEEDBACK, _fb_size, 1), \
    TUD_AUDIO_DESC_STD_AS_INT(ITF_MIC, 0, 0, 0), \
    STREAM(ITF_MIC, 1, 1, ID_USB_OUT, 1, 2, EP_MIC, USB_MIC_EP), \
    TUD_CDC_DESCRIPTOR(ITF_CDC, 4, EP_CDC_NOTE, 8, EP_CDC_OUT, EP_CDC_IN, 64), \
    TUD_HID_DESCRIPTOR(ITF_KEYS, 0, HID_ITF_PROTOCOL_NONE, sizeof keys_report, EP_KEYS, 8, 10), \
}
// macOS wants 3-byte rate feedback at this USB speed, the others want 4 bytes
static const uint8_t config[]     = CONFIGURATION(4);
static const uint8_t config_mac[] = CONFIGURATION(3);
_Static_assert(sizeof config == TOTAL_LEN, "descriptor length is wrong");

uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
    (void)index;
    quirk_os_guessing_desc_configuration_cb();
    return quirk_os_guessing_get() == QUIRK_OS_GUESSING_OSX ? config_mac : config;
}

static const uint8_t bos[] = {
    TUD_BOS_DESCRIPTOR(TUD_BOS_DESC_LEN + 7, 1),
    7, TUSB_DESC_DEVICE_CAPABILITY, DEVICE_CAPABILITY_USB20_EXTENSION, 0, 0, 0, 0,
};
uint8_t const *tud_descriptor_bos_cb(void) {
    quirk_os_guessing_desc_bos_cb();
    return bos;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
    (void)langid;
    static uint16_t out[33];
    static const char *const text[] = { NULL, "ioAmp", "ioAmp60W", NULL, "ioAmp60W console" };
    char id[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
    quirk_os_guessing_desc_string_cb();
    unsigned n = 0;
    if (index == 0) {
        out[++n] = 0x0409;                // English
    } else {
        const char *s = index < TU_ARRAY_SIZE(text) ? text[index] : NULL;
        if (index == 3) { pico_get_unique_board_id_string(id, sizeof id); s = id; }
        if (!s) return NULL;
        while (*s && n < 32) out[++n] = (uint8_t)*s++;
    }
    out[0] = (uint16_t)(TUSB_DESC_STRING << 8 | (2 * n + 2));
    return out;
}
