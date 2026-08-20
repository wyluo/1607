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
#include "audio_process_ch_select.h"

#ifdef AUDIO_PROCESS_STEREO_INPUT

#include "cmsis.h"
#include <stdint.h>
#include <stdbool.h>
#include "hal_trace.h"
#include "arm_math.h"
#include "heap_api.h"
#include "audio_memory.h"

#define AUDIO_PROCESS_STEREO_INPUT_FADE_MS        (20)
#define AUDIO_PROCESS_STEREO_INPUT_FADE_COS
#define AUDIO_PROCESS_STEREO_INPUT_FADE_MIN_SR    (8000)
#define AUDIO_PROCESS_STEREO_INPUT_DUMP_INTERVAL  (64)

static AUDIO_PROCESS_CH_SELECT_T g_ch_select_curr   = AUDIO_PROCESS_CH_SELECT_STEREO;
static AUDIO_PROCESS_CH_SELECT_T g_ch_select_next   = AUDIO_PROCESS_CH_SELECT_STEREO;
static AUDIO_PROCESS_CH_SELECT_T g_ch_select_target = AUDIO_PROCESS_CH_SELECT_STEREO;

typedef enum {
    ALGO_FADE_IDLE = 0,
    ALGO_FADE_RUNNING = 1,
} ALGO_FADE_STATE_T;
static ALGO_FADE_STATE_T g_algo_fade_state = ALGO_FADE_IDLE;
static uint32_t g_algo_fade_total = 0;
static uint32_t g_algo_fade_done  = 0;
static float   *g_algo_fade_table = NULL;

static int algo_fade_table_build(uint32_t sample_rate)
{
    uint32_t total = (sample_rate * AUDIO_PROCESS_STEREO_INPUT_FADE_MS) / 1000;
    if (total == 0) {
        total = 1;
    }

    if (g_algo_fade_table) {
        audio_free(g_algo_fade_table);
        g_algo_fade_table = NULL;
    }

    g_algo_fade_table = (float *)audio_malloc(total * sizeof(float));
    if (g_algo_fade_table == NULL) {
        g_algo_fade_total = 0;
        TRACE(1, "[algo_stereo_in] fade table malloc failed, total=%u", total);
        return -1;
    }

    g_algo_fade_total = total;
    for (uint32_t i = 0; i < total; i++) {
#ifdef AUDIO_PROCESS_STEREO_INPUT_FADE_COS
        g_algo_fade_table[i] = 0.5f - 0.5f * arm_cos_f32((float)PI * (float)i / (float)total);
#else
        g_algo_fade_table[i] = (float)i / (float)total;
#endif
    }
    return 0;
}

static void algo_route_start_fade(AUDIO_PROCESS_CH_SELECT_T from, AUDIO_PROCESS_CH_SELECT_T to)
{
    g_ch_select_curr  = from;
    g_ch_select_next  = to;
    g_algo_fade_done  = 0;
    g_algo_fade_state = ALGO_FADE_RUNNING;
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
    TRACE(3, "[algo_stereo_in] fade start: %d -> %d total=%u", from, to, g_algo_fade_total);
#endif
}

void audio_process_set_ch_select(AUDIO_PROCESS_CH_SELECT_T route)
{
    g_ch_select_target = route;
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
    TRACE(1, "[algo_stereo_in] set_ch_select target=%d", route);
#endif
}

AUDIO_PROCESS_CH_SELECT_T audio_process_get_ch_select(void)
{
    return g_ch_select_target;
}

#define ALGO_ROUTE_APPLY_BODY(PcmT)                                         \
    do {                                                                    \
        PcmT *p = (PcmT *)buf;                                              \
        for (uint32_t i = 0; i < frames; i++) {                             \
            PcmT l = p[2 * i];                                              \
            PcmT r = p[2 * i + 1];                                          \
            switch (route) {                                                \
                case AUDIO_PROCESS_CH_SELECT_LRMERGE: {                     \
                    PcmT m = (PcmT)(((int32_t)l + (int32_t)r) >> 1);        \
                    p[2 * i] = m; p[2 * i + 1] = m;                         \
                    break;                                                  \
                }                                                           \
                case AUDIO_PROCESS_CH_SELECT_LCHNL:                         \
                    p[2 * i + 1] = l;                                       \
                    break;                                                  \
                case AUDIO_PROCESS_CH_SELECT_RCHNL:                         \
                    p[2 * i] = r;                                           \
                    break;                                                  \
                case AUDIO_PROCESS_CH_SELECT_STEREO:                        \
                default:                                                    \
                    break;                                                  \
            }                                                               \
        }                                                                   \
    } while (0)

