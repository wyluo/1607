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
// Standard C Included Files
#ifdef VOICE_SERVER
#include "cmsis.h"
#include "cmsis_os.h"
#include "plat_types.h"
#include <string.h>
#include "heap_api.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "bluetooth_bt_api.h"
#include "app_bt_media_manager.h"
#include "app_bt.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "app_audio.h"
#include "voice_decoder.h"
#include "voice_decoder_internal.h"
#include "app_bt.h"
#if defined(IBRT)
#include "btapp.h"
#endif
#include "audio_prompt_sbc.h"
#include "hal_overlay.h"
#include "app_tws_ibrt_voice_analysis.h"
#include "app_tws_ibrt_voice_sync.h"
#include "app_voice_server_player.h"

#ifndef VOICE_SERVER_MEMPOOL_SIZE
#define VOICE_SERVER_MEMPOOL_SIZE                         (72*1024)
#endif

#define VOICE_SERVER_WAIT_TIMEOUT_MS                      (500)
#define VOICE_SERVER_MUTE_FRAME_CNT_AFTER_NO_CACHE        (0)
#define VOICE_SERVER_SKIP_FRAME_LIMIT_AFTER_NO_CACHE      (50)
#define VOICE_SERVER_REFILL_AFTER_NO_CACHE                (1)
#define VOICE_SERVER_SYNC_INTERVAL                        (25)

#define VOICE_SERVER_LATENCY_LOW_FACTOR                   (1.0f)
#define VOICE_SERVER_LATENCY_HIGH_FACTOR                  (1.6f)
#define VOICE_SERVER_LATENCY_MORE_FACTOR                  (1.2f)

#define VOICE_SERVER_SYNC_FACTOR_REFERENCE                (1.0f)
#define VOICE_SERVER_SYNC_FACTOR_FAST_LIMIT               ( 0.00015f)
#define VOICE_SERVER_SYNC_FACTOR_SLOW_LIMIT               (-0.00035f)
#define VOICE_SERVER_SYNC_FACTOR_NEED_FAST_CACHE          (-0.001f)

#define  VOICE_SERVER_UNDERFLOW_CAUSE_AUDIO_RETRIGGER     (1)

const VOICE_SERVER_DECODER_T voice_server_decoder_config = {
    {24000, 2, 16},
    1,{0},
} ;

osMutexDef(voice_buffer_mutex);
osMutexDef(voice_status_mutex);

static int32_t voice_server_sync_fix_diff_reset(void);

typedef enum{
    VOICE_SERVER_SYNC_FIX_DIFF_STATUS_IDLE,
    VOICE_SERVER_SYNC_FIX_DIFF_STATUS_START,
    VOICE_SERVER_SYNC_FIX_DIFF_STATUS_STOP,
}VOICE_SERVER_SYNC_FIX_DIFF_STATUS;

typedef struct {
    int32_t tick;
    VOICE_SERVER_SYNC_FIX_DIFF_STATUS status;
}VOICE_SERVER_SYNC_FIX_DIFF_T;

static VOICE_SERVER_SYNC_FIX_DIFF_T voice_server_sync_fix_diff;

static int32_t voice_server_sync_fix_diff_reset(void)
{
    TRACE(0, "[VOICE][SYNC] fix diff reset");

    voice_server_sync_fix_diff.status = VOICE_SERVER_SYNC_FIX_DIFF_STATUS_IDLE;
    voice_server_sync_fix_diff.tick = 0;

    return 0;
}

VOICE_SERVER_CONTEXT_T voice_server_context;

static VOICE_SERVER_LASTFRAME_INFO_T voice_server_lastframe_info;
static VOICE_SERVER_LATER_START_CALLBACK voice_server_later_start_callback = NULL;
static VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK voice_server_detect_next_packet_callback = NULL;
static VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK voice_server_store_packet_callback = NULL;
static VOICE_SERVER_STORE_DATA_NTF_CALLBACK voice_server_store_packet_ntf_callback = NULL;

static float voice_server_latency_factor = VOICE_SERVER_LATENCY_LOW_FACTOR;
static float sync_tune_dest_ratio = 1.0f;
static uint32_t check_sum_seed = 0;
static bool isInPostChoppingPeriod = false;

float voice_server_get_sample_reference(void);

int inline voice_server_buffer_mutex_init(void)
{
    if (voice_server_context.voice_buffer_mutex == NULL){
        voice_server_context.voice_buffer_mutex = osMutexCreate((osMutex(voice_buffer_mutex)));
    }
    return 0;
}

int inline voice_server_buffer_mutex_lock(void)
{
    osMutexWait((osMutexId)voice_server_context.voice_buffer_mutex, osWaitForever);
    return 0;
}

