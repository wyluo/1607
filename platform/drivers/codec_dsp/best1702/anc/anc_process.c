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
#include "hal_dma.h"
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
#include "anc_type_config.h"

/* NOTE: ANC_DEHOWLING and ANC FIR share the same FIR hardware resources.
 * They must NOT be opened simultaneously at runtime, otherwise hardware
 * conflicts occur. The mutual exclusion must be enforced by the caller
 * (do not call anc_open(ANC_DEHOWLING) while anc_fir is opened, and vice
 * versa). */

/**********************************macro**************************************/

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;


#define CALIB_GAIN_Q (1<<12)
#define FIXED_COEF_Q (1<<27)
#define ANC_GAIN_RAMP_THRESHLD (40)
#define ANC_GAIN_RAMP_GAIN_PRE (ANC_GAIN_RAMP_THRESHLD + 10)
#define ANC_GAIN_RAMP_ZERO (10)
#define ANC_GAIN_RAMP_BURST_THRESHLD (ANC_GAIN_RAMP_THRESHLD*10000)
#define ANC_FAST_CALIB_MODE

#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
#define ANC_LINEAR_SMOOTH_CHECK
#endif


volatile static int anc_output_ch_map = AUD_CHANNEL_MAP_CH0;

static int32_t trace_counter=0;

volatile static bool using_tt_as_ff_en = false;

#define TRACE_COUNTER (10000)

static anc_bf_cfg_t g_anc_bf_cfg = {
    .enable = 0,

    .tt_delay_flag = 0,
    .tt_delay_num = 0,
    .tt_pdu_mix_flag = 0,
    .tt_pdu_off_flag = 0,

    .anc_ff_calib_gain = CALIB_GAIN_Q,
    .anc_tt_calib_gain = CALIB_GAIN_Q,
};
/*******************************iir ramp linear smooth mode*********************************/

POSSIBLY_UNUSED volatile static struct _anc_coef_ctrl *anc_coef_ctrl=(volatile struct _anc_coef_ctrl *)&codec->REG_48C;

#define ANC_SMOOTH_RAMP_DELAY_MS                  (500)

#if defined(ANC_LINEAR_SMOOTH_CHECK)
#define ANC_LINEAR_SMOOTH_CHECK_TIMES             (3)

#endif
static uint32_t g_anc_linear_ramp_ms_curr = 300;

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)

#define CODEC_IIR_RAMP_STEP_MAX                   (1<<27)

static uint32_t g_anc_linear_ramp_ms_new = 300;
static uint32_t g_anc_linear_ramp_step_new = 1193; //CODEC_IIR_RAMP_STEP_MAX * (1 << CODEC_IIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
static uint32_t g_anc_linear_ramp_step_curr = 1193;

uint32_t anc_get_linear_ramp_step_curr(void)
{
    return g_anc_linear_ramp_step_curr;
}

static uint32_t anc_ramp_get_step(uint32_t sample_rate, uint32_t ramp_ms)
{
    return CODEC_IIR_RAMP_STEP_MAX * (1 << CODEC_IIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
}
#endif

int32_t anc_ramp_set_time(uint32_t ms)
{
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)

    uint32_t lock;
    lock = int_lock();
    g_anc_linear_ramp_ms_new = ms;
    g_anc_linear_ramp_step_new = anc_ramp_get_step(ANC_SAMP_RATE_DISABLE_PLL, ms);
    int_unlock(lock);
    TRACE(5,"%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,g_anc_linear_ramp_ms_curr,
                                                                                                g_anc_linear_ramp_step_curr,
                                                                                                g_anc_linear_ramp_ms_new,
                                                                                                g_anc_linear_ramp_step_new);
#else
    g_anc_linear_ramp_ms_curr = ANC_SMOOTH_RAMP_DELAY_MS;
#endif

    return 0;
}

int32_t anc_ramp_get_time(void)
{
    // ms
    return g_anc_linear_ramp_ms_curr;
}

static int iir_filter_para_copy(iir_parameter *filtes_old,const aud_item *filtes_new,uint16_t iir_counter)
{
    filtes_old->iir_bypass_flag = filtes_new->iir_bypass_flag;
    filtes_old->iir_counter = filtes_new->iir_counter;

    int i;

    if (filtes_new->iir_counter > iir_counter) {
        TRACE(1,"%s: warning filtes_new->iir_counter:%d",__func__,filtes_new->iir_counter);
        filtes_old->iir_counter = iir_counter;
    }
    else if (filtes_new->iir_counter <= 0) {
        TRACE(1,"%s: warning filtes_new->iir_counter:%d",__func__,filtes_new->iir_counter);
        filtes_old->iir_counter = 0;
        filtes_old->iir_bypass_flag = 1;
    }

    for (i = 0; i < filtes_old->iir_counter; i++) {
        filtes_old->iir_coef[i] = filtes_new->iir_coef[i];
    }

    for ( ; i < iir_counter; i++) {
        filtes_old->iir_coef[i].coef_a[0] = FIXED_COEF_Q;
        filtes_old->iir_coef[i].coef_a[1] = 0;
        filtes_old->iir_coef[i].coef_a[2] = 0;
        filtes_old->iir_coef[i].coef_b[0] = FIXED_COEF_Q;
        filtes_old->iir_coef[i].coef_b[1] = 0;
        filtes_old->iir_coef[i].coef_b[2] = 0;
    }

    filtes_old->total_gain = filtes_new->total_gain;
    filtes_old->iir_counter = iir_counter;

    return 0;
}

static bool anc_debug_en = 0;
int anc_limiter_att_rls_coef_generate(anc_iir_coefs *limiter_coef, float lmiter_time)
{
    if((lmiter_time >= 0.1f ) && (lmiter_time <= 671088.64f )) {
        limiter_coef->coef_b[0] = 0;
        limiter_coef->coef_b[1] = 134217728/(uint32_t)(lmiter_time*100);
        limiter_coef->coef_b[2] = 0;

        limiter_coef->coef_a[0] = 134217728;
        limiter_coef->coef_a[1] = -(134217728 -limiter_coef->coef_b[1]);
        limiter_coef->coef_a[2] = 0;
    } else {
        TRACE(1,"%s: [warning]Error lmiter_time:%d", __func__, (uint32_t)(lmiter_time*100));
    }

    return 0;
}

static void anc_trace_limiter_params(const aud_item *item)
{
    int time_int;
    int time_Fra;

    TRACE(1,"limiter_flag:%d", item->limiter_flag);

    time_int = (int)(item->limiter_th);
    time_Fra = (int)(item->limiter_th * 1000) - ((int)item->limiter_th) * 1000;
    TRACE(1,"limiter_th(dB):%d.%d", time_int, time_Fra);

    time_int = (int)(item->limiter_att_time);
    time_Fra = (int)(item->limiter_att_time * 1000) - ((int)item->limiter_att_time) * 1000;
    TRACE(1,"limiter_att_time(ms):%d.%d", time_int, time_Fra);

    time_int = (int)(item->limiter_rls_time);
    time_Fra = (int)(item->limiter_rls_time * 1000) - ((int)item->limiter_rls_time) * 1000;
    TRACE(1,"limiter_rls_time(ms):%d.%d", time_int, time_Fra);
}

static void anc_trace_iir_coefs(const char *tag, const aud_item *item, int counter)
{
    for (int j = 0; j < counter; j++) {
        TRACE(1,"iir coef %s 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                tag,
                item->iir_coef[j].coef_b[0],
                item->iir_coef[j].coef_b[1],
                item->iir_coef[j].coef_b[2],
                item->iir_coef[j].coef_a[0],
                item->iir_coef[j].coef_a[1],
                item->iir_coef[j].coef_a[2]);
    }
}

POSSIBLY_UNUSED static void anc_trace_iir_cfg(const char *name, const char *tag, const aud_item *item, int counter)
{
    TRACE(1,"%s gain: %d, counter: %d iir_bypass_flag: %d ", name, item->total_gain, item->iir_counter, item->iir_bypass_flag);
    TRACE(1,"%s dac_gain_offset %d, adc_gain_offset %d", name, item->dac_gain_offset, item->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
    anc_trace_limiter_params(item);
#endif

    anc_trace_iir_coefs(tag, item, counter);
}

/**
 * @brief      Update coef and store gain,
 * fadein: enable: use anc_set_gain(), disable: anc_set_gain() to set gain to 0.
 *
 * @param[in]  cfg   coef and gain
 */

#define CODEC_REG_PTR(off)              ((volatile uint32_t *)((uint8_t *)codec + (off)))
#define IIR_COEF_USING_BASE_BIT_OFFSET  8

static void anc_ctrl_reg_update_enable_bits(void);

static void anc_ramp_set_timer(enum ANC_IIR_ID_T iir_id)
{
    uint32_t ticks = MS_TO_TICKS(g_anc_linear_ramp_ms_curr);

    TRACE(3,"%s: iir_id=%d, ramp_ms=%d", __func__, iir_id, g_anc_linear_ramp_ms_curr);

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (cfg->switching_delay != NULL) {
            *cfg->switching_delay = ticks;
        }
    }
}

static bool anc_iir_switch_coeff_is_ramping(void)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->ramping_flag != NULL &&
            *anc_type_config_get_by_index(i)->ramping_flag) {
            return true;
        }
    }
    return false;
}

static void anc_ramp_update_step(enum ANC_IIR_ID_T iir_id)
{
    if ((g_anc_linear_ramp_step_curr != g_anc_linear_ramp_step_new) && (!anc_iir_switch_coeff_is_ramping())) {
        uint32_t lock;
        lock = int_lock();
        g_anc_linear_ramp_ms_curr = g_anc_linear_ramp_ms_new;
        g_anc_linear_ramp_step_curr = g_anc_linear_ramp_step_new;
        anc_ramp_set_timer(iir_id);
        int_unlock(lock);
        anc_iir_ramp_cfg_apply(ANC_IIR_ID_MASK_ALL);
        TRACE(4,"%s:ramp ms=%d, ramp step=%d, iir_id=%d ...",__func__,g_anc_linear_ramp_ms_curr, g_anc_linear_ramp_step_curr, iir_id);
    }
}

int anc_set_limiter_enabled(enum ANC_TYPE_T anc_type, bool enabled)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->type == anc_type) {
            anc_type_config_get_by_index(i)->runtime_cfg.limiter_enabled = enabled;
            return 0;
        }
    }
    return -1;
}

static bool anc_any_type_ch0_active(void)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->is_psap_module) continue;
        if (anc_type_config_get_by_index(i)->open_flag && *anc_type_config_get_by_index(i)->open_flag &&
            anc_type_config_get_by_index(i)->ch_map && (*anc_type_config_get_by_index(i)->ch_map & AUD_CHANNEL_MAP_CH0)) {
            return true;
        }
    }
    return false;
}

static bool anc_any_type_ch1_active(void)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->is_psap_module) continue;
        if (anc_type_config_get_by_index(i)->open_flag && *anc_type_config_get_by_index(i)->open_flag &&
            anc_type_config_get_by_index(i)->ch_map && (*anc_type_config_get_by_index(i)->ch_map & AUD_CHANNEL_MAP_CH1)) {
            return true;
        }
    }
    return false;
}

static void anc_tws_update_reg(void)
{
    uint32_t ff_tws_active = 0;
    uint32_t fb_tws_active = 0;
    uint32_t tt_tws_active = 0;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *config = anc_type_config_get_by_index(i);

        if (config->open_flag == NULL || !(*config->open_flag)) {
            continue;
        }

        if (config->tws_route_r_to_l != NULL && *config->tws_route_r_to_l) {
            if (config->tws_reg_mask == CODEC_CODEC_ANC_FF_TWSCH_EN) {
                ff_tws_active = 1;
                if (config->type == ANC_TALKTHRU) {
                    tt_tws_active = 1;
                }
            } else if (config->tws_reg_mask == CODEC_CODEC_ANC_FB_TWSCH_EN) {
                fb_tws_active = 1;
            }
        }
    }

    if (ff_tws_active) {
        codec->REG_33C |= CODEC_CODEC_ANC_FF_TWSCH_EN;
    } else {
        codec->REG_33C &= ~CODEC_CODEC_ANC_FF_TWSCH_EN;
    }

    if (fb_tws_active) {
        codec->REG_33C |= CODEC_CODEC_ANC_FB_TWSCH_EN;
    } else {
        codec->REG_33C &= ~CODEC_CODEC_ANC_FB_TWSCH_EN;
    }

    if (tt_tws_active) {
        codec->REG_33C |= CODEC_CODEC_TT_OUT_OFF_CH1;
        codec->REG_33C &= ~CODEC_CODEC_TT_PDU_OFF_CH1;
    } else if (using_tt_as_ff_en) {
        codec->REG_33C &= ~CODEC_CODEC_TT_OUT_OFF_CH1;
        codec->REG_33C |= CODEC_CODEC_TT_PDU_OFF_CH1;
    } else {
        codec->REG_33C |= CODEC_CODEC_TT_OUT_OFF_CH1;
        codec->REG_33C &= ~CODEC_CODEC_TT_PDU_OFF_CH1;
    }
}

