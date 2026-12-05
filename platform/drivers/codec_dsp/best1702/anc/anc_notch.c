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

#include <stdint.h>
#include <stdbool.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "hal_trace.h"
#include "anc_process.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

/*******************************iir0~iir15 HW adj notch config*********************************/
static anc_hw_notch_cfg_t anc_hw_notch_cfg = {
    .ra      = 0x00E66666,
    .ras     = 0x00CF5C29,
    .alpha   = 0x00E66666,
    .delta   = 0x00004189,
    .flt_th1 = 0x00000000,
    .flt_th2 = 0x01FFFFFF,
    .var_th  = 0x01FFFFFF,
};

#define ANF_FIELD_MASK                0x1FFFFFFu
#define ANF_BYPASS_BIT                (1u << 25)
#define NOTCH_REG_PTR(off)            ((volatile uint32_t *)((uint8_t *)codec + (off)))

/* Byte offset of ANF_RA register for each HW notch IIR. */
static const uint16_t notch_iir_base_off[ANC_HW_NOTCH_IIR_NUM] = {
    [ANC_HW_NOTCH_IIR0]  = 0x610,
    [ANC_HW_NOTCH_IIR1]  = 0x62C,
    [ANC_HW_NOTCH_IIR2]  = 0x648,
    [ANC_HW_NOTCH_IIR3]  = 0x664,
    [ANC_HW_NOTCH_IIR4]  = 0x6A0,
    [ANC_HW_NOTCH_IIR6]  = 0x6BC,
    [ANC_HW_NOTCH_IIR8]  = 0xA48,
    [ANC_HW_NOTCH_IIR9]  = 0xA64,
    [ANC_HW_NOTCH_IIR10] = 0xA80,
    [ANC_HW_NOTCH_IIR11] = 0xA9C,
    [ANC_HW_NOTCH_IIR12] = 0xAB8,
    [ANC_HW_NOTCH_IIR13] = 0xAD4,
    [ANC_HW_NOTCH_IIR14] = 0xAF0,
    [ANC_HW_NOTCH_IIR15] = 0xB0C,
};

static bool anc_hw_notch_open_flag = false;

bool anc_hw_notch_opened(void)
{
    return anc_hw_notch_open_flag;
}

int32_t anc_hw_notch_set_status(bool flag)
{
    TRACE(2, "%s flag=%d...", __func__, flag);
    anc_hw_notch_open_flag = flag;

    return 0;
}

static int32_t anc_hw_notch_set_filter(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(2, "%s: iir_index=%d...", __func__, iir_index);
    if (iir_index >= ANC_HW_NOTCH_IIR_NUM) {
        return -1;
    }

    volatile uint32_t *reg = NOTCH_REG_PTR(notch_iir_base_off[iir_index]);

    reg[0] = (reg[0] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.ra      & ANF_FIELD_MASK);
    reg[1] = (reg[1] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.ras     & ANF_FIELD_MASK);
    reg[2] = (reg[2] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.alpha   & ANF_FIELD_MASK);
    reg[3] = (reg[3] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.delta   & ANF_FIELD_MASK);
    reg[4] = (reg[4] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.flt_th1 & ANF_FIELD_MASK);
    reg[5] = (reg[5] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.flt_th2 & ANF_FIELD_MASK);
    reg[6] = (reg[6] & ~ANF_FIELD_MASK) | (anc_hw_notch_cfg.var_th  & ANF_FIELD_MASK);

    return 0;
}

int32_t anc_hw_notch_set_cfg(const anc_hw_notch_cfg_t *cfg)
{
    if (cfg == NULL) {
        return -1;
    }

    TRACE(1, "%s...", __func__);

    anc_hw_notch_cfg = *cfg;

    if (anc_hw_notch_open_flag) {
        for (uint32_t i = 0; i < ANC_HW_NOTCH_IIR_NUM; i++) {
            anc_hw_notch_set_filter((enum ANC_HW_NOTCH_IIR_ID)i);
        }
    }

    return 0;
}

int32_t anc_hw_notch_enable(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(2, "%s: iir_index=%d...", __func__, iir_index);
    if (iir_index >= ANC_HW_NOTCH_IIR_NUM) {
        return -1;
    }

    anc_hw_notch_set_filter(iir_index);

    volatile uint32_t *reg = NOTCH_REG_PTR(notch_iir_base_off[iir_index]);
    reg[0] &= ~ANF_BYPASS_BIT;

    return 0;
}

int32_t anc_hw_notch_disable(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(2, "%s: iir_index=%d...", __func__, iir_index);
    if (iir_index >= ANC_HW_NOTCH_IIR_NUM) {
        return -1;
    }

    volatile uint32_t *reg = NOTCH_REG_PTR(notch_iir_base_off[iir_index]);
    reg[0] |= ANF_BYPASS_BIT;

    return 0;
}
