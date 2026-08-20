/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifdef VOICE_SERVER

#include "app_voice_server_player.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "lockcqueue.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "app_bt_stream.h"
#include "app_audio.h"
#include "app_utils.h"
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "app_audio_trace.h"
#include "bt_drv_interface.h"
#include "hal_location.h"
#include "bts_core_if.h"
#include "voice_decoder.h"
#include "app_tws_ibrt_voice_analysis.h"
#include "app_tws_ibrt_voice_sync.h"
#include "app_bt_sync.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#ifdef __LOAD_PCM_FROM_FILE__
const static int g_emb_aud_data[] = {
#include "wav_16k_1ch_2s_sweepfreq.h"
};
static uint32_t g_emb_aud_cursor = 0;
static uint32_t g_emb_aud_len = 0;
#endif

#if defined(VOICE_STREAM_AUDIO_DUMP)
#include "audio_dump.h"
static uint32_t voice_pcm_dump_frame_len = 0 ;
static uint32_t voice_pcm_dump_channel_num =0 ;
static uint32_t voice_pcm_dump_sample_bytes =0 ;
#endif

#define PLAYBACK_SIZE (48*60*2*2)
#define TRIGGER_DELAY_TIME_MS (260)

static bool voice_server_started = false;
static uint8_t voice_device_id = 0;

#define ALIGNED4 ALIGNED(4)
static uint8_t ALIGNED4 playback_buf[PLAYBACK_SIZE];

static bool app_voice_server_trigger_enable = 0;
static uint32_t app_voice_server_trigger_checker = 0;
uint32_t tg_voice_server_trigger_start_time = 0;
uint32_t tg_voice_server_trigger_time = 0;
uint32_t app_voice_server_tg_tick = 0;
uint8_t voice_server_trigger_channel = APP_BT_SYNC_INVALID_CHANNEL;
static uint32_t voice_slave_detect_cnt = 0;
static APP_TWS_IBRT_VOICE_SYNC_TRIGGER_T app_ibrt_voice_synchronize_trigger;
static int voice_synchronize_need_discards_dma_cnt = 0;
static int voice_synchronize_dataind_cnt = 0;
#define MOBILE_LINK_VOICE_INFO_TRIG_DUMMY_DMA_CNT (3)
#define VOICE_SYNCHRONIZE_DATAIND_CNT_LIMIT (25)
#define SLOT_SIZE 625

static void app_voice_server_trigger_timeout_cb(void const *n);
osTimerDef(APP_VOICE_SERVER_TRIGGER_TIMEOUT, app_voice_server_trigger_timeout_cb);
osTimerId app_voice_server_trigger_timeout_id = NULL;
#define APP_VOICE_SERVER_TRIGGER_TIMEROUT (2000)
#define VOICE_SERVER_PLAYBACK_WATER_LINE (1)


static APP_VOICE_SERVER_TRIGGER_CHECKER_TRIGOK_CB app_voice_server_trigger_checker_trigok_fn = NULL;
static enum BT_VOICE_SERVER_TRIGGER_STATUS_T voice_server_trigger_status = BT_VOICE_SERVER_TRIGGER_STATUS_NULL;

void app_voice_server_set_device_id(uint8_t device_id)
{
    voice_device_id = device_id;
}

uint8_t app_voice_server_get_device_id(void)
{
    return voice_device_id;
}

uint32_t app_voice_server_get_dma_buffer_delay_us(void)
{
    uint32_t dma_buffer_delay_us = 0;
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;

    if (!af_stream_get_cfg(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg, false)){
        if (stream_cfg->bits <= AUD_BITS_16){
            dma_buffer_delay_us = stream_cfg->data_size/stream_cfg->channel_num/2*1000000LL/stream_cfg->sample_rate;
        }else{
            dma_buffer_delay_us = stream_cfg->data_size/stream_cfg->channel_num/4*1000000LL/stream_cfg->sample_rate;
        }
    }
    return dma_buffer_delay_us;
}

uint32_t app_voice_server_get_dma_buffer_samples(void)
{
    uint32_t dma_buffer_delay_samples = 0;
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (stream_route_info.output_route_info)
    {
        return stream_route_info.buffer_samples/2;
    }
    else
#endif
    {
        if (!af_stream_get_cfg(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg, false)){
            if (stream_cfg->bits <= AUD_BITS_16){
                dma_buffer_delay_samples = stream_cfg->data_size/stream_cfg->channel_num/2/2;
            }else{
                dma_buffer_delay_samples = stream_cfg->data_size/stream_cfg->channel_num/4/2;
            }
        }
    }

    return dma_buffer_delay_samples;
}

