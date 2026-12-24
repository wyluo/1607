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
 ****************************************************************************/
//#include "mbed.h"
#include <stdio.h>
#include <assert.h>

#include "cmsis_os.h"
#include "bluetooth_bt_api.h"
#include "tgt_hardware.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "af_stream_sw_gain.h"
#include "lockcqueue.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_overlay.h"
#include "analog.h"
#include "app_bt_stream.h"
#if !defined(NO_OVERLAY)
#include "app_overlay.h"
#endif
#include "app_audio.h"
#include "app_utils.h"
#include "app_bt.h"
#include "app_a2dp.h"
#include "app_hfp.h"
#ifdef ANC_APP
#include "app_anc.h"
#endif
#include "nvrecord_bt.h"
#include "nvrecord_env.h"
#include "nvrecord_dev.h"
#include "resample_coef.h"
#include "hal_codec.h"
#include "hal_i2s.h"
#include "hal_dma.h"
#include "hal_bootmode.h"
#include "bt_sco_stream.h"
#ifdef MEDIA_PLAYER_SUPPORT
#include "app_media_player.h"
#endif
#ifdef __FACTORY_MODE_SUPPORT__
#include "app_factory_audio.h"
#endif
#ifdef TX_RX_PCM_MASK
#include "hal_chipid.h"
#endif

#ifdef  __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

#ifdef __AI_VOICE__
#include "app_ai_voice.h"
#endif

#ifdef AI_AEC_CP_ACCEL
#include "app_ai_algorithm.h"
#endif
#ifdef A2DP_DSP
#include "mcu_dsp_hifi4_app.h"
#endif
#include "app_ring_merge.h"
#include "bt_drv.h"
#include "bt_drv_reg_op.h"
#include "hal_chipid.h"
#include "cqueue.h"
#include "audio_policy.h"
#include "audio_process.h"
#include "app_media_player.h"
#include "app_audio_trace.h"
#include "bt_sco_chain.h"
#include "bta_bt_api.h"
#include "bta_normal_audio_api.h"
#if defined(BT_SOURCE)
#include "bt_source.h"
#if defined(APP_USB_A2DP_SOURCE)
#include "btusb_audio.h"
#endif
#endif
#include "audio_dump.h"
#include "a2dp_decoder.h"

#if defined(__AUDIO_SPECTRUM__)
#include "audio_spectrum.h"
#endif

#include "bts_bt_if.h"
#include "app_bt_sync.h"

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_tws_ibrt_audio_analysis.h"
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "app_tws_ibrt_audio_sync.h"
#include "bts_module_if.h"
#undef MUSIC_DELAY_CONTROL
#endif

#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

#if defined(AUDIO_ANC_FB_ADJ_MC)
#include "adj_mc.h"
#include "fftfilt2.h"
#endif

#if defined(ANC_ASSIST_ENABLED)
#include "app_anc_assist.h"
#if defined(AUDIO_ADAPTIVE_EQ)
#include "app_voice_assist_adaptive_eq.h"
#endif
#if defined(AUDIO_ADJ_EQ)
#include "app_voice_assist_adj_eq.h"
#endif
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
#include "app_voice_assist_fir_lms.h"
#endif
#endif

#if defined(AUDIO_PCM_PLAYER)
#include "app_bt_stream_pcm_player.h"
#endif

#ifdef SPEECH_SIDETONE
#ifdef HW_SIDETONE_IIR_PROCESS
#include "sidetone_process.h"
extern const IIR_CFG_T * const  audio_sidetone_iir_cfg_list[];
int sidetone_opened=0;
#endif
#endif

#if defined(APP_USB_A2DP_SOURCE)
#include "btusb_audio.h"
#endif

#if (AUDIO_TRIGGER_VER < 2)
#include "audio_trigger_a2dp.h"
#include "audio_trigger_checker.h"
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "audio_trigger_ibrt.h"
#endif

#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif

#ifdef A2DP_DECODER_CROSS_CORE
#ifdef A2DP_DECODER_CROSS_CORE_USE_M55
#include "app_dsp_m55.h"
#elif A2DP_DECODER_CROSS_CORE_USE_HIFI
#if defined(BTH_AS_MAIN_MCU)
#include "rpc_bth_dsp.h"
#else
#include "rpc_m55_dsp.h"
#endif
#endif
#include "app_rpc_api.h"
extern "C" void a2dp_decoder_cc_cmd_cache_init(void);
extern "C" void a2dp_decoder_cc_common_set_cmd_cached(bool isTriggered);
#endif

#include "audio_manager.h"
#if defined(APP_LINEIN_A2DP_SOURCE)
#include "app_a2dp_source.h"
#endif

#if defined(SPA_AUDIO_ENABLE)
#include "spa_app_main.h"
#endif

#if defined(AUDIO_USER_PROCESS_EN) || defined(AUDIO_USER_FOCUS_CTRL)
#include "audio_user_process.h"
#endif
void app_bt_stream_set_ext_sco_data_path(void(*playback_cb)(uint8_t *buf, uint32_t len),
        uint32_t (*capture_cb)(uint8_t *buf, uint32_t len))
{
    bt_sco_stream_set_ext_sco_data_path(playback_cb, capture_cb);
}

// #define A2DP_STREAM_AUDIO_DUMP_AFTER_DECODER
// #define A2DP_STREAM_AUDIO_DUMP_AFTER_ALL_ALGO

#if defined(A2DP_STREAM_AUDIO_DUMP_AFTER_DECODER) && defined(A2DP_STREAM_AUDIO_DUMP_AFTER_ALL_ALGO)
#error "Only one macro can be defined!"
#endif

#if defined(A2DP_STREAM_AUDIO_DUMP_AFTER_DECODER) || defined(A2DP_STREAM_AUDIO_DUMP_AFTER_ALL_ALGO)
#define A2DP_STREAM_AUDIO_DUMP      (16)
#endif

#include "sysview/a2dp_sysview.h"

#if defined(A2DP_STREAM_AUDIO_DUMP)
static uint32_t g_a2dp_pcm_dump_frame_len = 0;
static uint32_t g_a2dp_pcm_dump_channel_num = 0;
static uint32_t g_a2dp_pcm_dump_sample_bytes = 0;
#if A2DP_STREAM_AUDIO_DUMP == 16
static int16_t g_a2dp_pcm_dump_buf[1024];
#endif
#endif

#include "audio_prompt_sbc.h"

#if defined(HW_DC_FILTER_WITH_IIR)
#include "hw_filter_codec_iir.h"
#include "hw_codec_iir_process.h"

static hw_filter_codec_iir_cfg POSSIBLY_UNUSED adc_iir_cfg = {
    .bypass = 0,
    .iir_device = HW_CODEC_IIR_ADC,
#if 1
    .iir_cfg = {
        .iir_filtes_l = {
            .iir_bypass_flag = 0,
            .iir_counter = 2,
            .iir_coef = {
                    {{0.994406, -1.988812, 0.994406}, {1.000000, -1.988781, 0.988843}}, // iir_designer('highpass', 0, 20, 0.7, 16000);
                    {{4.0, 0.0, 0.0}, {1.0, 0.0, 0.0}},
            }
        },
        .iir_filtes_r = {
            .iir_bypass_flag = 0,
            .iir_counter = 2,
            .iir_coef = {
                    {{0.994406, -1.988812, 0.994406}, {1.000000, -1.988781, 0.988843}},
                    {{4.0, 0.0, 0.0}, {1.0, 0.0, 0.0}},
            }
        }
    }
#else
    .iir_cfg = {
        .gain0 = 0,
        .gain1 = 0,
        .num = 1,
        .param = {
            {IIR_TYPE_HIGH_PASS, 0,   20.0,   0.7},
        }
    }
#endif
};

hw_filter_codec_iir_state *hw_filter_codec_iir_st;
#endif

#if defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST3003)|| \
     defined(CHIP_BEST1400) || defined(CHIP_BEST1402)   || defined(CHIP_BEST1000) || \
     defined(CHIP_BEST2000) || defined(CHIP_BEST3001)   || defined(CHIP_BEST2001) \

#undef AUDIO_RESAMPLE_ANTI_DITHER

#else
#define  AUDIO_RESAMPLE_ANTI_DITHER
#endif

#include "audio_cfg.h"

#include "app_bt_media_manager.h"

#include "string.h"
#include "hal_location.h"

#include "bt_drv_interface.h"

#include "audio_resample_ex.h"

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
#include "audio_process_pa_envelope.h"
#define SAMPLES_PER_MS(sr)      ((sr + 1000 - 1) / 1000)
#define TIME_MS_PER_ENVELOPE    (8)
#endif

#ifdef __THIRDPARTY
#include "app_thirdparty.h"
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
#include"anc_process.h"

#ifdef ANC_FB_MC_96KHZ
#define DELAY_SAMPLE_MC (29*2)     //  2:ch
#define SAMPLERATE_RATIO_THRESHOLD (4) //384 = 96*4
#else
#define DELAY_SAMPLE_MC (31*2)     //  2:ch
#define SAMPLERATE_RATIO_THRESHOLD (8) //384 = 48*8
#endif

static int32_t delay_buf_bt[DELAY_SAMPLE_MC];
#endif

enum PLAYER_OPER_T
{
    PLAYER_OPER_START,
    PLAYER_OPER_STOP,
    PLAYER_OPER_RESTART,
};


static int8_t stream_local_volume;
#ifdef AUDIO_LINEIN
int8_t stream_linein_volume;
#endif

struct btdevice_volume *btdevice_volume_p;
struct btdevice_volume default_stream_volume;
struct btdevice_volume current_btdevice_volume;

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
static enum AUD_BITS_T sample_size_play_bt;
static enum AUD_SAMPRATE_T sample_rate_play_bt;
static uint32_t data_size_play_bt;

static uint8_t *playback_buf_bt;
static uint32_t playback_size_bt;
static int32_t playback_samplerate_ratio_bt;

static uint8_t *playback_buf_mc;
static uint32_t playback_size_mc;
static enum AUD_CHANNEL_NUM_T  playback_ch_num_bt;
#ifdef AUDIO_ANC_FB_ADJ_MC
uint32_t adj_mc_capture_sample_rate;
#endif
#endif

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
static enum AUD_BITS_T lowdelay_sample_size_play_bt;
static enum AUD_SAMPRATE_T lowdelay_sample_rate_play_bt;
static uint32_t lowdelay_data_size_play_bt;
static enum AUD_CHANNEL_NUM_T  lowdelay_playback_ch_num_bt;
#endif

#define A2DP_SCO_TRIGGER_CHANNEL    0

#ifdef ADVANCE_FILL_ENABLED
extern bool is_doing_pre_fill;
#endif

static uint32_t a2dp_data_buf_size;

#ifdef AF_CALLBACK_USE_TMP_BUF
static uint8_t *g_af_play_tmp_buf = NULL;
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT

#define NOTIFY_RECEIVE_DATA_SIGNAL        0x01
#define A2DP_CHACE_DATA_NUM               0X02

typedef uint32_t (*bt_stream_read_callback)(uint8_t *data_ptr, uint32_t data_len);

extern void a2dp_audio_reg_store_data_ntf_cb(void *cb);
FRAM_TEXT_LOC uint32_t bt_a2dp_player_more_data(uint8_t *buf, uint32_t len);
static void app_bt_output_thread(const void *arg);

typedef struct
{
    // 0: player send,  1:device read
    uint8_t data_transfer_mode;
    void (*output_start)(uint32_t sample_rate, uint8_t bits_depth, uint8_t num_channels, uint32_t frame_samples, uint8_t vol);
    void (*output_stop)(void);
    void (*output_set_volume)(uint8_t vol);
    // data_transfer_mode = 0
    void (*output_data)(uint8_t *data_ptr, uint32_t data_len);
    // data_transfer_mode = 1
    void (*output_receive_ntf)(void);
    void (*output_reg_read_cb)(bt_stream_read_callback cb);
} app_bt_stream_output_device_info_t;

typedef struct
{
    uint8_t cache_pack_num;
    uint8_t codec_type;
    uint8_t *send_buf;
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;
    osThreadId output_thread_id;
    uint32_t buffer_samples;
    app_bt_stream_output_device_info_t *output_route_info;
} app_bt_stream_route_env_t;

static osThreadDef(app_bt_output_thread, osPriorityHigh, 1, (1024*2), "app_bt_decode_thread");
static app_bt_stream_route_env_t stream_route_info = {0};

static bool app_bt_stream_store_data_not_enough(void)
{
    if (stream_route_info.codec_type == BT_A2DP_CODEC_TYPE_SBC)
    {
        if (a2dp_audio_list_length_TWP() >= (a2dp_data_buf_size/1024))
            return true;
        else
            return false;
    }
    else
    {
        if (a2dp_audio_list_length_TWP())
            return true;
        else
            return false;
    }
}

static void app_bt_output_thread(const void *arg)
{
    osEvent evt;
    while(1)
    {
        evt = osSignalWait(NOTIFY_RECEIVE_DATA_SIGNAL, osWaitForever);

        if(stream_route_info.mutex_id == NULL)
        {
            return;
        }

        osMutexAcquire(stream_route_info.mutex_id, osWaitForever);
        if (!stream_route_info.buffer_samples)
        {
            osMutexRelease(stream_route_info.mutex_id);
            break;
        }

        if (evt.status == osEventSignal)
        {
            if(app_bt_stream_store_data_not_enough())
            {
                bt_a2dp_player_more_data(stream_route_info.send_buf,stream_route_info.buffer_samples);

                if (stream_route_info.output_route_info)
                {
                    stream_route_info.output_route_info->output_data(stream_route_info.send_buf, stream_route_info.buffer_samples);
                }
            }
        }

        osMutexRelease(stream_route_info.mutex_id);
    }
}

static void app_bt_notify_receive_bt_meida_data(void)
{
    if(stream_route_info.mutex_id == NULL)
    {
        return;
    }

    osMutexAcquire(stream_route_info.mutex_id, osWaitForever);
    if (stream_route_info.buffer_samples && app_bt_stream_store_data_not_enough())
    {
        if (stream_route_info.codec_type == BT_A2DP_CODEC_TYPE_SBC)
        {
            if (!(a2dp_audio_list_length_TWP()/(a2dp_data_buf_size/1024)))
            {
                osMutexRelease(stream_route_info.mutex_id);
                return;
            }
        }

        // stream_route_info.output_route_info->data_transfer_mode != 0
        if (stream_route_info.output_route_info
            && stream_route_info.output_route_info->data_transfer_mode)
        {
            stream_route_info.output_route_info->output_receive_ntf();
            osMutexRelease(stream_route_info.mutex_id);
            return;
        }

        // stream_route_info.output_route_info->data_transfer_mode == 0
        if(stream_route_info.cache_pack_num > A2DP_CHACE_DATA_NUM)
        {
            if (stream_route_info.output_thread_id)
            {
                osSignalSet(stream_route_info.output_thread_id, NOTIFY_RECEIVE_DATA_SIGNAL);
            }
        }
        else
        {
            stream_route_info.cache_pack_num++;
        }
    }
    osMutexRelease(stream_route_info.mutex_id);
}

static uint32 app_bt_stream_read_meida_data(uint8_t *data_ptr, uint32_t data_len)
{
    uint32_t read_data_len = 0;

    if(stream_route_info.mutex_id == NULL)
    {
        return read_data_len;
    }

    osMutexAcquire(stream_route_info.mutex_id, osWaitForever);
    if(stream_route_info.buffer_samples && app_bt_stream_store_data_not_enough())
    {
        bt_a2dp_player_more_data(data_ptr, data_len);
        read_data_len = data_len;
    }
    osMutexRelease(stream_route_info.mutex_id);

    return read_data_len;
}

static void app_bt_output_route_init(uint32_t sample_rate, uint8_t bits_depth, uint8_t num_channels, uint32_t frame_samples, uint8_t vol)
{
    TRACE(1,"app_bt_output_route_init start");

    stream_route_info.mutex_id = osMutexNew(&stream_route_info.mutex_attr);

    if (bits_depth <= AUD_BITS_16){
        stream_route_info.buffer_samples = a2dp_data_buf_size/num_channels/2;
    }else{
        stream_route_info.buffer_samples = a2dp_data_buf_size/num_channels/4;
    }

    if (stream_route_info.output_route_info)
    {
        TRACE(1,"route_init,ttransfer_mode %d", stream_route_info.output_route_info->data_transfer_mode);
        if(stream_route_info.output_route_info->data_transfer_mode)
        {
            TRACE(1,"route_init,read_data_func = 0x%p", app_bt_stream_read_meida_data);
            stream_route_info.output_route_info->output_reg_read_cb(app_bt_stream_read_meida_data);
        }
        else
        {
            stream_route_info.cache_pack_num = 0;
            stream_route_info.output_thread_id = osThreadCreate(osThread(app_bt_output_thread), NULL);
            TRACE(1,"route_init,thread_id 0x%p", stream_route_info.output_thread_id);
        }

        stream_route_info.output_route_info->output_start(sample_rate, bits_depth, num_channels, frame_samples, vol);
    }

    #if (A2DP_DECODER_VER == 2)
        a2dp_audio_store_packet_ntf_callback_register(app_bt_notify_receive_bt_meida_data);
    #else
        a2dp_audio_reg_store_data_ntf_cb((void *)app_bt_notify_receive_bt_meida_data);
    #endif
    TRACE(1,"app_bt_output_route_init end");

}

static void app_bt_output_route_deinit(void)
{
    TRACE(0,"app_bt_output_route_deinit start");
    osStatus evt;

#if (A2DP_DECODER_VER == 2)
    a2dp_audio_store_packet_ntf_callback_register(NULL);
#else
    a2dp_audio_reg_store_data_ntf_cb(NULL);
#endif

    osMutexAcquire(stream_route_info.mutex_id, osWaitForever);
    stream_route_info.buffer_samples   = 0;
    if(stream_route_info.output_thread_id)
    {
        evt = osThreadTerminate(stream_route_info.output_thread_id);
        if(evt == osOK) {
            stream_route_info.output_thread_id = NULL;
        }
    }
    osMutexRelease(stream_route_info.mutex_id);
    osMutexDelete(stream_route_info.mutex_id);

    stream_route_info.mutex_id = NULL;

    TRACE(0,"app_bt_output_route_deinit output_stop");
    if (stream_route_info.output_route_info)
    {
        stream_route_info.output_route_info->output_stop();
    }

    TRACE(0,"app_bt_output_route_deinit end");
}
#endif

POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_playing_device=NULL;
static app_bt_audio_stream_state_callback_t audio_chain_status_changed_cb = NULL;
void app_bt_audio_stream_changed_callback_register(app_bt_audio_stream_state_callback_t cb)
{
    audio_chain_status_changed_cb = cb;
}

void app_bt_audio_stream_callback(enum APP_BT_PLAYER_T player_status, uint8_t device_id)
{
    if(player_status == APP_BT_A2DP_PLAYER_START || player_status == APP_BT_SCO_PLAYER_START)
    {
        curr_playing_device = bt_adapter_get_device(device_id);
    }
    if(!curr_playing_device)
    {
        TRACE_AUD_STREAM_I("custom_cb:failed device fault!");
        return;
    }
    if(audio_chain_status_changed_cb == NULL)
    {
        TRACE_AUD_STREAM_I("custom_cb: faied not register!");
        return;
    }
    TRACE_AUD_STREAM_I("d%x custom_cb_action:%d!", curr_playing_device->device_id, player_status);
    if(audio_chain_status_changed_cb)
    {
        audio_chain_status_changed_cb(&curr_playing_device->remote, player_status);
    }
    if(player_status == APP_BT_A2DP_PLAYER_STOP || player_status == APP_BT_SCO_PLAYER_STOP)
    {
        curr_playing_device = NULL;
    }
}

static APP_STREAM_NOTIFY_TRIGGER_STATUS_CALLBACK app_stream_notify_trigger_status_callback = NULL;

extern void bt_media_clear_media_type(uint16_t media_type, int device_id);

uint8_t bt_a2dp_mode;

static RMT_A2DP_SINK_DEV_ONOFF_CALLBACK rmt_a2dp_sink_dev_onoff_cb = NULL;

void rmt_a2dp_sink_dev_onoff_callback_register(RMT_A2DP_SINK_DEV_ONOFF_CALLBACK onoff_cb)
{
    rmt_a2dp_sink_dev_onoff_cb = onoff_cb;
}

static RMT_A2DP_SINK_DEV_VOL_SET_CALLBACK rmt_a2dp_sink_dev_vol_set_cb = NULL;

void rmt_a2dp_sink_dev_vol_set_callback_register(RMT_A2DP_SINK_DEV_VOL_SET_CALLBACK vol_cb)
{
    rmt_a2dp_sink_dev_vol_set_cb = vol_cb;
}

extern "C" FRAM_TEXT_LOC uint8_t is_a2dp_mode(void)
{
    return bt_a2dp_mode;
}

#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON)
#define LHDC_EXT_FLAGS_JAS    0x01
#define LHDC_EXT_FLAGS_AR     0x02
#define LHDC_EXT_FLAGS_LLAC   0x04
#define LHDC_EXT_FLAGS_MQA    0x08
#define LHDC_EXT_FLAGS_MBR    0x10
#define LHDC_EXT_FLAGS_LARC   0x20
#define LHDC_EXT_FLAGS_V4     0x40
#define LHDC_SET_EXT_FLAGS(X) (lhdc_ext_flags |= X)
#define LHDC_CLR_EXT_FLAGS(X) (lhdc_ext_flags &= ~X)
#define LHDC_CLR_ALL_EXT_FLAGS() (lhdc_ext_flags = 0)
#endif

#define SYNCHRONIZE_NEED_DISCARDS_DMA_CNT 4

uint32_t app_bt_stream_get_dma_buffer_samples(void);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
extern "C" bool is_need_discards_samples;
#endif

int app_bt_stream_trigger_success(uint32_t trigger_checker)
{
#ifdef A2DP_PLAYER_PLAYBACK_WATER_LINE
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC) && is_need_discards_samples) {
        //limter to water line upper
        uint32_t list_samples = 0;
        uint32_t limter_water_line_samples = 0;
        A2DP_AUDIO_LASTFRAME_INFO_T lastframe_info;
        //uint32_t dest_discards_samples = app_bt_stream_get_dma_buffer_samples()/2 * SYNCHRONIZE_NEED_DISCARDS_DMA_CNT;
        if (a2dp_audio_lastframe_info_get(&lastframe_info)<0) {
            TRACE_AUD_STREAM_W("[STRM_TRIG][CHK] force retrigger");
            app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_DECODE_STATUS_ERROR);
            return 0;
        }

        limter_water_line_samples = (a2dp_audio_dest_packet_mut_get() * lastframe_info.list_samples);
        a2dp_audio_convert_list_to_samples(&list_samples);
        TRACE_AUD_STREAM_W("[STRM_TRIG][CHK] synchronize:%d/%d", list_samples, limter_water_line_samples);
    }
#endif
#endif

#if defined(BT_HFP_SUPPORT) && defined(SCO_DMA_SNAPSHOT)
    if (app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM)) {
        TRACE_AUD_STREAM_I("[STRM_TRIG] SCO clean trigger");
        btdrv_syn_clr_trigger(0);
        bt_syn_cancel_tg_ticks(0);
    }
#endif

    app_bt_stream_trigger_checker_stop();
    if (app_stream_notify_trigger_status_callback)
    {
        app_stream_notify_trigger_status_callback(true);
    }
    return 0;
}

static uint16_t gStreamplayer = APP_BT_STREAM_INVALID;

uint16_t app_bt_stream_gPlayer_get()
{
    return gStreamplayer;
}

uint32_t a2dp_audio_more_data(uint8_t codec_type, uint8_t *buf, uint32_t len);

enum AUD_SAMPRATE_T a2dp_sample_rate = AUD_SAMPRATE_48000;
#ifdef RB_CODEC
extern int app_rbplay_audio_onoff(bool onoff, uint16_t aud_id);
#endif

