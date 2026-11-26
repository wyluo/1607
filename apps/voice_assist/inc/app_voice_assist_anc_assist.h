/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __APP_VOICE_ASSIST_ANC_ASSIST_H__
#define __APP_VOICE_ASSIST_ANC_ASSIST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "anc_assist.h"

typedef struct
{
    AncAssistConfig *cfg;
    AncAssistRes *res;
} voice_anc_msg_t;

typedef enum {
    ASSIST_CTRL_CFG_SYNC = 0,
    ASSIST_CTRL_CUSTOM_LEAK_CTRL_ON,
    ASSIST_CTRL_CUSTOM_LEAK_CTRL_OFF,
    ASSIST_CTRL_CUSTOM_LEAK_CTRL_RESET,
    ASSIST_CTRL_RESET_ST_CFG,
    ASSIST_CTRL_RESET_PILOT,
    ASSIST_CTRL_PILOT_CFG_SYNC,

    ASSIST_CTRL_M55_CFG_QTY
} assist_ctrl_m55_t;

int32_t app_voice_assist_anc_init(void);
// these two for anc_assit user to call
int32_t app_voice_assist_open_anc_assist(uint32_t user);
int32_t app_voice_assist_close_anc_assist(uint32_t user);
int32_t app_voice_assist_sync_st_cfg(void);
int32_t app_voice_assist_reset_st_cfg(void);
int32_t assist_algo_dsp_init(void);

AncAssistConfig *app_voice_assist_get_anc_cfg(void);
void assist_enable_algo(uint32_t user_id, assist_algo_t algo);
void assist_disable_algo(uint32_t user_id, assist_algo_t algo);
bool assist_is_algo_enabled(assist_algo_t algo);
int32_t app_voice_assist_set_pilot_cfg(void);

#ifdef __cplusplus
}
#endif

#endif