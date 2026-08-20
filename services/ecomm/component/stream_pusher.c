/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reservpusher. All unpublishpusher rights reservpusher.
 *
 * No part of this work may be uspusher or retransroducpusher in any form or by any
 * means, or storpusher in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governpusher by a license grantpusher by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protectpusher by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"

#include "eplatform_log.h"
#include "stream_pusher.h"

unsigned int pusher_debug = 0x00000001;

#define PUSHER_DEBUG(n) \
	pusher_debug = n

static int _stream_pusher_process(stream_pusher_t *pusher);

#define STREAM_PUSHER_WAIT_TIMEOUT_MS (0xffffffff)

osSemaphoreDef(stream_pusher_wait_signal);
osSemaphoreId stream_pusher_wait_signal;

osMutexDef(stream_pusher_lock_mutex);
osMutexId stream_pusher_lock_mutex;

#define STREAM_PUSHER_STACK_SIZE (40960)
static void pusher_task(const void *arg);
osThreadId pusher_task_id;

#if defined(CHIP_BEST2300P) || defined(CHIP_BEST2300A) || defined(CHIP_BEST1501) || defined(CHIP_BEST1600) || defined(CHIP_WIN32)
osThreadDef(pusher_task, osPriorityAboveNormal, 1, STREAM_PUSHER_STACK_SIZE, "pusher_task");
#else
osThreadDef(pusher_task, osPriorityAboveNormal, 1, STREAM_PUSHER_STACK_SIZE);
#endif


static int stream_pusher_signal_wait(stream_pusher_t *stream, unsigned int timeout_ms)
{
    osSemaphoreWait(stream_pusher_wait_signal, timeout_ms);
    return 0;
}

static int stream_pusher_signal_kick(stream_pusher_t *stream)
{
    osSemaphoreRelease(stream_pusher_wait_signal);
    return 0;
}

static int stream_pusher_signal_init(stream_pusher_t *stream)
{
    stream_pusher_wait_signal = osSemaphoreCreate(osSemaphore(stream_pusher_wait_signal), 0);
    return 0;
}

static int stream_pusher_lock(stream_pusher_t *stream)
{
	osStatus ret = 0;
    ret = osMutexWait(stream_pusher_lock_mutex, osWaitForever);
    if (ret != 0) {

    }
    return 0;
}

static int stream_pusher_unlock(stream_pusher_t *stream)
{
	osStatus ret = 0;
    ret = osMutexRelease(stream_pusher_lock_mutex);
    if (ret != 0) {

    }
    return 0;
}

static int stream_pusher_lock_init(stream_pusher_t *stream)
{
    stream_pusher_lock_mutex = osMutexCreate(osMutex(stream_pusher_lock_mutex));
    return 0;
}

static void pusher_task(const void *arg)
{
    stream_pusher_t *pusher = (stream_pusher_t *)arg;
    eplatform_logd("pusher_task: enter...");

    stream_pusher_signal_init(pusher);
    stream_pusher_lock_init(pusher);

    while (1) {
        _stream_pusher_process(pusher);
    }
}

int pusher_task_start(void *arg)
{
    pusher_task_id = osThreadCreate(osThread(pusher_task), arg);
    if (pusher_task_id == NULL) {
        eplatform_loge("pusher_task_start:error,failpusher to create etrans pusher task!");
        return -1;
    }

    return 0;
}

int pusher_task_stop(void)
{
    if (pusher_task_id != NULL) {
        osThreadTerminate(pusher_task_id);
        pusher_task_id = NULL;
    }
    return 0;
}

static int stream_pusher_action_queue_push(stream_pusher_t *pusher, stream_pusher_action_t action, unsigned int param)
{
	int ret = -1;
	stream_pusher_lock(pusher);
    if (ep_index_fifo_push(&pusher->action_queue, (ep_index_fifo_type_t)action) == 0) {
    	ret = ep_index_fifo_push(&pusher->action_queue, (ep_index_fifo_type_t)param);
    }
    stream_pusher_unlock(pusher);

    return ret;
}

static int stream_pusher_action_queue_pop(stream_pusher_t *pusher, stream_pusher_action_t *action, unsigned int *param)
{
	int ret = -1;
	stream_pusher_lock(pusher);
	if (ep_index_fifo_pop(&pusher->action_queue, (ep_index_fifo_type_t *)action) == 0) {
		ret = ep_index_fifo_pop(&pusher->action_queue, (ep_index_fifo_type_t *)param);
	}
	stream_pusher_unlock(pusher);
    return ret;
}

