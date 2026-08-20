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
#include "hal_trace.h"
#include "plat_types.h"
#include "app_voice_assist_bes_local_kws.h"
#include "app_anc_assist.h"

#define KWS_FRAME_LEN           (120)
#define KWS_TX_SAMPLE_RATE      (16000)

POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"bes_local_kws";

POSSIBLY_UNUSED static voice_assist_bes_local_kws_res_t kws_res;

POSSIBLY_UNUSED static uint32_t g_talk_ch = 0;
POSSIBLY_UNUSED static uint32_t g_mic_index_buf[1];

#ifdef VOICE_ASSIST_BES_LOCAL_KWS_DSP_ENABLED
#include <string.h>
#include "custom_allocator.h"
#include "speech_memory.h"
#include "speech_ssat.h"
#include "nn_speech_wakeup.h"
#ifdef NN_KWS_EN
#include "nn_kws_model_beco_en.h"
#else
#ifdef USE_BECO_NN
#include "nn_kws_model_beco_cn.h"
#else
#include "nn_kws_model_cmsis_cn.h"
#endif
#endif

#ifdef NN_VPR
#define HEAP_BUFF_SIZE       (1024 * 350)
#else
#define HEAP_BUFF_SIZE       (1024 * 150)
#endif
#include "ext_heap.h"

static SpeechNNWakeupState *nn_kws_st = NULL;

static int16_t kws_pcm_buf[KWS_FRAME_LEN];
static uint32_t kws_pcm_cnt = 0;

int32_t voice_assist_bes_local_kws_open(void)
{
    TRACE(1, "[%s] ...", __func__);

    float nn_kws_thres = 0.8;

    kws_pcm_cnt = 0;
    kws_res.kws_ret = 0;
    kws_res.kws_cnt = 0;

    ext_heap_init();

    SpeechNNModelParams model_params;
    model_params.weight_data = (unsigned char *)speech_nn_kws_weight_datas;
    model_params.scale_data = (unsigned char *)speech_nn_kws_scale_datas;
    model_params.quant_params_data = (unsigned char *)speech_nn_kws_quant_params_datas;
    model_params.weight_data_len = sizeof(speech_nn_kws_weight_datas);
    model_params.scale_data_len = sizeof(speech_nn_kws_scale_datas);
    model_params.quant_params_data_len = sizeof(speech_nn_kws_quant_params_datas);
    model_params.out_dim = NN_KWS_OUT_DIM;

    nn_kws_st = speech_wakeup_create(
        &model_params,
        KWS_TX_SAMPLE_RATE,
        KWS_FRAME_LEN,
        nn_kws_thres,
        &ext_allocator
    );

    ASSERT(nn_kws_st != NULL, "[%s] speech_wakeup_create failed", __func__);

    return 0;
}

int32_t voice_assist_bes_local_kws_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    if (nn_kws_st != NULL) {
        speech_wakeup_destroy(nn_kws_st);
        nn_kws_st = NULL;
    }

    ext_heap_deinit();

    kws_pcm_cnt = 0;

    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_bes_local_kws_get_mic_cfg(void)
{
    anc_assist_user_mic_cfg_t kws_mic_cfg;

    kws_mic_cfg.fs = KWS_TX_SAMPLE_RATE;

    return kws_mic_cfg;
}

int32_t voice_assist_bes_local_kws_get_freq(void)
{
    TRACE(1, "[%s] ...", __func__);
    return 18;
}

int32_t voice_assist_bes_local_kws_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);

    return 0;
}

int32_t voice_assist_bes_local_kws_process(anc_assist_frame_data_t *process_frame_data)
{
    int loop_cnt = 1;
    uint32_t talk_mic_buf_index;

    uint32_t* mic_cfg = voice_assist_get_user_mic_cfg(user_name);
    memcpy(g_mic_index_buf, mic_cfg, sizeof(g_mic_index_buf));
    g_talk_ch = g_mic_index_buf[0];

    ASSERT(((process_frame_data->frame_len % 120) == 0), "[%d] the 120 data_len is error ", process_frame_data->frame_len);
    loop_cnt = process_frame_data->frame_len / 120;
    app_anc_assist_get_mic_buf_index(g_talk_ch, &talk_mic_buf_index);

    if (nn_kws_st == NULL) {
        return 0;
    }

    float *mic_in = process_frame_data->adc_ch_buf[talk_mic_buf_index];

    for (int i = 0; i < loop_cnt; i++) {
        for (int j = 0; j < 120; j++) {
            kws_pcm_buf[j] = speech_ssat_int16((int32_t)(mic_in[i * 120 + j]));
        }
        int32_t kws_ret = speech_wakeup_process(nn_kws_st, kws_pcm_buf, KWS_FRAME_LEN);
        if (kws_ret) {
            kws_res.kws_ret = kws_ret;
            kws_res.kws_cnt++;
            TRACE(2, "[%s] KWS ret: %d, cnt: %d", __func__, kws_ret, kws_res.kws_cnt);
            anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&kws_res, sizeof(kws_res), 0);
        }
    }

    return 0;
}

