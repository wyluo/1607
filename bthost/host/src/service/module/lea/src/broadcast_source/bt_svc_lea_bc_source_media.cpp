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
#include "hal_dma.h"

#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"

#include "bluetooth_bt_api.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_control.h"
#include "audio_player_adapter.h"
#include "app_bt_media_manager.h"

#include "audioflinger.h"

#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"

#include "bt_service.h"
#include "bthost_logger.h"
#ifdef LOCAL_AUDIO_SUPPORT
#include "app_local_audio_stream_handler.h"
#endif
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define APP_BIS_TRAN_TRIGGER_CH     0

#ifdef PLAYBACK_USE_I2S
#define MAX_TOTAL_TUNE_RATIO        0.000100
#else
// Max allowed total tune ratio (5000ppm)
#define MAX_TOTAL_TUNE_RATIO        0.005000
#endif

#define APP_BIS_TRAN_MAX_32_BIT_DIFF_TIME                (0xFFFFFFFF)
#define APP_BIS_TRAN_CLK_32_BIT_SUB(clock_a, clock_b)    ((uint64_t)(((clock_a) - (clock_b)) & APP_BIS_TRAN_MAX_32_BIT_DIFF_TIME))
#define APP_BIS_TRAN_CLK_32_BIT_DIFF(clock_a, clock_b)   ((APP_BIS_TRAN_CLK_32_BIT_SUB((clock_b), (clock_a)) > (uint64_t)((APP_BIS_TRAN_MAX_32_BIT_DIFF_TIME + 1) >> 1)) ? \
                                                             ((int32_t)((-APP_BIS_TRAN_CLK_32_BIT_SUB((clock_a), (clock_b))))) : ((int32_t)((APP_BIS_TRAN_CLK_32_BIT_SUB((clock_b), (clock_a))))))


/************************private type defination****************************/
typedef struct
{
    int32_t  diff_time0;
    int32_t  diff_time1;
    int32_t  diff_time2;
    float    Kp;
    float    Ki;
    float    Kd;
    float    result;
    int32_t  gap_threshold_us;
    uint32_t expected_time_us;
} bt_svc_lea_bc_src_media_pid_t;

typedef struct
{
    bool started;
    bool triggered;
    uint8_t *af_data_buf;
    uint8_t local_volume;
    uint8_t remote_volume;
    bt_svc_lea_bc_src_media_param_t media_param;
    bt_svc_lea_bc_src_media_pid_t   media_pid_param;
} bt_svc_lea_bc_src_media_info_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
static bt_svc_lea_bc_src_media_info_t media_env = {0};

static int bt_svc_lea_bc_src_media_ext_policy_handler(focus_device_info_t* curr_type, focus_device_info_t *request_use_age)
{
    return 0;
}

static void bt_svc_lea_bc_src_media_focus_changed_handler(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    bt_svc_lea_bc_src_get_info_t bis_info;
    bt_svc_lea_bc_src_get_info(&bis_info);

    LOG_I("[%s]: audio focus:%d bis_info_type:%d", __FUNCTION__, audio_focus_change, bis_info.input_type);
    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            if (bis_info.input_type == BT_SVC_AUD_PATH_A2DP)
            {
                //bt_svc_lea_bc_src_bt_stream_start();
            }
            else if (bis_info.input_type == BT_SVC_AUD_PATH_LINEIN)
            {
                bt_svc_lea_bc_src_stream(true);
            }
            else if (bis_info.input_type == BT_SVC_AUD_PATH_SMF)
            {
#ifdef LOCAL_AUDIO_SUPPORT
                app_local_audio_play_song();
                osDelay(500);
                bt_svc_lea_bc_src_stream(true);
#endif
            }
            break;
        case AUDIOFOCUS_LOSS:
        case AUDIOFOCUS_LOSS_TRANSIENT:
        //case AUDIOFOCUS_LOSS_LOCAL_MUTE:
            bt_svc_lea_bc_src_media_player_stop();
            break;
        default:
            break;
    }
}

#ifdef PLAYBACK_USE_I2S
static uint32_t bt_svc_lea_bc_src_media_af_i2s_out_get_data(uint8_t *buf, uint32_t len)
{
    if (media_env.media_param.channel_num == 1)
    {
        media_env.media_param.play_read_data_cb(buf, len/2);
        // 1 channel copy to n channel
        int16_t *buf_16 = (int16_t *)buf;
        for (int i = (int)(len/2/sizeof(int16_t) - 1); i >= 0; i--)
        {
            buf_16[i*2 + 0] = buf_16[i*2 + 1] = buf_16[i];
        }
    } else {
        media_env.media_param.play_read_data_cb(buf, len);
    }
    return 0;
}
#endif

