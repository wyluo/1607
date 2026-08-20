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
#include "pryon_lite_PRL1000.h"
#include "pryon_lite_common_client_properties.h"
#include "hal_aud.h"
#include "hal_timer.h"
#include "alexa_lib.h"

#ifdef RTOS
#define ALEXA_LOCK_EN
#endif

#undef ALIGN
#define ALIGN(n) __attribute__((aligned(n)))

typedef enum{
    ALEXA_LIB_WORK_STATE_TYPE_NO_ERR = 0,
    ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM = -1,
    ALEXA_LIB_WORK_STATE_TYPE_ERR_MODE = -2,
}ALEXA_LIB_INIT_ERR_TYPE_E;

typedef struct{
    uint32_t buf_len;
    uint8_t *model_buf;
}ALEXA_MODE_FILE_RAM_RUN_BUF_STRUCT_T;

extern size_t prlBinaryModelLen;    //51396
extern const char prlBinaryModelData[];

#ifdef ALEXA_LOCK_EN
osMutexDef(alexa_kws_wwe_mutex);
osMutexId alexa_kws_wwe_mutex_id;
#endif

// engine handle
static PryonLiteV2Handle sHandle[CHANNEL_NUM_MAX] = {0};
static PryonLiteV2Config engineConfig[CHANNEL_NUM_MAX] = {0};
static PryonLiteV2EventConfig engineEventConfig = {0};
static PryonLiteV2ConfigAttributes configAttributes = {0};
static PryonLiteWakewordConfig wakewordConfig[CHANNEL_NUM_MAX] = {PryonLiteWakewordConfig_Default};

static short restFrameBuf[CHANNEL_NUM_MAX][SAMPLES_PER_FRAME] = { 0 };
static int restFrameLen[CHANNEL_NUM_MAX] = { 0 };

static char engineBuffer[CHANNEL_NUM_MAX][WWE_MODEL_LIB_BUF_SIZE] = {0, }; // should be an array large enough to hold the largest engine

ALIGN(4) static uint8_t engineModelStackBuf[PRL_BINARY_MODEL_LEN];

static char alexaCh = 0;
static bool alexa_wwe_initated = false;
static bool recognized = false;
static uint32_t alexa_recog_cnt = 0;
static uint32_t alexa_voice_read_ind = 0;

ALEXA_MODE_FILE_RAM_RUN_BUF_STRUCT_T model_ram_run_instant;
alexa_key_word_handler_t alexa_voice_fill_kws_infor_cb = NULL;

static void default_voice_word_handler(void * kws_info,uint16_t len)
{
    alexa_recog_cnt++;
    TRACE(1,"[%d] VOICE SUCCESS", alexa_recog_cnt);
}

static inline void _init_wake_word_model_buf(void)
{
    TRACE(3,"%s %p %d", __func__, model_ram_run_instant.model_buf, prlBinaryModelLen);
    ASSERT(model_ram_run_instant.buf_len >= prlBinaryModelLen, "Alexa model buffer exceeded! %d %d",model_ram_run_instant.buf_len,prlBinaryModelLen);

    memcpy(model_ram_run_instant.model_buf, prlBinaryModelData, prlBinaryModelLen);
}

static inline void _alexa_kws_reset(void)
{
    TRACE(1, "%s ",__func__);
    /// init wake word model buffer to restart local hotword detection
    _init_wake_word_model_buf();
}

static inline void _loadWakewordModel(PryonLiteWakewordConfig* config)
{
    // In order to detect keywords, the decoder uses a model which defines the parameters,
    // neural network weights, classifiers, etc that are used at runtime to process the audio
    // and give detection results.

    // Each model is packaged in two formats:
    // 1. A .bin file that can be loaded from disk (via fopen, fread, etc)
    // 2. A .cpp file that can be hard-coded at compile time

    _init_wake_word_model_buf();
    config->sizeofModel = prlBinaryModelLen; // example value, will be the size of the binary model byte array
    config->model = model_ram_run_instant.model_buf; // pointer to model in memory
}

// VAD event handler
static void _vadEventHandler(PryonLiteV2Handle *handle, const PryonLiteVadEvent* vadEvent)
{
    TRACE(1,"VAD state %d\n", (int) vadEvent->vadState);
}

