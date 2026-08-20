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
#if defined(EVF_FATFS)
#include "evf_fatfs_impl.h"
#endif
#if defined(EVF_ETRANS)
#include "evf_etrans_impl.h"
#endif
#if defined(EVF_FILE_LIKE_STREAM_IMPL)
#include "evf_file_like_stream_impl.h"
#endif
#include "evf_c_file_impl.h"
#include "evf_mem_impl.h"

static evfile_impl_t *impls[] = {
#if defined(EVF_FATFS)
	&evf_fatfs_impl,
#endif
#if defined(EVF_ETRANS)
    &evf_etrans_impl,
#endif
#if defined(EVF_FILE_LIKE_STREAM_IMPL)
    &evf_file_like_stream_impl,
#endif
    &evf_c_file_impl,
    &evf_mem_impl,
};

static evfile_t files[EVF_FILE_NUM_MAX] = {0};

int evf_prepare(const char *__filename, void *priv)
{
    int i = 0, filename_len = 0, prefix_len = 0;
    static evfile_impl_t *impl = NULL;

    filename_len = strlen(__filename);

    if (filename_len <= 0)
        goto __ret;

    // find matched prefix
    for (i = 0; i < sizeof(impls)/sizeof(evfile_impl_t *); ++i) {
        prefix_len = strlen(impls[i]->prefix);
        if ( (prefix_len <= 0) || (filename_len <= prefix_len) )
            continue;

        if ( (strncmp(__filename, impls[i]->prefix, prefix_len)) == 0 ) {
            impl = impls[i];
            break;
        }
    }

    if (impl) {
        impl->priv = priv;
        return 0;
    }

__ret:
    return -1;
}

evfile_t *evf_fopen(const char *__filename, const char *__modes)
{
    evfile_t *f = NULL;
    const char *filename_ptr = NULL;
    int i = 0, filename_len = 0, prefix_len = 0;

    for (i = 0; i < EVF_FILE_NUM_MAX; ++i) {
        f = &files[i];
        if (f->state == EVF_ST_IDLE) {
            break;
        }
    }

    filename_len = strlen(__filename);

    if ( (f == NULL) || (filename_len <= 0) )
        goto __ret;

    // find matched prefix
    for (i = 0; i < sizeof(impls)/sizeof(evfile_impl_t *); ++i) {
        prefix_len = strlen(impls[i]->prefix);
        if ( (prefix_len <= 0) || (filename_len <= prefix_len) )
            continue;

        if ( (strncmp(__filename, impls[i]->prefix, prefix_len)) == 0 ) {
            f->impl = impls[i];
            f->state = EVF_ST_INUSE;
            break;
        }
    }

    if (f->impl != NULL) {
        filename_ptr = __filename + prefix_len;
        f->priv = f->impl->fopen(filename_ptr, __modes, f->impl);
    }

    if (f->priv == NULL) {
        f->state = EVF_ST_IDLE;
        f = NULL;
    }

    if (f != NULL) {
        f->offset = 0;
        f->length = 0xffffffff;
        if (f->impl->nonstd_get_length != NULL) {
        	f->length = f->impl->nonstd_get_length(f->priv);
        }
        else if (f->impl->fseek != NULL && f->impl->ftell != NULL) {
        	f->impl->fseek(f->priv, 0L, SEEK_END);
        	f->length = f->impl->ftell(f->priv);
        	f->impl->fseek(f->priv, 0L, SEEK_SET);
        }
        memset(f->filename, 0, EVF_FILE_NAME_LEN_MAX);
        memcpy(f->filename, __filename, filename_len>(EVF_FILE_NAME_LEN_MAX-1)?(EVF_FILE_NAME_LEN_MAX-1):filename_len);
    }

__ret:
    return f;
}

int evf_fclose(evfile_t *__stream)
{
    int ret = 0;
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->fclose == NULL) )
        return -1;

    ret = __stream->impl->fclose(__stream->priv);
    __stream->state = EVF_ST_IDLE;

    return ret;
}

size_t evf_fread(void *__ptr, size_t __size, size_t __n, evfile_t * __stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->fread == NULL) )
        return -1;

    __stream->offset += __size*__n;
    return __stream->impl->fread(__ptr, __size, __n, __stream->priv);
}

int evf_fseek(evfile_t *__stream, long int __off, int __whence)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->fseek == NULL) )
        return -1;

    if (__whence == SEEK_CUR) {
        __stream->offset += __off;
    }
    else if (__whence == SEEK_SET) {
        __stream->offset = __off;
    }
    else if (__whence == SEEK_END) {
    	__stream->offset = __stream->length + __off;
    }

    return __stream->impl->fseek(__stream->priv, __off, __whence);
}

size_t evf_fwrite(const void *ptr, size_t size, size_t nmemb, evfile_t *__stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->fwrite == NULL) )
        return -1;

    return __stream->impl->fwrite(ptr, size, nmemb, __stream->priv);
}

int evf_feof(evfile_t *__stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->ffeof == NULL) )
        return -1;

    return __stream->impl->ffeof(__stream->priv);
}

int evf_ferror(evfile_t *__stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->fferror == NULL) )
        return -1;

    return __stream->impl->fferror(__stream->priv);
}

long evf_ftell(evfile_t *__stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->ftell == NULL) )
        return -1;

    return __stream->impl->ftell(__stream->priv);
}


size_t evf_fget(void *__ptr, size_t __size, size_t __n, evfile_t * __stream)
{
    if ( (__stream == NULL) || (__stream->impl == NULL) || (__stream->impl->nonstd_get_data == NULL) )
        return 0;

    return __stream->impl->nonstd_get_data(__ptr, __size, __n, __stream->priv);
}

long evf_flength(evfile_t * __stream)
{
    if (__stream == NULL)
        return 0;

    if (__stream->length != 0xffffffff)
    	return __stream->length;

    if ( (__stream->impl == NULL) || (__stream->impl->nonstd_get_length == NULL) )
        return 0;


    return __stream->impl->nonstd_get_length(__stream->priv);
}

unsigned int evf_foffset(evfile_t *__stream)
{
    if (__stream == NULL)
        return 0;

    return __stream->offset;
}