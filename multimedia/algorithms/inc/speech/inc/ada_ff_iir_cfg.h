#ifndef __ADA_FF_IIR_CFG_H__
#define __ADA_FF_IIR_CFG_H__

#include "stdint.h"

#include "speech_eq.h"

#define MAX_ADA_FILTER_CNT  (5)

typedef struct{
    uint32_t debug_en;
    float delta_thresh;
    float loss_thresh;
    float loss_delta_thresh;
    int32_t max_cnt;
    float g_gain_delta;
    float g_gain_min_thresh;
    float g_gain_max_thresh;

    float gain_delta[MAX_ADA_FILTER_CNT];
    float gain_min_thresh[MAX_ADA_FILTER_CNT];
    float gain_max_thresh[MAX_ADA_FILTER_CNT];

    float freq_delta[MAX_ADA_FILTER_CNT];
    float freq_min_thresh[MAX_ADA_FILTER_CNT];
    float freq_max_thresh[MAX_ADA_FILTER_CNT];

    float q_delta[MAX_ADA_FILTER_CNT];
    float q_min_thresh[MAX_ADA_FILTER_CNT];
    float q_max_thresh[MAX_ADA_FILTER_CNT];

    float mu;

    uint32_t start_freq;
    uint32_t end_freq;
    uint32_t start_filter_idx;
    uint32_t wait_fading_frame_cnt;

    EqConfig custom_weighting_cfg;
} ADA_FF_IIR_CFG_T;

#endif