// Wakeword event handler
static void _wakewordEventHandler(PryonLiteV2Handle *handle, const PryonLiteWakewordResult* wwEvent)
{
    // unsigned char i = 0;
    uint32_t index_count = 0;
    AI_KWS_INFOR_PAYLOAD_T payload;

    index_count = (uint32_t)(wwEvent->endSampleIndex - wwEvent->beginSampleIndex);

    payload.ai_user = SENSOR_HUB_AI_USER_ALEXA;
    payload.p.alexa_kws_info.score = wwEvent->confidence;
    payload.p.alexa_kws_info.start_index = ALEXA_KWS_DEFAULT_START_INDEX;
    payload.p.alexa_kws_info.end_index = payload.p.alexa_kws_info.start_index + index_count;

    TRACE(5, "%s begin %d end %d index_count %d lenOfKeyword:%d ",
          __func__,
          (uint32_t)wwEvent->beginSampleIndex,
          (uint32_t)wwEvent->endSampleIndex,
          index_count,
          sizeof(wwEvent->keyword));
    TRACE(1,"Detected wakeword '%s'", wwEvent->keyword);

    alexa_voice_fill_kws_infor_cb((void*)&payload,sizeof(AI_KWS_INFOR_PAYLOAD_T));
#ifdef ALEXA_LOCK_EN
    osMutexWait(alexa_kws_wwe_mutex_id, osWaitForever);
#endif
    recognized = true;
#ifdef ALEXA_LOCK_EN
    osMutexRelease(alexa_kws_wwe_mutex_id);
#endif
}

static void _handleEvent(PryonLiteV2Handle *handle, const PryonLiteV2Event* event)
{
    if (event->vadEvent != NULL)
    {
        _vadEventHandler(handle, event->vadEvent);
    }
    if (event->wwEvent != NULL)
    {
        _wakewordEventHandler(handle, event->wwEvent);
    }
}

uint32_t app_alexa_voice_read_ind_ptr_get(uint32_t ** read_ind)
{
    *read_ind = &alexa_voice_read_ind;
     return ALEXA_VOICE_KWS_FRAME_PCM_LEN_REQUIRE;
}

static int _alexa_kws_wwe_lib_init(int ch,int threshold)
{
    int i = 0;

    TRACE(1,"%s start", __func__);
    if (ch == 0 || ch > CHANNEL_NUM_MAX)
    {
        // handle error
        TRACE(4,"%s line:%d param err : %d %d",__func__,__LINE__,ch,threshold);
        return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
    }

    alexaCh = ch;

    for (i = 0; i < alexaCh; i++)
    {
        _loadWakewordModel(&wakewordConfig[i]);

        wakewordConfig[i].detectThreshold = ALEXA_KWS_THRESHOLD_DEFAUL_VAL; // default threshold
        wakewordConfig[i].useVad = 0;  // enable voice activity detector
        wakewordConfig[i].apiVersion = PRYON_LITE_API_VERSION;  // set apiVersion

        engineConfig[i].ww = &wakewordConfig[i];

        engineEventConfig.enableVadEvent = false;
        engineEventConfig.enableWwEvent = true;

        PryonLiteStatus status = PryonLite_GetConfigAttributes(&engineConfig[i], &engineEventConfig, &configAttributes);
        TRACE(2,"%s requiredMem %d", __func__, configAttributes.requiredMem); //27840

        if (status.publicCode != PRYON_LITE_ERROR_OK)
        {
            TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
            return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
        }

        if (configAttributes.requiredMem > WWE_MODEL_LIB_BUF_SIZE)
        {
            TRACE(4,"%s line:%d requiredMem error : %d %d",__func__,__LINE__,configAttributes.requiredMem,WWE_MODEL_LIB_BUF_SIZE);
            return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
        }

        status = PryonLite_Initialize(&engineConfig[i], &sHandle[i], _handleEvent, &engineEventConfig, (char*)engineBuffer[i], configAttributes.requiredMem);
        if (status.publicCode != PRYON_LITE_ERROR_OK)
        {
            TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
            return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
        }

        status = PryonLiteWakeword_SetDetectionThreshold(sHandle[i].ww, NULL, threshold);
        if (status.publicCode != PRYON_LITE_ERROR_OK)
        {
            TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
            return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
        }

        // Call the set client property API to inform the engine of client state changes
        status = PryonLite_SetClientProperty(&sHandle[i], CLIENT_PROP_GROUP_COMMON, CLIENT_PROP_COMMON_AUDIO_PLAYBACK, 1);
        if (status.publicCode != PRYON_LITE_ERROR_OK)
        {
            TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
            return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
        }
    }

    TRACE(1,"%s end", __func__);
    return ALEXA_LIB_WORK_STATE_TYPE_NO_ERR;
}

