#pragma once
#include <stdbool.h>
#include <stdint.h>

void  audio_init(void);          // starts BCLK and FSYNC, which then never stop
void  audio_task(void);          // core 0, call often
void  audio_set_volume(float db);
float audio_volume(void);
void  audio_set_mute(bool on);
bool  audio_muted(void);
void  audio_tone(float hz, float seconds);   // test tone at the current volume

typedef struct { float volts_rms, amps_rms, watts; } speaker_t;
speaker_t audio_speaker(int channel);        // measured by the amps
float     audio_limiter_db(void);
uint32_t  audio_underruns(void);
