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
#include "app_voice_assist_demo_ap.h"
#include "app_anc_assist.h"
#include "cmsis_os.h"

#define DATA_SIZE 10
POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"demo_ap";

POSSIBLY_UNUSED static int32_t array[DATA_SIZE];
POSSIBLY_UNUSED static voice_assist_demo_ap_res_t demo_ap_res;

#define DEMO_TEST_SYNC_CLOSE

#ifdef VOICE_ASSIST_DEMO_AP_DSP_ENABLED
#include <string.h>
#include "anc_assist_anc.h"

voice_assist_demo_ap_msg_t *demo_ap_data;

POSSIBLY_UNUSED static uint32_t g_ff_ch = 0;
POSSIBLY_UNUSED static uint32_t g_fb_ch = 0;
POSSIBLY_UNUSED static uint32_t g_talk_ch = 0;
POSSIBLY_UNUSED static uint32_t g_ref_ch = 0;
static uint32_t g_mic_index_buf[4];

int32_t voice_assist_demo_ap_open()
{
    TRACE(1, "[%s] ...", __func__);
    //TRACE(2, "[%s] %s", __func__, anc_assist_get_version());
    demo_ap_data = (voice_assist_demo_ap_msg_t *)voice_assist_get_user_ptr(user_name);
    ASSERT(demo_ap_data != NULL, "[%s] demo_ap_data is NULL", __func__);
    memcpy((uint8_t *)array, demo_ap_data->data, sizeof(int32_t) * DATA_SIZE);

    // TRACE(0,"[%s] array: %p",__func__, array);
    TRACE(0, "[%s] array:: %d", __func__, array[4]);

    //create your algorithm
    //create

    return 0;
}

int32_t voice_assist_demo_ap_close(void)
{
    TRACE(1, "[%s] ...", __func__);

#ifdef DEMO_TEST_SYNC_CLOSE
    osDelay(1000);
#endif
    //destroy your algorithm
    //destroy

    return 0;
}

int32_t voice_assist_demo_ap_get_freq(void)
{
    TRACE(1, "[%s] ...", __func__);
    //calculation the freq
    return 12;
}

int voice_assist_demo_ap_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);

    return 0;
}

int32_t voice_assist_demo_ap_process(anc_assist_frame_data_t *process_frame_data)
{
    int loop_cnt = 1;
    uint32_t  ff_mic_buf_index;
    uint32_t  fb_mic_buf_index;
    uint32_t* mic_cfg = voice_assist_get_user_mic_cfg(user_name);

    memcpy(g_mic_index_buf, mic_cfg, sizeof(g_mic_index_buf));
    g_ff_ch = g_mic_index_buf[0];
    g_fb_ch = g_mic_index_buf[1];

    ASSERT(((process_frame_data->frame_len % 120) == 0), "[%s] the 120 data_len is error ", __func__);
    loop_cnt = process_frame_data->frame_len / 120;
    app_anc_assist_get_mic_buf_index(g_ff_ch, &ff_mic_buf_index);
    app_anc_assist_get_mic_buf_index(g_fb_ch, &fb_mic_buf_index);
    for (int i = 0; i < loop_cnt; i++) {
        //process
        demo_ap_res.mic_power = (uint32_t)(process_frame_data->adc_ch_buf[ff_mic_buf_index][0] + process_frame_data->adc_ch_buf[fb_mic_buf_index][0]);

        //return result
        static uint32_t k = 0;
        if (k++ >= 1000) {
            k = 0;
            TRACE(0,"[%s] mic power is %d user_index = %d", __func__, demo_ap_res.mic_power, user_index);
            anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&demo_ap_res, sizeof(demo_ap_res), 0);
        }
    }

    return 0;
}

int32_t voice_assist_demo_ap_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(3, "[%s] ctrl: %d, len: %d", __func__, ctrl, ptr_len);
    switch (ctrl) {
        case 1:
            // CASE1
            break;

        case 2:
           // CASE2
            break;

        default:
            ASSERT(0, "[%s] ctrl (%d) is invalid", __func__, ctrl);
            break;
    }
    return 0;
}

int32_t voice_assist_demo_ap_reset(void)
{
    TRACE(0, "[%s] voice_assist_demo_ap_dsp reset open...", __func__);

    // reset


    return 0;
}


