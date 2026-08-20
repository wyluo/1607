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
#include "eplatform.h"
#include "eplayer.h"
#include "edecode.h"
#include "edecoder.h"
#include "edecodetask.h"

osMutexDef(ep_decode_lock_mutex);
osMutexId ep_decode_lock_mutex;

static int ep_decode_lock(ep_decode_t *ed)
{
    osMutexWait(ep_decode_lock_mutex, osWaitForever);
    return 0;
}

static int ep_decode_unlock(ep_decode_t *ed)
{
    osMutexRelease(ep_decode_lock_mutex);
    return 0;
}

static int ep_decode_lock_init(ep_decode_t *ed)
{
    ep_decode_lock_mutex = osMutexCreate(osMutex(ep_decode_lock_mutex));
    return 0;
}

static int ep_decode_action_queue_push(ep_decode_t *ed, ep_decode_action_t action)
{
    int ret = 0;
    ep_decode_lock(ed);
    ret = ep_index_fifo_push(&ed->action_queue, (ep_index_fifo_type_t)action);
    ep_decode_unlock(ed);
    return ret;
}

static ep_decode_action_t ep_decode_action_queue_pop(ep_decode_t *ed)
{
    ep_index_fifo_type_t data = 0;

    ep_decode_lock(ed);
    ep_index_fifo_pop(&ed->action_queue, &data);
    ep_decode_unlock(ed);

    return data;
}

static int ep_decode_action_count(ep_decode_t *ed)
{
    int ret = 0;
    ep_decode_lock(ed);
    ret = ep_index_fifo_data_count(&ed->action_queue);
    ep_decode_unlock(ed);

    return ret;
}

int ep_decode_open(ep_decode_t *ed, ep_decode_event_callback_t cb)
{
    ed->cb = cb;
    ep_index_fifo_init(&ed->action_queue, ed->action_queue_buff, EPLAYER_ACTION_QUEUE_SIZE_MAX);
    ep_decode_lock_init(ed);

    return 0;
}

int ep_decode_close(void)
{
    return 0;
}

int ep_decode_start(ep_decode_t *ed)
{
    int ret = 0;
    ret = ep_decode_action_queue_push(ed, EP_DECODE_ACTION_START);
    if (ret == 0) {
        return ep_decode_task_kick();
    }
    return ret;
}

int ep_decode_pause(ep_decode_t *ed)
{
    int ret = 0;
    ret = ep_decode_action_queue_push(ed, EP_DECODE_ACTION_PAUSE);
    if (ret == 0) {
        return ep_decode_task_kick();
    }
    return ret;
}

int ep_decode_stop(ep_decode_t *ed)
{
    int ret = 0;
    ret = ep_decode_action_queue_push(ed, EP_DECODE_ACTION_STOP);
    if (ret == 0) {
        return ep_decode_task_kick();
    }
    return ret;
}

int ep_decode_process(ep_decode_t *ed)
{
    int ret = 0, do_event = 0;
    ep_decode_event_t event = EP_DECODE_EVT_NONE;
    ep_decoder_t *decoder = ed->decoder;
    ep_decode_action_t action = EP_DECODE_ACTION_NONE;
    ep_decode_event_param_t param;

    param.decode = ed;

    // process action
    do_event = 0;
    if (ep_decode_action_count(ed) > 0) {
        action = ep_decode_action_queue_pop(ed);

        if (action == EP_DECODE_ACTION_START) {
            decoder->load(decoder);
            ed->state = EP_DECODE_ST_STARTED;
            do_event = 1;
            event = EP_DECODE_EVT_STARTED;
        }
        else if (action == EP_DECODE_ACTION_PAUSE) {
            ed->state = EP_DECODE_ST_PAUSED;
            do_event = 1;
            event = EP_DECODE_EVT_PAUSED;
        }
        else if (action == EP_DECODE_ACTION_STOP) {
            decoder->unload(decoder);
            ed->state = EP_DECODE_ST_STOPPED;
            do_event = 1;
            event = EP_DECODE_EVT_STOPPED;
        }
    }

    // process state
    switch (ed->state) {
        case EP_DECODE_ST_IDLE:
        case EP_DECODE_ST_STOPPED:
        case EP_DECODE_ST_PAUSED:
            ep_decode_task_wait();
        break;
        case EP_DECODE_ST_STARTED:
            if (ed->decoder != NULL) {
                ret = ed->decoder->run(ed->decoder);
                if (ret != 0) {
                    ed->state = EP_DECODE_ST_STOPPED;
                    ed->cb(EP_DECODE_EVT_STOPPED, &param);
                }
            }
        break;
        default:
        break;
    }

    if (do_event) {
        ed->cb(event, &param);
    }

    return 0;
}
