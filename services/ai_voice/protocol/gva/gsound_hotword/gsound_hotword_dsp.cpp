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
#ifdef GSOUND_HOTWORD_ON_DSP
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "heap_api.h"
#include "ai_manager_dsp.h"
#include "ai_thread_dsp.h"
#include "gsound_hotword_dsp.h"
#include "gsound_hotword_common.h"
#include "gsound_custom_hotword_external.h"
#include "gsound_custom_audio.h"
#include "cqueue.h"
#include "app_utils.h"
#include "hal_location.h"
#ifdef BISTO_DUMP_AUDIO
#include "audio_dump.h"
#endif

#include "hotword_dsp_api.h"
#include "hal_sleep.h"

//!< must correspond to specific model ID, @see EN_HOTWORD_MODEL_ID
const uint8_t EMBEDED_MODEL_FILE[] = {
#include "res/gs_hw/y_google_small_en_all.txt"
};

#define ALIGN_SIZE    (16)

//Cm4_sm:2200\2201\2202
//Cm4_lg:2210\2211\2212
//Cm55_sm:b100\b101\b102
#define EN_HOTWORD_MODEL_ID         "9000"        //!< default model ID, provided by Google
#define UNIVERSAL_HOTWORD_MODEL_ID  "9001"        //!< default model ID, provided by Google
#define JP_HOTWORD_MODEL_ID         "9002"

#define DSP_DEFAULT_MODEL_ID     EN_HOTWORD_MODEL_ID
#define DSP_MODEL_START_ADDR     (EMBEDED_MODEL_FILE)

#define MODEL_EN_ALL_CRC      (0x77B207E6)
#define MODEL_UNIVERSAL_CRC   (0xCFA80AC4)
#define MODEL_JA_JP_CRC       (0xAA8CA65C)

DSP_GSOUND_HW_CONTEXT_T dsp_gsound_hw_context;
DSP_GSOUND_AUDIO_CONTEXT_T dsp_gsound_audio_context;

static bool isModelLoaded = false;
static uint32_t dsp_model_file_sync_len = 0;
SRAM_BSS_LOC uint8_t dsp_share_mem_buf[GSOUND_SHARE_MEM_SIZE] = {0};
static uint8_t loadModelId[GSOUND_HOTWORD_MODEL_ID_BYTES] = {0};
static uint8_t dspPcmDataCacheBuf[DSP_PCM_DATA_CACHE_BUFFER_SIZE] = {0,};
static uint32_t dspSleepLockCnt = 0;
#ifdef GSOUND_STATIC_MALLOC
static uint8_t __attribute__((aligned(ALIGN_SIZE))) hwModelText[GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE] = {0,};
#else
static uint8_t *hwModelText = NULL;
#endif

osMutexDef(hotwordDataCacheMutex);

/// used to mark the output SBC frame length
uint32_t outputSbcFrameLen = 0;
/// used to mark if someone is handling @see outputSbcFrameLen
bool outputSbcFrameLenHandling = false;
double frameCntPerMs = 0.0;

static uint32_t _read_uint32_big_endian_and_increment(const uint8_t **read_ptr)
{
    uint8_t i = 0;
    uint32_t ret = 0;
    for (i = 0; i < 4; i++)
    {
        ret |= **read_ptr << (8 * (3 - i));
        (*read_ptr)++;
    }
    return ret;
}

void dsp_gsound_lock_sleep(void)
{
    uint32_t lock = int_lock();
    hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_GSOUND);
    dspSleepLockCnt++;
    int_unlock(lock);
}

void dsp_gsound_unlock_sleep(void)
{
    uint32_t lock = int_lock();
    if (dspSleepLockCnt > 0)
    {
        dspSleepLockCnt--;
        if (dspSleepLockCnt == 0)
        {
            hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_GSOUND);
        }
    }
    int_unlock(lock);
}

