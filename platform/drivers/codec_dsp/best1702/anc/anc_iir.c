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
#include "anc_internal.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

static void anc_iir_clear_items(void *items0, void *items1, uint16_t cnt);
static void anc_iir_notch_enable_common(uint16_t notch_id);

int iir_filter_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, iir_parameter * __restrict filtes_old)
{
    int i;

    for (i = 0; i < filtes_old->iir_counter; i++) {
        iir_coefs[i].a1 = -filtes_old->iir_coef[i].coef_a[1];
        iir_coefs[i].a2 = -filtes_old->iir_coef[i].coef_a[2];
        iir_coefs[i].b0 = filtes_old->iir_coef[i].coef_b[0];
        iir_coefs[i].b1 = filtes_old->iir_coef[i].coef_b[1];
        iir_coefs[i].b2 = filtes_old->iir_coef[i].coef_b[2];
    }

    if (filtes_old->iir_counter > 0) {
        iir_coefs[0].b0 = (int32_t)((filtes_old->iir_coef[0].coef_b[0]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b1 = (int32_t)((filtes_old->iir_coef[0].coef_b[1]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b2 = (int32_t)((filtes_old->iir_coef[0].coef_b[2]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
    }

    return 0;
}

int iir_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, const anc_iir_coefs * __restrict filtes_old)
{
#if 0
    TRACE(1,"%s: iir_coefs:0x%x",__func__,(uint32_t)iir_coefs);
    TRACE(1,"%s: -filtes_old->coef_a[1]:0x%x",__func__,-filtes_old->coef_a[1]);
    TRACE(1,"%s: -filtes_old->coef_a[2]:0x%x",__func__, -filtes_old->coef_a[2]);
    TRACE(1,"%s: -filtes_old->coef_a[0]:0x%x",__func__, filtes_old->coef_b[0]);
    TRACE(1,"%s: -filtes_old->coef_b[1]:0x%x",__func__, filtes_old->coef_b[1]);
    TRACE(1,"%s: -filtes_old->coef_b[2]:0x%x",__func__, filtes_old->coef_b[2]);
#endif
    iir_coefs->a1 = -filtes_old->coef_a[1];
    iir_coefs->a2 = -filtes_old->coef_a[2];
    iir_coefs->b0 = filtes_old->coef_b[0];
    iir_coefs->b1 = filtes_old->coef_b[1];
    iir_coefs->b2 = filtes_old->coef_b[2];

    return 0;
}

static const anc_iir_hw_t anc_iir_hw[ANC_IIR_ID_NUM] = {
    [ANC_IIR_ID_0] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_248),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_260),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_264),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2A0),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2A4),
        .gaina_sync_tag            = "CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR0_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR0_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR0_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR0_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR0_BYPASS,
        .count_mask                = CODEC_CODEC_IIR0_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR0_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR0_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR0_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR0_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR0_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR0_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR0_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_308),
        .gain_ext_th_mask          = CODEC_CODEC_IIR0_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR0_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_0),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_0),
    },
    [ANC_IIR_ID_1] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_24C),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_268),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_26C),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2A8),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2AC),
        .gaina_sync_tag            = "CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR1_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR1_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR1_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR1_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR1_BYPASS,
        .count_mask                = CODEC_CODEC_IIR1_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR1_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR1_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR1_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR1_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR1_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR1_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR1_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_30C),
        .gain_ext_th_mask          = CODEC_CODEC_IIR1_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR1_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_1),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_1),
    },
    [ANC_IIR_ID_2] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_250),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_270),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_274),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2B0),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2B4),
        .gaina_sync_tag            = "CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR2_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR2_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR2_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR2_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR2_BYPASS,
        .count_mask                = CODEC_CODEC_IIR2_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR2_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR2_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR2_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR2_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR2_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR2_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR2_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_310),
        .gain_ext_th_mask          = CODEC_CODEC_IIR2_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR2_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_2),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_2),
    },
    [ANC_IIR_ID_3] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_254),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_278),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_27C),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2B8),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2BC),
        .gaina_sync_tag            = "CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR3_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR3_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR3_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR3_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR3_BYPASS,
        .count_mask                = CODEC_CODEC_IIR3_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR3_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR3_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR3_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR3_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR3_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR3_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR3_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_314),
        .gain_ext_th_mask          = CODEC_CODEC_IIR3_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR3_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_3),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_3),
    },
    [ANC_IIR_ID_4] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_680),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_280),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_284),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2C0),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2C4),
        .gaina_sync_tag            = "CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR4_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR4_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR4_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR4_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR4_BYPASS,
        .count_mask                = CODEC_CODEC_IIR4_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR4_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR4_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR4_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR4_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR4_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR4_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR4_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_690),
        .gain_ext_th_mask          = CODEC_CODEC_IIR4_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR4_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_4),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_4),
    },
    [ANC_IIR_ID_5] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_684),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_288),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_28C),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2C8),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2CC),
        .gaina_sync_tag            = "CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR5_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR5_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR5_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR5_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR5_BYPASS,
        .count_mask                = CODEC_CODEC_IIR5_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR5_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR5_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR5_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR5_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR5_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR5_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR5_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_694),
        .gain_ext_th_mask          = CODEC_CODEC_IIR5_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR5_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_5),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_5),
    },
    [ANC_IIR_ID_6] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_688),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_290),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_294),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2D0),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2D4),
        .gaina_sync_tag            = "CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR6_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR6_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR6_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR6_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR6_BYPASS,
        .count_mask                = CODEC_CODEC_IIR6_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR6_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR6_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR6_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR6_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR6_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR6_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR6_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_698),
        .gain_ext_th_mask          = CODEC_CODEC_IIR6_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR6_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_6),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_6),
    },
    [ANC_IIR_ID_7] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_68C),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_298),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_29C),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_2D8),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_2DC),
        .gaina_sync_tag            = "CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_update_bit       = CODEC_CODEC_IIR7_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR7_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR7_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR7_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR7_BYPASS,
        .count_mask                = CODEC_CODEC_IIR7_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR7_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR7_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR7_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR7_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR7_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_224),
        .ramp_en_bit               = CODEC_CODEC_IIR7_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR7_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_69C),
        .gain_ext_th_mask          = CODEC_CODEC_IIR7_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR7_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_7),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_7),
    },
    [ANC_IIR_ID_8] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_920),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_94C),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_950),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_99C),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9A0),
        .gaina_sync_tag            = "CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR8_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR8_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR8_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR8_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR8_BYPASS,
        .count_mask                = CODEC_CODEC_IIR8_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR8_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR8_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR8_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR8_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR8_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR8_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR8_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_9F8),
        .gain_ext_th_mask          = CODEC_CODEC_IIR8_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR8_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_8),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_8),
    },
    [ANC_IIR_ID_9] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_924),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_954),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_958),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9A4),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9A8),
        .gaina_sync_tag            = "CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR9_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR9_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR9_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR9_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR9_BYPASS,
        .count_mask                = CODEC_CODEC_IIR9_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR9_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR9_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR9_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR9_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR9_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR9_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR9_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_9FC),
        .gain_ext_th_mask          = CODEC_CODEC_IIR9_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR9_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_9),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_9),
    },
    [ANC_IIR_ID_10] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_928),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_95C),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_960),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9AC),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9B0),
        .gaina_sync_tag            = "CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR10_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR10_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR10_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR10_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR10_BYPASS,
        .count_mask                = CODEC_CODEC_IIR10_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR10_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR10_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR10_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR10_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR10_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR10_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR10_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A00),
        .gain_ext_th_mask          = CODEC_CODEC_IIR10_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR10_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_10),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_10),
    },
    [ANC_IIR_ID_11] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_92C),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_964),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_968),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9B4),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9B8),
        .gaina_sync_tag            = "CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR11_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR11_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR11_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR11_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR11_BYPASS,
        .count_mask                = CODEC_CODEC_IIR11_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR11_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR11_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR11_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR11_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR11_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR11_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR11_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A04),
        .gain_ext_th_mask          = CODEC_CODEC_IIR11_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR11_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_11),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_11),
    },
    [ANC_IIR_ID_12] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_930),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_96C),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_970),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9BC),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9C0),
        .gaina_sync_tag            = "CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR12_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR12_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR12_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR12_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR12_BYPASS,
        .count_mask                = CODEC_CODEC_IIR12_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR12_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR12_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR12_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR12_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR12_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR12_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR12_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A08),
        .gain_ext_th_mask          = CODEC_CODEC_IIR12_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR12_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_12),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_12),
    },
    [ANC_IIR_ID_13] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_934),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_974),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_978),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9C4),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9C8),
        .gaina_sync_tag            = "CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR13_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR13_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR13_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR13_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR13_BYPASS,
        .count_mask                = CODEC_CODEC_IIR13_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR13_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR13_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR13_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR13_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR13_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR13_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR13_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A0C),
        .gain_ext_th_mask          = CODEC_CODEC_IIR13_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR13_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_13),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_13),
    },
    [ANC_IIR_ID_14] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_938),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_97C),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_980),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9CC),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9D0),
        .gaina_sync_tag            = "CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR14_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR14_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR14_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR14_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR14_BYPASS,
        .count_mask                = CODEC_CODEC_IIR14_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR14_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR14_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR14_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR14_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR14_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR14_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR14_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A10),
        .gain_ext_th_mask          = CODEC_CODEC_IIR14_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR14_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_14),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_14),
    },
    [ANC_IIR_ID_15] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_93C),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_984),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_988),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9D4),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9D8),
        .gaina_sync_tag            = "CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR15_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR15_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR15_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR15_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR15_BYPASS,
        .count_mask                = CODEC_CODEC_IIR15_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR15_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR15_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR15_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR15_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR15_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR15_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR15_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A14),
        .gain_ext_th_mask          = CODEC_CODEC_IIR15_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR15_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_15),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_15),
    },
    [ANC_IIR_ID_16] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_940),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_98C),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_990),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9DC),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9E0),
        .gaina_sync_tag            = "CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR16_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR16_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR16_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR16_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR16_BYPASS,
        .count_mask                = CODEC_CODEC_IIR16_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR16_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR16_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR16_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR16_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR16_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR16_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR16_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A18),
        .gain_ext_th_mask          = CODEC_CODEC_IIR16_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR16_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_16),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_16),
    },
    [ANC_IIR_ID_17] = {
        .reg_ctrl_off              = offsetof(struct CODEC_T, REG_944),
        .reg_gaina_off             = offsetof(struct CODEC_T, REG_994),
        .reg_gainb_off             = offsetof(struct CODEC_T, REG_998),
        .reg_gaina_sync_off        = offsetof(struct CODEC_T, REG_9E4),
        .reg_gainb_sync_off        = offsetof(struct CODEC_T, REG_9E8),
        .gaina_sync_tag            = "CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC",
        .gainb_sync_tag            = "CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC",
        .reg_gain_ext_update_off   = offsetof(struct CODEC_T, REG_948),
        .gain_ext_update_bit       = CODEC_CODEC_IIR17_GAIN_EXT_UPDATE,
        .enable_bit                = CODEC_CODEC_IIR17_ENABLE,
        .iira_enable_bit           = CODEC_CODEC_IIR17_IIRA_ENABLE,
        .iirb_enable_bit           = CODEC_CODEC_IIR17_IIRB_ENABLE,
        .bypass_bit                = CODEC_CODEC_IIR17_BYPASS,
        .count_mask                = CODEC_CODEC_IIR17_COUNT_MASK,
        .count_shift               = CODEC_CODEC_IIR17_COUNT_SHIFT,
        .coef_swap_bit             = CODEC_CODEC_IIR17_COEF_SWAP,
        .coef_swap_status_sync_bit = CODEC_CODEC_IIR17_COEF_SWAP_STATUS_SYNC_1,
        .auto_stop_bit             = CODEC_CODEC_IIR17_AUTO_STOP,
        .lmt_bypass_bit            = CODEC_CODEC_IIR17_LMT_BYPASS,
        .ramp_en_reg_off           = offsetof(struct CODEC_T, REG_910),
        .ramp_en_bit               = CODEC_CODEC_IIR17_RAMP_EN,
        .ramp_cfg_update_bit       = CODEC_IIR17_RAMP_CFG_UPDATE,
        .gain_ext_th_reg_off       = offsetof(struct CODEC_T, REG_A1C),
        .gain_ext_th_mask          = CODEC_CODEC_IIR17_GAIN_EXT_TH_MASK,
        .gain_ext_th_shift         = CODEC_CODEC_IIR17_GAIN_EXT_TH_SHIFT,
        .coefs                     = ANC_IIR_DESC_COEFS(ANC_IIR_ID_17),
        .limiter_coefs             = ANC_IIR_DESC_LIMITER_COEFS(ANC_IIR_ID_17),
    },
};

