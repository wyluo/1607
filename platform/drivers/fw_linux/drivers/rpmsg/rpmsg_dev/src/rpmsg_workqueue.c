/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include <heap_api.h>
#include "rpmsg_workqueue.h"
#include "hal_trace.h"

#if 0
#define dev_info(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_reginfo(...)  TR_INFO( TR_MOD(NONE), __VA_ARGS__)
#else
#define dev_info(...)
#define dev_reginfo(...)
#endif

#define dev_rep(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_warn(...)   TR_WARN( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_err(...)   TR_ERROR( TR_MOD(NONE), "//" __VA_ARGS__)

static heap_handle_t work_heap;

void rpmsg_devmem_setup(uint32_t * base_addr, uint32_t size)
{
	work_heap = heap_register(base_addr, size);
}

void *rpmsg_malloc(uint32_t size)
{
	return heap_malloc(work_heap, size);
}

void rpmsg_mfree(void *mem)
{
	heap_free(work_heap, mem);
}

static int is_full(struct rpmsg_work_queue *queue)
{
	return (queue->size == queue->capacity);
}

static int is_empty(struct rpmsg_work_queue *queue)
{
	return (queue->size == 0);
}

static void enqueue(void *wqueue, void *item)
{
	struct rpmsg_work_queue *queue = (struct rpmsg_work_queue *)wqueue;
	dev_info("%s", __func__);

	if (is_full(queue)) {
		dev_warn("Queue is full. Cannot enqueue element %p\n", item);
		return;
	}
	queue->rear = (queue->rear + 1) % queue->capacity;
	memcpy(&queue->array[queue->rear * queue->item_size], item,
	       queue->item_size);
	queue->size++;
}

static void *dequeue(void *wqueue)
{
	struct rpmsg_work_queue *queue = (struct rpmsg_work_queue *)wqueue;
	dev_info("%s", __func__);

	if (is_empty(queue)) {
		dev_warn("Queue is empty. Cannot dequeue element\n");
		return NULL;
	}
	void *item = &queue->array[queue->front * queue->item_size];
	queue->front = (queue->front + 1) % queue->capacity;
	queue->size--;
	return item;
}

static int wait_event(void *wqueue)
{
	struct rpmsg_work_queue *queue = (struct rpmsg_work_queue *)wqueue;
	dev_info("%s", __func__);
	osSemaphoreAcquire(queue->event_sema, osWaitForever);
	return 1;
}

static int event_notify(void *wqueue)
{
	struct rpmsg_work_queue *queue = (struct rpmsg_work_queue *)wqueue;
	dev_info("%s", __func__);
	osSemaphoreRelease(queue->event_sema);
	return 0;
}

static void *peek(void *wqueue)
{
	struct rpmsg_work_queue *queue = (struct rpmsg_work_queue *)wqueue;
	dev_info("%s", __func__);

	if (is_empty(queue)) {
		dev_warn("Queue is empty. No elements to peek\n");
		return NULL;
	}
	return &queue->array[queue->front * queue->item_size];
}

struct rpmsg_work_queue *create_work_queue(int capacity, int isize)
{
	struct rpmsg_work_queue *queue =
	    (struct rpmsg_work_queue *)
	    rpmsg_malloc(sizeof(struct rpmsg_work_queue));
	queue->array = rpmsg_malloc(capacity * isize);
	queue->capacity = capacity;
	queue->front = queue->size = 0;
	queue->rear = capacity - 1;
	queue->item_size = isize;
	queue->wait_event = wait_event;
	queue->event_notify = event_notify;
	queue->peek_event = peek;
	queue->dequeue = dequeue;
	queue->enqueue = enqueue;
	queue->event_sema = osSemaphoreNew(1, 0, NULL);

	return queue;
}