static void _read_model_file(void *modelAddr, MODEL_INFO_T *info)
{
    ASSERT(modelAddr, "invalid model address");
    ASSERT(info, "invalid info pointer");

    uint32_t readValue;
    GSoundHotwordMmapType mType;
    const uint8_t *pRead = (const uint8_t *)modelAddr;

    // model file header version check
    readValue = _read_uint32_big_endian_and_increment(&pRead);
    GLOG_I("model header version: 0x%0x", readValue);
    // ASSERT(MODEL_HEADER_VERSION == readValue,
    //        "model file header version parse error");

    // model file library version check
    readValue = _read_uint32_big_endian_and_increment(&pRead);
    GLOG_I("hotword version: 0x%0x", readValue);

    // ASSERT(((uint32_t)GoogleHotwordVersion()) == readValue,
    //        "model file library version parse error");

    // length of architecture string length
    readValue = _read_uint32_big_endian_and_increment(&pRead);
    GLOG_I("arch len %d", readValue);
    GLOG_I("arch string:");
    DUMP8("0x%02x ", pRead, readValue);
    // ASSERT((readValue == strlen(PLATEFORM_ARCHITECTURE) &&
    //         memcmp(pRead, PLATEFORM_ARCHITECTURE, readValue) == 0),
    //        "arch info parse error");
    pRead += ARCHITECTURE_LENGTH;

    // memory bank num check
    info->bankCnt = (uint8_t)_read_uint32_big_endian_and_increment(&pRead);
    // ASSERT(MEMORY_BANK_CNT >= info->bankCnt,
    //        "model file bank cnt parse error");
    GLOG_I("bankCnt:%x", info->bankCnt);

    for (uint8_t i = 0; i < info->bankCnt; i++)
    {
        // memory bank type
        mType = (GSoundHotwordMmapType)_read_uint32_big_endian_and_increment(&pRead);
        GLOG_I("mtype %d", mType);

        // memory bank offset
        readValue = _read_uint32_big_endian_and_increment(&pRead);
        info->bankAddr[i] = (void *)(((uint8_t *)modelAddr) + readValue);
        GLOG_I("memBank address: %p", info->bankAddr[i]);

        // memory bank length
        readValue = _read_uint32_big_endian_and_increment(&pRead);

        switch (mType)
        {
        case GSOUND_HOTWORD_MMAP_TEXT:
            // For TEXT section don't copy to RAM
            info->textIdx = i;
            info->textSize = readValue;
            ASSERT(GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE >= info->textSize,
                   "model file text bank length error");
            break;
        case GSOUND_HOTWORD_MMAP_BSS:
            // Not supported yet. Need to allocate scratch space
            ASSERT(0, "BSS not implemented");
            break;
        default:
            ASSERT(0, "Bad hw mmap");
        }
    }
}

void dsp_gsound_hotword_external_detect_kws_process(uint8_t * rawDataBuf,uint32_t rawDataLen)
{
    //// detecet hotword
    if (HW_DETECT_STATUS_ONGOING == dsp_gsound_hw_context.hotwordDetectStatus)
    {
        uint32_t sampleIdx = 0, frameLen = kGoogleHotwordInBlockSize * GSOUND_SBC_SIZE_PER_SAMPLE;
        uint32_t total = rawDataLen / frameLen;
        while (sampleIdx < total)
        {
            int hotword_detected =
            GoogleHotwordDspProcess(&rawDataBuf[sampleIdx * frameLen],
                         kGoogleHotwordInBlockSize, &dsp_gsound_hw_context.preambleMs);

            if (hotword_detected) {
                GLOG_I("external hotword detected, preableMs:%d", dsp_gsound_hw_context.preambleMs);
                GoogleHotwordDspReset();

                dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_START_UPSTREAM;
                dsp_ai_send_msg(DSP_AI_USER_GEMINI,
                                        DSP_AI_GSOUND_CMD_HW_DETECTED,
                                        &dsp_gsound_hw_context.preambleMs,
                                        sizeof(dsp_gsound_hw_context.preambleMs));
            }
            sampleIdx += 1;
        }
    }
}

void dsp_gsound_hotword_external_notify_glib_data_avaliable(uint8_t *encodedDataBuf,
                                                 uint32_t encodedDataLen)
{
    if (HW_DETECT_STATUS_UPSTREAMING == dsp_gsound_hw_context.hotwordDetectStatus)
    {
        if (dsp_gsound_hw_context.isEmptyLastTime)
        {
            // update the cache buffer status
            dsp_gsound_hw_context.isEmptyLastTime = false;

            dsp_gsound_hw_context.newAvailableDataLen = encodedDataLen;
            uint32_t encoded_len = encodedDataLen;
            dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_HW_NEW_DATA_AVAILABLE, &encoded_len, sizeof(encoded_len));
        }
    }
}

