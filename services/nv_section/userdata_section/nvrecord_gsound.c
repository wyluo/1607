/***************************************************************************
*
*Copyright 2015-2030 BES.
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
#include "cmsis.h"
#include "nv_section_dbg.h"
#include "nvrecord_gsound.h"
#include "factory_section.h"

#ifdef BISTO_ENABLED
#include "gsound_target_ota.h"

#ifdef GSOUND_HOTWORD_ENABLED
#include "gsound_hotword_common.h"
#endif

/************************private macro defination***************************/
#ifndef OTA_FLASH_LOGIC_ADDR
#define OTA_FLASH_LOGIC_ADDR        (FLASH_NC_BASE)
#endif

/************************private type defination****************************/

/************************extern function declearation***********************/

/**********************private function declearation************************/

/************************private variable defination************************/
#ifdef GSOUND_HOTWORD_ENABLED
extern uint32_t __hotword_model_start[];
extern uint32_t __hotword_model_end[];

#ifdef MODEL_FILE_EMBEDED
 //!< must correspond to specific model ID, @see EN_HOTWORD_MODEL_ID
const uint8_t EMBEDED_MODEL_FILE_EN [] __attribute__((used, section(".gsound_hotword_model_en"))) = {
#include "res/gs_hw/y_google_small_en_all.txt"
};
const uint8_t EMBEDED_MODEL_FILE_UNIVERSAL [] __attribute__((used, section(".gsound_hotword_model_universal"))) = {
#include "res/gs_hw/y_google_small_universal.txt"
};
const uint8_t EMBEDED_MODEL_FILE_JP [] __attribute__((used, section(".gsound_hotword_model_jp"))) = {
#include "res/gs_hw/y_google_small_ja_jp.txt"
};

/// NOTE: Add more embeded model file info here
//!< map to specific flash address within the bin file
#define EN_MODEL_START_ADDR             EMBEDED_MODEL_FILE_EN
#define UNIVERSAL_MODEL_START_ADDR      EMBEDED_MODEL_FILE_UNIVERSAL
#define JP_MODEL_START_ADDR             EMBEDED_MODEL_FILE_JP
#else /// #ifndef MODEL_FILE_EMBEDED
#define EN_MODEL_START_ADDR             __hotword_model_start
#define UNIVERSAL_MODEL_START_ADDR      (__hotword_model_start + HOTWORD_MODEL_MAX_SIZE)
#define JP_MODEL_START_ADDR             (__hotword_model_start + HOTWORD_MODEL_MAX_SIZE * 2)
#endif /// #ifdef MODEL_FILE_EMBEDED

HOTWORD_MODEL_INFO_T defaultModel[] = {
    {EN_HOTWORD_MODEL_ID, (uint32_t)EN_MODEL_START_ADDR, sizeof(EMBEDED_MODEL_FILE_EN)},
    {UNIVERSAL_HOTWORD_MODEL_ID, (uint32_t)UNIVERSAL_MODEL_START_ADDR, sizeof(EMBEDED_MODEL_FILE_UNIVERSAL)},
    {JP_HOTWORD_MODEL_ID, (uint32_t)JP_MODEL_START_ADDR, sizeof(EMBEDED_MODEL_FILE_JP)},
};

char supportedModels[GSOUND_MAX_SUPPORTED_HOTWORD_MODELS_BYTES] = {};
#endif /// #ifdef GSOUND_HOTWORD_ENABLED

static NV_GSOUND_INFO_T *nvrecord_gsound_p = NULL;

/****************************function defination****************************/
void nv_record_gsound_rec_reset(void)
{
    uint32_t lock = nv_record_pre_write_operation();
    nvrecord_gsound_p->supportedModelCnt = 0;
    nv_record_post_write_operation(lock);
}

void nv_record_gsound_rec_init(void)
{
    if (NULL == nvrecord_gsound_p)
    {
        nvrecord_gsound_p = &(nvrecord_extension_p->gsound_info);
    }

#ifdef GSOUND_HOTWORD_ENABLED
    /// init default supported model file(s)
    /// add to supported model file set(if it is not in this set)
    LOG_I("supportedModelCnt:%d", nvrecord_gsound_p->supportedModelCnt);
    if (nvrecord_gsound_p->supportedModelCnt == 0)
    {
        nv_record_gsound_rec_reset();
        uint8_t modelCnt = sizeof(defaultModel)/sizeof(HOTWORD_MODEL_INFO_T);
        for (uint8_t i = 0; i < modelCnt; i++)
        {
            LOG_I("hotword_model_start:0x%x", defaultModel[i].startAddr);
            nv_record_gsound_rec_add_new_model((void *)&defaultModel[i]);
        }
    }
#endif
}

void nv_record_gsound_rec_get_ptr(void **ptr)
{
    *ptr = nvrecord_gsound_p;
}

char *nv_record_gsound_get_default_hotword_model(void)
{
    return defaultModel[0].modelId;
}

void nv_record_gsound_rec_updata_enable_state(bool enable)
{
    LOG_I("gsound enable state update:%d->%d", nvrecord_gsound_p->isGsoundEnabled, enable);

    if (nvrecord_gsound_p->isGsoundEnabled != enable)
    {
        /// disable the MPU protection for write operation
        uint32_t lock = nv_record_pre_write_operation();

        /// update the enable state
        nvrecord_gsound_p->isGsoundEnabled = enable;
        nv_record_update_runtime_userdata();

        /// enable the MPU protection after the write operation
        nv_record_post_write_operation(lock);
    }
}

