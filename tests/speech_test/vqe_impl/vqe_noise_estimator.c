/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "speech_cfg.h"
#include "vqe_utils.h"
#include "vqe_impl.h"
#include "hal_trace.h"
#include "audio_dump.h"

#define FRAME_LEN           (256)
#define CHANNEL_NUM         (2)

static int g_sample_rate = 0;
static int g_frame_len = 0;
static int g_channel_num = 0;
static VQE_PCM_T POSSIBLY_UNUSED loop_pcm_buf[CHANNEL_NUM][FRAME_LEN * sizeof(VQE_PCM_T)];

#define SPEECH_NOISE_ESTIMATOR

#if defined(SPEECH_NOISE_ESTIMATOR)
static NoiseEstimatorState *vqe_tx_st = NULL;

/**
 * smooth_enable: Enable or disable smooth bands result. 
 * band1: freq1 ~ freq2
 * band2: freq2 ~ freq3
 * NOTE: Currently, just support band1. Optimization for MIPS
 */
static const NoiseEstimatorConfig vqe_tx_cfg = {
    .smooth_enable = 1,
    .freq1 = 500,
    .freq2 = 1000,
    .freq3 = 5000,
};

static float noise_res[3] = {0.0, 0.0, 0.0};
#endif

static void *_get_ext_buff(int size)
{
    return speech_malloc(size);
}

static int vqe_init(int sample_rate, int frame_len, int channel_num, void *other)
{
    ASSERT(channel_num > 0 && channel_num <= CHANNEL_NUM, "[%s] Don't support channel_num(%d)!!!", __func__, channel_num);

    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);
    // Check parameters

    // Save parameters
    g_sample_rate = sample_rate;
    g_frame_len = frame_len;
    g_channel_num = 1;

    audio_dump_init(frame_len, sizeof(VQE_PCM_T), 1);

    // Reset parameters
#if defined(SPEECH_NOISE_ESTIMATOR)
    vqe_tx_st = NoiseEstimator_create(g_sample_rate, g_frame_len, &vqe_tx_cfg, _get_ext_buff);
#endif

    return 0;
}

static int vqe_deinit(void)
{
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);

#if defined(SPEECH_NOISE_ESTIMATOR)
    NoiseEstimator_destroy(vqe_tx_st);
#endif

    return 0;
}

static int vqe_tx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    int dump_ch_index = 0;
    audio_dump_clear_up();

    for (int i = 0; i < g_channel_num; i++) {
        vqe_memcpy(loop_pcm_buf[i], pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
        // audio_dump_add_channel_data(dump_ch_index++, pcm_buf[i], frame_len);
    }

    audio_dump_add_channel_data(dump_ch_index, pcm_buf[0], frame_len);

#if defined(SPEECH_NOISE_ESTIMATOR)
    NoiseEstimator_process(vqe_tx_st, pcm_buf[0], frame_len * g_channel_num);
    NoiseEstimator_ctl(vqe_tx_st, NOISE_ESTIMATOR_GET_BAND_RES, noise_res);
    TRACE(2, "[%s] noise = %d", __func__, (int)(noise_res[0] * 10000));
#endif

    // audio_dump_add_channel_data(dump_ch_index++, pcm_buf[0], frame_len);

    audio_dump_run();

    return 0;
}

static int vqe_rx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    for (int i = 0; i < g_channel_num; i++) {
        vqe_memcpy(pcm_buf[i], loop_pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
    }
    return 0;
}

vqe_impl_t vqe_noise_estimator = {
    .init = vqe_init,
    .deinit = vqe_deinit,
    .tx_process = vqe_tx_process,
    .rx_process = vqe_rx_process,
};