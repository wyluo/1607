/***************************************************************************
*
*Copyright 2015-2020 BES.
*All rights reserved. All unpublished rights reserved.
*
*No part of this work may be used or reproduced in any form or by any
*means, or stored in a database or retrieval system, without prior written
*permission of BES.
*
*Use of this work is governed by a license granted by BES.
*This work contains confidential and proprietary information of
*BES. which is protected by copyright, trade secret,
*trademark and other intellectual property rights.
*
****************************************************************************/

/*****************************header include********************************/
#include "hal_timer.h"
#include "hal_aud.h"
#include "gsound_dbg.h"
#include "app_audio.h"
#include "app_bt_media_manager.h"
#include "gsound_target_audio.h"
#include "gsound_custom_audio.h"
#include "gsound_custom_bt.h"
#include "gsound_custom_actions.h"
#include "audio_dump.h"
#include "app_ai_voice.h"
#include "voice_sbc.h"

#ifdef IBRT
#include "bts_tws_api.h"
#endif
#include "gsound_target_hotword_external.h"
#if defined(GSOUND_HOTWORD_ENABLED)
#include "gsound_custom_hotword_external.h"
#include "gsound_hotword_common.h"
#endif
/************************private macro defination***************************/

#if AI_CAPTURE_CHANNEL_NUM == 2
#define MIC_CHANNEL_COUNT (2)
#else
#define MIC_CHANNEL_COUNT (1)
#endif

#define GSOUND_VOICE_VOLUME         (16)
#define GSOUND_VOICE_SAMPLE_RATE    (AUD_SAMPRATE_16000)
// #define BISTO_DUMP_AUDIO
// #define HW_TRACE_PROCESS_TIME (1)

#define DATA_IN_SIGNAL_ID            (0x01)
#define SYNC_MODEL_SIGNAL_ID         (0x02)

/*********************external function declearation************************/

/************************private type defination****************************/

typedef struct
{
    uint8_t micDtatStreaming : 1;
    uint8_t resetEncoder : 1;
    uint8_t blockReason : 2;
    uint8_t glibRequestData : 1;
    uint8_t reserved : 3;

    uint8_t resetEncoderState;
    uint8_t *inputDataBuf;
    uint32_t inputDataLen;
    uint8_t *encodeDataBuf;
    uint32_t encodeDataLen;

    // used to store the audio settings from gsoundLib
    GSoundTargetAudioInSettings libSettings;

    // used to store the audio interface handler
    const GSoundAudioInterface *handler;
} GSOUND_AUDIO_CONTEXT_T;

/**********************private function declearation************************/
/**
 * @brief start capture mic data
 *
 */
static void _start_capture_stream(void);
static int _hw_detect_start(void);
static void _hw_detect_stop(void);

/************************private variable defination************************/
static GSOUND_AUDIO_CONTEXT_T gAudioEnv;

static sbc_stream_info_t gSbcEncodeCfg = {
    GSOUND_SBC_BIT_POOL,
    GSOUND_SBC_SAMPLE_RATE,
    GSOUND_SBC_CHANNEL_MODE,
    GSOUND_SBC_ALLOC_METHOD,
    GSOUND_SBC_NUM_BLOCKS,
    GSOUND_SBC_NUM_SUB_BANDS,
    GSOUND_SBC_CHANNEL_COUNT,
    GSOUND_SBC_MSBC_FLAG,
    GSOUND_SBC_SIZE_PER_SAMPLE,
};

/// used to mark the output SBC frame length
uint32_t outputSbcFrameLen = 0;

/// used to mark if someone is handling @see outputSbcFrameLen
bool outputSbcFrameLenHandling = false;

double frameCntPerMs = 0.0;

#ifdef HW_TRACE_PROCESS_TIME
static uint32_t last_process_time;
#endif

uint8_t encodedDataBuf[GSOUND_ENCODER_OUTPUT_BUF_SIZE] = {0,};
uint8_t frameDataBuf[GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE] = {0,};
uint32_t readOffsetInAIVoiceBuf = 0;
osMutexDef(read_offset_mutex);
osMutexId read_offset_mutex_id = NULL;

static osThreadId gsound_audio_tid = NULL;
static void gsound_audio_thread(void const *argument);
osThreadDef(gsound_audio_thread, osPriorityAboveNormal, 1, 1024*4, "gsound_hot_word");

