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
#include "string.h"
#include "app_utils.h"
#include "app_thread.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_codec.h"
#include "hal_i2s.h"
#include "tgt_hardware.h"
#include "anc_process.h"
#include "audioflinger.h"
#include "hwtimer_list.h"
#include "audio_dump.h"
#include "speech_cfg.h"
#include "anc_assist.h"
#include "simo_fifo.h"
#include "app_anc_assist_core.h"
#include "app_anc_assist_comm.h"
#include "anc_assist_cmd.h"
#include "anc_assist_defs.h"
#include "app_anc_assist_tws_sync.h"
#include "assist/anc_assist_utils.h"
#include "anc_assist_mic.h"
#include "assist/anc_assist_resample.h"
#include "app_anc_assist_trigger.h"
#include "anc_assist_heap.h"
#include "app_anc_assist_cfg.h"
#include "app_anc.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#if defined(ANC_ASSIST_VPU_TDM)
#include "speech_bone_sensor.h"
#endif

//#ifndef ANC_ASSIST_ALGO_ON_DSP
//#define _LOOP_CNT_FIXED_MAX
//#endif

#ifdef AUDIO_MONITOR_ENABLE
#include "audio_monitor.h"
static uint32_t g_monitor_anc_assist_id = 0;
#endif

#define ANC_ASSIST_UPDATE_SYSFREQ

#define FRAME_LEN_16K      (120)
#define SAMPLE_RATE_16K    (16000)

#define SAMPLE_RATE_MAX     (ANC_ASSIST_SAMPLE_RATE_MAX)
#define _SAMPLE_BITS        (24)
#define _CHANNEL_NUM        (VOICE_ASSIST_ADC_CH_NUM)
#define _FRAME_LEN_AMX      (FRAME_LEN_16K * SAMPLE_RATE_MAX / SAMPLE_RATE_16K)
#define _LOOP_CNT           (2)

#define _PLAY_SAMPLE_RATE   (48000)
#define _PLAY_CHANNEL_NUM   (1)
#define _PLAY_FRAME_LEN     (FRAME_LEN_16K * _PLAY_SAMPLE_RATE / SAMPLE_RATE_16K)

#if _SAMPLE_BITS != 24
#pragma message ("APP ANC ASSIST: Just support 24 bits!!!")
#endif

//#define ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
//#define ANC_ASSIST_AUDIO_DUMP_16K

#ifdef ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
#define AUDIO_DUMP_LEN  (_FRAME_LEN_AMX * VOICE_ASSIST_ALGO_FRAME_CNT)
#elif defined (ANC_ASSIST_AUDIO_DUMP_16K)
#define AUDIO_DUMP_LEN  (FRAME_LEN_16K * VOICE_ASSIST_ALGO_FRAME_CNT)
#endif

#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
#include "audio_dump.h"
typedef short      _DUMP_PCM_T;
static _DUMP_PCM_T audio_dump_buf[AUDIO_DUMP_LEN];
#endif

typedef enum {
    _ASSIST_MSG_CLOSE = 0,
    _ASSIST_MSG_OPEN,
    _ASSIST_MSG_CLOSE_SPK,
    _ASSIST_MSG_SET_MODE,
    _ASSIST_MSG_USER_SUSPEND,
    _ASSIST_MSG_USER_RESET,
    _ASSIST_MSG_USER_CTRL_ALGO,
    _ASSIST_MSG_USER_CTRL_STREAM,
    _ASSIST_MSG_DEINIT,
} anc_assist_cmd_t;

typedef struct {
    anc_assist_user_t user;
    anc_assist_cmd_t  cmd;
    osThreadId thread_id;
    osSemaphoreId_t sem;   // NULL = async
    int32_t sync_result;
    // TODO : use heap
    uint32_t params[35];
} ANC_ASSIST_MESSAGE_T;

#ifdef ANC_ASSIST_FIFO_CORE
//fifo process
static float *assist_in_queue_buf[VOICE_ASSIST_CH_NUM] = {NULL};
#endif

#ifdef ANC_ASSIST_PROCESS_THREAD
#if (ANC_ASSIST_SAMPLE_RATE_MAX == 32000) || (ANC_ASSIST_SAMPLE_RATE_MAX == 48000)
#define EXT_HEAP_ENABLE_MULTI_HEAP
#define HEAP_BUFF_SIZE HEAP_RESAMPLE_BUFF_SIZE
#include "ext_heap.h"
static ALIGNED(4) uint8_t voice_assist_heap_buff[HEAP_BUFF_SIZE];
#endif

#define ANC_ASSIST_ALGO_FRAME_LEN        (_FRAME_LEN_AMX * VOICE_ASSIST_ALGO_FRAME_CNT)
static float g_process_buf[VOICE_ASSIST_CH_NUM][ANC_ASSIST_ALGO_FRAME_LEN];
static float *assist_process_buf[VOICE_ASSIST_CH_NUM] = {NULL};
#define ANC_ASSIST_PROCESS_MAIL_THD 0
static anc_assist_fifo_t *g_fifo = NULL;
#if defined(ANC_ASSIST_VPU_TDM)
int32_t _process_frame(float **adc_ch_buf, uint8_t adc_ch_num, float *vpu_mic, uint32_t frame_len);
#else
int32_t _process_frame(float **adc_ch_buf, uint8_t adc_ch_num, uint32_t frame_len);
#endif
#endif

#define ANC_ASSIST_SIGNAL_DEINIT        (0xFE)
#define ANC_ASSIST_SIGNAL_SET_MODE      (0xFF)
// Capture stream
#define AF_PINGPONG                           (2)
#define REASMPLE_MCPS                      (3)

#if (VOICE_ASSIST_USE_ADCX == 1)
#define STREAM_CAPTURE_ID            AUD_STREAM_ID_0
#else
#define STREAM_CAPTURE_ID            AUD_STREAM_ID_2
#endif

#ifdef VOICE_ASSIST_SYNC_MIC_AND_VPU
#define VPU_STREAM_CAPTURE_ID        HAL_I2S_ID_1
#endif

#define CODEC_CAPTURE_BUF_SIZE      (_FRAME_LEN_AMX * sizeof(_PCM_T) * _CHANNEL_NUM * AF_PINGPONG * _LOOP_CNT)
static uint8_t __attribute__((aligned(4))) codec_capture_buf[CODEC_CAPTURE_BUF_SIZE];

#define CAPTURE_BUF_LEN             (_FRAME_LEN_AMX * _LOOP_CNT)
static float capture_buf[_CHANNEL_NUM][CAPTURE_BUF_LEN];
#if defined(ANC_ASSIST_VPU_TDM)
static float capture_vpu_buf[CAPTURE_BUF_LEN];
#endif

// Play stream
#if defined(ANC_ASSIST_USE_INT_CODEC) || !defined(ANC_ASSIST_PILOT_TONE_ALWAYS_ON)
#define STREAM_PLAY_ID                  AUD_STREAM_ID_0
#define STREAM_PLAY_CODEC               AUD_STREAM_USE_INT_CODEC
#else
#define STREAM_PLAY_ID                  AUD_STREAM_ID_3
#define STREAM_PLAY_CODEC               AUD_STREAM_USE_INT_CODEC2
#endif

#if defined(ANC_ASSIST_PLAYBACK)
#define CODEC_PLAY_BUF_SIZE             (_PLAY_FRAME_LEN * sizeof(_PCM_T) * _PLAY_CHANNEL_NUM * AF_PINGPONG * _LOOP_CNT)
static uint8_t __attribute__((aligned(4))) codec_play_buf[CODEC_PLAY_BUF_SIZE];

#define PLAY_BUF_LEN                    (_PLAY_FRAME_LEN * _LOOP_CNT)
static float play_buf[PLAY_BUF_LEN];
static int32_t g_play_buf_size = CODEC_PLAY_BUF_SIZE;

static bool g_need_open_spk = true;
static bool g_spk_open_flag = false;

static uint32_t spk_cfg_old = 0;

static int32_t g_play_sample_rate = _PLAY_SAMPLE_RATE;
#endif

static int32_t g_sample_rate = SAMPLE_RATE_MAX;
static int32_t g_sample_bits = _SAMPLE_BITS;
static int32_t g_voice_assist_mic_opened_chan_num = _CHANNEL_NUM;
static int32_t g_frame_len = _FRAME_LEN_AMX;
static int32_t g_loop_cnt = _LOOP_CNT;
static int32_t g_capture_buf_size = CODEC_CAPTURE_BUF_SIZE;

static int32_t g_app_capture_sample_rate = SAMPLE_RATE_MAX;
static int32_t g_app_frame_len = _FRAME_LEN_AMX;

static enum APP_SYSFREQ_FREQ_T g_sys_freq = APP_SYSFREQ_32K;
static bool g_opened_flag = false;
static bool g_mode_switching_flag = false;
static anc_assist_mode_t g_anc_assist_mode = ANC_ASSIST_MODE_QTY;

static bool g_need_open_mic = true;
static bool g_mic_open_flag = false;
static bool g_mic_sample_rate_change_flag = false;
static uint32_t g_voice_assist_mic_cfg = 0;
#if defined(ANC_ASSIST_VPU_TDM)
static bool g_need_open_vpu = false;
static bool g_vpu_open_flag = false;
#endif

static voice_assist_user_info_t init_user_info[ANC_ASSIST_USER_MAX];
static uint8_t g_voice_assist_adc_ch_num = VOICE_ASSIST_ADC_CH_NUM;
static float *g_voice_assist_mic_buf[VOICE_ASSIST_ADC_CH_NUM] = {NULL};

#if defined(ANC_ASSIST_VPU_TDM)
static float *g_vpu_mic_buf = NULL;
#endif
static uint32_t mic_cfg_old = 0;
#if defined(ANC_ASSIST_VPU_TDM)
static uint32_t vpu_cfg_old = 0;
#endif

#ifdef ANC_ASSIST_ALGO_ON_DSP
app_anc_assist_core_share_info_t g_share_info;
#endif

static uint32_t g_user_status = 0;
static const voice_assist_algo_callback_t *g_user_algo_handler[ANC_ASSIST_USER_MAX] = {NULL};
static const voice_assist_stream_callback_t *g_user_stream_handler[ANC_ASSIST_USER_MAX] = {NULL};

static anc_assist_client_cfg g_anc_assist_cli_cfg = {
    .user_info = NULL,
    .fifo      = NULL,
    .fifo_num  = 0,
    .fifo_index = INVALIDE_VALUE,
#ifdef ANC_ASSIST_FIFO_CORE
    .cli_supply_fifo = true,
#else
    .cli_supply_fifo = false,
#endif
};

static void _open_mic(void);
static void _close_mic(void);
#if defined(ANC_ASSIST_VPU_TDM)
static void _open_vpu(void);
static void _close_vpu(void);
#endif
#if defined(ANC_ASSIST_PLAYBACK)
static void _open_spk(void);
static void _close_spk(void);
#endif

static int32_t _anc_assist_open_impl(anc_assist_user_t user);
static int32_t _anc_assist_close_impl(anc_assist_user_t user);
static int32_t app_anc_assist_direct_set_mode(anc_assist_mode_t mode);