enum AUD_SAMPRATE_T bt_parse_music_sample_rate(uint32_t sbc_samp_rate)
{
    enum AUD_SAMPRATE_T sample_rate;
    sbc_samp_rate = sbc_samp_rate & A2D_STREAM_SAMP_FREQ_MSK;

    switch (sbc_samp_rate)
    {
        case A2D_SBC_IE_SAMP_FREQ_16:
//            sample_rate = AUD_SAMPRATE_16000;
//            break;
        case A2D_SBC_IE_SAMP_FREQ_32:
//            sample_rate = AUD_SAMPRATE_32000;
//            break;
        case A2D_SBC_IE_SAMP_FREQ_48:
            sample_rate = AUD_SAMPRATE_48000;
            break;
        case A2D_SBC_IE_SAMP_FREQ_44:
            sample_rate = AUD_SAMPRATE_44100;
            break;
#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON) || defined(A2DP_SCALABLE_ON) || defined(A2DP_LC3_ON) || defined(A2DP_LDAC_ON) || defined(A2DP_MIHC_ON)
        case A2D_SBC_IE_SAMP_FREQ_96:
            sample_rate = AUD_SAMPRATE_96000;
            break;
#endif
#if defined(A2DP_LHDCV5_ON)
         case A2D_SBC_IE_SAMP_FREQ_192:
            sample_rate = AUD_SAMPRATE_192000;
            break;
#endif //A2DP_LHDCV5_ON
        default:
            ASSERT(0, "[%s] 0x%x is invalid", __func__, sbc_samp_rate);
            break;
    }
    return sample_rate;
}

void bt_store_music_sample_rate(enum AUD_SAMPRATE_T sample_rate)
{
    a2dp_sample_rate = sample_rate;
}

enum AUD_SAMPRATE_T bt_get_sbc_sample_rate(void)
{
    return a2dp_sample_rate;
}

enum AUD_SAMPRATE_T bt_parse_store_music_sample_rate(uint32_t sbc_samp_rate)
{
    enum AUD_SAMPRATE_T sample_rate;

    sample_rate = bt_parse_music_sample_rate(sbc_samp_rate);
    bt_store_music_sample_rate(sample_rate);

    return sample_rate;
}

int bt_a2dp_player_setup(uint8_t freq)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    static uint8_t sbc_samp_rate = 0xff;
    uint32_t ret;

    if (rmt_a2dp_sink_dev_onoff_cb!=NULL)
        return 0;

    if (sbc_samp_rate == freq)
        return 0;

    switch (freq)
    {
        case A2D_SBC_IE_SAMP_FREQ_16:
        case A2D_SBC_IE_SAMP_FREQ_32:
        case A2D_SBC_IE_SAMP_FREQ_48:
            a2dp_sample_rate = AUD_SAMPRATE_48000;
            break;
#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON) ||defined(A2DP_SCALABLE_ON) || defined(A2DP_LC3_ON) || defined(A2DP_LDAC_ON) || defined(A2DP_L2HC_ON) || defined(A2DP_MIHC_ON)
        case A2D_SBC_IE_SAMP_FREQ_96:
            a2dp_sample_rate = AUD_SAMPRATE_96000;
            TRACE_AUD_STREAM_I("%s:Sample rate :%d", __func__, freq);
            break;
        case A2D_SBC_IE_SAMP_FREQ_88D2:
            a2dp_sample_rate = AUD_SAMPRATE_88200;
            TRACE_AUD_STREAM_I("%s:Sample rate :%d", __func__, freq);
            break;
#endif
#if defined(A2DP_LDAC_ON) || defined(A2DP_LHDCV5_ON)
        case A2D_SBC_IE_SAMP_FREQ_192:
            a2dp_sample_rate = AUD_SAMPRATE_192000;
            TRACE_AUD_STREAM_I("%s:Sample rate :%d", __func__, freq);
            break;
#endif //A2DP_LHDCV5_ON or A2DP_LHDCV5_ON
        case A2D_SBC_IE_SAMP_FREQ_44:
            a2dp_sample_rate = AUD_SAMPRATE_44100;
            break;
        default:
            break;
    }

    ret = af_stream_get_cfg(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg, true);
    if (ret == 0) {
        stream_cfg.sample_rate = a2dp_sample_rate;
        af_stream_setup(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
    }

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
    ret = af_stream_get_cfg(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg, true);
    if (ret == 0) {
        stream_cfg.sample_rate = a2dp_sample_rate;
        sample_rate_play_bt = stream_cfg.sample_rate;
        af_stream_setup(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg);
        anc_mc_run_setup(hal_codec_anc_convert_rate(sample_rate_play_bt));
    }
#endif

    sbc_samp_rate = freq;

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
    if (audio_prompt_is_playing_ongoing())
    {
        audio_prompt_forcefully_stop();
    }
#endif

    return 0;
}

void merge_stereo_to_mono_16bits(int16_t *src_buf, int16_t *dst_buf,  uint32_t src_len)
{
    uint32_t i = 0;
    for (i = 0; i < src_len; i+=2)
    {
        dst_buf[i] = (src_buf[i]>>1) + (src_buf[i+1]>>1);
        dst_buf[i+1] = dst_buf[i];
    }
}

void merge_stereo_to_mono_24bits(int32_t *src_buf, int32_t *dst_buf,  uint32_t src_len)
{
    uint32_t i = 0;
    for (i = 0; i < src_len; i+=2)
    {
        dst_buf[i] = (src_buf[i]>>1) + (src_buf[i+1]>>1);
        dst_buf[i+1] = dst_buf[i];
    }
}

const char *audio_op_to_str(enum APP_BT_SETTING_T op)
{
    switch (op)
    {
    case APP_BT_SETTING_OPEN: return "[OPEN]";
    case APP_BT_SETTING_CLOSE: return "[CLOSE]";
    case APP_BT_SETTING_SETUP: return "[SETUP]";
    case APP_BT_SETTING_RESTART: return "[RESTART]";
    case APP_BT_SETTING_CLOSEALL: return "[CLOSEALL]";
    case APP_BT_SETTING_CLOSEMEDIA: return "[CLOSEMEDIA]";
    default: return "[N/A]";
    }
}

static char _player_type_str[168];
static char *_catstr(char *dst, const char *src) {
     while(*dst) dst++;
     while((*dst++ = *src++));
     return --dst;
}
const char *player2str(uint16_t player_type) {
    const char *s = NULL;
    char _cat = 0, first = 1, *d = NULL;
    _player_type_str[0] = '\0';
    d = _player_type_str;
    d = _catstr(d, "[");
    if (player_type != 0) {
        for (int i = 15 ; i >= 0; i--) {
            _cat = 1;
            //TRACE_AUD_STREAM_I("i=%d,player_type=0x%d,player_type&(1<<i)=0x%x", i, player_type, player_type&(1<<i));
            switch(player_type&(1<<i)) {
                case 0: _cat = 0; break;
                case APP_BT_STREAM_HFP_PCM: s = "HFP_PCM"; break;
                case APP_BT_STREAM_HFP_CVSD: s = "HFP_CVSD"; break;
                case APP_BT_STREAM_HFP_VENDOR: s = "HFP_VENDOR"; break;
                case APP_BT_STREAM_A2DP_SBC: s = "A2DP_SBC"; break;
                case APP_BT_STREAM_A2DP_AAC: s = "A2DP_AAC"; break;
                case APP_BT_STREAM_A2DP_VENDOR: s = "A2DP_VENDOR"; break;
            #ifdef __FACTORY_MODE_SUPPORT__
                case APP_FACTORYMODE_AUDIO_LOOP: s = "AUDIO_LOOP"; break;
            #endif
                case APP_PLAY_BACK_AUDIO: s = "BACK_AUDIO"; break;
            #ifdef RB_CODEC
                case APP_BT_STREAM_RBCODEC: s = "RBCODEC"; break;
            #endif
            #ifdef AUDIO_LINEIN
                case APP_PLAY_LINEIN_AUDIO: s = "LINEIN_AUDIO"; break;
            #endif
            #ifdef AUDIO_PCM_PLAYER
                case APP_PLAY_PCM_PLAYER: s = "PCM_PLAYER"; break;
            #endif
            #if defined(BT_SOURCE)
                case APP_A2DP_SOURCE_LINEIN_AUDIO: s = "SRC_LINEIN_AUDIO"; break;
                case APP_A2DP_SOURCE_I2S_AUDIO: s = "I2S_AUDIO"; break;
                case APP_A2DP_SOURCE_USB_AUDIO: s = "SRC_USB_AUDIO"; break;
            #endif
            #ifdef __AI_VOICE__
                case APP_BT_STREAM_AI_VOICE: s = "AI_VOICE"; break;
            #endif
            #ifdef LOCAL_AUDIO_SUPPORT
                case APP_LOCAL_AUDIO_PLAYER: s = "LOCAL_AUDIO"; break;
            #endif
                default:  s = "UNKNOWN"; break;
            }
            if (_cat) {
                if (!first)
                    d = _catstr(d, "|");
                //TRACE_AUD_STREAM_I("d=%s,s=%s", d, s);
                d = _catstr(d, s);
                first = 0;
            }
        }
    }

    _catstr(d, "]");

    return _player_type_str;
}

//extern void a2dp_get_curStream_remDev(btif_remote_device_t   **           p_remDev);
uint16_t a2dp_Get_curr_a2dp_conhdl(void);


#ifdef PLAYBACK_FORCE_48K
static uint32_t force48k_pcm_bytes = sizeof(int32_t);
static bool force48k_resample_needed = true;
static struct APP_RESAMPLE_T *force48k_resample;
static int app_force48k_resample_iter(uint8_t *buf, uint32_t len);
struct APP_RESAMPLE_T *app_force48k_resample_any_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step);
int app_playback_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len);
#endif

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))

#define BT_USPERCLK (625)
#define BT_MUTIUSPERSECOND (1000000/BT_USPERCLK)

#define CALIB_DEVIATION_MS (2)
#define CALIB_FACTOR_MAX_THRESHOLD (0.0001f)
#define CALIB_BT_CLOCK_FACTOR_STEP (0.0000005f)

#define CALIB_FACTOR_DELAY (0.001f)

//bt time
static int32_t  bt_old_clock_us=0;
static uint32_t bt_old_clock_mutius=0;
static int32_t  bt_old_offset_us=0;

static int32_t  bt_clock_us=0;
static uint32_t bt_clock_total_mutius=0;
static int32_t  bt_total_offset_us=0;

static int32_t bt_clock_ms=0;

//local time
static uint32_t local_total_samples=0;
static uint32_t local_total_frames=0;

//static uint32_t local_clock_us=0;
static int32_t local_clock_ms=0;

//bt and local time
static uint32_t bt_local_clock_s=0;

//calib time
static int32_t calib_total_delay=0;
static int32_t calib_flag=0;

//calib factor
static float   calib_factor_offset=0.0f;
static int32_t calib_factor_flag=0;
static volatile int calib_reset=1;
#endif

bool process_delay(int32_t delay_ms)
{
#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
    if (delay_ms == 0)return 0;

    TRACE_AUD_STREAM_I("delay_ms:%d", delay_ms);

    if(calib_flag==0)
    {
        calib_total_delay=calib_total_delay+delay_ms;
        calib_flag=1;
        return 1;
    }
    else
    {
        return 0;
    }
#else
    return 0;
#endif
}

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
void a2dp_clock_calib_process(uint32_t len)
{
//    btif_remote_device_t   * p_a2dp_remDev=NULL;
    uint32_t smplcnt = 0;
    int32_t btoffset = 0;

    uint32_t btclk = 0;
    uint32_t btcnt = 0;
    uint32_t btofs = 0;
    btclk = *((volatile uint32_t*)0xd02201fc);
    btcnt = *((volatile uint32_t*)0xd02201f8);
    btcnt=0;

   // TRACE_AUD_STREAM_I("bt_a2dp_player_more_data btclk:%08x,btcnt:%08x\n", btclk, btcnt);


 //  a2dp_get_curStream_remDev(&p_a2dp_remDev);
    if(a2dp_Get_curr_a2dp_conhdl() >=0x80 && a2dp_Get_curr_a2dp_conhdl()<=0x82)
    {
        btofs = btdrv_rf_bitoffset_get( a2dp_Get_curr_a2dp_conhdl() -0x80);

        if(calib_reset==1)
        {
            calib_reset=0;

            bt_clock_total_mutius=0;

            bt_old_clock_us=btcnt;
            bt_old_clock_mutius=btclk;

            bt_total_offset_us=0;


            local_total_samples=0;
            local_total_frames=0;
            local_clock_ms = 0;

            bt_local_clock_s=0;
            bt_clock_us = 0;
            bt_clock_ms = 0;

            bt_old_offset_us=btofs;

            calib_factor_offset=0.0f;
            calib_factor_flag=0;
            calib_total_delay=0;
            calib_flag=0;
        }
        else
        {
            btoffset=btofs-bt_old_offset_us;

            if(btoffset<-BT_USPERCLK/3)
            {
                btoffset=btoffset+BT_USPERCLK;
            }
            else if(btoffset>BT_USPERCLK/3)
            {
                btoffset=btoffset-BT_USPERCLK;
            }

            bt_total_offset_us=bt_total_offset_us+btoffset;
            bt_old_offset_us=btofs;

            local_total_frames++;
            if(lowdelay_sample_size_play_bt==AUD_BITS_16)
            {
                smplcnt=len/(2*lowdelay_playback_ch_num_bt);
            }
            else
            {
                smplcnt=len/(4*lowdelay_playback_ch_num_bt);
            }

            local_total_samples=local_total_samples+smplcnt;

            bt_clock_us=btcnt-bt_old_clock_us-bt_total_offset_us;

            btoffset=btclk-bt_old_clock_mutius;
            if(btoffset<0)
            {
                btoffset=0;
            }
            bt_clock_total_mutius=bt_clock_total_mutius+btoffset;

            bt_old_clock_us=btcnt;
            bt_old_clock_mutius=btclk;

            if((bt_clock_total_mutius>BT_MUTIUSPERSECOND)&&(local_total_samples>lowdelay_sample_rate_play_bt))
            {
                bt_local_clock_s++;
                bt_clock_total_mutius=bt_clock_total_mutius-BT_MUTIUSPERSECOND;
                local_total_samples=local_total_samples-lowdelay_sample_rate_play_bt;
            }

            bt_clock_ms=(bt_clock_total_mutius*BT_USPERCLK/1000)+bt_clock_us/625;
            local_clock_ms=(local_total_samples*1000)/lowdelay_sample_rate_play_bt;

            local_clock_ms=local_clock_ms+calib_total_delay;

            //TRACE_AUD_STREAM_I("A2DP bt_clock_ms:%8d,local_clock_ms:%8d,bt_total_offset_us:%8d\n",bt_clock_ms, local_clock_ms,bt_total_offset_us);

            if(bt_clock_ms>(local_clock_ms+CALIB_DEVIATION_MS))
            {
#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
                app_resample_tune(a2dp_resample, CALIB_FACTOR_DELAY);
#else
                af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, CALIB_FACTOR_DELAY);
#endif
                calib_factor_flag=1;
                //TRACE_AUD_STREAM_I("*************1***************");
            }
            else if(bt_clock_ms<(local_clock_ms-CALIB_DEVIATION_MS))
            {
#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
                app_resample_tune(a2dp_resample, -CALIB_FACTOR_DELAY);
#else
                af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, -CALIB_FACTOR_DELAY);
#endif
                calib_factor_flag=-1;
                //TRACE_AUD_STREAM_I("*************-1***************");
            }
            else
            {
                if((calib_factor_flag==1||calib_factor_flag==-1)&&(bt_clock_ms==local_clock_ms))
                {
                    if(calib_factor_offset<CALIB_FACTOR_MAX_THRESHOLD&&calib_flag==0)
                    {
                        if(calib_factor_flag==1)
                        {
                            calib_factor_offset=calib_factor_offset+CALIB_BT_CLOCK_FACTOR_STEP;
                        }
                        else
                        {
                            calib_factor_offset=calib_factor_offset-CALIB_BT_CLOCK_FACTOR_STEP;
                        }

                    }
#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
                    app_resample_tune(a2dp_resample, calib_factor_offset);
#else
                    af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, calib_factor_offset);
#endif
                    calib_factor_flag=0;
                    calib_flag=0;
                    //TRACE_AUD_STREAM_I("*************0***************");
                }
            }
          //  TRACE_AUD_STREAM_I("factoroffset:%d\n",(int32_t)((factoroffset)*(float)10000000.0f));
        }
    }

    return;
}

#endif

static uint8_t isBtPlaybackTriggered = false;

bool bt_is_playback_triggered(void)
{
    return isBtPlaybackTriggered;
}

void bt_set_playback_triggered(bool isEnable)
{
#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_common_set_cmd_cached(isEnable);
#endif
    isBtPlaybackTriggered = isEnable;
}

static void inline a2dp_audio_convert_16bit_to_24bit(int32_t *out, int16_t *in, int pcm_len)
{
    for (int i = pcm_len - 1; i >= 0; i--) {
        out[i] = ((int32_t)in[i] << 8);
    }
}

#if defined(A2DP_STREAM_AUDIO_DUMP)
static void bt_a2dp_palyer_dump(uint8 *buf, uint32_t len)
{
    audio_dump_clear_up();
#if A2DP_STREAM_AUDIO_DUMP == 16
    if (g_a2dp_pcm_dump_sample_bytes == sizeof(int32_t)) {
        int32_t *buf_int = (int32_t *)buf;
        for (uint16_t i=0; i<g_a2dp_pcm_dump_frame_len; i++) {
            g_a2dp_pcm_dump_buf[i] = buf_int[g_a2dp_pcm_dump_channel_num * i] >> 8;
        }
        audio_dump_add_channel_data(0, g_a2dp_pcm_dump_buf, g_a2dp_pcm_dump_frame_len);
    } else {
        audio_dump_add_channel_data_from_multi_channels(0, buf, g_a2dp_pcm_dump_frame_len, g_a2dp_pcm_dump_channel_num, 0);
    }
#else
    audio_dump_add_channel_data_from_multi_channels(0, buf, g_a2dp_pcm_dump_frame_len, g_a2dp_pcm_dump_channel_num, 0);
#endif

    audio_dump_run();
}
#endif

#if defined(AUDIO_ADJ_EQ)
#include "adj_eq.h"
#include "math.h"

#define AUDIO_DOWNSAMPLE_LEN 100
#define AUDIO_DELAY_MAX 100
#define AUDIO_MAX_LEN 1280
#define AUDIO_CACHE_LEN (AUDIO_DELAY_MAX+AUDIO_MAX_LEN)

#define SSC_DELAY 78
#define AAC_DELAY (SSC_DELAY+8)
#define SBC_DELAY (SSC_DELAY+16)

static int16_t audio_adj_eq_cache_delay = 0;
static int32_t *audio_tmp_buffer = NULL;
static int32_t *audio_cache_buffer = NULL;

static float *adj_eq_cos_smooth_buf = NULL;
static uint8_t *audio_adj_eq_tmp_buf = NULL;

static float *tmp_buf1 = NULL;
static float *tmp_buf = NULL;

int32_t g_adj_eq = 0;
extern "C" void set_adj_eq_state(int val){
    g_adj_eq = val;
}
#endif

void app_bt_ibrt_switch_relay_mode(uint16_t mobile_conhdl, uint8_t mode)
{
#if defined(IBRT_RELAY_ENABLED) && defined(IBRT_RELAY_A2DP_ENABLED)
    TRACE(0, "%s conhdl %x mode %d", __func__, mobile_conhdl, mode);
    btif_dbg_ibrt_switch_relay_mode(mobile_conhdl, mode);
#endif
}

FRAM_TEXT_LOC uint32_t bt_a2dp_player_more_data(uint8_t *buf, uint32_t len)
{
    A2DP_SYSVIEW_DMA_CB_ENTER(len);
    POSSIBLY_UNUSED uint8_t nonType = bta_get_curr_a2dp_vender_codec_type();
    uint8_t device_id = bes_aud_bt->aud_get_curr_a2dp_device();
#ifdef ADVANCE_FILL_ENABLED
    if (!is_doing_pre_fill)
#endif
    {
        app_bt_stream_trigger_checker_handler(TRIGGER_CHECKER_A2DP_PLAYERBLACK);
    }

#if defined(A2DP_STREAM_AUDIO_DUMP_AFTER_ALL_ALGO)
    bt_a2dp_palyer_dump(buf, len);
#endif

#ifdef ADVANCE_FILL_ENABLED
    if (!is_doing_pre_fill)
#endif
    {
        if (!bt_is_playback_triggered())
        {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_FAST_COMMUNICATION, false);
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, true);
#endif

#ifdef A2DP_DECODER_CROSS_CORE
            uint8_t updatedTriggeredState = true;
#ifdef A2DP_DECODER_CROSS_CORE_USE_M55
            app_rpc_send_cmd(APP_RPC_CORE_BTH_M55,
                 CROSS_CORE_TASK_CMD_A2DP_SET_TRIGGERED_STATE, \
                 (uint8_t *)&updatedTriggeredState, sizeof(updatedTriggeredState));
#elif A2DP_DECODER_CROSS_CORE_USE_HIFI
#if defined(BTH_AS_MAIN_MCU)
            app_rpc_send_cmd(APP_RPC_CORE_BTH_DSP,
                 CROSS_CORE_TASK_CMD_A2DP_SET_TRIGGERED_STATE, \
                 (uint8_t *)&updatedTriggeredState, sizeof(updatedTriggeredState));
#else
            app_rpc_send_cmd(APP_RPC_CORE_DSP_M55,
                 CROSS_CORE_TASK_CMD_A2DP_SET_TRIGGERED_STATE, \
                 (uint8_t *)&updatedTriggeredState, sizeof(updatedTriggeredState));
#endif
#endif
#endif
            bt_set_playback_triggered(true);
            struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);
            if (bts_bt_if_is_dev_link_connected(&curr_device->remote))
            {
                uint16_t conn_handle = btif_me_get_acl_conn_handle(&curr_device->remote);
                app_bt_ibrt_switch_relay_mode(conn_handle, 0);
            }
        }
    }

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
    a2dp_clock_calib_process(len);
#endif

    memset(buf, 0, len);

#if !defined(FPGA) && !defined(NO_OVERLAY)
    uint8_t codec_type = bta_get_curr_a2dp_codec_type();
    uint32_t overlay_id = 0;
    if(codec_type ==  BT_A2DP_CODEC_TYPE_MPEG2_4_AAC)
    {
        overlay_id = APP_OVERLAY_A2DP_AAC;
    }
    else if(codec_type ==  BT_A2DP_CODEC_TYPE_NON_A2DP)
    {
#if defined(A2DP_LHDC_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)
        {
            overlay_id = APP_OVERLAY_A2DP_LHDC;
        } else
#endif // A2DP_LHDC_ON
#if defined(A2DP_LHDCV5_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)
        {
            overlay_id = APP_OVERLAY_A2DP_LHDC_V5;
        } else
#endif // A2DP_LHDCV5_ON
#if defined(A2DP_LDAC_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC)
        {
            overlay_id = APP_OVERLAY_A2DP_LDAC;
        } else
#endif // A2DP_LDAC_ON
#if defined(A2DP_SCALABLE_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_SCALABLE)
        {
            overlay_id = APP_OVERLAY_A2DP_SCALABLE;
        } else
#endif // A2DP_SCALABLE_ON
#if defined(A2DP_LC3_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_LC3)
        {
            overlay_id = APP_OVERLAY_A2DP_LC3;
        } else
#endif // A2DP_LC3_ON
#if defined(A2DP_L2HC_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_L2HC)
        {
            overlay_id = APP_OVERLAY_A2DP_L2HC;
        } else
#endif // A2DP_L2HC_ON
#if defined(A2DP_MIHC_ON)
        if (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC)
        {
            overlay_id = APP_OVERLAY_A2DP_MIHC;
        } else
#endif // A2DP_MIHC_ON
        {
            TRACE(0, "WARNING nonType Invalid");
        }
    }
    else
    {
        overlay_id = APP_OVERLAY_A2DP;
    }

    if(app_get_current_overlay() != overlay_id)
    {
        return len;
    }
