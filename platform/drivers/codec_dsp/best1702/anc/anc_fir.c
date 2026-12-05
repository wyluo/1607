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

#include <stdio.h>
#include <string.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_codec.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "analog.h"
#include "anc_process.h"
#include "hwtimer_list.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "system_utils.h"
#include "anc_internal.h"

#ifndef ANC_FIR_WITH_FADE
#define ANC_FIR_WITH_FADE
#endif

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;
POSSIBLY_UNUSED volatile static struct _anc_coef_ctrl *anc_coef_ctrl=(volatile struct _anc_coef_ctrl *)&codec->REG_48C;

volatile static uint32_t fir_sample_step = 12;
volatile static uint32_t fir_max_order = 160;

/* FIR hardware capacity in taps: one slot holds 1024 taps, two slots
 * combine into 2048 and all four into 4096. Names follow the existing
 * slot_mask_1024/2048/4096 vocabulary. A chip with a different slot
 * depth only changes ANC_FIR_TAPS_1024 here. */
#define ANC_FIR_TAPS_1024   (1024)
#define ANC_FIR_TAPS_2048   (2 * ANC_FIR_TAPS_1024)
#define ANC_FIR_TAPS_4096   (4 * ANC_FIR_TAPS_1024)
#define ANC_FIR_TAPS_MAX    ANC_FIR_TAPS_4096

#define MAX_FIR_LEN (512)

/* Slot init coefficient ~= +1.0 (Q23) */
#define ANC_FIR_DEFAULT_COEF0   (32767 * 256)

typedef enum {
    ANC_FIR_CH0 = 0,
    ANC_FIR_CH1,
    ANC_FIR_CH2,
    ANC_FIR_CH3,

    ANC_FIR_CH_QTY
} ANC_FIR_CH_T;

#define ANC_FIR_DEBUG_LOG  0
#if ANC_FIR_DEBUG_LOG
#define FIR_DBG_TRACE(...)   TRACE(__VA_ARGS__)
#else
#define FIR_DBG_TRACE(...)
#endif

POSSIBLY_UNUSED static bool g_fir0_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir1_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir2_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir3_ramp_enabled = false;

#ifdef ANC_FIR_WITH_FADE
#define CODEC_FIR_RAMP_STEP_MAX                   (1 << 20)
#define CODEC_FIR_GAIN_0dB                        (1 << 20)

#define FIR_COEF_USING                            (1 << 0)
#define FIR_SWAP_COEF_USING                       (1 << 1)
#define FIR_GAIN_UPDATE_RETRY_TIMES               (3)

static uint32_t g_anc_fir_ramp_ms_new = 10;
static uint32_t g_anc_fir_ramp_step_curr = 279;

enum CODEC_FIR_RAMP_INTVL_T {
    CODEC_FIR_RAMP_INTVL_1_SAMP = 0, //default:each sample update gain
    CODEC_FIR_RAMP_INTVL_2_SAMP,
    CODEC_FIR_RAMP_INTVL_4_SAMP,
    CODEC_FIR_RAMP_INTVL_8_SAMP,
    CODEC_FIR_RAMP_INTVL_16_SAMP,

    CODEC_FIR_RAMP_INTVL_QTY,
};

static uint32_t anc_fir_ramp_get_step(uint32_t sample_rate, uint32_t ramp_ms)
{
    return CODEC_FIR_RAMP_STEP_MAX * (1 << CODEC_FIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
}
#endif

/*******************************FIR hardware filter*********************************/
static bool anc_fir_open_flag = 0;

static bool ff_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_ff_filtes_l_old;

static bool fb_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_fb_filtes_l_old;

static bool ff1_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_ff1_filtes_l_old;

static bool ff_r_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_ff_filtes_r_old;

static bool fb_r_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_fb_filtes_r_old;

static bool tt_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_tt_filtes_l_old;

static bool tt_r_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_tt_filtes_r_old;

static bool mc_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_mc_filtes_l_old;

static bool mc_r_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_mc_filtes_r_old;

static bool ff1_r_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_ff1_filtes_r_old;

static bool mc1_l_fir_open_flag = 0;
static aud_fir_item POSSIBLY_UNUSED fir_mc1_filtes_l_old;

typedef enum {
    ANC_FIR_PATH_FF_L = 0,
    ANC_FIR_PATH_FB_L,
    ANC_FIR_PATH_TT_L,
    ANC_FIR_PATH_FF1_R,
    ANC_FIR_PATH_MC_R,
    ANC_FIR_PATH_TT_R,
    ANC_FIR_PATH_FB_R,
    ANC_FIR_PATH_FF_R,
    ANC_FIR_PATH_MC1_L,
    ANC_FIR_PATH_MC_L,
    ANC_FIR_PATH_FF1_L,
    ANC_FIR_PATH_QTY,
} anc_fir_path_t;

typedef struct {
    bool valid;
    anc_fir_path_t path;
    enum ANC_TYPE_T anc_type;
    uint32_t ch_map;
    uint32_t taps;
    uint32_t fir_slot_mask;
    uint32_t override_slot_mask;
    uint32_t primary_slot_mask;
    uint32_t fallback_slot_mask;
    uint32_t selected_slot_mask;
} anc_fir_alloc_req_t;

typedef struct {
    anc_fir_alloc_status_t status;
    anc_fir_path_t fail_path;
    uint32_t fail_slot_mask;
} anc_fir_alloc_result_t;

typedef struct {
    bool cap_1024;
    bool cap_2048;
    bool cap_4096;
    bool cap_mixed;
    uint32_t slot_mask_1024;
    uint32_t slot_mask_2048;
    uint32_t slot_mask_4096;
    uint32_t override_slot_mask;
    uint32_t override_taps_max;
    uint32_t fallback_priority;
} anc_fir_path_policy_t;

typedef struct {
    volatile int32_t *coef_buf;
    volatile int32_t *coef_buf_swap;
    volatile int32_t *sample_buf;
    bool *ramp_enabled;
    uint32_t coef_sel_mask;
    uint32_t coef_sel_reg_off;
    uint32_t order_reg_offset;
    uint32_t order_reg_fir1_mask;
    uint32_t stream_enable_mask;
    uint32_t stream_en_reg_off;
    uint32_t gain_reg_offset;
    uint32_t gain_sel_mask;
    uint32_t gain_sel_shift;
    bool pdu_fs_swap;
    int32_t default_coef0;
    struct {
        uint32_t reg_off;
        uint32_t mask;
        uint32_t shift;
    } sample_step;
    struct {
        uint32_t mst_en_reg_off;
        uint32_t mst_en_bit;
        uint32_t slv_en_reg_off;
        uint32_t slv_en_bit;
        uint32_t cnt_reg_off;
        uint32_t cnt_mask;
        uint32_t cnt_shift;
    } comb;
    struct {
        uint32_t gain_ctrl_reg_off;
        uint32_t update_ctrl_reg_off;
        uint32_t gain_en_bit;
        uint32_t merge_en_bit;
        uint32_t gain_update_bit;
        uint32_t gain_update_swap_bit;
        uint32_t gain_sel_bit;
        uint32_t gain_sel_swap_bit;
        uint32_t ramp_en_bit;
        uint32_t ramp_en_swap_bit;
        uint32_t ramp_cfg_update_bit;
        uint32_t ramp_cfg_update_swap_bit;
        uint32_t fine_gain_reg_off;
        uint32_t fine_gain_swap_reg_off;
        uint32_t fine_gain_mask;
        uint32_t fine_gain_shift;
    } fade;
} anc_fir_slot_hw_desc_t;

typedef struct {
    uint32_t ctrl_reg_offset;
    uint32_t ctrl_enable_mask;
    uint32_t ctrl_sel_reg_offset;
    uint32_t ctrl_sel_mask;
    uint32_t ctrl_sel_value;
    uint32_t order_reg_offset;
    uint32_t order_field_mask;
    uint32_t order_field_shift;
    uint32_t stream_enable_mask;
    uint32_t stream_enable_mask_2048;
    uint32_t stream_enable_mask_4096;
} anc_fir_path_hw_desc_t;

typedef struct {
    anc_fir_path_t path;
    enum ANC_TYPE_T anc_type;
    uint32_t ch_map_bit;
    bool *open_flag;
    aud_fir_item *old_filter;
    uint32_t cfg_filter_offset;
} anc_fir_path_desc_t;

typedef struct {
    anc_fir_path_t path;
    ANC_FIR_CH_T slot;
    anc_fir_path_hw_desc_t hw;
} anc_fir_route_desc_t;

typedef struct {
    anc_fir_path_t path;
    uint32_t taps_min_exclusive;
    ANC_FIR_CH_T slot;
} anc_fir_route_rule_t;

typedef enum {
    ANC_FIR_COMB_LAYOUT_NONE = 0,
    ANC_FIR_COMB_LAYOUT_SINGLE_1024,
    ANC_FIR_COMB_LAYOUT_SINGLE_2048,
    ANC_FIR_COMB_LAYOUT_DUAL_2048,
    ANC_FIR_COMB_LAYOUT_MIXED_2048_1024,
    ANC_FIR_COMB_LAYOUT_FULL_4096,
} anc_fir_comb_layout_t;

typedef enum {
    ANC_FIR_COMB_PAIR_CH0_CH1 = 0,
    ANC_FIR_COMB_PAIR_CH2_CH3,
    ANC_FIR_COMB_PAIR_QTY,
} anc_fir_comb_pair_t;

typedef struct {
    anc_fir_comb_layout_t layout;
    bool mixed_layout;
    anc_fir_comb_pair_t mixed_pair;
    bool single_en[ANC_FIR_CH_QTY];
    bool pair_2048_en[ANC_FIR_COMB_PAIR_QTY];
    anc_fir_path_t slot_path[ANC_FIR_CH_QTY];
} anc_fir_comb_plan_t;

static uint32_t anc_fir_active_selected_slot_mask[ANC_FIR_PATH_QTY];

static const anc_fir_path_policy_t anc_fir_path_policies[ANC_FIR_PATH_QTY] = {
    [ANC_FIR_PATH_FF_L] = {
        .cap_1024 = true, .cap_2048 = true, .cap_4096 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH0),
        .slot_mask_2048 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1),
        .slot_mask_4096 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .fallback_priority = 8,
    },
    [ANC_FIR_PATH_FB_L] = {
        .cap_1024 = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH1),
        .fallback_priority = 4,
    },
    [ANC_FIR_PATH_TT_L] = {
        .cap_1024 = true, .cap_2048 = true, .cap_4096 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH0),
        .slot_mask_2048 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1),
        .slot_mask_4096 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .fallback_priority = 9,
    },
    [ANC_FIR_PATH_FF1_R] = {
        .cap_1024 = true, .cap_2048 = true, .cap_4096 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH0),
        .slot_mask_2048 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1),
        .slot_mask_4096 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .fallback_priority = 2,
    },
    [ANC_FIR_PATH_MC_R] = {
        .cap_1024 = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH1),
        .fallback_priority = 3,
    },
    [ANC_FIR_PATH_TT_R] = {
        .cap_1024 = true, .cap_2048 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH2),
        .slot_mask_2048 = (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .fallback_priority = 6,
    },
    [ANC_FIR_PATH_FB_R] = {
        .cap_1024 = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH3),
        .fallback_priority = 7,
    },
    [ANC_FIR_PATH_FF_R] = {
        .cap_1024 = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH3),
        .fallback_priority = 5,
    },
    [ANC_FIR_PATH_MC1_L] = {
        .cap_1024 = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH3),
        .fallback_priority = 10,
    },
    [ANC_FIR_PATH_MC_L] = {
        .cap_1024 = true, .cap_2048 = true, .cap_4096 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH2),
        .slot_mask_2048 = ((1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1)) | ((1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3)),
        .slot_mask_4096 = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .override_slot_mask = (1 << ANC_FIR_CH2),
        .override_taps_max = 1024,
        .fallback_priority = 0,
    },
    [ANC_FIR_PATH_FF1_L] = {
        .cap_1024 = true, .cap_2048 = true, .cap_mixed = true,
        .slot_mask_1024 = (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2),
        .slot_mask_2048 = (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3),
        .override_slot_mask = (1 << ANC_FIR_CH2),
        .override_taps_max = 1024,
        .fallback_priority = 1,
    },
};

/* ---------------- Slot hardware descriptors (per-FIR-slot register map) ---------------- */