#ifdef ANC_ASSIST_UPDATE_SYSFREQ
static void _anc_assist_update_sysfreq(void);
static void _anc_assist_sysfreq_print(void);
#endif

#define ANC_ASSIST_THREAD_STACK_SIZE   (1024 * 4)
static osThreadId anc_assist_thread_tid;
static void app_anc_assist_thread(void const *argument);
osThreadDef(app_anc_assist_thread, osPriorityAboveNormal, 1, ANC_ASSIST_THREAD_STACK_SIZE, "app_anc_assist");

#define ANC_ASSIST_MAILBOX_MAX          (20)
static osMailQId anc_assist_mailbox = NULL;
osMailQDef (anc_assist_mailbox, ANC_ASSIST_MAILBOX_MAX, ANC_ASSIST_MESSAGE_T);

osMutexId _anc_assist_mutex_id = NULL;
osMutexDef(_anc_assist_mutex);

void get_anc_assist_cfg(int *frame_size, int *sample_rate)
{
    *frame_size = g_frame_len;
    *sample_rate = g_sample_rate;
}

anc_assist_client_cfg *app_anc_assist_get_cli_cfg(void)
{
    return &g_anc_assist_cli_cfg;
}

voice_assist_user_info_t *get_user_info(anc_assist_user_t user)
{
    if (user < ANC_ASSIST_USER_MAX) {
        return &init_user_info[user];
    } else {
        TRACE(0, "[%s].. error: invalid user_index", __func__);
        return NULL;
    }
}

static void _anc_assist_create_lock(void)
{
    if (_anc_assist_mutex_id == NULL) {
        _anc_assist_mutex_id = osMutexCreate((osMutex(_anc_assist_mutex)));
    }
}

static void _anc_assist_lock(void)
{
    osMutexWait(_anc_assist_mutex_id, osWaitForever);
}

static void _anc_assist_unlock(void)
{
    osMutexRelease(_anc_assist_mutex_id);
}

#ifdef ANC_ASSIST_PLAYBACK
int32_t app_anc_assist_get_play_sample_rate(void)
{
    return g_play_sample_rate;
}
#endif

void app_anc_assist_get_cfg(int *frame_size, int *sample_rate, int *ch_num){

    *frame_size = g_frame_len;
    *sample_rate = g_sample_rate;
	*ch_num = MAX_REF_CHANNEL_NUM;
}

int32_t app_anc_assist_set_app_capture_info(uint32_t frame_len, int32_t sample_rate)
{
    g_app_frame_len = frame_len;
    g_app_capture_sample_rate = sample_rate;
    TRACE(0, "[%s]g_app_frame_len=%d ", __func__, g_app_frame_len);

    return 0;
}

int32_t app_anc_assist_get_mic_buf_index(uint32_t mic_map, uint32_t *mic_index)
{
    uint32_t cfg = g_voice_assist_mic_cfg;
    uint32_t index = 0;

    if (mic_index == NULL) {
        return -1;
    }

    while (cfg && (mic_map != 0)) {
        if (cfg & 0x01) {
            if (mic_map & 0x01) {
                *mic_index = index;
                return 0;
            }
            index++;
        }
        cfg >>= 1;
        mic_map >>= 1;
    }

    //TRACE(0, "[%s] WARNING mic_map not in  g_voice_assist_mic_cfg", __func__);

    return -2;
}

int32_t app_anc_assist_get_mic_opened_ch_num()
{
    return g_voice_assist_mic_opened_chan_num;
}

static uint32_t _get_mic_ch_map(uint32_t user_status)
{
    uint32_t mic_map = 0;
    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((user_status & (0x1 << i)) != 0) && (g_user_stream_handler[i] != NULL) && (g_user_stream_handler[i]->get_mic_cfg != NULL)) {
            mic_map |= g_user_stream_handler[i]->get_mic_cfg().mic_ch_map;
        }
    }
    mic_map &= AUD_CHANNEL_MAP_ALL;
    return mic_map;
}

uint32_t app_anc_assist_get_fs(anc_assist_user_t user)
{
    ASSERT(user < ANC_ASSIST_USER_MAX, "[%s] user (%d) not suppotted", __FUNCTION__, user);
    if ((g_user_stream_handler[user] != NULL) && (g_user_stream_handler[user]->get_mic_cfg != NULL)) {
        return g_user_stream_handler[user]->get_mic_cfg().fs;
    } else {
        TRACE(0, "WARNING  [%s]user=%d need register ", __func__, user);
        return 0;
    }
}

uint32_t app_anc_assist_get_current_max_fs(uint32_t user_status)
{
    uint32_t max_user_sample_rate = 0;

    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((user_status & (0x1 << i)) != 0) && (g_user_stream_handler[i] != NULL) && (g_user_stream_handler[i]->get_mic_cfg != NULL)) {
            /* fs==0: heartbeat-type user consumes no data, excluded from
             * the capture rate decision */
            if ((g_user_stream_handler[i]->get_mic_cfg().fs > max_user_sample_rate) &&
                (g_user_stream_handler[i]->get_mic_cfg().fs != 0)) {
                max_user_sample_rate = g_user_stream_handler[i]->get_mic_cfg().fs;
            }
        }
    }

    return max_user_sample_rate;
}

#if defined(ANC_ASSIST_VPU_TDM)
static uint32_t _get_vpu_ch_map(uint32_t user_status)
{
    uint32_t vpu_map = 0;
    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((user_status & (0x1 << i)) != 0) && (g_user_stream_handler[i] != NULL) && (g_user_stream_handler[i]->get_vpu_tdm_cfg != NULL)) {
            vpu_map |= g_user_stream_handler[i]->get_vpu_tdm_cfg();
        }
    }
    return vpu_map;
}
#endif

static uint32_t POSSIBLY_UNUSED _get_spk_ch_map(uint32_t user_status)
{
    uint32_t spk_ch = 0;

    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((user_status & (0x1 << i)) != 0) && (g_user_stream_handler[i] != NULL) && (g_user_stream_handler[i]->get_spk_ch_map != NULL)) {
            spk_ch |= g_user_stream_handler[i]->get_spk_ch_map();
        }
    }

    return spk_ch;
}

int32_t anc_assist_dsp_send_result_to_apply(anc_assist_user_t user, uint8_t *buf, uint32_t len,  uint32_t cmd)
{
    g_user_stream_handler[user]->result_handler(buf, len, NULL, 0);

    return 0;
}

static int32_t update_stream_cfg(uint32_t user_status)
{
    _anc_assist_lock();
    g_need_open_mic = true;
#if defined(ANC_ASSIST_PLAYBACK)
    g_need_open_spk = true;
#endif
    g_loop_cnt      = _LOOP_CNT;
    g_sample_rate   = app_anc_assist_get_current_max_fs(user_status);
    /* All opened users are heartbeat-type (fs==0): fall back to the
     * default 16K capture rate */
    if (g_sample_rate == 0) {
        g_sample_rate = SAMPLE_RATE_16K;
    }

    enum AUD_IO_PATH_T app_path = AUD_IO_PATH_NULL;

#if defined(ANC_ASSIST_VPU_TDM)
    if (_get_vpu_ch_map(user_status) == 1) {
        g_need_open_vpu = true;
    } else {
        g_need_open_vpu = false;
    }
#endif

    if (g_anc_assist_mode == ANC_ASSIST_MODE_STANDALONE) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_STANDALONE", __func__);
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_PHONE_CALL) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_PHONE_CALL", __func__);
#if (VOICE_ASSIST_USE_ADCX == 1)
        g_need_open_mic = false;
        // g_loop_cnt = 2;
        g_loop_cnt = 1;
        app_path = AUD_INPUT_PATH_MAINMIC;
        g_sample_rate = g_app_capture_sample_rate;
        g_frame_len = g_app_frame_len;
#endif
#if defined(ANC_ASSIST_VPU_TDM)
        g_need_open_vpu = false;
#endif
#if defined(ANC_ASSIST_USE_INT_CODEC) && defined(ANC_ASSIST_PLAYBACK)
        g_need_open_spk = false;
#endif
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_RECORD) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_RECORD", __func__);
        g_need_open_mic = false;
#if defined(ANC_ASSIST_VPU_TDM)
        g_need_open_vpu = false;
#endif
        // g_loop_cnt = 2;
        g_sample_rate = AUD_SAMPRATE_48000;
        app_path = AUD_INPUT_PATH_ASRMIC;
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_MUSIC", __func__);
        // g_loop_cnt = 3;
#if defined(ANC_ASSIST_USE_INT_CODEC) && defined(ANC_ASSIST_PLAYBACK)
        g_need_open_spk = false;
#endif
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC_AAC) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_MUSIC_AAC", __func__);
#if defined(ANC_ASSIST_USE_INT_CODEC) && defined(ANC_ASSIST_PLAYBACK)
        g_need_open_spk = false;
#endif
        // g_loop_cnt = 3;
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC_SBC) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_MUSIC_SBC", __func__);
#if defined(ANC_ASSIST_USE_INT_CODEC) && defined(ANC_ASSIST_PLAYBACK)
        g_need_open_spk = false;
#endif
        // g_loop_cnt = 2;
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_NONE) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_NONE", __func__);
        g_need_open_mic = false;
#if defined(ANC_ASSIST_VPU_TDM)
        g_need_open_vpu = false;
#endif
#if defined(ANC_ASSIST_PLAYBACK)
        g_need_open_spk = false;
#endif
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_LE_CALL) {
        TRACE(0, "[%s] ANC_ASSIST_MODE_LE_CALL", __func__);
#if (VOICE_ASSIST_USE_ADCX == 1)
        g_need_open_mic = false;
        app_path = AUD_INPUT_PATH_MAINMIC;
        g_loop_cnt = 1;
        g_sample_rate = g_app_capture_sample_rate;
        g_frame_len = g_app_frame_len;
#endif
#if defined(ANC_ASSIST_VPU_TDM)
        g_need_open_vpu = false;
#endif
#ifdef ANC_ASSIST_USE_INT_CODEC
       g_need_open_spk = false;
#endif
    } else {
        ASSERT(0, "[%s] g_anc_assist_mode(%d) is invalid!", __func__, g_anc_assist_mode);
    }

    uint32_t _anc_mic_ch_map = _get_mic_ch_map(user_status);
    if (app_path == AUD_IO_PATH_NULL) {
        anc_assist_mic_update_anc_cfg(_anc_mic_ch_map, 0);
        anc_assist_mic_set_app_cfg(AUD_IO_PATH_NULL);
        g_voice_assist_mic_opened_chan_num = anc_assist_mic_get_ch_num(AUD_INPUT_PATH_ANC_ASSIST);
        g_voice_assist_mic_cfg = anc_assist_mic_get_cfg(AUD_INPUT_PATH_ANC_ASSIST);
    } else {
        anc_assist_mic_set_anc_cfg(AUD_INPUT_PATH_ANC_ASSIST, 0);
        anc_assist_mic_set_app_cfg(app_path);
        g_voice_assist_mic_opened_chan_num = anc_assist_mic_get_ch_num(app_path);
        g_voice_assist_mic_cfg = anc_assist_mic_get_cfg(app_path);
    }