void dsp_gsound_hotword_external_process_data(uint8_t *rawDataBuf,
                                              uint32_t rawDataLen)
{
    if (HW_DETECT_STATUS_IDLE != dsp_gsound_hw_context.hotwordDetectStatus)
    {
        dsp_gsound_hotword_external_detect_kws_process(rawDataBuf,rawDataLen);
    }
}

void dsp_gsound_mic_data_msg_handler(void)
{
    osMutexWait(dsp_gsound_hw_context.hotwordDataCacheMutexId, osWaitForever);

    uint32_t dataCnt = LengthOfCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue));
    if (dataCnt >= DSP_PCM_DATA_FRAME_SIZE)
    {
        uint8_t *buf1 = NULL, *buf2 = NULL;
        uint32_t len1 = 0, len2 = 0;

        PeekCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue),DSP_PCM_DATA_FRAME_SIZE,
                    (CQItemType **)&buf1, &len1, (CQItemType **)&buf2, &len2);

        if (buf1 && len1)
        {
            dsp_gsound_hotword_external_process_data(buf1, len1);
        }

        if (buf2 && len2)
        {
            TRACE(0, "warining:: dsp ai voice queue len2:%d!!", len2);
            dsp_gsound_hotword_external_process_data(buf2, len2);
        }

        DeCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue), NULL, DSP_PCM_DATA_FRAME_SIZE);
    }

    osMutexRelease(dsp_gsound_hw_context.hotwordDataCacheMutexId);
}

void dsp_gsound_init(void)
{
    if (!isModelLoaded)
    {
        memset(&dsp_gsound_hw_context, 0, sizeof(dsp_gsound_hw_context));

        memcpy(dsp_gsound_hw_context.activeModelId, DSP_DEFAULT_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES);
        memcpy(loadModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES);

#ifndef GSOUND_STATIC_MALLOC
        if (!hwModelText)
        {
            hwModelText = (uint8_t *)malloc(GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE + ALIGN_SIZE - 1);
            if (!hwModelText) {
                GLOG_E("%s err:: malloc hwModelText failed!!!", __func__);
                return;
            }
            hwModelText = (uint8_t *)(((uint32_t)hwModelText + ALIGN_SIZE - 1) & ~(uint32_t)(ALIGN_SIZE - 1));
        }
#endif
        memset(hwModelText, 0, GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
        dsp_gsound_hw_context.hotwordModelText = hwModelText;
    }

    if (dsp_gsound_hw_context.hotwordDataCacheMutexId == NULL)
    {
        dsp_gsound_hw_context.hotwordDataCacheMutexId = osMutexCreate((osMutex(hotwordDataCacheMutex)));
    }

    InitCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue),
               DSP_PCM_DATA_CACHE_BUFFER_SIZE,
               dspPcmDataCacheBuf);

    dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
    dsp_gsound_hw_context.hotwordBufStatus = HW_BUF_STATUS_IDLE;
    dsp_gsound_hw_context.isEmptyLastTime = true;

    // dsp_share_mem_buf = (uint8_t *)aon_mbx_heap_calloc(GSOUND_SHARE_MEM_SIZE, sizeof(uint8_t));
    // ASSERT(dsp_share_mem_buf != NULL, "dsp_share_mem_buf malloc failed!!");
    // memset(dsp_share_mem_buf, 0, GSOUND_SHARE_MEM_SIZE * sizeof(uint8_t));

    dsp_gsound_sync_mcu_init();

#ifdef BISTO_DUMP_AUDIO
    audio_dump_init(DSP_PCM_DATA_FRAME_SIZE / 2, 2, 1);
#endif
}

void dsp_gsound_sync_mcu_init(void)
{
    uint32_t mem = ADDR_CPU_TO_DEV((uint32_t)dsp_share_mem_buf);
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_INIT, &mem, sizeof(uint32_t));
}

void dsp_gsound_open_mic(void)
{
    GLOG_I("%s isStream ?:%d", __func__, dsp_gsound_audio_context.micDtatStreaming);

    if (dsp_gsound_audio_context.micDtatStreaming)
    {
        GLOG_I("mic data already streaming");
    }
    else
    {
        memset(dspPcmDataCacheBuf, 0, DSP_PCM_DATA_CACHE_BUFFER_SIZE);

        dsp_gsound_audio_context.micDtatStreaming = true;
        app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_12M);
    }
}