static const anc_fir_slot_hw_desc_t anc_fir_slot_hw_descs[ANC_FIR_CH_QTY] = {
    [ANC_FIR_CH0] = {
        .coef_buf = ANC_FIR0_COEFS,
        .coef_buf_swap = ANC_FIR0_COEFS_SWAP,
        .sample_buf = ANC_FIR0_SAMPLE,
        .ramp_enabled = &g_fir0_ramp_enabled,
        .coef_sel_mask = CODEC_ANC_COEF_SEL_FIR_CH0,
        .coef_sel_reg_off = offsetof(struct CODEC_T, REG_104),
        .order_reg_offset = offsetof(struct CODEC_T, REG_108),
        .order_reg_fir1_mask = CODEC_STREAM0_FIR1_CH0,
        .stream_enable_mask = CODEC_FIR_STREAM_ENABLE_CH0,
        .stream_en_reg_off = offsetof(struct CODEC_T, REG_100),
        .gain_reg_offset = offsetof(struct CODEC_T, REG_10C),
        .gain_sel_mask = CODEC_FIR_GAIN_SEL_CH0_MASK,
        .gain_sel_shift = CODEC_FIR_GAIN_SEL_CH0_SHIFT,
        .pdu_fs_swap = false,
        .default_coef0 = ANC_FIR_DEFAULT_COEF0,
        .sample_step = {
            .reg_off = offsetof(struct CODEC_T, REG_BDC),
            .mask = CODEC_FIR_SAMPLE_STEP_CH0_MASK,
            .shift = CODEC_FIR_SAMPLE_STEP_CH0_SHIFT,
        },
        .comb = {
            .mst_en_reg_off = offsetof(struct CODEC_T, REG_158),
            .mst_en_bit = CODEC_FIR_COMB_MST_EN_CH0,
            .slv_en_reg_off = offsetof(struct CODEC_T, REG_BDC),
            .slv_en_bit = CODEC_FIR_COMB_SLV_EN_CH0,
            .cnt_reg_off = offsetof(struct CODEC_T, REG_158),
            .cnt_mask = CODEC_FIR_COMB_CNT_CH0_MASK,
            .cnt_shift = CODEC_FIR_COMB_CNT_CH0_SHIFT,
        },
        .fade = {
            .gain_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE0),
            .update_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE4),
            .gain_en_bit = CODEC_FIR_FINE_GAIN_EN_CH0,
            .merge_en_bit = CODEC_FIR_MERGE_EN_CH0,
            .gain_update_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH0,
            .gain_update_swap_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP,
            .gain_sel_bit = CODEC_FIR_FINE_GAIN_SEL_CH0,
            .gain_sel_swap_bit = CODEC_FIR_FINE_GAIN_SEL_CH0_SWAP,
            .ramp_en_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH0,
            .ramp_en_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH0_SWAP,
            .ramp_cfg_update_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0,
            .ramp_cfg_update_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0_SWAP,
            .fine_gain_reg_off = offsetof(struct CODEC_T, REG_BEC),
            .fine_gain_swap_reg_off = offsetof(struct CODEC_T, REG_BFC),
            .fine_gain_mask = CODEC_FIR_FINE_GAIN_CH0_MASK,
            .fine_gain_shift = CODEC_FIR_FINE_GAIN_CH0_SHIFT,
        },
    },
    [ANC_FIR_CH1] = {
        .coef_buf = ANC_FIR1_COEFS,
        .coef_buf_swap = ANC_FIR1_COEFS_SWAP,
        .sample_buf = ANC_FIR1_SAMPLE,
        .ramp_enabled = &g_fir1_ramp_enabled,
        .coef_sel_mask = CODEC_ANC_COEF_SEL_FIR_CH1,
        .coef_sel_reg_off = offsetof(struct CODEC_T, REG_104),
        .order_reg_offset = offsetof(struct CODEC_T, REG_110),
        .order_reg_fir1_mask = CODEC_STREAM0_FIR1_CH1,
        .stream_enable_mask = CODEC_FIR_STREAM_ENABLE_CH1,
        .stream_en_reg_off = offsetof(struct CODEC_T, REG_100),
        .gain_reg_offset = offsetof(struct CODEC_T, REG_114),
        .gain_sel_mask = CODEC_FIR_GAIN_SEL_CH1_MASK,
        .gain_sel_shift = CODEC_FIR_GAIN_SEL_CH1_SHIFT,
        .pdu_fs_swap = false,
        .default_coef0 = ANC_FIR_DEFAULT_COEF0,
        .sample_step = {
            .reg_off = offsetof(struct CODEC_T, REG_BDC),
            .mask = CODEC_FIR_SAMPLE_STEP_CH1_MASK,
            .shift = CODEC_FIR_SAMPLE_STEP_CH1_SHIFT,
        },
        .comb = {
            .mst_en_reg_off = offsetof(struct CODEC_T, REG_158),
            .mst_en_bit = CODEC_FIR_COMB_MST_EN_CH1,
            .slv_en_reg_off = offsetof(struct CODEC_T, REG_BDC),
            .slv_en_bit = CODEC_FIR_COMB_SLV_EN_CH1,
            .cnt_reg_off = offsetof(struct CODEC_T, REG_158),
            .cnt_mask = CODEC_FIR_COMB_CNT_CH0_MASK,
            .cnt_shift = CODEC_FIR_COMB_CNT_CH0_SHIFT,
        },
        .fade = {
            .gain_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE0),
            .update_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE4),
            .gain_en_bit = CODEC_FIR_FINE_GAIN_EN_CH1,
            .merge_en_bit = CODEC_FIR_MERGE_EN_CH1,
            .gain_update_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH1,
            .gain_update_swap_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH1_SWAP,
            .gain_sel_bit = CODEC_FIR_FINE_GAIN_SEL_CH1,
            .gain_sel_swap_bit = CODEC_FIR_FINE_GAIN_SEL_CH1_SWAP,
            .ramp_en_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH1,
            .ramp_en_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH1_SWAP,
            .ramp_cfg_update_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH1,
            .ramp_cfg_update_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH1_SWAP,
            .fine_gain_reg_off = offsetof(struct CODEC_T, REG_BF0),
            .fine_gain_swap_reg_off = offsetof(struct CODEC_T, REG_C00),
            .fine_gain_mask = CODEC_FIR_FINE_GAIN_CH1_MASK,
            .fine_gain_shift = CODEC_FIR_FINE_GAIN_CH1_SHIFT,
        },
    },
    [ANC_FIR_CH2] = {
        .coef_buf = ANC_FIR2_COEFS,
        .coef_buf_swap = ANC_FIR2_COEFS_SWAP,
        .sample_buf = ANC_FIR2_SAMPLE,
        .ramp_enabled = &g_fir2_ramp_enabled,
        .coef_sel_mask = CODEC_ANC_COEF_SEL_FIR_CH2,
        .coef_sel_reg_off = offsetof(struct CODEC_T, REG_104),
        .order_reg_offset = offsetof(struct CODEC_T, REG_118),
        .order_reg_fir1_mask = CODEC_STREAM0_FIR1_CH2,
        .stream_enable_mask = CODEC_FIR_STREAM_ENABLE_CH2,
        .stream_en_reg_off = offsetof(struct CODEC_T, REG_100),
        .gain_reg_offset = offsetof(struct CODEC_T, REG_11C),
        .gain_sel_mask = CODEC_FIR_GAIN_SEL_CH2_MASK,
        .gain_sel_shift = CODEC_FIR_GAIN_SEL_CH2_SHIFT,
        .pdu_fs_swap = true,
        .default_coef0 = ANC_FIR_DEFAULT_COEF0,
        .sample_step = {
            .reg_off = offsetof(struct CODEC_T, REG_BDC),
            .mask = CODEC_FIR_SAMPLE_STEP_CH2_MASK,
            .shift = CODEC_FIR_SAMPLE_STEP_CH2_SHIFT,
        },
        .comb = {
            .mst_en_reg_off = offsetof(struct CODEC_T, REG_158),
            .mst_en_bit = CODEC_FIR_COMB_MST_EN_CH2,
            .slv_en_reg_off = offsetof(struct CODEC_T, REG_BDC),
            .slv_en_bit = CODEC_FIR_COMB_SLV_EN_CH2,
            .cnt_reg_off = offsetof(struct CODEC_T, REG_158),
            .cnt_mask = CODEC_FIR_COMB_CNT_CH2_MASK,
            .cnt_shift = CODEC_FIR_COMB_CNT_CH2_SHIFT,
        },
        .fade = {
            .gain_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE0),
            .update_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE4),
            .gain_en_bit = CODEC_FIR_FINE_GAIN_EN_CH2,
            .merge_en_bit = CODEC_FIR_MERGE_EN_CH2,
            .gain_update_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH2,
            .gain_update_swap_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH2_SWAP,
            .gain_sel_bit = CODEC_FIR_FINE_GAIN_SEL_CH2,
            .gain_sel_swap_bit = CODEC_FIR_FINE_GAIN_SEL_CH2_SWAP,
            .ramp_en_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH2,
            .ramp_en_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH2_SWAP,
            .ramp_cfg_update_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH2,
            .ramp_cfg_update_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH2_SWAP,
            .fine_gain_reg_off = offsetof(struct CODEC_T, REG_BF4),
            .fine_gain_swap_reg_off = offsetof(struct CODEC_T, REG_C04),
            .fine_gain_mask = CODEC_FIR_FINE_GAIN_CH2_MASK,
            .fine_gain_shift = CODEC_FIR_FINE_GAIN_CH2_SHIFT,
        },
    },
    [ANC_FIR_CH3] = {
        .coef_buf = ANC_FIR3_COEFS,
        .coef_buf_swap = ANC_FIR3_COEFS_SWAP,
        .sample_buf = ANC_FIR3_SAMPLE,
        .ramp_enabled = &g_fir3_ramp_enabled,
        .coef_sel_mask = CODEC_ANC_COEF_SEL_FIR_CH3,
        .coef_sel_reg_off = offsetof(struct CODEC_T, REG_104),
        .order_reg_offset = offsetof(struct CODEC_T, REG_120),
        .order_reg_fir1_mask = CODEC_STREAM0_FIR1_CH3,
        .stream_enable_mask = CODEC_FIR_STREAM_ENABLE_CH3,
        .stream_en_reg_off = offsetof(struct CODEC_T, REG_100),
        .gain_reg_offset = offsetof(struct CODEC_T, REG_124),
        .gain_sel_mask = CODEC_FIR_GAIN_SEL_CH3_MASK,
        .gain_sel_shift = CODEC_FIR_GAIN_SEL_CH3_SHIFT,
        .pdu_fs_swap = true,
        .default_coef0 = ANC_FIR_DEFAULT_COEF0,
        .sample_step = {
            .reg_off = offsetof(struct CODEC_T, REG_BDC),
            .mask = CODEC_FIR_SAMPLE_STEP_CH3_MASK,
            .shift = CODEC_FIR_SAMPLE_STEP_CH3_SHIFT,
        },
        .comb = {
            .mst_en_reg_off = offsetof(struct CODEC_T, REG_158),
            .mst_en_bit = CODEC_FIR_COMB_MST_EN_CH3,
            .slv_en_reg_off = offsetof(struct CODEC_T, REG_BDC),
            .slv_en_bit = CODEC_FIR_COMB_SLV_EN_CH3,
            .cnt_reg_off = offsetof(struct CODEC_T, REG_158),
            .cnt_mask = CODEC_FIR_COMB_CNT_CH2_MASK,
            .cnt_shift = CODEC_FIR_COMB_CNT_CH2_SHIFT,
        },
        .fade = {
            .gain_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE0),
            .update_ctrl_reg_off = offsetof(struct CODEC_T, REG_BE4),
            .gain_en_bit = CODEC_FIR_FINE_GAIN_EN_CH3,
            .merge_en_bit = CODEC_FIR_MERGE_EN_CH3,
            .gain_update_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH3,
            .gain_update_swap_bit = CODEC_FIR_FINE_GAIN_UPDATE_CH3_SWAP,
            .gain_sel_bit = CODEC_FIR_FINE_GAIN_SEL_CH3,
            .gain_sel_swap_bit = CODEC_FIR_FINE_GAIN_SEL_CH3_SWAP,
            .ramp_en_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH3,
            .ramp_en_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_EN_CH3_SWAP,
            .ramp_cfg_update_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH3,
            .ramp_cfg_update_swap_bit = CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH3_SWAP,
            .fine_gain_reg_off = offsetof(struct CODEC_T, REG_BF8),
            .fine_gain_swap_reg_off = offsetof(struct CODEC_T, REG_C08),
            .fine_gain_mask = CODEC_FIR_FINE_GAIN_CH3_MASK,
            .fine_gain_shift = CODEC_FIR_FINE_GAIN_CH3_SHIFT,
        },
    },
};

static uint32_t anc_fir_slot_get_coef_using(ANC_FIR_CH_T slot)
{
    switch (slot) {
    case ANC_FIR_CH0: return anc_coef_ctrl->fir0_coef_using;
    case ANC_FIR_CH1: return anc_coef_ctrl->fir1_coef_using;
    case ANC_FIR_CH2: return anc_coef_ctrl->fir2_coef_using;
    case ANC_FIR_CH3: return anc_coef_ctrl->fir3_coef_using;
    default: return 0;
    }
}

static const anc_fir_path_desc_t anc_fir_path_descs[] = {
    { ANC_FIR_PATH_FF_L,  ANC_FEEDFORWARD,  AUD_CHANNEL_MAP_CH0, &ff_l_fir_open_flag,  &fir_ff_filtes_l_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_ff_l) },
    { ANC_FIR_PATH_FB_L,  ANC_FEEDBACK,     AUD_CHANNEL_MAP_CH0, &fb_l_fir_open_flag,  &fir_fb_filtes_l_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_fb_l) },
    { ANC_FIR_PATH_TT_L,  ANC_TALKTHRU,     AUD_CHANNEL_MAP_CH0, &tt_l_fir_open_flag,  &fir_tt_filtes_l_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_tt_l) },
    { ANC_FIR_PATH_FF1_R, ANC_FEEDFORWARD1, AUD_CHANNEL_MAP_CH1, &ff1_r_fir_open_flag, &fir_ff1_filtes_r_old, offsetof(struct_anc_fir_cfg, anc_fir_cfg_ff1_r) },
    { ANC_FIR_PATH_MC_R,  ANC_MUSICCANCLE,  AUD_CHANNEL_MAP_CH1, &mc_r_fir_open_flag,  &fir_mc_filtes_r_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_mc_r) },
    { ANC_FIR_PATH_TT_R,  ANC_TALKTHRU,     AUD_CHANNEL_MAP_CH1, &tt_r_fir_open_flag,  &fir_tt_filtes_r_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_tt_r) },
    { ANC_FIR_PATH_FB_R,  ANC_FEEDBACK,     AUD_CHANNEL_MAP_CH1, &fb_r_fir_open_flag,  &fir_fb_filtes_r_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_fb_r) },
    { ANC_FIR_PATH_FF_R,  ANC_FEEDFORWARD,  AUD_CHANNEL_MAP_CH1, &ff_r_fir_open_flag,  &fir_ff_filtes_r_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_ff_r) },
    { ANC_FIR_PATH_MC1_L, ANC_MUSICCANCLE1, AUD_CHANNEL_MAP_CH0, &mc1_l_fir_open_flag, &fir_mc1_filtes_l_old, offsetof(struct_anc_fir_cfg, anc_fir_cfg_mc1_l) },
    { ANC_FIR_PATH_MC_L,  ANC_MUSICCANCLE,  AUD_CHANNEL_MAP_CH0, &mc_l_fir_open_flag,  &fir_mc_filtes_l_old,  offsetof(struct_anc_fir_cfg, anc_fir_cfg_mc_l) },
    { ANC_FIR_PATH_FF1_L, ANC_FEEDFORWARD1, AUD_CHANNEL_MAP_CH0, &ff1_l_fir_open_flag, &fir_ff1_filtes_l_old, offsetof(struct_anc_fir_cfg, anc_fir_cfg_ff1_l) },
};

