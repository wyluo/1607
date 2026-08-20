/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __AUDIO_PROCESS_CH_SELECT_H__
#define __AUDIO_PROCESS_CH_SELECT_H__

#ifdef AUDIO_PROCESS_STEREO_INPUT

#include <stdint.h>
#include "plat_types.h"
#include "hal_aud.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AUDIO_PROCESS_CH_SELECT_STEREO  = 0,
    AUDIO_PROCESS_CH_SELECT_LRMERGE = 1,
    AUDIO_PROCESS_CH_SELECT_LCHNL   = 2,
    AUDIO_PROCESS_CH_SELECT_RCHNL   = 3,
} AUDIO_PROCESS_CH_SELECT_T;

void audio_process_set_ch_select(AUDIO_PROCESS_CH_SELECT_T route);

AUDIO_PROCESS_CH_SELECT_T audio_process_get_ch_select(void);

void audio_process_ch_select_open(uint32_t sample_rate, enum AUD_BITS_T sample_bits);

void audio_process_ch_select_close(void);

void audio_process_ch_select_pre_dump(const uint8_t *buf, uint32_t frames,
                                      enum AUD_BITS_T bits);

void audio_process_ch_select_post_dump(const uint8_t *buf, uint32_t frames,
                                       enum AUD_BITS_T bits);

void audio_process_ch_select_run(uint8_t *buf, uint32_t frames,
                                 enum AUD_BITS_T bits);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_PROCESS_STEREO_INPUT */

#endif /* __AUDIO_PROCESS_CH_SELECT_H__ */
