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
#include <stdio.h>
#include <string.h>
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "hal_trace.h"
#include "hal_timer.h"
#include "anc_iir_coeff_config.h"

enum ANC_IIR_ID_T {
    ANC_IIR_ID_0 = 0,
    ANC_IIR_ID_1,
    ANC_IIR_ID_2,
    ANC_IIR_ID_3,
    ANC_IIR_ID_4,
    ANC_IIR_ID_5,
    ANC_IIR_ID_6,
    ANC_IIR_ID_7,
    ANC_IIR_ID_8,
    ANC_IIR_ID_9,
    ANC_IIR_ID_10,
    ANC_IIR_ID_11,
    ANC_IIR_ID_12,
    ANC_IIR_ID_13,
    ANC_IIR_ID_14,
    ANC_IIR_ID_15,
    ANC_IIR_ID_16,
    ANC_IIR_ID_17,

    ANC_IIR_ID_NUM,
};

#define GAIN_Q            (9)
#define FIXED_COEF_Q      (1<<27)
#define ANC_BASE          ((uint32_t)CODEC_BASE)
#define WAIT_IIR_CONFIG(reg, cond, time, cnt)       while ((reg & cond) == 0) {     \
                                                        hal_sys_timer_delay_us(10); \
                                                        cnt = cnt + 1;              \
                                                        if (cnt > time) {           \
                                                            ASSERT(0, "[%s] coeff set timeout!!", __func__); \
                                                        }                                               \
                                                    }

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

static uint32_t g_iir0_cnt = 0;
static uint32_t g_iir1_cnt = 0;
static uint32_t g_iir2_cnt = 0;
static uint32_t g_iir3_cnt = 0;
static uint32_t g_iir4_cnt = 0;
static uint32_t g_iir6_cnt = 0;
static uint32_t g_iir8_cnt = 0;
static uint32_t g_iir9_cnt = 0;
static uint32_t g_iir10_cnt = 0;
static uint32_t g_iir12_cnt = 0;
static uint32_t g_iir13_cnt = 0;
static uint32_t g_iir14_cnt = 0;

static bool g_iir_is_opened = false;

struct _anc_iir_coefs
{
    int32_t a1;
    int32_t a2;
    int32_t b1;
    int32_t b2;
    int32_t b0;
};

static anc_iir_parameter_t iir_filtes_new;
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1000);
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1200);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1400);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1600);
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1800);
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1a00);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1c00);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1e00);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2000);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2200);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2800);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2a00);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3000);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3200);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3400);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3600);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3800);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3a00);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4000);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4200);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4400);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4600);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4800);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4a00);

