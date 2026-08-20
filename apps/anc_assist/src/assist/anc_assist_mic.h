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
#ifndef __ANC_ASSIST_MIC_H__
#define __ANC_ASSIST_MIC_H__

#include "anc_assist_defs.h"
#include "plat_types.h"
#include "hal_aud.h"
#include "app_anc_assist_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t anc_assist_mic_reset(void);
int32_t anc_assist_mic_set_app_cfg(enum AUD_IO_PATH_T path);
int32_t anc_assist_mic_set_anc_cfg(enum AUD_IO_PATH_T path, uint32_t vpu_ch_map);
int32_t anc_assist_mic_update_anc_cfg(uint32_t mic_ch_map, uint32_t _anc_vpu_cfg);
uint32_t anc_assist_spk_parser_anc_cfg(AncAssistConfig *cfg);
uint32_t anc_assist_mic_get_cfg(enum AUD_IO_PATH_T path);
uint32_t anc_assist_mic_get_ch_num(enum AUD_IO_PATH_T path);

int32_t anc_assist_mic_parser_index(enum AUD_IO_PATH_T path);
int32_t anc_assist_mic_parser_app_buf(void *buf, uint32_t *len, void *tmp_buf, uint32_t tmp_buf_len);
int32_t anc_assist_mic_parser_anc_buf(bool interval, enum AUD_IO_PATH_T path, float *anc_buf, uint32_t anc_frame_len, void *pcm_buf, uint32_t pcm_len);

#ifdef __cplusplus
}
#endif

#endif