/**
 * @file app_bis_transpond_linein_input.c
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

#include "app_thread.h"
#include "audioflinger.h"
#include "app_audio_route_manager.h"

#include "bt_service.h"
#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bthost_logger.h"
#ifdef BT_SVC_LEA_BC_SRC_INPUT_SMF
#include "smf_api_layout.h"
#include "smf_frame.h"
#include "cmsis_os.h"


#if 1//def SMF_STREAM_ON
#include "SmfAudioPlayer.h"
#include "SmfHash.h"
#include "SmfFCC.h"
#include "smf_debug.h"
#include "smf_api.h"
#define AUDIO_STREAM_CONTEXT_TYPE_BIS 4
using namespace smf;
using namespace smf::api;
#endif

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BIS_TRAN_AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))


#define SMF_SRC_SAMPRATE    AUD_SAMPRATE_48000
#define SMF_SRC_BITS        AUD_BITS_16
#define SMF_SRC_CHAN_NUM    1
#define SMF_SRC_DURATION_MS 10
#define SMF_SRC_FRAME_SIZE  (SMF_SRC_SAMPRATE * SMF_SRC_CHAN_NUM * \
                                SMF_SRC_BITS / 8 * SMF_SRC_DURATION_MS/1000)


enum SMF_MEDIA_TYPE
{
    SMF_MEDIA_PLAY_START,
    SMF_MEDIA_PLAY_STOP
};

/************************private type defination****************************/
typedef struct{
    uint8_t play_mode;
    uint8_t *temp_buffer;
    uint16_t temp_buffer_size; 
    uint16_t temp_buffer_valid_size;
}bt_svc_lea_bc_src_smf_env_t;
/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_svc_lea_bc_src_smf_env_t smf_env = {0};

