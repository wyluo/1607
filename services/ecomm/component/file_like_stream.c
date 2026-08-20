/***************************************************************************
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
#if defined(COMM_SLAVE)

#include <stdio.h>
#include <string.h>

#include "cmsis_os.h"
#include "eplatform_log.h"

#include "file_like_stream.h"

#define FILE_LIKE_STREAM_WAIT_TIMEOUT_MS (0xfffffff)

#define CASE_ENUM(e) case e: return "["#e"]";

osSemaphoreDef(file_like_stream_wait_signal);
osSemaphoreId file_like_stream_wait_signal;

osMutexDef(file_like_stream_lock_mutex);
osMutexId file_like_stream_lock_mutex;

static int file_like_stream_signal_wait(file_like_stream_t *stream, unsigned int timeout_ms)
{
    osSemaphoreWait(file_like_stream_wait_signal, timeout_ms);
    return 0;
}

static int file_like_stream_signal_kick(file_like_stream_t *stream)
{
    osSemaphoreRelease(file_like_stream_wait_signal);
    return 0;
}

static int file_like_stream_signal_init(file_like_stream_t *stream)
{
    file_like_stream_wait_signal = osSemaphoreCreate(osSemaphore(file_like_stream_wait_signal), 1);
    return 0;
}

static int file_like_stream_lock(file_like_stream_t *stream)
{
    osMutexWait(file_like_stream_lock_mutex, osWaitForever);
    return 0;
}

static int file_like_stream_unlock(file_like_stream_t *stream)
{
    osMutexRelease(file_like_stream_lock_mutex);
    return 0;
}

static int file_like_stream_lock_init(file_like_stream_t *stream)
{
    file_like_stream_lock_mutex = osMutexCreate(osMutex(file_like_stream_lock_mutex));
    return 0;
}

int file_like_stream_open(file_like_stream_t *stream, file_like_stream_event_callback_t cb,
    unsigned char *buff, unsigned int buff_len)
{
    stream->cb     = cb;
    stream->read   = 0;
    stream->write  = 0;
    stream->curr   = 0;
    stream->length = 0;
    stream->wait_length = 0xffffffff;
    InitCQueue(&stream->cqueue, buff_len, buff);
    file_like_stream_signal_init(stream);
    file_like_stream_lock_init(stream);

    return 0;
}

int file_like_stream_write(file_like_stream_t *stream, unsigned char *buff, unsigned int buff_len, unsigned int offset)
{
    int len = 0;
    int ret = 0;

    eplatform_logd("stream_write:data offset=%d,stream->write=%d", offset, stream->write);
    eplatform_logv("0x%02x,0x%02x,0x%02x,0x%02x", buff[0], buff[1], buff[2], buff[3]);
    eplatform_logv("0x%02x,0x%02x,0x%02x,0x%02x", buff[4], buff[5], buff[6], buff[7]);

    file_like_stream_lock(stream);
    //if (offset > 7419) {
    //    eplatform_logw("stream_write:warning,data offset=%d,drop!!!", offset);
    //    ret = -1;
    //    goto __ret;
    //}

    if (offset != stream->write) {
        eplatform_logw("stream_write:warning,data offset=%d,stream->write=%d", offset, stream->write);
        ret = -1;
        goto __ret;
    }

    ret = EnCQueue(&stream->cqueue, buff, buff_len);

    if (ret != 0) {
        eplatform_logd("file_like_stream_write:warning,enqueue failed,len=%d", buff_len);
        ret = -2;
    }

    if (ret == 0)
        stream->write += buff_len;

    len = LengthOfCQueue(&stream->cqueue);

    if (len >= stream->wait_length) {
        eplatform_logd("like_stream_write:kick,len=%d,wait_len=%d", len, stream->wait_length);
        file_like_stream_signal_kick(stream);
    }
    else {
        eplatform_logv("stream_write:now_len=%d,wait_len=%d,write=%d", len, stream->wait_length, stream->write);
    }

__ret:
    file_like_stream_unlock(stream);
    return ret;
}

int file_like_stream_get(file_like_stream_t *stream, unsigned char *buff, unsigned int buff_len)
{
    unsigned int remain_len = 0;
    int ret = 0, min = 0, retry = 0;
    file_like_stream_event_param_t param;

    file_like_stream_lock(stream);
__try:
    remain_len = stream->length-stream->curr;
    min = buff_len<remain_len?buff_len:remain_len;

    eplatform_logd("file_like_stream_get:want_len=%d,min_get=%d,real_have=%d,retry=%d",
        buff_len, min, LengthOfCQueue(&stream->cqueue), retry);

    if (min > 0) {
        uint8_t *e1 = NULL, *e2 = NULL;
	    unsigned int len1 = 0, len2 = 0;
        ret = PeekCQueue(&stream->cqueue, min, &e1, &len1, &e2, &len2);

        if (ret == 0) {
            memcpy(buff, e1, len1);
            if (len2 > 0) {
                memcpy(buff+len1, e2, len2);
            }
        }
        else {
            stream->wait_length = min;
        }

        if (ret != 0) {
            file_like_stream_unlock(stream);
            param.stream = stream;
            stream->cb(FILE_LIKE_STREAM_EVT_PULL, &param);
            file_like_stream_signal_wait(stream, FILE_LIKE_STREAM_WAIT_TIMEOUT_MS);
            file_like_stream_lock(stream);
            ++retry;
            if (retry <= 3) {
                goto __try;
            }
            else {
                min = 0;
            }
        }
        stream->wait_length = 0xffffffff;
    }

    file_like_stream_unlock(stream);

    eplatform_logd("file_like_stream_get:ret=%d,retry=%d,final_get=%d", ret, retry, min);
    //eplatform_assert(min==buff_len, "file_like_stream_get:error,not enough data, want=%d, have=%d", buff_len, min);
    if (min < buff_len) {
        eplatform_logw("file_like_stream_get:warning,not enough data, want=%d, got=%d", buff_len, min);
    }
    eplatform_logv("0x%02x,0x%02x,0x%02x,0x%02x", buff[0], buff[1], buff[2], buff[3]);
    eplatform_logv("0x%02x,0x%02x,0x%02x,0x%02x", buff[4], buff[5], buff[6], buff[7]);

    return min;
}

int file_like_stream_seek(file_like_stream_t *stream, long int off, int whence)
{
    int want_off = 0;
    file_like_stream_event_param_t param;

    file_like_stream_lock(stream);
    if (whence == SEEK_CUR) {
        want_off = stream->curr + off;
    }
    else if (whence == SEEK_END) {
        want_off = stream->length + off;
    }
    else if (whence == SEEK_SET) {
        want_off = off;
    }

    if (want_off > stream->length)
        want_off = stream->length;
    else if (want_off < 0)
        want_off = 0;

    eplatform_logd("stream_seek:read=%d,write=%d,whence=%d", stream->read, stream->write, whence);
    eplatform_logd("stream_seek:length=%ld,curr=%d,off=%ld,want_off=%d", stream->length, stream->curr, off, want_off);

    stream->curr = want_off;

    // range is good
    if ( (want_off >= stream->read) && (want_off <= stream->write) ) {
        int ret = 0;
        int diff = want_off - stream->read;
        ret = DeCQueue(&stream->cqueue, NULL, diff);
        if (ret == 0) {
            stream->read += diff;
        }
        eplatform_logv("stream_seek:diff=%d,after op len=%d", diff, LengthOfCQueue(&stream->cqueue));
        file_like_stream_unlock(stream);
        param.stream = stream;
        stream->cb(FILE_LIKE_STREAM_EVT_SPACE_CHANGE, &param);
        goto _ret;
    }

    file_like_stream_flush(stream);

    stream->read  = stream->curr;
    stream->write = stream->curr;
    eplatform_logv("stream_seek:after flush,queue_len=%d", LengthOfCQueue(&stream->cqueue));
    file_like_stream_unlock(stream);

    param.stream = stream;
    param.p.seek.offset = stream->curr;
    stream->cb(FILE_LIKE_STREAM_EVT_SEEK, &param);
_ret:

    return 0;
}

int file_like_stream_flush(file_like_stream_t *stream)
{
    file_like_stream_lock(stream);
    stream->read   = 0;
    stream->write  = 0;
    ResetCQueue(&stream->cqueue);
    file_like_stream_unlock(stream);

    return 0;
}

int file_like_stream_close(file_like_stream_t *stream)
{
    return 0;
}

long file_like_stream_get_length(file_like_stream_t *stream)
{
	return stream->length;
}

int file_like_stream_set_length(file_like_stream_t *stream, long length)
{
    file_like_stream_lock(stream);
	stream->length = length;
    file_like_stream_unlock(stream);
	return 0;
}

const char *file_like_stream_event_2_str(file_like_stream_event_t event)
{
    switch (event) {
        CASE_ENUM(FILE_LIKE_STREAM_EVT_NONE)
        CASE_ENUM(FILE_LIKE_STREAM_EVT_SEEK)
        CASE_ENUM(FILE_LIKE_STREAM_EVT_SPACE_CHANGE)
        CASE_ENUM(FILE_LIKE_STREAM_EVT_PULL)
    }

    return "[]";
}

#endif /* BT_WATCH_CTRL */
