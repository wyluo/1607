/*****************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 *****************************************************************************/
#include <stdint.h>
#include "cmsis_os.h"
#include "heap_api.h"
#include "tinyrec_log.h"

#if !defined(TINYREC_HEAP_SIZE)
#define TINYREC_HEAP_SIZE (1024 * 40)
#endif

/******************************************************************************
 * Static Variables
 *****************************************************************************/
__attribute__((aligned(32)))
static uint32_t tinyrec_heap[TINYREC_HEAP_SIZE / sizeof(uint32_t)];
static heap_handle_t heap_handle;
static osMutexId_t heap_lock;

/******************************************************************************
 * Public Functions
 *****************************************************************************/
void tinyrec_heap_init(void)
{
    if (heap_handle == NULL) {
        heap_handle = heap_register(tinyrec_heap, TINYREC_HEAP_SIZE);
        heap_lock = osMutexNew(NULL);
        ASSERT(heap_lock != NULL, "heap_lock is NULL");
    }

    TINYREC_LOG_DBG("[mm] heap init done");
}

void *tinyrec_heap_alloc(unsigned int size)
{
    void *alloc_ptr = NULL;

    if (heap_handle) {
        osMutexAcquire(heap_lock, osWaitForever);
        alloc_ptr = multi_heap_malloc(heap_handle, size);
        osMutexRelease(heap_lock);
    } else {
        TINYREC_LOG_WARN("[mm] alloc failed, reason=heap_not_init");
        return NULL;
    }

    if (alloc_ptr == NULL) {
        TINYREC_LOG_ERROR("[mm] alloc failed, size=%d, caller=%p", size, __builtin_return_address(0));
    }

    return alloc_ptr;
}

void *tinyrec_heap_realloc(void *ptr, unsigned int new_size)
{
    void *realloc_ptr = NULL;

    if (heap_handle) {
        osMutexAcquire(heap_lock, osWaitForever);
        realloc_ptr = multi_heap_realloc(heap_handle, ptr, new_size);
        osMutexRelease(heap_lock);
    } else {
        TINYREC_LOG_WARN("[mm] realloc failed, reason=heap_not_init");
        return NULL;
    }

    if (realloc_ptr == NULL) {
        TINYREC_LOG_ERROR("[mm] realloc failed, size=%d, caller=%p", new_size, __builtin_return_address(0));
    }

    return realloc_ptr;
}

void tinyrec_heap_free(void *ptr)
{
    if (ptr == NULL) {
        return;
    }

    if (heap_handle) {
        osMutexAcquire(heap_lock, osWaitForever);
        multi_heap_free(heap_handle, ptr);
        osMutexRelease(heap_lock);
    } else {
        TINYREC_LOG_WARN("[mm] free failed, reason=heap_not_init");
    }
}