int app_ibrt_voice_master_detect_next_packet_cb(uint8_t device_id, unsigned char *buf, unsigned int len)
{
    uint32_t trigger_status = app_voice_server_trigger_status_get();
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    int32_t dma_buffer_samples = app_voice_server_get_dma_buffer_samples();
    bool start_ibrt_onprocess = (app_ibrt_conn_is_ibrt_idle(&curr_device->remote) ? false : true);
    uint8_t mobile_mode = app_ibrt_conn_get_mobile_mode(&curr_device->remote);

    if (trigger_status != BT_VOICE_SERVER_TRIGGER_STATUS_INIT) {
        if (BT_VOICE_SERVER_TRIGGER_STATUS_NULL == trigger_status) {
            TRACE(0, "[MASTER] audio not ready skip it");
        } else {
            TRACE(0, "[MASTER] unhandle status:%d", trigger_status);
            app_voice_server_force_retrigger(RETRIGGER_BY_UNKNOW);
        }
        return 0;
    }

    if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote)) {
        TRACE(0, "[MASTER]cache ok but is_ibrt_master_connected:%d",
                    bts_bt_if_is_dev_link_connected(&curr_device->remote));
        app_voice_server_force_retrigger(RETRIGGER_BY_ROLE_MISMATCH);
        return 0;
    }

    if (!start_ibrt_onprocess) {
        if (mobile_mode == IBRT_SNIFF_MODE) {
            //flush all
            TRACE(0, "[MASTER] cache skip delay dma trigger1");
            return 0;
        }
        TRACE(0, "[MASTER] cache ok use dma trigger1");
        voice_server_detect_next_packet_callback_register(NULL);
        app_voice_server_trigger_start(device_id, 0);
        return 0;
    } else {
        //flush all
        TRACE(0, "[MASTER] ibrt_onprocess:%d wait_rsp:%d",
                            start_ibrt_onprocess,
                            app_ibrt_waiting_cmd_rsp());
        return 0;
    }
    uint8_t tws_link_mode = bts_tws_if_get_tws_link_mode();
    if (tws_link_mode == IBRT_SNIFF_MODE || mobile_mode == IBRT_SNIFF_MODE) {
        //flush all
        TRACE(0, "[MASTER] %x %x delay dma trigger2", tws_link_mode, mobile_mode);
        return 0;
    }

#ifdef VOICE_SERVER_PLAYBACK_WATER_LINE
    uint32_t dest_waterline_samples = 0;
    uint32_t list_samples = 0;
    uint32_t waterline = VOICE_SERVER_PLAYBACK_WATER_LINE;
    if (voice_server_retrigger_is_on_process()) {
        waterline += VOICE_SERVER_PLAYBACK_WATER_LINE;
    }
    dest_waterline_samples = dma_buffer_samples * waterline;
    voice_server_convert_list_to_samples(&list_samples);
    if (list_samples < dest_waterline_samples) {
        TRACE_AUD_STREAM_I("[MASTER] cache skip samples:%d/%d waterline:%d",
                    list_samples, dest_waterline_samples, VOICE_SERVER_PLAYBACK_WATER_LINE);
        return 0;
    }
#endif

    if (bts_bt_if_is_dev_link_connected(&curr_device->remote)) {
        voice_server_detect_next_packet_callback_register(NULL);
        app_voice_server_trigger_start(device_id, 0);
    }

    return 0;
}

int app_ibrt_voice_master_detect_next_packet_start(void)
{
    TRACE(0, "[VOICE][MASTER] start");
    voice_server_detect_next_packet_callback_register(app_ibrt_voice_master_detect_next_packet_cb);
    return 0;
}


int app_ibrt_voice_slave_detect_next_packet_cb(uint8_t device_id, unsigned char *buf, unsigned int len)
{
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (bts_bt_if_is_dev_link_connected(&curr_device->remote)){
        TRACE(0, "[AUTO_SYNC][SLAVE] detect_next_packet ok but is_ibrt_master_connected:%d mismatch packet_cnt:%d\n", bts_bt_if_is_dev_link_connected(&curr_device->remote),
                                                                                voice_slave_detect_cnt);
        voice_slave_detect_cnt = 0;
        app_voice_server_force_retrigger(RETRIGGER_BY_ROLE_MISMATCH);
    } else {
        TRACE(0, "[AUTO_SYNC][SLAVE] detect_next_packet cnt:%d\n", voice_slave_detect_cnt);
    }
    return 0;
}

int app_ibrt_voice_slave_detect_next_packet_start()
{
    TRACE(0, "[VOICE][SLAVE] start");
    voice_slave_detect_cnt = 0;
    voice_server_detect_next_packet_callback_register(app_ibrt_voice_slave_detect_next_packet_cb);
    return 0;
}