STATIC_ASSERT(ANC_IIR_ID_NUM == 18, "ANC_IIR_ID_NUM changed, update coefs map check");
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_0,  0x1000); /* FF_L  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_1,  0x1400); /* TT_L  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_2,  0x1800); /* FF_R  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_3,  0x1C00); /* TT_R  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_4,  0x2000); /* FB_L  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_5,  0x2400); /* MC_L  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_6,  0x2800); /* FB_R  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_7,  0x2C00); /* MC_R  */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_8,  0x3000); /* FF1_L */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_9,  0x3400); /* FF2_L */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_10, 0x3800); /* FF3_L */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_11, 0x3C00); /* FB1_L */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_12, 0x4000); /* FF1_R */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_13, 0x4400); /* FF2_R */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_14, 0x4800); /* FF3_R */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_15, 0x4C00); /* FB1_R */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_16, 0x5000); /* MC1_L */
ANC_IIR_COEFS_MAP_CHECK(ANC_IIR_ID_17, 0x5400); /* MC1_R */

const anc_iir_hw_t *anc_iir_hw_get(enum ANC_IIR_ID_T iir_id)
{
    if (iir_id >= ANC_IIR_ID_NUM) {
        ASSERT(false, "[%s] invalid iir_id(%d)", __func__, iir_id);
    }
    return &anc_iir_hw[iir_id];
}

