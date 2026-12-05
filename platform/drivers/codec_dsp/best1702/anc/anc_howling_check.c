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
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_codec.h"
#include "hwtimer_list.h"
#include "analog.h"
#include "anc_process.h"
#include "anc_internal.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

/* 2CH check topology (L mic routed to R-channel FB_CHECK block): runtime
 * switch replacing the old ANC_2CH_CHECK macro. hal owns the state; this
 * module applies macro-derived defaults before the first ANC open, tools
 * override via anc_howling_check_set_2ch_mode. */

#ifdef ANC_2CH_CHECK
#define ANC_2CH_CHECK_DEFAULT       1
#else
#define ANC_2CH_CHECK_DEFAULT       0
#endif

/* Howling check default state: ON for projects that defined a check macro
 * (identical to the old compile-time guard), OFF otherwise -- those can
 * enable it at runtime via anc_howling_check_set_status() for tool debug. */
#if defined(ANC_FF_CHECK) || defined(ANC_FF1_CHECK) || defined(ANC_FF2_CHECK) || \
    defined(ANC_FF3_CHECK) || defined(ANC_TT_CHECK) || defined(ANC_FB_CHECK) || \
    defined(ANC_FB1_CHECK)
    #define ANC_HOWLING_CHECK_DEFAULT_ON   1
#else
    #define ANC_HOWLING_CHECK_DEFAULT_ON   0
#endif

/* Compile-time default for howling_check_type below; runtime override via
 * anc_howling_check_set_type() before ANC opens. */
#if defined(ANC_FF_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDFORWARD
#elif defined(ANC_FF1_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDFORWARD1
#elif defined(ANC_FF2_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDFORWARD2
#elif defined(ANC_FF3_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDFORWARD3
#elif defined(ANC_TT_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_TALKTHRU
#elif defined(ANC_FB_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDBACK
#elif defined(ANC_FB1_CHECK)
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDBACK1
#endif

#ifndef ANC_HOWLING_CHECK_TYPE
    #define ANC_HOWLING_CHECK_TYPE   ANC_FEEDBACK
#endif

/* Howling check sample rate: 0=384k, 1=192k, 2=96k, 3=48k */
#ifndef ANC_HOWLING_CHECK_SAMPLE_RATE
#define ANC_HOWLING_CHECK_SAMPLE_RATE   3
#endif

#ifndef ANC_HOWLING_CHECK_DCF_UDC
#define ANC_HOWLING_CHECK_DCF_UDC       4
#endif

#ifndef ANC_HOWLING_CHECK_LPF_COEF_A1
#define ANC_HOWLING_CHECK_LPF_COEF_A1   0x0c
#endif
#ifndef ANC_HOWLING_CHECK_LPF_COEF_B0
#define ANC_HOWLING_CHECK_LPF_COEF_B0   0x1a
#endif
#ifndef ANC_HOWLING_CHECK_LPF_COEF_B1
#define ANC_HOWLING_CHECK_LPF_COEF_B1   0x1a
#endif

#ifndef ANC_HOWLING_CHECK_DEFAULT_ACC_WINDOW
#define ANC_HOWLING_CHECK_DEFAULT_ACC_WINDOW    64
#endif
#ifndef ANC_HOWLING_CHECK_DEFAULT_TRIG_WINDOW
#define ANC_HOWLING_CHECK_DEFAULT_TRIG_WINDOW   64
#endif

#define HOWLING_GAIN_0dB    (512)
#define HOWLING_GAIN_m3dB   (362)
#define HOWLING_GAIN_m6dB   (256)
#define HOWLING_GAIN_m9dB   (181)
#define HOWLING_GAIN_m12dB  (128)

/* Runtime-mask equivalent of SET_BITFIELD(): the standard macro relies on
 * compile-time token pasting (field ## _MASK) and cannot take table entries. */
#define ANC_FB_CHECK_SET_FIELD(reg, mask, shift, val) \
    ((reg) = (((reg) & ~(uint32_t)(mask)) | ((((uint32_t)(val)) & ((uint32_t)(mask) >> (shift))) << (shift))))

volatile static bool fb_check_open_flag = false;
/* Runtime howling check switch. fb_check_open_flag tracks live hardware;
 * this gates every howling entry point (open/enable/close/disable). */
static bool howling_check_en = ANC_HOWLING_CHECK_DEFAULT_ON;

/* Per-channel howling check software state (idx 0: left, 1: right). */
typedef struct {
    HWTIMER_ID dev_timer;
    uint32_t cnt;
    uint32_t time;
} anc_howling_ch_t;

static anc_howling_ch_t anc_howling_ch[2];

static HWTIMER_ID anc_tws_2ch_howling_check_dev_timer_l = NULL;
static uint32_t tws_2ch_howling_cnt_l = 0;
static uint32_t tws_2ch_howling_time_l = 0;
static bool anc_2ch_mode_configured = false;

