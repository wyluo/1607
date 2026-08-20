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
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "ai_manager_dsp.h"
#include "ai_thread_dsp.h"
#include "gsound_hotword_dsp.h"

#define AIV_MAIL_MAX                                (25)
#define M55_PCM_DATA_CACHE_BUF_SIZE                 (64000)

static osThreadId dsp_ai_voice_tid = NULL;
static void dsp_ai_voice_thread(void const *argument);
#define M55_AI_VOICE_THREAD_SIZE (1024 * 10)
osThreadDef(dsp_ai_voice_thread, osPriorityHigh, 1, M55_AI_VOICE_THREAD_SIZE, "dsp_ai_voice");

osMailQDef(aiv_mailbox, AIV_MAIL_MAX, DSP_AI_MESSAGE_BLOCK);
static osMailQId aiv_mailbox = NULL;
static uint8_t aiv_mailcnt = 0;
static bool isInit = false;

static int dsp_ai_mailbox_init(void)
{
    aiv_mailbox = osMailCreate(osMailQ(aiv_mailbox), NULL);
    if (aiv_mailbox == NULL)
    {
        TRACE(0, "Failed to Create aiv_mailbox");
        return -1;
    }
    aiv_mailcnt = 0;
    return 0;
}

int dsp_ai_mailbox_put(DSP_AI_MESSAGE_BLOCK *msg_src)
{
    osStatus status = osOK;

    DSP_AI_MESSAGE_BLOCK *msg = NULL;
    msg = (DSP_AI_MESSAGE_BLOCK *)osMailAlloc(aiv_mailbox, 0);

    if (!msg)
    {
        osEvent evt;
        TRACE(0, "osMailAlloc error dump");
        for (uint8_t i = 0; i < AIV_MAIL_MAX; i++)
        {
            evt = osMailGet(aiv_mailbox, 0);
            if (evt.status == osEventMail)
            {
                TRACE(0, "cnt:%d op:%d",
                      i,
                      ((DSP_AI_MESSAGE_BLOCK *)(evt.value.p))->id);
            }
            else
            {
                TRACE(0, "cnt:%d %d", i, evt.status);
                break;
            }
        }
        TRACE(0, "osMailAlloc error dump end");
        ASSERT(0, "osMailAlloc error");
    }
    else
    {
        memcpy(msg, msg_src, sizeof(DSP_AI_MESSAGE_BLOCK));

        status = osMailPut(aiv_mailbox, msg);
        if (osOK == status)
        {
            aiv_mailcnt++;
        }
    }

    return (int)status;
}

static int dsp_ai_mailbox_get(DSP_AI_MESSAGE_BLOCK **msg)
{
    int ret = 0;
    osEvent evt;
    evt = osMailGet(aiv_mailbox, osWaitForever);

    if (evt.status == osEventMail)
    {
        *msg = (DSP_AI_MESSAGE_BLOCK *)evt.value.p;
    }
    else
    {
        ret = -1;
    }

    return ret;
}

static int dsp_ai_mailbox_free(DSP_AI_MESSAGE_BLOCK *msg)
{
    osStatus status;

    status = osMailFree(aiv_mailbox, msg);
    if (osOK == status)
    {
        aiv_mailcnt--;
    }

    return (int)status;
}

void dsp_ai_voice_thread_init(void)
{
    if (NULL == dsp_ai_voice_tid)
    {
        /// create mailbox
        dsp_ai_mailbox_init();

        /// create AI voice thread
        dsp_ai_voice_tid = osThreadCreate(osThread(dsp_ai_voice_thread), NULL);

        TRACE(0, "dsp ai voice thread init done");
    }
}

void dsp_ai_voice_thread_close(void)
{
    if (dsp_ai_voice_tid)
    {
        osThreadTerminate(dsp_ai_voice_tid);
        TRACE(0, "dsp ai voice thread closed.");
    }
}

static void dsp_ai_voice_thread(void const *argument)
{
    while (1)
    {
        DSP_AI_MESSAGE_BLOCK *msg = NULL;

        if (!dsp_ai_mailbox_get(&msg))
        {
            dsp_gsound_msg_handler(msg);
            dsp_ai_mailbox_free(msg);
        }
    }
}

void dsp_ai_voice_init(void)
{
    if (!isInit)
    {
        dsp_ai_voice_thread_init();
        isInit = true;
    }
}

bool dsp_ai_voice_get_state(void)
{
    return isInit;
}
