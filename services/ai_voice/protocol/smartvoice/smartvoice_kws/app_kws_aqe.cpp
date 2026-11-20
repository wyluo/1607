/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
/**
 ****************************************************************************************
 * @addtogroup AI_VOICE
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hal_trace.h"
#include "audio_dump.h"
#include "app_thirdparty.h"
#include "app_ai_if_thirdparty.h"
#include "aqe_kws.h"
#include "ai_thread.h"
#include "app_ai_voice.h"
#include "app_ai_if.h"
#include "speech_memory.h"

// #define AQE_AUDIO_DUMP
/// define thirdparty function type as KWS
#define THIRDPARTY_FUNC_TYPE        THIRDPARTY_FUNC_KWS

#define AQE_SAMPLE_RATE             (16000)
#define AQE_FRAME_LEN               (128)
#define AQE_FRAME_SIZE_LEN          (AQE_FRAME_LEN*2)
#define SPEECH_MEM_POOL_SIZE        (1024*100)

#define AQE_SIGNAL_BIT_OFFSET       (4)
/// signal for start hotword detection
#define AQE_START_DETECT_SIGNAL     (0x01<<AQE_SIGNAL_BIT_OFFSET)
/// signal for stop hotword detection
#define AQE_STOP_DETECT_SIGNAL      (0x02<<AQE_SIGNAL_BIT_OFFSET)
/// signal for mic data come
#define AQE_DATA_COME_SIGNAL        (0x04<<AQE_SIGNAL_BIT_OFFSET)
#define AQE_THREAD_SIGNAL_MASK      (AQE_START_DETECT_SIGNAL|AQE_DATA_COME_SIGNAL|AQE_STOP_DETECT_SIGNAL)

static AqeKwsState *aqeState = NULL;
static volatile uint32_t aqe_read_offset_in_ai_voice_buffer = 0;
static AIV_WAKEUP_INFO_T wakeWord = {0};

// for each aqe hotword processing audio data unit
static uint8_t aqe_frame_data_buf[AQE_FRAME_SIZE_LEN];
static uint8_t POSSIBLY_UNUSED  speech_buf[SPEECH_MEM_POOL_SIZE];

static osThreadId aqe_thread_tid = NULL;
static void app_kws_aqe_thread(void const *argument);
osThreadDef(app_kws_aqe_thread, osPriorityAboveNormal, 1, 1024*4, "aqe_hot_word");
osMutexDef(aqe_thread_mutex);
static osMutexId aqe_thread_mutex_id = NULL;

static bool aqeInitated = false;
static bool aqeEnabled = false;

static uint32_t _get_read_offset_in_ai_voice_buf(void)
{
    return aqe_read_offset_in_ai_voice_buffer;
}

static void _set_read_offset_in_ai_voice_buf(uint32_t offset)
{
    osMutexWait(aqe_thread_mutex_id, osWaitForever);
    uint32_t buf_len = app_ai_voice_get_ai_voice_buf_len();
    aqe_read_offset_in_ai_voice_buffer = offset % buf_len;
    osMutexRelease(aqe_thread_mutex_id);
}

static AqeKwsState *app_kws_aqe_start(void)
{
    AqeKwsConfig aqeCfg;
    speech_heap_init(speech_buf, sizeof(speech_buf));
    aqeState = aqe_kws_create(AQE_SAMPLE_RATE, AQE_FRAME_LEN, &aqeCfg);
    return aqeState;
}

static void app_kws_aqe_stop(void)
{
    aqe_kws_destroy(aqeState);
}

static int32_t app_kws_aqe_process(uint8_t *buf, uint32_t len)
{
    short POSSIBLY_UNUSED *pcm_buf = (short*)buf;
    int pcm_len = len / 2;
    int16_t thres_tmp[1] = {77};
    int32_t kws_ret=0;
    static int32_t kws_cnt = 0;

#ifdef AQE_AUDIO_DUMP
    audio_dump_clear_up();
    audio_dump_add_channel_data(0, pcm_buf, AQE_FRAME_LEN);
    audio_dump_run();
#endif

    // AQE_FRAME_LEN: 128 * 19
    kws_ret = aqe_kws_process(aqeState, pcm_buf, pcm_len, thres_tmp);

    if (kws_ret) {
        kws_cnt++;
        TRACE(2, "[KWS] ret: %d, cnt: %d", kws_ret, kws_cnt);
    }

    return kws_ret;
}

static int app_kws_aqe_init(bool init, const void *)
{
    if (aqeInitated)
    {
        TRACE(0, "%s has inited", __func__);
        return -1;
    }

    if (aqe_thread_mutex_id == NULL)
    {
        aqe_thread_mutex_id = osMutexCreate((osMutex(aqe_thread_mutex)));
    }

    if (NULL == aqe_thread_tid)
    {
        TRACE(0, "%s osThreadCreate", __func__);
        aqe_thread_tid = osThreadCreate(osThread(app_kws_aqe_thread), NULL);
    }

    if (NULL == aqe_thread_tid)
    {
        ASSERT(0, "Failed to Create aqe_thread");
    }

    TRACE(0, "aqe_init");
    app_ai_set_use_thirdparty(true, AI_SPEC_BES);
    aqeInitated = true;

    return 0;
}

static int app_kws_aqe_deinit(bool init, const void *)
{
    if (!aqeInitated)
    {
        TRACE(0, "%s don't inited", __func__);
        return -1;
    }

    if (aqe_thread_tid)
    {
        osThreadTerminate(aqe_thread_tid);
        aqe_thread_tid = NULL;
    }

    TRACE(0, "aqe_deinit");
    aqeInitated = false;
    return 0;
}

static int app_kws_aqe_start_detect(uint32_t param_ptr, uint32_t param_len)
{
    TRACE(0, "%s", __func__);

#ifdef AQE_AUDIO_DUMP
    audio_dump_init(AQE_FRAME_LEN, 2, 1);
#endif
    aqeEnabled = true;
    /// inform the aqe thread to start detect
    osSignalSet(aqe_thread_tid, AQE_START_DETECT_SIGNAL);

    return 0;
}

static int app_kws_aqe_data_handle(uint32_t param_ptr, uint32_t param_len)
{
    osSignalSet(aqe_thread_tid, AQE_DATA_COME_SIGNAL);

    return 0;
}

static int app_kws_aqe_stop_detect(uint32_t param_ptr, uint32_t param_len)
{
    TRACE(0, "%s", __func__);
    aqeEnabled = false;
    osSignalSet(aqe_thread_tid, AQE_STOP_DETECT_SIGNAL);
    return 0;
}

static void app_kws_aqe_signal_process(uint8_t signal_bitvalue)
{
    switch (signal_bitvalue)
    {
        case AQE_START_DETECT_SIGNAL:
        {
            if (app_kws_aqe_start())
            {
                _set_read_offset_in_ai_voice_buf(app_ai_voice_get_buf_write_offset());
                app_ai_voice_update_work_mode(AIV_USER_BES, AIV_WORK_MODE_HW_DETECTING);
            }
            else
            {
                TRACE(0, "%s error::can not start aqe", __func__);
            }
        }
        break;
        case AQE_STOP_DETECT_SIGNAL:
        {
            app_kws_aqe_stop();
        }
        break;
        case AQE_DATA_COME_SIGNAL:
        {
            uint32_t readOffset = _get_read_offset_in_ai_voice_buf();
            uint32_t availLen = app_ai_voice_get_cached_len_according_to_read_offset(readOffset);
            if (availLen >= AQE_FRAME_SIZE_LEN)
            {
                /// get data from AI pcm data queue
                if (app_ai_voice_get_pcm_data(readOffset, aqe_frame_data_buf, AQE_FRAME_SIZE_LEN))
                {
                    int32_t kwsRet = 0;
                    /// update read offset
                    _set_read_offset_in_ai_voice_buf(readOffset + AQE_FRAME_SIZE_LEN);
                    /// put audio samples into alexa lib
                    kwsRet = app_kws_aqe_process(aqe_frame_data_buf, AQE_FRAME_SIZE_LEN);
                    if (kwsRet)
                    {
                        wakeWord.triggerType = AIV_WAKEUP_TRIGGER_KEYWORD;
                        wakeWord.user = AIV_USER_BES;
                        app_thirdparty_callback_handle(AI_SPEC_BES, THIRDPARTY_WAKE_UP_CALLBACK, (void *)&wakeWord, readOffset);
                    }
                }
            }
        }
        break;
        default:
            break;
    }
}

static void app_kws_aqe_thread(void const *argument)
{
    osEvent evt;
    static uint8_t pre_wakeup_signal_record = 0;

    while(1)
    {
        /// wait any signal
        evt = osSignalWait(0x00, osWaitForever);
        if (evt.value.signals != pre_wakeup_signal_record)
        {
            TRACE(0, "[%s] status = %x, signals = 0x%02x", __func__, evt.status, evt.value.signals);
            pre_wakeup_signal_record = evt.value.signals;
        }

        if (!aqeEnabled)
        {
            TRACE(0, "aqe not enable!");
            continue;
        }
        if(osEventSignal == evt.status)
        {
            if (evt.value.signals & AQE_START_DETECT_SIGNAL)
            {
                app_kws_aqe_signal_process(AQE_START_DETECT_SIGNAL);
            }
            if (evt.value.signals & AQE_STOP_DETECT_SIGNAL)
            {
                app_kws_aqe_signal_process(AQE_STOP_DETECT_SIGNAL);
            }
            if (evt.value.signals & AQE_DATA_COME_SIGNAL)
            {
                app_kws_aqe_signal_process(AQE_DATA_COME_SIGNAL);
            }
        }
        else
        {
            TRACE(0, "[%s] ERROR: evt.status = %d", __func__, evt.status);
            continue;
        }
    }
}

THIRDPARTY_HANDLER_TAB(BES_AQE_NAME)
{
    {TP_EVENT(THIRDPARTY_ID_BES_AQE, THIRDPARTY_INIT,              app_kws_aqe_init),            false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BES_AQE, THIRDPARTY_HW_DETECT_START,   app_kws_aqe_start_detect),    false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BES_AQE, THIRDPARTY_MIC_DATA_COME,     app_kws_aqe_data_handle),     false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BES_AQE, THIRDPARTY_HW_DETECT_STOP,    app_kws_aqe_stop_detect),     false,  NULL},
    {TP_EVENT(THIRDPARTY_ID_BES_AQE, THIRDPARTY_DEINIT,            app_kws_aqe_deinit),          false,  NULL},
};

THIRDPARTY_HANDLER_TAB_SIZE(BES_AQE_NAME)