static const anc_fir_route_desc_t anc_fir_route_descs[] = {
    {
        ANC_FIR_PATH_FF_L,
        ANC_FIR_CH0,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_FF_CH0_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_108),
            CODEC_FIR_ORDER_CH0_MASK,
            CODEC_FIR_ORDER_CH0_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH0,
            CODEC_FIR_STREAM_ENABLE_CH1,
            CODEC_FIR_STREAM_ENABLE_CH2 | CODEC_FIR_STREAM_ENABLE_CH3
        }
    },
    {
        ANC_FIR_PATH_FB_L,
        ANC_FIR_CH1,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_FB_CH0_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_110),
            CODEC_FIR_ORDER_CH1_MASK,
            CODEC_FIR_ORDER_CH1_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH1,
            0,
            0
        }
    },
    {
        ANC_FIR_PATH_TT_L,
        ANC_FIR_CH0,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_TT_CH0_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_108),
            CODEC_FIR_ORDER_CH0_MASK,
            CODEC_FIR_ORDER_CH0_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH0,
            CODEC_FIR_STREAM_ENABLE_CH1,
            CODEC_FIR_STREAM_ENABLE_CH2 | CODEC_FIR_STREAM_ENABLE_CH3
        }
    },
    {
        ANC_FIR_PATH_FF1_R,
        ANC_FIR_CH0,
        {
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_FF1_CH1_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_108),
            CODEC_FIR_ORDER_CH0_MASK,
            CODEC_FIR_ORDER_CH0_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH0,
            CODEC_FIR_STREAM_ENABLE_CH1,
            CODEC_FIR_STREAM_ENABLE_CH2 | CODEC_FIR_STREAM_ENABLE_CH3
        }
    },
    {
        ANC_FIR_PATH_MC_R,
        ANC_FIR_CH1,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_MM_CH1_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_110),
            CODEC_FIR_ORDER_CH1_MASK,
            CODEC_FIR_ORDER_CH1_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH1,
            0,
            0
        }
    },
    {
        ANC_FIR_PATH_TT_R,
        ANC_FIR_CH2,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_TT_CH1_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_118),
            CODEC_FIR_ORDER_CH2_MASK,
            CODEC_FIR_ORDER_CH2_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH2,
            CODEC_FIR_STREAM_ENABLE_CH3,
            0
        }
    },
    {
        ANC_FIR_PATH_FB_R,
        ANC_FIR_CH3,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_FB_CH1_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_120),
            CODEC_FIR_ORDER_CH3_MASK,
            CODEC_FIR_ORDER_CH3_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH3,
            0,
            0
        }
    },
    {
        ANC_FIR_PATH_FF_R,
        ANC_FIR_CH3,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_FF_CH1_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_120),
            CODEC_FIR_ORDER_CH3_MASK,
            CODEC_FIR_ORDER_CH3_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH3,
            CODEC_FIR_STREAM_ENABLE_CH2,
            0
        }
    },
    {
        ANC_FIR_PATH_MC1_L,
        ANC_FIR_CH3,
        {
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_MM1_CH0_FIR_EN,
            0,
            0,
            0,
            offsetof(struct CODEC_T, REG_120),
            CODEC_FIR_ORDER_CH3_MASK,
            CODEC_FIR_ORDER_CH3_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH3,
            0,
            0
        }
    },
    {
        ANC_FIR_PATH_MC_L,
        ANC_FIR_CH0,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_MM_CH0_FIR_EN,
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_MM_CH0_FIR_SEL,
            CODEC_CODEC_MM_CH0_FIR_SEL,
            offsetof(struct CODEC_T, REG_108),
            CODEC_FIR_ORDER_CH0_MASK,
            CODEC_FIR_ORDER_CH0_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH0,
            CODEC_FIR_STREAM_ENABLE_CH1,
            CODEC_FIR_STREAM_ENABLE_CH2 | CODEC_FIR_STREAM_ENABLE_CH3
        }
    },
    {
        ANC_FIR_PATH_MC_L,
        ANC_FIR_CH2,
        {
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_MM_CH0_FIR_EN,
            offsetof(struct CODEC_T, REG_0D0),
            CODEC_CODEC_MM_CH0_FIR_SEL,
            0,
            offsetof(struct CODEC_T, REG_118),
            CODEC_FIR_ORDER_CH2_MASK,
            CODEC_FIR_ORDER_CH2_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH2,
            CODEC_FIR_STREAM_ENABLE_CH3,
            0
        }
    },
    {
        ANC_FIR_PATH_FF1_L,
        ANC_FIR_CH1,
        {
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_FF1_CH0_FIR_EN,
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_FF1_CH0_FIR_SEL,
            0,
            offsetof(struct CODEC_T, REG_110),
            CODEC_FIR_ORDER_CH1_MASK,
            CODEC_FIR_ORDER_CH1_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH1,
            0,
            0
        }
    },
    {
        ANC_FIR_PATH_FF1_L,
        ANC_FIR_CH2,
        {
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_FF1_CH0_FIR_EN,
            offsetof(struct CODEC_T, REG_904),
            CODEC_CODEC_FF1_CH0_FIR_SEL,
            CODEC_CODEC_FF1_CH0_FIR_SEL,
            offsetof(struct CODEC_T, REG_118),
            CODEC_FIR_ORDER_CH2_MASK,
            CODEC_FIR_ORDER_CH2_SHIFT,
            CODEC_FIR_STREAM_ENABLE_CH2,
            CODEC_FIR_STREAM_ENABLE_CH3,
            0
        }
    },
};

static const anc_fir_route_rule_t anc_fir_route_rules[] = {
    { ANC_FIR_PATH_FF1_L, 1024, ANC_FIR_CH2 },
};

static uint32_t anc_fir_get_fallback_priority(anc_fir_path_t path)
{
    if (path >= ANC_FIR_PATH_QTY) {
        return UINT32_MAX;
    }

    return anc_fir_path_policies[path].fallback_priority;
}

static uint32_t anc_fir_build_fallback_req_order(const anc_fir_alloc_req_t *reqs,
                                                 uint32_t req_num, uint32_t *order_buf,
                                                 uint32_t order_buf_num)
{
    uint32_t i;
    uint32_t count = 0;

    for (i = 0; i < req_num && count < order_buf_num; i++) {
        if (!reqs[i].valid || reqs[i].taps == 0 || reqs[i].fallback_slot_mask == 0) {
            continue;
        }
        order_buf[count++] = i;
    }

    for (i = 0; i < count; i++) {
        uint32_t j;

        for (j = i + 1; j < count; j++) {
            uint32_t pri_i = anc_fir_get_fallback_priority(reqs[order_buf[i]].path);
            uint32_t pri_j = anc_fir_get_fallback_priority(reqs[order_buf[j]].path);

            if (pri_j < pri_i) {
                uint32_t tmp = order_buf[i];
                order_buf[i] = order_buf[j];
                order_buf[j] = tmp;
            }
        }
    }

    return count;
}

static uint32_t anc_fir_get_slot_mask(anc_fir_path_t path, uint32_t taps)
{
    if (path >= ANC_FIR_PATH_QTY || taps > ANC_FIR_TAPS_MAX || taps == 0) {
        return 0;
    }

    if (taps > ANC_FIR_TAPS_2048) {
        return anc_fir_path_policies[path].slot_mask_4096;
    }

    if (taps > ANC_FIR_TAPS_1024) {
        return anc_fir_path_policies[path].slot_mask_2048;
    }

    return anc_fir_path_policies[path].slot_mask_1024;
}

static uint32_t anc_fir_get_override_slot_mask(anc_fir_path_t path, uint32_t taps)
{
    const anc_fir_path_policy_t *policy;

    if (path >= ANC_FIR_PATH_QTY) {
        return 0;
    }

    policy = &anc_fir_path_policies[path];

    if (policy->override_slot_mask == 0) {
        return 0;
    }
    if (policy->override_taps_max != 0 && taps > policy->override_taps_max) {
        return 0;
    }

    return policy->override_slot_mask;
}

static anc_fir_alloc_result_t anc_fir_alloc_validate(const anc_fir_alloc_req_t *reqs, uint32_t req_num)
{
    anc_fir_alloc_result_t result;
    uint32_t i;
    uint32_t j;

    result.status = ANC_FIR_ALLOC_OK;
    result.fail_path = ANC_FIR_PATH_QTY;
    result.fail_slot_mask = 0;

    for (i = 0; i < req_num; i++) {
        if (!reqs[i].valid || reqs[i].taps == 0) {
            continue;
        }
        if (reqs[i].fir_slot_mask == 0) {
            result.status = ANC_FIR_ALLOC_ERR_UNSUPPORTED_PATH;
            result.fail_path = reqs[i].path;
            return result;
        }
        if (reqs[i].fir_slot_mask >= (1 << ANC_FIR_CH_QTY)) {
            result.status = ANC_FIR_ALLOC_ERR_SLOT_CONFLICT;
            result.fail_path = reqs[i].path;
            result.fail_slot_mask = reqs[i].fir_slot_mask;
            return result;
        }
        if (reqs[i].taps > ANC_FIR_TAPS_MAX) {
            result.status = ANC_FIR_ALLOC_ERR_UNSUPPORTED_TAPS;
            result.fail_path = reqs[i].path;
            return result;
        }

        //Need to check validate
        for (j = i + 1; j < req_num; j++) {
            if (!reqs[j].valid || reqs[j].taps == 0) {
                continue;
            }
            if (reqs[i].anc_type == reqs[j].anc_type && reqs[i].ch_map == reqs[j].ch_map) {
                result.status = ANC_FIR_ALLOC_ERR_PATH_CONFLICT;
                result.fail_path = reqs[j].path;
                return result;
            }
            if (reqs[i].fir_slot_mask & reqs[j].fir_slot_mask) {
                result.status = ANC_FIR_ALLOC_ERR_SLOT_CONFLICT;
                result.fail_path = reqs[j].path;
                result.fail_slot_mask = reqs[i].fir_slot_mask & reqs[j].fir_slot_mask;
                return result;
            }
        }
    }

    return result;
}

static void anc_fir_slot_set_coef_using(ANC_FIR_CH_T slot, uint32_t value)
{
    switch (slot) {
    case ANC_FIR_CH0:
        anc_coef_ctrl->fir0_coef_using = value;
        break;
    case ANC_FIR_CH1:
        anc_coef_ctrl->fir1_coef_using = value;
        break;
    case ANC_FIR_CH2:
        anc_coef_ctrl->fir2_coef_using = value;
        break;
    case ANC_FIR_CH3:
        anc_coef_ctrl->fir3_coef_using = value;
        break;
    default:
        break;
    }
}

static inline volatile uint32_t *anc_fir_reg_ptr(uint32_t offset)
{
    return (volatile uint32_t *)((uint8_t *)codec + offset);
}

static inline void anc_fir_reg_clear_bits(uint32_t offset, uint32_t mask)
{
    volatile uint32_t *reg = anc_fir_reg_ptr(offset);
    *reg &= ~mask;
}

static inline void anc_fir_reg_set_field(uint32_t offset, uint32_t mask,
                                         uint32_t shift, uint32_t value)
{
    volatile uint32_t *reg = anc_fir_reg_ptr(offset);
    *reg = (*reg & ~mask) | ((value << shift) & mask);
}

#ifdef ANC_FIR_WITH_FADE

static void anc_fir_ramp_param_apply(void)
{
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_STEP, g_anc_fir_ramp_step_curr);
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_INTERVAL, CODEC_FIR_RAMP_INTVL_1_SAMP);
}

static int32_t anc_fir_fine_gain_update(ANC_FIR_CH_T ch, uint32_t main_gain, uint32_t swap_gain)
{
    const anc_fir_slot_hw_desc_t *hw;
    volatile uint32_t *update_reg;

    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    hw = &anc_fir_slot_hw_descs[ch];
    update_reg = anc_fir_reg_ptr(hw->fade.update_ctrl_reg_off);

    for (int i = 0; i < FIR_GAIN_UPDATE_RETRY_TIMES; ++i) {
        *update_reg &= ~(hw->fade.gain_update_bit | hw->fade.gain_update_swap_bit);

        anc_fir_reg_set_field(hw->fade.fine_gain_reg_off, hw->fade.fine_gain_mask,
                            hw->fade.fine_gain_shift, main_gain);
        anc_fir_reg_set_field(hw->fade.fine_gain_swap_reg_off, hw->fade.fine_gain_mask,
                            hw->fade.fine_gain_shift, swap_gain);
        hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);

        *update_reg |= (hw->fade.gain_update_bit | hw->fade.gain_update_swap_bit);
    }

    return 0;
}

static int32_t anc_fir_gain_cfg(ANC_FIR_CH_T ch)
{
    const anc_fir_slot_hw_desc_t *hw;

    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    TRACE(0, "%s: FIR ch(%d)", __func__, ch);
    hw = &anc_fir_slot_hw_descs[ch];

    *anc_fir_reg_ptr(hw->fade.gain_ctrl_reg_off) |= (hw->fade.gain_en_bit | hw->fade.merge_en_bit);

    //Fixme pass0 update
    *anc_fir_reg_ptr(hw->fade.update_ctrl_reg_off) &= ~(hw->fade.gain_sel_bit | hw->fade.gain_sel_swap_bit);

    return anc_fir_fine_gain_update(ch, CODEC_FIR_GAIN_0dB, 0);
}

static int32_t anc_fir_gain_update(ANC_FIR_CH_T ch)
{
    return anc_fir_fine_gain_update(ch, CODEC_FIR_GAIN_0dB, 0);
}

static int32_t anc_fir_swap_gain_update(ANC_FIR_CH_T ch)
{
    return anc_fir_fine_gain_update(ch, 0, CODEC_FIR_GAIN_0dB);
}

POSSIBLY_UNUSED static int32_t anc_fir_ramp_cfg(ANC_FIR_CH_T ch)
{
    const anc_fir_slot_hw_desc_t *hw;
    volatile uint32_t *update_reg;

    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    TRACE(0, "%s: FIR ch(%d)", __func__, ch);
    hw = &anc_fir_slot_hw_descs[ch];
    update_reg = anc_fir_reg_ptr(hw->fade.update_ctrl_reg_off);

    *update_reg |= (hw->fade.ramp_en_bit | hw->fade.ramp_en_swap_bit);

#ifdef ANC_FIR_WITH_FADE
    anc_fir_ramp_param_apply();
#endif

    *update_reg &= ~(hw->fade.ramp_cfg_update_bit | hw->fade.ramp_cfg_update_swap_bit);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *update_reg |= (hw->fade.ramp_cfg_update_bit | hw->fade.ramp_cfg_update_swap_bit);

    return 0;
}
#endif

