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
#include "bt_sco_stream.h"
#include <stdio.h>
#include <assert.h>

#include "hwtimer_list.h"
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
#ifndef NO_OVERLAY
#include "app_overlay.h"
#endif
#include "app_audio.h"
#include "app_utils.h"
#include "app_bt.h"
#include "app_hfp.h"
#include "bt_drv_interface.h"
#if defined(__IAG_BLE_INCLUDE__)
#include "bluetooth_ble_api.h"
#endif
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

#ifdef __FACTORY_MODE_SUPPORT__
#include "app_factory_audio.h"
#endif
#ifdef TX_RX_PCM_MASK
#include "hal_chipid.h"
#endif

#ifdef AI_AEC_CP_ACCEL
#include "app_ai_algorithm.h"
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
#include "audio_dump.h"
#include "a2dp_decoder.h"
#include "app_bt_media_manager.h"

#if defined(SPEECH_BONE_SENSOR)
#include "speech_bone_sensor.h"
#endif

#if defined(SPEECH_ALGO_DSP)
#include "bt_sco_chain_mcpp.h"
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
#include "speech_algo_dsp_test.h"
#endif

#if defined(ANC_NOISE_TRACKER)
#include "noise_tracker.h"
#include "noise_tracker_callback.h"
#endif

#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "app_tws_ibrt_audio_sync.h"
#include "bts_module_if.h"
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

#ifdef SPEECH_SIDETONE
#ifdef HW_SIDETONE_IIR_PROCESS
#include "sidetone_process.h"
extern const IIR_CFG_T * const  audio_sidetone_iir_cfg_list[];
int sidetone_opened=0;
#endif
#endif

#if (AUDIO_TRIGGER_VER < 2)
#include "audio_trigger_checker.h"
#endif

#if defined(IBRT)
#include "audio_trigger_ibrt.h"
#endif

#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif

#ifdef __THIRDPARTY
#include "app_thirdparty.h"
#endif

#include "audio_manager.h"

// #define SCO_DUMP_BTPCM_DATA
// #define SCO_DMA_SNAPSHOT_DEBUG
#define SCO_TUNING_NEWMETHOD

#if defined(SCO_DMA_SNAPSHOT)

#define APP_BT_STREAM_HFP_PCM               (1 << 0)
#define APP_BT_STREAM_HFP_CVSD              (1 << 1)
#define APP_BT_STREAM_HFP_VENDOR            (1 << 2)

#if defined(BT_CLK_UNIT_IN_HSLOT)
#define BTCLK_UNIT (312.5f) //us
#define BTCNT_UNIT (0.5f) //us
#define MAX_BT_CLOCK   ((1L<<28) - 1)
#else
#define BTCLK_UNIT (625.0f) //us
#define BTCNT_UNIT (1.0f) //us
#define MAX_BT_CLOCK   ((1L<<27) - 1)
#endif

#define CODEC_TRIG_DELAY 2500.0f //us

#ifdef TX_RX_PCM_MASK
#define CODEC_TRIG_BTCLK_OFFSET (2*(uint32_t)(CODEC_TRIG_DELAY/BTCLK_UNIT))
#else
#define CODEC_TRIG_BTCLK_OFFSET ((uint32_t)(CODEC_TRIG_DELAY/BTCLK_UNIT))
#endif

#if defined(VPU_STREAM_SYNC_TUNING)
// I2S_SYNC_DELAY: I2S IRQ is later than ADC IRQ
// The convergence time is ~4s
#define I2S_SYNC_DELAY          2500.0f // us
#define I2S_SYNC_BTCLK_OFFSET   ((uint32_t)(I2S_SYNC_DELAY/BTCLK_UNIT))
#define I2S_SYNC_DELAY_OFFSET   (I2S_SYNC_BTCLK_OFFSET*BTCLK_UNIT)
#endif

#if defined(LOW_DELAY_SCO)
#define LOW_DELAY_RATIO  (2)
#else
#define LOW_DELAY_RATIO  (1)
#endif

#define CODEC_BTPCM_BUF (15000.0f / LOW_DELAY_RATIO) //us

#define TIRG_DELAY_THRESHOLD_325US (15) //total:TIRG_DELAY_THRESHOLD_325US*325us
#define TIRG_DELAY_MAX  (20) //total:20*TIRG_DELAY_325US*325us

#define TIRG_DELAY_325US (96) //total:TIRG_DELAY_325US*325us It' up to the codec and bt pcm pingpang buffer.

#define PCM_LEN_PER_FRAME (240)

#define CAL_FRAME_NUM (22)

#define BUF_BTCLK_NUM ((uint32_t)((CODEC_BTPCM_BUF/BTCLK_UNIT)))

#define WRAPED_CLK_OFFSET  (((MAX_BT_CLOCK/BUF_BTCLK_NUM+1)*BUF_BTCLK_NUM)&MAX_BT_CLOCK)

#define CODEC_TRIG_DELAY_OFFSET (CODEC_TRIG_BTCLK_OFFSET*BTCLK_UNIT)

#if defined(CHIP_BEST1000) || defined(CHIP_BEST2000) || defined(CHIP_BEST2300)
#define MUTE_PATTERN (0x00)
#else
#define MUTE_PATTERN (0x55)
#endif

#if defined(HIGH_EFFICIENCY_TX_PWR_CTRL)
#define APP_SCO_LOWER_RSSI_THRESHOLD  (-60)
#define APP_SCO_UPPER_RSSI_THRESHOLD  (-45)
#endif

#if defined(ANC_NOISE_TRACKER)
static int16_t *anc_buf = NULL;
#endif

// This is reletive with chip.
#ifdef TX_RX_PCM_MASK
#define BTPCM_TX_OFFSET_BYTES   (0)
#else
#if defined (PCM_FAST_MODE)
#define BTPCM_TX_OFFSET_BYTES   (1)
#else
#define BTPCM_TX_OFFSET_BYTES   (2)
#endif
#endif

#define SCO_MSBC_PACKET_SIZE    (60)

#ifndef PCM_PRIVATE_DATA_FLAG
static uint8_t g_btpcm_tx_buf[BTPCM_TX_OFFSET_BYTES];
#endif
static volatile bool is_codec_stream_started = false;

static uint8_t *playback_buf_codecpcm;
static uint32_t playback_size_codecpcm;
static uint8_t *capture_buf_codecpcm;
static uint32_t capture_size_codecpcm;

static uint8_t *playback_buf_btpcm;
static uint32_t playback_size_btpcm;
static uint8_t *capture_buf_btpcm;
static uint32_t capture_size_btpcm;

#ifdef TX_RX_PCM_MASK
static uint8_t *playback_buf_btpcm_copy=NULL;
static uint32_t playback_size_btpcm_copy=0;
static uint8_t *capture_buf_btpcm_copy=NULL;
static uint32_t capture_size_btpcm_copy=0;
#endif

volatile int sco_btpcm_mute_flag=0;
volatile int sco_disconnect_mute_flag=0;

static uint8_t *playback_buf_btpcm_cache=NULL;

static enum AUD_SAMPRATE_T playback_samplerate_codecpcm;
static int32_t mobile_master_clk_offset_init;
static uint32_t last_mobile_master_clk=0;
#endif

#define MSBC_LEN  (60)

#if defined(TX_RX_PCM_MASK) || defined(PCM_PRIVATE_DATA_FLAG)
struct PCM_DATA_FLAG_T pcm_data_param[4];
#define PCM_PRIVATE_DATA_LENGTH 11
#define BTPCM_PRIVATE_DATA_LENGTH 32
#define BTPCM_PUBLIC_DATA_LENGTH 120
#define BTPCM_TOTAL_DATA_LENGTH (BTPCM_PRIVATE_DATA_LENGTH+BTPCM_PUBLIC_DATA_LENGTH)
#endif

#if defined(TX_RX_PCM_MASK)
struct PCM_DATA_FLAG_T {
    //
    uint32_t curr_time;
    //sample2+3 [9:0]
    uint8_t toggle;
    //0: sco_frm_isr 1: sco_sket_isr
    uint8_t flag;
    //frame counter 0~0xffff
    uint16_t counter;
};
#elif defined(PCM_FAST_MODE) && defined(PCM_PRIVATE_DATA_FLAG)
struct PCM_DATA_FLAG_T {
    //sample1 d0220ca0[7:0]
    uint8_t undef;
    //sample2+3 [9:0]
    uint16_t bitcnt;
    //sample2+3 [15:13]
    uint8_t softbit_flag;
    //sample4+5+6+7
    uint32_t btclk;
    //sample8+9+10+11 d0220c9c[31:0]
    uint32_t reserved;
    //head_offset
    uint8_t offset;
};
#endif

static int8_t stream_local_volume;

enum AUD_SAMPRATE_T sco_sample_rate;

#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
static enum AUD_BITS_T sample_size_play_bt;
static enum AUD_SAMPRATE_T sample_rate_play_bt;
static uint32_t data_size_play_bt;

static uint8_t *playback_buf_bt;
static uint32_t playback_size_bt;
static int32_t playback_samplerate_ratio_bt;

static uint8_t *playback_buf_mc;
static uint32_t playback_size_mc;
static enum AUD_CHANNEL_NUM_T playback_ch_num_bt;
#endif

#if defined(LOW_DELAY_SCO)
static int32_t  btpcm_int_counter;
#endif
static bool g_sco_record_mode = false;

#ifdef __BT_ANC__
static uint32_t bt_sco_upsampling_ratio = 1;
static uint8_t *bt_anc_sco_dec_buf;
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)

#ifdef CHIP_BEST1000
#error "Unsupport SW_SCO_RESAMPLE on best1000 by now"
#endif
#ifdef NO_SCO_RESAMPLE
#error "Conflicted config: NO_SCO_RESAMPLE and SW_SCO_RESAMPLE"
#endif

// The decoded playback data in the first irq is output to DAC after the second irq (PING-PONG buffer)
#define SCO_PLAY_RESAMPLE_ALIGN_CNT     2

static uint8_t sco_play_irq_cnt;
static bool sco_dma_buf_err;
static struct APP_RESAMPLE_T *sco_capture_resample;
static struct APP_RESAMPLE_T *sco_playback_resample;
#endif

#if defined(HIGH_EFFICIENCY_TX_PWR_CTRL)
static bool isScoStreamingSwitchedToLowPowerTxGain = true;
#endif
static bt_sco_stream_switch_trigger_t sco_switch_trigger_check = NULL;

#if defined(AF_ADC_I2S_SYNC)
extern "C" void hal_codec_capture_enable(void);
extern "C" void hal_codec_capture_enable_delay(void);
#endif

extern bool bt_is_playback_triggered(void);
extern void bt_set_playback_triggered(bool isEnable);

extern int process_downlink_bt_voice_frames(uint8_t *in_buf, uint32_t in_len,
                                        uint8_t *out_buf, uint32_t out_len);
extern int process_uplink_bt_voice_frames(uint8_t *in_buf, uint32_t in_len,
                uint8_t *ref_buf, uint32_t ref_len, uint8_t *out_buf, uint32_t out_len);
extern void  app_tws_ibrt_audio_mobile_clkcnt_get(uint8_t device_id, uint32_t btclk, uint16_t btcnt,
                                                     uint32_t *mobile_master_clk, uint16_t *mobile_master_cnt);

extern int app_capture_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len);
extern void app_resample_reset(struct APP_RESAMPLE_T *resamp);
extern void app_resample_tune(struct APP_RESAMPLE_T *resamp, float ratio);
extern int app_playback_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len);
extern int app_capture_resample_close(struct APP_RESAMPLE_T *resamp);

extern struct APP_RESAMPLE_T *app_playback_resample_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
                                                         APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len);

extern struct APP_RESAMPLE_T *app_capture_resample_open(enum AUD_SAMPRATE_T sample_rate, enum AUD_CHANNEL_NUM_T chans,
                                                        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len);

#ifdef RESAMPLE_ANY_SAMPLE_RATE
extern struct APP_RESAMPLE_T *app_playback_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
                                                      APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
                                                      float ratio_step);

extern struct APP_RESAMPLE_T *app_capture_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
                                                     APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
                                                     float ratio_step);
#endif

extern CQueue* get_tx_esco_queue_ptr();
extern CQueue* get_rx_esco_queue_ptr();

#ifdef __BT_ANC__
extern void us_fir_init(uint32_t upsampling_ratio);
extern uint32_t voicebtpcm_pcm_resample(short *src_samp_buf, uint32_t src_smpl_cnt, short *dst_samp_buf);
#endif

extern uint16_t app_bt_stream_gPlayer_get();

void speech_tx_aec_set_frame_len(int len);
int voicebtpcm_pcm_echo_buf_queue_init(uint32_t size);
void voicebtpcm_pcm_echo_buf_queue_reset(void);
void voicebtpcm_pcm_echo_buf_queue_deinit(void);
#if defined(SCO_DMA_SNAPSHOT)
int bt_sco_process_init(int sco_sample_rate, int tx_vqe_sample_rate, int rx_vqe_sample_rate, int tx_codec_sample_rate, int rx_codec_sample_rate, int capture_channel_num);
#else
int voicebtpcm_pcm_audio_init(int sco_sample_rate, int codec_sample_rate);
#endif
int bt_sco_process_deinit(void);
uint32_t voicebtpcm_pcm_audio_data_come(uint8_t *buf, uint32_t len);
uint32_t voicebtpcm_pcm_audio_more_data(uint8_t *buf, uint32_t len);
int store_voicebtpcm_m2p_buffer(unsigned char *buf, unsigned int len);
int get_voicebtpcm_p2m_frame(unsigned char *buf, unsigned int len);
extern "C" int32_t plc_monitor_dump_data(uint8_t *buf, uint32_t len);
static uint32_t mic_force_mute = 0;
static uint32_t spk_force_mute = 0;

static enum AUD_CHANNEL_NUM_T sco_play_chan_num;
static enum AUD_CHANNEL_NUM_T sco_cap_chan_num;

static hfp_sco_codec_t g_bt_sco_codec_type = BT_HFP_SCO_CODEC_NONE;

extern uint8_t bt_media_current_sco_get(void);
extern void bt_media_clear_media_type(uint16_t media_type, int device_id);

extern void bt_drv_reg_op_pcm_set(uint8_t en);
extern uint8_t bt_drv_reg_op_pcm_get();

hfp_sco_codec_t bt_sco_codec_get_type(void);

void(*bt_sco_stream_ext_sco_playback)(uint8_t *buf, uint32_t len) = NULL;
uint32_t (*bt_sco_stream_ext_sco_capture)(uint8_t *buf, uint32_t len) = NULL;
void bt_sco_stream_set_ext_sco_data_path(void(*playback_cb)(uint8_t *buf, uint32_t len),
        uint32_t (*capture_cb)(uint8_t *buf, uint32_t len))
{
    bt_sco_stream_ext_sco_playback = playback_cb;
    bt_sco_stream_ext_sco_capture  = capture_cb;
}

extern "C" bool bt_sco_is_record_mode(void)
{
    return g_sco_record_mode;
}

extern "C" void bt_sco_set_record_mode(bool en)
{
    TRACE(2, "[%s] Record mode: %d", __func__, en);
    g_sco_record_mode = en;
}

void bt_sco_irq_notification(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
#if defined(SCO_DMA_SNAPSHOT)
    if ((id == AUD_STREAM_ID_1) && (stream == AUD_STREAM_CAPTURE)) {
        sco_btpcm_mute_flag = 0;
    }
#endif
}

