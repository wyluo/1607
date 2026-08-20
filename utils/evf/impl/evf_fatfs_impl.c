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
#if defined(EVF_FATFS)

#include <stdio.h>
#include <string.h>
#include "evf.h"
#include "evf_fatfs_impl.h"
#include "fatfs.h"

typedef enum fil_impl_state
{
	FIL_IMPL_STATE_IDLE = 0,
	FIL_IMPL_STATE_INUSE,
} fil_impl_state_t;

typedef struct fil_impl
{
	FIL file;
	fil_impl_state_t state;
	unsigned int offset;
	long length;
} fil_impl_t;


#define FIL_NUM_MAX  (2)
static fil_impl_t fils[FIL_NUM_MAX];

static long fatfs_get_length(void *__stream)
{
	FRESULT res = 0;
    FILINFO info;
	fil_impl_t *fil = (fil_impl_t *)__stream;

	if (fil != NULL) {
		return fil->length;
	}

    return 0;
}

static void *fatfs_open(const char *__filename, const char *__modes, struct evfile_impl *impl)
{
	int i = 0;
	FRESULT res = 0;
	FILINFO info;
	unsigned int mode = 0;
	fil_impl_t *fil = NULL;

	for (i = 0; i < FIL_NUM_MAX; ++i) {
		fil = &fils[i];
		if (fil->state == FIL_IMPL_STATE_IDLE)
			break;
	}

	i = strlen(__modes);
	while (i--) {
		if (__modes[i] == 'r') {
			mode |= FA_READ;
		}
		else if (__modes[i] == 'w') {
			mode |= FA_WRITE|FA_CREATE_NEW;
		}
	}

	if (fil != NULL) {
		res = f_open(&fil->file, __filename, mode);
		if (res != 0) {
			fil->state = FIL_IMPL_STATE_IDLE;
			fil = NULL;
		}
	}

	if (fil != NULL) {
		fil->offset = 0;
		fil->length = 0xffffffff;
		if (f_stat(__filename, &info) == 0)
			fil->length = info.fsize;
	}

	return fil;
}

static int fatfs_close(void *__stream)
{
	FRESULT res = -1;
	fil_impl_t *fil = (fil_impl_t *)__stream;

	if (fil != NULL) {
		res = f_close(&fil->file);
		fil->state = FIL_IMPL_STATE_IDLE;
	}

	return res;
}

static size_t fatfs_read(void *__ptr, size_t __size, size_t __n, void *__stream)
{
	FRESULT res = 0;
	size_t real_len = 0;

	fil_impl_t *fil = (fil_impl_t *)__stream;

	if (fil != NULL) {
		real_len = 0;
		res = f_read(&fil->file, __ptr, __size*__n, &real_len);
		fil->offset += real_len;
	}

	return real_len;
}

static int fatfs_seek(void *__stream, long int __off, int __whence)
{
	int ret = -1;
    int want_off = 0;
	fil_impl_t *fil = (fil_impl_t *)__stream;

	if (fil != NULL) {
		ret = 0;
		want_off = fil->offset;

		if (__whence == SEEK_CUR) {
			want_off = fil->offset + __off;
		}
		else if (__whence == SEEK_SET) {
			want_off = __off;
		}
		else {
			want_off = fil->length + __off;
		}

		fil->offset = want_off;

		f_lseek(&fil->file, fil->offset);
	}

    return ret;
}

static size_t fatfs_write(const void *ptr, size_t size, size_t nmemb, void *__stream)
{
    return 0;
}

static int fatfs_eof(void *__stream)
{
    return 0;
}

static int fatfs_error(void *__stream)
{
    return 0;
}


static size_t fatfs_get_data(void *__ptr, size_t __size, size_t __n, void *__stream)
{
	FRESULT res = 0;
    size_t ret = 0;
	fil_impl_t *fil = (fil_impl_t *)__stream;

	if (fil != NULL) {
		ret = fatfs_read(__ptr, __size, __n, __stream);

		if (ret > 0) {
			res = f_lseek(&fil->file, fil->offset - ret);
			if (res != 0) {
				ret = 0;
			}
		}
	}

    return ret;
}

evfile_impl_t evf_fatfs_impl = {
    .prefix = "fatfs:",
    .fopen = fatfs_open,
    .fclose = fatfs_close,
    .fseek = fatfs_seek,
    .fread = fatfs_read,
    .fwrite = fatfs_write,
    .ffeof = fatfs_eof,
    .fferror = fatfs_error,

    .nonstd_get_data = fatfs_get_data,
	.nonstd_get_length = fatfs_get_length,
};

#endif /* EVF_FATFS */