static void anc_fir_hw_init_slot(uint32_t slot)
{
    uint32_t i;
    const anc_fir_slot_hw_desc_t *slot_hw;

    FIR_DBG_TRACE(0, "%s: slot = %d", __func__, slot);
    if (slot >= ANC_FIR_CH_QTY) {
        return;
    }
    slot_hw = &anc_fir_slot_hw_descs[slot];

    anc_fir_reg_clear_bits(slot_hw->order_reg_offset, slot_hw->order_reg_fir1_mask);

    *anc_fir_reg_ptr(slot_hw->stream_en_reg_off) |= slot_hw->stream_enable_mask;
    anc_fir_reg_clear_bits(slot_hw->coef_sel_reg_off, slot_hw->coef_sel_mask);

    for (i = 0; i < MAX_FIR_LEN; i++) {
        slot_hw->sample_buf[i] = 0;
    }
    for (i = 0; i < MAX_FIR_LEN; i++) {
        slot_hw->coef_buf[i] = 0;
    }
    slot_hw->coef_buf[0] = slot_hw->default_coef0;

    anc_fir_reg_set_field(slot_hw->gain_reg_offset, slot_hw->gain_sel_mask,
                          slot_hw->gain_sel_shift, 6); // 0dB: 6

#ifdef ANC_FIR_WITH_FADE
    anc_fir_gain_cfg((ANC_FIR_CH_T)slot);
    anc_fir_slot_set_coef_using((ANC_FIR_CH_T)slot, FIR_COEF_USING);
    *(slot_hw->ramp_enabled) = false;
#endif
}

static void anc_fir_stream_enable_set_all(bool enable)
{
    uint32_t i;

    for (i = 0; i < ANC_FIR_CH_QTY; i++) {
        volatile uint32_t *reg = anc_fir_reg_ptr(anc_fir_slot_hw_descs[i].stream_en_reg_off);
        if (enable) {
            *reg |= anc_fir_slot_hw_descs[i].stream_enable_mask;
        } else {
            *reg &= ~anc_fir_slot_hw_descs[i].stream_enable_mask;
        }
    }
}

void anc_fir_path_enable_set_all(bool enable)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_route_descs); i++) {
        volatile uint32_t *reg = anc_fir_reg_ptr(anc_fir_route_descs[i].hw.ctrl_reg_offset);
        uint32_t mask = anc_fir_route_descs[i].hw.ctrl_enable_mask;

        if (enable) {
            *reg |= mask;
        } else {
            *reg &= ~mask;
        }
    }
}

static void anc_fir_sample_step_set_all(uint32_t step)
{
    uint32_t i;

    for (i = 0; i < ANC_FIR_CH_QTY; i++) {
        const anc_fir_slot_hw_desc_t *hw = &anc_fir_slot_hw_descs[i];
        anc_fir_reg_set_field(hw->sample_step.reg_off, hw->sample_step.mask,
                              hw->sample_step.shift, step);
    }
}

static ANC_FIR_CH_T anc_fir_get_route_rule_slot(anc_fir_path_t path, uint32_t fir_len)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_route_rules); i++) {
        if (anc_fir_route_rules[i].path != path) {
            continue;
        }
        if (fir_len <= anc_fir_route_rules[i].taps_min_exclusive) {
            continue;
        }
        return anc_fir_route_rules[i].slot;
    }

    return ANC_FIR_CH_QTY;
}

static const anc_fir_route_desc_t *anc_fir_get_route_desc_by_slot(anc_fir_path_t path, ANC_FIR_CH_T slot)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_route_descs); i++) {
        if (anc_fir_route_descs[i].path == path && anc_fir_route_descs[i].slot == slot) {
            return &anc_fir_route_descs[i];
        }
    }

    return NULL;
}

static const anc_fir_route_desc_t *anc_fir_get_route_desc(anc_fir_path_t path, uint32_t fir_len)
{
    uint32_t i;
    ANC_FIR_CH_T rule_slot;
    const anc_fir_route_desc_t *fallback = NULL;
    const anc_fir_route_desc_t *route = NULL;

    rule_slot = anc_fir_get_route_rule_slot(path, fir_len);

    for (i = 0; i < ARRAY_SIZE(anc_fir_route_descs); i++) {
        if (anc_fir_route_descs[i].path != path) {
            continue;
        }
        if (!fallback) {
            fallback = &anc_fir_route_descs[i];
        }
        if (rule_slot < ANC_FIR_CH_QTY && anc_fir_route_descs[i].slot != rule_slot) {
            continue;
        }
        route = &anc_fir_route_descs[i];
        break;
    }

    if (!route) {
        route = fallback;
    }

    FIR_DBG_TRACE(5, "%s: path=%d fir_len=%d rule_slot=%d route_slot=%d fallback_slot=%d",
          __func__, path, fir_len, rule_slot,
          route ? route->slot : ANC_FIR_CH_QTY,
          fallback ? fallback->slot : ANC_FIR_CH_QTY);

    return route;
}

static ANC_FIR_CH_T anc_fir_slot_from_mask(uint32_t slot_mask)
{
    if (slot_mask & (1 << ANC_FIR_CH0)) {
        return ANC_FIR_CH0;
    }
    if (slot_mask & (1 << ANC_FIR_CH1)) {
        return ANC_FIR_CH1;
    }
    if (slot_mask & (1 << ANC_FIR_CH2)) {
        return ANC_FIR_CH2;
    }
    if (slot_mask & (1 << ANC_FIR_CH3)) {
        return ANC_FIR_CH3;
    }

    return ANC_FIR_CH_QTY;
}

static const anc_fir_route_desc_t *anc_fir_resolve_route_desc(anc_fir_path_t path,
                                                              uint32_t fir_len,
                                                              uint32_t selected_slot_mask)
{
    const anc_fir_route_desc_t *route = NULL;
    ANC_FIR_CH_T selected_slot;

    selected_slot = anc_fir_slot_from_mask(selected_slot_mask);
    if (selected_slot < ANC_FIR_CH_QTY) {
        route = anc_fir_get_route_desc_by_slot(path, selected_slot);
    }
    if (!route) {
        route = anc_fir_get_route_desc(path, fir_len);
    }

    return route;
}

static const anc_fir_route_desc_t *anc_fir_get_active_route_desc(anc_fir_path_t path)
{
    const anc_fir_path_desc_t *desc = NULL;
    const anc_fir_route_desc_t *route = NULL;
    uint32_t fir_len = 0;
    uint32_t i;

    if (path >= ANC_FIR_PATH_QTY) {
        return NULL;
    }

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        if (anc_fir_path_descs[i].path == path) {
            desc = &anc_fir_path_descs[i];
            break;
        }
    }
    if (desc && desc->open_flag && (*desc->open_flag) && desc->old_filter) {
        fir_len = desc->old_filter->fir_len * desc->old_filter->fir_step;
    }

    route = anc_fir_resolve_route_desc(path, fir_len, anc_fir_active_selected_slot_mask[path]);

    FIR_DBG_TRACE(5, "%s: path=%d open=%d fir_len=%d selected=0x%x route_slot=%d",
          __func__, path,
          (desc && desc->open_flag) ? !!(*desc->open_flag) : 0,
          fir_len, anc_fir_active_selected_slot_mask[path],
          route ? route->slot : ANC_FIR_CH_QTY);

    return route;
}

static void anc_fir_ctrl_reg_set_path(const anc_fir_route_desc_t *route, bool enable)
{
    volatile uint32_t *ctrl_reg;
    volatile uint32_t *ctrl_sel_reg;

    if (!route) {
        return;
    }

    FIR_DBG_TRACE(6, "%s: path=%d slot=%d enable=%d ctrl_reg=0x%x ctrl_en=0x%x ctrl_sel_reg=0x%x ctrl_sel_mask=0x%x ctrl_sel_val=0x%x",
          __func__, route->path, route->slot, enable,
          route->hw.ctrl_reg_offset, route->hw.ctrl_enable_mask,
          route->hw.ctrl_sel_reg_offset, route->hw.ctrl_sel_mask, route->hw.ctrl_sel_value);

    ctrl_reg = anc_fir_reg_ptr(route->hw.ctrl_reg_offset);

    if (enable) {
        anc_fir_hw_init_slot(route->slot);
        if (route->hw.ctrl_sel_reg_offset) {
            ctrl_sel_reg = anc_fir_reg_ptr(route->hw.ctrl_sel_reg_offset);
            *ctrl_sel_reg &= ~route->hw.ctrl_sel_mask;
            *ctrl_sel_reg |= route->hw.ctrl_sel_value;
        }
        *ctrl_reg |= route->hw.ctrl_enable_mask;
    } else {
        *ctrl_reg &= ~route->hw.ctrl_enable_mask;
    }
}

static bool anc_fir_desc_is_open(const anc_fir_path_desc_t *desc)
{
    if (!desc || !desc->open_flag) {
        return false;
    }

    return !!(*desc->open_flag);
}

static bool anc_fir_any_path_open(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        if (anc_fir_desc_is_open(&anc_fir_path_descs[i])) {
            return true;
        }
    }

    return false;
}

static void anc_fir_reset_open_flags(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        if (anc_fir_path_descs[i].open_flag) {
            *anc_fir_path_descs[i].open_flag = 0;
        }
    }
}

static void anc_fir_reset_selected_slot_masks(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_active_selected_slot_mask); i++) {
        anc_fir_active_selected_slot_mask[i] = 0;
    }
}

static uint32_t anc_fir_comb_get_slot_len(ANC_FIR_CH_T slot)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        const anc_fir_path_desc_t *desc = &anc_fir_path_descs[i];
        const anc_fir_route_desc_t *route;
        uint32_t fir_len;

        if (!anc_fir_desc_is_open(desc) || !desc->old_filter) {
            continue;
        }

        fir_len = desc->old_filter->fir_len * desc->old_filter->fir_step;
        route = anc_fir_get_active_route_desc(desc->path);
        if (!route || route->slot != slot) {
            continue;
        }

        return fir_len;
    }

    return 0;
}

static void anc_fir_trace_ctrl_reg_expect(const anc_fir_path_desc_t *desc, const anc_fir_route_desc_t *route, bool enable)
{
    if (!desc || !route) {
        return;
    }

    if (route->slot >= ANC_FIR_CH_QTY) {
        TRACE(2, "%s: invalid route slot path=%d slot=%d", __func__, desc->path, route->slot);
        return;
    }
    if (enable && !anc_fir_desc_is_open(desc)) {
        TRACE(3, "%s: ctrl_reg enable without open flag path=%d slot=%d", __func__, desc->path, route->slot);
    }
}

static bool anc_fir_path_req_enabled(const anc_fir_path_desc_t *desc, int32_t ch_map)
{
    if (!desc) {
        return false;
    }

    return !!(ch_map & desc->ch_map_bit);
}

static void anc_fir_ctrl_reg_open(enum ANC_TYPE_T anc_type, int32_t ch_map)
{
    uint32_t i;
    bool enable;
    const anc_fir_path_desc_t *desc;
    const anc_fir_route_desc_t *route;

    TRACE(1, "%s: anc_type=0x%x, ch_map=0x%x ...", __func__, anc_type, ch_map);

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        desc = &anc_fir_path_descs[i];

        if ((anc_type & desc->anc_type) == 0) {
            continue;
        }

        enable = anc_fir_path_req_enabled(desc, ch_map) && anc_fir_desc_is_open(desc);
        route = anc_fir_get_active_route_desc(desc->path);
        anc_fir_trace_ctrl_reg_expect(desc, route, enable);
        anc_fir_ctrl_reg_set_path(route, enable);
    }
}

static int fir_filter_para_copy(aud_fir_item *fir_filtes_old, const aud_fir_item *fir_filtes_new)
{
    fir_filtes_old->fir_len = fir_filtes_new->fir_len;
    fir_filtes_old->fir_step = fir_filtes_new->fir_step;
    fir_filtes_old->fir_bypass_flag = fir_filtes_new->fir_bypass_flag;

    return 0;
}

static aud_fir_item *anc_fir_get_cfg_filter(const anc_fir_path_desc_t *desc, struct_anc_fir_cfg *cfg)
{
    if (!cfg || !desc) {
        return NULL;
    }

    return (aud_fir_item *)((uint8_t *)cfg + desc->cfg_filter_offset);
}

static bool anc_fir_path_opened(enum ANC_TYPE_T anc_type)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        const anc_fir_path_desc_t *desc = &anc_fir_path_descs[i];

        if ((anc_type & desc->anc_type) == 0) {
            continue;
        }
        if (anc_fir_desc_is_open(desc)) {
            return true;
        }
    }

    return false;
}

static void anc_fir_zero_coef_buf(volatile int32_t *coef_buf, uint32_t start)
{
    uint32_t i;

    for (i = start; i < MAX_FIR_LEN; i++) {
        coef_buf[i] = 0;
    }
}