static inline void algo_route_pick(int32_t l, int32_t r,
                                   AUDIO_PROCESS_CH_SELECT_T route,
                                   int32_t *out_l, int32_t *out_r)
{
    switch (route) {
        case AUDIO_PROCESS_CH_SELECT_LRMERGE: {
            int32_t m = (l + r) >> 1;
            *out_l = m; *out_r = m;
            break;
        }
        case AUDIO_PROCESS_CH_SELECT_LCHNL:
            *out_l = l; *out_r = l;
            break;
        case AUDIO_PROCESS_CH_SELECT_RCHNL:
            *out_l = r; *out_r = r;
            break;
        case AUDIO_PROCESS_CH_SELECT_STEREO:
        default:
            *out_l = l; *out_r = r;
            break;
    }
}

#define ALGO_ROUTE_FADE_BODY(PcmT)                                          \
    do {                                                                    \
        PcmT *p = (PcmT *)buf;                                              \
        for (uint32_t i = 0; i < frames; i++) {                             \
            int32_t l = p[2 * i];                                           \
            int32_t r = p[2 * i + 1];                                       \
            int32_t cl, cr, nl, nr;                                         \
            float a;                                                        \
            int32_t mixed_l, mixed_r;                                       \
            algo_route_pick(l, r, g_ch_select_curr, &cl, &cr);              \
            algo_route_pick(l, r, g_ch_select_next, &nl, &nr);              \
            if (g_algo_fade_done < g_algo_fade_total) {                     \
                a = g_algo_fade_table[g_algo_fade_done];                    \
                g_algo_fade_done++;                                         \
            } else {                                                        \
                a = 1.0f;                                                   \
            }                                                               \
            mixed_l = (int32_t)((float)cl * (1.0f - a) + (float)nl * a);    \
            mixed_r = (int32_t)((float)cr * (1.0f - a) + (float)nr * a);    \
            p[2 * i]     = (PcmT)__SSAT(mixed_l, sizeof(PcmT) * 8);         \
            p[2 * i + 1] = (PcmT)__SSAT(mixed_r, sizeof(PcmT) * 8);         \
        }                                                                   \
    } while (0)

static inline void algo_route_fade(uint8_t *buf, uint32_t frames,
                                   enum AUD_BITS_T bits)
{
    if (bits == AUD_BITS_16) {
        ALGO_ROUTE_FADE_BODY(int16_t);
    } else {
        ALGO_ROUTE_FADE_BODY(int32_t);
    }
}

static inline void algo_route_apply(uint8_t *buf, uint32_t frames,
                                    AUDIO_PROCESS_CH_SELECT_T route,
                                    enum AUD_BITS_T bits)
{
    if (bits == AUD_BITS_16) {
        ALGO_ROUTE_APPLY_BODY(int16_t);
    } else {
        ALGO_ROUTE_APPLY_BODY(int32_t);
    }
}

#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
static void algo_dump_stereo(const char *tag, const uint8_t *buf,
                             uint32_t frames, enum AUD_BITS_T bits)
{
    uint32_t n = (frames < 8) ? frames : 8;
    int64_t sum_l_abs = 0, sum_r_abs = 0, sum_lr_diff_abs = 0;
    int32_t l_samples[8] = {0};
    int32_t r_samples[8] = {0};

    if (bits == AUD_BITS_16) {
        const int16_t *p = (const int16_t *)buf;
        for (uint32_t i = 0; i < frames; i++) {
            int32_t l = p[2 * i];
            int32_t r = p[2 * i + 1];
            sum_l_abs += (l < 0) ? -l : l;
            sum_r_abs += (r < 0) ? -r : r;
            int32_t d = l - r;
            sum_lr_diff_abs += (d < 0) ? -d : d;
        }
        for (uint32_t i = 0; i < n; i++) {
            l_samples[i] = p[2 * i];
            r_samples[i] = p[2 * i + 1];
        }
    } else {
        const int32_t *p = (const int32_t *)buf;
        for (uint32_t i = 0; i < frames; i++) {
            int64_t l = p[2 * i];
            int64_t r = p[2 * i + 1];
            sum_l_abs += (l < 0) ? -l : l;
            sum_r_abs += (r < 0) ? -r : r;
            int64_t d = l - r;
            sum_lr_diff_abs += (d < 0) ? -d : d;
        }
        for (uint32_t i = 0; i < n; i++) {
            l_samples[i] = p[2 * i];
            r_samples[i] = p[2 * i + 1];
        }
    }

    TRACE(5, "[algo_stereo_in][%s] frames=%u |L|=%u |R|=%u |L-R|=%u is_stereo=%u",
          tag, frames,
          (uint32_t)sum_l_abs, (uint32_t)sum_r_abs,
          (uint32_t)sum_lr_diff_abs,
          (uint32_t)((sum_lr_diff_abs * 100) > (sum_l_abs + sum_r_abs)) );

    TRACE(9, "[algo_stereo_in][%s] L: %d %d %d %d %d %d %d %d",
          tag, l_samples[0], l_samples[1], l_samples[2], l_samples[3],
          l_samples[4], l_samples[5], l_samples[6], l_samples[7]);
    TRACE(9, "[algo_stereo_in][%s] R: %d %d %d %d %d %d %d %d",
          tag, r_samples[0], r_samples[1], r_samples[2], r_samples[3],
          r_samples[4], r_samples[5], r_samples[6], r_samples[7]);
}
#endif

