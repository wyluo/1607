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
#if defined(BT_WATCH_CTRL)

#include <stdio.h>
#include <string.h>
#include "evf.h"
#include "evf_etrans_impl.h"

#include "etrans_file_like_stream.h"
#include "etrans_eplayer_ctrl.h"

static void *etrans_open(const char *__filename, const char *__modes, struct evfile_impl *impl)
{
    return etrans_eplayer_ctrl_find_stream(__filename);
}

static int etrans_close(void *__stream)
{
    return 0;
}

static size_t etrans_get_data(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    etrans_file_like_stream_t *stream = (etrans_file_like_stream_t *)__stream;

    if (stream != NULL) {
        return etrans_file_like_stream_get(stream, __ptr, __size*__n);
    }

    return 0;
}

static size_t etrans_read(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    size_t ret = 0;
    etrans_file_like_stream_t *stream = (etrans_file_like_stream_t *)__stream;

    if (stream != NULL) {
        ret = etrans_file_like_stream_get(stream, __ptr, __size*__n);
        if (ret > 0) {
            etrans_file_like_stream_seek(stream, ret, SEEK_CUR);
        }
    }

    return ret;
}

static int etrans_seek(void *__stream, long int __off, int __whence)
{
    etrans_file_like_stream_t *stream = (etrans_file_like_stream_t *)__stream;

    if (stream != NULL) {
        return etrans_file_like_stream_seek(stream, __off, __whence);
    }

    return -1;
}

static long etrans_get_length(void *__stream)
{
    etrans_file_like_stream_t *stream = (etrans_file_like_stream_t *)__stream;

    if (stream != NULL) {
        return etrans_file_like_stream_get_length(stream);
    }

    return -1;
}

static int etrans_eof(void *__stream)
{
    etrans_file_like_stream_t *stream = (etrans_file_like_stream_t *)__stream;

    if (stream != NULL) {
        if (stream->curr == stream->length && stream->length != 0)
            return 1;
    }

    return 0;
}

static int etrans_error(void *__stream)
{
    return 0;
}

evfile_impl_t evf_etrans_impl = {
    .prefix = "etrans:",
    .fopen = etrans_open,
    .fclose = etrans_close,
    .fseek = etrans_seek,
    .fread = etrans_read,
    .fwrite = NULL,
    .ffeof = etrans_eof,
    .fferror = etrans_error,
	.ftell = NULL,

    .nonstd_get_data = etrans_get_data,
	.nonstd_get_length = etrans_get_length,
};

#endif /* BT_WATCH_CTRL */