void dsp_gsound_close_mic()
{
    dsp_gsound_audio_context.micDtatStreaming = false;
    app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
}

void dsp_gsound_audio_interface_init(GSoundAudioInterface *handler)
{
    dsp_gsound_audio_context.handler = handler;
}

void dsp_gsound_audio_store_audio_in_settings(const void *config)
{
    memcpy((void *)&dsp_gsound_audio_context.libSettings, (void *)config, sizeof(GSoundTargetAudioInSettings));
    GLOG_D("received audio in settings");
    GLOG_D("bitpool:%d", dsp_gsound_audio_context.libSettings.sbc_bitpool);
    GLOG_D("enable_sidetone:%d", dsp_gsound_audio_context.libSettings.enable_sidetone);
    GLOG_D("raw_samples_required:%d", dsp_gsound_audio_context.libSettings.raw_samples_required);
    GLOG_D("include_sbc_headers:%d", dsp_gsound_audio_context.libSettings.include_sbc_headers);
}

bool dsp_gsound_handle_mic_data(uint8_t *micData, uint16_t len)
{
    bool ret = false;
    dsp_ai_send_rsp(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_MIC_DATA, NULL, 0);
    if (dsp_gsound_audio_context.micDtatStreaming)
    {
        ASSERT(micData, "%s invalid parameters for mic data", __func__);

        osMutexWait(dsp_gsound_hw_context.hotwordDataCacheMutexId, osWaitForever);
        uint32_t availableLen = AvailableOfCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue));

        // throw the earliest cached data, if the queue is not enough
        if (availableLen < len)
        {
            // GLOG_I("arrive %d will remove %d bytes", len, len - availableLen);
            DeCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue), NULL, len - availableLen);
        }

        EnCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue), micData, len);
        osMutexRelease(dsp_gsound_hw_context.hotwordDataCacheMutexId);

        if (DSP_PCM_DATA_CACHE_BUFFER_SIZE - availableLen + len >= DSP_PCM_DATA_FRAME_SIZE)
        {
            ret = true;
        }
    }
    return ret;
}

void dsp_gsound_hw_start_stream(void)
{
    dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_UPSTREAMING;
}

int dsp_gsound_hw_stop_stream(void)
{
    int ret = 0;

    GLOG_I("current hotword detection status:%d", dsp_gsound_hw_context.hotwordDetectStatus);

    if (HW_DETECT_STATUS_UPSTREAMING == dsp_gsound_hw_context.hotwordDetectStatus)
    {
        // enable the local mic data processing again
        dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_ONGOING;
    }
    return ret;
}

void dsp_gsound_hw_stop_detection(void)
{
    dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
    dsp_ai_send_msg(DSP_AI_USER_GEMINI,
                            DSP_AI_GSOUND_CMD_HW_STOP_DETECTION,
                            NULL, 0);
}

WEAK int DebugVsnprintf(char *str, size_t size, const char *format) {
    return 0;
}

