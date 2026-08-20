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

#include <stdio.h>
#include <string.h>
#include "evf.h"
#include "evf_c_file_impl.h"

static void *c_file_open(const char *__filename, const char *__modes, struct evfile_impl *impl)
{
    return fopen(__filename, __modes);
}

static int c_file_close(void *__stream)
{
    return fclose(__stream);
}

static size_t c_file_read(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    return fread(__ptr, __size, __n, __stream);
}

static size_t c_file_get(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    size_t ret = 0;
    FILE *f = (FILE *)__stream;

    ret = fread(__ptr, __size, __n, __stream);

    if (feof(f) || ferror(f)) {
        ret = 0;
    }

    if (ret > 0) {
        fseek(__stream, -ret*__size, SEEK_CUR);
    }

    return ret;
}

static int c_file_seek(void *__stream, long int __off, int __whence)
{
    return fseek(__stream, __off, __whence);
}

static size_t c_file_write(const void *ptr, size_t size, size_t nmemb, void *__stream)
{
    return fwrite(ptr, size, nmemb, __stream);
}

static int c_file_eof(void *__stream)
{
    return feof((FILE *)__stream);
}

static int c_file_error(void *__stream)
{
    return ferror((FILE*)__stream);
}

static long c_file_tell(void *__stream)
{
    return ftell((FILE*)__stream);
}

evfile_impl_t evf_c_file_impl = {
    .prefix = "file:",
    .fopen = c_file_open,
    .fclose = c_file_close,
    .fseek = c_file_seek,
    .fread = c_file_read,
    .fwrite = c_file_write,
    .ffeof = c_file_eof,
    .fferror = c_file_error,
	.ftell = c_file_tell,

    .nonstd_get_data = c_file_get,
	.nonstd_get_length = NULL,
};