uint8_t app_voice_server_start(void)
{
    uint32_t ret = 0;
    uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t POSSIBLY_UNUSED dma_base;
    bt_bdaddr_t *mobile_addr = NULL;
    uint8_t device_id = app_voice_server_get_device_id();
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    struct AF_STREAM_CONFIG_T stream_cfg;

    if(voice_server_started != false)
    {
        TRACE(0, "Voice server has been started!");
        return -1;
    }
    voice_server_started = true;

    app_voice_server_trigger_checker_init();
    app_voice_server_trigger_checker_set_cb(app_voice_server_trigger_success);

    mobile_addr = &curr_device->remote;
    if (bts_bt_if_get_dev_link_mode(mobile_addr) == IBRT_SNIFF_MODE)
    {
        bts_bt_if_dev_link_exit_sniff_mode(mobile_addr);
    }
    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_SERVER, VOICE_SERVER_FREQ_CLOCK);
    af_set_priority(AF_USER_VOICE_SERVER, osPriorityHigh);

    // config voice server playback stream
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    stream_cfg.bits = AUD_BITS_16;
    stream_cfg.channel_map = (AUD_CHANNEL_MAP_T)AUD_CHANNEL_MAP_CH0;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
    stream_cfg.sample_rate = AUD_SAMPRATE_48000;
    stream_cfg.device = AUD_STREAM_USE_INT_CODEC3;
    stream_cfg.vol = TGT_VOLUME_LEVEL_12;
    stream_cfg.handler = bt_voice_server_playback_handler;
    stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.data_ptr = playback_buf;
    stream_cfg.data_size = PLAYBACK_SIZE;
    uint32_t sample_bytes = stream_cfg.bits <= AUD_BITS_16? 2: 4;
    uint32_t dmaIntervalus =
        stream_cfg.data_size / stream_cfg.channel_num / sample_bytes * 1000000LL
        / stream_cfg.sample_rate / 2;

    TRACE(4, "playback %d-%d-%d, data_size:%d dmaInterval:%d us",
                                    stream_cfg.sample_rate,
                                    stream_cfg.bits,
                                    stream_cfg.channel_num,
                                    stream_cfg.data_size,
                                    dmaIntervalus);

    ret = af_stream_open(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

#if defined(VOICE_STREAM_AUDIO_DUMP)
    voice_pcm_dump_sample_bytes = sizeof(int16_t);
    voice_pcm_dump_channel_num = stream_cfg.channel_num;
    voice_pcm_dump_frame_len = stream_cfg.data_size / 2 / voice_pcm_dump_sample_bytes / voice_pcm_dump_channel_num;
    audio_dump_init(voice_pcm_dump_frame_len, voice_pcm_dump_sample_bytes, 1);
#endif

    APP_TWS_IBRT_VOICE_SYNC_CFG_T sync_config;
    sync_config.factor_reference  = TWS_IBRT_VOICE_SYNC_FACTOR_REFERENCE;
    sync_config.factor_fast_limit = TWS_IBRT_VOICE_SYNC_FACTOR_FAST_LIMIT;
    sync_config.factor_slow_limit = TWS_IBRT_VOICE_SYNC_FACTOR_SLOW_LIMIT;;
    sync_config.dead_zone_us      = TWS_IBRT_VOICE_SYNC_DEAD_ZONE_US;
    app_tws_ibrt_voice_sync_reconfig(&sync_config);

    // This might use all of the rest buffer in the mempool,
    // so it must be the last configuration before starting stream.
    VOICE_SERVER_OUTPUT_CONFIG_T output_config;
    output_config.sample_rate = stream_cfg.sample_rate;
    output_config.num_channels = 2;
    output_config.bits_depth = stream_cfg.bits;
    output_config.frame_samples = app_voice_server_get_dma_buffer_samples();
    output_config.factor_reference = TWS_IBRT_VOICE_SYNC_FACTOR_REFERENCE;
    voice_server_init(&output_config);

    app_tws_ibrt_voice_analysis_interval_set(VOICE_ANALYSIS_INTERVAL);
    app_tws_ibrt_voice_analysis_start(0, VOICE_ANALYSIS_CHECKER_INTERVEL_INVALID);
    app_tws_ibrt_voice_sync_start();

    voice_server_start();
    af_stream_dma_tc_irq_enable(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    adma_ch = af_stream_get_dma_chan(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
    }

    app_voice_server_trigger_init();
    if (bts_bt_if_is_dev_link_connected(&curr_device->remote))
    {
        app_ibrt_voice_master_detect_next_packet_start();
    }
    else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
    {
        app_ibrt_voice_slave_detect_next_packet_start();
    }

    ret = af_stream_start(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

#ifdef __LOAD_PCM_FROM_FILE__
    g_emb_aud_cursor = 0;
    g_emb_aud_len = sizeof(g_emb_aud_data);
#endif

    app_voice_server_trigger_checker_start();
    return ret;
}

uint8_t app_voice_server_stop(void)
{
    uint32_t ret = 0;
    uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t POSSIBLY_UNUSED dma_base;

    if(voice_server_started != true)
    {
        TRACE(0, "Voice server has not been started!");
        return -1;
    }
    voice_server_started = false;
    app_tws_ibrt_voice_analysis_stop();
    app_tws_ibrt_voice_sync_stop();
    voice_server_stop();

    af_stream_dma_tc_irq_disable(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    adma_ch = af_stream_get_dma_chan(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    dma_base = af_stream_get_dma_base_addr(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
    }

    if(APP_BT_SYNC_INVALID_CHANNEL != voice_server_trigger_channel)
    {
        btdrv_syn_clr_trigger(voice_server_trigger_channel);
        app_bt_sync_release_trigger_channel(voice_server_trigger_channel);
        voice_server_trigger_channel = APP_BT_SYNC_INVALID_CHANNEL;
    }

    ret = af_stream_stop(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    ret = af_stream_close(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK);
    af_set_priority(AF_USER_VOICE_SERVER, osPriorityAboveNormal);

    app_voice_server_trigger_checker_stop();
    app_voice_server_trigger_deinit();
    voice_server_deinit();

    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_SERVER, APP_SYSFREQ_32K);
    TRACE(1, "====> voice server off!");
    return ret;
}


void app_voice_server_trigger_start(uint8_t device_id, uint32_t delay_time_ms)
{
    uint32_t Delay_trigger_time;
    POSSIBLY_UNUSED uint32_t curr_ticks;
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;
    af_stream_get_cfg(VOICE_SERVER_STREAM_ID , AUD_STREAM_PLAYBACK, &stream_cfg, false);
    if (NULL == stream_cfg)
    {
        TRACE(1,"%s Fail!!!", __func__);
        return;
    }

#if defined(IBRT)
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (bts_bt_if_is_dev_link_connected(&curr_device->remote))
    {
        curr_ticks = bt_syn_get_curr_ticks(bts_bt_if_get_dev_acl_handle(&curr_device->remote));
    }
    else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
    {
        curr_ticks = bt_syn_get_curr_ticks(bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
        app_voice_server_tg_tick = delay_time_ms;
        voice_server_detect_next_packet_callback_register(NULL);
    }
    else
    {
        return;
    }
#else
    curr_ticks = btdrv_syn_get_curr_ticks();
#endif
    Delay_trigger_time = TRIGGER_DELAY_TIME_MS * 1000;
    TRACE(0,"[STRM_TRIG][VOICE_SERVER][START] init(%d)-->set_delay_trig_time(%d) %d us",curr_ticks, (uint32_t)US_TO_BTCLKS(TRIGGER_DELAY_TIME_MS * 1000), TRIGGER_DELAY_TIME_MS * 1000);
    app_voice_server_set_trigger_time((uint32_t)Delay_trigger_time);

}

void app_voice_server_trigger_init(void)
{
    voice_server_trigger_channel =
        app_bt_sync_get_available_trigger_channel(APP_BT_SYNC_OP_MAX, APP_BT_SYNC_POLICY_DEFAULT);
    app_voice_server_set_trigger_time(0);
    af_codec3_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec3_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);

    app_voice_server_trigger_status_set(BT_VOICE_SERVER_TRIGGER_STATUS_INIT);
}

void app_voice_server_trigger_deinit(void)
{
    app_voice_server_set_trigger_time(0);
}

int app_voice_server_trigger_success(uint32_t trigger_checker)
{
    //app_voice_server_trigger_checker_stop();
    return 0;
}

void app_voice_server_update_trigger_time(uint32_t trigger_time_us)
{
    tg_voice_server_trigger_time = trigger_time_us;
}

void app_voice_server_set_trigger_time(uint32_t trigger_time_us)
{
    uint32_t curr_ticks = 0;
    uint32_t tg_acl_trigger_offset_time = 0;
    uint32_t tg_acl_trigger_time = 0;
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(voice_device_id);
    //wake up btcore to protect software trigger procedure
    bt_drv_i2v_disable_sleep_for_bt_access();

    if (trigger_time_us){
#if defined(IBRT)
        uint16_t conhandle = BT_INVALID_CONN_HANDLE;
        if (bts_bt_if_is_dev_link_connected(&curr_device->remote)){
            conhandle = bts_bt_if_get_dev_acl_handle(&curr_device->remote);

            curr_ticks = bt_syn_get_curr_ticks(conhandle);
        }else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote)){
            conhandle = bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote);
            curr_ticks = bt_syn_get_curr_ticks(conhandle);
        }else{
            return;
        }
#else
        uint16_t conhandle = 0xffff;
        conhandle = app_bt_get_conhandle_by_device_id(&curr_device->remote);
        curr_ticks = bt_syn_get_curr_ticks(conhandle);
#endif

        btdrv_syn_clr_trigger(voice_server_trigger_channel);

        btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
        TRACE(0,"[STRM_TRIG][VOICE_SERVER][SETTIME] init(%d)-->set_trig_time(%d) %dus",curr_ticks, (uint32_t)US_TO_BTCLKS(trigger_time_us), trigger_time_us);

        if(bts_tws_if_is_tws_link_connected())
        {
            if(bts_bt_if_is_dev_link_connected(&curr_device->remote))
            {
                tg_acl_trigger_offset_time = US_TO_BTCLKS(trigger_time_us);
                tg_acl_trigger_time = curr_ticks + tg_acl_trigger_offset_time;
                tg_voice_server_trigger_time = tg_acl_trigger_time;
                tg_voice_server_trigger_start_time = curr_ticks;

                af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC3, AUD_STREAM_PLAYBACK, voice_server_trigger_channel);
                bt_syn_set_tg_ticks(tg_voice_server_trigger_time, conhandle, BT_TRIG_SLAVE_ROLE, voice_server_trigger_channel, false);

                app_ibrt_send_ext_cmd_voice_set_trigger(tg_voice_server_trigger_time);
                TRACE_AUD_STREAM_I("[%s] MASTER trigger ticks [%08x]-->[%08x]",__func__, curr_ticks, tg_voice_server_trigger_time);
            }
            else if(!bts_bt_if_is_dev_link_connected(&curr_device->remote))
            {
                if (app_voice_server_tg_tick <= curr_ticks)
                {
                    TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][IBRT] synchronize tick failed:%x->%x", curr_ticks, app_voice_server_tg_tick);
                    TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][IBRT] force_audio_retrigger");
                    voice_server_retrigger_set_on_process(false);
                    app_voice_server_force_retrigger(RETRIGGER_BY_TRIGGER_FAIL);
                    return;
                }
                TRACE_AUD_STREAM_I("IBRT slave curr_ticks:%d ,tg_ticks:%d ,delay_time:%d us", curr_ticks, app_voice_server_tg_tick , (uint32_t)BTCLKS_TO_US(app_voice_server_tg_tick - curr_ticks));
                tg_acl_trigger_offset_time = app_voice_server_tg_tick - curr_ticks;
                tg_acl_trigger_time = curr_ticks + tg_acl_trigger_offset_time;
                tg_voice_server_trigger_time = tg_acl_trigger_time;
                tg_voice_server_trigger_start_time = curr_ticks;

                af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC3, AUD_STREAM_PLAYBACK, voice_server_trigger_channel);
                bt_syn_set_tg_ticks(tg_voice_server_trigger_time, conhandle, BT_TRIG_SLAVE_ROLE, voice_server_trigger_channel, false);
            }
            else{
                TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][IBRT] Mobile not connect!");
                return;
            }
        }
        else{
            tg_acl_trigger_offset_time = US_TO_BTCLKS(trigger_time_us);
            tg_acl_trigger_time = curr_ticks + tg_acl_trigger_offset_time;
            tg_voice_server_trigger_time = tg_acl_trigger_time;
            tg_voice_server_trigger_start_time = curr_ticks;

            af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC3, AUD_STREAM_PLAYBACK, voice_server_trigger_channel);
            bt_syn_set_tg_ticks(tg_voice_server_trigger_time, conhandle, BT_TRIG_SLAVE_ROLE, voice_server_trigger_channel, false);
        }

        af_set_voice_server_irq_notification(app_voice_server_playback_irq_notification);
        app_voice_server_trigger_status_set(BT_VOICE_SERVER_TRIGGER_STATUS_WAIT);
    }else{
        tg_voice_server_trigger_start_time = 0;
        tg_voice_server_trigger_time = 0;
        btdrv_syn_clr_trigger(voice_server_trigger_channel);
        bt_syn_cancel_tg_ticks(voice_server_trigger_channel);
        af_set_voice_server_irq_notification(NULL);
        app_voice_server_trigger_status_set(BT_VOICE_SERVER_TRIGGER_STATUS_NULL);
        TRACE(0,"[STRM_TRIG][VOICE_SERVER][SETTIME] trigger clear");
    }
    //Enable btc sleep!
    bt_drv_i2v_enable_sleep_for_bt_access();
}