#endif

#ifdef AF_CALLBACK_USE_TMP_BUF
    uint8_t *buf_ptr = buf;
    buf = g_af_play_tmp_buf;
    ASSERT(buf != NULL, "[%s] buf is NULL", __func__);
#endif

#if defined(PLAYBACK_FORCE_48K)
    len = len / (force48k_pcm_bytes / sizeof(int16_t));
    if (force48k_resample_needed) {
        app_playback_resample_run(force48k_resample, buf, len);
    } else
#endif
    {
#if (A2DP_DECODER_VER == 2)
        A2DP_SYSVIEW_PLAYBACK_HANDLER_ENTER(len);
        a2dp_audio_playback_handler(device_id, buf, len);
        A2DP_SYSVIEW_PLAYBACK_HANDLER_EXIT();
#else
#ifndef FPGA
        a2dp_audio_more_data(overlay_id, buf, len);
#endif
#endif
    }

#if defined(A2DP_STREAM_AUDIO_DUMP_AFTER_DECODER)
    bt_a2dp_palyer_dump(buf, len);
#endif

#if defined(PLAYBACK_FORCE_48K)
    if (force48k_pcm_bytes == sizeof(int32_t)) {
        a2dp_audio_convert_16bit_to_24bit((int32_t *)buf, (int16_t *)buf, len / sizeof(int16_t));
    }
    len = len * (force48k_pcm_bytes / sizeof(int16_t));
#endif

#ifdef __AUDIO_SPECTRUM__
    audio_spectrum_run(buf, len);
#endif


#ifdef __KWS_AUDIO_PROCESS__
    short* pdata = (short*)buf;
    short pdata_mono = 0;
    for(unsigned int i = 0;i<len/4;i++)
    {
        pdata_mono = pdata[2*i]/2+pdata[2*i+1]/2;
        pdata[2*i] = pdata_mono;
        pdata[2*i+1] = pdata_mono;
    }
#endif

#ifdef __AUDIO_OUTPUT_MONO_MODE__
#ifdef AUDIO_OUTPUT_ROUTE_SELECT
if (stream_route_info.output_route_info)
    {
        merge_stereo_to_mono_16bits((int16_t *)buf, (int16_t *)buf, len/sizeof(int16_t));
    }
    else
#endif
    {
#ifdef A2DP_EQ_24BIT
        merge_stereo_to_mono_24bits((int32_t *)buf, (int32_t *)buf, len/sizeof(int32_t));
#else
        merge_stereo_to_mono_16bits((int16_t *)buf, (int16_t *)buf, len/sizeof(int16_t));
#endif
    }
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (!stream_route_info.output_route_info)
#endif
    {
        A2DP_SYSVIEW_AUDIO_PROCESS_ENTER(len);
#ifdef AUDIO_USER_PROCESS_EN
#ifdef AUDIO_SW_GIAN_NORMALIZATION
        if(audio_user_sw_gain_process_is_enable())
        {
            audio_user_sw_gain_process_run(buf, len);
        }
#endif
#ifdef AUDIO_PROCESS_NORMALIZATION
        if (audio_user_process_is_enable())
        {
#ifdef AUDIO_USER_PROCESS_TIME_MAX
            uint32_t start_ticks = hal_fast_sys_timer_get();
#endif
            audio_user_process_run(buf, len);
#ifdef AUDIO_USER_PROCESS_TIME_MAX
            uint32_t end_ticks = hal_fast_sys_timer_get();
            uint32_t used_us = FAST_TICKS_TO_US(end_ticks - start_ticks);
            if(used_us >= AUDIO_USER_PROCESS_TIME_MAX)
            {
                TRACE(0, "bt_sbc_audio_user_process used %d us", used_us);
            }
#endif
        }
#endif
#else
        audio_process_run(buf, len);
#endif
        A2DP_SYSVIEW_AUDIO_PROCESS_EXIT();
#if defined(SPA_AUDIO_ENABLE)
        bt_ui_role_t spa_ui_role = bts_core_get_ui_role();
        spatial_audio_app_run_if(buf, len, spa_ui_role);
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED) && !defined(FPGA)
#ifdef ADVANCE_FILL_ENABLED
        if (!is_doing_pre_fill)
#endif
        {
            app_tws_ibrt_audio_analysis_audiohandler_tick(device_id);
        }
#endif

        bes_bt_osapi_notify_evm();
    }

#ifdef AF_CALLBACK_USE_TMP_BUF
    memcpy(buf_ptr, buf, len);
#endif

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
    if (audio_process_pa_envelope_if_is_enable())
    {
        audio_process_pa_envelope_if_run(buf, len);
        audio_process_pa_envelope_if_set_signal(1);
    }
#endif
    A2DP_SYSVIEW_DMA_CB_EXIT();
    return len;
}

#if defined(AUDIO_ADJ_EQ)
void smooth_cos_generate(float *cos_buf, short len)
{
    for (int i = 0; i < len; i++)
    {
        cos_buf[i] = (float)((cos(3.1415926* i /len + 3.1415926) + 1) / 2);
    }

}

static int32_t pre_adj_eq=0;
#endif

FRAM_TEXT_LOC void bt_a2dp_player_playback_post_handler(uint8_t *buf, uint32_t len, void *cfg)
{
    POSSIBLY_UNUSED struct AF_STREAM_CONFIG_T *config = (struct AF_STREAM_CONFIG_T *)cfg;

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
    uint8_t device_id = bes_aud_bt->aud_get_curr_a2dp_device();
#ifdef TWS_PROMPT_SYNC
    tws_playback_ticks_check_for_mix_prompt(device_id);
#endif
    if (audio_prompt_is_playing_ongoing())
    {
        audio_prompt_processing_handler(device_id, len, buf);
    }
#else
    app_ring_merge_more_data(buf, len);
#endif

#ifdef ANC_ASSIST_USE_INT_CODEC
    codec_play_merge_pilot_data(buf, len, cfg);
#endif

#if defined(AUDIO_ADJ_EQ)
    static int cnt = 0;
    cnt++;
    if(cnt==100){
        TRACE(0,"[%s] g_adj_eq = %d", __func__, g_adj_eq);
        cnt=0;
    }

    //g_adj_eq = 1;
    uint32_t current_ch = 2;
    adj_eq_run_mono(buf, current_ch-2, audio_tmp_buffer, len, AUD_BITS_24, g_adj_eq, pre_adj_eq, adj_eq_cos_smooth_buf, tmp_buf, tmp_buf1);
    int32_t *tmp_buf = (int32_t *)buf;

    for(uint32_t i= audio_adj_eq_cache_delay; i< len/8 + audio_adj_eq_cache_delay; i++){
        audio_cache_buffer[i] = tmp_buf[2*(i-audio_adj_eq_cache_delay)];
    }

    for(uint32_t i=0; i<len/8; i++){
        tmp_buf[2*i] = audio_cache_buffer[i];
    }

    for(uint32_t i=0; i<AUDIO_CACHE_LEN-len/8; i++){
        audio_cache_buffer[i] = audio_cache_buffer[i+len/8];
    }

    adj_eq_audio_mix(tmp_buf, current_ch-2, audio_tmp_buffer, len/4);
    pre_adj_eq = g_adj_eq;

#endif
}

#ifdef __THIRDPARTY
bool start_by_music = false;
#endif



#ifdef A2DP_DUMP_REF_FB
#define A2DP_DUMP_STREAM_ID       AUD_STREAM_ID_1

#define A2DP_DUMP_SAMPLE_BITS         (16)
#define A2DP_DUMP_SAMPLE_BYTES      (A2DP_DUMP_SAMPLE_BITS / 8)
#define A2DP_DUMP_CHANNEL_NUM       (2)
#define A2DP_DUMP_FRAME_LEN            (256)
#define A2DP_DUMP_BUF_SIZE   (A2DP_DUMP_FRAME_LEN * A2DP_DUMP_CHANNEL_NUM * A2DP_DUMP_SAMPLE_BYTES * 2)//pingpong
static uint8_t A2DP_DUMP_buf[A2DP_DUMP_BUF_SIZE];
//static uint32_t a2dp_capture_sample_rate = 16000;

static uint32_t a2dp_dump_ref_fb_handler(uint8_t *buf, uint32_t len)
{
	int16_t *fb_ptr = (int16_t *)buf;
	int16_t *ref_ptr = (int16_t *)(buf+len);

    audio_dump_clear_up();

    audio_dump_add_channel_data(0, fb_ptr, 256);
    audio_dump_add_channel_data(1, ref_ptr, 256);
	audio_dump_run();
	return 0;
}
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
static int32_t mid_p_8_old_l=0;
static int32_t mid_p_8_old_r=0;
#ifdef AUDIO_ANC_FB_ADJ_MC
#define ADJ_MC_STREAM_ID       AUD_STREAM_ID_1

#define ADJ_MC_SAMPLE_BITS         (16)
#define ADJ_MC_SAMPLE_BYTES      (ADJ_MC_SAMPLE_BITS / 8)
#define ADJ_MC_CHANNEL_NUM       (2)
#define ADJ_MC_FRAME_LEN            (256)
#define ADJ_MC_BUF_SIZE   (ADJ_MC_FRAME_LEN * ADJ_MC_CHANNEL_NUM * ADJ_MC_SAMPLE_BYTES * 2)//pingpong
static uint8_t POSSIBLY_UNUSED adj_mc_buf[ADJ_MC_BUF_SIZE];

static uint32_t audio_adj_mc_data_playback_a2dp(uint8_t *buf, uint32_t mc_len_bytes)
{
   uint32_t begin_time;
   //uint32_t end_time;
   begin_time = hal_sys_timer_get();
   TRACE_AUD_STREAM_I("[A2DP][MUSIC_CANCEL] begin_time: %d",begin_time);

   float left_gain;
   float right_gain;
   int playback_len_bytes,mc_len_bytes_run;
   int i,j,k;
   int delay_sample;

   hal_codec_get_dac_gain(&left_gain,&right_gain);

   //TRACE_AUD_STREAM_I("[A2DP][MUSIC_CANCEL]playback_samplerate_ratio:  %d",playback_samplerate_ratio);

  // TRACE_AUD_STREAM_I("[A2DP][MUSIC_CANCEL]left_gain:  %d",(int)(left_gain*(1<<12)));
  // TRACE_AUD_STREAM_I("[A2DP][MUSIC_CANCEL]right_gain: %d",(int)(right_gain*(1<<12)));

   playback_len_bytes=mc_len_bytes/playback_samplerate_ratio_bt;

   mc_len_bytes_run=mc_len_bytes/SAMPLERATE_RATIO_THRESHOLD;

    if (sample_size_play_bt == AUD_BITS_16)
    {
        int16_t *sour_p=(int16_t *)(playback_buf_bt+playback_size_bt/2);
        int16_t *mid_p=(int16_t *)(buf);
        int16_t *mid_p_8=(int16_t *)(buf+mc_len_bytes-mc_len_bytes_run);
        int16_t *dest_p=(int16_t *)buf;

        if(buf == playback_buf_mc)
        {
            sour_p=(int16_t *)playback_buf_bt;
        }

        delay_sample=DELAY_SAMPLE_MC;

        for(i=0,j=0;i<delay_sample;i=i+2)
        {
            mid_p[j++]=delay_buf_bt[i];
			mid_p[j++]=delay_buf_bt[i+1];
        }

        for(i=0;i<playback_len_bytes/2-delay_sample;i=i+2)
        {
            mid_p[j++]=sour_p[i];
			mid_p[j++]=sour_p[i+1];
        }

        for(j=0;i<playback_len_bytes/2;i=i+2)
        {
            delay_buf_bt[j++]=sour_p[i];
			delay_buf_bt[j++]=sour_p[i+1];
        }

        if(playback_samplerate_ratio_bt<=SAMPLERATE_RATIO_THRESHOLD)
        {
            for(i=0,j=0;i<playback_len_bytes/2;i=i+2*(SAMPLERATE_RATIO_THRESHOLD/playback_samplerate_ratio_bt))
            {
                mid_p_8[j++]=mid_p[i];
				mid_p_8[j++]=mid_p[i+1];
            }
        }
        else
        {
            for(i=0,j=0;i<playback_len_bytes/2;i=i+2)
            {
                for(k=0;k<playback_samplerate_ratio_bt/SAMPLERATE_RATIO_THRESHOLD;k++)
                {
                    mid_p_8[j++]=mid_p[i];
					mid_p_8[j++]=mid_p[i+1];
                }
            }
        }

        anc_adj_mc_run_mono((uint8_t *)mid_p_8,mc_len_bytes_run,AUD_BITS_16);
        for(i=0,j=0;i<(mc_len_bytes_run)/2;i=i+2)
        {
            int32_t l_value=mid_p_8[i];
			int32_t r_value=mid_p_8[i+1];

#ifdef ANC_FB_MC_96KHZ
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
#else
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
#endif

        }

    }
    else if (sample_size_play_bt == AUD_BITS_24)
    {
        int32_t *sour_p=(int32_t *)(playback_buf_bt+playback_size_bt/2);
        int32_t *mid_p=(int32_t *)(buf);
        int32_t *mid_p_8=(int32_t *)(buf+mc_len_bytes-mc_len_bytes_run);
        int32_t *dest_p=(int32_t *)buf;

        if(buf == (playback_buf_mc))
        {
            sour_p=(int32_t *)playback_buf_bt;
        }

        delay_sample=DELAY_SAMPLE_MC;

        for(i=0,j=0;i<delay_sample;i=i+2)
        {
            mid_p[j++]=delay_buf_bt[i];
			mid_p[j++]=delay_buf_bt[i+1];
        }

         for(i=0;i<playback_len_bytes/4-delay_sample;i=i+2)
        {
            mid_p[j++]=sour_p[i];
			mid_p[j++]=sour_p[i+1];
        }

         for(j=0;i<playback_len_bytes/4;i=i+2)
        {
            delay_buf_bt[j++]=sour_p[i];
			delay_buf_bt[j++]=sour_p[i+1];
        }

        if(playback_samplerate_ratio_bt<=SAMPLERATE_RATIO_THRESHOLD)
        {
            for(i=0,j=0;i<playback_len_bytes/4;i=i+2*(SAMPLERATE_RATIO_THRESHOLD/playback_samplerate_ratio_bt))
            {
                mid_p_8[j++]=mid_p[i];
				mid_p_8[j++]=mid_p[i+1];
            }
        }
        else
        {
            for(i=0,j=0;i<playback_len_bytes/4;i=i+2)
            {
                for(k=0;k<playback_samplerate_ratio_bt/SAMPLERATE_RATIO_THRESHOLD;k++)
                {
                    mid_p_8[j++]=mid_p[i];
					mid_p_8[j++]=mid_p[i+1];
                }
            }
        }

        anc_adj_mc_run_mono((uint8_t *)mid_p_8,mc_len_bytes_run,AUD_BITS_24);

        for(i=0,j=0;i<(mc_len_bytes_run)/4;i=i+2)
        {
            int32_t l_value=mid_p_8[i];
			int32_t r_value=mid_p_8[i+1];

#ifdef ANC_FB_MC_96KHZ
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
#else
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
			dest_p[j++]=l_value;
			dest_p[j++]=r_value;
#endif

        }
    }

  //  end_time = hal_sys_timer_get();

 //   TRACE_AUD_STREAM_I("[A2DP][MUSIC_CANCEL] run time: %d", end_time-begin_time);

    return 0;
}
#else
static uint32_t audio_mc_data_playback_a2dp(uint8_t *buf, uint32_t mc_len_bytes)
{
//    uint32_t begin_time;
//    uint32_t end_time;
//    begin_time = hal_sys_timer_get();
//    TRACE_AUD_STREAM_I("music cancel: %d",begin_time);

   float left_gain;
   float right_gain;
   int playback_len_bytes,mc_len_bytes_run;
   int i,j,k;
   int delay_sample;

   hal_codec_get_dac_gain(&left_gain,&right_gain);

   //TRACE_AUD_STREAM_I("playback_samplerate_ratio:  %d",playback_samplerate_ratio);

  // TRACE_AUD_STREAM_I("left_gain:  %d",(int)(left_gain*(1<<12)));
  // TRACE_AUD_STREAM_I("right_gain: %d",(int)(right_gain*(1<<12)));

   playback_len_bytes=mc_len_bytes/playback_samplerate_ratio_bt;

   mc_len_bytes_run=mc_len_bytes/SAMPLERATE_RATIO_THRESHOLD;

    if (sample_size_play_bt == AUD_BITS_16)
    {
        int16_t *sour_p=(int16_t *)(playback_buf_bt+playback_size_bt/2);
        int16_t *mid_p=(int16_t *)(buf);
        int16_t *mid_p_8=(int16_t *)(buf+mc_len_bytes-mc_len_bytes_run);
        int16_t *dest_p=(int16_t *)buf;

        if(buf == playback_buf_mc)
        {
            sour_p=(int16_t *)playback_buf_bt;
        }

        delay_sample=DELAY_SAMPLE_MC;

        for(i=0,j=0;i<delay_sample;i=i+2)
        {
            mid_p[j++]=delay_buf_bt[i];
            mid_p[j++]=delay_buf_bt[i+1];
        }

        for(i=0;i<playback_len_bytes/2-delay_sample;i=i+2)
        {
            mid_p[j++]=sour_p[i];
            mid_p[j++]=sour_p[i+1];
        }

        for(j=0;i<playback_len_bytes/2;i=i+2)
        {
            delay_buf_bt[j++]=sour_p[i];
            delay_buf_bt[j++]=sour_p[i+1];
        }

        if(playback_samplerate_ratio_bt<=SAMPLERATE_RATIO_THRESHOLD)
        {
            for(i=0,j=0;i<playback_len_bytes/2;i=i+2*(SAMPLERATE_RATIO_THRESHOLD/playback_samplerate_ratio_bt))
            {
                mid_p_8[j++]=mid_p[i];
                mid_p_8[j++]=mid_p[i+1];
            }
        }
        else
        {
            for(i=0,j=0;i<playback_len_bytes/2;i=i+2)
            {
                for(k=0;k<playback_samplerate_ratio_bt/SAMPLERATE_RATIO_THRESHOLD;k++)
                {
                    mid_p_8[j++]=mid_p[i];
                    mid_p_8[j++]=mid_p[i+1];
                }
            }
        }

        anc_mc_run_stereo((uint8_t *)mid_p_8,mc_len_bytes_run,left_gain,right_gain,AUD_BITS_16);
        for(i=0,j=0;i<(mc_len_bytes_run)/2;i=i+2)
        {
            int32_t l_value=mid_p_8[i];
            int32_t r_value=mid_p_8[i+1];

#ifdef ANC_FB_MC_96KHZ
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
#else
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
#endif
        }
    }
    else if (sample_size_play_bt == AUD_BITS_24)
    {
        int32_t *sour_p=(int32_t *)(playback_buf_bt+playback_size_bt/2);
        int32_t *mid_p=(int32_t *)(buf);
        int32_t *mid_p_8=(int32_t *)(buf+mc_len_bytes-mc_len_bytes_run);
        int32_t *dest_p=(int32_t *)buf;

        if(buf == (playback_buf_mc))
        {
            sour_p=(int32_t *)playback_buf_bt;
        }

        delay_sample=DELAY_SAMPLE_MC;

        for(i=0,j=0;i<delay_sample;i=i+2)
        {
            mid_p[j++]=delay_buf_bt[i];
            mid_p[j++]=delay_buf_bt[i+1];
        }

         for(i=0;i<playback_len_bytes/4-delay_sample;i=i+2)
        {
            mid_p[j++]=sour_p[i];
            mid_p[j++]=sour_p[i+1];
        }

         for(j=0;i<playback_len_bytes/4;i=i+2)
        {
            delay_buf_bt[j++]=sour_p[i];
            delay_buf_bt[j++]=sour_p[i+1];
        }

        if(playback_samplerate_ratio_bt<=SAMPLERATE_RATIO_THRESHOLD)
        {
            for(i=0,j=0;i<playback_len_bytes/4;i=i+2*(SAMPLERATE_RATIO_THRESHOLD/playback_samplerate_ratio_bt))
            {
                mid_p_8[j++]=mid_p[i];
                mid_p_8[j++]=mid_p[i+1];
            }
        }
        else
        {
            for(i=0,j=0;i<playback_len_bytes/4;i=i+2)
            {
                for(k=0;k<playback_samplerate_ratio_bt/SAMPLERATE_RATIO_THRESHOLD;k++)
                {
                    mid_p_8[j++]=mid_p[i];
                    mid_p_8[j++]=mid_p[i+1];
                }
            }
        }

        anc_mc_run_stereo((uint8_t *)mid_p_8,mc_len_bytes_run,left_gain,right_gain,AUD_BITS_24);
        for(i=0,j=0;i<(mc_len_bytes_run)/4;i=i+2)
        {
            int32_t l_value=mid_p_8[i];
            int32_t r_value=mid_p_8[i+1];

#ifdef ANC_FB_MC_96KHZ
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
#else
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
            dest_p[j++]=l_value;
            dest_p[j++]=r_value;
#endif

        }
    }
  //  end_time = hal_sys_timer_get();

 //   TRACE_AUD_STREAM_I("%s:run time: %d", __FUNCTION__, end_time-begin_time);

    return 0;
}
#endif
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
static int32_t stereo_surround_ldac = 0;
extern "C" int32_t stereo_surround_status;
extern "C" int32_t audio_process_stereo_surround_onoff(int32_t onoff);
int32_t stereo_surround_is_ldac(void){
    return stereo_surround_ldac;
}
#endif

uint32_t app_bt_stream_get_dma_buffer_delay_us(void)
{
    uint32_t dma_buffer_delay_us = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (!af_stream_get_cfg(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg, false)){
        if (stream_cfg.bits <= AUD_BITS_16) {
            dma_buffer_delay_us = stream_cfg.data_size/stream_cfg.channel_num/2*1000000LL/stream_cfg.sample_rate;
        }else{
            dma_buffer_delay_us = stream_cfg.data_size/stream_cfg.channel_num/4*1000000LL/stream_cfg.sample_rate;
        }
    }
    return dma_buffer_delay_us;
}

uint32_t app_bt_stream_get_dma_buffer_samples(void)
{
    uint32_t dma_buffer_delay_samples = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (stream_route_info.output_route_info) {
        return stream_route_info.buffer_samples;
    }
#endif

    if (af_stream_get_cfg(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg, false) == 0) {
        if (stream_cfg.bits <= AUD_BITS_16) {
            dma_buffer_delay_samples = stream_cfg.data_size / stream_cfg.channel_num / 2;
        } else {
            dma_buffer_delay_samples = stream_cfg.data_size / stream_cfg.channel_num / 4;
        }
    }

    return dma_buffer_delay_samples;
}

void app_bt_stream_playback_irq_notification(void)
{
    uint8_t a2dp_device = bes_aud_bt->aud_get_curr_a2dp_device();
    app_bt_stream_trigger_result(a2dp_device);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_tws_ibrt_audio_analysis_interrupt_tick();
#endif
}

#if defined(A2DP_LHDCV5_ON)
bool app_bt_stream_lhdc_get_ext_flags(uint32_t flags)
{
    return bes_aud_bt->a2dp_lhdc_get_ext_flags(flags);
}
#endif

extern void a2dp_audio_set_mtu_limit(uint8_t mut);
extern float a2dp_audio_latency_factor_get(void);
#if !defined(BT_SVC_MODULE_IBRT_ENABLED)
extern void a2dp_decoder_bth_set_first_run(A2DP_AUDIO_STARTFRAME_INFO_T headframe);
#endif

