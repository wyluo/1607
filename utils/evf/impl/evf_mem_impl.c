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
#include <stdlib.h>

#include "evf.h"
#include "evf_mem_impl.h"

typedef enum mem_impl_state
{
	IMPL_STATE_IDLE = 0,
	IMPL_STATE_INUSE,
} mem_impl_state_t;

typedef struct mem_impl
{
	long length;
    unsigned char *buff;
	unsigned int offset;
	mem_impl_state_t state;
} mem_impl_t;

#define MEM_NUM_MAX  (2)
static mem_impl_t mems[MEM_NUM_MAX];

static void *mem_open(const char *__filename, const char *__modes, struct evfile_impl *impl)
{
    int i = 0, len = 0;
	mem_impl_t *mem = NULL;

	for (i = 0; i < MEM_NUM_MAX; ++i) {
		mem = &mems[i];
		if (mem->state == IMPL_STATE_IDLE)
			break;
	}

    if (mem != NULL) {
        mem->length = 0;
        mem->buff   = NULL;
        len = strlen(__filename);
        for (i = 0; i < len; ++i) {
            if (__filename[i] == '-') {
                if (mem->buff == NULL) {
                    mem->buff = (unsigned char *)strtol(__filename+i+1, NULL, 16);
                }
                else if (mem->length == 0) {
                    mem->length = strtol(__filename+i+1, NULL, 16);
                }
            }
        }

        mem->offset = 0;
        mem->state  = IMPL_STATE_INUSE;
    }

    return mem;
}

static int mem_close(void *__stream)
{
    mem_impl_t *mem = (mem_impl_t *)__stream;
    mem->state = IMPL_STATE_IDLE;

    return 0;
}

static size_t mem_get(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    int len = 0;
    mem_impl_t *mem = (mem_impl_t *)__stream;

    if (__size == 0 || __n == 0)
        return 0;

    len = (__size*__n)>(mem->length-mem->offset)?(mem->length-mem->offset):(__size*__n);

    // if less than __size*__n, we should return a proper __n to caller
    len = (len/__size)*__size;

    memcpy(__ptr, mem->buff+mem->offset, len);

    return len/__size;
}

static size_t mem_read(void *__ptr, size_t __size, size_t __n, void *__stream)
{
    size_t n = 0;
    mem_impl_t *mem = (mem_impl_t *)__stream;

    n = mem_get(__ptr, __size, __n, __stream);
    mem->offset += n*__size;

    return n;
}

static int mem_seek(void *__stream, long int __off, int __whence)
{
    mem_impl_t *mem = (mem_impl_t *)__stream;

    if (__whence == SEEK_CUR) {
        mem->offset += __off;
    }
    else if (__whence == SEEK_SET) {
        mem->offset = __off;
    }
    else if (__whence == SEEK_END) {
    	mem->offset = mem->length + __off;
    }

    return 0;
}

static size_t mem_write(const void *ptr, size_t size, size_t nmemb, void *__stream)
{
    return 0;
}

static int mem_eof(void *__stream)
{
    mem_impl_t *mem = (mem_impl_t *)__stream;
    return (mem->offset == mem->length);
}

static int mem_error(void *__stream)
{
    return 0;
}

static long mem_tell(void *__stream)
{
    mem_impl_t *mem = (mem_impl_t *)__stream;

    return mem->offset;
}

static long mem_get_length(void *__stream)
{
	mem_impl_t *mem = (mem_impl_t *)__stream;

	if (mem != NULL) {
		return mem->length;
	}

    return 0;
}

evfile_impl_t evf_mem_impl = {
    .priv = NULL,
    .prefix = "mem:",
    .fopen = mem_open,
    .fclose = mem_close,
    .fseek = mem_seek,
    .fread = mem_read,
    .fwrite = mem_write,
    .ffeof = mem_eof,
    .fferror = mem_error,
	.ftell = mem_tell,

    .nonstd_get_data = mem_get,
	.nonstd_get_length = mem_get_length,
};