void app_voice_server_trigger_status_set(enum BT_VOICE_SERVER_TRIGGER_STATUS_T status)
{
    TRACE(0,"[STRM_TRIG][VOICE_SERVER] status %d->%d", voice_server_trigger_status,status);
    voice_server_trigger_status = status;
}

enum BT_VOICE_SERVER_TRIGGER_STATUS_T app_voice_server_trigger_status_get(void)
{
    //TRACE(1,"voice_server_trigger_stauts_get:%d", voice_server_trigger_status);
    return voice_server_trigger_status;
}

void app_voice_server_playback_irq_notification(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if (id != VOICE_SERVER_STREAM_ID || stream != AUD_STREAM_PLAYBACK) {
        return;
    }
    app_voice_server_trigger_result(voice_device_id);
}

void app_voice_server_trigger_result(uint8_t device_id)
{
    POSSIBLY_UNUSED uint32_t curr_ticks = 0;

    if(tg_voice_server_trigger_time){
#if defined(IBRT)
        POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
        if (bts_bt_if_is_dev_link_connected(&curr_device->remote)){
            curr_ticks = bt_syn_get_curr_ticks(bts_bt_if_get_dev_acl_handle(&curr_device->remote));
            bt_syn_trig_checker(bts_bt_if_get_dev_acl_handle(&curr_device->remote));
        }else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote)){
            curr_ticks = bt_syn_get_curr_ticks(bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
            bt_syn_trig_checker(bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
        }else{
            TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][RESULT] mobile_link:%d %04x ibrt_link:%d %04x", \
                                       bts_bt_if_is_dev_link_connected(&curr_device->remote), \
                                       bts_bt_if_get_dev_acl_handle(&curr_device->remote), \
                                       bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote), \
                                       bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
        }
#else
        curr_ticks = btdrv_syn_get_curr_ticks();
#endif
        TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][RESULT] tg_trig_diff:%d trig_diff:%d", (uint32_t)BTCLKS_TO_US(curr_ticks-tg_voice_server_trigger_time),
                                              (uint32_t)BTCLKS_TO_US(curr_ticks-tg_voice_server_trigger_start_time));
        app_voice_server_set_trigger_time(0);
        app_bt_sync_release_trigger_channel(voice_server_trigger_channel);
        voice_server_trigger_channel = APP_BT_SYNC_INVALID_CHANNEL;
        app_voice_server_trigger_status_set(BT_VOICE_SERVER_TRIGGER_STATUS_OK);
        TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][RESULT] synchronize_ok!");
    }
}