/****************************function defination****************************/
void *gsound_audio_get_config(void)
{
    return (void *)&(gAudioEnv.libSettings);
}

POSSIBLY_UNUSED static void _reset_codec(uint8_t isReset)
{
    gAudioEnv.resetEncoder = isReset;
    GLOG_I("reset_codec flag is set to:%d", isReset);
}

POSSIBLY_UNUSED static void _config_voice_encoder(void)
{
    voice_sbc_init(&gSbcEncodeCfg);
}

bool gsound_custom_hotword_get_flag(void)
{
    return gAudioEnv.glibRequestData;
}

static void read_offset_lock(void)
{
    osMutexWait(read_offset_mutex_id, osWaitForever);
}

static void read_offset_unlock(void)
{
    osMutexRelease(read_offset_mutex_id);
}

static uint32_t gsound_custom_get_pcm_read_offset(void)
{
    read_offset_lock();
    uint32_t offset = readOffsetInAIVoiceBuf;
    read_offset_unlock();

    return offset;
}

void gsound_custom_set_pcm_read_offset(uint32_t offset)
{
    uint32_t bufLen = app_ai_voice_get_ai_voice_buf_len();

    read_offset_lock();
    // GLOG_V("read_offset_in_ai_voice_buf:%d->%d",
    //        readOffsetInAIVoiceBuf, offset % bufLen);

    readOffsetInAIVoiceBuf = offset % bufLen;
    read_offset_unlock();
}

void gsound_custom_upstream_stop_handler(uint32_t offset)
{
    _reset_codec(true);
    gsound_custom_set_pcm_read_offset(offset);
}

void gsound_custom_audio_update_streaming_state(bool on)
{
    GLOG_I("streaming state update:%d->%d", gAudioEnv.micDtatStreaming, on);
    gAudioEnv.micDtatStreaming = on;
}

bool gsound_custom_audio_get_streaming_state()
{
    return gAudioEnv.micDtatStreaming;
}
static void _upstream_data_process(void)
{
    gsound_custom_audio_trigger_data_process();
}

static void _hw_detect_data_process(uint8_t ai)
{
    if (!gsound_custom_check_if_enable_detection())
    {
        return;
    }

    gsound_custom_audio_trigger_data_process();
}

static void _start_capture_stream(void)
{
    //gsound_custom_audio_update_streaming_state(true);

    /// init read offset in AI voice buffer
    gsound_custom_set_pcm_read_offset(0);
    /// register AI voice related handlers
    AIV_HANDLER_BUNDLE_T handlerBundle = {
        .upstreamStopped        = gsound_custom_upstream_stop_handler,
        .streamStarted          = _hw_detect_start,
        .streamStopped          = _hw_detect_stop,
        .upstreamDataHandler    = _upstream_data_process,
        .hwDetectHandler        = _hw_detect_data_process,
        .readOffsetGetter       = gsound_custom_get_pcm_read_offset,
        .readOffsetSetter       = gsound_custom_set_pcm_read_offset,
    };
    app_ai_voice_register_ai_handler(AIV_USER_GVA, &handlerBundle);

    // update the SBC encoder confiuration
    _reset_codec(true);

#ifdef GSOUND_HOTWORD_EXTERNAL
    gsound_custom_hotword_external_init_buffer();
#endif
    /// init encoder
    _config_voice_encoder();

#ifdef BISTO_DUMP_AUDIO
    audio_dump_init(GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE / GSOUND_SBC_SIZE_PER_SAMPLE, GSOUND_SBC_SIZE_PER_SAMPLE, 1);
#endif

#ifdef GSOUND_HOTWORD_EXTERNAL
    /// init cp to start processing data
  //  gsound_custom_hotword_external_start_cp_process();
#endif

    /// the audio functionality is managed by audio manager, so
    /// we start the capture stream here
    int ret = app_ai_voice_stream_control(true, AIV_USER_GVA);
    if(ret >= 0)
    {
        gsound_custom_audio_update_streaming_state(true);
    }

#ifdef HW_TRACE_PROCESS_TIME
    last_process_time = hal_fast_sys_timer_get();
#endif
}

