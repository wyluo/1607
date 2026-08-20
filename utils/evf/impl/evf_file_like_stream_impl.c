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
#if defined(EVF_FILE_LIKE_STREAM_IMPL)

#include <stdio.h>
#include <string.h>
#include "evf.h"
#include "evf_file_like_stream_impl.h"

#include "file_like_stream.h"

static void *file_like_stream_impl_open(const char *__filename, const char *__modes, struct evfile_impl *impl)
{
    return (impl->priv);
}

static int file_like_stream_impl_close(void *__stream)
{
    return 0;
}

static size_t file_like_stream_impl_get_data(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    file_like_stream_t *stream = (file_like_stream_t *)__stream;

    if (stream != NULL) {
        return file_like_stream_get(stream, __ptr, __size*__n);
    }

    return 0;
}

static size_t file_like_stream_impl_read(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    size_t ret = 0;
    file_like_stream_t *stream = (file_like_stream_t *)__stream;

    if (stream != NULL) {
        ret = file_like_stream_get(stream, __ptr, __size*__n);
        if (ret > 0) {
            file_like_stream_seek(stream, ret, SEEK_CUR);
        }
    }

    return ret;
}

static int file_like_stream_impl_seek(void *__stream, long int __off, int __whence)
{
    file_like_stream_t *stream = (file_like_stream_t *)__stream;

    if (stream != NULL) {
        return file_like_stream_seek(stream, __off, __whence);
    }

    return -1;
}

static long file_like_stream_impl_get_length(void *__stream)
{
    file_like_stream_t *stream = (file_like_stream_t *)__stream;

    if (stream != NULL) {
        return file_like_stream_get_length(stream);
    }

    return -1;
}

static int file_like_stream_impl_eof(void *__stream)
{
    file_like_stream_t *stream = (file_like_stream_t *)__stream;

    if (stream != NULL) {
        if (stream->curr == stream->length && stream->length != 0)
            return 1;
    }

    return 0;
}

static int file_like_stream_impl_error(void *__stream)
{
    return 0;
}

evfile_impl_t evf_file_like_stream_impl = {
    .prefix = "evfls:",
    .fopen = file_like_stream_impl_open,
    .fclose = file_like_stream_impl_close,
    .fseek = file_like_stream_impl_seek,
    .fread = file_like_stream_impl_read,
    .fwrite = NULL,
    .ffeof = file_like_stream_impl_eof,
    .fferror = file_like_stream_impl_error,
	.ftell = NULL,

    .nonstd_get_data = file_like_stream_impl_get_data,
	.nonstd_get_length = file_like_stream_impl_get_length,
};

#endif /* EVF_FILE_LIKE_STREAM_IMPL */