#if defined(SCO_DMA_SNAPSHOT)
static uint32_t sco_trigger_wait_codecpcm = 0;
void bt_sco_trigger_set_codecpcm_triggle(uint8_t triggle_en)
{
    sco_trigger_wait_codecpcm = triggle_en;
}

uint32_t bt_sco_trigger_wait_codecpcm_triggle(void)
{
    return sco_trigger_wait_codecpcm;
}

static int bt_sco_trigger_codecpcm_tick(void)
{
    if(bt_sco_trigger_wait_codecpcm_triggle() == 0)
        return 0;

    bt_sco_trigger_set_codecpcm_triggle(0);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(bes_aud_bt->aud_get_curr_sco_device());
    uint16_t mobile_handle = bts_bt_if_get_dev_acl_handle(&curr_device->remote);
    uint16_t ibrt_handle = bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote);
    bool mobile_is_connected = bts_bt_if_is_dev_link_connected(&curr_device->remote);
    bool ibrt_is_connected = bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote);

    if (mobile_is_connected)
    {
        TRACE_AUD_STREAM_I("[SCO_PLAYER] codecpcm_tick:%x/%x", btdrv_syn_get_curr_ticks(),
                bt_syn_get_curr_ticks(mobile_handle));
    }
    else if (ibrt_is_connected)
    {
        TRACE_AUD_STREAM_I("[SCO_PLAYER] codecpcm_tick:%x/%x", btdrv_syn_get_curr_ticks(),
                bt_syn_get_curr_ticks(ibrt_handle));
    }
    else
    {
        TRACE_AUD_STREAM_E("[SCO_PLAYER] codecpcm_tick mobile_link:%d %04x ibrt_link:%d %04x", mobile_is_connected,
                mobile_handle, ibrt_is_connected, ibrt_handle);
    }
#else
    uint16_t conhdl = 0xFFFF;
    int curr_sco;

    curr_sco = app_audio_manager_get_active_sco_num();
    if (curr_sco != BT_DEVICE_INVALID_ID)
    {
        conhdl = bt_adapter_get_device(curr_sco)->acl_conn_hdl;
    }
    if (conhdl != 0xFFFF){
        TRACE_AUD_STREAM_I("[SCO_PLAYER] codecpcm_tick:%x", bt_syn_get_curr_ticks(conhdl));
    }
#endif

    return 1;
}

void bt_sco_trigger_codecpcm_start(uint32_t btclk, uint16_t btcnt )
{
    uint32_t curr_ticks = 0;
    uint32_t tg_acl_trigger_offset_time = 0;
    uint32_t lock;
    uint16_t conhdl = 0xFFFF;
    //must lock the interrupts when set trig ticks.

#if defined(BT_SVC_MODULE_IBRT_ENABLED) && !defined(BT_SOURCE)
    POSSIBLY_UNUSED struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(bes_aud_bt->aud_get_curr_sco_device());
    bool is_link_connected = bts_bt_if_is_dev_link_connected(&curr_device->remote);
    if (is_link_connected)
    {
        conhdl = bts_bt_if_get_dev_acl_handle(&curr_device->remote);
    }
    else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
    {
        conhdl = bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote);
    }
    else
    {
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] codecpcm_start mobile_link:%d %04x ibrt_link:%d %04x",
            is_link_connected, bts_bt_if_get_dev_acl_handle(&curr_device->remote),
            bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote),   bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
    }
#else
    int curr_sco;
    curr_sco = app_audio_manager_get_active_sco_num();
    if (curr_sco != BT_DEVICE_INVALID_ID)
    {
        conhdl = bt_adapter_get_device(curr_sco)->acl_conn_hdl;
    }
#endif

    lock = int_lock();
    curr_ticks = bt_syn_get_curr_ticks(conhdl);
    TRACE_AUD_STREAM_I("[[STRM_TRIG][SCO] codecpcm_start 1 curr:%d clk:%dcnt:%d", curr_ticks,btclk,btcnt);

#ifdef LOW_DELAY_SCO
    tg_acl_trigger_offset_time=btclk+BUF_BTCLK_NUM+CODEC_TRIG_BTCLK_OFFSET;
#else
    tg_acl_trigger_offset_time=btclk+BUF_BTCLK_NUM+CODEC_TRIG_BTCLK_OFFSET;
#endif

#if defined(BT_CLK_UNIT_IN_HSLOT)

#else
    tg_acl_trigger_offset_time = tg_acl_trigger_offset_time * 2;
#endif

    if(tg_acl_trigger_offset_time<curr_ticks+TIRG_DELAY_THRESHOLD_325US)
    {
        int tirg_delay=0;
        tirg_delay=((curr_ticks+TIRG_DELAY_THRESHOLD_325US)-tg_acl_trigger_offset_time)/TIRG_DELAY_325US;
        tirg_delay=tirg_delay+1;
        if(tirg_delay>TIRG_DELAY_MAX)
        {
            tirg_delay=TIRG_DELAY_MAX;
            TRACE_AUD_STREAM_W("[STRM_TRIG][SCO] codecpcm_start bt clk convolution!");
        }
        tg_acl_trigger_offset_time=tg_acl_trigger_offset_time+tirg_delay*TIRG_DELAY_325US;
        TRACE_AUD_STREAM_W("[STRM_TRIG][SCO] codecpcm_start need more tirg_delay:%d offset:%d curr:%d,",
                            tirg_delay,tg_acl_trigger_offset_time,curr_ticks);
    }

    tg_acl_trigger_offset_time &= 0x0fffffff;

    btdrv_syn_trigger_codec_en(0);
//    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
//    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, false);
    btdrv_syn_clr_trigger(0);


#if defined(BT_SVC_MODULE_IBRT_ENABLED) && !defined(BT_SOURCE)
    if (is_link_connected)
    {
        bt_syn_set_tg_ticks(tg_acl_trigger_offset_time, bts_bt_if_get_dev_acl_handle(&curr_device->remote), BT_TRIG_SLAVE_ROLE,0,false);
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] codecpcm_start set 2 tg_acl_trigger_offset_time:%d",tg_acl_trigger_offset_time);
    }
    else if (bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
    {
        bt_syn_set_tg_ticks(tg_acl_trigger_offset_time, bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote), BT_TRIG_SLAVE_ROLE,0,false);
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] codecpcm_start set 2 tg_acl_trigger_offset_time:%d",tg_acl_trigger_offset_time);
    }
    else
    {
#ifdef HFP_AG_TEST
        int curr_sco;
        curr_sco = app_audio_manager_get_active_sco_num();
        if (curr_sco != BT_DEVICE_INVALID_ID)
        {
            conhdl = bt_adapter_get_device(curr_sco)->acl_conn_hdl;
        }
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO]  ag link conhdl=%x",conhdl);
        bt_syn_set_tg_ticks(tg_acl_trigger_offset_time, conhdl, BT_TRIG_MASTER_ROLE,0,false);
#endif

        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] codecpcm_start mobile_link:%d %04x ibrt_link:%d %04x",
            is_link_connected, bts_bt_if_get_dev_acl_handle(&curr_device->remote),
            bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote), bts_ibrt_if_get_dev_ibrt_handle(&curr_device->remote));
    }
#else
    bt_syn_set_tg_ticks(tg_acl_trigger_offset_time, conhdl, BT_TRIG_SLAVE_ROLE,0,false);
#endif
    btdrv_syn_trigger_codec_en(1);
    bt_sco_trigger_set_codecpcm_triggle(1);

    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);

    int_unlock(lock);

    TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] codecpcm_start enable curr:%x trig:%x curr:%x",
                        btdrv_syn_get_curr_ticks(),
                        tg_acl_trigger_offset_time,
                        curr_ticks);

//    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
//    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, true);

}

void bt_sco_trigger_codecpcm_stop(void)
{
#ifdef PLAYBACK_USE_I2S
    af_i2s_sync_config(AUD_STREAM_ID_0,AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
#else
    af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
#endif
#if !defined (FPGA)
    af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, false);
#endif
}
#endif

static void bt_sco_codec_store(void)
{
    g_bt_sco_codec_type = app_audio_manager_get_scocodecid();

    if (g_bt_sco_codec_type == BT_HFP_SCO_CODEC_NONE) {
        TRACE(2, "[%s] WARNING:%d is invalid sco codec type, use default codec type!", __func__, g_bt_sco_codec_type);
        g_bt_sco_codec_type = BT_HFP_SCO_CODEC_CVSD;
    }
    TRACE(0, "[%s] Codec Type: %d", __func__, g_bt_sco_codec_type);
}

hfp_sco_codec_t bt_sco_codec_get_type(void)
{
    return g_bt_sco_codec_type;
}

extern "C" bool bt_sco_stream_is_msbc(void)
{
    if (g_bt_sco_codec_type == BT_HFP_SCO_CODEC_MSBC) {
        return true;
    } else {
        return false;
    }
}

extern "C" bool bt_sco_stream_is_cvsd(void)
{
    if (g_bt_sco_codec_type == BT_HFP_SCO_CODEC_CVSD) {
        return true;
    } else {
        return false;
    }
}

extern "C" bool bt_sco_codec_is_lc3(void)
{
    if (g_bt_sco_codec_type == BT_HFP_SCO_CODEC_LC3_SWB) {
        return true;
    } else {
        return false;
    }
}

void bt_sco_mobile_clkcnt_get(uint32_t btclk, uint16_t btcnt,
                                     uint32_t *mobile_master_clk, uint16_t *mobile_master_cnt)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED) && !defined(BT_SOURCE)
    uint8_t curr_sco_device = bes_aud_bt->aud_get_curr_sco_device();
    app_tws_ibrt_audio_mobile_clkcnt_get(curr_sco_device, btclk, btcnt, mobile_master_clk, mobile_master_cnt);
#else
    uint16_t conhdl = 0xFFFF;
    int32_t clock_offset;
    uint16_t bit_offset;
    int curr_sco;

    curr_sco = app_audio_manager_get_active_sco_num();
    if (curr_sco != BT_DEVICE_INVALID_ID){
        conhdl = bt_adapter_get_device(curr_sco)->acl_conn_hdl;
    }

    if (conhdl != BT_INVALID_CONN_HANDLE){
        bt_drv_reg_op_piconet_clk_offset_get(conhdl, &clock_offset, &bit_offset);
        //TRACE_AUD_STREAM_I("mobile piconet clk:%d bit:%d loc clk:%d cnt:%d", clock_offset, bit_offset, btclk, btcnt);
        btdrv_slave2master_clkcnt_convert(btclk, btcnt,
                                          clock_offset, bit_offset,
                                          mobile_master_clk, mobile_master_cnt);
    }else{
        TRACE_AUD_STREAM_W("[STRM_TRIG][SCO] mobile_clkcnt_get warning conhdl NULL conhdl:%x", conhdl);
        *mobile_master_clk = 0;
        *mobile_master_cnt = 0;
    }
#endif
}


#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)

static int bt_sco_capture_resample_iter(uint8_t *buf, uint32_t len)
{
    voicebtpcm_pcm_audio_data_come(buf, len);
    return 0;
}

static int bt_sco_playback_resample_iter(uint8_t *buf, uint32_t len)
{
    voicebtpcm_pcm_audio_more_data(buf, len);
    return 0;
}

#endif
#if defined(SCO_DMA_SNAPSHOT)

static void bt_sco_codec_sync_tuning(void)
{
    uint32_t btclk = 0;
    uint16_t btcnt = 0;

    uint32_t mobile_master_clk;
    uint16_t mobile_master_cnt;

    uint32_t mobile_master_clk_offset;
    int32_t mobile_master_cnt_offset;

    static float fre_offset=0.0f;

#if defined(SCO_TUNING_NEWMETHOD)
    static float fre_offset_long_time=0.0f;
    static int32_t fre_offset_flag=0;
#endif

    static int32_t mobile_master_cnt_offset_init;
    static int32_t mobile_master_cnt_offset_old;
    static uint32_t first_proc_flag=0;
#if defined( __AUDIO_RESAMPLE__) && !defined(AUDIO_RESAMPLE_ANTI_DITHER)
    static uint32_t frame_counter=0;
    static int32_t mobile_master_cnt_offset_max=0;
    static int32_t mobile_master_cnt_offset_min=0;
    static int32_t mobile_master_cnt_offset_resample=0;

     int32_t offset_max=0;
     int32_t offset_min=0;
#endif

#if defined(MULTI_DMA_TC)
    uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
    }
#else
    bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
    bt_sco_mobile_clkcnt_get(btclk, btcnt,
                                             &mobile_master_clk, &mobile_master_cnt);

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
    TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune btclk:%d,btcnt:%d,",mobile_master_clk,mobile_master_cnt);
#endif

    if((mobile_master_clk < last_mobile_master_clk)&&(mobile_master_clk < BUF_BTCLK_NUM*2))
    {
        //clock wrapped, 0x555556*24=0x8000010, so after clock wrap, offset init need add 16
        mobile_master_clk_offset_init = (mobile_master_clk_offset_init+WRAPED_CLK_OFFSET)%BUF_BTCLK_NUM;
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO]:MAX_CLOCK reach btclk:%d,last btclk:%d",mobile_master_clk,last_mobile_master_clk);
    }
    last_mobile_master_clk = mobile_master_clk;

    mobile_master_clk_offset=(mobile_master_clk-mobile_master_clk_offset_init+BUF_BTCLK_NUM)%BUF_BTCLK_NUM;
    mobile_master_cnt_offset=(int32_t)(mobile_master_clk_offset*BTCLK_UNIT+(625-mobile_master_cnt)*BTCNT_UNIT);
    mobile_master_cnt_offset=(int32_t)(mobile_master_cnt_offset-(CODEC_TRIG_DELAY_OFFSET+mobile_master_cnt_offset_init));

    if(bt_sco_trigger_codecpcm_tick())
    {
        fre_offset=0.0f;

#if defined(SCO_TUNING_NEWMETHOD)
        fre_offset_long_time=0.0f;
        fre_offset_flag=0;
#endif

        mobile_master_cnt_offset_old=0;
        first_proc_flag=0;

       if(playback_samplerate_codecpcm==AUD_SAMPRATE_16000)
       {
#ifdef  ANC_APP

#if defined( __AUDIO_RESAMPLE__)
        if (hal_cmu_get_audio_resample_status())
        {
#if defined(AUDIO_RESAMPLE_ANTI_DITHER)
             mobile_master_cnt_offset_init=171;
#else
             mobile_master_cnt_offset_init=107;
#endif
        }
        else
#endif
        {
            mobile_master_cnt_offset_init=90;
        }

#else

#if defined( __AUDIO_RESAMPLE__)
        if (hal_cmu_get_audio_resample_status())
        {
#if defined(AUDIO_RESAMPLE_ANTI_DITHER)
             mobile_master_cnt_offset_init=171;
#else
             mobile_master_cnt_offset_init=146;
#endif
        }
        else
#endif
        {
            mobile_master_cnt_offset_init=113;
        }
#endif
       }
       else if(playback_samplerate_codecpcm==AUD_SAMPRATE_8000)
       {
#ifdef  ANC_APP
#if defined( __AUDIO_RESAMPLE__)
        if (hal_cmu_get_audio_resample_status())
        {
#if defined(AUDIO_RESAMPLE_ANTI_DITHER)
             mobile_master_cnt_offset_init=-270;
#else
             mobile_master_cnt_offset_init=-468;
#endif
        }
        else
#endif
        {
            mobile_master_cnt_offset_init=-445;
        }
#else
#if defined( __AUDIO_RESAMPLE__)
        if (hal_cmu_get_audio_resample_status())
        {
#if defined(AUDIO_RESAMPLE_ANTI_DITHER)
             mobile_master_cnt_offset_init=-270;
#else
             mobile_master_cnt_offset_init=-327;
#endif
        }
        else
#endif
        {
            mobile_master_cnt_offset_init=-386;
        }
#endif
       }
        mobile_master_cnt_offset=(int32_t)(mobile_master_clk_offset*BTCLK_UNIT+(625-mobile_master_cnt)*BTCNT_UNIT);
        mobile_master_cnt_offset=(int32_t)(mobile_master_cnt_offset-(CODEC_TRIG_DELAY_OFFSET+mobile_master_cnt_offset_init));
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune mobile_master_cnt_offset:%d,",mobile_master_cnt_offset);

#if defined( __AUDIO_RESAMPLE__) && !defined(AUDIO_RESAMPLE_ANTI_DITHER)
        fre_offset=(float)mobile_master_cnt_offset/(CAL_FRAME_NUM*15.0f*1000.0f/LOW_DELAY_RATIO);
#endif

#if defined( __AUDIO_RESAMPLE__) && !defined(AUDIO_RESAMPLE_ANTI_DITHER)
      if (hal_cmu_get_audio_resample_status())
      {
            frame_counter=0;
            mobile_master_cnt_offset_max=0;
            mobile_master_cnt_offset_min=0;
            mobile_master_cnt_offset_resample=0;
      }
#endif
    }