int inline voice_server_buffer_mutex_unlock(void)
{
    osMutexRelease((osMutexId)voice_server_context.voice_buffer_mutex);
    return 0;
}

int inline voice_server_status_mutex_init(void)
{
    if (voice_server_context.voice_status_mutex == NULL){
        voice_server_context.voice_status_mutex = osMutexCreate((osMutex(voice_status_mutex)));
    }
    return 0;
}

int inline voice_server_status_mutex_lock(void)
{
    osMutexWait((osMutexId)voice_server_context.voice_status_mutex, osWaitForever);
    return 0;
}

int inline voice_server_status_mutex_unlock(void)
{
    osMutexRelease((osMutexId)voice_server_context.voice_status_mutex);
    return 0;
}

#define THROUGHPUT_CHECKER_INTERVAL      (10000)
static void voice_server_throughput_checker_timehandler(void const *param);
osTimerDef (VOICE_SERVER_THROUGHPUT_CHECKER, voice_server_throughput_checker_timehandler);
static uint64_t throughputTestBufCnt = 0;
osTimerId  voice_server_throughput_timer = NULL;

static void voice_server_throughput_checker_timehandler(void const *param)
{
    uint64_t crrThroughputTestBufCnt = 0;
    int64_t crrThroughput_bps = 0;

    crrThroughputTestBufCnt = throughputTestBufCnt;
    throughputTestBufCnt = 0;
    crrThroughput_bps = crrThroughputTestBufCnt*8/THROUGHPUT_CHECKER_INTERVAL;

    TRACE(0, "[VOICE][INPUT][THROUGHPUT] cnt:%d/%dK Bbps/%d kbps",
                        (uint32_t)crrThroughputTestBufCnt,
                        (uint32_t)(crrThroughputTestBufCnt/THROUGHPUT_CHECKER_INTERVAL),
                        (uint32_t)crrThroughput_bps);

    osTimerStart(voice_server_throughput_timer, THROUGHPUT_CHECKER_INTERVAL);
}

POSSIBLY_UNUSED static void voice_server_throughput_checker_handler(unsigned int len)
{
    throughputTestBufCnt += len;
}

int voice_server_throughput_checker_start(void)
{
    if (voice_server_throughput_timer == NULL){
        voice_server_throughput_timer = osTimerCreate (osTimer(VOICE_SERVER_THROUGHPUT_CHECKER), osTimerOnce, NULL);
    }
    throughputTestBufCnt = 0;
    osTimerStart(voice_server_throughput_timer, THROUGHPUT_CHECKER_INTERVAL);
    return 0;
}

int voice_server_throughput_checker_stop(void)
{
    osTimerStop(voice_server_throughput_timer);
    throughputTestBufCnt = 0;
    return 0;
}

int inline voice_server_set_status(enum VOICE_SERVER_DECODER_STATUS decoder_status)
{
    voice_server_status_mutex_lock();
    TRACE(2, "voice status update:%d->%d", voice_server_context.audio_decoder_status, decoder_status);
    voice_server_context.audio_decoder_status = decoder_status;
    voice_server_status_mutex_unlock();

    return 0;
}

enum VOICE_SERVER_DECODER_STATUS inline voice_server_get_status(void)
{
    enum VOICE_SERVER_DECODER_STATUS decoder_status;
    voice_server_status_mutex_lock();
    decoder_status = voice_server_context.audio_decoder_status;
    voice_server_status_mutex_unlock();

    return decoder_status;
}

bool voice_server_is_started(void)
{
    if (VOICE_SERVER_DECODER_STATUS_START == voice_server_get_status()) {
        return true;
    }
    return false;
}

int inline voice_server_set_store_packet_status(enum VOICE_SERVER_DECODER_STORE_PACKET_STATUS store_packet_status)
{
    voice_server_status_mutex_lock();
    voice_server_context.store_packet_status = store_packet_status;
    voice_server_status_mutex_unlock();

    return 0;
}

enum VOICE_SERVER_DECODER_STORE_PACKET_STATUS inline voice_server_get_store_packet_status(void)
{
    enum VOICE_SERVER_DECODER_STORE_PACKET_STATUS store_packet_status;
    voice_server_status_mutex_lock();
    store_packet_status = voice_server_context.store_packet_status;
    voice_server_status_mutex_unlock();

    return store_packet_status;
}

int inline voice_server_set_playback_status(enum VOICE_SERVER_DECODER_PLAYBACK_STATUS playback_status)
{
    voice_server_status_mutex_lock();
    voice_server_context.playback_status = playback_status;
    voice_server_status_mutex_unlock();

    return 0;
}

