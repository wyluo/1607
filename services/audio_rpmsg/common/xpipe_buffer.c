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

#include <stdlib.h>
#include <string.h>
#include "xpipe_buffer.h"
#include "cmsis_os.h"
#include "cqueue.h"
#include "xmemory.h"
#include "inner_debug.h"

typedef struct {
    CQueue queue;
    uint8_t *xpipe_buffer;
    int is_external_buffer;
    int size;
    osMutexId_t mutex_id;
} xpipe_buffer_ctx_t;

static void xpipe_buffer_lock(xpipe_buffer_ctx_t *xpipe_buffer_ctx)
{
    if (!xpipe_buffer_ctx)
        return;
    if (xpipe_buffer_ctx->mutex_id) {
        osMutexAcquire(xpipe_buffer_ctx->mutex_id, osWaitForever);
    }
}

static void xpipe_buffer_unlock(xpipe_buffer_ctx_t *xpipe_buffer_ctx)
{
    if (!xpipe_buffer_ctx)
        return;
    if (xpipe_buffer_ctx->mutex_id) {
        osMutexRelease(xpipe_buffer_ctx->mutex_id);
    }
}

void *xpipe_buffer_open(int size)
{
    return xpipe_buffer_open2(size, NULL);
}

void *xpipe_buffer_open2(int size, uint8_t *external_buffer)
{
    if (!size) {
        return NULL;
    }
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = NULL;
    do {
        xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)xmemory_malloc(sizeof(xpipe_buffer_ctx_t));
        if (!xpipe_buffer_ctx) {
            eprt("Err: xmemory_malloc xpipe_buffer_ctx\n");
            break;
        }
        memset(xpipe_buffer_ctx, 0, sizeof(xpipe_buffer_ctx_t));

        if (external_buffer) {
            xpipe_buffer_ctx->xpipe_buffer = external_buffer;
            xpipe_buffer_ctx->is_external_buffer = 1;
        } else {
            xpipe_buffer_ctx->xpipe_buffer = (uint8_t *)xmemory_malloc(size);
            if (!xpipe_buffer_ctx->xpipe_buffer) {
                eprt("Err: xmemory_malloc %d failed\n", xpipe_buffer_ctx->size);
                break;
            }
        }
        xpipe_buffer_ctx->size = size;
        memset(xpipe_buffer_ctx->xpipe_buffer, 0, xpipe_buffer_ctx->size);
        InitCQueue(&xpipe_buffer_ctx->queue, xpipe_buffer_ctx->size, (CQItemType *)xpipe_buffer_ctx->xpipe_buffer);

        xpipe_buffer_ctx->mutex_id = osMutexNew(NULL);
        if (!xpipe_buffer_ctx->mutex_id) {
            eprt("Err: xmemory_malloc xpipe_buffer_ctx->mutex_id\n");
            break;
        }

        return xpipe_buffer_ctx;
    } while (0);

    xpipe_buffer_close(xpipe_buffer_ctx);
    eprt("xpipe_buffer_open\n");
    return NULL;
}

void xpipe_buffer_close(void *handle)
{
    if (!handle)
        return;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;

    if (xpipe_buffer_ctx) {
        if (xpipe_buffer_ctx->is_external_buffer == 0 && xpipe_buffer_ctx->xpipe_buffer) {
            xmemory_free(xpipe_buffer_ctx->xpipe_buffer);
            xpipe_buffer_ctx->xpipe_buffer = NULL;
            xpipe_buffer_ctx->size = 0;
        }
        if (xpipe_buffer_ctx->mutex_id) {
            osMutexDelete(xpipe_buffer_ctx->mutex_id);
            xpipe_buffer_ctx->mutex_id = NULL;
        }
        xmemory_free(xpipe_buffer_ctx);
    }
    iprt("end");
}

int xpipe_buffer_write_writable(void *handle, unsigned char *buff, unsigned int len, int *writed)
{
    if (!handle)
        return -1;
    if (!buff)
        return -1;

    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    *writed = 0;

    xpipe_buffer_lock(xpipe_buffer_ctx);
    int want = len;
    int available = AvailableOfCQueue(&xpipe_buffer_ctx->queue);
    if (available == 0) {
        xpipe_buffer_unlock(xpipe_buffer_ctx);
        return 0;
    }
    if (want > available) {
        want = available;
    }

    int ret = EnCQueue(&xpipe_buffer_ctx->queue, (CQItemType *)buff, want);
    xpipe_buffer_unlock(xpipe_buffer_ctx);

    if (ret < 0) {
        return -1;
    }
    *writed = want;
    return 0;
}

int xpipe_buffer_write(void *handle, unsigned char *buff, unsigned int len)
{
    if (!handle)
        return -1;
    if (!buff)
        return -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;

    xpipe_buffer_lock(xpipe_buffer_ctx);
    int ret = EnCQueue(&xpipe_buffer_ctx->queue, (CQItemType *)buff, len);
    xpipe_buffer_unlock(xpipe_buffer_ctx);

    return ret;
}

