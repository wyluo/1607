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
#include "eplayer.h"
#include "esource.h"
#include "esink.h"
#include "edecodetask.h"

#define CASE_ENUM(e) case e: return "["#e"]";

unsigned int EP_log_level = 0xffffffff;

osMutexDef(eplayer_action_lock_mutex);
osMutexId eplayer_action_lock_mutex;

static int eplayer_action_lock(eplayer_t *ed)
{
    osMutexWait(eplayer_action_lock_mutex, osWaitForever);
    return 0;
}

static int eplayer_action_unlock(eplayer_t *ed)
{
    osMutexRelease(eplayer_action_lock_mutex);
    return 0;
}

static int eplayer_action_lock_init(eplayer_t *ed)
{
    eplayer_action_lock_mutex = osMutexCreate(osMutex(eplayer_action_lock_mutex));
    return 0;
}

static const char *eplayer_action_2_str(eplayer_action_t action)
{
    switch (action) {
        CASE_ENUM(EPLAYER_ACTION_NEXT);
        CASE_ENUM(EPLAYER_ACTION_START);
        CASE_ENUM(EPLAYER_ACTION_STOP);
        CASE_ENUM(EPLAYER_ACTION_PAUSE);
        CASE_ENUM(EPLAYER_ACTION_NONE);
    }

    return "[]";
}

static const char *eplayer_state_2_str(eplayer_state_t state)
{
    switch (state) {
        CASE_ENUM(EPLAYER_ST_DECODE_PAUSED);
        CASE_ENUM(EPLAYER_ST_DECODE_STARTED);
        CASE_ENUM(EPLAYER_ST_DECODE_STOPPED);
        CASE_ENUM(EPLAYER_ST_DECODE_PAUSING);
        CASE_ENUM(EPLAYER_ST_DECODE_STARTING);
        CASE_ENUM(EPLAYER_ST_DECODE_STOPPING);
        CASE_ENUM(EPLAYER_ST_IDLE);
        CASE_ENUM(EPLAYER_ST_HANDLE_PREPARING);
        CASE_ENUM(EPLAYER_ST_HANDLE_READY);
    }

    return "[]";
}

static int eplayer_play_handle(eplayer_t *ep, ep_handle_t *handle)
{
    ep_decode_t *ed = &ep->ed;
    ep_decoder_t *decoder = NULL;
    // get decoder
    decoder = ep_decoder_get_decoder(handle);
    if (decoder != NULL) {
        decoder->source = handle->source;
        decoder->sink = handle->sink;
        ed->decoder = decoder;

        ep->state = EPLAYER_ST_DECODE_STARTING;
        ep->curr_handle = handle;
        ep_decode_start(ed);
    }

    return 0;
}


static int eplayer_action_process(eplayer_t *ep, eplayer_action_t action, ep_index_fifo_type_t param)
{
    ep_decode_t *ed = &ep->ed;
    ep_handle_mgr_t *handle_mgr = &ep->eh;

    ep_logd("eplayer_action_proc:action=0x%x %s, state=0x%x %s",
        action, eplayer_action_2_str(action), ep->state, eplayer_state_2_str(ep->state));

    switch (action) {
        case EPLAYER_ACTION_START:
        {
            if (ep->state == EPLAYER_ST_IDLE || ep->state == EPLAYER_ST_DECODE_STOPPED) {
                // after this, eplayer will get handle manager callback about this handle
                ep->state = EPLAYER_ST_HANDLE_PREPARING;
                ep->preparing_handle = (ep_handle_t *)param;
                ep_handle_mgr_touch(handle_mgr, ep->preparing_handle);
            }
        }
        break;
        case EPLAYER_ACTION_STOP:
        if (ep->state != EPLAYER_ST_IDLE) {
            ep->state = EPLAYER_ST_DECODE_STOPPING;
            ep_decode_stop(ed);
        }
        break;
        case EPLAYER_ACTION_PAUSE:
        if (ep->state != EPLAYER_ST_IDLE) {
            ep->state = EPLAYER_ST_DECODE_PAUSING;
            ep_decode_pause(ed);
        }
        break;
        case EPLAYER_ACTION_NEXT:
        break;
        case EPLAYER_ACTION_NONE:
        break;
    }

    return 0;
}

