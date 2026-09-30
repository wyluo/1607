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
#ifndef __ASC_MCPP_H__
#define __ASC_MCPP_H__

#include "plat_types.h"
#include "hal_cmu.h"
#include "app_mcpp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t sample_rate;
    uint32_t sample_bytes;
    uint32_t frame_len;
    uint32_t algo_frame_len;
    uint32_t channel_num;
} ASC_MCPP_PCM_INFO_T;

typedef enum{
    ASC_MCPP_INTERACT_CMD_NONE = 0,
    ASC_MCPP_INTERACT_CMD_RETURN_RES,
} ASC_MCPP_INTERACT_CMD_T;

typedef struct {
    ASC_MCPP_INTERACT_CMD_T sub_cmd;
    uint8_t buf[32];
    uint32_t len;
} ASC_MCPP_INTERACT_DATA_T;

int asc_mcpp_enable(bool en);
void asc_mcpp_pre_open(void);
void asc_mcpp_wait_pre_opened(void);

int32_t asc_mcpp_capture_open(ASC_MCPP_PCM_INFO_T *pcm_info);
int32_t asc_mcpp_capture_close(void);
int32_t asc_mcpp_capture_process(APP_MCPP_PCM_T *pcm_cfg);
void asc_mcpp_capture_ctrl_callback_register(void *callback);

#ifdef __cplusplus
}
#endif

#endif /*__FIR_LMS_MCPP_H__*/