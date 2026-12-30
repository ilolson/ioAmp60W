#include "pdm.h"
#include <math.h>
#include <string.h>

// Two low-pass filters: 3.07 MHz -> 192 kHz (16 to 1), then 192 -> 48 kHz (4 to 1).
// The first works on bytes with lookup tables, because the input is single bits.
#define N1 128
#define N2 128
#define MIC_GAIN 4.0f             // +12 dB, speech is far below the mic's 128 dB maximum

static float   table[N1 / 8][256];
static uint8_t hist1[N1 / 8];
static float   taps2[N2], hist2[2 * N2];
static unsigned pos2;

static float bessel_i0(float x) {
    float sum = 1, term = 1;
    for (int k = 1; k < 30; k++) { term *= (x / (2 * k)) * (x / (2 * k)); sum += term; }
    return sum;
}
// Kaiser-windowed low pass, cutoff as a fraction of the sample rate, gain 1 at DC
static void design(float *h, int n, float cutoff, float beta) {
    const float pi = 3.14159265f;
    float sum = 0;
    for (int i = 0; i < n; i++) {
        float m = i - (n - 1) / 2.0f, r = 2 * m / (n - 1);
        h[i] = sinf(2 * pi * cutoff * m) / (pi * m) * bessel_i0(beta * sqrtf(1 - r * r));
        sum += h[i];
    }
    for (int i = 0; i < n; i++) h[i] /= sum;
}

void pdm_init(void) {
    float h[N1];
    design(h, N1, 90.0f / 3072.0f, 8.0f);
    for (int b = 0; b < N1 / 8; b++)
        for (int v = 0; v < 256; v++) {
            float s = 0;
            for (int k = 0; k < 8; k++) s += (v & (0x80 >> k)) ? h[b * 8 + k] : -h[b * 8 + k];
            table[b][v] = s;
        }
    design(taps2, N2, 22.5f / 192.0f, 7.0f);
    memset(hist1, 0x55, sizeof hist1);    // silence
    memset(hist2, 0, sizeof hist2);
    pos2 = 0;
}

void pdm_decimate(const uint32_t *bits, int16_t *out, unsigned samples) {
    static float dc;
    while (samples--) {
        for (int half = 0; half < 4; half++) {
            uint16_t in = (uint16_t)(bits[half >> 1] >> ((half & 1) ? 0 : 16));
            memmove(hist1, hist1 + 2, sizeof hist1 - 2);
            hist1[N1 / 8 - 2] = in >> 8;
            hist1[N1 / 8 - 1] = in & 0xff;
            float s = 0;
            for (int b = 0; b < N1 / 8; b++) s += table[b][hist1[b]];
            hist2[pos2] = hist2[pos2 + N2] = s;   // written twice so reads never wrap
            pos2 = (pos2 + 1) % N2;
        }
        bits += 2;
        float y = 0;
        const float *x = hist2 + pos2;
        for (int i = 0; i < N2; i++) y += taps2[i] * x[i];
        dc += (y - dc) * 0.0013f;                 // remove DC below about 10 Hz
        y = (y - dc) * MIC_GAIN * 32767.0f;
        *out++ = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
    }
}
