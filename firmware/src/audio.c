// Moves sound: USB -> volume -> power limiter -> amps, and mic -> USB.
#include "audio.h"
#include <math.h>
#include <string.h>
#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/pio.h"
#include "board.h"
#include "limits.h"
#include "mic.pio.h"
#include "pdm.h"
#include "settings.h"
#include "shared.h"
#include "tas2780.h"
#include "tdm.pio.h"
#include "usb_audio.h"

#define SLOTS      4                              // 32-bit words per frame
#define WORDS      (BLOCK_FRAMES * SLOTS)
#define TX_BLOCKS  4                              // power of two
#define BLOCK_S    (BLOCK_FRAMES / FRAME_RATE_HZ)

static int32_t  tx[TX_BLOCKS][WORDS], silence[WORDS], rx[2][WORDS];
static uint32_t mic_bits[2][BLOCK_FRAMES * PDM_WORDS_PER_SAMPLE];
static int      tx_ch[2], rx_ch[2], mic_ch[2];
static volatile uint32_t tx_ready, tx_sent, underruns;
static volatile int rx_full = -1, mic_full = -1;

static float volume_db = START_VOLUME_DB, volume = 0, gain_now, tone_phase, tone_step;
static bool  muted;
static uint32_t tone_blocks;
static limiter_t limiter = { .gain = 1.0f };
static speaker_t speaker[2];

// Channels come in pairs that start each other. When one ends, give it its next block.
static void __not_in_flash_func(dma_isr)(void) {
    for (int i = 0; i < 2; i++) {
        if (dma_channel_get_irq0_status(tx_ch[i])) {
            dma_channel_acknowledge_irq0(tx_ch[i]);
            const int32_t *next = silence;
            if (tx_sent != tx_ready) next = tx[tx_sent++ % TX_BLOCKS];
            else underruns++;
            dma_channel_set_read_addr(tx_ch[i], next, false);
        }
        if (dma_channel_get_irq0_status(rx_ch[i])) {
            dma_channel_acknowledge_irq0(rx_ch[i]);
            dma_channel_set_write_addr(rx_ch[i], rx[i], false);
            rx_full = i;
        }
        if (dma_channel_get_irq0_status(mic_ch[i])) {
            dma_channel_acknowledge_irq0(mic_ch[i]);
            dma_channel_set_write_addr(mic_ch[i], mic_bits[i], false);
            mic_full = i;
        }
    }
}

static void pair(int ch[2], PIO pio, uint sm, bool out, void *b0, void *b1, uint words) {
    ch[0] = dma_claim_unused_channel(true);
    ch[1] = dma_claim_unused_channel(true);
    for (int i = 0; i < 2; i++) {
        dma_channel_config c = dma_channel_get_default_config((uint)ch[i]);
        channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
        channel_config_set_read_increment(&c, out);
        channel_config_set_write_increment(&c, !out);
        channel_config_set_dreq(&c, pio_get_dreq(pio, sm, out));
        channel_config_set_chain_to(&c, (uint)ch[!i]);
        channel_config_set_high_priority(&c, true);
        void *buf = i ? b1 : b0;
        if (out) dma_channel_configure((uint)ch[i], &c, &pio->txf[sm], buf, words, false);
        else     dma_channel_configure((uint)ch[i], &c, buf, &pio->rxf[sm], words, false);
        dma_channel_set_irq0_enabled((uint)ch[i], true);
    }
}

void audio_init(void) {
    pdm_init();

    PIO p = pio0;
    uint sm = (uint)pio_claim_unused_sm(p, true), off = (uint)pio_add_program(p, &tdm_program);
    pio_sm_config c = tdm_program_get_default_config(off);
    sm_config_set_out_pins(&c, PIN_TDM_SDIN, 1);
    sm_config_set_in_pins(&c, PIN_TDM_SDOUT);
    sm_config_set_sideset_pins(&c, PIN_BCLK);
    sm_config_set_out_shift(&c, false, true, 32);
    sm_config_set_in_shift(&c, false, true, 32);
    sm_config_set_clkdiv_int_frac8(&c, SYSCLK_PER_FRAME / (128 * 4), 0);
    pio_gpio_init(p, PIN_BCLK);
    pio_gpio_init(p, PIN_FSYNC);
    pio_gpio_init(p, PIN_TDM_SDIN);
    pio_gpio_init(p, PIN_TDM_SDOUT);
    gpio_pull_down(PIN_TDM_SDOUT);
    pio_sm_set_consecutive_pindirs(p, sm, PIN_BCLK, 2, true);
    pio_sm_set_consecutive_pindirs(p, sm, PIN_TDM_SDIN, 1, true);
    pio_sm_set_consecutive_pindirs(p, sm, PIN_TDM_SDOUT, 1, false);
    pio_sm_init(p, sm, off, &c);

    PIO mp = pio1;
    uint msm = (uint)pio_claim_unused_sm(mp, true), moff = (uint)pio_add_program(mp, &mic_program);
    c = mic_program_get_default_config(moff);
    sm_config_set_in_pins(&c, PIN_MIC_DATA);
    sm_config_set_sideset_pins(&c, PIN_MIC_CLK);
    sm_config_set_in_shift(&c, false, true, 32);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    sm_config_set_clkdiv_int_frac8(&c, SYSCLK_PER_FRAME / (64 * 8), 0);
    pio_gpio_init(mp, PIN_MIC_CLK);
    pio_gpio_init(mp, PIN_MIC_DATA);
    pio_sm_set_consecutive_pindirs(mp, msm, PIN_MIC_CLK, 1, true);
    pio_sm_set_consecutive_pindirs(mp, msm, PIN_MIC_DATA, 1, false);
    pio_sm_init(mp, msm, moff, &c);

    pair(tx_ch, p, sm, true, silence, silence, WORDS);
    pair(rx_ch, p, sm, false, rx[0], rx[1], WORDS);
    pair(mic_ch, mp, msm, false, mic_bits[0], mic_bits[1], BLOCK_FRAMES * PDM_WORDS_PER_SAMPLE);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_isr);
    irq_set_priority(DMA_IRQ_0, PICO_HIGHEST_IRQ_PRIORITY);
    irq_set_enabled(DMA_IRQ_0, true);
    dma_channel_start((uint)rx_ch[0]);
    dma_channel_start((uint)mic_ch[0]);
    dma_channel_start((uint)tx_ch[0]);
    pio_sm_set_enabled(mp, msm, true);
    pio_sm_set_enabled(p, sm, true);
    audio_set_volume(volume_db);
}

