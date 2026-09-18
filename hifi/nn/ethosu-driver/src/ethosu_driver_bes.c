/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "string.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_cache.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_psc.h"
#include "hal_timer.h"
#include "ethosu_driver.h"

#ifdef RTOS
#include "cmsis_os.h"
#define RTOS_UTILS
#endif

#ifndef ETHOSU_IRQn
#define ETHOSU_IRQn         U55_IRQn
#endif

#ifndef ETHOSU_BASE_ADDR
#define ETHOSU_BASE_ADDR    U55_BASE
#endif

#if defined(ETHOSU_FAST_MEMORY_SIZE) && ETHOSU_FAST_MEMORY_SIZE > 0
__attribute__((aligned(16), section(".bss.ethosu_scratch"))) uint8_t ethosu_scratch[ETHOSU_FAST_MEMORY_SIZE];
#else
#define ethosu_scratch          0
#define ETHOSU_FAST_MEMORY_SIZE 0
#endif

static bool g_ethosu_is_opened = false;
static struct ethosu_driver g_ethosu_driver;

/*
 * Flush/clean the data cache by address and size. Passing NULL as p argument
 * expects the whole cache to be flushed.
 */
void ethosu_flush_dcache(uint32_t *p, size_t bytes)
{
    hal_cache_sync(HAL_CACHE_ID_D_CACHE, (uint32_t)p, ROUND_UP(bytes, 32));
}

/*
 * Invalidate the data cache by address and size. Passing NULL as p argument
 * expects the whole cache to be invalidated.
 */
void ethosu_invalidate_dcache(uint32_t *p, size_t bytes)
{
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)p, ROUND_UP(bytes, 32));
}

/******************************************************************************
 * Weak functions - Semaphore/Mutex for multi NPU
 *
 * Following section handles the minimal sempahore and mutex implementation in
 * case of baremetal applications. Weak symbols will be overridden by RTOS
 * definitions and implement true thread-safety (in application layer).
 ******************************************************************************/
#ifdef RTOS_UTILS
void *ethosu_mutex_create(void)
{
    return (void *)osMutexNew(NULL);
}

void ethosu_mutex_destroy(void *mutex)
{
    osMutexDelete((osMutexId)mutex);
}

int ethosu_mutex_lock(void *mutex)
{
    osMutexWait((osMutexId)mutex, osWaitForever);

    return 0;
}

int ethosu_mutex_unlock(void *mutex)
{
    osMutexRelease((osMutexId)mutex);

    return 0;
}

void *ethosu_semaphore_create(void)
{
    return osSemaphoreNew(1, 0, NULL);
}

void ethosu_semaphore_destroy(void *sem)
{
    osSemaphoreDelete((osSemaphoreId)sem);
}

int ethosu_semaphore_take(void *sem, uint64_t timeout)
{
    osSemaphoreAcquire((osSemaphoreId)sem, timeout);

    return 0;
}

int ethosu_semaphore_give(void *sem)
{
    osSemaphoreRelease((osSemaphoreId)sem);

    return 0;
}
#endif

/******************************************************************************
 * Weak functions - Inference begin/end callbacks
 ******************************************************************************/
#if 0
void ethosu_inference_begin(struct ethosu_driver *drv, void *user_arg)
{
    UNUSED(user_arg);
    UNUSED(drv);
}

void ethosu_inference_end(struct ethosu_driver *drv, void *user_arg)
{
    UNUSED(user_arg);
    UNUSED(drv);
}
#endif

static void npu_irq_handler(void)
{
    ethosu_irq_handler(&g_ethosu_driver);
}

bool ethosu_bes_is_opened(void)
{
    return g_ethosu_is_opened;
}

int ethosu_bes_open(void)
{
    int ret = 0;

    TRACE(0, "[%s] ...", __func__);

    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
    hal_cmu_u55_enable();
    hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_96M);

    NVIC_SetVector(ETHOSU_IRQn, (uint32_t)npu_irq_handler);
    NVIC_SetPriority(ETHOSU_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(ETHOSU_IRQn);
    NVIC_EnableIRQ(ETHOSU_IRQn);

    ret = ethosu_init(&g_ethosu_driver,
                (void *)(ETHOSU_BASE_ADDR),
                ethosu_scratch,
                ETHOSU_FAST_MEMORY_SIZE,
                1,
                1);

    hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_32K);

    if (ret) {
        TRACE(0, "Failed to initialize ethosu.\n");
        return -1;
    }

    g_ethosu_is_opened = true;

    TRACE(0, "[%s] ... OK", __func__);
    return 0;
}

int ethosu_bes_close(int user)
{
    TRACE(0, "[%s] ...", __func__);

    g_ethosu_is_opened = false;

    ethosu_deinit(&g_ethosu_driver);
    hal_cmu_u55_disable();

    return 0;
}