#if defined(  __AUDIO_RESAMPLE__) &&!defined(SW_PLAYBACK_RESAMPLE)&& !defined(AUDIO_RESAMPLE_ANTI_DITHER)
      if (hal_cmu_get_audio_resample_status())
      {
           if(playback_samplerate_codecpcm==AUD_SAMPRATE_16000)
           {
            offset_max=28;
            offset_min=-33;
           }
           else if(playback_samplerate_codecpcm==AUD_SAMPRATE_8000)
           {
            offset_max=12;
            offset_min=-112;
           }

           if(mobile_master_cnt_offset>mobile_master_cnt_offset_max)
           {
            mobile_master_cnt_offset_max=mobile_master_cnt_offset;
           }

           if(mobile_master_cnt_offset<mobile_master_cnt_offset_min)
           {
            mobile_master_cnt_offset_min=mobile_master_cnt_offset;
           }

            frame_counter++;

            if(frame_counter>=CAL_FRAME_NUM)
            {
               if(mobile_master_cnt_offset_min<offset_min)
               {
                    mobile_master_cnt_offset_resample=mobile_master_cnt_offset_min-offset_min;
               }
               else if(mobile_master_cnt_offset_max>offset_max)
               {
                   mobile_master_cnt_offset_resample=mobile_master_cnt_offset_max-offset_max;
               }
               else
               {
                   mobile_master_cnt_offset_resample=0;
               }
              TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune mobile_master_cnt_offset:%d/%d",mobile_master_cnt_offset_min,mobile_master_cnt_offset_max);
               mobile_master_cnt_offset=mobile_master_cnt_offset_resample;

            if(first_proc_flag==0)
            {
                  fre_offset=((int32_t)(mobile_master_cnt_offset*0.5f))*0.0000001f
                    +(mobile_master_cnt_offset-mobile_master_cnt_offset_old)*0.0000001f;
                  first_proc_flag=1;
            }
            else
            {
                  fre_offset=fre_offset+((int32_t)(mobile_master_cnt_offset*0.5f))*0.0000001f
                    +(mobile_master_cnt_offset-mobile_master_cnt_offset_old)*0.0000001f;
                  first_proc_flag=1;
            }

            mobile_master_cnt_offset_old=mobile_master_cnt_offset;
#if defined(SCO_DMA_SNAPSHOT_DEBUG)
               TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune mobile_master_cnt_offset:%d", mobile_master_cnt_offset);
#endif
               mobile_master_cnt_offset_max=0;
               mobile_master_cnt_offset_min=0;
               frame_counter=0;
            }
        }
        else
#endif
        {
#if defined(SCO_TUNING_NEWMETHOD)
            if(mobile_master_cnt_offset>0)
            {
                fre_offset=0.0001f/LOW_DELAY_RATIO+fre_offset_long_time;
                first_proc_flag=0;
                fre_offset_flag=1;
                if(mobile_master_cnt_offset>=mobile_master_cnt_offset_old)
                {
                    fre_offset_long_time=fre_offset_long_time+0.0000001f;
                    fre_offset_flag=0;
                }
            }
            else if(mobile_master_cnt_offset<0)
            {
                fre_offset=-0.0001f/LOW_DELAY_RATIO+fre_offset_long_time;
                first_proc_flag=0;
                fre_offset_flag=-1;
                if(mobile_master_cnt_offset<=mobile_master_cnt_offset_old)
                {
                    fre_offset_long_time=fre_offset_long_time-0.0000001f;
                    fre_offset_flag=0;
                }
            }
            else
            {
                fre_offset=fre_offset_long_time+fre_offset_flag*0.0000001f;
                fre_offset_long_time=fre_offset;
                first_proc_flag=1;
                fre_offset_flag=0;
            }

            if(fre_offset_long_time>0.0001f)fre_offset_long_time=0.0001f;
            if(fre_offset_long_time<-0.0001f)fre_offset_long_time=-0.0001f;

            mobile_master_cnt_offset_old=mobile_master_cnt_offset;
#if defined(SCO_DMA_SNAPSHOT_DEBUG)
            {
                int freq_ppm_int=(int)(fre_offset_long_time*1000000.0f);
                int freq_ppm_Fra=(int)(fre_offset_long_time*10000000.0f)-((int)(fre_offset_long_time*1000000.0f))*10;
                if(freq_ppm_Fra<0)freq_ppm_Fra=-freq_ppm_Fra;

                TRACE(1,"freq_offset_long_time(ppm):%d.%d",freq_ppm_int,freq_ppm_Fra);
            }
#endif

#else
            if(mobile_master_cnt_offset>5&&first_proc_flag==0)
            {
                fre_offset=0.0001f;
            }
            else if(mobile_master_cnt_offset<-5&&first_proc_flag==0)
            {
                fre_offset=-0.0001f;
            }
            else
            {
                if(first_proc_flag==0)
                {
                    fre_offset=0;
                }
                fre_offset=fre_offset+((int32_t)(mobile_master_cnt_offset*0.5f))*0.00000001f
                    +(mobile_master_cnt_offset-mobile_master_cnt_offset_old)*0.00000001f;

                mobile_master_cnt_offset_old=mobile_master_cnt_offset;
                first_proc_flag=1;
            }
#endif
        }

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
        {
            POSSIBLY_UNUSED int freq_ppm_int=(int)(fre_offset*1000000.0f);
            int freq_ppm_Fra=(int)(fre_offset*10000000.0f)-((int)(fre_offset*1000000.0f))*10;
            if(freq_ppm_Fra<0)freq_ppm_Fra=-freq_ppm_Fra;
            TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] time_offset(us):%d",mobile_master_cnt_offset);
            TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] freq_offset(ppm):%d.%d",freq_ppm_int,freq_ppm_Fra);
        }
#endif
        if(first_proc_flag==1)
       {
            if(fre_offset>0.0001f)fre_offset=0.0001f;
            if(fre_offset<-0.0001f)fre_offset=-0.0001f;
       }
#if defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE)
    app_resample_tune(playback_samplerate_codecpcm, fre_offset);
#else
    af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_NUM, fre_offset);
#endif

    return;
}
#endif

/*
FIXME: Modify this function in analog driver
void analog_aud_pll_tune(float ratio)
{
#if defined(__AUDIO_RESAMPLE__) && defined(VPU_STREAM_SYNC_TUNING)
    if (hal_cmu_get_audio_resample_status()) {
        return;
    }
#endif
*/
#if defined(VPU_STREAM_SYNC_TUNING)
// I2S_SYNC_DELAY: I2S IRQ is later than ADC IRQ
// The convergence time is ~4s

extern "C" void bt_sco_i2s_sync_tuning(void)
{
    uint32_t btclk = 0;
    uint16_t btcnt = 0;

    uint32_t mobile_master_clk;
    uint16_t mobile_master_cnt;

    uint32_t mobile_master_clk_offset;
    int32_t mobile_master_cnt_offset;

    static float fre_offset=0.0f;

#if defined(SCO_TUNING_NEWMETHOD)
    static float fre_offset_long_time=0.0f;
    static int32_t fre_offset_flag=0;
#endif

    static int32_t mobile_master_cnt_offset_init;
    static int32_t mobile_master_cnt_offset_old;
    static uint32_t first_proc_flag=0;

#if defined(MULTI_DMA_TC)
    uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_2, AUD_STREAM_CAPTURE);
    uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_2, AUD_STREAM_CAPTURE);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
    }
#else
    bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif

    bt_sco_mobile_clkcnt_get(btclk, btcnt, &mobile_master_clk, &mobile_master_cnt);

#if 0
    TRACE_AUD_STREAM_I("[%s] i2s   btclk:%d, btcnt:%d", __func__, btclk, btcnt);
#endif

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
    TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune btclk:%d,btcnt:%d,",mobile_master_clk,mobile_master_cnt);
#endif

    mobile_master_clk_offset=(mobile_master_clk-mobile_master_clk_offset_init+BUF_BTCLK_NUM)%BUF_BTCLK_NUM;
    mobile_master_cnt_offset=(int32_t)(mobile_master_clk_offset*BTCLK_UNIT+(625-mobile_master_cnt)*BTCNT_UNIT);
    mobile_master_cnt_offset=(int32_t)(mobile_master_cnt_offset-(CODEC_TRIG_DELAY_OFFSET+I2S_SYNC_DELAY_OFFSET+mobile_master_cnt_offset_init));

    if(bt_sco_trigger_codecpcm_tick())
    {
        fre_offset=0.0f;

#if defined(SCO_TUNING_NEWMETHOD)
        fre_offset_long_time=0.0f;
        fre_offset_flag=0;
#endif

        mobile_master_cnt_offset_old=0;
        first_proc_flag=0;

        if (playback_samplerate_codecpcm == AUD_SAMPRATE_16000) {
            mobile_master_cnt_offset_init=113;
        } else if( playback_samplerate_codecpcm == AUD_SAMPRATE_8000) {
            mobile_master_cnt_offset_init=-386;
        } else {
            ASSERT(0, "[%s] Invalid sample rate: %d", __func__, playback_samplerate_codecpcm);
        }

        mobile_master_cnt_offset=(int32_t)(mobile_master_clk_offset*BTCLK_UNIT+(625-mobile_master_cnt)*BTCNT_UNIT);
        mobile_master_cnt_offset=(int32_t)(mobile_master_cnt_offset-(CODEC_TRIG_DELAY_OFFSET+I2S_SYNC_DELAY_OFFSET+mobile_master_cnt_offset_init));
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] tune mobile_master_cnt_offset:%d,",mobile_master_cnt_offset);
    }
    {
#if defined(SCO_TUNING_NEWMETHOD)
        if(mobile_master_cnt_offset>10)
        {
            fre_offset=0.0001f/LOW_DELAY_RATIO+fre_offset_long_time;
            first_proc_flag=0;
            fre_offset_flag=1;
            if(mobile_master_cnt_offset>=mobile_master_cnt_offset_old)
            {
                fre_offset_long_time=fre_offset_long_time+0.0000001f;
                fre_offset_flag=0;
            }
        }
        else if(mobile_master_cnt_offset<-10)
        {
            fre_offset=-0.0001f/LOW_DELAY_RATIO+fre_offset_long_time;
            first_proc_flag=0;
            fre_offset_flag=-1;
            if(mobile_master_cnt_offset<=mobile_master_cnt_offset_old)
            {
                fre_offset_long_time=fre_offset_long_time-0.0000001f;
                fre_offset_flag=0;
            }
        }
        else
        {
            fre_offset=fre_offset_long_time+fre_offset_flag*0.0000001f;
            fre_offset_long_time=fre_offset;
            first_proc_flag=1;
            fre_offset_flag=0;
        }

        if(fre_offset_long_time>0.0001f)fre_offset_long_time=0.0001f;
        if(fre_offset_long_time<-0.0001f)fre_offset_long_time=-0.0001f;

        mobile_master_cnt_offset_old=mobile_master_cnt_offset;
#if defined(SCO_DMA_SNAPSHOT_DEBUG)
        {
            int freq_ppm_int=(int)(fre_offset_long_time*1000000.0f);
            int freq_ppm_Fra=(int)(fre_offset_long_time*10000000.0f)-((int)(fre_offset_long_time*1000000.0f))*10;
            if(freq_ppm_Fra<0)freq_ppm_Fra=-freq_ppm_Fra;

            TRACE(1,"freq_offset_long_time(ppm):%d.%d",freq_ppm_int,freq_ppm_Fra);
        }
#endif

#else
        if(mobile_master_cnt_offset>5&&first_proc_flag==0)
        {
            fre_offset=0.0001f;
        }
        else if(mobile_master_cnt_offset<-5&&first_proc_flag==0)
        {
            fre_offset=-0.0001f;
        }
        else
        {
            if(first_proc_flag==0)
            {
                fre_offset=0;
            }
            fre_offset=fre_offset+((int32_t)(mobile_master_cnt_offset*0.5f))*0.00000001f
                +(mobile_master_cnt_offset-mobile_master_cnt_offset_old)*0.00000001f;

            mobile_master_cnt_offset_old=mobile_master_cnt_offset;
            first_proc_flag=1;
        }
#endif
    }

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
    {
        POSSIBLY_UNUSED int freq_ppm_int=(int)(fre_offset*1000000.0f);
        int freq_ppm_Fra=(int)(fre_offset*10000000.0f)-((int)(fre_offset*1000000.0f))*10;
        if(freq_ppm_Fra<0)freq_ppm_Fra=-freq_ppm_Fra;
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] time_offset(us):%d",mobile_master_cnt_offset);
        TRACE_AUD_STREAM_I("[STRM_TRIG][SCO] freq_offset(ppm):%d.%d",freq_ppm_int,freq_ppm_Fra);
    }
#endif
    if(first_proc_flag==1) {
        if(fre_offset>0.0001f)fre_offset=0.0001f;
        if(fre_offset<-0.0001f)fre_offset=-0.0001f;
    }

    analog_aud_pll_tune(fre_offset);
}

extern "C" void bt_sco_i2s_sync_tuning_reset(void)
{
    analog_aud_pll_trace_disable(true);
    analog_aud_pll_tune(0.0f);
}
#endif

#if defined(SCO_DMA_SNAPSHOT)

static void adjust_btpcm_msbc_tx(uint8_t *buf, uint32_t len)
{
    uint16_t *buf_u16 = (uint16_t *)buf;
#ifndef PCM_PRIVATE_DATA_FLAG
    uint8_t *buf_ptr = (uint8_t *)buf;
    uint32_t loop_cnt = len / SCO_MSBC_PACKET_SIZE;

    ASSERT(len % SCO_MSBC_PACKET_SIZE == 0, "[%s] len(%d) is invalid!", __func__, len);

    // Shift
    for (uint32_t cnt=0; cnt <loop_cnt; cnt++) {
        for (uint32_t i=0; i<BTPCM_TX_OFFSET_BYTES; i++) {
            g_btpcm_tx_buf[i] = buf_ptr[i];
        }

        for (uint32_t i=0; i<SCO_MSBC_PACKET_SIZE - BTPCM_TX_OFFSET_BYTES; i++) {
            buf_ptr[i] = buf_ptr[i + BTPCM_TX_OFFSET_BYTES];
        }

        for (uint32_t i=0; i<BTPCM_TX_OFFSET_BYTES; i++) {
            buf_ptr[i + SCO_MSBC_PACKET_SIZE - BTPCM_TX_OFFSET_BYTES] = g_btpcm_tx_buf[i];
        }

        buf_ptr += SCO_MSBC_PACKET_SIZE;
    }
#endif
    // BTCPM trans data with 16bits format and valid data is in high 8 bits.
    for (int32_t i = len-1; i >= 0; i--) {
        buf_u16[i] = ((int16_t)buf[i]) << 8;
    }

}
#endif

