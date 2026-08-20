/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_cache.h"
#include "dma_audio_stream.h"
#include "dma_audio_stream_conf.h"
#include "stream_dma_rpc.h"
#include "dma_audio_algo.h"
#include "dma_audio.h"
#include "dma_audio_host.h"
#ifdef AUDIO_DOWN_MIXER
#include "audio_down_mixer_dsp.h"
#endif
#ifdef PSAP_SW_APP
#include "psap_sw_dsp.h"
#endif
#ifdef VOICE_ASSIST_LL
#include "voice_assist_ll.h"
#endif

static DAUD_ALGO_INIT_CALLBACK_T daud_algo_init_cb = NULL;

static DAUD_ALGO_CFG_CALLBACK_T daud_algo_cfg_cb = NULL;

static DAUD_ALGO_PROC_CALLBACK_T daud_algo_proc_cb = NULL;

static bool initialed = false;

static uint32_t g_daud_algo_id = DMA_AUD_DOWN_MIXER;

static int32_t dma_audio_dsp_register_algo(uint32_t id)
{
    DMA_AUD_ALGO_T algo_id = (DMA_AUD_ALGO_T) id;

    switch (algo_id)
    {
    case DMA_AUD_DOWN_MIXER:
#ifdef AUDIO_DOWN_MIXER
        audio_down_mixer_dsp_register_cb(true);
#endif
        break;
    case DMA_AUD_PSAP_SW:
#ifdef PSAP_SW_APP
        psap_sw_dsp_register_cb(true);
#endif
        break;
    case DMA_AUD_ASSIST_LL:
#ifdef VOICE_ASSIST_LL
        voice_assist_ll_dsp_register_cb(true);
#endif
        break;
    default:
        return -1;
        break;
    }

    return 0;
}

static int algo_cfg_update_notify(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
    void *cfg, uint32_t len, bool set)
{
    TRACE(0, "[%s]: id=%d, stream=%d, cfg=%x, set=%d", __func__, id, stream, (int)cfg, set);

    if (len == 0) {
        g_daud_algo_id = (uint32_t) cfg;
    } else if (daud_algo_cfg_cb) {
        daud_algo_cfg_cb(id, stream, cfg, len, set);
    } else {
        TRACE(0, "[%s] WARNING erro info", __func__);
    }

    return 0;
}

void dma_audio_algo_setup_init_callback(DAUD_ALGO_INIT_CALLBACK_T callback)
{
    daud_algo_init_cb = callback;
}

void dma_audio_algo_setup_config_callback(DAUD_ALGO_CFG_CALLBACK_T callback)
{
    daud_algo_cfg_cb = callback;
}

void dma_audio_algo_setup_algo_proc_callback(DAUD_ALGO_PROC_CALLBACK_T callback)
{
    daud_algo_proc_cb = callback;
}

void dma_audio_algo_setup_notify_callback()
{
    daud_set_algo_config_notify(algo_cfg_update_notify);
}

void dma_audio_algo_init(struct DAUD_STREAM_CONFIG_T *cap_cfg, struct DAUD_STREAM_CONFIG_T *play_cfg)
{
    TRACE(0, "[%s] initialed ?= %d", __func__,initialed);

    if(!initialed){
        dma_audio_dsp_register_algo(g_daud_algo_id);

        if (daud_algo_init_cb) {
            daud_algo_init_cb(true);
        }

        initialed = true;
    }
}

void dma_audio_algo_deinit(void)
{
    TRACE(0, "[%s] initialed ?= %d", __func__,initialed);

    if(initialed){
        if (daud_algo_init_cb) {
            daud_algo_init_cb(false);
        }

        initialed = false;
    }
}

int dma_audio_algo_process(uint8_t *dst, uint32_t dst_len, uint8_t *src, uint32_t src_len)
{
    int ret = 0;

    if (daud_algo_proc_cb) {
        daud_algo_proc_cb(dst, dst_len, src, src_len);
    }

    return ret;
}

void dma_audio_algo_return_result(uint8_t *data, uint32_t len)
{
    dma_audio_stream_return_result(ADDR_CPU_TO_DEV(data), len);

    return;
}