static POSSIBLY_UNUSED uint32_t _audio_encode_mic_data(uint8_t *inputDataBuf,
                                       uint32_t inputDataLen,
                                       uint8_t *encodeDataBuf,
                                       uint32_t encodeBufSize)
{
    ASSERT(inputDataBuf, "input buf is null!");
    ASSERT(inputDataLen, "input data len is 0");
    ASSERT(encodeDataBuf, "encoded buf is null");

    uint32_t pcmEncodedLen = 0;
    uint32_t sbcFrameLen = 0;

    while (STATE_BUSY == gAudioEnv.resetEncoderState)
    {
        hal_sys_timer_delay_us(10);
    }

    gAudioEnv.resetEncoderState = STATE_BUSY;
    bool resetEncoder = gAudioEnv.resetEncoder;
    // check if codec need to reset
    if (resetEncoder)
    {
        _config_voice_encoder();

        // clear the reset codec flag
        _reset_codec(false);

        // /// reset encode queue
        // gsound_custom_hotword_external_reset_encode_queue();
    }

    uint32_t encodedDataLen = voice_sbc_encode(inputDataBuf,
                                               inputDataLen,
                                               &pcmEncodedLen,
                                               encodeDataBuf,
                                               encodeBufSize,
                                               resetEncoder);
    ASSERT(GSOUND_ENCODER_OUTPUT_BUF_SIZE >= encodedDataLen,
           "encoded data length %d exceeded buffer length %d.",
           encodedDataLen, GSOUND_ENCODER_OUTPUT_BUF_SIZE);

    gAudioEnv.resetEncoderState = STATE_IDLE;

    sbcFrameLen = voice_sbc_get_frame_len();
    // GLOG_V("raw data len:%d, pcmEncodedLen:%d, encodedDataLen:%d, sbcFrameLen:%d",
    //        inputDataLen, pcmEncodedLen, encodedDataLen, sbcFrameLen);

    /// mark that handling outputSbcFrameLen now
    outputSbcFrameLenHandling = true;
    outputSbcFrameLen = sbcFrameLen;

    /// calculate the frame count
    uint32_t frameCount = encodedDataLen / sbcFrameLen;
    frameCntPerMs = ((double)frameCount) / ((double)GSOUND_SBC_HANDLE_INTERVAL_MS);
    // GLOG_V("sbc frameCntPerSecond is %d, frameCount:%d",
    //        (uint32_t)(frameCntPerMs * 1000), frameCount);

    /// remove the SBC frame header if needed
    if (!gAudioEnv.libSettings.include_sbc_headers)
    {
        // trimed the frame header as libgsound required
        // Note: it is assumed that the sbc encoder will
        // return an integer number of frames(no partial frames)
        outputSbcFrameLen -= GSOUND_SBC_FRAME_HEADER_LEN;

        uint32_t offsetToFill = 0;
        uint32_t offsetToFetch = GSOUND_SBC_FRAME_HEADER_LEN;

        for (uint8_t frame = 0; frame < frameCount; frame++)
        {
            memmove((encodeDataBuf + offsetToFill),
                    (encodeDataBuf + offsetToFetch),
                    outputSbcFrameLen);

            offsetToFill += outputSbcFrameLen;
            offsetToFetch += sbcFrameLen;
        }

        encodedDataLen = offsetToFill;
    }

    /// mark that handling outputSbcFrameLen done
    outputSbcFrameLenHandling = false;

    return encodedDataLen;
}

uint32_t gsound_custom_encode_handler(uint8_t *inputBuf, uint32_t inLen, uint8_t *outputBuf, uint32_t outLen)
{
    uint32_t gSbcFrameLen = GSOUND_TARGET_MAX_SBC_FRAME_LEN + GSOUND_SBC_FRAME_HEADER_LEN;

#ifdef GSOUND_HOTWORD_ENABLED
    /// stop encode data
    if (app_ai_voice_is_upstreaming() &&
        (AIV_USER_GVA != _get_stream_monopolizer()) &&
        (gSbcFrameLen != voice_sbc_get_frame_len()))
    {
        gsound_custom_hotword_external_reset_encode_queue();
        GLOG_I("Pause detection as there is another active ai %d", _get_stream_monopolizer());
        return 0;
    }
#endif

    gAudioEnv.inputDataBuf = inputBuf;
    gAudioEnv.inputDataLen = inLen;
    // encode mic data into SBC frames
    gAudioEnv.encodeDataLen = _audio_encode_mic_data(inputBuf, inLen, outputBuf, outLen);
    gAudioEnv.encodeDataBuf = outputBuf;
    return gAudioEnv.encodeDataLen;
}