int app_bt_stream_detect_next_packet_cb(uint8_t device_id,
                                        btif_media_header_t *header,
                                        unsigned char *buf,
                                        unsigned int len)
{
    if (app_bt_stream_trigger_onprocess()) {
#if !defined(BT_SVC_MODULE_IBRT_ENABLED)
#ifdef A2DP_DECODER_CROSS_CORE
        A2DP_AUDIO_STARTFRAME_INFO_T start_frame_info;
        start_frame_info.sequenceNumber = header->sequenceNumber;
        start_frame_info.curSubSequenceNumber = 0;
        start_frame_info.is_ignore = false;
        a2dp_decoder_bth_set_first_run(start_frame_info);
#endif
#endif
        TRACE_AUD_STREAM_I("[AUTO_SYNC] start");
        app_bt_stream_trigger_start(device_id, 0);
    }

    return 0;
}

void app_audio_buffer_check(void)
{
    bool buffer_check = (APP_AUDIO_BUFFER_SIZE + APP_CAPTURE_AUDIO_BUFFER_SIZE) <= syspool_original_size();

    TRACE_AUD_STREAM_I("audio buf size[%d] capture buf size[%d] total available space[%d]",
        APP_AUDIO_BUFFER_SIZE, APP_CAPTURE_AUDIO_BUFFER_SIZE, syspool_original_size());

    ASSERT(buffer_check,
        "Audio buffer[%d]+Capture buffer[%d] exceeds the maximum ram sapce[%d]",
        APP_AUDIO_BUFFER_SIZE, APP_CAPTURE_AUDIO_BUFFER_SIZE, syspool_original_size());
}

static enum APP_SYSFREQ_FREQ_T sbc_player_reselect_freq(
                enum APP_SYSFREQ_FREQ_T old_freq, uint8_t codec_type, enum AUD_SAMPRATE_T sample_rate)
{
#ifdef A2DP_DECODER_CROSS_CORE
#if defined(XZX_CODE) && (defined(__AUDIO_DRC__) || defined(__AUDIO_LIMITER__))
    // The audio process chain still runs on this core with the cross-core decoder.
    // The returns below skip the DRC/limiter 208M request further down, which
    // overloads the CPU and ends in the app_audio "osMailAlloc error" assert.
    return APP_SYSFREQ_208M;
#endif
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#if defined(IBRT_UI)
    if ((app_ibrt_conn_support_max_mobile_dev() == 2) &&
        (bt_adapter_count_mobile_link() > 1))
    {
        return APP_SYSFREQ_78M;
    }
#endif
#endif
    if (sample_rate == AUD_SAMPRATE_96000){
        return APP_SYSFREQ_52M;
    } else if (BT_A2DP_CODEC_TYPE_SBC == codec_type) {
        return APP_SYSFREQ_48M;
    } else {
        return APP_SYSFREQ_15M;
    }
#endif

    enum APP_SYSFREQ_FREQ_T freq = old_freq;

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
    stereo_surround_ldac = 0;
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#if defined(IBRT_UI)
    if ((app_ibrt_conn_support_max_mobile_dev() == 2) &&
        (bt_adapter_count_mobile_link() > 1))
    {
        if (freq < APP_SYSFREQ_104M)
        {
            freq = APP_SYSFREQ_104M;
        }
    }
#endif
#endif

#if defined(APP_MUSIC_26M) && !defined(__SW_IIR_EQ_PROCESS__)&& !defined(__HW_IIR_EQ_PROCESS__)&& !defined(__HW_FIR_EQ_PROCESS__)
    if (freq < APP_SYSFREQ_26M) {
        freq = APP_SYSFREQ_26M;
    }
#else
    if (freq < APP_SYSFREQ_52M) {
        freq = APP_SYSFREQ_52M;
    }
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
    if (freq < APP_SYSFREQ_104M) {
        freq = APP_SYSFREQ_104M;
    }
#endif

#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON) ||defined(A2DP_AAC_ON) || defined(A2DP_SCALABLE_ON) || defined(A2DP_LDAC_ON) || defined(A2DP_L2HC_ON) || defined(A2DP_MIHC_ON)
    TRACE_AUD_STREAM_I("[A2DP_PLAYER] codec_type:%d", codec_type);
#endif

    POSSIBLY_UNUSED bool isFreqConfiguredFromCodecType = false;

#if defined(A2DP_AAC_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_MPEG2_4_AAC) {
        if(freq < APP_SYSFREQ_52M) {
            freq = APP_SYSFREQ_52M;
        }
        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(A2DP_SCALABLE_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
    {
        if(a2dp_sample_rate==44100)
        {
            if(freq < APP_SYSFREQ_78M) {
                freq = APP_SYSFREQ_78M;
            }
        }
        else if(a2dp_sample_rate==96000)
        {
            if (freq < APP_SYSFREQ_208M) {
                freq = APP_SYSFREQ_208M;
            }
        }

        isFreqConfiguredFromCodecType = true;
    }
    TRACE_AUD_STREAM_I("[A2DP_PLAYER] a2dp_sample_rate=%d",a2dp_sample_rate);
#endif


#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON) || defined(A2DP_LDAC_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP){
        if (freq < APP_SYSFREQ_104M) {
            freq = APP_SYSFREQ_104M;
        }

        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(A2DP_LC3_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP){
        if (freq < APP_SYSFREQ_104M) {
            freq = APP_SYSFREQ_104M;
        }

        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(A2DP_L2HC_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP){
        if (freq < APP_SYSFREQ_208M) {
            freq = APP_SYSFREQ_208M;
        }
        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(A2DP_MIHC_ON)
    if (!isFreqConfiguredFromCodecType &&
        codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP){
        if (freq < APP_SYSFREQ_208M) {
            freq = APP_SYSFREQ_208M;
        }
        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(__AUDIO_DRC__) || defined(__AUDIO_LIMITER__)
    freq = (freq < APP_SYSFREQ_208M) ? APP_SYSFREQ_208M : freq;
#endif

#ifdef A2DP_CP_ACCEL
    // Default freq for SBC
    freq = APP_SYSFREQ_26M;
#if !defined(AUDIO_DSP_ACCEL)
    if (freq < APP_SYSFREQ_52M) {
        freq = APP_SYSFREQ_52M;
    }
#endif
    POSSIBLY_UNUSED uint8_t nonType = bta_get_curr_a2dp_vender_codec_type();
#if defined(A2DP_LHDC_ON)
    if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
        && (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)){
        freq = APP_SYSFREQ_52M;
        if (a2dp_sample_rate==AUD_SAMPRATE_96000)
        {
            freq = APP_SYSFREQ_104M;
        }
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
        stereo_surround_ldac = 1;
#endif
    }
#endif // A2DP_LHDC_ON
#if defined(A2DP_LHDCV5_ON)
    if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
        && (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)){
        freq = APP_SYSFREQ_208M;
        if (a2dp_sample_rate==AUD_SAMPRATE_96000)
        {
            freq = APP_SYSFREQ_208M;
#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_CP__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
            stereo_surround_ldac = 2;
#endif
        }
    }
#endif // A2DP_LHDCV5_ON
#if defined(A2DP_LDAC_ON)
    if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
        && (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC)){
        freq = APP_SYSFREQ_48M;
    }
#endif // A2DP_LDAC_ON
#if defined(A2DP_MIHC_ON)
    if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
        && (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC)){
        if (freq < APP_SYSFREQ_208M) {
            freq = APP_SYSFREQ_208M;
        }
        isFreqConfiguredFromCodecType = true;
    }
#endif
#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
    if (freq < APP_SYSFREQ_52M) {
        freq = APP_SYSFREQ_52M;
    }
#endif // AUDIO_ANC_FB_MC && ANC_APP && !__AUDIO_RESAMPLE__
#endif // A2DP_CP_ACCEL

#if defined(PLAYBACK_FORCE_48K)
    if (freq < APP_SYSFREQ_104M) {
        freq = APP_SYSFREQ_104M;
    }
#endif

#if defined(AUDIO_EQ_TUNING)
    if (freq < APP_SYSFREQ_104M) {
        freq = APP_SYSFREQ_104M;
    }
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#if defined(IBRT_UI)
    if(app_ibrt_conn_support_max_mobile_dev() == 2)
    {
        if((codec_type == BT_A2DP_CODEC_TYPE_SBC) && (a2dp_sample_rate == AUD_SAMPRATE_48000))
        {
            freq = APP_SYSFREQ_52M;
            TRACE(1,"sbc 48k freq %d",freq);
        }
    }
#endif
#endif
    if (freq < APP_SYSFREQ_52M)
    {
        if (bt_adapter_count_streaming_a2dp() > 1)
        {
            freq = APP_SYSFREQ_52M;
        }
    }
    return freq;
}

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
static void bt_set_pa_envelope_config(uint8_t bypass)
{
    audio_process_pa_envelope_cfg_t cfg = {0};
    cfg.bypass = bypass;
    cfg.down_delay_time = 2;
    cfg.up_delay_time = 1;
    audio_process_pa_envelope_set_cfg(&cfg);
}
#endif

bool bt_a2dp_is_run(void)
{
    return amgr_is_bt_a2dp_on();
}

static int bt_a2dp_player(enum PLAYER_OPER_T on, enum APP_SYSFREQ_FREQ_T freq)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
#ifdef AUDIO_ANC_FB_ADJ_MC
    struct AF_STREAM_CONFIG_T stream_cfg_adj_mc;
#endif

    enum AUD_SAMPRATE_T sample_rate;
    POSSIBLY_UNUSED const char *g_log_player_oper_str[] =
    {
        "PLAYER_OPER_START",
        "PLAYER_OPER_STOP",
        "PLAYER_OPER_RESTART",
    };

    uint8_t* bt_audio_buff = NULL;

    uint8_t POSSIBLY_UNUSED *bt_eq_buff = NULL;
    uint32_t POSSIBLY_UNUSED eq_buff_size = 0;
    uint8_t POSSIBLY_UNUSED play_samp_size;
    uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t POSSIBLY_UNUSED dma_base;
    bool a2dp_is_run = amgr_is_bt_a2dp_on();
    TRACE_AUD_STREAM_I("[A2DP_PLAYER] work:%d op:%s freq:%d :sample:%d \n",
            a2dp_is_run, g_log_player_oper_str[on], freq,a2dp_sample_rate);

    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_104M);

    if ((a2dp_is_run && on == PLAYER_OPER_START) || (!a2dp_is_run && on == PLAYER_OPER_STOP))
    {
        TRACE_AUD_STREAM_W("[A2DP_PLAYER],fail,isRun=%x,on=%x",a2dp_is_run,on);
        app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
        return 0;
    }

    if (rmt_a2dp_sink_dev_onoff_cb!=NULL)
    {
        rmt_a2dp_sink_dev_onoff_cb(on==PLAYER_OPER_START);
        amgr_set_bt_a2dp_is_on((on != PLAYER_OPER_STOP));
        return 0;
    }

    if (on == PLAYER_OPER_START || on == PLAYER_OPER_RESTART)
    {
        app_bt_set_main_priority(osPriorityAboveNormal);
        af_set_priority(AF_USER_SBC, osPriorityHigh);
    }
    POSSIBLY_UNUSED uint8_t codec_type = bta_get_curr_a2dp_codec_type();
    POSSIBLY_UNUSED uint8_t nonType = bta_get_curr_a2dp_vender_codec_type();

    if (on == PLAYER_OPER_STOP || on == PLAYER_OPER_RESTART)
    {
#ifndef AF_STREAM_ID_0_PLAYBACK_FADEOUT
#if defined(AUDIO_USER_PROCESS_EN) && defined(AUDIO_SW_GIAN_NORMALIZATION)
        audio_user_sw_gain_process_fade_out();
        osDelay(100);
#endif
#endif
#ifdef __THIRDPARTY
        start_by_music = false;
#endif

#ifdef PLAYBACK_USE_I2S
        hal_cmu_audio_resample_enable();
#endif

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        bool isToClearActiveMedia = audio_prompt_clear_pending_stream(PENDING_TO_STOP_A2DP_STREAMING);
        if (isToClearActiveMedia)
        {
            // clear active media mark
            bt_media_clear_media_type(BT_STREAM_MUSIC, BT_DEVICE_ID_1);
            bt_media_current_music_set(BT_DEVICE_INVALID_ID);
        }
#endif
#if (A2DP_DECODER_VER == 2)
        a2dp_audio_preparse_stop();
#endif

        if (bt_is_playback_triggered())
        {
#ifdef AF_STREAM_ID_0_PLAYBACK_FADEOUT
#if defined(ANC_ASSIST_USE_INT_CODEC)
            af_stream_playback_fadeout(AUD_STREAM_ID_0, 30);
#else
            af_stream_playback_fadeout(AUD_STREAM_ID_0, 10);
#endif
#endif
        }
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        app_bt_stream_ibrt_auto_synchronize_stop();
        app_tws_ibrt_audio_analysis_stop();
        app_tws_ibrt_audio_sync_stop();
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (stream_route_info.output_route_info)
    {
        app_bt_output_route_deinit();
    }
#endif

#if (A2DP_DECODER_VER == 2)
        a2dp_audio_stop();
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            af_codec_set_playback_post_handler(NULL);
            af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        }

#ifdef A2DP_DUMP_REF_FB
        af_stream_stop(A2DP_DUMP_STREAM_ID, AUD_STREAM_CAPTURE);
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
#ifdef AUDIO_ANC_FB_ADJ_MC
        af_stream_stop(ADJ_MC_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
        af_stream_stop(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
        calib_reset = 1;
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            if(adma_ch != HAL_DMA_CHAN_NONE)
            {
                bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
            }
        }

#if defined(__AUDIO_SPECTRUM__)
        audio_spectrum_close();
#endif

#ifdef AUDIO_USER_PROCESS_EN
#ifdef AUDIO_SW_GIAN_NORMALIZATION
        if(audio_user_sw_gain_process_is_enable())
        {
            audio_user_sw_gain_process_close();
        }
#endif
#ifdef AUDIO_PROCESS_NORMALIZATION
        if (audio_user_process_is_enable())
        {
            audio_user_process_close();
        }
#endif
#else
        audio_process_close();
#endif

        TRACE_AUD_STREAM_I("[A2DP_PLAYER] syspool free size: %d/%d", syspool_free_size(), syspool_total_size());

#if !(defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE))
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, 0);
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        }
#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_release(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif

#ifdef AF_CALLBACK_USE_TMP_BUF
        g_af_play_tmp_buf = NULL;
#endif

#ifdef A2DP_DUMP_REF_FB
		af_stream_close(A2DP_DUMP_STREAM_ID, AUD_STREAM_CAPTURE);
        app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_32K);
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
#ifdef AUDIO_ANC_FB_ADJ_MC
		af_stream_close(ADJ_MC_STREAM_ID, AUD_STREAM_CAPTURE);
        app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_32K);
#endif

        af_stream_close(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_release(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
#endif

        bt_a2dp_mode = 0;

#ifdef AI_AEC_CP_ACCEL
        cp_aec_deinit();
#endif

#if defined(ANC_ASSIST_ENABLED)
        app_anc_assist_set_playback_info(AUD_SAMPRATE_NULL);
        app_anc_assist_set_mode(ANC_ASSIST_MODE_STANDALONE);
#endif

#if defined(CODEC_DAC_MULTI_VOLUME_TABLE)
        hal_codec_set_dac_volume_table(NULL, 0);
#endif

        af_set_irq_notification(NULL);
        if (on == PLAYER_OPER_STOP)
        {
            A2DP_SYSVIEW_PLAYER_STOP();
            app_bt_stream_trigger_checker_stop();
#ifdef __A2DP_PLAYER_USE_BT_TRIGGER__
            app_bt_stream_trigger_deinit();
#endif
            a2dp_audio_deinit();

#ifdef A2DP_DUMP_REF_FB
			audio_dump_deinit();
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)&&defined(AUDIO_ANC_FB_ADJ_MC)
            adj_mc_deinit();
#endif
#if !defined(NO_OVERLAY)
            app_overlay_unloadall();
#endif
#ifdef __THIRDPARTY
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_STOP2MIC, 0);
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START, 0);
#endif
            app_audio_set_a2dp_freq(APP_SYSFREQ_32K);
            af_set_priority(AF_USER_SBC, osPriorityAboveNormal);
            app_bt_set_main_priority(osPriorityHigh);

#if defined(__IAG_BLE_INCLUDE__)
            bes_ble_gap_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_A2DP,
                                           USER_ALL,
                                           BLE_ADV_INVALID_INTERVAL);
#endif
        }
        bt_set_playback_triggered(false);
    }

    if (on == PLAYER_OPER_START || on == PLAYER_OPER_RESTART)
    {
        A2DP_SYSVIEW_PLAYER_START(codec_type);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#if defined(IBRT_UI)
        bts_core_start_boost_freq();
#endif
#endif

        bt_set_playback_triggered(false);

#if defined(__IAG_BLE_INCLUDE__)
        bes_ble_gap_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_A2DP,
                                       USER_ALL,
                                       BLE_ADVERTISING_INTERVAL);
#endif

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        audio_prompt_stop_playing();
#endif

#ifdef __THIRDPARTY
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_STOP, 0);
#endif

        bt_media_volume_ptr_update_by_mediatype(BT_STREAM_MUSIC);
        stream_local_volume = btdevice_volume_p->a2dp_vol;

#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
        sample_rate = AUD_SAMPRATE_50781;
#else
        sample_rate = a2dp_sample_rate;
#endif
        freq = sbc_player_reselect_freq(freq, codec_type, sample_rate);
        app_audio_set_a2dp_freq(freq);
        TRACE_AUD_STREAM_I("[A2DP_PLAYER] sysfreq %d", freq);

#if defined(ENABLE_CALCU_CPU_FREQ_LOG)
        TRACE_AUD_STREAM_I("[A2DP_PLAYER] sysfreq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
#endif

        if (on == PLAYER_OPER_START)
        {
            ASSERT(!app_ring_merge_isrun(), "Ring playback will be abnormal, please check.");

#if !defined(NO_OVERLAY)
            if (codec_type == BT_A2DP_CODEC_TYPE_SBC)
            {
                app_overlay_select(APP_OVERLAY_A2DP);
            }
#if defined(A2DP_AAC_ON)
            else if (codec_type == BT_A2DP_CODEC_TYPE_MPEG2_4_AAC)
            {
                app_overlay_select(APP_OVERLAY_A2DP_AAC);
            }
#endif
            else if (codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            {
                TRACE(0, "[APP_BT_STREAM] %d, nonType %d", __LINE__, nonType);
                if (nonType == BT_A2DP_CODEC_NONE_TYPE_INVALID)
                {
                    TRACE(0, "WARNING nonType Invalid");
                }
#if defined(A2DP_LHDC_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)
                {
                    app_overlay_select(APP_OVERLAY_A2DP_LHDC);
                }
#endif // A2DP_LHDC_ON
#if defined(A2DP_LHDCV5_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)
                {
                    app_overlay_select(APP_OVERLAY_A2DP_LHDC_V5);
                }
#endif // A2DP_LHDCV5_ON
#if defined(A2DP_SCALABLE_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_SCALABLE)
                {
                    app_overlay_select(APP_OVERLAY_A2DP_SCALABLE);
                }
#endif // A2DP_SCALABLE_ON
#if defined(A2DP_LDAC_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC)
                {
                    app_overlay_select(APP_OVERLAY_A2DP_LDAC);
                }
#endif // A2DP_LDAC_ON
#if defined(A2DP_LC3_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LC3)
                {
                    TRACE(0,"bt_a2dp_player lc3 overlay select \n");
                    app_overlay_select(APP_OVERLAY_A2DP_LC3);
                }
#endif // A2DP_LC3_ON
#if defined(A2DP_L2HC_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_L2HC)
                {
                    TRACE(0,"bt_a2dp_player l2hc overlay select \n");
                    app_overlay_select(APP_OVERLAY_A2DP_L2HC);
                }
#endif // A2DP_L2HC_ON
#if defined(A2DP_MIHC_ON)
                else if (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC)
                {
                    TRACE(0,"bt_sbc_player mihc overlay select \n");
                    app_overlay_select(APP_OVERLAY_A2DP_MIHC);
                }
#endif // A2DP_MIHC_ON
                else
                {
                    TRACE(0, "WARNING nonType Invalid");
                }
            }
            else
            {
                app_overlay_select(APP_OVERLAY_A2DP);
            }
#endif
#ifdef A2DP_DSP
            app_dsp_hifi4_init(APP_DSP_HIFI4_USER_A2DP);
#endif

#ifdef __THIRDPARTY
            app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START2MIC, 0);
#endif

            bt_a2dp_mode = 1;
        }

        app_audio_mempool_init_with_specific_size(app_audio_mempool_size());

#ifdef __THIRDPARTY
        start_by_music = true;
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START, 0);
#endif
#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
        sample_rate = AUD_SAMPRATE_50781;
#else
        sample_rate = a2dp_sample_rate;
#endif

#ifdef PLAYBACK_USE_I2S
        hal_cmu_audio_resample_disable();
#endif

#if defined(CODEC_DAC_MULTI_VOLUME_TABLE)
        hal_codec_set_dac_volume_table(codec_dac_a2dp_vol, ARRAY_SIZE(codec_dac_a2dp_vol));
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;

        stream_cfg.sample_rate = sample_rate;
#ifdef PLAYBACK_FORCE_48K
        if (sample_rate == AUD_SAMPRATE_44100) {
            stream_cfg.sample_rate = AUD_SAMPRATE_48000;
        }
#endif

#ifdef FPGA
        stream_cfg.device = AUD_STREAM_USE_EXT_CODEC;
#else
#ifdef PLAYBACK_USE_I2S
        stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
#else
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#endif
#endif
#ifdef PLAYBACK_USE_I2S
        stream_cfg.io_path = AUD_IO_PATH_NULL;
#else
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
#endif

        stream_cfg.vol = stream_local_volume;
        stream_cfg.handler = bt_a2dp_player_more_data;

#if defined(A2DP_SCALABLE_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_SCALABLE))
        {
            stream_cfg.data_size = SCALABLE_FRAME_SIZE*8;
        }else
#endif
#if defined(A2DP_LHDC_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)){
#if defined(A2DP_LHDC_V3)
            //stream_cfg.data_size = LHDC_AUDIO_96K_BUFF_SIZE;
            if (bes_aud_bt->a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_LLAC))
            {
                if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) {
                    stream_cfg.data_size = LHDC_AUDIO_44P1K_BUFF_SIZE;
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE 44.1K Buffer (kaiden:220)");

                } else {
                    stream_cfg.data_size = LHDC_AUDIO_BUFF_SIZE;
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE Normal Buffer");
                }
            }else if(bes_aud_bt->a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_V4)) {
                if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) {
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] LHDC V4 USE 44.1K Buffer");
                    stream_cfg.data_size = (LHDC_AUDIO_96K_BUFF_SIZE >> 2);
                } else {
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE 96K Buffer");
                    stream_cfg.data_size = LHDC_AUDIO_96K_BUFF_SIZE;
                }
            }else{
                if (bes_aud_bt->a2dp_lhdc_config_llc_get()){
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDC_LLC");
                    stream_cfg.data_size = LHDC_LLC_AUDIO_BUFF_SIZE;
                }
                else if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) {
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] LHDC V4 USE 44.1K Buffer");
                    stream_cfg.data_size = (LHDC_AUDIO_96K_BUFF_SIZE >> 2);
                } else {
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE 96K Buffer");
                    stream_cfg.data_size = LHDC_AUDIO_96K_BUFF_SIZE;
                }
            }
#else
            stream_cfg.data_size = LHDC_AUDIO_BUFF_SIZE;
#endif
        }else
#endif //#if defined(A2DP_LHDC_ON)
#if defined(A2DP_LHDCV5_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)){
            if (bes_aud_bt->a2dp_lhdc_config_llc_get()){
                // LL
                if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) ||
                    (bt_get_sbc_sample_rate() == AUD_SAMPRATE_48000)) {
                    // 44.1KHz or 48KHz
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5-LL 44.1KHz or 48KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_48K_LLC_BUFF_SIZE;
                } else if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_96000){
                    // 96KHz

                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5-LL 96KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_96K_LLC_BUFF_SIZE;
                } else {
                    // 192KHz

                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5-LL 192KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_192K_LLC_BUFF_SIZE;
                }
            } else {
                // Normal
                if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) ||
                    (bt_get_sbc_sample_rate() == AUD_SAMPRATE_48000)) {
                    // 44.1KHz or 48KHz
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5 44.1KHz or 48KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_48K_BUFF_SIZE;
                } else if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_96000){
                    // 96KHz
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5 96KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_96K_BUFF_SIZE;
                } else {
                    // 192KHz
                    TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE LHDCV5 192KHz Buf");

                    stream_cfg.data_size = LHDCV5_AUDIO_192K_BUFF_SIZE;
                }
            }
        }else