#if defined(ANC_ASSIST_PLAYBACK)
    if (_get_spk_ch_map(user_status) == 0) {
        g_need_open_spk = false;
    }
#endif

#if defined(_LOOP_CNT_FIXED_MAX)
    g_loop_cnt = _LOOP_CNT;
#endif

    if ((g_anc_assist_mode != ANC_ASSIST_MODE_LE_CALL) && (g_anc_assist_mode != ANC_ASSIST_MODE_PHONE_CALL)) {
        g_frame_len = FRAME_LEN_16K * (g_sample_rate / SAMPLE_RATE_16K);
    }

    if (g_voice_assist_mic_opened_chan_num == 0) {
        g_need_open_mic = false;
        TRACE(0, "[%s] g_voice_assist_mic_opened_chan_num = %d, dont need open mic!", __func__, g_voice_assist_mic_opened_chan_num);
    }

    g_capture_buf_size = g_frame_len * sizeof(_PCM_T) * g_voice_assist_mic_opened_chan_num * AF_PINGPONG * g_loop_cnt;
#if defined(ANC_ASSIST_PLAYBACK)
    g_play_buf_size = (CODEC_PLAY_BUF_SIZE / _LOOP_CNT) * g_loop_cnt;
#endif

#if defined(ANC_ASSIST_VPU_TDM)
    TRACE(0, "[%s] Need to open vpu: %d", __func__, g_need_open_vpu);
#endif
    TRACE(0, "[%s] Need to open MIC: %d", __func__, g_need_open_mic);
#if defined(ANC_ASSIST_PLAYBACK)
    TRACE(0, "[%s] Need to open SPK: %d", __func__, g_need_open_spk);
#endif
    TRACE(0, "[%s] fs: %d, chan_num:%d,loop_cnt:%d,frame_len=%d", __func__, g_sample_rate, g_voice_assist_mic_opened_chan_num, g_loop_cnt, g_frame_len);
    _anc_assist_unlock();

    return 0;
}

#ifdef VOICE_ASSIST_WD_ENABLED
static void update_trigger_status(void)
{
    app_anc_assist_trigger_init();

    if (g_mic_open_flag) {
        af_stream_start(STREAM_CAPTURE_ID, AUD_STREAM_CAPTURE);
    }

#if defined(ANC_ASSIST_PLAYBACK)
    if (g_spk_open_flag) {
        af_stream_start(STREAM_PLAY_ID, AUD_STREAM_PLAYBACK);
    }
#endif
}
#endif

static int32_t update_codec_status(anc_assist_user_t user, uint32_t user_status, bool on)
{
    // MIC
    uint32_t mic_cfg_new = _get_mic_ch_map(user_status);
    // VPU
#if defined(ANC_ASSIST_VPU_TDM)
    uint32_t vpu_cfg_new = _get_vpu_ch_map(user_status);
#endif

#if defined(ANC_ASSIST_PLAYBACK)
    uint32_t spk_cfg_new = _get_spk_ch_map(user_status);
#endif

    if (!on) {
        // SPK
#if defined(ANC_ASSIST_PLAYBACK)
        if (spk_cfg_old != spk_cfg_new) {
            if (g_spk_open_flag) {
                _close_spk();
            }
        }
#endif

#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        if ((mic_cfg_old != mic_cfg_new) || (g_mic_sample_rate_change_flag == true)) {
#endif
            if (g_mic_open_flag) {
                _close_mic();
            }
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        }
#endif

#if defined(ANC_ASSIST_VPU_TDM)
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        if (vpu_cfg_old != vpu_cfg_new) {
#endif
            if (g_vpu_open_flag) {
                _close_vpu();
            }
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        }
#endif
#endif
    } else {
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        if ((mic_cfg_old != mic_cfg_new) || (g_mic_sample_rate_change_flag == true)) {
#endif
            if (mic_cfg_new) {
                _open_mic();
            }
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        }
#endif

#if defined(ANC_ASSIST_VPU_TDM)
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        if (vpu_cfg_old != vpu_cfg_new) {
#endif
            if (vpu_cfg_new) {
                _open_vpu();
            }
#ifndef VOICE_ASSIST_SYNC_MIC_AND_VPU
        }
#endif
        vpu_cfg_old = vpu_cfg_new;
#endif

#if defined(ANC_ASSIST_PLAYBACK)
        if (spk_cfg_old != spk_cfg_new) {
            if (spk_cfg_new) {
                _open_spk();
            }
        }
#endif

#ifdef VOICE_ASSIST_WD_ENABLED
        if (mic_cfg_old != mic_cfg_new && spk_cfg_old != spk_cfg_new) {
            if((spk_cfg_new)||(mic_cfg_new))
                update_trigger_status();
        }
#endif

#if defined(ANC_ASSIST_PLAYBACK)
        spk_cfg_old = spk_cfg_new;
#endif
        mic_cfg_old = mic_cfg_new;
    }

    return 0;
}

static int anc_assist_mailbox_put(ANC_ASSIST_MESSAGE_T *msg_src)
{
    osStatus status = osOK;

    ANC_ASSIST_MESSAGE_T *msg = (ANC_ASSIST_MESSAGE_T *)osMailAlloc(anc_assist_mailbox, 0);

    if (!msg) {
        osEvent evt;
        TRACE(0, "[ANC_ASSIST] osMailAlloc error dump");
        for (uint8_t i = 0; i < ANC_ASSIST_MAILBOX_MAX; i++)
        {
            evt = osMailGet(anc_assist_mailbox, 0);
            if (evt.status == osEventMail) {
                TRACE(5, "cnt: %d user: %d cmd: %d params: %d, %d",
                      i,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->user,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->cmd,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->params[0],
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->params[1]);
            } else {
                TRACE(2, "cnt:%d %d", i, evt.status);
                break;
            }
        }
        TRACE(0, "osMailAlloc error dump end");
        ASSERT(0, "[ANC_ASSIST] osMailAlloc error");
    } else {
        memcpy(msg, msg_src, sizeof(ANC_ASSIST_MESSAGE_T));
        status = osMailPut(anc_assist_mailbox, msg);
        if (osOK != status) {
            TRACE(2, "[%s] WARNING: failed: %d", __func__, status);
        }
    }

    return (int)status;
}

static int anc_assist_mailbox_get(ANC_ASSIST_MESSAGE_T **msg)
{
    int ret = 0;
    osEvent evt;
    evt = osMailGet(anc_assist_mailbox, osWaitForever);

    if (evt.status == osEventMail) {
        *msg = (ANC_ASSIST_MESSAGE_T *)evt.value.p;
    } else {
        ret = -1;
    }

    return ret;
}

static int anc_assist_mailbox_free(ANC_ASSIST_MESSAGE_T *msg)
{
    osStatus status;

    status = osMailFree(anc_assist_mailbox, msg);
    if (osOK != status) {
        TRACE(2, "[%s] WARNING: failed: %d", __func__, status);
    }

    return (int)status;
}

#if defined(ANC_ASSIST_ALGO_ON_DSP)
static int anc_assist_share_info(anc_assist_user_t user, uint32_t sample_rate, uint32_t mic_cfg, uint32_t ch_num)
{
    TRACE(3, "rate = %d. mic_cfg=%d ch_num=%d", sample_rate, mic_cfg, ch_num);

    g_share_info.sample_rate = sample_rate;
    g_share_info.mic_cfg = mic_cfg;
    g_share_info.mic_ch_num = ch_num;
    app_anc_assist_core_share_info(user, (uint8_t*)&g_share_info, sizeof(g_share_info));

    return 0;
}
#endif

static int app_anc_assist_msg_thread_handler(ANC_ASSIST_MESSAGE_T *msg_body)
{
    uint32_t cmd = msg_body->cmd;
    anc_assist_user_t user = msg_body->user;

    TRACE(3, "[%s] user: %d, cmd :%d", __func__, user, cmd);

    mic_cfg_old = _get_mic_ch_map(g_user_status);
#if defined(ANC_ASSIST_VPU_TDM)
    vpu_cfg_old = _get_vpu_ch_map(g_user_status);
#endif
#if defined(ANC_ASSIST_PLAYBACK)
    spk_cfg_old = _get_spk_ch_map(g_user_status);
#endif

    switch (cmd) {
        case _ASSIST_MSG_CLOSE:
        case _ASSIST_MSG_OPEN: {
            bool open_opt = cmd;    // _ASSIST_MSG_CLOSE: 0, _ASSIST_MSG_OPEN: 1
            uint32_t user_status_old = g_user_status;
            uint32_t user_status_new = 0;

            if (((g_user_status & (0x1 << user)) != 0) && (open_opt == true)) {
                TRACE(2, "[%s] user(%d) is opened", __func__, user);
                return 0;
            } else if (((g_user_status & (0x1 << user)) == 0) && (open_opt == false)) {
                TRACE(2, "[%s] user(%d) is closed", __func__, user);
                return 0;
            }

            if (open_opt == true) {
                user_status_new = user_status_old | (0x1 << user);
            } else {
                user_status_new = user_status_old & ~(0x1 << user);
            }

            TRACE(0, "[%s] opt: %d, old: 0x%x, new: 0x%x", __func__, open_opt, user_status_old, user_status_new);

            if (app_anc_assist_get_current_max_fs(user_status_old) != app_anc_assist_get_current_max_fs(user_status_new)) {
                g_mic_sample_rate_change_flag = true;
            } else {
                g_mic_sample_rate_change_flag = false;
            }

            if (user_status_old != user_status_new) {

                if ((user_status_old == 0) && (user_status_new != 0)) {
                    // Open
                    update_stream_cfg(user_status_new);
                    // TODO: tidy
                    app_anc_assist_core_open(user);
                    _anc_assist_open_impl(user);
                } else if ((user_status_old != 0) && (user_status_new == 0)) {
                    // Close
                    _anc_assist_close_impl(user);
                    app_anc_assist_core_close(user);
                } else {
                    // Update
                    update_codec_status(user, user_status_new, false);
                    update_stream_cfg(user_status_new);
                    if (open_opt) {
                        app_anc_assist_core_open(user);
                        if ((user <= ANC_ASSIST_USER_MAX) && (g_user_algo_handler[user] != NULL) && (g_user_algo_handler[user]->open != NULL)) {
                            g_user_algo_handler[user]->open();
                        }
                    } else {
                        app_anc_assist_core_close(user);
                        if ((user <= ANC_ASSIST_USER_MAX) && (g_user_algo_handler[user] != NULL) && (g_user_algo_handler[user]->close != NULL)) {
                            g_user_algo_handler[user]->close();
                        }
                    }
                    update_codec_status(user, user_status_new, true);
                }

                // Save parameters
                g_user_status = user_status_new;
                _anc_assist_update_sysfreq();
                _anc_assist_sysfreq_print();
#if defined(ANC_ASSIST_ALGO_ON_DSP)
                anc_assist_share_info(user, g_sample_rate, g_voice_assist_mic_cfg, g_voice_assist_mic_opened_chan_num);
#endif
            }
            break;
        }
        case _ASSIST_MSG_SET_MODE:
            app_anc_assist_direct_set_mode(msg_body->params[0]);
            osSignalSet(msg_body->thread_id, ANC_ASSIST_SIGNAL_SET_MODE);
            osThreadYield();
#if defined(ANC_ASSIST_ALGO_ON_DSP)
            anc_assist_share_info(user, g_sample_rate, g_voice_assist_mic_cfg, g_voice_assist_mic_opened_chan_num);
#endif
            break;
        case _ASSIST_MSG_USER_SUSPEND:
#ifdef ANC_ASSIST_ALGO_ON_DSP
            app_anc_assist_core_suspend_users(msg_body->params[0], msg_body->params[1]);
#endif
            break;
        case _ASSIST_MSG_USER_RESET:
#ifdef ANC_ASSIST_ALGO_ON_DSP
            app_anc_assist_core_reset(user);
#endif
            break;
        case _ASSIST_MSG_USER_CTRL_ALGO: {
            uint32_t ctrl = msg_body->params[0];
            if (!(g_user_status & (0x1 << user))) {
                TRACE(0, "[%s] Warning, user is not opend! g_user: 0x%x, user: %d, ctrl: %d", __func__, g_user_status, user, ctrl);
                break;
            }
            uint32_t len = msg_body->params[1];
            uint32_t ctrl_type = msg_body->params[2];
            uint8_t *buf = NULL;
            if (ctrl_type == ANC_ASSIST_CTRL_TYPE_PTR) {
                buf = (uint8_t *)msg_body->params[3];
            } else {
                buf = (uint8_t *)&(msg_body->params[3]);
            }
#ifdef ANC_ASSIST_ALGO_ON_DSP
            app_anc_assist_core_ctrl(user, ctrl, ctrl_type, buf, len);
#endif
            if (g_user_algo_handler[user] && g_user_algo_handler[user]->ctrl) {
                g_user_algo_handler[user]->ctrl(ctrl, buf, len);
            }
            break;
        }
        case _ASSIST_MSG_USER_CTRL_STREAM: {
            if (!(g_user_status & (0x1 << user))) {
                TRACE(0, "[%s] Warning, user is not opend! g_user: 0x%x, user: %d", __func__, g_user_status, user);
                break;
            }
            update_codec_status(user, g_user_status, false);
            update_stream_cfg(g_user_status);
            update_codec_status(user, g_user_status, true);
            break;
        }
        case _ASSIST_MSG_DEINIT: {
            for (int32_t i = ANC_ASSIST_USER_MAX - 1; i >= 0; i--) {
                if (g_user_status & (0x1 << i)) {
                    if (g_user_algo_handler[i] != NULL && g_user_algo_handler[i]->close != NULL) {
                        g_user_algo_handler[i]->close();
                    }
                }
            }
            g_user_status = 0;
            if (g_opened_flag) {
                _anc_assist_close_impl(ANC_ASSIST_USER_MAX + 1);
            }
            osSignalSet(msg_body->thread_id, ANC_ASSIST_SIGNAL_DEINIT);
            break;
        }
        default:
            ASSERT(0, "[%s] cmd is invalid: %d", __func__, cmd);
            break;
    }
    if (msg_body->sem) {
        osSemaphoreRelease(msg_body->sem);
    }

    return 0;
}

