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
#include "audio_dump.h"
#include "app_ai_if_thirdparty.h"
#include "norflash_api.h"
#include "gsound_hotword_common.h"
#include "cp_accel.h"
#include "app_utils.h"
#include "app_ai_voice.h"
#include "app_ai_if.h"
#include "ai_manager.h"
#include "ai_thread.h"

#ifdef BT_SVC_MODULE_BT_ENABLED
#include "bts_core_if.h"
#endif

#ifdef IBRT
#include "app_ai_tws.h"
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#endif
#endif

#include "hotword_dsp_api.h"

#ifdef VOICE_DETECTOR_EN
#include "app_voice_detector.h"
#endif

#ifdef GSOUND_HOTWORD_ON_DSP
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#include "ai_manager_dsp.h"
#endif

/************************private type defination****************************/

/**********************private function declearation************************/

/************************private variable defination************************/
static uint8_t emptyFrame[GSOUND_TARGET_MAX_SBC_FRAME_LEN] = {
    0x00, 0x00, 0x00, 0x00,
    0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb,
    0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb,
    0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb,
    0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb, 0x6d, 0xb6, 0xdb,
};

HW_EXTERNAL_CONTEXT_T EHWctx;
#ifdef GSOUND_STATIC_MALLOC
static uint8_t sbcDataCacheBuf[HOTWORD_SBC_DATA_CACHE_BUF_MAX_LEN] = {0,};
#else
static uint8_t *sbcDataCacheBuf = NULL;
#endif

osMutexDef(hotwordDataCacheMutex);
static uint8_t libCacheBuf[LIB_ENCODED_DATA_CACHE_BUFFER_SIZE] = {0};

/************************private macro defination***************************/

/****************************function defination****************************/
void *gsound_custom_hotword_external_get_env(void)
{
    return (void *)&EHWctx;
}

void gsound_custom_hotword_external_store_interface(const GSoundHotwordInterface *handlers)
{
    EHWctx.hotwordInterface = handlers;
}

void gsound_custom_hotword_external_store_active_model(const char *model_id,
                                                       uint8_t model_length)
{
    GLOG_I("%s EHWctx.hotwordDetectStatus:%d", __func__, EHWctx.hotwordDetectStatus);

    if (0 == model_length || NULL == model_id)
    {
        GLOG_I("disable all models");

        // disable all hotword models
        memcpy(EHWctx.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES);
        EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
    }
    else
    {
        GLOG_I("activate model id(len %d): %s", model_length, model_id);

        // TODO: parse the incoming param, save the glib configuration and enable corresponding models
    }
}

void gsound_custom_hotword_external_init_buffer(void)
{
    if (gsound_custom_hotword_if_need_cache_pcm())
    {
        uint8_t *pcmDataCacheBuf = gsound_custom_hotword_get_cache_pcm_buff();
        if (pcmDataCacheBuf)
        {
            memset(pcmDataCacheBuf, 0, PCM_DATA_CACHE_BUFFER_SIZE);
            for (uint8_t i = 0; i < PCM_DATA_CACHE_FRAME_NUM; i++)
            {
                EHWctx.micDataInputBuf[i] = pcmDataCacheBuf + (uint32_t)(i * GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE);
                GLOG_I("%s hotword queue len:%d pcmbuf %d :%p", __func__, HOTWORD_SBC_DATA_CACHE_BUF_MAX_LEN, i, EHWctx.micDataInputBuf[i]);
            }
        }
    }

    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
#ifndef GSOUND_STATIC_MALLOC
    if (!sbcDataCacheBuf)
    {
        sbcDataCacheBuf = (uint8_t *)malloc(HOTWORD_SBC_DATA_CACHE_BUF_MAX_LEN);
        if (!sbcDataCacheBuf) {
            ASSERT(0, "%s sbc buffer malloc failed!!!", __func__);
        }
    }
    else
    {
        GLOG_I("%s sbcDataCacheBuf %p have been inited!!!", __func__, sbcDataCacheBuf);
    }
#endif

    EHWctx.hotwordDataCacheBuf = sbcDataCacheBuf;

    // init mic data cache queue
    InitCQueue(&(EHWctx.hotwordDataCacheQueue),
               HOTWORD_SBC_DATA_CACHE_BUF_MAX_LEN,
               EHWctx.hotwordDataCacheBuf);
    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
}