//#define BT_SCO_HANDLER_PROFILE

//( codec:mic-->btpcm:tx
// codec:mic
static uint32_t bt_sco_codec_capture_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_trigger_checker_handler(TRIGGER_CHECKER_HFP_AUDPCM_CAPTURE);

#if (defined(FPGA) && defined(PLAYBACK_USE_I2S)) || defined(CAPTURE_USE_I2S)
    int16_t *pcm_buf = (int16_t *)buf;
    uint32_t frame_len = len / sizeof(int16_t) / AUD_CHANNEL_NUM_2;

    for(uint32_t i = 0; i < frame_len; i++)
        pcm_buf[i] = pcm_buf[AUD_CHANNEL_NUM_2*i];

    len /= AUD_CHANNEL_NUM_2;
#endif

#if defined(ANC_NOISE_TRACKER)
    int16_t *pcm_buf = (int16_t *)buf;
    uint32_t pcm_len = len / sizeof(short);
    uint32_t ch_num = SPEECH_CODEC_CAPTURE_CHANNEL_NUM + ANC_NOISE_TRACKER_CHANNEL_NUM;
    uint32_t remain_ch_num = SPEECH_CODEC_CAPTURE_CHANNEL_NUM;


#if defined(SPEECH_TX_AEC_CODEC_REF)
    ch_num += 1;
    remain_ch_num += 1;
#endif

    ASSERT(pcm_len % ch_num == 0, "[%s] input data length error", __FUNCTION__);

    // assume anc mic in ch0
    for (uint32_t i = 0, j = 0; i < pcm_len; i += ch_num, j += ANC_NOISE_TRACKER_CHANNEL_NUM)
    {
        for (uint32_t ch = 0; ch < ANC_NOISE_TRACKER_CHANNEL_NUM; ch++)
            anc_buf[j + ch] = pcm_buf[i + ch];
    }

    noise_tracker_process(anc_buf, pcm_len / ch_num * ANC_NOISE_TRACKER_CHANNEL_NUM);

    for (uint32_t i = 0, j = 0; i < pcm_len; i += ch_num, j += remain_ch_num)
    {
        for (uint32_t chi = ANC_NOISE_TRACKER_CHANNEL_NUM, cho = 0; chi < ch_num; chi++, cho++)
            pcm_buf[j + cho] = pcm_buf[i + chi];
    }

    len = len / ch_num * remain_ch_num;
#endif

#if (VOICE_ASSIST_USE_ADCX == 1)
    if(app_anc_assist_is_runing()) {
        app_anc_assist_process(buf, len);
    }
    app_anc_assist_parser_app_mic_buf(buf, &len);
#endif

    if (mic_force_mute || bes_aud_bt->aud_hfp_mic_need_skip_frame() || bes_aud_bt->aud_hfp_need_mute())
    {
        memset(buf, 0, len);
    }

#if defined(SCO_DMA_SNAPSHOT)

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    int pingpang;

    //processing  ping pang flag
    if(buf==capture_buf_codecpcm)
    {
     pingpang=0;
    }
    else
    {
     pingpang=1;
    }

#ifndef PCM_PRIVATE_DATA_FLAG
    uint16_t *playback_dst=(uint16_t *)(playback_buf_btpcm+(pingpang)*playback_size_btpcm/2);
    uint16_t *playback_src=(uint16_t *)playback_buf_btpcm_cache;

    for(uint32_t  i =0; i<playback_size_btpcm/4; i++)
    {
        playback_dst[i]=playback_src[i];
    }
#endif
#ifdef TX_RX_PCM_MASK
    //processing btpcm.(It must be from CPU's copy )
    if(btdrv_is_pcm_mask_enable() == 1 && bt_sco_codec_is_msbc()) {
        uint32_t lock;
        uint32_t i;
        //must lock the interrupts when exchanging data.
        lock = int_lock();
        uint16_t *playback_src=(uint16_t *)(playback_buf_btpcm+(pingpang)*playback_size_btpcm/2);
        for( i =0; i<playback_size_btpcm_copy; i++)
        {
            playback_buf_btpcm_copy[i]=(uint8_t)(playback_src[i]>>8);
        }
        int_unlock(lock);
    }
#endif

#ifdef SPEECH_SIDETONE
#ifdef HW_SIDETONE_IIR_PROCESS
    if(sidetone_opened==0)
    {
        sidetone_set_gain_f32(1.0f,1.0f);
        sidetone_opened=1;
    }
#endif
#endif

    //TRACE_AUD_STREAM_I("pcm length:%d",len);

    //processing clock
    bt_sco_codec_sync_tuning();
#if defined(VPU_STREAM_SYNC_TUNING)
    bt_sco_i2s_sync_tuning();
#endif

    //processing mic
    uint8_t *capture_pcm_frame_p = capture_buf_codecpcm + pingpang * capture_size_codecpcm / 2;
    uint8_t *ref_pcm_frame_p = playback_buf_codecpcm + (pingpang^1) * playback_size_codecpcm / 2;

    uint8_t *dst = playback_buf_btpcm_cache;
    uint32_t packet_len = playback_size_btpcm/2;

#if defined(PCM_PRIVATE_DATA_FLAG)
    packet_len=packet_len-(packet_len/BTPCM_TOTAL_DATA_LENGTH)*BTPCM_PRIVATE_DATA_LENGTH;
#endif

    if (bt_sco_stream_ext_sco_capture)
    {
        len = bt_sco_stream_ext_sco_capture(capture_pcm_frame_p, len);
    }

    if (bt_sco_codec_is_cvsd()) {
        process_uplink_bt_voice_frames(capture_pcm_frame_p, len, ref_pcm_frame_p, playback_size_codecpcm / 2, dst, packet_len);
    } else {
        process_uplink_bt_voice_frames(capture_pcm_frame_p, len, ref_pcm_frame_p, playback_size_codecpcm / 2, dst, packet_len/2);
        adjust_btpcm_msbc_tx(dst, packet_len/2);
    }

#if defined(PCM_PRIVATE_DATA_FLAG)
    {
        uint8_t *playback_dst=playback_buf_btpcm+(pingpang)*playback_size_btpcm/2;
        uint8_t *playback_src=playback_buf_btpcm_cache;

        for (uint32_t i = 0; i < (playback_size_btpcm/2)/BTPCM_TOTAL_DATA_LENGTH; i++)
        {
            uint8_t *dst=playback_dst+i*BTPCM_TOTAL_DATA_LENGTH+BTPCM_PRIVATE_DATA_LENGTH-(BTPCM_TX_OFFSET_BYTES*2);
            uint8_t *src=playback_src+i*BTPCM_PUBLIC_DATA_LENGTH;
            memcpy(dst,src,BTPCM_PUBLIC_DATA_LENGTH);
        }
    }
#endif

#ifdef SCO_DUMP_BTPCM_DATA
    // TRACE(2, "[%s] len:%d", __func__, packet_len);
    for (uint32_t i=0; i<packet_len/120; i++) {
        DUMP16("%04x ", dst + 120 * i, 60);
        hal_sys_timer_delay_us(100);
    }
#endif

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][MIC] takes %d us",
        FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;

#else

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
    if(hal_cmu_get_audio_resample_status())
    {
        if (af_stream_buffer_error(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE)) {
            sco_dma_buf_err = true;
        }
        // The decoded playback data in the first irq is output to DAC after the second irq (PING-PONG buffer),
        // so it is aligned with the capture data after 2 playback irqs.
        if (sco_play_irq_cnt < SCO_PLAY_RESAMPLE_ALIGN_CNT) {
            // Skip processing
            return len;
        }
        app_capture_resample_run(sco_capture_resample, buf, len);
    }
    else
#endif
    {
        voicebtpcm_pcm_audio_data_come(buf, len);
    }

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][MIC] takes %d us",
        FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;
#endif
}

#ifdef _SCO_BTPCM_CHANNEL_

// btpcm:tx
static uint32_t bt_sco_btpcm_playback_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_trigger_checker_handler(TRIGGER_CHECKER_HFP_BTPCM_PLAYERBLACK);

#if defined(SCO_DMA_SNAPSHOT)
    return len;
#else

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    get_voicebtpcm_p2m_frame(buf, len);

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][SPK] takes %d us",
        FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;

#endif
}
//)

#if defined(AF_ADC_I2S_SYNC)
void codec_capture_i2s_enable(void)
{
    uint32_t lock;

    TRACE_AUD_STREAM_I("[SCO][IIS] Start...", __func__);

    lock = int_lock();
    hal_codec_capture_enable();
    hal_i2s_enable(HAL_I2S_ID_0);
    int_unlock(lock);

}
#endif

#ifdef PCM_PRIVATE_DATA_FLAG

uint8_t bt_sco_pri_data_get_head_pos(uint8_t *buf, uint32_t len, uint8_t offset, uint8_t frame_num)
{
    uint8_t head_pos = 127;
    uint8_t max_j = 0;
    if(offset==0 && frame_num > 1)
    {
        // 保证至少找到Buf里的一个offset
        max_j = 120;
    }
    else
    {
        max_j = 101;
    }

    for(uint8_t j=0; j<max_j; j++)
    {
        // 查找自定义的私有数据
        if(buf[j+offset]==0xff && buf[j+14+offset]==0xff && buf[j+16+offset]==0xff && buf[j+18+offset]==0xff)
        {
            head_pos=j;
        }
    }
    return head_pos;
}

void bt_sco_btpcm_get_pcm_priv_data(struct PCM_DATA_FLAG_T *pcm_data, uint8_t *buf, uint32_t len)
{
    uint8_t frame_num = len/120;
    for(uint8_t i=0; i<frame_num; i++)
    {
        uint8_t head_pos = 120*i;
        pcm_data[i].offset = 127;
        pcm_data[i].offset = bt_sco_pri_data_get_head_pos(buf, len, head_pos, frame_num);
        if(pcm_data[i].offset == 127)
        {
            TRACE(0,"sco_pri_data: found head offset failed!");
        }
        else
        {
            uint16_t head_offset = head_pos + pcm_data[i].offset;
            pcm_data[i].undef = buf[head_offset];
            pcm_data[i].bitcnt = (buf[head_offset+2]|(buf[head_offset+4]<<8))&0x3ff;
            pcm_data[i].softbit_flag = (buf[head_offset+4]>>5)&3;
            pcm_data[i].btclk = buf[head_offset+6]|(buf[head_offset+8]<<8)|(buf[head_offset+10]<<16)|(buf[head_offset+12]<<24);
            pcm_data[i].reserved = buf[head_offset+14]|(buf[head_offset+16]<<8)|(buf[head_offset+18]<<16)|(buf[head_offset+20]<<24);
            //clear private msg in buffer
            for(uint8_t j=0; j<PCM_PRIVATE_DATA_LENGTH; j++)
                buf[head_offset+2*j] = 0;
        }
    }
}
#endif
//( btpcm:rx-->codec:spk
// btpcm:rx

static uint32_t bt_sco_btpcm_capture_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_trigger_checker_handler(TRIGGER_CHECKER_HFP_BTPCM_CAPTURE);

#if defined(SCO_DMA_SNAPSHOT)
    uint32_t btclk = 0;
    uint16_t btcnt = 0;

    uint32_t mobile_master_clk;
    uint16_t mobile_master_cnt;

    bool  codec_stream_trig = false;
    uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t dma_base;
#if defined(LOW_DELAY_SCO)
    if(btpcm_int_counter>0)
    {
        btpcm_int_counter--;
        return len;
    }
#endif

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    if((is_codec_stream_started == false)&&(buf==capture_buf_btpcm))
    {
        if(!af_stream_buffer_error(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE))
        {
#if defined(MULTI_DMA_TC)
            adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
            dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
            if(adma_ch != HAL_DMA_CHAN_NONE)
            {
                bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
            }
#else
            bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
            bt_sco_mobile_clkcnt_get(btclk, btcnt,&mobile_master_clk, &mobile_master_cnt);
            hal_sys_timer_delay_us(1);
            if(!af_stream_buffer_error(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE))
            {
                codec_stream_trig = true;
            }
        }
    }

    if (codec_stream_trig) {
        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }
#if defined(VPU_STREAM_SYNC_TUNING)
        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_2, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_2, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_2, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }
#endif
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
        }

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }
#endif
        TRACE_AUD_STREAM_I("[SCO][BTPCMRX] buf:%p,capture_buf_btpcm:%p",buf,capture_buf_btpcm);

        // uint16_t *source=(uint16_t *)buf;
        // DUMP16("%02x,", source, MSBC_LEN);

        mobile_master_clk_offset_init=mobile_master_clk%BUF_BTCLK_NUM;
        last_mobile_master_clk = mobile_master_clk;
        bt_sco_trigger_codecpcm_start(mobile_master_clk,mobile_master_cnt);
        is_codec_stream_started = true;

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
        TRACE_AUD_STREAM_I("[SCO][BTPCMRX] btclk:%d,btcnt:%d,",mobile_master_clk,mobile_master_cnt);
#endif
    } else {
#if defined(SCO_DMA_SNAPSHOT_DEBUG)
#if defined(MULTI_DMA_TC)
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        bt_sco_mobile_clkcnt_get(btclk, btcnt,&mobile_master_clk, &mobile_master_cnt);
        TRACE_AUD_STREAM_I("[SCO][BTPCMRX]:btclk:%d,btcnt:%d,",mobile_master_clk,mobile_master_cnt);
#endif
    }

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][BTPCMRX] takes %d us",
            FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;

#else
#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    if(!amgr_is_bluetooth_sco_on()){
        TRACE_AUD_STREAM_E("[SCO][BTPCMRX] player exit!");
        memset(buf,0x0,len);
        return len;
    }

#if defined(TX_RX_PCM_MASK)
    TRACE_AUD_STREAM_I("[SCO][BTPCMRX] TX_RX_PCM_MASK");
    CQueue* Rx_esco_queue_temp = NULL;
    Rx_esco_queue_temp = get_rx_esco_queue_ptr();
    if(bt_sco_codec_is_msbc() && btdrv_is_pcm_mask_enable() ==1 )
    {
        memset(buf,0,len);
        int status = 0;
        len /= 2;
        uint8_t rx_data[len];
        status = DeCQueue(Rx_esco_queue_temp,rx_data,len);
        for(uint32_t i = 0; i<len; i++)
        {
            buf[2*i+1] = rx_data[i];
        }
        len*=2;
        if(status)
        {
            TRACE_AUD_STREAM_E("[SCO][BTPCMRX] Rx Dec Fail");
        }
    }
#endif

    if (is_codec_stream_started == false) {
        if (bt_sco_codec_is_cvsd())
            hal_sys_timer_delay_us(3000);

        TRACE_AUD_STREAM_I("[SCO][BTPCMRX] start codec %d", FAST_TICKS_TO_US(hal_fast_sys_timer_get()));
#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_start(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif

#if defined(SPEECH_BONE_SENSOR)
#if defined(AF_ADC_I2S_SYNC)
        hal_i2s_enable_delay(HAL_I2S_ID_0);
        hal_codec_capture_enable_delay();
#endif
        speech_bone_sensor_start();
#endif

#if defined(AF_ADC_I2S_SYNC)
        codec_capture_i2s_enable();
#endif
        is_codec_stream_started = true;

        return len;
    }
    store_voicebtpcm_m2p_buffer(buf, len);

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][BTPCMRX] takes %d us",
            FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;