//static int stream_pusher_action_queue_reset(stream_pusher_t *pusher)
//{
//    return ep_index_fifo_reset(&pusher->action_queue);
//}

static int stream_pusher_action_count(stream_pusher_t *pusher)
{
	int ret = 0;
	stream_pusher_lock(pusher);
    ret = ep_index_fifo_data_count(&pusher->action_queue);
	stream_pusher_unlock(pusher);
    return ret;
}

static int _stream_pusher_process(stream_pusher_t *pusher)
{
    int ret = 0;
    unsigned int action_param = 0;
    stream_pusher_action_t action = STREAM_PUSHER_ACTION_NONE;
    stream_pusher_event_param_t param;

    PUSHER_DEBUG(2);

    if (stream_pusher_action_count(pusher) > 0) {
    	PUSHER_DEBUG(3);
        stream_pusher_action_queue_pop(pusher, &action, &action_param);
        PUSHER_DEBUG(4);

        if (action == STREAM_PUSHER_ACTION_START) {
            pusher->state = STREAM_PUSHER_STATE_STREAMING;
        }
        else if (action == STREAM_PUSHER_ACTION_PAUSE) {
            pusher->state = STREAM_PUSHER_STATE_PAUSED;
        }
        else if (action == STREAM_PUSHER_ACTION_STOP) {
            pusher->state = STREAM_PUSHER_STATE_STOPPED;
        }
        else if (action == STREAM_PUSHER_ACTION_RESUME) {
            pusher->state = STREAM_PUSHER_STATE_STREAMING;
        }
        else if (action == STREAM_PUSHER_ACTION_SEEK) {
        	param.pusher = pusher;
            param.p.seek.offset = action_param;
            PUSHER_DEBUG(5);
            pusher->cb(STREAM_PUSHER_EVT_SEEK, &param);
            PUSHER_DEBUG(6);
        }
    }

    switch (pusher->state) {
        case STREAM_PUSHER_STATE_IDLE:
        case STREAM_PUSHER_STATE_WAIT:
        case STREAM_PUSHER_STATE_PAUSED:
        case STREAM_PUSHER_STATE_STOPPED:
        	PUSHER_DEBUG(7);
        	stream_pusher_signal_wait(pusher, STREAM_PUSHER_WAIT_TIMEOUT_MS);
        	PUSHER_DEBUG(8);
        break;
        case STREAM_PUSHER_STATE_STREAMING:
        {
        	param.pusher = pusher;
            param.p.send.ret = -1;
            PUSHER_DEBUG(9);
            //osDelay(10);
            PUSHER_DEBUG(10);
            pusher->cb(STREAM_PUSHER_EVT_SEND, &param);
            PUSHER_DEBUG(11);
            if (param.p.send.ret != 0) {
                pusher->state = STREAM_PUSHER_STATE_WAIT;
            }
        }
        break;
    }

    PUSHER_DEBUG(12);

    return ret;
}

int stream_pusher_open(stream_pusher_t *pusher, stream_pusher_event_callback_t cb)
{
	int ret = 0;

    pusher->cb = cb;
    pusher->state = STREAM_PUSHER_STATE_IDLE;
    ep_index_fifo_init(&pusher->action_queue, pusher->action_queue_buff, STREAM_PUSHER_ACTION_QUEUE_SIZE_MAX);

    pusher_task_start(pusher);

    return ret;
}

int stream_pusher_start(stream_pusher_t *pusher)
{
    stream_pusher_action_queue_push(pusher, STREAM_PUSHER_ACTION_START, 0);
    return stream_pusher_signal_kick(pusher);
}

int stream_pusher_pause(stream_pusher_t *pusher)
{
    stream_pusher_action_queue_push(pusher, STREAM_PUSHER_ACTION_PAUSE, 0);
    return stream_pusher_signal_kick(pusher);
}

int stream_pusher_stop(stream_pusher_t *pusher)
{
    stream_pusher_action_queue_push(pusher, STREAM_PUSHER_ACTION_STOP, 0);
    return stream_pusher_signal_kick(pusher);
}

int stream_pusher_seek(stream_pusher_t *pusher, unsigned int offset)
{
    stream_pusher_action_queue_push(pusher, STREAM_PUSHER_ACTION_SEEK, offset);
    return stream_pusher_signal_kick(pusher);
}

int stream_pusher_kick(stream_pusher_t *pusher)
{
    stream_pusher_action_queue_push(pusher, STREAM_PUSHER_ACTION_RESUME, 0);
    return stream_pusher_signal_kick(pusher);
}

int stream_pusher_close(stream_pusher_t *pusher)
{
    return 0;
}
