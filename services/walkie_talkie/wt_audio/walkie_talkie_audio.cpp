
/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdlib.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "app_utils.h"
#include "plat_types.h"
#include "hal_dma.h"
#include "audio_dump.h"
#include "audioflinger.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "app_audio.h"
#include "app_bt_stream.h"
#include "bt_sco_chain.h"
#include "app_overlay.h"
#ifdef SW_VAD_ENABLED
#include "vad_cfg.h"
#endif
#include "walkie_talkie_ble_gap.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie.h"
#include "walkie_talkie_audio.h"
#include "walkie_talkie_dbg.h"
#include "app_bt_media_manager.h"
#include "walkie_talkie_codec_opus.h"
#include "walkie_talkie_codec_opus_over_cp.h"
#include "walkie_talkie_codec_codec2_over_cp.h"
#include "walkie_talkie_codec_codec2.h"
#include "walkie_talkie_full_dup_audio.h"
#include "walkie_talkie_build_network.h"
#include "walkie_talkie_decoder.h"
#include "walkie_talkie_trans_audio_buff.h"
#include "hal_timer.h"
#include "walkie_talkie_vad.h"

#ifdef WT_ROUTE_ENABLE
#include "walkie_talkie_route.h"
#endif

//#define WT_VOICE_DUMP_UPLOAD_AUDIO    1
//#define WT_VOICE_DUMP_DOWNLOAD_AUDIO    1

/// convert 8bit PCM data to 16bit sample count
#define BIT16_PCM_SIZE_TO_SAMPLE_CNT(size)           ((size) * 8 / AUD_BITS_16)

#define APP_WT_AUDIO_DATA_PACKET_NUM_LIMITER         (20)

#define APP_WT_AUDIO_ENCODED_FRAME_SAVE_NUMBER       (40)

#define APP_PLAYBACK_AUDIO_SYNC_DELAY_US             WALKIE_PRETENSTION_DELAY

typedef struct
{
    ///
    void (*capture_start)(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env);
    ///
    void (*capture_stop)(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env);
    ///
    void (*playback_init)(uint8_t device_id,WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env);
    ///
    bool (*playback_deinit)(uint8_t device_id,WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env);
    ///
    void (*init)(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);
    ///
    void (*deinit)(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);
    ///
    void (*buffer_reinit)(WT_AUD_CAPTURE_STREAM_ENV_T* p_cap_stream_env, WT_AUD_PLAYBACK_STREAM_ENV_T *p_pb_stream_env);
    ///
    void (*store_received_packet)(
        WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, void *audio_data);
    ///
    bool (*get_playback_data)(WT_AUD_PLAYBACK_STREAM_ENV_T *p_stream_env,uint8_t* outbuf);
    ///
    wt_stream_buff_list_t* (*get_audio_data_list)(
        WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env,uint8_t data_lst_type,uint8_t device_id);

    /// Check this audio track has been already added into playback list
    bool (*contains_audio_track)(uint8_t device_id);

    /// add audio track into playback list
    void (*add_audio_track)(wt_stream_buff_list_t *pcm_data_list);
} wt_audio_work_mode_func_t;

static const wt_audio_work_mode_func_t wt_work_mode_func =
{
    .capture_start         = wt_audio_full_dup_capture_start,
    .capture_stop          = wt_audio_full_dup_capture_stop,
    .playback_init         = wt_audio_full_dup_playback_init,
    .playback_deinit       = wt_audio_full_dup_playback_deinit,
    .init                  = wt_audio_full_dup_init,
    .deinit                = wt_audio_full_dup_deinit,
    .buffer_reinit         = wt_audio_full_dup_buf_reinit,
    .store_received_packet = wt_audio_full_dup_on_received_packet,
    .get_playback_data     = wt_audio_full_dup_get_playback_data,
};

static wt_customer_audio_func_t* customer_auido_cb = NULL;
static WT_AUD_CAPTURE_STREAM_ENV_T  wt_audio_cap_stream_env;
static WT_AUD_PLAYBACK_STREAM_ENV_T wt_audio_pb_stream_env;

uint16_t enc_block_size = BLOCK_SIZE;
#if WT_ENABLE_ENC
static int16_t static_ref_buf[960];
#endif
static bool contin_silence = false;
//#define BTH_WT_AUDIO_DUMP_CAPTURE
//#define BTH_WT_AUDIO_DUMP_PLAYBACK

#if defined(BTH_WT_AUDIO_DUMP_CAPTURE) || defined(BTH_WT_AUDIO_DUMP_PLAYBACK)
extern void audio_dump_add_channel_data_from_multi_channels(
    int channel_id, void *pcm_buf, int pcm_len, int channel_num, int channel_index);
extern void audio_dump_init(int frame_len, int sample_bytes, int channel_num);
extern void audio_dump_clear_up(void);
extern void audio_dump_run(void);
#endif

static inline WT_AUD_CAPTURE_STREAM_ENV_T* wt_get_capture_stream_env()
{
    return &wt_audio_cap_stream_env;
}

static inline WT_AUD_PLAYBACK_STREAM_ENV_T* wt_get_playback_stream_env()
{
    return &wt_audio_pb_stream_env;
}

static const char * const wt_stream_state_str[] =
{
    "IDLE",
    "INITIALIZED",
    "START_TRIGGERING",
    "TRIGGERED",
};

static void wt_audio_update_capture_stream_state(WT_AUD_CAPTURE_STREAM_ENV_T* pStreamEnv,
        WT_CAPTURE_STREAM_STATE_E newState)
{
    if (newState != pStreamEnv->capture_stream_state)
    {
        LOG_I("W-T-Audio: capture stream state changes from %s to %s",
              wt_stream_state_str[pStreamEnv->capture_stream_state],wt_stream_state_str[newState]);
        pStreamEnv->capture_stream_state = newState;
    }
}

POSSIBLY_UNUSED static WT_CAPTURE_STREAM_STATE_E wt_audio_get_capture_stream_state()
{
    return wt_audio_cap_stream_env.capture_stream_state;
}

WT_PLAYBACK_STATE_E wt_audio_get_playback_stream_state()
{
    return wt_audio_pb_stream_env.playback_state;
}

void* wt_audio_get_playback_stream_handler(uint8_t playback_id)
{
    return wt_audio_pb_stream_env.playback_dec_info[playback_id].decoder_handle;
}

wt_stream_buff_list_t* wt_audio_full_dup_get_audio_data_list(uint8_t playback_id)
{
    return (wt_stream_buff_list_t*)&wt_audio_pb_stream_env.playback_dec_info[playback_id].playback_encode_data_list;
}

