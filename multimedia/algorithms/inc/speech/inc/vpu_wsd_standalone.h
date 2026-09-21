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

#ifndef __VPU_WSD_STANDALONE_H__
#define __VPU_WSD_STANDALONE_H__

#include <stdint.h>
#include <stdbool.h>
#include "custom_allocator.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool debug_en;
    bool high_recall_mode_en;
    uint16_t talk_vpu_db_gap_judge_delay_cnt;
    uint16_t talk_vpu_db_gap_cal_delay_cnt;
    bool talk_vpu_db_gap_judge_en;
    float talk_vpu_db_gap_entry_thre;
    float talk_vpu_db_gap_exit_thre;
    float energy_threshold;
    float corr_threshold;
    float front_back_ratio;
    float prod_threshold;
    float stage2_prob_filter_thre;
} vpu_wsd_standalone_cfg_t;

typedef struct vpu_wsd_standalone_state_t_ vpu_wsd_standalone_state_t;

vpu_wsd_standalone_state_t *vpu_wsd_standalone_create(uint32_t sample_rate, uint32_t frame_len, vpu_wsd_standalone_cfg_t *cfg, custom_allocator *allocator);
void vpu_wsd_standalone_reset(vpu_wsd_standalone_state_t *st);
void vpu_wsd_standalone_destroy(vpu_wsd_standalone_state_t *st);
float vpu_nn_wsd_standalone_process_f32_output_prod(vpu_wsd_standalone_state_t *st, const float *ff, const float *ref, const float *pcm_in, float *pcm_out, uint32_t frame_len);
float vpu_nn_wsd_standalone_get_stage1_prob(void);
float vpu_nn_wsd_standalone_get_stage2_prob(void);
void vpu_wsd_standalone_high_recall_mode_enable(vpu_wsd_standalone_state_t *st);
void vpu_wsd_standalone_high_recall_mode_disable(vpu_wsd_standalone_state_t *st);

#ifdef __cplusplus
}
#endif

#endif