static void anc_iir_generic_exp_smooth_prepare(const anc_iir_init_common_desc_t *common)
{
    const anc_iir_coefs *coef;

#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        coef = common->gain_ramp_calib ? common->gain_ramp_calib : common->gain_ramp_normal;
    } else
#endif
    {
        coef = common->gain_ramp_normal;
    }

    if (!coef) {
        return;
    }

    for (enum ANC_IIR_COEFS_BANK_T bank = ANC_IIR_COEFS_BANK_A; bank < ANC_IIR_COEFS_BANK_NUM; bank++) {
        if (common->gain_ramp_coefs[bank]) {
            iir_coef_copy(&common->gain_ramp_coefs[bank][0], coef);
        }
    }
}

static void anc_iir_generic_limiter_prepare(const anc_iir_init_common_desc_t *common, const anc_iir_desc_t *desc)
{
    const anc_iir_coefs *attack = common->limiter_attack;
    const anc_iir_coefs *release = common->limiter_release;

    if (!attack || !release) {
        return;
    }

    const anc_iir_hw_t *hw = &anc_iir_hw[desc->iir_id];

    for (enum ANC_IIR_COEFS_BANK_T bank = ANC_IIR_COEFS_BANK_A; bank < ANC_IIR_COEFS_BANK_NUM; bank++) {
        if (hw->limiter_coefs[bank]) {
            iir_coef_copy(&hw->limiter_coefs[bank][0], attack);
            iir_coef_copy(&hw->limiter_coefs[bank][1], release);
        }
    }
}

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static void anc_iir_reg_reset(enum ANC_IIR_ID_T iir_id)
{
    TRACE(1,"%s: iir_id(%d)...", __func__, iir_id);
    const anc_iir_hw_t *hw = &anc_iir_hw[iir_id];
    volatile uint32_t *reg = ANC_CODEC_REG_PTR(hw->reg_ctrl_off);

    *reg &= ~hw->enable_bit;
    *reg &= ~hw->iira_enable_bit;
    *reg &= ~hw->iirb_enable_bit;
    *reg &= ~hw->coef_swap_bit;
    *reg &= ~hw->auto_stop_bit;

    if (hw->ramp_en_reg_off != 0) {
        volatile uint32_t *ramp_reg = ANC_CODEC_REG_PTR(hw->ramp_en_reg_off);
        *ramp_reg &= ~hw->ramp_en_bit;
    }
}

