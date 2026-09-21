#ifndef __SPEECH_4MIC_NS_H__
#define __SPEECH_4MIC_NS_H__

#include <stdint.h>
#include "custom_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t     bypass;

    float       dist;
    float       dist_lr;
    int32_t     min_frequency;
    int32_t     max_frequency;

    float       fb_ratio;
    float       energy_threshold;
    float       corr_threshold;
    float       feat_max;
    float       wiener_denoise_db;
    float       doa_pro_threshold;

    int32_t     wind_supp_enable;
    int32_t     echo_supp_enable;
    int32_t     post_supp_enable;
    int32_t     wdrc_enable;

    float       talk_pre_gain;
    float       pre_gain;
    float       post_gain;

    float       pf_denoise_dB;

} Speech4MicNsConfig;

struct Speech4MicNsState_;

typedef struct Speech4MicNsState_ Speech4MicNsState;

Speech4MicNsState *speech_4mic_ns_create(void *modeldata, int32_t sample_rate, int32_t frame_size, Speech4MicNsConfig *cfg, custom_allocator *allocator);

int32_t speech_4mic_ns_destroy(Speech4MicNsState *st);

int32_t speech_4mic_ns_process(Speech4MicNsState *st, int16_t *pcm_buf, int16_t *ref_buf, int32_t pcm_len, int16_t *out_buf);

float speech_4mic_ns_get_required_mips(Speech4MicNsState *st);

float speech_4mic_ns_get_required_ram(Speech4MicNsState *st);

int32_t speech_4mic_ns_get_delay(Speech4MicNsState *st);

#ifdef __cplusplus
}
#endif

#endif