void audio_process_ch_select_open(uint32_t sample_rate, enum AUD_BITS_T sample_bits)
{
    ASSERT(sample_rate >= AUDIO_PROCESS_STEREO_INPUT_FADE_MIN_SR,
           "[algo_stereo_in] sr=%u too low", sample_rate);
    algo_fade_table_build(sample_rate);
    g_ch_select_curr   = AUDIO_PROCESS_CH_SELECT_STEREO;
    g_ch_select_next   = g_ch_select_curr;
    g_ch_select_target = g_ch_select_curr;
    g_algo_fade_state  = ALGO_FADE_IDLE;
    g_algo_fade_done   = 0;
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
    TRACE(4, "[algo_stereo_in] open: sr=%u bits=%d init_route=%d total=%u",
          sample_rate, (int)sample_bits, g_ch_select_curr, g_algo_fade_total);
#else
    (void)sample_bits;
#endif
}

void audio_process_ch_select_close(void)
{
    g_algo_fade_state = ALGO_FADE_IDLE;
    g_algo_fade_done  = 0;
    if (g_algo_fade_table) {
        audio_free(g_algo_fade_table);
        g_algo_fade_table = NULL;
    }
    g_algo_fade_total = 0;
}

#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
static uint32_t g_dump_cnt  = 0;
static bool     g_dump_now  = false;
#endif

void audio_process_ch_select_pre_dump(const uint8_t *buf, uint32_t frames,
                                      enum AUD_BITS_T bits)
{
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
    g_dump_now = ((g_dump_cnt++ % AUDIO_PROCESS_STEREO_INPUT_DUMP_INTERVAL) == 0);
    if (g_dump_now) {
        algo_dump_stereo("pre", buf, frames, bits);
    }
#else
    (void)buf; (void)frames; (void)bits;
#endif
}

void audio_process_ch_select_post_dump(const uint8_t *buf, uint32_t frames,
                                       enum AUD_BITS_T bits)
{
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
    if (g_dump_now) {
        algo_dump_stereo("out", buf, frames, bits);
    }
#else
    (void)buf; (void)frames; (void)bits;
#endif
}

void audio_process_ch_select_run(uint8_t *buf, uint32_t frames,
                                 enum AUD_BITS_T bits)
{
    AUDIO_PROCESS_CH_SELECT_T chnl_new = g_ch_select_target;

    if (g_algo_fade_state == ALGO_FADE_IDLE && chnl_new != g_ch_select_curr) {
        if (g_algo_fade_table == NULL || g_algo_fade_total == 0) {
            g_ch_select_curr = chnl_new;
        } else {
            algo_route_start_fade(g_ch_select_curr, chnl_new);
        }
    }

    if (g_algo_fade_state == ALGO_FADE_RUNNING) {
        algo_route_fade(buf, frames, bits);
        if (g_algo_fade_done >= g_algo_fade_total) {
            g_ch_select_curr = g_ch_select_next;
            g_algo_fade_state = ALGO_FADE_IDLE;
#ifdef AUDIO_PROCESS_STEREO_INPUT_DEBUG
            TRACE(1, "[algo_stereo_in] fade done: curr=%d", g_ch_select_curr);
#endif
        }
    } else {
        algo_route_apply(buf, frames, g_ch_select_curr, bits);
    }
}

#endif /* AUDIO_PROCESS_STEREO_INPUT */