static int32_t howling_check_data = 0;
static enum ANC_TYPE_T howling_check_type = ANC_HOWLING_CHECK_TYPE;
static int32_t howling_recover_ms = 5000;
static int32_t howling_interval_ms = 400;
static int32_t howling_set_gain_level = 0;

static const int howling_gain_steps[] = {
    HOWLING_GAIN_m3dB, HOWLING_GAIN_m6dB, HOWLING_GAIN_m9dB, 0,
};

typedef struct {
    enum ANC_TYPE_T anc_type;
    ANC_HOWLING_DATA_SEL default_data_sel;
    enum HAL_CODEC_ANC_CHECK_PATH_T path;
} anc_howling_check_type_cfg_t;

static const anc_howling_check_type_cfg_t howling_check_type_cfgs[] = {
    { ANC_FEEDFORWARD,  FF_CALIB_GAIN_OUT,  HAL_CODEC_ANC_CHECK_PATH_FF},
    { ANC_FEEDFORWARD1, FF1_CALIB_GAIN_OUT, HAL_CODEC_ANC_CHECK_PATH_FF1},
    { ANC_FEEDFORWARD2, FF2_CALIB_GAIN_OUT, HAL_CODEC_ANC_CHECK_PATH_FF2},
    { ANC_FEEDFORWARD3, FF3_CALIB_GAIN_OUT, HAL_CODEC_ANC_CHECK_PATH_FF3},
    { ANC_TALKTHRU,     TT_CALIB_GAIN_OUT,  HAL_CODEC_ANC_CHECK_PATH_TT},
    { ANC_FEEDBACK,     FB_MC_OUT,          HAL_CODEC_ANC_CHECK_PATH_FB},
    { ANC_FEEDBACK1,    FB1_MC1_OUT,        HAL_CODEC_ANC_CHECK_PATH_FB1},
};

static const anc_howling_check_type_cfg_t *anc_howling_check_find_cfg(enum ANC_TYPE_T anc_type)
{
    uint32_t i;
    for (i = 0; i < ARRAY_SIZE(howling_check_type_cfgs); i++) {
        if (howling_check_type_cfgs[i].anc_type == anc_type) {
            return &howling_check_type_cfgs[i];
        }
    }
    return NULL;
}

typedef struct {
    uint32_t reg_ctrl_off;
    uint32_t reg_th_off;
    uint32_t reg_avg_off;
    uint32_t reg_filter1_off;
    uint32_t reg_filter2_off;
    uint32_t reg_irq_off;
    uint32_t reg_msk_off;
    uint32_t reg_mc_off;
    uint32_t enable_bit;
    uint32_t err_trig_bit;
    uint32_t err_trig_msk_bit;
    uint32_t mc_en_bit;
    uint32_t acc_rate_mask;
    uint32_t acc_rate_shift;
    uint32_t src_sel_mask;
    uint32_t src_sel_shift;
    uint32_t acc_window_mask;
    uint32_t acc_window_shift;
    uint32_t trig_window_mask;
    uint32_t trig_window_shift;
    uint32_t th_mask;
    uint32_t th_shift;
} anc_fb_check_reg_t;