int SRAM_TEXT_LOC app_voice_server_process_run(uint8_t *buf, uint32_t len)
{
    //used to process audio data!
    return 0;
}

uint32_t bt_voice_server_playback_handler(uint8_t *buf, uint32_t len)
{
    uint32_t ret = 0;
    uint8_t device_id = app_voice_server_get_device_id();
    app_voice_server_trigger_checker_handler(TRIGGER_CHECKER_VOICE_SERVER_PLAYERBLACK);
    memset(buf, 0, len);
#ifdef __LOAD_PCM_FROM_FILE__
    uint8_t *p_emb_data = (uint8_t *)(g_emb_aud_data);
    if (g_emb_aud_cursor + len <= g_emb_aud_len) {
        memcpy(buf, p_emb_data + g_emb_aud_cursor, len);
        g_emb_aud_cursor += len;
    } else {
        uint32_t remain_size = g_emb_aud_len - g_emb_aud_cursor;
        uint32_t restart_size = len - remain_size;
        //sanity check
        ASSERT((remain_size + restart_size) == len, "flexible_capture_dma_irq, len:0x%x-0x%x-0x%x",
            restart_size, remain_size, len);

        memcpy(buf, p_emb_data + g_emb_aud_cursor, remain_size);
        memcpy(buf + remain_size, p_emb_data, restart_size);
        g_emb_aud_cursor = restart_size;
    }
    //seq++;
#endif
    voice_playback_handler(device_id, buf, len);
    app_voice_server_process_run(buf, len);

#if defined(VOICE_STREAM_AUDIO_DUMP)
    audio_dump_clear_up();
    audio_dump_add_channel_data_from_multi_channels(0, buf, voice_pcm_dump_frame_len, voice_pcm_dump_channel_num, 0);
    audio_dump_run();
#endif

    return ret;
}