static ANC_ERROR anc_fir_update_coef_slot(ANC_FIR_CH_T slot, const aud_fir_item *filter)
{
    const anc_fir_slot_hw_desc_t *slot_hw;
    volatile int32_t *coef_buf;
    volatile int32_t *coef_buf_swap;
    POSSIBLY_UNUSED bool *ramp_enabled;
    POSSIBLY_UNUSED uint32_t coef_sel_mask;
    POSSIBLY_UNUSED uint32_t coef_using;
    uint32_t i;

    if (!filter || slot >= ANC_FIR_CH_QTY) {
        return ANC_TYPE_ERR;
    }

    if (filter->fir_len > MAX_FIR_LEN) {
        TRACE(3, "%s: slot=%d fir_len=%d exceeds MAX_FIR_LEN=%d",
              __func__, slot, filter->fir_len, MAX_FIR_LEN);
        return ANC_TYPE_ERR;
    }

    slot_hw = &anc_fir_slot_hw_descs[slot];
    coef_buf = slot_hw->coef_buf;
    coef_buf_swap = slot_hw->coef_buf_swap;
    ramp_enabled = slot_hw->ramp_enabled;
    coef_sel_mask = slot_hw->coef_sel_mask;
    coef_using = anc_fir_slot_get_coef_using(slot);

    FIR_DBG_TRACE(6, "%s: slot=%d fir_len=%d fir_step=%d taps=%d coef_using=0x%x",
          __func__, slot, filter->fir_len, filter->fir_step,
          filter->fir_len * filter->fir_step, coef_using);

    volatile uint32_t *coef_sel_reg = anc_fir_reg_ptr(slot_hw->coef_sel_reg_off);
    *coef_sel_reg = slot_hw->pdu_fs_swap ?
        (*coef_sel_reg | CODEC_PDU_FS_SWAP) :
        (*coef_sel_reg & ~CODEC_PDU_FS_SWAP);

#ifdef ANC_FIR_WITH_FADE
    if (!(*ramp_enabled)) {
        anc_fir_ramp_cfg(slot);
        *ramp_enabled = true;
    }

    if (coef_using & FIR_COEF_USING) {
        for (i = 0; i < filter->fir_len; i++) {
            coef_buf_swap[i] = (int32_t)filter->fir_coef[i];
        }
        anc_fir_zero_coef_buf(coef_buf_swap, i);
        anc_fir_swap_gain_update(slot);
        anc_fir_slot_set_coef_using(slot, FIR_SWAP_COEF_USING);
        FIR_DBG_TRACE(2, "%s: write swap buf cnt=%d -> coef_using=FIR_SWAP_COEF_USING", __func__, filter->fir_len);
    } else if (coef_using & FIR_SWAP_COEF_USING) {
        for (i = 0; i < filter->fir_len; i++) {
            coef_buf[i] = (int32_t)filter->fir_coef[i];
        }
        anc_fir_zero_coef_buf(coef_buf, i);
        anc_fir_gain_update(slot);
        anc_fir_slot_set_coef_using(slot, FIR_COEF_USING);
        FIR_DBG_TRACE(2, "%s: write main buf cnt=%d -> coef_using=FIR_COEF_USING", __func__, filter->fir_len);
    } else {
        TRACE(2, "%s: invalid coef_using=0x%x", __func__, coef_using);
        return ANC_TYPE_ERR;
    }
#else
    if ((*coef_sel_reg & coef_sel_mask) == 0) {
        for (i = 0; i < filter->fir_len; i++) {
            coef_buf_swap[i] = (int32_t)filter->fir_coef[i];
        }
        anc_fir_zero_coef_buf(coef_buf_swap, i);
        *coef_sel_reg |= coef_sel_mask;
        FIR_DBG_TRACE(2, "%s: write swap buf cnt=%d set coef_sel", __func__, filter->fir_len);
    } else {
        for (i = 0; i < filter->fir_len; i++) {
            coef_buf[i] = (int32_t)filter->fir_coef[i];
        }
        anc_fir_zero_coef_buf(coef_buf, i);
        *coef_sel_reg &= ~coef_sel_mask;
        FIR_DBG_TRACE(2, "%s: write main buf cnt=%d clear coef_sel", __func__, filter->fir_len);
    }
#endif

    return ANC_NO_ERR;
}

static void anc_fir_comb_mst_en(ANC_FIR_CH_T slot, bool en)
{
    const anc_fir_slot_hw_desc_t *hw = &anc_fir_slot_hw_descs[slot];
    volatile uint32_t *reg = anc_fir_reg_ptr(hw->comb.mst_en_reg_off);

    if (en) {
        *reg |= hw->comb.mst_en_bit;
    } else {
        *reg &= ~hw->comb.mst_en_bit;
    }
}

static void anc_fir_comb_slv_en(ANC_FIR_CH_T slot, bool en)
{
    const anc_fir_slot_hw_desc_t *hw = &anc_fir_slot_hw_descs[slot];
    volatile uint32_t *reg = anc_fir_reg_ptr(hw->comb.slv_en_reg_off);

    if (en) {
        *reg |= hw->comb.slv_en_bit;
    } else {
        *reg &= ~hw->comb.slv_en_bit;
    }
}

static void anc_fir_comb_cnt_set(ANC_FIR_CH_T slot, uint32_t cnt)
{
    const anc_fir_slot_hw_desc_t *hw = &anc_fir_slot_hw_descs[slot];

    anc_fir_reg_set_field(hw->comb.cnt_reg_off, hw->comb.cnt_mask, hw->comb.cnt_shift, cnt);
}

static void anc_fir_comb_enable_single(ANC_FIR_CH_T slot)
{
    if (slot >= ANC_FIR_CH_QTY) {
        return;
    }
    anc_fir_comb_mst_en(slot, true);
    anc_fir_comb_slv_en(slot, true);
    anc_fir_comb_cnt_set(slot, 0);
}

static void anc_fir_comb_trace_plan_state(const char *tag, const anc_fir_comb_plan_t *plan);

static anc_fir_comb_plan_t anc_fir_comb_build_plan(uint32_t fir0_len, uint32_t fir1_len, uint32_t fir2_len, uint32_t fir3_len)
{
    anc_fir_comb_plan_t plan = {0};
    uint32_t i;

    for (i = 0; i < ANC_FIR_CH_QTY; i++) {
        plan.slot_path[i] = ANC_FIR_PATH_QTY;
    }

    if (fir0_len > ANC_FIR_TAPS_2048) {
        plan.layout = ANC_FIR_COMB_LAYOUT_FULL_4096;
        return plan;
    }

    if (fir0_len > ANC_FIR_TAPS_1024) {
        plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] = true;
    } else if (fir0_len > 0) {
        plan.single_en[ANC_FIR_CH0] = true;
    }

    if (!plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] && fir1_len > 0 && fir1_len <= ANC_FIR_TAPS_1024) {
        plan.single_en[ANC_FIR_CH1] = true;
    }

    if (fir2_len > ANC_FIR_TAPS_1024) {
        plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3] = true;
    } else if (fir2_len > 0) {
        plan.single_en[ANC_FIR_CH2] = true;
    }

    if (!plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3] && fir3_len > 0 && fir3_len <= ANC_FIR_TAPS_1024) {
        plan.single_en[ANC_FIR_CH3] = true;
    }

    if (plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] && plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
        plan.layout = ANC_FIR_COMB_LAYOUT_DUAL_2048;
    } else if (plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] || plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
        bool has_single_1024 = plan.single_en[ANC_FIR_CH0] || plan.single_en[ANC_FIR_CH1] ||
                               plan.single_en[ANC_FIR_CH2] || plan.single_en[ANC_FIR_CH3];

        if (has_single_1024) {
            plan.layout = ANC_FIR_COMB_LAYOUT_MIXED_2048_1024;
            plan.mixed_layout = true;
            if (plan.pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1]) {
                plan.mixed_pair = ANC_FIR_COMB_PAIR_CH0_CH1;
            } else {
                plan.mixed_pair = ANC_FIR_COMB_PAIR_CH2_CH3;
            }
        } else {
            plan.layout = ANC_FIR_COMB_LAYOUT_SINGLE_2048;
        }
    } else if (plan.single_en[ANC_FIR_CH0] || plan.single_en[ANC_FIR_CH1] || plan.single_en[ANC_FIR_CH2] || plan.single_en[ANC_FIR_CH3]) {
        plan.layout = ANC_FIR_COMB_LAYOUT_SINGLE_1024;
    }

    return plan;
}

static anc_fir_path_t anc_fir_comb_get_slot_path(const anc_fir_comb_plan_t *plan, ANC_FIR_CH_T slot)
{
    if (slot >= ANC_FIR_CH_QTY) {
        return ANC_FIR_PATH_QTY;
    }

    return plan->slot_path[slot];
}

static const anc_fir_path_policy_t *anc_fir_comb_get_path_cap(anc_fir_path_t path)
{
    if (path >= ANC_FIR_PATH_QTY) {
        return NULL;
    }

    return &anc_fir_path_policies[path];
}

static bool anc_fir_comb_check_slot_path_ready(const anc_fir_comb_plan_t *plan)
{
    ANC_FIR_CH_T slot;
    bool slot_required;

    if (plan->layout == ANC_FIR_COMB_LAYOUT_NONE) {
        return true;
    }

    for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
        slot_required = plan->single_en[slot] || plan->layout == ANC_FIR_COMB_LAYOUT_FULL_4096;

        if (slot == ANC_FIR_CH0 || slot == ANC_FIR_CH1) {
            slot_required = slot_required || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1];
        }
        if (slot == ANC_FIR_CH2 || slot == ANC_FIR_CH3) {
            slot_required = slot_required || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3];
        }

        if (slot_required && plan->slot_path[slot] >= ANC_FIR_PATH_QTY) {
            TRACE(2, "%s: slot=%d path not ready", __func__, slot);
            return false;
        }
    }

    return true;
}

static const char *anc_fir_comb_layout_to_str(anc_fir_comb_layout_t layout)
{
    switch (layout) {
    case ANC_FIR_COMB_LAYOUT_NONE:
        return "none";
    case ANC_FIR_COMB_LAYOUT_SINGLE_1024:
        return "single_1024";
    case ANC_FIR_COMB_LAYOUT_SINGLE_2048:
        return "single_2048";
    case ANC_FIR_COMB_LAYOUT_DUAL_2048:
        return "dual_2048";
    case ANC_FIR_COMB_LAYOUT_MIXED_2048_1024:
        return "mixed_2048_1024";
    case ANC_FIR_COMB_LAYOUT_FULL_4096:
        return "full_4096";
    default:
        return "unknown";
    }
}

static uint32_t anc_fir_comb_get_plan_slot_mask(const anc_fir_comb_plan_t *plan)
{
    uint32_t slot_mask = 0;

    if (plan->single_en[ANC_FIR_CH0]) {
        slot_mask |= (1 << ANC_FIR_CH0);
    }
    if (plan->single_en[ANC_FIR_CH1]) {
        slot_mask |= (1 << ANC_FIR_CH1);
    }
    if (plan->single_en[ANC_FIR_CH2]) {
        slot_mask |= (1 << ANC_FIR_CH2);
    }
    if (plan->single_en[ANC_FIR_CH3]) {
        slot_mask |= (1 << ANC_FIR_CH3);
    }
    if (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1]) {
        slot_mask |= (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1);
    }
    if (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
        slot_mask |= (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3);
    }
    if (plan->layout == ANC_FIR_COMB_LAYOUT_FULL_4096) {
        slot_mask = (1 << ANC_FIR_CH0) | (1 << ANC_FIR_CH1) | (1 << ANC_FIR_CH2) | (1 << ANC_FIR_CH3);
    }

    return slot_mask;
}

static uint32_t anc_fir_comb_get_single_1024_expect_mask(const anc_fir_comb_plan_t *plan)
{
    uint32_t expect_mask = 0;

    if (plan->single_en[ANC_FIR_CH0]) {
        expect_mask |= (1 << ANC_FIR_CH0);
    }
    if (plan->single_en[ANC_FIR_CH1]) {
        expect_mask |= (1 << ANC_FIR_CH1);
    }
    if (plan->single_en[ANC_FIR_CH2]) {
        expect_mask |= (1 << ANC_FIR_CH2);
    }
    if (plan->single_en[ANC_FIR_CH3]) {
        expect_mask |= (1 << ANC_FIR_CH3);
    }

    return expect_mask;
}

static uint32_t anc_fir_comb_get_dual_2048_expect_mask(const anc_fir_path_policy_t *cap0, const anc_fir_path_policy_t *cap2)
{
    return cap0->slot_mask_2048 | cap2->slot_mask_2048;
}

static uint32_t anc_fir_comb_get_mixed_expect_mask(const anc_fir_comb_plan_t *plan, const anc_fir_path_policy_t *pair_cap)
{
    uint32_t expect_mask = pair_cap->slot_mask_2048;

    if (plan->mixed_pair == ANC_FIR_COMB_PAIR_CH0_CH1) {
        if (plan->single_en[ANC_FIR_CH2]) {
            expect_mask |= (1 << ANC_FIR_CH2);
        }
        if (plan->single_en[ANC_FIR_CH3]) {
            expect_mask |= (1 << ANC_FIR_CH3);
        }
    } else {
        if (plan->single_en[ANC_FIR_CH0]) {
            expect_mask |= (1 << ANC_FIR_CH0);
        }
        if (plan->single_en[ANC_FIR_CH1]) {
            expect_mask |= (1 << ANC_FIR_CH1);
        }
    }

    return expect_mask;
}

static uint32_t anc_fir_comb_get_full_4096_expect_mask(const anc_fir_path_policy_t *cap0)
{
    return cap0->slot_mask_4096;
}

static bool anc_fir_comb_validate_single_1024_slot(const anc_fir_comb_plan_t *plan, ANC_FIR_CH_T slot,
                                                    anc_fir_path_t path, const anc_fir_path_policy_t *cap,
                                                    const char *trace_tag)
{
    if (!plan->single_en[slot]) {
        return true;
    }
    if (!cap || !(cap->slot_mask_1024 & (1 << slot))) {
        TRACE(4, "%s: %s slot=%d path=%d invalid", __func__, trace_tag, slot, path);
        return false;
    }
    return true;
}

static bool anc_fir_comb_validate_slot_route_binding(const anc_fir_comb_plan_t *plan)
{
    ANC_FIR_CH_T slot;
    anc_fir_path_t path;
    uint32_t slot_mask;
    const anc_fir_route_desc_t *route;

    slot_mask = anc_fir_comb_get_plan_slot_mask(plan);

    for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
        path = anc_fir_comb_get_slot_path(plan, slot);
        if (path >= ANC_FIR_PATH_QTY) {
            continue;
        }

        if (!(slot_mask & (1 << slot))) {
            TRACE(4, "%s: slot=%d path=%d not enabled in plan mask=0x%x", __func__, slot, path, slot_mask);
            return false;
        }

        if (!plan->single_en[slot]) {
            continue;
        }

        route = anc_fir_get_active_route_desc(path);
        if (!route) {
            TRACE(3, "%s: slot=%d path=%d active route missing", __func__, slot, path);
            return false;
        }
        if (route->slot != slot) {
            TRACE(4, "%s: slot=%d path=%d active_route_slot=%d mismatch selected=0x%x", __func__,
                  slot, path, route->slot, anc_fir_active_selected_slot_mask[path]);
            return false;
        }
    }

    return true;
}