void gsound_custom_hotword_external_deinit_buffer(void)
{
    GLOG_D("%s", __func__);

    for (uint8_t i = 0; i < PCM_DATA_CACHE_FRAME_NUM; i++)
    {
        EHWctx.micDataInputBuf[i] = NULL;
    }

    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
    EHWctx.hotwordDataCacheBuf = NULL;

    // reset mic data cache queue
    ResetCQueue(&(EHWctx.hotwordDataCacheQueue));
    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
}

void gsound_custom_hotword_external_reset_encode_queue(void)
{
    // reset mic data cache queue
    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
    ResetCQueue(&(EHWctx.hotwordDataCacheQueue));
    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
}

void gsound_custom_hotword_external_buf_init(void)
{
    while (HW_BUF_STATUS_IDLE != EHWctx.hotwordBufStatus)
    {
        hal_sys_timer_delay_us(10);
    }
    EHWctx.hotwordBufStatus = HW_BUF_STATUS_PROCESSING;
    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
    // Queue size is calculated according to EHWctx.hwConfig.audio_backlog_ms
    ResetCQueue(&(EHWctx.hotwordDataCacheQueue));
    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
    EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;

    EHWctx.micDataCacheIdx = 0;
    EHWctx.micDataProcessIdx = 0;
    EHWctx.micDataOutputBuf = NULL;

    for (uint8_t i = 0; i < PCM_DATA_CACHE_FRAME_NUM; i++)
    {
        EHWctx.micDataStatus[i] = HW_MIC_DATA_IDLE;
    }
}

void gsound_custom_hotword_external_start_detection(const GSoundTargetAudioInSettings *audio_config,
                                                    const GSoundTargetHotwordConfig *hw_config)
{
    // parameter validity check
    ASSERT(hw_config->audio_backlog_ms <= GSOUND_TARGET_MAX_HOTWORD_BUF_LEN_MS, "audio_backlog_ms exceed.");

    memcpy((void *)&EHWctx.hwConfig,
           (void *)hw_config,
           sizeof(GSoundTargetHotwordConfig));
    GLOG_I("audio_backlog_ms is set to:%d", EHWctx.hwConfig.audio_backlog_ms);

    // store audio_config
    gsound_custom_audio_store_audio_in_settings(audio_config);

    gsound_custom_hotword_external_buf_init();

    // allow bt enter sniff mode(since hotword detection is locally, no need to transmit audio data to APP)
    gsound_custom_bt_allow_sniff();

    // set hotword status to DETECT_ONGOING
    // start hotword detection progress
    EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_ONGOING;

    gsound_custom_hotword_mcu_start();

    // open mic and start capture stream
    gsound_custom_audio_open_mic(audio_config->sbc_bitpool);
}