static int _alexa_kws_audio_sample_input(const short *samples, int sampleCount, int ch)
{
    PryonLiteStatus status;
    int offset = 0;
    int copyLen = 0;
    int i = 0;
    int chSampleCnt;

    if (ch > alexaCh)
    {
        TRACE(4,"%s line:%d chnl err : %d %d ", __func__, __LINE__,ch,alexaCh);
        return ALEXA_LIB_WORK_STATE_TYPE_ERR_PARAM;
    }

    for (i = 0; i < ch; i++)
    {
        chSampleCnt = sampleCount;
        if (restFrameLen[i]) {
            copyLen = (chSampleCnt > (SAMPLES_PER_FRAME - restFrameLen[i])) ? (SAMPLES_PER_FRAME - restFrameLen[i]) : chSampleCnt;
            ASSERT(SAMPLES_PER_FRAME >= copyLen*sizeof(short), "%s buf exceed: %d|%d", __func__, SAMPLES_PER_FRAME, copyLen*sizeof(short));
            memcpy(&restFrameBuf[i][restFrameLen[i]], &samples[offset], copyLen*sizeof(short));
            restFrameLen[i] += copyLen;
            chSampleCnt -= copyLen;
            offset += copyLen;
        }

        if (restFrameLen[i] == SAMPLES_PER_FRAME) {
            restFrameLen[i] = 0;
            status = PryonLite_PushAudioSamples(&sHandle[i], restFrameBuf[i], SAMPLES_PER_FRAME);
            if (status.publicCode != PRYON_LITE_ERROR_OK)
            {
                TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
                return ALEXA_LIB_WORK_STATE_TYPE_ERR_MODE;
            }
        }

        while (chSampleCnt >= SAMPLES_PER_FRAME) {
            status = PryonLite_PushAudioSamples(&sHandle[i], &samples[offset], SAMPLES_PER_FRAME);
            if (status.publicCode != PRYON_LITE_ERROR_OK)
            {
                // handle error
                TRACE(3,"%s line:%d publicCode error : %d",__func__,__LINE__,status.publicCode);
                return ALEXA_LIB_WORK_STATE_TYPE_ERR_MODE;
            }
            chSampleCnt -= SAMPLES_PER_FRAME;
            offset += SAMPLES_PER_FRAME;
        }

        if (chSampleCnt) {
            ASSERT(SAMPLES_PER_FRAME >= chSampleCnt*sizeof(short), "%s buf exceed: %d|%d", __func__, SAMPLES_PER_FRAME, chSampleCnt*sizeof(short));
            memcpy(restFrameBuf[i], &samples[offset], chSampleCnt*sizeof(short));
            restFrameLen[i] += chSampleCnt;
            offset += chSampleCnt;
        }
    }

    return ALEXA_LIB_WORK_STATE_TYPE_NO_ERR;
}

uint32_t alexa_kws_data_process(uint8_t * rawDataBuf,uint32_t rawDataLen)
{
    POSSIBLY_UNUSED uint32_t stime;
    POSSIBLY_UNUSED uint32_t etime;

#ifdef ALEXA_LOCK_EN
    osMutexWait(alexa_kws_wwe_mutex_id, osWaitForever);
#endif
    if(recognized == true){
        _alexa_kws_reset();
        recognized = false;
    }
#ifdef ALEXA_LOCK_EN
    osMutexRelease(alexa_kws_wwe_mutex_id);
#endif
    stime = hal_sys_timer_get();
    _alexa_kws_audio_sample_input((short *)rawDataBuf, rawDataLen / 2, 1);
    etime = hal_sys_timer_get();

    return 0;
}

int alexa_kws_wwe_init(bool init, alexa_key_word_handler_t handler)
{
    if (alexa_wwe_initated)
    {
        TRACE(1,"%s already inited", __func__);
        return ALEXA_KWS_INIT_ERR;
    }

    if (!init) {
        alexa_voice_fill_kws_infor_cb = NULL;
        alexa_wwe_initated = false;
        return ALEXA_KWS_INIT_ERR;
    }

    model_ram_run_instant.model_buf = (uint8_t*)engineModelStackBuf;
    model_ram_run_instant.buf_len = PRL_BINARY_MODEL_LEN;

    if (_alexa_kws_wwe_lib_init(1,ALEXA_KWS_THRESHOLD_DEFAUL_VAL))
    {
        TRACE(1,"%s alexa init failed", __func__);
        return ALEXA_KWS_INIT_ERR;
    }

    if(handler){
        alexa_voice_fill_kws_infor_cb = handler;
    }else{
        alexa_voice_fill_kws_infor_cb = default_voice_word_handler;
    }

#ifdef ALEXA_LOCK_EN
    if (alexa_kws_wwe_mutex_id == NULL) {
        alexa_kws_wwe_mutex_id = osMutexCreate(osMutex(alexa_kws_wwe_mutex));
    }
#endif

    alexa_wwe_initated = true;
    alexa_recog_cnt = 0;
    recognized = false;
    TRACE(1,"%s finished!",__func__);
    return ALEXA_KWS_INIT_NO_ERR;
}

int alexa_kws_wwe_deinit(void)
{
    if (!alexa_wwe_initated)
    {
        TRACE(1,"%s not initied . return",__func__);
        return ALEXA_KWS_INIT_ERR;
    }

    if (PryonLite_IsInitialized(&sHandle[0]))
    {
        PryonLite_Destroy(&sHandle[0]);
    }

    alexa_recog_cnt = 0;
    alexa_voice_fill_kws_infor_cb = NULL;
    alexa_wwe_initated = false;
    recognized = false;
    return ALEXA_KWS_INIT_NO_ERR;
}

void app_alexa_lib_voice_reset(void)
{
    alexa_voice_read_ind = 0;
}


