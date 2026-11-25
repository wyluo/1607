/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/


#ifndef __ANC_FF_FIR_LMS_H__
#define __ANC_FF_FIR_LMS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "anc_fir_lms_common.h"
#include "event_detection.h"
#include "anc_ff_fir_lms_cfg.h"

#ifndef VQE_SIMULATE
#include "aud_section.h"
#endif
#include "speech_eq.h"

#ifdef ADAPTIVE_FF_IIR
#include "ada_ff_iir_cfg.h"
#endif

typedef struct ANCFFFirLmsSt_ ANCFFFirLmsSt;

uint32_t anc_ff_fir_lms_register_set_fir_freq_handler(ANCFFFirLmsSt *st, anc_ff_fir_lms_set_fir_freq_handler_t func);
uint32_t anc_ff_fir_lms_register_set_anc_fir_cfg_handler(ANCFFFirLmsSt * st, anc_ff_fir_lms_set_anc_fir_cfg_handler_v2_t func);
uint32_t anc_ff_fir_lms_register_convergence_handler(void * st,anc_ff_fir_lms_convergence_handler_t func);
int32_t anc_ff_fir_lms_register_return_denoise_handler(ANCFFFirLmsSt* st, anc_ff_fir_lms_return_denoise_handler_t func);
#ifdef ADAPTIVE_FF_IIR
uint32_t anc_ff_fir_lms_register_set_iir_handler(ANCFFFirLmsSt *st, anc_ff_fir_lms_set_iir_handler_t func);
#endif

ANCFFFirLmsSt * anc_ff_fir_lms_create(int32_t sample_rate, int32_t frame_len, ANC_FF_FIR_LMS_CFG_T *cfg, custom_allocator *allocator, FIR_LMS_CALIB_GAIN *calib_gain, fir_adapt_mode_t algo_mode);
void anc_ff_fir_lms_destroy(ANCFFFirLmsSt* st);
int32_t anc_ff_fir_lms_reset(ANCFFFirLmsSt * st, int32_t status, enum AUD_CHANNEL_MAP_T map);

int32_t anc_ff_fir_lms_process(ANCFFFirLmsSt* st, float **mic_data, int frame_len, ANC_FF_FIR_LMS_STAGE stage, EventController *curr_controller, enum AUD_CHANNEL_MAP_T map);
int32_t *fir_lms_coeff_cache(ANCFFFirLmsSt* st);
// int32_t *get_local_fir_cache(ANCFFFirLmsSt* st);
// int32_t *get_local_fir_cache2(ANCFFFirLmsSt* st);
float *anc_ff_fir_lms_get_Pz(ANCFFFirLmsSt* st, uint32_t *len);
float *anc_ff_fir_lms_get_Sz(ANCFFFirLmsSt* st, uint32_t *len);
float anc_ff_fir_lms_get_TF_feature(ANCFFFirLmsSt* st);
void anc_ff_fir_lms_get_ff_filter(ANCFFFirLmsSt* st, float* filter);
int32_t anc_ff_fir_lms_set_ff_fir_status(ANCFFFirLmsSt* st, EventDetectionState* event_st, bool enable);
uint32_t anc_ff_fir_lms_sync_fir_flag(uint32_t local_fir_flag, uint32_t remote_fir_flag);
void anc_ff_fir_lms_reset_ff_FIR(ANCFFFirLmsSt* st, enum AUD_CHANNEL_MAP_T map);
void anc_ff_fir_lms_update_mc_fir(ANCFFFirLmsSt* st,float *mc_fir_new);

void anc_ff_fir_lms_switch_virtual_filt(uint32_t index);

void anc_ff_fir_lms_set_ff_fir_calib_gain(ANCFFFirLmsSt *st, FIR_LMS_CALIB_GAIN *calib_gain);
void anc_ff_fir_lms_set_adc_gain(ANCFFFirLmsSt *st, FIR_LMS_CALIB_GAIN *adc_gain);
void anc_ff_fir_lms_update_FB_gain(ANCFFFirLmsSt *st, float gain);

void anc_ff_fir_lms_set_D_scale(ANCFFFirLmsSt* st, float scale);

#if defined(WEAR_LEAK_STATUS_CHANGED_DETECT)
int32_t fir_anc_online_leak_detect_process(float * ff_mic, float * fb_mic, int frame_len);
#endif

void anc_ff_fir_lms_set_cache_cfg(ANCFFFirLmsSt* st, FIR_LMS_FILTER_CACHE_T *cache_cfg);
void anc_ff_fir_lms_cache_clean(ANCFFFirLmsSt* st, FIR_LMS_FILTER_CACHE_T *cache_cfg);
void anc_ff_fir_lms_update_choose_mode_index(ANCFFFirLmsSt *st, uint8_t mode_index);

#ifdef __cplusplus
}
#endif

#endif