static void bt_svc_lea_bc_src_media_pid_adjust(enum AUD_STREAM_T streamType, bt_svc_lea_bc_src_media_pid_t* pStreamPid, int32_t diff_time)
{
    float result_P, result_I, result_D;

    pStreamPid->diff_time0 = diff_time;
    result_P = pStreamPid->Kp * (float)(pStreamPid->diff_time0 - pStreamPid->diff_time1);
    result_I = pStreamPid->Ki * (float)pStreamPid->diff_time0;
    result_D = pStreamPid->Kd * (float)(pStreamPid->diff_time0 - 2 * pStreamPid->diff_time1 + pStreamPid->diff_time2);
    pStreamPid->result += (result_P + result_I + result_D);
    if (pStreamPid->result > MAX_TOTAL_TUNE_RATIO)
    {
        pStreamPid->result = MAX_TOTAL_TUNE_RATIO;
    }
    else if (pStreamPid->result < -MAX_TOTAL_TUNE_RATIO)
    {
        pStreamPid->result = -MAX_TOTAL_TUNE_RATIO;
    }

    pStreamPid->diff_time2 = pStreamPid->diff_time1;
    pStreamPid->diff_time1 = pStreamPid->diff_time0;

    af_stream_tune(AUD_STREAM_ID_0, streamType, pStreamPid->result);
}

static uint32_t bt_svc_lea_bc_src_media_dma_to_bt_time()
{
    uint32_t btclk; //hal slot -- 312.5us
    uint16_t btcnt; //hal  microsecond -- 0.5 us
    uint8_t adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t dma_base;

    adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt, adma_ch&0xFF, dma_base);

    return bt_syn_ble_bt_time_to_bts(btclk, btcnt);
}

static uint32_t bt_svc_lea_bc_src_media_af_get_data_handler(uint8_t *buf, uint32_t len)
{
    int32_t diff_time = 0;
    uint32_t current_time = 0;

    // Clear the memory to prevent abnormal sounds when there is no data
    memset(buf, 0, len);

    // If the trigger succeeds, clear the trigger
    if(!media_env.triggered)
    {
        media_env.media_param.triggered_cb();
        media_env.triggered = 1;
        btdrv_syn_clr_trigger(APP_BIS_TRAN_TRIGGER_CH);
    }

    // Use PID to adjust playback speed
    current_time = bt_svc_lea_bc_src_media_dma_to_bt_time();
    diff_time = APP_BIS_TRAN_CLK_32_BIT_DIFF(
            media_env.media_pid_param.expected_time_us, current_time);
    LOG_I("[%s][%d]: ex=%u, cu=%u, diff=%d", __FUNCTION__, __LINE__,
        media_env.media_pid_param.expected_time_us, current_time, diff_time);
    media_env.media_pid_param.expected_time_us += media_env.media_param.duration_ms*1000;
    bt_svc_lea_bc_src_media_pid_adjust(AUD_STREAM_PLAYBACK, &media_env.media_pid_param, diff_time);

    // read audio PCM data
    #ifdef PLAYBACK_USE_I2S
    bt_svc_lea_bc_src_media_af_i2s_out_get_data(buf, len);
    #else
    media_env.media_param.play_read_data_cb(buf, len);
    #endif

    media_env.media_param.play_prompt_data_cb(buf, len);

    // Audio algorithms process data
    #if defined(BIS_SUPPORT_AUDIO_USER_PROCESS)
    // to do process audio
    #endif

    LOG_D("[%s][%d]: %d,", __FUNCTION__, __LINE__, len);
    return 0;
}