static int eplayer_action_queue_push(eplayer_t *ep, eplayer_action_t action, ep_index_fifo_type_t *param)
{
    int ret = 0;

    eplayer_action_lock(ep);

    if (ep_index_fifo_push(&ep->action_queue, (ep_index_fifo_type_t)action)) {
        ret = -1;
        goto _ret;
    }

    if (ep_index_fifo_push(&ep->action_queue, (ep_index_fifo_type_t)param)) {
        ret = -2;
        goto _ret;
    }

_ret:
    eplayer_action_unlock(ep);
    return ret;
}

static int eplayer_action_queue_pop(eplayer_t *ep, eplayer_action_t *action, ep_index_fifo_type_t *param)
{
    int ret = -1;
    eplayer_action_lock(ep);

    if (ep_index_fifo_pop(&ep->action_queue, (ep_index_fifo_type_t *)action) == 0) {
        if (ep_index_fifo_pop(&ep->action_queue, (ep_index_fifo_type_t *)param) == 0) {
            ret = 0;
        }
    }

    eplayer_action_unlock(ep);

    return ret;
}

static void eplayer_action_queue_dump(eplayer_t *ep)
{
    ep_index_fifo_t *fifo = (ep_index_fifo_t *)&ep->action_queue;

    ep_logd("size=%d", fifo->size);
    ep_logd("count=%d", fifo->count);
    ep_logd("read=%d", fifo->read);
    ep_logd("write=%d", fifo->write);
}

static int eplayer_is_in_transfer_state(eplayer_t *ep)
{
    if (ep->state == EPLAYER_ST_DECODE_STARTING
        ||ep->state == EPLAYER_ST_DECODE_PAUSING
        ||ep->state == EPLAYER_ST_DECODE_STOPPING
        ||ep->state == EPLAYER_ST_HANDLE_PREPARING)
        return 1;

    return 0;
}

static int eplayer_action_next(eplayer_t *ep)
{
    int ret = 0;
    ep_index_fifo_type_t param;
    eplayer_action_t action = EPLAYER_ACTION_NONE;

    eplayer_action_lock(ep);

    ep_logd("eplayer_action_next:state=0x%x %s", ep->state, eplayer_state_2_str(ep->state));

    if (!eplayer_is_in_transfer_state(ep)) {
        ret = eplayer_action_queue_pop(ep, &action, &param);
        if (ret == 0) {
            eplayer_action_process(ep, action, param);
        }
        else {
            ep_logv("eplayer_action_next:warning,action pop failed,ret=%d", ret);
            eplayer_action_queue_dump(ep);
        }
    }

    eplayer_action_unlock(ep);

    return 0;
}

static int eplayer_queue_and_process_action(eplayer_t *ep, eplayer_action_t action, void *param)
{
    int ret = 0;
    ret = eplayer_action_queue_push(ep, action, param);
    if (ret != 0) {
        ep_logv("eplayer_action_queue:warning,action push failed,ret=%d", ret);
        eplayer_action_queue_dump(ep);
    }
    return eplayer_action_next(ep);
}

static int eplayer_handle_mgr_callback(ep_handle_mgr_event_t event, ep_handle_mgr_event_param_t *param)
{
    ep_handle_t *handle = NULL;
    ep_handle_mgr_t *handle_mgr = param->handle_mgr;
    eplayer_t *ep = (eplayer_t *)handle_mgr->priv;

    ep_logd("eplayer_handle_mgr_cb:event=%d", event);

    switch (event) {
        case EP_HANDLE_MGR_EVT_HANDLE_STATUS:
            // 2 cases : 1 current handle 2 next handle
            //   1 current handle, 2 cases : 1-1 eplayer asked, EPLAYER_ST_HANDLE_PREPARING set 1-2 handle manager did this itself
            //     for case 1-1, we need start decoding, for case 1-2, we do just set state
            //   2 next handle, ignore this event
            if (ep->state == EPLAYER_ST_HANDLE_PREPARING) {
                handle = param->p.handle_status.handle;
                if (handle == ep->preparing_handle)
                    eplayer_play_handle(ep, handle);
            }
        break;
        default:
        break;
    }

    return eplayer_action_next(ep);
}

