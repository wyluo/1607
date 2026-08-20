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
#ifndef __APP_ANC_H__
#define __APP_ANC_H__

#include "plat_types.h"
#include "hal_aud.h"
#include "app_anc_utils.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_ANC_MODE_OFF = 0,
    APP_ANC_MODE1,
    APP_ANC_MODE2,
    APP_ANC_MODE3,
    // APP_ANC_MODE4,
    // APP_ANC_MODE5,
    // APP_ANC_MODE6,
    // APP_ANC_MODE7,
    // APP_ANC_MODE8,
    APP_ANC_MODE_QTY,
} app_anc_mode_t;

int32_t app_anc_init(void);
int32_t app_anc_deinit(void);

bool app_anc_work_status(void);
app_anc_mode_t app_anc_get_curr_mode(void);
uint32_t app_anc_get_curr_types(void);

// Switch mode with sync
int32_t app_anc_switch(app_anc_mode_t mode);
// Just switch local mode
int32_t app_anc_switch_locally(app_anc_mode_t mode);

// UI: Switch mode one by one
int32_t app_anc_loop_switch(void);

int32_t app_anc_thread_set_gain(enum ANC_TYPE_T type, float gain_l, float gain_r);

// The gains of multiple users will be multiplied, L/R use same gain
int32_t app_anc_set_gain(anc_gain_user_t user, enum ANC_TYPE_T type, float gain);

/*
  The gains of multiple users will be multiplied, gain L and R can be controlled separately,
  ch_map:
       - AUD_CHANNEL_MAP_CH0: CH L;
       - AUD_CHANNEL_MAP_CH1: CH R;
*/
int32_t app_anc_set_ch_gain(anc_gain_user_t user, enum ANC_TYPE_T type, float gain_l, float gain_r, uint32_t ch_map);

int32_t app_anc_enable_assist(bool en);
bool app_anc_assist_is_enable(void);

int32_t app_anc_set_coef_index(uint32_t index, enum ANC_TYPE_T type);
int32_t app_anc_enable_iir_fade(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, bool en);
int32_t app_anc_switch_fir(app_anc_mode_t mode);
int32_t app_anc_switch_fir_locally(app_anc_mode_t mode);

int32_t app_anc_set_ramp_time(uint32_t ramp_ms);

#ifdef __cplusplus
}
#endif

#endif