void bt_svc_lea_bc_src_media_start(bt_svc_lea_bc_src_media_param_t *audio_info)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    uint8_t adma_ch;
    uint32_t dma_base;

    if (media_env.started)
    {
        LOG_D("[%s][%d]: local play is started!", __FUNCTION__, __LINE__);
        return;
    }

    media_env.started = true;
    memcpy(&media_env.media_param, audio_info, sizeof(bt_svc_lea_bc_src_media_param_t));
    bt_svc_lea_bc_src_media_audio_volume_clean();

    // media pid parameter initialzation
    memset(&media_env.media_pid_param, 0, sizeof(media_env.media_pid_param));
    media_env.media_pid_param.Kp = 0.000018;
    media_env.media_pid_param.Ki = 0.000005;
    media_env.media_pid_param.Kd = 0.000008;
    media_env.media_pid_param.gap_threshold_us = media_env.media_param.duration_ms*1000/2;

    //Audio algorithm initialization
    #if defined(BIS_SUPPORT_AUDIO_USER_PROCESS)
        // to do audio process start
    #endif

    //Audio flinger initialization, create the audio flinger stream
    af_set_priority(AF_USER_BIS_TRAN_PLAYBACK, osPriorityHigh);
    #ifdef PLAYBACK_USE_I2S
    hal_cmu_audio_resample_disable();
    #endif
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    stream_cfg.bits         = (enum AUD_BITS_T)media_env.media_param.bits_depth;
    stream_cfg.channel_num  = (enum AUD_CHANNEL_NUM_T)media_env.media_param.channel_num;

    #ifdef PLAYBACK_USE_I2S
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.device      = AUD_STREAM_USE_I2S0_MASTER;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    #else
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    #endif

    if (stream_cfg.channel_num > 1)
    {
        stream_cfg.channel_map  = (enum AUD_CHANNEL_MAP_T)( AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    }

    stream_cfg.sample_rate  = (enum AUD_SAMPRATE_T)media_env.media_param.sample_rate;
    stream_cfg.vol          = media_env.media_param.volume_level == 0xFFFF ? 10 : media_env.media_param.volume_level;
    stream_cfg.data_size    = media_env.media_param.sample_rate * media_env.media_param.bits_depth/8 *
                              stream_cfg.channel_num * media_env.media_param.duration_ms * 2 / 1000;
    stream_cfg.handler      = bt_svc_lea_bc_src_media_af_get_data_handler;
    stream_cfg.data_ptr     = bt_svc_lea_bc_src_buffer_malloc(stream_cfg.data_size);
    media_env.af_data_buf   = stream_cfg.data_ptr;
    memset(media_env.af_data_buf, 0, stream_cfg.data_size);

    LOG_I("[%s][%d]: %d, %d, %d, %d %d", __FUNCTION__, __LINE__,
          stream_cfg.sample_rate,stream_cfg.bits,
          stream_cfg.channel_num, stream_cfg.data_size, stream_cfg.vol);
    af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

    media_env.triggered = 0;
    if (media_env.media_param.external_trig)
    {
        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }
        else
        {
            LOG_E("error adma_ch HAL_DMA_CHAN_NONE %d", adma_ch);
        }

        btdrv_syn_clr_trigger(APP_BIS_TRAN_TRIGGER_CH);
        #ifdef PLAYBACK_USE_I2S
        af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
        af_i2s_sync_config(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, true);
        #else
        af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
        af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
        #endif
        af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_PLAYBACK, APP_BIS_TRAN_TRIGGER_CH);
    }

    af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
}

void bt_svc_lea_bc_src_media_stop(void)
{
    uint8_t adma_ch;
    uint32_t dma_base;
    #ifdef AF_STREAM_ID_0_PLAYBACK_FADEOUT
    af_stream_playback_fadeout(AUD_STREAM_ID_0, 20);
    #endif
    #ifdef PLAYBACK_USE_I2S
    hal_cmu_audio_resample_enable();
    #endif

    af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
    }
    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, 0);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

    #if defined(BIS_SUPPORT_AUDIO_USER_PROCESS)
    // to do audio process stop
    #endif

    btdrv_syn_clr_trigger(APP_BIS_TRAN_TRIGGER_CH);
    af_codec_set_bt_sync_source(AUD_STREAM_PLAYBACK, APP_BIS_TRAN_TRIGGER_CH);
    af_set_priority(AF_USER_BIS_TRAN_PLAYBACK, osPriorityAboveNormal);


    media_env.started =false;
    media_env.triggered =false;
    if (media_env.af_data_buf)
    {
        bt_svc_lea_bc_src_buffer_free(media_env.af_data_buf);
        media_env.af_data_buf = NULL;
    }
    memset(&media_env.media_param, 0, sizeof(bt_svc_lea_bc_src_media_param_t));
    memset(&media_env.media_pid_param, 0, sizeof(bt_svc_lea_bc_src_media_pid_t));
}

