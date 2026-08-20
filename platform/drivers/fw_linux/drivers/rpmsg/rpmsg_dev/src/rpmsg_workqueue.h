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
#ifndef RPMSG_WORK_QUEUE_H
#define RPMSG_WORK_QUEUE_H
#include <stdio.h>
#include <stdlib.h>
#include <heap_api.h>
#include "cmsis_os2.h"

struct rpmsg_work_queue {
	uint8_t *array;
	int front;
	int rear;
	int size;
	int capacity;
	int item_size;
	osSemaphoreId_t event_sema;
	int (*wait_event)(void *queue);
	int (*event_notify)(void *queue);
	void (*enqueue)(void *queue, void *item);
	void *(*dequeue)(void *queue);
	void *(*peek_event)(void *queue);
};

struct rpmsg_work_queue *create_work_queue(int capacity, int isize);
void rpmsg_devmem_setup(uint32_t * address, uint32_t size);
void *rpmsg_malloc(uint32_t size);
void rpmsg_mfree(void *mem);

#endif