static uint32_t bts_lea_bc_src_smf_read_data_handler(uint8_t stream_lid, uint8_t *data, uint16_t data_len)
{
    uint16_t loop_num = 0;
    int16_t *src_data_ptr = NULL;
    int16_t *dest_data_ptr = NULL;
    AudioPlayer ap;
    smf_frame_t frm;
    memset(&frm, 0, sizeof(frm));
    if (!smf_env.temp_buffer_valid_size) {
        frm.buff = smf_env.temp_buffer;
        frm.max = smf_env.temp_buffer_size;
        ap.Pull(fcc64("funcsi"), frm);
        if (!frm.size)
            frm.size = data_len;
        smf_env.temp_buffer_valid_size = frm.size;
    } 
    loop_num = smf_env.temp_buffer_size/2/2;
    src_data_ptr = (int16_t*)smf_env.temp_buffer;
    dest_data_ptr = (int16_t*)smf_env.temp_buffer;
    if ((smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO) ||
        (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE))
    {
        for (int i=0; i<loop_num; ++i)
        {
            dest_data_ptr[i] = (src_data_ptr[2 * i] + src_data_ptr[2 * i + 1])/2;
        }
        memcpy(data, dest_data_ptr, data_len);
        smf_env.temp_buffer_valid_size = 0;
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV:
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO: Separate two audio channels into two streams
    else if ((smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV) ||
            (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO) ||
            (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO))
    {
        dest_data_ptr = (int16_t*)data;
        if (stream_lid == BT_SVC_LEA_BC_SRC_STREAM_0)
        {
            for (int i=0 ;i<loop_num; ++i)
                dest_data_ptr[i] = src_data_ptr[2 * i];
        }
        else
        {
            for (int i=0 ;i<loop_num; ++i)
                dest_data_ptr[i] = src_data_ptr[2 * i +1];
        }
        smf_env.temp_buffer_valid_size -= data_len;
    }
    // BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO: Two channels in one stream
    else if ((smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO) ||
            (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        memcpy(data, dest_data_ptr, data_len);
        smf_env.temp_buffer_valid_size = 0;
    }

    //dbgTestPXL("%s read len:%d(expect %d)",__func__, frm.size, data_len);
    if (frm.flags & SMF_FRAME_IS_EOS)
        ap.Remove(fcc64("funcsi"));
    return data_len;
}

void bts_lea_bc_src_smf_player_start()
{
    //smf stream create
    #if 0
    AudioPlayer ap;
    ap.Remove(fcc64("afsi"));
    AudioPlayer::AddSink_t paras_si;
	memset(&paras_si, 0, sizeof(paras_si));
	paras_si.type = fcc64("funcshm1");
	paras_si.name = fcc64("funcsi");
	paras_si.fifoBytes = 1024 * 16;
	paras_si.fifoCount = 8;
	paras_si.audio.rate = 48000;
	paras_si.audio.bits = 16;
	paras_si.audio.ch = 1;
	paras_si.audio.fsize = 960;
	paras_si.is_source = false;
	paras_si.is_monopoly = true;
	auto id_si = ap.AddSink(paras_si);
    dbgTestPXL("%s", &id_si);
    smf_sets("pbsvc/type_out", (void*)"funcshm1");
    #endif

    /// transport start
    bt_svc_lea_bc_src_start_param_t start_param = {0};
    bt_svc_lea_bc_src_stream_param_t stream_param[2] = {0};

    stream_param[0].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_0;
    stream_param[0].bits_depth    = SMF_SRC_BITS;
    stream_param[0].sample_rate   = SMF_SRC_SAMPRATE;
    stream_param[0].frame_samples = stream_param[0].sample_rate * (stream_param[0].bits_depth/8) *\
                                    SMF_SRC_DURATION_MS/1000;
    stream_param[1].stream_idx    = BT_SVC_LEA_BC_SRC_STREAM_1;
    stream_param[1].bits_depth    = SMF_SRC_BITS;
    stream_param[1].sample_rate   = SMF_SRC_SAMPRATE;
    stream_param[1].frame_samples = stream_param[0].sample_rate * (stream_param[0].bits_depth/8) *\
                                    SMF_SRC_DURATION_MS/1000;

    if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples*2);
        smf_env.temp_buffer_size = stream_param[0].frame_samples*2;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_TWO_DEV)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_LOCAL;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples*2);
        smf_env.temp_buffer_size = stream_param[0].frame_samples*2;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
        smf_env.temp_buffer_size = stream_param[0].frame_samples;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_LOCAL_AND_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples*2);
        smf_env.temp_buffer_size = stream_param[0].frame_samples*2;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_MONO_ONLY_REMOTE)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        start_param.stream_num        = 1;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples*2);
        smf_env.temp_buffer_size = stream_param[0].frame_samples*2;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_ONE_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].frame_samples *= 2;
        stream_param[0].channel_num   = 2;
        stream_param[0].channel_bf    = 3;
        start_param.stream_num        = 1;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples);
        smf_env.temp_buffer_size = stream_param[0].frame_samples;
    }
    else if (smf_env.play_mode == BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONLY_REMOTE_TWO_ISO)
    {
        stream_param[0].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[0].channel_num   = 1;
        stream_param[0].channel_bf    = 1;
        stream_param[1].playback_dev  = BT_SVC_LEA_BC_SRC_ONLY_REMOTE;
        stream_param[1].channel_num   = 1;
        stream_param[1].channel_bf    = 2;
        start_param.stream_num        = 2;
        smf_env.temp_buffer = bt_svc_lea_bc_src_buffer_malloc(stream_param[0].frame_samples*2);
        smf_env.temp_buffer_size = stream_param[0].frame_samples*2;
    }
    else
    {
        RUNTIME_ASSERT(0, "[%s][%d] unknow mode=%d!", __FUNCTION__,  __LINE__, smf_env.play_mode);
    }
    start_param.data_tran_mode = BT_SVC_LEA_BC_SRC_SVC_READ;
    start_param.stream_param   = stream_param;
    start_param.read_data_cb   = bts_lea_bc_src_smf_read_data_handler;
    start_param.volume         = TGT_ADC_VOL_LEVEL_15;

    LOG_I("%s play_mode:%x",__func__,smf_env.play_mode);
    bt_svc_lea_bc_src_stream_start(&start_param);
}