static void wt_audio_update_playback_stream_state(WT_AUD_PLAYBACK_STREAM_ENV_T* pStreamEnv,
        WT_PLAYBACK_STATE_E newState)
{
    if (newState != pStreamEnv->playback_state)
    {
        LOG_I("W-T-Audio:playback stream state changes from %s to %s",
              wt_stream_state_str[pStreamEnv->playback_state],wt_stream_state_str[newState]);
        pStreamEnv->playback_state = newState;
    }
}

static void wt_audio_stream_clr_trigger(uint8_t triChannel)
{
    btdrv_syn_trigger_codec_en(0);
    btdrv_syn_clr_trigger(triChannel);
}

static void wt_audio_save_encoded_frame_list(uint8_t* data, uint16_t length)
{
    WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env = wt_get_capture_stream_env();
    static bool flag = true;
    static uint16_t frame_sn = 0;
    frame_sn ++;/*each capture trigger ++*/
    // TODO:
    if (walkie_talkie_curr_speaking_user_count() >= WALKIE_KEEP_SPEAKING_USR_CNT)
    {
        if(walkie_talkie_get_speaking_status() == false)
        {
            if(!flag)
            {
                walkie_talkie_notify_allow_speaking_status(false);
                flag = !flag;
            }
            return ;//The local device is sending data and is not affected by the outside world
        }
    }
    else
    {
        if (walkie_talkie_get_speaking_status() == false && length)
        {
            wakie_talkie_set_speaking_status(true);
        }
        if(flag)
        {
            walkie_talkie_notify_allow_speaking_status(true);
            flag = !flag;
        }
    }

    wt_stream_buff_list_t *save_encoded_data_list = (wt_stream_buff_list_t *)&p_stream_env->capture_buff_list;
    list_node_t *list_node = NULL; wt_media_data_t* encoded_frame_data = NULL;
    if ((data) && (length <= p_stream_env->capture_info.encoded_frame_size))
    {
        if (wt_list_length(save_encoded_data_list) >= p_stream_env->capture_info.max_cached_encoded_audio_count)
        {
            LOG_W("W-T-FD-AUD:encoded frame full,list_len:%d data_len:%d,rmv first",
                  wt_list_length(save_encoded_data_list), length);
            list_node = wt_list_begin(save_encoded_data_list);
            wt_list_remove(save_encoded_data_list, list_node->data);
        }
        if (length)
        {
            encoded_frame_data = (wt_media_data_t *)wt_stream_data_frame_malloc(length);
            memcpy(encoded_frame_data->data, data, length);
            encoded_frame_data->flush_time =  p_stream_env->capture_info.flush_timeout;
            encoded_frame_data->frame_sn = frame_sn;
            wt_list_append(save_encoded_data_list, encoded_frame_data);
        }
    }
}

static void wt_audio_send_capture_encoded_data(void)
{
    WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env = wt_get_capture_stream_env();
    wt_stream_buff_list_t *save_encoded_data_list = (wt_stream_buff_list_t *)&p_stream_env->capture_buff_list;
    list_node_t *list_node = NULL;
    uint8_t transmit_count = 0;
    uint8_t first_frame_ft = 0;
    bool first_frame = true;

    p_stream_env->dma_irq_count += 1;
    if (p_stream_env->dma_irq_count % p_stream_env->capture_info.burst_num != 0)
    {
        return;
    }
    p_stream_env->dma_irq_count = 0;

    uint8_t frame_count = 0; uint8_t offset = 0; uint16_t data_len = 0; uint8_t trans_frame_len = 0;
    uint8_t data_buf[WALKIE_PER_ADV_DATA_MAX];
    uint8_t frame_buf[MAX_AUDIO_DATA_SIZE];
    walkie_audio_frame_t* p_frame = NULL;

    uint8_t POSSIBLY_UNUSED data_num_by_one_device = 0;/*each trans list send pkt number*/
    uint8_t flush_timeout = wt_audio_cap_stream_env.capture_info.flush_timeout;
#ifdef WT_ROUTE_ENABLE
    uint8_t forward_data_list_count = walkie_get_relay_playback_count();
#else
    uint8_t forward_data_list_count = 0;
#endif
    // limit forward data list count
    forward_data_list_count = forward_data_list_count > flush_timeout ? flush_timeout : forward_data_list_count;
    if (wt_list_length(save_encoded_data_list) == 0 && (forward_data_list_count > 0))
    {
        transmit_count = 0;
        data_num_by_one_device = flush_timeout / forward_data_list_count;
    }
    else if (forward_data_list_count == 0)
    {
        transmit_count = flush_timeout;
        data_num_by_one_device = 0;
    }
    else
    {
        transmit_count = flush_timeout / (forward_data_list_count + 1) + flush_timeout % (forward_data_list_count + 1);
        data_num_by_one_device = (flush_timeout - transmit_count) / forward_data_list_count;
    }
    //LOG_I("send_capture transmit_count=%d,num_one_device=%d",transmit_count,data_num_by_one_device);
    list_node = wt_list_begin(save_encoded_data_list);
    do
    {
        if (list_node)
        {
            wt_media_data_t* encoded_frame_data = (wt_media_data_t *)list_node->data;
            p_frame = (walkie_audio_frame_t *)(frame_buf + offset);
            if (transmit_count + encoded_frame_data->flush_time > p_stream_env->capture_info.flush_timeout)
            {
                if (encoded_frame_data->data_len)
                {
                    if (first_frame)
                    {
                        first_frame = false;
                        first_frame_ft = p_stream_env->capture_info.flush_timeout - encoded_frame_data->flush_time + 1;
                    }
                    memcpy(p_frame->frame_data,encoded_frame_data->data, encoded_frame_data->data_len);
                    p_frame->frame_sn = encoded_frame_data->frame_sn;
                    p_frame->frame_length = encoded_frame_data->data_len;
                    offset += (encoded_frame_data->data_len + sizeof(walkie_audio_frame_t));
                }
            }

            frame_count++;
            encoded_frame_data->flush_time -= 1;
            list_node = list_next(list_node);
            if(!encoded_frame_data->flush_time)
            {
                wt_list_remove(save_encoded_data_list, (void *)encoded_frame_data);
            }
        }
    } while ((list_node != NULL) && frame_count < p_stream_env->capture_info.flush_timeout * p_stream_env->capture_info.burst_num);

    /// BIS
    uint8_t src_id = wt_white_list_get_my_short_addr();
    uint8_t audio_fill_ret = 0;
    if (offset)
    {
        data_len = offset;
#ifdef WT_ROUTE_ENABLE
        uint8_t len;
        uint8_t *audio_dist_addr = walkie_route_get_route_dest(&len);
        audio_fill_ret = walkie_fill_audio_header(data_buf, frame_buf, &data_len, src_id, audio_dist_addr, len, first_frame_ft);
#else
        audio_fill_ret = walkie_fill_audio_header(data_buf, frame_buf, &data_len, 0xff, NULL, 0, first_frame_ft);
#endif
    }

#ifdef WT_ROUTE_ENABLE
    if(wt_white_list_get_ctrl_header() & WT_CTRL_ROUTE_BIT)
    {
        trans_frame_len = walkie_trans_get_trans_data(data_buf, &data_len, data_num_by_one_device);
    }
#endif
    if (audio_fill_ret + trans_frame_len)
    {
        walkie_talkie_send_data(WALKIE_GAP_DATA_AUDIO, data_buf, data_len, WT_NONE_EVT);
    }
    else
    {
        walkie_talkie_send_data(WALKIE_GAP_DATA_MUTE, &src_id, 1, WT_NONE_EVT);
    }
}

