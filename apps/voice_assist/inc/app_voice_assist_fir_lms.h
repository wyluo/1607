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
#ifndef __APP_VOICE_ASSIST_FIR_LMS_H__
#define __APP_VOICE_ASSIST_FIR_LMS_H__

#define FIR_ANC_SYS_FREQ_LOG

#include "plat_types.h"
#include "app_anc.h"
#include "app_anc_assist.h"
#include "event_detection_cfg.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    anc_assist_user_t user;
    uint32_t len;
    uint32_t sub_cmd;
    uint8_t buf[256];
} app_voice_assist_core_interact_data_t;

int32_t app_voice_assist_fir_lms_init(void);
int32_t app_voice_assist_fir_lms_open(app_anc_mode_t mode);
int32_t app_voice_assist_fir_lms_reset(void);
int32_t app_voice_assist_fir_lms_close(void);
int32_t app_voice_assist_fir_lms_enable_fir(bool enable);
int32_t app_voice_assist_fir_lms_set_fir_status(bool enable);
int32_t app_voice_assist_fir_lms_set_tt_algo_status(int32_t enable);
int32_t app_voice_assist_fir_lms_set_anc_mode(app_anc_mode_t mode);
bool app_voice_assist_fir_lms_get_fir_status(void);
void set_fir_cache(void);
void set_mc_fir_cache(void);

int32_t app_voice_assist_fir_lms_set_fb_gain(float gain);
int32_t app_voice_assist_fir_lms_set_tt_ns_cfg(void *cfg);

int32_t app_anc_assist_fir_lms_open(app_anc_mode_t mode);
int32_t app_anc_assist_fir_lms_close(void);

int32_t app_voice_assist_fir_lms_start_fir(void);
int32_t app_voice_assist_fir_lms_stop_fir(void);

int voice_assist_fir_lms_open(void *share_list_buf);
int voice_assist_fir_lms_close(void);
int voice_assist_fir_lms_set_cfg(uint32_t ctrl, uint8_t *tgt_cfg, uint32_t ptr_len);

void app_voice_assist_fir_lms_set_fir_HW_work_mode(int mode);
void app_voice_assist_fir_lms_init_fir_gain(void);
int32_t app_voice_assist_fir_lms_update_adc_gain(void);

void fir_tool_fir_anc_open(int32_t current_mode);
void fir_tool_fir_anc_close(void);

void app_voice_assist_fir_lms_set_bth_cfg(void* cfg);
void app_voice_assist_fir_tool_trace_cfg(void);
int32_t app_voice_assist_fir_lms_reset_event(void);
int32_t app_voice_assist_fir_lms_set_noise_status(noise_status_t noise_status);

int32_t app_voice_assist_fir_lms_get_adapt_control_gain(float *gain);
int32_t app_voice_assist_fir_lms_set_d_scale(float value);
void app_voice_assist_fir_lms_update_HT_gain(float gain);
int32_t app_voice_assist_fir_lms_set_adapt_control_status(noise_adapt_control_mode_t algo_mode, bool init_flag);

bool app_voice_assist_fir_lms_need_run_fir(uint32_t custom_mode);

int32_t app_voice_assist_fir_lms_destroy_fir_state(void);
int32_t app_voice_assist_fir_lms_create_fir_state(void);
#ifdef __cplusplus
}
#endif

#endif