enum VOICE_SERVER_DECODER_PLAYBACK_STATUS inline voice_server_get_playback_status(void)
{
    enum VOICE_SERVER_DECODER_PLAYBACK_STATUS playback_status;
    voice_server_status_mutex_lock();
    playback_status = voice_server_context.playback_status;
    voice_server_status_mutex_unlock();

    return playback_status;
}

int voice_server_sync_pid_config(void)
{
    VOICE_SERVER_SYNC_T *audio_sync = &voice_server_context.audio_sync;
    VOICE_SERVER_SYNC_PID_T *pid = &audio_sync->pid;

    pid->proportiongain = 0.4f;
    pid->integralgain =   0.1f;
    pid->derivativegain = 0.6f;

    return 0;
}

int voice_server_reset_data(void)
{
    VOICE_SERVER_SYNC_T *audio_sync = &voice_server_context.audio_sync;

    voice_server_status_mutex_lock();
    audio_sync->tick = 0;
    audio_sync->cnt = 0;
    voice_server_sync_pid_config();
    voice_server_sync_fix_diff_reset();
    voice_server_status_mutex_unlock();

    TRACE(0,"[VOICE][SYNC]reset_data");
    return 0;
}

int voice_server_sync_init(double ratio)
{
    voice_server_sync_fix_diff_reset();
    voice_server_reset_data();
    voice_server_sync_tune_sample_rate(ratio);
    sync_tune_dest_ratio = (float)ratio;
    return 0;
}