int32_t anc_get_type_ch_map(enum ANC_TYPE_T anc_type)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);
    if (cfg && cfg->ch_map) {
        return *cfg->ch_map;
    }
    return anc_output_ch_map;
}

void anc_howling_get_ctx(anc_howling_ctx_t *ctx)
{
    ASSERT(ctx, "[%s] ctx is NULL", __func__);
    anc_type_config_t *cfg = anc_get_type_config(anc_howling_check_get_type());
    ASSERT(cfg, "[%s] no type config for howling check", __func__);

    if (cfg->iir_desc_l) {
        ctx->iir_id_l = cfg->iir_desc_l->iir_id;
        ctx->gain_l = cfg->howling_gain_l;
    }
    if (cfg->iir_desc_r) {
        ctx->iir_id_r = cfg->iir_desc_r->iir_id;
        ctx->gain_r = cfg->howling_gain_r;
    }
}

static bool anc_get_iir_gain_context_by_id(enum ANC_IIR_ID_T iir_id, const anc_iir_desc_t **desc,
                                            anc_type_config_t **config, bool *is_left)
{
    if (desc == NULL || config == NULL || is_left == NULL) {
        return false;
    }

    for (int i = 0; i < anc_type_config_get_count(); i++) {
        anc_type_config_t *current_config = anc_type_config_get_by_index(i);
        if (current_config->iir_desc_l == NULL && current_config->iir_desc_r == NULL) {
            continue;
        }

        if (current_config->open_flag == NULL || !(*current_config->open_flag)) {
            continue;
        }

        if (current_config->iir_desc_l != NULL &&
            current_config->iir_desc_l->iir_id == iir_id) {
            *desc = current_config->iir_desc_l;
            *config = current_config;
            *is_left = true;
            return true;
        }

        if (current_config->iir_desc_r != NULL &&
            current_config->iir_desc_r->iir_id == iir_id) {
            *desc = current_config->iir_desc_r;
            *config = current_config;
            *is_left = false;
            return true;
        }
    }

    return false;
}

#define GET_CFG_FIELD(cfg, type, ch) \
    ((ch) == AUD_CHANNEL_MAP_CH0 ? \
     ((type) == ANC_FEEDFORWARD  ? (cfg)->anc_cfg_ff_l :  \
      (type) == ANC_FEEDBACK     ? (cfg)->anc_cfg_fb_l :  \
      (type) == ANC_TALKTHRU     ? (cfg)->anc_cfg_tt_l :  \
      (type) == ANC_MUSICCANCLE  ? (cfg)->anc_cfg_mc_l :  \
      (type) == ANC_FEEDFORWARD1 ? (cfg)->anc_cfg_ff1_l : \
      (type) == ANC_FEEDFORWARD2 ? (cfg)->anc_cfg_ff2_l : \
      (type) == ANC_FEEDFORWARD3 ? (cfg)->anc_cfg_ff3_l : \
      (type) == ANC_FEEDBACK1    ? (cfg)->anc_cfg_fb1_l : \
      (type) == ANC_MUSICCANCLE1 ? (cfg)->anc_cfg_mc1_l : \
      (aud_item){0}) : \
     ((type) == ANC_FEEDFORWARD  ? (cfg)->anc_cfg_ff_r :  \
      (type) == ANC_FEEDBACK     ? (cfg)->anc_cfg_fb_r :  \
      (type) == ANC_TALKTHRU     ? (cfg)->anc_cfg_tt_r :  \
      (type) == ANC_MUSICCANCLE  ? (cfg)->anc_cfg_mc_r :  \
      (type) == ANC_FEEDFORWARD1 ? (cfg)->anc_cfg_ff1_r : \
      (type) == ANC_FEEDFORWARD2 ? (cfg)->anc_cfg_ff2_r : \
      (type) == ANC_FEEDFORWARD3 ? (cfg)->anc_cfg_ff3_r : \
      (type) == ANC_FEEDBACK1    ? (cfg)->anc_cfg_fb1_r : \
      (type) == ANC_MUSICCANCLE1 ? (cfg)->anc_cfg_mc1_r : \
      (aud_item){0}))

static void anc_wait_gain_ready(volatile uint32_t *reg, const char *trace_tag)
{
    trace_counter = 0;
    while (*reg > ANC_GAIN_RAMP_THRESHLD) {
        if ((trace_counter % TRACE_COUNTER) == 0) {
            TRACE(1, "%s: %s:%d", __func__, trace_tag, *reg);
        }
        trace_counter++;
    };
}

static int32_t anc_calc_max_gain_by_bypass(uint32_t iir_bypass_flag, int32_t total_gain)
{
    if (iir_bypass_flag == 1) {
        return total_gain;
    }

    return (1 << GAIN_Q);
}

static void anc_iir_apply_desc(const anc_iir_desc_t *d, volatile int32_t *coef_using, iir_parameter *item_old,
    anc_iir_coefs *lim_att, anc_iir_coefs *lim_rls)
{
    uint32_t lock;

    enum ANC_IIR_COEFS_BANK_T bank = (*coef_using == 0) ? ANC_IIR_COEFS_BANK_B : ANC_IIR_COEFS_BANK_A;
    bool bank_b = (bank == ANC_IIR_COEFS_BANK_B);

    const anc_iir_hw_t *hw = anc_iir_hw_get(d->iir_id);

    volatile uint32_t *reg_ctrl = CODEC_REG_PTR(hw->reg_ctrl_off);
    volatile uint32_t *reg_gain_sync = CODEC_REG_PTR(bank_b ? hw->reg_gainb_sync_off : hw->reg_gaina_sync_off);
    volatile uint32_t *reg_gain = CODEC_REG_PTR(bank_b ? hw->reg_gainb_off : hw->reg_gaina_off);
    volatile uint32_t *reg_gain_ext_update = CODEC_REG_PTR(hw->reg_gain_ext_update_off);

    const char *gain_sync_tag = bank_b ? hw->gainb_sync_tag : hw->gaina_sync_tag;
    uint32_t iir_enable_bit = bank_b ? hw->iirb_enable_bit : hw->iira_enable_bit;
    volatile struct _anc_iir_coefs *coefs = hw->coefs[bank];
    volatile struct _anc_iir_coefs *limiter_coefs = hw->limiter_coefs[bank];

    anc_wait_gain_ready(reg_gain_sync, gain_sync_tag);

    *reg_ctrl &= ~iir_enable_bit;

    if (item_old->iir_bypass_flag == 0) {
        *reg_ctrl &= ~hw->bypass_bit;
    } else {
        *reg_ctrl |= hw->bypass_bit;
    }

    *reg_ctrl = (*reg_ctrl & ~hw->count_mask) | ((item_old->iir_counter << hw->count_shift) & hw->count_mask);

    iir_filter_coef_copy(coefs, item_old);
    if (limiter_coefs && lim_att && lim_rls) {
        iir_coef_copy(&limiter_coefs[0], lim_att);
        iir_coef_copy(&limiter_coefs[1], lim_rls);
    }

    *reg_gain = ANC_GAIN_RAMP_GAIN_PRE;
    *reg_ctrl |= iir_enable_bit;

    *coef_using = bank;

    lock = int_lock();
    *reg_gain_ext_update &= ~hw->gain_ext_update_bit;
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *reg_gain_ext_update |= hw->gain_ext_update_bit;
    int_unlock(lock);
}

static int32_t anc_iir_coef_using_get(enum ANC_IIR_ID_T iir_id)
{
    if (iir_id >= ANC_IIR_ID_NUM) {
        ASSERT(false, "[%s] invalid iir_id(%d)", __func__, iir_id);
    }
    // TRACE(1,"REG48C=0x%08x", *(volatile uint32_t *)anc_coef_ctrl);

    uint32_t bit_mask = (1 << (IIR_COEF_USING_BASE_BIT_OFFSET + iir_id));
    return ((*((volatile uint32_t *)anc_coef_ctrl) & bit_mask) != 0);
}

#if ANC_PROD_TEST
static const char *anc_get_trace_name(enum ANC_TYPE_T anc_type)
{
    switch (anc_type) {
    case ANC_FEEDFORWARD:
        return "ff";
    case ANC_FEEDFORWARD1:
        return "ff1";
    case ANC_FEEDFORWARD2:
        return "ff2";
    case ANC_FEEDFORWARD3:
        return "ff3";
    case ANC_FEEDBACK:
        return "fb";
    case ANC_FEEDBACK1:
        return "fb1";
    case ANC_TALKTHRU:
        return "tt";
    case ANC_MUSICCANCLE:
        return "mc";
    case ANC_MUSICCANCLE1:
        return "mc1";
    default:
        return NULL;
    }
}
#endif

static void anc_iir_coef_using_set(enum ANC_IIR_ID_T iir_id, int32_t value)
{
    if (iir_id >= ANC_IIR_ID_NUM) {
        ASSERT(false, "[%s] invalid iir_id(%d)", __func__, iir_id);
        return;
    }

    uint32_t bit_mask = (1 << (IIR_COEF_USING_BASE_BIT_OFFSET + iir_id));
    volatile uint32_t *reg_ptr = (volatile uint32_t *)anc_coef_ctrl;

    if (value) {
        *reg_ptr |= bit_mask;
    } else {
        *reg_ptr &= ~bit_mask;
    }
}

void anc_iir_coef_using_reset_by_id(enum ANC_IIR_ID_T iir_id)
{
    anc_iir_coef_using_set(iir_id, 0);
}

static void anc_apply_single_channel_cfg(const anc_iir_desc_t *desc,
                                         const aud_item *cfg_item,
                                         iir_parameter *old_item,
                                         volatile int *max_gain,
                                         volatile int *ramp_coef,
                                         anc_iir_coefs *limiter_att_old,
                                         anc_iir_coefs *limiter_rls_old,
                                         enum ANC_IIR_ID_T iir_id,
                                         uint32_t iir_counter)
{
    int32_t iir_coef_using;

    if (desc == NULL || cfg_item == NULL || old_item == NULL ||
            max_gain == NULL || ramp_coef == NULL) {
        return;
    }

    iir_filter_para_copy(old_item, cfg_item, iir_counter);

    *max_gain = anc_calc_max_gain_by_bypass(old_item->iir_bypass_flag, old_item->total_gain);
    // TRACE(0, "%s:  iir_id(%d)", __func__, iir_id);
    iir_coef_using = anc_iir_coef_using_get(iir_id);
    anc_iir_apply_desc(desc, &iir_coef_using, old_item, limiter_att_old, limiter_rls_old);
    anc_iir_coef_using_set(iir_id, iir_coef_using);
    *ramp_coef = *max_gain;
    *max_gain = (1 << GAIN_Q);
}

static void anc_apply_config_channel(const anc_type_config_t *config,
                                     const anc_iir_init_common_desc_t *common,
                                     const anc_iir_desc_t *desc,
                                     const aud_item *cfg_item,
                                     iir_parameter *old_item,
                                     volatile int *max_gain,
                                     volatile int *ramp_coef)
{
    if (config == NULL || common == NULL || desc == NULL || cfg_item == NULL || old_item == NULL ||
        max_gain == NULL || ramp_coef == NULL) {
        return;
    }

    TRACE(1, "%s: %s", __func__, desc->tag);

    anc_apply_single_channel_cfg(desc,
                                 cfg_item,
                                 old_item,
                                 (int *)max_gain,
                                 (int *)ramp_coef,
                                 common->limiter_attack_old,
                                 common->limiter_release_old,
                                 desc->iir_id,
                                 config->iir_counter);
}

static int32_t anc_limiter_calc_threshold(float threshold_db)
{
    if (threshold_db > 0) {
        return 0x7fffff;
    }

    return (int32_t)(db_to_float(threshold_db) * 0x7fffff);
}

