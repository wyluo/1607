#ifndef __AUD_WAVE_H__
#define __AUD_WAVE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_trace.h"

#if 0
#define SIG_LOG(s, ...) printf(s, ##__VA_ARGS__)
#else
#define SIG_LOG(s, ...) TRACE(1, s, ##__VA_ARGS__)
#endif

int audio_wave_gen_sin(float *wave_array, uint32_t wave_size, float f, float fs, float a);

#ifdef __cplusplus
}
#endif

#endif
