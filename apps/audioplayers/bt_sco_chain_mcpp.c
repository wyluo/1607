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
#include "plat_types.h"
#include "hal_trace.h"
#include "app_mcpp.h"
#include "bt_sco_chain_mcpp.h"
#include "speech_memory.h"

// #define DISABLE_CALL_PLAYBACK_STREAM

#define CALL_CAPTURE_STREAM  APP_MCPP_STREAM_INDEX_1
#define CALL_PLAYBACK_STREAM APP_MCPP_STREAM_INDEX_2

#define TX_OUT_CHANNEL_NUM   (1)
#define RX_OUT_CHANNEL_NUM   (1)
#define SPEECH_TX_CH_NUM     (SPEECH_CODEC_CAPTURE_CHANNEL_NUM)

static bool g_mcpp_enable = false;
static APP_MCPP_CONFIG_T *g_mcpp_call_st = NULL;
static uint8_t *cache_pcm_buf = NULL;

static uint8_t *speech_dsp_cfg = NULL;
static uint32_t speech_dsp_cfg_len = 0;
int speech_dsp_set_config(uint8_t *buf, uint32_t len)
{
    if (!g_mcpp_call_st) {
        TRACE(1,"[%s] WARNING: Please phone call...", __func__);
        return 1;
    }

    speech_dsp_cfg = speech_calloc(len, sizeof(uint8_t));
    if (speech_dsp_cfg == NULL) {
        TRACE(0, "%s, calloc error", __func__);
        return 2;
    }
    memcpy(speech_dsp_cfg, buf, len);
    speech_dsp_cfg_len = len;

    return 0;
}

int speech_dsp_clear_config(void)
{
    if (speech_dsp_cfg != NULL && speech_dsp_cfg_len != 0) {
        speech_free(speech_dsp_cfg);
        speech_dsp_cfg = NULL;
        speech_dsp_cfg_len = 0;
    }
    return 0;
}

int speech_dsp_send_cfg_to_dsp(void)
{
    if (speech_dsp_cfg != NULL && speech_dsp_cfg_len != 0) {
        if (g_mcpp_enable) {
            app_mcpp_set_cfg(g_mcpp_call_st, CALL_CAPTURE_STREAM, APP_MCPP_SERVER_CORE_INDEX_1, speech_dsp_cfg, speech_dsp_cfg_len);
        } else {
            TRACE(0, "Speech tuning, no enable mcpp");
        }
        speech_dsp_clear_config();
    }
    return 0;
}

static const APP_MCPP_CONFIG_T app_mcpp_call_cfg = {
    .name = "CALL",
    .stream = {
        {
            .stream_enable = true,
            .server_core = {
#if defined(SPEECH_ALGO_DSP_BTH)
                APP_MCPP_CORE_BTH,
#elif defined(SPEECH_ALGO_DSP_M55)
                APP_MCPP_CORE_M55,
#elif defined(SPEECH_ALGO_DSP_HIFI)
                APP_MCPP_CORE_HIFI,
#elif defined(SPEECH_ALGO_DSP_SENS)
                APP_MCPP_CORE_SENS,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS)
                APP_MCPP_CORE_CP_SUBSYS,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS1)
                APP_MCPP_CORE_CP_SUBSYS1,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS2)
                APP_MCPP_CORE_CP_SUBSYS2,
#endif
            },
            .pcm_info = {
                {
                    .algo_name = "Call_Capture",
                },
            },
            .in_data_mode = {
                DATA_PROCESS_MODE_DEINTERLEAVE,
            },
            .out_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .is_low_priority_task = {
                false,
            },
            .wait_server_process = true,
        },
        {
#ifdef DISABLE_CALL_PLAYBACK_STREAM
            .stream_enable = false,
#else
            .stream_enable = true,
#endif
            .server_core = {
#if defined(SPEECH_ALGO_DSP_BTH)
                APP_MCPP_CORE_BTH,
#elif defined(SPEECH_ALGO_DSP_M55)
                APP_MCPP_CORE_M55,
#elif defined(SPEECH_ALGO_DSP_HIFI)
                APP_MCPP_CORE_HIFI,
#elif defined(SPEECH_ALGO_DSP_SENS)
                APP_MCPP_CORE_SENS,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS)
                APP_MCPP_CORE_CP_SUBSYS,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS1)
                APP_MCPP_CORE_CP_SUBSYS1,