int xpipe_buffer_write_sync(void *handle, unsigned char *buff, unsigned int len, int timeout_ms)
{
    if (!handle)
        return -1;
    if (!buff)
        return -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    int ret = -1;

    while (1) {
        xpipe_buffer_lock(xpipe_buffer_ctx);
        int available = AvailableOfCQueue(&xpipe_buffer_ctx->queue);
        if (available >= len) {
            ret = EnCQueue(&xpipe_buffer_ctx->queue, (CQItemType *)buff, len);
            xpipe_buffer_unlock(xpipe_buffer_ctx);
            break;
        }
        xpipe_buffer_unlock(xpipe_buffer_ctx);
        osDelay(1);
    }
    return ret;
}

int xpipe_buffer_read_readable(void *handle, unsigned char *buff, unsigned int len, int *readed)
{
    if (!handle)
        return -1;
    if (!buff)
        return -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    int ret = -1;
    *readed = 0;

    xpipe_buffer_lock(xpipe_buffer_ctx);

    int want = len;
    int filled = LengthOfCQueue(&xpipe_buffer_ctx->queue);
    if (filled == 0) {
        xpipe_buffer_unlock(xpipe_buffer_ctx);
        return 0;
    }
    if (want > filled) {
        want = filled;
    }
    // dprt("want %d", want);

    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    CQueue *ptrQueue = &xpipe_buffer_ctx->queue;
    PeekCQueue(ptrQueue, want, &e1, &len1, &e2, &len2);
    if (buff == NULL) {
        DeCQueue(ptrQueue, 0, len1 + len2);
    }
    if (want == (len1 + len2)) {
        memcpy(buff, e1, len1);
        memcpy(buff + len1, e2, len2);
        DeCQueue(ptrQueue, 0, want);
        ret = 0;
    } else {
        memset(buff, 0x00, want);
    }

    xpipe_buffer_unlock(xpipe_buffer_ctx);

    if (ret < 0) {
        return -1;
    }
    *readed = want;
    return 0;
}

int xpipe_buffer_read(void *handle, unsigned char *buff, unsigned int len)
{
    if (!handle)
        return -1;

    int ret = -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    xpipe_buffer_lock(xpipe_buffer_ctx);

    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    CQueue *ptrQueue = &xpipe_buffer_ctx->queue;

    PeekCQueue(ptrQueue, len, &e1, &len1, &e2, &len2);
    // dprt("%s|%d||len %d len1 %d len2 %d\n", __FUNCTION__, __LINE__, len, len1, len2);
    if (buff == NULL) {
        DeCQueue(ptrQueue, 0, len1 + len2);
    }

    if (len == (len1 + len2)) {
        memcpy(buff, e1, len1);
        memcpy(buff + len1, e2, len2);
        DeCQueue(ptrQueue, 0, len);
        ret = 0;
    } else {
        memset(buff, 0x00, len);
    }

    xpipe_buffer_unlock(xpipe_buffer_ctx);

    return ret;
}

int xpipe_buffer_peek(void *handle, unsigned char *buff, unsigned int len)
{
    if (!handle || !buff)
        return -1;

    int ret = -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    xpipe_buffer_lock(xpipe_buffer_ctx);

    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    CQueue *ptrQueue = &xpipe_buffer_ctx->queue;

    PeekCQueue(ptrQueue, len, &e1, &len1, &e2, &len2);
    if (len == (len1 + len2)) {
        memcpy(buff, e1, len1);
        memcpy(buff + len1, e2, len2);
        ret = 0;
    } else {
        memset(buff, 0x00, len);
    }

    xpipe_buffer_unlock(xpipe_buffer_ctx);
    return ret;
}

int xpipe_buffer_drop(void *handle, unsigned int len)
{
    if (!handle)
        return -1;

    int ret = -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;
    xpipe_buffer_lock(xpipe_buffer_ctx);

    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    CQueue *ptrQueue = &xpipe_buffer_ctx->queue;

    PeekCQueue(ptrQueue, len, &e1, &len1, &e2, &len2);

    if (len == (len1 + len2)) {
        DeCQueue(ptrQueue, 0, len);
        ret = 0;
    }
    xpipe_buffer_unlock(xpipe_buffer_ctx);

    return ret;
}

void xpipe_buffer_reset(void *handle)
{
    if (!handle)
        return;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;

    xpipe_buffer_lock(xpipe_buffer_ctx);
    ResetCQueue(&xpipe_buffer_ctx->queue);
    if (xpipe_buffer_ctx->xpipe_buffer) {
        memset(xpipe_buffer_ctx->xpipe_buffer, 0, xpipe_buffer_ctx->size);
    }
    xpipe_buffer_unlock(xpipe_buffer_ctx);
}

int xpipe_buffer_available_length(void *handle)
{
    if (!handle)
        return -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;

    xpipe_buffer_lock(xpipe_buffer_ctx);
    int ret = AvailableOfCQueue(&xpipe_buffer_ctx->queue);
    xpipe_buffer_unlock(xpipe_buffer_ctx);
    return ret;
}

int xpipe_buffer_filled_length(void *handle)
{
    if (!handle)
        return -1;
    xpipe_buffer_ctx_t *xpipe_buffer_ctx = (xpipe_buffer_ctx_t *)handle;

    xpipe_buffer_lock(xpipe_buffer_ctx);
    int ret = LengthOfCQueue(&xpipe_buffer_ctx->queue);
    xpipe_buffer_unlock(xpipe_buffer_ctx);
    return ret;
}