static uint32_t wt_audio_capture_data_dma_irq_handler(uint8_t* ptr_buf, uint32_t length)
{
    //LOG_D("W-T-Audio:capture_data_dma_irq start,data length = %d",length);
    uint8_t encode_result = 0;
    WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env = wt_get_capture_stream_env();
    int res = 0;
#if defined(CHIP_BEST1600)
    for (uint32_t i = 0; i < length; i++)
    {
        if(ptr_buf[i] != 0)
        {
            res = 1;
            break;
        }
    }
#endif

#if defined(WT_VOICE_DUMP_UPLOAD_AUDIO)
    int sample_len = PCM_FRAME_DURATION * AUD_SAMPRATE_8000  << 1;
    for (int ch = 0; ch < 1; ch++)
    {
        audio_dump_clear_up();
        audio_dump_add_channel_data(0, ptr_buf+ch*sample_len, sample_len>>1);
        audio_dump_run();
    }
#endif
    if (WT_CAPTURE_STREAM_STREAMING_TRIGGERED != p_stream_env->capture_stream_state)
    {
        wt_audio_update_capture_stream_state(p_stream_env,WT_CAPTURE_STREAM_STREAMING_TRIGGERED);
        wt_audio_stream_clr_trigger(p_stream_env->captureTriggerChannel);
    }

#if WT_ENABLE_ENC
    {
        int16_t *pcm_buf = (int16_t *)ptr_buf;
        uint32_t pcm_len = length / CAPTURE_CHANNEL_NUM / sizeof(int16_t);
        int16_t *ref_buf = static_ref_buf;
        int block_size = enc_block_size;

        //DUMP16("%02x", (uint16_t*)ptr_buf, 256);
        for (uint32_t i = 0, j = 0; j < pcm_len; i += 2, j++)
        {
            pcm_buf[j] = pcm_buf[i];
            ref_buf[j] = pcm_buf[i + 1];
        }

        for (uint32_t i = 0; i < pcm_len; i += block_size)
        {
            speech_tx_process(pcm_buf, ref_buf, &block_size);
            ASSERT(block_size == enc_block_size, "[%s] block size invalid %d", __FUNCTION__, block_size);
            pcm_buf += block_size;
            ref_buf += block_size;
        }
        length /= CAPTURE_CHANNEL_NUM;
    }
#endif
    if((customer_auido_cb) && (customer_auido_cb->capture_start) && p_stream_env->customer_capture_start)
    {
        //
    }
    else
    {
#if defined(CHIP_BEST1502X)
        uint32_t lock = int_lock();
#endif

#if (defined(CHIP_BEST1502X) || (WT_AUDIO_TEST))
    res = wt_vad((short*)ptr_buf, length/(p_stream_env->capture_info.bits_depth/8), p_stream_env->capture_info.sample_rate, VAD_MODE0);
#endif

#if defined(CHIP_BEST1502X)
        if(!(res != 0 || walkie_talkie_get_speaking_status()))
#else
        if(res == 0)
#endif
        {
            length = 0;
            res = 0;
        }

        encode_result = p_stream_env->encoder_func_list->encode(p_stream_env->encoder_handle,
                    ptr_buf, length, p_stream_env->encoder_frame, wt_audio_save_encoded_frame_list, res);

#if defined(CHIP_BEST1502X)
        int_unlock(lock);
#endif
        if (encode_result == WT_ENCODE_DATA_FAIL)
        {
             LOG_W("W-T-Audio:Encode data error");
        }
        // Check current user is speaking
        if ((encode_result == WT_ENCODE_DATA_FAIL) || (encode_result == WT_ENCODE_SUCCESS))
        {
            osTimerStop(p_stream_env->voice_stream_checker_timer_id);
            contin_silence = true;
        }
        else
        {
            if (contin_silence)
            {
                osTimerStart(p_stream_env->voice_stream_checker_timer_id,WALKIE_SLIENCE_DURATION);
                contin_silence = false;
            }
        }
    }
    wt_audio_send_capture_encoded_data();
    return length;
}

uint8_t wt_customer_send_encoded_pcm_data(uint8_t* ptr_buf, uint32_t length)
{
    if ((ptr_buf)&&(length))
    {
        WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env = wt_get_capture_stream_env();
        uint8_t encode_result = p_stream_env->encoder_func_list->encode(p_stream_env->encoder_handle,
            ptr_buf, length, &p_stream_env->encoder_frame, wt_audio_save_encoded_frame_list, WT_VAD_DEFAULT_OPEN);
        if (encode_result == WT_ENCODE_DATA_FAIL)
        {
             LOG_W("W-T-Audio:Encode custom error");
        }

        if ((encode_result == WT_ENCODE_DATA_FAIL) || (encode_result == WT_ENCODE_SUCCESS))
        {
            osTimerStop(p_stream_env->voice_stream_checker_timer_id);
            contin_silence = true;
        }
        else
        {
            if (contin_silence)
            {
                osTimerStart(p_stream_env->voice_stream_checker_timer_id,WALKIE_SLIENCE_DURATION);
                contin_silence = false;
            }
        }
    }
    return 0;
}

static void wt_media_prepare_capture_trigger(uint8_t trigger_channel)
{
    LOG_D("%s start", __func__);
    uint8_t adma_ch = 0;
    uint32_t dma_base;

    btdrv_syn_trigger_codec_en(0);
    btdrv_syn_clr_trigger(trigger_channel);

    af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
    }

    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, true);
    LOG_D("%s end", __func__);
}