void dsp_gsound_load_model(uint8_t *modelId)
{
    /// active default model
    MODEL_INFO_T defaultModel = {0};
    _read_model_file((void *)DSP_MODEL_START_ADDR, &defaultModel);
    // update the local saved active model info
    memcpy(dsp_gsound_hw_context.activeModelId, modelId, GSOUND_HOTWORD_MODEL_ID_BYTES);

    const char *dsp_identifier = GoogleHotwordDspIdentifier();
    GLOG_I("Hotword DSP identifier is %s", dsp_identifier);

    dsp_gsound_hw_context.maxPreambleMs = GoogleHotwordDspGetMaximumAudioPreambleMs();

    int result = GoogleHotwordDspLoad((void *)EMBEDED_MODEL_FILE, sizeof(EMBEDED_MODEL_FILE),
                        (void *)dsp_gsound_hw_context.hotwordModelText, GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
    if (result) {
        GLOG_W("Unable to initialize Hotword. Error %d", result);
    }

    isModelLoaded = true;
}

void dsp_gsound_hw_model_activate(MODEL_INFO_T *info)
{
    GSOUND_MODEL_REQ_T req;
    if (memcmp(info->modelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES) == 0)
    {
        dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_IDLE;
        req.needUpdateMdl = false;
        GLOG_I("%s is invalid", __func__);
    }
    else if ((!memcmp(dsp_gsound_hw_context.activeModelId, INVALID_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES) &&
             !memcmp(info->modelId, DSP_DEFAULT_MODEL_ID, GSOUND_HOTWORD_MODEL_ID_BYTES)) ||
             !memcmp(info->modelId, dsp_gsound_hw_context.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES))
    {
        dsp_gsound_load_model((uint8_t *)(info->modelId));
        req.needUpdateMdl = false;
        // set hotword status to DETECT_ONGOING
        // start hotword detection progress
        dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_ONGOING;

        // open mic and start capture stream
        dsp_gsound_open_mic();
        GLOG_I("%s is correct model", __func__);
    }
    else /// model have changed, need load from bth
    {
        dsp_model_file_sync_len = 0;
        req.needUpdateMdl = true;
        memcpy(req.modelId, info->modelId, GSOUND_HOTWORD_MODEL_ID_BYTES);
        memcpy(loadModelId, info->modelId, GSOUND_HOTWORD_MODEL_ID_BYTES);
        dsp_gsound_lock_sleep();
        GLOG_I("%s need load model from bth", __func__);
    }
    dsp_ai_send_msg(DSP_AI_USER_GEMINI,
                            DSP_AI_GSOUND_CMD_MODEL_FILE_REQ,
                            (uint8_t *)&req, sizeof(GSOUND_MODEL_REQ_T));
}

void dsp_gsound_sync_model_file(GSOUND_SYNC_MODEL_INFO_T *modelInfo)
{
    GLOG_I("%s sync:%d info_len:%d model_size:%d", __func__, dsp_model_file_sync_len, modelInfo->len, sizeof(EMBEDED_MODEL_FILE));
    if (dsp_model_file_sync_len + modelInfo->len <= sizeof(EMBEDED_MODEL_FILE))
    {
        if (modelInfo->startAddr != (uint32_t)dsp_share_mem_buf)
        {
            GLOG_I("%s sync model addr 0x%0x, %p", __func__, modelInfo->startAddr, dsp_share_mem_buf);
        }
        memcpy((void *)(DSP_MODEL_START_ADDR + dsp_model_file_sync_len),
               (void *)dsp_share_mem_buf, modelInfo->len);

        GLOG_I("%s model header info is:", __func__);
        DUMP8("%2x ", (uint8_t *)dsp_share_mem_buf, 16);
        dsp_model_file_sync_len += modelInfo->len;
        if (dsp_model_file_sync_len >=  sizeof(EMBEDED_MODEL_FILE))
        {
            dsp_gsound_unlock_sleep();
            dsp_gsound_load_model(loadModelId);
            // set hotword status to DETECT_ONGOING
            // start hotword detection progress
            dsp_gsound_hw_context.hotwordDetectStatus = HW_DETECT_STATUS_ONGOING;

            // open mic and start capture stream
            dsp_gsound_open_mic();
        }
    }
    else
    {
        GLOG_I("dsp model file mem is not enough!!");
    }

    dsp_ai_send_rsp(DSP_AI_USER_GEMINI,
                            DSP_AI_GSOUND_CMD_SYNC_MODEL_FILE, NULL, 0);
}

void dsp_gsound_hw_start_detection(GSOUND_START_DECT_INFO_T *starInfo)
{
    GSoundTargetAudioInSettings *audio_config = (GSoundTargetAudioInSettings *)&(starInfo->audioSetting);

    ASSERT(audio_config, "%s, invalid parameters", __func__);

    ResetCQueue(&(dsp_gsound_hw_context.hotwordDataCacheQueue));

    // store audio_config
    dsp_gsound_audio_store_audio_in_settings(audio_config);

    dsp_gsound_hw_model_activate(&(starInfo->modelInfo));
}

double dsp_gsound_audio_get_sbc_frame_cnt_per_ms(void)
{
    return frameCntPerMs;
}

void dsp_gsound_msg_handler(void *msg)
{
    DSP_AI_MESSAGE_BLOCK *gsoundMsg = (DSP_AI_MESSAGE_BLOCK *)msg;
    switch (gsoundMsg->id)
    {
        case DSP_GSOUND_MSG_INIT:
        {
            dsp_gsound_init();
        }
        break;

        case DSP_GSOUND_MSG_OPEN_MIC:
        {
            dsp_gsound_open_mic();
        }
        break;

        case DSP_GSOUND_MSG_CLOSE_MIC:
        {
            dsp_gsound_close_mic();
        }
        break;

        case DSP_GSOUND_MSG_HW_START_DETECTION:
        {
            dsp_gsound_hw_start_detection(&(gsoundMsg->p.startDectInfo));
        }
        break;

        case DSP_GSOUND_MSG_HW_STOP_DETECTION:
        break;

        case DSP_GSOUND_MSG_HW_START_STREAM:
        {
            dsp_gsound_hw_start_stream();
        }
        break;

        case DSP_GSOUND_MSG_HW_STOP_STREAM:
        {
            dsp_gsound_hw_stop_stream();
        }
        break;

        case DSP_GSOUND_MSG_HW_MODEL_ACTIVATE:
        {
            //dsp_gsound_hw_model_activate(&(gsoundMsg->p.modelInfo));
        }
        break;

        case DSP_GSOUND_MSG_SYNC_MODEL_FILE:
        {
            dsp_gsound_sync_model_file(&(gsoundMsg->p.syncInfo));
        }
        break;

        case DSP_GSOUND_MSG_MIC_DATA:
        {
            dsp_gsound_mic_data_msg_handler();
        }
        break;

        default:
        break;
    }
}

void dsp_gsound_process(uint16_t cmd, uint8_t* ptr, uint16_t len)
{
    if (cmd != DSP_AI_GSOUND_CMD_MIC_DATA)
    {
        GLOG_I("%s cmd:%d len:%d", __func__, cmd, len);
    }

    bool sendMsg = true;
    POSSIBLY_UNUSED DSP_AI_MESSAGE_BLOCK msg;

    switch(cmd)
    {
        case DSP_AI_GSOUND_CMD_INIT:
        {
            app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_26M);
            dsp_ai_voice_init();
            msg.id = DSP_GSOUND_MSG_INIT;
        }
        break;
        case DSP_AI_GSOUND_CMD_OPEN_MIC:
        {
            ASSERT(ptr, "%s invalid parameters for open mic", __func__);
            msg.id = DSP_GSOUND_MSG_OPEN_MIC;
        }
        break;
        case DSP_AI_GSOUND_CMD_CLOSE_MIC:
        {
            dsp_gsound_close_mic();
            sendMsg = false;
        }
        break;
        case DSP_AI_GSOUND_CMD_MIC_DATA:
        {
            if (dsp_gsound_handle_mic_data(ptr, len))
            {
                msg.id = DSP_GSOUND_MSG_MIC_DATA;
            }
            else
            {
                sendMsg = false;
            }
        }
        break;
        case DSP_AI_GSOUND_CMD_HW_START_DETECTION:
        {
            ASSERT(ptr, "%s invalid parameters for hw start detection", __func__);
            msg.id = DSP_GSOUND_MSG_HW_START_DETECTION;
            memcpy(&(msg.p.startDectInfo), (void *)ptr, sizeof(GSOUND_START_DECT_INFO_T));
        }
        break;
        case DSP_AI_GSOUND_CMD_HW_START_STREAM:
        {
            msg.id = DSP_GSOUND_MSG_HW_START_STREAM;
        }
        break;
        case DSP_AI_GSOUND_CMD_HW_STOP_STREAM:
        {
            msg.id = DSP_GSOUND_MSG_HW_STOP_STREAM;
        }
        break;
        case DSP_AI_GSOUND_CMD_HW_STOP_DETECTION:
        {
            dsp_gsound_hw_stop_detection();
            app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
            sendMsg = false;
        }
        break;
        case DSP_AI_GSOUND_CMD_HW_MODEL_ACTIVATE:
        {
            // ASSERT(ptr, "%s invalid parameters for hw model activate", __func__);
            // msg.id = DSP_GSOUND_MSG_HW_MODEL_ACTIVATE;
            // memcpy(&(msg.p.modelInfo), ptr, sizeof(MODEL_INFO_T));
        }
        break;
        case DSP_AI_GSOUND_CMD_SYNC_MODEL_FILE:
        {
            msg.id = DSP_GSOUND_MSG_SYNC_MODEL_FILE;
            memcpy(&(msg.p.syncInfo), ptr, sizeof(GSOUND_SYNC_MODEL_INFO_T));
        }
        break;
        default:
            sendMsg = false;
            break;
    }

    if (sendMsg)
    {
        dsp_ai_mailbox_put(&msg);
    }
}

#endif // #ifdef GSOUND_HOTWORD_ON_DSP