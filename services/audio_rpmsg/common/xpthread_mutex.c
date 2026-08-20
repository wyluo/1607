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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#include "cmsis_os.h"
#include "hal_trace.h"
#include "inner_debug.h"
#include "xpthread_mutex.h"

int xpthread_mutex_init(xpthread_mutex_t *mutex, const xpthread_mutexattr_t *attr)
{
    osMutexId_t id = NULL;
    if (attr == NULL) {
        id = osMutexNew(NULL);
    } else {
        if (attr->recursive) {
            const osMutexAttr_t mtx_attr = {NULL, osMutexRecursive | osMutexPrioInherit | osMutexRobust, NULL, 0};
            id = osMutexNew(&mtx_attr);
        }
    }

    if (id == NULL) {
        TRACE(0, "%s|%d||Err:osMutexNew\n", __FUNCTION__, __LINE__);
        return -1;
    }

    *mutex = id;
    return 0;
}

int xpthread_mutex_destroy(xpthread_mutex_t *mutex)
{
    void *id = *mutex;
    if (id) {
        osMutexDelete(id);
        *mutex = NULL;
    }
    return 0;
}

int xpthread_mutex_lock(xpthread_mutex_t *mutex)
{
    if (*mutex == NULL) {
        xpthread_mutex_init(mutex, NULL);
    }
    void *id = *mutex;
    CHECK_RET_RETURN(id == NULL, -1, "id == NULL");
    osMutexAcquire(id, osWaitForever);
    return 0;
}

int xpthread_mutex_trylock(xpthread_mutex_t *mutex)
{
    if (*mutex == NULL) {
        xpthread_mutex_init(mutex, NULL);
    }
    void *id = *mutex;
    CHECK_RET_RETURN(id == NULL, -1, "id == NULL");
    return osMutexAcquire(id, 1000);
}

int xpthread_mutex_unlock(xpthread_mutex_t *mutex)
{
    void *id = *mutex;
    if (id) {
        osMutexRelease(id);
    }
    return 0;
}

int xpthread_mutexattr_destroy(xpthread_mutexattr_t *attr)
{
    if (attr) {
        memset(attr, 0, sizeof(xpthread_mutexattr_t));
    }
    return 0;
}

int xpthread_mutexattr_init(xpthread_mutexattr_t *attr)
{
    if (attr) {
        memset(attr, 0, sizeof(xpthread_mutexattr_t));
        attr->is_initialized = 1;
    }
    return 0;
}

int xpthread_mutexattr_settype(xpthread_mutexattr_t *attr, int type)
{
    if (attr) {
        if (type == PTHREAD_MUTEX_RECURSIVE) {
            attr->recursive = 1;
        }
    }
    return 0;
}