static const anc_fb_check_reg_t anc_fb_check_regs[2] = {
    {   /* CH0: REG_130 ctrl, REG_138 th, REG_140 avg, REG_15C/160 filters */
        .reg_ctrl_off       = offsetof(struct CODEC_T, REG_130),
        .reg_th_off         = offsetof(struct CODEC_T, REG_138),
        .reg_avg_off        = offsetof(struct CODEC_T, REG_140),
        .reg_filter1_off    = offsetof(struct CODEC_T, REG_15C),
        .reg_filter2_off    = offsetof(struct CODEC_T, REG_160),
        .reg_irq_off        = offsetof(struct CODEC_T, REG_774),
        .reg_msk_off        = offsetof(struct CODEC_T, REG_778),
        .reg_mc_off         = offsetof(struct CODEC_T, REG_0DC),
        .enable_bit         = CODEC_CODEC_FB_CHECK_ENABLE_CH0,
        .err_trig_bit       = CODEC_FB_CHECK_ERROR_TRIG_CH0,
        .err_trig_msk_bit   = CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK,
        .mc_en_bit          = CODEC_CODEC_FEEDBACK_MC_EN_CH0,
        .acc_rate_mask      = CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH0_MASK,
        .acc_rate_shift     = CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH0_SHIFT,
        .src_sel_mask       = CODEC_CODEC_FB_CHECK_SRC_SEL_CH0_MASK,
        .src_sel_shift      = CODEC_CODEC_FB_CHECK_SRC_SEL_CH0_SHIFT,
        .acc_window_mask    = CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH0_MASK,
        .acc_window_shift   = CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH0_SHIFT,
        .trig_window_mask   = CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH0_MASK,
        .trig_window_shift  = CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH0_SHIFT,
        .th_mask            = CODEC_CODEC_FB_CHECK_THRESHOLD_CH0_MASK,
        .th_shift           = CODEC_CODEC_FB_CHECK_THRESHOLD_CH0_SHIFT,
    },
    {   /* CH1: REG_134 ctrl, REG_13C th, REG_144 avg, REG_164/168 filters */
        .reg_ctrl_off       = offsetof(struct CODEC_T, REG_134),
        .reg_th_off         = offsetof(struct CODEC_T, REG_13C),
        .reg_avg_off        = offsetof(struct CODEC_T, REG_144),
        .reg_filter1_off    = offsetof(struct CODEC_T, REG_164),
        .reg_filter2_off    = offsetof(struct CODEC_T, REG_168),
        .reg_irq_off        = offsetof(struct CODEC_T, REG_774),
        .reg_msk_off        = offsetof(struct CODEC_T, REG_778),
        .reg_mc_off         = offsetof(struct CODEC_T, REG_0DC),
        .enable_bit         = CODEC_CODEC_FB_CHECK_ENABLE_CH1,
        .err_trig_bit       = CODEC_FB_CHECK_ERROR_TRIG_CH1,
        .err_trig_msk_bit   = CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK,
        .mc_en_bit          = CODEC_CODEC_FEEDBACK_MC_EN_CH1,
        .acc_rate_mask      = CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH1_MASK,
        .acc_rate_shift     = CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH1_SHIFT,
        .src_sel_mask       = CODEC_CODEC_FB_CHECK_SRC_SEL_CH1_MASK,
        .src_sel_shift      = CODEC_CODEC_FB_CHECK_SRC_SEL_CH1_SHIFT,
        .acc_window_mask    = CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH1_MASK,
        .acc_window_shift   = CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH1_SHIFT,
        .trig_window_mask   = CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH1_MASK,
        .trig_window_shift  = CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH1_SHIFT,
        .th_mask            = CODEC_CODEC_FB_CHECK_THRESHOLD_CH1_MASK,
        .th_shift           = CODEC_CODEC_FB_CHECK_THRESHOLD_CH1_SHIFT,
    },
};

STATIC_ASSERT(CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH0_MASK == CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH1_MASK, "CH0/CH1 acc window mask mismatch");
STATIC_ASSERT(CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH0_MASK == CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH1_MASK, "CH0/CH1 trig window mask mismatch");
STATIC_ASSERT(CODEC_CODEC_FB_CHECK_THRESHOLD_CH0_MASK == CODEC_CODEC_FB_CHECK_THRESHOLD_CH1_MASK, "CH0/CH1 threshold mask mismatch");

static void anc_howling_check_filter_cfg(volatile uint32_t *reg)
{
    *reg &= ~CODEC_CODEC_FB_CHECK_DCF1_BYPASS_CH0;
    *reg &= ~CODEC_CODEC_FB_CHECK_LPF1_BYPASS_CH0;
    *reg = SET_BITFIELD(*reg, CODEC_CODEC_FB_CHECK_DCF1_UDC_CH0, ANC_HOWLING_CHECK_DCF_UDC);
    *reg = SET_BITFIELD(*reg, CODEC_CODEC_FB_CHECK_LPF1_COEF_A1_CH0, ANC_HOWLING_CHECK_LPF_COEF_A1);
    *reg = SET_BITFIELD(*reg, CODEC_CODEC_FB_CHECK_LPF1_COEF_B0_CH0, ANC_HOWLING_CHECK_LPF_COEF_B0);
    *reg = SET_BITFIELD(*reg, CODEC_CODEC_FB_CHECK_LPF1_COEF_B1_CH0, ANC_HOWLING_CHECK_LPF_COEF_B1);
}

void anc_howling_check_hw_init(void)
{
    const anc_howling_check_type_cfg_t *cfg = anc_howling_check_find_cfg(howling_check_type);

    TRACE(0, "%s", __func__);

    if (!anc_2ch_mode_configured) {
        hal_codec_anc_2ch_check_config(ANC_2CH_CHECK_DEFAULT,
            cfg ? cfg->path : HAL_CODEC_ANC_CHECK_PATH_NONE);
        anc_2ch_mode_configured = true;
    }

    if (!howling_check_en) {
        return;
    }

    for (uint32_t i = 0; i < ARRAY_SIZE(anc_fb_check_regs); i++) {
        anc_howling_check_filter_cfg(ANC_CODEC_REG_PTR(anc_fb_check_regs[i].reg_filter1_off));
        anc_howling_check_filter_cfg(ANC_CODEC_REG_PTR(anc_fb_check_regs[i].reg_filter2_off));
    }
}

