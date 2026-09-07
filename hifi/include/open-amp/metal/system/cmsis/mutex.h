/***************************************************************************
 *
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
 ****************************************************************************/

#ifndef __METAL_MUTEX__H__
#error "Include metal/mutex.h instead of metal/cmsis/mutex.h"
#endif

#include "cmsis_os.h"

#ifndef __METAL_CMSIS_MUTEX_H__
#define __METAL_CMSIS_MUTEX_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <metal/assert.h>
#include <metal/log.h>

static const char mutex_name[] = "metal-mutex";

typedef struct{
    osMutexId_t cmsis_mutex_id;
} metal_mutex_t;

static inline void __metal_mutex_init(metal_mutex_t *mutex)
{
    osMutexAttr_t metal_mutex_attr =
        {
            .name      = mutex_name,
            .attr_bits = osMutexPrioInherit,
            .cb_mem    = NULL,
            .cb_size   = 0,
        };
    mutex->cmsis_mutex_id = osMutexNew(&metal_mutex_attr);

    if (mutex->cmsis_mutex_id) {
        metal_dbg("mutex init succeed id/%p", mutex->cmsis_mutex_id);
    } else {
        metal_err("mutex init failed");
    }
}

static inline void __metal_mutex_deinit(metal_mutex_t *mutex)
{
    if (mutex == NULL) {
        metal_err("mutex deinit with NULL");
        return;
    } else if (mutex->cmsis_mutex_id == NULL) {
        metal_err("mutex deinit without init");
    }

    osMutexDelete(mutex->cmsis_mutex_id);
    metal_dbg("mutex deinit succeed id/%p", mutex->cmsis_mutex_id);
    mutex->cmsis_mutex_id = NULL;
}

static inline int __metal_mutex_try_acquire(metal_mutex_t *mutex)
{
    int ret = 0;

    if (mutex == NULL) {
        metal_err("mutex try acquire with NULL");
        return ret;
    } else if (mutex->cmsis_mutex_id == NULL) {
        metal_err("mutex try acquire without init");
    }

    metal_dbg("mutex try acquire id/%p", mutex->cmsis_mutex_id);
    if (osMutexAcquire(mutex->cmsis_mutex_id, 0) == osOK) {
        ret = 1;
    }

    return ret;
}

static inline void __metal_mutex_acquire(metal_mutex_t *mutex)
{
    if (mutex == NULL) {
        metal_err("mutex acquire with NULL");
        return;
    } else if (mutex->cmsis_mutex_id == NULL) {
        metal_err("mutex acquire without init");
    }

    metal_dbg("mutex acquire id/%p", mutex->cmsis_mutex_id);
    osMutexAcquire(mutex->cmsis_mutex_id, osWaitForever);
}

static inline void __metal_mutex_release(metal_mutex_t *mutex)
{
    if (mutex == NULL) {
        metal_err("mutex release with NULL");
        return;
    } else if (mutex->cmsis_mutex_id == NULL) {
        metal_err("mutex release without init");
    }

    metal_dbg("mutex release id/%p", mutex->cmsis_mutex_id);
    osMutexRelease(mutex->cmsis_mutex_id);
}

static inline int __metal_mutex_is_acquired(metal_mutex_t *mutex)
{
    return (uint32_t)osMutexGetOwner(mutex->cmsis_mutex_id);
}

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_MUTEX__H__ */