int32_t voice_assist_bes_local_kws_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(3, "[%s] ctrl: %d, len: %d", __func__, ctrl, ptr_len);

    return 0;
}

int32_t voice_assist_bes_local_kws_reset(void)
{
    TRACE(0, "[%s] reset...", __func__);

    if (nn_kws_st != NULL) {
        speech_wakeup_reset(nn_kws_st);
    }
    kws_pcm_cnt = 0;

    return 0;
}

static const voice_assist_algo_callback_t voice_assist_bes_local_kws_dsp = {
    .open           = voice_assist_bes_local_kws_open,
    .close          = voice_assist_bes_local_kws_close,
    .get_cfg        = voice_assist_bes_local_kws_get_mic_cfg,
    .get_freq       = voice_assist_bes_local_kws_get_freq,
    .set_mode       = voice_assist_bes_local_kws_set_mode,
    .cap_process    = voice_assist_bes_local_kws_process,
    .ctrl           = voice_assist_bes_local_kws_ctrl,
    .reset          = voice_assist_bes_local_kws_reset,
};

voice_assist_user_register_cfg voice_assist_bes_local_kws_cfg = {
    .assist_algo_dsp = &voice_assist_bes_local_kws_dsp,
};

int32_t app_voice_assist_bes_local_kws_dsp_init(void)
{
    TRACE(0,"[%s] user_index = %d", __func__, user_index);
    app_voice_assist_dsp_register(&user_index, user_name, &voice_assist_bes_local_kws_cfg);

    return 0;
}
#endif

#ifdef VOICE_ASSIST_BES_LOCAL_KWS_STREAM_ENABLED
#include <string.h>
#include "app_utils.h"
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "app_anc_assist_tws_sync.h"

voice_assist_bes_local_kws_msg_t dsp_kws_core_msg;

static int32_t voice_assist_bes_local_kws_result_callback(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    memcpy(&kws_res, buf, sizeof(voice_assist_bes_local_kws_res_t));
    TRACE(0,"[%s] KWS detected, ret = %d, cnt = %d", __func__, kws_res.kws_ret, kws_res.kws_cnt);

    return 0;
}

static int32_t voice_assist_bes_local_kws_sync_info(void *buf, uint32_t len, uint32_t sub_cmd)
{
    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_bes_local_kws_get_mic_cfg_dsp(void)
{
    uint32_t kws_mic_map = 0;
    anc_assist_user_mic_cfg_t kws_mic_cfg;
    kws_mic_map |= g_talk_ch;

    kws_mic_cfg.mic_ch_map = kws_mic_map;
    kws_mic_cfg.fs = KWS_TX_SAMPLE_RATE;

    return kws_mic_cfg;
}

static int32_t voice_assist_bes_local_kws_get_spk_ch(void)
{
    uint32_t anc_spk_ch = 0;

    return anc_spk_ch;
}

int32_t app_voice_assist_bes_local_kws_open(void)
{
    TRACE(0, "[%s] open", __func__);
    app_anc_assist_open(user_index);

    return 0;
}

int32_t app_voice_assist_bes_local_kws_close(void)
{
    TRACE(0, "[%s] close", __func__);
    app_anc_assist_close(user_index);

    return 0;
}

int32_t app_voice_assist_bes_local_kws_reset(void)
{
    TRACE(0, "[%s] reset", __func__);

    return 0;
}

voice_assist_stream_callback_t voice_assist_bes_local_kws_stream = {
    .get_mic_cfg        = voice_assist_bes_local_kws_get_mic_cfg_dsp,
    .get_spk_ch_map     = voice_assist_bes_local_kws_get_spk_ch,
    .result_handler     = voice_assist_bes_local_kws_result_callback,
    .sync_info          = voice_assist_bes_local_kws_sync_info,
};

voice_assist_user_register_cfg voice_assist_bes_local_kws_stream_cfg = {
    .voice_assist_callback = &voice_assist_bes_local_kws_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = BES_LOCAL_KWS_SRV_CORE,
};

int32_t app_voice_assist_bes_local_kws_stream_init(void)
{
    g_talk_ch = ANC_TALK_MIC_CH_L;
    g_mic_index_buf[0] = g_talk_ch;

    TRACE(0, "[%s].. cli core = %d srv core = %d", __func__,
          voice_assist_bes_local_kws_stream_cfg.user_cli_core,
          voice_assist_bes_local_kws_stream_cfg.user_srv_core);

    user_index = app_voice_assist_stream_register(user_name, &voice_assist_bes_local_kws_stream_cfg, (uint8_t *)&dsp_kws_core_msg, g_mic_index_buf);

    return 0;
}
#endif
