/**************************************[*************************************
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

#include "eaudio_defines.h"
#include "eaudio_buffer.h"
#include "eaudio.h"
#include "cqueue.h"

#include "cmsis_os2.h"

#define BUFFER_WRITE_TIMEOUT_MS    (5000)

static void buffer_lock_init(eaudio_buffer_t *buf)
{
    buf->lock = osMutexNew(NULL);
}

static void buffer_lock_deinit(eaudio_buffer_t *buf)
{
    osMutexDelete(buf->lock);
}

static void buffer_lock(eaudio_buffer_t *buf)
{
    if (buf && buf->lock)
        osMutexAcquire(buf->lock, osWaitForever);
}

static void buffer_unlock(eaudio_buffer_t *buf)
{
    if (buf && buf->lock)
        osMutexRelease(buf->lock);
}

static void buffer_signal_read_init(eaudio_buffer_t *buf)
{
    buf->signal_read = osSemaphoreNew(100, 0, NULL);
}

static void buffer_signal_read_deinit(eaudio_buffer_t *buf)
{
    osSemaphoreDelete(buf->signal_read);
}

static void buffer_signal_read_wait(eaudio_buffer_t *buf, int timeout)
{
    if (buf && buf->signal_read) {
        //EAUDIO_LOGD("signal_read_wait start:timeout=%d", timeout);
        osSemaphoreAcquire(buf->signal_read, timeout);
        //EAUDIO_LOGD("signal_read_wait done");
    }
}

static void buffer_signal_read_set(eaudio_buffer_t *buf)
{
    if (buf && buf->signal_read) {
        //EAUDIO_LOGD("signal_read_release");
        osSemaphoreRelease(buf->signal_read);
    }
}

static void buffer_signal_write_init(eaudio_buffer_t *buf)
{
    buf->signal_write = osSemaphoreNew(100, 0, NULL);
}

static void buffer_signal_write_deinit(eaudio_buffer_t *buf)
{
    osSemaphoreDelete(buf->signal_write);
}

static void buffer_signal_write_wait(eaudio_buffer_t *buf, int timeout)
{
    if (buf && buf->signal_write) {
        //EAUDIO_LOGD("signal_write_wait start:timeout=%d", timeout);
        osSemaphoreAcquire(buf->signal_write, timeout);
        //EAUDIO_LOGD("signal_write_wait done");
    }
}

static void buffer_signal_write_set(eaudio_buffer_t *buf)
{
    if (buf && buf->signal_write) {
        //EAUDIO_LOGD("signal_write_release");
        osSemaphoreRelease(buf->signal_write);
    }
}

int eaudio_buffer_init(eaudio_buffer_t *buf)
{
    buffer_lock_init(buf);
    buffer_signal_read_init(buf);
    buffer_signal_write_init(buf);
    InitCQueue(&buf->queue, buf->buff_len, buf->buff);
    buf->read_wait_len = 0;
    buf->write_wait_len = 0;

    return 0;
}

int eaudio_buffer_deinit(eaudio_buffer_t *buf)
{
    buffer_lock_deinit(buf);
    buffer_signal_read_deinit(buf);
    buffer_signal_write_deinit(buf);

    return 0;
}

int eaudio_buffer_length(eaudio_buffer_t *buf)
{
    int len = 0;
    buffer_lock(buf);
    len = LengthOfCQueue(&buf->queue);
    buffer_unlock(buf);

    return len;
}

int eaudio_buffer_space(eaudio_buffer_t *buf)
{
    int len = 0;
    buffer_lock(buf);
    len = AvailableOfCQueue(&buf->queue);
    buffer_unlock(buf);

    return len;
}

int eaudio_buffer_write(eaudio_buffer_t *buf, unsigned char *buff, unsigned int buff_len, unsigned int timeout_ms)
{
    int wait_space = 0;
    int offset = 0, len = 0;
    unsigned int start_ms = 0;
    unsigned char *__buff = NULL;

    (void)start_ms;

__try:
    wait_space = 0;
    buf->write_wait_len = 0;
    buffer_lock(buf);
    len = AvailableOfCQueue(&buf->queue);
    if (len > 0) {
        // this time enqueue length
        len = (buff_len-offset)<len?(buff_len-offset):len;
        if (buff != NULL)
            __buff = buff+offset;
        else
            __buff = NULL;

        EnCQueue(&buf->queue, __buff, len);

        offset += len;

        // check total data len, if more than reader wait length, wakeup reader
        len = LengthOfCQueue(&buf->queue);
        //EAUDIO_LOGD("eaudio_buffer_write:data_len=%d,read_wait_len=%d", len, buf->read_wait_len);
        if (buf->read_wait_len > 0) {
            buffer_signal_read_set(buf);
        }
    }

    if (offset < buff_len) {
        wait_space = 1;
        buf->write_wait_len = buff_len-offset;
    }
    buffer_unlock(buf);

    //EAUDIO_LOGD("eaudio_buffer_write:wait_space=%d,write_wait_len=%d", wait_space, buf->write_wait_len);
    //EAUDIO_LOGD("eaudio_buffer_write:offset=%d,buff_len=%d", offset, buff_len);

    if (wait_space) {
        buffer_signal_write_wait(buf, BUFFER_WRITE_TIMEOUT_MS);
        goto __try;
    }

    if (offset < buff_len) {
        EAUDIO_LOGD("eaudio_buffer_write:warning,write buff fail, len=%d, writen=%d", buff_len, offset);
        EAUDIO_LOGD("eaudio_buffer_write:warning,lost=%d", buff_len-offset);
    }

    return 0;
}

int eaudio_buffer_get_read_ptr(eaudio_buffer_t *buf, unsigned char **ptr, unsigned int *nowrap_len, unsigned int *total_len)
{
    int len = 1;
    unsigned int len1 = 0, len2 = 0;
    unsigned char *e1 = NULL, *e2 = NULL;

    buffer_lock(buf);
    len  = LengthOfCQueue(&buf->queue);
    if (len > 0) {
        PeekCQueue(&buf->queue, len, &e1, &len1, &e2, &len2);
    }
    buffer_unlock(buf);

    if (ptr != NULL)        *ptr        = e1;
    if (nowrap_len != NULL) *nowrap_len = len1;
    if (total_len != NULL)  *total_len  = len;

    return 0;
}

int eaudio_buffer_get_read_info(eaudio_buffer_t *buf, unsigned char **base_ptr, unsigned int *length, unsigned int *offset)
{
    int len = 1;
    unsigned int size = 0, off = 0;
    unsigned int len1 = 0, len2 = 0;
    unsigned char *e1 = NULL, *e2 = NULL, *ptr = NULL;

    buffer_lock(buf);
    len  = LengthOfCQueue(&buf->queue);
    size = buf->buff_len;
    ptr  = buf->buff;
    if (len > 0) {
        PeekCQueue(&buf->queue, len, &e1, &len1, &e2, &len2);
        off  = (e1-buf->buff);
    }
    buffer_unlock(buf);

    if (base_ptr != NULL)   *base_ptr   = ptr;
    if (length != NULL)     *length     = size;
    if (offset != NULL)     *offset     = off;

    return 0;
}

int eaudio_buffer_read(eaudio_buffer_t *buf, unsigned char *buff, unsigned int buff_len, unsigned int timeout_ms)
{
    int len = 0, retry = 2;
    unsigned char *__buff = NULL;
    int offset = 0, wait_data = 0;

__try:
    buffer_lock(buf);
    wait_data = 0;
    buf->read_wait_len = 0;
    len = LengthOfCQueue(&buf->queue);
    if (len > 0) {
        len = (buff_len-offset)<len?(buff_len-offset):len;
        if (buff != NULL)
            __buff = buff+offset;
        else
            __buff = NULL;
        DeCQueue(&buf->queue, __buff, len);
        offset += len;

        // check total space len, if more than writer wait length, wakeup writer
        len = AvailableOfCQueue(&buf->queue);
        // EAUDIO_LOGD("eaudio_buffer_read:space=%d,write_wait_len=%d", len, buf->write_wait_len);
        if (buf->write_wait_len > 0) {
            buffer_signal_write_set(buf);
        }
    }
    if (offset < buff_len) {
        wait_data = 1;
        buf->read_wait_len = buff_len-offset;
    }
    buffer_unlock(buf);

    //EAUDIO_LOGD("eaudio_buffer_read:wait_data=%d,read_wait_len=%d", wait_data, buf->read_wait_len);
    //EAUDIO_LOGD("eaudio_buffer_read:offset=%d,buff_len=%d", wait_data, buff_len);

    if (wait_data) {
        buffer_signal_read_wait(buf, 2);
        if (retry > 0) {
            retry--;
            goto __try;
        }
    }

    if (offset < buff_len) {
        EAUDIO_LOGD("eaudio_buffer_read:warning,read buff failed,want len=%d,read=%d", buff_len, offset);
    }

    return 0;
}