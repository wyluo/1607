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

#ifndef __FILE_LIKE_STREAM_H__
#define __FILE_LIKE_STREAM_H__

#include "cqueue.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef enum file_like_stream_event {
    FILE_LIKE_STREAM_EVT_NONE = 0,
    FILE_LIKE_STREAM_EVT_SEEK,
    FILE_LIKE_STREAM_EVT_SPACE_CHANGE,
    FILE_LIKE_STREAM_EVT_PULL,
} file_like_stream_event_t;

struct file_like_stream;
typedef struct file_like_stream_param {
    union {
        struct
        {
            unsigned int offset;
        } seek;
    } p;
    struct file_like_stream *stream;
} file_like_stream_event_param_t;

typedef int (*file_like_stream_event_callback_t)(file_like_stream_event_t event, file_like_stream_event_param_t *param);

typedef struct file_like_stream {
    int read;
    int write;
    int curr;
    long length;
    int wait_offset;
    unsigned int wait_length;
    CQueue cqueue;
    file_like_stream_event_callback_t cb;
    void *priv;
} file_like_stream_t;

int file_like_stream_open(file_like_stream_t *stream, file_like_stream_event_callback_t cb,
    unsigned char *buff, unsigned int buff_len);
int file_like_stream_write(file_like_stream_t *stream, unsigned char *buff, unsigned int buff_len, unsigned int offset);
int file_like_stream_get(file_like_stream_t *stream, unsigned char *buff, unsigned int buff_len);
int file_like_stream_seek(file_like_stream_t *stream, long int off, int whence);
int file_like_stream_flush(file_like_stream_t *stream);
int file_like_stream_close(file_like_stream_t *stream);
long file_like_stream_get_length(file_like_stream_t *stream);
int file_like_stream_set_length(file_like_stream_t *stream, long length);
const char *file_like_stream_event_2_str(file_like_stream_event_t event);

#if defined(__cplusplus)
}
#endif

#endif /* __FILE_LIKE_STREAM_H__ */