static void anc_apply_limiter_channel_cfg(const anc_iir_init_common_desc_t *common,
                                          const aud_item *cfg_item)
{
    volatile uint32_t *bypass_reg;
    volatile uint32_t *update_reg;
    volatile uint32_t *th_reg;
    int32_t threshold;

    if (common == NULL || cfg_item == NULL || common->lmt_bypass_reg_off == 0 || common->lmt_th_reg_off == 0) {
        return;
    }

    bypass_reg = (volatile uint32_t *)((uint8_t *)codec + common->lmt_bypass_reg_off);

    if (cfg_item->limiter_flag == 0) {
        *bypass_reg |= common->lmt_bypass_bit;
        return;
    }

    threshold = anc_limiter_calc_threshold(cfg_item->limiter_th);
    update_reg = (volatile uint32_t *)((uint8_t *)codec + common->lmt_th_update_reg_off);
    th_reg = (volatile uint32_t *)((uint8_t *)codec + common->lmt_th_reg_off);
    // TRACE(0, "%s: th_db(%d), threshold(0x%x), th_reg(%p)", __func__, (int)cfg_item->limiter_th, threshold, th_reg);

    *update_reg &= ~common->lmt_th_update_bit;
    *th_reg = (*th_reg & ~common->lmt_th_mask) |
              (((uint32_t)threshold << common->lmt_th_shift) & common->lmt_th_mask);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *update_reg |= common->lmt_th_update_bit;

    if (common->limiter_attack_old) {
        anc_limiter_att_rls_coef_generate(common->limiter_attack_old, cfg_item->limiter_att_time);
    }
    if (common->limiter_release_old) {
        anc_limiter_att_rls_coef_generate(common->limiter_release_old, cfg_item->limiter_rls_time);
    }

    *bypass_reg &= ~common->lmt_bypass_bit;
}

static void anc_apply_limiter_cfg(const anc_type_config_t *config, const struct_anc_cfg *cfg)
{
    if (config == NULL || cfg == NULL || config->ch_map == NULL ||
        (config->iir_init_common_l == NULL && config->iir_init_common_r == NULL)) {
        return;
    }

    if (!config->runtime_cfg.limiter_enabled) {
        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
            const anc_iir_init_common_desc_t *common = config->iir_init_common_l;
            if (common && common->lmt_bypass_reg_off && common->lmt_bypass_bit) {
                volatile uint32_t *bypass_reg = (volatile uint32_t *)((uint8_t *)codec + common->lmt_bypass_reg_off);
                *bypass_reg |= common->lmt_bypass_bit;
            }
        }
        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
            const anc_iir_init_common_desc_t *common = config->iir_init_common_r;
            if (common && common->lmt_bypass_reg_off && common->lmt_bypass_bit) {
                volatile uint32_t *bypass_reg = (volatile uint32_t *)((uint8_t *)codec + common->lmt_bypass_reg_off);
                *bypass_reg |= common->lmt_bypass_bit;
            }
        }
        return;
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
        const aud_item *cfg_item_l = config->extract_cfg_l(cfg);
        if (cfg_item_l != NULL) {
            anc_apply_limiter_channel_cfg(config->iir_init_common_l, cfg_item_l);
        }
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
        const aud_item *cfg_item_r = config->extract_cfg_r(cfg);
        if (cfg_item_r != NULL) {
            anc_apply_limiter_channel_cfg(config->iir_init_common_r, cfg_item_r);
        }
    }
}

static void anc_apply_adc_gain_offset_cfg(const anc_type_config_t *config, const struct_anc_cfg *cfg)
{
    const aud_item *cfg_item_l = NULL;
    const aud_item *cfg_item_r = NULL;
    int16_t offset_l = 0;
    int16_t offset_r = 0;

    if (config == NULL || cfg == NULL || config->ch_map == NULL) {
        return;
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
        cfg_item_l = config->extract_cfg_l(cfg);
        if (cfg_item_l != NULL) {
            offset_l = cfg_item_l->adc_gain_offset;
        }
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
        cfg_item_r = config->extract_cfg_r(cfg);
        if (cfg_item_r != NULL) {
            offset_r = cfg_item_r->adc_gain_offset;
        }
    }

    analog_aud_apply_anc_adc_gain_offset(config->type, offset_l, offset_r);
}

static int anc_iir_cfg_gain_common(enum ANC_IIR_ID_T iir_id, bool is_gainb)
{
    const anc_iir_desc_t *desc = NULL;
    anc_type_config_t *config = NULL;
    bool is_left = false;
    int32_t gain_value;
    uint32_t lock;
    float ramp_coef = 512.0f;
    float ramp_gain = 512.0f;
    float howling_gain = 512.0f;

    if (!anc_get_iir_gain_context_by_id(iir_id, &desc, &config, &is_left)) {
        TRACE(1, "%s: Invalid IIR ID %d", __func__, iir_id);
        return 1;
    }

    if (is_left) {
        ramp_coef = (config->ramp_coef_l != NULL) ? *config->ramp_coef_l : 512.0f;
        ramp_gain = (config->ramp_gain_l != NULL) ? *config->ramp_gain_l : 512.0f;
        howling_gain = (config->howling_gain_l != NULL) ? *config->howling_gain_l : 512.0f;
    } else {
        ramp_coef = (config->ramp_coef_r != NULL) ? *config->ramp_coef_r : 512.0f;
        ramp_gain = (config->ramp_gain_r != NULL) ? *config->ramp_gain_r : 512.0f;
        howling_gain = (config->howling_gain_r != NULL) ? *config->howling_gain_r : 512.0f;
    }

    gain_value = (int32_t)(((ramp_coef / 512.0f) * (ramp_gain / 512.0f) * (howling_gain / 512.0f)) * FIXED_GAIN_RAMP_Q);
    // TRACE(0, "%s: gain_value(%d), ramp_coef(%d), ramp_gain(%d), howling_gain(%d), is_gainb(%d)", 
    //     __func__, gain_value, (int32_t)ramp_coef,  (int32_t)ramp_gain,  (int32_t)howling_gain, is_gainb);

    const anc_iir_hw_t *hw = anc_iir_hw_get(iir_id);
    volatile uint32_t *gain_update_reg = CODEC_REG_PTR(hw->reg_gain_ext_update_off);
    volatile uint32_t *gaina_reg = CODEC_REG_PTR(hw->reg_gaina_off);
    volatile uint32_t *gainb_reg = CODEC_REG_PTR(hw->reg_gainb_off);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i = 0; i < ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();

        *gain_update_reg &= ~hw->gain_ext_update_bit;

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(iir_id);
#endif

        if (is_gainb) {
            *gaina_reg = ANC_GAIN_RAMP_ZERO;
            *gainb_reg = gain_value;
        } else {
            *gaina_reg = gain_value;
            *gainb_reg = ANC_GAIN_RAMP_ZERO;
        }

        hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
        volatile uint32_t *gaina_sync_reg = CODEC_REG_PTR(hw->reg_gaina_sync_off);
        volatile uint32_t *gainb_sync_reg = CODEC_REG_PTR(hw->reg_gainb_sync_off);
        int32_t gaina_sync = (int32_t)*gaina_sync_reg;
        int32_t gainb_sync = (int32_t)*gainb_sync_reg;
#endif

        *gain_update_reg |= hw->gain_ext_update_bit;

        int_unlock(lock);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(ANC_GAIN_SYNC_CHECK_WAIT_US);

        if (((int32_t)*gaina_sync_reg != gaina_sync) &&
            ((int32_t)*gainb_sync_reg != gainb_sync)) {
            break;
        }

        if (anc_debug_en) {
            TRACE(1, "%s: %s IIR%d_%s=%d, REG_gaina=%d, REG_gaina_sync=%d, ANC FADE CHECK, NEED SET AGAIN !!!",
                  __func__, desc->tag, iir_id, is_gainb ? "gaina" : "gainb", gain_value,
                  (int32_t)*gaina_reg, (int32_t)*gaina_sync_reg);
        }
    }
#endif

    return 0;
}

static void anc_set_gain_timer_handler(void *param)
{
    anc_type_config_t *config = (anc_type_config_t *)param;
    
    if (config == NULL || config->ch_map == NULL ||
        (config->iir_desc_l == NULL && config->iir_desc_r == NULL)) {
        TRACE(1, "%s: Invalid config or iir_desc", __func__);
        return;
    }

    TRACE(1, "%s: type=%d", __func__, config->type);

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
        int32_t coef_using = anc_iir_coef_using_get(config->iir_desc_l->iir_id);
        anc_iir_cfg_gain_common(config->iir_desc_l->iir_id, coef_using);
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
        int32_t coef_using = anc_iir_coef_using_get(config->iir_desc_r->iir_id);
        anc_iir_cfg_gain_common(config->iir_desc_r->iir_id, coef_using);
    }

    if (config->ramping_flag != NULL) {
        *(config->ramping_flag) = true;
    }

    if ((config->common_timer != NULL) && (*(config->common_timer) != NULL)) {
        config->timer_stage = ANC_TIMER_STAGE_WAIT_RAMPING;
        hwtimer_stop(*(config->common_timer));
        hwtimer_start(*(config->common_timer), *(config->switching_delay));
    }
}

static void anc_switching_timer_handler(void *param)
{
    anc_type_config_t *config = (anc_type_config_t *)param;
    uint32_t lock;
    bool reserve_flag;

    ASSERT(config, "[%s] config is null", __func__);

    TRACE(1, "%s: type=%d", __func__, config->type);

    lock = int_lock();

#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    if (config->ramping_flag) {
        *(config->ramping_flag) = false;
    }
#endif

    reserve_flag = *(config->reserve_flag);

    if (*(config->reserve_flag)) {
        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
            *config->cfg_l = *config->cfg_new_l;
        }
        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
            *config->cfg_r = *config->cfg_new_r;
        }
        *(config->reserve_flag) = 0;
    } else {
        *(config->using_flag) = 0;
    }

    int_unlock(lock);

    if (reserve_flag) {
        anc_set_cfg_internal((const struct_anc_cfg *)config->cfg_base, config->type);
    }
}

static void anc_common_timer_handler(void *param)
{
    anc_type_config_t *config = (anc_type_config_t *)param;

    if (config == NULL) {
        TRACE(1, "%s: Invalid config", __func__);
        return;
    }

    if (config->timer_stage == ANC_TIMER_STAGE_WAIT_SET_GAIN) {
        anc_set_gain_timer_handler(param);
    } else if (config->timer_stage == ANC_TIMER_STAGE_WAIT_RAMPING) {
        config->timer_stage = ANC_TIMER_STAGE_IDLE;
        anc_switching_timer_handler(param);
    } else {
        TRACE(1, "%s: Invalid timer_stage=%d, type=%d", __func__, config->timer_stage, config->type);
    }
}

POSSIBLY_UNUSED int anc_set_cfg_internal(const struct_anc_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;

    anc_type_config_t *config = anc_get_type_config(anc_type);

    if (config == NULL) {
        TRACE(1, "%s: unsupported anc_type=%d", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    if (config->open_flag && (*(config->open_flag) == 0)) {
        TRACE(1,"%s: anc_type = %d not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    if (config->ch_map == NULL) {
        TRACE(1, "%s: ch_map is null, cfg_type=%d", __func__, config->type);
        return ANC_OTHER_ERR;
    }

    if (config->iir_init_common_l == NULL && config->iir_init_common_r == NULL) {
        TRACE(1, "%s: iir_desc is null, cfg_type=%d", __func__, config->type);
        return ANC_OTHER_ERR;
    }

    //TRACE(1,"%s*******anc_type:%d, seting:a1:%d,a2:%d", __func__,anc_type,anc_gain_ff_iir_coefs0_l[0].a1,anc_gain_ff_iir_coefs0_l[0].a2);
    //TRACE(1,"%s: anc_coef_ctrl->iir0_coef_using:%d,anc_coef_ctrl->iir1_coef_using:%d,anc_coef_ctrl->iir2_coef_using:%d,
    //anc_coef_ctrl->iir3_coef_using:%d,anc_gain_delay:%d", __func__,anc_coef_ctrl->iir0_coef_using,anc_coef_ctrl->iir1_coef_using,iir2_coef_using,iir3_coef_using,anc_gain_delay);

#if ANC_PROD_TEST
    const aud_item *trace_item_l = NULL;
    const aud_item *trace_item_r = NULL;
    const char *trace_name = anc_get_trace_name(anc_type);

    trace_item_l = config->extract_cfg_l(cfg);
    trace_item_r = config->extract_cfg_r(cfg);

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
        if (trace_name != NULL && trace_item_l != NULL) {
            anc_trace_iir_cfg(trace_name, config->iir_desc_l->tag, trace_item_l, config->iir_counter);
        }
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
        if (trace_name != NULL && trace_item_r != NULL) {
            anc_trace_iir_cfg(trace_name, config->iir_desc_r->tag, trace_item_r, config->iir_counter);
        }
    }
#endif

    anc_apply_adc_gain_offset_cfg(config, cfg);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
    anc_apply_limiter_cfg(config, cfg);
#endif

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
        const aud_item *cfg_item_l = config->extract_cfg_l(cfg);

        if (cfg_item_l != NULL) {
            anc_apply_config_channel(config,
                                     config->iir_init_common_l,
                                     config->iir_desc_l,
                                     cfg_item_l,
                                     config->old_item_l,
                                     config->max_gain_l,
                                     config->ramp_coef_l);
        }
    }

    if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
        const aud_item *cfg_item_r = config->extract_cfg_r(cfg);

        if (cfg_item_r != NULL) {
            anc_apply_config_channel(config,
                                     config->iir_init_common_r,
                                     config->iir_desc_r,
                                     cfg_item_r,
                                     config->old_item_r,
                                     config->max_gain_r,
                                     config->ramp_coef_r);
        }
    }

    if (config->common_timer == NULL) {
        return ANC_OTHER_ERR;
    }

    if (*(config->common_timer)) {
        config->timer_stage = ANC_TIMER_STAGE_WAIT_SET_GAIN;
        hwtimer_stop(*(config->common_timer));
        hwtimer_start(*(config->common_timer), *(config->stable_delay));
    }

    return err;
}

