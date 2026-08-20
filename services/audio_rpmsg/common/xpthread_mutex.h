/*
* Copyright 2015-2024 BES.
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
* Date: 2024-01-19
*/

#ifndef __XPTHREAD_MUTEX_H__
#define __XPTHREAD_MUTEX_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

#ifndef PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_RECURSIVE     (1)
#endif

typedef struct {
  int   is_initialized;
  int   recursive;
} xpthread_mutexattr_t;

typedef void* xpthread_mutex_t;

int xpthread_mutex_init(xpthread_mutex_t *mutex, const xpthread_mutexattr_t *attr);
int xpthread_mutex_destroy(xpthread_mutex_t *mutex);
int xpthread_mutex_lock(xpthread_mutex_t *mutex);
int xpthread_mutex_trylock(xpthread_mutex_t *mutex);
int xpthread_mutex_unlock(xpthread_mutex_t *mutex);

int xpthread_mutexattr_destroy(xpthread_mutexattr_t *attr);
int xpthread_mutexattr_init(xpthread_mutexattr_t *attr);
int xpthread_mutexattr_settype(xpthread_mutexattr_t *attr, int type);

#ifdef __cplusplus
}
#endif

#endif //__XPTHREAD_MUTEX_H__