static bool anc_fir_comb_validate_plan(const anc_fir_comb_plan_t *plan)
{
    anc_fir_path_t path0 = anc_fir_comb_get_slot_path(plan, ANC_FIR_CH0);
    anc_fir_path_t path1 = anc_fir_comb_get_slot_path(plan, ANC_FIR_CH1);
    anc_fir_path_t path2 = anc_fir_comb_get_slot_path(plan, ANC_FIR_CH2);
    anc_fir_path_t path3 = anc_fir_comb_get_slot_path(plan, ANC_FIR_CH3);
    const anc_fir_path_policy_t *cap0 = anc_fir_comb_get_path_cap(path0);
    const anc_fir_path_policy_t *cap1 = anc_fir_comb_get_path_cap(path1);
    const anc_fir_path_policy_t *cap2 = anc_fir_comb_get_path_cap(path2);
    const anc_fir_path_policy_t *cap3 = anc_fir_comb_get_path_cap(path3);
    uint32_t slot_mask = 0;
    uint32_t expect_mask = 0;

    TRACE(8, "%s: layout=%d(%s) mixed=%d mixed_pair=%d p0=%d p1=%d p2=%d p3=%d",
          __func__, plan->layout, anc_fir_comb_layout_to_str(plan->layout),
          plan->mixed_layout, plan->mixed_pair, path0, path1, path2, path3);

    slot_mask = anc_fir_comb_get_plan_slot_mask(plan);

    if (plan->layout == ANC_FIR_COMB_LAYOUT_NONE) {
        return true;
    }

    if (!anc_fir_comb_validate_slot_route_binding(plan)) {
        TRACE(2, "%s: slot route binding invalid", __func__);
        return false;
    }

    if (plan->layout == ANC_FIR_COMB_LAYOUT_FULL_4096) {
        if (plan->mixed_layout || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
            TRACE(1, "%s: invalid 4096 plan", __func__);
            return false;
        }
        if (path0 != path1 || path0 != path2 || path0 != path3) {
            TRACE(5, "%s: 4096 path mismatch layout=%s p0=%d p1=%d p2=%d p3=%d",
                  __func__, anc_fir_comb_layout_to_str(plan->layout), path0, path1, path2, path3);
            return false;
        }
        if (!cap0 || !cap0->cap_4096) {
            TRACE(2, "%s: 4096 unsupported path=%d", __func__, path0);
            return false;
        }
        expect_mask = anc_fir_comb_get_full_4096_expect_mask(cap0);
        if (slot_mask != expect_mask) {
            TRACE(3, "%s: 4096 slot mask mismatch path=%d mask=0x%x expect=0x%x", __func__, path0, slot_mask, expect_mask);
            return false;
        }
        return true;
    }

    if (plan->layout == ANC_FIR_COMB_LAYOUT_SINGLE_2048) {
        if (plan->mixed_layout ||
                (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] == plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3])) {
            TRACE(1, "%s: invalid single 2048 plan", __func__);
            return false;
        }
        if (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1]) {
            if (path0 != path1) {
                TRACE(3, "%s: single 2048 pair0 mismatch p0=%d p1=%d", __func__, path0, path1);
                return false;
            }
            if (!cap0 || !cap0->cap_2048) {
                TRACE(2, "%s: single 2048 unsupported path=%d", __func__, path0);
                return false;
            }
            expect_mask = cap0->slot_mask_2048;
            if (slot_mask != expect_mask) {
                TRACE(5, "%s: single 2048 slot mask mismatch layout=%s p0=%d mask=0x%x expect=0x%x",
                      __func__, anc_fir_comb_layout_to_str(plan->layout), path0, slot_mask, expect_mask);
                return false;
            }
        } else {
            if (path2 != path3) {
                TRACE(3, "%s: single 2048 pair1 mismatch p2=%d p3=%d", __func__, path2, path3);
                return false;
            }
            if (!cap2 || !cap2->cap_2048) {
                TRACE(2, "%s: single 2048 unsupported path=%d", __func__, path2);
                return false;
            }
            expect_mask = cap2->slot_mask_2048;
            if (slot_mask != expect_mask) {
                TRACE(5, "%s: single 2048 slot mask mismatch layout=%s p2=%d mask=0x%x expect=0x%x",
                      __func__, anc_fir_comb_layout_to_str(plan->layout), path2, slot_mask, expect_mask);
                return false;
            }
        }
        return true;
    }

    if (plan->layout == ANC_FIR_COMB_LAYOUT_DUAL_2048) {
        if (!plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] || !plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3] || plan->mixed_layout) {
            TRACE(1, "%s: invalid dual 2048 plan", __func__);
            return false;
        }
        if (path0 != path1) {
            TRACE(3, "%s: dual 2048 pair0 mismatch p0=%d p1=%d", __func__, path0, path1);
            return false;
        }
        if (path2 != path3) {
            TRACE(3, "%s: dual 2048 pair1 mismatch p2=%d p3=%d", __func__, path2, path3);
            return false;
        }
        if (!cap0 || !cap0->cap_2048) {
            TRACE(2, "%s: dual 2048 unsupported path0=%d", __func__, path0);
            return false;
        }
        if (!cap2 || !cap2->cap_2048) {
            TRACE(2, "%s: dual 2048 unsupported path2=%d", __func__, path2);
            return false;
        }
        expect_mask = anc_fir_comb_get_dual_2048_expect_mask(cap0, cap2);
        if (slot_mask != expect_mask) {
            TRACE(5, "%s: dual 2048 slot mask mismatch layout=%s p0=%d p2=%d mask=0x%x expect=0x%x",
                  __func__, anc_fir_comb_layout_to_str(plan->layout), path0, path2, slot_mask, expect_mask);
            return false;
        }
        return true;
    }

    if (plan->layout == ANC_FIR_COMB_LAYOUT_MIXED_2048_1024) {
        if (!plan->mixed_layout) {
            TRACE(1, "%s: invalid mixed plan flag", __func__);
            return false;
        }
        if (!(plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] ^ plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3])) {
            TRACE(1, "%s: invalid mixed pair state", __func__);
            return false;
        }
        if (plan->mixed_pair == ANC_FIR_COMB_PAIR_CH0_CH1) {
            if (path0 != path1) {
                TRACE(3, "%s: mixed pair0 mismatch p0=%d p1=%d", __func__, path0, path1);
                return false;
            }
            if (!cap0 || !cap0->cap_mixed) {
                TRACE(2, "%s: mixed unsupported path=%d", __func__, path0);
                return false;
            }
            if (!anc_fir_comb_validate_single_1024_slot(plan, ANC_FIR_CH2, path2, cap2, "mixed single") ||
                    !anc_fir_comb_validate_single_1024_slot(plan, ANC_FIR_CH3, path3, cap3, "mixed single")) {
                return false;
            }
            expect_mask = anc_fir_comb_get_mixed_expect_mask(plan, cap0);
            if (slot_mask != expect_mask) {
                TRACE(6, "%s: mixed slot mask mismatch layout=%s pair=%d p0=%d p1=%d p2=%d p3=%d mask=0x%x expect=0x%x",
                      __func__, anc_fir_comb_layout_to_str(plan->layout), plan->mixed_pair,
                      path0, path1, path2, path3, slot_mask, expect_mask);
                return false;
            }
        } else {
            if (path2 != path3) {
                TRACE(3, "%s: mixed pair1 mismatch p2=%d p3=%d", __func__, path2, path3);
                return false;
            }
            if (!cap2 || !cap2->cap_mixed) {
                TRACE(2, "%s: mixed unsupported path=%d", __func__, path2);
                return false;
            }
            if (!anc_fir_comb_validate_single_1024_slot(plan, ANC_FIR_CH0, path0, cap0, "mixed single") ||
                    !anc_fir_comb_validate_single_1024_slot(plan, ANC_FIR_CH1, path1, cap1, "mixed single")) {
                return false;
            }
            expect_mask = anc_fir_comb_get_mixed_expect_mask(plan, cap2);
            if (slot_mask != expect_mask) {
                TRACE(6, "%s: mixed slot mask mismatch layout=%s pair=%d p0=%d p1=%d p2=%d p3=%d mask=0x%x expect=0x%x",
                      __func__, anc_fir_comb_layout_to_str(plan->layout), plan->mixed_pair,
                      path0, path1, path2, path3, slot_mask, expect_mask);
                return false;
            }
        }

        return true;
    }

    if (plan->layout == ANC_FIR_COMB_LAYOUT_SINGLE_1024) {
        anc_fir_path_t paths[ANC_FIR_CH_QTY] = { path0, path1, path2, path3 };
        const anc_fir_path_policy_t *caps[ANC_FIR_CH_QTY] = { cap0, cap1, cap2, cap3 };
        ANC_FIR_CH_T slot;

        if (plan->mixed_layout || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1] || plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
            TRACE(1, "%s: invalid single 1024 plan", __func__);
            return false;
        }
        for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
            if (!plan->single_en[slot]) {
                continue;
            }
            if (!caps[slot] || !caps[slot]->cap_1024) {
                TRACE(3, "%s: single 1024 unsupported slot=%d path=%d", __func__, slot, paths[slot]);
                return false;
            }
            if (!(caps[slot]->slot_mask_1024 & (1 << slot))) {
                TRACE(3, "%s: single 1024 slot invalid slot=%d path=%d", __func__, slot, paths[slot]);
                return false;
            }
        }
        expect_mask = anc_fir_comb_get_single_1024_expect_mask(plan);

        if (slot_mask != expect_mask) {
            TRACE(6, "%s: single 1024 slot mask mismatch layout=%s p0=%d p1=%d p2=%d p3=%d mask=0x%x expect=0x%x",
                  __func__, anc_fir_comb_layout_to_str(plan->layout),
                  path0, path1, path2, path3, slot_mask, expect_mask);
            return false;
        }
    }

    return true;
}

static void anc_fir_comb_apply_plan(const anc_fir_comb_plan_t *plan)
{
    if (plan->layout == ANC_FIR_COMB_LAYOUT_FULL_4096) {
        anc_fir_comb_cnt_set(ANC_FIR_CH0, 2);
        anc_fir_comb_mst_en(ANC_FIR_CH0, true);
        anc_fir_comb_mst_en(ANC_FIR_CH1, false);
        anc_fir_comb_mst_en(ANC_FIR_CH2, false);
        anc_fir_comb_mst_en(ANC_FIR_CH3, false);
        anc_fir_comb_slv_en(ANC_FIR_CH0, true);
        anc_fir_comb_slv_en(ANC_FIR_CH1, true);
        anc_fir_comb_slv_en(ANC_FIR_CH2, true);
        anc_fir_comb_slv_en(ANC_FIR_CH3, true);
        return;
    }

    if (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1]) {
        anc_fir_comb_mst_en(ANC_FIR_CH0, true);
        anc_fir_comb_mst_en(ANC_FIR_CH1, false);
        anc_fir_comb_cnt_set(ANC_FIR_CH0, 1);
        anc_fir_comb_slv_en(ANC_FIR_CH0, true);
        anc_fir_comb_slv_en(ANC_FIR_CH1, true);
    }
    if (plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3]) {
        anc_fir_comb_mst_en(ANC_FIR_CH2, true);
        anc_fir_comb_mst_en(ANC_FIR_CH3, false);
        anc_fir_comb_cnt_set(ANC_FIR_CH2, 1);
        anc_fir_comb_slv_en(ANC_FIR_CH2, true);
        anc_fir_comb_slv_en(ANC_FIR_CH3, true);
    }

    if (plan->single_en[ANC_FIR_CH0]) {
        anc_fir_comb_enable_single(ANC_FIR_CH0);
    }
    if (plan->single_en[ANC_FIR_CH1]) {
        anc_fir_comb_enable_single(ANC_FIR_CH1);
    }
    if (plan->single_en[ANC_FIR_CH2]) {
        anc_fir_comb_enable_single(ANC_FIR_CH2);
    }
    if (plan->single_en[ANC_FIR_CH3]) {
        anc_fir_comb_enable_single(ANC_FIR_CH3);
    }
}

static void anc_fir_comb_fill_one_slot_path(anc_fir_comb_plan_t *plan, ANC_FIR_CH_T slot,
                                            anc_fir_path_t resolved_path)
{
    plan->slot_path[slot] = resolved_path;
}

static void anc_fir_comb_fill_path_slot_mask(anc_fir_comb_plan_t *plan, anc_fir_path_t path, uint32_t slot_mask)
{
    ANC_FIR_CH_T slot;

    for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
        if (slot_mask & (1 << slot)) {
            anc_fir_comb_fill_one_slot_path(plan, slot, path);
        }
    }
}

static void anc_fir_comb_fill_slot_path_from_active_flags(anc_fir_comb_plan_t *plan)
{
    uint32_t i;
    uint32_t taps;
    uint32_t slot_mask;
    const anc_fir_path_desc_t *desc;
    const anc_fir_route_desc_t *route;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        desc = &anc_fir_path_descs[i];
        if (!anc_fir_desc_is_open(desc)) {
            continue;
        }
        if (!desc->old_filter || desc->old_filter->fir_len == 0) {
            continue;
        }

        taps = desc->old_filter->fir_len * desc->old_filter->fir_step;
        if (taps <= ANC_FIR_TAPS_1024) {
            route = anc_fir_get_active_route_desc(desc->path);
            if (!route) {
                continue;
            }
            anc_fir_comb_fill_one_slot_path(plan, route->slot, desc->path);
            continue;
        }

        slot_mask = anc_fir_get_slot_mask(desc->path, taps);
        if (!slot_mask) {
            continue;
        }

        anc_fir_comb_fill_path_slot_mask(plan, desc->path, slot_mask);
    }
}

