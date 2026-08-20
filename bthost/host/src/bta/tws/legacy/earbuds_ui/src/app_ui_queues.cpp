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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bluetooth_bt_api.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_queues.h"
#include "bthost_logger.h"

/*
 * RING QUEUE, not thread safe
*/
result_t app_ui_queue_init(app_ui_evt_queue_t *queue)
{
    queue->rear = 0;
    queue->front = 0;
    queue->size = 0;
    queue->capacity = UI_EVENT_Q_LENGTH;  // defaule
    memset((uint8_t *)&queue->ibrt_event_que[0], 0, sizeof(queue->ibrt_event_que));

    return RET_OK;
}

uint8_t app_ui_queue_size(const app_ui_evt_queue_t *queue)
{
    return queue->size;
}

result_t app_ui_queue_push(app_ui_evt_queue_t *queue, const app_ui_event_t *event)
{
    LOG_D("queue->rear:%d,queue->size:%d",queue->rear,queue->capacity);
    if (queue->size == queue->capacity) {
        LOG_W("Warning:current queue is full %d,%d", queue->size, queue->capacity);
        return RET_FAIL;
    }
    if (event->event == APP_UI_EV_NONE) {
        LOG_D("Warning:plz check why push none event");
        return RET_FAIL;
    }
    if (queue->rear == queue->capacity) {
        queue->rear = 0;
    }
    if (queue->size < queue->capacity) {
        queue->size += 1;
    }

    queue->ibrt_event_que[queue->rear].event = event->event;
    queue->ibrt_event_que[queue->rear].param = event->param;
    queue->ibrt_event_que[queue->rear].mask = event->mask;
    memcpy((uint8_t *)&queue->ibrt_event_que[queue->rear].addr, (uint8_t *)&event->addr, 6);
    queue->rear = (queue->rear + 1) % UI_EVENT_Q_LENGTH;
    return RET_OK;
}

result_t app_ui_queue_pop_peer_event(app_ui_evt_queue_t *queue)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }

    // Check whether the header event is peer_event
    if (!app_ui_is_peer_event(queue->ibrt_event_que[queue->front].event)) {
        return RET_FAIL; // If it is not peer_event, it is not displayed
    }

    // The logical start is displayed
    memset((uint8_t *)&queue->ibrt_event_que[queue->front], 0, sizeof(queue->ibrt_event_que[0]));
    queue->size -= 1;

    // Update the front index
    queue->front++;
    if (queue->front == queue->capacity) {
        queue->front = 0;
    }

    return RET_OK;
}

result_t app_ui_queue_pop_all_peer_events(app_ui_evt_queue_t *queue, bool skip_first)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }

    int current_front = queue->front;
    int count = queue->size;

    // Temporary arrays are used to store non-peer events
    app_ui_event_t temp_queue[queue->capacity];
    int temp_index = 0;

    bool first_peer_skipped = false; // Whether the first peer_event was skipped

    for (int i = 0; i < count; i++)
    {
        app_ui_event_t *current_event = &queue->ibrt_event_que[current_front];

        if (app_ui_is_peer_event(current_event->event))
        {
            // is peer_event
            if (skip_first && !first_peer_skipped) {
                // Skip the first peer_event
                memcpy(&temp_queue[temp_index++], current_event, sizeof(app_ui_event_t));
                first_peer_skipped = true;
            }
            // Otherwise, discard the peer_event directly and do not copy it to the temp_queue
        }
        else
        {
            memcpy(&temp_queue[temp_index++], current_event, sizeof(app_ui_event_t));
        }

        // Move to the next position
        current_front = (current_front + 1) % queue->capacity;
    }

    // Clear the original queue
    memset(queue->ibrt_event_que, 0, queue->capacity * sizeof(app_ui_event_t));

    // Write non-peer_event back to the original queue
    memcpy(queue->ibrt_event_que, temp_queue, temp_index * sizeof(app_ui_event_t));

    //Update the queue status
    queue->front = 0;
    queue->rear = temp_index % queue->capacity; // "rear" points to the next insertion position
    queue->size = temp_index;

    return RET_OK;
}

