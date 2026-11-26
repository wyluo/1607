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
#include "stdio.h"
#include "hal_timer.h"
#include "gsound_dbg.h"
#include "gsound_custom.h"
#include "gsound_custom_bt.h"
#include "gsound_custom_hotword_external.h"
#include "gsound_custom_audio.h"
#include "voice_sbc.h"
#include "nvrecord_gsound.h"
#include "norflash_api.h"
#include "gsound_hotword_common.h"
#include "cp_accel.h"
#include "hotword_dsp_api.h"

#ifdef GSOUND_HOTWORD_ON_CP

#ifdef __cplusplus
extern "C" {
#endif

#define ALIGN_SIZE    (16)
/************************private type defination****************************/

/**********************private function declearation************************/
CP_TEXT_SRAM_LOC static unsigned int _cp_hw_main(uint8_t event);
static unsigned int _mcu_hw_evt_handler(uint8_t event);

/************************private variable defination************************/
extern HW_EXTERNAL_CONTEXT_T EHWctx;
static bool isCPLoaded = false;
static uint32_t loadAddr = 0;
static uint32_t loadLen = 0;
static struct cp_task_desc TASK_DESC_HW = {CP_ACCEL_STATE_CLOSED, _cp_hw_main, NULL, _mcu_hw_evt_handler, NULL};
#ifdef GSOUND_STATIC_MALLOC
static uint8_t __attribute__((aligned(ALIGN_SIZE))) hwModelText[GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE] = {0,};
#else
static uint8_t *hwModelText = NULL;
#endif
static bool isUpstream = false;
static uint8_t *encodeBuf = NULL;
static uint32_t encodeBufLen = 0;
static uint8_t pcmDataCacheBuf[PCM_DATA_CACHE_BUFFER_SIZE] = {0,};

/************************private macro defination***************************/

/****************************function defination****************************/
bool gsound_custom_cp_flush_enable(void)
{
    return isCPLoaded;
}

void gsound_custom_cp_set_flush_enable(bool enable)
{
    isCPLoaded = enable;
}

static bool gsound_custom_cp_flush_disable(void)
{
    return false;
}

bool gsound_custom_hotword_if_need_hw_buff(void)
{
    return true;
}

uint8_t *gsound_custom_hotword_get_cache_pcm_buff(void)
{
    return pcmDataCacheBuf;
}

uint8_t *gsound_custom_hotword_get_hw_buff(void)
{
#ifdef GSOUND_STATIC_MALLOC
    return hwModelText;
#else
    if (!hwModelText)
    {
        hwModelText = (uint8_t *)malloc(GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE + ALIGN_SIZE - 1);
        if (!hwModelText) {
            static const char CP_DATA_LOC gemini_load_str[] = "malloc hwModelText failed!!!";
            GLOG_E(gemini_load_str);
            return NULL;
        }
        hwModelText = (uint8_t *)(((uint32_t)hwModelText + ALIGN_SIZE - 1) & ~(uint32_t)(ALIGN_SIZE - 1));
    }
    return hwModelText;
#endif
}

void gsound_custom_set_model_actived(bool enable)
{
    gsound_custom_cp_set_flush_enable(enable);
}

void gsound_custom_hotwoed_set_cp_model_info(uint32_t modelAddr, uint32_t modelLen)
{
    loadAddr = modelAddr;
    loadLen = modelLen;
}

bool gsound_custom_hotword_if_allow_process(void)
{
    return isCPLoaded;
}

bool gsound_custom_hotword_if_need_cache_pcm(void)
{
    return true;
}

static CP_TEXT_SRAM_LOC void gsound_custom_load_model(void)
{
    POSSIBLY_UNUSED const char *dsp_identifier = GoogleHotwordDspIdentifier();

    EHWctx.maxPreambleMs = GoogleHotwordDspGetMaximumAudioPreambleMs();

    int result = GoogleHotwordDspLoad((void *)loadAddr, loadLen,
                    (void *)EHWctx.hotwordModelText, GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
    if (result) {
        static const char CP_DATA_LOC gemini_load_str[] = "Unable to initialize Hotword. Error %d";
        GLOG_E(gemini_load_str, result);
    }
}

static CP_TEXT_SRAM_LOC void gsound_custom_hotword_external_detect_kws_process(uint8_t * rawDataBuf,uint32_t rawDataLen)
{
    //// detecet hotword
    // local detection
    if (HW_DETECT_STATUS_ONGOING == EHWctx.hotwordDetectStatus)
    {
        uint32_t sampleIdx = 0, frameLen = kGoogleHotwordInBlockSize * GSOUND_SBC_SIZE_PER_SAMPLE;
        uint32_t total = rawDataLen / frameLen;
        while (sampleIdx < total)
        {
            int hotword_detected =
            GoogleHotwordDspProcess(&rawDataBuf[sampleIdx * frameLen], kGoogleHotwordInBlockSize, &EHWctx.preambleMs);

            if (hotword_detected) {
                static const char CP_DATA_LOC gemini_detected_str[] = "external hotword detected, preableMs:%d";
                GLOG_I(gemini_detected_str, EHWctx.preambleMs);
                GoogleHotwordDspReset();

                // update the hotword detect status
                EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_START_UPSTREAM;
                cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_HW, MCU_EVENT_HW_DETECTED));
            }
            sampleIdx += 1;
        }
    }
}

