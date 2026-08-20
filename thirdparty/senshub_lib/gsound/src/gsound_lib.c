/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#include <string.h>
#include "cmsis.h"
#include "hal_trace.h"
#ifdef RTOS
#include "cmsis_os.h"
#ifdef KERNEL_RTX
#include "rt_Time.h"
#endif
#endif
#include "sensor_hub_core_app_ai.h"
#include "sensor_hub_core_app_ai_ota.h"
#include "hotword_dsp_multi_bank_api.h"
#include "gsound_lib.h"

#ifdef RTOS
#define GSOUND_LOCK_EN
#endif

/// valid platform architecture string stored in hotword model file
#define PLATEFORM_ARCHITECTURE "CM4_MB"

/// invalid hotword model ID
#define INVALID_MODEL_ID "FRED"

/// memory bank count number in hotword model file
#define MEMORY_BANK_CNT 2 //!< text bank and data bank

/// max version string length in hotword model file
#define VERSION_STRING_MAX_LEN 12

/// valid header version number for hotword model file
#define MODEL_HEADER_VERSION 0

/// length of architecture string stored in hotword model file
#define ARCHITECTURE_LENGTH 16

/// buffer size to store the data section of hotword model file
#define GSOUND_MAX_HOTWORD_MODEL_DATA_BUFFER_SIZE 23524

/// buffer size to store the text section of hotword model file
#define GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE 43500

/// max alignment edian
#define GSOUND_MAX_HOTWORD_MODEL_ALIGNMENT_EDIAN 4

#define GSOUND_HOTWORD_MODEL_ID_BYTES 4

#define HOTWORD_MODEL_MAX_SIZE MODEL_FILE_BUF_SIZE
#define INVALID_MODEL_NUM 0xFF          //!< used to distinguish from 0 when first time bootup
#define DEFAULT_MODEL_NUM 1             //!< number of default supported hotword model
#define DEFAULT_HOTWORD_MODEL_ID "200Q" //!< default model ID, provided by Google

//#define SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL

typedef enum {
    GSOUND_HOTWORD_MMAP_TEXT,
    GSOUND_HOTWORD_MMAP_DATA,
    GSOUND_HOTWORD_MMAP_BSS
} GSoundHotwordMmapType;

typedef struct {
    char modelId[GSOUND_HOTWORD_MODEL_ID_BYTES];
    int bankCnt;
    uint8_t dataIdx;
    uint32_t dataSize;
    uint8_t textIdx;
    uint32_t textSize;
    GSoundHotwordMmapType bankType;
    void *bankAddr[MEMORY_BANK_CNT];
} MODEL_INFO_T;

typedef struct {
    char modelId[5];
    uint32_t startAddr;
    uint32_t len;
} HOTWORD_MODEL_INFO_T;

extern uint32_t __hotword_model_start[];
extern uint32_t __hotword_model_end[];

#ifndef SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL
static uint8_t EMBEDED_MODEL_FILE[HOTWORD_MODEL_MAX_SIZE] = {
#include "en_all.txt"
};

#define DEFAULT_MODEL_START_ADDR EMBEDED_MODEL_FILE

static HOTWORD_MODEL_INFO_T defaultModel[DEFAULT_MODEL_NUM] = {
    {DEFAULT_HOTWORD_MODEL_ID, (uint32_t)DEFAULT_MODEL_START_ADDR, HOTWORD_MODEL_MAX_SIZE},
};
#endif
POSSIBLY_UNUSED static bool gs_engine_need_update = false;

gs_key_word_handler_t gs_voice_fill_kws_infor_cb = NULL;
static bool gs_inited = 0;
static MODEL_INFO_T runtime_model_info;
static void *gs_mhandle = NULL;
static int gs_preamble_len_ms = 0;
static uint32_t gs_recog_cnt = 0;
static uint32_t gs_voice_read_ind = 0;

#ifdef GSOUND_LOCK_EN
osMutexDef(gsound_kws_op_mutex);
osMutexId gsound_kws_op_mutex_id;
#endif

static uint8_t __attribute__((aligned(4))) hotwordModelData[GSOUND_MAX_HOTWORD_MODEL_DATA_BUFFER_SIZE] = {0};
static uint8_t __attribute__((aligned(4))) hotwordModelText[GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE] = {0};

static void default_voice_word_handler(void * kws_info,uint16_t len)
{
    gs_recog_cnt++;
    TRACE(1,"[%d] VOICE SUCCESS", gs_recog_cnt);
}

POSSIBLY_UNUSED static uint32_t get_hotword_model_addr(void)
{
#ifndef SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL
    uint32_t addr = defaultModel[0].startAddr;

    TRACE(0, "%s: addr=%x, MODEL_FILE=%x, size=%d",
        __func__, addr, (uint32_t)EMBEDED_MODEL_FILE, sizeof(EMBEDED_MODEL_FILE));
    return addr;
#else
    return 0;
#endif
}

