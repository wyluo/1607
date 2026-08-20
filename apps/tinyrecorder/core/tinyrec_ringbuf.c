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
#include <string.h>
#include "tinyrec_ringbuf.h"
#include "tinyrec_mm.h"
#include "tinyrec_errno.h"

int tinyrec_ringbuf_init(struct TINYREC_RINGBUF_T *rb, uint32_t size)
{
    if (rb == NULL || size == 0) {
        return TINYREC_ERR_INVALID_ARG;
    }

    memset(rb, 0, sizeof(*rb));

    rb->buffer = tinyrec_heap_alloc(size);
    if (rb->buffer == NULL) {
        return TINYREC_ERR_NO_MEMORY;
    }

    rb->lock = osMutexNew(NULL);
    if (rb->lock == NULL) {
        tinyrec_heap_free(rb->buffer);
        rb->buffer = NULL;
        return TINYREC_ERR_INTERNAL;
    }

    rb->size = size;
    return TINYREC_OK;
}

int tinyrec_ringbuf_deinit(struct TINYREC_RINGBUF_T *rb)
{
    if (rb == NULL) {
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexDelete(rb->lock);
    tinyrec_heap_free(rb->buffer);
    rb->buffer = NULL;
    memset(rb, 0, sizeof(*rb));

    return TINYREC_OK;
}

int tinyrec_ringbuf_write(struct TINYREC_RINGBUF_T *rb, const uint8_t *data, uint32_t len)
{
    uint32_t free_len;
    uint32_t tail_len;

    if (rb == NULL || data == NULL) {
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexAcquire(rb->lock, osWaitForever);

    free_len = rb->size - rb->used;
    if (len > free_len) {
        osMutexRelease(rb->lock);
        return TINYREC_ERR_FULL;
    }

    tail_len = rb->size - rb->write_pos;
    if (len <= tail_len) {
        memcpy(rb->buffer + rb->write_pos, data, len);
    } else {
        memcpy(rb->buffer + rb->write_pos, data, tail_len);
        memcpy(rb->buffer, data + tail_len, len - tail_len);
    }

    rb->write_pos = (rb->write_pos + len) % rb->size;
    rb->used += len;

    osMutexRelease(rb->lock);
    return TINYREC_OK;
}

int tinyrec_ringbuf_fill_zero(struct TINYREC_RINGBUF_T *rb, uint32_t len)
{
    uint32_t free_len;
    uint32_t tail_len;

    if (rb == NULL) {
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexAcquire(rb->lock, osWaitForever);

    free_len = rb->size - rb->used;
    if (len > free_len) {
        osMutexRelease(rb->lock);
        return TINYREC_ERR_FULL;
    }

    tail_len = rb->size - rb->write_pos;
    if (len <= tail_len) {
        memset(rb->buffer + rb->write_pos, 0, len);
    } else {
        memset(rb->buffer + rb->write_pos, 0, tail_len);
        memset(rb->buffer, 0, len - tail_len);
    }

    rb->write_pos = (rb->write_pos + len) % rb->size;
    rb->used += len;

    osMutexRelease(rb->lock);
    return TINYREC_OK;
}

int tinyrec_ringbuf_read(struct TINYREC_RINGBUF_T *rb, uint8_t *data, uint32_t len)
{
    uint32_t tail_len;

    if (rb == NULL || data == NULL || len == 0) {
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexAcquire(rb->lock, osWaitForever);

    if (len > rb->used) {
        osMutexRelease(rb->lock);
        return TINYREC_ERR_EMPTY;
    }

    tail_len = rb->size - rb->read_pos;
    if (len <= tail_len) {
        memcpy(data, rb->buffer + rb->read_pos, len);
    } else {
        memcpy(data, rb->buffer + rb->read_pos, tail_len);
        memcpy(data + tail_len, rb->buffer, len - tail_len);
    }

    rb->read_pos = (rb->read_pos + len) % rb->size;
    rb->used -= len;

    osMutexRelease(rb->lock);
    return TINYREC_OK;
}

uint32_t tinyrec_ringbuf_data_len(struct TINYREC_RINGBUF_T *rb)
{
    uint32_t used = 0;

    if (rb == NULL) {
        return 0;
    }

    osMutexAcquire(rb->lock, osWaitForever);
    used = rb->used;
    osMutexRelease(rb->lock);

    return used;
}

uint32_t tinyrec_ringbuf_free_len(struct TINYREC_RINGBUF_T *rb)
{
    uint32_t free_len = 0;

    if (rb == NULL) {
        return 0;
    }

    osMutexAcquire(rb->lock, osWaitForever);
    free_len = rb->size - rb->used;
    osMutexRelease(rb->lock);

    return free_len;
}