int32_t anc_enable_iir_fade(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, bool en)
{
    TRACE(0, "%s: type(0x%x), map(0x%x), en(%d)...", __func__, type, map, en);

    anc_type_config_t *config = anc_get_type_config(type);
    if (config == NULL || config->is_psap_module) {
        TRACE(0, "[%s] The path is not supported!!!", __func__);
        return -1;
    }

    const anc_iir_desc_t *desc = NULL;
    if (map == AUD_CHANNEL_MAP_CH0) {
        desc = config->iir_desc_l;
    } else if (map == AUD_CHANNEL_MAP_CH1) {
        desc = config->iir_desc_r;
    }

    if (desc == NULL) {
        TRACE(0, "[%s] The path is not supported!!!", __func__);
        return -1;
    }

    const anc_iir_hw_t *hw = anc_iir_hw_get(desc->iir_id);
    volatile uint32_t *ctrl_reg = CODEC_REG_PTR(hw->reg_ctrl_off);

    if (en) {
        *ctrl_reg |= hw->auto_stop_bit;
        *ctrl_reg |= hw->iirb_enable_bit;
    } else {
        //Disable IIRB and auto stop function.
        *ctrl_reg &= ~hw->auto_stop_bit;
        *ctrl_reg &= ~hw->iirb_enable_bit;
    }

    return 0;
}

bool anc_iir_fade_mode_is_ready_to_switch(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map)
{
    TRACE(3, "%s: anc_type(0x%x), map(0x%x)...", __func__, type, map);

    anc_type_config_t *config = anc_get_type_config(type);
    if (config == NULL || config->is_psap_module) {
        TRACE(1, "[%s] The path is not supported!!!", __func__);
        return false;
    }

    const anc_iir_desc_t *desc = NULL;
    if (map == AUD_CHANNEL_MAP_CH0) {
        desc = config->iir_desc_l;
    } else if (map == AUD_CHANNEL_MAP_CH1) {
        desc = config->iir_desc_r;
    }

    if (desc == NULL) {
        return false;
    }

    return !anc_iir_coef_using_get(desc->iir_id);
}

static void anc_iir_update_coef_without_fade(enum ANC_IIR_ID_T iir_id,
                                             iir_parameter *filtes_old,
                                             const anc_iir_coefs *lim_att_old,
                                             const anc_iir_coefs *lim_rls_old)
{
    const anc_iir_hw_t *hw = anc_iir_hw_get(iir_id);
    volatile uint32_t *reg_ctrl = CODEC_REG_PTR(hw->reg_ctrl_off);
    int32_t timer_cnt = 0;

    int32_t coef_using = anc_iir_coef_using_get(iir_id);
    enum ANC_IIR_COEFS_BANK_T bank = (coef_using == 0) ? ANC_IIR_COEFS_BANK_B : ANC_IIR_COEFS_BANK_A;
    bool bank_b = (bank == ANC_IIR_COEFS_BANK_B);
    uint32_t iir_enable_bit = bank_b ? hw->iirb_enable_bit : hw->iira_enable_bit;

    *reg_ctrl &= ~iir_enable_bit;
    *reg_ctrl = (*reg_ctrl & ~hw->count_mask) | ((filtes_old->iir_counter << hw->count_shift) & hw->count_mask);

    iir_filter_coef_copy(hw->coefs[bank], filtes_old);
    if (hw->limiter_coefs[bank] && lim_att_old && lim_rls_old) {
        iir_coef_copy(&hw->limiter_coefs[bank][0], lim_att_old);
        iir_coef_copy(&hw->limiter_coefs[bank][1], lim_rls_old);
    }

    if (bank_b) {
        *reg_ctrl |= hw->coef_swap_bit;
        while ((*reg_ctrl & hw->coef_swap_status_sync_bit) == 0) {
            hal_sys_timer_delay_us(ANC_COEF_SWAP_POLL_INTERVAL_US);
            if (++timer_cnt > ANC_COEF_SWAP_TIMEOUT) {
                ASSERT(0, "[%s] timeout!!!", __func__);
            }
        }
    } else {
        *reg_ctrl &= ~hw->coef_swap_bit;
        while ((*reg_ctrl & hw->coef_swap_status_sync_bit) != 0) {
            hal_sys_timer_delay_us(ANC_COEF_SWAP_POLL_INTERVAL_US);
            if (++timer_cnt > ANC_COEF_SWAP_TIMEOUT) {
                ASSERT(0, "[%s] timeout!!!", __func__);
            }
        }
        *reg_ctrl |= hw->iira_enable_bit;
    }

    anc_iir_coef_using_set(iir_id, bank);
}

int32_t anc_set_iir_cfg_without_fade(enum ANC_TYPE_T anc_type, const struct_anc_cfg *cfg)
{
    enum ANC_TYPE_T type_mask = anc_type;

    while (type_mask) {
        enum ANC_TYPE_T single_type = (enum ANC_TYPE_T)(type_mask & (-(int32_t)type_mask));
        type_mask &= ~single_type;

        anc_type_config_t *config = anc_get_type_config(single_type);
        if (config == NULL) {
            TRACE(1, "%s: unsupported anc_type=%d", __func__, single_type);
            continue;
        }
        if (config->open_flag == NULL || *(config->open_flag) == 0) {
            TRACE(1, "%s: anc_type=%d not opened", __func__, single_type);
            return ANC_OTHER_ERR;
        }
        if (config->ch_map == NULL ||
            (config->iir_init_common_l == NULL && config->iir_init_common_r == NULL)) {
            TRACE(1, "%s: config invalid, anc_type=%d", __func__, single_type);
            return ANC_OTHER_ERR;
        }

        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
            const aud_item *cfg_item_l = config->extract_cfg_l(cfg);
            if (cfg_item_l != NULL) {
                iir_filter_para_copy(config->old_item_l, cfg_item_l, config->iir_counter);
                anc_iir_update_coef_without_fade(config->iir_desc_l->iir_id,
                                                 config->old_item_l,
                                                 config->iir_init_common_l->limiter_attack_old,
                                                 config->iir_init_common_l->limiter_release_old);
            }
        }

        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
            const aud_item *cfg_item_r = config->extract_cfg_r(cfg);
            if (cfg_item_r != NULL) {
                iir_filter_para_copy(config->old_item_r, cfg_item_r, config->iir_counter);
                anc_iir_update_coef_without_fade(config->iir_desc_r->iir_id,
                                                 config->old_item_r,
                                                 config->iir_init_common_r->limiter_attack_old,
                                                 config->iir_init_common_r->limiter_release_old);
            }
        }
    }

    return 0;
}

int anc_set_cfg(const struct_anc_cfg * cfg, enum ANC_TYPE_T anc_type, ANC_GAIN_TIME anc_gain_delay)
{
    uint32_t lock;

    TRACE(1, "%s: type(0x%x)", __func__, anc_type);

    if (cfg == NULL) {
        TRACE(1, "%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    enum ANC_TYPE_T type_mask = anc_type;
    while (type_mask) {
        enum ANC_TYPE_T single_type = (enum ANC_TYPE_T)(type_mask & (-(int32_t)type_mask));
        type_mask &= ~single_type;

        anc_type_config_t *config = anc_get_type_config(single_type);

        if (*(config->open_flag) == 0) {
            TRACE(1, "%s: anc_type=%d not opened", __func__, single_type);
            return ANC_OTHER_ERR;
        }

        lock = int_lock();

        bool original_using_flag = *(config->using_flag);

        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
            *(config->cfg_new_l) = GET_CFG_FIELD(cfg, single_type, AUD_CHANNEL_MAP_CH0);
        }
        if (*(config->calib_gain_l) != CALIB_GAIN_INVALID) {
            config->cfg_new_l->total_gain = *(config->calib_gain_l);
        }

        if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
            *(config->cfg_new_r) = GET_CFG_FIELD(cfg, single_type, AUD_CHANNEL_MAP_CH1);
        }
        if (*(config->calib_gain_r) != CALIB_GAIN_INVALID) {
            config->cfg_new_r->total_gain = *(config->calib_gain_r);
        }

        if (*(config->using_flag) == 0) {
            *(config->using_flag) = 1;
            *(config->reserve_flag) = 0;

            if (*(config->ch_map) & AUD_CHANNEL_MAP_CH0) {
                *(config->cfg_l) = *(config->cfg_new_l);
            }

            if (*(config->ch_map) & AUD_CHANNEL_MAP_CH1) {
                *(config->cfg_r) = *(config->cfg_new_r);
            }
        } else {
            *(config->reserve_flag) = 1;
        }

        int_unlock(lock);

        if (original_using_flag == 0) {
            TRACE(1, "%s:%d", __func__, config->type);

            anc_set_cfg_internal((const struct_anc_cfg *)config->cfg_base, config->type);
        }
    }

    return 0;
}

static void anc_switching_delay_set_all(int gain_delay, int coef_delay)
{
    uint32_t i;

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    (void)coef_delay;
#endif
    for (i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->stable_delay != NULL) {
            *anc_type_config_get_by_index(i)->stable_delay = gain_delay;
        }
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        if (anc_type_config_get_by_index(i)->switching_delay != NULL) {
            *anc_type_config_get_by_index(i)->switching_delay = coef_delay;
        }
#endif
    }
}

typedef struct {
    uint32_t coef_reg_off;
    uint32_t coef_mask_ch0;
    uint32_t coef_shift_ch0;
    uint32_t coef_mask_ch1;
    uint32_t coef_shift_ch1;
    uint32_t update_reg_off;
    uint32_t update_bit_ch0;
    uint32_t update_bit_ch1;
    uint32_t pass0_reg_off;
    uint32_t pass0_bits;
    const int32_t *gain;
} anc_calib_gain_desc_t;

static const anc_calib_gain_desc_t anc_calib_gain_descs[] = {
    { offsetof(struct CODEC_T, REG_238), offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH1,
      offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF_CH1,
      &g_anc_bf_cfg.anc_ff_calib_gain },
    { offsetof(struct CODEC_T, REG_8F0), offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH1,
      offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF1_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF1_CH1,
      NULL },
    { offsetof(struct CODEC_T, REG_8F4), offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH1,
      offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF2_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF2_CH1,
      NULL },
    { offsetof(struct CODEC_T, REG_8F8), offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH1,
      offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF3_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF3_CH1,
      NULL },
    { offsetof(struct CODEC_T, REG_23C), offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH1,
      offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB_CH1,
      NULL },
    { offsetof(struct CODEC_T, REG_8FC), offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1_MASK, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1_SHIFT,
      CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0, CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1,
      offsetof(struct CODEC_T, REG_900),
      CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB1_CH0 | CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB1_CH1,
      NULL },
    { offsetof(struct CODEC_T, REG_240), offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_CALIB_GAIN_COEF_TT_CH0_MASK, CODEC_CODEC_CALIB_GAIN_COEF_TT_CH0_SHIFT,
      CODEC_CODEC_CALIB_GAIN_COEF_TT_CH1_MASK, CODEC_CODEC_CALIB_GAIN_COEF_TT_CH1_SHIFT,
      CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH0, CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH1,
      offsetof(struct CODEC_T, REG_244),
      CODEC_CODEC_CALIB_GAIN_PASS0_TT_CH0 | CODEC_CODEC_CALIB_GAIN_PASS0_TT_CH1,
      &g_anc_bf_cfg.anc_tt_calib_gain },
};

static void anc_calib_gain_init(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(anc_calib_gain_descs); i++) {
        const anc_calib_gain_desc_t *d = &anc_calib_gain_descs[i];
        volatile uint32_t *coef_reg = CODEC_REG_PTR(d->coef_reg_off);
        volatile uint32_t *update_reg = CODEC_REG_PTR(d->update_reg_off);
        int32_t gain = (d->gain != NULL) ? *d->gain : CALIB_GAIN_Q;

        *update_reg &= ~d->update_bit_ch0;
        *coef_reg = (*coef_reg & ~d->coef_mask_ch0) | (((uint32_t)gain << d->coef_shift_ch0) & d->coef_mask_ch0);
        *update_reg |= d->update_bit_ch0;

        *update_reg &= ~d->update_bit_ch1;
        *coef_reg = (*coef_reg & ~d->coef_mask_ch1) | (((uint32_t)gain << d->coef_shift_ch1) & d->coef_mask_ch1);
        *update_reg |= d->update_bit_ch1;

        *CODEC_REG_PTR(d->pass0_reg_off) |= d->pass0_bits;
    }
}

