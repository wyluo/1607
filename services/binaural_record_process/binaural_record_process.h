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
#ifndef __BINAURAL_RECORD_PROCESS_H__
#define __BINAURAL_RECORD_PROCESS_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t binaural_record_process_init(uint32_t sample_rate, uint32_t bits, uint32_t ch_num, uint32_t frame_len, uint8_t *buf, uint32_t buf_size);
int32_t binaural_record_process_deinit(void);
int32_t binaural_record_process_run(void *_pcm_buf, uint32_t pcm_len);

#ifdef __cplusplus
}
#endif

#endif
