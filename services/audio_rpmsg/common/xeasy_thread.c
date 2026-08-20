/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#include "xeasy_thread.h"
#include "cmsis_os.h"
#include "xmemory.h"
#include "inner_debug.h"

static osSemaphoreId_t semaphore_create(uint32_t max_count, uint32_t initial_count)
{
    osSemaphoreAttr_t sem_attr;
    sem_attr.name = NULL;
    sem_attr.attr_bits = 0U;
    sem_attr.cb_mem = NULL;
    sem_attr.cb_size = 0U;
    return osSemaphoreNew(max_count, initial_count, &sem_attr);
}

static void xeasy_thread_run(void *arg)
{
    if (!arg) {
        eprt("Err: arg == NULL\n");
        return;
    }
    xeasy_thread_ctx_t *ctx = (xeasy_thread_ctx_t *)arg;
    if (!ctx->sem) {
        eprt("Err: ctx->sem == NULL\n");
        return;
    }
    ctx->status = XEASY_THREAD_STATUS_RUNNING;
    osSemaphoreRelease(ctx->sem);
    iprt("%s XEASY_THREAD_STATUS_RUNNING", ctx->attr.name);
    ctx->attr.func(ctx, ctx->attr.func_param);
    ctx->status = XEASY_THREAD_STATUS_RELEASE;
    iprt("%s XEASY_THREAD_STATUS_RELEASE", ctx->attr.name);
    osThreadExit();
}

xeasy_thread_ctx_t *xeasy_thread_open(xeasy_thread_attr_t *attr)
{
    if (!attr) {
        return NULL;
    }
    xeasy_thread_ctx_t *ctx;
    do {
        ctx = (xeasy_thread_ctx_t *)xmemory_malloc(sizeof(xeasy_thread_ctx_t));
        if (!ctx) {
            eprt("Err:xmemory_malloc\n");
            break;
        }
        memset(ctx, 0, sizeof(xeasy_thread_ctx_t));

        memcpy(&ctx->attr, attr, sizeof(xeasy_thread_attr_t));
        ctx->sem = semaphore_create(1, 0);
        if (!ctx->sem) {
            eprt("Err: semphore_create\n");
            break;
        }

        ctx->status = XEASY_THREAD_STATUS_NEW;
        return ctx;
    } while (0);

    if (ctx) {
        if (ctx->sem) {
            osSemaphoreDelete(ctx->sem);
            ctx->sem = NULL;
        }
        xmemory_free(ctx);
    }
    return NULL;
}

int xeasy_thread_start(xeasy_thread_ctx_t *handle)
{
    if (!handle) {
        eprt("Err:handle == NULL\n");
        return -1;
    }
    xeasy_thread_ctx_t *ctx = handle;

    osThreadAttr_t task_attr;
    memset(&task_attr, 0, sizeof(task_attr));
    task_attr.name = ctx->attr.name;
    task_attr.stack_size = ctx->attr.stack_size;
    task_attr.priority = ctx->attr.priority;
    ctx->id = osThreadNew(xeasy_thread_run, ctx, &task_attr);
    if (!ctx->id) {
        eprt("Err:osThreadNew\n");
        return -1;
    }

    if (ctx->sem) {
        osSemaphoreAcquire(ctx->sem, 60 * 1000);
    }
    return 0;
}

void xeasy_thread_stop(xeasy_thread_ctx_t *handle)
{
    if (!handle) {
        eprt("Err:handle == NULL\n");
        return;
    }
    xeasy_thread_ctx_t *ctx = handle;

    if (ctx->status == XEASY_THREAD_STATUS_RELEASE ||
        ctx->status == XEASY_THREAD_STATUS_NEW ||
        ctx->status == XEASY_THREAD_STATUS_EXIT) {
        return;
    }
    ctx->status = XEASY_THREAD_STATUS_EXIT;
    int i = 0;                                           // just for debug
    while (ctx->status != XEASY_THREAD_STATUS_RELEASE) { // wait thread release
        osDelay(10);
        i++;
        if (i >= 100 * 10) {
#if 0
            int status = xeasy_thread_get_status(ctx);
            if (status = osThreadInactive) {
                eprt("status: %d, thread is already dead, exit\n", status);
                break;
            }
            wprt("status: %d, Waiting to exit too long\n", status);
#endif
            if (ctx->attr.name[0]) {
                eprt("%s waiting to exit too long\n", ctx->attr.name);
            } else {
                eprt("Unknown thread waiting to exit too long\n");
            }
            osDelay(1000);
        }
    }
}

void xeasy_thread_close(xeasy_thread_ctx_t *handle)
{
    if (!handle) {
        eprt("Err:handle == NULL\n");
        return;
    }
    xeasy_thread_ctx_t *ctx = handle;
    xeasy_thread_stop(ctx);

    if (ctx->sem) {
        osSemaphoreDelete(ctx->sem);
        ctx->sem = NULL;
    }
    xmemory_free(ctx);
}

int xeasy_thread_is_running(xeasy_thread_ctx_t *handle)
{
    if (!handle) {
        eprt("Err:handle == NULL\n");
        return 0;
    }
    xeasy_thread_ctx_t *ctx = handle;
    if (ctx->status == XEASY_THREAD_STATUS_RUNNING) {
        return 1;
    } else {
        return 0;
    }
}

xeasy_thread_attr_t xeasy_thread_get_attr(char *name, unsigned int stack_size, xeasy_thread_func_t func, void *arg)
{
    xeasy_thread_attr_t attr;
    memset(&attr, 0, sizeof(attr));

    if (name && strlen(name) > 0) {
        strncpy(attr.name, name, sizeof(attr.name) - 1);
    }

    if (stack_size == 0) {
        attr.stack_size = 1024 * 10;
    } else {
        attr.stack_size = stack_size;
    }
    attr.priority = osPriorityNormal;
    attr.func = func;
    attr.func_param = arg;
    return attr;
}

void *xeasy_thread_get_id(xeasy_thread_ctx_t *handle)
{
    if (!handle)
        return NULL;

    xeasy_thread_ctx_t *ctx = handle;
    return ctx->id;
}

int xeasy_thread_get_status(xeasy_thread_ctx_t *handle)
{
    if (!handle)
        return -1;
    return osThreadGetState(handle->id);
}

/********************************* unit test ******************************************/
#if 1
static void xeasy_thread_unit_test_thread(void *arg1, void *arg2)
{
    if (!arg1) {
        eprt("Err:arg1 == NULL\n");
        return;
    }
    xeasy_thread_ctx_t *ctx = arg1;
    while (xeasy_thread_is_running(ctx)) {
        dprt("xeasy_thread_unit_test_thread running\n");
        osDelay(1000);
    }
}

void xeasy_thread_unit_test()
{
    iprt("==================== xeasy_thread_unit_test start ===========================\n");

    xeasy_thread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    strncpy(attr.name, "xeasy_thread_unit_test_thread", sizeof(attr.name) - 1);

    attr.stack_size = 1024 * 10;
    attr.priority = osPriorityNormal;
    attr.func = xeasy_thread_unit_test_thread;
    attr.func_param = NULL;

    xeasy_thread_ctx_t *handle = xeasy_thread_open(&attr);
    if (!handle) {
        return;
    }

    xeasy_thread_start(handle);

    osDelay(1000 * 5);

    xeasy_thread_stop(handle);
    xeasy_thread_close(handle);

    iprt("==================== xeasy_thread_unit_test over ===========================\n");
}
#endif