#ifdef ANC_ASSIST_FIFO_CORE
static void anc_assist_simo_fifo_init(anc_assist_fifo_t *fifo)
{
    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
        fifo->voice_assist_adc_fifo_mem[i] = (uint8_t *)ADDR_CPU_TO_DEV(assist_in_queue_buf[i]);
    }

#if defined(ANC_ASSIST_VPU_TDM)
    fifo->voice_assist_vpu_fifo_mem = (uint8_t *)ADDR_CPU_TO_DEV(assist_in_queue_buf[VOICE_ASSIST_CH_NUM - 1]);
#endif

    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
        simo_fifo_init(&fifo->voice_assist_adc_fifo[i], fifo->voice_assist_adc_fifo_mem[i], ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
    }

#if defined(ANC_ASSIST_VPU_TDM)
    simo_fifo_init(&fifo->voice_assist_vpu_fifo, fifo->voice_assist_vpu_fifo_mem, ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
#endif

    TRACE(3, "[%s] fifo addr: %p, size: %d", __func__, fifo, fifo->voice_assist_adc_fifo[g_voice_assist_adc_ch_num-1].size);
}
#endif

static void app_anc_assist_thread(void const *argument)
{
    ANC_ASSIST_MESSAGE_T *msg_p = NULL;

#ifdef ANC_ASSIST_PROCESS_THREAD
    float *adc_ch_buf[VOICE_ASSIST_ADC_CH_NUM];
#endif

    while(1) {
        if (!anc_assist_mailbox_get(&msg_p)) {
            app_anc_assist_msg_thread_handler(msg_p);
            anc_assist_mailbox_free(msg_p);

#ifdef ANC_ASSIST_PROCESS_THREAD
            ANC_ASSIST_LOG_D("[%s].. g_user_status=%d,cli fifo idx=%d", __func__, g_user_status, g_anc_assist_cli_cfg.fifo_index);
            while (g_user_status != 0 && (g_anc_assist_cli_cfg.fifo_index != INVALIDE_VALUE) && (g_voice_assist_mic_opened_chan_num != 0)) {
                if (simo_fifo_len(&(g_anc_assist_cli_cfg.fifo->voice_assist_adc_fifo[g_voice_assist_adc_ch_num - 1]), g_anc_assist_cli_cfg.fifo_index) >= ((g_sample_rate / 16000 * FRAME_LEN_16K) * VOICE_ASSIST_ALGO_FRAME_CNT * (sizeof(float)))) {

                    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
                        adc_ch_buf[i] = assist_process_buf[i];
                    }

                    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
                        simo_fifo_get(&(g_fifo->voice_assist_adc_fifo[i]), (uint8_t *)adc_ch_buf[i], ((g_sample_rate / 16000 * FRAME_LEN_16K) * VOICE_ASSIST_ALGO_FRAME_CNT * (sizeof(float))), g_anc_assist_cli_cfg.fifo_index);
                    }
#if defined(ANC_ASSIST_VPU_TDM)
                    simo_fifo_get(&(g_fifo->voice_assist_vpu_fifo), (uint8_t *)assist_process_buf[VOICE_ASSIST_CH_NUM - 1], (FRAME_LEN_16K * VOICE_ASSIST_ALGO_FRAME_CNT * (sizeof(float))), g_anc_assist_cli_cfg.fifo_index);
#endif

                    _process_frame(adc_ch_buf, g_voice_assist_adc_ch_num,
#if defined(ANC_ASSIST_VPU_TDM)
                                    (float *)assist_process_buf[VOICE_ASSIST_CH_NUM - 1],
#endif
                                    (g_sample_rate / 16000 * FRAME_LEN_16K) * VOICE_ASSIST_ALGO_FRAME_CNT);

                    if (osMailGetCount(anc_assist_mailbox) > 0) {
                        break;
                    }
                } else {
                    osDelay(3);
                    if (osMailGetCount(anc_assist_mailbox) > 0) {
                        break;
                    }
                }
            }
#endif
        }
    }
}

#ifdef ANC_ASSIST_ALGO_ON_DSP
static int32_t app_anc_assist_result_handler(uint8_t *buf, uint16_t len)
{
    ANC_ASSIST_RPC_T *rpc_cfg = (ANC_ASSIST_RPC_T *)buf;
    g_user_stream_handler[rpc_cfg->user]->result_handler(rpc_cfg->ctrl_buf, rpc_cfg->ctrl_buf_len, NULL, 0);

    return 0;
}
#endif

