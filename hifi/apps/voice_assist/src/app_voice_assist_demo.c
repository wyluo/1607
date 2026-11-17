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
#include <string.h>
#include "hal_trace.h"
#include "plat_types.h"
#include "app_voice_assist_demo.h"
#include "app_anc_assist_comm.h"
#include "anc_assist_dsp.h"

#define DATA_SIZE 10
POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"demo";

POSSIBLY_UNUSED static int32_t array[DATA_SIZE];
POSSIBLY_UNUSED static voice_assist_demo_res_t demo_res;

POSSIBLY_UNUSED static uint32_t g_ff_ch = 0;
POSSIBLY_UNUSED static uint32_t g_talk_ch = 0;
POSSIBLY_UNUSED static uint32_t g_mic_index_buf[2];

voice_assist_demo_msg_t *demo_data;

int32_t voice_assist_demo_open(void)
{
    TRACE(1, "[%s] ...", __func__);
    //TRACE(2, "[%s] %s", __func__, anc_assist_get_version());
    demo_data = (voice_assist_demo_msg_t *)voice_assist_get_user_ptr(user_name);
    ASSERT(demo_data != NULL, "[%s] demo_data is NULL", __func__);
    memcpy((uint8_t *)array, demo_data->data, sizeof(int32_t) * DATA_SIZE);

    // TRACE(0,"[%s] array: %p",__func__, array);
    TRACE(0, "[%s] array:: %d", __func__, array[4]);

    //create your algorithm
    //create

    return 0;
}

int32_t voice_assist_demo_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    //destroy your algorithm
    //destroy

    return 0;
}

static anc_assist_user_mic_cfg_t voice_assist_demo_get_mic_cfg(void)
{
    // uint32_t anc_mic_map = 0;
    anc_assist_user_mic_cfg_t demo_mic_cfg;
    // anc_mic_map |= ANC_FF_MIC_CH_L | ANC_TALK_MIC_CH_L;

    // demo_mic_cfg.mic_ch_map = anc_mic_map;
    demo_mic_cfg.fs = 16000;
   // TRACE(0, "[%s] ANC_ASSIST_USER_DEMO", __func__);

    return demo_mic_cfg;
}

int32_t voice_assist_demo_get_freq(void)
{
    TRACE(1, "[%s] ...", __func__);
    //calculation the freq
    return 12;
}

int voice_assist_demo_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);

    return 0;
}

int32_t voice_assist_demo_process(anc_assist_frame_data_t *process_frame_data)
{
    int loop_cnt = 1;
    uint32_t  ff_mic_buf_index;
    uint32_t  talk_mic_buf_index;

    uint32_t* mic_cfg = voice_assist_get_user_mic_cfg(user_name);
    memcpy(g_mic_index_buf, mic_cfg, sizeof(g_mic_index_buf));
    g_ff_ch = g_mic_index_buf[0];
    g_talk_ch = g_mic_index_buf[1];

    ASSERT(((process_frame_data->frame_len % 120) == 0), "[%s] the 120 data_len is error ", __func__);
    loop_cnt = process_frame_data->frame_len / 120;
    app_anc_assist_get_mic_buf_index(g_ff_ch, &ff_mic_buf_index);
    app_anc_assist_get_mic_buf_index(g_talk_ch, &talk_mic_buf_index);
    for (int i = 0; i < loop_cnt; i++) {
        //process
        demo_res.mic_power = (uint32_t)(process_frame_data->adc_ch_buf[ff_mic_buf_index][0] + process_frame_data->adc_ch_buf[talk_mic_buf_index][0]);

        //return result
        static uint32_t k = 0;
        if (k++ >= 1000) {
            k = 0;
            TRACE(0,"[%s] mic power is %d user_index = %d", __func__, demo_res.mic_power, user_index);
            anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&demo_res, sizeof(demo_res), 0);
        }
    }

    return 0;
}

int32_t voice_assist_demo_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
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

int32_t voice_assist_demo_reset(void)
{
    TRACE(0, "[%s] voice_assist_demo_dsp reset open...", __func__);

    // reset


    return 0;
}


static const voice_assist_algo_callback_t voice_assist_demo_dsp = {
    .open           = voice_assist_demo_open,
    .close          = voice_assist_demo_close,
    .get_cfg        = voice_assist_demo_get_mic_cfg,
    .get_freq       = voice_assist_demo_get_freq,
    .set_mode       = voice_assist_demo_set_mode,
    .cap_process    = voice_assist_demo_process,
    .ctrl           = voice_assist_demo_ctrl,
    .reset          = voice_assist_demo_reset,
};

voice_assist_user_register_cfg voice_assist_demo_cfg = {
    .assist_algo_dsp = &voice_assist_demo_dsp,
};

int32_t app_voice_assist_demo_dsp_init(void)
{
    TRACE(0,"[%s] user_index = %d", __func__, user_index);
    app_voice_assist_dsp_register(&user_index, user_name , &voice_assist_demo_cfg);

    return 0;
}