static void wt_stream_configure_capture_trigger(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env, uint32_t tg_tick)
{
    // wake up btcore to protect software trigger procedure
    bt_drv_i2v_disable_sleep_for_bt_access();
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, (enum AUD_STREAM_T)AUD_STREAM_CAPTURE,
        AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, (enum AUD_STREAM_T)AUD_STREAM_CAPTURE,
        AF_CODEC_SYNC_TYPE_BT, true);
    af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC,
        (enum AUD_STREAM_T)AUD_STREAM_CAPTURE, p_stream_env->captureTriggerChannel);

    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_set_tg_ticks(tg_tick, 0xFFFF, BT_TRIG_MASTER_ROLE,p_stream_env->captureTriggerChannel,1);
    wt_audio_update_capture_stream_state(p_stream_env, WT_CAPTURE_STREAM_START_TRIGGERING);
}

int wt_audio_capture_stream_start_handler(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env)
{
    LOG_I("W-T-Audio:%s start",__func__);
    if (WT_CAPTURE_STREAM_IDLE == p_stream_env->capture_stream_state)
    {
        app_sysfreq_req(APP_SYSFREQ_USER_AOB_CAPTURE, APP_SYSFREQ_104M);
        af_set_priority(AF_USER_WT_CAPATRUE, osPriorityAboveNormal);

        struct AF_STREAM_CONFIG_T stream_cfg;

        // capture stream
        memset((void *)&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
        stream_cfg.bits         = (enum AUD_BITS_T)p_stream_env->capture_info.bits_depth; //!< default use 16 bit;
        stream_cfg.channel_num  = (enum AUD_CHANNEL_NUM_T)CAPTURE_CHANNEL_NUM;
        stream_cfg.io_path      = AUD_INPUT_PATH_MAINMIC;// AUD_INPUT_PATH_ASRMIC,;
#if WT_ENABLE_ENC
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_ECMIC_CH0);
#else
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)AUD_CHANNEL_MAP_CH0;
#endif
        stream_cfg.device       = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.sample_rate  = (enum AUD_SAMPRATE_T)p_stream_env->capture_info.sample_rate;

        stream_cfg.vol          = TGT_VOLUME_LEVEL_15;//!< default gain for capture

        stream_cfg.data_size    = (uint32_t)(2 * p_stream_env->capture_info.dma_chunk_size * CAPTURE_CHANNEL_NUM);

        wt_work_mode_func.capture_start(p_stream_env);

        p_stream_env->encoder_func_list->init(&p_stream_env->encoder_handle,&p_stream_env->capture_info);

        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(p_stream_env->capture_info.dma_buf_ptr);
        stream_cfg.handler = wt_audio_capture_data_dma_irq_handler;

        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
        af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_NONE, true);
        wt_audio_update_capture_stream_state(p_stream_env, WT_CAPTURE_STREAM_INITIALIZED);

#if WT_ENABLE_ENC
        app_overlay_select(APP_OVERLAY_HFP);
        speech_init_stream(AUD_STREAM_CAPTURE, p_stream_env->capture_info.sample_rate);
#endif
#ifdef BTH_WT_AUDIO_DUMP_CAPTURE
        uint32_t dump_frame_len = uint32_t(stream_cfg.sample_rate * p_stream_env->capture_info.frame_ms) /1000;
        LOG_I("W-T-Audio:frame len = %u",dump_frame_len);
        audio_dump_init(dump_frame_len, p_stream_env->capture_info.bits_depth/8, 1);
#endif
        if ((uint32_t)(p_stream_env->capture_info.frame_ms*p_stream_env->capture_info.burst_num) == walkie_get_current_per_interval()*1.25)
        {
            p_stream_env->captureTriggerChannel = 1;
            wt_media_prepare_capture_trigger(p_stream_env->captureTriggerChannel);
        }

        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

        if ((uint32_t)(p_stream_env->capture_info.frame_ms*p_stream_env->capture_info.burst_num) == walkie_get_current_per_interval()*1.25)
        {
            uint32_t per_adv_clk = btdrv_reg_op_per_adv_anchor_timestamp();
            uint32_t trigger_clk  = per_adv_clk + 80;
            wt_stream_configure_capture_trigger(p_stream_env,trigger_clk);
            TRACE(0,"wt_audio_capture_trigger per_clk=%x,trigger=%x",per_adv_clk,trigger_clk);
        }

        if ((customer_auido_cb)&&(customer_auido_cb->capture_start))
        {
            struct WT_STREAM_CONFIG_T customer_stream_cfg;
            customer_stream_cfg.sample_rate = p_stream_env->capture_info.sample_rate;
            customer_stream_cfg.num_channels = p_stream_env->capture_info.num_channels;
            customer_stream_cfg.sample_rate = p_stream_env->capture_info.bits_depth;
            customer_stream_cfg.vol = TGT_VOLUME_LEVEL_15;
            customer_stream_cfg.frame_duration_ms = p_stream_env->capture_info.frame_ms;
            customer_stream_cfg.pcm_size = p_stream_env->capture_info.dma_chunk_size;
            p_stream_env->customer_capture_start = customer_auido_cb->capture_start(&customer_stream_cfg);
        }
        return 0;
    }

    LOG_I("W-T-Audio:%s end",__func__);
    return -1;
}

static int wt_audio_capture_stream_stop_handler(WT_AUD_CAPTURE_STREAM_ENV_T* p_stream_env)
{
    LOG_D("W-T-Audio:%s start", __func__);
    uint32_t dma_base;
    if (WT_CAPTURE_STREAM_IDLE != p_stream_env->capture_stream_state)
    {
        uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;

        wt_audio_update_capture_stream_state(p_stream_env, WT_CAPTURE_STREAM_IDLE);
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
        }

        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

#if WT_ENABLE_ENC
        speech_deinit_stream(AUD_STREAM_CAPTURE);
        app_overlay_unloadall();
#endif

        bt_drv_i2v_enable_sleep_for_bt_access();

        app_sysfreq_req(APP_SYSFREQ_USER_AOB_CAPTURE, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_WT_CAPATRUE, osPriorityAboveNormal);

        p_stream_env->encoder_func_list->deinit(&p_stream_env->encoder_handle);

        wt_work_mode_func.capture_stop(p_stream_env);

        walkie_talkie_send_data(WALKIE_GAP_DATA_END, NULL, 0, WT_NONE_EVT);
        if ((customer_auido_cb) && (customer_auido_cb->capture_stop))
        {
            customer_auido_cb->capture_stop();
            p_stream_env->customer_capture_start = false;
        }

        p_stream_env->dma_irq_count = 0;
    }

    LOG_D("W-T-Audio:%s stop", __func__);
    return -1;
}

