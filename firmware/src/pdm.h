// Turns the microphone's 1-bit stream into 16-bit samples. No hardware access.
#pragma once
#include <stdint.h>

#define PDM_WORDS_PER_SAMPLE 2   // 64 bits in, one sample out. First bit is bit 31.

void pdm_init(void);
void pdm_decimate(const uint32_t *bits, int16_t *out, unsigned samples);
