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

#ifndef __XPTHREAD_COND_H__
#define __XPTHREAD_COND_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <time.h>

struct ctimespec {
    time_t tv_sec; /* seconds */
    long tv_nsec;  /* and nanoseconds */
};

typedef struct {
    int is_initialized;
    // clock_t  clock;             /* specifiy clock for timeouts */
} xpthread_condattr_t;

typedef struct {
    volatile int count;     /**< The number of tasks blocked by condition */
    void *event;            /**< Event object*/
    xpthread_mutex_t mutex; /**< Mutex locker for condition variable protection */
    volatile int value;     /**< Condition variable state value*/
} xpthread_cond_t;

int xpthread_cond_init(xpthread_cond_t *, const xpthread_condattr_t *);
int xpthread_cond_destroy(xpthread_cond_t *);
int xpthread_cond_wait(xpthread_cond_t *, xpthread_mutex_t *);
int xpthread_cond_timedwait(xpthread_cond_t *, xpthread_mutex_t *, struct ctimespec *);
int xpthread_cond_broadcast(xpthread_cond_t *);
int xpthread_cond_signal(xpthread_cond_t *);

#ifdef __cplusplus
}
#endif

#endif //__XPTHREAD_COND_H__