#endif
}
#endif

#if defined(__BT_ANC__)&&(!defined(SCO_DMA_SNAPSHOT))
static void bt_anc_sco_down_sample_16bits(int16_t *dst, int16_t *src, uint32_t dst_cnt)
{
    for (uint32_t i = 0; i < dst_cnt; i++) {
        dst[i] = src[i * bt_sco_upsampling_ratio * sco_play_chan_num];
    }
}
#endif

static void bt_sco_codec_playback_data_post_handler(uint8_t *buf, uint32_t len, void *cfg)
{
    POSSIBLY_UNUSED struct AF_STREAM_CONFIG_T *config = (struct AF_STREAM_CONFIG_T *)cfg;
#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
    uint8_t device_id = bes_aud_bt->aud_get_curr_sco_device();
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
}

#if defined(HIGH_EFFICIENCY_TX_PWR_CTRL)
void bt_sco_reset_tx_gain_mode(bool sco_on)
{
    isScoStreamingSwitchedToLowPowerTxGain = true;

    app_bt_reset_rssi_collector();

    if(sco_on)
    {
        //sco on set to low power mode
        bt_drv_rf_high_efficency_tx_pwr_ctrl(true, true);
    }
    else
    {
        //sco off set to default value
        bt_drv_rf_high_efficency_tx_pwr_ctrl(false, true);
    }
}

void bt_sco_tx_gain_mode_ajdustment_handler(void)
{
    struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(bes_aud_bt->aud_get_curr_sco_device());

    if (!curr_device)
        return;

    rx_agc_t mobile_agc;
    bool ret = bt_drv_reg_op_read_rssi_in_dbm(curr_device->acl_conn_hdl, &mobile_agc);
    if (ret)
    {
        int32_t average_rssi = app_bt_tx_rssi_analyzer(mobile_agc.rssi);
        //TRACE(0, "S:    %d  db:  %d  db", average_rssi, mobile_agc.rssi);
        if ((average_rssi < APP_SCO_LOWER_RSSI_THRESHOLD) && isScoStreamingSwitchedToLowPowerTxGain)
        {
            TRACE(0, "switch to normal mode tx gain as rssi is %d", average_rssi);
            isScoStreamingSwitchedToLowPowerTxGain = false;

            bt_drv_rf_high_efficency_tx_pwr_ctrl(false, false);
        }
        else if ((average_rssi >= APP_SCO_UPPER_RSSI_THRESHOLD) && !isScoStreamingSwitchedToLowPowerTxGain)
        {
            TRACE(0, "switch to low power mode tx gain as rssi is %d", average_rssi);
            isScoStreamingSwitchedToLowPowerTxGain = true;

            bt_drv_rf_high_efficency_tx_pwr_ctrl(true, true);
        }
    }
}
#endif

static uint32_t bt_sco_codec_playback_data(uint8_t *buf, uint32_t len)
{
    app_bt_stream_trigger_checker_handler(TRIGGER_CHECKER_HFP_AUDPCM_PLAYERBLACK);

    if(sco_switch_trigger_check && sco_switch_trigger_check() == true)
    {
        TRACE(1,"%s switch ok",__func__);
    }
    if (!bt_is_playback_triggered())
    {
        bt_set_playback_triggered(true);
    }

#if defined(SCO_DMA_SNAPSHOT)
    //processing  ping pang flag
    int pingpang;

    if(buf==playback_buf_codecpcm)
    {
        pingpang=0;
    }
    else
    {
        pingpang=1;
    }
#ifdef TX_RX_PCM_MASK
    //processing btpcm.(It must be from CPU's copy )
    if(btdrv_is_pcm_mask_enable()==1&&bt_sco_codec_is_msbc())
    {
        uint32_t lock;
        uint32_t i;
        //must lock the interrupts when exchanging data.
        lock = int_lock();
        uint16_t *capture_dst=(uint16_t *)(capture_buf_btpcm + pingpang * capture_size_btpcm / 2);

        for( i =0; i<capture_size_btpcm/4; i++)
        {
            capture_dst[i]=(uint16_t)capture_buf_btpcm_copy[i]<<8;
        }
        int_unlock(lock);
    }
#endif

#if defined(HIGH_EFFICIENCY_TX_PWR_CTRL)
    bt_sco_tx_gain_mode_ajdustment_handler();
#endif

    //processing spk
    uint8_t *playbakce_pcm_frame_p = playback_buf_codecpcm + pingpang * playback_size_codecpcm / 2;
    uint8_t *source = capture_buf_btpcm + pingpang * capture_size_btpcm / 2;
    uint32_t source_len=playback_size_btpcm / 2;

    plc_monitor_dump_data(source, source_len);

#ifdef SCO_DUMP_BTPCM_DATA
    // TRACE(2, "[%s] len:%d", __func__, source_len);
    for (uint32_t i=0; i<source_len/120; i++) {
        DUMP16("%04x,", source + 120 * i, 60);
        hal_sys_timer_delay_us(100);
    }
#endif

#if defined(PCM_PRIVATE_DATA_FLAG)
    {
        uint32_t i;
        for (i = 0; i < source_len/BTPCM_TOTAL_DATA_LENGTH; i++)
        {
            uint8_t *dst=source+i*BTPCM_PUBLIC_DATA_LENGTH;
            uint8_t *src=source+i*BTPCM_TOTAL_DATA_LENGTH+BTPCM_PRIVATE_DATA_LENGTH;
            memmove(dst,src,BTPCM_PUBLIC_DATA_LENGTH);
        }
        source_len=source_len-BTPCM_PRIVATE_DATA_LENGTH*i;
    }
#endif

    if(sco_btpcm_mute_flag == 1 || sco_disconnect_mute_flag == 1) {
        for(uint32_t i =0; i < source_len; i++) {
            source[i]=MUTE_PATTERN;
        }
        TRACE_AUD_STREAM_I("[SCO][SPK]mute....................");
    } else {
        sco_btpcm_mute_flag=1;
    }

    if (bt_sco_codec_is_cvsd() == false) {
        uint16_t *source_u16 = (uint16_t *)source;
        for (uint32_t i = 0; i < source_len/2; i++) {
            source[i] = (source_u16[i] >> 8);
        }
        source_len >>= 1;
    }
/*Processing time is too long, affecting the interrupt processing of btpcm*/
#if !defined (FPGA)
    process_downlink_bt_voice_frames(source, source_len, playbakce_pcm_frame_p,
                                    playback_size_codecpcm / sco_play_chan_num / 2);
#endif

    if (bt_sco_stream_ext_sco_playback)
    {
        bt_sco_stream_ext_sco_playback(playbakce_pcm_frame_p, playback_size_codecpcm / sco_play_chan_num / 2);
        return len;
    }

    if (sco_play_chan_num == AUD_CHANNEL_NUM_2) {
        // Convert mono data to stereo data
#if defined(SPEECH_RX_24BIT)
        app_bt_stream_copy_track_one_to_two_24bits((int32_t *)playbakce_pcm_frame_p,
                                (int32_t *)playbakce_pcm_frame_p,
                                playback_size_codecpcm / 2 / sco_play_chan_num / sizeof(int32_t));
#else
        app_bt_stream_copy_track_one_to_two_16bits((int16_t *)playbakce_pcm_frame_p,
                                (int16_t *)playbakce_pcm_frame_p,
                                playback_size_codecpcm / 2 / sco_play_chan_num / sizeof(int16_t));
#endif
    }
    return len;
#else
#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif

    uint8_t *dec_buf;
    uint32_t mono_len;

#if defined(SPEECH_RX_24BIT)
    len /= 2;
#endif

#ifdef __BT_ANC__
    mono_len = len / sco_play_chan_num / bt_sco_upsampling_ratio;
    dec_buf = bt_anc_sco_dec_buf;
#else
    mono_len = len / sco_play_chan_num;
    dec_buf = buf;
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
    if(hal_cmu_get_audio_resample_status())
    {
        if (sco_play_irq_cnt < SCO_PLAY_RESAMPLE_ALIGN_CNT) {
            sco_play_irq_cnt++;
        }
        if (sco_dma_buf_err || af_stream_buffer_error(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK)) {
            sco_dma_buf_err = false;
            sco_play_irq_cnt = 0;
            app_resample_reset(sco_playback_resample);
            app_resample_reset(sco_capture_resample);
            voicebtpcm_pcm_echo_buf_queue_reset();
            TRACE_AUD_STREAM_I("[SCO][SPK]: DMA buffer error: reset resample");
        }
        app_playback_resample_run(sco_playback_resample, dec_buf, mono_len);
    }
    else
#endif
    {
#ifdef __BT_ANC__
        bt_anc_sco_down_sample_16bits((int16_t *)dec_buf, (int16_t *)buf, mono_len / 2);
#else
        if (sco_play_chan_num == AUD_CHANNEL_NUM_2) {
            // Convert stereo data to mono data (to save into echo_buf)
            app_bt_stream_copy_track_two_to_one_16bits((int16_t *)dec_buf, (int16_t *)buf, mono_len / 2);
        }
#endif
        voicebtpcm_pcm_audio_more_data(dec_buf, mono_len);
    }

#ifdef __BT_ANC__
    voicebtpcm_pcm_resample((int16_t *)dec_buf, mono_len / 2, (int16_t *)buf);
#endif

#if defined(SPEECH_RX_24BIT)
    len <<= 1;
#endif

    if (sco_play_chan_num == AUD_CHANNEL_NUM_2) {
        // Convert mono data to stereo data
#if defined(SPEECH_RX_24BIT)
        app_bt_stream_copy_track_one_to_two_24bits((int32_t *)buf, (int32_t *)buf, len / 2 / sizeof(int32_t));
#else
        app_bt_stream_copy_track_one_to_two_16bits((int16_t *)buf, (int16_t *)buf, len / 2 / sizeof(int16_t));
#endif
    }

    if (spk_force_mute)
    {
        memset(buf, 0, len);
    }

#if defined(BT_SCO_HANDLER_PROFILE)
    uint32_t end_ticks = hal_fast_sys_timer_get();
    TRACE_AUD_STREAM_I("[SCO][SPK] takes %d us",
        FAST_TICKS_TO_US(end_ticks - start_ticks));
#endif

    return len;
#endif
}

int bt_sco_player_forcemute(bool mic_mute, bool spk_mute)
{
    mic_force_mute = mic_mute;
    spk_force_mute = spk_mute;
    return 0;
}

int bt_sco_player_get_codetype(void)
{
    if (app_bt_stream_gPlayer_get() & APP_BT_STREAM_HFP_PCM)
    {
        // NOTE: Be careful of this function during sco multi-ponit
        return app_audio_manager_get_scocodecid();
    }
    else
    {
        return 0;
    }
}

#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
static uint32_t audio_mc_data_playback_sco(uint8_t *buf, uint32_t mc_len_bytes)
{
  // uint32_t begin_time;
   //uint32_t end_time;
  // begin_time = hal_sys_timer_get();
  // TRACE_AUD_STREAM_I("phone cancel: %d",begin_time);

   float left_gain;
   float right_gain;
   int32_t playback_len_bytes,mc_len_bytes_8;
   int32_t i,j,k;
   int delay_sample;

   mc_len_bytes_8=mc_len_bytes/8;

   hal_codec_get_dac_gain(&left_gain,&right_gain);

   TRACE_AUD_STREAM_I("[SCO][SPK][MC] playback_samplerate_ratio:  %d,ch:%d,sample_size:%d.",playback_samplerate_ratio_bt,playback_ch_num_bt,sample_size_play_bt);
   TRACE_AUD_STREAM_I("[SCO][SPK][MC] len:  %d",mc_len_bytes);

  // TRACE_AUD_STREAM_I("left_gain:  %d",(int)(left_gain*(1<<12)));
  // TRACE_AUD_STREAM_I("right_gain: %d",(int)(right_gain*(1<<12)));

   playback_len_bytes=mc_len_bytes/playback_samplerate_ratio_bt;

    if (sample_size_play_bt == AUD_BITS_16)
    {
        int16_t *sour_p=(int16_t *)(playback_buf_bt+playback_size_bt/2);
        int16_t *mid_p=(int16_t *)(buf);
        int16_t *mid_p_8=(int16_t *)(buf+mc_len_bytes-mc_len_bytes_8);
        int16_t *dest_p=(int16_t *)buf;

        if(buf == playback_buf_mc)
        {
            sour_p=(int16_t *)playback_buf_bt;
        }

        if(playback_ch_num_bt==AUD_CHANNEL_NUM_2)
        {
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

            if(playback_samplerate_ratio_bt<=8)
            {
                for(i=0,j=0;i<playback_len_bytes/2;i=i+2*(8/playback_samplerate_ratio_bt))
                {
                    mid_p_8[j++]=mid_p[i];
                    mid_p_8[j++]=mid_p[i+1];
                }
            }
            else
            {
                for(i=0,j=0;i<playback_len_bytes/2;i=i+2)
                {
                    for(k=0;k<playback_samplerate_ratio_bt/8;k++)
                    {
                        mid_p_8[j++]=mid_p[i];
                        mid_p_8[j++]=mid_p[i+1];
                    }
                }
            }

            anc_mc_run_stereo((uint8_t *)mid_p_8,mc_len_bytes_8,left_gain,right_gain,AUD_BITS_16);

            for(i=0,j=0;i<(mc_len_bytes_8)/2;i=i+2)
            {
                for(k=0;k<8;k++)
                {
                    dest_p[j++]=mid_p_8[i];
                    dest_p[j++]=mid_p_8[i+1];
                }
            }

        }
        else if(playback_ch_num_bt==AUD_CHANNEL_NUM_1)
        {
            delay_sample=DELAY_SAMPLE_MC/2;

            for(i=0,j=0;i<delay_sample;i=i+1)
            {
                mid_p[j++]=delay_buf_bt[i];
            }

            for(i=0;i<playback_len_bytes/2-delay_sample;i=i+1)
            {
                mid_p[j++]=sour_p[i];
            }

            for(j=0;i<playback_len_bytes/2;i=i+1)
            {
                delay_buf_bt[j++]=sour_p[i];
            }

            if(playback_samplerate_ratio_bt<=8)
            {
                for(i=0,j=0;i<playback_len_bytes/2;i=i+1*(8/playback_samplerate_ratio_bt))
                {
                    mid_p_8[j++]=mid_p[i];
                }
            }
            else
            {
                for(i=0,j=0;i<playback_len_bytes/2;i=i+1)
                {
                    for(k=0;k<playback_samplerate_ratio_bt/8;k++)
                    {
                        mid_p_8[j++]=mid_p[i];
                    }
                }
            }

            anc_mc_run_mono((uint8_t *)mid_p_8,mc_len_bytes_8,left_gain,AUD_BITS_16);

            for(i=0,j=0;i<(mc_len_bytes_8)/2;i=i+1)
            {
                for(k=0;k<8;k++)
                {
                    dest_p[j++]=mid_p_8[i];
                }
            }
        }

    }
    else if (sample_size_play_bt == AUD_BITS_24)
    {
        int32_t *sour_p=(int32_t *)(playback_buf_bt+playback_size_bt/2);
        int32_t *mid_p=(int32_t *)(buf);
        int32_t *mid_p_8=(int32_t *)(buf+mc_len_bytes-mc_len_bytes_8);
        int32_t *dest_p=(int32_t *)buf;

        if(buf == playback_buf_mc)
        {
            sour_p=(int32_t *)playback_buf_bt;
        }

        if(playback_ch_num_bt==AUD_CHANNEL_NUM_2)
        {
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

            if(playback_samplerate_ratio_bt<=8)
            {
                for(i=0,j=0;i<playback_len_bytes/4;i=i+2*(8/playback_samplerate_ratio_bt))
                {
                    mid_p_8[j++]=mid_p[i];
                    mid_p_8[j++]=mid_p[i+1];
                }
            }
            else
            {
                for(i=0,j=0;i<playback_len_bytes/4;i=i+2)
                {
                    for(k=0;k<playback_samplerate_ratio_bt/8;k++)
                    {
                        mid_p_8[j++]=mid_p[i];
                        mid_p_8[j++]=mid_p[i+1];
                    }
                }
            }

            anc_mc_run_stereo((uint8_t *)mid_p_8,mc_len_bytes_8,left_gain,right_gain,AUD_BITS_24);

            for(i=0,j=0;i<(mc_len_bytes_8)/4;i=i+2)
            {
                for(k=0;k<8;k++)
                {
                    dest_p[j++]=mid_p_8[i];
                    dest_p[j++]=mid_p_8[i+1];
                }
            }

        }
        else if(playback_ch_num_bt==AUD_CHANNEL_NUM_1)
        {
            delay_sample=DELAY_SAMPLE_MC/2;

            for(i=0,j=0;i<delay_sample;i=i+1)
            {
                mid_p[j++]=delay_buf_bt[i];
            }

            for(i=0;i<playback_len_bytes/4-delay_sample;i=i+1)
            {
                mid_p[j++]=sour_p[i];
            }

            for(j=0;i<playback_len_bytes/4;i=i+1)
            {
                delay_buf_bt[j++]=sour_p[i];
            }

            if(playback_samplerate_ratio_bt<=8)
            {
                for(i=0,j=0;i<playback_len_bytes/4;i=i+1*(8/playback_samplerate_ratio_bt))
                {
                    mid_p_8[j++]=mid_p[i];
                }
            }
            else
            {
                for(i=0,j=0;i<playback_len_bytes/4;i=i+1)
                {
                    for(k=0;k<playback_samplerate_ratio_bt/8;k++)
                    {
                        mid_p_8[j++]=mid_p[i];
                    }
                }
            }

            anc_mc_run_mono((uint8_t *)mid_p_8,mc_len_bytes_8,left_gain,AUD_BITS_24);

            for(i=0,j=0;i<(mc_len_bytes_8)/4;i=i+1)
            {
                for(k=0;k<8;k++)
                {
                    dest_p[j++]=mid_p_8[i];
                }
            }
        }

    }

  //  end_time = hal_sys_timer_get();

 //   TRACE_AUD_STREAM_I("[SCO][SPK][MC]:run time: %d", end_time-begin_time);

    return 0;
}
#endif

