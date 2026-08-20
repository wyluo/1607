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
#include "vqe_type.h"
#include "arm_math.h"

void vqe_memset(void *dst, int val, int size)
{
    memset(dst, val, size);
}

void vqe_memcpy(void *dst, void *src, int size)
{
    memcpy(dst, src, size);
}

void vqe_gen_interleave(VQE_PCM_T *pcm_in[], VQE_PCM_T *pcm_out, int frame_len, int channel_num)
{
    for (int ch = 0; ch < channel_num; ch++) {
        for (int i=0; i<frame_len; i++) {
            pcm_out[channel_num * i + ch] = pcm_in[ch][i];
        }
    }
}

void vqe_gen_non_interleave(VQE_PCM_T *pcm_in, VQE_PCM_T *pcm_out[], int frame_len, int channel_num)
{
    for (int ch = 0; ch < channel_num; ch++) {
        for (int i=0; i<frame_len; i++) {
            pcm_out[ch][i] = pcm_in[channel_num * i + ch];
        }
    }
}