uint8_t bt_svc_lea_bc_src_media_player_play(void (start_cb)(uint8_t device_id, uint32_t context_type),
        void (stop_cb)(uint8_t device_id, uint32_t context_type))
{
    app_audio_manager_register_bis_tran_callback(start_cb, stop_cb);
    audio_focus_req_info_t audio_fc;
    memset(&audio_fc.device_info.device_addr, 0, sizeof(audio_fc.device_info.device_addr));
    audio_fc.device_info.device_idx  = 0;
    audio_fc.device_info.audio_type  = AUDIO_TYPE_BIS_TRANSPORT;
    audio_fc.device_info.focus_request_type = AUDIOFOCUS_GAIN;
    audio_fc.device_info.stream_type  = USAGE_MEDIA;
    audio_fc.device_info.delayed_focus_allow = 0;
    audio_fc.ext_policy  = bt_svc_lea_bc_src_media_ext_policy_handler;
    audio_fc.focus_changed_listener = bt_svc_lea_bc_src_media_focus_changed_handler;
    if(AUDIOFOCUS_REQUEST_GRANTED == app_audio_request_focus(&audio_fc))
    {
        Audio_device_t audio_device;

        audio_device.aud_id = AUD_ID_NUM_0;
        audio_device.audio_device.device_id = 0;
        audio_device.audio_device.device_type = AUDIO_TYPE_BIS_TRANSPORT;
        audio_player_play(AUDIO_STREAM_MUSIC, &audio_device);

        return BT_SVC_ERROR_NO;
    }

    return BT_SVC_ERROR_OPER_PRO;
}

uint8_t bt_svc_lea_bc_src_media_player_stop()
{
    Audio_device_t audio_device;
    audio_focus_req_info_t audio_fc;

    audio_device.aud_id = AUD_ID_NUM_0;
    audio_device.audio_device.device_id = 0;
    audio_device.audio_device.device_type = AUDIO_TYPE_BIS_TRANSPORT;
    audio_player_playback_stop(AUDIO_STREAM_MUSIC, &audio_device);

    memset(&audio_fc.device_info.device_addr, 0, sizeof(audio_fc.device_info.device_addr));
    audio_fc.device_info.device_idx  = 0;
    audio_fc.device_info.audio_type  = AUDIO_TYPE_BIS_TRANSPORT;
    audio_fc.device_info.focus_request_type = AUDIOFOCUS_GAIN;
    audio_fc.device_info.stream_type  = USAGE_MEDIA;
    audio_fc.device_info.delayed_focus_allow = 0;
    audio_fc.ext_policy  = bt_svc_lea_bc_src_media_ext_policy_handler;
    audio_fc.focus_changed_listener = bt_svc_lea_bc_src_media_focus_changed_handler;
    app_audio_abandon_focus(&audio_fc);

    return BT_SVC_ERROR_NO;
}

void bt_svc_lea_bc_src_media_audio_trigger(uint32_t expected_play_time)
{
    uint32_t trigger_time = 0;;

    media_env.media_pid_param.expected_time_us = expected_play_time;
    trigger_time = expected_play_time - (media_env.media_param.duration_ms*1000);
    LOG_I("trigger_time %u", trigger_time);
    btdrv_syn_clr_trigger(APP_BIS_TRAN_TRIGGER_CH);
    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_ble_set_tg_ticks(trigger_time, APP_BIS_TRAN_TRIGGER_CH);
}

uint32_t bt_svc_lea_bc_src_media_audio_get_start_play_time()
{
    return media_env.media_pid_param.expected_time_us;
}

void bt_svc_lea_bc_src_media_audio_volume_clean(void)
{
    media_env.local_volume  = BT_SVC_LEA_BC_SRC_VOLUME_INVALID;
    media_env.remote_volume = BT_SVC_LEA_BC_SRC_VOLUME_INVALID;
}

void bt_svc_lea_bc_src_media_audio_set_volume(bool source, uint8_t volume)
{
    uint32_t ret;
    uint8_t old_vol;
    uint8_t target_vol;

    ret = af_stream_get_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &old_vol, true);
    if (ret != 0)
    {
        LOG_I("[%s] get_vol error", __FUNCTION__);
        return;
    }

    if (source == APP_BIS_LOCAL_SOURCE)
    {
        if (media_env.local_volume != volume)
        {
            media_env.local_volume = volume;
        }
        target_vol = media_env.local_volume;
    }
    else
    {
        if (media_env.remote_volume != volume)
        {
            media_env.remote_volume = volume;
        }
        target_vol = media_env.remote_volume;
    }

    if (old_vol != target_vol)
    {
        af_stream_set_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, target_vol);
    }
}

uint8_t bt_svc_lea_bc_src_media_audio_get_volume(void)
{
    uint32_t ret;
    uint8_t volume = 0;

    ret = af_stream_get_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &volume, true);
    if (ret != 0)
    {
        return BT_SVC_LEA_BC_SRC_VOLUME_INVALID;
    }

    return volume;
}
