/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
 * @brief xxx.
 *
 ****************************************************************************/

/*****************************header include********************************/
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"

#include "usb_audio_app.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define APP_BIS_I2S_CAP_TIMER_MS    500

/************************private type defination****************************/
typedef enum
{
    BT_SVC_LEA_BC_SRC_USB_IDLE = 0,
    BT_SVC_LEA_BC_SRC_USB_STREAM_STARTING,
    BT_SVC_LEA_BC_SRC_USB_STREAM_STARTED,
    BT_SVC_LEA_BC_SRC_USB_STREAM_STOPEING,
    BT_SVC_LEA_BC_SRC_USB_BT_SVC_LEA_BC_SRC_STATE_UNKNOWN,
} BT_SVC_LEA_BC_SRC_USB_STREAM_STATE_T;

typedef struct{
    uint8_t play_mode;
    uint8_t *temp_data_ptr;
    struct USB_AUDIO_PARAM audio_param;
    BT_SVC_LEA_BC_SRC_USB_STREAM_STATE_T stream_state;
    bool to_start;
} usb_input_env_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
static usb_input_env_t usb_input_env = {0};

static void bts_lea_bc_src_usb_timer_handler(void const *param);
osTimerDef (BTS_LEA_BC_SRC_USB_TIMER, bts_lea_bc_src_usb_timer_handler);

static osTimerId bts_lea_bc_src_usb_timer_id = NULL;

static void bts_lea_bc_src_usb_palyback_data_cb(uint8_t *pcm_buf, uint32_t len)
{
    if (usb_input_env.stream_state != BT_SVC_LEA_BC_SRC_USB_STREAM_STARTED)
    {
        LOG_I("%s status error", __func__);
        return;
    }

    uint16_t loop_num;
    int16_t *src_data_ptr = NULL;
    int16_t *pcm_data_ch0 = NULL;
    int16_t *pcm_data_ch1 = NULL;

    pcm_data_ch0  = (int16_t *)pcm_buf;
    pcm_data_ch1 = (int16_t *)usb_input_env.temp_data_ptr;
    // more 1 channel audio data, need mix audio channel
    if ((usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE))
    {
        loop_num = len/usb_input_env.audio_param.playback_ch_num/usb_input_env.audio_param.playback_bits_byte;
        for (int i=0; i<loop_num; ++i)
        {
            pcm_data_ch0[i] = (pcm_data_ch0[2 * i] + pcm_data_ch0[2 * i + 1])/2;
        }
        bt_svc_lea_bc_src_write_pcm_data(0, pcm_buf, len/usb_input_env.audio_param.playback_ch_num);
    }
    else if ((usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV) ||
             (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO) ||
             (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO) )
    {
        loop_num = len/usb_input_env.audio_param.playback_ch_num/usb_input_env.audio_param.playback_bits_byte;
        for (int i=0 ;i<loop_num; ++i)
        {
            src_data_ptr = (int16_t *)pcm_buf;
            pcm_data_ch0[i] = src_data_ptr[2 * i];
            pcm_data_ch1[i]  = src_data_ptr[2 * i +1];
        }
        bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_0,
            pcm_buf, len/usb_input_env.audio_param.playback_ch_num);

        bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_1,
            usb_input_env.temp_data_ptr, len/usb_input_env.audio_param.playback_ch_num);
    }
    else if ((usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO) ||
            (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO))
    {
        bt_svc_lea_bc_src_write_pcm_data(0, pcm_buf, len);
    }
}

static void bts_lea_bc_src_usb_playback_start(void)
{
    usb_audio_get_param(&usb_input_env.audio_param);
    LOG_I("%s:%d, %d, %d, %d",__func__,
        usb_input_env.audio_param.playback_sample_rate,
        usb_input_env.audio_param.playback_ch_num,
        usb_input_env.audio_param.playback_bits_byte,
        usb_input_env.audio_param.playback_frame_size);

    bt_svc_base_buf_syspool_init();

    /// transport start
    bt_svc_lea_bc_src_start_param_t start_param;
    bt_svc_lea_bc_src_stream_param_t stream_param[2] = {0};

    stream_param[0].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_0;
    stream_param[0].bits_depth    = usb_input_env.audio_param.playback_bits_byte*8;
    stream_param[0].sample_rate   = usb_input_env.audio_param.playback_sample_rate;
    stream_param[0].frame_samples = usb_input_env.audio_param.playback_frame_size/usb_input_env.audio_param.playback_ch_num;
    stream_param[1].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_1;
    stream_param[1].bits_depth    = usb_input_env.audio_param.playback_bits_byte*8;
    stream_param[1].sample_rate   = usb_input_env.audio_param.playback_sample_rate;
    stream_param[1].frame_samples = usb_input_env.audio_param.playback_frame_size/usb_input_env.audio_param.playback_ch_num;

    if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_LOCAL;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        usb_input_env.temp_data_ptr = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        usb_input_env.temp_data_ptr = NULL;
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        usb_input_env.temp_data_ptr = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        usb_input_env.temp_data_ptr = NULL;
    }
    else if (usb_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        usb_input_env.temp_data_ptr = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else
    {
        RUNTIME_ASSERT(0, "[%s][%d] unknow mode=%d!", __FUNCTION__,  __LINE__, usb_input_env.play_mode);
    }

    start_param.data_tran_mode = BT_SVC_LEA_BC_SRC_USE_SEND;
    start_param.volume         = TGT_ADC_VOL_LEVEL_15;
    start_param.stream_param   = stream_param;
    start_param.read_data_cb   = NULL;
    start_param.start_cache_cb = NULL;
    bt_svc_lea_bc_src_stream_start(&start_param);
    usb_input_env.stream_state = BT_SVC_LEA_BC_SRC_USB_STREAM_STARTED;
}