int32_t app_anc_assist_init(void)
{
#ifdef ANC_ASSIST_ALGO_ON_DSP
    app_anc_assist_core_init();
#endif
    osStatus status;
    g_opened_flag = false;
    g_mode_switching_flag = false;
    g_anc_assist_mode = ANC_ASSIST_MODE_STANDALONE;

    for (uint8_t i = 0; i < VOICE_ASSIST_ADC_CH_NUM; i++) {
        g_voice_assist_mic_buf[i] = capture_buf[i];
    }
#if defined(ANC_ASSIST_VPU_TDM)
    g_vpu_mic_buf = capture_vpu_buf;
#endif

    g_user_status = 0;
    for (uint32_t i = 0; i<ANC_ASSIST_USER_MAX; i++) {
        g_user_algo_handler[i] = NULL;
    }
// TODO: use internal macro
#ifdef CPU_TO_DEV_ADDR_REMAP
    g_anc_assist_cli_cfg.user_info = (voice_assist_user_info_t *)addr_remap_cpu_to_dev((uint32_t)init_user_info);
#else
    g_anc_assist_cli_cfg.user_info = init_user_info;
#endif

    anc_assist_heap_init();

    for(uint32_t ch = 0; ch < VOICE_ASSIST_CH_NUM; ch++) {
        ANC_ASSIST_LOG_D("MIC_MAX = %d", VOICE_ASSIST_CH_NUM);
#ifdef ANC_ASSIST_PROCESS_THREAD
        assist_process_buf[ch] = g_process_buf[ch];
#endif
#ifdef ANC_ASSIST_FIFO_CORE
        assist_in_queue_buf[ch] = (float *)anc_assist_heap_callloc(ASSIST_QUEUE_BUF_PCM_NUM, sizeof(float));
        ASSERT(assist_in_queue_buf[ch] != NULL, "assist_in_queue_buf is malloc error");
        memset((uint8_t *)assist_in_queue_buf[ch], 0, ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
#endif
    }

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    ext_heap_init(voice_assist_heap_buff);
    anc_assist_resample_init(SAMPLE_RATE_MAX, ANC_ASSIST_ALGO_FRAME_LEN, &ext_allocator);
#endif

#ifdef ANC_ASSIST_FIFO_CORE
    g_fifo = (anc_assist_fifo_t*)anc_assist_heap_callloc(1, sizeof(anc_assist_fifo_t));
    anc_assist_simo_fifo_init(g_fifo);
#endif
    g_anc_assist_cli_cfg.fifo = ADDR_CPU_TO_DEV(g_fifo);

    _anc_assist_create_lock();
    anc_assist_mic_reset();

    if (anc_assist_mailbox != NULL) {
        TRACE(1, "[%s] Mailbox is not NULL. Cnt: %d", __func__, osMailGetCount(anc_assist_mailbox));
        // status = osMailDelete(anc_assist_mailbox);
        // ASSERT(status == osOK, "[%s] Can not create mailbox", __func__);
        anc_assist_mailbox = NULL;
    }

    anc_assist_mailbox = osMailCreate(osMailQ(anc_assist_mailbox), NULL);
    ASSERT(anc_assist_mailbox != NULL, "[%s] Can not create mailbox", __func__);

    if (anc_assist_thread_tid != NULL) {
        TRACE(1, "[%s] Thread is not NULL", __func__);
        status = osThreadTerminate(anc_assist_thread_tid);
        ASSERT(status == osOK, "[%s] Can not create thread. status: %d", __func__, status);
        anc_assist_thread_tid = NULL;
    }
    anc_assist_thread_tid = osThreadCreate(osThread(app_anc_assist_thread), NULL);
    ASSERT(anc_assist_thread_tid != NULL, "[%s] Can not create thread", __func__);

    app_voice_assist_tws_sync_init();
#ifdef ANC_ASSIST_ALGO_ON_DSP
    anc_assist_cmd_received_client_cb_register(app_anc_assist_result_handler);
#endif

    ANC_ASSIST_LOG_I("Init cfg: max sample rate=%d, frame cnt=%d, fifo cnt=%d",
                    ANC_ASSIST_SAMPLE_RATE_MAX,
                    VOICE_ASSIST_ALGO_FRAME_CNT,
                    VOICE_ASSIST_ALGO_FIFO_CNT);

    return 0;
}

int32_t app_anc_assist_deinit(void)
{
    if (g_opened_flag) {
        ANC_ASSIST_MESSAGE_T msg;
        memset(&msg, 0, sizeof(msg));
        msg.cmd = _ASSIST_MSG_DEINIT;
        msg.thread_id = osThreadGetId();

        osSignalClear(osThreadGetId(), ANC_ASSIST_SIGNAL_DEINIT);
        anc_assist_mailbox_put(&msg);

        osEvent evt = osSignalWait(ANC_ASSIST_SIGNAL_DEINIT, 2000);
        if (evt.status == osEventTimeout) {
            TRACE(1, "[%s] WARNING: Timeout, force cleanup", __func__);
            g_user_status = 0;
            g_opened_flag = false;
        }
    }

#ifdef ANC_ASSIST_ALGO_ON_DSP
    app_anc_assist_core_deinit();
#endif

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    anc_assist_resample_deinit(SAMPLE_RATE_MAX);
    ext_heap_deinit();
#endif
    return 0;
}

uint8_t *voice_assist_get_user_ptr(const uint8_t *name)
{
    for (uint8_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (strcmp((const char *)init_user_info[i].user_name, (const char *)name) == 0) {
            return init_user_info[i].user_ptr;
        }
    }

    return NULL;
}

uint32_t *voice_assist_get_user_mic_cfg(const uint8_t *name)
{
    for (uint8_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (strcmp((const char *)init_user_info[i].user_name, (const char *)name) == 0) {
            return init_user_info[i].user_mic_cfg;
        }
    }

    return NULL;
}

int32_t app_voice_assist_dsp_register(uint32_t *user, const uint8_t *name, voice_assist_user_register_cfg* voice_assist_callback)
{
    TRACE(0, "[%s] user: %d", __func__, *user);
    g_user_algo_handler[*user] = voice_assist_callback->assist_algo_dsp;

    return 0;
}

voice_assist_user_info_t *app_anc_assist_get_user_index(void)
{
    return init_user_info;
}

int32_t app_voice_assist_stream_register(const uint8_t* user_name, voice_assist_user_register_cfg* cfg, uint8_t *user_ptr, uint32_t *user_mic_cfg)
{
    static uint32_t init_index = 0;
    init_user_info[init_index].user_name = user_name;
    init_user_info[init_index].user_ptr = ADDR_CPU_TO_DEV(user_ptr);
    init_user_info[init_index].user_mic_cfg = ADDR_CPU_TO_DEV(user_mic_cfg);
    init_user_info[init_index].core_client = cfg->user_cli_core;
    init_user_info[init_index].core_server = cfg->user_srv_core;
    g_user_stream_handler[init_index] = cfg->voice_assist_callback;

    TRACE(0,"[%s] i = %d user_name = %s", __func__, init_index, init_user_info[init_index].user_name);

    return init_index++;
}

app_voice_assist_result_handler_t app_anc_assist_get_result_register(anc_assist_user_t user)
{
    ASSERT(user < ANC_ASSIST_USER_MAX, "[%s] user (%d) not suppotted", __FUNCTION__, user);
    return g_user_stream_handler[user]->result_handler;
}

app_voice_assist_sync_info_t app_anc_assist_get_user_sync_handler(anc_assist_user_t user)
{
    ASSERT(user < ANC_ASSIST_USER_MAX, "[%s] user (%d) not suppotted", __FUNCTION__, user);
    return g_user_stream_handler[user]->sync_info;
}

// TODO: Currently, just used by sco. Can extend
uint32_t app_anc_assist_get_mic_ch_num(enum AUD_IO_PATH_T path)
{
    return anc_assist_mic_get_ch_num(path);
}

uint32_t app_anc_assist_get_mic_ch_map(enum AUD_IO_PATH_T path)
{
    return anc_assist_mic_get_cfg(path);
}

int32_t app_anc_assist_parser_app_mic_buf(void *buf, uint32_t *len)
{
    _anc_assist_lock();
    anc_assist_mic_parser_app_buf(buf, len, capture_buf, sizeof(capture_buf));
    _anc_assist_unlock();

    return 0;
}

static bool _need_switch_mode(anc_assist_mode_t old_mode, anc_assist_mode_t new_mode)
{
#ifndef ANC_ASSIST_USE_INT_CODEC
    if ((old_mode == ANC_ASSIST_MODE_STANDALONE)    &&
        (new_mode == ANC_ASSIST_MODE_MUSIC)) {
            return false;
    }

    if ((old_mode == ANC_ASSIST_MODE_MUSIC)         &&
        (new_mode == ANC_ASSIST_MODE_STANDALONE)) {
            return false;
    }

    if ((old_mode == ANC_ASSIST_MODE_STANDALONE)    &&
        (new_mode == ANC_ASSIST_MODE_MUSIC_AAC)     &&
        (g_loop_cnt == 3)) {
            return false;
    }

    if ((old_mode == ANC_ASSIST_MODE_STANDALONE)    &&
        (new_mode == ANC_ASSIST_MODE_MUSIC_SBC)     &&
        (g_loop_cnt == 2)) {
            return false;
    }

    if ((old_mode == ANC_ASSIST_MODE_MUSIC_AAC)     &&
        (new_mode == ANC_ASSIST_MODE_STANDALONE)) {
            return false;
    }

    if ((old_mode == ANC_ASSIST_MODE_MUSIC_SBC)     &&
        (new_mode == ANC_ASSIST_MODE_STANDALONE)) {
            return false;
    }
#endif

    return true;
}

static int32_t app_anc_assist_direct_set_mode(anc_assist_mode_t mode)
{
    TRACE(0, "[%s] %d --> %d", __func__, g_anc_assist_mode, mode);

    if (g_anc_assist_mode == mode) {
        TRACE(0, "[%s] WARNING: Same mode = %d", __func__, mode);
        return 1;
    }

    g_anc_assist_mode = mode;
#if (VOICE_ASSIST_USE_ADCX == 1)
    if (g_opened_flag) {
        TRACE(0, "[%s] ------ START ------", __func__);
        _anc_assist_close_impl(ANC_ASSIST_USER_MAX + 1);
        update_stream_cfg(g_user_status);
        _anc_assist_open_impl(ANC_ASSIST_USER_MAX + 1);
        TRACE(0, "[%s] ------ END ------", __func__);
    } else {
        update_stream_cfg(g_user_status);
    }
#endif

    return 0;
}

int32_t app_anc_assist_set_playback_info(int32_t sample_rate)
{
#if defined(ANC_ASSIST_USE_INT_CODEC) && defined(ANC_ASSIST_PLAYBACK)
    g_play_sample_rate = (sample_rate == 0) ? _PLAY_SAMPLE_RATE : sample_rate;
#else
    TRACE(1, "[%s] No need to set playback info when use DAC2", __FUNCTION__);
#endif
    return 0;
}

int32_t app_anc_assist_is_runing(void)
{
    return g_opened_flag;
}

static int32_t _anc_assist_open_impl(anc_assist_user_t user)
{
    TRACE(0, "[%s] ...", __func__);

    if (g_opened_flag == true) {
        TRACE(0, "[%s] WARNING: g_opened_flag is true", __func__);
        return 1;
    }

    // Temporary
    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_104M);

    _anc_assist_lock();


    if ((user <= ANC_ASSIST_USER_MAX) && (g_user_algo_handler[user] != NULL) && (g_user_algo_handler[user]->open != NULL)) {
        g_user_algo_handler[user]->open();
    }

#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
    audio_dump_init(AUDIO_DUMP_LEN, sizeof(_DUMP_PCM_T), 2);
#endif

    g_opened_flag = true;
    _anc_assist_unlock();

    _open_mic();
#if defined(ANC_ASSIST_VPU_TDM)
    _open_vpu();
#endif
#if defined(ANC_ASSIST_PLAYBACK)
    _open_spk();
#endif

    _anc_assist_update_sysfreq();
    _anc_assist_sysfreq_print();

    return 0;
}

static int32_t _anc_assist_close_impl(anc_assist_user_t user)
{
    TRACE(0, "[%s] ...", __func__);

    if (g_opened_flag == false) {
        TRACE(0, "[%s] WARNING: g_opened_flag is false", __func__);
        return 1;
    }

    // Temporary
    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_104M);

#if defined(ANC_ASSIST_PLAYBACK)
    _close_spk();
#endif
#if defined(ANC_ASSIST_VPU_TDM)
    _close_vpu();
#endif
    _close_mic();

#ifdef VOICE_ASSIST_WD_ENABLED
    app_anc_assist_trigger_deinit();
#endif

    _anc_assist_lock();
    g_opened_flag = false;

    //attention : shoule check,set mode dont reset user
    if ((user <= ANC_ASSIST_USER_MAX) && (g_user_algo_handler[user] != NULL) && (g_user_algo_handler[user]->close != NULL)) {
        g_user_algo_handler[user]->close();
    }

    _anc_assist_unlock();

    g_sys_freq = APP_SYSFREQ_32K;
    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, g_sys_freq);

#if defined(ENABLE_CALCU_CPU_FREQ_LOG)
    TRACE(0, "[%s] Sys freq[%d]: %d", __func__, g_sys_freq, hal_sys_timer_calc_cpu_freq(5, 0));
#endif

    return 0;
}

static int32_t anc_assist_send_msg(ANC_ASSIST_MESSAGE_T *msg, anc_assist_sync_mode_t sync, uint32_t timeout_ms)
{
    osSemaphoreId_t sem = NULL;

    if (sync == ANC_ASSIST_SYNC) {
        sem = osSemaphoreNew(1, 0, NULL);
        if (!sem) {
            TRACE(0, "[%s] send msg error: -1!", __func__);
            return -1;
        }
        msg->sem = sem;
        if (timeout_ms == 0) {
            timeout_ms = ANC_ASSIST_SYNC_DEFAULT_TIMEOUT_MS;
        }
    } else {
        msg->sem = NULL;
    }

    anc_assist_mailbox_put(msg);

    if (sync == ANC_ASSIST_SYNC) {
        if (osSemaphoreAcquire(sem, timeout_ms) != osOK) {
            osSemaphoreDelete(sem);
            TRACE(0, "[%s] send msg error: -2!", __func__);
            return -2; // timeout
        }
        osSemaphoreDelete(sem);
        return msg->sync_result;
    }

    return 0;
}