static void anc_mute_gain_pass0_set_all(void)
{
    uint32_t i;

    for (i = 0; i < anc_type_config_get_count(); i++) {
        const anc_mute_gain_desc_t *d = &anc_type_config_get_by_index(i)->mute_gain_l;

        if (d->reg_off != 0) {
            *CODEC_REG_PTR(d->reg_off) |= d->pass0_bit;
        }

        d = &anc_type_config_get_by_index(i)->mute_gain_r;
        if (d->reg_off != 0) {
            *CODEC_REG_PTR(d->reg_off) |= d->pass0_bit;
        }
    }
}

/* ANC sample rate selects (REG_0D0):
 *   FF family (ff/ff1/ff2/ff3/tt): CODEC_CODEC_ANC_FF_RATE_SEL -- 384K/768K/192K
 *   FB family (fb+mc/fb1+mc1):     CODEC_CODEC_ANC_RATE_SEL   -- 384K/768K
 * Defaults are 384K, matching the previous fixed behavior.
 * Configure via anc_set_rate_sel() before ANC opens. */
static ANC_FF_RATE_SEL_T anc_ff_rate_sel = ANC_FF_RATE_384K;
static ANC_FB_RATE_SEL_T anc_fb_rate_sel = ANC_FB_RATE_384K;

int32_t anc_set_rate_sel(ANC_FF_RATE_SEL_T ff_sel, ANC_FB_RATE_SEL_T fb_sel)
{
    static const enum ANC_TYPE_T all_types[] = {
        ANC_FEEDFORWARD, ANC_FEEDFORWARD1, ANC_FEEDFORWARD2, ANC_FEEDFORWARD3,
        ANC_TALKTHRU, ANC_FEEDBACK, ANC_FEEDBACK1,
    };

    TRACE(3, "%s: ff_sel=%d fb_sel=%d", __func__, ff_sel, fb_sel);

    if (ff_sel >= ANC_FF_RATE_TOTAL || fb_sel >= ANC_FB_RATE_TOTAL) {
        TRACE(1, "%s: invalid sel", __func__);
        return -1;
    }

    for (uint32_t i = 0; i < ARRAY_SIZE(all_types); i++) {
        if (anc_opened(all_types[i])) {
            TRACE(1, "%s: rejected, close ANC first", __func__);
            return -1;
        }
    }

    anc_ff_rate_sel = ff_sel;
    anc_fb_rate_sel = fb_sel;

    return 0;
}

static void anc_ctrl_reg_init(void)
{
    //disable  iir clock
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, 0x0);

    codec->REG_33C &= ~CODEC_CODEC_ANC_FF_TWSCH_EN;
    codec->REG_33C &= ~CODEC_CODEC_ANC_FB_TWSCH_EN;

    //disable iir 1.
    codec->REG_33C &= ~CODEC_CODEC_TWS_ANC_EQ;

    if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_pdu_mix_flag) {
        TRACE(0, "anc bf enable, tt mix to ff channel ..");
        codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH0;
        codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH1;
    } else {
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH0;
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH1;
    }

    //disable fir delay.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

    //disable dehowling.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;

    if (anc_fir_opened()) {
        anc_fir_ctrl_reg_init();
    }

    //disable ANC;
    codec->REG_0D0 &= ~(CODEC_CODEC_ANC_ENABLE_CH0|CODEC_CODEC_ANC_ENABLE_CH1);

    //using TT as FF ANC
    if (using_tt_as_ff_en) {
        codec->REG_33C &= ~(CODEC_CODEC_TT_OUT_OFF_CH0|CODEC_CODEC_TT_OUT_OFF_CH1);
        codec->REG_33C |= (CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    } else {
        codec->REG_33C |= (CODEC_CODEC_TT_OUT_OFF_CH0|CODEC_CODEC_TT_OUT_OFF_CH1);
        codec->REG_33C &= ~(CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    }

    if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_pdu_off_flag) {
        TRACE(0, "anc bf enable, tt pdu off ..");
        codec->REG_33C |= (CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    } else {
        codec->REG_33C &= ~(CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    }

    anc_calib_gain_init();

    codec->REG_22C &= ~(CODEC_CODEC_TT_ENABLE_CH0|CODEC_CODEC_TT_ENABLE_CH1);
    codec->REG_22C &= ~(CODEC_CODEC_MM_ENABLE_CH0|CODEC_CODEC_MM_ENABLE_CH1);
    codec->REG_908 &= ~(CODEC_CODEC_MM1_ENABLE_CH0|CODEC_CODEC_MM1_ENABLE_CH1);

    if (anc_fb_rate_sel) {
        codec->REG_0D0 |= CODEC_CODEC_ANC_RATE_SEL;
    } else {
        codec->REG_0D0 &= ~CODEC_CODEC_ANC_RATE_SEL;
    }
    codec->REG_0D0 = SET_BITFIELD(codec->REG_0D0, CODEC_CODEC_ANC_FF_RATE_SEL, anc_ff_rate_sel);

    codec->REG_0D0 &= ~(CODEC_CODEC_FEEDBACK_CH0|CODEC_CODEC_FEEDBACK_CH1);
    codec->REG_0D0 &= ~(CODEC_CODEC_DUAL_ANC_CH0|CODEC_CODEC_DUAL_ANC_CH1);

    //8:-120dB 83:-100dB
    //set IIR gain ext threshold (table-driven)
    for (uint32_t id = 0; id < ANC_IIR_ID_NUM; id++) {
        const anc_iir_hw_t *hw = anc_iir_hw_get(id);
        volatile uint32_t *reg = CODEC_REG_PTR(hw->gain_ext_th_reg_off);
        *reg = (*reg & ~hw->gain_ext_th_mask) | (ANC_GAIN_RAMP_THRESHLD << hw->gain_ext_th_shift);
    }

    if (anc_hw_notch_opened()) {
        for (int i = 0; i < ANC_HW_NOTCH_IIR_NUM; ++i) {
            anc_hw_notch_disable(i);
        }
    }

    for (uint32_t id = 0; id < ANC_IIR_ID_NUM; id++) {
        const anc_iir_hw_t *hw = anc_iir_hw_get(id);
        volatile uint32_t *reg = CODEC_REG_PTR(hw->reg_ctrl_off);

        *reg &= ~hw->enable_bit;
        *reg &= ~hw->iira_enable_bit;
        *reg &= ~hw->iirb_enable_bit;
        *reg |=  hw->bypass_bit;
        *reg |=  hw->lmt_bypass_bit;
        *reg  = (*reg & ~hw->count_mask) | (0 << hw->count_shift);
        *reg &= ~hw->coef_swap_bit;
        *reg &= ~hw->auto_stop_bit;

        if (hw->ramp_en_reg_off != 0) {
            volatile uint32_t *ramp_reg = CODEC_REG_PTR(hw->ramp_en_reg_off);
            *ramp_reg &= ~hw->ramp_en_bit;
        }
    }


    //unmute ANC.
    codec->REG_0D0 &= ~(CODEC_CODEC_ANC_MUTE_CH0|CODEC_CODEC_ANC_MUTE_CH1);

    //seting FIR filters,Bypass FIr Filter.
    anc_fir_path_enable_set_all(false);

    //disable gain updated when pass0
    anc_mute_gain_pass0_set_all();

    anc_howling_check_hw_init();

#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        anc_switching_delay_set_all(ANC_SET_GAIN_DELAY_SHORT,
                                    ANC_SET_GAIN_DELAY_SHORT + ANC_SET_GAIN_CALIB_TIME);
    } else
#endif
    {
        anc_switching_delay_set_all(ANC_SET_GAIN_DELAY_LONG,
                                    ANC_SET_GAIN_DELAY_LONG + ANC_SET_GAIN_TIME);
    }

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->is_psap_module) {
            continue;
        }
        if (anc_type_config_get_by_index(i)->using_flag != NULL) {
            *anc_type_config_get_by_index(i)->using_flag = 0;
        }
        if (anc_type_config_get_by_index(i)->reserve_flag != NULL) {
            *anc_type_config_get_by_index(i)->reserve_flag = 0;
        }
    }

    return;
}

void anc_disable_gain_updated_when_pass0(uint8_t on)
{

}


POSSIBLY_UNUSED void anc_ctrl_reg_open_post_tt(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_TALKTHRU) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_delay_flag) {
            TRACE(0, "anc bf enable, set ch0 delay num: %d ..", g_anc_bf_cfg.tt_delay_num);
            codec->REG_244 = SET_BITFIELD(codec->REG_244, CODEC_CODEC_TT_DELAY_CH0, g_anc_bf_cfg.tt_delay_num);
            codec->REG_244 |= CODEC_CODEC_TT_DELAY_UPDATE_CH0;
            hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
            codec->REG_244 &= ~CODEC_CODEC_TT_DELAY_UPDATE_CH0;
            codec->REG_244 |= CODEC_CODEC_TT_FIFO_EN_CH0;
            codec->REG_244 &= ~CODEC_CODEC_TT_FIFO_BYPASS_CH0;
        }

        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_delay_flag) {
            TRACE(0, "anc bf enable, set ch1 delay num: %d ..", g_anc_bf_cfg.tt_delay_num);
            codec->REG_244 = SET_BITFIELD(codec->REG_244, CODEC_CODEC_TT_DELAY_CH1, g_anc_bf_cfg.tt_delay_num);
            codec->REG_244 |= CODEC_CODEC_TT_DELAY_UPDATE_CH1;
            hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
            codec->REG_244 &= ~CODEC_CODEC_TT_DELAY_UPDATE_CH1;
            codec->REG_244 |= CODEC_CODEC_TT_FIFO_EN_CH1;
            codec->REG_244 &= ~CODEC_CODEC_TT_FIFO_BYPASS_CH1;
        }

        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH1;
    }
}

void anc_ctrl_reg_open_post_fb(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_FEEDBACK) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        if (analog_debug_get_anc_calib_mode()) {
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
        }

        codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        if (analog_debug_get_anc_calib_mode()) {
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
        }

        codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
    }
}

void anc_ctrl_reg_open_post_fb1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_FEEDBACK1) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        if (analog_debug_get_anc_calib_mode()) {
            codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
        }

        codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        if (analog_debug_get_anc_calib_mode()) {
            codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
        }

        codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
    }
}

void anc_ctrl_reg_open_post_mc(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_MUSICCANCLE) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_22C |= CODEC_CODEC_MM_FIFO_BYPASS_CH0;
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_22C |= CODEC_CODEC_MM_FIFO_BYPASS_CH1;
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH1;
    }
}

void anc_ctrl_reg_open_post_mc1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_MUSICCANCLE1) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_908 |= CODEC_CODEC_MM1_FIFO_BYPASS_CH0;
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_908 |= CODEC_CODEC_MM1_FIFO_BYPASS_CH1;
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH1;
    }
}

void anc_ctrl_reg_close_post_fb(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_FEEDBACK) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
        codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
        codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH1;
    }
}

void anc_ctrl_reg_close_post_fb1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    if (anc_type != ANC_FEEDBACK1) {
        return;
    }

    if (map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
        codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
    }

    if (map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
        codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
    }
}

void anc_ctrl_reg_close_post_mc(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    (void)anc_type;
}

void anc_ctrl_reg_close_post_mc1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    (void)anc_type;
}