static void anc_iir_reg_enable(enum ANC_IIR_ID_T iir_id)
{
    TRACE(1,"%s: iir_id(%d)...", __func__, iir_id);
    const anc_iir_hw_t *hw = &anc_iir_hw[iir_id];

    if (hw->ramp_en_reg_off != 0) {
        volatile uint32_t *ramp_reg = ANC_CODEC_REG_PTR(hw->ramp_en_reg_off);
        *ramp_reg |= hw->ramp_en_bit;
    }

    volatile uint32_t *reg = ANC_CODEC_REG_PTR(hw->reg_ctrl_off);
    *reg |= hw->auto_stop_bit;
    *reg |= hw->iira_enable_bit;
    *reg |= hw->iirb_enable_bit;
    *reg |= hw->enable_bit;
}
#endif

typedef struct {
    uint8_t iir_id;
    uint32_t clk_bit;
    uint32_t reg_iir_off;
    uint32_t gaincal_ext_bypass;
    uint32_t gainuse_ext_bypass;
    uint32_t gain_ext_sel_reg_off;
    uint32_t gain_ext_sel_bit;
    uint32_t bypass_bit;
    uint32_t lmt_bypass_bit;
    uint32_t auto_stop_bit;
    uint32_t iira_enable_bit;
    uint32_t iirb_enable_bit;
    uint32_t enable_bit;
    uint32_t count_mask;
    uint32_t count_shift;
    uint32_t count_val;
    void (*exp_smooth_prepare)(void);
    void (*limiter_prepare)(const anc_runtime_cfg_t *runtime_cfg);
    const anc_runtime_cfg_t *runtime_cfg;
    void *iir_items0;
    void *iir_items1;
    uint16_t iir_items_cnt;
    uint16_t notch_id;
    volatile int32_t *coef_using;
} anc_iir_init_cfg_t;

