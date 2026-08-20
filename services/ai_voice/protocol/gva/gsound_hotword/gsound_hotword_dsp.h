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
#ifndef __GSOUND_HOTWORD_DSP_H__
#define __GSOUND_HOTWORD_DSP_H__

#include "gsound_custom_hotword_external.h"
#include "gsound_target_audio_config.h"
#include "gsound_target_audio.h"
#include "gsound_dbg.h"

#ifdef __cplusplus
extern "C"{
#endif

//#define BISTO_DUMP_AUDIO (1)

/// m55 cache PCM data frame number
#define M55_PCM_DATA_CACHE_FRAME_NUM 4

/// m55 cache PCM data buffer length
/// @ see VOICE_SBC_PCM_DATA_SIZE_PER_HANDLE 48ms/16k/2bytes
#define DSP_PCM_DATA_FRAME_SIZE        (((48 * 16000) / 1000) * 2)
#define DSP_PCM_DATA_CACHE_BUFFER_SIZE (M55_PCM_DATA_CACHE_FRAME_NUM * DSP_PCM_DATA_FRAME_SIZE)

typedef struct{
    uint8_t hotwordDetectStatus;

    uint8_t hotwordBufStatus;
    bool isEmptyLastTime;
    uint8_t *hotwordDataCacheBuf;
    CQueue hotwordDataCacheQueue;
    osMutexId hotwordDataCacheMutexId;

    // // mark the incoming mic data(raw PCM data) info
    // uint8_t micDataCacheIdx;
    // uint8_t micDataProcessIdx;
    // uint8_t micDataStatus[M55_PCM_DATA_CACHE_FRAME_NUM];
    // uint8_t *micDataInputBuf[M55_PCM_DATA_CACHE_FRAME_NUM];
    // uint32_t micDataInputLen[M55_PCM_DATA_CACHE_FRAME_NUM];
    // uint8_t *micDataOutputBuf;

    uint32_t newAvailableDataLen;

    char libVersionStr[VERSION_STRING_MAX_LEN];
    char activeModelId[GSOUND_HOTWORD_MODEL_ID_BYTES];
    uint8_t *hotwordModelData;
    uint8_t *hotwordModelText;
    void *mHandle;
 
    const GSoundHotwordInterface *hotwordInterface;
    GSoundTargetHotwordConfig hwConfig;

    int preambleMs;
    int maxPreambleMs;
}DSP_GSOUND_HW_CONTEXT_T;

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
} DSP_GSOUND_AUDIO_CONTEXT_T;

void dsp_gsound_init(void);

void dsp_gsound_process(uint16_t cmd, uint8_t* ptr, uint16_t len);

void dsp_gsound_mic_data_msg_handler(void);

void dsp_gsound_msg_handler(void *msg);

int DebugVsnprintf(char *str, size_t size, const char *format);

void dsp_gsound_sync_mcu_init(void);

void dsp_gsound_close_mic();

bool dsp_gsound_handle_mic_data(uint8_t *micData, uint16_t len);

void dsp_gsound_hw_stop_detection(void);

#ifdef __cplusplus
}
#endif

#endif //#ifndef __GSOUND_HOTWORD_EXTERNAL_DSP_H__