void gsound_custom_hotword_external_request_data(uint32_t max_num_bytes,
                                                 uint32_t bytes_per_frame,
                                                 GSoundTargetHotwordDataMsg *sync_hw_data_out,
                                                 bool *ready_now_out)
{
    GLOG_V("[%s] bytes:%d, bytes_per_frame:%d", __func__, max_num_bytes, bytes_per_frame);
    uint32_t frameLen = gsound_custom_audio_get_output_sbc_frame_len();

    ASSERT(bytes_per_frame == frameLen,
           "SBC frame size is not expected:%d/%d",
           frameLen,
           bytes_per_frame);

    int maxOutput = max_num_bytes / bytes_per_frame;
    maxOutput *= bytes_per_frame;
    //unsigned int len1, len2;

    while (HW_BUF_STATUS_IDLE != EHWctx.hotwordBufStatus)
    {
        hal_sys_timer_delay_us(10);
    }
    EHWctx.hotwordBufStatus = HW_BUF_STATUS_PROCESSING;
    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);

    // libgsound ask for first packet data
    if (HW_DETECT_STATUS_START_UPSTREAM == EHWctx.hotwordDetectStatus)
    {
        gsound_custom_hotword_upstream_start();

        // calculate the libgsound required data length
        double frameCntPerMs = gsound_custom_audio_get_sbc_frame_cnt_per_ms();
        uint32_t dataCnt = ((uint32_t)(frameCntPerMs * EHWctx.preambleMs)) * frameLen;
        GLOG_I("%d bytes data is required from libgsound, cached data length:%d",
               dataCnt, LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue)));

        // make sure cached data is enough for libgsound required
        if (dataCnt > (uint32_t)LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue)))
        {
            dataCnt -= LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue));
            uint16_t emptyFrameNum = dataCnt / ARRAY_SIZE(emptyFrame);
            if (dataCnt % ARRAY_SIZE(emptyFrame))
            {
                emptyFrameNum++;
            }

            GLOG_D("%d frames empty data enqueued", emptyFrameNum);
            for (uint16_t i = 0; i < emptyFrameNum; i++)
            {
                // enqueue empty data to head of the queue
                ASSERT(CQ_OK == EnCQueueFront(&(EHWctx.hotwordDataCacheQueue), (CQItemType *)&emptyFrame, ARRAY_SIZE(emptyFrame)),
                       "%s EnCQueueFront error, avaliable:%d",
                       __func__, AvailableOfCQueue(&(EHWctx.hotwordDataCacheQueue)));
            }
        }
        else
        {
            // calculate the redundant data length and drop them
            dataCnt = LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue)) - dataCnt;
            DeCQueue(&(EHWctx.hotwordDataCacheQueue), NULL, dataCnt);
            GLOG_D("dropped %d cached data, left data length:%d",
                   dataCnt,
                   LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue)));
        }
    }

    sync_hw_data_out->bytes_per_frame = frameLen;

    // data cache buffer is empty
    if (CQ_OK == IsEmptyCQueue(&(EHWctx.hotwordDataCacheQueue)))
    {
        GLOG_W("hotword data cache buffer is empty");
        sync_hw_data_out->data1 = NULL;
        sync_hw_data_out->data2 = NULL;
        sync_hw_data_out->num_bytes1 = 0;
        sync_hw_data_out->num_bytes2 = 0;
        *ready_now_out = false;

        // mark buffer status, so that we can inform libgsound when new data come in
        EHWctx.isEmptyLastTime = true;
    }
    // data cache buffer is not empty
    else
    {
        maxOutput = (maxOutput < LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue)))
                        ? maxOutput
                        : LengthOfCQueue(&(EHWctx.hotwordDataCacheQueue));

        // // send data to libgsound
        // ASSERT(CQ_ERR != PeekCQueue(&(EHWctx.hotwordDataCacheQueue),
        //                             maxOutput,
        //                             (CQItemType **)&(sync_hw_data_out->data1),
        //                             &len1,
        //                             (CQItemType **)&(sync_hw_data_out->data2),
        //                             &len2),
        //                             "peek queue error");

        // sync_hw_data_out->num_bytes1 = len1;
        // sync_hw_data_out->num_bytes2 = len2;

        maxOutput = ((maxOutput < LIB_ENCODED_DATA_CACHE_BUFFER_SIZE)
                        ? maxOutput
                        : LIB_ENCODED_DATA_CACHE_BUFFER_SIZE);

        DeCQueue(&(EHWctx.hotwordDataCacheQueue), libCacheBuf, maxOutput);
        sync_hw_data_out->data1 = libCacheBuf;
        sync_hw_data_out->num_bytes1 = maxOutput;
        sync_hw_data_out->data2 = NULL;
        sync_hw_data_out->num_bytes2 = 0;
        *ready_now_out = true;

        GLOG_V("num_bytes1:%d, num_bytes2:%d, bytes_per_frame:%d",
               sync_hw_data_out->num_bytes1,
               sync_hw_data_out->num_bytes2,
               sync_hw_data_out->bytes_per_frame);
    }

    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
    EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;

    EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_UPSTREAMING;
}