#ifdef ADVANCE_FILL_ENABLED
void wt_audio_stream_pre_fill_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,uint8_t pre_fill_seq)
{
    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_208M);
    af_pre_fill_handler(id, stream, pre_fill_seq);
    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
}

static inline bool wt_audio_stream_get_prefill_status(WT_AUD_PLAYBACK_STREAM_ENV_T* playback_env)
{
    return playback_env->is_doing_prefill;
}

static inline void wt_audio_stream_set_prefill_status(WT_AUD_PLAYBACK_STREAM_ENV_T* playback_env, bool status)
{
    playback_env->is_doing_prefill = status;
}
#endif

uint32_t wt_audio_playback_dma_irq_handler(uint8_t *buf, uint32_t len)
{
    // LOG_D("W-T-Audio:%s start", __func__);
    bool ret = false;
    uint32_t btclk; //hal slot -- 312.5us
    uint16_t btcnt; //hal  microsecond -- 0.5 us
    POSSIBLY_UNUSED uint32_t dma_irq_happening_time_us = 0; // for debug
    uint8_t adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t dma_base;

    WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env = wt_get_playback_stream_env();
    if (!p_stream_env)
    {
        memset(buf, 0, len);
        return len;
    }

#ifdef ADVANCE_FILL_ENABLED
    if (wt_audio_stream_get_prefill_status(p_stream_env))
    {
         wt_decoder_notify_decode_pkg((void*)p_stream_env,START_DECODER_PKG_MSG,0xFF);
         return len;
    }
#endif

    adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt, adma_ch&0xFF, dma_base);
        dma_irq_happening_time_us = bt_syn_ble_bt_time_to_bts(btclk, btcnt);
    }

    if (WT_PLAYBACK_STREAMING_TRIGGERED != p_stream_env->playback_state)
    {
        uint32_t curr_ticks = btdrv_syn_get_curr_ticks();
        LOG_I("W-T-Audio:playback triggered time = %d!", curr_ticks);
        wt_audio_update_playback_stream_state(p_stream_env,WT_PLAYBACK_STREAMING_TRIGGERED);
        wt_audio_stream_clr_trigger(p_stream_env->playback_trigger_channel);
    }

    //LOG_D("W-T-Audio:playback irq time = %u",dma_irq_happening_time_us);
    if ((customer_auido_cb) && (customer_auido_cb->pcm_playback_cb) && p_stream_env->customer_playback_start)
    {
        ret = wt_work_mode_func.get_playback_data(p_stream_env,buf);
        customer_auido_cb->pcm_playback_cb(buf,len);
        memset(buf, 0, len);
    }
    else
    {
        /* get playback PCM data */
        ret = wt_work_mode_func.get_playback_data(p_stream_env,buf);
        if (true != ret)
        {
            LOG_E("W-T-Audio:get playback pcm error!");
            memset(buf, 0, len);
        }
    }
    wt_decoder_notify_decode_pkg((void*)p_stream_env,START_DECODER_PKG_MSG,0xFF);

#ifdef  BTH_WT_AUDIO_DUMP_PLAYBACK
    audio_dump_clear_up();
    audio_dump_add_channel_data(0, buf, len / sizeof(int16_t));
    audio_dump_run();
#endif

#if WT_ENABLE_ENC
    //TRACE(2, "%s len %d", __func__, len);
    int16_t *pcm_buf = (int16_t *)buf;
    int32_t pcm_len = len / sizeof(int16_t);
    int32_t block_size = enc_block_size;

    for (int32_t i = 0; i < pcm_len; i += block_size)
    {
        speech_rx_process(&pcm_buf[i], &block_size);
    }
#endif
    //LOG_D("W-T-Audio:%s end", __func__);
    return 0;
}

static void wt_media_prepare_playback_trigger(uint8_t trigger_channel)
{
    LOG_D("W-T-Audio:prepare_playback_trigger");
    uint8_t adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t dma_base;

    af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch & 0xFF, dma_base);
    }
    else
    {
        LOG_I("W-T-Audio:error adma_ch HAL_DMA_CHAN_NONE %d", adma_ch);
    }

    btdrv_syn_trigger_codec_en(0);
    btdrv_syn_clr_trigger(trigger_channel);
    af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC, (enum AUD_STREAM_T)AUD_STREAM_PLAYBACK,trigger_channel);
    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
}


int wt_audio_playback_stream_start_handler(uint8_t device_id,WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env)
{
    LOG_D("W-T-Audio:d(%d) stream play back state:%d,start",device_id,p_stream_env->playback_state);
    if (WT_PLAYBACK_IDLE == p_stream_env->playback_state)
    {
        if (p_stream_env->playback_dec_info[device_id].decoder_handle == NULL)
        {
             wt_work_mode_func.playback_init(device_id,p_stream_env);
        }//playback is idle howevre decode hdl didn't delete if sevevral playback quit in the same time

        // start player
        app_sysfreq_req(APP_SYSFREQ_USER_AOB_PLAYBACK, APP_SYSFREQ_208M);
        af_set_priority(AF_USER_WT_PLAYBACK, osPriorityHigh);

        struct AF_STREAM_CONFIG_T stream_cfg;

        memset((void *)&stream_cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
        stream_cfg.bits         = (enum AUD_BITS_T)(p_stream_env->playback_stream_info.bits_depth);
        stream_cfg.channel_num  = (enum AUD_CHANNEL_NUM_T)(p_stream_env->playback_stream_info.num_channels);

        stream_cfg.io_path      = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.device       = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.sample_rate  = (enum AUD_SAMPRATE_T)p_stream_env->playback_stream_info.sample_rate;
#ifdef WT_PLAYBACK_MUL_CHANNEL
        // stream_cfg.channel_map  = (enum AUD_CHANNEL_MAP_T)( AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
#endif
        stream_cfg.vol          = walkie_talkie_volume_get();

        stream_cfg.data_size    = (uint32_t)(2 * p_stream_env->playback_stream_info.dma_chunk_size);

        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(p_stream_env->playback_stream_info.dma_buf_ptr);

        stream_cfg.handler = wt_audio_playback_dma_irq_handler;

        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, 0);

#ifdef BTH_WT_AUDIO_DUMP_PLAYBACK
        uint32_t dump_frame_len = uint32_t(stream_cfg.sample_rate * p_stream_env->playback_stream_info.frame_ms) /1000;
        LOG_I("W-T-Audio:frame len = %u",dump_frame_len);
        audio_dump_init(dump_frame_len, p_stream_env->playback_stream_info.bits_depth/8, 1);
#endif
#if WT_ENABLE_ENC
        app_overlay_select(APP_OVERLAY_HFP);
        speech_init_stream(AUD_STREAM_PLAYBACK, p_stream_env->playback_stream_info.sample_rate);
#endif

        p_stream_env->playback_trigger_channel = 0;
        wt_media_prepare_playback_trigger(p_stream_env->playback_trigger_channel);

        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

        wt_audio_update_playback_stream_state(p_stream_env, WT_PLAYBACK_INITIALIZED);
        if ((customer_auido_cb)&&(customer_auido_cb->playback_start))
        {
            struct WT_STREAM_CONFIG_T customer_stream_cfg;
            customer_stream_cfg.sample_rate = p_stream_env->playback_stream_info.sample_rate;
            customer_stream_cfg.num_channels = p_stream_env->playback_stream_info.num_channels;
            customer_stream_cfg.sample_rate = p_stream_env->playback_stream_info.bits_depth;
            customer_stream_cfg.vol = walkie_talkie_volume_get();
            customer_stream_cfg.frame_duration_ms = p_stream_env->playback_stream_info.frame_ms;
            customer_stream_cfg.pcm_size = p_stream_env->playback_stream_info.dma_chunk_size;
            p_stream_env->customer_playback_start = customer_auido_cb->playback_start(&customer_stream_cfg);
        }
    }
    else
    {
        if (p_stream_env->playback_dec_info[device_id].decoder_handle == NULL)
        {
            wt_work_mode_func.playback_init(device_id,p_stream_env);
        }
    }

    return 0;
}

