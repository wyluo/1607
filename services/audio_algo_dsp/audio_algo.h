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
#ifndef __AUDIO_ALGO_H__
#define __AUDIO_ALGO_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct{
    uint32_t sample_rate;
    uint32_t frame_len;
    uint8_t num_channels;
    uint8_t bits_depth;
} audio_algo_dsp_cfg_t;

int32_t audio_algo_open(audio_algo_dsp_cfg_t *cfg);
int32_t audio_algo_close(void);
int32_t audio_algo_set_cfg(uint8_t *cfg, uint32_t len);
int32_t audio_algo_process(uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
