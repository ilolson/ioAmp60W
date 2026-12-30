#pragma once
#include <stdbool.h>
#include <stdint.h>

void usb_init(void);
void usb_poll(uint32_t now_ms);            // core 0, call often

bool usb_audio_read(float (*out)[2], unsigned frames);   // silence and false when nothing plays
bool usb_mic_open(void);
void usb_mic_write(const int16_t *pcm, unsigned samples);
bool usb_cable(void);
void usb_keys_task(void);                  // core 0, passes on the volume buttons