#endif //#if defined(A2DP_LHDCV5_ON)
#if defined(A2DP_LDAC_ON)
        if((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC))
            stream_cfg.data_size = BT_AUDIO_BUFF_SIZE_LDAC;
        else
#endif
#if defined(A2DP_AAC_ON)
        if (codec_type == BT_A2DP_CODEC_TYPE_MPEG2_4_AAC)
            stream_cfg.data_size = BT_AUDIO_BUFF_AAC_SIZE;
        else
#endif
#if defined(A2DP_LC3_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_LC3))
        {
            if (bt_get_sbc_sample_rate() == AUD_SAMPRATE_96000) {
                stream_cfg.data_size = LC3_AUDIO_96K_BUFF_SIZE;
            } else {
                stream_cfg.data_size = LC3_AUDIO_BUFF_SIZE;
            }
        }else
#endif
#if defined(A2DP_L2HC_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_L2HC))
        {
            uint8_t duration = bes_bt_a2dp_get_curr_duration();
            TRACE(0, "L2HC duration %d", duration/10);
            if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) ||
                (bt_get_sbc_sample_rate() == AUD_SAMPRATE_48000)) {
                // 44.1KHz or 48KHz
                TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE L2HC 44.1KHz or 48KHz Buf");
                if(duration == 50)
                    stream_cfg.data_size = L2HC_AUDIO_BUFF_SIZE_1; //duration 5
                else
                    stream_cfg.data_size = L2HC_AUDIO_BUFF_SIZE_2; //duration 10
            } else if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_88200) ||
                       (bt_get_sbc_sample_rate() == AUD_SAMPRATE_96000)) {
                // 88.2KHz or 96KHz
                TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE L2HC 88.2KHz or 96KHz Buf");
                if(duration == 50)
                    stream_cfg.data_size = L2HC_AUDIO_BUFF_SIZE_2; //duration 5
                else
                    stream_cfg.data_size = L2HC_AUDIO_BUFF_SIZE_3; //duration 10
            }
        } else
#endif
#if defined(A2DP_MIHC_ON)
        if ((codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
            && (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC))
        {
            uint8_t duration = bes_bt_a2dp_get_curr_duration();
            TRACE(0, "MIHC duration %d", duration/10);
            if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_44100) ||
                (bt_get_sbc_sample_rate() == AUD_SAMPRATE_48000)) {
                // 44.1KHz or 48KHz
                TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE MIHC 44.1KHz or 48KHz Buf");
                if(duration == 50)
                    stream_cfg.data_size = MIHC_AUDIO_BUFF_SIZE_1; //duration 5
                else
                    stream_cfg.data_size = MIHC_AUDIO_BUFF_SIZE_2; //duration 10
            } else if ((bt_get_sbc_sample_rate() == AUD_SAMPRATE_96000)) {
                // 96KHz
                TRACE_AUD_STREAM_I("[A2DP_PLAYER] USE MIHC 96KHz Buf");
                if(duration == 50)
                    stream_cfg.data_size = MIHC_AUDIO_BUFF_SIZE_2; //duration 5
                else
                    stream_cfg.data_size = MIHC_AUDIO_BUFF_SIZE_3; //duration 10
            }
        }else
#endif
        {
            if (stream_cfg.sample_rate == AUD_SAMPRATE_44100){
                stream_cfg.data_size = BT_AUDIO_BUFF_SBC_44P1K_SIZE;
            }else{
                stream_cfg.data_size = BT_AUDIO_BUFF_SBC_48K_SIZE;
            }
        }

        stream_cfg.bits = AUD_BITS_16;

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
#ifdef A2DP_EQ_24BIT
            stream_cfg.data_size *= 2;
            stream_cfg.bits = AUD_BITS_24;
            TRACE(0, "ZY %s %d data size %d bits %d", __func__, __LINE__, stream_cfg.data_size, stream_cfg.bits);
#elif defined(A2DP_SCALABLE_ON) || defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON)
            if (codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP) {
                stream_cfg.data_size *= 2;
                stream_cfg.bits = AUD_BITS_24;
            }
#endif
        }

#if 0//defined(A2DP_LHDC_ON)
        if (codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
        {
            if(bt_a2dp_player_get_sample_bit() == AUD_BITS_16)
            {
                stream_cfg.bits = AUD_BITS_16;
            }
        }
#endif

        a2dp_data_buf_size = stream_cfg.data_size;
        app_audio_mempool_get_buff(&bt_audio_buff, stream_cfg.data_size);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);
#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
        lowdelay_sample_size_play_bt=stream_cfg.bits;
        lowdelay_sample_rate_play_bt=stream_cfg.sample_rate;
        lowdelay_data_size_play_bt=stream_cfg.data_size;
        lowdelay_playback_ch_num_bt=stream_cfg.channel_num;
#endif


#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        uint8_t* promptTmpSourcePcmDataBuf;
        uint8_t* promptTmpTargetPcmDataBuf;
        uint8_t* promptPcmDataBuf;
        uint8_t* promptResamplerBuf;

        app_audio_mempool_get_buff(&promptTmpSourcePcmDataBuf, AUDIO_PROMPT_SOURCE_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptTmpTargetPcmDataBuf, AUDIO_PROMPT_TARGET_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptPcmDataBuf, AUDIO_PROMPT_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptResamplerBuf, AUDIO_PROMPT_BUF_SIZE_FOR_RESAMPLER);

        audio_prompt_buffer_config(MIX_WITH_A2DP_STREAMING,
                                   stream_cfg.channel_num,
                                   stream_cfg.bits,
                                   promptTmpSourcePcmDataBuf,
                                   promptTmpTargetPcmDataBuf,
                                   promptPcmDataBuf,
                                   AUDIO_PROMPT_PCM_BUFFER_SIZE,
                                   promptResamplerBuf,
                                   AUDIO_PROMPT_BUF_SIZE_FOR_RESAMPLER);
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        sample_size_play_bt = stream_cfg.bits;
        sample_rate_play_bt = stream_cfg.sample_rate;
        data_size_play_bt = stream_cfg.data_size;
        playback_buf_bt = stream_cfg.data_ptr;
        playback_size_bt = stream_cfg.data_size;
        if (sample_rate_play_bt == AUD_SAMPRATE_96000)
        {
            playback_samplerate_ratio_bt = 4;
        }
        else
        {
            playback_samplerate_ratio_bt = 8;
        }
        playback_ch_num_bt=stream_cfg.channel_num;
        mid_p_8_old_l=0;
        mid_p_8_old_r=0;
#endif

#if defined(PLAYBACK_FORCE_48K)
        if (stream_cfg.bits == AUD_BITS_16) {
            force48k_pcm_bytes = sizeof(int16_t);
        } else {
            force48k_pcm_bytes = sizeof(int32_t);
        }

        if (sample_rate == AUD_SAMPRATE_44100) {
            force48k_resample_needed = true;
            force48k_resample= app_force48k_resample_any_open(bt_get_sbc_sample_rate(), stream_cfg.channel_num,
                                app_force48k_resample_iter, stream_cfg.data_size / stream_cfg.channel_num / (force48k_pcm_bytes / sizeof(int16_t)),
                                (float)sample_rate / AUD_SAMPRATE_48000);
            TRACE(3, "[%s] Resample: %d --> %d", __func__, sample_rate, AUD_SAMPRATE_48000);
        } else {
            force48k_resample_needed = false;
            TRACE(0,"[%s] sample %d not need resample",__func__,sample_rate);
        }
#endif

#if defined(ANC_ASSIST_ENABLED)
        app_anc_assist_set_playback_info(stream_cfg.sample_rate);
#if 1
        app_anc_assist_set_mode(ANC_ASSIST_MODE_MUSIC);
#else
        if (codec_type == BT_A2DP_CODEC_TYPE_MPEG2_4_AAC) {
            app_anc_assist_set_mode(ANC_ASSIST_MODE_MUSIC_AAC);
        } else if (codec_type == BT_A2DP_CODEC_TYPE_SBC) {
            app_anc_assist_set_mode(ANC_ASSIST_MODE_MUSIC_SBC);
        } else if (codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP) {
            // TODO: Be careful audioflinger callback frame length.
            app_anc_assist_set_mode(ANC_ASSIST_MODE_MUSIC_AAC);
        } else {
            ASSERT(0, "[%s] codec_type(%d) is invalid!!!", __func__, codec_type);
        }
#endif
#if defined(AUDIO_ADAPTIVE_EQ)
        app_voice_assist_adaptive_eq_open();
#endif

#if defined(AUDIO_ADJ_EQ)
        app_voice_assist_adj_eq_open();
#endif
#endif

#ifdef AF_CALLBACK_USE_TMP_BUF
        TRACE(1, "[%s] Enable AF_CALLBACK_USE_TMP_BUF", __func__);
        g_af_play_tmp_buf = (uint8_t *)app_audio_mempool_malloc(stream_cfg.data_size / 2);
#endif

        TRACE(4, "A2DP Playback: sample rate: %d, bits = %d, channel number = %d, data size:%d",
                                            stream_cfg.sample_rate,
                                            stream_cfg.bits,
                                            stream_cfg.channel_num,
                                            stream_cfg.data_size);
#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (stream_route_info.output_route_info)
        {
            app_bt_output_route_init(stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num,
                                     stream_cfg.data_size/2, stream_cfg.vol);

            if (!stream_route_info.output_route_info->data_transfer_mode)
            {
                 app_audio_mempool_get_buff(&stream_route_info.send_buf, stream_route_info.buffer_samples);
            }
        }
        else
#endif
        {
#ifdef AUDIO_USER_FOCUS_CTRL
            audio_user_focus_ctrl_acquire(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
            af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

#if defined(AUDIO_USER_PROCESS_EN) && defined(AUDIO_SW_GIAN_NORMALIZATION)
            af_stream_sw_gain_set_position(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_STREAM_SW_GAIN_POS_ALT);
#endif
        }

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
        if (audio_process_pa_envelope_if_is_enable())
        {
            audio_process_pa_envelope_if_open(stream_cfg.sample_rate, stream_cfg.channel_num, stream_cfg.bits, stream_cfg.data_size / 2, stream_cfg.channel_num * SAMPLES_PER_MS(stream_cfg.sample_rate) * TIME_MS_PER_ENVELOPE);
            bt_set_pa_envelope_config(0);
        }
#endif
#if defined(A2DP_STREAM_AUDIO_DUMP)
        if (stream_cfg.bits == 16) {
            g_a2dp_pcm_dump_sample_bytes = sizeof(int16_t);
        } else {
            g_a2dp_pcm_dump_sample_bytes = sizeof(int32_t);
        }
        g_a2dp_pcm_dump_channel_num = stream_cfg.channel_num;
        g_a2dp_pcm_dump_frame_len = stream_cfg.data_size / 2 / g_a2dp_pcm_dump_sample_bytes / g_a2dp_pcm_dump_channel_num;
#if A2DP_STREAM_AUDIO_DUMP == 16
        audio_dump_init(g_a2dp_pcm_dump_frame_len, sizeof(int16_t), 1);
#else
        audio_dump_init(g_a2dp_pcm_dump_frame_len, g_a2dp_pcm_dump_sample_bytes, 1);
#endif
#endif

#ifdef A2DP_DUMP_REF_FB
		struct AF_STREAM_CONFIG_T stream_a2dp_dump;
		audio_dump_init(A2DP_DUMP_FRAME_LEN, sizeof(short), 2);
		app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_104M);
        TRACE(0, "[A2DP_DUMP] sysfreq %d", freq);
        // TRACE(0, "[A2DP_DUMP] sysfreq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
		memset(&stream_a2dp_dump, 0, sizeof(stream_a2dp_dump));
        stream_a2dp_dump.channel_num = (enum AUD_CHANNEL_NUM_T)A2DP_DUMP_CHANNEL_NUM;
        stream_a2dp_dump.channel_map = (enum AUD_CHANNEL_MAP_T)(ANC_FB_MIC_CH_L | AUD_CHANNEL_MAP_ECMIC_CH0);
        stream_a2dp_dump.data_size = A2DP_DUMP_BUF_SIZE;
        stream_a2dp_dump.sample_rate = AUD_SAMPRATE_16000;
        stream_a2dp_dump.bits = AUD_BITS_16;
        stream_a2dp_dump.vol = 12;
        stream_a2dp_dump.chan_sep_buf = true;
        stream_a2dp_dump.device = AUD_STREAM_USE_INT_CODEC;
        stream_a2dp_dump.io_path = AUD_INPUT_PATH_ANC_ASSIST;
        stream_a2dp_dump.handler = a2dp_dump_ref_fb_handler;
        stream_a2dp_dump.data_ptr = A2DP_DUMP_buf;

        af_stream_open(A2DP_DUMP_STREAM_ID, AUD_STREAM_CAPTURE, &stream_a2dp_dump);

#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        stream_cfg.bits = sample_size_play_bt;
        stream_cfg.channel_num = playback_ch_num_bt;
        stream_cfg.sample_rate = sample_rate_play_bt;
        stream_cfg.device = AUD_STREAM_USE_MC;
        stream_cfg.vol = 0;
    #ifdef AUDIO_ANC_FB_ADJ_MC
        stream_cfg.handler = audio_adj_mc_data_playback_a2dp;
    #else
        stream_cfg.handler = audio_mc_data_playback_a2dp;
	#endif
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;

        app_audio_mempool_get_buff(&bt_audio_buff, data_size_play_bt*playback_samplerate_ratio_bt);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);
        stream_cfg.data_size = data_size_play_bt*playback_samplerate_ratio_bt;

        playback_buf_mc=stream_cfg.data_ptr;
        playback_size_mc=stream_cfg.data_size;

        anc_mc_run_init(hal_codec_anc_convert_rate(sample_rate_play_bt));

        memset(delay_buf_bt,0,sizeof(delay_buf_bt));
#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
        af_stream_open(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg);

        // ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);
#ifdef AUDIO_ANC_FB_ADJ_MC
        app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_104M);
        TRACE(0, "[ADJ_MC] sysfreq %d", freq);
        // TRACE(0, "[ADJ_MC] sysfreq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));

        adj_mc_capture_sample_rate = sample_rate_play_bt / 3;
        adj_mc_init(ADJ_MC_FRAME_LEN);
        memset(&stream_cfg_adj_mc, 0, sizeof(stream_cfg_adj_mc));
        stream_cfg_adj_mc.channel_num = (enum AUD_CHANNEL_NUM_T)ADJ_MC_CHANNEL_NUM;
        stream_cfg_adj_mc.channel_map = (enum AUD_CHANNEL_MAP_T)(ANC_FB_MIC_CH_L | AUD_CHANNEL_MAP_ECMIC_CH0);
        stream_cfg_adj_mc.data_size = ADJ_MC_BUF_SIZE;
        stream_cfg_adj_mc.sample_rate = (enum AUD_SAMPRATE_T)adj_mc_capture_sample_rate;
        stream_cfg_adj_mc.bits = AUD_BITS_16;
        stream_cfg_adj_mc.vol = 12;
        stream_cfg_adj_mc.chan_sep_buf = true;
        stream_cfg_adj_mc.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg_adj_mc.io_path = AUD_INPUT_PATH_ANC_ASSIST;
        stream_cfg_adj_mc.handler = adj_mc_filter_estimate;
        stream_cfg_adj_mc.data_ptr = adj_mc_buf;
        TRACE(2, "[A2DP_PLAYER] capture sample_rate:%d, data_size:%d", stream_cfg_adj_mc.sample_rate, stream_cfg_adj_mc.data_size);
        af_stream_open(ADJ_MC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg_adj_mc);

#endif

#endif

#if defined(__AUDIO_SPECTRUM__)
        audio_spectrum_open(stream_cfg.sample_rate, stream_cfg.bits);
#endif

#if defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = a2dp_data_buf_size*2;
#elif defined(__HW_FIR_EQ_PROCESS__) && !defined(__HW_IIR_EQ_PROCESS__)

        play_samp_size = (stream_cfg.bits <= AUD_BITS_16) ? 2 : 4;
#if defined(CHIP_BEST2000)
        eq_buff_size = a2dp_data_buf_size * sizeof(int32_t) / play_samp_size;
#elif defined(CHIP_BEST1000)
        eq_buff_size = a2dp_data_buf_size * sizeof(int16_t) / play_samp_size;
#elif defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1501) || defined(CHIP_BEST2003)
        eq_buff_size = a2dp_data_buf_size;
#endif
#elif !defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = a2dp_data_buf_size;
#else
        eq_buff_size = 0;
        bt_eq_buff = NULL;
#endif

        if(eq_buff_size > 0)
        {
            app_audio_mempool_get_buff(&bt_eq_buff, eq_buff_size);
        }

#if defined(BT_SVC_MODULE_IBRT_ENABLED)&& !defined(FREEMAN_ENABLED_STERO)
#if defined (SPA_AUDIO_ENABLE) || defined(AUDIO_WAVER_ENABLE) || defined(AUDIO_PROCESS_ALGO_STEREO_IN)
        enum AUD_CHANNEL_NUM_T sw_ch_num = AUD_CHANNEL_NUM_2;
#else
        enum AUD_CHANNEL_NUM_T sw_ch_num = AUD_CHANNEL_NUM_1;
#endif
#else
        enum AUD_CHANNEL_NUM_T sw_ch_num = stream_cfg.channel_num;
#endif

#ifdef AUDIO_USER_PROCESS_EN
#ifdef AUDIO_PROCESS_NORMALIZATION
        if (audio_user_process_is_enable())
        {
            audio_user_process_open(stream_cfg.sample_rate, sw_ch_num, stream_cfg.channel_num, stream_cfg.bits, stream_cfg.bits, 1000);
        }
#endif
#ifdef AUDIO_SW_GIAN_NORMALIZATION
        if (audio_user_sw_gain_process_is_enable())
        {
            audio_user_sw_gain_process_open(stream_cfg.channel_num, stream_cfg.bits, stream_cfg.sample_rate, 30.0);
        }
#endif
#else
        audio_process_open(stream_cfg.sample_rate, stream_cfg.bits, sw_ch_num, stream_cfg.channel_num, stream_cfg.data_size/stream_cfg.channel_num/(stream_cfg.bits <= AUD_BITS_16 ? 2 : 4)/2, bt_eq_buff, eq_buff_size);
#endif

#if defined(SPA_AUDIO_ENABLE)
        void *alloc_func = (void*)app_audio_mempool_get_buff;
        bt_ui_role_t spa_ui_role = bts_core_get_ui_role();
        uint32_t spa_audio_chnl_sel = bts_bt_if_get_audio_chnl_sel();
        spatial_audio_app_init_if(stream_cfg.sample_rate,stream_cfg.bits,stream_cfg.channel_num,stream_cfg.data_size/sw_ch_num/(stream_cfg.bits <= AUD_BITS_16 ? 2 : 4)/2,(void*)alloc_func, spa_ui_role, spa_audio_chnl_sel);
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        APP_TWS_IBRT_AUDIO_SYNC_CFG_T sync_config;
        sync_config.factor_reference  = TWS_IBRT_AUDIO_SYNC_FACTOR_REFERENCE;
        sync_config.factor_fast_limit = TWS_IBRT_AUDIO_SYNC_FACTOR_FAST_LIMIT;
        sync_config.factor_slow_limit = TWS_IBRT_AUDIO_SYNC_FACTOR_SLOW_LIMIT;;
        sync_config.dead_zone_us      = TWS_IBRT_AUDIO_SYNC_DEAD_ZONE_US;
        app_tws_ibrt_audio_sync_reconfig(&sync_config);
#else
#if !(defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE))
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, 0);
#endif
#endif
        if (on == PLAYER_OPER_START)
        {
            // This might use all of the rest buffer in the mempool,
            // so it must be the last configuration before starting stream.
#if (A2DP_DECODER_VER == 2)
            A2DP_AUDIO_OUTPUT_CONFIG_T output_config;
            A2DP_AUDIO_CODEC_TYPE a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_SBC;
            output_config.sample_rate = sample_rate;
            output_config.num_channels = 2;
            output_config.bits_depth = stream_cfg.bits;
            output_config.frame_samples = app_bt_stream_get_dma_buffer_samples()/2;
            output_config.mtu_per_frame = 1;
            output_config.factor_reference = 1.0f;
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            uint8_t device_id = bes_aud_bt->aud_get_curr_a2dp_device();
            POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);
            float dest_packet_mut = 0;
            float chopping_dest_mut = 0;
            int need_autotrigger = a2dp_bt_stream_need_autotrigger_getandclean_flag();
            uint32_t offset_mut = 0;
            codec_type = BT_A2DP_CODEC_TYPE_SBC;

            if (!a2dp_audio_chopping_is_in_post())
            {
                a2dp_audio_latency_factor_setlow();
            }

            codec_type = bta_get_a2dp_codec_type_by_id(device_id);
            switch (codec_type)
            {
                case BT_A2DP_CODEC_TYPE_SBC:
                    output_config.mtu_per_frame = A2DP_PLAYER_PLAYBACK_DELAY_SBC_FRAME_MTU;
                    a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_SBC;
                    dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SBC_MTU;
            #ifdef A2DP_PLAYER_PLAYBACK_WATER_LINE
                    offset_mut = A2DP_PLAYER_PLAYBACK_DELAY_SBC_FRAME_MTU * A2DP_PLAYER_PLAYBACK_WATER_LINE;
            #endif
                    break;
                case BT_A2DP_CODEC_TYPE_MPEG2_4_AAC:
                    a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_MPEG2_4_AAC;
                    dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_AAC_MTU;
            #ifdef A2DP_PLAYER_PLAYBACK_WATER_LINE
                    offset_mut =  A2DP_PLAYER_PLAYBACK_WATER_LINE;
            #endif
                    break;
                case BT_A2DP_CODEC_TYPE_NON_A2DP:
                    if (nonType == BT_A2DP_CODEC_NONE_TYPE_INVALID)
                    {
                        TRACE(0, "[APP_BT_STREAM] WARNNING %d non_type invalid %d", __LINE__, nonType);
                    }
#if defined(A2DP_LHDC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LHDC;
                        if (bes_aud_bt->a2dp_lhdc_config_llc_get()){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_LLC_MTU;
                        }else if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_HIRES_MTU;
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_BASERES_MTU;
                        }
                    }
#endif // A2DP_LHDC_ON
#if defined(A2DP_LHDCV5_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LHDCV5;
                        if (bes_aud_bt->a2dp_lhdc_config_llc_get()){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_LLC_MTU;
                        }else if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_HIRES_MTU;
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_BASERES_MTU;
                        }

                    }
#endif // A2DP_LHDCV5_ON
#if defined(A2DP_LDAC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC)
                    {
                        output_config.mtu_per_frame = A2DP_PLAYER_PLAYBACK_DELAY_LDAC_FRAME_MTU;
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LDAC;
                        dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LDAC_MTU;
                    }
#endif // A2DP_LDAC_ON
#if defined(A2DP_L2HC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_L2HC)
                    {
                        output_config.mtu_per_frame = A2DP_PLAYER_PLAYBACK_DELAY_L2HC_FRAME_MTU;
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_L2HC;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_L2HC_HIRES_MTU;//todo
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_L2HC_BASERES_MTU;//todo
                        }

                    }
#endif // A2DP_L2HC_ON
#if defined(A2DP_SCALABLE_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_SCALABLE)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_SCALABL;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SCALABLE_HIRES_MTU;
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SCALABLE_BASERES_MTU;
                        }
                        #ifdef A2DP_PLAYER_PLAYBACK_WATER_LINE
                                offset_mut =  A2DP_PLAYER_PLAYBACK_WATER_LINE;
                        #endif

                    }
