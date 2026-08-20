/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "cmsis.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "audio_sync.h"

static i2s_codec_sync_cntl_t *psync_list[SYNC_STREAM_NUM] = {NULL};

#define SYNC_ASSERT_NULL_PTR(ptr) (ASSERT(ptr!=NULL, "[%s]: null ptr", __func__))

#ifdef AUDIO_SYNC_TUNING_ALGO
// audio_test:audio_sync_tunning mode=3, Kp=300, Ki=200, Kd=60, coef=20
// audio_test:audio_sync_tunning mode=3, Kp=500, Ki=200, Kd=200, coef=20

typedef enum {
    TUNING_ALGO_MODE_DISABLE = 0,
    TUNING_ALGO_MODE_FIX_RATIO_SLOW,
    TUNING_ALGO_MODE_FIX_RATIO_FAST,
    TUNING_ALGO_MODE_QTY
} _tuning_algo_mode_t;

static _tuning_algo_mode_t g_tuning_algo_mode = TUNING_ALGO_MODE_QTY;
static float    g_tuning_algo_Kp   = 0.3;
static float    g_tuning_algo_Ki   = 0.2;
static float    g_tuning_algo_Kd   = 0.06;
static float    g_tuning_algo_coef = 0.000020;

void audio_sync_tuning_algo(uint32_t mode, float Kp, float Ki, float Kd, float coef)
{
    g_tuning_algo_mode = mode;
    g_tuning_algo_Kp   = Kp;
    g_tuning_algo_Ki   = Ki;
    g_tuning_algo_Kd   = Kd;
    g_tuning_algo_coef = coef;
}
#endif

void audio_sync_init(enum AUD_STREAM_T stream, i2s_codec_sync_cntl_t *cntl, int clk)
{
    uint32_t lock;

    lock = int_lock();
    psync_list[stream] = cntl;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    if (clk < 12) {
        psync->clk_coef = 32;
    } else {
        psync->clk_coef = 64;
    }
    int_unlock(lock);
    TRACE(0, "[%s]: stream=%d, cntl=%x, clk=%d", __func__, stream, (int)cntl, clk);
}

void audio_sync_setup(enum AUD_STREAM_T stream, enum AUD_SAMPRATE_T samp_rate, sync_tune_func_t tune_func)
{
    uint32_t samp_cnt = 0, intv_clk_cnt = 0;
    uint32_t clk_coef;
    uint32_t lock;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];

    SYNC_ASSERT_NULL_PTR(psync);

    clk_coef = psync->clk_coef;

    ASSERT(clk_coef > 0, "[%s]: zero clk_coef", __func__);
    if (samp_rate == AUD_SAMPRATE_384000) {
        samp_cnt = 2048;
        intv_clk_cnt = samp_cnt * clk_coef / 2;
    } else if (samp_rate == AUD_SAMPRATE_192000) {
        samp_cnt = 1024;
        intv_clk_cnt = samp_cnt * clk_coef / 2;
    } else if (samp_rate == AUD_SAMPRATE_96000) {
        samp_cnt = 512;
        intv_clk_cnt = samp_cnt * clk_coef * 1;
    } else if (samp_rate == AUD_SAMPRATE_48000) {
        samp_cnt = 256;
#if 0
        /**
         * TDM BIT CLK: 48k * 32 * 2 = 3.072
         * DAC CLK(no PLL): 3M
         *  For 16384 TDM BIT CLK, DAC CLK = 16384 * 3M / 3.072M = 16000
         * Tunning DAC Resample
         */
        intv_clk_cnt = 16000;
#else
        intv_clk_cnt = samp_cnt * clk_coef * 1;
#endif
    } else if (samp_rate == AUD_SAMPRATE_16000) {
        samp_cnt = 128;
        intv_clk_cnt = samp_cnt * clk_coef * 1;
    } else if (samp_rate == AUD_SAMPRATE_8000) {
        samp_cnt = 64;
        intv_clk_cnt = samp_cnt * clk_coef * 6;
    } else {
        ASSERT(false, "[%s]: bad samp_rate=%d", __func__, samp_rate);
    }
#if 0
    if (tdm_chan == 2) {
        intv_clk_cnt *= 4;
    } else if (tdm_chan == 4) {
        intv_clk_cnt *= 2;
    } else if (tdm_chan == 8) {
        intv_clk_cnt *= 1;
    }