uint32_t _mic_data_handle(uint8_t *ptrBuf, uint32_t length)
{
#ifdef HW_TRACE_PROCESS_TIME
    uint32_t stime;
    uint32_t etime;

    stime = hal_fast_sys_timer_get();
#endif

#ifdef BISTO_DUMP_AUDIO
    audio_dump_add_channel_data(0, (void *)ptrBuf, length / GSOUND_SBC_SIZE_PER_SAMPLE);
    audio_dump_run();
#endif

#ifdef GSOUND_HOTWORD_EXTERNAL
    // inform co-processor to handle data
    gsound_custom_hotword_external_handle_mic_data(ptrBuf, length, encodedDataBuf, GSOUND_ENCODER_OUTPUT_BUF_SIZE);
#else
    gsound_custom_hotword_internal_handle_mic_data(ptrBuf, length, encodedDataBuf, GSOUND_ENCODER_OUTPUT_BUF_SIZE);
#endif

#ifdef HW_TRACE_PROCESS_TIME
    etime = hal_fast_sys_timer_get();
    TRACE(1, "cp_decode: %5u us in %5u us",
           FAST_TICKS_TO_US(etime - stime),
           FAST_TICKS_TO_US(etime - last_process_time));
    last_process_time = etime;
#endif

    return 0;
}

void gsound_custom_audio_get_encoded_buff_info(uint8_t *buff, uint32_t *len)
{
    buff = gAudioEnv.encodeDataBuf;
    *len = gAudioEnv.encodeDataLen;
}

void gsound_custom_audio_transmit_data_to_libgsound()
{
    if (gAudioEnv.glibRequestData)
    {
#if defined(GSOUND_HOTWORD_ENABLED)
        uint32_t rawDataLen = 0;
        const uint16_t *rawDataBuf = NULL;

        if (gAudioEnv.libSettings.raw_samples_required)
        {
            rawDataBuf = (const uint16_t *)gAudioEnv.inputDataBuf;
            rawDataLen = gAudioEnv.inputDataLen / GSOUND_SBC_SIZE_PER_SAMPLE;
        }

        if (GSOUND_STATUS_OK != gAudioEnv.handler->gsound_target_on_audio_in_ex(rawDataBuf,
                                                                                rawDataLen,
                                                                                gAudioEnv.encodeDataBuf,
                                                                                gAudioEnv.encodeDataLen,
                                                                                outputSbcFrameLen))
        {
            GLOG_W("no room in audio buffer of libgsound");
        }
#else  // #if !defined(GSOUND_HOTWORD_ENABLE)
        gAudioEnv.handler->gsound_target_on_audio_in(gAudioEnv.encodeDataBuf,
                                                     gAudioEnv.encodeDataLen,
                                                     outputSbcFrameLen);
#endif // #if defined(GSOUND_HOTWORD_ENABLE)
    }
    else
    {
        GLOG_W("glib not require data");
    }
}

static int _hw_detect_start(void)
{
    GLOG_I("_hw_detect_start");

    gsound_custom_set_pcm_read_offset(0);
    app_ai_voice_update_work_mode(AIV_USER_GVA, AIV_WORK_MODE_HW_DETECTING);

#if defined(GSOUND_HOTWORD_ENABLED)
    gsound_custom_hotword_mcu_stream_started();
#endif

    return 0;
}

static void _hw_detect_stop(void)
{
    GLOG_I("_hw_detect_stop");

#if defined(GSOUND_HOTWORD_ENABLED)
    gsound_custom_hotword_mcu_stream_stoped();
#endif
}

void gsound_custom_audio_set_libgsound_request_data_flag(bool flag)
{
    GLOG_I("glib request data flag update:%d->%d", gAudioEnv.glibRequestData, flag);
    gAudioEnv.glibRequestData = flag;
}

void gsound_custom_audio_store_lib_interface(const void *handler)
{
    gAudioEnv.handler = (GSoundAudioInterface *)handler;
}