static void anc_iir_write_reg_off(uint32_t reg_off, uint32_t val)
{
    *(volatile uint32_t *)((uint8_t *)codec + reg_off) = val;
}

static uint32_t anc_iir_read_reg_off(uint32_t reg_off)
{
    return *(volatile uint32_t *)((uint8_t *)codec + reg_off);
}

static const anc_iir_init_common_desc_t *anc_iir_prepare_common;
static const anc_iir_desc_t *anc_iir_prepare_desc;

static void anc_iir_common_exp_smooth_prepare(void)
{
    if (anc_iir_prepare_common) {
        anc_iir_generic_exp_smooth_prepare(anc_iir_prepare_common);
    }

    if (anc_iir_prepare_common && anc_iir_prepare_common->exp_smooth_prepare) {
        anc_iir_prepare_common->exp_smooth_prepare();
    }
}

static void anc_iir_generic_limiter_reg_apply(const anc_iir_init_common_desc_t *common)
{
    uint32_t reg;

    if (!common->limiter_attack || !common->limiter_release) {
        return;
    }

    if (common->limiter_attack_old) {
        *common->limiter_attack_old = *common->limiter_attack;
    }

    if (common->limiter_release_old) {
        *common->limiter_release_old = *common->limiter_release;
    }

    if (common->lmt_bypass_reg_off && common->lmt_bypass_bit) {
        reg = anc_iir_read_reg_off(common->lmt_bypass_reg_off);
        reg &= ~common->lmt_bypass_bit;
        anc_iir_write_reg_off(common->lmt_bypass_reg_off, reg);
    }

    if (common->lmt_th_update_reg_off && common->lmt_th_update_bit) {
        reg = anc_iir_read_reg_off(common->lmt_th_update_reg_off);
        reg &= ~common->lmt_th_update_bit;
        anc_iir_write_reg_off(common->lmt_th_update_reg_off, reg);
    }

    if (common->lmt_th_reg_off && common->lmt_th_mask) {
        reg = anc_iir_read_reg_off(common->lmt_th_reg_off);
        reg = (reg & ~common->lmt_th_mask) | ((common->lmt_th_value << common->lmt_th_shift) & common->lmt_th_mask);
        anc_iir_write_reg_off(common->lmt_th_reg_off, reg);
        hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    }

    if (common->lmt_th_update_reg_off && common->lmt_th_update_bit) {
        reg = anc_iir_read_reg_off(common->lmt_th_update_reg_off);
        reg |= common->lmt_th_update_bit;
        anc_iir_write_reg_off(common->lmt_th_update_reg_off, reg);
    }

    if (common->lmt_la_delay_reg_off && common->lmt_la_delay_mask) {
        reg = anc_iir_read_reg_off(common->lmt_la_delay_reg_off);
        reg = (reg & ~common->lmt_la_delay_mask) | ((common->lmt_la_delay_value << common->lmt_la_delay_shift) & common->lmt_la_delay_mask);
        anc_iir_write_reg_off(common->lmt_la_delay_reg_off, reg);
    }
}