static CP_TEXT_SRAM_LOC void gsound_custom_hotword_external_notify_glib_data_avaliable(uint32_t encodedDataLen)
{
    if (HW_DETECT_STATUS_UPSTREAMING == EHWctx.hotwordDetectStatus)
    {
        if (EHWctx.isEmptyLastTime)
        {
            // update the cache buffer status
            EHWctx.isEmptyLastTime = false;
            EHWctx.newAvailableDataLen = encodedDataLen;

            cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_HW, MCU_EVENT_HW_NEW_DATA_AVAILABLE));
        }
    }
}

static CP_TEXT_SRAM_LOC void gsound_custom_hotword_external_process_data(void)
{
    // just transmit data to libgsound
    if (isUpstream)
    {
        static const char CP_DATA_LOC gemini_upstream_str[] = "upstream data to libgsound";
        GLOG_I(gemini_upstream_str);
        cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_HW, MCU_EVENT_HW_UPSTREAM_DATA));
    }
    else
    {
        if (HW_DETECT_STATUS_IDLE != EHWctx.hotwordDetectStatus)
        {
            while (HW_BUF_STATUS_IDLE != EHWctx.hotwordBufStatus)
            {
                hal_sys_timer_delay_us(10);
            }

            EHWctx.hotwordBufStatus = HW_BUF_STATUS_CACHING;
            for (uint8_t idx = 0; idx < PCM_DATA_CACHE_FRAME_NUM; idx++)
            {
                uint8_t processIdx = EHWctx.micDataProcessIdx;
                if (HW_MIC_DATA_CACHED == EHWctx.micDataStatus[processIdx])
                {
                    gsound_custom_hotword_external_detect_kws_process(EHWctx.micDataInputBuf[processIdx],
                                                                      EHWctx.micDataInputLen[processIdx]);
                    gsound_custom_hotword_external_notify_glib_data_avaliable(encodeBufLen);
                    EHWctx.micDataStatus[processIdx] = HW_MIC_DATA_IDLE;
                    EHWctx.micDataProcessIdx++;

                    if (EHWctx.micDataProcessIdx >= PCM_DATA_CACHE_FRAME_NUM)
                    {
                        EHWctx.micDataProcessIdx = 0;
                    }
                }
            }

            EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;
        }
    }
}

static CP_TEXT_SRAM_LOC unsigned int _cp_hw_main(uint8_t event)
{
#ifdef HW_TRACE_CP_PROCESS_TIME
    uint32_t stime;
    uint32_t etime;

    stime = hal_fast_sys_timer_get();
#endif

    switch (event)
    {
        case CP_EVENT_HW_PROCESSING:
        {
            gsound_custom_hotword_external_process_data();
            /// inform mcu data process done
            cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_HW, MCU_EVENT_HW_CP_PROCESS_DONE));
        }
        break;

        case CP_EVENT_HW_MODEL_LOAD:
        {
            gsound_custom_load_model();
            cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_HW, MCU_EVENT_HW_CP_LOAD_MODEL));
        }
        break;

        default:
            break;
    }