void bts_lea_bc_src_smf_player_stop()
{
    //smf stream destory
    bt_svc_lea_bc_src_stream_stop();
    if (smf_env.temp_buffer)
    {
        bt_svc_lea_bc_src_buffer_free(smf_env.temp_buffer);
        smf_env.temp_buffer = NULL;
        smf_env.temp_buffer_size = 0;
        smf_env.temp_buffer_valid_size = 0;
    }
    #if 0
    AudioPlayer ap;
    ap.Remove(fcc64("funcsi"));
    //switch to af sink
    if (ap.IsRunning(fcc64("lp0"))) {
        AudioPlayer::AddSink_t paras_si;
        memset(&paras_si, 0, sizeof(paras_si));
        paras_si.type = fcc64("_af");
        paras_si.name = fcc64("afsi");
        paras_si.fifoBytes = 1024 * 16;
        paras_si.fifoCount = 8;
        paras_si.audio.rate = 48000;
        paras_si.audio.bits = 16;
        paras_si.audio.ch = 2;
        paras_si.audio.fsize = 1920;
        paras_si.sink.id = fcc64("af");
        paras_si.sink.af.devid = 2;
        paras_si.sink.af.streamid = 0;
        paras_si.sink.af.dms = 100;
        paras_si.sink.af.path = 5;
        paras_si.sink.af.map = 3;
        paras_si.is_source = false;
        paras_si.is_monopoly = true;
        auto id_si = ap.AddSink(paras_si);
        smf_sets("pbsvc/type_out", (void*)"_af");
    }
    #endif
}

static app_audio_arm_output_device_t audio_arm_info =
{
    .data_transfer_mode = 1,
    .output_start       = NULL,
    .output_stop        = NULL,
    .output_set_volume  = NULL,
    .output_data        = NULL,
    .output_receive_ntf = NULL,
    .output_reg_read_cb = NULL,
};

static int bts_lea_bc_src_smf_handle_process(APP_MESSAGE_BODY *msg_body)
{
    if(msg_body->message_id == SMF_MEDIA_PLAY_START)
    {
        bts_lea_bc_src_smf_player_start();
    }
    else
    {
        bts_lea_bc_src_smf_player_stop();
    }

    return 0;
}

static int bts_lea_bc_src_smf_src_open(uint8_t mode)
{
    if (mode >= BT_SVC_LEA_BC_SRC_PLAY_UNKONW)
    {
        smf_env.play_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    }
    else
    {
        smf_env.play_mode = mode;
    }

    app_set_threadhandle(APP_MODULE_BIS_T, bts_lea_bc_src_smf_handle_process);
    app_audio_arm_set_output(&audio_arm_info);

    return BT_SVC_ERROR_NO;
}

static int bts_lea_bc_src_smf_src_close()
{
    app_audio_arm_set_output(NULL);
    smf_env.play_mode = 0;

    return BT_SVC_ERROR_NO;
}

int bts_lea_bc_src_smf_src_stream(bool operate)
{
    if (operate)
    {
        APP_MESSAGE_BLOCK msg = {0};

        msg.mod_id = APP_MODULE_BIS_T;
        msg.msg_body.message_id = SMF_MEDIA_PLAY_START;

        app_mailbox_put(&msg);
    }
    else
    {
        APP_MESSAGE_BLOCK msg = {0};

        msg.mod_id = APP_MODULE_BIS_T;
        msg.msg_body.message_id = SMF_MEDIA_PLAY_STOP;

        app_mailbox_put(&msg);
    }

    return BT_SVC_ERROR_NO;
}

int bts_lea_bc_src_input_smf_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }
    func->open       = bts_lea_bc_src_smf_src_open;
    func->close      = bts_lea_bc_src_smf_src_close;
    func->stream_set = bts_lea_bc_src_smf_src_stream;

    return BT_SVC_ERROR_NO;
}

#else
int bts_lea_bc_src_input_smf_func_get(bt_svc_lea_bc_src_input_func_t * func)
{
    LOG_I("smf input unsupport");
    return BT_SVC_ERROR_UNSUPPORT;
}
#endif