int speech_get_frame_size(int fs, int ch, int ms)
{
    return (fs / 1000 * ch * ms) / LOW_DELAY_RATIO;
}

int speech_get_codecpcm_buf_len(int fs, int ch, int ms)
{
    return speech_get_frame_size(fs, ch, ms) * 2 * 2;
}

static int speech_get_btpcm_buf_len(hfp_sco_codec_t sco_codec, int fs,int ms)
{
    //RAW size per ms(Bytes).
    int buf_len=(fs/1000)*ms*2;

    //after encoding.
    switch(sco_codec) {
    case BT_HFP_SCO_CODEC_CVSD:
        buf_len=buf_len/2;
        break;
    case BT_HFP_SCO_CODEC_MSBC:
        buf_len=buf_len/4;
        break;
    case BT_HFP_SCO_CODEC_LC3_SWB:
        buf_len=buf_len/8;
        break;
    default:
        ASSERT(0, "sco codec is not correct!");
        break;
    }

    //after BES platform.
    buf_len=buf_len*2;

    //add private data.
#if defined(PCM_PRIVATE_DATA_FLAG)
    buf_len=buf_len+BTPCM_PRIVATE_DATA_LENGTH*((int)(ms/7.5f));
#endif

    //after pingpang, if low delay. we will use half buffer(should be 7.5ms);
    buf_len=buf_len * 2 / LOW_DELAY_RATIO;


    TRACE_AUD_STREAM_I("speech_get_btpcm_buf_len:%d", buf_len);

    return buf_len;
}



static enum AUD_SAMPRATE_T speech_sco_get_sample_rate(void)
{
    enum AUD_SAMPRATE_T sample_rate;

    auto codec_get_type = bt_sco_codec_get_type();
    if (codec_get_type == BT_HFP_SCO_CODEC_CVSD) {
        sample_rate = AUD_SAMPRATE_8000;
    } else if(codec_get_type == BT_HFP_SCO_CODEC_LC3_SWB){
        sample_rate = AUD_SAMPRATE_32000;
    } else{
        sample_rate = AUD_SAMPRATE_16000;
    }

    return sample_rate;
}

static POSSIBLY_UNUSED enum AUD_SAMPRATE_T speech_vqe_get_sample_rate(void)
{
    enum AUD_SAMPRATE_T sample_rate;

#if defined(SPEECH_VQE_FIXED_SAMPLE_RATE)
    sample_rate = (enum AUD_SAMPRATE_T)SPEECH_VQE_FIXED_SAMPLE_RATE;
#else
    auto codec_get_type = bt_sco_codec_get_type();
    if (codec_get_type == BT_HFP_SCO_CODEC_CVSD) {
        sample_rate = AUD_SAMPRATE_8000;
    } else if(codec_get_type == BT_HFP_SCO_CODEC_LC3_SWB) {
        sample_rate = AUD_SAMPRATE_32000;
    } else {
        sample_rate = AUD_SAMPRATE_16000;
    }
#endif

    return sample_rate;
}

enum AUD_SAMPRATE_T speech_codec_get_sample_rate(void)
{
    enum AUD_SAMPRATE_T sample_rate;

#if defined(SPEECH_CODEC_FIXED_SAMPLE_RATE)
    sample_rate = (enum AUD_SAMPRATE_T)SPEECH_CODEC_FIXED_SAMPLE_RATE;
#else
    if (bt_sco_codec_is_cvsd()) {
        sample_rate = AUD_SAMPRATE_8000;
    } else if(bt_sco_codec_is_lc3()) {
        sample_rate = AUD_SAMPRATE_32000;
    } else {
        sample_rate = AUD_SAMPRATE_16000;
    }
#endif

    return sample_rate;
}

#if defined(AF_ADC_I2S_SYNC)
void bt_sco_bt_trigger_callback(void)
{
    TRACE_AUD_STREAM_I("[SCO][IIS] Start...", __func__);

    hal_i2s_enable(HAL_I2S_ID_0);
}
#endif

static enum APP_SYSFREQ_FREQ_T sco_player_reselect_freq(enum APP_SYSFREQ_FREQ_T old_freq)
{
    enum APP_SYSFREQ_FREQ_T freq = old_freq;

    if (BT_HFP_SCO_CODEC_LC3_SWB == bt_sco_codec_get_type()) {
        freq = APP_SYSFREQ_208M;
    } else if (freq < APP_SYSFREQ_104M) {
        freq = APP_SYSFREQ_104M;
    }

#if defined(IBRT)
    if (bt_adapter_count_streaming_a2dp() > 1) {
        if (freq < APP_SYSFREQ_78M) {
            freq = APP_SYSFREQ_78M;
        }
    }
#endif

#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
    if (freq < APP_SYSFREQ_208M) {
        freq = APP_SYSFREQ_208M;
    }
#endif

#if defined(SPEECH_TX_2MIC_NS4) || defined(SPEECH_TX_2MIC_NS10) || defined(SPEECH_TX_2MIC_NS11) || defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_3MIC_NS2) || defined(SPEECH_TX_4MIC_NS)
    if (freq < APP_SYSFREQ_208M) {
        freq = APP_SYSFREQ_208M;
    }
#endif

    return freq;
}

int bt_sco_stream_switch(bool on, enum APP_SYSFREQ_FREQ_T freq)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    static bool isRun =  false;
    uint8_t * bt_audio_buff = NULL;
    enum AUD_SAMPRATE_T sample_rate;
    uint8_t POSSIBLY_UNUSED adma_ch = HAL_DMA_CHAN_NONE;
    uint32_t POSSIBLY_UNUSED dma_base;

    TRACE_AUD_STREAM_I("[SCO_PLAYER] work:%d op:%d freq:%d", isRun, on, freq);

    if(bes_bt_me_count_link(BT_COUNT_CONNECTED_SCO) < 2)
    {
        bt_sco_stream_switch_trigger_deinit();
    }

    if (isRun==on)
        return 0;

    if (on)
    {
        bt_set_playback_triggered(false);
        af_set_irq_notification(bt_sco_irq_notification);

        bt_sco_codec_store();
#if !defined(BT_HFP_AG_ROLE) && !defined(HFP_AG_SCO_AUTO_CONN)
        bt_sco_set_record_mode(bes_bt_hfp_curr_voice_rec_active());
#endif
        amgr_set_bt_sco_ringtone_mode(!(bes_bt_hfp_has_call_active()));

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        audio_prompt_stop_playing();
#endif

#if defined(__IAG_BLE_INCLUDE__)
        bes_ble_gap_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_SCO,
                                       USER_ALL,
                                       BLE_ADVERTISING_INTERVAL);
#endif
#ifdef TX_RX_PCM_MASK
        if (btdrv_is_pcm_mask_enable() ==1 && bt_sco_codec_is_msbc())
        {
            bt_drv_reg_op_pcm_set(1);
            TRACE_AUD_STREAM_I("[SCO_PLAYER] PCM MASK");
        }
#endif

#if defined(PCM_FAST_MODE)
        btdrv_open_pcm_fast_mode_enable();
#ifdef PCM_PRIVATE_DATA_FLAG
        bt_drv_reg_op_set_pcm_flag();
#endif
#endif

#ifdef __THIRDPARTY
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_STOP, 0);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_MIC_OPEN, 0);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO3,THIRDPARTY_STOP, 0);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_KWS,THIRDPARTY_CALL_START, 0);
#ifdef __BIXBY_VOICE__
        //TODO: use the thirdparty generic interface.
        app_bixby_on_suspend_handle();
#endif
#endif

        af_set_priority(AF_USER_SCO, osPriorityHigh);
        bt_media_volume_ptr_update_by_mediatype(BT_STREAM_VOICE);
        stream_local_volume = app_bt_stream_volume_get_ptr()->hfp_vol;
        app_audio_manager_sco_status_checker();

        freq = sco_player_reselect_freq(freq);
        app_sysfreq_req(APP_SYSFREQ_USER_BT_SCO, freq);

#if defined(ENABLE_CALCU_CPU_FREQ_LOG)
        TRACE_AUD_STREAM_I("[SCO_PLAYER] sysfreq calc[%d]: %d\n", freq, hal_sys_timer_calc_cpu_freq(5, 0));
#endif

#if !defined(FPGA) || defined(FPGA_BUILD_IN_FLASH)
#if !defined(NO_OVERLAY)
        app_overlay_select(APP_OVERLAY_HFP);
#endif
#endif

#if defined(SPEECH_ALGO_DSP)
        bt_sco_chain_mcpp_enable(true);
        bt_sco_chain_mcpp_pre_open();
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
        speech_algo_dsp_test_init();
#endif
        sample_rate = speech_codec_get_sample_rate();

#if !defined(SCO_DMA_SNAPSHOT)
        int aec_frame_len = speech_get_frame_size(sample_rate, 1, SPEECH_SCO_FRAME_MS);
        speech_tx_aec_set_frame_len(aec_frame_len);
#endif

        bt_sco_player_forcemute(false, false);

        amgr_set_bluetooth_sco_on(1);

        app_audio_mempool_init();

#ifndef _SCO_BTPCM_CHANNEL_
        memset(&hf_sendbuff_ctrl, 0, sizeof(hf_sendbuff_ctrl));
#endif

        sco_cap_chan_num = (enum AUD_CHANNEL_NUM_T)SPEECH_CODEC_CAPTURE_CHANNEL_NUM;

#if defined(FPGA) || defined(CAPTURE_USE_I2S)
        sco_cap_chan_num = AUD_CHANNEL_NUM_2;
#endif

#if defined(SPEECH_TX_AEC_CODEC_REF)
        sco_cap_chan_num = (enum AUD_CHANNEL_NUM_T)(sco_cap_chan_num + 1);
#endif

        uint32_t sco_algo_chan_num = sco_cap_chan_num;

#if defined(ANC_NOISE_TRACKER)
        sco_cap_chan_num = (enum AUD_CHANNEL_NUM_T)(sco_cap_chan_num + ANC_NOISE_TRACKER_CHANNEL_NUM);
#endif

#ifdef PLAYBACK_USE_I2S
        hal_cmu_audio_resample_disable();
#endif

#if defined(CODEC_DAC_MULTI_VOLUME_TABLE)
        hal_codec_set_dac_volume_table(codec_dac_hfp_vol, ARRAY_SIZE(codec_dac_hfp_vol));
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));

#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
        app_voice_assist_fir_lms_enable_fir(false);
        app_voice_assist_fir_lms_destroy_fir_state();
#endif

#if (VOICE_ASSIST_USE_ADCX == 1)
        app_anc_assist_set_app_capture_info(sample_rate * SPEECH_SCO_FRAME_MS / 1000, sample_rate);
#endif

#if defined(ANC_ASSIST_ENABLED)
        app_anc_assist_set_mode(ANC_ASSIST_MODE_PHONE_CALL);
#endif
        // codec:mic
#if (VOICE_ASSIST_USE_ADCX == 1)
        stream_cfg.channel_map  = (enum AUD_CHANNEL_MAP_T)app_anc_assist_get_mic_ch_map(AUD_INPUT_PATH_MAINMIC);
        sco_cap_chan_num        = (enum AUD_CHANNEL_NUM_T)app_anc_assist_get_mic_ch_num(AUD_INPUT_PATH_MAINMIC);
#endif

// Call after ANC_ASSIST switch mode, because ANC_ASSIST perhaps open I2S.
#if defined(SPEECH_BONE_SENSOR) && defined(VPU_CFG_ON_SENSOR_HUB)
        speech_bone_sensor_open(16000, 240 / LOW_DELAY_RATIO);
#endif

        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.channel_num = sco_cap_chan_num;
        stream_cfg.data_size = speech_get_codecpcm_buf_len(sample_rate, stream_cfg.channel_num, SPEECH_SCO_FRAME_MS);

#if defined(__AUDIO_RESAMPLE__) && defined(NO_SCO_RESAMPLE)
        // When __AUDIO_RESAMPLE__ is defined,
        // resample is off by default on best1000, and on by default on other platforms
#ifndef CHIP_BEST1000
        hal_cmu_audio_resample_disable();
#endif
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
        if (sample_rate == AUD_SAMPRATE_8000)
        {
            stream_cfg.sample_rate = AUD_SAMPRATE_8463;
        }
        else if (sample_rate == AUD_SAMPRATE_16000)
        {
            stream_cfg.sample_rate = AUD_SAMPRATE_16927;
        }