int32_t app_anc_assist_open_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms)
{
    ANC_ASSIST_MESSAGE_T msg;
    TRACE(0, "[%s] g_user: 0x%x, user: %d", __func__, g_user_status, user);

    memset(&msg, 0, sizeof(msg));
    msg.user = user;
    msg.cmd = _ASSIST_MSG_OPEN;
    anc_assist_send_msg(&msg, mode, timeout_ms);

    return 0;
}

int32_t app_anc_assist_close_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms)
{
    ANC_ASSIST_MESSAGE_T msg;
    TRACE(0, "[%s] g_user: 0x%x, user: %d", __func__, g_user_status, user);

    memset(&msg, 0, sizeof(msg));
    msg.user = user;
    msg.cmd = _ASSIST_MSG_CLOSE;
    anc_assist_send_msg(&msg, mode, timeout_ms);

    return 0;
}

int32_t app_anc_assist_reset_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms)
{
    ANC_ASSIST_MESSAGE_T msg;
    TRACE(0, "[%s] g_user: 0x%x, user: %d", __func__, g_user_status, user);

    memset(&msg, 0, sizeof(msg));
    msg.user = user;
    msg.cmd = _ASSIST_MSG_USER_RESET;
    anc_assist_send_msg(&msg, mode, timeout_ms);

    return 0;
}

int32_t app_anc_assist_ctrl_stream_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms,
                                    uint32_t ctrl, uint32_t ctrl_type, uint8_t *buf, uint32_t len)
{
    ANC_ASSIST_MESSAGE_T msg;
    TRACE(0, "[%s] g_user: 0x%x, user: %d, ctrl: %d", __func__, g_user_status, user, ctrl);
    ASSERT(sizeof(msg.params) >= sizeof(ctrl) + sizeof(len) + len, "[%s] Invalid len: %d", __func__, len);

    memset(&msg, 0, sizeof(msg));
    msg.user = user;
    msg.cmd = _ASSIST_MSG_USER_CTRL_STREAM;
    msg.params[0] = ctrl;
    msg.params[1] = len;
    msg.params[2] = ctrl_type;
    if (ctrl_type == ANC_ASSIST_CTRL_TYPE_PTR) {
        msg.params[3] = (uint32_t)buf;
    } else {
        memcpy(&msg.params[3], buf, len);
    }
    anc_assist_send_msg(&msg, mode, timeout_ms);

    return 0;
}

int32_t app_anc_assist_ctrl_algo_ex(anc_assist_user_t user, anc_assist_sync_mode_t mode, uint32_t timeout_ms,
                                     uint32_t ctrl, uint32_t ctrl_type, uint8_t *buf, uint32_t len)
{
    ANC_ASSIST_MESSAGE_T msg;
    TRACE(0, "[%s] g_user: 0x%x, user: %d, ctrl: %d", __func__, g_user_status, user, ctrl);
    ASSERT(sizeof(msg.params) >= sizeof(ctrl) + sizeof(len) + len, "[%s] Invalid len: %d", __func__, len);

    memset(&msg, 0, sizeof(msg));
    msg.user = user;
    msg.cmd = _ASSIST_MSG_USER_CTRL_ALGO;
    msg.params[0] = ctrl;
    msg.params[1] = len;
    msg.params[2] = ctrl_type;
    if (ctrl_type == ANC_ASSIST_CTRL_TYPE_PTR) {
        msg.params[3] = (uint32_t)buf;
        TRACE(0, "enable_list int ptr = %x", msg.params[3]);
    } else {
        memcpy(&msg.params[3], buf, len);
    }
    anc_assist_send_msg(&msg, mode, timeout_ms);

    return 0;
}

int32_t app_anc_assist_set_mode(anc_assist_mode_t mode)
{
    ANC_ASSIST_MESSAGE_T msg;
    osEvent evt;

    if (g_anc_assist_mode == mode) {
        TRACE(0, "[%s] WARNING: Same mode = %d", __func__, mode);
        return 1;
    }

    if (_need_switch_mode(g_anc_assist_mode, mode) == false) {
        g_anc_assist_mode = mode;
#ifdef ANC_ASSIST_UPDATE_SYSFREQ
        if (g_opened_flag) {
            _anc_assist_update_sysfreq();
            _anc_assist_sysfreq_print();
        }
#endif
        return 0;
    }

    TRACE(1, "[%s] Start", __FUNCTION__);
    g_mode_switching_flag = true;
    memset(&msg, 0, sizeof(msg));
    msg.user = ANC_ASSIST_USER_MAX;
    msg.cmd = _ASSIST_MSG_SET_MODE;
    msg.thread_id = osThreadGetId();
    msg.params[0] = mode;

    osSignalClear(osThreadGetId(), ANC_ASSIST_SIGNAL_SET_MODE);
    anc_assist_mailbox_put(&msg);
    osThreadSetPriority(anc_assist_thread_tid, osPriorityRealtime);

    evt = osSignalWait(ANC_ASSIST_SIGNAL_SET_MODE, 2000);
    if (evt.status == osEventSignal) {
        if (evt.value.signals & ANC_ASSIST_SIGNAL_SET_MODE) {
            TRACE(1, "[%s] OK", __FUNCTION__);
        }
    } else if (evt.status == osEventTimeout) {
        TRACE(1, "[%s] WARNING: Timeout", __FUNCTION__);
        app_anc_assist_direct_set_mode(mode);
    }

    osThreadSetPriority(anc_assist_thread_tid, osPriorityAboveNormal);
    g_mode_switching_flag = false;

    return 0;
}

#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
static void anc_assist_audio_dump(float **adc_ch_buf)
{
    uint32_t dump_ch = 0;
    audio_dump_clear_up();
    // TODO: Use capture buf

    uint32_t ff_ch_index = 0;
    app_anc_assist_get_mic_buf_index(ANC_FF_MIC_CH_L, &ff_ch_index);
    if(ff_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[ff_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }

    uint32_t talk_ch_index = 0;
    app_anc_assist_get_mic_buf_index(ANC_TALK_MIC_CH, &talk_ch_index);
    if(talk_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[talk_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }


    audio_dump_run();
}
#endif

static bool voice_assist_need_resample()
{
    if (g_sample_rate != 16000) {
        for (uint16_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
            if ((g_user_status & (0x1 << i)) && (app_anc_assist_get_fs(i) == 16000)) {
                return true;
                break;
            }
        }
    }

    return false;
}

int32_t POSSIBLY_UNUSED _process_frame(float **adc_ch_buf, uint8_t adc_ch_num,
#if defined(ANC_ASSIST_VPU_TDM)
                                       float *vpu_mic,
#endif
                                       uint32_t frame_len)
{
    anc_assist_frame_data_t process_frame_date;
    process_frame_date.adc_ch_buf = adc_ch_buf;
    process_frame_date.adc_ch_num = adc_ch_num;
#if defined(ANC_ASSIST_VPU_TDM)
    process_frame_date.vpu_mic = vpu_mic;
#endif
    process_frame_date.frame_len = frame_len;

#ifdef ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
    anc_assist_audio_dump(process_frame_date.adc_ch_buf);
#endif

    for (uint16_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((g_user_status & (0x1 << i)) != 0) && (g_user_algo_handler[i] != NULL) && (g_user_algo_handler[i]->cap_process != NULL)) {
            /* fs==0: heartbeat-type user reads no data, invoked
             * periodically in the native-rate branch */
            if ((app_anc_assist_get_fs(i) == 48000) || (app_anc_assist_get_fs(i) == 32000) || (app_anc_assist_get_fs(i) == 0)) {
                g_user_algo_handler[i]->cap_process(&process_frame_date);
            }
        }
    }

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    if (voice_assist_need_resample()) {
        anc_assist_resample_process((float *)g_process_buf, frame_len, frame_len);
    }
#endif

    process_frame_date.frame_len = frame_len / (g_sample_rate / 16000);

#if defined (ANC_ASSIST_AUDIO_DUMP_16K)
    anc_assist_audio_dump(process_frame_date.adc_ch_buf);
#endif

    for (uint16_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((g_user_status & (0x1 << i)) != 0) && (g_user_algo_handler[i] != NULL) && (g_user_algo_handler[i]->cap_process != NULL)) {
            if (app_anc_assist_get_fs(i) == 16000) {
                g_user_algo_handler[i]->cap_process(&process_frame_date);
            }
        }
    }

    return 0;
}

static uint32_t g_fifo_total_cnt = 0;
static uint32_t g_fifo_overflow_cnt = 0;

/* If check_len != other_len happen always, it's better to clear fifo on M55*/
static void check_fifo_pcm_len(void)
{
    uint32_t check_len = 0;
    uint32_t other_len = 0;

    if (g_fifo_total_cnt % 400 == 0) {
        check_len = simo_fifo_get_free_space(&(g_fifo->voice_assist_adc_fifo[g_voice_assist_adc_ch_num - 1]));

        for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
            other_len = simo_fifo_get_free_space(&(g_fifo->voice_assist_adc_fifo[i]));
            if (check_len != other_len) {
                TRACE(3, "[%s] WARNING:adc_fifo %d != %d; i = %d", __func__, check_len, other_len, i);
            }
        }

#ifdef ANC_ASSIST_VPU_TDM
        other_len = simo_fifo_get_free_space(&g_fifo->voice_assist_vpu_fifo);
        if (check_len != other_len) {
            //if sample_rate=32000 vpu is always 16000 then check_len != other_len
            //TRACE(3, "[%s] WARNING: vpu_fifo %d != %d", __func__, check_len, other_len);
        }
#endif
    }
}

void app_anc_assist_process_put_data(float *in_buf[], uint32_t frame_len)
{
    if (g_fifo == NULL) {
        if (g_anc_assist_cli_cfg.fifo != NULL) {
            g_fifo = g_anc_assist_cli_cfg.fifo;
            TRACE(0,"[%s].. g.fifo = %p", __func__, g_anc_assist_cli_cfg.fifo);
        } else {
            TRACE(1, "[%s] g_fifo is NULL", __func__);
        }
        return;
    }

    uint32_t len = frame_len * sizeof(float);
    if (simo_fifo_get_free_space(&g_fifo->voice_assist_adc_fifo[g_voice_assist_adc_ch_num - 1]) >= len) {
        for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
            simo_fifo_put(&g_fifo->voice_assist_adc_fifo[i], (uint8_t *)in_buf[i], len);
        }
#ifdef ANC_ASSIST_VPU_TDM
        simo_fifo_put(&g_fifo->voice_assist_vpu_fifo, (uint8_t *)in_buf[VOICE_ASSIST_CH_NUM - 1], len / ((g_sample_rate / 16000)));
#endif
    } else {
        // TRACE(0, "[%s] Input buffer is overflow", __FUNCTION__);
        simo_fifo_check_in_out(&g_fifo->voice_assist_adc_fifo[g_voice_assist_adc_ch_num - 1], "ANC ASSIST Input buffer overflow");
        g_fifo_overflow_cnt++;
    }
    g_fifo_total_cnt++;

    check_fifo_pcm_len();
}