void gsound_custom_audio_open_mic(int sbc_bitpool)
{
    GLOG_I("%s bitpool:%d, micDataStreaming:%d",
           __func__,
           sbc_bitpool,
           gAudioEnv.micDtatStreaming);

    app_ai_voice_set_super_user_flag(AIV_USER_GVA, false);

    // check if need to updata bitpool
    if (gSbcEncodeCfg.bit_pool != sbc_bitpool)
    {
        GLOG_I("Run-time update gsound bitpool from %d to %d",
               gSbcEncodeCfg.bit_pool,
               sbc_bitpool);

        // update the codec info
        gSbcEncodeCfg.bit_pool = sbc_bitpool;

        while (STATE_BUSY == gAudioEnv.resetEncoderState)
        {
            hal_sys_timer_delay_us(10);
        }
        gAudioEnv.resetEncoderState = STATE_BUSY;

        // set the reset encoder flag for the next round sbc encoding to reset the encoder env
        _reset_codec(true);
        gAudioEnv.resetEncoderState = STATE_IDLE;
    }

    if (gAudioEnv.micDtatStreaming)
    {
        GLOG_I("mic data already streaming");
    }
    else
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (BT_IBRT_SLAVE == bts_core_get_ui_role())
        {
            GLOG_I("slave cannot open mic.");
            gAudioEnv.blockReason = AUDIO_BLOCK_REASON_ROLE;
        }
        else
#endif
        {
            _start_capture_stream();
        }
    }

    gsound_custom_hotword_mcu_mic_open();
}

void gsound_custom_audio_close_mic(void)
{
    GLOG_D("%s", __func__);

    if (!gAudioEnv.micDtatStreaming)
    {
        GLOG_D("%s: not streaming", __func__);

        if (AUDIO_BLOCK_REASON_ROLE == gAudioEnv.blockReason)
        {
            gAudioEnv.blockReason = AUDIO_BLOCK_REASON_NULL;
        }
    }
    else
    {
        // stop the capture steam via the BT stream manager
        app_ai_voice_stream_control(false, AIV_USER_GVA);

#if defined(GSOUND_HOTWORD_EXTERNAL)
        gsound_custom_hotword_external_deinit_buffer();
#endif

        gAudioEnv.micDtatStreaming = false;

        if (gAudioEnv.blockReason == AUDIO_BLOCK_REASON_NULL)
        {
            gAudioEnv.libSettings.raw_samples_required = false;
        }
    }

    gsound_custom_hotword_mcu_mic_close();
}

void gsound_custom_audio_init(void)
{
    GLOG_I("%s", __func__);

    memset((uint8_t *)&gAudioEnv, 0, sizeof(gAudioEnv));

    if (NULL == gsound_audio_tid)
    {
        GLOG_I("Create gsound audio thread");
        gsound_audio_tid = osThreadCreate(osThread(gsound_audio_thread), NULL);

        if (NULL == gsound_audio_tid)
        {
            ASSERT(0, "thread create failed");
        }
    }

    if (NULL == read_offset_mutex_id)
    {
        read_offset_mutex_id = osMutexCreate((osMutex(read_offset_mutex)));

        ASSERT(read_offset_mutex_id, "mutex create failed.");
    }
}

uint32_t gsound_custom_audio_get_output_sbc_frame_len(void)
{
    /// wait until outputSbcFrameLen handling done
    while (outputSbcFrameLenHandling)
    {
        hal_sys_timer_delay_us(10);
    };

    return outputSbcFrameLen;
}

double gsound_custom_audio_get_sbc_frame_cnt_per_ms(void)
{
    return frameCntPerMs;
}

void gsound_custom_audio_store_audio_in_settings(const void *config)
{
    memcpy((void *)&gAudioEnv.libSettings, (void *)config, sizeof(GSoundTargetAudioInSettings));
    GLOG_I("received audio in settings");
    GLOG_I("bitpool:%d", gAudioEnv.libSettings.sbc_bitpool);
    GLOG_I("enable_sidetone:%d", gAudioEnv.libSettings.enable_sidetone);
    GLOG_I("raw_samples_required:%d", gAudioEnv.libSettings.raw_samples_required);
    GLOG_I("include_sbc_headers:%d", gAudioEnv.libSettings.include_sbc_headers);
}

uint32_t gsound_custom_audio_get_bitpool(void)
{
    return gAudioEnv.libSettings.sbc_bitpool;
}