void audio_set_volume(float db) {
    if (!(db > MIN_VOLUME_DB)) db = MIN_VOLUME_DB;
    if (db > 0) db = 0;
    volume_db = db;
    volume = db <= MIN_VOLUME_DB ? 0 : powf(10, db / 20);
}
float audio_volume(void) { return volume_db; }
void  audio_set_mute(bool on) { muted = on; }
bool  audio_muted(void) { return muted; }
void  audio_tone(float hz, float seconds) {
    tone_step = 6.2831853f * hz / FRAME_RATE_HZ;
    tone_blocks = (uint32_t)(seconds / BLOCK_S);
}

static void render(int32_t *out) {
    static float in[BLOCK_FRAMES][2];
    static float level[2];
    bool have = usb_audio_read(in, BLOCK_FRAMES);
    if (tone_blocks) {
        tone_blocks--;
        for (int i = 0; i < BLOCK_FRAMES; i++) {
            in[i][0] = in[i][1] = sinf(tone_phase);
            tone_phase += tone_step;
            if (tone_phase > 6.2831853f) tone_phase -= 6.2831853f;
        }
        have = true;
    }
    g.streaming = have;

    // Power each speaker would get at the wanted volume, before limiting
    float want = (muted || !g.amps_playing) ? 0 : volume;
    float loudest = fmaxf(want, gain_now), asked[2] = {0};
    for (int c = 0; c < 2; c++) {
        float peak = 0;
        for (int i = 0; i < BLOCK_FRAMES; i++) {
            float x = in[i][c] * loudest;
            asked[c] += x * x;
            peak = fmaxf(peak, fabsf(x));
        }
        asked[c] *= TAS2780_FULL_SCALE_VPK * TAS2780_FULL_SCALE_VPK / SPEAKER_OHMS / BLOCK_FRAMES;
        level[c] = fmaxf(peak, level[c] * 0.985f);
        g.level[c] = level[c];
    }
    float was = limiter.gain;
    float now = limiter_step(&limiter, asked, (power_limits_t){ g.budget_w, g.channel_w }, BLOCK_S);

    // Volume glides over about 10 ms. The limiter gain moves in a line across the block.
    float lim = was, step = (now - was) / BLOCK_FRAMES;
    for (int i = 0; i < BLOCK_FRAMES; i++) {
        gain_now += (want - gain_now) * 0.01f;
        if (want == 0 && gain_now < 1e-6f) gain_now = 0;
        lim += step;
        for (int c = 0; c < 2; c++) {
            float y = in[i][c] * gain_now * lim;
            y = y > 0.9999999f ? 0.9999999f : y < -1 ? -1 : y;
            out[i * SLOTS + c] = (int32_t)(y * 2147483648.0f);
        }
    }
}

// Each amp sends current then voltage, 16 bits each, in its own 32-bit word.
static void measure(const int32_t *in) {
    for (int c = 0; c < 2; c++) {
        float vv = 0, ii = 0, vi = 0;
        for (int f = 0; f < BLOCK_FRAMES; f++) {
            int32_t w = in[f * SLOTS + c];
            float i = (float)(int16_t)(w >> 16) * (TAS2780_ISENSE_APK / 32768);
            float v = (float)(int16_t)w * (TAS2780_VSENSE_VPK / 32768);
            vv += v * v; ii += i * i; vi += v * i;
        }
        static float a[2][3];
        const float k = 0.01f;       // 100 ms average
        a[c][0] += k * (vv / BLOCK_FRAMES - a[c][0]);
        a[c][1] += k * (ii / BLOCK_FRAMES - a[c][1]);
        a[c][2] += k * (vi / BLOCK_FRAMES - a[c][2]);
        speaker[c] = (speaker_t){ sqrtf(a[c][0]), sqrtf(a[c][1]), a[c][2] };
    }
}

void audio_task(void) {
    // Keep two blocks (2 ms) ready. The third space is the one being played.
    while (tx_ready - tx_sent < 2) {
        render(tx[tx_ready % TX_BLOCKS]);
        __compiler_memory_barrier();   // the interrupt is on this core
        tx_ready++;
    }
    int r = rx_full;
    if (r >= 0) { rx_full = -1; measure(rx[r]); }
    int m = mic_full;
    if (m >= 0) {
        mic_full = -1;
        if (usb_mic_open()) {
            int16_t pcm[BLOCK_FRAMES];
            pdm_decimate(mic_bits[m], pcm, BLOCK_FRAMES);
            usb_mic_write(pcm, BLOCK_FRAMES);
        }
    }
}

speaker_t audio_speaker(int c) { return speaker[c]; }
float     audio_limiter_db(void) { return 20 * log10f(fmaxf(limiter.gain, 1e-3f)); }
uint32_t  audio_underruns(void) { return underruns; }
