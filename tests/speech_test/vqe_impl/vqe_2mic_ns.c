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

#define FRAME_LEN (256)
#define CHANNEL_NUM (2)

static int g_audio_dump_ch_index = 0;
static int g_sample_rate = 0;
static int g_frame_len = 0;
static int g_channel_num = 0;

#ifdef SPEECH_TX_2MIC_NS
static DUAL_MIC_DENOISE_CFG_T vqe_tx_cfg = {
    .bypass             = 0,
    .alpha_h            = 0.8,
    .alpha_slow         = 0.9,
    .alpha_fast         = 0.6,
    .thegma             = 0.01,
    .thre_corr          = 0.2,
    .thre_filter_diff   = 0.2,
    .cal_left_gain      = 1.0,
    .cal_right_gain     = 1.0,
    .delay_mono_sample  = 6,
    .wnr_enable         = 1,
};

static VQE_PCM_T pcm_buf_interleave[FRAME_LEN * CHANNEL_NUM];
#endif

static int vqe_init(int sample_rate, int frame_len, int channel_num, void *other)
{
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);
    // Check parameters

    // Save parameters
    g_sample_rate = sample_rate;
    g_frame_len = frame_len;
    g_channel_num = channel_num;

    audio_dump_init(frame_len, sizeof(VQE_PCM_T), channel_num + 1);

    // Reset parameters
#if defined(SPEECH_TX_2MIC_NS)
    dual_mic_denoise_init(g_sample_rate, g_frame_len, &vqe_tx_cfg, NULL);
    vqe_memset(pcm_buf_interleave, 0, sizeof(pcm_buf_interleave));
#endif

        return 0;
}

static int vqe_deinit(void)
{
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);

#if defined(SPEECH_TX_2MIC_NS)
    dual_mic_denoise_deinit();
#endif

    return 0;
}

static int vqe_tx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    g_audio_dump_ch_index = 0;
    audio_dump_clear_up();

    for (int i = 0; i < g_channel_num; i++)
    {
        audio_dump_add_channel_data(g_audio_dump_ch_index++, pcm_buf[i], frame_len);
    }

#if defined(SPEECH_TX_2MIC_NS)
    vqe_gen_interleave(pcm_buf, pcm_buf_interleave, frame_len, g_channel_num);
    dual_mic_denoise_run(pcm_buf_interleave, frame_len * g_channel_num, pcm_buf[0]);
#endif

    audio_dump_add_channel_data(g_audio_dump_ch_index++, pcm_buf[0], frame_len);

    audio_dump_run();

    return 0;
}

static int vqe_rx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{

    return 0;
}

vqe_impl_t vqe_2mic_ns = {
    .init = vqe_init,
    .deinit = vqe_deinit,
    .tx_process = vqe_tx_process,
    .rx_process = vqe_rx_process,
};