static void app_anc_assist_send_data_to_dsp(float *in_buf[], uint32_t frame_len)
{
    app_anc_assist_process_put_data(in_buf, frame_len);
}

static void app_anc_assist_core_process(float *in_buf[],  uint32_t frame_len)
{
    if ((g_user_status == 0)) {
        return;
    }

    app_anc_assist_send_data_to_dsp(in_buf, frame_len);
}

extern bool infrasound_fadeout_flag;

static int32_t app_anc_assist_process_impl(bool pcm_interval,void *buf, uint32_t len)
{
    _anc_assist_lock();
    uint32_t pcm_len = len / sizeof(_PCM_T);
    uint32_t frame_len = pcm_len / g_voice_assist_mic_opened_chan_num;
    void *pcm_buf = buf;

#ifndef ANC_ASSIST_PROCESS_THREAD
    uint32_t offset = 0;
    uint32_t loop_cnt = frame_len / g_frame_len;
#endif

    if (g_opened_flag == false) {
        TRACE(1, "[%s] WARNING: g_opened_flag is false", __func__);
        _anc_assist_unlock();
        return -1;
    }

    if (g_mode_switching_flag == true) {
        TRACE(1, "[%s] mode is switching", __func__);
        _anc_assist_unlock();
        return -1;
    }

    if (frame_len != g_frame_len*g_loop_cnt) {
        TRACE(0, "WARNING: pcm_len=%d, frame_len=%d", pcm_len, frame_len);
        TRACE(0, "WARNING: g_voice_assist_mic_opened_chan_num=%d, g_frame_len=%d, g_loop_cnt=%d",  g_voice_assist_mic_opened_chan_num, g_frame_len, g_loop_cnt);
        _anc_assist_unlock();
        return -2;
    }

    // TRACE(3, "[%s] len = %d, loop_cnt = %d", __func__, len, g_loop_cnt);
#if (VOICE_ASSIST_USE_ADCX == 1)
    if (g_anc_assist_mode == ANC_ASSIST_MODE_PHONE_CALL) {
        anc_assist_mic_parser_anc_buf(pcm_interval, AUD_INPUT_PATH_MAINMIC, (float *)capture_buf, CAPTURE_BUF_LEN, pcm_buf, pcm_len);
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_LE_CALL) {
        anc_assist_mic_parser_anc_buf(pcm_interval, AUD_INPUT_PATH_MAINMIC, (float *)capture_buf, CAPTURE_BUF_LEN, pcm_buf, pcm_len);
    } else {
        anc_assist_mic_parser_anc_buf(pcm_interval, AUD_INPUT_PATH_ANC_ASSIST, (float *)capture_buf, CAPTURE_BUF_LEN, pcm_buf, pcm_len);
    }
#else
    anc_assist_mic_parser_anc_buf(pcm_interval, AUD_INPUT_PATH_ANC_ASSIST, (float *)capture_buf, CAPTURE_BUF_LEN, pcm_buf, pcm_len);
#endif

#if defined(ANC_ASSIST_VPU_TDM)
    if (g_vpu_open_flag) {
        int32_t vpu_frame_len = frame_len;
        vpu_frame_len = frame_len / (g_sample_rate / 16000);

        speech_bone_sensor_get_data(g_vpu_mic_buf, vpu_frame_len, 2, 24);
        int32_t *buf32 = (int32_t *)g_vpu_mic_buf;
        for (int32_t i = 0; i < vpu_frame_len; i++) {
            g_vpu_mic_buf[i] = (float)buf32[i];
        }
    }
#endif

    _anc_assist_unlock();

#if defined(ANC_ASSIST_PROCESS_THREAD) || defined(ANC_ASSIST_ON_DSP)
    float *in_buf[VOICE_ASSIST_CH_NUM] = {NULL};

    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
        in_buf[i] = g_voice_assist_mic_buf[i];
    }

#if defined(ANC_ASSIST_VPU_TDM)
    in_buf[VOICE_ASSIST_CH_NUM - 1] = g_vpu_mic_buf;
#endif
#endif

    app_anc_assist_core_process(in_buf, frame_len);

#ifndef ANC_ASSIST_PROCESS_THREAD
    for (uint32_t cnt = 0; cnt < loop_cnt; cnt++) {
        float *adc_ch_buf[VOICE_ASSIST_ADC_CH_NUM];

        for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
            adc_ch_buf[i] = g_voice_assist_mic_buf[i] + offset;
        }

        _process_frame(adc_ch_buf, g_voice_assist_adc_ch_num,
#if defined(ANC_ASSIST_VPU_TDM)
                    g_vpu_mic_buf + offset,
#endif
                    g_frame_len);
        offset += g_frame_len;
    }
#endif

    return 0;
}

int32_t app_anc_assist_process(void *buf, uint32_t len)
{
    app_anc_assist_process_impl(false, buf, len);

    return 0;
}

int32_t app_anc_assist_process_interval(void *buf, uint32_t len)
{
    app_anc_assist_process_impl(true, buf, len);

    return 0;
}

static uint32_t codec_capture_stream_callback(uint8_t *buf, uint32_t len)
{
#ifdef AUDIO_MONITOR_ENABLE
    audio_monitor_process(g_monitor_anc_assist_id, buf, len);
#endif
    app_anc_assist_process(buf, len);

    return len;
}

#if defined(ANC_ASSIST_PLAYBACK)
extern void voice_assist_anc_playback_handler(float *play_buf, uint16_t block_len);
static uint32_t codec_play_stream_callback(uint8_t *buf, uint32_t len)
{
    uint32_t pcm_len = len / sizeof(_PCM_T);
    uint32_t frame_len = pcm_len;
    _PCM_T *pcm_buf = (_PCM_T *)buf;

#ifndef ANC_ASSIST_ALGO_ON_DSP
    voice_assist_anc_playback_handler(play_buf, frame_len);
#endif

    for (int32_t i=0; i<frame_len; i++) {
        pcm_buf[i] = (_PCM_T)play_buf[i];
    }

#ifdef VOICE_ASSIST_WD_ENABLED
    for (int32_t i=0; i<ARRAY_SIZE(local_96kHz_pcm_data); i++) {
        pcm_buf[i] = speech_ssat_int24(pcm_buf[i] + (int32_t)(ULTRASOUND_VOL * (local_96kHz_pcm_data[i] << 8)));
    }
#endif

   return len;
}

#if defined(ANC_ASSIST_USE_INT_CODEC)
static uint32_t codec_play_merge_pilot_data_q15(uint8_t *buf, uint32_t len, enum AUD_CHANNEL_NUM_T channel_num)
{
    uint32_t pcm_len = len / sizeof(int16_t);
    uint32_t remain_len = pcm_len;
    int16_t *pcm_buf = (int16_t *)buf;

    while (remain_len) {
        uint32_t block_len = MIN(PLAY_BUF_LEN, remain_len / channel_num);

#ifndef ANC_ASSIST_ALGO_ON_DSP
        voice_assist_anc_playback_handler(play_buf, block_len);
#endif

        arm_scale_f32(play_buf, 1.f / (1 << 8), play_buf, block_len);

        if (channel_num == AUD_CHANNEL_NUM_1) {
            for (int32_t i = 0; i < block_len; i++) {
                pcm_buf[i] = speech_ssat_int16(pcm_buf[i]+ (int16_t)play_buf[i]);
            }
            pcm_buf += block_len;
        } else {
            for (int32_t i = 0, j = 0; j < block_len; i += 2, j++) {
                pcm_buf[i] = speech_ssat_int16(pcm_buf[i] + (int16_t)play_buf[j]);
                pcm_buf[i + 1] = speech_ssat_int16(pcm_buf[i + 1] + (int16_t)play_buf[j]);
            }
            pcm_buf += block_len * 2;
        }

        remain_len -= block_len * channel_num;
    }

    return len;
}

static uint32_t codec_play_merge_pilot_data_q23(uint8_t *buf, uint32_t len, enum AUD_CHANNEL_NUM_T channel_num)
{
    uint32_t pcm_len = len / sizeof(int32_t);
    uint32_t remain_len = pcm_len;
    int32_t *pcm_buf = (int32_t *)buf;

    while (remain_len) {
        uint32_t block_len = MIN(PLAY_BUF_LEN, remain_len / channel_num);
#ifndef ANC_ASSIST_ALGO_ON_DSP
        voice_assist_anc_playback_handler(play_buf, block_len);
#endif

        if (channel_num == AUD_CHANNEL_NUM_1) {
            for (int32_t i=0; i<block_len; i++) {
                pcm_buf[i] = speech_ssat_int24(pcm_buf[i]+ (_PCM_T)play_buf[i]);
            }
            pcm_buf += block_len;
        } else {
            for (int32_t i = 0, j = 0; j < block_len; i += 2, j++) {
                pcm_buf[i] = speech_ssat_int24(pcm_buf[i] + (_PCM_T)play_buf[j]);
                pcm_buf[i + 1] = speech_ssat_int24(pcm_buf[i + 1] + (_PCM_T)play_buf[j]);
            }
            pcm_buf += block_len * 2;
        }

        remain_len -= block_len * channel_num;
    }

    return len;
}

uint32_t codec_play_merge_pilot_data(uint8_t *buf, uint32_t len, void *cfg)
{
    struct AF_STREAM_CONFIG_T *config = (struct AF_STREAM_CONFIG_T *)cfg;

    if (config->bits == AUD_BITS_16) {
        return codec_play_merge_pilot_data_q15(buf, len, config->channel_num);
    } else if (config->bits == AUD_BITS_24) {
        return codec_play_merge_pilot_data_q23(buf, len, config->channel_num);
    } else {
        ASSERT(0, "[%s] bits(%d) not supported", __FUNCTION__, config->bits);
    }
}
#endif
#endif