int32_t anc_iir_coeff_config_init()
{
    uint32_t iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    if (iir_clk_value == 0) {
        TRACE(0, "[%s] please open anc first!!!", __func__);
        return -1;
    }

    if (codec->REG_248 & CODEC_CODEC_IIR0_ENABLE) {
        g_iir0_cnt = GET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT);
    }
    if (codec->REG_24C & CODEC_CODEC_IIR1_ENABLE) {
        g_iir1_cnt = GET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT);
    }
    if (codec->REG_250 & CODEC_CODEC_IIR2_ENABLE) {
        g_iir2_cnt = GET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT);
    }
    if (codec->REG_254 & CODEC_CODEC_IIR3_ENABLE) {
        g_iir3_cnt = GET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT);
    }
    if (codec->REG_680 & CODEC_CODEC_IIR4_ENABLE) {
        g_iir4_cnt = GET_BITFIELD(codec->REG_680, CODEC_CODEC_IIR4_COUNT);
    }
    if (codec->REG_688 & CODEC_CODEC_IIR6_ENABLE) {
        g_iir6_cnt = GET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT);
    }
    if (codec->REG_920 & CODEC_CODEC_IIR8_ENABLE) {
        g_iir8_cnt = GET_BITFIELD(codec->REG_920, CODEC_CODEC_IIR8_COUNT);
    }
    if (codec->REG_924 & CODEC_CODEC_IIR9_ENABLE) {
        g_iir9_cnt = GET_BITFIELD(codec->REG_924, CODEC_CODEC_IIR9_COUNT);
    }
    if (codec->REG_928 & CODEC_CODEC_IIR10_ENABLE) {
        g_iir10_cnt = GET_BITFIELD(codec->REG_928, CODEC_CODEC_IIR10_COUNT);
    }
    if (codec->REG_930 & CODEC_CODEC_IIR12_ENABLE) {
        g_iir12_cnt = GET_BITFIELD(codec->REG_930, CODEC_CODEC_IIR12_COUNT);
    }
    if (codec->REG_934 & CODEC_CODEC_IIR13_ENABLE) {
        g_iir13_cnt = GET_BITFIELD(codec->REG_934, CODEC_CODEC_IIR13_COUNT);
    }
    if (codec->REG_938 & CODEC_CODEC_IIR14_ENABLE) {
        g_iir14_cnt = GET_BITFIELD(codec->REG_938, CODEC_CODEC_IIR14_COUNT);
    }

    g_iir_is_opened = true;

    TRACE(0, "[%s] ff_l: %d tt_l: %d ff_r: %d tt_r: %d fb_l: %d fb_r: %d", __func__,
       g_iir0_cnt, g_iir1_cnt, g_iir2_cnt, g_iir3_cnt, g_iir4_cnt, g_iir6_cnt);

    TRACE(0, "[%s] ff1_l: %d ff2_l: %d ff3_l: %d ff1_r: %d ff2_r: %d ff3_r: %d", __func__,
       g_iir8_cnt, g_iir9_cnt, g_iir10_cnt, g_iir12_cnt, g_iir13_cnt, g_iir14_cnt);

    return 0;
}

int32_t anc_iir_coeff_config_deinit()
{
    TRACE(0, "[%s] g_iir_is_opened = %d", __func__, g_iir_is_opened);
    g_iir_is_opened = false;

    g_iir0_cnt = 0;
    g_iir1_cnt = 0;
    g_iir2_cnt = 0;
    g_iir3_cnt = 0;
    g_iir4_cnt = 0;
    g_iir6_cnt = 0;
    g_iir8_cnt = 0;
    g_iir9_cnt = 0;
    g_iir10_cnt = 0;
    g_iir12_cnt = 0;
    g_iir13_cnt = 0;
    g_iir14_cnt = 0;

    return 0;
}

int32_t anc_iir_get_len(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map)
{
    switch (type)
    {
        case ANC_FEEDFORWARD:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir0_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir2_cnt;
            }
            break;
        case ANC_FEEDFORWARD1:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir8_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir12_cnt;
            }
            break;
        case ANC_FEEDFORWARD2:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir9_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir13_cnt;
            }
            break;
        case ANC_FEEDFORWARD3:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir10_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir14_cnt;
            }
            break;
        case ANC_TALKTHRU:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir1_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir3_cnt;
            }
            break;
        case ANC_FEEDBACK:
            if (map == AUD_CHANNEL_MAP_CH0) {
                return g_iir4_cnt;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                return g_iir6_cnt;
            }
            break;
        default:
            TRACE(0, "[%s] The path is not supported!!!", __func__);
            break;
    }

    return 0;
}

