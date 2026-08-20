/**
 * @file bt_svc_lea_bc_sourcespond_linein_input.c
 * @author BES CD team
 * @version 0.1
 * @date 2023-01-07
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */

/*****************************header include********************************/
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "hal_aud.h"

#include "audioflinger.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define LINEIN_CAP_SAMPRATE    AUD_SAMPRATE_48000
#define LINEIN_CAP_BITS        AUD_BITS_16
#define LINEIN_CAP_DURATION_MS 10
#define LINEIN_CAP_FRAME_SIZE  (LINEIN_CAP_SAMPRATE * LINEIN_CAP_CHAN_NUM * \
                                LINEIN_CAP_BITS / 8 * LINEIN_CAP_DURATION_MS/1000)

/************************private type defination****************************/
typedef struct{
    uint8_t play_mode;
    uint8_t *af_buffer;
    uint8_t *temp_buffer;
}linein_input_env_t;
/**********************private function declaration*************************/

/************************private variable defination************************/
static linein_input_env_t linein_input_env = {0};

static uint32_t bts_lea_bc_src_capture_data_handler(uint8_t *buf, uint32_t len)
{
    uint16_t loop_num = len/(LINEIN_CAP_BITS/8)/2;

    if ((linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO) ||
        (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE) ||
        (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO))
    {
        bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_0, buf, len);
    }
    else if ((linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV) ||
             (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO) ||
             (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO))
    {
        for (int i=0 ;i<loop_num; ++i)
        {
            linein_input_env.temp_buffer[i*2] = buf[i*4+2];
            linein_input_env.temp_buffer[i*2+1] = buf[i*4+3];
            buf[i*2] = buf[i*4];
            buf[i*2+1] = buf[i*4+1];
        }
        bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_0, buf, len/2);
        bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_1, linein_input_env.temp_buffer, len/2);
    }

    LOG_D("%s write len:%d",__func__, len);
    return 0;
}

static void bts_lea_bc_src_af_player_start(uint8_t device_id, uint32_t context_type)
{
    struct AF_STREAM_CONFIG_T stream_cfg;

    bt_svc_base_buf_syspool_init();

    /// transport start
    bt_svc_lea_bc_src_start_param_t start_param = {0};
    bt_svc_lea_bc_src_stream_param_t stream_param[2] = {0};

    stream_param[0].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_0;
    stream_param[0].bits_depth    = LINEIN_CAP_BITS;
    stream_param[0].sample_rate   = LINEIN_CAP_SAMPRATE;
    stream_param[0].frame_samples = stream_param[0].sample_rate * (stream_param[0].bits_depth/8) *\
                                    LINEIN_CAP_DURATION_MS/1000;
    stream_param[1].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_1;
    stream_param[1].bits_depth    = LINEIN_CAP_BITS;
    stream_param[1].sample_rate   = LINEIN_CAP_SAMPRATE;
    stream_param[1].frame_samples = stream_param[0].sample_rate * (stream_param[0].bits_depth/8) *\
                                    LINEIN_CAP_DURATION_MS/1000;

    if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_LOCAL;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        linein_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        linein_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
    }
    else if (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        linein_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
    }
    else
    {
        RUNTIME_ASSERT(0, "[%s][%d] unknow mode=%d!", __FUNCTION__,  __LINE__, linein_input_env.play_mode);
    }

    start_param.data_tran_mode = BT_SVC_LEA_BC_SRC_USE_SEND;
    start_param.volume         = TGT_ADC_VOL_LEVEL_15;
    start_param.stream_param   = stream_param;
    start_param.read_data_cb   = NULL;
    bt_svc_lea_bc_src_stream_start(&start_param);

    // create the audio flinger cap stream
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    if ((linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (linein_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE))
    {
        stream_cfg.channel_num  = AUD_CHANNEL_NUM_1;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)AUD_CHANNEL_MAP_CH0;
    }
    else
    {
        stream_cfg.channel_num  = AUD_CHANNEL_NUM_2;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1);
    }
    stream_cfg.bits         = LINEIN_CAP_BITS;
    stream_cfg.io_path      = AUD_INPUT_PATH_LINEIN;

    stream_cfg.device       = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.sample_rate  = LINEIN_CAP_SAMPRATE;
    stream_cfg.vol          = TGT_ADC_VOL_LEVEL_15;//!< default gain for capture
    stream_cfg.data_size    = stream_cfg.sample_rate * stream_cfg.channel_num * \
                              (stream_cfg.bits/8) * LINEIN_CAP_DURATION_MS/1000*2;

    stream_cfg.handler  = bts_lea_bc_src_capture_data_handler;
    linein_input_env.af_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_cfg.data_size);
    stream_cfg.data_ptr = linein_input_env.af_buffer;
    af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, 0);
    af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
    af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
}

static void bts_lea_bc_src_af_player_stop(uint8_t device_id, uint32_t context_type)
{
    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    bt_svc_lea_bc_src_stream_stop();

    if (linein_input_env.af_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(linein_input_env.af_buffer);
        linein_input_env.af_buffer = NULL;
    }

    if (linein_input_env.temp_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(linein_input_env.temp_buffer);
        linein_input_env.temp_buffer = NULL;
    }
}

static int bts_lea_bc_src_af_src_open(uint8_t mode)
{
    if (mode >= BT_SVC_LEA_BC_SRC_PLAY_UNKONW)
    {
        linein_input_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    }
    else
    {
        linein_input_env.play_mode = mode;
    }

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_af_src_close()
{
    linein_input_env.play_mode = 0;

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_af_src_stream(bool operate)
{
    if (operate)
    {
        bt_svc_lea_bc_src_media_player_play(bts_lea_bc_src_af_player_start,
            bts_lea_bc_src_af_player_stop);
    }
    else
    {
        bt_svc_lea_bc_src_media_player_stop();
    }

    return BT_SVC_ERROR_NO;
}

int bts_lea_bc_src_input_af_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open       = bts_lea_bc_src_af_src_open;
    func->close      = bts_lea_bc_src_af_src_close;
    func->stream_set = bts_lea_bc_src_af_src_stream;

    return BT_SVC_ERROR_NO;
}

#else
int bts_lea_bc_src_input_af_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("af input unsupport");
    return BT_SVC_ERROR_UNSUPPORT;
}

#endif