int voice_server_sync_tune_sample_rate(double ratio)
{
    float resample_rate_ratio;
    bool need_tune = false;

    float convertedRatio = (float)ratio;
    voice_server_status_mutex_lock();
    if (voice_server_context.output_cfg.factor_reference != convertedRatio){
        voice_server_context.output_cfg.factor_reference = convertedRatio;

        resample_rate_ratio = convertedRatio - 1.0f;
        need_tune = true;
    }

    //voice_server_status_mutex_unlock();

    if (need_tune){
        app_audio_manager_tune_voice_ratio(AUD_STREAM_PLAYBACK, resample_rate_ratio);
        TRACE(0, "[VOICE][SYNC] %s ppb:%d ratio:%08d", __func__,
                                                   (int32_t)(resample_rate_ratio * 10000000),
                                                   (int32_t)(ratio * 10000000));
    }
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_sync_direct_tune_sample_rate(double ratio)
{
    float resample_rate_ratio;
    bool need_tune = false;

    voice_server_status_mutex_lock();
    if (voice_server_context.output_cfg.factor_reference != (float)ratio){
        voice_server_context.output_cfg.factor_reference = (float)ratio;
        resample_rate_ratio = (float)(ratio - (double)1.0);
        need_tune = true;
    }

    if (need_tune){
        af_stream_direct_tune(VOICE_SERVER_STREAM_ID, AUD_STREAM_PLAYBACK, resample_rate_ratio);

        TRACE(0, "[VOICE][SYNC] %s, ppb:%d ratio:%08d", __func__,
                                       (int32_t)(resample_rate_ratio * 10000000),
                                       (int32_t)(ratio * 10000000));
    }
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_sync_tune_cancel(void)
{
    TRACE(0, "[VOICE][SYNC] cancel sync tune dest ratio:%d cfg ratio:%d",
        (int32_t)(sync_tune_dest_ratio* 10000000), (int32_t)(voice_server_context.output_cfg.factor_reference* 10000000));
    sync_tune_dest_ratio = voice_server_context.output_cfg.factor_reference;
    return 0;
}

float voice_server_sync_pid_calc(VOICE_SERVER_SYNC_PID_T *pid, float diff)
{
    float increment;
    float pError,dError,iError;

    pid->error[0] = diff;
    pError=pid->error[0]-pid->error[1];
    iError=pid->error[0];
    dError=pid->error[0]-2*pid->error[1]+pid->error[2];

    increment = pid->proportiongain*pError+pid->integralgain*iError+pid->derivativegain*dError;

    pid->error[2] = pid->error[1];
    pid->error[1] = pid->error[0];

    pid->result += increment;

    return pid->result;
}

/*
1,  2^1
3,  2^2
7,  2^3
15, 2^4
31, 2^5
*/

#define  VOICE_SERVER_SYSFREQ_BOOST_RESUME_CNT                   (20)
static uint32_t voice_server_sysfreq_cnt = UINT32_MAX;
static uint32_t voice_server_sysfreq_dest_boost_cnt = 0;
static APP_SYSFREQ_FREQ_T voice_server_sysfreq_normalfreq = APP_SYSFREQ_52M;

static const enum APP_SYSFREQ_FREQ_T voice_server_freq_table[] =  {
    //VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_ONE_MOBILE_LINK*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_HIGH_RSSI_CASE
    APP_SYSFREQ_26M,
    //VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_ONE_MOBILE_LINK*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_LOW_RSSI_CASE
    APP_SYSFREQ_52M,
    //VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_TWO_MOBILE_LINK*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_HIGH_RSSI_CASE
    APP_SYSFREQ_52M,
    //VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_TWO_MOBILE_LINK*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_LOW_RSSI_CASE
    APP_SYSFREQ_52M,
    //VOICE_SERVER_BOOST_MODE_FREQ*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_HIGH_RSSI_CASE
    APP_SYSFREQ_104M,
    //VOICE_SERVER_BOOST_MODE_FREQ*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+VOICE_SERVER_DYNAMIC_FREQ_LOW_RSSI_CASE
    APP_SYSFREQ_104M,
};

static VOICE_SERVER_FREQ_USER_CASE_INDEX_E voice_server_current_freq_user_case = VOICE_SERVER_FREQ_USER_CASE_INVALID;
static VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INDEX_E voice_server_current_freq_rssi_case = VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INVALID;
static enum APP_SYSFREQ_FREQ_T voice_server_current_sysfreq = APP_SYSFREQ_32K;

#define VOICE_SERVER_ACCUMULCATED_CONTINUOUS_HIGH_RSSI_COUNT_THR_TO_SWITCH_FREQ_CASE   100
static uint32_t voice_server_accumulated_continuous_high_rssi_count = 0;

static void voice_server_sysfreq_refesh(void)
{
    enum APP_SYSFREQ_FREQ_T freq;
    enum APP_SYSFREQ_FREQ_T miniFreq =
        voice_server_freq_table[voice_server_current_freq_user_case*VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_CNT+voice_server_current_freq_rssi_case];
    if (voice_server_sysfreq_normalfreq > miniFreq)
    {
        freq = voice_server_sysfreq_normalfreq;
    }
    else
    {
        freq = miniFreq;
    }

    if (voice_server_current_sysfreq != freq)
    {
        voice_server_set_freq(freq);
    }
}

void voice_server_set_freq_user_case(VOICE_SERVER_FREQ_USER_CASE_INDEX_E userCase)
{
    if (voice_server_current_freq_user_case != userCase)
    {
        voice_server_current_freq_user_case = userCase;
        voice_server_sysfreq_refesh();
    }
}

void voice_server_set_freq_rssi_case(VOICE_SERVER_DYNAMIC_FREQ_RSSI_CASE_INDEX_E rssiCase)
{
    if (voice_server_current_freq_rssi_case != rssiCase)
    {
        //TRACE(0, 0, "switch to rssi freq case %d", rssiCase);
        voice_server_current_freq_rssi_case = rssiCase;
        voice_server_accumulated_continuous_high_rssi_count = 0;
        voice_server_sysfreq_refesh();
    }
}

int voice_server_sysfreq_boost_init(uint32_t normalfreq)
{
    voice_server_sysfreq_cnt = UINT32_MAX;
    voice_server_sysfreq_dest_boost_cnt = 0;
    voice_server_sysfreq_normalfreq = (APP_SYSFREQ_FREQ_T)normalfreq;
    TRACE(0, "[VOICE][BOOST] freq:%d", normalfreq);
    voice_server_sysfreq_reset();
    return 0;
}

void voice_server_sysfreq_update_normalfreq(void)
{
    if (VOICE_SERVER_BOOST_MODE_FREQ != voice_server_current_freq_user_case)
    {
        if (!voice_server_sysfreq_boost_running())
        {
            if (1 == app_bt_audio_count_straming_mobile_links())
            {
                voice_server_set_freq_user_case(VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_ONE_MOBILE_LINK);
            }
            else if (app_bt_audio_count_straming_mobile_links() > 1)
            {
                voice_server_set_freq_user_case(VOICE_SERVER_MINIMUM_NORMAL_FREQ_WITH_TWO_MOBILE_LINK);
            }
        }
        else
        {
            voice_server_set_freq_user_case(VOICE_SERVER_BOOST_MODE_FREQ);
        }
    }
}

void voice_server_sysfreq_reset(void)
{
    voice_server_set_freq_user_case(VOICE_SERVER_FREQ_USER_CASE_INVALID);
    voice_server_set_freq_rssi_case(VOICE_SERVER_DYNAMIC_FREQ_HIGH_RSSI_CASE);
    voice_server_sysfreq_update_normalfreq();
}

int voice_server_sysfreq_boost_init_start(uint32_t boost_cnt)
{
    enum APP_SYSFREQ_FREQ_T sysfreq = APP_SYSFREQ_104M;

    voice_server_sysfreq_cnt = 0;
    voice_server_sysfreq_dest_boost_cnt = boost_cnt;
    TRACE(0, "[VOICE][BOOST] init freq:%d cnt:%d", sysfreq, boost_cnt);
    voice_server_set_freq(sysfreq);
    return 0;
}

int voice_server_sysfreq_boost_start(uint32_t boost_cnt,bool is_init_boost)
{
    voice_server_sysfreq_cnt = 0;
    voice_server_sysfreq_dest_boost_cnt = boost_cnt;

    voice_server_set_freq_user_case(VOICE_SERVER_BOOST_MODE_FREQ);
    return 0;
}

POSSIBLY_UNUSED static int voice_server_sysfreq_boost_porc(void)
{
    if (voice_server_sysfreq_cnt == UINT32_MAX){
        //do nothing
    }else if (voice_server_sysfreq_cnt >= voice_server_sysfreq_dest_boost_cnt){
            voice_server_sysfreq_cnt = UINT32_MAX;
            voice_server_set_freq_user_case(VOICE_SERVER_FREQ_USER_CASE_INVALID);
            voice_server_sysfreq_update_normalfreq();
    }else{
        voice_server_sysfreq_cnt++;
    }
    return 0;
}

int voice_server_sysfreq_boost_running(void)
{
    return voice_server_sysfreq_cnt == UINT32_MAX ? 0 : 1;
}

#if defined(MUTE_FRAME_DETECT)
static uint16_t mute_count = 0;
static uint64_t val_sum = 0;
static uint16_t sample_count = 0;
static uint16_t total_sample_count = 0;
//static uint32_t val_sum_32 = 0;
static bool mute_frame_flag[BT_DEVICE_NUM] = {false};
POSSIBLY_UNUSED void voice_server_mute_frame_detect(uint8_t* buffer, uint32_t samples, uint8_t device_id)
{
    uint8_t bits_depth = voice_server_context.output_cfg.bits_depth;
    uint32_t sample_rate = voice_server_context.output_cfg.sample_rate;
    uint8_t ch = voice_server_context.output_cfg.num_channels;
    int data = 0;

    int* buffer_32 = 0;
    int16_t* buffer_16 = 0;
    if (bits_depth == 24)
        buffer_32 = (int*)buffer;
    else {
        buffer_16 = (short*)buffer;
    }
    //DUMP8("%02x ", buffer, 128);
    for (unsigned int i = 0; i < samples / ch; i++) {
        if (bits_depth == 24)
            data = buffer_32[i*ch] >> 8;
        else
            data = buffer_16[i*ch];
        val_sum += abs(data);
        sample_count++;
        total_sample_count++;
        if (sample_count >= 500) {
            //val_sum_32 = val_sum;
            //TRACE(0, "val_sum_32:%d", val_sum_32);
            if (val_sum < 10000) {
                mute_count++;
            } else {
                mute_count = 0;
            }
            //TRACE(2,"%s,sum =0x%08x",__func__,(uint32_t)(val_sum&0xFFFFFFFF));
            sample_count = 0;
            val_sum = 0;
            if (total_sample_count >= 2*sample_rate) {
                if (mute_count >= 2*sample_rate / 500) {
                    TRACE(0, "!!!!meet mute frame\n");
                    mute_count = 0;
                    mute_frame_flag[device_id] = true;
                }
                else {
                    mute_frame_flag[device_id] = false;
                }
                total_sample_count = 0;
            }
        }
    }
}

bool voice_server_is_mute_frame(uint8_t device_id)
{
    return mute_frame_flag[device_id];
}
#endif

uint32_t voice_playback_handler(uint8_t device_id, uint8_t *buffer, uint32_t buffer_bytes)
{
    int nRet = 0;
    /**
    * decode frame
    */
   if (voice_server_context.audio_decoder.audio_decoder_decode_frame) {
        nRet = voice_server_context.audio_decoder.audio_decoder_decode_frame(buffer, buffer_bytes);
   }

    /**
    * decode error handling
    */
    // to be done

    /**
    * voice sync and tuning
    */
    app_tws_ibrt_voice_analysis_audiohandler_tick(device_id);
    return nRet;
}

int voice_server_init(VOICE_SERVER_OUTPUT_CONFIG_T *config)
{
    double ratio = 0;
    VOICE_SERVER_OUTPUT_CONFIG_T decoder_output_config;
    // TRACE(0, "[VOICE][INIT] freq:%d", sysfreq);
    TRACE(0, "[VOICE][INIT] out:%d-%d-%d smp:%d",
                                                               config->sample_rate,
                                                               config->num_channels,
                                                               config->bits_depth,
                                                               config->frame_samples);
    // voice_server_sysfreq_boost_init(sysfreq);
    // voice_server_sysfreq_boost_init_start(VOICE_SERVER_SYSFREQ_BOOST_RESUME_CNT);
    voice_server_buffer_mutex_init();
    voice_server_status_mutex_init();

    voice_server_status_mutex_lock();
    voice_server_detect_next_packet_callback_register(NULL);
    voice_server_detect_store_packet_callback_register(NULL);

    voice_server_context.max_seq_num = UINT16_MAX;
    memset(&voice_server_lastframe_info, 0, sizeof(VOICE_SERVER_LASTFRAME_INFO_T));
    memcpy(&(voice_server_context.output_cfg), config, sizeof(VOICE_SERVER_OUTPUT_CONFIG_T));
    ratio = voice_server_context.output_cfg.factor_reference;
    voice_server_context.output_cfg.factor_reference = 0;
    voice_server_context.init_factor_reference = config->factor_reference;
    voice_server_context.audio_decoder_status = VOICE_SERVER_DECODER_STATUS_READY;

    decoder_output_config.sample_rate = config->sample_rate;
    decoder_output_config.num_channels = config->num_channels;
    decoder_output_config.bits_depth = config->bits_depth;
    decoder_output_config.frame_samples = config->frame_samples;
    decoder_output_config.factor_reference = 1.0f;
    memcpy(&(voice_server_context.audio_decoder), &voice_server_decoder_config, sizeof(VOICE_SERVER_DECODER_T));
    memcpy(&(voice_server_context.audio_decoder.stream_info), &decoder_output_config, sizeof(VOICE_SERVER_OUTPUT_CONFIG_T));

    if (voice_server_context.audio_decoder.audio_decoder_init) {
        voice_server_context.audio_decoder.audio_decoder_init(&decoder_output_config, (void *)&voice_server_context);
    }
    voice_server_context.need_detect_first_packet = true;
    voice_server_context.underflow_inprocess = false;
    voice_server_context.skip_frame_cnt_after_no_cache = 0;
    voice_server_context.mute_frame_cnt_after_no_cache = 0;
    voice_server_context.store_packet_status = VOICE_SERVER_DECODER_STORE_PACKET_STATUS_IDLE;
    voice_server_context.playback_status = VOICE_SERVER_DECODER_PLAYBACK_STATUS_IDLE;

    voice_server_sync_init(ratio);
    voice_server_status_mutex_unlock();
#if defined(MUTE_FRAME_DETECT)
    for(int i=0; i<BT_DEVICE_NUM; i++)
    {
        mute_frame_flag[i] = false;
    }
#endif
    return 0;
}

int voice_server_deinit(void)
{
    TRACE(0, "[VOICE][DEINIT]");

    voice_server_status_mutex_lock();
    voice_server_detect_next_packet_callback_register(NULL);
    voice_server_detect_store_packet_callback_register(NULL);
    memset(&(voice_server_context.audio_decoder), 0, sizeof(VOICE_SERVER_DECODER_T));
    memset(&(voice_server_context.output_cfg), 0, sizeof(VOICE_SERVER_OUTPUT_CONFIG_T));

    voice_server_set_store_packet_status(VOICE_SERVER_DECODER_STORE_PACKET_STATUS_IDLE);
    voice_server_set_playback_status(VOICE_SERVER_DECODER_PLAYBACK_STATUS_IDLE);
    voice_server_set_status(VOICE_SERVER_DECODER_STATUS_NULL);
    voice_server_status_mutex_unlock();
    return 0;
}

int voice_server_stop(void)
{
    TRACE(0, "[VOICE][STOP]");
    int cnt = 0;

    voice_server_throughput_checker_stop();
    voice_server_set_status(VOICE_SERVER_DECODER_STATUS_STOP);

    cnt = 50;
    do {
        if (voice_server_get_playback_status() == VOICE_SERVER_DECODER_PLAYBACK_STATUS_IDLE){
            TRACE(0, "[VOICE][DEINIT]PLAYBACK_STATUS_IDLE cnt:%d", cnt);
            break;
        }else{
            osDelay(1);
        }
    }while(--cnt > 0);
    cnt = 50;
    do {
        if (voice_server_get_store_packet_status() == VOICE_SERVER_DECODER_STORE_PACKET_STATUS_IDLE){
            TRACE(0, "[VOICE][DEINIT] STORE_PACKET_STATUS_IDLE cnt:%d", cnt);
            break;
        }else{
            osDelay(1);
        }
    }while(--cnt > 0);

    return 0;
}

int voice_server_start(void)
{
    TRACE(0, "[VOICE][START]");
    voice_server_throughput_checker_start();
    voice_server_status_mutex_lock();
    voice_server_set_status(VOICE_SERVER_DECODER_STATUS_START);
    voice_server_status_mutex_unlock();
    return 0;
}

int voice_server_later_start_callback_register(VOICE_SERVER_LATER_START_CALLBACK callback)
{
    voice_server_status_mutex_lock();
    voice_server_later_start_callback = callback;
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_later_start(void)
{
    int ret = -1;
    if (voice_server_later_start_callback){
        ret = voice_server_later_start_callback();
    }
    return ret;
}

int voice_server_detect_next_packet_callback_register(VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK callback)
{
    voice_server_status_mutex_lock();
    voice_server_detect_next_packet_callback = callback;
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_detect_next_packet(uint8_t device_id, unsigned char *buf, unsigned int len)
{
    int ret = -1;
    if (voice_server_detect_next_packet_callback){
        ret = voice_server_detect_next_packet_callback(device_id, buf, len);
    }
    return ret;
}

int voice_server_detect_store_packet_callback_register(VOICE_SERVER_DETECT_NEXT_PACKET_CALLBACK callback)
{
    voice_server_status_mutex_lock();
    voice_server_store_packet_callback = callback;
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_store_packet_ntf_callback_register(VOICE_SERVER_STORE_DATA_NTF_CALLBACK callback)
{
    voice_server_status_mutex_lock();
    voice_server_store_packet_ntf_callback = callback;
    voice_server_status_mutex_unlock();

    return 0;
}

int voice_server_detect_first_packet(void)
{
    voice_server_status_mutex_lock();
    voice_server_context.need_detect_first_packet = true;
    voice_server_status_mutex_unlock();
    return 0;
}

int voice_server_detect_first_packet_clear(void)
{
    voice_server_status_mutex_lock();
    voice_server_context.need_detect_first_packet = false;
    voice_server_status_mutex_unlock();
    return 0;
}

int voice_server_discards_samples(uint32_t samples)
{
    return voice_server_context.audio_decoder.audio_discards_samples(samples);
}

int voice_server_convert_list_to_samples(uint32_t *samples)
{
    return voice_server_context.audio_decoder.audio_convert_list_to_samples(samples);
}

POSSIBLY_UNUSED static int voice_server_internal_lastframe_info_ptr_get(VOICE_SERVER_LASTFRAME_INFO_T **lastframe_info)
{
    int nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        *lastframe_info = &voice_server_lastframe_info;
    }else{
        *lastframe_info = NULL;
        nRet = -1;
    }

    return nRet;
}

int voice_server_lastframe_info_get(VOICE_SERVER_LASTFRAME_INFO_T *lastframe_info)
{
    int nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        voice_server_buffer_mutex_lock();
        memcpy(lastframe_info, &voice_server_lastframe_info, sizeof(VOICE_SERVER_LASTFRAME_INFO_T));
        voice_server_buffer_mutex_unlock();
    }else{
        memset(lastframe_info, 0, sizeof(VOICE_SERVER_LASTFRAME_INFO_T));
        nRet = -1;
    }

    return nRet;
}

int voice_server_decoder_internal_check_sum_reset(void)
{
    check_sum_seed = 0;
    return 0;
}

int voice_server_lastframe_info_reset_undecodeframe(void)
{
    int nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        voice_server_buffer_mutex_lock();
        voice_server_lastframe_info.undecode_frames = 0;
        voice_server_lastframe_info.undecode_max_frames = 0;
        voice_server_lastframe_info.undecode_min_frames = 0xffff;
        voice_server_decoder_internal_check_sum_reset();
        voice_server_lastframe_info.check_sum = 0;
        voice_server_buffer_mutex_unlock();
    }else{
        nRet = -1;
    }

    return nRet;
}

int voice_server_decoder_internal_lastframe_info_set(VOICE_SERVER_DECODER_LASTFRAME_INFO_T *lastframe_info)
{
    voice_server_buffer_mutex_lock();
    voice_server_lastframe_info.sequenceNumber        = lastframe_info->sequenceNumber;
    voice_server_lastframe_info.timestamp             = lastframe_info->timestamp;
    voice_server_lastframe_info.curSubSequenceNumber  = lastframe_info->curSubSequenceNumber;
    voice_server_lastframe_info.totalSubSequenceNumber= lastframe_info->totalSubSequenceNumber;
    voice_server_lastframe_info.frame_samples         = lastframe_info->frame_samples;
    voice_server_lastframe_info.list_samples          = lastframe_info->list_samples;
    voice_server_lastframe_info.decoded_frames        = lastframe_info->decoded_frames;
    voice_server_lastframe_info.undecode_frames       = lastframe_info->undecode_frames;

    voice_server_lastframe_info.undecode_max_frames =
        MAX(voice_server_lastframe_info.undecode_frames, voice_server_lastframe_info.undecode_max_frames);
    voice_server_lastframe_info.undecode_min_frames =
        MIN(voice_server_lastframe_info.undecode_frames, voice_server_lastframe_info.undecode_min_frames);

    voice_server_lastframe_info.stream_info           = lastframe_info->stream_info;
    voice_server_lastframe_info.check_sum             = lastframe_info->check_sum;
    voice_server_buffer_mutex_unlock();

    return 0;
}

int voice_server_synchronize_packet(VOICE_SERVER_SYNCFRAME_INFO_T *sync_info, uint32_t mask)
{
    int nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        voice_server_status_mutex_lock();
        if (voice_server_context.audio_decoder.audio_decoder_synchronize_packet) {
            nRet = voice_server_context.audio_decoder.audio_decoder_synchronize_packet(sync_info, mask);
        }
        voice_server_status_mutex_unlock();
    }else{
        nRet = -1;
    }

    return nRet;
}

int voice_server_decoder_headframe_info_get(VOICE_SERVER_HEADFRAME_INFO_T *headframe_info)
{
    int nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        if (voice_server_context.audio_decoder.audio_decoder_headframe_info_get) {
            nRet = voice_server_context.audio_decoder.audio_decoder_headframe_info_get(headframe_info);
        }
    }else{
        memset(headframe_info, 0, sizeof(VOICE_SERVER_HEADFRAME_INFO_T));
        nRet = -1;
    }

    return nRet;
}

