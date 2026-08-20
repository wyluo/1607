/**
 * @file bt_svc_lea_bc_sourcespond_bt_input.c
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
#include "bluetooth_bt_api.h"
#include "bes_me_api.h"
#include "app_audio_route_manager.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_focus_control.h"
#include "audio_player_adapter.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service.h"
#include "bthost_logger.h"

#ifdef BT_SVC_LEA_BC_SRC_INPUT_BT
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_LEA_BC_SRC_BT_CACHE_NUM         0

/************************private type defination****************************/
typedef struct
{
    uint8_t play_mode;
    uint8_t bytes_depth;
    uint8_t num_channels;
    uint8_t cache_num;
    uint32_t sample_rate;
    uint32_t frame_samples;
    uint8_t *temp_buffer;
    app_audio_arm_stream_read_callback read_data_cb;
} bt_input_env_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_input_env_t bt_input_env = {0};

static uint32_t bts_lea_bc_src_read_data_handler(uint8_t stream_lid, uint8_t *data, uint16_t data_len)
{
    uint16_t loop_num = 0;
    int16_t *src_data_ptr = NULL;
    int16_t *dest_data_ptr = NULL;
    uint32_t read_data_size = 0;

    if (bt_input_env.cache_num)
    {
        return 0;
    }

    if (bt_input_env.read_data_cb)
    {
        if (bt_input_env.temp_buffer)
        {
            read_data_size = bt_input_env.read_data_cb(bt_input_env.temp_buffer, bt_input_env.frame_samples);
        }
        else
        {
            read_data_size = bt_input_env.read_data_cb(data, bt_input_env.frame_samples);
        }
    }

    if ((!bt_input_env.num_channels) || (!bt_input_env.bytes_depth))
    {
        return 0;
    }

    if ((!read_data_size) ||
        (bt_input_env.num_channels < 2))
    {
        return read_data_size;
    }

    loop_num      = read_data_size/bt_input_env.num_channels/bt_input_env.bytes_depth;
    src_data_ptr  = (int16_t *)bt_input_env.temp_buffer;
    dest_data_ptr = (int16_t *)data;
    // BT_SVC_LEA_BC_SRC_PLAY_MONO: audio two channel mix
    if ((bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE))
    {
        for (int i=0; i<loop_num; ++i)
        {
            dest_data_ptr[i] = (src_data_ptr[2 * i] + src_data_ptr[2 * i + 1])/2;
        }
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV:
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO: Separate two audio channels into two streams
    else if ((bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV) ||
             (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO) ||
             (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO))
    {
        if (stream_lid == BT_SVC_LEA_BC_SRC_STREAM_0)
        {
            for (int i=0 ;i<loop_num; ++i)
            {
                dest_data_ptr[i] = src_data_ptr[2 * i];
                src_data_ptr[i] = src_data_ptr[2 * i +1];
            }
            bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_1, bt_input_env.temp_buffer, read_data_size/bt_input_env.num_channels);
        }
        else
        {
            for (int i=0 ;i<loop_num; ++i)
            {
                dest_data_ptr[i] = src_data_ptr[2 * i +1];
                src_data_ptr[i] = src_data_ptr[2 * i];
            }
            bt_svc_lea_bc_src_write_pcm_data(BT_SVC_LEA_BC_SRC_STREAM_0, bt_input_env.temp_buffer, read_data_size/bt_input_env.num_channels);
        }
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO: Two channels in one stream
    else if ((bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO) ||
             (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO))
    {
        return read_data_size;
    }

    return read_data_size/bt_input_env.num_channels;
}

static void bts_lea_bc_src_start_cache_handler(uint8_t cache_num)
{
    if(bt_input_env.cache_num == 0)
    {
        bt_input_env.cache_num = cache_num;
        LOG_I("%s,num=%d",__func__,bt_input_env.cache_num);
    }
    else
    {
        LOG_I("%s,not old_num=%d",__func__,bt_input_env.cache_num);
    }
}

static void bts_lea_bc_src_bt_src_output_start_handler(uint32_t sample_rate,
        uint8_t bits_depth, uint8_t num_channels, uint32_t frame_samples, uint8_t vol)
{
    bt_svc_lea_bc_src_start_param_t start_param;
    bt_svc_lea_bc_src_stream_param_t stream_param[2] = {0};

    bt_input_env.cache_num  = BT_SVC_LEA_BC_SRC_BT_CACHE_NUM;
    bt_input_env.bytes_depth   = bits_depth/8;
    bt_input_env.num_channels  = num_channels;
    bt_input_env.sample_rate   = sample_rate;
    bt_input_env.frame_samples = frame_samples;

    stream_param[0].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_0;
    stream_param[0].bits_depth    = bits_depth;
    stream_param[0].sample_rate   = sample_rate;
    stream_param[0].frame_samples = frame_samples/num_channels;
    stream_param[1].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_1;
    stream_param[1].bits_depth    = bits_depth;
    stream_param[1].sample_rate   = sample_rate;
    stream_param[1].frame_samples = frame_samples/num_channels;

    if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        bt_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_LOCAL;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        bt_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        bt_input_env.temp_buffer   = NULL;
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        bt_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        bt_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        bt_input_env.temp_buffer   = NULL;
    }
    else if (bt_input_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        bt_input_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(frame_samples);
    }
    else
    {
        RUNTIME_ASSERT(0, "[%s][%d] unknow mode=%d!", __FUNCTION__,  __LINE__, bt_input_env.play_mode);
    }

    start_param.data_tran_mode = BT_SVC_LEA_BC_SRC_SVC_READ;
    start_param.volume         = vol;
    start_param.stream_param   = stream_param;
    start_param.read_data_cb   = bts_lea_bc_src_read_data_handler;
    start_param.start_cache_cb = bts_lea_bc_src_start_cache_handler;


    LOG_I("bt_stream_start,ch=%d bits=%d, sample_rate=%d, frame_sam=%d",
          num_channels, bits_depth, sample_rate, frame_samples);
    bt_svc_lea_bc_src_stream_start(&start_param);
}