void wt_audio_playback_irq_close()
{
    if (WT_PLAYBACK_IDLE != wt_audio_get_playback_stream_state())
    {
        WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env = wt_get_playback_stream_env();
        uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
        uint32_t dma_base;

        // stop player ...
        wt_audio_update_playback_stream_state(p_stream_env, WT_PLAYBACK_IDLE);
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if (adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
        }

        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, 0);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

        wt_audio_stream_clr_trigger(p_stream_env->playback_trigger_channel);

#if WT_ENABLE_ENC
        speech_deinit_stream(AUD_STREAM_PLAYBACK);
        app_overlay_unloadall();
#endif

        bt_drv_i2v_enable_sleep_for_bt_access();

        app_sysfreq_req(APP_SYSFREQ_USER_AOB_PLAYBACK, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_WT_PLAYBACK, osPriorityAboveNormal);

        if ((customer_auido_cb)&&(customer_auido_cb->playback_stop))
        {
            customer_auido_cb->playback_stop();
            p_stream_env->customer_playback_start = false;
        }
    }
}

static int wt_audio_playback_stream_stop_handler(uint8_t device_id,WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env)
{
    LOG_D("W-T-Audio:%s start",__func__);

    if (wt_work_mode_func.playback_deinit(device_id,p_stream_env))
    {
        wt_audio_playback_irq_close();
        LOG_D("W-T-Audio:%s end", __func__);
        return 0;
    }

    return -1;
}

static void wt_stream_configure_playback_trigger(WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env, uint8_t first_frame_ft)
{
    // wake up btcore to protect software trigger procedure
    bt_drv_i2v_disable_sleep_for_bt_access();
    uint8_t frame_rt = (first_frame_ft > p_stream_env->playback_stream_info.flush_timeout) ? 1 : first_frame_ft;

    /// "frame_rt" means the number of times the frame has been retransmitted
    uint32_t curr_ticks = btdrv_syn_get_curr_ticks();
    uint32_t trigger_delay = p_stream_env->playback_stream_info.dma_chunk_interval_us * (p_stream_env->playback_stream_info.flush_timeout - frame_rt) + 10;
    uint32_t tg_tick = curr_ticks + US_TO_BTCLKS(trigger_delay  *1000);
    LOG_I("W-T-Audio:set playback trigger curr_tick=%u tg_tick:%u frame_r:%ut trigger_delay=%d", curr_ticks, tg_tick, frame_rt , trigger_delay);

    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, (enum AUD_STREAM_T)AUD_STREAM_PLAYBACK,
                                AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, (enum AUD_STREAM_T)AUD_STREAM_PLAYBACK,
                                AF_CODEC_SYNC_TYPE_BT, true);

    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_set_tg_ticks(tg_tick, 0xFFFF, BT_TRIG_MASTER_ROLE,p_stream_env->playback_trigger_channel,1);
    btdrv_syn_trigger_codec_en(1);

    wt_audio_update_playback_stream_state(p_stream_env, WT_PLAYBACK_START_TRIGGERING);
}

void wt_audio_stream_receive_data(walkie_audio_data_t *audio_data)
{
    WT_AUD_PLAYBACK_STREAM_ENV_T* p_stream_env = wt_get_playback_stream_env();

    if (p_stream_env->playback_state == WT_PLAYBACK_IDLE)
    {
        LOG_W("W-T-Audio:playback not ready!");
        return;
    }

    wt_work_mode_func.store_received_packet(p_stream_env, audio_data);
    if (p_stream_env->playback_state < WT_PLAYBACK_START_TRIGGERING)
    {
#ifdef ADVANCE_FILL_ENABLED
        wt_audio_stream_set_prefill_status(p_stream_env, true);
        wt_audio_stream_pre_fill_handler(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK,PP_PANG);
        wt_audio_stream_set_prefill_status(p_stream_env, false);
#endif
        wt_stream_configure_playback_trigger(p_stream_env, audio_data->first_frame_rt);
    }
}

void wt_audio_stream_playback_start(uint8_t device_id)
{
     wt_audio_playback_stream_start_handler(device_id,&wt_audio_pb_stream_env);
}

void wt_audio_stream_playback_stop(uint8_t device_id)
{
    wt_audio_playback_stream_stop_handler(device_id,&wt_audio_pb_stream_env);
}

void wt_audio_stream_capture_stop(uint8_t device_id)
{
    wt_audio_capture_stream_stop_handler(&wt_audio_cap_stream_env);
}

void wt_audio_stream_capture_start(uint8_t device_id)
{
    wt_audio_capture_stream_start_handler(&wt_audio_cap_stream_env);
}

void wt_audio_stream_checker_timer_timeout_cb(void const * ctx)
{
    wakie_talkie_set_speaking_status(false);
}

