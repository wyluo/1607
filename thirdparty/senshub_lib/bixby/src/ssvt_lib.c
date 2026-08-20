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
#include "Samsung_VT_API.h"
#include "ssvt_lib.h"
#include "sensor_hub_core_app_ai.h"

#ifdef RTOS
#define SSVT_LOCK_EN
#endif

// OFF_MODE, VOICE_TRIG_MODE, SOUND_DETECT_MODE, VT_ALWAYS_MODE
#define SVT_MODE    VT_ALWAYS_MODE

typedef void (*ssvt_voice_cb_t)(void * kws_info,uint16_t len);
ssvt_voice_cb_t ssvt_voice_fill_kws_info_cb = NULL;
static bool ssvt_inited = 0;
static uint32_t ssvt_recog_cnt = 0;
static uint32_t ssvt_voice_read_ind = 0;
static appStruct_T appStruct;
static short audioBuffer[SVT_AUDIO_BUFFER_LEN];

static const uint8_t *ss_model;

extern uint8_t __ss_pcm_start[];
extern uint8_t __ss_model_start[];
extern uint8_t __ss_model_end[];

static void default_voice_word_handler(void * kws_info,uint16_t len)
{
    ssvt_recog_cnt++;
    SS_KWS_Result_T *ss_result = (SS_KWS_Result_T*)kws_info;
    TRACE(1,"[%d] VOICE SUCCESS %d %d ", ssvt_recog_cnt,ss_result->word,ss_result->score);
}

int ssvt_lib_init(bool init, ssvt_key_word_handler_t handler)
{
    int r, vinfo, net, grammar;

    if (ssvt_inited == init) {
        return 0;
    }

    if (!init) {
        ssvt_voice_fill_kws_info_cb = NULL;
        ssvt_inited = false;
        return 0;
    }

    memset((void *)&appStruct, 0, sizeof(appStruct_T));
    memset((void *)audioBuffer, 0, sizeof(short)*SVT_AUDIO_BUFFER_LEN);
    ss_model = NULL;

    appStruct_T *ap = &appStruct;
    SVT_Struct *svt_t = &ap->svt_t;

    vinfo = Samsung_VT_version();
    TRACE(1,"%s: Use Samsung VT lib, Version: %x", __func__, vinfo);

    if ((__ss_model_end-__ss_model_start) < 0x08) {
        TRACE(1,"Samsung model too small, will not continue initialize!");
        return -1;
    }

    ss_model = __ss_model_start;
    TRACE(1,"model_start %x", (int)ss_model);

    memcpy(&svt_t->netfilesize, ss_model, 4);
    TRACE(1,"model net size %x", svt_t->netfilesize);

    ss_model += 4;
    net = (int)ss_model;
    ss_model += svt_t->netfilesize;

    memcpy(&svt_t->grammarfilesize, ss_model, 4);
    TRACE(1,"model grammarfilesize size %x", svt_t->grammarfilesize);

    ss_model += 4;
    grammar = (int)ss_model;

    svt_t->net = net;
    svt_t->grammar = grammar;

    ap->audioBufferStart = audioBuffer;
    ap->audioBufferLen = SVT_AUDIO_BUFFER_LEN;
    svt_t->ctrl_SVT_MODE = SVT_MODE;

    r = Samsung_VT_init(ap);
    TRACE(1,"samsung init: r=%x", r);
    Samsung_VT_Reset(ap);

    if (handler) {
        ssvt_voice_fill_kws_info_cb = handler;
    } else {
        ssvt_voice_fill_kws_info_cb = default_voice_word_handler;
    }
    ssvt_recog_cnt = 0;
    ssvt_inited = true;
    return 0;
}

uint32_t ssvt_lib_parse_sound(uint8_t *buf, uint32_t len)
{
    appStruct_T *ap = &appStruct;
    SVT_Struct *svt_t = &ap->svt_t;
    int r;
    uint32_t lock;

    (void)lock;

    if (!ssvt_inited) {
        TRACE(1,"%s: not inited", __func__);
        return 0;
    }

#ifdef SSVT_LOCK_EN
    lock = int_lock();
#endif
    r = Samsung_VT_run(ap, (short *)buf);
#ifdef SSVT_LOCK_EN
    int_unlock(lock);
#endif
    if (r == KWD_RECOGNIZED) {
        int score = svt_t->kwd_score;

#ifdef SSVT_LOCK_EN
        lock = int_lock();
#endif
        Samsung_VT_Reset(ap);
#ifdef SSVT_LOCK_EN
        int_unlock(lock);
#endif

        TRACE(1,"Im Bixby: score=%d", score);

        if (ssvt_voice_fill_kws_info_cb) {
            AI_KWS_INFOR_PAYLOAD_T payload;
            payload.ai_user = SENSOR_HUB_AI_USER_SS;
            payload.p.ss_kws_info.score = score;
            payload.p.ss_kws_info.word = 1;
            ssvt_voice_fill_kws_info_cb((void*)&payload,sizeof(AI_KWS_INFOR_PAYLOAD_T));
        }
    }
    return 0;
}

uint32_t app_ss_voice_read_ind_ptr_get(uint32_t ** read_ind)
{
    *read_ind = &ssvt_voice_read_ind;
     return ALEXA_VOICE_KWS_FRAME_PCM_LEN_REQUIRE;
}

void app_ss_lib_voice_reset(void)
{
    ssvt_voice_read_ind = 0;
}