void app_ui_queue_print_all_elements(const app_ui_evt_queue_t *queue)
{
    if (app_ui_queue_empty(queue) == true)
    {
        LOG_I("Queue is empty");
        return;
    }

    int current_front = queue->front;
    int count = queue->size;
    LOG_I("%s,Queue->size %d",__func__,count);
    for (int i = 0; i < count; i++) {
        const app_ui_event_t *event = &queue->ibrt_event_que[current_front];
        LOG_I("Event: %d", event->event);
        for (int j = 0; j < 6; j++)
        {
            LOG_I("%02X", event->addr.address[j]);
            if (j < 5) {
                LOG_I(":");
            }
        }
        current_front++;
        if (current_front == queue->capacity) {
            current_front = 0;
        }
    }
}

result_t app_ui_queue_pop(app_ui_evt_queue_t *queue)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }

    if (queue->front == queue->capacity) {
        queue->front = 0;
    }
    queue->size -= 1;
    memset((uint8_t *)&queue->ibrt_event_que[queue->front], 0, sizeof(queue->ibrt_event_que[0]));

    queue->front++;
    if (queue->front == queue->capacity) {
        queue->front = 0;
    }

    return RET_OK;
}

result_t app_ui_queue_pop_target_event(app_ui_evt_queue_t *queue,app_ui_evt_t target_evt)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }

    // Check whether the header event is peer_event
    if (queue->ibrt_event_que[queue->front].event != target_evt)
    {
        return RET_FAIL; // If it is not peer_event, it is not displayed
    }

    // The logical start is displayed
    memset((uint8_t *)&queue->ibrt_event_que[queue->front], 0, sizeof(queue->ibrt_event_que[0]));
    queue->size -= 1;

    // Update the front index
    queue->front++;
    if (queue->front == queue->capacity) {
        queue->front = 0;
    }

    return RET_OK;
}

result_t app_ui_queue_front(const app_ui_evt_queue_t *queue, app_ui_event_t *event)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }

    event->event = queue->ibrt_event_que[queue->front].event;
    event->param = queue->ibrt_event_que[queue->front].param;
    event->mask = queue->ibrt_event_que[queue->front].mask;
    memcpy((uint8_t *)&event->addr, (uint8_t *)&queue->ibrt_event_que[queue->front].addr, 6);

    return RET_OK;
}

result_t app_ui_queue_back(const app_ui_evt_queue_t *queue, app_ui_event_t *event)
{
    if (app_ui_queue_empty(queue)) {
        return RET_FAIL;
    }
    uint8_t back_idx = 0;
    if (queue->rear == 0) {
        back_idx = UI_EVENT_Q_LENGTH - 1;
    } else {
        back_idx = queue->rear - 1;
    }
    event->event = queue->ibrt_event_que[back_idx].event;
    event->param = queue->ibrt_event_que[back_idx].param;
    event->mask = queue->ibrt_event_que[back_idx].mask;
    memcpy((uint8_t *)&event->addr, (uint8_t *)&queue->ibrt_event_que[back_idx].addr, 6);

    return RET_OK;
}