#elif defined(SPEECH_ALGO_DSP_CP_SUBSYS2)
                APP_MCPP_CORE_CP_SUBSYS2,
#endif
            },
            .pcm_info = {
                {
                    .algo_name = "Call_Playback",
                },
            },
            .in_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .out_data_mode = {
                DATA_PROCESS_MODE_NONE,
            },
            .is_low_priority_task = {
                false,
            },
            .wait_server_process = true,
        },
    },
};

int bt_sco_chain_mcpp_enable(bool en)
{
    TRACE(0, "%s, old:%d, new:%d", __func__, g_mcpp_enable, en);
    g_mcpp_enable = en;
    return 0;
}

void bt_sco_chain_mcpp_pre_open(void)
{
    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_pre_open(&app_mcpp_call_cfg);
}

void bt_sco_chain_mcpp_wait_pre_opened(void)
{
    if (!g_mcpp_enable) {
        return;
    }

    app_mcpp_wait_pre_opened(&app_mcpp_call_cfg);
}

int32_t bt_sco_chain_mcpp_capture_open(BT_SCO_CHAIN_MCPP_PCM_INFO_T *pcm_info, uint32_t mode, bool ref_flag)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s] start!", __func__);
    if (g_mcpp_call_st == NULL) {
        g_mcpp_call_st = app_mcpp_create_new_config(&app_mcpp_call_cfg);
    }

    APP_MCPP_STREAM_PCM_INFO_T *cap_pcm_info = &(g_mcpp_call_st->stream[CALL_CAPTURE_STREAM].pcm_info[0]);
    cap_pcm_info->in.sample_rate = pcm_info->sample_rate;
    cap_pcm_info->in.sample_bytes = pcm_info->sample_bytes;
    cap_pcm_info->in.io_frame_len = pcm_info->frame_len;
    cap_pcm_info->in.algo_frame_len = pcm_info->algo_frame_len;
    cap_pcm_info->in.channel_num = pcm_info->channel_num;
    cap_pcm_info->out.channel_num = TX_OUT_CHANNEL_NUM;

    cap_pcm_info->params[SCO_MODE] = mode;

    if (ref_flag) {
        cap_pcm_info->in.channel_num++;
    }

#if defined(SPEECH_BONE_SENSOR)
    cap_pcm_info->in.channel_num++;
#endif

    app_mcpp_open(g_mcpp_call_st, CALL_CAPTURE_STREAM);

    if (cap_pcm_info->in.channel_num != pcm_info->channel_num) {
        cache_pcm_buf = speech_calloc(cap_pcm_info->in.channel_num * cap_pcm_info->in.io_frame_len,
                        cap_pcm_info->in.sample_bytes);
    }

    TRACE(0, "[%s] end!", __func__);

    return 0;
}

int32_t bt_sco_chain_mcpp_playback_open(BT_SCO_CHAIN_MCPP_PCM_INFO_T *pcm_info)
{
    if (!g_mcpp_enable) {
        return 0;
    }

#ifdef DISABLE_CALL_PLAYBACK_STREAM
    TRACE(0, "[%s] Playback stream disabled!", __func__);
    return 0;
#endif

    TRACE(0, "[%s] start!", __func__);
    if (g_mcpp_call_st == NULL) {
        g_mcpp_call_st = app_mcpp_create_new_config(&app_mcpp_call_cfg);
    }

    APP_MCPP_STREAM_PCM_INFO_T *play_pcm_info = &(g_mcpp_call_st->stream[CALL_PLAYBACK_STREAM].pcm_info[0]);

    play_pcm_info->in.sample_rate = pcm_info->sample_rate;
    play_pcm_info->in.sample_bytes = pcm_info->sample_bytes;
    play_pcm_info->in.io_frame_len = pcm_info->frame_len;
    play_pcm_info->in.algo_frame_len = pcm_info->algo_frame_len;
    play_pcm_info->in.channel_num = pcm_info->channel_num;
    play_pcm_info->out.channel_num = RX_OUT_CHANNEL_NUM;

    app_mcpp_open(g_mcpp_call_st, CALL_PLAYBACK_STREAM);
    TRACE(0, "[%s] end!", __func__);

    return 0;
}