#ifdef GSOUND_HOTWORD_ENABLED
bool nv_record_gsound_rec_is_model_insert_allowed(const char *model)
{
    bool ret = true;
    uint8_t i;

    if ((nvrecord_gsound_p->supportedModelCnt >= HOTWORD_MODLE_MAX_NUM) &&
        (INVALID_MODEL_NUM != nvrecord_gsound_p->supportedModelCnt))
    {
        for (i = 0; i < HOTWORD_MODLE_MAX_NUM; i++)
        {
            /// hotword model exist already
            if (!memcmp(&nvrecord_gsound_p->modelInfo[i].modelId, model, strlen(model)))
            {
                break;
            }
        }

        if (HOTWORD_MODLE_MAX_NUM == i)
        {
            ret = false;
        }
    }

    return ret;
}

bool nv_record_gsound_rec_add_new_model(void *pInfo)
{
    bool ret = true;
    bool found = false;
    uint32_t lock = 0;

    HOTWORD_MODEL_INFO_T *info = (HOTWORD_MODEL_INFO_T *)pInfo;

    if (INVALID_MODEL_NUM == nvrecord_gsound_p->supportedModelCnt)
    {
        lock = nv_record_pre_write_operation();
        nvrecord_gsound_p->supportedModelCnt = 0;
        nv_record_post_write_operation(lock);
    }

    if (info && (nvrecord_gsound_p->supportedModelCnt < HOTWORD_MODLE_MAX_NUM))
    {
        lock = nv_record_pre_write_operation();
        info->startAddr |= OTA_FLASH_LOGIC_ADDR;

        for (uint8_t i = 0; i < HOTWORD_MODLE_MAX_NUM; i++)
        {
            /// hotword model exist already
            if (!memcmp(&nvrecord_gsound_p->modelInfo[i].modelId, info->modelId, GSOUND_HOTWORD_MODEL_ID_BYTES))
            {
                LOG_I("info->startAddr:%x", info->startAddr);

                ///.update the start address
                if (info->startAddr)
                {
                    nvrecord_gsound_p->modelInfo[i].startAddr = info->startAddr;
                }

                LOG_I("model already exist in user section, model_id:%s, model_addr:%x",
                      nvrecord_gsound_p->modelInfo[i].modelId,
                      nvrecord_gsound_p->modelInfo[i].startAddr);
                found = true;
                break;
            }
        }

        LOG_I("current supportedModelCnt:%d", nvrecord_gsound_p->supportedModelCnt);

        /// brand new model insert
        if (!found)
        {
            memcpy(&nvrecord_gsound_p->modelInfo[nvrecord_gsound_p->supportedModelCnt],
                   info,
                   sizeof(HOTWORD_MODEL_INFO_T));

            LOG_I("new added modelId:%s, startAddr:%x, modelFileLen:%x", info->modelId, info->startAddr, info->len);
            nvrecord_gsound_p->supportedModelCnt++;
        }
        nv_record_post_write_operation(lock);

        /// new model file incoming, update flash info
        if (!found)
        {
            /// flush the hotword info to flash
            nv_record_update_runtime_userdata();
            nv_record_flash_flush();
        }

        LOG_I("current supportedModelCnt:%d", nvrecord_gsound_p->supportedModelCnt);
    }
    else
    {
        LOG_W("recieved pointer:%p, supportedModelCnt:%d", info, nvrecord_gsound_p->supportedModelCnt);
        ret = false;
    }

    return ret;
}

uint32_t nv_record_gsound_rec_get_hotword_model_addr(const char *model_id, bool add_new, uint32_t *modelLen)
{
    uint8_t modelCnt = sizeof(defaultModel)/sizeof(HOTWORD_MODEL_INFO_T);
    for (uint8_t i = 0; i < modelCnt; i++)
    {
        if (!memcmp(model_id, defaultModel[i].modelId, GSOUND_HOTWORD_MODEL_ID_BYTES))
        {
            if (modelLen)
            {
                *modelLen = defaultModel[i].len;
            }
            return defaultModel[i].startAddr;
        }
    }
    return 0;
}

int nv_record_gsound_rec_get_supported_model_id(char *models_out, uint8_t *length_out)
{
    int ret = 0;
    const char* terminator = NULL;
    uint8_t modelCnt = sizeof(defaultModel)/sizeof(HOTWORD_MODEL_INFO_T);

    for (uint8_t i = 0; i < modelCnt; i++)
    {
        LOG_I("supported model_id:%s, model_addr:%x", defaultModel[i].modelId, defaultModel[i].startAddr);
        memcpy((supportedModels + i * GSOUND_HOTWORD_SUPPORTED_MODEL_ID_BYTES),
                defaultModel[i].modelId,
                GSOUND_HOTWORD_MODEL_ID_BYTES);

        if ((i + 1) == modelCnt)
        {
            terminator = STRING_TERMINATOR_NULL;
        }
        else
        {
            terminator = SUPPORTED_HOTWORD_MODEL_DELIM;
        }
        memcpy(&supportedModels[(i * GSOUND_HOTWORD_SUPPORTED_MODEL_ID_BYTES) + GSOUND_HOTWORD_MODEL_ID_BYTES],
                terminator,
                STRING_TERMINATOR_SIZE);
    }

    if (modelCnt * GSOUND_HOTWORD_SUPPORTED_MODEL_ID_BYTES <= *length_out)
    {
        strncpy(models_out, supportedModels, *length_out);
        *length_out = strlen(supportedModels) + STRING_TERMINATOR_SIZE;
        LOG_I("total supported model_id(length is %d):", *length_out);
        DUMP8("0x%02x ", models_out, *length_out);
    }
    else
    {
        ret = -1;
        LOG_W("supported model id length exceeded max length");
    }
    return ret;
}

#endif
#endif