static void anc_iir_common_limiter_prepare(const anc_runtime_cfg_t *runtime_cfg)
{
    uint32_t reg;
    bool limiter_enabled = runtime_cfg ? runtime_cfg->limiter_enabled : false;

    if (anc_iir_prepare_common && anc_iir_prepare_desc && anc_iir_prepare_common->limiter_attack &&
        limiter_enabled) {
        anc_iir_generic_limiter_prepare(anc_iir_prepare_common, anc_iir_prepare_desc);
        anc_iir_generic_limiter_reg_apply(anc_iir_prepare_common);
    } else if (anc_iir_prepare_common &&
             anc_iir_prepare_common->lmt_bypass_reg_off &&
             anc_iir_prepare_common->lmt_bypass_bit) {
        reg = anc_iir_read_reg_off(anc_iir_prepare_common->lmt_bypass_reg_off);
        reg |= anc_iir_prepare_common->lmt_bypass_bit;
        anc_iir_write_reg_off(anc_iir_prepare_common->lmt_bypass_reg_off, reg);
    }

    if (anc_iir_prepare_common && anc_iir_prepare_common->limiter_prepare) {
        anc_iir_prepare_common->limiter_prepare();
    }
}

/* Set IIR clock enable bits in REG_06C.EN_CLK_IIR_ANC (dual of anc_ctrl_reg_disable_iir_clk_bits). */
static void anc_iir_clk_enable_bits(uint32_t set_mask)
{
    uint32_t iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);

    iir_clk_value |= set_mask;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
}

/* Apply ramp step/interval to shared REG_220 and pulse per-IIR cfg update
 * bits in REG_C1C. id_mask bit n selects ANC_IIR_ID_n. */
void anc_iir_ramp_cfg_apply(uint32_t id_mask)
{
    uint32_t update_mask = 0;

    for (uint32_t id = 0; id < ANC_IIR_ID_NUM; id++) {
        if (id_mask & (1u << id)) {
            update_mask |= anc_iir_hw[id].ramp_cfg_update_bit;
        }
    }

    if (update_mask == 0) {
        return;
    }

    codec->REG_C1C &= ~update_mask;
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, anc_get_linear_ramp_step_curr());
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= update_mask;
}

static void anc_iir_init_common(const anc_iir_init_cfg_t *cfg)
{
    uint32_t reg;

    anc_iir_clk_enable_bits(cfg->clk_bit);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset((enum ANC_IIR_ID_T)cfg->iir_id);
    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg |= cfg->gaincal_ext_bypass;
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);

    anc_iir_ramp_cfg_apply(1u << cfg->iir_id);