static uint32_t anc_howling_check_eff_ch_map(void)
{
    uint32_t ch_map = (uint32_t)anc_get_type_ch_map(howling_check_type);

    if (hal_codec_anc_2ch_check_enabled()) {
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            ch_map |= AUD_CHANNEL_MAP_CH1;
        } else {
            ch_map &= ~AUD_CHANNEL_MAP_CH1;
        }
    }

    return ch_map;
}

/* Handle the FB_CHECK error interrupt of one channel (idx 0: left, 1: right):
 * step down howling gain if allowed, restart the recovery timer. */
static void anc_howling_check_irq_channel(uint32_t idx)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];
    volatile uint32_t *ctrl = ANC_CODEC_REG_PTR(r->reg_ctrl_off);
    uint32_t howling_time = TICKS_TO_MS(hal_sys_timer_get());
    anc_howling_ctx_t ctx;

    TRACE(1, "howling_cnt[%u]:%d", idx, anc_howling_ch[idx].cnt);
    TRACE(1, "*Threshold:%10d,Data Energy :%10d",
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_th_off), CODEC_CODEC_FB_CHECK_THRESHOLD_CH0),
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_avg_off), CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH0));

    anc_howling_get_ctx(&ctx);
    enum ANC_IIR_ID_T howling_iir_id = (idx == 0) ? ctx.iir_id_l : ctx.iir_id_r;
    volatile int *howling_gain = (idx == 0) ? ctx.gain_l : ctx.gain_r;

    if (anc_howling_ch[idx].cnt < (uint32_t)ARRAY_SIZE(howling_gain_steps) &&
        (anc_howling_ch[idx].cnt == 0 || howling_time > (anc_howling_ch[idx].time + howling_interval_ms))) {
        *howling_gain = howling_gain_steps[anc_howling_ch[idx].cnt];
        anc_howling_ch[idx].cnt++;
        if (anc_howling_ch[idx].cnt < (uint32_t)ARRAY_SIZE(howling_gain_steps)) {
            anc_howling_ch[idx].time = howling_time;
        }
    }

    TRACE(1, "howling_gain[%u]:%d", idx, *howling_gain);

    *ctrl &= ~r->enable_bit;

    hwtimer_stop(anc_howling_ch[idx].dev_timer);
    hwtimer_start(anc_howling_ch[idx].dev_timer, MS_TO_TICKS(howling_recover_ms));

    anc_iir_gain_apply(howling_iir_id);
    *ctrl |= r->enable_bit;
}

static void anc_howling_check_irq_handler(uint32_t status)
{
    uint32_t ch_map = anc_howling_check_eff_ch_map();

    if ((status & CODEC_FB_CHECK_ERROR_TRIG_CH0) && (ch_map & AUD_CHANNEL_MAP_CH0)) {
        anc_howling_check_irq_channel(0);
    }

    if (status & CODEC_FB_CHECK_ERROR_TRIG_CH1) {
        if (hal_codec_anc_2ch_check_enabled()) {
            const anc_fb_check_reg_t *r = &anc_fb_check_regs[1];

            TRACE(1, "tws_2ch_howling_cnt_l:%d", tws_2ch_howling_cnt_l);
            TRACE(1, "*Threshold:%10d,Data Energy :%10d",
                GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_th_off), CODEC_CODEC_FB_CHECK_THRESHOLD_CH1),
                GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_avg_off), CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH1));

            // Can add operation.

            *ANC_CODEC_REG_PTR(r->reg_ctrl_off) &= ~r->enable_bit;

            hwtimer_stop(anc_tws_2ch_howling_check_dev_timer_l);
            hwtimer_start(anc_tws_2ch_howling_check_dev_timer_l, MS_TO_TICKS(howling_recover_ms));

            *ANC_CODEC_REG_PTR(r->reg_ctrl_off) |= r->enable_bit;
        } else if (ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_howling_check_irq_channel(1);
        }
    }
}

static void anc_howling_check_timer_handler_common(uint32_t idx)
{
    TRACE(1, "%s[%u]", __func__, idx);
    anc_howling_ctx_t ctx;

    anc_howling_get_ctx(&ctx);
    volatile int *howling_gain = (idx == 0) ? ctx.gain_l : ctx.gain_r;
    enum ANC_IIR_ID_T howling_iir_id = (idx == 0) ? ctx.iir_id_l : ctx.iir_id_r;

    *howling_gain = HOWLING_GAIN_0dB;

    anc_iir_gain_apply(howling_iir_id);
    anc_howling_ch[idx].cnt = howling_set_gain_level;
    anc_howling_ch[idx].time = 0;
}

static void anc_howling_check_left_timer_handler(void *param)
{
    anc_howling_check_timer_handler_common(0);
}

