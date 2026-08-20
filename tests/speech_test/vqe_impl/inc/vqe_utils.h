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
#ifndef __VQE_UTILS_H__
#define __VQE_UTILS_H__

#include "vqe_type.h"

#ifdef __cplusplus
extern "C" {
#endif

// memory operation
void vqe_memset(void *dst, int val, int size);

void vqe_memcpy(void *dst, void *src, int size);

// pcm operation


// interleave and non-interleave mode transfor
void vqe_gen_interleave(VQE_PCM_T *pcm_in[], VQE_PCM_T *pcm_out, int frame_len, int channel_num);

void vqe_gen_non_interleave(VQE_PCM_T *pcm_in, VQE_PCM_T *pcm_out[], int frame_len, int channel_num);

#ifdef __cplusplus
}
#endif

#endif