static void anc_fir_comb_apply_req_slot_masks_with_fallback_idx(anc_fir_comb_plan_t *plan,
                                                                const anc_fir_alloc_req_t *reqs,
                                                                uint32_t req_num,
                                                                int32_t fallback_idx)
{
    uint32_t i;
    uint32_t slot_mask;
    bool use_fallback;

    for (i = 0; i < req_num; i++) {
        if (!reqs[i].valid || reqs[i].taps == 0 || reqs[i].fir_slot_mask == 0) {
            continue;
        }

        use_fallback = ((int32_t)i == fallback_idx);
        slot_mask = use_fallback ? reqs[i].fallback_slot_mask : reqs[i].primary_slot_mask;
        if (!slot_mask) {
            slot_mask = use_fallback ? reqs[i].primary_slot_mask : reqs[i].fir_slot_mask;
        }
        if (!slot_mask) {
            continue;
        }

        if (reqs[i].taps <= ANC_FIR_TAPS_1024) {
            ANC_FIR_CH_T slot;
            bool filled = false;

            for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
                if (!(slot_mask & (1 << slot))) {
                    continue;
                }
                if (!plan->single_en[slot]) {
                    continue;
                }
                anc_fir_comb_fill_one_slot_path(plan, slot, reqs[i].path);
                filled = true;
            }
            if (!filled) {
                continue;
            }
            continue;
        }

        anc_fir_comb_fill_path_slot_mask(plan, reqs[i].path, slot_mask);
    }
}

static void anc_fir_comb_apply_req_slot_masks_with_fallback_pair(anc_fir_comb_plan_t *plan,
                                                                 const anc_fir_alloc_req_t *reqs,
                                                                 uint32_t req_num,
                                                                 int32_t fallback_idx0,
                                                                 int32_t fallback_idx1)
{
    uint32_t i;
    uint32_t slot_mask;
    bool use_fallback;

    for (i = 0; i < req_num; i++) {
        if (!reqs[i].valid || reqs[i].taps == 0 || reqs[i].fir_slot_mask == 0) {
            continue;
        }

        use_fallback = ((int32_t)i == fallback_idx0 || (int32_t)i == fallback_idx1);
        slot_mask = use_fallback ? reqs[i].fallback_slot_mask : reqs[i].primary_slot_mask;
        if (!slot_mask) {
            slot_mask = use_fallback ? reqs[i].primary_slot_mask : reqs[i].fir_slot_mask;
        }
        if (!slot_mask) {
            continue;
        }

        if (reqs[i].taps <= ANC_FIR_TAPS_1024) {
            ANC_FIR_CH_T slot;
            bool filled = false;

            for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
                if (!(slot_mask & (1 << slot))) {
                    continue;
                }
                if (!plan->single_en[slot]) {
                    continue;
                }
                anc_fir_comb_fill_one_slot_path(plan, slot, reqs[i].path);
                filled = true;
            }
            if (!filled) {
                continue;
            }
            continue;
        }

        anc_fir_comb_fill_path_slot_mask(plan, reqs[i].path, slot_mask);
    }
}

static void anc_fir_comb_override_slot_path_from_reqs(anc_fir_comb_plan_t *plan,
                                                      const anc_fir_alloc_req_t *reqs,
                                                      uint32_t req_num, int32_t fallback_idx)
{
    anc_fir_comb_apply_req_slot_masks_with_fallback_idx(plan, reqs, req_num, fallback_idx);
}

static void anc_fir_comb_override_slot_path_from_reqs_pair(anc_fir_comb_plan_t *plan,
                                                           const anc_fir_alloc_req_t *reqs,
                                                           uint32_t req_num,
                                                           int32_t fallback_idx0,
                                                           int32_t fallback_idx1)
{
    anc_fir_comb_apply_req_slot_masks_with_fallback_pair(plan, reqs, req_num,
                                                         fallback_idx0, fallback_idx1);
}

static bool anc_fir_comb_try_req_fallback_plan(anc_fir_comb_plan_t *plan,
                                               const anc_fir_alloc_req_t *reqs,
                                               uint32_t req_num,
                                               int32_t fallback_idx,
                                               const char *trace_tag)
{
    anc_fir_comb_fill_slot_path_from_active_flags(plan);
    anc_fir_comb_override_slot_path_from_reqs(plan, reqs, req_num, fallback_idx);
    anc_fir_comb_trace_plan_state(trace_tag, plan);

    return anc_fir_comb_check_slot_path_ready(plan);
}

static bool anc_fir_comb_try_req_fallback_pair_plan(anc_fir_comb_plan_t *plan,
                                                    const anc_fir_alloc_req_t *reqs,
                                                    uint32_t req_num,
                                                    int32_t fallback_idx0,
                                                    int32_t fallback_idx1,
                                                    const char *trace_tag)
{
    anc_fir_comb_fill_slot_path_from_active_flags(plan);
    anc_fir_comb_override_slot_path_from_reqs_pair(plan, reqs, req_num, fallback_idx0, fallback_idx1);
    anc_fir_comb_trace_plan_state(trace_tag, plan);

    return anc_fir_comb_check_slot_path_ready(plan);
}

static void anc_fir_comb_trace_plan_state(const char *tag, const anc_fir_comb_plan_t *plan)
{
    FIR_DBG_TRACE(10, "%s layout=%d mixed=%d pair=%d single=[%d,%d,%d,%d] pair2048=[%d,%d] path=[%d,%d,%d,%d]",
          tag, plan->layout, plan->mixed_layout, plan->mixed_pair,
          plan->single_en[ANC_FIR_CH0], plan->single_en[ANC_FIR_CH1],
          plan->single_en[ANC_FIR_CH2], plan->single_en[ANC_FIR_CH3],
          plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH0_CH1], plan->pair_2048_en[ANC_FIR_COMB_PAIR_CH2_CH3],
          plan->slot_path[ANC_FIR_CH0], plan->slot_path[ANC_FIR_CH1],
          plan->slot_path[ANC_FIR_CH2], plan->slot_path[ANC_FIR_CH3]);
}

static void anc_fir_comb_sync_selected_slot_masks(const anc_fir_comb_plan_t *plan,
                                                  const anc_fir_alloc_req_t *reqs,
                                                  uint32_t req_num)
{
    uint32_t i;
    ANC_FIR_CH_T slot;

    for (i = 0; i < req_num; i++) {
        uint32_t selected_mask = 0;

        if (!reqs[i].valid || reqs[i].taps == 0 || reqs[i].fir_slot_mask == 0) {
            continue;
        }

        for (slot = ANC_FIR_CH0; slot < ANC_FIR_CH_QTY; slot++) {
            if (plan->slot_path[slot] != reqs[i].path) {
                continue;
            }
            if (!(reqs[i].fir_slot_mask & (1 << slot))) {
                continue;
            }
            selected_mask |= (1 << slot);
        }

        if (selected_mask) {
            if (reqs[i].taps <= ANC_FIR_TAPS_1024) {
                selected_mask = (selected_mask & reqs[i].primary_slot_mask) ?
                                (selected_mask & reqs[i].primary_slot_mask) :
                                anc_fir_slot_from_mask(selected_mask) < ANC_FIR_CH_QTY ?
                                (1 << anc_fir_slot_from_mask(selected_mask)) : selected_mask;
            }
            ((anc_fir_alloc_req_t *)&reqs[i])->selected_slot_mask = selected_mask;
        }
    }
}

static void anc_fir_comb_cfg_with_reqs(const anc_fir_alloc_req_t *reqs, uint32_t req_num)
{
    uint32_t fir0_len = anc_fir_comb_get_slot_len(ANC_FIR_CH0);
    uint32_t fir1_len = anc_fir_comb_get_slot_len(ANC_FIR_CH1);
    uint32_t fir2_len = anc_fir_comb_get_slot_len(ANC_FIR_CH2);
    uint32_t fir3_len = anc_fir_comb_get_slot_len(ANC_FIR_CH3);
    anc_fir_comb_plan_t plan;

    TRACE(0,"%s: fir0_len(%d), fir1_len(%d), fir2_len(%d), fir3_len(%d)", __func__, fir0_len, fir1_len, fir2_len, fir3_len);

    plan = anc_fir_comb_build_plan(fir0_len, fir1_len, fir2_len, fir3_len);
    anc_fir_comb_trace_plan_state("build", &plan);
    anc_fir_comb_fill_slot_path_from_active_flags(&plan);
    anc_fir_comb_trace_plan_state("active_flags", &plan);

    anc_fir_comb_override_slot_path_from_reqs(&plan, reqs, req_num, -1);
    anc_fir_comb_trace_plan_state("req_primary", &plan);

    if (!anc_fir_comb_check_slot_path_ready(&plan)) {
        uint32_t i;
        bool found = false;

        uint32_t fallback_order[ANC_FIR_PATH_QTY];
        uint32_t fallback_count;

        fallback_count = anc_fir_build_fallback_req_order(reqs, req_num,
                                                          fallback_order, ARRAY_SIZE(fallback_order));

        for (i = 0; i < fallback_count; i++) {
            uint32_t fallback_idx = fallback_order[i];

            TRACE(5, "%s: try fallback req[%d] path=%d primary=0x%x fallback=0x%x",
                  __func__, fallback_idx, reqs[fallback_idx].path,
                  reqs[fallback_idx].primary_slot_mask, reqs[fallback_idx].fallback_slot_mask);

            if (anc_fir_comb_try_req_fallback_plan(&plan, reqs, req_num, fallback_idx, "req_fallback_one")) {
                found = true;
                break;
            }
        }

        if (!found) {
            uint32_t j;

            for (i = 0; i < fallback_count; i++) {
                for (j = i + 1; j < fallback_count; j++) {
                    uint32_t fallback_idx0 = fallback_order[i];
                    uint32_t fallback_idx1 = fallback_order[j];

                    TRACE(5, "%s: try fallback pair req[%d]=path%d req[%d]=path%d",
                          __func__, fallback_idx0, reqs[fallback_idx0].path,
                          fallback_idx1, reqs[fallback_idx1].path);

                    if (anc_fir_comb_try_req_fallback_pair_plan(&plan, reqs, req_num,
                                                                fallback_idx0, fallback_idx1,
                                                                "req_fallback_pair")) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    break;
                }
            }
        }
    }

    if (!anc_fir_comb_check_slot_path_ready(&plan)) {
        TRACE(1, "%s: slot path not ready", __func__);
        return;
    }

    if (!anc_fir_comb_validate_plan(&plan)) {
        TRACE(1, "%s: unsupported fir comb plan", __func__);
        return;
    }

    anc_fir_comb_sync_selected_slot_masks(&plan, reqs, req_num);
    anc_fir_comb_trace_plan_state("apply", &plan);
    anc_fir_comb_apply_plan(&plan);
}

static void anc_fir_fill_alloc_req(anc_fir_alloc_req_t *req, anc_fir_path_t path,
                                   enum ANC_TYPE_T anc_type, uint32_t ch_map,
                                   const aud_fir_item *filter)
{
    req->valid = true;
    req->path = path;
    req->anc_type = anc_type;
    req->ch_map = ch_map;
    req->taps = filter->fir_len * filter->fir_step;
    req->fir_slot_mask = anc_fir_get_slot_mask(path, req->taps);
    req->override_slot_mask = anc_fir_get_override_slot_mask(path, req->taps);

    req->primary_slot_mask = req->fir_slot_mask;
    if (req->override_slot_mask && (req->fir_slot_mask & req->override_slot_mask)) {
        req->primary_slot_mask = req->fir_slot_mask & req->override_slot_mask;
    }

    req->fallback_slot_mask = req->fir_slot_mask & ~req->primary_slot_mask;
    req->selected_slot_mask = req->primary_slot_mask ? req->primary_slot_mask : req->fir_slot_mask;
}

static uint32_t anc_fir_stream_mask_from_taps(anc_fir_path_t path, uint32_t taps)
{
    return anc_fir_get_slot_mask(path, taps);
}

static void anc_fir_trace_req_stream_mismatch(const anc_fir_alloc_req_t *req)
{
    uint32_t stream_mask;

    if (!req->valid || req->taps == 0 || req->fir_slot_mask == 0) {
        return;
    }

    stream_mask = anc_fir_stream_mask_from_taps(req->path, req->taps);
    if (stream_mask != req->fir_slot_mask) {
        TRACE(5, "%s: path=%d taps=%d req_mask=0x%x stream_mask=0x%x",
              __func__, req->path, req->taps, req->fir_slot_mask, stream_mask);
    }
}

static void anc_fir_trace_req(const anc_fir_alloc_req_t *reqs, uint32_t req_num)
{
    uint32_t i;

    for (i = 0; i < req_num; i++) {
        if (!reqs[i].valid) {
            continue;
        }
        TRACE(6, "%s: req[%d] path=%d anc_type=0x%x ch_map=0x%x taps=%d slot_mask=0x%x override=0x%x primary=0x%x fallback=0x%x selected=0x%x",
              __func__, i, reqs[i].path, reqs[i].anc_type, reqs[i].ch_map,
              reqs[i].taps, reqs[i].fir_slot_mask, reqs[i].override_slot_mask,
              reqs[i].primary_slot_mask, reqs[i].fallback_slot_mask, reqs[i].selected_slot_mask);
    }
}

static uint32_t anc_fir_get_open_path_conflict_mask(const anc_fir_alloc_req_t *req, uint32_t slot_mask)
{
    uint32_t j;

    if (!req || slot_mask == 0) {
        return 0;
    }

    for (j = 0; j < ARRAY_SIZE(anc_fir_path_descs); j++) {
        const anc_fir_path_desc_t *desc = &anc_fir_path_descs[j];
        uint32_t open_taps;
        uint32_t open_slot_mask;

        if (!anc_fir_desc_is_open(desc)) {
            continue;
        }
        if (!desc->old_filter || desc->old_filter->fir_len == 0) {
            continue;
        }
        if (desc->path == req->path) {
            continue;
        }

        open_taps = desc->old_filter->fir_len * desc->old_filter->fir_step;
        open_slot_mask = anc_fir_get_slot_mask(desc->path, open_taps);
        if (open_slot_mask == 0) {
            continue;
        }

        if (slot_mask & open_slot_mask) {
            return slot_mask & open_slot_mask;
        }
    }

    return 0;
}