bool app_check_voice_server_isrun(void)
{
    bool ret = 0;
    if(app_voice_server_trigger_status_get() == BT_VOICE_SERVER_TRIGGER_STATUS_OK)
        ret = true;
    else
        ret = false;
    return ret;
}

int app_voice_server_trigger_checker_handler(uint32_t trigger_checker)
{
    bool trigger_ok = false;

    if (app_voice_server_trigger_enable){
        app_voice_server_trigger_checker |= trigger_checker;
        if (app_check_voice_server_isrun()){
                trigger_ok = true;
                voice_server_retrigger_set_on_process(false);
        }
        if (trigger_ok){
            TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][CHK] ok\n");
            if (app_voice_server_trigger_checker_trigok_fn){
                app_voice_server_trigger_checker_trigok_fn(trigger_checker);
            }
            app_voice_server_trigger_checker_stop();
        }
    }
    return 0;
}

int app_voice_server_trigger_checker_set_cb(APP_VOICE_SERVER_TRIGGER_CHECKER_TRIGOK_CB trigok_cb_fn)
{
    app_voice_server_trigger_checker_trigok_fn = trigok_cb_fn;
    return 0;
}

int app_voice_server_trigger_checker_init(void)
{
    if (app_voice_server_trigger_timeout_id == NULL){
        app_voice_server_trigger_enable = false;
        app_voice_server_trigger_checker = 0;
        app_voice_server_trigger_timeout_id = osTimerCreate(osTimer(APP_VOICE_SERVER_TRIGGER_TIMEOUT), osTimerOnce, NULL);
    }
    return 0;
}

int app_voice_server_trigger_checker_start(void)
{
    TRACE_AUD_STREAM_I("%s", __func__);
    app_voice_server_trigger_checker = 0;
    app_voice_server_trigger_enable = true;
    osTimerStart(app_voice_server_trigger_timeout_id, APP_VOICE_SERVER_TRIGGER_TIMEROUT);
    return 0;
}

int app_voice_server_trigger_checker_stop(void)
{
    app_voice_server_trigger_enable = false;
    app_voice_server_trigger_checker = 0;
    osTimerStop(app_voice_server_trigger_timeout_id);
    return 0;
}

static void app_voice_server_trigger_timeout_cb(void const *n)
{
    //need retrigger mechanism!
    TRACE_AUD_STREAM_I("[STRM_TRIG][VOICE_SERVER][CHK]timeout_cb\n");
    btdrv_syn_clr_trigger(voice_server_trigger_channel);
    app_bt_sync_release_trigger_channel(voice_server_trigger_channel);
    voice_server_trigger_channel = APP_BT_SYNC_INVALID_CHANNEL;
    if(voice_server_started != false)
    {
        voice_server_retrigger_set_on_process(false);
        app_voice_server_force_retrigger(RETRIGGER_BY_TRIGGER_FAIL);
    }
}

int app_bt_stream_ibrt_voice_synchronize_initsync_dataind_cb_v2(uint8_t device_id, unsigned char *buf, unsigned int len)
{
    bool synchronize_ok = false;
    bool discards_samples_finished = false;
    int dest_discards_samples = 0;
    uint32_t list_samples = 0;
    uint32_t curr_ticks = 0;
    VOICE_SERVER_HEADFRAME_INFO_T headframe_info;
    APP_TWS_IBRT_VOICE_SYNC_TRIGGER_T *sync_trigger = &app_ibrt_voice_synchronize_trigger;
    POSSIBLY_UNUSED struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    voice_synchronize_dataind_cnt++;
    if (bts_bt_if_is_dev_link_connected(&curr_device->remote)){
        TRACE(0, "[VOICE_SYNCV2] mobile_link is connect retrigger because role switch");
        app_voice_server_force_retrigger(RETRIGGER_BY_ROLE_SWITCH);
        return 0;
    }

    if (voice_synchronize_dataind_cnt >= VOICE_SYNCHRONIZE_DATAIND_CNT_LIMIT){
        TRACE(0, "[VOICE_SYNCV2] mobile_link is connect retrigger because CNT_LIMIT");
        app_voice_server_force_retrigger(RETRIGGER_BY_SYNCHRONIZE_CNT_LIMIT);
        return 0;
    }

    dest_discards_samples = app_voice_server_get_dma_buffer_samples()*voice_synchronize_need_discards_dma_cnt;
    voice_server_convert_list_to_samples(&list_samples);
    if ((int)list_samples >= dest_discards_samples){
        discards_samples_finished = true;
        voice_server_discards_samples(dest_discards_samples);
    }
    voice_server_decoder_headframe_info_get(&headframe_info);
    TRACE(0, "[VOICE_SYNCV2] sample:%d->%d seq:%d sub_seq:%d/%d",
                                                      list_samples,dest_discards_samples,
                                                      headframe_info.sequenceNumber,
                                                      headframe_info.curSubSequenceNumber,
                                                      headframe_info.totalSubSequenceNumber);

    if (discards_samples_finished){
        uint32_t lock = int_lock();
        bool trig_valid = false;
        curr_ticks = bt_syn_get_curr_ticks(bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
        if (sync_trigger->trigger_time > curr_ticks){
            trig_valid =  true;
            af_set_voice_server_irq_notification(app_voice_server_playback_irq_notification);
        }else{
            TRACE(0, "[VOICE_SYNCV2] trig:%x/%x", curr_ticks, sync_trigger->trigger_time);
        }
        if (trig_valid){
            synchronize_ok = true;
            btdrv_syn_clr_trigger(voice_server_trigger_channel);
            btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
            af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC3, AUD_STREAM_PLAYBACK, voice_server_trigger_channel);
            bt_syn_set_tg_ticks(sync_trigger->trigger_time, bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote), BT_TRIG_SLAVE_ROLE,voice_server_trigger_channel,false);
        }
        int_unlock(lock);
        if (trig_valid){
            app_tws_ibrt_voice_analysis_start(sync_trigger->handler_cnt, VOICE_ANALYSIS_CHECKER_INTERVEL_INVALID);
            app_tws_ibrt_voice_sync_start();
            app_tws_ibrt_voice_sync_new_reference(sync_trigger->factor_reference);
            TRACE(0, "[VOICE_SYNCV2] trigger curr(%d)-->tg(%d)",
                                                                bt_syn_get_curr_ticks(bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote)),
                                                                sync_trigger->trigger_time);
            voice_synchronize_need_discards_dma_cnt = 0;
            voice_synchronize_dataind_cnt = 0;
            voice_server_detect_first_packet_clear();
            voice_server_detect_next_packet_callback_register(NULL);
            voice_server_detect_store_packet_callback_register(NULL);
            TRACE(0, "[VOICE_SYNCV2] synchronize_ok");
            return 0;
        }else{
            TRACE(0, "[VOICE_SYNCV2] synchronize_failed");
            app_voice_server_force_retrigger(RETRIGGER_BY_SYNC_FAIL);
            return 0;
        }
    }

    if (!synchronize_ok){
        voice_server_detect_first_packet();
    }
    return 0;
}