static void anc_ctrl_reg_open_apply_ch(enum ANC_TYPE_T anc_type, const anc_type_config_t *cfg, enum AUD_CHANNEL_MAP_T ch)
{
    const anc_mute_gain_desc_t *mute_desc = NULL;
    volatile int *ramp_gain = NULL;
    volatile int *ramp_coef = NULL;
    volatile int *howling_gain = NULL;
    iir_parameter *old_item = NULL;
    const anc_iir_init_common_desc_t *iir_common = NULL;
    const anc_iir_desc_t *iir_desc = NULL;
    POSSIBLY_UNUSED int fir_ch_map = 0;
    int iir_cnt = 0;
    uint32_t mute_gain = 512;

    if (ch == AUD_CHANNEL_MAP_CH0) {
        mute_desc = &cfg->mute_gain_l;
        ramp_gain = cfg->ramp_gain_l;
        ramp_coef = cfg->ramp_coef_l;
        howling_gain = cfg->howling_gain_l;
        old_item = cfg->old_item_l;
        iir_common = cfg->iir_init_common_l;
        iir_desc   = cfg->iir_desc_l;
    } else if (ch == AUD_CHANNEL_MAP_CH1) {
        mute_desc = &cfg->mute_gain_r;
        ramp_gain = cfg->ramp_gain_r;
        ramp_coef = cfg->ramp_coef_r;
        howling_gain = cfg->howling_gain_r;
        old_item = cfg->old_item_r;
        iir_common = cfg->iir_init_common_r;
        iir_desc   = cfg->iir_desc_r;
    } else {
        return;
    }

    if (!mute_desc->reg_off) {
        return;
    }

    iir_cnt = cfg->iir_counter;
    if (iir_cnt > IIR_COUNTER) {
        iir_cnt = IIR_COUNTER;
    }

    volatile uint32_t *reg = CODEC_REG_PTR(mute_desc->reg_off);
    *reg &= ~mute_desc->update_bit;
    *reg = (*reg & ~mute_desc->mask) | ((mute_gain << mute_desc->shift) & mute_desc->mask);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *reg |= mute_desc->update_bit;

    if (ramp_gain) {
        *ramp_gain = 0;
    }
    if (ramp_coef) {
        *ramp_coef = 0;
    }
    if (howling_gain) {
        *howling_gain = 512;
    }

    if (old_item) {
        for (int j = 0; j < iir_cnt; j++) {
            old_item->iir_coef[j].coef_a[0] = 0;
            old_item->iir_coef[j].coef_a[1] = 0;
            old_item->iir_coef[j].coef_a[2] = 0;
            old_item->iir_coef[j].coef_b[0] = 0;
            old_item->iir_coef[j].coef_b[1] = 0;
            old_item->iir_coef[j].coef_b[2] = 0;
        }

        old_item->total_gain = 512;
        old_item->iir_counter = cfg->iir_counter;
        old_item->iir_bypass_flag = 0;
    }

    if (iir_common && iir_desc && iir_desc->iir_id < ANC_IIR_ID_NUM) {
        anc_iir_init_common_desc(iir_common, iir_desc, &cfg->runtime_cfg);
    }
}

static void anc_ctrl_reg_close_apply_mute_gain(const anc_mute_gain_desc_t *mute_desc, uint32_t mute_gain)
{
    if (!mute_desc || !mute_desc->reg_off) {
        return;
    }

    volatile uint32_t *reg = CODEC_REG_PTR(mute_desc->reg_off);
    *reg &= ~mute_desc->update_bit;
    *reg = (*reg & ~mute_desc->mask) | ((mute_gain << mute_desc->shift) & mute_desc->mask);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *reg |= mute_desc->update_bit;
}

static void anc_ctrl_reg_close_apply_ch(enum ANC_TYPE_T anc_type, const anc_type_config_t *cfg, enum AUD_CHANNEL_MAP_T ch)
{
    const anc_mute_gain_desc_t *mute_desc = NULL;

    if (!cfg) {
        return;
    }

    if (ch == AUD_CHANNEL_MAP_CH0) {
        mute_desc = &cfg->mute_gain_l;
    } else if (ch == AUD_CHANNEL_MAP_CH1) {
        mute_desc = &cfg->mute_gain_r;
    } else {
        return;
    }

    anc_ctrl_reg_close_apply_mute_gain(mute_desc, 0);
}

static void anc_ctrl_reg_disable_iir_clk_bits(uint32_t clr_mask)
{
    uint32_t iir_clk_value;

    if (!clr_mask) {
        return;
    }

    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value &= ~clr_mask;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
}

static uint32_t anc_get_iir_clk_clr_mask(enum AUD_CHANNEL_MAP_T ch)
{
    uint32_t mask = 0;
    uint32_t busy_mask = 0;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);

        if (!cfg->open_flag || (cfg->iir_init_common_l == NULL && cfg->iir_init_common_r == NULL)) {
            continue;
        }

        if (*cfg->open_flag != 0) {
            if (cfg->iir_init_common_l != NULL) {
                busy_mask |= cfg->iir_init_common_l->clk_bit;
            }
            if (cfg->iir_init_common_r != NULL) {
                bool r_in_use = (cfg->ch_map && (*cfg->ch_map & AUD_CHANNEL_MAP_CH1)) ||
                                (cfg->tws_route_r_to_l && *cfg->tws_route_r_to_l);
                if (r_in_use) {
                    busy_mask |= cfg->iir_init_common_r->clk_bit;
                }
            }
            continue;
        }

        if (ch == AUD_CHANNEL_MAP_CH0 && cfg->iir_init_common_l != NULL) {
            mask |= cfg->iir_init_common_l->clk_bit;
        } else if (ch == AUD_CHANNEL_MAP_CH1 && cfg->iir_init_common_r != NULL) {
            mask |= cfg->iir_init_common_r->clk_bit;
        }
    }

    return mask & ~busy_mask;
}

static bool anc_hw_grp_any_open(uint8_t grp)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (!(anc_type_config_get_by_index(i)->hw_grp & grp)) {
            continue;
        }
        if (anc_type_config_get_by_index(i)->open_flag && *anc_type_config_get_by_index(i)->open_flag) {
            return true;
        }
    }
    return false;
}

static void anc_ctrl_reg_open(enum ANC_TYPE_T anc_type)
{
    TRACE(1,"%s", __func__);

    anc_type_config_t *cfg = anc_get_type_config(anc_type);
    if (!cfg) {
        return;
    }

    if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH0) {
        anc_ctrl_reg_open_apply_ch(anc_type, cfg, AUD_CHANNEL_MAP_CH0);
    }

    if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH1) {
        anc_ctrl_reg_open_apply_ch(anc_type, cfg, AUD_CHANNEL_MAP_CH1);
    }

    if (cfg->open_post_fn) {
        cfg->open_post_fn(anc_type, *(cfg->ch_map));
    }


    anc_ctrl_reg_update_enable_bits();
}

static void anc_ctrl_reg_update_enable_bits(void)
{
    bool ff_grp_open = anc_hw_grp_any_open(ANC_HW_GRP_FF);
    bool fb_grp_open = anc_hw_grp_any_open(ANC_HW_GRP_FB);

    if (ff_grp_open && fb_grp_open) {
        if (anc_any_type_ch0_active()) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH0;
        }

        if (anc_any_type_ch1_active()) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH1;
        }
    } else if (fb_grp_open) {
        if (anc_any_type_ch0_active()) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }
        if (anc_any_type_ch1_active()) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }
    } else {
        if (anc_any_type_ch0_active()) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }
        if (anc_any_type_ch1_active()) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }
    }

    if (ff_grp_open || fb_grp_open) {
        if (anc_any_type_ch0_active()) {
            codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH0;
        }
        if (anc_any_type_ch1_active()) {
            codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH1;
        }
    }
}

static void anc_ctrl_reg_close(enum ANC_TYPE_T anc_type)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);

    if (cfg && (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH0)) {
        anc_ctrl_reg_close_apply_ch(anc_type, cfg, AUD_CHANNEL_MAP_CH0);
    }

    if (cfg && (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH1)) {
        anc_ctrl_reg_close_apply_ch(anc_type, cfg, AUD_CHANNEL_MAP_CH1);
    }

    if (cfg && cfg->close_post_fn) {
        cfg->close_post_fn(anc_type, *(cfg->ch_map));
    }


    if (cfg && (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH0)) {

        if (anc_type == ANC_SPKCALIB) {
            //disable iir 1.
            codec->REG_33C &= ~CODEC_CODEC_TWS_ANC_EQ;
        }

        if (anc_hw_grp_any_open(ANC_HW_GRP_FF) && anc_hw_grp_any_open(ANC_HW_GRP_FB)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH0;
        } else if (anc_hw_grp_any_open(ANC_HW_GRP_FB)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }

        uint32_t clr_mask = anc_get_iir_clk_clr_mask(AUD_CHANNEL_MAP_CH0);
        anc_ctrl_reg_disable_iir_clk_bits(clr_mask);
    }

    if (cfg && (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH1)) {
        if (anc_hw_grp_any_open(ANC_HW_GRP_FF) && anc_hw_grp_any_open(ANC_HW_GRP_FB)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH1;
        } else if (anc_hw_grp_any_open(ANC_HW_GRP_FB)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }

        uint32_t clr_mask = anc_get_iir_clk_clr_mask(AUD_CHANNEL_MAP_CH1);
        anc_ctrl_reg_disable_iir_clk_bits(clr_mask);
    }
}

int anc_opened(enum ANC_TYPE_T anc_type)
{
    int32_t open_flag = 0;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if ((anc_type & cfg->type) && cfg->open_flag) {
            open_flag |= (*cfg->open_flag << cfg->open_bit);
        }
    }

    return open_flag;
}

void anc_iir_gain_apply(enum ANC_IIR_ID_T iir_id)
{
    anc_iir_cfg_gain_common(iir_id, anc_iir_coef_using_get(iir_id) != 0);
}

int32_t anc_process_set_cfg(const anc_process_cfg * anc_cfg)
{
    const anc_howling_check_cfg * howling_check_cfg = &(anc_cfg->howling_check_cfg);
    TRACE(1,"%s: recover_time=%d(ms), interval_time=%d, gain_level=%d", __func__,
                                            howling_check_cfg->howling_recover_time,
                                            howling_check_cfg->howling_interval_time,
                                            howling_check_cfg->howling_set_gain_level);

    anc_howling_check_set_params(howling_check_cfg->howling_recover_time,
                                 howling_check_cfg->howling_interval_time,
                                 howling_check_cfg->howling_set_gain_level);

    memcpy(&g_anc_bf_cfg, &(anc_cfg->bf_cfg), sizeof(anc_bf_cfg_t));
    TRACE(4,"%s: bf_enable=%d, tt_delay_num=%d, tt_pdu_mix_flag=%d, tt_pdu_off_flag=%d", __func__,
                                                                                        g_anc_bf_cfg.enable,
                                                                                        g_anc_bf_cfg.tt_delay_num,
                                                                                        g_anc_bf_cfg.tt_pdu_mix_flag,
                                                                                        g_anc_bf_cfg.tt_pdu_off_flag);
    TRACE(4,"%s: anc_ff_calib_gain=%d, anc_tt_calib_gain=%d, tt_delay_flag=%d", __func__,
                                                                                        g_anc_bf_cfg.anc_ff_calib_gain,
                                                                                        g_anc_bf_cfg.anc_tt_calib_gain,
                                                                                        g_anc_bf_cfg.tt_delay_flag);

    using_tt_as_ff_en = anc_cfg->using_tt_as_ff_en;
    return 0;
}

static int anc_iir_already_open(enum ANC_TYPE_T anc_type)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (cfg->type == anc_type) {
            return (*cfg->open_flag == 1);
        }
    }
    return 0;
}

static int anc_iir_first_open(void)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (*anc_type_config_get_by_index(i)->open_flag != 0) {
            return 0;
        }
    }
    return 1;
}

static int anc_iir_high_counter_required(void)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type_config_get_by_index(i)->iir_counter > ANC_IIR_CLK_BOOST_COUNTER) {
            return 1;
        }
    }
    return 0;
}

static void anc_iir_coef_using_reset(uint32_t ch_map)
{
    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if ((ch_map & AUD_CHANNEL_MAP_CH0) && (cfg->iir_desc_l != NULL)) {
            anc_iir_coef_using_set(cfg->iir_desc_l->iir_id, 0);
        }
        if ((ch_map & AUD_CHANNEL_MAP_CH1) && (cfg->iir_desc_r != NULL)) {
            anc_iir_coef_using_set(cfg->iir_desc_r->iir_id, 0);
        }
    }
}

static void anc_iir_init_hardware(void)
{
    uint32_t clock_freq;
    if (anc_iir_high_counter_required()) {
        clock_freq = hal_cmu_get_audio_resample_status() ? ANC_IIR_CLK_FREQ_24M * 2 : ANC_IIR_CLK_FREQ_24P576M * 2;
    } else {
        clock_freq = hal_cmu_get_audio_resample_status() ? ANC_IIR_CLK_FREQ_24M : ANC_IIR_CLK_FREQ_24P576M;
    }

    hal_codec_iir_enable(clock_freq);
    anc_ctrl_reg_init();

    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (anc_mixed_limiter_opened()) {
            anc_mixed_limiter_enable(AUD_CHANNEL_MAP_CH0, ANC_LIMITER_ONLY_ANC);
        }
    }

    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (anc_mixed_limiter_opened()) {
            anc_mixed_limiter_enable(AUD_CHANNEL_MAP_CH1, ANC_LIMITER_ONLY_ANC);
        }
    }

    anc_iir_coef_using_reset(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
}