static void anc_howling_check_right_timer_handler(void *param)
{
    anc_howling_check_timer_handler_common(1);
}

static void anc_tws_2ch_howling_check_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    tws_2ch_howling_cnt_l = 0;
    tws_2ch_howling_time_l = 0;
}

/* Initialize howling check registers for one channel (idx 0: left, 1: right). */
static void anc_howling_check_init_channel(uint32_t idx)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];
    volatile uint32_t *ctrl = ANC_CODEC_REG_PTR(r->reg_ctrl_off);
    volatile uint32_t *th = ANC_CODEC_REG_PTR(r->reg_th_off);
    anc_howling_ctx_t ctx;

    *ctrl &= ~r->enable_bit;
    *ANC_CODEC_REG_PTR(r->reg_irq_off) = r->err_trig_bit;

    if (analog_debug_get_anc_calib_mode()) {
        *ANC_CODEC_REG_PTR(r->reg_msk_off) &= ~r->err_trig_msk_bit;
    } else {
        *ANC_CODEC_REG_PTR(r->reg_msk_off) |= r->err_trig_msk_bit;
    }
    *ANC_CODEC_REG_PTR(r->reg_mc_off) |= r->mc_en_bit;

    ANC_FB_CHECK_SET_FIELD(*ctrl, r->acc_rate_mask, r->acc_rate_shift, ANC_HOWLING_CHECK_SAMPLE_RATE);
    ANC_FB_CHECK_SET_FIELD(*ctrl, r->src_sel_mask, r->src_sel_shift, howling_check_data);

    ANC_FB_CHECK_SET_FIELD(*ctrl, r->acc_window_mask, r->acc_window_shift, ANC_HOWLING_CHECK_DEFAULT_ACC_WINDOW);
    ANC_FB_CHECK_SET_FIELD(*ctrl, r->trig_window_mask, r->trig_window_shift, ANC_HOWLING_CHECK_DEFAULT_TRIG_WINDOW);

    ANC_FB_CHECK_SET_FIELD(*th, r->th_mask, r->th_shift, ANC_HOWLING_THRESHOLD_0dB);
    *ctrl |= r->enable_bit;

    anc_howling_get_ctx(&ctx);

    if (idx == 0) {
        *ctx.gain_l = HOWLING_GAIN_0dB;
        anc_howling_ch[0].cnt = howling_set_gain_level;
        anc_howling_ch[0].time = 0;
    } else if (hal_codec_anc_2ch_check_enabled()) {
        tws_2ch_howling_cnt_l = 0;
        tws_2ch_howling_time_l = 0;
    } else {
        *ctx.gain_r = HOWLING_GAIN_0dB;
        anc_howling_ch[1].cnt = howling_set_gain_level;
        anc_howling_ch[1].time = 0;
    }
}

static void anc_howling_check_init_hw(void)
{
    hal_codec_anc_fb_check_set_irq_handler(anc_howling_check_irq_handler);

    fb_check_open_flag = true;

    uint32_t ch_map = anc_howling_check_eff_ch_map();
    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        anc_howling_check_init_channel(0);
    }
    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        anc_howling_check_init_channel(1);
    }
}

static bool anc_howling_check_need_init(enum ANC_TYPE_T anc_type)
{
    return (anc_howling_check_find_cfg(anc_type) != NULL);
}

static void anc_howling_check_init_timers(void)
{
    TRACE(1,"%s: Initializing howling check timers", __func__);

    int32_t howling_ch_map = anc_get_type_ch_map(howling_check_type);

    if (howling_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (anc_howling_ch[0].dev_timer == NULL) {
            anc_howling_ch[0].dev_timer = hwtimer_alloc(anc_howling_check_left_timer_handler, NULL);
            ASSERT(anc_howling_ch[0].dev_timer, "Failed to alloc left howling check timer");
            TRACE(1,"%s: Left channel howling check timer allocated", __func__);
        }

        if (hal_codec_anc_2ch_check_enabled() && (anc_tws_2ch_howling_check_dev_timer_l == NULL)) {
            anc_tws_2ch_howling_check_dev_timer_l = hwtimer_alloc(anc_tws_2ch_howling_check_timer_handler, NULL);
            ASSERT(anc_tws_2ch_howling_check_dev_timer_l, "Failed to alloc TWS 2ch howling check timer");
            TRACE(1,"%s: TWS 2ch left channel howling check timer allocated", __func__);
        }
    }

    if (howling_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (anc_howling_ch[1].dev_timer == NULL) {
            anc_howling_ch[1].dev_timer = hwtimer_alloc(anc_howling_check_right_timer_handler, NULL);
            ASSERT(anc_howling_ch[1].dev_timer, "Failed to alloc right howling check timer");
            TRACE(1,"%s: Right channel howling check timer allocated", __func__);
        }
    }

    TRACE(1,"%s: Howling check timers initialization completed", __func__);
}