int32_t bt_sco_chain_mcpp_capture_close(void)
{
    if (cache_pcm_buf) {
        speech_free(cache_pcm_buf);
        cache_pcm_buf = NULL;
    }

    if (!g_mcpp_enable) {
        return 0;
    }

    TRACE(0, "[%s]", __func__);
    int32_t ramain_stream_num = app_mcpp_close(g_mcpp_call_st, CALL_CAPTURE_STREAM);
    if (ramain_stream_num == 0) {
        g_mcpp_enable = false;
        g_mcpp_call_st = NULL;
        speech_dsp_clear_config();
    }

    return 0;
}

int32_t bt_sco_chain_mcpp_playback_close(void)
{
    if (!g_mcpp_enable) {
        return 0;
    }

#ifdef DISABLE_CALL_PLAYBACK_STREAM
    TRACE(0, "[%s] Playback stream disabled!", __func__);
    return 0;
#endif

    TRACE(0, "[%s]", __func__);
    int32_t ramain_stream_num = app_mcpp_close(g_mcpp_call_st, CALL_PLAYBACK_STREAM);
    if (ramain_stream_num == 0) {
        g_mcpp_enable = false;
        g_mcpp_call_st = NULL;
        speech_dsp_clear_config();
    }

    return 0;
}

int32_t bt_sco_chain_mcpp_capture_process(void *in, void *ref, void *vpu, void *out, int32_t frame_len)
{
    if (!g_mcpp_enable) {
        return 0;
    }

    speech_dsp_send_cfg_to_dsp();

    APP_MCPP_PCM_T pcm_cfg = {0};
    pcm_cfg.out = out;

    if (cache_pcm_buf) {
        pcm_cfg.in = cache_pcm_buf;
        APP_MCPP_STREAM_PCM_INFO_T *pcm_info = &g_mcpp_call_st->stream[CALL_CAPTURE_STREAM].pcm_info[0];
        if (pcm_info->in.sample_bytes == sizeof(int16_t)) {
            int16_t *cache_buf = (int16_t *)cache_pcm_buf;
            int16_t *in_buf = (int16_t *)in;
            for (int i = 0; i < frame_len; i++) {
                int j = 0;
                for (j = 0; j < SPEECH_TX_CH_NUM; j++) {
                    cache_buf[i * pcm_info->in.channel_num + j] = in_buf[i * SPEECH_TX_CH_NUM + j];
                }
                if (ref) {
                    cache_buf[i * pcm_info->in.channel_num + j] = ((int16_t *)ref)[i];
                    j++;
                }
                if (vpu) {
                    cache_buf[i * pcm_info->in.channel_num + j] = ((int16_t *)vpu)[i];
                    j++;
                }
            }
        } else if (pcm_info->in.sample_bytes == sizeof(int32_t)) {
            int32_t *cache_buf = (int32_t *)cache_pcm_buf;
            int32_t *in_buf = (int32_t *)in;
            for (int i = 0; i < frame_len; i++) {
                int j = 0;
                for (j = 0; j < SPEECH_TX_CH_NUM; j++) {
                    cache_buf[i * pcm_info->in.channel_num + j] = in_buf[i * SPEECH_TX_CH_NUM + j];
                }
                if (ref) {
                    cache_buf[i * pcm_info->in.channel_num + j] = ((int32_t *)ref)[i];
                    j++;
                }
                if (vpu) {
                    cache_buf[i * pcm_info->in.channel_num + j] = ((int32_t *)vpu)[i];
                    j++;
                }
            }
        }
    } else {
        pcm_cfg.in = in;
    }

    app_mcpp_process(g_mcpp_call_st, CALL_CAPTURE_STREAM, &pcm_cfg);

    return 0;
}

int32_t bt_sco_chain_mcpp_playback_process(void *in, void *out, int32_t frame_len)
{
    if (!g_mcpp_enable) {
        return 0;
    }

#ifdef DISABLE_CALL_PLAYBACK_STREAM
    return 0;
#endif

    APP_MCPP_PCM_T pcm_cfg = {0};
    pcm_cfg.in = in;
    pcm_cfg.out = out;

    app_mcpp_process(g_mcpp_call_st, CALL_PLAYBACK_STREAM, &pcm_cfg);

    return 0;
}
