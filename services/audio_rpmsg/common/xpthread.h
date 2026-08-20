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

#ifndef __XPTHREAD_H__
#define __XPTHREAD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <time.h>

typedef struct {
    char name[32];
    size_t stacksize;
    uint8_t detached;
} xpthread_attr_t;

typedef void *xpthread_t;

// typedef void* xpthread_cond_t ;

xpthread_t xpthread_self(void);
int xpthread_create(xpthread_t *id, xpthread_attr_t *attr, void *(*routine)(void *), void *param);
int xpthread_detach(xpthread_t id);
void xpthread_exit(void *id);
int xpthread_join(xpthread_t, void **);
int xpthread_cancel(xpthread_t id);

int xpthread_attr_init(xpthread_attr_t *attr);
int xpthread_attr_setstacksize(xpthread_attr_t *attr, size_t size);
int xpthread_attr_setname(xpthread_attr_t *attr, char *name);
int xpthread_attr_destroy(xpthread_attr_t *attr);

typedef int xpthread_once_t;
int xpthread_once(xpthread_once_t *onceControl, void (*initRoutine)(void));

#ifdef __cplusplus
}
#endif

#endif /* __XPTHREAD_H__ */
