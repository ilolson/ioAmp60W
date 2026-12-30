#pragma once

#define CFG_TUSB_RHPORT0_MODE       (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)
#ifndef CFG_TUSB_OS
#define CFG_TUSB_OS                 OPT_OS_PICO
#endif
#define CFG_TUD_ENABLED             1
#define CFG_TUD_ENDPOINT0_SIZE      64

#define CFG_TUD_CDC                 1
#define CFG_TUD_CDC_RX_BUFSIZE      256
#define CFG_TUD_CDC_TX_BUFSIZE      1024
#define CFG_TUD_AUDIO               1
#define CFG_TUD_HID                 1      // volume keys
#define CFG_TUD_HID_EP_BUFSIZE      8

// Speaker: stereo, 16 bit or 24 bit in 3 bytes. Microphone: mono, 16 bit. 48 kHz only.
#define USB_RATE                    48000
#define USB_OUT_EP_16               ((USB_RATE / 1000 + 1) * 2 * 2)
#define USB_OUT_EP_24               ((USB_RATE / 1000 + 1) * 2 * 3)
#define USB_MIC_EP                  ((USB_RATE / 1000 + 1) * 2)
#define CFG_TUD_AUDIO_FUNC_1_DESC_LEN        USB_AUDIO_DESC_LEN    // in usb_descriptors.h
#define CFG_TUD_AUDIO_FUNC_1_N_AS_INT        2
#define CFG_TUD_AUDIO_FUNC_1_CTRL_BUF_SZ     64
#define CFG_TUD_AUDIO_ENABLE_EP_OUT          1
#define CFG_TUD_AUDIO_FUNC_1_EP_OUT_SZ_MAX   USB_OUT_EP_24
#define CFG_TUD_AUDIO_FUNC_1_EP_OUT_SW_BUF_SZ (8 * USB_OUT_EP_24)  // kept half full
#define CFG_TUD_AUDIO_ENABLE_FEEDBACK_EP     1                     // the computer follows this board's clock
#define CFG_TUD_AUDIO_ENABLE_EP_IN           1
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX    USB_MIC_EP
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ (8 * USB_MIC_EP)

#include "usb_descriptors.h"