static int iir_filter_param_copy(anc_iir_parameter_t *filtes_old, const aud_item *filtes_new, uint16_t iir_counter)
{
    filtes_old->iir_bypass_flag = filtes_new->iir_bypass_flag;
    filtes_old->iir_counter = filtes_new->iir_counter;
    int i;
    if (filtes_new->iir_counter > iir_counter) {
        TRACE(1,"%s: warning filtes_new->iir_counter:%d",__func__,filtes_new->iir_counter);
        filtes_old->iir_counter = iir_counter;
    } else if (filtes_new->iir_counter <= 0) {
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

static int iir_filter_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, anc_iir_parameter_t * __restrict filtes_old)
{
    int i;
    for (i = 0; i< filtes_old->iir_counter; i++) {
        iir_coefs[i].a1 = -filtes_old->iir_coef[i].coef_a[1];
        iir_coefs[i].a2 = -filtes_old->iir_coef[i].coef_a[2];
        iir_coefs[i].b0 = filtes_old->iir_coef[i].coef_b[0];
        iir_coefs[i].b1 = filtes_old->iir_coef[i].coef_b[1];
        iir_coefs[i].b2 = filtes_old->iir_coef[i].coef_b[2];
    }

    if(filtes_old->iir_counter > 0) {
        iir_coefs[0].b0 = (int32_t)((filtes_old->iir_coef[0].coef_b[0]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b1 = (int32_t)((filtes_old->iir_coef[0].coef_b[1]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b2 = (int32_t)((filtes_old->iir_coef[0].coef_b[2]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
    }

    return 0;
}

static int32_t anc_iir_set_coeff_chan_q27(const aud_item *cfg, volatile struct _anc_iir_coefs * coefa,
                                                               volatile struct _anc_iir_coefs * coefb,
                                                               int32_t coef_swap, int32_t swap_status,
                                                               enum ANC_IIR_ID_T id)
{
    uint32_t *anc_ctrl = NULL;
    if (id < ANC_IIR_ID_4) {
        anc_ctrl = (uint32_t*)(&codec->REG_248 + id);
    } else if (id < ANC_IIR_ID_8){
        anc_ctrl = (uint32_t*)(&codec->REG_680 + id - ANC_IIR_ID_4);
    } else {
        anc_ctrl = (uint32_t *)(&codec->REG_920 + id - ANC_IIR_ID_8);
    }

    // TRACE(0, "%s: anc_ctrl(0x%p)", __func__, anc_ctrl);
    iir_filter_param_copy(&iir_filtes_new, cfg, AUD_IIR_NUM);
    if ((*anc_ctrl & swap_status) == 0) {
        iir_filter_coef_copy(coefb, &iir_filtes_new);
        *anc_ctrl |= coef_swap;
    } else {
        iir_filter_coef_copy(coefa, &iir_filtes_new);
        *anc_ctrl &= ~coef_swap;
    }

    return 0;
}

int32_t anc_iir_set_coeff_q27(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, const aud_item *cfg)
{
    if (!g_iir_is_opened) {
        TRACE(0, "[%s] please init iir", __func__);
        return -1;
    }

    switch (type)
    {
        case ANC_FEEDFORWARD:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir0_cnt > 0, "[%s] ANC_IIR_FF_L cnt %d should greater than 0", __func__, g_iir0_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff_iir_coefs0_l,
                                                anc_ff_iir_coefs1_l,
                                                CODEC_CODEC_IIR0_COEF_SWAP, CODEC_CODEC_IIR0_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_0);
                TRACE(1, "ANC FF switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir2_cnt > 0, "[%s] ANC_IIR_FF_R cnt %d should greater than 0", __func__, g_iir2_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff_iir_coefs0_r,
                                                anc_ff_iir_coefs1_r,
                                                CODEC_CODEC_IIR2_COEF_SWAP, CODEC_CODEC_IIR2_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_2);
                TRACE(1, "ANC FF switching right!");
            } else {
                TRACE(1, "ANC FF ERROR map(0x%x)!", map);
            }
            break;
        case ANC_TALKTHRU:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir1_cnt > 0, "[%s] ANC_IIR_TT_L cnt %d should greater than 0", __func__, g_iir1_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_tt_iir_coefs0_l,
                                                anc_tt_iir_coefs1_l,
                                                CODEC_CODEC_IIR1_COEF_SWAP, CODEC_CODEC_IIR1_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_1);
                TRACE(1, "ANC TT switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir3_cnt > 0, "[%s] ANC_IIR_TT_R cnt %d should greater than 0", __func__, g_iir3_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_tt_iir_coefs0_r,
                                                anc_tt_iir_coefs1_r,
                                                CODEC_CODEC_IIR3_COEF_SWAP, CODEC_CODEC_IIR3_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_3);
                TRACE(1, "ANC TT switching right!");
            } else {
                TRACE(1, "ANC TT ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDBACK:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir4_cnt > 0, "[%s] ANC_IIR_FB_L cnt %d should greater than 0", __func__, g_iir4_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_fb_iir_coefs0_l,
                                                anc_fb_iir_coefs1_l,
                                                CODEC_CODEC_IIR4_COEF_SWAP, CODEC_CODEC_IIR4_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_4);
                TRACE(1, "ANC FB switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir6_cnt > 0, "[%s] ANC_IIR_FB_R cnt %d should greater than 0", __func__, g_iir6_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_fb_iir_coefs0_r,
                                                anc_fb_iir_coefs1_r,
                                                CODEC_CODEC_IIR6_COEF_SWAP, CODEC_CODEC_IIR6_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_6);
                TRACE(1, "ANC FB switching right!");
            } else {
                TRACE(1, "ANC FB ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD1:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir8_cnt > 0, "[%s] ANC_IIR_FF1_L cnt %d should greater than 0", __func__, g_iir8_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff1_iir_coefs0_l,
                                                anc_ff1_iir_coefs1_l,
                                                CODEC_CODEC_IIR8_COEF_SWAP, CODEC_CODEC_IIR8_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_8);
                TRACE(1, "ANC FF1 switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir12_cnt > 0, "[%s] ANC_IIR_FF1_R cnt %d should greater than 0", __func__, g_iir12_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff1_iir_coefs0_r,
                                                anc_ff1_iir_coefs1_r,
                                                CODEC_CODEC_IIR12_COEF_SWAP, CODEC_CODEC_IIR12_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_12);
                TRACE(1, "ANC FF1 switching right!");
            } else {
                TRACE(1, "ANC FF1 ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD2:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir9_cnt > 0, "[%s] ANC_IIR_FF2_L cnt %d should greater than 0", __func__, g_iir9_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff2_iir_coefs0_l,
                                                anc_ff2_iir_coefs1_l,
                                                CODEC_CODEC_IIR9_COEF_SWAP, CODEC_CODEC_IIR9_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_9);
                TRACE(1, "ANC FF2 switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir13_cnt > 0, "[%s] ANC_IIR_FF2_R cnt %d should greater than 0", __func__, g_iir13_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff2_iir_coefs0_r,
                                                anc_ff2_iir_coefs1_r,
                                                CODEC_CODEC_IIR13_COEF_SWAP, CODEC_CODEC_IIR13_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_13);
                TRACE(1, "ANC FF2 switching right!");
            } else {
                TRACE(1, "ANC FF2 ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD3:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir10_cnt > 0, "[%s] ANC_IIR_FF3_L cnt %d should greater than 0", __func__, g_iir10_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff3_iir_coefs0_l,
                                                anc_ff3_iir_coefs1_l,
                                                CODEC_CODEC_IIR10_COEF_SWAP, CODEC_CODEC_IIR10_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_10);
                TRACE(1, "ANC FF3 switching left!");
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir14_cnt > 0, "[%s] ANC_IIR_FF3_R cnt %d should greater than 0", __func__, g_iir14_cnt);
                anc_iir_set_coeff_chan_q27(cfg, anc_ff3_iir_coefs0_r,
                                                anc_ff3_iir_coefs1_r,
                                                CODEC_CODEC_IIR14_COEF_SWAP, CODEC_CODEC_IIR14_COEF_SWAP_STATUS_SYNC_1,
                                                ANC_IIR_ID_14);
                TRACE(1, "ANC FF3 switching right!");
            } else {
                TRACE(1, "ANC FF3 ERROR map(0x%x)!", map);
            }
            break;
        default:
            TRACE(0, "[%s] The path is not supported!!!", __func__);
            break;
    }

    return 0;
}

static int32_t anc_iir_set_gain_q27(float gain, uint32_t update_reg, enum ANC_IIR_ID_T id)
{
    uint32_t *gain_ctrl = NULL;
    uint32_t *update_ctrl = NULL;

    if (id < ANC_IIR_ID_8) {
        gain_ctrl = (uint32_t*)(&codec->REG_260 + id*2);
        update_ctrl = (uint32_t*)(&codec->REG_25C);
    } else if (id < ANC_IIR_ID_NUM) {
        gain_ctrl = (uint32_t *)(&codec->REG_94C + (id-ANC_IIR_ID_8)*2);
        update_ctrl = (uint32_t*)(&codec->REG_948);
    } else {
        ASSERT(0, "[%s] ERROR id(%d) !!!", __func__, id);
    }

    *update_ctrl &= ~update_reg;
    *gain_ctrl = (int32_t)(gain * FIXED_COEF_Q);
    hal_sys_timer_delay_us(1);
    *update_ctrl |= update_reg;

    return 0;
}

int32_t anc_iir_set_gain(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, float gain)
{
    if (!g_iir_is_opened) {
        TRACE(0, "[%s] please init iir", __func__);
        return -1;
    }

    switch (type)
    {
        case ANC_FEEDFORWARD:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir0_cnt > 0, "[%s] ANC_IIR_FF_L cnt %d should greater than 0", __func__, g_iir0_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR0_GAIN_EXT_UPDATE, ANC_IIR_ID_0);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir2_cnt > 0, "[%s] ANC_IIR_FF_R cnt %d should greater than 0", __func__, g_iir2_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR2_GAIN_EXT_UPDATE, ANC_IIR_ID_2);
            } else {
                TRACE(1, "ANC FF ERROR map(0x%x)!", map);
            }
            break;
        case ANC_TALKTHRU:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir1_cnt > 0, "[%s] ANC_IIR_TT_L cnt %d should greater than 0", __func__, g_iir1_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR1_GAIN_EXT_UPDATE, ANC_IIR_ID_1);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir3_cnt > 0, "[%s] ANC_IIR_TT_R cnt %d should greater than 0", __func__, g_iir3_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR3_GAIN_EXT_UPDATE, ANC_IIR_ID_3);
            } else {
                TRACE(1, "ANC TT ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDBACK:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir4_cnt > 0, "[%s] ANC_IIR_FB_L cnt %d should greater than 0", __func__, g_iir4_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR4_GAIN_EXT_UPDATE, ANC_IIR_ID_4);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir6_cnt > 0, "[%s] ANC_IIR_FB_R cnt %d should greater than 0", __func__, g_iir6_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR6_GAIN_EXT_UPDATE, ANC_IIR_ID_6);
            } else {
                TRACE(1, "ANC FB ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD1:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir8_cnt > 0, "[%s] ANC_IIR_FF1_L cnt %d should greater than 0", __func__, g_iir8_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR8_GAIN_EXT_UPDATE, ANC_IIR_ID_8);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir12_cnt > 0, "[%s] ANC_IIR_FF1_R cnt %d should greater than 0", __func__, g_iir12_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR12_GAIN_EXT_UPDATE, ANC_IIR_ID_12);
            } else {
                TRACE(1, "ANC FF1 ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD2:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir9_cnt > 0, "[%s] ANC_IIR_FF2_L cnt %d should greater than 0", __func__, g_iir9_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR9_GAIN_EXT_UPDATE, ANC_IIR_ID_9);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir13_cnt > 0, "[%s] ANC_IIR_FF2_R cnt %d should greater than 0", __func__, g_iir13_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR13_GAIN_EXT_UPDATE, ANC_IIR_ID_13);
            } else {
                TRACE(1, "ANC FF2 ERROR map(0x%x)!", map);
            }
            break;
        case ANC_FEEDFORWARD3:
            if (map == AUD_CHANNEL_MAP_CH0) {
                ASSERT(g_iir10_cnt > 0, "[%s] ANC_IIR_FF3_L cnt %d should greater than 0", __func__, g_iir10_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR10_GAIN_EXT_UPDATE, ANC_IIR_ID_10);
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                ASSERT(g_iir14_cnt > 0, "[%s] ANC_IIR_FF3_R cnt %d should greater than 0", __func__, g_iir14_cnt);
                anc_iir_set_gain_q27(gain, CODEC_CODEC_IIR14_GAIN_EXT_UPDATE, ANC_IIR_ID_14);
            } else {
                TRACE(1, "ANC FF3 ERROR map(0x%x)!", map);
            }
            break;
        default:
            TRACE(0, "[%s] The path is not supported!!!", __func__);
            break;
    }

    return 0;
}
