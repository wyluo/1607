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
#ifndef __BT_SCO_CHAIN_MCPP_H__
#define __BT_SCO_CHAIN_MCPP_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t sample_rate;
    uint32_t sample_bytes;
    uint32_t frame_len;
    uint32_t algo_frame_len;
    uint32_t channel_num;
} BT_SCO_CHAIN_MCPP_PCM_INFO_T;

int bt_sco_chain_mcpp_enable(bool en);
void bt_sco_chain_mcpp_pre_open(void);
void bt_sco_chain_mcpp_wait_pre_opened(void);

int32_t bt_sco_chain_mcpp_capture_open(BT_SCO_CHAIN_MCPP_PCM_INFO_T *pcm_info, uint32_t mode, bool ref_flag);
int32_t bt_sco_chain_mcpp_playback_open(BT_SCO_CHAIN_MCPP_PCM_INFO_T *pcm_info);
int32_t bt_sco_chain_mcpp_capture_close(void);
int32_t bt_sco_chain_mcpp_playback_close(void);
int32_t bt_sco_chain_mcpp_capture_process(void *in, void *ref, void *vpu, void *out, int32_t frame_len);
int32_t bt_sco_chain_mcpp_playback_process(void *in, void *out, int32_t frame_len);

#ifdef __cplusplus
}
#endif

#endif /*__BT_SCO_CHAIN_MCPP_H__*/