void anc_howling_check_init(enum ANC_TYPE_T anc_type)
{
    if (!howling_check_en) {
        return;
    }

    anc_howling_check_init_timers();
    if (anc_howling_check_need_init(anc_type)) {
        anc_howling_check_init_hw();
    }
}

/* Enable the FB_CHECK block of one channel (idx 0: CH0, 1: CH1). */
static void anc_fb_check_enable_channel(uint32_t idx)
{
    *ANC_CODEC_REG_PTR(anc_fb_check_regs[idx].reg_ctrl_off) |= anc_fb_check_regs[idx].enable_bit;
}

/* Close the FB_CHECK block of one channel: clear enable and error trig. */
static void anc_fb_check_close_channel(uint32_t idx)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];

    *ANC_CODEC_REG_PTR(r->reg_ctrl_off) &= ~r->enable_bit;
    *ANC_CODEC_REG_PTR(r->reg_irq_off) = r->err_trig_bit;
    *ANC_CODEC_REG_PTR(r->reg_msk_off) &= ~r->err_trig_msk_bit;
}

/* Enable howling check hardware for the howling check type channel map.
 * Called from anc_enable. Wraps FB_CHECK_ENABLE_CH0/CH1 + 2CH_CHECK logic. */
void anc_howling_check_enable_hw(void)
{
    if (!howling_check_en) {
        return;
    }

    uint32_t ch_map = (uint32_t)anc_get_type_ch_map(howling_check_type);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        anc_fb_check_enable_channel(0);
        if (hal_codec_anc_2ch_check_enabled()) {
            anc_fb_check_enable_channel(1);
        }
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        anc_fb_check_enable_channel(1);
    }
}

/* Close howling check for given ANC type (called from anc_close).
 * Disables FB_CHECK_ENABLE, clears error trig, resets fb_check_open_flag. */
void anc_howling_check_close_hw(enum ANC_TYPE_T anc_type, uint32_t ch_map)
{
    if (!howling_check_en) {
        return;
    }

    if (!anc_howling_check_need_init(anc_type)) {
        return;
    }
    TRACE(2, "%s: ANC_HOWLING_CHECK type=%d", __func__, anc_type);
    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        anc_fb_check_close_channel(0);

        if (hal_codec_anc_2ch_check_enabled()) {
            anc_fb_check_close_channel(1);
        }
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        anc_fb_check_close_channel(1);
    }
    fb_check_open_flag = false;
}

void anc_howling_check_disable_hw(void)
{
    if (!howling_check_en) {
        return;
    }

    uint32_t ch_map = (uint32_t)anc_get_type_ch_map(howling_check_type);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        if (anc_howling_ch[0].dev_timer == NULL) {
            return;
        }
        hwtimer_stop(anc_howling_ch[0].dev_timer);

        if (hal_codec_anc_2ch_check_enabled()) {
            if (anc_tws_2ch_howling_check_dev_timer_l == NULL) {
                return;
            }
            hwtimer_stop(anc_tws_2ch_howling_check_dev_timer_l);
        }
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        if (anc_howling_ch[1].dev_timer == NULL) {
            return;
        }
        hwtimer_stop(anc_howling_ch[1].dev_timer);
    }
}

void anc_howling_check_set_params(uint32_t recover_time_ms, uint32_t interval_time, int32_t gain_level)
{
    howling_recover_ms = (int32_t)recover_time_ms;
    howling_interval_ms = (int32_t)interval_time;
    howling_set_gain_level = gain_level;
}

static void anc_howling_check_enable_channel(int32_t flag, uint32_t idx, const char *tag)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];

    *ANC_CODEC_REG_PTR(r->reg_irq_off) = r->err_trig_bit;
    if (flag == 0) {
        *ANC_CODEC_REG_PTR(r->reg_ctrl_off) &= ~r->enable_bit;
        *ANC_CODEC_REG_PTR(r->reg_msk_off) &= ~r->err_trig_msk_bit;
    } else {
        *ANC_CODEC_REG_PTR(r->reg_msk_off) |= r->err_trig_msk_bit;
        *ANC_CODEC_REG_PTR(r->reg_ctrl_off) |= r->enable_bit;
    }

    TRACE(1, "%s[%s]:flag:%d", __func__, tag, flag);
}

void anc_howling_check_enable(int32_t flag)
{
    uint32_t lock;

    TRACE(1, "%s flag:%d", __func__, flag);

    lock = int_lock();
    if (howling_check_en && fb_check_open_flag) {
        uint32_t ch_map = anc_howling_check_eff_ch_map();

        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_howling_check_enable_channel(flag, 0, "L");
        }

        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_howling_check_enable_channel(flag, 1,
                hal_codec_anc_2ch_check_enabled() ? "R(2CH)" : "R");
        }
    }

    int_unlock(lock);

    return;
}

