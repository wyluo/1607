
#ifndef __SPEECH_NS3_NEW_FLOAT_H__
#define __SPEECH_NS3_NEW_FLOAT_H__

#include "custom_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
#include "psap_howling_ns_common.h"

SpeechNs3FloatState *speech_ns3float_create(int32_t sample_rate, int32_t frame_size, const SpeechNs3FloatConfig *cfg, int32_t down_scale, custom_allocator *allocator);
void speech_ns3float_set_gain(SpeechNs3FloatState *st, int32_t denoise_dB);
int32_t speech_ns3float_destroy(SpeechNs3FloatState *st);
void speech_ns3float_process(SpeechNs3FloatState *st, float *pcm_buf, float *pcm_buf_time, int32_t pcm_len, int32_t down_nfft_num, float *CT, float *notch_speed, float *notch_band);
#ifdef __cplusplus
}
#endif

#endif