#endif // A2DP_SCALABLE_ON
#if defined(A2DP_LC3_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LC3)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LC3;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LC3_HIRES_MTU;//todo
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LC3_BASERES_MTU;//todo
                        }

                    }
#endif // A2DP_LC3_ON
#if defined(A2DP_MIHC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_MIHC;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_MIHC_HIRES_MTU;//todo
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_MIHC_BASERES_MTU;//todo
                        }

                    }
#endif // A2DP_MIHC_ON
                    else
                    {
                        TRACE(0, "[APP_BT_STREAM] WARNNING %d non_type invalid %d", __LINE__, nonType);
                    }
                    break;
                default:
                    break;
            }
            output_config.factor_reference = TWS_IBRT_AUDIO_SYNC_FACTOR_REFERENCE;

            if (a2dp_audio_chopping_is_in_post())
            {
                offset_mut = (uint32_t)(offset_mut/a2dp_audio_latency_factor_get());
                chopping_dest_mut = dest_packet_mut*a2dp_audio_latency_factor_get();
                chopping_dest_mut += offset_mut;
            }
            dest_packet_mut += offset_mut;

            uint32_t audio_chnl_sel = bts_bt_if_get_audio_chnl_sel();
            A2DP_AUDIO_CHANNEL_SELECT_E a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_STEREO;
            switch ((bt_audio_channel_select_t)audio_chnl_sel)
            {
                case BT_AUDIO_CHANNEL_SELECT_STEREO:
                    a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_STEREO;
                    break;
                case BT_AUDIO_CHANNEL_SELECT_LRMERGE:
                    a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_LRMERGE;
                    break;
                case BT_AUDIO_CHANNEL_SELECT_LCHNL:
                    a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_LCHNL;
                    break;
                case BT_AUDIO_CHANNEL_SELECT_RCHNL:
                    a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_RCHNL;
                    break;
                default:
                    break;
            }

#if defined(__AUDIO_REVERB__) || defined(__AUDIO_BASS_ENHANCER__) || defined(SPA_AUDIO_ENABLE) || defined(FREEMAN_ENABLED_STERO)
            // force stereo
            a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_STEREO;
#endif

#if defined(__VIRTUAL_SURROUND__) || defined(__VIRTUAL_SURROUND_HWFIR__) || defined(__VIRTUAL_SURROUND_STEREO__)
            if(stereo_surround_status == 1){
                audio_process_stereo_surround_onoff(1);
                a2dp_audio_channel_sel = A2DP_AUDIO_CHANNEL_SELECT_STEREO;
                if(a2dp_sample_rate > AUD_SAMPRATE_48000){
                    freq = APP_SYSFREQ_208M;
                } else {
#if defined(__VIRTUAL_SURROUND_HWFIR__)
                    freq = APP_SYSFREQ_52M;
#else
                    freq = APP_SYSFREQ_104M;
#endif
                }
            }
#endif

#if defined(AUDIO_ADJ_EQ)
            app_audio_mempool_get_buff(&audio_adj_eq_tmp_buf, sizeof(int32_t)*AUDIO_MAX_LEN);
            audio_tmp_buffer = (int32_t *)audio_adj_eq_tmp_buf;
            app_audio_mempool_get_buff(&audio_adj_eq_tmp_buf, sizeof(int32_t)*AUDIO_CACHE_LEN);
            audio_cache_buffer = (int32_t *)audio_adj_eq_tmp_buf;
            app_audio_mempool_get_buff(&audio_adj_eq_tmp_buf, sizeof(float)*AUDIO_MAX_LEN);
            adj_eq_cos_smooth_buf = (float *)audio_adj_eq_tmp_buf;

            app_audio_mempool_get_buff((uint8_t **)&tmp_buf, sizeof(float)*AUDIO_DOWNSAMPLE_LEN);
            app_audio_mempool_get_buff((uint8_t **)&tmp_buf1, sizeof(float)*AUDIO_MAX_LEN);

            smooth_cos_generate(adj_eq_cos_smooth_buf, output_config.frame_samples);

            if(output_config.frame_samples%12==0){
                audio_adj_eq_cache_delay = SSC_DELAY;
            }else if(output_config.frame_samples%12==4){
                audio_adj_eq_cache_delay = AAC_DELAY;
            }else if(output_config.frame_samples%12==8){
                audio_adj_eq_cache_delay = SBC_DELAY;
            }
#endif

            a2dp_audio_init(freq, a2dp_audio_codec_type, &output_config, a2dp_audio_channel_sel, (uint16_t)dest_packet_mut, (uint16_t)chopping_dest_mut);

#if defined(A2DP_SCALABLE_ON)
            if (BT_A2DP_CODEC_TYPE_NON_A2DP == codec_type)
            {
                app_tws_ibrt_audio_analysis_interval_set(20);
            }
            else
            {
                app_tws_ibrt_audio_analysis_interval_set(sample_rate > AUD_SAMPRATE_48000 ? AUDIO_ANALYSIS_INTERVAL*2 : AUDIO_ANALYSIS_INTERVAL);
            }
#else
            app_tws_ibrt_audio_analysis_interval_set(sample_rate > AUD_SAMPRATE_48000 ? AUDIO_ANALYSIS_INTERVAL*2 : AUDIO_ANALYSIS_INTERVAL);
#endif
            if (bts_bt_if_is_dev_link_connected(&curr_device->remote))
            {
#ifdef AUDIO_OUTPUT_ROUTE_SELECT
                if (!stream_route_info.output_route_info)
#endif
                {
                    app_tws_ibrt_audio_analysis_start(0, AUDIO_ANALYSIS_CHECKER_INTERVEL_INVALID);
                    app_tws_ibrt_audio_sync_start();
                    app_bt_stream_ibrt_audio_master_detect_next_packet_start();
                }
            }
            else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
            {
                app_bt_stream_ibrt_audio_slave_detect_next_packet_start(need_autotrigger);
            }
            else
            {
                TRACE_AUD_STREAM_E("[A2DP_PLAYER] mobile_link:%d %04x ibrt_link:%d %04x", \
                    bts_bt_if_is_dev_link_connected(&curr_device->remote), \
                    bts_bt_if_get_dev_acl_handle(&curr_device->remote), \
                    bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote),
                    bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
            }
#else
            uint8_t codec_type = bta_get_curr_a2dp_codec_type();
            uint16_t dest_packet_mut = 0;

            switch (codec_type)
            {
                case BT_A2DP_CODEC_TYPE_SBC:
                    a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_SBC;
                    dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SBC_MTU;
                    break;
                case BT_A2DP_CODEC_TYPE_MPEG2_4_AAC:
                    a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_MPEG2_4_AAC;
                    dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_AAC_MTU;
                    break;
                case BT_A2DP_CODEC_TYPE_NON_A2DP:
                    if (nonType == BT_A2DP_CODEC_NONE_TYPE_INVALID)
                    {
                        TRACE(0, "[APP_BT_STREAM] WARNNING %d non_type invalid %d", __LINE__, nonType);
                    }
#if defined(A2DP_LHDC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDC)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LHDC;
                        if (bes_aud_bt->a2dp_lhdc_config_llc_get())
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_LLC_MTU;
                        }
                        else if (sample_rate > AUD_SAMPRATE_48000)
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_HIRES_MTU;
                        }
                        else
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_BASERES_MTU;
                        }
                    }
#endif // A2DP_LHDC_ON
#if defined(A2DP_LHDCV5_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LHDCV5;
                        if (bes_aud_bt->a2dp_lhdc_config_llc_get())
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_LLC_MTU;
                        }
                        else if (sample_rate > AUD_SAMPRATE_48000)
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_HIRES_MTU;
                        }
                        else
                        {
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LHDC_BASERES_MTU;
                        }
                    }
#endif // A2DP_LHDCV5_ON
#if defined(A2DP_LDAC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LDAC)
                    {
                        output_config.mtu_per_frame = A2DP_PLAYER_PLAYBACK_DELAY_LDAC_FRAME_MTU;
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LDAC;
                        dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LDAC_MTU;
                    }
#endif // A2DP_LDAC_ON
#if defined(A2DP_SCALABLE_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_SCALABLE)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_SCALABL;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SCALABLE_HIRES_MTU;
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_SCALABLE_BASERES_MTU;
                        }
                    }
#endif // A2DP_SCALABLE_ON
#if  defined(A2DP_LC3_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_LC3)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_LC3;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LC3_HIRES_MTU;//todo
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_LC3_BASERES_MTU;//todo
                        }
                    }
#endif // A2DP_LC3_ON
#if  defined(A2DP_MIHC_ON)
                    else if (nonType == BT_A2DP_CODEC_NONE_TYPE_MIHC)
                    {
                        a2dp_audio_codec_type = A2DP_AUDIO_CODEC_TYPE_MIHC;
                        if (sample_rate > AUD_SAMPRATE_48000){
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_MIHC_HIRES_MTU;//todo
                        }else{
                            dest_packet_mut = A2DP_PLAYER_PLAYBACK_DELAY_MIHC_BASERES_MTU;//todo
                        }
                    }
#endif // A2DP_MIHC_ON
                    else
                    {
                        TRACE(0, "[APP_BT_STREAM] WARNNING %d non_type invalid %d", __LINE__, nonType);
                    }
                    break;
                default:
                    break;
            }

            a2dp_audio_init(freq,a2dp_audio_codec_type, &output_config, A2DP_AUDIO_CHANNEL_SELECT_STEREO, dest_packet_mut, dest_packet_mut);
            a2dp_audio_detect_next_packet_callback_register(app_bt_stream_detect_next_packet_cb);
#endif // BT_SVC_MODULE_IBRT_ENABLED
            a2dp_audio_start();
#else // (A2DP_DECODER_VER == 2)
            a2dp_audio_init(freq);
#endif
        }

#if defined(MUSIC_DELAY_CONTROL) && (defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)|| defined(CHIP_BEST1400)|| defined(CHIP_BEST1402))
        calib_reset = 1;
#endif

        osThreadId localThread = osThreadGetId();
        osPriority currentPriority = osThreadGetPriority(localThread);
        osThreadSetPriority(localThread, osPriorityRealtime);

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            if(adma_ch != HAL_DMA_CHAN_NONE)
            {
                bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
            }

            af_codec_set_playback_post_handler(bt_a2dp_player_playback_post_handler);
        }

#ifdef __A2DP_PLAYER_USE_BT_TRIGGER__
#ifdef AUDIO_OUTPUT_ROUTE_SELECT
       if (!stream_route_info.output_route_info)
#endif
        {
            app_bt_stream_trigger_init();
        }
#endif

#if defined(AUDIO_USER_PROCESS_EN) && defined(AUDIO_SW_GIAN_NORMALIZATION)
        audio_user_sw_gain_process_fade_in(1);
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
            osThreadSetPriority(localThread, currentPriority);
        }
#ifdef AUDIO_SUPPORT_PA_ENVELOPE
        if (audio_process_pa_envelope_if_is_enable())
        {
            audio_process_pa_envelope_if_start();
        }
#endif

#ifdef AI_AEC_CP_ACCEL
        cp_aec_init();
#endif

#ifdef A2DP_DUMP_REF_FB
    	af_stream_start(A2DP_DUMP_STREAM_ID, AUD_STREAM_CAPTURE);
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_start(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#ifdef AUDIO_ANC_FB_ADJ_MC
        af_stream_start(ADJ_MC_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (!stream_route_info.output_route_info)
#endif
        {
            app_bt_stream_trigger_checker_start();
        }
    }

    a2dp_is_run = (on != PLAYER_OPER_STOP);
    if(a2dp_is_run)
    {
        uint8_t device_id = bes_aud_bt->aud_get_curr_a2dp_device();
        app_bt_audio_stream_callback(APP_BT_A2DP_PLAYER_STOP, device_id);
    }
    else
    {
        app_bt_audio_stream_callback(APP_BT_A2DP_PLAYER_STOP, 0);
    }
    a2dp_audio_status_updated_callback(a2dp_is_run);
    amgr_set_bt_a2dp_is_on(a2dp_is_run);
    app_sysfreq_req(APP_SYSFREQ_USER_STREAM_BOOST, APP_SYSFREQ_32K);
    return 0;
}

#ifdef BT_HFP_SUPPORT
static int bt_sco_player(bool on, enum APP_SYSFREQ_FREQ_T freq)
{
    return bt_sco_stream_switch(on, freq);
}
#endif

#ifdef AUDIO_LINEIN
#include "app_status_ind.h"
//player channel should <= capture channel number
//player must be 2 channel
#define LINEIN_PLAYER_CHANNEL (2)
#ifdef __AUDIO_OUTPUT_MONO_MODE__
#define LINEIN_CAPTURE_CHANNEL (1)
#else
#define LINEIN_CAPTURE_CHANNEL (2)
#endif

#if (LINEIN_CAPTURE_CHANNEL == 1)
#define LINEIN_PLAYER_BUFFER_SIZE (1024*LINEIN_PLAYER_CHANNEL)
#define LINEIN_CAPTURE_BUFFER_SIZE (LINEIN_PLAYER_BUFFER_SIZE/2)
#elif (LINEIN_CAPTURE_CHANNEL == 2)
#define LINEIN_PLAYER_BUFFER_SIZE (1024*LINEIN_PLAYER_CHANNEL)
#define LINEIN_CAPTURE_BUFFER_SIZE (LINEIN_PLAYER_BUFFER_SIZE)
#endif

int8_t app_linein_buffer_is_empty(void)
{
    if (app_audio_pcmbuff_length()){
        return 0;
    }else{
        return 1;
    }
}

uint32_t app_linein_pcm_come(uint8_t * pcm_buf, uint32_t len)
{
    app_audio_pcmbuff_put(pcm_buf, len);

    return len;
}

uint32_t app_linein_need_pcm_data(uint8_t* pcm_buf, uint32_t len)
{
#if (LINEIN_CAPTURE_CHANNEL == 1)
    app_audio_pcmbuff_get((uint8_t *)app_linein_play_cache, len/2);
    app_play_audio_lineinmode_more_data((uint8_t *)app_linein_play_cache,len/2);
    app_bt_stream_copy_track_one_to_two_16bits((int16_t *)pcm_buf, app_linein_play_cache, len/2/2);
#elif (LINEIN_CAPTURE_CHANNEL == 2)
    app_audio_pcmbuff_get((uint8_t *)pcm_buf, len);
    app_play_audio_lineinmode_more_data((uint8_t *)pcm_buf, len);
#endif

#if defined(__AUDIO_OUTPUT_MONO_MODE__)
    merge_stereo_to_mono_16bits((int16_t *)buf, (int16_t *)pcm_buf, len/2);
#endif

    audio_process_run(pcm_buf, len);

    return len;
}

int app_play_linein_onoff(bool onoff)
{
    static bool isRun =  false;
    uint8_t *linein_audio_cap_buff = 0;
    uint8_t *linein_audio_play_buff = 0;
    uint8_t *linein_audio_loop_buf = NULL;
    struct AF_STREAM_CONFIG_T stream_cfg;

    uint8_t POSSIBLY_UNUSED *bt_eq_buff = NULL;
    uint32_t POSSIBLY_UNUSED eq_buff_size;
    uint8_t POSSIBLY_UNUSED play_samp_size;

    TRACE_AUD_STREAM_I("[LINEIN_PLAYER] work:%d op:%d", isRun, onoff);

    if (isRun == onoff)
        return 0;

    if (onoff) {
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_104M);

#if !defined(NO_OVERLAY)
        app_overlay_select(APP_OVERLAY_A2DP);
#endif
        app_audio_mempool_init();
        app_audio_mempool_get_buff(&linein_audio_cap_buff, LINEIN_CAPTURE_BUFFER_SIZE);
        app_audio_mempool_get_buff(&linein_audio_play_buff, LINEIN_PLAYER_BUFFER_SIZE);
        app_audio_mempool_get_buff(&linein_audio_loop_buf, LINEIN_PLAYER_BUFFER_SIZE<<2);
        app_audio_pcmbuff_init(linein_audio_loop_buf, LINEIN_PLAYER_BUFFER_SIZE<<2);

#if (LINEIN_CAPTURE_CHANNEL == 1)
        app_audio_mempool_get_buff((uint8_t **)&app_linein_play_cache, LINEIN_PLAYER_BUFFER_SIZE/2/2);
        app_play_audio_lineinmode_init(LINEIN_CAPTURE_CHANNEL, LINEIN_PLAYER_BUFFER_SIZE/2/2);
#elif (LINEIN_CAPTURE_CHANNEL == 2)
        app_play_audio_lineinmode_init(LINEIN_CAPTURE_CHANNEL, LINEIN_PLAYER_BUFFER_SIZE/2);
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)LINEIN_PLAYER_CHANNEL;
#if defined(__AUDIO_RESAMPLE__)
        stream_cfg.sample_rate = AUD_SAMPRATE_50781;
#else
        stream_cfg.sample_rate = AUD_SAMPRATE_44100;
#endif
#if FPGA==0
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#else
        stream_cfg.device = AUD_STREAM_USE_EXT_CODEC;
#endif
        stream_cfg.vol = stream_linein_volume;
        TRACE_AUD_STREAM_I("[LINEIN_PLAYER] vol = %d",stream_linein_volume);
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = app_linein_need_pcm_data;
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(linein_audio_play_buff);
        stream_cfg.data_size = LINEIN_PLAYER_BUFFER_SIZE;

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        sample_size_play_bt=stream_cfg.bits;
        sample_rate_play_bt=stream_cfg.sample_rate;
        data_size_play_bt=stream_cfg.data_size;
        playback_buf_bt=stream_cfg.data_ptr;
        playback_size_bt=stream_cfg.data_size;
        if(sample_rate_play_bt==AUD_SAMPRATE_96000)
        {
            playback_samplerate_ratio_bt=4;
        }
        else
        {
            playback_samplerate_ratio_bt=8;
        }
        playback_ch_num_bt=stream_cfg.channel_num;
        mid_p_8_old_l=0;
        mid_p_8_old_r=0;
#endif
#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
#if defined(AUDIO_USER_PROCESS_EN) && defined(AUDIO_SW_GIAN_NORMALIZATION)
        af_stream_sw_gain_set_position(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, AF_STREAM_SW_GAIN_POS_ALT);
#endif

#if defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = stream_cfg.data_size*2;
#elif defined(__HW_FIR_EQ_PROCESS__) && !defined(__HW_IIR_EQ_PROCESS__)

        play_samp_size = (stream_cfg.bits <= AUD_BITS_16) ? 2 : 4;
#if defined(CHIP_BEST2000)
        eq_buff_size = stream_cfg.data_size * sizeof(int32_t) / play_samp_size;
#elif  defined(CHIP_BEST1000)
        eq_buff_size = stream_cfg.data_size * sizeof(int16_t) / play_samp_size;
#elif defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A)
        eq_buff_size = stream_cfg.data_size;
#endif

#elif !defined(__HW_FIR_EQ_PROCESS__) && defined(__HW_IIR_EQ_PROCESS__)
        eq_buff_size = stream_cfg.data_size;
#else
        eq_buff_size = 0;
        bt_eq_buff = NULL;
#endif

        if(eq_buff_size>0)
        {
            app_audio_mempool_get_buff(&bt_eq_buff, eq_buff_size);
        }

#if defined(BT_SVC_MODULE_IBRT_ENABLED)&& !defined(FREEMAN_ENABLED_STERO)
#if defined (SPA_AUDIO_ENABLE) || defined(AUDIO_WAVER_ENABLE) || defined(AUDIO_PROCESS_ALGO_STEREO_IN)
        enum AUD_CHANNEL_NUM_T sw_ch_num = AUD_CHANNEL_NUM_2;
#else
        enum AUD_CHANNEL_NUM_T sw_ch_num = AUD_CHANNEL_NUM_1;
#endif
#else
        enum AUD_CHANNEL_NUM_T sw_ch_num = stream_cfg.channel_num;
#endif

#ifdef AUDIO_USER_PROCESS_EN
#ifdef AUDIO_PROCESS_NORMALIZATION
        if (audio_user_process_is_enable())
        {
            audio_user_process_open(stream_cfg.sample_rate, sw_ch_num, stream_cfg.channel_num, stream_cfg.bits, stream_cfg.bits, 1000);
        }
#endif
#ifdef AUDIO_SW_GIAN_NORMALIZATION
        if (audio_user_sw_gain_process_is_enable())
        {
            audio_user_sw_gain_process_open(stream_cfg.channel_num, stream_cfg.bits, stream_cfg.sample_rate, 30.0);
        }
#endif
#else
        audio_process_open(stream_cfg.sample_rate, stream_cfg.bits, sw_ch_num, stream_cfg.channel_num, stream_cfg.data_size/stream_cfg.channel_num/(stream_cfg.bits <= AUD_BITS_16 ? 2 : 4)/2, bt_eq_buff, eq_buff_size);
#endif

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        uint8_t* bt_audio_buff = NULL;
        stream_cfg.bits = sample_size_play_bt;
        stream_cfg.channel_num = playback_ch_num_bt;
        stream_cfg.sample_rate = sample_rate_play_bt;
        stream_cfg.device = AUD_STREAM_USE_MC;
        stream_cfg.vol = 0;
        stream_cfg.handler = audio_mc_data_playback_a2dp;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;

        app_audio_mempool_get_buff(&bt_audio_buff, data_size_play_bt*playback_samplerate_ratio_bt);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);
        stream_cfg.data_size = data_size_play_bt*playback_samplerate_ratio_bt;

        playback_buf_mc=stream_cfg.data_ptr;
        playback_size_mc=stream_cfg.data_size;

        anc_mc_run_init(hal_codec_anc_convert_rate(sample_rate_play_bt));

        memset(delay_buf_bt,0,sizeof(delay_buf_bt));

#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
        af_stream_open(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg);
        //ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);
#endif


        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_start(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.bits = AUD_BITS_16;
#if defined(__AUDIO_RESAMPLE__)
        stream_cfg.sample_rate = AUD_SAMPRATE_50781;
#else
        stream_cfg.sample_rate = AUD_SAMPRATE_44100;
#endif
#if FPGA==0
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#else
        stream_cfg.device = AUD_STREAM_USE_EXT_CODEC;
#endif
        stream_cfg.io_path = AUD_INPUT_PATH_LINEIN;
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)LINEIN_CAPTURE_CHANNEL;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)hal_codec_get_input_path_cfg(stream_cfg.io_path);
        stream_cfg.handler = app_linein_pcm_come;
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(linein_audio_cap_buff);
        stream_cfg.data_size = LINEIN_CAPTURE_BUFFER_SIZE;

        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
     }else     {
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

#ifdef AUDIO_USER_PROCESS_EN
#ifdef AUDIO_SW_GIAN_NORMALIZATION
        if(audio_user_sw_gain_process_is_enable())
        {
            audio_user_sw_gain_process_close();
        }
#endif
#ifdef AUDIO_PROCESS_NORMALIZATION
        if (audio_user_process_is_enable())
        {
            audio_user_process_close();
        }
#endif
#else
        audio_process_close();
#endif

        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_release(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif

#if !defined(NO_OVERLAY)
        app_overlay_unloadall();
#endif

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
        if (stream_route_info.output_route_info)
        {
            app_bt_output_route_deinit();
        }
#endif
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
     }

    isRun = onoff;
    TRACE_AUD_STREAM_I("[LINEIN_PLAYER] end!\n");
    return 0;
}
#endif

#if defined(APP_AUDIO_DELAY_AFTER_OPEN_FOR_TRIGGER)
static int app_bt_stream_trigger_delay(uint16_t player)
{
    uint32_t delay = 100;

    switch (player) {
        case APP_BT_STREAM_HFP_PCM:
        case APP_BT_STREAM_HFP_CVSD:
        case APP_BT_STREAM_HFP_VENDOR:
            delay = 100;
            break;
        case APP_BT_STREAM_A2DP_SBC:
        case APP_BT_STREAM_A2DP_AAC:
        case APP_BT_STREAM_A2DP_VENDOR:
            delay = 500;
            break;
#if defined(MEDIA_PLAYER_SUPPORT)&&(!defined(PROMPT_SELF_MANAGEMENT))
        case APP_PLAY_BACK_AUDIO:
            delay = 100;
            break;
#endif
        default:
            delay = 100;
    }

    osDelay(delay);

    return 0;
}
#endif