int voice_server_refill_packet(void)
{
    int refill_cnt = 0;

#if defined(VOICE_SERVER_REFILL_AFTER_NO_CACHE)
    refill_cnt += voice_server_context.skip_frame_cnt_after_no_cache;
#endif
    refill_cnt += voice_server_context.mute_frame_cnt_after_no_cache;

    return refill_cnt;
}

bool voice_server_auto_synchronize_support(void)
{
    bool nRet = 0;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        voice_server_buffer_mutex_lock();
        nRet = voice_server_context.audio_decoder.auto_synchronize_support > 0 ? true: false;
        voice_server_buffer_mutex_unlock();
    }else{
        nRet = 0;
    }

    return nRet;
}

VOICE_SERVER_OUTPUT_CONFIG_T *voice_server_get_output_config(void)
{
    VOICE_SERVER_OUTPUT_CONFIG_T *output_config = NULL;

    if (voice_server_get_status() == VOICE_SERVER_DECODER_STATUS_START){
        voice_server_buffer_mutex_lock();
        output_config = &voice_server_context.output_cfg;
        voice_server_buffer_mutex_unlock();
    }else{
        output_config = NULL;
    }

    return output_config;
}

int voice_server_latency_factor_setlow(void)
{
    voice_server_latency_factor = VOICE_SERVER_LATENCY_LOW_FACTOR;
    return 0;
}