static anc_fir_alloc_result_t anc_fir_alloc_validate_against_open_paths(const anc_fir_alloc_req_t *reqs, uint32_t req_num)
{
    anc_fir_alloc_result_t result;
    uint32_t i;

    result.status = ANC_FIR_ALLOC_OK;
    result.fail_path = ANC_FIR_PATH_QTY;
    result.fail_slot_mask = 0;

    for (i = 0; i < req_num; i++) {
        uint32_t primary_mask;
        uint32_t fallback_mask;
        uint32_t conflict_mask;

        if (!reqs[i].valid || reqs[i].taps == 0 || reqs[i].fir_slot_mask == 0) {
            continue;
        }

        primary_mask = reqs[i].primary_slot_mask;
        if (primary_mask == 0) {
            primary_mask = reqs[i].fir_slot_mask;
        }

        conflict_mask = anc_fir_get_open_path_conflict_mask(&reqs[i], primary_mask);
        if (conflict_mask == 0) {
            ((anc_fir_alloc_req_t *)&reqs[i])->selected_slot_mask = primary_mask;
            continue;
        }

        fallback_mask = reqs[i].fallback_slot_mask;
        if (fallback_mask) {
            conflict_mask = anc_fir_get_open_path_conflict_mask(&reqs[i], fallback_mask);
            if (conflict_mask == 0) {
                ((anc_fir_alloc_req_t *)&reqs[i])->selected_slot_mask = fallback_mask;
                continue;
            }
        }

        result.status = ANC_FIR_ALLOC_ERR_SLOT_CONFLICT;
        result.fail_path = reqs[i].path;
        result.fail_slot_mask = conflict_mask;
        return result;
    }

    return result;
}

static void anc_fir_trace_req_stream_mismatch_all(const anc_fir_alloc_req_t *reqs, uint32_t req_num)
{
    uint32_t i;

    for (i = 0; i < req_num; i++) {
        anc_fir_trace_req_stream_mismatch(&reqs[i]);
    }
}

static uint32_t anc_fir_get_active_paths(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type,
                                             int32_t ch_map, const anc_fir_path_desc_t **active_descs,
                                             aud_fir_item **active_cfgs, uint32_t max_active)
{
    uint32_t i;
    uint32_t active_num = 0;

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        const anc_fir_path_desc_t *desc = &anc_fir_path_descs[i];
        aud_fir_item *fir_cfg;

        if ((anc_type & desc->anc_type) == 0) {
            continue;
        }
        if (!anc_fir_path_req_enabled(desc, ch_map)) {
            continue;
        }

        fir_cfg = anc_fir_get_cfg_filter(desc, cfg);
        if (!fir_cfg || !fir_cfg->fir_len) {
            continue;
        }
        if (active_num >= max_active) {
            break;
        }

        active_descs[active_num] = desc;
        active_cfgs[active_num] = fir_cfg;
        active_num++;
    }

    return active_num;
}

static uint32_t anc_fir_prepare_path_filter(const anc_fir_path_desc_t *desc, const aud_fir_item *fir_cfg)
{
    uint32_t fir_len = 0;

    if (!desc || !desc->old_filter || !desc->open_flag || !fir_cfg) {
        return 0;
    }

    fir_filter_para_copy(desc->old_filter, fir_cfg);

    fir_len = fir_cfg->fir_len * fir_cfg->fir_step;
    if (fir_len != 0) {
        *desc->open_flag = 1;
    } else {
        *desc->open_flag = 0;
        anc_fir_active_selected_slot_mask[desc->path] = 0;
    }

    return fir_len;
}

static void anc_fir_apply_path_hw_cfg(const anc_fir_path_desc_t *desc, uint32_t fir_len,
                                      const anc_fir_alloc_req_t *req)
{
    const anc_fir_route_desc_t *route;

    if (!desc || !desc->old_filter || fir_len == 0) {
        return;
    }

    route = anc_fir_resolve_route_desc(desc->path,
                                       fir_len,
                                       req ? req->selected_slot_mask : 0);
    if (!route || !route->hw.order_reg_offset) {
        return;
    }

    TRACE(6, "%s: path=%d fir_len=%d fir_order=%d route_slot=%d order_reg=0x%x", __func__,
          desc->path, fir_len, desc->old_filter->fir_len, route->slot, route->hw.order_reg_offset);

    TRACE(6, "order_mask=0x%x order_shift=%d stream=0x%x stream2048=0x%x stream4096=0x%x",
          route->hw.order_field_mask, route->hw.order_field_shift, route->hw.stream_enable_mask,
          route->hw.stream_enable_mask_2048, route->hw.stream_enable_mask_4096);

    anc_fir_reg_set_field(route->hw.order_reg_offset, route->hw.order_field_mask,
                          route->hw.order_field_shift, desc->old_filter->fir_len);

    {
        volatile uint32_t *stream_en_reg =
            anc_fir_reg_ptr(anc_fir_slot_hw_descs[route->slot].stream_en_reg_off);

        *stream_en_reg |= route->hw.stream_enable_mask;
        if (fir_len > ANC_FIR_TAPS_1024) {
            *stream_en_reg |= route->hw.stream_enable_mask_2048;
        }
        if (fir_len > ANC_FIR_TAPS_2048) {
            *stream_en_reg |= route->hw.stream_enable_mask_4096;
        }
    }
}

static bool anc_fir_handle_alloc_result(const char *tag, const anc_fir_alloc_result_t *result, bool assert_on_fail)
{
    if (!result || result->status == ANC_FIR_ALLOC_OK) {
        return true;
    }

    TRACE(2, "%s: status=%d path=%d slot_mask=0x%x",
           tag, result->status, result->fail_path, result->fail_slot_mask);

    if (assert_on_fail) {
        ASSERT(false, "[%s] %s: status=%d path=%d slot_mask=0x%x",
               __func__, tag, result->status, result->fail_path, result->fail_slot_mask);
    }

    return false;
}

/* ===================== Public API ===================== */

#ifdef ANC_FIR_WITH_FADE
int32_t anc_fir_ramp_set_time(uint32_t ms)
{
    uint32_t lock;
    lock = int_lock();
    g_anc_fir_ramp_ms_new = ms;
    g_anc_fir_ramp_step_curr = anc_fir_ramp_get_step(ANC_SAMP_RATE_DISABLE_PLL, ms);
    int_unlock(lock);

    TRACE(5,"%s:g_anc_fir_ramp_ms_new=%d, g_anc_fir_ramp_step_curr=%d ...", __func__,
                                                                            g_anc_fir_ramp_ms_new,
                                                                            g_anc_fir_ramp_step_curr);

    return 0;
}
#endif

int32_t anc_fir_set_status(bool flag)
{
    TRACE(1,"%s: open=%d ...", __func__, flag);

    anc_fir_open_flag = flag;

    return 0;
}

void anc_fir_set_order_step(uint16_t max_order, uint16_t step)
{
    TRACE(1,"%s: order(%d), step(%d)...", __func__, max_order, step);

    fir_max_order = max_order;
    fir_sample_step = step;
}

anc_fir_alloc_status_t anc_fir_check_config(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    uint32_t i;
    uint32_t active_num;
    const anc_fir_path_desc_t *active_descs[ANC_FIR_PATH_QTY] = {0};
    aud_fir_item *active_cfgs[ANC_FIR_PATH_QTY] = {0};
    anc_fir_alloc_req_t fir_reqs[ANC_FIR_PATH_QTY] = {0};
    anc_fir_alloc_result_t alloc_result;

    active_num = anc_fir_get_active_paths(cfg, anc_type, anc_get_type_ch_map(anc_type),
                                              active_descs, active_cfgs,
                                              ARRAY_SIZE(active_descs));

    for (i = 0; i < active_num; i++) {
        const anc_fir_path_desc_t *desc = active_descs[i];
        aud_fir_item *fir_cfg = active_cfgs[i];
        anc_fir_fill_alloc_req(&fir_reqs[desc->path], desc->path,
                               desc->anc_type, desc->ch_map_bit, fir_cfg);
    }

    alloc_result = anc_fir_alloc_validate(fir_reqs, ARRAY_SIZE(fir_reqs));
    if (alloc_result.status != ANC_FIR_ALLOC_OK) {
        TRACE(2, "%s: status=%d", __func__, alloc_result.status);
        return alloc_result.status;
    }

    alloc_result = anc_fir_alloc_validate_against_open_paths(fir_reqs, ARRAY_SIZE(fir_reqs));
    if (alloc_result.status != ANC_FIR_ALLOC_OK) {
        TRACE(2, "%s: conflict status=%d", __func__, alloc_result.status);
        return alloc_result.status;
    }

    return ANC_FIR_ALLOC_OK;
}

void anc_fir_open(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    TRACE(1, "%s: anc_type=0x%x ...", __func__, anc_type);

    uint32_t i;
    uint32_t fir_len = 0;
    uint32_t active_num;
    const anc_fir_path_desc_t *active_descs[ANC_FIR_PATH_QTY] = {0};
    aud_fir_item *active_cfgs[ANC_FIR_PATH_QTY] = {0};

    anc_fir_alloc_req_t fir_reqs[ANC_FIR_PATH_QTY] = {0};
    anc_fir_alloc_result_t alloc_result;

    active_num = anc_fir_get_active_paths(cfg, anc_type, anc_get_type_ch_map(anc_type),
                                              active_descs, active_cfgs,
                                              ARRAY_SIZE(active_descs));

    for (i = 0; i < active_num; i++) {
        const anc_fir_path_desc_t *desc = active_descs[i];
        aud_fir_item *fir_cfg = active_cfgs[i];

        anc_fir_fill_alloc_req(&fir_reqs[desc->path], desc->path,
                               desc->anc_type, desc->ch_map_bit, fir_cfg);
    }

    alloc_result = anc_fir_alloc_validate(fir_reqs, ARRAY_SIZE(fir_reqs));
    if (!anc_fir_handle_alloc_result("fir alloc failed", &alloc_result, false)) {
        return;
    }

    alloc_result = anc_fir_alloc_validate_against_open_paths(fir_reqs, ARRAY_SIZE(fir_reqs));
    if (!anc_fir_handle_alloc_result("fir alloc conflict with open paths", &alloc_result, false)) {
        return;
    }

    anc_fir_trace_req(fir_reqs, ARRAY_SIZE(fir_reqs));
    anc_fir_trace_req_stream_mismatch_all(fir_reqs, ARRAY_SIZE(fir_reqs));//TODO: rmv it?

    for (i = 0; i < active_num; i++) {
        const anc_fir_path_desc_t *desc = active_descs[i];
        aud_fir_item *fir_cfg = active_cfgs[i];

        fir_len = anc_fir_prepare_path_filter(desc, fir_cfg);
        if (fir_len != 0) {
            anc_fir_active_selected_slot_mask[desc->path] = fir_reqs[desc->path].selected_slot_mask;
            anc_fir_apply_path_hw_cfg(desc, fir_len, &fir_reqs[desc->path]);
        }
    }

    anc_fir_ctrl_reg_open(anc_type, anc_get_type_ch_map(anc_type));

    if (!anc_fir_any_path_open()) {
        anc_fir_stream_enable_set_all(false);
    }

    anc_fir_comb_cfg_with_reqs(fir_reqs, ARRAY_SIZE(fir_reqs));
}

int anc_set_fir_cfg(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    uint32_t i;

    if (!anc_fir_path_opened(anc_type)) {
        TRACE(1, "%s: anc_type = %d not opened !!!", __func__, anc_type);
        err = ANC_TYPE_ERR;
        return err;
    }

    for (i = 0; i < ARRAY_SIZE(anc_fir_path_descs); i++) {
        const anc_fir_path_desc_t *desc = &anc_fir_path_descs[i];
        const anc_fir_route_desc_t *route;
        aud_fir_item *filter;
        uint32_t fir_len;

        if ((anc_type & desc->anc_type) == 0) {
            continue;
        }
        if (!anc_fir_desc_is_open(desc)) {
            continue;
        }
        if ((anc_get_type_ch_map(anc_type) & desc->ch_map_bit) == 0) {
            continue;
        }

        filter = anc_fir_get_cfg_filter(desc, cfg);
        if (!filter || filter->fir_bypass_flag) {
            continue;
        }

        fir_len = filter->fir_len * filter->fir_step;
        if (fir_len == 0) {
            continue;
        }

        route = anc_fir_resolve_route_desc(desc->path, fir_len, anc_fir_active_selected_slot_mask[desc->path]);
        if (!route) {
            TRACE(1, "%s: path=%d route missing", __func__, desc->path);
            return ANC_TYPE_ERR;
        }

        FIR_DBG_TRACE(5, "%s: path=%d fir_len=%d fir_step=%d taps=%d route_slot=%d",
              __func__, desc->path, filter->fir_len, filter->fir_step, fir_len, route->slot);

        err = anc_fir_update_coef_slot(route->slot, filter);
        if (err) {
            return err;
        }
    }

    return err;
}

bool anc_fir_opened(void)
{
    return anc_fir_open_flag;
}

void anc_fir_ctrl_reg_init(void)
{
    TRACE(1,"%s:...",__func__);

    uint32_t real_fir_clk;

    real_fir_clk = (fir_max_order * ANC_SAMP_RATE_ENABLE_PLL) / 4;
    TRACE(1, "%s: fir_max_order = %d, real_fir_clk = %d ", __func__, fir_max_order, real_fir_clk);

    hal_codec_fir_enable(real_fir_clk);
    hal_codec_fir_select_own_clock();

    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_EN_CLK_FIR, 0x1ff);
    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_SOFT_RSTN_FIR, 0x1ff);

    // set sample step
    anc_fir_sample_step_set_all(fir_sample_step);

#ifdef ANC_FIR_WITH_FADE
    anc_fir_ramp_param_apply();
#endif

    // disable FIR stream;
    anc_fir_stream_enable_set_all(false);

    codec->REG_BE8 |= CODEC_FIR_MEM_LP_MODE;
    codec->REG_104 &= ~CODEC_PDU_FS_SWAP;
}

void anc_fir_ctrl_reg_close(void)
{
    TRACE(1, "%s ...", __func__);

    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_SOFT_RSTN_FIR, 0x0);
    hal_codec_fir_disable();
    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_EN_CLK_FIR, 0x0);

    anc_fir_reset_open_flags();
    anc_fir_reset_selected_slot_masks();
    anc_fir_open_flag = 0;
}
