/**
 * @file app_bis_transpond_wifi_input.c
 * @author BES CD team
 * @version 0.1
 * @date 2024-04-15
 *
 * @copyright Copyright (c) 2015-2024 BES Technic.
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
#include "app_audio_route_manager.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service.h"
#include "bthost_logger.h"

#ifdef BT_SVC_LEA_BC_SRC_INPUT_WIFI
/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/
typedef struct bt_svc_lea_bc_src_wifi_audio_ctx
{
    uint8_t play_mode;
    uint8_t bytes_depth;
    uint8_t num_channels;
    uint8_t receive_data_num;
    uint32_t sample_rate;
    uint32_t frame_samples;
    uint8_t *temp_buffer;
    app_audio_arm_stream_read_callback read_data_cb;
} bt_svc_lea_bc_src_wifi_env_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_svc_lea_bc_src_wifi_env_t input_wifi_env = {0};

static uint32_t bts_lea_bc_src_wifi_read_data_handler(uint8_t stream_lid, uint8_t *data, uint16_t data_len)
{
    uint16_t loop_num = 0;
    int16_t *src_data_ptr = NULL;
    int16_t *dest_data_ptr = NULL;
    uint32_t read_data_size = 0;

    if (input_wifi_env.read_data_cb)
    {
        if (input_wifi_env.temp_buffer)
        {
            read_data_size = input_wifi_env.read_data_cb(input_wifi_env.temp_buffer, input_wifi_env.frame_samples);
        }
        else
        {
            read_data_size = input_wifi_env.read_data_cb(data, input_wifi_env.frame_samples);
        }
    }

    if ((!input_wifi_env.num_channels) || (!input_wifi_env.bytes_depth))
    {
        return 0;
    }

    if ((!read_data_size) ||
        (input_wifi_env.num_channels < 2))
    {
        return read_data_size;
    }

    loop_num      = read_data_size/input_wifi_env.num_channels/input_wifi_env.bytes_depth;

    src_data_ptr  = (int16_t *)input_wifi_env.temp_buffer;
    dest_data_ptr = (int16_t *)data;
    // BT_SVC_LEA_BC_SRC_PLAY_MONO: audio two channel mix
    if ((input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE))
    {
        for (int i=0; i<loop_num; ++i)
        {
            dest_data_ptr[i] = (src_data_ptr[2 * i] + src_data_ptr[2 * i + 1])/2;
        }
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV:
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO: Separate two audio channels into two streams
    else if ((input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV) ||
             (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO) ||
             (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO))
    {
        if (stream_lid == BT_SVC_LEA_BC_SRC_STREAM_0)
        {
            for (int i=0 ;i<loop_num; ++i)
            {
                dest_data_ptr[i] = src_data_ptr[2 * i];
                src_data_ptr[i] = src_data_ptr[2 * i +1];
            }
            bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_1, input_wifi_env.temp_buffer, read_data_size/input_wifi_env.num_channels);
        }
        else
        {
            for (int i=0 ;i<loop_num; ++i)
            {
                dest_data_ptr[i] = src_data_ptr[2 * i +1];
                src_data_ptr[i] = src_data_ptr[2 * i];
            }
            bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_0, input_wifi_env.temp_buffer, read_data_size/input_wifi_env.num_channels);
        }
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO: Two channels in one stream
    else if ((input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO) ||
            (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO))
    {
        return read_data_size;
    }

    return read_data_size/input_wifi_env.num_channels;
}

static void bts_lea_bc_src_wifi_src_output_start_handler(uint32_t sample_rate, uint8_t bits_depth,
                uint8_t num_channels, uint32_t frame_samples, uint8_t vol)
{
    bt_svc_lea_bc_src_start_param_t start_param;
    bt_svc_lea_bc_src_stream_param_t stream_param[2] = {0};

    input_wifi_env.receive_data_num = 0;
    input_wifi_env.bytes_depth   = bits_depth/8;
    input_wifi_env.num_channels  = num_channels;
    input_wifi_env.sample_rate   = sample_rate;
    input_wifi_env.frame_samples = frame_samples;

    stream_param[0].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_0;
    stream_param[0].bits_depth    = bits_depth;
    stream_param[0].sample_rate   = sample_rate;
    stream_param[0].frame_samples = frame_samples/num_channels;
    stream_param[1].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_1;
    stream_param[1].bits_depth    = bits_depth;
    stream_param[1].sample_rate   = sample_rate;
    stream_param[1].frame_samples = frame_samples/num_channels;

    if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        input_wifi_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_LOCAL;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        input_wifi_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        input_wifi_env.temp_buffer   = NULL;
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        input_wifi_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        input_wifi_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        input_wifi_env.temp_buffer   = NULL;
    }
    else if (input_wifi_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        input_wifi_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else
    {
        RUNTIME_ASSERT(0, "[%s][%d] unknow mode=%d!", __FUNCTION__,  __LINE__, input_wifi_env.play_mode);
    }

    start_param.data_tran_mode = BT_SVC_LEA_BC_SRC_SVC_READ;
    start_param.volume         = vol;
    start_param.stream_param   = stream_param;
    start_param.read_data_cb   = bts_lea_bc_src_wifi_read_data_handler;

    LOG_I("wifi_audio_stream_start,ch=%d bits=%d, sample_rate=%d, frame_sam=%d",
          num_channels, bits_depth, sample_rate, frame_samples);
    bt_svc_lea_bc_src_stream_start(&start_param);
    return;
}

static void bts_lea_bc_src_wifi_src_output_stop_handler(void)
{
    bt_svc_lea_bc_src_stream_stop();

    if (input_wifi_env.temp_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(input_wifi_env.temp_buffer);
        input_wifi_env.temp_buffer = NULL;
    }

    input_wifi_env.receive_data_num = 0;
    input_wifi_env.bytes_depth      = 0;
    input_wifi_env.num_channels     = 0;
    input_wifi_env.sample_rate      = 0;
    input_wifi_env.frame_samples    = 0;
    input_wifi_env.read_data_cb     = NULL;
    return;
}

static void bts_lea_bc_src_wifi_src_output_set_volume(uint8_t vol)
{
    bt_svc_lea_bc_src_set_volume(BT_SVC_LEA_BC_SRC_VOL_ABS, vol);
    return;
}

extern "C" void bts_lea_bc_src_wifi_src_output_receive_ntf_handler(void)
{
    bt_svc_lea_bc_src_produce_data_ntf(0);

    input_wifi_env.receive_data_num++;
    if (!(input_wifi_env.receive_data_num%2))
    {
        bt_svc_lea_bc_src_produce_data_ntf(0);
    }
    return;
}

static void bts_lea_bc_src_wifi_src_output_reg_read_cb_handler(app_audio_arm_stream_read_callback cb)
{
    input_wifi_env.read_data_cb = cb;
    return;
}

static app_audio_arm_output_device_t audio_arm_info =
{
    .data_transfer_mode = 1,
    .output_start       = bts_lea_bc_src_wifi_src_output_start_handler,
    .output_stop        = bts_lea_bc_src_wifi_src_output_stop_handler,
    .output_set_volume  = bts_lea_bc_src_wifi_src_output_set_volume,
    .output_data        = NULL,
    .output_receive_ntf = bts_lea_bc_src_wifi_src_output_receive_ntf_handler,
    .output_reg_read_cb = bts_lea_bc_src_wifi_src_output_reg_read_cb_handler,
};

static int bts_lea_bc_src_input_wifi_src_open(uint8_t mode)
{
    LOG_I("%s Enter", __func__);
    if (mode >= BT_SVC_LEA_BC_SRC_PLAY_UNKONW)
    {
        input_wifi_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    }
    else
    {
        input_wifi_env.play_mode = mode;
    }

    app_audio_arm_set_output(&audio_arm_info);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_input_wifi_src_close()
{
    app_audio_arm_set_output(NULL);
    input_wifi_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_UNKONW;

    return BT_SVC_ERROR_NO;
}

int bts_lea_bc_src_input_wifi_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open       = bts_lea_bc_src_input_wifi_src_open;
    func->close      = bts_lea_bc_src_input_wifi_src_close;
    func->stream_set = NULL;

    return BT_SVC_ERROR_NO;
}

#else
int bts_lea_bc_src_input_wifi_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("wifi input unsupport");
    return BT_SVC_ERROR_UNSUPPORT;
}

#endif
