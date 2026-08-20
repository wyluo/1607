/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#ifndef __VPU_VAD_H__
#define __VPU_VAD_H__

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "custom_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct{
    bool debug_en;
    float energy_threshold;
    float prod_threshold;
} vpu_vad_cfg_t;

typedef struct vpu_vad_state_t_ vpu_vad_state_t;

vpu_vad_state_t *vpu_vad_create(uint32_t sample_rate, uint32_t frame_len, vpu_vad_cfg_t *cfg, custom_allocator *allocator);
void vpu_vad_reset(vpu_vad_state_t *st);
void vpu_vad_destroy(vpu_vad_state_t *st);
int32_t vpu_vad_process(vpu_vad_state_t *st, const int16_t *pcm_in, uint32_t frame_len);
int32_t vpu_vad_process_q23(vpu_vad_state_t *st, const int32_t *pcm_in, uint32_t frame_len);
int32_t vpu_vad_process_f32(vpu_vad_state_t *st, const float *pcm_in, uint32_t frame_len);

#ifdef __cplusplus
}
#endif

#endif