static uint32_t read_uint32_big_endian_and_increament(const uint8_t **read_ptr)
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

POSSIBLY_UNUSED static void read_model_file(void *modelAddr, MODEL_INFO_T *info)
{
    uint32_t readValue;
    GSoundHotwordMmapType mType;
    const uint8_t *pRead = (const uint8_t *)modelAddr;

    ASSERT(modelAddr, "invalid model address");
    ASSERT(info, "invalid info pointer");

    // model file header version check
    readValue = read_uint32_big_endian_and_increament(&pRead);
    TRACE(1,"model header version:%d", readValue);
    ASSERT(MODEL_HEADER_VERSION == readValue, "model file header version parse error");

    // model file library version check
    readValue = read_uint32_big_endian_and_increament(&pRead);
    TRACE(1,"hotword version:%d", readValue);
    ASSERT(((uint32_t)GoogleHotwordVersion()) == readValue, "model file library version parse error");

    // length of architecture string length
    readValue = read_uint32_big_endian_and_increament(&pRead);
    TRACE(1,"arch len=%d", readValue);
    TRACE(1,"arch string:");
    DUMP8("0x%02x ", pRead, readValue);
    ASSERT((readValue == strlen(PLATEFORM_ARCHITECTURE) &&
            memcmp(pRead, PLATEFORM_ARCHITECTURE, readValue) == 0),
           "arch info parse error");
    pRead += ARCHITECTURE_LENGTH;

    // memory bank num check
    info->bankCnt = (uint8_t)read_uint32_big_endian_and_increament(&pRead);
    ASSERT(MEMORY_BANK_CNT >= info->bankCnt, "model file bank cnt parse error");
    TRACE(1,"bankCnt:%x", info->bankCnt);

    for (uint8_t i = 0; i < info->bankCnt; i++) {
        // memory bank type
        mType = (GSoundHotwordMmapType)read_uint32_big_endian_and_increament(&pRead);
        TRACE(1,"mtype %d", mType);

        // memory bank offset
        readValue = read_uint32_big_endian_and_increament(&pRead);
        info->bankAddr[i] = (void *)(((uint8_t *)modelAddr) + readValue);
        TRACE(1,"memBank address: %p", info->bankAddr[i]);

        // memory bank length
        readValue = read_uint32_big_endian_and_increament(&pRead);

        switch (mType) {
        case GSOUND_HOTWORD_MMAP_TEXT:
            // For TEXT section don't copy to RAM
            info->textIdx = i;
            info->textSize = readValue;
            ASSERT(GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE >= info->textSize,
                   "model file text bank length error");
            break;
        case GSOUND_HOTWORD_MMAP_DATA:
            info->dataIdx = i;
            info->dataSize = readValue;
            ASSERT(GSOUND_MAX_HOTWORD_MODEL_DATA_BUFFER_SIZE >= info->dataSize,
                   "model file data bank length error");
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

POSSIBLY_UNUSED static int gsound_get_active_model_id_info(void * infor)
{
    return 0;
}

POSSIBLY_UNUSED static int gsound_update_active_model_id_infor(void * infor)
{
    return 0;
}

uint32_t app_gsound_voice_read_ind_ptr_get(uint32_t ** read_ind)
{
    *read_ind = &gs_voice_read_ind;
     return GS_VOICE_KWS_FRAME_PCM_LEN_REQUIRE;
}

static void load_data_and_init_lib(MODEL_INFO_T *info)
{
    static void *memBank[MEMORY_BANK_CNT];

#ifndef SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL
    memcpy((uint8_t *)hotwordModelData, (uint8_t *)info->bankAddr[info->dataIdx], info->dataSize);
    memcpy((uint8_t *)hotwordModelText, (uint8_t *)info->bankAddr[info->textIdx], info->textSize);
#endif

    memBank[info->dataIdx] = (void *)hotwordModelData;
    memBank[info->textIdx] = (void *)hotwordModelText;
    gs_mhandle = GoogleHotwordDspMultiBankInit((void **)memBank, info->bankCnt);

    TRACE(0, "%s: gs_mhandle=0x%x", __func__, (int)gs_mhandle);
    ASSERT(gs_mhandle != NULL, "%s: gs_mhandle is NULL", __func__);
}

int gsound_lib_init(bool init, gs_key_word_handler_t handler)
{
    int version;

    if (gs_inited == init) {
        return 0;
    }
    if (!init) {
        gs_voice_fill_kws_infor_cb = NULL;
        gs_inited = false;
        return 0;
    }

#ifdef GSOUND_LOCK_EN
    osMutexWait(gsound_kws_op_mutex_id, osWaitForever);
#endif

    version = GoogleHotwordVersion();
    TRACE(0, "%s: version=%d", __func__, version);


    MODEL_INFO_T modelInfo;
#ifndef SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL
    void *modeAddr = NULL;

    memset((uint8_t *)&modelInfo, 0, sizeof(modelInfo));

    modeAddr = (void *)get_hotword_model_addr();
    read_model_file(modeAddr, &modelInfo);
#else
    modelInfo = runtime_model_info;
    TRACE(1,"gs_engine_need_update = %d",gs_engine_need_update);
#endif

    load_data_and_init_lib(&modelInfo);

    GoogleHotwordDspMultiBankReset(gs_mhandle);

    if (handler) {
        gs_voice_fill_kws_infor_cb = handler;
    } else {
        gs_voice_fill_kws_infor_cb = default_voice_word_handler;
    }
    gs_recog_cnt = 0;
    gs_inited = true;
    gs_engine_need_update = false;

#ifdef GSOUND_LOCK_EN
    osMutexRelease(gsound_kws_op_mutex_id);
#endif

    return 0;
}

uint32_t gsound_lib_parse(uint8_t *buf ,uint32_t len)
{
    int success = 0;
    int sampcnt = GS_VOICE_KWS_FRAME_SAMPLE_PCM_LEN_REQURE;
    int score = 99;

    ASSERT(gs_inited==true, "%s: not inited", __func__);

#ifdef GSOUND_LOCK_EN
    osMutexWait(gsound_kws_op_mutex_id, osWaitForever);
#endif

    if(gs_engine_need_update){
#ifdef GSOUND_LOCK_EN
        osMutexRelease(gsound_kws_op_mutex_id);
#endif
        return 0;
    }

    if (gs_mhandle) {
        success = GoogleHotwordDspMultiBankProcess((const void *)buf, sampcnt, &gs_preamble_len_ms, gs_mhandle);
        if (success) {
            GoogleHotwordDspMultiBankReset(gs_mhandle);
            TRACE(1,"Im ok google: score=%d, gs_preamble_len_ms=%d", score, gs_preamble_len_ms);
            if (gs_voice_fill_kws_infor_cb) {
                AI_KWS_INFOR_PAYLOAD_T payload;
                payload.ai_user = SENSOR_HUB_AI_USER_GG;
                payload.p.gg_kws_info.preambleMs = gs_preamble_len_ms;
                gs_voice_fill_kws_infor_cb((void*)&payload,sizeof(AI_KWS_INFOR_PAYLOAD_T));
            }
        }
    }
#ifdef GSOUND_LOCK_EN
    osMutexRelease(gsound_kws_op_mutex_id);
#endif
    return success;
}

void app_gsound_lib_voice_reset(void)
{
    gs_voice_read_ind = 0;
}

void app_gsound_lib_env_set_up(void * modeInfo)
{
#ifdef GSOUND_LOCK_EN
    if (gsound_kws_op_mutex_id == NULL) {
        gsound_kws_op_mutex_id = osMutexCreate(osMutex(gsound_kws_op_mutex));
    }
    osMutexWait(gsound_kws_op_mutex_id, osWaitForever);
#endif
    memcpy((uint8_t*)&runtime_model_info,(uint8_t*)modeInfo,sizeof(MODEL_INFO_T));
    TRACE(7,"modeId = %s bankCnt = %d data[%d][%d] text[%d][%d] type = %d",runtime_model_info.modelId,runtime_model_info.bankCnt,
        runtime_model_info.dataIdx,runtime_model_info.dataSize,
        runtime_model_info.textIdx,runtime_model_info.textSize,
        runtime_model_info.bankType);
    gs_engine_need_update = true;

#ifndef SENSOR_HUB_ONLY_UPGRADE_VALID_MODEL
    app_sensor_hub_data_update_section_load_register(SENSOR_HUB_DATA_UPDATE_SECTION_GG_MAGIC_CODE,(uint32_t)EMBEDED_MODEL_FILE,HOTWORD_MODEL_MAX_SIZE);
#else
    app_sensor_hub_data_update_section_load_register(SENSOR_HUB_DATA_UPDATE_SECTION_GG_DATA_MAGIC_CODE,(uint32_t)hotwordModelData,GSOUND_MAX_HOTWORD_MODEL_DATA_BUFFER_SIZE);
    app_sensor_hub_data_update_section_load_register(SENSOR_HUB_DATA_UPDATE_SECTION_GG_TEXT_MAGIC_CODE,(uint32_t)hotwordModelText,GSOUND_MAX_HOTWORD_MODEL_TEXT_BUFFER_SIZE);
#endif

#ifdef GSOUND_LOCK_EN
    osMutexRelease(gsound_kws_op_mutex_id);
#endif
}