#else
    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg &= ~cfg->enable_bit;
    reg &= ~cfg->iira_enable_bit;
    reg &= ~cfg->iirb_enable_bit;
    reg &= ~cfg->auto_stop_bit;
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);

    if (cfg->exp_smooth_prepare) {
        cfg->exp_smooth_prepare();
    }

    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg &= ~cfg->gaincal_ext_bypass;
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);
#endif

    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg &= ~cfg->gainuse_ext_bypass;
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);

    reg = anc_iir_read_reg_off(cfg->gain_ext_sel_reg_off);
    reg &= ~cfg->gain_ext_sel_bit;
    anc_iir_write_reg_off(cfg->gain_ext_sel_reg_off, reg);

    if (cfg->limiter_prepare) {
        cfg->limiter_prepare(cfg->runtime_cfg);
    }

    if (cfg->iir_items_cnt) {
        anc_iir_clear_items(cfg->iir_items0, cfg->iir_items1, cfg->iir_items_cnt);
    }

    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg &= ~cfg->bypass_bit;
    reg = (reg & ~cfg->count_mask) | ((cfg->count_val << cfg->count_shift) & cfg->count_mask);
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);

    if (cfg->notch_id) {
        anc_iir_notch_enable_common(cfg->notch_id);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable((enum ANC_IIR_ID_T)cfg->iir_id);
#else
    reg = anc_iir_read_reg_off(cfg->reg_iir_off);
    reg |= cfg->auto_stop_bit;
    reg |= cfg->iira_enable_bit;
    reg |= cfg->iirb_enable_bit;
    reg |= cfg->enable_bit;
    anc_iir_write_reg_off(cfg->reg_iir_off, reg);
#endif

    anc_iir_coef_using_reset_by_id((enum ANC_IIR_ID_T)cfg->iir_id);
}

static void anc_iir_clear_items(void *items0, void *items1, uint16_t cnt)
{
    struct _anc_iir_coefs *p0 = (struct _anc_iir_coefs *)items0;
    struct _anc_iir_coefs *p1 = (struct _anc_iir_coefs *)items1;

    for (uint16_t i = 0; i < cnt; i++) {
        if (p0) {
            p0[i].a1 = 0;
            p0[i].a2 = 0;
            p0[i].b0 = 0;
            p0[i].b1 = 0;
            p0[i].b2 = 0;
        }
        if (p1) {
            p1[i].a1 = 0;
            p1[i].a2 = 0;
            p1[i].b0 = 0;
            p1[i].b1 = 0;
            p1[i].b2 = 0;
        }
    }
}

static void anc_iir_notch_enable_common(uint16_t notch_id)
{
    if (anc_hw_notch_opened()) {
        anc_hw_notch_enable(notch_id);
    }
}

void anc_iir_init_common_desc(const anc_iir_init_common_desc_t *common, const anc_iir_desc_t *desc, const anc_runtime_cfg_t *runtime_cfg)
{
    anc_iir_init_cfg_t cfg;

    memset(&cfg, 0, sizeof(cfg));

    anc_iir_prepare_common = common;
    anc_iir_prepare_desc = desc;

    cfg.iir_id = desc->iir_id;
    const anc_iir_hw_t *hw = &anc_iir_hw[desc->iir_id];
    cfg.clk_bit = common->clk_bit;
    cfg.reg_iir_off = hw->reg_ctrl_off;
    cfg.gaincal_ext_bypass = common->gaincal_ext_bypass;
    cfg.gainuse_ext_bypass = common->gainuse_ext_bypass;
    cfg.gain_ext_sel_reg_off = common->gain_ext_sel_reg_off;
    cfg.gain_ext_sel_bit = common->gain_ext_sel_bit;
    cfg.bypass_bit = hw->bypass_bit;
    cfg.lmt_bypass_bit = common->lmt_bypass_bit;
    cfg.auto_stop_bit = common->auto_stop_bit;
    cfg.iira_enable_bit = hw->iira_enable_bit;
    cfg.iirb_enable_bit = hw->iirb_enable_bit;
    cfg.enable_bit = common->enable_bit;
    cfg.count_mask = hw->count_mask;
    cfg.count_shift = hw->count_shift;
    cfg.count_val = common->count_val;
    cfg.exp_smooth_prepare = anc_iir_common_exp_smooth_prepare;
    cfg.limiter_prepare = anc_iir_common_limiter_prepare;
    cfg.iir_items0 = (void *)hw->coefs[ANC_IIR_COEFS_BANK_A];
    cfg.iir_items1 = (void *)hw->coefs[ANC_IIR_COEFS_BANK_B];
    cfg.runtime_cfg = runtime_cfg;
    cfg.iir_items_cnt = IIR_COUNTER;
    cfg.notch_id = common->notch_id;
    cfg.coef_using = common->coef_using;

    anc_iir_init_common(&cfg);
}