void wt_audio_stream_init(void)
{

    APP_WT_AUDIO_STREAM_INFO_T* p_cap_stream_info = &wt_audio_cap_stream_env.capture_info;
    APP_WT_AUDIO_STREAM_INFO_T* p_pb_stream_info = &wt_audio_pb_stream_env.playback_stream_info;
    //app_overlay_select(APP_OVERLAY_OPUS);
    memset((void*)&wt_audio_cap_stream_env,0,sizeof(WT_AUD_CAPTURE_STREAM_ENV_T));
    wt_audio_cap_stream_env.capture_stream_state = WT_CAPTURE_STREAM_IDLE;
    wt_audio_cap_stream_env.dma_irq_count = 0;
    p_cap_stream_info->num_channels = AUD_CHANNEL_NUM_1;
    p_cap_stream_info->bits_depth = AUD_BITS_16;
    p_cap_stream_info->frame_ms = PCM_FRAME_DURATION;
#if defined(CHIP_BEST1502X)
    p_cap_stream_info->frame_bitrate = 6000;
#else
    p_cap_stream_info->frame_bitrate = 12000;
#endif
    p_cap_stream_info->sample_rate = AUD_SAMPRATE_8000;
    p_cap_stream_info->vad_mode = VAD_OFF;
    p_cap_stream_info->max_cached_encoded_audio_count = APP_WT_AUDIO_ENCODED_FRAME_SAVE_NUMBER;
    p_cap_stream_info->encoded_frame_size = (p_cap_stream_info->frame_bitrate * PCM_FRAME_DURATION + 7999)/(1000*8);
    p_cap_stream_info->dma_chunk_interval_us = (uint32_t)p_cap_stream_info->frame_ms;
    p_cap_stream_info->burst_num = SDU_BURST_NUM;
    p_cap_stream_info->flush_timeout = FLUSH_TIMEOUT;
    p_cap_stream_info->dma_chunk_size =
        (uint32_t)((p_cap_stream_info->sample_rate *
                    (p_cap_stream_info->bits_depth/8)*
                    (p_cap_stream_info->dma_chunk_interval_us)*
                    p_cap_stream_info->num_channels)/(1000));
#ifdef SW_VAD_ENABLED
    WebRtcVad_effect_set(p_cap_stream_info->vad_mode,28280,NULL);
#endif
    LOG_I("W-T-Audio:sample_rate:%u,num_channels:%u,bits_depth:%u,dma_chunk_size = %u",
          p_cap_stream_info->sample_rate,p_cap_stream_info->num_channels,
          p_cap_stream_info->bits_depth,p_cap_stream_info->dma_chunk_size);

    memset((void*)&wt_audio_pb_stream_env,0,sizeof(WT_AUD_PLAYBACK_STREAM_ENV_T));
    wt_audio_pb_stream_env.playback_state = WT_PLAYBACK_IDLE;
    p_pb_stream_info->sample_rate = AUD_SAMPRATE_8000;
    p_pb_stream_info->num_channels = AUD_CHANNEL_NUM_1;
    p_pb_stream_info->bits_depth = AUD_BITS_16;
    p_pb_stream_info->frame_ms = PCM_FRAME_DURATION;
    p_pb_stream_info->dma_chunk_interval_us = (uint32_t)PCM_FRAME_DURATION;

    p_pb_stream_info->max_cached_encoded_audio_count = APP_WT_AUDIO_DATA_PACKET_NUM_LIMITER;
    p_pb_stream_info->encoded_frame_size = p_cap_stream_info->encoded_frame_size;
    p_pb_stream_info->dma_chunk_size = p_cap_stream_info->dma_chunk_size;
    p_pb_stream_info->burst_num = SDU_BURST_NUM;
    p_pb_stream_info->flush_timeout = FLUSH_TIMEOUT;
    enc_block_size = (uint16_t)(10 * p_cap_stream_info->sample_rate/(1000));

    wt_audio_cap_stream_env.encoder_func_list = wt_audio_codec_opus_encoder_funcs();
    wt_audio_pb_stream_env.decoder_func_list = wt_audio_codec_opus_decoder_funcs();
    
    wt_work_mode_func.init(&wt_audio_cap_stream_env,&wt_audio_pb_stream_env);

    wt_decoder_init();

    osTimerInit(wt_audio_cap_stream_env.voice_stream_checker_timer_def,
        wt_audio_stream_checker_timer_timeout_cb);
    wt_audio_cap_stream_env.voice_stream_checker_timer_id = \
        osTimerCreate(&wt_audio_cap_stream_env.voice_stream_checker_timer_def.os_timer_def,osTimerOnce,(void*)&wt_audio_cap_stream_env);
}

void wt_audio_stream_deinit(void)
{
    LOG_I("%s start",__func__);
    wt_work_mode_func.deinit(&wt_audio_cap_stream_env,&wt_audio_pb_stream_env);
    wt_decoder_deinit();
    osTimerDelete(wt_audio_cap_stream_env.voice_stream_checker_timer_id);
    memset((void*)&wt_audio_cap_stream_env,0,sizeof(WT_AUD_CAPTURE_STREAM_ENV_T));
    memset((void*)&wt_audio_pb_stream_env,0,sizeof(WT_AUD_PLAYBACK_STREAM_ENV_T));
    LOG_I("%s stop",__func__);
}

void wt_audio_customer_audio_fuc_cb_register(wt_customer_audio_func_t *cb)
{
    customer_auido_cb = cb;
}

void wt_audio_customer_audio_fuc_cb_ungister(void)
{
    customer_auido_cb = NULL;
}