static int eplayer_decode_callback(ep_decode_event_t event, ep_decode_event_param_t *param)
{
    eplayer_event_param_t ep_param;
    eplayer_event_t ep_event = EPLAYER_EVT_NONE;

    ep_decode_t *ed = param->decode;
    eplayer_t *ep = (eplayer_t *)ed->priv;

    ep_param.eplayer = ep;

    switch (event) {
        case EP_DECODE_EVT_STARTED:
        {
            ep->state = EPLAYER_ST_DECODE_STARTED;
            ep_event = EPLAYER_EVT_STARTED;

            ep_param.p.started.handle = ep->curr_handle;
            ep->cb(ep_event, &ep_param);
        }
        break;
        case EP_DECODE_EVT_STOPPED:
        {
            ep->state = EPLAYER_ST_DECODE_STOPPED;
            ep_event = EPLAYER_EVT_STOPPED;
            ep->cb(ep_event, &ep_param);
        }
        break;
        default:
        break;
    }

    return eplayer_action_next(ep);
}

const char *eplayer_event_2_str(eplayer_event_t event)
{
    switch (event) {
        CASE_ENUM(EPLAYER_EVT_NONE)
        CASE_ENUM(EPLAYER_EVT_STARTED)
        CASE_ENUM(EPLAYER_EVT_STOPPED)
    }

    return "[]";
}

int eplayer_open(eplayer_t *ep, eplayer_event_callback_t cb, eplayer_config_t *config)
{
    ep->cb = cb;
    ep->eh.priv = ep;
    ep->ed.priv = ep;

    memcpy(&ep->config, config, sizeof(eplayer_config_t));

    ep_index_fifo_init(&ep->action_queue, ep->action_queue_buff, EPLAYER_ACTION_QUEUE_SIZE_MAX);

    eplayer_action_lock_init(ep);

    eplayer_action_queue_dump(ep);

    ep_handle_mgr_open(&ep->eh, eplayer_handle_mgr_callback);
    ep_decode_open(&ep->ed, eplayer_decode_callback);

    // try to start decode task if needed
    if (ep->config.decode_task) {
        ep_decode_task_start(&ep->ed);
    }

    return 0;
}

ep_handle_t *eplayer_setup_handle(eplayer_t *ep, ep_source_t *source, ep_sink_t *sink, void *priv)
{
    ep_handle_mgr_t *handle_mgr = &ep->eh;

    // get a handle
    ep_handle_mgr_lock(handle_mgr);
    ep_handle_t *handle = ep_handle_alloc(handle_mgr);
    ep_platform_assert(handle!=NULL, "eplayer_prepare:error,handle is NULL!");

    // set source, sink
    handle->source = source;
    handle->sink = sink;

    ep_handle_mgr_unlock(handle_mgr);

    return handle;
}

int eplayer_prepare_handle(eplayer_t *ep, ep_handle_t *handle)
{
    ep_handle_mgr_t *handle_mgr = &ep->eh;
    ep_handle_mgr_lock(handle_mgr);
    ep_handle_mgr_touch(handle_mgr, handle);
    ep_handle_mgr_unlock(handle_mgr);

    return 0;
}

int eplayer_start(eplayer_t *ep, ep_handle_t *handle)
{
    return eplayer_queue_and_process_action(ep, EPLAYER_ACTION_START, handle);
}

int eplayer_stop(eplayer_t *ep)
{
    return eplayer_queue_and_process_action(ep, EPLAYER_ACTION_STOP, NULL);
}

int eplayer_pause(eplayer_t *ep)
{
    return eplayer_queue_and_process_action(ep, EPLAYER_ACTION_PAUSE, NULL);
}

int eplayer_close(eplayer_t *ep)
{
    return 0;
}