static void bts_lea_bc_src_usb_playback_stop(void)
{
    bt_svc_lea_bc_src_stream_stop();
    if (usb_input_env.temp_data_ptr)
    {
        bt_svc_lea_bc_src_buffer_free(usb_input_env.temp_data_ptr);
        usb_input_env.temp_data_ptr = NULL;
    }
    usb_input_env.stream_state = BT_SVC_LEA_BC_SRC_USB_IDLE;
}

static void bts_lea_bc_src_usb_playback_start_cb(void)
{
    LOG_I("%s stream_state:%d to_start:%d", __func__, usb_input_env.stream_state, usb_input_env.to_start);

    usb_input_env.to_start = true;

    if(usb_input_env.stream_state == BT_SVC_LEA_BC_SRC_USB_IDLE)
    {
        osTimerStart(bts_lea_bc_src_usb_timer_id, APP_BIS_I2S_CAP_TIMER_MS);
        usb_input_env.stream_state = BT_SVC_LEA_BC_SRC_USB_STREAM_STARTING;
    }
    
}

static void bts_lea_bc_src_usb_playback_stop_cb(void)
{
    LOG_I("%s stream_state:%d to_start:%d", __func__, usb_input_env.stream_state, usb_input_env.to_start);
    usb_input_env.to_start = false;

    if(usb_input_env.stream_state == BT_SVC_LEA_BC_SRC_USB_STREAM_STARTED)
    {
        osTimerStart(bts_lea_bc_src_usb_timer_id, 10);
        usb_input_env.stream_state = BT_SVC_LEA_BC_SRC_USB_STREAM_STOPEING;
    }

}

static void bts_lea_bc_src_usb_timer_handler(void const *param)
{
    if(usb_input_env.to_start == true)
    {
        bts_lea_bc_src_usb_playback_start();
    }
    else
    {
        bts_lea_bc_src_usb_playback_stop();
    }
}

static void bts_lea_bc_src_usb_playback_vol_change(uint32_t level)
{
    bt_svc_lea_bc_src_set_volume(BT_SVC_LEA_BC_SRC_VOL_ABS, level);
}

static struct USB_AUDIO_SOURCE_EVENT_CALLBACK_T usb_cb_list = {
    .data_recv_cb           = bts_lea_bc_src_usb_palyback_data_cb,
    .data_send_cb           = NULL,
    .data_prep_cb           = NULL,
    .playback_start_cb      = bts_lea_bc_src_usb_playback_start_cb,
    .playback_stop_cb       = bts_lea_bc_src_usb_playback_stop_cb,
    .capture_start_cb       = NULL,
    .capture_stop_cb        = NULL,
    .playback_vol_change_cb = bts_lea_bc_src_usb_playback_vol_change,
};

static int bts_lea_bc_src_input_usb_src_stream(bool operate)
{
    if (operate)
    {
        usb_audio_app(true);
    }
    else
    {
        usb_audio_app(false);
    }

    return BT_SVC_ERROR_NO;
}


static int bts_lea_bc_src_input_usb_src_open(uint8_t mode)
{
    LOG_I("%s",__func__);
    if (mode >= BT_SVC_LEA_BC_SRC_PLAY_UNKONW)
    {
        usb_input_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    }
    else
    {
        usb_input_env.play_mode = mode;
    }

    if(usb_input_env.stream_state != BT_SVC_LEA_BC_SRC_USB_IDLE)
    {
        LOG_I("%s stream_state:%d", __func__, usb_input_env.stream_state);
        usb_input_env.stream_state = BT_SVC_LEA_BC_SRC_USB_IDLE;
    }

    if(bts_lea_bc_src_usb_timer_id == NULL)
    {
        bts_lea_bc_src_usb_timer_id = osTimerCreate(osTimer(BTS_LEA_BC_SRC_USB_TIMER), osTimerOnce, NULL);
        if(bts_lea_bc_src_usb_timer_id == NULL)
        {
            LOG_E("%s timer err",__func__);
            return BT_SVC_ERROR_INS_RESOURCES;
        }
    }

    bts_lea_bc_src_input_usb_src_stream(false);

    usb_audio_get_param(&usb_input_env.audio_param);
    usb_audio_source_config_init(&usb_cb_list);

    LOG_I("%s:%d, %d, %d, %d",__func__,
        usb_input_env.audio_param.playback_sample_rate,
        usb_input_env.audio_param.playback_ch_num,
        usb_input_env.audio_param.playback_bits_byte,
        usb_input_env.audio_param.playback_frame_size);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_input_usb_src_close()
{
    if(usb_input_env.stream_state == BT_SVC_LEA_BC_SRC_USB_STREAM_STARTING)
    {
        osTimerStop(bts_lea_bc_src_usb_timer_id);
    }

    osTimerDelete(bts_lea_bc_src_usb_timer_id);
    bts_lea_bc_src_usb_timer_id = NULL;

    usb_audio_source_config_init(NULL);
    memset(&usb_input_env, 0, sizeof(usb_input_env));

    return BT_SVC_ERROR_NO;
}


int bts_lea_bc_src_input_usb_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("%s",__func__);
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open       = bts_lea_bc_src_input_usb_src_open;
    func->close      = bts_lea_bc_src_input_usb_src_close;
    func->stream_set = bts_lea_bc_src_input_usb_src_stream;

    return BT_SVC_ERROR_NO;
}

#else
int bts_lea_bc_src_input_usb_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("usb input unsupport");
    return BT_SVC_ERROR_UNSUPPORT;
}
#endif