void wt_auido_set_params(void *p_param)
{
    walkie_audio_params_t *param = (walkie_audio_params_t *)p_param;
    APP_WT_AUDIO_STREAM_INFO_T* p_cap_stream_info = &wt_audio_cap_stream_env.capture_info;
    APP_WT_AUDIO_STREAM_INFO_T* p_pb_stream_info = &wt_audio_pb_stream_env.playback_stream_info;

    if ((wt_audio_cap_stream_env.capture_stream_state == WT_CAPTURE_STREAM_IDLE)&&
        (wt_audio_pb_stream_env.playback_state == WT_PLAYBACK_IDLE))
    {
        uint32_t last_encoded_frame_size = p_cap_stream_info->encoded_frame_size;
        uint32_t last_dma_chunk_size = p_cap_stream_info->dma_chunk_size;
        if (param->codec_type == WALKIE_OPUS)
        {
            wt_audio_cap_stream_env.encoder_func_list = wt_audio_codec_opus_encoder_funcs();
            wt_audio_pb_stream_env.decoder_func_list = wt_audio_codec_opus_decoder_funcs();
            p_cap_stream_info->sample_rate = param->sample_rate;
            p_pb_stream_info->sample_rate = param->sample_rate;
            p_cap_stream_info->frame_ms = param->frame_ms;
            p_pb_stream_info->frame_ms = param->frame_ms;
            p_cap_stream_info->frame_bitrate = param->frame_bitrate;
            p_pb_stream_info->frame_bitrate = param->frame_bitrate;
            p_cap_stream_info->encoded_frame_size = (param->frame_bitrate * param->frame_ms + 7999)/(1000*8);
            p_pb_stream_info->encoded_frame_size = p_cap_stream_info->encoded_frame_size;
        }
        else if (param->codec_type == WALKIE_CODEC2)
        {
            wt_audio_pb_stream_env.decoder_func_list = NULL; //wt_audio_codec_codec2_decoder_funcs();
            wt_audio_cap_stream_env.encoder_func_list = NULL; //wt_audio_codec_codec2_encoder_funcs();
            p_cap_stream_info->sample_rate = AUD_SAMPRATE_8000;
            p_pb_stream_info->sample_rate = AUD_SAMPRATE_8000;
            p_cap_stream_info->frame_ms = 20;
            p_pb_stream_info->frame_ms = 20;
            p_cap_stream_info->frame_bitrate = 3200;
            p_pb_stream_info->frame_bitrate = 3200;
            p_cap_stream_info->encoded_frame_size = 8;
            p_pb_stream_info->encoded_frame_size = 8;
        }
        enc_block_size = (uint16_t)(10 * p_cap_stream_info->sample_rate/(1000));
        p_cap_stream_info->dma_chunk_interval_us = (uint32_t)param->frame_ms;
        p_cap_stream_info->dma_chunk_size =
                          (uint32_t)((p_cap_stream_info->sample_rate *
                          (p_cap_stream_info->bits_depth/8)*
                          (p_cap_stream_info->dma_chunk_interval_us)*
                          p_cap_stream_info->num_channels)/(1000));
        p_cap_stream_info->burst_num = param->burst_num;
        p_cap_stream_info->flush_timeout = param->flush_timeout;

        p_pb_stream_info->dma_chunk_interval_us = (uint32_t)param->frame_ms;
        p_pb_stream_info->dma_chunk_size = p_cap_stream_info->dma_chunk_size;
        p_pb_stream_info->playback_delay = param->frame_ms;
        p_pb_stream_info->burst_num = param->burst_num;
        p_pb_stream_info->flush_timeout = param->flush_timeout;

        if ((last_encoded_frame_size != p_cap_stream_info->encoded_frame_size)||
           (last_dma_chunk_size != p_cap_stream_info->dma_chunk_size))
        {
            wt_audio_cap_stream_env.encoder_func_list->deinit_buf(NULL);
            wt_work_mode_func.buffer_reinit(&wt_audio_cap_stream_env,&wt_audio_pb_stream_env);
        }
        LOG_I("W-T-Audio:set audio param codec=%d bitrate %d, BN=%x, FT=%X",param->codec_type,
            p_cap_stream_info->frame_bitrate, p_cap_stream_info->burst_num, p_cap_stream_info->flush_timeout);
    }else{
        LOG_I("W-T-Audio:can't set audio param capture_state %d,playback_state %d",
            wt_audio_cap_stream_env.capture_stream_state,wt_audio_pb_stream_env.playback_state);
    }
    LOG_I("W-T-Audio:sample_rate:%u,num_channels:%u,bits_depth:%u,dma_chunk_size = %u",
        p_cap_stream_info->sample_rate,p_cap_stream_info->num_channels,
        p_cap_stream_info->bits_depth,p_cap_stream_info->dma_chunk_size);
}

void wt_audio_reset_parameter(int bitrate, int duration, uint8_t burst_num, uint8_t flush_timeout)
{
    if ((wt_audio_cap_stream_env.capture_stream_state != WT_CAPTURE_STREAM_IDLE)
        || (wt_audio_pb_stream_env.playback_state != WT_PLAYBACK_IDLE))
    {
        LOG_W("W-T-Audio:playback & capture state %d %d not idle ,can't update",
        wt_audio_cap_stream_env.capture_stream_state,
        wt_audio_pb_stream_env.playback_state);
    }

    APP_WT_AUDIO_STREAM_INFO_T* p_cap_stream_info = &wt_audio_cap_stream_env.capture_info;
    APP_WT_AUDIO_STREAM_INFO_T* p_pb_stream_info = &wt_audio_pb_stream_env.playback_stream_info;

    uint32_t last_encoded_frame_size = p_cap_stream_info->encoded_frame_size;
    uint32_t last_dma_chunk_size = p_cap_stream_info->dma_chunk_size;

    p_cap_stream_info->frame_ms = duration;
    p_pb_stream_info->frame_ms = duration;
    p_cap_stream_info->frame_bitrate = bitrate;
    p_pb_stream_info->frame_bitrate = bitrate;
    p_cap_stream_info->encoded_frame_size = (bitrate * duration + 7999)/(1000*8);
    p_pb_stream_info->encoded_frame_size = p_cap_stream_info->encoded_frame_size;
    p_cap_stream_info->flush_timeout = flush_timeout;
    p_pb_stream_info->flush_timeout = flush_timeout;
    p_cap_stream_info->dma_chunk_interval_us = (uint32_t)duration;
    p_cap_stream_info->dma_chunk_size =
                      (uint32_t)((p_cap_stream_info->sample_rate *
                      (p_cap_stream_info->bits_depth/8)*
                      (p_cap_stream_info->dma_chunk_interval_us)*
                      p_cap_stream_info->num_channels)/(1000));
    p_cap_stream_info->burst_num = burst_num;

    p_pb_stream_info->dma_chunk_interval_us = (uint32_t)duration;
    p_pb_stream_info->dma_chunk_size = p_cap_stream_info->dma_chunk_size;
    p_pb_stream_info->burst_num = burst_num;

    if ((last_encoded_frame_size != p_cap_stream_info->encoded_frame_size)||
           (last_dma_chunk_size != p_cap_stream_info->dma_chunk_size))
    {
        wt_audio_cap_stream_env.encoder_func_list->deinit_buf(NULL);
        wt_work_mode_func.buffer_reinit(&wt_audio_cap_stream_env,&wt_audio_pb_stream_env);
    }
}