extern int32_t voice_assist_fir_lms_set_echo_cfg(void);
static void _open_mic(void)
{
    if (g_mic_open_flag == true) {
        TRACE(0, "[%s] WARNING: MIC is opened", __func__);
        return;
    }

#ifdef VOICE_ASSIST_SYNC_MIC_AND_VPU
    if (g_need_open_mic && g_need_open_vpu) {
#if (VOICE_ASSIST_USE_ADCX == 1)
        hal_codec_sw_sync_cap_open();
#elif (VOICE_ASSIST_USE_ADCX == 2)
        hal_codec_sw_sync_cap2_open();
#elif (VOICE_ASSIST_USE_ADCX == 3)
        hal_codec_sw_sync_cap3_open();
#endif
        hal_i2s_enable_delay(VPU_STREAM_CAPTURE_ID);
    }
#endif

    if (g_need_open_mic) {
        af_set_priority(AF_USER_VOICE_ASSIST, osPriorityHigh);
        struct AF_STREAM_CONFIG_T stream_cfg;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num     = (enum AUD_CHANNEL_NUM_T)g_voice_assist_mic_opened_chan_num;
        stream_cfg.sample_rate     = (enum AUD_SAMPRATE_T)g_sample_rate;
        stream_cfg.bits         = (enum AUD_BITS_T)g_sample_bits;
        stream_cfg.vol             = 12;
        stream_cfg.chan_sep_buf = false;
#if (VOICE_ASSIST_USE_ADCX == 1)
        stream_cfg.device       = AUD_STREAM_USE_INT_CODEC;
#elif (VOICE_ASSIST_USE_ADCX == 2)
        stream_cfg.device       = AUD_STREAM_USE_INT_CODEC2;
#elif (VOICE_ASSIST_USE_ADCX == 3)
        stream_cfg.device       = AUD_STREAM_USE_INT_CODEC3;
#endif
        stream_cfg.io_path      = AUD_INPUT_PATH_ANC_ASSIST;
        stream_cfg.channel_map    = anc_assist_mic_get_cfg(AUD_INPUT_PATH_ANC_ASSIST);
        stream_cfg.handler      = codec_capture_stream_callback;
        stream_cfg.data_size    = g_capture_buf_size;
        stream_cfg.data_ptr     = codec_capture_buf;

        TRACE(0, "[%s] sample_rate:%d, data_size:%d", __func__, stream_cfg.sample_rate, stream_cfg.data_size);

#ifdef AUDIO_MONITOR_ENABLE
        g_monitor_anc_assist_id = audio_monitor_open("ANC_ASSIST MT: ", AUDIO_MONITOR_HEAD, stream_cfg.bits, 10, 15, 3000);
#endif

        af_stream_open(STREAM_CAPTURE_ID, AUD_STREAM_CAPTURE, &stream_cfg);
#ifndef VOICE_ASSIST_WD_ENABLED
        af_stream_start(STREAM_CAPTURE_ID, AUD_STREAM_CAPTURE);
#endif

#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
    voice_assist_fir_lms_set_echo_cfg();
#endif
        g_mic_open_flag = true;
    }
}

#if defined(ANC_ASSIST_VPU_TDM)
static void _open_vpu(void)
{
    if (g_vpu_open_flag == true) {
        TRACE(0, "[%s] WARNING: VPU is opened", __func__);
        return;
    }

    if (g_need_open_vpu) {
        speech_bone_sensor_open(16000, FRAME_LEN_16K * g_loop_cnt); //bone sensor set 16k
        TRACE(0, "[%s]: frame_len %d...", __func__, FRAME_LEN_16K * g_loop_cnt);
        speech_bone_sensor_start();
        g_vpu_open_flag = true;
    }

#ifdef VOICE_ASSIST_SYNC_MIC_AND_VPU
    if(g_need_open_mic && g_need_open_vpu) {
        int lock = int_lock();
        hal_i2s_enable(VPU_STREAM_CAPTURE_ID);
        hal_i2s_disable_delay(VPU_STREAM_CAPTURE_ID);
        hal_sys_timer_delay_us(200);
#if (VOICE_ASSIST_USE_ADCX == 1)
        hal_codec_sw_sync_cap_enable();
        hal_codec_sw_sync_cap_close();
#elif (VOICE_ASSIST_USE_ADCX == 2)
        hal_codec_sw_sync_cap2_enable();
        hal_codec_sw_sync_cap2_close();
#elif (VOICE_ASSIST_USE_ADCX == 3)
        hal_codec_sw_sync_cap3_enable();
        hal_codec_sw_sync_cap3_close();
#endif
        int_unlock(lock);
    }
#endif
}
#endif

static void _close_mic(void)
{
    if (g_mic_open_flag == false) {
        TRACE(0, "[%s] WARNING: MIC is closed", __func__);
        return;
    }

    TRACE(0, "[%s] ...", __func__);
    af_stream_stop(STREAM_CAPTURE_ID, AUD_STREAM_CAPTURE);
    af_stream_close(STREAM_CAPTURE_ID, AUD_STREAM_CAPTURE);
    af_set_priority(AF_USER_VOICE_ASSIST, osPriorityAboveNormal);

    g_mic_open_flag = false;
}

#if defined(ANC_ASSIST_VPU_TDM)
static void _close_vpu(void)
{
    if (g_vpu_open_flag == false) {
        TRACE(0, "[%s] WARNING: vpu is closed", __func__);
        return;
    }
    speech_bone_sensor_stop();
    speech_bone_sensor_close();
    g_vpu_open_flag = false;
}
#endif

#if defined(ANC_ASSIST_PLAYBACK)
static void _open_spk(void)
{
    if (g_spk_open_flag == true) {
        TRACE(0, "[%s] WARNING: SPK is opened", __func__);
        return;
    }

    if (g_need_open_spk) {
        struct AF_STREAM_CONFIG_T stream_cfg;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)AUD_CHANNEL_MAP_CH0;
        stream_cfg.sample_rate = _PLAY_SAMPLE_RATE;
        stream_cfg.bits = AUD_BITS_24;
        stream_cfg.vol = TGT_VOLUME_LEVEL_MAX;
        stream_cfg.chan_sep_buf = false;
        stream_cfg.device       = STREAM_PLAY_CODEC;
        stream_cfg.handler      = codec_play_stream_callback;
        stream_cfg.data_size    = g_play_buf_size;
        stream_cfg.data_ptr     = codec_play_buf;

        TRACE(0, "[%s] sample_rate:%d, data_size:%d", __func__, stream_cfg.sample_rate, stream_cfg.data_size);

        af_stream_open(STREAM_PLAY_ID, AUD_STREAM_PLAYBACK, &stream_cfg);

       af_stream_start(STREAM_PLAY_ID, AUD_STREAM_PLAYBACK);

        g_spk_open_flag = true;
    }
}

extern uint32_t voice_assist_pilot_set_play_fadeout(void);
static void _close_spk(void)
{
    if (g_spk_open_flag == false) {
        TRACE(0, "[%s] WARNING: SPK is closed", __func__);
        return;
    }

    voice_assist_pilot_set_play_fadeout();

    TRACE(0, "[%s] ...", __func__);
    af_stream_stop(STREAM_PLAY_ID, AUD_STREAM_PLAYBACK);
    af_stream_close(STREAM_PLAY_ID, AUD_STREAM_PLAYBACK);

    g_spk_open_flag = false;
}
#endif

#ifdef ANC_ASSIST_UPDATE_SYSFREQ

#define ANC_ASSIST_BASE_MIPS        (3)
#define ANC_ASSIST_BASE_MIPS_ON_M55 (6)

static uint32_t _get_freq(void)
{
    uint32_t _all_freq_mips = 0;
    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if (((g_user_status & (0x1 << i)) != 0) && (g_user_algo_handler[i] != NULL) && (g_user_algo_handler[i]->get_freq != NULL)) {
            _all_freq_mips += g_user_algo_handler[i]->get_freq();
        }
    }

    TRACE(0,"[%s] line = %d g_user_status = %d _all_freq_mips = %d", __func__, __LINE__, g_user_status, _all_freq_mips);
    return _all_freq_mips;
}

static enum APP_SYSFREQ_FREQ_T _anc_assist_get_sysfreq(void)
{
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_32K;
#ifdef ANC_ASSIST_ALGO_ON_DSP
    int32_t required_mips = ANC_ASSIST_BASE_MIPS_ON_M55;
#else
    int32_t required_mips = ANC_ASSIST_BASE_MIPS;
#endif
    int32_t base_mips =  required_mips;
    required_mips += _get_freq();


    if (voice_assist_need_resample()) {
       required_mips += REASMPLE_MCPS * g_voice_assist_mic_opened_chan_num;
    }

#endif

    TRACE(0, "[%s] Required mips: %dM", __func__,  required_mips);

    if (required_mips >= 96) {
        freq = APP_SYSFREQ_208M;
    } else if(required_mips >= 72) {
        freq = APP_SYSFREQ_104M;
    } else if (required_mips >= 48) {
        freq = APP_SYSFREQ_78M;
    } else if (required_mips >= 24) {
        freq = APP_SYSFREQ_52M;//BES intentional code. If define VOICE_ASSIST_WD_ENABLED, this statement is reachable
#ifdef ANC_ASSIST_ALGO_ON_DSP
    } else if (required_mips >= 15) {
        freq = APP_SYSFREQ_26M;
    } else if (required_mips >= 6) {
        freq = APP_SYSFREQ_15M;//BES intentional code. This statement is reachable.
#endif
    } else {
#ifdef ANC_ASSIST_ALGO_ON_DSP
    freq = APP_SYSFREQ_15M;
#else
        freq = APP_SYSFREQ_26M;
#endif
    }

    if (required_mips == base_mips) {
        freq = APP_SYSFREQ_32K;
    }

    // NOTE: Optimize power consumption for special project
    if (g_anc_assist_mode == ANC_ASSIST_MODE_PHONE_CALL) {
#ifdef ANC_ASSIST_ALGO_ON_DSP
    if (required_mips < 12) {
            freq = APP_SYSFREQ_32K;
        }
#endif
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_RECORD) {
        // if (required_mips < 24) {
        //     freq = APP_SYSFREQ_32K;
        // }
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC) {
#ifdef ANC_ASSIST_ALGO_ON_DSP
    if (required_mips <= ANC_ASSIST_BASE_MIPS) {
            freq = APP_SYSFREQ_32K;
        }
#endif
    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC_AAC) {
        // if (required_mips < 24) {
        //     freq = APP_SYSFREQ_32K;
        // }

    } else if (g_anc_assist_mode == ANC_ASSIST_MODE_MUSIC_SBC) {
        // if (required_mips < 24) {
        //     freq = APP_SYSFREQ_32K;
        // }

    }
    return freq;
}

static void _anc_assist_update_sysfreq(void)
{
    g_sys_freq = _anc_assist_get_sysfreq();
    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, g_sys_freq);

#if defined(ENABLE_CALCU_CPU_FREQ_LOG)
    TRACE(0, "[%s] Sys freq[%d]: %d", __func__, g_sys_freq, hal_sys_timer_calc_cpu_freq(5, 0));
#endif
}

static void _anc_assist_sysfreq_print(void)
{
#ifdef ANC_ASSIST_ON_DSP
    int32_t required_mips = ANC_ASSIST_BASE_MIPS_ON_M55;
#else
    int32_t required_mips = ANC_ASSIST_BASE_MIPS;
#endif
    required_mips += _get_freq();

    TRACE(0, "[%s] Required mips: %dM", __func__,  required_mips);
    TRACE(0,"assist sys freq =%d ",g_sys_freq);
#if defined(ENABLE_CALCU_CPU_FREQ_LOG)
    TRACE(0, "[%s] Sys freq[%d]: %d", __func__, g_sys_freq, hal_sys_timer_calc_cpu_freq(5, 0));
#endif
}


int32_t app_anc_assist_users_suspend(bool en, uint32_t users)
{
    TRACE(3, "[%s] en: %d, users: 0x%x", __func__, en, users);

    ANC_ASSIST_MESSAGE_T msg;
    memset(&msg, 0, sizeof(msg));
    msg.user = ANC_ASSIST_USER_MAX;
    msg.cmd = _ASSIST_MSG_USER_SUSPEND;
    msg.params[0] = en;
    msg.params[1] = users;
    anc_assist_mailbox_put(&msg);

    return 0;
}

anc_assist_mode_t app_anc_assist_get_mode(void)
{
    return g_anc_assist_mode;
}
