/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "heap_api.h"

#include "walkie_talkie_decoder.h"
#include "walkie_talkie_utils.h"
#include "walkie_talkie_full_dup_audio.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie_dbg.h"

#define WT_DECODER_EVENT_MAX_COUNT          30

static void wt_decoder_thread(const void* arg);
osThreadDef(wt_decoder_thread, osPriorityAboveNormal,1,8*1024, "wt_decoder_thread");

osMailQDef(wt_decoder_event_mbox, WT_DECODER_EVENT_MAX_COUNT,wt_decoder_recv_pkg_msg_t);

static osMailQId wt_decoder_event_mbox = NULL;
static uint8_t wt_decoder_evt_mailbox_cnt = 0;
static osThreadId wt_decoder_thread_id;

static int wt_decoder_mailbox_init(void)
{
    if (wt_decoder_event_mbox)
    {
        return 0;
    }
    wt_decoder_event_mbox = osMailCreate(osMailQ(wt_decoder_event_mbox), NULL);
    if (wt_decoder_event_mbox == NULL)
    {
        TRACE(0, "create wt decoder mailbox error");
        return -1;
    }
    wt_decoder_evt_mailbox_cnt = 0;

    return 0;
}

void wt_decoder_init()
{
    wt_decoder_mailbox_init();

    wt_decoder_thread_id = osThreadCreate(osThread(wt_decoder_thread), NULL);
    ASSERT(wt_decoder_thread_id,"wt decoder thread create fail");
}

void wt_decoder_deinit()
{
    if (wt_decoder_thread_id)
    {
        osThreadTerminate(wt_decoder_thread_id);
        wt_decoder_thread_id = NULL;
    }

    // Delete mailbox
}

static int wt_decoder_evt_mailbox_get(wt_decoder_recv_pkg_msg_t** msg_p)
{
    osEvent evt;
    evt = osMailGet(wt_decoder_event_mbox, osWaitForever);
    if (evt.status == osEventMail)
    {
        *msg_p = (wt_decoder_recv_pkg_msg_t *)evt.value.p;
        return 0;
    }
    return -1;
}

static int wt_decoder_evt_mailbox_free(wt_decoder_recv_pkg_msg_t* msg_p)
{
    osStatus status;

    status = osMailFree(wt_decoder_event_mbox, msg_p);
    if (osOK == status)
    {
        wt_decoder_evt_mailbox_cnt--;
    }

    return (int)status;
}

static void wt_decoder_all_encode_list_data(wt_decoder_recv_pkg_msg_t* msg)
{
    WT_AUD_PLAYBACK_STREAM_ENV_T* stream_ctx = (WT_AUD_PLAYBACK_STREAM_ENV_T*)msg->stream_ctx;

    for (uint8_t i = 0; i< WALKIE_DEVICE_MAX; i++)
    {
        if (stream_ctx->playback_dec_info[i].decoder_handle != NULL)
        {
            wt_audio_full_dup_decode_data(stream_ctx,i);
        }
    }
}

static inline void wt_decoder_safe_free_decoder_res(wt_decoder_recv_pkg_msg_t* msg)
{
    WT_AUD_PLAYBACK_STREAM_ENV_T* stream_ctx = (WT_AUD_PLAYBACK_STREAM_ENV_T*)msg->stream_ctx;

    wt_audio_full_dup_safe_clear_data_list(stream_ctx,msg->playback_id);
    stream_ctx->decoder_func_list->deinit(
        &stream_ctx->playback_dec_info[msg->playback_id].decoder_handle);
    TRACE(0, "wt decoder hdl free");
}

static void wt_decoder_thread(const void* arg)
{
    while (true)
    {
        wt_decoder_recv_pkg_msg_t *pkt = NULL;
        if (wt_decoder_evt_mailbox_get(&pkt) == -1)
        {
            continue;
        }

        if (pkt->msg_type == START_DECODER_PKG_MSG)
        {
            wt_decoder_all_encode_list_data(pkt);
        }
        else if (pkt->msg_type == SAFE_FREE_DECODER_RES_MSG)
        {
            wt_decoder_safe_free_decoder_res(pkt);
        }

        wt_decoder_evt_mailbox_free(pkt);
    }
}

static int wt_decoder_push_into_mailbox(wt_decoder_recv_pkg_msg_t* evt_pkt)
{
    wt_decoder_recv_pkg_msg_t* pkt = NULL;
    osStatus status = (osStatus)osErrorValue;

    if (evt_pkt)
    {
        pkt = (wt_decoder_recv_pkg_msg_t*)osMailCAlloc(wt_decoder_event_mbox, 0);
        if (pkt == NULL)
        {
            return (int)status;
        }

        memcpy((void*)pkt, evt_pkt, sizeof(wt_decoder_recv_pkg_msg_t));
        status = osMailPut(wt_decoder_event_mbox, pkt);
        if (osOK == status)
        {
            wt_decoder_evt_mailbox_cnt++;
        }
        else
        {
            TRACE(1,"wt decoder osMailPut fail,status=%x",status);
        }
    }

    return (int)status;
}

int wt_decoder_notify_decode_pkg(void* stream_ctx,uint32_t msg_type,uint8_t playback_id)
{
    wt_decoder_recv_pkg_msg_t wt_msg;
    wt_msg.stream_ctx = stream_ctx;
    wt_msg.msg_type = msg_type;
    wt_msg.playback_id = playback_id;

    return wt_decoder_push_into_mailbox(&wt_msg);
}