static void bts_lea_bc_src_bt_src_output_stop_handler(void)
{
    bt_svc_lea_bc_src_stream_stop();

    if (bt_input_env.temp_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(bt_input_env.temp_buffer);
        bt_input_env.temp_buffer = NULL;
    }

    bt_input_env.bytes_depth      = 0;
    bt_input_env.num_channels     = 0;
    bt_input_env.sample_rate      = 0;
    bt_input_env.frame_samples    = 0;
    bt_input_env.read_data_cb     = NULL;
}

void bts_lea_bc_src_bt_src_output_stop(void)
{
    bt_svc_lea_bc_src_stream_stop();

    if (bt_input_env.temp_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(bt_input_env.temp_buffer);
        bt_input_env.temp_buffer = NULL;
    }

    bt_input_env.bytes_depth      = 0;
    bt_input_env.num_channels     = 0;
    bt_input_env.sample_rate      = 0;
    bt_input_env.frame_samples    = 0;
    bt_input_env.read_data_cb     = NULL;
}

static void bts_lea_bc_src_bt_src_output_set_volume(uint8_t vol)
{
    bt_svc_lea_bc_src_set_volume(BT_SVC_LEA_BC_SRC_VOL_ABS, vol);
}

static void bts_lea_bc_src_bt_src_output_receive_ntf_handler(void)
{
    if(bt_input_env.cache_num > 0)
    {
        bt_input_env.cache_num--;
        LOG_D("%s _num:%x",__func__, bt_input_env.cache_num);
    }
    else
    {
        bt_svc_lea_bc_src_produce_data_ntf(0);
    }
}

static void bts_lea_bc_src_bt_src_output_reg_read_cb_handler(
    app_audio_arm_stream_read_callback cb)
{
    bt_input_env.read_data_cb = cb;
}

static app_audio_arm_output_device_t audio_arm_info =
{
    .data_transfer_mode = 1,
    .output_start       = bts_lea_bc_src_bt_src_output_start_handler,
    .output_stop        = bts_lea_bc_src_bt_src_output_stop_handler,
    .output_set_volume  = bts_lea_bc_src_bt_src_output_set_volume,
    .output_data        = NULL,
    .output_receive_ntf = bts_lea_bc_src_bt_src_output_receive_ntf_handler,
    .output_reg_read_cb = bts_lea_bc_src_bt_src_output_reg_read_cb_handler,
};

static int bts_lea_bc_src_input_a2dp_stream(bool operate)
{
    uint8_t device_id = bes_bt_me_select_device(BT_SELECT_CURR_PLAYING_A2DP);
    Audio_device_t audio_device;

    if (device_id == BT_DEVICE_INVALID_ID)
    {
        LOG_I("bis_tran:(d%d) not in playing status", device_id);
        return BT_SVC_ERROR_OPER_PRO;
    }

    if (operate)
    {
        audio_device.audio_device.device_id = device_id;
        audio_device.audio_device.device_type = AUDIO_TYPE_BT;
        audio_device.aud_id = MAX_RECORD_NUM;
        audio_player_play(AUDIO_STREAM_MUSIC, &audio_device);
        LOG_I("bis_tran:stream play");
    }
    else
    {
        audio_device.audio_device.device_id = device_id;
        audio_device.audio_device.device_type = AUDIO_TYPE_BT;
        audio_device.aud_id = MAX_RECORD_NUM;
        audio_player_playback_stop(AUDIO_STREAM_MUSIC, &audio_device);
        LOG_I("bis_tran:stream stop");
    }

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_input_a2dp_open(uint8_t mode)
{
    if (mode >= BT_SVC_LEA_BC_SRC_PLAY_UNKONW)
    {
        bt_input_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    }
    else
    {
        bt_input_env.play_mode = mode;
    }

    app_audio_arm_set_output(&audio_arm_info);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_input_a2dp_close(void)
{
    app_audio_arm_set_output(NULL);
    bt_input_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_UNKONW;

    return BT_SVC_ERROR_NO;
}

int bts_lea_bc_src_input_a2dp_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open             = bts_lea_bc_src_input_a2dp_open;
    func->close            = bts_lea_bc_src_input_a2dp_close;
    func->stream_set       = bts_lea_bc_src_input_a2dp_stream;

    return BT_SVC_ERROR_NO;
}

#else

int bts_lea_bc_src_input_a2dp_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("a2dp input unsupport");
    return BT_SVC_ERROR_UNSUPPORT;
}
#endif