void gsound_custom_audio_in_stream_interrupted_handler(uint8_t reason)
{
    if (gAudioEnv.micDtatStreaming && gAudioEnv.handler)
    {
        gAudioEnv.handler->audio_in_stream_interrupted((GSoundTargetAudioInStreamIntReason)reason);
    }
}

#ifdef IBRT
void gsound_custom_audio_role_switch_complete_handler(uint8_t role)
{
    if ((BT_IBRT_MASTER == role) && (AUDIO_BLOCK_REASON_ROLE == gAudioEnv.blockReason))
    {
        gAudioEnv.blockReason = AUDIO_BLOCK_REASON_NULL;
        gsound_custom_audio_open_mic(gSbcEncodeCfg.bit_pool);
    }
    else if (BT_IBRT_SLAVE == role && gAudioEnv.micDtatStreaming)
    {
        gAudioEnv.blockReason = AUDIO_BLOCK_REASON_ROLE;
        gsound_custom_audio_close_mic();
    }
}
#endif

POSSIBLY_UNUSED static void _on_capture_stream_started(void)
{
    GLOG_D("%s", __func__);
}

POSSIBLY_UNUSED static void _on_capture_stream_stopped(void)
{
    gsound_custom_hotword_mcu_stream_stoped();
}

void gsound_custom_audio_on_upstream_started(void)
{
    /// stop sniff to optimize the performance
    gsound_custom_bt_stop_sniff();
    /// monopolize the capture stream
    app_ai_voice_request_monopolize_stream(AIV_USER_GVA);
    //app_ai_voice_upstream_control(true, AIV_USER_GVA, gsound_custom_get_pcm_read_offset());
}

void gsound_custom_audio_on_upstream_stopped(void)
{
    /// allow sniff to save power consumption
    gsound_custom_bt_allow_sniff();

    /// release the capture stream monopolize
    app_ai_voice_request_share_stream(AIV_USER_GVA, gsound_custom_get_pcm_read_offset());
    //app_ai_voice_upstream_control(false, AIV_USER_GVA, gsound_custom_get_pcm_read_offset());
}

void gsound_custom_audio_trigger_data_process(void)
{
    osSignalSet(gsound_audio_tid, DATA_IN_SIGNAL_ID);
}

void gsound_custom_audio_sync_model_file_msg(void)
{
    osSignalSet(gsound_audio_tid, SYNC_MODEL_SIGNAL_ID);
}

static void gsound_audio_thread(void const *argument)
{
    osEvent evt;
    uint32_t cachedDataLen = 0;

    while (1)
    {
        /// wait for all signals, including data income signal
        evt = osSignalWait(0x00, osWaitForever);

        /// signal coming
        if(evt.status == osEventSignal)
        {
            if (evt.value.signals & DATA_IN_SIGNAL_ID)
            {
                uint32_t read_offset = gsound_custom_get_pcm_read_offset();
                cachedDataLen = app_ai_voice_get_cached_len_according_to_read_offset(read_offset);
                //GLOG_I("%s cachedDataLen:%d readoffset:%d", __func__, cachedDataLen, read_offset);
                while (cachedDataLen >= GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE)
                {
                    /// fetch data from AI voice PCM data cache buffer
                    if(app_ai_voice_get_pcm_data(read_offset, frameDataBuf, GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE))
                    {
                        /// process a frame of cached PCM data
                        _mic_data_handle(frameDataBuf, GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE);

                        if (read_offset != gsound_custom_get_pcm_read_offset())
                        {
                            GLOG_I("%s offset err: now %d before %d", __func__, gsound_custom_get_pcm_read_offset(), read_offset);
                            gsound_custom_set_pcm_read_offset(0);
                            cachedDataLen = 0;
                            break;
                        }

                        /// update read offset in AI voice PCM data cache buffer
                        gsound_custom_set_pcm_read_offset(read_offset + GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE);

                        read_offset = gsound_custom_get_pcm_read_offset();
                        /// update cached data length after read offset updated
                        cachedDataLen = app_ai_voice_get_cached_len_according_to_read_offset(read_offset);
                    }
                }
            }

#ifdef GSOUND_HOTWORD_ON_DSP
            if (evt.value.signals & SYNC_MODEL_SIGNAL_ID)
            {
                gsound_custom_sync_model_file();
            }
#endif
        }
    }
}