void app_bt_stream_ibrt_mobile_link_voice_info_receive(uint8_t device_id, APP_TWS_IBRT_VOICE_SYNC_TRIGGER_T *sync_trigger)
{
    uint32_t tg_tick = 0;
    uint32_t next_dma_cnt = 0;
    uint32_t diff_cnt = 0;
    VOICE_SERVER_LASTFRAME_INFO_T lastframe_info;
    VOICE_SERVER_SYNCFRAME_INFO_T sync_info;
    VOICE_SERVER_HEADFRAME_INFO_T headframe_info;
    APP_TWS_IBRT_VOICE_SYNC_TRIGGER_T *sync_trigger_loc = &app_ibrt_voice_synchronize_trigger;
    struct BT_DEVICE_T* POSSIBLY_UNUSED p_bt_device = app_bt_get_device(device_id);

    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] hdl:%d clk:%d cnt:%d seq:%d/%d/%d",
                                                                                    sync_trigger->handler_cnt,
                                                                                    sync_trigger->trigger_bt_clk,
                                                                                    sync_trigger->trigger_bt_cnt,
                                                                                    sync_trigger->audio_info.sequenceNumber,
                                                                                    sync_trigger->audio_info.curSubSequenceNumber,
                                                                                    sync_trigger->audio_info.totalSubSequenceNumber);

    if (voice_server_lastframe_info_get(&lastframe_info) < 0){
        TRACE(0, "[VOICE_SYNCV2][INFO_RECV] lastframe not ready mismatch_stopaudio");
        app_bt_stream_ibrt_voice_mismatch_stopaudio(device_id);
        return;
    }

    *sync_trigger_loc = *sync_trigger;

    sync_info.sequenceNumber = sync_trigger->audio_info.sequenceNumber;
    sync_info.timestamp = sync_trigger->audio_info.timestamp;
    sync_info.curSubSequenceNumber = sync_trigger->audio_info.curSubSequenceNumber;
    sync_info.totalSubSequenceNumber = sync_trigger->audio_info.totalSubSequenceNumber;
    sync_info.frame_samples = sync_trigger->audio_info.frame_samples;
    if(lastframe_info.sequenceNumber > sync_info.sequenceNumber) {
        diff_cnt = lastframe_info.sequenceNumber - sync_info.sequenceNumber;
        TRACE(0, "[VOICE_SYNCV2][INFO_RECV] seq %d/%d",lastframe_info.sequenceNumber, sync_info.sequenceNumber);
        goto _skip;
    }
    if (voice_server_synchronize_packet(&sync_info, VOICE_SERVER_SYNCFRAME_MASK_SEQ)){
        TRACE(0, "[VOICE_SYNCV2][INFO_RECV] synchronize_packe mismatch");
        app_voice_server_force_retrigger(RETRIGGER_BY_SYNC_MISMATCH);
        return;
    }

    voice_server_decoder_headframe_info_get(&headframe_info);
    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] sync with master packet step1 seq:%d sub_seq:%d/%d",
                                                                  headframe_info.sequenceNumber,
                                                                  headframe_info.curSubSequenceNumber,
                                                                  headframe_info.totalSubSequenceNumber);
    voice_server_discards_samples(lastframe_info.list_samples);
_skip:
    voice_server_decoder_headframe_info_get(&headframe_info);
    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] sync with master packet step2 seq:%d sub_seq:%d/%d",
                                                                  headframe_info.sequenceNumber,
                                                                  headframe_info.curSubSequenceNumber,
                                                                  headframe_info.totalSubSequenceNumber);

    uint32_t btclk;
    uint16_t btcnt;
    uint32_t mobile_master_clk = 0;
    uint16_t mobile_master_cnt = 0;
    int64_t mobile_master_us = 0;

#if defined(BT_CLK_UNIT_IN_HSLOT)
    btclk = btdrv_syn_get_curr_ticks();
#else
    btclk = btdrv_syn_get_curr_ticks()/2;
