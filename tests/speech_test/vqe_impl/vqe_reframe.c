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
#include "bt_sco_chain_reframe.h"

#define FRAME_LEN           (240)
#define LOOP_CHANNEL_NUM    (1)

static int g_sample_rate = 0;
static int g_frame_len = 0;
static int g_channel_num = 0;
static VQE_PCM_T POSSIBLY_UNUSED loop_pcm_buf[LOOP_CHANNEL_NUM][FRAME_LEN * sizeof(VQE_PCM_T)];

static int vqe_init(int sample_rate, int frame_len, int channel_num, void *other)
{
    ASSERT(channel_num >= LOOP_CHANNEL_NUM, "[%s] Don't support channel_num(%d)!!!", __func__, channel_num);
    
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);
    // Check parameters

    // Save parameters
    g_sample_rate = sample_rate;
    g_frame_len = frame_len;
    g_channel_num = channel_num;

    bt_sco_chain_reframe_open(sample_rate, frame_len);

    audio_dump_init(frame_len, sizeof(VQE_PCM_T), channel_num);

    // Reset parameters
    vqe_memset(loop_pcm_buf, 0, sizeof(loop_pcm_buf));

    return 0;
}

static int vqe_deinit(void)
{
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);

    bt_sco_chain_reframe_close();

    return 0;
}

static int vqe_tx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    int dump_ch_index = 0;
    audio_dump_clear_up();

    for (int i = 0; i < LOOP_CHANNEL_NUM; i++) {
        vqe_memcpy(loop_pcm_buf[i], pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
    }

    for (int i = 0; i < g_channel_num; i++) {
        audio_dump_add_channel_data(dump_ch_index++, pcm_buf[i], frame_len);
    }

    bt_sco_chain_reframe_cache_tx_pcm(pcm_buf[REFRAME_CHANNEL_VP], frame_len, REFRAME_CHANNEL_VP);
    bt_sco_chain_reframe_cache_tx_pcm(pcm_buf[REFRAME_CHANNEL_FF], frame_len, REFRAME_CHANNEL_FF);
    bt_sco_chain_reframe_cache_tx_pcm(pcm_buf[REFRAME_CHANNEL_FB], frame_len, REFRAME_CHANNEL_FB);
    bt_sco_chain_reframe_cache_tx_pcm(pcm_buf[REFRAME_CHANNEL_REF], frame_len, REFRAME_CHANNEL_REF);

#if defined(SPEECH_BONE_SENSOR)
    bt_sco_chain_reframe_cache_tx_pcm(g_bone_sensor_pcm_buf[SPEECH_BS_CHANNEL_X], frame_len, REFRAME_CHANNEL_BS);
#endif

    bt_sco_chain_reframe_tx_process(NULL, frame_len, pcm_buf);

    audio_dump_run();

    return 0;
}

static int vqe_rx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    for (int i = 0; i < LOOP_CHANNEL_NUM; i++) {
        vqe_memcpy(pcm_buf[i], loop_pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
    }

    return 0;
}

vqe_impl_t vqe_reframe = {
    .init = vqe_init,
    .deinit = vqe_deinit,
    .tx_process = vqe_tx_process,
    .rx_process = vqe_rx_process,
};