static const voice_assist_algo_callback_t voice_assist_demo_ap_dsp = {
    .open           = voice_assist_demo_ap_open,
    .close          = voice_assist_demo_ap_close,
    .get_freq       = voice_assist_demo_ap_get_freq,
    .set_mode       = voice_assist_demo_ap_set_mode,
    .cap_process    = voice_assist_demo_ap_process,
    .ctrl           = voice_assist_demo_ap_ctrl,
    .reset          = voice_assist_demo_ap_reset,
};

voice_assist_user_register_cfg voice_assist_demo_ap_cfg = {
    // .voice_assist_callback = &voice_assist_custom_leak_detect_stream,
    .assist_algo_dsp = &voice_assist_demo_ap_dsp,
};

int32_t app_voice_assist_demo_ap_dsp_init(void)
{
    TRACE(0,"[%s] user_index = %d", __func__, user_index);
    app_voice_assist_dsp_register(&user_index, user_name , &voice_assist_demo_ap_cfg);

    return 0;
}
#endif

#ifdef VOICE_ASSIST_DEMO_AP_STREAM_ENABLED
#include <string.h>
#include "app_utils.h"
#include "cmsis_os.h"
#include "tgt_hardware.h"
#include "anc_assist_anc.h"

voice_assist_demo_ap_msg_t dsp_demo_ap_core_msg;

static int32_t voice_assist_demo_ap_result_callback(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    memcpy(&demo_ap_res, buf, sizeof(voice_assist_demo_ap_res_t));
    TRACE(0,"[%s] mic power is %d", __func__, demo_ap_res.mic_power);

    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_demo_ap_get_mic_cfg(void)
{
    anc_assist_user_mic_cfg_t demo_ap_mic_cfg;

    demo_ap_mic_cfg.fs = 16000;
    demo_ap_mic_cfg.mic_ch_map = g_ff_ch | g_fb_ch | g_talk_ch | g_ref_ch;
    // TRACE(0, "[%s] ANC_ASSIST_USER_DEMO_AP", __func__);

    return demo_ap_mic_cfg;
}

static int32_t voice_assist_demo_ap_get_spk_ch(void)
{
    uint32_t anc_spk_ch = 0;

    return anc_spk_ch;
}

int32_t app_voice_assist_demo_ap_open(void)
{
    TRACE(0, "[%s] open", __func__);
    app_anc_assist_open(user_index);

    return 0;
}

int32_t app_voice_assist_demo_ap_close(void)
{
    TRACE(0, "[%s] close", __func__);
#ifdef DEMO_TEST_SYNC_CLOSE
    app_anc_assist_close_ex(user_index, ANC_ASSIST_SYNC, 2000);
#else
    app_anc_assist_close(user_index);
#endif

    return 0;
}

int32_t app_voice_assist_demo_ap_reset(void)
{
    TRACE(0, "[%s] ctrl", __func__);

    return 0;
}

voice_assist_stream_callback_t voice_assist_demo_ap_stream = {
    .get_mic_cfg     = voice_assist_demo_ap_get_mic_cfg,
    .get_spk_ch_map     = voice_assist_demo_ap_get_spk_ch,
    .result_handler     = voice_assist_demo_ap_result_callback,
};

voice_assist_user_register_cfg voice_assist_demo_ap_stream_cfg = {
    .voice_assist_callback = &voice_assist_demo_ap_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = DEMO_AP_SRV_CORE,
};

int32_t app_voice_assist_demo_ap_stream_init(void)
{
#ifdef CPU_TO_DEV_ADDR_REMAP
    dsp_demo_ap_core_msg.data = (uint8_t *)addr_remap_cpu_to_dev((uint32_t)array);
#else
    dsp_demo_ap_core_msg.data = (uint8_t *)array;
#endif
    g_ff_ch = ANC_FF_MIC_CH_L;
    g_fb_ch = ANC_FB_MIC_CH_L;
    g_talk_ch = ANC_TALK_MIC_CH_L;
    g_ref_ch = ANC_REF_MIC_CH_L;
    g_mic_index_buf[0] = g_ff_ch;
    g_mic_index_buf[1] = g_fb_ch;
    g_mic_index_buf[2] = g_talk_ch;
    g_mic_index_buf[3] = g_ref_ch;
    user_index = app_voice_assist_stream_register(user_name, &voice_assist_demo_ap_stream_cfg, (uint8_t *)&dsp_demo_ap_core_msg, g_mic_index_buf);

    return 0;
}
#endif