void gsound_custom_hotword_data_consumed(GSoundTargetHotwordDataMsg *hw_data)
{
    GLOG_V("data1 consumed:%d, data2 consumed:%d, bytes_per_frame:%d",
           hw_data->num_bytes1, hw_data->num_bytes2, hw_data->bytes_per_frame);

    // while (HW_BUF_STATUS_IDLE != EHWctx.hotwordBufStatus)
    // {
    //     hal_sys_timer_delay_us(10);
    // }
    // EHWctx.hotwordBufStatus = HW_BUF_STATUS_PROCESSING;
    // osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
    // uint32_t readOffset = GetCQueueReadOffset(&(EHWctx.hotwordDataCacheQueue));
    // uint32_t dataPtr = hw_data->data1 - sbcDataCacheBuf;

    // if (readOffset == dataPtr)
    // {
    //     DeCQueue(&(EHWctx.hotwordDataCacheQueue), NULL, hw_data->num_bytes1 + hw_data->num_bytes2);
    // }
    // else
    // {
    //     GLOG_I("read pointer not match: %d,", readOffset);
    //     if ((readOffset > dataPtr) && )
    //     {
    //         DeCQueue(&(EHWctx.hotwordDataCacheQueue), NULL, hw_data->num_bytes1 + hw_data->num_bytes2 - readOffset + dataPtr);
    //     }
    // }
    // osMutexRelease(EHWctx.hotwordDataCacheMutexId);
    // EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;

    //gsound_bt_continue_transmit(GSOUND_CHANNEL_AUDIO);
}

