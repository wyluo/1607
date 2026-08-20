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
#ifndef __FIR_LMS_MCPP_H__
#define __FIR_LMS_MCPP_H__

#include "plat_types.h"
#include "anc_ff_fir_lms.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t sample_rate;
    uint32_t sample_bytes;
    uint32_t frame_len;
    uint32_t algo_frame_len;
    uint32_t channel_num;
} FIR_LMS_MCPP_PCM_INFO_T;

int fir_lms_mcpp_enable(bool en);
void fir_lms_mcpp_pre_open(void);
void fir_lms_mcpp_wait_pre_opened(void);

int32_t fir_lms_mcpp_capture_open(FIR_LMS_MCPP_PCM_INFO_T *pcm_info, uint32_t mode, ANC_FF_FIR_LMS_CFG_T *cfg);
int32_t fir_lms_mcpp_capture_close(void);
int32_t fir_lms_mcpp_capture_process(APP_MCPP_PCM_T *pcm_cfg);
int32_t fir_lms_mcpp_capture_ctrl(int32_t ctrl, void *buf, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /*__FIR_LMS_MCPP_H__*/