static void anc_type_config_self_check(void)
{
    static bool checked = false;
    uint32_t open_bits = 0;

    if (checked) {
        return;
    }
    checked = true;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);

        if (cfg->open_flag == NULL || cfg->ch_map == NULL ||
                cfg->using_flag == NULL || cfg->reserve_flag == NULL ||
                cfg->ramping_flag == NULL || cfg->common_timer == NULL) {
            ASSERT(0, "[%s] type %d: state pointer missing", __func__, cfg->type);
        }

        if (cfg->open_bit == 0 || cfg->open_bit >= 32 ||
                (open_bits & (1U << cfg->open_bit))) {
            TRACE(2, "[%s] type %d: open_bit invalid or duplicated", __func__, cfg->type);
        } else {
            open_bits |= 1U << cfg->open_bit;
        }

        if ((cfg->iir_init_common_l == NULL) != (cfg->iir_desc_l == NULL) ||
                (cfg->iir_init_common_r == NULL) != (cfg->iir_desc_r == NULL)) {
            TRACE(2, "[%s] type %d: iir common/desc pairing broken", __func__, cfg->type);
        }
    }
}

int anc_open(enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    TRACE(1,"%s: type=%d", __func__, anc_type);

    anc_type_config_self_check();

    if (anc_iir_already_open(anc_type)) {
        return err;
    }

    anc_type_config_t *config = anc_get_type_config(anc_type);

    if (config == NULL) {
        TRACE(1, "[%s] Invalid ANC type: %d", __func__, anc_type);
        return -1;
    }

    if (config->is_psap_module) {
        anc_type_config_t *owner_cfg = NULL;

        if (config->iir_desc_l != NULL) {
            for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
                anc_type_config_t *c = anc_type_config_get_by_index(i);
                if (c->iir_desc_r != NULL && 
                    c->iir_desc_r->iir_id == config->iir_desc_l->iir_id) {
                    owner_cfg = c;
                    break;
                }
            }
        }

        if (owner_cfg != NULL &&
            owner_cfg->open_flag && *owner_cfg->open_flag &&
            owner_cfg->ch_map &&
            ((*owner_cfg->ch_map & AUD_CHANNEL_MAP_CH1) ||
             (owner_cfg->tws_route_r_to_l && *owner_cfg->tws_route_r_to_l))) {
            TRACE(2, "[%s] IIR occupied by owner type 0x%x, cannot open PSAP module", __func__, owner_cfg->type);
            return ANC_OTHER_ERR;
        }
    }

    config->timer_stage = ANC_TIMER_STAGE_IDLE;
    if ((config->common_timer != NULL) && (*config->common_timer == NULL)) {
        *config->common_timer = hwtimer_alloc(anc_common_timer_handler, (void *)config);
        ASSERT(*config->common_timer, "Failed to alloc common_timer for ANC type(0x%x)", anc_type);
    }

    // First open iir need to init hardware.
    if (anc_iir_first_open()) {
        anc_iir_init_hardware();
    }

    anc_howling_check_init(anc_type);

    if (config->max_gain_l != NULL) {
        *config->max_gain_l = (1 << GAIN_Q);
    }
    if (config->max_gain_r != NULL) {
        *config->max_gain_r = (1 << GAIN_Q);
    }
    
    if (config->open_flag != NULL) {
        *config->open_flag = 1;
    }

    anc_ctrl_reg_open(anc_type);

    anc_tws_update_reg();

    return err;
}

static void anc_close_clear_gain_state(anc_type_config_t *cfg, enum AUD_CHANNEL_MAP_T ch)
{
    if (ch == AUD_CHANNEL_MAP_CH0) {
        if (cfg->max_gain_l) {
            *cfg->max_gain_l = 0;
        }
        if (cfg->ramp_gain_l) {
            *cfg->ramp_gain_l = 0;
        }
        if (cfg->howling_gain_l) {
            *cfg->howling_gain_l = 0;
        }
        if (cfg->ramp_coef_l) {
            *cfg->ramp_coef_l = 0;
        }
    } else {
        if (cfg->max_gain_r) {
            *cfg->max_gain_r = 0;
        }
        if (cfg->ramp_gain_r) {
            *cfg->ramp_gain_r = 0;
        }
        if (cfg->howling_gain_r) {
            *cfg->howling_gain_r = 0;
        }
        if (cfg->ramp_coef_r) {
            *cfg->ramp_coef_r = 0;
        }
    }
}

static void anc_close_disable_notch(const anc_type_config_t *cfg, enum AUD_CHANNEL_MAP_T ch)
{
    if (!anc_hw_notch_opened() || !cfg ||
        (cfg->iir_init_common_l == NULL && cfg->iir_init_common_r == NULL)) {
        return;
    }

    uint16_t notch_id = INVALID_ID;
    if (ch == AUD_CHANNEL_MAP_CH0 && cfg->iir_init_common_l != NULL) {
        notch_id = cfg->iir_init_common_l->notch_id;
    } else if (ch == AUD_CHANNEL_MAP_CH1 && cfg->iir_init_common_r != NULL) {
        notch_id = cfg->iir_init_common_r->notch_id;
    }

    if (notch_id != INVALID_ID) {
        anc_hw_notch_disable((enum ANC_HW_NOTCH_IIR_ID)notch_id);
    }
}

void anc_close(enum ANC_TYPE_T anc_type)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);

    if (cfg->open_flag) {
        *cfg->open_flag = 0;
    }

    if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH0) {
        anc_close_clear_gain_state(cfg, AUD_CHANNEL_MAP_CH0);
        anc_close_disable_notch(cfg, AUD_CHANNEL_MAP_CH0);
    }

    if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH1) {
        anc_close_clear_gain_state(cfg, AUD_CHANNEL_MAP_CH1);
        anc_close_disable_notch(cfg, AUD_CHANNEL_MAP_CH1);
    }

    anc_howling_check_close_hw(anc_type, *(cfg->ch_map));

    anc_ctrl_reg_close(anc_type);

    if (!anc_hw_grp_any_open(ANC_HW_GRP_FF | ANC_HW_GRP_FB | ANC_HW_GRP_MC)) {
        for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
            const anc_type_config_t *cfg_index = anc_type_config_get_by_index(i);
            if (cfg_index->hw_grp != ANC_HW_GRP_NONE &&
                cfg_index->common_timer != NULL &&
                *cfg_index->common_timer != NULL) {
                hwtimer_stop(*cfg_index->common_timer);
            }
        }

        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            if (anc_mixed_limiter_opened()) {
                anc_mixed_limiter_disable(AUD_CHANNEL_MAP_CH0);
            }
        }

        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            if (anc_mixed_limiter_opened()) {
                anc_mixed_limiter_disable(AUD_CHANNEL_MAP_CH1);
            }
        }

        if (anc_fir_opened()) {
            anc_fir_ctrl_reg_close();
        }

        hal_codec_iir_disable();
        codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, 0x0);
    }

    anc_tws_update_reg();

    return;
}

int anc_enable( void)
{
    TRACE(1,"%s", __func__);

    if (anc_any_type_ch0_active()) {
        codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH0;

        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH0;
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH0;
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH0;
    }

    if (anc_any_type_ch1_active()) {
        codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH1;

        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH1;
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH1;
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH1;
    }

    anc_howling_check_enable_hw();

    return ANC_NO_ERR;
}

int anc_disable(void)
{
    TRACE(1,"%s", __func__);

    if(anc_any_type_ch0_active()) {
        codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH0;
    }

    if (anc_any_type_ch1_active()) {
        codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH1;
    }

    anc_howling_check_disable_hw();

    return ANC_NO_ERR;
}

int anc_set_ff_and_tt_gain(int32_t gain_ff_l, int32_t gain_ff_r, int32_t gain_tt_l, int32_t gain_tt_r)
{
    ANC_ERROR err = ANC_NO_ERR;
    anc_type_config_t *ff_cfg = anc_get_type_config(ANC_FEEDFORWARD);
    anc_type_config_t *tt_cfg = anc_get_type_config(ANC_TALKTHRU);

    //if(gain_ch_l==511||gain_ch_l==0||gain_ch_l==250)
    {
        TRACE(1,"gain_ff_l:%d,gain_tt_l:%d", gain_ff_l, gain_tt_l);
    }

    if (*ff_cfg->ch_map & AUD_CHANNEL_MAP_CH0) {
        if (ff_cfg->ramp_gain_l && ff_cfg->iir_desc_l) {
            *ff_cfg->ramp_gain_l = gain_ff_l;
            anc_iir_gain_apply(ff_cfg->iir_desc_l->iir_id);
        }
    }

    if (*tt_cfg->ch_map & AUD_CHANNEL_MAP_CH0) {
        if (tt_cfg->ramp_gain_l && tt_cfg->iir_desc_l) {
            *tt_cfg->ramp_gain_l = gain_tt_l;
            anc_iir_gain_apply(tt_cfg->iir_desc_l->iir_id);
        }
    }

    if (*ff_cfg->ch_map & AUD_CHANNEL_MAP_CH1) {
        if (ff_cfg->ramp_gain_r && ff_cfg->iir_desc_r) {
            *ff_cfg->ramp_gain_r = gain_ff_r;
            anc_iir_gain_apply(ff_cfg->iir_desc_r->iir_id);
        }
    }

    if (*tt_cfg->ch_map & AUD_CHANNEL_MAP_CH1) {
        if (tt_cfg->ramp_gain_r && tt_cfg->iir_desc_r) {
            *tt_cfg->ramp_gain_r = gain_tt_r;
            anc_iir_gain_apply(tt_cfg->iir_desc_r->iir_id);
        }
    }

    return err;
}

static float g_ff_adaptive_gain = 1;
int anc_set_gain2_float(float gain)
{
    if(gain > 1) {
        TRACE(2,"[%s] warning input value = %d/100 > 1",__func__,(int)(gain*100));
        g_ff_adaptive_gain = 1;

    } else if(gain < 0) {
        TRACE(2,"[%s] warning input value = %d/100 < 1",__func__,(int)(gain*100));
        g_ff_adaptive_gain = 0;
    } else {
        g_ff_adaptive_gain = gain;
    }
    return 0;
}

float anc_get_gain2_float(void)
{
    return g_ff_adaptive_gain;
}

int anc_set_ch_gain(int32_t gain_ch_l, int32_t gain_ch_r, enum ANC_TYPE_T anc_type, uint32_t ch_map)
{
    ANC_ERROR err = ANC_NO_ERR;
    int i;

    if ((gain_ch_l == 511) || (gain_ch_l == 0) || (gain_ch_l == 250)) {
        TRACE(1,"[%s] anc_type:%d, gain_ch_l:%d,gain_ch_r:%d, ch_map:%d", __func__, anc_type, gain_ch_l, gain_ch_r, ch_map);
    }

    for (i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (anc_type & cfg->type) {
            if (*cfg->open_flag == 0) {
                TRACE(1,"%s: anc_type=%d not opened", __func__, anc_type);
                return ANC_OTHER_ERR;
            }
            if (ch_map & AUD_CHANNEL_MAP_CH0) {
                if (cfg->ramp_gain_l && cfg->iir_desc_l) {
                    *cfg->ramp_gain_l = gain_ch_l;
                    anc_iir_gain_apply(cfg->iir_desc_l->iir_id);
                }
            }

            if (ch_map & AUD_CHANNEL_MAP_CH1) {
                if (cfg->ramp_gain_r && cfg->iir_desc_r) {
                    *cfg->ramp_gain_r = gain_ch_r;
                    anc_iir_gain_apply(cfg->iir_desc_r->iir_id);
                }
            }
        }
    }

    return err;
}

int anc_set_gain(int32_t gain_ch_l, int32_t gain_ch_r, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    int i;

    if (gain_ch_l == 511 || gain_ch_l == 0 || gain_ch_l == 250) {
        TRACE(1, "anc_set_gain anc_type:%d, gain_ch_l:%d,gain_ch_r:%d", anc_type, gain_ch_l, gain_ch_r);
    }

    for (i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (anc_type & cfg->type) {
            if (*cfg->open_flag == 0) {
                TRACE(1, "%s: anc_type=%d not opened", __func__, cfg->type);
                return ANC_OTHER_ERR;
            }

            int32_t adjusted_gain_l = gain_ch_l;
            int32_t adjusted_gain_r = gain_ch_r;

            //Fixme: delete it?
            if (cfg->type & ANC_FEEDFORWARD) {
                adjusted_gain_l = (uint32_t)(adjusted_gain_l * g_ff_adaptive_gain);
                adjusted_gain_r = (uint32_t)(adjusted_gain_r * g_ff_adaptive_gain);
            }

            if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH0) {
                if (cfg->ramp_gain_l && cfg->iir_desc_l) {
                    *cfg->ramp_gain_l = adjusted_gain_l;
                    anc_iir_gain_apply(cfg->iir_desc_l->iir_id);
                }
            }

            if (*(cfg->ch_map) & AUD_CHANNEL_MAP_CH1) {
                if (cfg->ramp_gain_r && cfg->iir_desc_r) {
                    *cfg->ramp_gain_r = adjusted_gain_r;
                    anc_iir_gain_apply(cfg->iir_desc_r->iir_id);
                }
            }
        }
    }

    return err;
}