#ifdef HW_TRACE_CP_PROCESS_TIME
    etime = hal_fast_sys_timer_get();
    static const char CP_DATA_LOC gemini_process_str = "cp_decode: %5u us in %5u us";
    GLOG_I(gemini_process_str,
           FAST_TICKS_TO_US(etime - stime),
           FAST_TICKS_TO_US(etime - cp_last_process_time));
    cp_last_process_time = etime;
#endif

    return 0;
}

static unsigned int _mcu_hw_evt_handler(uint8_t msg)
{
    uint8_t event = CP_EVENT_GET(msg);

    switch (event)
    {
    case MCU_EVENT_HW_DETECTED:
        // inform libgsound hotword detected, and wait for libgsound call @see GSoundTargetHotwordRequestForData
        EHWctx.hotwordInterface->gsound_on_hotword_detected(gsound_custom_audio_get_bitpool());
        break;

    case MCU_EVENT_HW_NEW_DATA_AVAILABLE:
        // inform libgsound that new data is coming in, and wait for libgsound call @see GSoundTargetHotwordRequestForData
        EHWctx.hotwordInterface->gsound_on_hotword_data_available(EHWctx.newAvailableDataLen);
        break;

    case MCU_EVENT_HW_UPSTREAM_DATA:
        gsound_custom_audio_transmit_data_to_libgsound();
        break;

    case MCU_EVENT_HW_CP_PROCESS_DONE:
        norflash_api_flush_enable(NORFLASH_API_USER_GSOUND1);
        gsound_custom_audio_trigger_data_process();
        break;

    case MCU_EVENT_HW_CP_LOAD_MODEL:
        isCPLoaded = true;
        norflash_api_flush_enable(NORFLASH_API_USER_GSOUND);
        break;

    default:
        GLOG_E("invalid event received:%d", event);
        break;
    }

    return 0;
}

int gsound_custom_hotword_external_start_cp_process(void)
{
    norflash_api_flush_disable(NORFLASH_API_USER_CP, (uint32_t)cp_accel_init_done, false);
    cp_accel_open(CP_TASK_HW, &TASK_DESC_HW);
    while (cp_accel_init_done() == false)
    {
        hal_sys_timer_delay_us(100);
    }
    norflash_api_flush_enable(NORFLASH_API_USER_CP);

    GLOG_I("gsound_custom_hotword_external_start_cp_process");
    return 0;
}

int gsound_custom_hotword_external_stop_cp_process(void)
{
    GLOG_I("external hotword stop the mic data processing in cp");
    cp_accel_close(CP_TASK_HW);
    return 0;
}

void gsound_custom_hotword_mcu_prepare(const char *model_id, uint32_t modelAddr, uint32_t modelLen)
{
    gsound_custom_hotwoed_set_cp_model_info(modelAddr, modelLen);
    gsound_custom_hotword_external_start_cp_process();
    norflash_api_flush_disable(NORFLASH_API_USER_GSOUND, (uint32_t)gsound_custom_cp_flush_enable, true);
    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_HW, CP_EVENT_HW_MODEL_LOAD));
}

void gsound_custom_hotword_mcu_start(void)
{
    // do nothing
}

void gsound_custom_hotword_mcu_process(uint8_t *ptrBuf, uint32_t length, uint8_t *outputPtr, uint32_t outputSize)
{
    isUpstream = gsound_custom_hotword_get_flag();
    gsound_custom_audio_get_encoded_buff_info(encodeBuf, &encodeBufLen);
    norflash_api_flush_disable(NORFLASH_API_USER_GSOUND1, (uint32_t)gsound_custom_cp_flush_disable, true);
    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_HW, CP_EVENT_HW_PROCESSING));
}

void gsound_custom_hotword_mcu_mic_open(void)
{
    // do nothing
}

void gsound_custom_hotword_mcu_mic_close(void)
{
    // do nothing
}

void gsound_custom_hotword_mcu_stream_started(void)
{
    gsound_custom_hotword_external_start_cp_process();
} 

void gsound_custom_hotword_mcu_stream_stoped(void)
{
    gsound_custom_hotword_external_stop_cp_process();
}

void gsound_custom_hotword_upstream_start(void)
{
    // do nothing;
}

void gsound_custom_hotword_detection_stop(void)
{
    // do nothing;
}

#ifdef __cplusplus
}
#endif

#endif