#endif
    ASSERT(intv_clk_cnt !=0, "[%s]: zero intv_clk_cnt !", __func__);
    TRACE(0, "[%s]: samp_rate=%d, samp_cnt=%d, intv_clk_cnt=%d",
        __func__, samp_rate, samp_cnt, intv_clk_cnt);

    lock = int_lock();
    psync->clock_div = 0;
    psync->sync_err_cnt = 0;
    psync->sync_norm_cnt = 0;
    psync->high_cnt = 0;
    psync->sync_time_base = 0;
    psync->intv_clk_cnt = intv_clk_cnt;
    psync->samp_cnt = samp_cnt;
    psync->skip_cnt = 2;
    psync->coef_n = 0.000020;
    psync->coef_m = 0.0;
    psync->ratio = 0.0;
    psync->rate_tune_ratio = 0.0;
    psync->hist_val[0] = 0;
    psync->hist_val[1] = 0;
    psync->hist_val[2] = 0;
#ifdef AUDIO_SYNC_BYPASS_TUNING
    psync->tune_func = NULL;
#else
    psync->tune_func = tune_func;
#endif
    int_unlock(lock);
}

void audio_sync_enable(enum AUD_STREAM_T stream, bool enable)
{
    uint32_t lock;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    lock = int_lock();
    psync->s.enable = enable ? 1 : 0;
    psync->s.tune = enable ? 1 : 0;
    if (enable) {
        psync->s.time_init = 0;
        psync->s.pause = 0;
        psync->rate_tune_ratio = 0.0;
        psync->hist_val[0] = 0;
        psync->hist_val[1] = 0;
        psync->hist_val[2] = 0;
    }
    int_unlock(lock);
    TRACE(0, "[%s]: stream=%d, enable=%d", __func__, stream, enable);
}

bool audio_sync_enabled(enum AUD_STREAM_T stream)
{
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    return !!psync->s.enable;
}

void audio_sync_pause(enum AUD_STREAM_T stream, bool pause)
{
    uint32_t lock;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    lock = int_lock();
    if (pause) {
        psync->s.pause = 1;
    } else {
        psync->s.pause = 0;
    }
    int_unlock(lock);
}

static bool audio_sync_is_paused(enum AUD_STREAM_T stream)
{
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    return psync->s.pause ? true : false;
}

static bool audio_sync_skip_tune(enum AUD_STREAM_T stream)
{
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    if (psync->skip_cnt > 0) {
#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
        TRACE(0, "[%s]: skip_cnt=%d", __func__, psync->skip_cnt);
#endif
        psync->skip_cnt--;
        return true;
    }
    return false;
}

static bool audio_sync_time_inited(enum AUD_STREAM_T stream)
{
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

    return !!psync->s.time_init;
}

static void audio_sync_setup_time(enum AUD_STREAM_T stream, uint32_t time)
{
    uint32_t lock;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];
    SYNC_ASSERT_NULL_PTR(psync);

#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
    TRACE(0, "[%s]: stream=%d, time=%d", __func__, stream, time);
#endif
    lock = int_lock();
    if (!psync->s.time_init) {
        psync->sync_time_base = time;
        psync->clock_div = 1;
        psync->s.time_init = 1;
        TRACE(0, "init sync_time_base=%d", psync->sync_time_base);
    }
    int_unlock(lock);
}

static float audio_sync_calc_ratio(int e, int hist[3], float coef)
{
    float ratio;
    float Kp = 0.3;
    float Ki = 0.2;
    float Kd = 0.06;

#ifdef AUDIO_SYNC_TUNING_ALGO
    Kp = g_tuning_algo_Kp;
    Ki = g_tuning_algo_Ki;
    Kd = g_tuning_algo_Kd;
    coef = g_tuning_algo_coef;
#endif

    hist[2] = hist[1];
    hist[1] = hist[0];
    hist[0] = e;

    ratio = Kp*(hist[0]-hist[1])+Ki*hist[0]+Kd*(hist[0]-2*hist[1]+hist[2]);
    ratio *= coef;

    return ratio;
}

static float audio_sync_update_ratio(enum AUD_STREAM_T stream, uint32_t sync_time)
{
    static uint32_t last_sync_time = 0;

    int e, remain, intv_clk_cnt;
    float coef = 0.0, ratio = 0.0;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];

    ASSERT(psync->s.enable != 0, "[%s]: sync not enable!", __func__);
    ASSERT(psync->s.time_init != 0, "[%s]: sync time not init!", __func__);
    ASSERT(psync->intv_clk_cnt != 0, "[%s]: zero intv_clk_cnt", __func__);

    if (last_sync_time == 0) {
        last_sync_time = sync_time;
    }

#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
    TRACE(0, "PARAM0: sync_time=%d, sync_time_base=%d, intv_clk_cnt=%d",
        sync_time, psync->sync_time_base, psync->intv_clk_cnt);
