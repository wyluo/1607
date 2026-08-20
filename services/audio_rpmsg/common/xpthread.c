/*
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
* Date: 2024-01-19
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "cmsis_os.h"
#include "hal_trace.h"
#include "cmsis_os2.h"
#include "inner_debug.h"
#include "xpthread.h"
#include "xmemory.h"

#ifndef PTHREAD_STACK_SIZE_MIN
#define PTHREAD_STACK_SIZE_MIN (4 * 1024)
#endif

#define TASK_NAME_MAX_LEN (32)

typedef enum {
    CPTHREAD_STATUS_NEW = 0,
    CPTHREAD_STATUS_RUNNING,
    CPTHREAD_STATUS_RELEASE
} xpthread_status_t;

typedef void *(*xpthread_func_t)(void *user_data);

typedef struct {
    void *id;
    void *sem;
    xpthread_status_t status;

    xpthread_func_t func;
    void *func_param;

    uint8_t detached;
    size_t stack_size;
    char name[33];
} xpthread_pri_ctx_t;

static osSemaphoreId_t semaphore_create(uint32_t max_count, uint32_t initial_count)
{
    osSemaphoreAttr_t sem_attr;
    sem_attr.name = NULL;
    sem_attr.attr_bits = 0U;
    sem_attr.cb_mem = NULL;
    sem_attr.cb_size = 0U;
    return osSemaphoreNew(max_count, initial_count, &sem_attr);
}

static void release_resource(xpthread_pri_ctx_t *ctx)
{
    if (ctx) {
        if (ctx->sem) {
            osSemaphoreDelete(ctx->sem);
            ctx->sem = NULL;
        }
        xmemory_free(ctx);
    }
}

static void work_thread_run(void *arg)
{
    if (!arg) {
        eprt("Err: arg == NULL\n");
        return;
    }
    xpthread_pri_ctx_t *ctx = (xpthread_pri_ctx_t *)arg;
    if (!ctx->sem) {
        eprt("Err: ctx->sem == NULL\n");
        return;
    }
    ctx->status = CPTHREAD_STATUS_RUNNING;
    osSemaphoreRelease(ctx->sem);
    iprt("%s CPTHREAD_STATUS_RUNNING", ctx->name);
    if (ctx->func) {
        ctx->func(ctx->func_param);
    }
    ctx->status = CPTHREAD_STATUS_RELEASE;
    iprt("%s CPTHREAD_STATUS_RELEASE", ctx->name);

    if (ctx->detached) {
        release_resource(ctx);
    } // 分离线程，自动释放资源

    osThreadExit();
}

static void xpthread_get_attr(xpthread_pri_ctx_t *ctx, osThreadAttr_t *task_attr)
{
    CHECK_RET_RETURN_NULL(!ctx, "!ctx");
    CHECK_RET_RETURN_NULL(!task_attr, "!in");
    memset(task_attr, 0, sizeof(osThreadAttr_t));
    task_attr->name = "xpthread";
    task_attr->stack_size = 64 * 1024; // default 64k
    task_attr->priority = osPriorityNormal;

    if (ctx->stack_size > 0) {
        task_attr->stack_size = ctx->stack_size;
    }
    if (ctx->name[0] && strlen(ctx->name) > 0) {
        task_attr->name = ctx->name;
    }
}

int xpthread_create(xpthread_t *id, xpthread_attr_t *attr, void *(*routine)(void *), void *param)
{
    xpthread_pri_ctx_t *ctx = NULL;
    do {
        ctx = (xpthread_pri_ctx_t *)xmemory_malloc(sizeof(xpthread_pri_ctx_t));
        CHECK_RET_BREAK(!ctx, "xmemory_malloc");
        memset(ctx, 0, sizeof(xpthread_pri_ctx_t));

        ctx->detached = 0;
        ctx->func = routine;
        ctx->func_param = param;

        if (attr) {
            if (attr->stacksize > 0) {
                ctx->stack_size = attr->stacksize;
            }
            if (attr->name[0] && strlen(attr->name) > 0) {
                strncpy(ctx->name, attr->name, sizeof(ctx->name));
            }
            if (attr->detached) {
                ctx->detached = 1;
            }
        }

        ctx->sem = semaphore_create(1, 0);
        CHECK_RET_BREAK(!ctx->sem, "semaphore_create");
        ctx->status = CPTHREAD_STATUS_NEW;

        osThreadAttr_t task_attr;
        xpthread_get_attr(ctx, &task_attr);
        ctx->id = osThreadNew(work_thread_run, ctx, &task_attr);
        CHECK_RET_BREAK(!ctx->id, "osThreadNew, %s %u", task_attr.name, task_attr.stack_size);

        if (ctx->sem) {
            osSemaphoreAcquire(ctx->sem, 60 * 1000);
        } // 等待线程启动完毕

        *id = ctx;
        return 0;
    } while (0);

    release_resource(ctx);
    ctx = NULL;
    return -1;
}

int xpthread_detach(xpthread_t id)
{
    if (!id) {
        TRACE(0, "Err:!id");
        return -1;
    }
    xpthread_pri_ctx_t *ctx = id;
    ctx->detached = 1;
    return 0;
}

xpthread_t xpthread_self(void)
{
    osThreadId_t id = osThreadGetId();
    return id;
}

int xpthread_join(xpthread_t id, void **param)
{
    CHECK_RET_RETURN(!id, -1, "handle == NULL");
    xpthread_pri_ctx_t *ctx = id;
    while (ctx->status != CPTHREAD_STATUS_RELEASE) {
        osDelay(10);
    }                         // wait thread release
    if (ctx->detached == 0) { // 如果不是分离线程，释放资源
        release_resource(ctx);
        ctx = NULL;
    }
    return 0;
}

int xpthread_cancel(xpthread_t id)
{
    osThreadTerminate(id);
    return 0;
}
void xpthread_exit(void *id) { osThreadExit(); }

int xpthread_attr_init(xpthread_attr_t *attr)
{
    if (attr) {
        memset(attr, 0, sizeof(xpthread_attr_t));
        attr->stacksize = PTHREAD_STACK_SIZE_MIN;
    }
    return 0;
}

int xpthread_attr_destroy(xpthread_attr_t *attr)
{
    (void)attr;
    return 0;
}

int xpthread_attr_setstacksize(xpthread_attr_t *attr, size_t size)
{
    CHECK_RET_RETURN((!attr || (size < PTHREAD_STACK_SIZE_MIN)), -1, "set stack size error");
    attr->stacksize = size;
    return 0;
}

int xpthread_attr_setname(xpthread_attr_t *attr, char *name)
{
    int len = TASK_NAME_MAX_LEN;

    if (!attr) {
        return -1;
    }
    if (!name || strlen(name) <= 0) {
        return -1;
    }

    len = (len > strlen(name)) ? strlen(name) : len - 1;
    memcpy(attr->name, name, len);
    attr->name[len] = 0;
    return 0;
}

int xpthread_once(xpthread_once_t *onceControl, void (*initRoutine)(void))
{
    xpthread_once_t old;
    if ((onceControl == NULL) || (initRoutine == NULL)) {
        return -1;
    }
    old = *onceControl;
    *onceControl = 1;

    if (!old) {
        initRoutine();
    }
    return 0;
}

#ifdef PTHREAD_UNIT_TEST
// ============================================================================================
// =================================== unit test ==============================================
// ============================================================================================

static void *test_base_thread(void *arg)
{
    int *count = (int *)arg;
    dprt("count:%d", *count);
    osDelay(1000);
    *count = *count + 1;
    dprt("count == %d", *count);
    return NULL;
}

static int test_base()
{
    dprt(" ");
    xpthread_t id;
    int count = 10;
    int ret = xpthread_create(&id, NULL, test_base_thread, &count);
    CHECK_RET_RETURN(ret < 0, -1, "xpthread_create");
    xpthread_join(id, NULL);
    CHECK_RET_RETURN(count != 11, -1, "err");
    dprt("success");
    return 0;
}

static int test_attr()
{
    dprt(" ");
    xpthread_t id;
    int count = 10;
    xpthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    attr.name = "test_detach";
    int ret = xpthread_create(&id, &attr, test_base_thread, &count);
    CHECK_RET_RETURN(ret < 0, -1, "xpthread_create");
    xpthread_join(id, NULL);
    CHECK_RET_RETURN(count != 11, -1, "err");
    dprt("success");
    return 0;
}

static int test_attr_detach()
{
    dprt(" ");
    xpthread_t id;
    int count = 10;
    xpthread_attr_t attr;
    attr.name = "test_detach";
    attr.detached = 1;
    int ret = xpthread_create(&id, &attr, test_base_thread, &count);
    CHECK_RET_RETURN(ret < 0, -1, "xpthread_create");
    osDelay(2000);
    CHECK_RET_RETURN(count != 11, -1, "err");
    dprt("success");
    return 0;
}

static int test_api_detach()
{
    dprt(" ");
    xpthread_t id;
    int count = 10;
    xpthread_attr_t attr;
    attr.name = "test_detach";
    attr.detached = 0;
    int ret = xpthread_create(&id, &attr, test_base_thread, &count);
    CHECK_RET_RETURN(ret < 0, -1, "xpthread_create");
    xpthread_detach(id);
    osDelay(2000);
    CHECK_RET_RETURN(count != 11, -1, "err");
    dprt("success");
    return 0;
}

int cmsis_pthread_test()
{
    int ret;
    do {
        ret = test_base();
        CHECK_RET_BREAK(ret < 0, "test_base");
        ret = test_attr();
        CHECK_RET_BREAK(ret < 0, "test_attr");
        ret = test_attr_detach();
        CHECK_RET_BREAK(ret < 0, "test_attr_detach");
        ret = test_api_detach();
        CHECK_RET_BREAK(ret < 0, "test_api_detach");
        dprt("success");
        return 0;
    } while (0);
    eprt("failed");
    return -1;
}
#endif

#ifndef KERNEL_LITEOS_M
size_t __attribute__((weak)) memcpy_s(void *dst, size_t dstMax, const void *src, size_t srcMax)
{
    memcpy(dst, src, srcMax);
    return 0;
}

size_t __attribute__((weak)) memset_s(dst0, dstMax, c0, srcMax)

    void *dst0;
size_t dstMax;
int c0;
size_t srcMax;
{
    memset(dst0, c0, srcMax);
    return 0;
}
#endif
