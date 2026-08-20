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
#ifndef __AUDIO_PROCESS_MCPP_H__
#define __AUDIO_PROCESS_MCPP_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

int audio_process_mcpp_enable(bool en);

int32_t audio_process_mcpp_open(uint32_t sample_rate, uint32_t sample_bits, uint32_t frame_len, uint32_t ch_num);
int32_t audio_process_mcpp_close(void);
int32_t audio_process_mcpp_process(void *in, void *out, uint32_t pcm_len);

#ifdef __cplusplus
}
#endif

#endif /*__AUDIO_PROCESS_MCPP_H__*/