float voice_server_latency_factor_get(void)
{
    return voice_server_latency_factor;
}

int voice_server_latency_factor_status_get(VOICE_SERVER_LATENCY_STATUS_E *latency_status, float *more_latency_factor)
{
    if (voice_server_latency_factor == VOICE_SERVER_LATENCY_HIGH_FACTOR){
        *latency_status = VOICE_SERVER_LATENCY_STATUS_HIGH;
        *more_latency_factor = VOICE_SERVER_LATENCY_MORE_FACTOR;
    }else{
        *latency_status = VOICE_SERVER_LATENCY_STATUS_LOW;
        *more_latency_factor = 1.0f;
    }
    return 0;
}

float voice_server_get_sample_reference(void)
{
    TRACE(1,"voice_server_get_sample_reference:%d", (int32_t)(voice_server_context.output_cfg.factor_reference * 10000000));
    return voice_server_context.output_cfg.factor_reference;
}

void voice_server_set_freq(uint32_t freq)
{
    enum APP_SYSFREQ_FREQ_T configuredFreq = (enum APP_SYSFREQ_FREQ_T)freq;

    if (isInPostChoppingPeriod)
    {
        configuredFreq = APP_SYSFREQ_104M;
    }
    else
    {
#ifdef IS_USE_MIXING_FRQ_FOR_A2DP_STREAMING
        if (!isUseLowerA2dpFreq)
        {
            configuredFreq = APP_SYSFREQ_52M;
        }
#endif
    }

    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_SERVER, configuredFreq);
}

bool voice_server_retrigger_is_on_process(void)
{
    return voice_server_context.retrigger_onprocess;
}

void voice_server_retrigger_set_on_process(bool flag)
{
    voice_server_status_mutex_lock();
    voice_server_context.retrigger_onprocess = flag;
    voice_server_status_mutex_unlock();
    TRACE(0, "%s retrigger_onprocess %d", __func__, voice_server_context.retrigger_onprocess);
}

bool voice_server_is_underflow_in_processing(void)
{
    return voice_server_context.underflow_inprocess;
}
#endif
