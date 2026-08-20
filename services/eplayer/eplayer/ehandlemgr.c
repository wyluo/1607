/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eplatform.h"
#include "ehandle.h"
#include "ehandlemgr.h"
#include "eindexfifo.h"

#define CASE_ENUM(e) case e: return "["#e"]";

typedef enum ep_handle_msg_code {
    EP_HANDLE_MSG_NONE = 0,
    EP_HANDLE_MSG_TOUCH,
} ep_handle_msg_code_t;

typedef struct ep_handle_msg_param {
    union {
        struct {
            ep_handle_t *handle;
        } touch;
    } p;
    ep_handle_mgr_t *handle_mgr;
} ep_handle_msg_param_t;

typedef struct {
    uint32_t msg;
    ep_handle_msg_param_t param;
} ep_handle_msg_t;

#define EP_HANDLE_MSG_NUM_MAX (10)
osMailQDef (ep_handle_msg_queue, EP_HANDLE_MSG_NUM_MAX, ep_handle_msg_t);
static osMailQId ep_handle_msg_queue = NULL;

#define EP_HANDLE_STACK_SIZE (1024)
static void ep_handle_task(void const *arg);
osThreadId ep_handle_task_id;
#if defined(__BESRTX__)
osThreadDef(ep_handle_task,osPriorityAboveNormal,1,EP_HANDLE_STACK_SIZE,"ep_handle_task");
#else
osThreadDef(ep_handle_task,osPriorityAboveNormal,1,EP_HANDLE_STACK_SIZE);
#endif

ep_handle_t *ep_handle_alloc(ep_handle_mgr_t *handle_mgr)
{
    int i = 0;
    ep_handle_t *handle = NULL;
    for (i = 0; i < EP_HANDLE_NUM_MAX; ++i) {
        handle = &handle_mgr->handle_pool[i];
        if (handle->state == EP_HANDLE_ST_IDLE)
            break;
    }

    return handle;
}

void ep_handle_free(ep_handle_t *handle)
{
    if (handle != NULL) {
        handle->state = EP_HANDLE_ST_IDLE;
    }
}

static int ep_handle_msg_put(ep_handle_msg_t* msg_src)
{
    osStatus status;
    ep_handle_msg_t *msg_p = NULL;

    msg_p = (ep_handle_msg_t*)osMailAlloc(ep_handle_msg_queue, 0);
    if(!msg_p) {
        ep_loge("ep_handle_msg_put:error,msg:0x%x put failed!\n", msg_src->msg);
        return -1;
    }

    msg_p->msg = msg_src->msg;
    memcpy(&msg_p->param, &msg_src->param, sizeof(msg_p->param));

    status = osMailPut(ep_handle_msg_queue, msg_p);
    return (int)status;
}

static int ep_handle_msg_get(ep_handle_msg_t** msg_p)
{
    osEvent evt;
    evt = osMailGet(ep_handle_msg_queue, osWaitForever);
    if (evt.status == osEventMail) {
        *msg_p = (ep_handle_msg_t *)evt.value.p;
        return 0;
    }
    return -1;
}

static int ep_handle_msg_free(ep_handle_msg_t* msg_p)
{
    osStatus status;
    status = osMailFree(ep_handle_msg_queue, msg_p);
    return (int)status;
}

static const char *ep_handle_msg_2_str(ep_handle_msg_code_t msg)
{
    switch (msg) {
        CASE_ENUM(EP_HANDLE_MSG_NONE)
        CASE_ENUM(EP_HANDLE_MSG_TOUCH)
    }

    return "[]";
}

static void ep_handle_touch(ep_handle_mgr_t *handle_mgr, ep_handle_t *handle)
{
    ep_source_t *source = NULL;
    ep_handle_mgr_event_param_t param;

    if (handle != NULL) {
        source = handle->source;
        param.handle_mgr = handle_mgr;
        param.p.handle_status.status = 0;
        param.p.handle_status.handle = handle;

         if (handle->state == EP_HANDLE_ST_MEDIA_INFO_ERROR) {
            param.p.handle_status.status = 1;
            goto ret_callback;
         }
         else if (handle->state == EP_HANDLE_ST_MEDIA_INFO_READY) {
            goto ret_callback;
         }
         else {
            // try get directly from get_media_info interface
            if (source->get_media_info != NULL) {
                if (source->get_media_info(source, &handle->media_info) == 0) {
                    handle->state = EP_HANDLE_ST_MEDIA_INFO_READY;
                }
                else {
                    handle->state = EP_HANDLE_ST_MEDIA_INFO_ERROR;
                }
            }
            else {
                    handle->state = EP_HANDLE_ST_MEDIA_INFO_ERROR;
            }
        }
    }
    else {
        return;
    }

ret_callback:
    handle_mgr->cb(EP_HANDLE_MGR_EVT_HANDLE_STATUS, &param);
}

static void ep_handle_process_msg(ep_handle_msg_code_t msg, ep_handle_msg_param_t *param)
{
    ep_handle_mgr_t *handle_mgr = NULL;
    ep_logd("ep_handle_msg:msg=0x%x%s", msg, ep_handle_msg_2_str(msg));

    handle_mgr = param->handle_mgr;

    switch (msg) {
        case EP_HANDLE_MSG_TOUCH:
        {
            ep_handle_touch(handle_mgr, param->p.touch.handle);
        }
        break;
        default:
        break;
    }
}

static void ep_handle_task(void const *arg)
{
    ep_handle_msg_t* msg_p;

    ep_logd("ep_handle_task: enter...");

    ep_handle_msg_queue = osMailCreate(osMailQ(ep_handle_msg_queue), ep_handle_task_id);
    if (ep_handle_msg_queue == NULL)  {
        ep_loge("ep_handle_open:error,failed to create msg queue!");
        return;
    }

    while (1) {
        if(0 == ep_handle_msg_get(&msg_p)) {
            ep_handle_process_msg(msg_p->msg, &msg_p->param);
            ep_handle_msg_free(msg_p);
        }
    }
}

int ep_handle_mgr_open(ep_handle_mgr_t *handle_mgr, ep_handle_mgr_event_callback_t cb)
{
    handle_mgr->cb = cb;

    ep_handle_task_id = osThreadCreate(osThread(ep_handle_task), NULL);
    if (ep_handle_task_id == NULL) {
        ep_loge("ep_handle_mgr_open:error,failed to create ep handle task!");
        return -1;
    }

    return 0;
}

int ep_handle_mgr_lock(ep_handle_mgr_t *handle_mgr)
{
    return 0;
}

int ep_handle_mgr_unlock(ep_handle_mgr_t *handle_mgr)
{
    return 0;
}

int ep_handle_mgr_touch(ep_handle_mgr_t *handle_mgr, ep_handle_t *handle)
{
    ep_handle_msg_t msg;
    msg.msg = EP_HANDLE_MSG_TOUCH;
    msg.param.p.touch.handle = handle;
    msg.param.handle_mgr = handle_mgr;

    ep_handle_msg_put(&msg);

    return 0;
}