int anc_set_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type)
{
    return anc_set_gain((int32_t)(gain_l * 512), (int32_t)(gain_r * 512), type);
}

int anc_set_ch_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type, uint32_t ch_map)
{
    return anc_set_ch_gain((int32_t)(gain_l * 512), (int32_t)(gain_r * 512), type, ch_map);
}

int anc_get_gain(int32_t *gain_ch_l, int32_t *gain_ch_r, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    int i;

    *gain_ch_l = 0;
    *gain_ch_r = 0;

    for (i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (anc_type & cfg->type) {
            if (cfg->ramp_gain_l && cfg->ramp_gain_r) {
                *gain_ch_l = *cfg->ramp_gain_l;
                *gain_ch_r = *cfg->ramp_gain_r;
            }
        }
    }

    //  TRACE(1,"anc_get_gain gain_ch_l:%d,gain_ch_r:%d",*gain_ch_l,*gain_ch_r);
    return err;
}

int anc_get_cfg_gain(int32_t *gain_ch_l, int32_t *gain_ch_r,enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    int i;

    *gain_ch_l = 512;
    *gain_ch_r = 512;

    for (i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type & anc_type_config_get_by_index(i)->type) {
            *gain_ch_l = *anc_type_config_get_by_index(i)->max_gain_l;
            *gain_ch_r = *anc_type_config_get_by_index(i)->max_gain_r;
        }
    }

    //TRACE(1,"anc_get_cfg_gain gain_ch_l:%d,gain_ch_r:%d",*gain_ch_l,*gain_ch_r);
    return err;
}

int32_t anc_get_ramping_gain(int32_t *gain_ch_l, int32_t *gain_ch_r, enum ANC_TYPE_T anc_type)
{
    *gain_ch_l = 0;
    *gain_ch_r = 0;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (!(anc_type & cfg->type)) {
            continue;
        }

        const anc_iir_hw_t *hw_l = anc_iir_hw_get(cfg->iir_desc_l->iir_id);
        const anc_iir_hw_t *hw_r = anc_iir_hw_get(cfg->iir_desc_r->iir_id);

        if (anc_iir_coef_using_get(cfg->iir_desc_l->iir_id) == 0) {
            *gain_ch_l = *CODEC_REG_PTR(hw_l->reg_gaina_sync_off);
        } else {
            *gain_ch_l = *CODEC_REG_PTR(hw_l->reg_gainb_sync_off);
        }
        TRACE(0, "[%s][%s]:gaina=%d, gainb=%d", __func__, cfg->iir_desc_l->tag,
              *CODEC_REG_PTR(hw_l->reg_gaina_sync_off), *CODEC_REG_PTR(hw_l->reg_gainb_sync_off));

        if (anc_iir_coef_using_get(cfg->iir_desc_r->iir_id) == 0) {
            *gain_ch_r = *CODEC_REG_PTR(hw_r->reg_gaina_sync_off);
        } else {
            *gain_ch_r = *CODEC_REG_PTR(hw_r->reg_gainb_sync_off);
        }
        TRACE(0, "[%s][%s]:gaina=%d, gainb=%d", __func__, cfg->iir_desc_r->tag,
              *CODEC_REG_PTR(hw_r->reg_gaina_sync_off), *CODEC_REG_PTR(hw_r->reg_gainb_sync_off));
    }

    return 0;
}

void anc_set_ch_map(int32_t ch_map)
{
    TRACE(1, "%s ch_map:%d", __func__, ch_map);

    anc_output_ch_map = ch_map;

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (!cfg->is_psap_module) {
            if (cfg->tws_route_r_to_l != NULL &&
                *cfg->tws_route_r_to_l) {
                *cfg->ch_map = ch_map | AUD_CHANNEL_MAP_CH1;
            } else {
                *cfg->ch_map = ch_map;
            }
        }
    }

    anc_tws_update_reg();
}

int32_t anc_get_ch_map(void)
{
    return anc_output_ch_map;
}

void anc_set_ch_map_by_type(enum ANC_TYPE_T anc_type, int32_t ch_map)
{
    TRACE(1, "%s anc_type:0x%x ch_map:%d", __func__, anc_type, ch_map);

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if (anc_type & anc_type_config_get_by_index(i)->type) {
            *anc_type_config_get_by_index(i)->ch_map = ch_map;
        }
    }

    anc_tws_update_reg();
}

void anc_set_tws_route_r_to_l(enum ANC_TYPE_T anc_type, bool enable)
{
    TRACE(2, "%s anc_type:0x%x enable:%d", __func__, anc_type, enable);

    if (enable) {
        if (anc_output_ch_map != AUD_CHANNEL_MAP_CH0) {
            TRACE(1, "%s: TWS route requires anc_output_ch_map==CH0", __func__);
            return;
        }

        for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
            const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
            if ((anc_type & cfg->type) &&
                cfg->is_psap_module &&
                cfg->open_flag &&
                *cfg->open_flag) {
                TRACE(2, "%s: PSAP module 0x%x open, IIR occupied", __func__, cfg->type);
                return;
            }
        }
    }

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        if ((anc_type & anc_type_config_get_by_index(i)->type) &&
            anc_type_config_get_by_index(i)->tws_route_r_to_l != NULL) {
            *anc_type_config_get_by_index(i)->tws_route_r_to_l = enable;

            if (anc_type_config_get_by_index(i)->ch_map != NULL) {
                if (enable) {
                    *anc_type_config_get_by_index(i)->ch_map |= AUD_CHANNEL_MAP_CH1;
                } else {
                    *anc_type_config_get_by_index(i)->ch_map &= ~AUD_CHANNEL_MAP_CH1;
                }
            }
        }
    }

    anc_tws_update_reg();
}

static void anc_switching_delay_apply_ch(const anc_type_config_t *config,
                                         enum AUD_CHANNEL_MAP_T ch_map, bool is_left,
                                         const anc_iir_coefs *coef)
{
    const anc_iir_init_common_desc_t *common;
    const anc_iir_desc_t *desc;
    volatile uint32_t *reg;
    enum AUD_CHANNEL_MAP_T ch = is_left ? AUD_CHANNEL_MAP_CH0 : AUD_CHANNEL_MAP_CH1;

    if (!(ch_map & ch)) {
        return;
    }

    common = is_left ? config->iir_init_common_l : config->iir_init_common_r;
    desc   = is_left ? config->iir_desc_l : config->iir_desc_r;

    if (common == NULL || desc == NULL || desc->iir_id >= ANC_IIR_ID_NUM) {
        return;
    }
    reg = CODEC_REG_PTR(anc_iir_hw_get(desc->iir_id)->reg_ctrl_off);

    *reg &= ~common->enable_bit;
    for (enum ANC_IIR_COEFS_BANK_T bank = ANC_IIR_COEFS_BANK_A; bank < ANC_IIR_COEFS_BANK_NUM; bank++) {
        if (common->gain_ramp_coefs[bank]) {
            iir_coef_copy(&common->gain_ramp_coefs[bank][0], coef);
        }
    }

    *reg |= common->enable_bit;
}

static int anc_set_switching_delay_ch(ANC_SWITCHING_DELAY anc_switching_delay,
                                      enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T ch_map)
{
    const anc_iir_coefs *ramp_coefs = NULL;
    int anc_switching_coef_delay = 0;
    int anc_switching_gain_delay = 0;

    TRACE(3,"%s:anc_switching_delay:%d, anc_type:%d, ch_map:0x%x", __func__, anc_switching_delay, anc_type,ch_map);

    anc_type_config_get_switching_delay(anc_switching_delay, &ramp_coefs,
                                        &anc_switching_gain_delay,
                                        &anc_switching_coef_delay);

    if ((ramp_coefs == NULL) || (anc_switching_coef_delay == 0) || (anc_switching_gain_delay == 0)) {
        return -1;
    }

    uint32_t lock;
    lock = int_lock();

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *config = anc_type_config_get_by_index(i);

        if (!(anc_type & config->type)) {
            continue;
        }

        *config->stable_delay = anc_switching_gain_delay;
        *config->switching_delay = anc_switching_coef_delay;

        anc_switching_delay_apply_ch(config, ch_map, true, ramp_coefs);
        anc_switching_delay_apply_ch(config, ch_map, false, ramp_coefs);
    }

    int_unlock(lock);

    return 0;
}

int anc_set_switching_delay(ANC_SWITCHING_DELAY anc_switching_delay, enum ANC_TYPE_T anc_type)
{
    return anc_set_switching_delay_ch(anc_switching_delay, anc_type,
                                      (enum AUD_CHANNEL_MAP_T)anc_get_type_ch_map(anc_type));
}

int anc_adc_data_select(ANC_ADC_DATA data_select)
{
    TRACE(1,"%s:data_select:%d", __func__,data_select);

    if (anc_get_type_ch_map(ANC_MUSICCANCLE) & AUD_CHANNEL_MAP_CH0) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            default:
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;
        }
    }

    if (anc_get_type_ch_map(ANC_MUSICCANCLE) & AUD_CHANNEL_MAP_CH1) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            default:
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;
        }
    }

    return 0;
}

int anc_mc1_adc_data_select(ANC_ADC_DATA data_select)
{
    TRACE(1,"%s:data_select:%d", __func__,data_select);

    if (anc_get_type_ch_map(ANC_MUSICCANCLE1) & AUD_CHANNEL_MAP_CH0) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
            // fb1 mc en ch not work, should be use fb1 calib gain to workaround
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, 0);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            default:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;
        }
    }

    if (anc_get_type_ch_map(ANC_MUSICCANCLE1) & AUD_CHANNEL_MAP_CH1) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, 0);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            default:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;
        }
    }

    return 0;
}

int anc_limiter_enable(enum ANC_TYPE_T anc_type)
{
    TRACE(1, "%s anc_type:%d", __func__, anc_type);
    uint32_t ch_map = anc_get_type_ch_map(anc_type);

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (!(anc_type & cfg->type)) {
            continue;
        }

        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            *CODEC_REG_PTR(cfg->iir_init_common_l->lmt_bypass_reg_off) &= ~cfg->iir_init_common_l->lmt_bypass_bit;
        }
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            *CODEC_REG_PTR(cfg->iir_init_common_r->lmt_bypass_reg_off) &= ~cfg->iir_init_common_r->lmt_bypass_bit;
        }
    }

    return 0;
}

int anc_limiter_disable(enum ANC_TYPE_T anc_type)
{
    TRACE(1, "%s anc_type:%d", __func__, anc_type);
    uint32_t ch_map = anc_get_type_ch_map(anc_type);

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (!(anc_type & cfg->type)) continue;

        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            *CODEC_REG_PTR(cfg->iir_init_common_l->lmt_bypass_reg_off) |= cfg->iir_init_common_l->lmt_bypass_bit;
        }
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            *CODEC_REG_PTR(cfg->iir_init_common_r->lmt_bypass_reg_off) |= cfg->iir_init_common_r->lmt_bypass_bit;
        }
    }

    return 0;
}

static void anc_limiter_threshold_apply(const anc_iir_init_common_desc_t *common, int32_t threshold)
{
    volatile uint32_t *update_reg = CODEC_REG_PTR(common->lmt_th_update_reg_off);
    volatile uint32_t *th_reg = CODEC_REG_PTR(common->lmt_th_reg_off);
    *update_reg &= ~common->lmt_th_update_bit;
    *th_reg = (*th_reg & ~common->lmt_th_mask) | (((threshold) & (common->lmt_th_mask >> common->lmt_th_shift)) << common->lmt_th_shift);
    hal_sys_timer_delay_us(ANC_REG_UPDATE_SETTLE_US);
    *update_reg |= common->lmt_th_update_bit;
}

int anc_limiter_threhold_set(enum ANC_TYPE_T anc_type, int32_t threhold_db)
{
    int32_t threhold;
    if (threhold_db > 0) {
        threhold = 0x7fffff;
    } else {
        threhold = (int32_t)(db_to_float(threhold_db) * 0x7fffff);
    }

    TRACE(1, "%s threhold_db:%d,threhold:0x%x", __func__, threhold_db, threhold);
    uint32_t ch_map = anc_get_type_ch_map(anc_type);

    for (uint32_t i = 0; i < anc_type_config_get_count(); i++) {
        const anc_type_config_t *cfg = anc_type_config_get_by_index(i);
        if (!(anc_type & cfg->type)) continue;

        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            if (cfg->iir_init_common_l) {
                anc_limiter_threshold_apply(cfg->iir_init_common_l, threhold);
            }
        }
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            if (cfg->iir_init_common_r) {
                anc_limiter_threshold_apply(cfg->iir_init_common_r, threhold);
            }
        }
    }

    return 0;
}
