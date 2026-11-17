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
#ifndef __ANC_ASSIST_DSP_H__
#define __ANC_ASSIST_DSP_H__

#include "plat_types.h"
#include "app_anc_assist_comm.h"
#include "anc_assist.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const voice_assist_algo_callback_t *dsp;
    const uint8_t *name;
    uint8_t *user_ptr;
    uint32_t *user_mic_cfg;
    uint32_t *user_index;
    uint16_t user_cli_core;
    uint16_t user_srv_core;
} voice_assist_dsp_cfg_t ;

int32_t anc_assist_dsp_open(void);
int32_t anc_assist_dsp_close(void);
int32_t anc_assist_dsp_send_result_to_apply(anc_assist_user_t user, uint8_t *buf, uint32_t len,  uint32_t cmd);
int32_t app_anc_assist_get_mic_buf_index(uint32_t mic_map, uint32_t *mic_index);

// TEST
int32_t anc_assist_dsp_thread_loop_test(void);

#ifdef __cplusplus
}
#endif

#endif
