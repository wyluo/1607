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
#include <stddef.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "system_utils.h"
#include "anc_process.h"
#include "anc_internal.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

#define CODEC_SEL_OSC_LMT         (1 << 17)
#define LMT_DELAY_VAL             (1)
#define LMT_LA_DELAY_VAL          (1)
#define ANC_LMT_CH_NUM            (2)

/* Runtime-tunable config (defaults = hand-tuned values). Tool overrides via
 * anc_mixed_limiter_set_cfg(); individual setters persist here too, so
 * enable() re-applies the last tuned values instead of compile-time ones. */
static anc_mixed_limiter_cfg_t anc_mixed_limiter_cfg = {
    .threshold_db = -30,
    .att_time_ms = 10.0f,
    .rls_time_ms = 500.0f,
};

/* Per-channel LMT register layout. One descriptor drives all CH0/CH1 access
 * (same offsetof-based table pattern as anc_fir.c). REG_C30 hosts both
 * channels' LA_DELAY in disjoint bitfields. Coef registers are full-width. */
typedef struct {
    uint32_t ctrl_reg_off;
    uint32_t enable_bit;
    uint32_t th_update_bit;
    uint32_t th_mask;
    uint32_t th_shift;
    uint32_t delay_mask;
    uint32_t delay_shift;
    uint32_t la_delay_reg_off;
    uint32_t la_delay_mask;
    uint32_t la_delay_shift;
    uint32_t coefa_at_reg_off;
    uint32_t coefb_at_reg_off;
    uint32_t coefa_rt_reg_off;
    uint32_t coefb_rt_reg_off;
} anc_lmt_ch_t;

static const anc_lmt_ch_t anc_lmt_ch_descs[ANC_LMT_CH_NUM] = {
    {
        .ctrl_reg_off = offsetof(struct CODEC_T, REG_B88),
        .enable_bit = CODEC_LMT_ENABLE_CH0,
        .th_update_bit = CODEC_LMT_TH_UPDATE_CH0,
        .th_mask = CODEC_LMT_TH_CH0_MASK,
        .th_shift = CODEC_LMT_TH_CH0_SHIFT,
        .delay_mask = CODEC_LMT_DELAY_CH0_MASK,
        .delay_shift = CODEC_LMT_DELAY_CH0_SHIFT,
        .la_delay_reg_off = offsetof(struct CODEC_T, REG_C30),
        .la_delay_mask = CODEC_LMT_LA_DELAY_CH0_MASK,
        .la_delay_shift = CODEC_LMT_LA_DELAY_CH0_SHIFT,
        .coefa_at_reg_off = offsetof(struct CODEC_T, REG_B8C),
        .coefb_at_reg_off = offsetof(struct CODEC_T, REG_B90),
        .coefa_rt_reg_off = offsetof(struct CODEC_T, REG_B94),
        .coefb_rt_reg_off = offsetof(struct CODEC_T, REG_B98),
    },
    {
        .ctrl_reg_off = offsetof(struct CODEC_T, REG_BA0),
        .enable_bit = CODEC_LMT_ENABLE_CH1,
        .th_update_bit = CODEC_LMT_TH_UPDATE_CH1,
        .th_mask = CODEC_LMT_TH_CH1_MASK,
        .th_shift = CODEC_LMT_TH_CH1_SHIFT,
        .delay_mask = CODEC_LMT_DELAY_CH1_MASK,
        .delay_shift = CODEC_LMT_DELAY_CH1_SHIFT,
        .la_delay_reg_off = offsetof(struct CODEC_T, REG_C30),
        .la_delay_mask = CODEC_LMT_LA_DELAY_CH1_MASK,
        .la_delay_shift = CODEC_LMT_LA_DELAY_CH1_SHIFT,
        .coefa_at_reg_off = offsetof(struct CODEC_T, REG_BA4),
        .coefb_at_reg_off = offsetof(struct CODEC_T, REG_BA8),
        .coefa_rt_reg_off = offsetof(struct CODEC_T, REG_BAC),
        .coefb_rt_reg_off = offsetof(struct CODEC_T, REG_BB0),
    },
};

