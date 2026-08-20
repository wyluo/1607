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

#ifndef __XTHREAD_H__
#define __XTHREAD_H__

#ifdef STD_PTHREAD_API
#include <pthread.h>

#define PTHREAD_T                                   pthread_t
#define PTHREAD_MUTEX_T                             pthread_mutex_t
#define PTHREAD_COND_T                              pthread_cond_t
#define PTHREAD_ATTR_T                              pthread_attr_t

#define PTHREAD_ATTR_INIT(attr)                     pthread_attr_init(attr)
#define PTHREAD_ATTR_DESTROY(attr)                  pthread_attr_destroy(attr)
#define PTHREAD_ATTR_SETSTACKSIZE(attr, size)       pthread_attr_setstacksize(attr, size)
#define PTHREAD_ATTR_SETNAME(attr, name)
#define PTHREAD_CREATE(pid, attr, func, arg)        pthread_create(pid, attr, func, arg)
#define PTHREAD_JOIN(pid, var)                      pthread_join(pid, var)
#define PTHREAD_SELF()                              pthread_self()

#define PTHREAD_MUTEX_INIT(mutex, attr)             pthread_mutex_init(mutex, attr)
#define PTHREAD_MUTEX_LOCK(mutex)                   pthread_mutex_lock(mutex)
#define PTHREAD_MUTEX_TRYLOCK(mutex)                pthread_mutex_trylock(mutex)
#define PTHREAD_MUTEX_UNLOCK(mutex)                 pthread_mutex_unlock(mutex)
#define PTHREAD_MUTEX_DESTROY(mutex)                pthread_mutex_destroy(mutex)

#define PTHREAD_COND_INIT(cond, var)                pthread_cond_init(cond, NULL)
#define PTHREAD_COND_SIGNAL(handle)                 pthread_cond_signal(cond)
#define PTHREAD_COND_BROADCAST(handle)              pthread_cond_broadcast(cond)
#define PTHREAD_COND_DESTROY(handle)                pthread_cond_destroy(cond)
#define PTHREAD_COND_WAIT(cond, mutex)              pthread_cond_wait(cond, mutex)
#define PTHREAD_COND_TIMEDWAIT(cond, mutex, time)   pthread_cond_timedwait(cond, mutex, time)
#else
#include "xpthread.h"
#include "xpthread_mutex.h"
#include "xpthread_cond.h"
#define PTHREAD_T                                   xpthread_t
#define PTHREAD_MUTEX_T                             xpthread_mutex_t
#define PTHREAD_COND_T                              xpthread_cond_t
#define PTHREAD_ATTR_T                              xpthread_attr_t

#define PTHREAD_ATTR_INIT(attr)                     xpthread_attr_init(attr)
#define PTHREAD_ATTR_DESTROY(attr)                  xpthread_attr_destroy(attr)
#define PTHREAD_ATTR_SETSTACKSIZE(attr, size)       xpthread_attr_setstacksize(attr, size)
#define PTHREAD_ATTR_SETNAME(attr, name)            xpthread_attr_setname(attr, name)
#define PTHREAD_CREATE(pid, attr, func, arg)        xpthread_create(pid, attr, func, arg)
#define PTHREAD_JOIN(pid, var)                      xpthread_join(pid, var)
#define PTHREAD_SELF()                              xpthread_self()

#define PTHREAD_MUTEX_INIT(mutex, attr)             xpthread_mutex_init(mutex, attr)
#define PTHREAD_MUTEX_LOCK(mutex)                   xpthread_mutex_lock(mutex)
#define PTHREAD_MUTEX_TRYLOCK(mutex)                xpthread_mutex_trylock(mutex)
#define PTHREAD_MUTEX_UNLOCK(mutex)                 xpthread_mutex_unlock(mutex)
#define PTHREAD_MUTEX_DESTROY(mutex)                xpthread_mutex_destroy(mutex)

#define PTHREAD_COND_INIT(cond, var)                xpthread_cond_init(cond, NULL)
#define PTHREAD_COND_SIGNAL(handle)                 xpthread_cond_signal(cond)
#define PTHREAD_COND_BROADCAST(handle)              xpthread_cond_broadcast(cond)
#define PTHREAD_COND_DESTROY(handle)                xpthread_cond_destroy(cond)
#define PTHREAD_COND_WAIT(cond, mutex)              xpthread_cond_wait(cond, mutex)
#define PTHREAD_COND_TIMEDWAIT(cond, mutex, time)   xpthread_cond_timedwait(cond, mutex, time)
#endif

#endif // __XTHREAD_H__
