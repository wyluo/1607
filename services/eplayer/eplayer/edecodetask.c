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

#include "cmsis_os.h"

#include "eplatform.h"
#include "eplayer.h"
#include "edecode.h"
#include "edecoder.h"
#include "edecodetask.h"

typedef struct ep_decode_msg_param {
    union {
        struct {
        } kick;
    } p;
} ep_decode_msg_param_t;

typedef struct {
    uint32_t msg;
    ep_decode_msg_param_t param;
} ep_decode_msg_t;

#define EP_DECODE_MSG_NUM_MAX (10)
osMailQDef (ep_decode_msg_queue, EP_DECODE_MSG_NUM_MAX, ep_decode_msg_t);
static osMailQId ep_decode_msg_queue = NULL;

#define EP_DECODE_STACK_SIZE (20480)
static void ep_decode_task(void const *arg);
osThreadId ep_decode_task_id;
#if defined(__BESRTX__)
osThreadDef(ep_decode_task,osPriorityAboveNormal,1,EP_DECODE_STACK_SIZE, "ep_decode_task");
#else
osThreadDef(ep_decode_task,osPriorityHigh,1,EP_DECODE_STACK_SIZE);
#endif

static int ep_decode_msg_put(ep_decode_msg_t* msg_src)
{
    osStatus status;
    ep_decode_msg_t *msg_p = NULL;

    if (ep_decode_msg_queue != NULL) {
        msg_p = (ep_decode_msg_t*)osMailAlloc(ep_decode_msg_queue, 0);
        if(!msg_p) {
            ep_loge("ep_decode_msg_put:error,msg:0x%x put failed!\n", msg_src->msg);
            return -1;
        }

        msg_p->msg = msg_src->msg;
        memcpy(&msg_p->param, &msg_src->param, sizeof(msg_p->param));

        status = osMailPut(ep_decode_msg_queue, msg_p);
    }
    return (int)status;
}

static int ep_decode_msg_get(ep_decode_msg_t** msg_p)
{
    osEvent evt;
    if (ep_decode_msg_queue != NULL) {
        evt = osMailGet(ep_decode_msg_queue, osWaitForever);
        if (evt.status == osEventMail) {
            *msg_p = (ep_decode_msg_t *)evt.value.p;
            return 0;
        }
    }
    return -1;
}

static int ep_decode_msg_free(ep_decode_msg_t* msg_p)
{
    osStatus status;
    if (ep_decode_msg_queue != NULL) {
        status = osMailFree(ep_decode_msg_queue, msg_p);
    }
    return (int)status;
}

static void ep_decode_task(void const *arg)
{
    ep_decode_t *ed = (ep_decode_t *)arg;
    ep_logd("ep_decode_task: enter...");

    ep_decode_msg_queue = osMailCreate(osMailQ(ep_decode_msg_queue), ep_decode_task_id);
    if (ep_decode_msg_queue == NULL)  {
        ep_loge("ep_decode_task_start:error,failed to create msg queue!");
        return;
    }

    while (1) {
        ep_decode_process(ed);
    }
}

int ep_decode_task_start(void *arg)
{
    ep_decode_task_id = osThreadCreate(osThread(ep_decode_task), arg);
    if (ep_decode_task_id == NULL) {
        ep_loge("ep_decode_task_start:error,failed to create ep decode task!");
        return -2;
    }

    return 0;
}

int ep_decode_task_stop(void)
{
    if (ep_decode_task_id != NULL) {
        osThreadTerminate(ep_decode_task_id);
        ep_decode_task_id = NULL;
    }

    return 0;
}

int ep_decode_task_wait(void)
{
    ep_decode_msg_t* msg_p;
    if(0 == ep_decode_msg_get(&msg_p)) {
        ep_decode_msg_free(msg_p);
    }
    return 0;
}

int ep_decode_task_kick(void)
{
    ep_decode_msg_t msg;
    msg.msg = 0;

    ep_decode_msg_put(&msg);
    return 0;
}

void *ep_decode_task_get_id(void)
{
    return ep_decode_task_id;
}
