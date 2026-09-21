#ifndef __speech_3mic_ns5_H__
#define __speech_3mic_ns5_H__

#include <stdint.h>
#include "custom_allocator.h"
#include "speech_eq_cfg.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t     bypass;

    float       dist;
    float       alpha_psd;
    int32_t     min_frequency;
    int32_t     max_frequency;
    int32_t     min_frequency1;
    int32_t     max_frequency1;
    int32_t     min_frequency2;
    int32_t     max_frequency2;

    float       energy_threshold;
    float       corr_threshold;
    float       energy_threshold1;
    float       corr_threshold1;

    float       feat_min;
    float       feat_max;
    float       denoise_db;

    int32_t     echo_supp_enable;
    int32_t     ref_delay;

    int32_t     post_supp_enable;
    float       noise_supp;
    int32_t     wdrc_enable;
    float       wdrc_CT;
    float       wdrc_CS;
    float       wdrc_ET;
    float       wdrc_ES;
    int32_t     spec_eq_enable;
    float       pre_gain;
    float       post_gain;
} Speech3MicNs5Config;

struct Speech3MicNs5State_;

typedef struct Speech3MicNs5State_ Speech3MicNs5State;

Speech3MicNs5State *speech_3mic_ns5_create(void *modeldata, int32_t sample_rate, int32_t frame_size, Speech3MicNs5Config *cfg, custom_allocator *allocator);

int32_t speech_3mic_ns5_destroy(Speech3MicNs5State *st);

int32_t speech_3mic_ns5_process(Speech3MicNs5State *st, int16_t *pcm_buf, int16_t *ref_buf, int32_t pcm_len, int16_t *out_buf);

float speech_3mic_ns5_get_required_mips(Speech3MicNs5State *st);

int32_t speech_3mic_ns5_get_delay(Speech3MicNs5State *st);

#ifdef __cplusplus
}
#endif

#endif