void anc_howling_gain_reset(void)
{
    TRACE(1,"%s", __func__);

    if (!howling_check_en) {
        return;
    }

    anc_howling_ctx_t ctx;
    anc_howling_get_ctx(&ctx);

    if (anc_get_type_ch_map(howling_check_type) & AUD_CHANNEL_MAP_CH0) {
        *ctx.gain_l = HOWLING_GAIN_0dB;
        anc_iir_gain_apply(ctx.iir_id_l);
    }

    if (anc_get_type_ch_map(howling_check_type) & AUD_CHANNEL_MAP_CH1) {
        *ctx.gain_r = HOWLING_GAIN_0dB;
        anc_iir_gain_apply(ctx.iir_id_r);
    }
}

int anc_howling_check_set_default_data(void)
{
    const anc_howling_check_type_cfg_t *cfg = anc_howling_check_find_cfg(howling_check_type);
    if (cfg == NULL) {
        return -1;
    }
    howling_check_data = cfg->default_data_sel;
    TRACE(2, "%s: set default data sel=%d", __func__, cfg->default_data_sel);

    return 0;
}

bool anc_howling_check_enabled(void)
{
    return howling_check_en;
}

int anc_howling_check_set_status(bool flag)
{
    TRACE(1, "%s: flag(%d)", __func__, flag);

    if (flag == howling_check_en) {
        return 0;
    }

    uint32_t ch_map = (uint32_t)anc_get_type_ch_map(howling_check_type);

    if (flag) {
        howling_check_en = flag;
        if (!fb_check_open_flag) {
            anc_howling_check_init(howling_check_type);
        }
        anc_howling_check_enable_hw();
    } else {
        anc_howling_check_disable_hw();
        anc_howling_check_close_hw(howling_check_type, ch_map);
        anc_howling_gain_reset();
        howling_check_en = flag;
    }

    return 0;
}

int anc_howling_check_data_select(ANC_HOWLING_DATA_SEL sel)
{
    TRACE(0, "%s: %d", __func__, sel);

    if (sel >= ANC_HOWLING_DATA_SEL_TOTAL) {
        return -1;
    }

    howling_check_data = sel;

    if (howling_check_en && fb_check_open_flag) {
        uint32_t lock = int_lock();
        uint32_t ch_map = anc_howling_check_eff_ch_map();

        for (uint32_t idx = 0; idx < 2; idx++) {
            if (ch_map & (AUD_CHANNEL_MAP_CH0 << idx)) {
                const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];
                ANC_FB_CHECK_SET_FIELD(*ANC_CODEC_REG_PTR(r->reg_ctrl_off),
                                       r->src_sel_mask, r->src_sel_shift, howling_check_data);
            }
        }

        int_unlock(lock);
    }

    return 0;
}

static void anc_howling_set_channel(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold,
                                     uint32_t idx, const char *tag)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[idx];
    volatile uint32_t *win_reg = ANC_CODEC_REG_PTR(r->reg_ctrl_off);
    volatile uint32_t *thr_reg = ANC_CODEC_REG_PTR(r->reg_th_off);
    float threshold_multiple = 0;
    uint32_t acc_window = 0;
    uint32_t trig_window = 0;
    uint32_t check_threshold = 0;

    switch (window) {
    case ANC_HOWLING_WINDOW_32:
        threshold_multiple = 0.25f;
        acc_window = window;
        trig_window = window;
        break;
    case ANC_HOWLING_WINDOW_64:
        threshold_multiple = 1.0f;
        acc_window = window;
        trig_window = window;
        break;
    case ANC_HOWLING_WINDOW_128:
        threshold_multiple = 4.0f;
        acc_window = window;
        trig_window = window;
        break;
    case ANC_HOWLING_WINDOW_256:
        threshold_multiple = 16.0f;
        acc_window = window;
        trig_window = window;
        break;
    case ANC_HOWLING_WINDOW_512:
        threshold_multiple = 64.0f;
        acc_window = window;
        trig_window = window;
        break;
    default:
        acc_window = ANC_HOWLING_WINDOW_64;
        trig_window = ANC_HOWLING_WINDOW_64;
        threshold_multiple = 1.0f;
        break;
    }

    switch (threshold) {
    case ANC_HOWLING_THRESHOLD_m12dB:
    case ANC_HOWLING_THRESHOLD_m10dB:
    case ANC_HOWLING_THRESHOLD_m8dB:
    case ANC_HOWLING_THRESHOLD_m6dB:
    case ANC_HOWLING_THRESHOLD_m4dB:
    case ANC_HOWLING_THRESHOLD_m2dB:
    case ANC_HOWLING_THRESHOLD_0dB:
    case ANC_HOWLING_THRESHOLD_2dB:
    case ANC_HOWLING_THRESHOLD_4dB:
    case ANC_HOWLING_THRESHOLD_6dB:
    case ANC_HOWLING_THRESHOLD_8dB:
    case ANC_HOWLING_THRESHOLD_10dB:
    case ANC_HOWLING_THRESHOLD_12dB:
        check_threshold = (uint32_t)(threshold * threshold_multiple);
        break;
    default:
        check_threshold = (uint32_t)(ANC_HOWLING_THRESHOLD_0dB * threshold_multiple);
        break;
    }

    *win_reg &= ~r->enable_bit;
    TRACE(1, "%s[%s]:acc_window:%d,trig_window:%d", __func__, tag, acc_window, trig_window);
    TRACE(1, "%s[%s]:check_threshold:0x%x", __func__, tag, check_threshold);

    ANC_FB_CHECK_SET_FIELD(*win_reg, r->acc_window_mask, r->acc_window_shift, acc_window);
    ANC_FB_CHECK_SET_FIELD(*win_reg, r->trig_window_mask, r->trig_window_shift, trig_window);
    ANC_FB_CHECK_SET_FIELD(*thr_reg, r->th_mask, r->th_shift, check_threshold);
    *win_reg |= r->enable_bit;
}