int app_bt_stream_open(APP_AUDIO_STATUS* status)
{
    int nRet = -1;
    uint16_t player = status->id;
    APP_AUDIO_STATUS next_status = {0};
    enum APP_SYSFREQ_FREQ_T freq = (enum APP_SYSFREQ_FREQ_T)status->freq;

    TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] prev:0x%x%s freq:%d", gStreamplayer, player2str(gStreamplayer), freq);
    TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] cur:0x%x%s freq:%d", player, player2str(player), freq);

    APP_AUDIO_STATUS streamToClose = {0};

    if (gStreamplayer != APP_BT_STREAM_INVALID)
    {
        if (gStreamplayer & player)
        {
            TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] 0x%x%s has opened", player, player2str(player));
            return -1;
        }

        if (player >= APP_BT_STREAM_BORDER_INDEX)
        {
            if (APP_BT_INPUT_STREAM_INDEX(gStreamplayer) > 0)
            {
                TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] close 0x%x%s prev opening", gStreamplayer, player2str(gStreamplayer));
            }
        }
#if  defined(AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED)
        else if ((player == APP_PLAY_BACK_AUDIO) &&
            (((PROMPT_ID_FROM_ID_VALUE(status->aud_id) != AUDIO_ID_BT_MUTE) ||
                app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM))))
        {
            // Do nothing for following case
            // 1. the prompt is not mute prompt 2. call is on-going
        }
#endif
        else
        {
            if (APP_BT_OUTPUT_STREAM_INDEX(gStreamplayer) > 0)
            {
                TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] close 0x%x%s prev opening", gStreamplayer, player2str(gStreamplayer));
                uint16_t player2close = APP_BT_OUTPUT_STREAM_INDEX(gStreamplayer);
                nRet = app_bt_stream_close(player2close);
                if (nRet)
                {
                    return -1;
                }
                else
                {
                #if defined(MEDIA_PLAYER_SUPPORT)&&(!defined(PROMPT_SELF_MANAGEMENT))
                    if (APP_PLAY_BACK_AUDIO&player2close)
                    {
                        app_prompt_inform_completed_event();
                    }
                #endif
                    if (((APP_BT_STREAM_A2DP_SBC == player2close) || (APP_BT_STREAM_A2DP_AAC == player2close)) &&
                        (APP_PLAY_BACK_AUDIO == player) &&
                        (PROMPT_ID_FROM_ID_VALUE(status->aud_id) == AUDIO_ID_BT_MUTE))
                    {
                    }
                    else
                    {
                        streamToClose.id = player2close;
                        app_audio_list_rmv_callback(&streamToClose, &next_status, APP_BT_SETTING_Q_POS_TAIL);
                    }
                }
            }
        }
    }

    switch (player)
    {
#ifdef BT_HFP_SUPPORT
    case APP_BT_STREAM_HFP_PCM:
    case APP_BT_STREAM_HFP_CVSD:
    case APP_BT_STREAM_HFP_VENDOR:
        nRet = bt_sco_player(true, freq);
        break;
#endif
    case APP_BT_STREAM_A2DP_SBC:
    case APP_BT_STREAM_A2DP_AAC:
    case APP_BT_STREAM_A2DP_VENDOR:
        nRet = bt_a2dp_player(PLAYER_OPER_START, freq);
        break;
#ifdef __FACTORY_MODE_SUPPORT__
    case APP_FACTORYMODE_AUDIO_LOOP:
        nRet = app_factorymode_audioloop(true, freq);
        break;
#endif
#if defined(MEDIA_PLAYER_SUPPORT)&&(!defined(PROMPT_SELF_MANAGEMENT))
    case APP_PLAY_BACK_AUDIO:
        nRet = app_play_audio_onoff(true, status);
        break;
#endif

#ifdef RB_CODEC
    case APP_BT_STREAM_RBCODEC:
        nRet = app_rbplay_audio_onoff(true, 0);
        break;
#endif

#ifdef AUDIO_LINEIN
    case APP_PLAY_LINEIN_AUDIO:
        nRet = app_play_linein_onoff(true);
        break;
#endif

#ifdef AUDIO_PCM_PLAYER
    case APP_PLAY_PCM_PLAYER:
        nRet = audio_pcm_player_onoff(true);
        break;
#endif

#if defined(APP_LINEIN_A2DP_SOURCE)
    case APP_A2DP_SOURCE_LINEIN_AUDIO:
        nRet = app_a2dp_source_linein_on(true);
        break;
#endif

#if defined(APP_I2S_A2DP_SOURCE)
    case APP_A2DP_SOURCE_I2S_AUDIO:
        nRet = app_a2dp_source_I2S_onoff(true);
        break;
#endif

#if defined(APP_USB_A2DP_SOURCE)
    case APP_A2DP_SOURCE_USB_AUDIO:
#ifdef BT_USB_AUDIO_DUAL_MODE
        btusb_switch(BTUSB_MODE_USB);
#endif
        break;
#endif

#ifdef __AI_VOICE__
    case APP_BT_STREAM_AI_VOICE:
        nRet = app_ai_voice_start_mic_stream();
        break;
#endif

#ifdef LOCAL_AUDIO_SUPPORT
    case APP_LOCAL_AUDIO_PLAYER:
        TRACE(0, "start local audio here");
        // For zhihaojia to start local audio
        nRet = 0;
        break;
#endif
    default:
        nRet = -1;
        break;
    }

    if (!nRet)
    {
        gStreamplayer |= player;
        TRACE_AUD_STREAM_I("[STRM_PLAYER][OPEN] updated to  0x%x%s", gStreamplayer, player2str(gStreamplayer));
#if defined(APP_AUDIO_DELAY_AFTER_OPEN_FOR_TRIGGER)
        // Add extra delay to resolve trigger conflict
        app_bt_stream_trigger_delay(player);
#endif
    }
    return nRet;
}

int app_bt_stream_close(uint16_t player)
{
    int nRet = -1;
    TRACE_AUD_STREAM_I("[STRM_PLAYER][CLOSE] gStreamplayer: 0x%x%s", gStreamplayer, player2str(gStreamplayer));
    TRACE_AUD_STREAM_I("[STRM_PLAYER][CLOSE] player:0x%x%s", player, player2str(player));

    if ((gStreamplayer & player) != player)
    {
        return -1;
    }

    switch (player)
    {
#ifdef BT_HFP_SUPPORT
        case APP_BT_STREAM_HFP_PCM:
        case APP_BT_STREAM_HFP_CVSD:
        case APP_BT_STREAM_HFP_VENDOR:
            nRet = bt_sco_player(false, APP_SYSFREQ_32K);
            break;
#endif
        case APP_BT_STREAM_A2DP_SBC:
        case APP_BT_STREAM_A2DP_AAC:
        case APP_BT_STREAM_A2DP_VENDOR:
            nRet = bt_a2dp_player(PLAYER_OPER_STOP, APP_SYSFREQ_32K);
            break;
#ifdef __FACTORY_MODE_SUPPORT__
        case APP_FACTORYMODE_AUDIO_LOOP:
            nRet = app_factorymode_audioloop(false, APP_SYSFREQ_32K);
            break;
#endif
#if defined(MEDIA_PLAYER_SUPPORT)&&(!defined(PROMPT_SELF_MANAGEMENT))
        case APP_PLAY_BACK_AUDIO:
            nRet = app_play_audio_onoff(false, NULL);
            break;
#endif
#ifdef RB_CODEC
        case APP_BT_STREAM_RBCODEC:
            nRet = app_rbplay_audio_onoff(false, 0);
            break;
#endif

#ifdef AUDIO_LINEIN
        case APP_PLAY_LINEIN_AUDIO:
            nRet = app_play_linein_onoff(false);
            break;
#endif

#ifdef AUDIO_PCM_PLAYER
        case APP_PLAY_PCM_PLAYER:
            nRet = audio_pcm_player_onoff(false);
            break;
#endif

#if defined(APP_LINEIN_A2DP_SOURCE)
        case APP_A2DP_SOURCE_LINEIN_AUDIO:
            nRet = app_a2dp_source_linein_on(false);
            break;
#endif

#if defined(APP_I2S_A2DP_SOURCE)
        case APP_A2DP_SOURCE_I2S_AUDIO:
            nRet = app_a2dp_source_I2S_onoff(false);
            break;
#endif

#if defined(APP_USB_A2DP_SOURCE)
        case APP_A2DP_SOURCE_USB_AUDIO:
            btusb_switch(BTUSB_MODE_BT);
            break;
#endif

#ifdef __AI_VOICE__
        case APP_BT_STREAM_AI_VOICE:
            nRet = app_ai_voice_stop_mic_stream();
            break;
#endif

#ifdef LOCAL_AUDIO_SUPPORT
    case APP_LOCAL_AUDIO_PLAYER:
        TRACE(0, "stop local audio here");
        // For zhihaojia to stop local audio
         nRet = 0;
        break;
#endif
        default:
            nRet = -1;
            break;
    }
    if (!nRet)
    {
        gStreamplayer &= (~player);
        TRACE_AUD_STREAM_I("[STRM_PLAYER][CLOSE] updated to 0x%x%s", gStreamplayer, player2str(gStreamplayer));
    }
    return nRet;
}

int app_bt_stream_setup(uint16_t player, uint8_t status)
{
    int nRet = -1;

    TRACE_AUD_STREAM_I("[STRM_PLAYER][SETUP] prev:%d%s sample:%d", gStreamplayer, player2str(gStreamplayer), status);
    TRACE_AUD_STREAM_I("[STRM_PLAYER][SETUP] cur:%d%s sample:%d", player, player2str(player), status);

    switch (player)
    {
        case APP_BT_STREAM_HFP_PCM:
        case APP_BT_STREAM_HFP_CVSD:
        case APP_BT_STREAM_HFP_VENDOR:
            break;
        case APP_BT_STREAM_A2DP_SBC:
        case APP_BT_STREAM_A2DP_AAC:
        case APP_BT_STREAM_A2DP_VENDOR:
            bt_a2dp_player_setup(status);
            break;
        default:
            nRet = -1;
            break;
    }

    return nRet;
}

int app_bt_stream_restart(APP_AUDIO_STATUS* status)
{
    int nRet = -1;
    uint16_t player = status->id;
    enum APP_SYSFREQ_FREQ_T freq = (enum APP_SYSFREQ_FREQ_T)status->freq;

    TRACE_AUD_STREAM_I("[STRM_PLAYER][RESTART] prev:%d%s freq:%d", gStreamplayer, player2str(gStreamplayer), freq);
    TRACE_AUD_STREAM_I("[STRM_PLAYER][RESTART] cur:%d%s freq:%d", player, player2str(player), freq);

    if ((gStreamplayer & player) != player)
    {
        return -1;
    }

    switch (player)
    {
#ifdef BT_HFP_SUPPORT
        case APP_BT_STREAM_HFP_PCM:
        case APP_BT_STREAM_HFP_CVSD:
        case APP_BT_STREAM_HFP_VENDOR:
            nRet = bt_sco_player(false, freq);
            nRet = bt_sco_player(true, freq);
            break;
#endif
        case APP_BT_STREAM_A2DP_SBC:
        case APP_BT_STREAM_A2DP_AAC:
        case APP_BT_STREAM_A2DP_VENDOR:
            {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
                uint8_t device_id = 0;
                ibrt_a2dp_status_t a2dp_status;
                POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
                device_id = bes_aud_bt->aud_get_curr_a2dp_device();
                curr_device = bt_adapter_get_device(device_id);
                bta_tws_ibrt_a2dp_sync_get_status(device_id, &a2dp_status);
                TRACE_AUD_STREAM_I("[STRM_PLAYER][RESTART] state:%d", a2dp_status.state);
                if (a2dp_status.state == BT_A2DP_STREAM_STATE_STREAMING){
                    if (app_audio_manager_a2dp_is_active((enum BT_DEVICE_ID_T)device_id)){
                        TRACE_AUD_STREAM_I("[STRM_PLAYER][RESTART] resume");
                        nRet = bt_a2dp_player(PLAYER_OPER_STOP, freq);
                        nRet = bt_a2dp_player(PLAYER_OPER_START, freq);
                    }else{
                        if (bts_ibrt_if_a2dp_profile_is_exchanged(&curr_device->remote)){
                            TRACE_AUD_STREAM_I("[STRM_PLAYER][RESTART] force_audio_retrigger");
                            app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_START,BT_STREAM_MUSIC, device_id,MAX_RECORD_NUM);
                            app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_STREAM_RESTART);
                        }
                    }
                }
#elif BT_DEVICE_NUM > 1
                if (bt_adapter_count_mobile_link() > 1)
                {
                    a2dp_audio_sysfreq_reset();
                    bt_media_volume_ptr_update_by_mediatype(BT_STREAM_MUSIC);
                    app_bt_stream_volumeset(btdevice_volume_p->a2dp_vol);
                }
#endif
            }
            break;
#ifdef __FACTORY_MODE_SUPPORT__
        case APP_FACTORYMODE_AUDIO_LOOP:
            break;
#endif
#if defined(MEDIA_PLAYER_SUPPORT)&&(!defined(PROMPT_SELF_MANAGEMENT))
        case APP_PLAY_BACK_AUDIO:
            break;
#endif
        default:
            nRet = -1;
            break;
    }

    return nRet;
}

extern uint8_t bt_media_current_music_get(void);
extern uint8_t bt_media_current_sco_get(void);
static uint8_t app_bt_stream_volumeup_generic(bool isToUpdateLocalVolumeLevel, uint8_t vol_step)
{
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    uint8_t volume_changed_device_id = BT_DEVICE_INVALID_ID;

#if defined AUDIO_LINEIN
    if(app_bt_stream_isrun(APP_PLAY_LINEIN_AUDIO))
    {
        stream_linein_volume ++;
        if (stream_linein_volume > TGT_VOLUME_LEVEL_MAX)
        stream_linein_volume = TGT_VOLUME_LEVEL_MAX;
        app_bt_stream_volumeset(stream_linein_volume);
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][UP] set linein volume %d\n", stream_linein_volume);
    }else
#endif
#ifdef BT_HFP_SUPPORT
    if (app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM))
    {
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][UP] hfp volume");

        curr_device = bt_adapter_get_device(bt_media_current_sco_get());

        if (!curr_device)
        {
            TRACE(2, "%s invalid sco id %x", __func__, bt_media_current_sco_get());
            return BT_DEVICE_INVALID_ID;
        }

        uint8_t hfp_local_vol = bes_aud_bt->aud_adjust_hfp_volume(curr_device->device_id, true, isToUpdateLocalVolumeLevel, vol_step);

        current_btdevice_volume.hfp_vol = hfp_local_vol;

        app_bt_stream_volumeset(hfp_local_vol);

        volume_changed_device_id = curr_device->device_id;
    }
    else
#endif
    if ((app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC)) ||
        (app_bt_stream_isrun(APP_BT_STREAM_INVALID)))
    {
        curr_device = bt_adapter_get_device(bt_media_current_music_get());

        if (!curr_device)
        {
            TRACE(2, "%s invalid sbc id %x", __func__, bt_media_current_music_get());
            return BT_DEVICE_INVALID_ID;
        }

        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][UP] a2dp volume");

        uint8_t a2dp_local_vol = bes_aud_bt->aud_adjust_a2dp_volume(curr_device->device_id, true, isToUpdateLocalVolumeLevel, vol_step);

        current_btdevice_volume.a2dp_vol = a2dp_local_vol;

        app_bt_stream_volumeset(a2dp_local_vol);

        volume_changed_device_id = curr_device->device_id;
    }

    TRACE(2,"%s a2dp: %d", __func__, current_btdevice_volume.a2dp_vol);
    TRACE(2,"%s hfp: %d", __func__, current_btdevice_volume.hfp_vol);

    return volume_changed_device_id;
}

void app_bt_stream_bt_volumeup(void)
{
    app_bt_stream_volumeup_generic(false, 0);
}

uint8_t app_bt_stream_local_volumeup(uint8_t vol_step)
{
    return app_bt_stream_volumeup_generic(true, vol_step);
}

void app_bt_stream_update_local_hfp_vol(uint8_t updatedLocalVol)
{
    if (app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM))
    {
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][SET] hfp volume");
        struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(bt_media_current_sco_get());

        if (!curr_device)
        {
            TRACE(2, "%s invalid sco id %x", __func__, bt_media_current_sco_get());
            return;
        }

        if (updatedLocalVol > TGT_VOLUME_LEVEL_MAX)
        {
            updatedLocalVol = TGT_VOLUME_LEVEL_MAX;
        }

        if (updatedLocalVol < TGT_VOLUME_LEVEL_MUTE)
        {
            updatedLocalVol = TGT_VOLUME_LEVEL_MUTE;
        }

        bes_aud_bt->aud_hfp_set_local_vol((enum BT_DEVICE_ID_T)curr_device->device_id, updatedLocalVol);

        app_bt_stream_volumeset(btdevice_volume_p->hfp_vol);
    }

    TRACE(2,"%s hfp: %d", __func__, btdevice_volume_p->hfp_vol);

#ifndef FPGA
    nv_record_touch_cause_flush();
#endif
}

void app_bt_stream_volume_set_by_type(uint16_t type,uint8_t level)
{
    if ((type&APP_BT_STREAM_HFP_PCM) && app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM)) {
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL] set hfp volume");
        if (level >= TGT_VOLUME_LEVEL_MUTE && level <= TGT_VOLUME_LEVEL_MAX)
        {
            uint32_t lock = nv_record_pre_write_operation();
            btdevice_volume_p->hfp_vol = level;
            nv_record_post_write_operation(lock);
            app_bt_stream_volumeset(btdevice_volume_p->hfp_vol);
        }
        if (btdevice_volume_p->hfp_vol == TGT_VOLUME_LEVEL_MUTE)
        {
#ifdef MEDIA_PLAYER_SUPPORT
            if (!bts_ui_role_is_slave())
            {
                media_PlayAudio(AUD_ID_BT_WARNING,0);
            }
#endif
        }
    }
    if ((type&APP_BT_STREAM_A2DP_SBC) && ((app_bt_stream_isrun(APP_BT_STREAM_INVALID)) ||
        (app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC)))) {
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL] set a2dp volume");
        if (level >= TGT_VOLUME_LEVEL_MUTE && level <= TGT_VOLUME_LEVEL_MAX)
        {
            uint32_t lock = nv_record_pre_write_operation();
            btdevice_volume_p->a2dp_vol = level;
            nv_record_post_write_operation(lock);
            app_bt_stream_volumeset(btdevice_volume_p->a2dp_vol);
        }
        if (btdevice_volume_p->a2dp_vol == TGT_VOLUME_LEVEL_MUTE)
        {
#ifdef MEDIA_PLAYER_SUPPORT
            if (!bts_ui_role_is_slave())
            {
                media_PlayAudio(AUD_ID_BT_WARNING,0);
            }
#endif
        }
    }

    TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL] a2dp: %d", btdevice_volume_p->a2dp_vol);
    TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL] hfp: %d", btdevice_volume_p->hfp_vol);
#ifndef FPGA
    nv_record_touch_cause_flush();
#endif
}

static uint8_t app_bt_stream_volumedown_generic(bool isToUpdateLocalVolumeLevel, uint8_t vol_step)
{
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    uint8_t volume_changed_device_id = BT_DEVICE_INVALID_ID;

#if defined AUDIO_LINEIN
    if(app_bt_stream_isrun(APP_PLAY_LINEIN_AUDIO))
    {
        stream_linein_volume --;
        if (stream_linein_volume < TGT_VOLUME_LEVEL_MUTE)
            stream_linein_volume = TGT_VOLUME_LEVEL_MUTE;
        app_bt_stream_volumeset(stream_linein_volume);
        TRACE(1,"set linein volume %d\n", stream_linein_volume);
    }else
#endif
#ifdef BT_HFP_SUPPORT
    if (app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM))
    {
        curr_device = bt_adapter_get_device(bt_media_current_sco_get());

        if (!curr_device)
        {
            TRACE(2, "%s invalid sco id %x", __func__, bt_media_current_sco_get());
            return BT_DEVICE_INVALID_ID;
        }

        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][DOWN] hfp volume");

        uint8_t hfp_local_vol = bes_aud_bt->aud_adjust_hfp_volume(curr_device->device_id, false, isToUpdateLocalVolumeLevel, vol_step);

        current_btdevice_volume.hfp_vol = hfp_local_vol;

        app_bt_stream_volumeset(hfp_local_vol);

        volume_changed_device_id = curr_device->device_id;
    }
    else
#endif
    if ((app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC)) ||
        (app_bt_stream_isrun(APP_BT_STREAM_INVALID)))
    {
        curr_device = bt_adapter_get_device(bt_media_current_music_get());

        if (!curr_device)
        {
            TRACE(2, "%s invalid sbc id %x", __func__, bt_media_current_music_get());
            return BT_DEVICE_INVALID_ID;
        }

        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][DOWN] a2dp volume");

        uint8_t a2dp_local_vol = bes_aud_bt->aud_adjust_a2dp_volume(curr_device->device_id, false, isToUpdateLocalVolumeLevel, vol_step);

        current_btdevice_volume.a2dp_vol = a2dp_local_vol;

        app_bt_stream_volumeset(a2dp_local_vol);

        volume_changed_device_id = curr_device->device_id;
    }

    TRACE(2,"%s a2dp: %d", __func__, current_btdevice_volume.a2dp_vol);
    TRACE(2,"%s hfp: %d", __func__, current_btdevice_volume.hfp_vol);

    return volume_changed_device_id;
}

void app_bt_stream_bt_volumedown(void)
{
    app_bt_stream_volumedown_generic(false, 0);
}

uint8_t app_bt_stream_local_volumedown(uint8_t vol_step)
{
    return app_bt_stream_volumedown_generic(true, vol_step);
}

void app_bt_stream_volumeset_handler(int8_t vol)
{
    if (rmt_a2dp_sink_dev_vol_set_cb!=NULL)
    {
        rmt_a2dp_sink_dev_vol_set_cb(vol*(100/TGT_VOLUME_LEVEL_MAX));
    }

#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (stream_route_info.output_route_info && stream_route_info.output_route_info->output_set_volume)
    {
        stream_route_info.output_route_info->output_set_volume(vol);
    }
    else
#endif
    {
        af_stream_set_vol(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, vol);
    }
#if (defined(AUDIO_ANC_FB_MC)||defined(AUDIO_ANC_FB_MC_SCO)) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
    af_stream_set_vol(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, vol);
#endif
}

void app_bt_stream_volume_edge_check(void)
{
#ifndef BLE_ONLY_ENABLED
    if (bts_ui_role_is_slave())
    {
        return;
    }
#endif
#ifdef MEDIA_PLAYER_SUPPORT
    bool isHfpStream = (app_bt_stream_isrun(APP_BT_STREAM_HFP_PCM) ||
        app_bt_stream_isrun(APP_BT_STREAM_HFP_CVSD) ||
        app_bt_stream_isrun(APP_BT_STREAM_HFP_VENDOR));
    bool isA2dpStream = (app_bt_stream_isrun(APP_BT_STREAM_A2DP_SBC) ||
        app_bt_stream_isrun(APP_BT_STREAM_A2DP_AAC) ||
        app_bt_stream_isrun(APP_BT_STREAM_A2DP_VENDOR));
    if (isHfpStream || isA2dpStream)
    {
        if (TGT_VOLUME_LEVEL_MUTE == stream_local_volume)
        {
            media_PlayAudio(AUD_ID_BT_WARNING, 0);
        }
        else if (TGT_VOLUME_LEVEL_MAX == stream_local_volume)
        {
            media_PlayAudio(AUD_ID_BT_WARNING, 0);
        }
    }
#endif
}

