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
#include <math.h>
#include <string.h>
#include "hal_trace.h"
#include "anc_assist_resample.h"
#include "app_anc_assist_comm.h"

/*
 * Integer-factor down-sampler used to convert the captured mic streams
 * (32k / 48k / 96k) down to the 16k rate the assist algorithms run at.
 *
 * The main repository relies on the closed-source "integer_resampling"
 * library. On HIFI that library is not available, so the anti-alias FIR
 * decimator is implemented here instead. A windowed-sinc low-pass filter
 * (Hamming window) is generated at init time, so no coefficient table has
 * to be shipped.
 */

#define ANC_ASSIST_RESAMPLE_TAPS_PER_PHASE   (16)

extern int32_t app_anc_assist_get_mic_opened_ch_num(void);

typedef struct {
    uint32_t factor;        /* decimation factor: src_rate / 16000 */
    uint32_t num_taps;      /* total FIR taps                       */
    float   *coef;          /* FIR coefficients, size = num_taps    */
    float   *history;       /* per-channel filter delay line        */
} anc_assist_resampler_t;

static anc_assist_resampler_t *g_resampler[RESAMPLE_MIC_CHANNEL_NUM] = {NULL};

/* Design a windowed-sinc low-pass FIR with cutoff at the target Nyquist. */
static void anc_assist_resample_design_lpf(float *coef, uint32_t num_taps, uint32_t factor)
{
    const double fc = 0.5 / (double)factor; /* normalized cutoff (0~0.5) */
    const double m  = (double)(num_taps - 1);
    double sum = 0.0;

    for (uint32_t n = 0; n < num_taps; n++) {
        double k = (double)n - m / 2.0;
        double sinc;
        if (fabs(k) < 1e-9) {
            sinc = 2.0 * fc;
        } else {
            sinc = sin(2.0 * M_PI * fc * k) / (M_PI * k);
        }
        /* Hamming window */
        double w = 0.54 - 0.46 * cos(2.0 * M_PI * (double)n / m);
        coef[n] = (float)(sinc * w);
        sum += coef[n];
    }

    /* Normalize for unity DC gain. */
    if (sum != 0.0) {
        for (uint32_t n = 0; n < num_taps; n++) {
            coef[n] = (float)(coef[n] / sum);
        }
    }
}

int32_t anc_assist_resample_init(uint32_t sample_rate, uint32_t frame_len, custom_allocator *allocator)
{
    TRACE(0, "[%s] sample_rate: %d, frame_len: %d", __func__, sample_rate, frame_len);

    uint32_t factor;
    if (sample_rate == 32000) {
        factor = 2;
    } else if (sample_rate == 48000) {
        factor = 3;
    } else if (sample_rate == 96000) {
        factor = 6;
    } else {
        TRACE(0, "[%s] TODO: Don't need to do resample", __func__);
        return 0;
    }

    if (allocator == NULL || allocator->calloc == NULL) {
        TRACE(0, "[%s] invalid allocator", __func__);
        return -1;
    }

    uint32_t num_taps = ANC_ASSIST_RESAMPLE_TAPS_PER_PHASE * factor;

    for (uint32_t ch = 0; ch < RESAMPLE_MIC_CHANNEL_NUM; ch++) {
        anc_assist_resampler_t *st =
            (anc_assist_resampler_t *)allocator->calloc(1, sizeof(anc_assist_resampler_t));
        ASSERT(st != NULL, "[%s] alloc state failed, ch=%d", __func__, ch);

        st->factor   = factor;
        st->num_taps = num_taps;
        st->coef     = (float *)allocator->calloc(num_taps, sizeof(float));
        st->history  = (float *)allocator->calloc(num_taps, sizeof(float));
        ASSERT((st->coef != NULL) && (st->history != NULL),
               "[%s] alloc buffer failed, ch=%d", __func__, ch);

        anc_assist_resample_design_lpf(st->coef, num_taps, factor);
        g_resampler[ch] = st;
    }

    return 0;
}

int32_t anc_assist_resample_deinit(uint32_t sample_rate)
{
    if ((sample_rate == 32000) || (sample_rate == 48000) || (sample_rate == 96000)) {
        for (uint32_t ch = 0; ch < RESAMPLE_MIC_CHANNEL_NUM; ch++) {
            if (g_resampler[ch]) {
                /* ext_allocator has no real free, just drop the reference. */
                g_resampler[ch] = NULL;
            }
        }
    }

    return 0;
}

/*
 * In-place decimation of one channel.
 *  - src holds valid_frame_len samples.
 *  - dst receives valid_frame_len / factor samples (written to the head).
 * A per-channel history keeps continuity across frames so no click is
 * introduced at frame boundaries.
 */
static void anc_assist_resample_channel(anc_assist_resampler_t *st, float *buf, uint32_t valid_frame_len)
{
    const uint32_t factor   = st->factor;
    const uint32_t num_taps = st->num_taps;
    float *coef    = st->coef;
    float *history = st->history;
    uint32_t out_len = valid_frame_len / factor;

    for (uint32_t o = 0; o < out_len; o++) {
        uint32_t center = o * factor + (factor - 1); /* newest input for this output */
        float acc = 0.0f;

        for (uint32_t t = 0; t < num_taps; t++) {
            int32_t idx = (int32_t)center - (int32_t)t;
            float x;
            if (idx >= 0) {
                x = buf[idx];
            } else {
                /* -1 maps to the newest history sample. */
                x = history[num_taps + idx];
            }
            acc += coef[t] * x;
        }
        buf[o] = acc;
    }

    /* Save the last num_taps input samples as history for the next frame. */
    if (valid_frame_len >= num_taps) {
        memcpy(history, buf + (valid_frame_len - num_taps), num_taps * sizeof(float));
    } else {
        uint32_t keep = num_taps - valid_frame_len;
        memmove(history, history + valid_frame_len, keep * sizeof(float));
        memcpy(history + keep, buf, valid_frame_len * sizeof(float));
    }
}

int32_t anc_assist_resample_process(float *pcm_buf, uint32_t buf_frame_len, uint32_t valid_frame_len)
{
    int32_t ch_num = app_anc_assist_get_mic_opened_ch_num();

    for (int32_t ch = 0; ch < ch_num; ch++) {
        if ((ch < RESAMPLE_MIC_CHANNEL_NUM) && (g_resampler[ch] != NULL)) {
            anc_assist_resample_channel(g_resampler[ch],
                                        pcm_buf + ch * buf_frame_len,
                                        valid_frame_len);
        }
    }

    return 0;
}
