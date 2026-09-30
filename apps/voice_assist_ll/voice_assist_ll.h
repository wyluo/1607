/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __VOICE_ASSIST_LL_H__
#define __VOICE_ASSIST_LL_H__

#ifdef VOICE_ASSIST_LL_HOWLING
#include "assist_ll_howling.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    //Adding third-party modes, the following is only an example
    VOICE_ASSIST_LL_THIRD_CMD_GAIN,
    VOICE_ASSIST_LL_CMD_MODE_QTY
} voice_assist_ll_cmd_mode_t;

typedef struct {
    voice_assist_ll_cmd_mode_t mode;
    //Adding third-party variables, the following is only an example
    int32_t gain;
} voice_assist_ll_cmd_t;

typedef enum {
    //Adding third-party modes, the following is only an example
    VOICE_ASSIST_LL_REAL_TIME,
    VOICE_ASSIST_LL_LONG_TIME,
    VOICE_ASSIST_LL_ID_QTY
} voice_assist_ll_id_t;

typedef struct {
    voice_assist_ll_id_t id;
    uint32_t data;
    //Adding third-party variables, the following is only an example
#ifdef VOICE_ASSIST_LL_HOWLING
    assist_ll_howling_res_t assist_ll_howling_res;
#endif
} voice_assist_ll_result_t;

#ifdef DMA_RPC_CLI
int32_t voice_assist_ll_app_open(void);

int32_t voice_assist_ll_app_close(void);

bool voice_assist_ll_app_is_opened(void);
#elif defined(DMA_RPC_SVR)
int32_t voice_assist_ll_dsp_register_cb(bool en);
#endif

#ifdef __cplusplus
}
#endif

#endif