static inline volatile uint32_t *lmt_reg_ptr(uint32_t offset)
{
    return (volatile uint32_t *)((uint8_t *)codec + offset);
}

static inline void lmt_reg_set_field(uint32_t offset, uint32_t mask,
                                     uint32_t shift, uint32_t value)
{
    volatile uint32_t *reg = lmt_reg_ptr(offset);
    *reg = (*reg & ~mask) | ((value << shift) & mask);
}

/* clear TH_UPDATE -> write TH -> settle -> set TH_UPDATE */
static void lmt_threshold_update(const anc_lmt_ch_t *ch, int32_t threshold)
{
    volatile uint32_t *ctrl = lmt_reg_ptr(ch->ctrl_reg_off);
    *ctrl &= ~ch->th_update_bit;
    lmt_reg_set_field(ch->ctrl_reg_off, ch->th_mask, ch->th_shift, (uint32_t)threshold);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *ctrl |= ch->th_update_bit;
}

static void lmt_att_coefs_set(const anc_lmt_ch_t *ch, const anc_iir_coefs *coef)
{
    lmt_reg_set_field(ch->coefa_at_reg_off, 0xFFFFFFFF, 0, (uint32_t)-coef->coef_a[1]);
    lmt_reg_set_field(ch->coefb_at_reg_off, 0xFFFFFFFF, 0, (uint32_t)coef->coef_b[1]);
}

static void lmt_rls_coefs_set(const anc_lmt_ch_t *ch, const anc_iir_coefs *coef)
{
    lmt_reg_set_field(ch->coefa_rt_reg_off, 0xFFFFFFFF, 0, (uint32_t)-coef->coef_a[1]);
    lmt_reg_set_field(ch->coefb_rt_reg_off, 0xFFFFFFFF, 0, (uint32_t)coef->coef_b[1]);
}

static int32_t lmt_threshold_from_db(int32_t threshold_db)
{
    if (threshold_db > 0) {
        return 0x7fffff;
    }
    return (int32_t)(db_to_float(threshold_db) * 0x7fffff);
}

static bool anc_mixed_limiter_open_flag = false;

bool anc_mixed_limiter_opened(void)
{
    return anc_mixed_limiter_open_flag;
}

int32_t anc_mixed_limiter_set_status(bool flag)
{
    TRACE(2,"%s: flag(%d)...", __func__, flag);
    anc_mixed_limiter_open_flag = flag;

    return 0;
}

int32_t anc_mixed_limiter_enable(uint32_t ch_map, ANC_LIMITER_MODE mode)
{
    TRACE(2, "%s: ch_map(0x%x)...", __func__, ch_map);

    anc_iir_coefs att_coef = {0};
    anc_iir_coefs rls_coef = {0};
    anc_limiter_att_rls_coef_generate(&att_coef, anc_mixed_limiter_cfg.att_time_ms);
    anc_limiter_att_rls_coef_generate(&rls_coef, anc_mixed_limiter_cfg.rls_time_ms);
    int32_t threshold = lmt_threshold_from_db(anc_mixed_limiter_cfg.threshold_db);

    // 24M CLK
    codec->REG_864 &= ~CODEC_SEL_OSCX2_LMT;
    codec->REG_864 |= CODEC_SEL_OSC_LMT;
    codec->REG_860 = SET_BITFIELD(codec->REG_860, CODEC_EN_CLK_LMT, 1);

    codec->REG_C10 |= CODEC_ANC_LMT_MODE;

    if (mode) {
        codec->REG_C10 |= CODEC_ANC_LMT_SEL;
    } else {
        codec->REG_C10 &= ~CODEC_ANC_LMT_SEL;
    }

    for (uint32_t i = 0; i < ANC_LMT_CH_NUM; i++) {
        if (!(ch_map & (AUD_CHANNEL_MAP_CH0 << i))) {
            continue;
        }
        const anc_lmt_ch_t *ch = &anc_lmt_ch_descs[i];

        lmt_att_coefs_set(ch, &att_coef);
        lmt_rls_coefs_set(ch, &rls_coef);

        *lmt_reg_ptr(ch->ctrl_reg_off) |= ch->enable_bit;

        //update the threshold
        lmt_threshold_update(ch, threshold);

        lmt_reg_set_field(ch->ctrl_reg_off, ch->delay_mask, ch->delay_shift, LMT_DELAY_VAL);
        lmt_reg_set_field(ch->la_delay_reg_off, ch->la_delay_mask, ch->la_delay_shift, LMT_LA_DELAY_VAL);
    }

    return 0;
}

