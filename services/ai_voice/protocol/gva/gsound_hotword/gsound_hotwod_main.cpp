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
#include "stdlib.h"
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
#include "hotword_dsp_api.h"

#ifdef GSOUND_HOTWORD_ON_MAIN

#ifdef __cplusplus
extern "C" {
#endif

/************************private macro defination***************************/
#define ALIGN_SIZE    (16)

/************************private type defination****************************/

/**********************private function declearation************************/

/************************private variable defination************************/
extern HW_EXTERNAL_CONTEXT_T EHWctx;
#ifdef GSOUND_STATIC_MALLOC
static uint8_t __attribute__((aligned(ALIGN_SIZE))) hwModelText[GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE] = {0,};
#else
static uint8_t *hwModelText = NULL;
#endif

/****************************function defination****************************/
bool gsound_custom_hotword_if_allow_process(void)
{
    return true;
}

bool gsound_custom_hotword_if_need_cache_pcm(void)
{
    return false;
}

bool gsound_custom_hotword_if_need_hw_buff(void)
{
    return true;
}

uint8_t *gsound_custom_hotword_get_cache_pcm_buff(void)
{
    return NULL;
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
            GLOG_E("%s err:: malloc hwModelText failed!!!", __func__);
            return NULL;
        }
        hwModelText = (uint8_t *)(((uint32_t)hwModelText + ALIGN_SIZE - 1) & ~(uint32_t)(ALIGN_SIZE - 1));
    }
    return hwModelText;
#endif
}

void gsound_custom_hotword_external_detect_kws_process(uint8_t * rawDataBuf, uint32_t rawDataLen)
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
                GLOG_I("external hotword detected, preableMs:%d", EHWctx.preambleMs);
                GoogleHotwordDspReset();

                // update the hotword detect status
                EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_START_UPSTREAM;
                EHWctx.hotwordInterface->gsound_on_hotword_detected(gsound_custom_audio_get_bitpool());
            }
            sampleIdx += 1;
        }
    }
}

void gsound_custom_hotword_external_notify_glib_data_avaliable(uint8_t *encodedDataBuf,
                                                 uint32_t encodedDataLen)
{
    if (HW_DETECT_STATUS_UPSTREAMING == EHWctx.hotwordDetectStatus)
    {
        if (EHWctx.isEmptyLastTime)
        {
            // update the cache buffer status
            EHWctx.isEmptyLastTime = false;
            EHWctx.newAvailableDataLen = encodedDataLen;
            EHWctx.hotwordInterface->gsound_on_hotword_data_available(EHWctx.newAvailableDataLen);
        }
    }
}

void gsound_custom_hotword_external_process_data(uint8_t *rawDataBuf,
                                                 uint32_t rawDataLen,
                                                 uint8_t *encodedDataBuf,
                                                 uint32_t encodedDataLen,
                                                 bool upstreamFlag)
{
    // just transmit data to libgsound
    if (upstreamFlag)
    {
        GLOG_I("upstream data to libgsound");
        gsound_custom_audio_transmit_data_to_libgsound();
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
            gsound_custom_hotword_external_detect_kws_process(rawDataBuf,rawDataLen);
            gsound_custom_hotword_external_notify_glib_data_avaliable(encodedDataBuf,encodedDataLen);

            EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;
        }
        else
        {
            GLOG_I("will not cache hotword data because detect status is idle");
        }
    }
}

void gsound_custom_hotword_mcu_prepare(const char *model_id, uint32_t modelAddr, uint32_t modelLen)
{
    const char *dsp_identifier = GoogleHotwordDspIdentifier();
    GLOG_I("Hotword DSP identifier is %s", dsp_identifier);

    EHWctx.maxPreambleMs = GoogleHotwordDspGetMaximumAudioPreambleMs();

    int result = GoogleHotwordDspLoad((void *)modelAddr, modelLen,
                    (void *)hwModelText, GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
    if (result) {
        GLOG_W("Unable to initialize Hotword. Error %d", result);
    }
}

void gsound_custom_hotword_mcu_start(void)
{
    // do noting
}

void gsound_custom_hotword_mcu_process(uint8_t *ptrBuf, uint32_t length, uint8_t *encodeBuf, uint32_t encodeLen)
{
    bool flag = gsound_custom_hotword_get_flag();
    gsound_custom_hotword_external_process_data(ptrBuf, length, encodeBuf, encodeLen, flag);
}

void gsound_custom_set_model_actived(bool enable)
{
    // do nothing.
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
    // do nothing
} 

 void gsound_custom_hotword_mcu_stream_stoped(void)
{
    // do nothing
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