void gsound_custom_hotword_external_init(void)
{
    GLOG_I("[%s]", __func__);

    memset(&EHWctx, 0, sizeof(EHWctx));

    if (EHWctx.hotwordDataCacheMutexId == NULL)
    {
        EHWctx.hotwordDataCacheMutexId = osMutexCreate((osMutex(hotwordDataCacheMutex)));
    }

    EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
    EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;
    EHWctx.isEmptyLastTime = true;
    memcpy(EHWctx.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES);

    if (gsound_custom_hotword_if_need_hw_buff())
    {
        uint8_t *hwModelText = gsound_custom_hotword_get_hw_buff();
        if (hwModelText)
        {
            memset(hwModelText, 0, GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
            EHWctx.hotwordModelText = hwModelText;
        }
    }
}

void gsound_custom_hotword_external_init_process(const char *model_id,
                                                 uint8_t model_length, bool reload)
{
    if (0 == model_length || NULL == model_id)
    {
        GLOG_W("all model will be disabled");
        /// clear out its active model disabling hotword until a valid model is provided
        memcpy(EHWctx.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES);
    }
    else
    {
        if (memcmp(EHWctx.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES) &&
            memcmp(EHWctx.activeModelId, model_id, GSOUND_HOTWORD_MODEL_ID_BYTES))
        {
            gsound_custom_set_model_actived(false);
        }

        // current model is not the incoming model
        if ((memcmp(model_id, EHWctx.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES)) ||(reload))
        {
            uint32_t loadAddr, loadLen = 0;
            // current model is not the incoming model
            // update the local saved active model info
            memcpy(EHWctx.activeModelId, model_id, GSOUND_HOTWORD_MODEL_ID_BYTES);

            GLOG_I("EHWctx.activeModelId is:");
            DUMP8("0x%02x ", EHWctx.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES);

            loadAddr = nv_record_gsound_rec_get_hotword_model_addr(model_id, false, &loadLen);
            GLOG_D("modelHeader addr:0x%0x len:%d", loadAddr, loadLen);
            ASSERT(loadAddr, "INVALID model address");

            gsound_custom_hotword_mcu_prepare(model_id, loadAddr, loadLen);
        }
        else
        {
            GLOG_I("model already inited before");
        }
    }
}

void gsound_custom_hotword_encoded_data_fill_in_target_cache(uint8_t * encodedDataBuf,uint32_t encodedDataLen)
{
    uint32_t availableCacheQueue = 0;
    uint32_t removeLen = 0;
    uint32_t frameLen = gsound_custom_audio_get_output_sbc_frame_len();

    osMutexWait(EHWctx.hotwordDataCacheMutexId, osWaitForever);
    availableCacheQueue = AvailableOfCQueue(&(EHWctx.hotwordDataCacheQueue));

    // throw the earliest cached data, if the queue is not enough
    if (availableCacheQueue < encodedDataLen)
    {
        if (HW_DETECT_STATUS_UPSTREAMING == EHWctx.hotwordDetectStatus)
        {
            GLOG_W("hotword data cache buff exceed!");
        }

        removeLen = ((encodedDataLen - availableCacheQueue) / frameLen) * frameLen;
        if (removeLen != (encodedDataLen - availableCacheQueue))
        {
            removeLen += frameLen;
        }

#ifdef GSOUND_HOTWORD_EXTERNAL
        DeCQueue(&(EHWctx.hotwordDataCacheQueue), NULL, removeLen);
#else
        DeCpQueue(&(EHWctx.hotwordDataCacheQueue), NULL, removeLen);
#endif
    }

#ifdef GSOUND_HOTWORD_EXTERNAL
        EnCQueue(&(EHWctx.hotwordDataCacheQueue), encodedDataBuf, encodedDataLen);
#else
        EnCpQueue(&(EHWctx.hotwordDataCacheQueue), encodedDataBuf, encodedDataLen);
#endif
    osMutexRelease(EHWctx.hotwordDataCacheMutexId);
}

void gsound_custom_hotword_external_handle_mic_data(uint8_t *ptrBuf, uint32_t length, uint8_t *outputPtr, uint32_t outputSize)
{
    ASSERT(GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE >= length, "invalid length:%d", length);
    uint32_t encodedSize = 0;

    /// stop encode data 
    if (app_ai_voice_is_upstreaming() &&
        (AIV_USER_GVA != _get_stream_monopolizer()))
    {
        gsound_custom_hotword_external_reset_encode_queue();
        GLOG_I("Pause detection as there is another active ai %d", _get_stream_monopolizer());
        return;
    }

    if (!gsound_custom_hotword_if_allow_process())
    {
        GLOG_I("Gemini error:: cp has not loaded flash");
        return;
    }

    if (gsound_custom_hotword_if_need_cache_pcm())
    {
        // configure the global param which will be used in co-processor
        uint8_t cacheIdx = EHWctx.micDataCacheIdx;
        if (EHWctx.micDataInputBuf[cacheIdx] == NULL)
        {
            gsound_custom_hotword_external_init_buffer();
            GLOG_W("mic data cache buffer %d is NULL, will drop the data", cacheIdx);
        }

        memcpy(EHWctx.micDataInputBuf[cacheIdx], ptrBuf, length);
        EHWctx.micDataInputLen[cacheIdx] = length;
        EHWctx.micDataOutputBuf = outputPtr;
        EHWctx.micDataOutputBufSize = outputSize;
        EHWctx.micDataStatus[cacheIdx] = HW_MIC_DATA_CACHED;
        EHWctx.micDataCacheIdx++;

        if (EHWctx.micDataCacheIdx >= PCM_DATA_CACHE_FRAME_NUM)
        {
            EHWctx.micDataCacheIdx = 0;
        }
    }

    encodedSize = gsound_custom_encode_handler(ptrBuf, length, outputPtr, outputSize);
    if (encodedSize == 0)
    {
        return;
    }

    gsound_custom_hotword_encoded_data_fill_in_target_cache(outputPtr, encodedSize);

    gsound_custom_hotword_mcu_process(ptrBuf, length, outputPtr, encodedSize);
}

void gsound_custom_hotword_internal_handle_mic_data(uint8_t *inputBuf, uint32_t inputLen,
                                                    uint8_t *outputBuf, uint32_t outputSize)
{
    uint32_t encodedSize = gsound_custom_encode_handler(inputBuf, inputLen, outputBuf, outputSize);
    if (encodedSize == 0)
    {
        return;
    }

    gsound_custom_audio_transmit_data_to_libgsound();
}

int gsound_custom_hotword_external_stop_stream(void)
{
    int ret = 0;
    GLOG_I("current hotword detection status:%d", EHWctx.hotwordDetectStatus);

    if (HW_DETECT_STATUS_UPSTREAMING == EHWctx.hotwordDetectStatus)
    {
        // enable the local mic data processing again
        EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_ONGOING;
        gsound_custom_hotword_external_buf_init();
    }
    else
    {
        ret = -1;
    }

    return ret;
}

void gsound_custom_hotword_external_stop_detection(bool voiceReady)
{
    // just encode the data and wait libgsound call
    // @see GSoundTargetAudioInOpen pass data to libgsound
    if (voiceReady)
    {
        GLOG_I("stop detection but not stop the stream");
    }
    else
    {
        // close the mic data capture
        gsound_custom_audio_close_mic();
    }

    gsound_custom_hotword_external_buf_init();
    gsound_custom_hotword_detection_stop();

    EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
}

int gsound_custom_hotword_get_lib_info(const GSoundHotwordLibInfo *const info_out)
{
    int ret = 0;

    // int version = GoogleHotwordVersion();
    // sprintf(EHWctx.libVersionStr, "%d", version);
    strcpy(EHWctx.libVersionStr, HOTWORD_LIB_VERSION);

    ASSERT(strlen(EHWctx.libVersionStr) < info_out->version_length,
        "version length exceeded:%d|%d", strlen(EHWctx.libVersionStr), info_out->version_length);
    strcpy(info_out->hotword_library_version, EHWctx.libVersionStr);
    GLOG_D("version is %s, strLen is %d", info_out->hotword_library_version, info_out->version_length);

    ASSERT(strlen(PLATEFORM_ARCHITECTURE) < info_out->arch_length,
        "arch length exceeded:%d|%d", strlen(PLATEFORM_ARCHITECTURE), info_out->arch_length);
    strcpy(info_out->hotword_library_architecture, PLATEFORM_ARCHITECTURE);

    uint8_t length = info_out->supported_model_length;
    ret = nv_record_gsound_rec_get_supported_model_id(info_out->supported_models, &length);
    ASSERT(length < info_out->supported_model_length,
        "supported model length exceeded:%d|%d", length, info_out->supported_model_length);

    ASSERT((GSOUND_HOTWORD_MODEL_ID_BYTES) < info_out->active_model_length,
        "active model length exceeded:%d|%d", GSOUND_HOTWORD_MODEL_ID_BYTES, info_out->active_model_length);
    if (memcmp(EHWctx.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES))
    {
        const char* terminator = STRING_TERMINATOR_NULL;
        memcpy(info_out->active_model, EHWctx.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES);
        memcpy((info_out->active_model + GSOUND_HOTWORD_MODEL_ID_BYTES), terminator, STRING_TERMINATOR_SIZE);
        GLOG_D("activated model: %s", info_out->active_model);
    }
    else
    {
        memset(info_out->active_model, 0, GSOUND_HOTWORD_MODEL_ID_BYTES);
        GLOG_D("no activated model");
    }

    return ret;
}