#endif
    remain = (int)(sync_time - psync->sync_time_base);
    intv_clk_cnt = (int)(psync->intv_clk_cnt);
    e = intv_clk_cnt - remain;
    psync->sync_time_base = sync_time + e;
#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
    TRACE(0, "PARAM1: remain=%d, intv_clk_cnt=%d, e=%d", remain, intv_clk_cnt, e);
    TRACE(0, "PARAM2: sync_time_base=%d", psync->sync_time_base);
#endif

#if 0
#define THRESH_ERR_CNT  127
#define THRESH_NORM_CNT 127
#define THRESH_HIGH_CNT 64
    int abs_e = ABS(e);
    if (e) {
        if (!psync->s.tune) {
            psync->s.tune = 1;
        }
        if (psync->sync_norm_cnt > 0) {
            psync->sync_norm_cnt = 0;
        }
        psync->sync_err_cnt++;
        if (psync->sync_err_cnt <= THRESH_ERR_CNT) {
            if (abs_e > 50) {
                psync->clock_div = 1;
                psync->high_cnt = THRESH_HIGH_CNT;
            } else {
                if (psync->high_cnt > THRESH_HIGH_CNT) {
                    psync->high_cnt = 0;
                }
                if (psync->high_cnt > 0 && psync->high_cnt <= THRESH_HIGH_CNT) {
                    psync->high_cnt--;
                }
                if (psync->high_cnt == 0) {
                    psync->clock_div = 10;
                }
            }
        } else {
            psync->sync_err_cnt = 0;
            if (abs_e > 50) {
                psync->clock_div = 1;
            } else {
                psync->clock_div = 10;
            }
        }
    } else {
        if (psync->sync_err_cnt > 0) {
            psync->sync_err_cnt = 0;
        }
        psync->sync_norm_cnt++;
        if (psync->sync_norm_cnt <= THRESH_NORM_CNT) {
            if (psync->s.tune == 0) {
                psync->s.tune = 1;
            }
        } else {
            psync->s.tune = 0;
        }
    }
    ASSERT(psync->clock_div != 0, "[%s]: zero clock_div!", __func__);
    if (psync->s.tune) {
        psync->coef_m = (float)(psync->clock_div);
        coef = (psync->coef_n ) / psync->coef_m;
    }
#else
    coef = psync->coef_n;
#endif
    if (psync->s.tune) {
        ratio = audio_sync_calc_ratio(e, psync->hist_val, coef);
    }
#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 0)
    TRACE(0, "e=%d,p=%d,ratio*10^6=%d", e, sync_time-last_sync_time,(int)(ratio*1000000));
#endif
    last_sync_time = sync_time;
    return ratio;
}

static void audio_sync_tune_rate(enum AUD_STREAM_T stream, float ratio)
{
    float rate;
    i2s_codec_sync_cntl_t *psync = psync_list[stream];

    if (ratio == 0.0) {
        return;
    }
    if (psync->s.tune == 0) {
        TRACE(0, "not tune rate");
        return;
    }
    rate = psync->rate_tune_ratio;
    rate = rate + ratio + rate * ratio;

    psync->rate_tune_ratio = rate;
    psync->ratio = ratio;
    if (psync->tune_func) {
        psync->tune_func(psync->ratio);
    }
}

void audio_sync_tune_clock(enum AUD_STREAM_T stream, uint32_t codec_time)
{
    uint32_t lock;
    float ratio;

#ifdef AUDIO_SYNC_BYPASS_TUNING
    return;
#endif

#ifdef AUDIO_SYNC_TUNING_ALGO
    i2s_codec_sync_cntl_t *psync = psync_list[stream];

    if (g_tuning_algo_mode == TUNING_ALGO_MODE_DISABLE) {
        audio_sync_enable(0, true);
        return;
    } else if (g_tuning_algo_mode == TUNING_ALGO_MODE_FIX_RATIO_SLOW) {
        if (psync->tune_func) {
            psync->tune_func(-0.00001);
        }
        audio_sync_enable(0, true);
        return;
    } else if (g_tuning_algo_mode == TUNING_ALGO_MODE_FIX_RATIO_FAST) {
        if (psync->tune_func) {
            psync->tune_func(0.00001);
        }
        audio_sync_enable(0, true);
        return;
    }
#endif

    if (audio_sync_is_paused(stream)) {
        return;
    }
    if (audio_sync_skip_tune(stream)) {
        return;
    }
    if (!audio_sync_time_inited(stream)) {
        audio_sync_setup_time(stream, codec_time);
        return;
    }
    lock = int_lock();
    ratio = audio_sync_update_ratio(stream, codec_time);
    audio_sync_tune_rate(stream, ratio);
    int_unlock(lock);
}
