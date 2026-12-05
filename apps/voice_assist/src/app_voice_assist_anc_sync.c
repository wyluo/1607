/***************************************************************************
 *
 * Copyright 2015-2026 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a  database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifdef ANC_APP
#include <string.h>
#include "hal_trace.h"
#include "anc_sync_cfg.h"
#include "anc_assist_anc.h"
#include "app_anc_assist.h"

#define ALGO_FRAME_MS       (7.5f)
static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"anc_sync";
static uint32_t g_voice_assist_anc_sync_cnt = 0;

int32_t app_voice_assist_anc_sync_open(void)
{
    if (g_voice_assist_anc_sync_cnt == 0) {
        app_anc_assist_open(_index);
        TRACE(0, "[%s] anc sync open", __func__);
    }
    g_voice_assist_anc_sync_cnt++;

    return 0;
}

int32_t app_voice_assist_anc_sync_close(void)
{
    if (g_voice_assist_anc_sync_cnt == 0) {
        return 0;
    }

    g_voice_assist_anc_sync_cnt--;
    if (g_voice_assist_anc_sync_cnt == 0) {
        app_anc_assist_close(_index);
        TRACE(0, "[%s] anc sync close", __func__);
    }

    return 0;
}

static int32_t voice_assist_anc_sync_open(void)
{
    anc_assist_anc_init();
    anc_assist_tws_sync_init(ALGO_FRAME_MS);
    return 0;
}

static int32_t voice_assist_anc_sync_close(void)
{
    anc_assist_tws_sync_deinit();
    return 0;
}

static int32_t voice_assist_anc_sync_process(anc_assist_frame_data_t *buf)
{
    anc_assist_tws_sync_heartbeat();
    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_anc_sync_get_mic_cfg(void)
{
    anc_assist_user_mic_cfg_t anc_sync_mic_cfg = {0};
    /* anc_sync only uses cap_process as a heartbeat tick and consumes no
     * mic data. Declare fs=0 (heartbeat-type user): excluded from the
     * capture rate decision, never triggers 16K resampling, and its
     * cap_process is invoked periodically by the framework at the native
     * capture rate */
    anc_sync_mic_cfg.fs = 0;

    return anc_sync_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_anc_sync_algo = {
    .open = voice_assist_anc_sync_open,
    .close = voice_assist_anc_sync_close,
    .cap_process = voice_assist_anc_sync_process,
};

static const voice_assist_stream_callback_t voice_assist_anc_sync_stream = {
    .get_mic_cfg = voice_assist_anc_sync_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_anc_sync_cfg = {
    .voice_assist_callback = &voice_assist_anc_sync_stream,
    .assist_algo_dsp = &voice_assist_anc_sync_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_anc_sync_init(void)
{
    g_voice_assist_anc_sync_cnt = 0;
    _index = app_voice_assist_stream_register(user_name, &voice_assist_anc_sync_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_anc_sync_cfg);

    return 0;
}
#endif