int anc_howling_set_with_map(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold, uint32_t ch_map)
{
    if (!howling_check_en) {
        return 0;
    }

    uint32_t lock;
    lock = int_lock();

    if ((ch_map & AUD_CHANNEL_MAP_CH0) && fb_check_open_flag) {
        anc_howling_set_channel(window, threshold, 0, "L");
    }

    if (hal_codec_anc_2ch_check_enabled()) {
        if (fb_check_open_flag) {
            anc_howling_set_channel(window, threshold, 1, "R");
        }
    } else {
        if ((ch_map & AUD_CHANNEL_MAP_CH1) && fb_check_open_flag) {
            anc_howling_set_channel(window, threshold, 1, "R");
        }
    }

    int_unlock(lock);

    return 0;
}

int anc_howling_set(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold)
{
    return anc_howling_set_with_map(window, threshold,
                                    (uint32_t)anc_get_type_ch_map(howling_check_type));
}

int anc_howling_check_set_2ch_mode(bool en)
{
    const anc_howling_check_type_cfg_t *cfg = anc_howling_check_find_cfg(howling_check_type);

    TRACE(2, "%s: en=%d", __func__, en);

    if (fb_check_open_flag || anc_opened(howling_check_type)) {
        TRACE(1, "%s: rejected, close howling check/ANC first", __func__);
        return -1;
    }

    hal_codec_anc_2ch_check_config(en, cfg ? cfg->path : HAL_CODEC_ANC_CHECK_PATH_NONE);
    anc_2ch_mode_configured = true;

    return 0;
}

int anc_howling_check_set_type(enum ANC_TYPE_T anc_type)
{
    const anc_howling_check_type_cfg_t *cfg = anc_howling_check_find_cfg(anc_type);

    TRACE(2, "%s: type=%d", __func__, anc_type);

    if (cfg == NULL) {
        TRACE(1, "%s: unknown check type", __func__);
        return -1;
    }

    if (anc_type == howling_check_type) {
        return 0;
    }

    for (uint32_t i = 0; i < ARRAY_SIZE(howling_check_type_cfgs); i++) {
        if (anc_opened(howling_check_type_cfgs[i].anc_type)) {
            TRACE(1, "%s: rejected, close ANC first", __func__);
            return -1;
        }
    }

    howling_check_type = anc_type;
    howling_check_data = cfg->default_data_sel;

    if (anc_2ch_mode_configured) {
        hal_codec_anc_2ch_check_config(hal_codec_anc_2ch_check_enabled(), cfg->path);
    }

    if (fb_check_open_flag) {
        anc_howling_check_init_hw();
    }

    return 0;
}

enum ANC_TYPE_T anc_howling_check_get_type(void)
{
    return howling_check_type;
}

void anc_howling_check_dump_status(void)
{
    const anc_fb_check_reg_t *r = &anc_fb_check_regs[0];

    TRACE(2, "CH0 *Threshold:%10d,Data Energy :%10d",
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_th_off), CODEC_CODEC_FB_CHECK_THRESHOLD_CH0),
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_avg_off), CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH0));

    r = &anc_fb_check_regs[1];
    TRACE(2, "CH1 *Threshold:%10d,Data Energy :%10d",
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_th_off), CODEC_CODEC_FB_CHECK_THRESHOLD_CH1),
        GET_BITFIELD(*ANC_CODEC_REG_PTR(r->reg_avg_off), CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH1));
}
