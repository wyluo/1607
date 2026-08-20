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
#include "hotword_dsp_api.h"
#include "mcu_dsp_m55_app.h"
#include "app_utils.h"
#include "app_ai_voice.h"
#include "ai_manager_dsp.h"

#ifdef GSOUND_HOTWORD_ON_DSP

#ifdef __cplusplus
extern "C" {
#endif
/************************private type defination****************************/

/**********************private function declearation************************/

/************************private variable defination************************/
extern HW_EXTERNAL_CONTEXT_T EHWctx;
static bool modelLoaded = false;
static uint32_t gsound_share_mem_buf = 0;
static uint32_t gsound_model_sync_addr = 0;
static uint32_t gsound_model_sync_len = 0;
static uint32_t gsound_model_total_len = 0;

/************************private macro defination***************************/
#define GSOUND_HOTWORD_M55_PACKET_SIZE           (GSOUND_SBC_PCM_DATA_SIZE_PER_HANDLE/3)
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
    return false;
}

uint8_t *gsound_custom_hotword_get_cache_pcm_buff(void)
{
    return NULL;
}

uint8_t *gsound_custom_hotword_get_hw_buff(void)
{
    return NULL;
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

bool gsound_custom_hotword_mcu_init(void)
{
    app_dsp_m55_init(APP_CROSS_CORE_M55_USER_GEMINI);
    uint32_t wait_cnt = 0;
    while (app_dsp_m55_is_running() == false) {
        hal_sys_timer_delay_us(10);

        if (wait_cnt++ > 300000) {      // 3s
            ASSERT(0, "%s dsp is hung", __func__);
        }
    }

    app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, AIV_DEFAULT_FREQ_VALUE);
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_INIT, NULL, 0);

    return true;
}

void gsound_custom_hotword_mcu_prepare(const char *model_id, uint32_t modelAddr, uint32_t modelLen)
{
    char *defaultModelId = nv_record_gsound_get_default_hotword_model();
    if (defaultModelId && (!memcmp(model_id, (uint8_t *)defaultModelId, GSOUND_HOTWORD_MODEL_ID_BYTES)))
    {
        modelLoaded = true;
    }
}

void gsound_custom_hotword_mcu_start(void)
{
    if (gsound_custom_hotword_mcu_init())
    {
        GSOUND_START_DECT_INFO_T startInfo;
        void *audioCfg = gsound_audio_get_config();
        memcpy(&(startInfo.audioSetting), audioCfg, sizeof(GSoundTargetAudioInSettings));
        memcpy(startInfo.modelInfo.modelId, EHWctx.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES);
        dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_HW_START_DETECTION,
            &startInfo, sizeof(GSOUND_START_DECT_INFO_T));
    }
}

void gsound_custom_hotword_mcu_process(uint8_t *ptrBuf, uint32_t length, uint8_t *encodeBuf, uint32_t encodeLen)
{
    GLOG_V("[%s]+++", __func__);
    bool upstreamFlag = gsound_custom_hotword_get_flag();
    if (upstreamFlag)
    {
        GLOG_I("upstream data to libgsound");
        gsound_custom_audio_transmit_data_to_libgsound();
    }
    else
    {
        if (HW_DETECT_STATUS_IDLE != EHWctx.hotwordDetectStatus)
        {
            if (!app_ai_voice_is_upstreaming() && modelLoaded)
            {
                if (length > GSOUND_HOTWORD_M55_PACKET_SIZE)
                {
                    for (uint8_t i = 0; i < length/GSOUND_HOTWORD_M55_PACKET_SIZE; i++)
                    {
                        dsp_ai_send_audio_with_waiting_rsp(DSP_AI_USER_GEMINI,
                            DSP_AI_GSOUND_CMD_MIC_DATA,
                            ptrBuf+i*GSOUND_HOTWORD_M55_PACKET_SIZE,
                            GSOUND_HOTWORD_M55_PACKET_SIZE);
                    }
                }
            }

            if (encodeLen % GSOUND_TARGET_MAX_SBC_FRAME_LEN == 0)
            {
                gsound_custom_hotword_external_notify_glib_data_avaliable(encodeBuf,encodeLen);
            }
            else
            {
                GLOG_W("gsound warning:: codec changed, drop the data!!!");
            }
            //EHWctx.hotwordBufStatus = HW_BUF_STATUS_IDLE;
        }
        else
        {
            //GLOG_I("will not cache hotword data because detect status is idle");
        }
    }
}

void gsound_custom_hotword_mcu_stream_started(void)
{
    // do nothing
} 

void gsound_custom_hotword_mcu_stream_stoped(void)
{
    // do nothing
}

void gsound_custom_hotword_mcu_mic_open(void)
{
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_OPEN_MIC, NULL, 0);
}

void gsound_custom_hotword_mcu_mic_close(void)
{
    dsp_ai_send_msg(DSP_AI_USER_GEMINI,
        DSP_AI_GSOUND_CMD_CLOSE_MIC, NULL, 0);
}

void gsound_custom_hotword_upstream_start(void)
{
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_HW_START_STREAM, NULL, 0);
}