#ifdef RESAMPLE_ANY_SAMPLE_RATE
        sco_capture_resample = app_capture_resample_any_open( stream_cfg.channel_num,
                            bt_sco_capture_resample_iter, stream_cfg.data_size / 2,
                            (float)CODEC_FREQ_26M / CODEC_FREQ_24P576M);
#else
        sco_capture_resample = app_capture_resample_open(sample_rate, stream_cfg.channel_num,
                            bt_sco_capture_resample_iter, stream_cfg.data_size / 2);
#endif
        uint32_t mono_cap_samp_cnt = stream_cfg.data_size / 2 / 2 / stream_cfg.channel_num;
        uint32_t cap_irq_cnt_per_frm = ((mono_cap_samp_cnt * stream_cfg.sample_rate + (sample_rate - 1)) / sample_rate +
            (aec_frame_len - 1)) / aec_frame_len;
        if (cap_irq_cnt_per_frm == 0) {
            cap_irq_cnt_per_frm = 1;
        }
#else
        stream_cfg.sample_rate = sample_rate;
#endif

#if defined(SPEECH_TX_24BIT)
        stream_cfg.bits = AUD_BITS_24;
        stream_cfg.data_size *= 2;
#else
        stream_cfg.bits = AUD_BITS_16;
#endif
        stream_cfg.vol = stream_local_volume;

#ifdef CAPTURE_USE_I2S
        stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
#else
#ifdef FPGA
        stream_cfg.device = AUD_STREAM_USE_EXT_CODEC;
#else
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
#endif
#endif
        stream_cfg.handler = bt_sco_codec_capture_data;
        app_audio_mempool_get_buff(&bt_audio_buff, stream_cfg.data_size);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);

#if defined(SCO_DMA_SNAPSHOT)
        capture_buf_codecpcm=stream_cfg.data_ptr;
        capture_size_codecpcm=stream_cfg.data_size;
#endif

        TRACE_AUD_STREAM_I("[SCO_PLAYER] Capture: sample_rate: %d, data_size: %d, chan_num: %d",
                        stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);

        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);

#if defined(HW_DC_FILTER_WITH_IIR)
        hw_filter_codec_iir_st = hw_filter_codec_iir_create(stream_cfg.sample_rate,
                                stream_cfg.channel_num, stream_cfg.bits, &adc_iir_cfg);
#endif
        // codec:spk
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)0;
#if defined(CHIP_BEST1000)
        sco_play_chan_num = AUD_CHANNEL_NUM_2;
#else
#ifdef PLAYBACK_USE_I2S
        sco_play_chan_num = AUD_CHANNEL_NUM_2;
#else
        sco_play_chan_num = AUD_CHANNEL_NUM_1;
#endif
#endif

        stream_cfg.channel_num = sco_play_chan_num;
        // stream_cfg.data_size = BT_AUDIO_SCO_BUFF_SIZE * stream_cfg.channel_num;
        stream_cfg.data_size = speech_get_codecpcm_buf_len(sample_rate, sco_play_chan_num, SPEECH_SCO_FRAME_MS);
#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
        if (sample_rate == AUD_SAMPRATE_8000)
        {
            stream_cfg.sample_rate = AUD_SAMPRATE_8463;
        }
        else if (sample_rate == AUD_SAMPRATE_16000)
        {
            stream_cfg.sample_rate = AUD_SAMPRATE_16927;
        }
#ifdef RESAMPLE_ANY_SAMPLE_RATE
        sco_playback_resample = app_playback_resample_any_open( AUD_CHANNEL_NUM_1,
                            bt_sco_playback_resample_iter, stream_cfg.data_size / stream_cfg.channel_num / 2,
                            (float)CODEC_FREQ_24P576M / CODEC_FREQ_26M);
#else
        sco_playback_resample = app_playback_resample_open(sample_rate, AUD_CHANNEL_NUM_1,
                            bt_sco_playback_resample_iter, stream_cfg.data_size / stream_cfg.channel_num / 2);
#endif
        sco_play_irq_cnt = 0;
        sco_dma_buf_err = false;

        uint32_t mono_play_samp_cnt = stream_cfg.data_size / 2 / 2 / stream_cfg.channel_num;
        uint32_t play_irq_cnt_per_frm = ((mono_play_samp_cnt * stream_cfg.sample_rate + (sample_rate - 1)) / sample_rate +
            (aec_frame_len - 1)) / aec_frame_len;
        if (play_irq_cnt_per_frm == 0) {
            play_irq_cnt_per_frm = 1;
        }
        uint32_t play_samp_cnt_per_frm = mono_play_samp_cnt * play_irq_cnt_per_frm;
        uint32_t cap_samp_cnt_per_frm = mono_cap_samp_cnt * cap_irq_cnt_per_frm;
        uint32_t max_samp_cnt_per_frm = (play_samp_cnt_per_frm >= cap_samp_cnt_per_frm) ? play_samp_cnt_per_frm : cap_samp_cnt_per_frm;
        uint32_t echo_q_samp_cnt = (((max_samp_cnt_per_frm + mono_play_samp_cnt * SCO_PLAY_RESAMPLE_ALIGN_CNT) *
            // convert to 8K/16K sample cnt
             sample_rate +(stream_cfg.sample_rate - 1)) / stream_cfg.sample_rate +
            // aligned with aec_frame_len
            (aec_frame_len - 1)) / aec_frame_len * aec_frame_len;
        if (echo_q_samp_cnt == 0) {
            echo_q_samp_cnt = aec_frame_len;
        }
        voicebtpcm_pcm_echo_buf_queue_init(echo_q_samp_cnt * 2);
#else
        stream_cfg.sample_rate = speech_sco_get_sample_rate();
        stream_cfg.data_size = speech_get_codecpcm_buf_len(stream_cfg.sample_rate, sco_play_chan_num, SPEECH_SCO_FRAME_MS);
#endif

        if (bt_sco_stream_ext_sco_capture)
        {
            stream_cfg.sample_rate = speech_codec_get_sample_rate();
            stream_cfg.data_size = speech_get_codecpcm_buf_len(stream_cfg.sample_rate, sco_play_chan_num, SPEECH_SCO_FRAME_MS);
        }

#ifdef __BT_ANC__
        // Mono channel decoder buffer (8K or 16K sample rate)
        app_audio_mempool_get_buff(&bt_anc_sco_dec_buf, stream_cfg.data_size / 2 / sco_play_chan_num);
        // The playback size for the actual sample rate
        bt_sco_upsampling_ratio = 6/(sample_rate/AUD_SAMPRATE_8000);
        stream_cfg.data_size *= bt_sco_upsampling_ratio;
#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
        stream_cfg.sample_rate = AUD_SAMPRATE_50781;
#else
        stream_cfg.sample_rate = AUD_SAMPRATE_48000;
#endif
        //damic_init();
        //init_amic_dc_bt();
        //ds_fir_init();
        us_fir_init(bt_sco_upsampling_ratio);
#endif
        stream_cfg.bits = AUD_BITS_16;
#ifdef PLAYBACK_USE_I2S
        stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
#else
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
#endif
        stream_cfg.handler = bt_sco_codec_playback_data;

#if defined(SPEECH_RX_24BIT)
        stream_cfg.bits = AUD_BITS_24;
        stream_cfg.data_size *= 2;
#endif

#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        uint8_t* promptTmpSourcePcmDataBuf;
        uint8_t* promptTmpTargetPcmDataBuf;
        uint8_t* promptPcmDataBuf;
        uint8_t* promptResamplerBuf;

        sco_sample_rate = stream_cfg.sample_rate;
        app_audio_mempool_get_buff(&promptTmpSourcePcmDataBuf, AUDIO_PROMPT_SOURCE_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptTmpTargetPcmDataBuf, AUDIO_PROMPT_TARGET_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptPcmDataBuf, AUDIO_PROMPT_PCM_BUFFER_SIZE);
        app_audio_mempool_get_buff(&promptResamplerBuf, AUDIO_PROMPT_BUF_SIZE_FOR_RESAMPLER);

        audio_prompt_buffer_config(MIX_WITH_SCO_STREAMING,
                                   stream_cfg.channel_num,
                                   stream_cfg.bits,
                                   promptTmpSourcePcmDataBuf,
                                   promptTmpTargetPcmDataBuf,
                                   promptPcmDataBuf,
                                   AUDIO_PROMPT_PCM_BUFFER_SIZE,
                                   promptResamplerBuf,
                                   AUDIO_PROMPT_BUF_SIZE_FOR_RESAMPLER);
#endif

        app_audio_mempool_get_buff(&bt_audio_buff, stream_cfg.data_size);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);

        TRACE_AUD_STREAM_I("[SCO_PLAYER] playback sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);

#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        sample_size_play_bt=stream_cfg.bits;
        sample_rate_play_bt=stream_cfg.sample_rate;
        data_size_play_bt=stream_cfg.data_size;
        playback_buf_bt=stream_cfg.data_ptr;
        playback_size_bt=stream_cfg.data_size;

#ifdef __BT_ANC__
        playback_samplerate_ratio_bt=8;
#else
        if (sample_rate_play_bt == AUD_SAMPRATE_8000)
        {
            playback_samplerate_ratio_bt=8*3*2;
        }
        else if (sample_rate_play_bt == AUD_SAMPRATE_16000)
        {
            playback_samplerate_ratio_bt=8*3;
        }
#endif

        playback_ch_num_bt=stream_cfg.channel_num;
#endif

#if defined(SCO_DMA_SNAPSHOT)
        playback_buf_codecpcm=stream_cfg.data_ptr;
        playback_size_codecpcm=stream_cfg.data_size;
        playback_samplerate_codecpcm=stream_cfg.sample_rate;
#endif

#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(ADUIO_USER_FOCUS_TYPE_A2DP);
#endif
        af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }

        af_codec_set_playback_post_handler(bt_sco_codec_playback_data_post_handler);

#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        stream_cfg.bits = sample_size_play_bt;
        stream_cfg.channel_num = playback_ch_num_bt;
        stream_cfg.sample_rate = sample_rate_play_bt;
        stream_cfg.device = AUD_STREAM_USE_MC;
        stream_cfg.vol = 0;
        stream_cfg.handler = audio_mc_data_playback_sco;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;

        app_audio_mempool_get_buff(&bt_audio_buff, data_size_play_bt*playback_samplerate_ratio_bt);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);
        stream_cfg.data_size = data_size_play_bt*playback_samplerate_ratio_bt;

        playback_buf_mc=stream_cfg.data_ptr;
        playback_size_mc=stream_cfg.data_size;

        anc_mc_run_init(hal_codec_anc_convert_rate(sample_rate_play_bt));

        memset(delay_buf_bt,0,sizeof(delay_buf_bt));

#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(AUDIO_USER_FOCUS_TYPE_SCO);
#endif
        af_stream_open(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg);

#endif
#if defined(SCO_DMA_SNAPSHOT)
        btdrv_disable_playback_triggler();
#ifdef PLAYBACK_USE_I2S
        af_i2s_sync_config(AUD_STREAM_ID_0,AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, true);
#else
        af_codec_sync_config(AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
#endif
        af_codec_sync_config(AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, true);
#endif

#if defined(SPEECH_BONE_SENSOR)
#if defined(VPU_STREAM_SYNC_TUNING)
        bt_sco_i2s_sync_tuning_reset();
#endif
        // NOTE: Use VMIC to power on VPU, So must call lis25ba_init after af_stream_start(AUD_STREAM_CAPTURE);
#if !defined(VPU_CFG_ON_SENSOR_HUB)
        speech_bone_sensor_open(16000, 240 / LOW_DELAY_RATIO);
#endif

#if defined(AF_ADC_I2S_SYNC)
        hal_i2s_enable_delay(HAL_I2S_ID_0);
#elif defined(HW_I2S_TDM_TRIGGER)
        af_i2s_sync_config(AUD_STREAM_ID_0,AUD_STREAM_CAPTURE, AF_I2S_SYNC_TYPE_BT, true);
#else
        ASSERT(0, "Need to define AF_ADC_I2S_SYNC or HW_I2S_TDM_TRIGGER");
#endif
        speech_bone_sensor_start();

#if defined(AF_ADC_I2S_SYNC)
        af_codec_bt_trigger_config(true, bt_sco_bt_trigger_callback);
#endif
#endif

#if defined(ANC_NOISE_TRACKER)
        app_audio_mempool_get_buff(
            (uint8_t **)&anc_buf,
            speech_get_frame_size(
                sample_rate,
                ANC_NOISE_TRACKER_CHANNEL_NUM,
                SPEECH_SCO_FRAME_MS) * sizeof(int16_t));
        noise_tracker_init(nt_demo_words_cb, ANC_NOISE_TRACKER_CHANNEL_NUM, -20);
#endif

#if defined(SPEECH_ALGO_DSP_M55)
        bt_sco_chain_mcpp_wait_pre_opened();
#if !defined(NO_OVERLAY)
        app_overlay_subsys_select(APP_OVERLAY_M55, APP_OVERLAY_SUBSYS_SCO);
#endif
#endif

        // Must call this function before af_stream_start
        // Get all free app audio buffer except SCO_BTPCM used(2k)
        enum AUD_SAMPRATE_T cur_sco_sample_rate;
        cur_sco_sample_rate = speech_sco_get_sample_rate();
#if defined(SCO_DMA_SNAPSHOT)
        if (bt_sco_stream_ext_sco_capture)
        {
            bt_sco_process_init(cur_sco_sample_rate, speech_vqe_get_sample_rate(),
                        speech_vqe_get_sample_rate(), sample_rate, sample_rate, sco_algo_chan_num);
        }
        else
        {
            bt_sco_process_init(cur_sco_sample_rate, speech_vqe_get_sample_rate(),
                        cur_sco_sample_rate, sample_rate, cur_sco_sample_rate, sco_algo_chan_num);
        }
#else
        voicebtpcm_pcm_audio_init(cur_sco_sample_rate, sample_rate);
#endif

        /*
        TRACE_AUD_STREAM_I("[SCO_PLAYER] start codec %d", FAST_TICKS_TO_US(hal_fast_sys_timer_get()));
#if defined(AUDIO_ANC_FB_MC) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_start(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        */

#ifdef SPEECH_SIDETONE
#ifdef HW_SIDETONE_IIR_PROCESS
        {
            HW_CODEC_IIR_CFG_T *hw_iir_cfg_dac=NULL;
            uint32_t sample_rate_hw_sidetone_iir;

            sidetone_open();
            hal_codec_sidetone_enable();
#ifdef __AUDIO_RESAMPLE__
            sample_rate_hw_sidetone_iir = hal_codec_get_real_sample_rate(cur_sco_sample_rate,1);
            TRACE(3,"sco sample rate:%d, sample_rate_hw_sidetone_iir: %d.",
                            cur_sco_sample_rate, sample_rate_hw_sidetone_iir);
#else
            sample_rate_hw_sidetone_iir=cur_sco_sample_rate;
#endif
            hw_iir_cfg_dac = hw_codec_iir_get_cfg((enum AUD_SAMPRATE_T)sample_rate_hw_sidetone_iir,
                                                    audio_sidetone_iir_cfg_list[0]);
            sidetone_set_cfg(hw_iir_cfg_dac);
        }
#else
        hal_codec_sidetone_enable();
#endif
#endif

#ifdef _SCO_BTPCM_CHANNEL_
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.sample_rate = cur_sco_sample_rate;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        // stream_cfg.data_size = BT_AUDIO_SCO_BUFF_SIZE * stream_cfg.channel_num;

        auto codec_get_type = bt_sco_codec_get_type();
        if (codec_get_type == BT_HFP_SCO_CODEC_CVSD) {
            stream_cfg.data_size = speech_get_btpcm_buf_len(BT_HFP_SCO_CODEC_CVSD,
                                            stream_cfg.sample_rate, SPEECH_SCO_FRAME_MS);
        } else if(codec_get_type == BT_HFP_SCO_CODEC_LC3_SWB){
            stream_cfg.data_size = speech_get_btpcm_buf_len(BT_HFP_SCO_CODEC_LC3_SWB,
                                            stream_cfg.sample_rate, SPEECH_SCO_FRAME_MS);
        }else{
            stream_cfg.data_size = speech_get_btpcm_buf_len(BT_HFP_SCO_CODEC_MSBC,
                                            stream_cfg.sample_rate, SPEECH_SCO_FRAME_MS);
        }

        // btpcm:rx
        stream_cfg.device = AUD_STREAM_USE_BT_PCM;
        stream_cfg.handler = bt_sco_btpcm_capture_data;
        app_audio_mempool_get_buff(&bt_audio_buff, stream_cfg.data_size);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);

        TRACE_AUD_STREAM_I("[SCO_PLAYER] sco btpcm sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);

#if defined(SCO_DMA_SNAPSHOT)
        sco_btpcm_mute_flag=0;
        sco_disconnect_mute_flag=0;

        capture_buf_btpcm=stream_cfg.data_ptr;
        capture_size_btpcm=stream_cfg.data_size;
#ifdef TX_RX_PCM_MASK
        capture_size_btpcm_copy=stream_cfg.data_size/4;//only need ping or pang;
        app_audio_mempool_get_buff(&capture_buf_btpcm_copy, capture_size_btpcm_copy);
#endif
#endif
        af_stream_open(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE, &stream_cfg);

        // btpcm:tx
        stream_cfg.device = AUD_STREAM_USE_BT_PCM;
        stream_cfg.handler = bt_sco_btpcm_playback_data;
        app_audio_mempool_get_buff(&bt_audio_buff, stream_cfg.data_size);
        stream_cfg.data_ptr = BT_AUDIO_CACHE_2_UNCACHE(bt_audio_buff);

#if defined(SCO_DMA_SNAPSHOT)
        playback_buf_btpcm=stream_cfg.data_ptr;
        playback_size_btpcm=stream_cfg.data_size;
#ifdef TX_RX_PCM_MASK
        playback_size_btpcm_copy=stream_cfg.data_size/4; //only need ping or pang;
        app_audio_mempool_get_buff(&playback_buf_btpcm_copy, playback_size_btpcm_copy);
#endif
         //only need ping or pang;
        app_audio_mempool_get_buff(&playback_buf_btpcm_cache, stream_cfg.data_size/2);
#endif

#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_acquire(AUDIO_USER_FOCUS_TYPE_SCO);
#endif
        af_stream_open(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK, &stream_cfg);

#if defined(SCO_DMA_SNAPSHOT)
        af_stream_dma_tc_irq_enable(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
        }
#endif

#if defined(LOW_DELAY_SCO)
    btpcm_int_counter=1;
#endif

#if !(defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE))
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_NUM, 0);
#endif

        TRACE_AUD_STREAM_I("[SCO_PLAYER] start btpcm %d", FAST_TICKS_TO_US(hal_fast_sys_timer_get()));
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);

        af_stream_start(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);
        af_stream_start(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);

        btdrv_set_btpcm_mute_pattern(MSBC_MUTE_PATTERN | (MSBC_MUTE_PATTERN << 8));

