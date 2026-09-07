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

#ifndef __METAL_CONDITION__H__
#error "Include metal/condition.h instead of metal/cmsis/condition.h"
#endif
#include <stdint.h>
#include "cmsis_os.h"

#ifndef __METAL_CMSIS_CONDITION_H__
#define __METAL_CMSIS_CONDITION_H__

#include <metal/log.h>
#include <metal/mutex.h>
#include <metal/utilities.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MEATAL_CONDITION_DEPTH
#define MEATAL_CONDITION_DEPTH          64
#endif

/**
 * NOTICE: With metal layer API reference:
 * - ops {`broadcast`|`signal`|`wait`} should have acquired the mutex.
 *   So that, no matter, any other mutex have been acquired, metal
 * condition will acquire it's internal mutex. Except `wait`, `wait`
 * use the mutex witch passed by `*m`.
 */

struct metal_condition {
    uint32_t                condition_waiter_count;
    osSemaphoreId_t         condition_in_cmsis_sem_id;
    metal_mutex_t           condition_mutex;
};

static inline void metal_condition_init(struct metal_condition *cv)
{
    osSemaphoreId_t sem_id = NULL;
    metal_mutex_init(&(cv->condition_mutex));
    sem_id = osSemaphoreNew(MEATAL_CONDITION_DEPTH, 0, NULL);
    if (sem_id != NULL) {
        cv->condition_in_cmsis_sem_id = sem_id;
        metal_dbg("condition init success mutex id/%p", sem_id);
    } else {
        metal_warn("condition init failed");
    }
}

static inline int metal_condition_signal(struct metal_condition *cv)
{
    osStatus_t status;

    metal_mutex_acquire(&(cv->condition_mutex));
    {
        status = osSemaphoreRelease(cv->condition_in_cmsis_sem_id);
    }
    metal_mutex_release(&(cv->condition_mutex));

    return status == osOK? 0 : 1;
}

static inline int metal_condition_broadcast(struct metal_condition *cv)
{
    osStatus_t status;

    metal_mutex_acquire(&(cv->condition_mutex));
    {
        while (cv->condition_waiter_count) {
            status = osSemaphoreRelease(cv->condition_in_cmsis_sem_id);
            if (status != osOK) {
                break;
            }
            cv->condition_waiter_count -= 1;
        }
    }
    metal_mutex_release(&(cv->condition_mutex));

    return status == osOK? 0 : 1;
}

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_CONDITION_H__ */
