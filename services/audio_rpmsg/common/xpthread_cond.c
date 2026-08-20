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

#include "cmsis_os2.h"
#include "hal_trace.h"
#include "inner_debug.h"
#include "xpthread_mutex.h"
#include "xpthread_cond.h"

#define ENOERR 0
#define BROADCAST_EVENT 1
#define COND_COUNTER_STEP 0x0004U
#define COND_FLAGS_MASK 0x0003U
#define COND_COUNTER_MASK (~COND_FLAGS_MASK)

#define OS_SYS_NS_PER_SECOND 1000000000
#define LOSCFG_BASE_CORE_TICK_PER_SECOND (1000UL)

#define LOS_ERRNO_EVENT_READ_TIMEOUT LOS_ERRNO_OS_ERROR(LOS_MOD_EVENT, 0x01)

static uint32_t OsTimeSpec2Tick(const struct ctimespec *tp)
{
    uint64_t tick, ns;

    ns = (uint64_t)tp->tv_sec * OS_SYS_NS_PER_SECOND + tp->tv_nsec;
    /* Round up for ticks */
    tick = (ns * LOSCFG_BASE_CORE_TICK_PER_SECOND + (OS_SYS_NS_PER_SECOND - 1)) / OS_SYS_NS_PER_SECOND;
    if (tick > osWaitForever) {
        tick = osWaitForever;
    }
    return (uint32_t)tick;
}

static int ValidTimeSpec(const struct ctimespec *tp)
{
    /* Fail a NULL pointer */
    if (tp == NULL) {
        return 0;
    }
    /* Fail illegal nanosecond values */
    if ((tp->tv_nsec < 0) || (tp->tv_nsec >= OS_SYS_NS_PER_SECOND) || (tp->tv_sec < 0)) {
        return 0;
    }
    return 1;
}

static void PthreadCountSub(xpthread_cond_t *cond)
{
    xpthread_mutex_lock(&cond->mutex);
    if (cond->count > 0) {
        cond->count--;
    }
    xpthread_mutex_unlock(&cond->mutex);
}

static int ProcessReturnVal(xpthread_cond_t *cond, int val)
{
    int ret;
    switch (val) {
    /* 0: event does not occur */
    case 0:
    case BROADCAST_EVENT:
        ret = ENOERR;
        break;
    default:
        PthreadCountSub(cond);
        ret = -1;
        break;
    }
    return ret;
}

int xpthread_cond_init(xpthread_cond_t *cond, const xpthread_condattr_t *attr)
{
    if (cond == NULL) {
        return -1;
    }
    cond->event = osEventFlagsNew(NULL);
    xpthread_mutex_init(&cond->mutex, NULL);
    cond->value = 0;

    xpthread_mutex_lock(&cond->mutex);
    cond->count = 0;
    xpthread_mutex_unlock(&cond->mutex);

    return 0;
}

int xpthread_cond_destroy(xpthread_cond_t *cond)
{
    CHECK_RET_RETURN(!cond, -1, "!cond");
    if (cond->event) {
        osEventFlagsDelete(cond->event);
    }
    xpthread_mutex_destroy(&cond->mutex);
    return 0;
}

int xpthread_cond_wait(xpthread_cond_t *cond, xpthread_mutex_t *mutex)
{

    CHECK_RET_RETURN(!cond, -1, "!cond");
    CHECK_RET_RETURN(!mutex, -1, "!mutex");

    int ret;
    xpthread_mutex_lock(&cond->mutex);
    cond->count++;
    xpthread_mutex_unlock(&cond->mutex);

    if (xpthread_mutex_unlock(mutex) != 0) {
        TRACE(0, "%s: %d failed\n", __FUNCTION__, __LINE__);
    }
    ret = osEventFlagsWait(cond->event, 0x0f, 0, osWaitForever);
    if (xpthread_mutex_lock(mutex) != 0) {
        TRACE(0, "%s: %d failed\n", __FUNCTION__, __LINE__);
    }

    switch (ret) {
    /* 0: event does not occur */
    case 0:
    case BROADCAST_EVENT:
        ret = 0;
        break;
    default:
        PthreadCountSub(cond);
        ret = -1;
        break;
    }
    return ret;
}

int xpthread_cond_timedwait(xpthread_cond_t *cond, xpthread_mutex_t *mutex, struct ctimespec *absTime)
{
    uint32_t absTicks;
    int ret;
    CHECK_RET_RETURN((cond == NULL) || (mutex == NULL) || (absTime == NULL), -1,
                     "(cond == NULL) || (mutex == NULL) || (absTime == NULL)");

    xpthread_mutex_lock(&cond->mutex);
    cond->count++;
    xpthread_mutex_unlock(&cond->mutex);

    if ((absTime->tv_sec == 0) && (absTime->tv_nsec == 0)) {
        return 0;
    }
    if (!ValidTimeSpec(absTime)) {
        return -1;
    }
    absTicks = OsTimeSpec2Tick(absTime);
    if (xpthread_mutex_unlock(mutex) != ENOERR) {
        TRACE(0, "%s: %d failed\n", __FUNCTION__, __LINE__);
    }
    ret = osEventFlagsWait(cond->event, 0x0f, 0, absTicks);
    if (xpthread_mutex_lock(mutex) != ENOERR) {
        TRACE(0, "%s: %d failed\n", __FUNCTION__, __LINE__);
    }

    ret = ProcessReturnVal(cond, ret);
    return ret;
}

int xpthread_cond_broadcast(xpthread_cond_t *cond)
{
    CHECK_RET_RETURN(!cond, -1, "!cond");
#if 0
    xpthread_mutex_lock(&cond->mutex);
    if (cond->count > 0) {
        cond->count = 0;
        xpthread_mutex_unlock(&cond->mutex);
        osEventFlagsSet(cond->event, BROADCAST_EVENT);
        return ret;
    }
    xpthread_mutex_unlock(&cond->mutex);
#else
    while (1) {
        xpthread_mutex_lock(&cond->mutex);
        uint32_t count = cond->count;
        xpthread_mutex_unlock(&cond->mutex);
        if (count > 0) {
            xpthread_cond_signal(cond);
        } else {
            break;
        }
    }
#endif
    return 0;
}

int xpthread_cond_signal(xpthread_cond_t *cond)
{
    int ret = ENOERR;
    CHECK_RET_RETURN(!cond, -1, "!cond");
    xpthread_mutex_lock(&cond->mutex);
    if (cond->count > 0) {
        cond->count--;
        xpthread_mutex_unlock(&cond->mutex);
        // This should modify to once.
        osEventFlagsSet(cond->event, BROADCAST_EVENT);
        return ret;
    }
    xpthread_mutex_unlock(&cond->mutex);
    return 0;
}
