/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include "hal_cmu.h"
#include "hal_trace.h"
#if defined(RTOS) || defined(__NuttX__)
#define BECO_INIT_USE_OS
#include "cmsis_os.h"
#endif

int set_beco_coprocessor(int enable);

static uint32_t g_beco_ref_count[2] = {0};

#ifdef BECO_INIT_USE_OS
static const osMutexAttr_t BECO_MutexAttr = {
    .name = "BECO_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t g_beco_mutex_id = NULL;
static uint32_t g_beco_mutex_initializing = 0;

static int beco_lock_init(void)
{
    osMutexId_t new_mutex_id;
    uint32_t lock;

    for (;;) {
        lock = int_lock();
        if (g_beco_mutex_id != NULL) {
            int_unlock(lock);
            return 0;
        }
        if (g_beco_mutex_initializing == 0) {
            g_beco_mutex_initializing = 1;
            int_unlock(lock);
            break;
        }
        int_unlock(lock);

        osDelay(1);
    }

    new_mutex_id = osMutexNew(&BECO_MutexAttr);
    if (new_mutex_id == NULL) {
        lock = int_lock();
        g_beco_mutex_initializing = 0;
        int_unlock(lock);
        ASSERT(new_mutex_id, "[%s]:mutex init error", __func__);
        return -1;
    }

    lock = int_lock();
    g_beco_mutex_id = new_mutex_id;
    g_beco_mutex_initializing = 0;
    int_unlock(lock);

    return 0;
}

static inline int beco_lock(void)
{
    return (osMutexAcquire(g_beco_mutex_id, osWaitForever) == osOK) ? 0 : -1;
}

static inline int beco_unlock(void)
{
    return (osMutexRelease(g_beco_mutex_id) == osOK) ? 0 : -1;
}
#endif

int beco_init(void)
{
    int cp_core = (get_cpu_id() == 1);
    uint32_t lock;

#ifdef BECO_INIT_USE_OS
    if (!cp_core) {
        if (beco_lock_init() != 0) {
            return -1;
        }
        if (beco_lock() != 0) {
            return -1;
        }
    }
#endif

    lock = int_lock();
    if (g_beco_ref_count[cp_core] == 0) {
#if defined(CHIP_BEST1306P) || defined(CHIP_BEST1502P) || defined(CHIP_BEST1503) || defined(CHIP_BEST1503P) || \
    defined(CHIP_BEST1307P) || defined(CHIP_BEST2007HS) || defined(CHIP_BEST1307PH)
        if (cp_core) {
            hal_cmu_cp_beco_enable();
        } else {
            hal_cmu_beco_enable();
        }
#else
        hal_cmu_beco_enable();
#endif
        set_beco_coprocessor(1);
    }
    g_beco_ref_count[cp_core]++;
    int_unlock(lock);

    return 0;
}

int beco_exit(void)
{
    int cp_core = (get_cpu_id() == 1);
    uint32_t lock;

#ifdef BECO_INIT_USE_OS
    if (!cp_core &&
        (g_beco_mutex_id == NULL || osMutexGetOwner(g_beco_mutex_id) != osThreadGetId())) {
        return -1;
    }
#endif

    lock = int_lock();
    if (g_beco_ref_count[cp_core] == 0) {
        int_unlock(lock);
        return -1;
    }

    g_beco_ref_count[cp_core]--;
    if (g_beco_ref_count[cp_core] == 0) {
        set_beco_coprocessor(0);
#if defined(CHIP_BEST1306P) || defined(CHIP_BEST1502P) || defined(CHIP_BEST1503) || defined(CHIP_BEST1503P) || \
    defined(CHIP_BEST1307P) || defined(CHIP_BEST2007HS) || defined(CHIP_BEST1307PH)
        if (cp_core) {
            hal_cmu_cp_beco_disable();
        } else {
            hal_cmu_beco_disable();
        }
#else
        hal_cmu_beco_disable();
#endif
    }
    int_unlock(lock);

#ifdef BECO_INIT_USE_OS
    if (!cp_core) {
        return beco_unlock();
    }
#endif
    return 0;
}
