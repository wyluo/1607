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

#ifndef __EVFS_H__
#define __EVFS_H__

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EVF_FILE_NUM_MAX (10)
#define EVF_FILE_NAME_LEN_MAX (128)

typedef enum evfile_state {
    EVF_ST_IDLE = 0,
    EVF_ST_INUSE,
} evfile_state_t;

typedef struct evfile_impl {
    const char *prefix;
    void *priv;
    void *(*fopen)(const char *__filename, const char *__modes, struct evfile_impl *impl);
    int (*fclose)(void *__stream);
    size_t (*fread)(void *__ptr, size_t __size, size_t __n, void *__stream);
    int (*fseek)(void *__stream, long int __off, int __whence);
    size_t (*fwrite)(const void *ptr, size_t size, size_t nmemb, void *__stream);
    long (*ftell)(void *__stream);
    int (*ffeof)(void *__stream);
    int (*fferror)(void *__stream);

    size_t (*nonstd_get_data)(void *__ptr, size_t __size, size_t __n, void *__stream);
    long (*nonstd_get_length)(void *__stream);
} evfile_impl_t;

typedef struct evfile {
    void *priv;
    long int length;
    evfile_impl_t *impl;
    unsigned int offset;
    evfile_state_t state;
    char filename[EVF_FILE_NAME_LEN_MAX];
} evfile_t;

// API
int evf_prepare(const char *__filename, void *priv);
evfile_t *evf_fopen(const char *__filename, const char *__modes);
int evf_fclose(evfile_t *__stream);
size_t evf_fread(void *__ptr, size_t __size, size_t __n, evfile_t * __stream);
int evf_fseek(evfile_t *__stream, long int __off, int __whence);
size_t evf_fwrite(const void *ptr, size_t size, size_t nmemb, evfile_t *__stream);
long evf_ftell(evfile_t *__stream);
int evf_feof(evfile_t *__stream);
int evf_ferror(evfile_t *__stream);

size_t evf_fget(void *__ptr, size_t __size, size_t __n, evfile_t * __stream);
long evf_flength(evfile_t *__stream);
unsigned int evf_foffset(evfile_t *__stream);

#ifdef __cplusplus
} // extern "C"
#endif

#endif // __EVFS_H__
