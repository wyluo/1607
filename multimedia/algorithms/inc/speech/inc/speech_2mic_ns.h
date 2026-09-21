#ifndef __SPEECH_2MIC_NS_H__
#define __SPEECH_2MIC_NS_H__

#include <stdint.h>
#include "custom_allocator.h"
#include "speech_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t     bypass;
    float       dist;
    int32_t     calib_enable;
    const float*      filter;
    int32_t     filter_len;
    float       feat_min;
    float       feat_max;
    float       denoise_db;
	
	int32_t     echo_supp_enable;
    int32_t     ref_delay;
	
	int32_t     post_supp_enable;
    float       noise_supp;
} Speech2MicNsConfig;

struct Speech2MicNsState_;

typedef struct Speech2MicNsState_ Speech2MicNsState;

Speech2MicNsState *speech_2mic_ns_create(int32_t sample_rate, int32_t frame_size, const Speech2MicNsConfig *cfg, custom_allocator *allocator);

int32_t speech_2mic_ns_destroy(Speech2MicNsState *st);

int32_t speech_2mic_ns_process(Speech2MicNsState *st, int16_t *pcm_buf, int16_t *ref_buf, int32_t pcm_len, int16_t *out_buf);

int32_t speech_2mic_ns_set_config(Speech2MicNsState *st, const Speech2MicNsConfig *cfg);

float speech_2mic_ns_get_required_mips(Speech2MicNsState *st);

#ifdef __cplusplus
}
#endif

#endif