void gsound_custom_hotword_upstream_stop(void)
{
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_HW_STOP_STREAM, NULL, 0);
}

void gsound_custom_hotword_detection_stop(void)
{
    dsp_ai_send_msg(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_HW_STOP_DETECTION, NULL, 0);
    app_dsp_m55_deinit(APP_CROSS_CORE_M55_USER_GEMINI);
}

void gsound_custom_hotword_external_detected(int preambleMs)
{
    EHWctx.hotwordDetectStatus = HW_DETECT_STATUS_START_UPSTREAM;
    EHWctx.preambleMs = preambleMs;
    // inform libgsound hotword detected, and wait for libgsound call @see GSoundTargetHotwordRequestForData
    EHWctx.hotwordInterface->gsound_on_hotword_detected(gsound_custom_audio_get_bitpool());
}

void gsound_custom_sync_model_file(void)
{
    if (gsound_model_total_len > gsound_model_sync_len)
    {
        bool needNext = ((gsound_model_total_len - gsound_model_sync_len) > GSOUND_SHARE_MEM_SIZE) ? true : false;
        GSOUND_SYNC_MODEL_INFO_T modelInfo = {
            .startAddr = gsound_share_mem_buf,
            .len = needNext ? GSOUND_SHARE_MEM_SIZE : (gsound_model_total_len - gsound_model_sync_len),
            .isLast = !needNext,
        };

        memcpy((uint8_t *)gsound_share_mem_buf,
               (uint8_t *)(gsound_model_sync_addr + gsound_model_sync_len),
               modelInfo.len);
        gsound_model_sync_len += modelInfo.len;

        dsp_ai_send_msg_with_waiting_rsp(DSP_AI_USER_GEMINI, DSP_AI_GSOUND_CMD_SYNC_MODEL_FILE,
                        &modelInfo, sizeof(GSOUND_SYNC_MODEL_INFO_T));
    }
    else
    {
        modelLoaded = true;
    }
}

void gsound_custom_recv_cmd_or_rsp_handler(uint16_t cmd, uint8_t* ptr, uint16_t len)
{
    if (cmd != DSP_AI_GSOUND_CMD_MIC_DATA)
    {
        GLOG_I("%s cmd:%d len:%d", __func__, cmd, len);
    }

    switch(cmd)
    {
        case DSP_AI_GSOUND_CMD_HW_DETECTED:
        {
            int preambleMs = ((int *)ptr)[0];
            gsound_custom_hotword_external_detected(preambleMs);
        }
        break;

        case DSP_AI_GSOUND_CMD_HW_NEW_DATA_AVAILABLE:
        {
            ASSERT(ptr && len, "%s invalid paramaters for hw new data available", __func__);
            EHWctx.newAvailableDataLen = *(uint32_t*)ptr;
            GLOG_I("EHWctx.newAvailableDataLen:%d", EHWctx.newAvailableDataLen);
            // inform libgsound that new data is coming in, and wait for libgsound call @see GSoundTargetHotwordRequestForData
            EHWctx.hotwordInterface->gsound_on_hotword_data_available(EHWctx.newAvailableDataLen);
        }
        break;

        case DSP_AI_GSOUND_CMD_INIT:
        {
            gsound_share_mem_buf = ((uint32_t *)ptr)[0];
            GLOG_I("gsound_share_mem_buf:0x%0x", gsound_share_mem_buf);
        }
        break;

        case DSP_AI_GSOUND_CMD_MODEL_FILE_REQ:
        {
            GSOUND_MODEL_REQ_T *req = (GSOUND_MODEL_REQ_T*)ptr;
            if (req->needUpdateMdl &&
                !memcmp(req->modelId, EHWctx.activeModelId, GSOUND_HOTWORD_MODEL_ID_BYTES))
            {
                uint32_t modelLen = 0;
                uint32_t modelAddr = nv_record_gsound_rec_get_hotword_model_addr((char *)req->modelId, false, &modelLen);
                modelLoaded = false;
                if (modelAddr)
                {
                    gsound_model_sync_addr = modelAddr;
                    gsound_model_sync_len = 0;
                    gsound_model_total_len = modelLen;
                    gsound_custom_audio_sync_model_file_msg();
                }
            }
            else
            {
                GLOG_I("%s req an invalid model file or no need update model!!", __func__);
            }
        }
        break;

        case DSP_AI_GSOUND_CMD_SYNC_MODEL_FILE:
        {
            //gsound_custom_sync_model_file(gsound_model_sync_addr, HOTWORD_MODEL_MAX_SIZE);
            gsound_custom_audio_sync_model_file_msg();
        }
        break;

        case DSP_AI_GSOUND_CMD_HW_STOP_DETECTION:
        {
            app_sysfreq_req(APP_SYSFREQ_USER_AI_VOICE, APP_SYSFREQ_32K);
        }
        break;
        default:
            break;
    }
}

void gsound_custom_set_model_actived(bool enable)
{
    // do nothing.
}

#ifdef __cplusplus
}
#endif

#endif