#if defined(CVSD_BYPASS)
        btdrv_cvsd_bypass_enable();
#endif

#if !defined(CHIP_BEST2300) && !defined(CHIP_BEST2300P) && !defined(CHIP_BEST2300A) && !defined(CHIP_BEST1400) && !defined(CHIP_BEST1402) && !defined(CHIP_BEST2001)
        osDelay(10);
        bt_drv_reg_op_set_btpcm_trig_flag(true);
#endif

        is_codec_stream_started = false;

#if defined(CHIP_BEST2300) || defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1400) || defined(CHIP_BEST1402) || defined(CHIP_BEST2001)
#if !defined(SCO_DMA_SNAPSHOT)
        btdrv_pcm_enable();
#endif
#endif

#endif

#ifdef FPGA
        app_bt_stream_volumeset(stream_local_volume);
#endif

#if defined(CALL_BYPASS_SLAVE_TX_PROCESS)
        extern int bt_sco_chain_set_master_role(bool is_master);
        bt_sco_chain_set_master_role(bts_core_get_ui_role() == BT_IBRT_MASTER);
#endif

        app_bt_stream_trigger_checker_start();
        TRACE_AUD_STREAM_I("[SCO_PLAYER] on");
    }
    else
    {
#ifdef MIX_AUDIO_PROMPT_WITH_A2DP_MEDIA_ENABLED
        bool isToClearActiveMedia= audio_prompt_clear_pending_stream(PENDING_TO_STOP_SCO_STREAMING);
        if (isToClearActiveMedia)
        {
            bt_media_clear_media_type(BT_STREAM_VOICE, BT_DEVICE_ID_1);
        }
#endif
        app_bt_stream_trigger_checker_stop();
#if defined(SCO_DMA_SNAPSHOT)
#ifdef TX_RX_PCM_MASK
        playback_buf_btpcm_copy=NULL;
        capture_buf_btpcm_copy=NULL;
        playback_size_btpcm_copy=0;
        capture_size_btpcm_copy=0;
#endif
#endif

#ifdef __THIRDPARTY
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO2,THIRDPARTY_MIC_CLOSE, 0);
#endif
#if defined(SCO_DMA_SNAPSHOT)
        bt_sco_trigger_codecpcm_stop();
#endif
        if (bt_is_playback_triggered())
        {
#ifdef AF_STREAM_ID_0_PLAYBACK_FADEOUT
            // fadeout should be called before af_codec_set_playback_post_handler
            // as pilot tone is merged in playback post handler
#if defined(ANC_ASSIST_USE_INT_CODEC)
            af_stream_playback_fadeout(AUD_STREAM_ID_0, 50);
#else
            af_stream_playback_fadeout(AUD_STREAM_ID_0, 10);
#endif
#endif
        }
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
        }
        af_codec_set_playback_post_handler(NULL);

#if defined(SCO_DMA_SNAPSHOT_DEBUG)
        af_stream_dma_tc_irq_disable(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch&0xFF, dma_base);
        }
#endif

#ifdef SPEECH_SIDETONE
        hal_codec_sidetone_disable();
#ifdef HW_SIDETONE_IIR_PROCESS
        sidetone_close();
        sidetone_opened=0;
#endif
#endif

        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_stop(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif
        is_codec_stream_started = false;
#ifdef AUDIO_SUPPORT_PA_ENVELOPE
        if (audio_process_pa_envelope_if_is_enable())
        {
            audio_process_pa_envelope_if_stop();
        }
#endif

#if defined(SPEECH_BONE_SENSOR)
        speech_bone_sensor_stop();
#endif

#if !(defined(__AUDIO_RESAMPLE__) && defined(SW_PLAYBACK_RESAMPLE))
        af_stream_tune(AUD_STREAM_ID_0, AUD_STREAM_NUM, 0);
#endif

#ifdef _SCO_BTPCM_CHANNEL_
        af_stream_stop(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        af_stream_stop(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);

        af_stream_close(AUD_STREAM_ID_1, AUD_STREAM_CAPTURE);
        af_stream_close(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);
#if !defined(CHIP_BEST2300) && !defined(CHIP_BEST2300P) && !defined(CHIP_BEST2300A) && !defined(CHIP_BEST1400) && !defined(CHIP_BEST1402) && !defined(CHIP_BEST2001)
        bt_drv_reg_op_set_btpcm_trig_flag(false);
#endif
#endif
#ifdef TX_RX_PCM_MASK
        if (btdrv_is_pcm_mask_enable()==1 && bt_drv_reg_op_pcm_get())
        {
            bt_drv_reg_op_pcm_set(0);
            TRACE_AUD_STREAM_I("[SCO_PLAYER] PCM UNMASK");
        }
#endif
#if defined(PCM_FAST_MODE)
        btdrv_open_pcm_fast_mode_disable();
#endif
        bt_drv_reg_op_sco_txfifo_reset(bt_sco_codec_get_type());
#if defined(HW_DC_FILTER_WITH_IIR)
        hw_filter_codec_iir_destroy(hw_filter_codec_iir_st);
#endif

        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
        af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#if defined(AUDIO_ANC_FB_MC_SCO) && defined(ANC_APP) && !defined(__AUDIO_RESAMPLE__)
        af_stream_close(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK);
#endif

#ifdef AUDIO_USER_FOCUS_CTRL
        audio_user_focus_ctrl_release(AUDIO_USER_FOCUS_TYPE_SCO);
#endif

#ifdef AUDIO_SUPPORT_PA_ENVELOPE
        if (audio_process_pa_envelope_if_is_enable())
        {
            audio_process_pa_envelope_if_close();
        }
#endif

#if defined(SPEECH_BONE_SENSOR)
        speech_bone_sensor_close();
#if defined(VPU_STREAM_SYNC_TUNING)
        bt_sco_i2s_sync_tuning_reset();
#endif
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(SW_SCO_RESAMPLE)
        app_capture_resample_close(sco_capture_resample);
        sco_capture_resample = NULL;
        app_capture_resample_close(sco_playback_resample);
        sco_playback_resample = NULL;
#endif

#if defined(__AUDIO_RESAMPLE__) && defined(NO_SCO_RESAMPLE)
#ifndef CHIP_BEST1000
        // When __AUDIO_RESAMPLE__ is defined,
        // resample is off by default on best1000, and on by default on other platforms
        hal_cmu_audio_resample_enable();
#endif
#endif

#if defined(CODEC_DAC_MULTI_VOLUME_TABLE)
        hal_codec_set_dac_volume_table(NULL, 0);
#endif

#ifdef PLAYBACK_USE_I2S
        hal_cmu_audio_resample_enable();
#endif

        bt_sco_set_record_mode(false);
        amgr_set_bt_sco_ringtone_mode(false);

#ifdef __BT_ANC__
        bt_anc_sco_dec_buf = NULL;
        //damic_deinit();
        //app_cap_thread_stop();
#endif
        bt_sco_process_deinit();

#if defined(ANC_ASSIST_ENABLED)
#if defined(AUDIO_ADAPTIVE_EQ)
        app_voice_assist_adaptive_eq_close();
#endif

#if defined(AUDIO_ADJ_EQ)
        app_voice_assist_adj_eq_close();
#endif
        app_anc_assist_set_playback_info(AUD_SAMPRATE_NULL);
        app_anc_assist_set_mode(ANC_ASSIST_MODE_STANDALONE);
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
        app_voice_assist_fir_lms_create_fir_state();
        app_voice_assist_fir_lms_enable_fir(true);
#endif
#endif

#if defined(__IAG_BLE_INCLUDE__)
        bes_ble_gap_param_set_adv_interval(BLE_ADV_INTERVALREQ_USER_SCO,
                                       USER_ALL,
                                       BLE_ADV_INVALID_INTERVAL);
#endif

        TRACE_AUD_STREAM_I("[SCO_PLAYER] off");

        amgr_set_bluetooth_sco_on(0);

#if defined(SPEECH_ALGO_DSP_M55)
#if !defined(NO_OVERLAY)
        app_overlay_subsys_unloadall(APP_OVERLAY_M55);
#endif
#endif

#if !defined(NO_OVERLAY)
        app_overlay_unloadall();
#endif
        app_sysfreq_req(APP_SYSFREQ_USER_BT_SCO, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_SCO, osPriorityAboveNormal);

        //bt_syncerr set to default(0x07)
//       BTDIGITAL_REG_SET_FIELD(REG_BTCORE_BASE_ADDR, 0x0f, 0, 0x07);
#ifdef __THIRDPARTY
        //app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO1,THIRDPARTY_START);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_NO3,THIRDPARTY_START, 0);
        app_thirdparty_specific_lib_event_handle(THIRDPARTY_FUNC_KWS,THIRDPARTY_CALL_STOP, 0);
#ifdef __BIXBY_VOICE__
        app_bixby_on_resume_handle();
#endif
#endif

#ifdef A2DP_DSP
        app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_A2DP);
#endif
        af_set_irq_notification(NULL);
        bt_set_playback_triggered(false);
        app_bt_audio_stream_callback(APP_BT_SCO_PLAYER_STOP, 0);
    }

#if defined(HIGH_EFFICIENCY_TX_PWR_CTRL)
    bt_sco_reset_tx_gain_mode(on);
#endif

    isRun=on;
    return 0;
}

#ifdef TX_RX_PCM_MASK
#ifdef SCO_DMA_SNAPSHOT

void bt_sco_stream_store_encode_frame2buff()
{
    if(bt_sco_codec_is_msbc())
    {
    uint32_t len;
    //processing uplink msbc data.
        if(playback_buf_btpcm_copy!=NULL)
        {
            len=playback_size_btpcm_copy-MSBC_LEN;
        memcpy((uint8_t *)(*(volatile uint32_t *)(MIC_BUFF_ADRR_REG)),playback_buf_btpcm_copy,MSBC_LEN);
        memcpy(playback_buf_btpcm_copy,playback_buf_btpcm_copy+MSBC_LEN,len);
        }
    //processing downlink msbc data.
        if(capture_buf_btpcm_copy!=NULL)
        {
            len=capture_size_btpcm_copy-MSBC_LEN;
        memcpy(capture_buf_btpcm_copy,capture_buf_btpcm_copy+MSBC_LEN,len);
        memcpy(capture_buf_btpcm_copy+len,(uint8_t *)(*(volatile uint32_t *)(RX_BUFF_ADRR)),MSBC_LEN);
        }
#if defined(CHIP_BEST2300A)
        uint8_t sco_toggle = *(volatile uint8_t *)(RX_BUFF_ADRR+8);
        pcm_data_param[sco_toggle].curr_time = *(volatile uint32_t *)(RX_BUFF_ADRR+4);
        pcm_data_param[sco_toggle].toggle = sco_toggle;
        pcm_data_param[sco_toggle].flag = *(volatile uint8_t *)(RX_BUFF_ADRR+9);
        pcm_data_param[sco_toggle].counter = *(volatile uint16_t *)(RX_BUFF_ADRR+10);
#endif
    }
    return;
}
#else
void bt_sco_stream_store_encode_frame2buff()
{
    CQueue* Tx_esco_queue_temp = NULL;
    CQueue* Rx_esco_queue_temp = NULL;
    Tx_esco_queue_temp = get_tx_esco_queue_ptr();
    Rx_esco_queue_temp = get_rx_esco_queue_ptr();
    unsigned int len;
    len= 60;
    int status = 0;
    if(bt_sco_codec_is_msbc())
    {
        status = DeCQueue(Tx_esco_queue_temp,(uint8_t *)(*(volatile uint32_t *)(MIC_BUFF_ADRR_REG)),len);
        if(status){
            //TRACE_AUD_STREAM_I("TX DeC Fail");
        }
        status =EnCQueue(Rx_esco_queue_temp, (uint8_t *)(*(volatile uint32_t *)(RX_BUFF_ADRR)), len);
        if(status){
            //TRACE_AUD_STREAM_I("RX EnC Fail");
        }
    }

}
#endif
#endif

void bt_sco_stream_switch_trigger_init(bt_sco_stream_switch_trigger_t sco_switch_trigger)
{
    sco_switch_trigger_check = sco_switch_trigger;
}

void bt_sco_stream_switch_trigger_deinit()
{
    sco_switch_trigger_check = NULL;
}