#endif
    btcnt = 0;
    app_tws_ibrt_voice_mobile_clkcnt_get(device_id, btclk, btcnt,
                                         &mobile_master_clk, &mobile_master_cnt);

    mobile_master_us = btdrv_clkcnt_to_us(mobile_master_clk,mobile_master_cnt);
    uint32_t rmt_mobile_master_clk = sync_trigger->trigger_bt_clk;
    uint16_t rmt_mobile_master_cnt = sync_trigger->trigger_bt_cnt;
    int64_t rmt_mobile_master_us = 0;
    int64_t tmp_mobile_master_us = 0;
    rmt_mobile_master_us = btdrv_clkcnt_to_us(rmt_mobile_master_clk,rmt_mobile_master_cnt);
    uint32_t dma_buffer_us = 0;

    dma_buffer_us = app_voice_server_get_dma_buffer_delay_us()/2;
    tmp_mobile_master_us = rmt_mobile_master_us;
    do{
        if (tmp_mobile_master_us - mobile_master_us >= 0){
            break;
        }
        tmp_mobile_master_us += dma_buffer_us;
        next_dma_cnt++;
    }while(1);

    if (diff_cnt > next_dma_cnt) {
        next_dma_cnt = diff_cnt;
        tmp_mobile_master_us = rmt_mobile_master_us + dma_buffer_us * (diff_cnt-1);
        voice_synchronize_need_discards_dma_cnt = 0;
    } else {
        next_dma_cnt += MOBILE_LINK_VOICE_INFO_TRIG_DUMMY_DMA_CNT;
        tmp_mobile_master_us += dma_buffer_us * (MOBILE_LINK_VOICE_INFO_TRIG_DUMMY_DMA_CNT-1);
        voice_synchronize_need_discards_dma_cnt = next_dma_cnt - 1 - diff_cnt;
    }
    voice_synchronize_dataind_cnt = 0;
    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] loc:%08x%08x rmt:%08x%08x tg:%08x%08x", (uint32_t)((uint64_t)mobile_master_us>>32U), (uint32_t)((uint64_t)mobile_master_us&0xffffffff),
                                                                             (uint32_t)((uint64_t)rmt_mobile_master_us>>32U), (uint32_t)((uint64_t)rmt_mobile_master_us&0xffffffff),
                                                                             (uint32_t)((uint64_t)tmp_mobile_master_us>>32U), (uint32_t)((uint64_t)tmp_mobile_master_us&0xffffffff));

    tmp_mobile_master_us = tmp_mobile_master_us/SLOT_SIZE;

    tg_tick = tmp_mobile_master_us * 2;
    tg_tick &= 0x0fffffff;

    sync_trigger_loc->trigger_type = APP_TWS_IBRT_VOICE_TRIGGER_TYPE_LOCAL;
    sync_trigger_loc->trigger_time = tg_tick;
    sync_trigger_loc->handler_cnt += next_dma_cnt;
    app_voice_server_update_trigger_time(tg_tick);
    voice_server_detect_next_packet_callback_register(app_bt_stream_ibrt_voice_synchronize_initsync_dataind_cb_v2);

    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] mobile clk:%x/%x tg:%x",
    bt_syn_get_curr_ticks(bts_ibrt_if_get_dev_ibrt_handle(&p_bt_device->remote))/2,mobile_master_clk,tg_tick/2);

    TRACE(0, "[VOICE_SYNCV2][INFO_RECV] master_us:%x/%x/%x dma_cnt:%d/%d", (int32_t)mobile_master_us, (int32_t)rmt_mobile_master_us, (int32_t)tmp_mobile_master_us,
                                                                         next_dma_cnt, sync_trigger_loc->handler_cnt);
}

static void app_ibrt_tws_sync_retrigger_voice_handler(void)
{
    voice_server_retrigger_set_on_process(true);
    app_voice_server_stop();
    app_voice_server_start();
}

static void app_ibrt_tws_sync_retrigger_voice_status_notify(uint32_t opCode,
    bool triStatus, bool triInfoSentStatus)
{
    if ((!triStatus) && (APP_BT_SYNC_OP_VOICE == opCode)) {
        // bt sync supervision timeout
        app_ibrt_tws_sync_retrigger_voice_handler();
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_VOICE, app_ibrt_tws_sync_retrigger_voice_handler,
    app_ibrt_tws_sync_retrigger_voice_status_notify);

int app_voice_server_force_retrigger(uint8_t retriggerType)
{
    VOICE_ANALYSIS_RETRIGGER_RET_TYPE_E ret = app_tws_ibrt_voice_retrigger();
    TRACE(0,"%s ret:%d", __func__, ret);
    if (VOICE_RETRIGGER_RET_TYPE_FAIL == ret) {
        app_ibrt_tws_sync_retrigger_voice_handler();
    }

    return 0;
}

int app_bt_stream_ibrt_voice_mismatch_stopaudio(uint8_t device_id)
{
    POSSIBLY_UNUSED struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);

    if (voice_server_started && !app_check_voice_server_isrun())
    {
        TRACE_AUD_STREAM_I("[VOICE][MISMATCH] stopaudio");
        if (bts_bt_if_is_dev_link_connected(&curr_device->remote))
        {
            TRACE_AUD_STREAM_I("[VOICE][MISMATCH] resume find role switch so force retrigger");
            app_voice_server_force_retrigger(RETRIGGER_BY_ROLE_SWITCH);
        }
        else
        {
            app_tws_ibrt_voice_sync_mismatch_resume_notify(device_id);
        }
    }
    else
    {
        TRACE_AUD_STREAM_I("[VOICE][MISMATCH] is not run");
        app_voice_server_force_retrigger(RETRIGGER_BY_ROLE_SWITCH);
    }

    return 0;
}
#endif