void anc_mixed_limiter_disable(uint32_t ch_map)
{
    TRACE(1, "%s ...", __func__);

    for (uint32_t i = 0; i < ANC_LMT_CH_NUM; i++) {
        if (!(ch_map & (AUD_CHANNEL_MAP_CH0 << i))) {
            continue;
        }
        *lmt_reg_ptr(anc_lmt_ch_descs[i].ctrl_reg_off) &= ~anc_lmt_ch_descs[i].enable_bit;
    }

    codec->REG_C10 &= ~CODEC_ANC_LMT_MODE;
    codec->REG_860 = SET_BITFIELD(codec->REG_860, CODEC_EN_CLK_LMT, 0);
    codec->REG_864 &= ~CODEC_SEL_OSC_LMT;
}

int32_t anc_mixed_limiter_set(uint32_t ch_map, int32_t threshold_db)
{
    anc_mixed_limiter_cfg.threshold_db = threshold_db;
    int32_t threshold = lmt_threshold_from_db(threshold_db);

    TRACE(4, "%s ch_map:%x, threshold_db:%d, threshold:0x%x", __func__, ch_map, threshold_db, threshold);

    for (uint32_t i = 0; i < ANC_LMT_CH_NUM; i++) {
        if (!(ch_map & (AUD_CHANNEL_MAP_CH0 << i))) {
            continue;
        }
        lmt_threshold_update(&anc_lmt_ch_descs[i], threshold);
    }

    return 0;
}

int anc_mixed_limiter_rls_time_set(uint32_t ch_map, float release_ms)
{
    TRACE(3, "%s ch_map:%d, release_time(*100):%d ...", __func__, ch_map, (int32_t)(release_ms * 100));

    anc_mixed_limiter_cfg.rls_time_ms = release_ms;
    anc_iir_coefs limiter_rls_coef = {0};

    anc_limiter_att_rls_coef_generate(&limiter_rls_coef, release_ms);

    for (uint32_t i = 0; i < ANC_LMT_CH_NUM; i++) {
        if (!(ch_map & (AUD_CHANNEL_MAP_CH0 << i))) {
            continue;
        }
        lmt_rls_coefs_set(&anc_lmt_ch_descs[i], &limiter_rls_coef);
    }

    return 0;
}

int anc_mixed_limiter_att_time_set(uint32_t ch_map, float attack_ms)
{
    TRACE(3, "%s ch_map:%d, attack_time(*100):%d(ms) ...", __func__, ch_map, (int32_t)(attack_ms * 100));

    anc_mixed_limiter_cfg.att_time_ms = attack_ms;
    anc_iir_coefs limiter_att_coef = {0};
    anc_limiter_att_rls_coef_generate(&limiter_att_coef, attack_ms);

    for (uint32_t i = 0; i < ANC_LMT_CH_NUM; i++) {
        if (!(ch_map & (AUD_CHANNEL_MAP_CH0 << i))) {
            continue;
        }
        lmt_att_coefs_set(&anc_lmt_ch_descs[i], &limiter_att_coef);
    }

    return 0;
}

int32_t anc_mixed_limiter_set_cfg(const anc_mixed_limiter_cfg_t *cfg)
{
    if (cfg == NULL) {
        return -1;
    }

    TRACE(4, "%s: th:%d att:%d rls:%d", __func__,
        cfg->threshold_db, (int32_t)(cfg->att_time_ms * 100),
        (int32_t)(cfg->rls_time_ms * 100));

    anc_mixed_limiter_cfg = *cfg;

    if (anc_mixed_limiter_open_flag) {
        uint32_t ch_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;

        anc_mixed_limiter_set(ch_map, cfg->threshold_db);
        anc_mixed_limiter_att_time_set(ch_map, cfg->att_time_ms);
        anc_mixed_limiter_rls_time_set(ch_map, cfg->rls_time_ms);
    }

    return 0;
}