result_t app_ui_queue_foreach(const app_ui_evt_queue_t *queue, data_visit_func visit, void *ctx)
{
    if ((queue->size == 0) || (visit == NULL)) {
        LOG_D("ibrt_mgr_que is empty/cb is null");
        return RET_FAIL;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    uint8_t count = queue->size;
    while (count--) {
        visit(ctx, (void *)&queue->ibrt_event_que[start_idx]);
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
    }
    return RET_OK;
}

bool app_ui_queue_find_data(const app_ui_evt_queue_t *queue, app_ui_event_t *event)
{
    LOG_D("queue front=%d,rear=%d", queue->front, queue->rear);

    if (queue->size == 0) {
        LOG_W("ibrt_mgr_que is empty");
        return false;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    uint8_t count = queue->size;
    while (count--) {
        if (queue->ibrt_event_que[start_idx].event == event->event) {
            return true;
        }
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
    }
    return false;
}

uint8_t app_ui_queue_find_data_count(const app_ui_evt_queue_t *queue, app_ui_evt_t event)
{
    LOG_D("queue front=%d,rear=%d", queue->front, queue->rear);
    uint8_t data_count = 0;

    if (queue->size == 0) {
        LOG_W("ibrt_mgr_que is empty");
        return false;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    uint8_t count = queue->size;
    while (count--) {
        if (queue->ibrt_event_que[start_idx].event == event) {
            ++data_count;
        }
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
    }
    return data_count;
}

bool app_ui_queue_find_data_ext(const app_ui_evt_queue_t *queue,
                                data_visit_func visit, void *ctx)
{
    LOG_D("queue front=%d,rear=%d", queue->front, queue->rear);
    if ((queue->size == 0) || (visit == NULL)) {
        LOG_D("ibrt_mgr_que is empty/cb is null");
        return false;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    uint8_t count = queue->size;
    while (count--) {
        if (visit(ctx, (void *)&queue->ibrt_event_que[start_idx]) == RET_OK) {
            return true;
        }
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
    }
    return false;
}


bool app_ui_queue_find_data_ext_by_link(const app_ui_evt_queue_t *queue,
                                data_visit_func_by_link visit, void *ctx,uint8_t link_id)
{
    LOG_W("queue front=%d,rear=%d", queue->front, queue->rear);
    if ((queue->size == 0) || (visit == NULL)) {
        LOG_W("ibrt_mgr_que is empty/cb is null");
        return false;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    uint8_t count = queue->size;
    while (count--) {
        if (visit(ctx, (void *)&queue->ibrt_event_que[start_idx], link_id) == RET_OK) {
            return true;
        }
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
    }
    return false;
}

static bool app_ui_queue_forward_swap(const app_ui_evt_queue_t *queue, uint8_t idx)
{
    app_ui_event_t evt;
    if (queue->size <= 1 || (idx == queue->front)) {
        return false;
    }

    if (queue->size != UI_EVENT_Q_LENGTH) {
        uint8_t s = (idx + UI_EVENT_Q_LENGTH - queue->front) / UI_EVENT_Q_LENGTH;
        if (s > queue->size) {
            return false;
        }
    }
    uint8_t forward = 0;

    if (idx == 0) {
        forward = UI_EVENT_Q_LENGTH - 1;
    } else {
        forward = idx - 1;
    }

    memcpy((uint8_t *)&evt, (uint8_t *)&queue->ibrt_event_que[forward], sizeof(app_ui_event_t));
    memcpy((uint8_t *)&queue->ibrt_event_que[forward], (uint8_t *)&queue->ibrt_event_que[idx], sizeof(app_ui_event_t));
    memcpy((uint8_t *)&queue->ibrt_event_que[idx], (uint8_t *)&evt, sizeof(app_ui_event_t));

    return true;
}

bool app_ui_queue_move_event_to_head(const app_ui_evt_queue_t *queue, app_ui_evt_t event)
{
    if (queue->size == 0) {
        LOG_W("ibrt_mgr_que is empty");
        return false;
    }
    uint8_t start_idx = queue->front;
    uint8_t temp = 0;
    int8_t i = 0;
    uint8_t count = queue->size;
    while (count--) {
        if (queue->ibrt_event_que[start_idx].event == event) {
            while (app_ui_queue_forward_swap(queue, start_idx) && i--) {
                if (start_idx == 0) {
                    start_idx = UI_EVENT_Q_LENGTH - 1;
                } else {
                    start_idx--;
                }
            }
            return true;
        }
        temp = (++start_idx) % UI_EVENT_Q_LENGTH;
        start_idx = temp;
        i++;
    }
    return false;
}

bool app_ui_queue_empty(const app_ui_evt_queue_t *queue)
{
    return !queue->size;
}

bool app_ui_queue_full(const app_ui_evt_queue_t *queue)
{
    return queue->size>=queue->capacity;
}

//#define QUEUE_TEST
#ifdef QUEUE_TEST

static result_t app_ui_queue_test_print(void* ctx, void* data)
{
    app_ui_event_t *queue_item = (app_ui_event_t*)data;
    LOG_I("que item=0x%x",queue_item->event);

    return RET_OK;
}

int app_ui_queue_test()
{
    int i = 0;
    app_ui_evt_queue_t ibrt_evt_queue;
    app_ui_evt_queue_t ibrt_evt_dest_queue;
    app_ui_event_t push_event;
    app_ui_event_t ret_event;
    uint8_t que_size;

    LOG_I("ibrt queue unit test start:");

    app_ui_queue_init(&ibrt_evt_queue);

    for(i = 0; i < UI_EVENT_Q_LENGTH; i++)
    {
        push_event.event = (app_ui_evt_t)(APP_UI_EV_NONE + i);
        RUNTIME_ASSERT((app_ui_queue_push(&ibrt_evt_queue, &push_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((app_ui_queue_front(&ibrt_evt_queue, &ret_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((app_ui_queue_size(&ibrt_evt_queue) == (i+1)),"line:%d,i=%d",__LINE__,i);
    }

    app_ui_queue_foreach(&ibrt_evt_queue,app_ui_queue_test_print,NULL);

    for(i = 0; i < UI_EVENT_Q_LENGTH; i++)
    {
        RUNTIME_ASSERT((app_ui_queue_front(&ibrt_evt_queue, &ret_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((ret_event.event == (i + APP_UI_EV_NONE)),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((app_ui_queue_size(&ibrt_evt_queue) == (UI_EVENT_Q_LENGTH - i)),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((app_ui_queue_pop(&ibrt_evt_queue) == RET_OK),"line:%d,i=%d",__LINE__,i);
    }
    RUNTIME_ASSERT((app_ui_queue_size(&ibrt_evt_queue) == 0),"line:%d",__LINE__);
    LOG_I("ibrt_mgr_queue test 1 part end");
    //Full test
    app_ui_queue_init(&ibrt_evt_queue);

    for(i = 0; i < UI_EVENT_Q_LENGTH +1; i++)
    {
        push_event.event = (app_ui_evt_t)(APP_UI_EV_NONE + i);
        if(i < UI_EVENT_Q_LENGTH)
        {
            RUNTIME_ASSERT((app_ui_queue_push(&ibrt_evt_queue, &push_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
        }
        else
        {
            RUNTIME_ASSERT((app_ui_queue_push(&ibrt_evt_queue, &push_event) == RET_FAIL),"line:%d,i=%d",__LINE__,i);
        }
    }
    LOG_I("ibrt_mgr_queue test 2 part end");

    app_ui_queue_init(&ibrt_evt_queue);

    for(i = 0; i < UI_EVENT_Q_LENGTH + 2; i++)
    {
        push_event.event = (app_ui_evt_t)(APP_UI_EV_NONE + i);
        RUNTIME_ASSERT((app_ui_queue_push(&ibrt_evt_queue, &push_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
        RUNTIME_ASSERT((app_ui_queue_pop(&ibrt_evt_queue) == RET_OK),"line:%d,i=%d",__LINE__,i);
    }
    RUNTIME_ASSERT((app_ui_queue_size(&ibrt_evt_queue) == 0),"line:%d,i=%d",__LINE__,i);
    app_ui_queue_foreach(&ibrt_evt_queue,app_ui_queue_test_print,NULL);

    LOG_I("move test start");
    app_ui_queue_init(&ibrt_evt_queue);
    app_ui_queue_init(&ibrt_evt_dest_queue);

    for(i = 0; i < UI_EVENT_Q_LENGTH; i++)
    {
        push_event.event = (app_ui_evt_t)(APP_UI_EV_NONE + i);
        RUNTIME_ASSERT((app_ui_queue_push(&ibrt_evt_queue, &push_event) == RET_OK),"line:%d,i=%d",__LINE__,i);
    }
    que_size = app_ui_queue_size(&ibrt_evt_queue);
    RUNTIME_ASSERT(que_size == UI_EVENT_Q_LENGTH,"line:%d,i=%d",__LINE__,que_size);
    while(que_size > 0)
    {
        app_ui_queue_front(&ibrt_evt_queue,&push_event);
        app_ui_queue_pop(&ibrt_evt_queue);
        app_ui_queue_push(&ibrt_evt_dest_queue,&push_event);
        app_ui_queue_push(&ibrt_evt_queue,&push_event);
        --que_size;
    }

    for(i = 0; i < UI_EVENT_Q_LENGTH; i++)
    {
        app_ui_queue_front(&ibrt_evt_queue,&push_event);
        app_ui_queue_pop(&ibrt_evt_queue);
        RUNTIME_ASSERT((push_event.event == (APP_UI_EV_NONE + i)),"line:%d,i=%d,evt=0x%x",__LINE__,i,push_event.event);
        app_ui_queue_front(&ibrt_evt_dest_queue,&push_event);
        app_ui_queue_pop(&ibrt_evt_dest_queue);
        RUNTIME_ASSERT((push_event.event == (APP_UI_EV_NONE + i)),"line:%d,i=%d,evt=0x%x",__LINE__,i,push_event.event);
    }

    LOG_I("move test pass");
    return 0;
}
#endif/* QUEUE_TEST */