int app_bt_stream_volumeset(int8_t vol)
{
    if (vol > TGT_VOLUME_LEVEL_MAX)
        vol = TGT_VOLUME_LEVEL_MAX;
    if (vol < TGT_VOLUME_LEVEL_MUTE)
        vol = TGT_VOLUME_LEVEL_MUTE;

    TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][SET] vol=%d", vol);

    stream_local_volume = vol;
#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
    if ((!app_bt_stream_isrun(APP_PLAY_BACK_AUDIO)) &&
        (audio_prompt_is_allow_update_volume()))
#elif defined(AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED)
#else
    if (!app_bt_stream_isrun(APP_PLAY_BACK_AUDIO))
#endif
    {
#ifdef AUDIO_VOL_CTRL_EQ
        audio_process_ctrl_vol_eq(vol);
#endif
        TRACE(0, "[STRM_PLAYER][VOL][SET][A2DP] update_vol=%d", vol);
        app_bt_stream_volumeset_handler(vol);
    }
    return 0;
}

void app_bt_stream_set_output_route(void *route_info)
{
    #ifdef AUDIO_OUTPUT_ROUTE_SELECT
        TRACE(0, "[%s][%d]: %p", __FUNCTION__, __LINE__, route_info);
        stream_route_info.output_route_info = (app_bt_stream_output_device_info_t *)route_info;
    #endif
}

void app_bt_stream_set_tune_samplerate_ratio(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, float ratio)
{
#ifdef AUDIO_OUTPUT_ROUTE_SELECT
    if (stream_route_info.output_route_info)
    {
        return;
    }
    else
#endif
    {
        TRACE(1,"app_bt_stream_set_tune_samplerate_ratio:%d", (int32_t)(ratio * 10000000));
        af_stream_tune(id,stream, ratio);
    }
}

int app_bt_stream_local_volume_get(void)
{
    return stream_local_volume;
}

uint8_t app_bt_stream_a2dpvolume_get(void)
{
   // return btdevice_volume_p->a2dp_vol;
   return current_btdevice_volume.a2dp_vol;
}

uint8_t app_bt_stream_hfpvolume_get(void)
{
    //return btdevice_volume_p->hfp_vol;
    return current_btdevice_volume.hfp_vol;

}

void app_bt_stream_a2dpvolume_reset(void)
{
    btdevice_volume_p->a2dp_vol = hal_codec_get_default_dac_volume_index();
    current_btdevice_volume.a2dp_vol = hal_codec_get_default_dac_volume_index();
}

void app_bt_stream_hfpvolume_reset(void)
{
#if defined(XZX_CODE) && defined(XZX_HFP_VOLUME_DEFAULT)
    btdevice_volume_p->hfp_vol = XZX_HFP_VOLUME_DEFAULT;
    current_btdevice_volume.hfp_vol = XZX_HFP_VOLUME_DEFAULT;
#else
    btdevice_volume_p->hfp_vol = hal_codec_get_default_dac_volume_index();
    current_btdevice_volume.hfp_vol = hal_codec_get_default_dac_volume_index();
#endif
}

void app_bt_stream_volume_ptr_update(uint8_t *bdAddr)
{
#ifndef FPGA
    nvrec_btdevicerecord *record = NULL;

    memset(&current_btdevice_volume, 0, sizeof(btdevice_volume));

    if (bdAddr && !nv_record_btdevicerecord_find((bt_bdaddr_t*)bdAddr,&record))
    {
        btdevice_volume_p = &(record->device_vol);
        DUMP8("0x%02x ", bdAddr, BT_ADDR_OUTPUT_PRINT_NUM);
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][UPDATE] a2dp_vol:%d hfp_vol:%d ptr:%p",  btdevice_volume_p->a2dp_vol, btdevice_volume_p->hfp_vol,btdevice_volume_p);
    }
    else
#endif
    {
        btdevice_volume_p = &default_stream_volume;
        TRACE_AUD_STREAM_I("[STRM_PLAYER][VOL][UPDATE] default");
        if (bdAddr){
            DUMP8("0x%02x ", bdAddr, BT_ADDR_OUTPUT_PRINT_NUM);
        }
    }
    current_btdevice_volume.a2dp_vol=btdevice_volume_p->a2dp_vol;
    current_btdevice_volume.hfp_vol=btdevice_volume_p->hfp_vol;

}

struct btdevice_volume * app_bt_stream_volume_get_ptr(void)
{
    return btdevice_volume_p;
}

void store_encode_frame2buff()
{
#ifdef TX_RX_PCM_MASK
    bt_sco_stream_store_encode_frame2buff();
#endif
}

extern "C" bool bt_sco_codec_is_msbc(void)
{
    return bt_sco_stream_is_msbc();
}

extern "C" bool bt_sco_codec_is_cvsd(void)
{
    return bt_sco_stream_is_cvsd();
}

void app_bt_sco_switch_trigger_init(app_bt_sco_switch_trigger_t sco_switch_trigger)
{
    bt_sco_stream_switch_trigger_init(sco_switch_trigger);
}

void app_bt_sco_switch_trigger_deinit(void)
{
    bt_sco_stream_switch_trigger_deinit();
}

bool app_bt_stream_isrun(uint16_t player)
{
    if ((gStreamplayer & player) == player)
    {
        return true;
    }
    else
    {
        return false;
    }
}

int app_bt_stream_closeall()
{
    TRACE_AUD_STREAM_I("[STRM_PLAYER][CLOSEALL]");
#ifdef BT_HFP_SUPPORT
    bt_sco_player(false, APP_SYSFREQ_32K);
#endif
    bt_a2dp_player(PLAYER_OPER_STOP, APP_SYSFREQ_32K);

#if defined(MEDIA_PLAYER_SUPPORT) && !defined(AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED)
    app_play_audio_onoff(false, 0);
#endif

#ifdef RB_CODEC
    app_rbplay_audio_onoff(false, 0);
#endif

    gStreamplayer = APP_BT_STREAM_INVALID;

    return 0;
}

void app_bt_stream_copy_track_one_to_two_24bits(int32_t *dst_buf, int32_t *src_buf, uint32_t src_len)
{
    // Copy from tail so that it works even if dst_buf == src_buf
    for (int i = (int)(src_len - 1); i >= 0; i--)
    {
        dst_buf[i*2 + 0] = dst_buf[i*2 + 1] = src_buf[i];
    }
}

void app_bt_stream_copy_track_one_to_two_16bits(int16_t *dst_buf, int16_t *src_buf, uint32_t src_len)
{
    // Copy from tail so that it works even if dst_buf == src_buf
    for (int i = (int)(src_len - 1); i >= 0; i--)
    {
        dst_buf[i*2 + 0] = dst_buf[i*2 + 1] = src_buf[i];
    }
}

void app_bt_stream_copy_track_two_to_one_16bits(int16_t *dst_buf, int16_t *src_buf, uint32_t dst_len)
{
    for (uint32_t i = 0; i < dst_len; i++)
    {
        dst_buf[i] = src_buf[i*2];
    }
}

#ifdef PLAYBACK_FORCE_48K
static int app_force48k_resample_iter(uint8_t *buf, uint32_t len)
{
#if (A2DP_DECODER_VER == 2)
    uint8_t device_id = bes_aud_bt->aud_get_curr_a2dp_device();
    a2dp_audio_playback_handler(device_id, buf, len);
#else
    uint8_t codec_type = bta_get_curr_a2dp_codec_type();
    uint32_t overlay_id = 0;
    if(0){
#if defined(A2DP_LHDC_ON)
    }else if(codec_type ==  BT_A2DP_CODEC_TYPE_NON_A2DP){
        overlay_id = APP_OVERLAY_A2DP_LHDC;
#endif
#if defined(A2DP_AAC_ON)
    }else if(codec_type ==  BT_A2DP_CODEC_TYPE_MPEG2_4_AAC){
        overlay_id = APP_OVERLAY_A2DP_AAC;
#endif
    }else if(codec_type == BT_A2DP_CODEC_TYPE_SBC){
        overlay_id = APP_OVERLAY_A2DP;
    }
#ifndef FPGA
    a2dp_audio_more_data(overlay_id, buf, len);
#endif

#endif // #if (A2DP_DECODER_VER == 2)

    return 0;
}

static struct APP_RESAMPLE_T *app_resample_open(enum AUD_STREAM_T stream, const struct RESAMPLE_COEF_T *coef, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step);

struct APP_RESAMPLE_T *app_force48k_resample_any_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    const struct RESAMPLE_COEF_T *coef = NULL;

    if (sample_rate == AUD_SAMPRATE_44100)
    {
        coef = &resample_coef_44p1k_to_48k;
    }
    else
    {
        ASSERT(false, "%s: Bad sample rate: %u", __func__, sample_rate);
    }

    return app_resample_open(AUD_STREAM_PLAYBACK, coef, chans, cb, iter_len, 0);
}
#endif

// =======================================================
// APP RESAMPLE
// =======================================================

#ifndef MIX_MIC_DURING_MUSIC
#include "resample_coef.h"
#endif

static APP_RESAMPLE_BUF_ALLOC_CALLBACK resamp_buf_alloc = app_audio_mempool_get_buff;

static void memzero_int16(void *dst, uint32_t len)
{
    if (dst)
    {
        int16_t *dst16 = (int16_t *)dst;
        int16_t *dst16_end = dst16 + len / 2;

        while (dst16 < dst16_end)
        {
            *dst16++ = 0;
        }
    }
    else
    {
        TRACE_AUD_STREAM_I("WRN: receive null pointer");
    }
}

struct APP_RESAMPLE_T *app_resample_open_with_preallocated_buf(enum AUD_STREAM_T stream, const struct RESAMPLE_COEF_T *coef, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step, uint8_t* buf, uint32_t bufSize)
{
    TRACE_AUD_STREAM_I("[STRM_PLAYER][PROMPT_MIXER][OPEN]");
    struct APP_RESAMPLE_T *resamp;
    struct RESAMPLE_CFG_T cfg;
    enum RESAMPLE_STATUS_T status;
    uint32_t size, resamp_size;

    resamp_size = audio_resample_ex_get_buffer_size(chans, AUD_BITS_16, coef->phase_coef_num);

    size = sizeof(struct APP_RESAMPLE_T);
    size += ALIGN(iter_len, 4);
    size += resamp_size;

    ASSERT(size < bufSize, "Pre-allocated buffer size %d is smaller than the needed size %d",
        bufSize, size);

    resamp = (struct APP_RESAMPLE_T *)buf;
    buf += sizeof(*resamp);
    resamp->stream = stream;
    resamp->cb = cb;
    resamp->iter_buf = buf;
    buf += ALIGN(iter_len, 4);
    resamp->iter_len = iter_len;
    resamp->offset = iter_len;
    resamp->ratio_step = ratio_step;

    memset(&cfg, 0, sizeof(cfg));
    cfg.chans = chans;
    cfg.bits = AUD_BITS_16;
    cfg.ratio_step = ratio_step;
    cfg.coef = coef;
    cfg.buf = buf;
    cfg.size = resamp_size;

    status = audio_resample_ex_open(&cfg, (RESAMPLE_ID *)&resamp->id);
    ASSERT(status == RESAMPLE_STATUS_OK, "%s: Failed to open resample: %d", __func__, status);

#ifdef CHIP_BEST1000
    hal_cmu_audio_resample_enable();
#endif

    return resamp;
}


static struct APP_RESAMPLE_T *app_resample_open(enum AUD_STREAM_T stream, const struct RESAMPLE_COEF_T *coef, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    TRACE_AUD_STREAM_I("[STRM_PLAYER][RESAMPLE][OPEN] ratio: %d/1000", uint32_t(ratio_step * 1000));
    struct APP_RESAMPLE_T *resamp;
    struct RESAMPLE_CFG_T cfg;
    enum RESAMPLE_STATUS_T status;
    uint32_t size, resamp_size;
    uint8_t *buf;

    resamp_size = audio_resample_ex_get_buffer_size(chans, AUD_BITS_16, coef->phase_coef_num);

    size = sizeof(struct APP_RESAMPLE_T);
    size += ALIGN(iter_len, 4);
    size += resamp_size;

    resamp_buf_alloc(&buf, size);

    resamp = (struct APP_RESAMPLE_T *)buf;
    buf += sizeof(*resamp);
    resamp->stream = stream;
    resamp->cb = cb;
    resamp->iter_buf = buf;
    buf += ALIGN(iter_len, 4);
    resamp->iter_len = iter_len;
    resamp->offset = iter_len;
    resamp->ratio_step = ratio_step;

    memset(&cfg, 0, sizeof(cfg));
    cfg.chans = chans;
    cfg.bits = AUD_BITS_16;
    cfg.ratio_step = ratio_step;
    cfg.coef = coef;
    cfg.buf = buf;
    cfg.size = resamp_size;

    status = audio_resample_ex_open(&cfg, (RESAMPLE_ID *)&resamp->id);
    ASSERT(status == RESAMPLE_STATUS_OK, "%s: Failed to open resample: %d", __func__, status);

#ifdef CHIP_BEST1000
    hal_cmu_audio_resample_enable();
#endif

    return resamp;
}

static int app_resample_close(struct APP_RESAMPLE_T *resamp)
{
#ifdef CHIP_BEST1000
    hal_cmu_audio_resample_disable();
#endif

    if (resamp)
    {
        audio_resample_ex_close((RESAMPLE_ID *)resamp->id);
    }

    return 0;
}

struct APP_RESAMPLE_T *app_playback_resample_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len)
{
    const struct RESAMPLE_COEF_T *coef = NULL;

    if (sample_rate == AUD_SAMPRATE_8000)
    {
        coef = &resample_coef_8k_to_8p4k;
    }
    else if (sample_rate == AUD_SAMPRATE_16000)
    {
        coef = &resample_coef_8k_to_8p4k;
    }
    else if (sample_rate == AUD_SAMPRATE_32000)
    {
        coef = &resample_coef_32k_to_50p7k;
    }
    else if (sample_rate == AUD_SAMPRATE_44100)
    {
        coef = &resample_coef_44p1k_to_50p7k;
    }
    else if (sample_rate == AUD_SAMPRATE_48000)
    {
        coef = &resample_coef_48k_to_50p7k;
    }
    else
    {
        ASSERT(false, "%s: Bad sample rate: %u", __func__, sample_rate);
    }

    return app_resample_open(AUD_STREAM_PLAYBACK, coef, chans, cb, iter_len, 0);
}

#ifdef RESAMPLE_ANY_SAMPLE_RATE
struct APP_RESAMPLE_T *app_playback_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;

    return app_resample_open(AUD_STREAM_PLAYBACK, coef, chans, cb, iter_len, ratio_step);
}

struct APP_RESAMPLE_T *app_playback_resample_any_open_with_pre_allocated_buffer(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step, uint8_t* ptrBuf, uint32_t bufSize)
{
    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;

    return app_resample_open_with_preallocated_buf(
        AUD_STREAM_PLAYBACK, coef, chans, cb, iter_len, ratio_step, ptrBuf, bufSize);
}
#endif

int app_playback_resample_close(struct APP_RESAMPLE_T *resamp)
{
    return app_resample_close(resamp);
}

int app_playback_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len)
{
    uint32_t in_size, out_size;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int ret;
    //uint32_t lock;

    if (resamp == NULL)
    {
        goto _err_exit;
    }

    io.out_cyclic_start = NULL;
    io.out_cyclic_end = NULL;

    if (resamp->offset < resamp->iter_len)
    {
        io.in = resamp->iter_buf + resamp->offset;
        io.in_size = resamp->iter_len - resamp->offset;
        io.out = buf;
        io.out_size = len;

        //lock = int_lock();
        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        //int_unlock(lock);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        buf += out_size;
        len -= out_size;
        resamp->offset += in_size;

        ASSERT(len == 0 || resamp->offset == resamp->iter_len,
            "%s: Bad resample offset: len=%d offset=%u iter_len=%u",
            __func__, len, resamp->offset, resamp->iter_len);
    }

    while (len)
    {
        ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
        if (ret)
        {
            goto _err_exit;
        }

        io.in = resamp->iter_buf;
        io.in_size = resamp->iter_len;
        io.out = buf;
        io.out_size = len;

        //lock = int_lock();
        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        //int_unlock(lock);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        ASSERT(out_size <= len, "%s: Bad resample out_size: out_size=%u len=%d", __func__, out_size, len);
        ASSERT(in_size <= resamp->iter_len, "%s: Bad resample in_size: in_size=%u iter_len=%u", __func__, in_size, resamp->iter_len);

        buf += out_size;
        len -= out_size;
        if (in_size != resamp->iter_len)
        {
            resamp->offset = in_size;

            ASSERT(len == 0, "%s: Bad resample len: len=%d out_size=%u", __func__, len, out_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        app_resample_reset(resamp);
    }

    memzero_int16(buf, len);

    return 1;
}

struct APP_RESAMPLE_T *app_capture_resample_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len)
{
    const struct RESAMPLE_COEF_T *coef = NULL;

    if (sample_rate == AUD_SAMPRATE_8000)
    {
        coef = &resample_coef_8p4k_to_8k;
    }
    else if (sample_rate == AUD_SAMPRATE_16000)
    {
        // Same coef as 8K sample rate
        coef = &resample_coef_8p4k_to_8k;
    }
    else
    {
        ASSERT(false, "%s: Bad sample rate: %u", __func__, sample_rate);
    }

    return app_resample_open(AUD_STREAM_CAPTURE, coef, chans, cb, iter_len, 0);

}

#ifdef RESAMPLE_ANY_SAMPLE_RATE
struct APP_RESAMPLE_T *app_capture_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;
    return app_resample_open(AUD_STREAM_CAPTURE, coef, chans, cb, iter_len, ratio_step);
}
#endif

int app_capture_resample_close(struct APP_RESAMPLE_T *resamp)
{
    return app_resample_close(resamp);
}

int app_capture_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len)
{
    uint32_t in_size, out_size;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int ret;

    if (resamp == NULL)
    {
        goto _err_exit;
    }

    io.out_cyclic_start = NULL;
    io.out_cyclic_end = NULL;

    if (resamp->offset < resamp->iter_len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf + resamp->offset;
        io.out_size = resamp->iter_len - resamp->offset;

        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        buf += in_size;
        len -= in_size;
        resamp->offset += out_size;

        ASSERT(len == 0 || resamp->offset == resamp->iter_len,
            "%s: Bad resample offset: len=%d offset=%u iter_len=%u",
            __func__, len, resamp->offset, resamp->iter_len);

        if (resamp->offset == resamp->iter_len)
        {
            ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
            if (ret)
            {
                goto _err_exit;
            }
        }
    }

    while (len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf;
        io.out_size = resamp->iter_len;

        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        ASSERT(in_size <= len, "%s: Bad resample in_size: in_size=%u len=%u", __func__, in_size, len);
        ASSERT(out_size <= resamp->iter_len, "%s: Bad resample out_size: out_size=%u iter_len=%u", __func__, out_size, resamp->iter_len);

        buf += in_size;
        len -= in_size;
        if (out_size == resamp->iter_len)
        {
            ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
            if (ret)
            {
                goto _err_exit;
            }
        }
        else
        {
            resamp->offset = out_size;

            ASSERT(len == 0, "%s: Bad resample len: len=%u in_size=%u", __func__, len, in_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        app_resample_reset(resamp);
    }

    memzero_int16(buf, len);

    return 1;
}

void app_resample_reset(struct APP_RESAMPLE_T *resamp)
{
    audio_resample_ex_flush((RESAMPLE_ID *)resamp->id);
    resamp->offset = resamp->iter_len;
}

void app_resample_tune(struct APP_RESAMPLE_T *resamp, float ratio)
{
    float new_step;

    if (resamp == NULL)
    {
        return;
    }

    TRACE_AUD_STREAM_I("%s: stream=%d ratio=%d", __FUNCTION__, resamp->stream, FLOAT_TO_PPB_INT(ratio));

    if (resamp->stream == AUD_STREAM_PLAYBACK) {
        new_step = resamp->ratio_step + resamp->ratio_step * ratio;
    } else {
        new_step = resamp->ratio_step - resamp->ratio_step * ratio;
    }
    audio_resample_ex_set_ratio_step(resamp->id, new_step);
}

APP_RESAMPLE_BUF_ALLOC_CALLBACK app_resample_set_buf_alloc_callback(APP_RESAMPLE_BUF_ALLOC_CALLBACK cb)
{
    APP_RESAMPLE_BUF_ALLOC_CALLBACK old_cb;

    old_cb = resamp_buf_alloc;
    resamp_buf_alloc = cb;

    return old_cb;
}

int app_bt_stream_init(void)
{
    default_stream_volume.a2dp_vol = hal_codec_get_default_dac_volume_index();
#if defined(XZX_CODE) && defined(XZX_HFP_VOLUME_DEFAULT)
    default_stream_volume.hfp_vol = XZX_HFP_VOLUME_DEFAULT;
#else
    default_stream_volume.hfp_vol = hal_codec_get_default_dac_volume_index();
#endif
    stream_local_volume = hal_codec_get_default_dac_volume_index();
#ifdef AUDIO_LINEIN
    stream_linein_volume = hal_codec_get_default_dac_volume_index();
#endif

    app_bt_stream_trigger_checker_init();
    app_bt_stream_trigger_checker_set_cb(app_bt_stream_trigger_success);

#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_cmd_cache_init();
#endif
    return 0;
}

void app_bt_stream_register_notify_trigger_status_callback(APP_STREAM_NOTIFY_TRIGGER_STATUS_CALLBACK callback)
{
    app_stream_notify_trigger_status_callback = callback;
}

static void app_ibrt_tws_sync_retrigger_a2dp_handler(void)
{
    uint8_t device_id = app_bt_audio_get_curr_playing_a2dp();
    if (device_id == BT_DEVICE_INVALID_ID){
        TRACE_AUD_STREAM_I("(d%d)retrigger_a2dp_handler, not in playing status", device_id);
        return;
    }

    a2dp_audio_retrigger_set_on_process(true);
    app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_STOP, BT_STREAM_MUSIC,
        device_id, MAX_RECORD_NUM);
    app_bt_manager.curr_playing_a2dp_id = device_id;
    app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_START, BT_STREAM_MUSIC,
        device_id, MAX_RECORD_NUM);
}

static void app_ibrt_tws_sync_retrigger_a2dp_status_notify(uint32_t opCode,
    bool triStatus, bool triInfoSentStatus)
{
    if ((!triStatus) && (APP_BT_SYNC_OP_RETRIGGER == opCode)) {
        // bt sync supervision timeout
        app_ibrt_tws_sync_retrigger_a2dp_handler();
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_RETRIGGER, app_ibrt_tws_sync_retrigger_a2dp_handler,
    app_ibrt_tws_sync_retrigger_a2dp_status_notify);

AUD_ID_ENUM retrigger_prompt_id = AUD_ID_INVALID;
static bool app_tws_ibrt_audio_retrigger(void)
{
    bool ret = true;

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_tws_ibrt_audio_analysis_stop();
#endif
    a2dp_audio_retrigger_set_on_process(true);
    app_bt_stream_trigger_checker_stop();
    a2dp_audio_detect_next_packet_callback_register(NULL);
    a2dp_audio_detect_store_packet_callback_register(NULL);
#ifndef MEDIA_PLAYER_SUPPORT
    return true;
#endif

#ifndef PROMPT_SELF_MANAGEMENT
        media_PlayAudio_standalone(retrigger_prompt_id, 0);
#else
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        ret = app_bt_sync_enable(APP_BT_SYNC_OP_RETRIGGER,
               0, NULL, APP_BT_SYNC_POLICY_MULTIPLEX);
#endif
#endif

    return ret;
}

int app_ibrt_if_force_audio_retrigger(uint8_t retriggerType)
{
#if defined(IBRT_RELAY_ENABLED) && defined(IBRT_RELAY_A2DP_ENABLED)
    if (a2dp_audio_ibrt_is_slave() && bt_is_playback_triggered())
    {
        return 0;
    }
#endif

    if (false == app_tws_ibrt_audio_retrigger()) {
        app_ibrt_tws_sync_retrigger_a2dp_handler();
    }
    return 0;
}
