/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __HAL_TIMER_H__
#define __HAL_TIMER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_cmu.h"

//=============================================================================
// Slow Timer (Default Timer)

#ifdef CONFIG_SYSTICK_HZ_NOMINAL
#if (((CONFIG_SYSTICK_HZ_NOMINAL) % 16384) == 0) && !defined(SLOW_TIMER_USE_EXT_XTAL)
#define SLOW_TIMER_USE_EXT_XTAL
#endif
#else
#define CONFIG_SYSTICK_HZ_NOMINAL   (16000)
#endif

#define SLIM_MS_TO_TICKS(ms)        ((ms) * ((uint32_t)(CONFIG_SYSTICK_HZ_NOMINAL) / 1000))

#define SLIM_TICKS_TO_MS(tick)      ((tick) / ((uint32_t)(CONFIG_SYSTICK_HZ_NOMINAL) / 1000))

#if ((CONFIG_SYSTICK_HZ_NOMINAL) % 1000)
#define __MS_TO_TICKS(ms)           ((ms) * (uint32_t)(CONFIG_SYSTICK_HZ_NOMINAL) / 1000)

#define __TICKS_TO_MS(tick)         ((tick) * 1000 / (uint32_t)(CONFIG_SYSTICK_HZ_NOMINAL))
#else
#define __MS_TO_TICKS(ms)           SLIM_MS_TO_TICKS(ms)

#define __TICKS_TO_MS(tick)         SLIM_TICKS_TO_MS(tick)
#endif

#define __MS_TO_TICKS64(ms)         __MS_TO_TICKS((uint64_t)(ms))

#define __TICKS_TO_MS64(tick)       __TICKS_TO_MS((uint64_t)(tick))

#if defined(CALIB_SLOW_TIMER) && !defined(SLOW_TIMER_USE_EXT_XTAL)

#define CONFIG_SYSTICK_HZ           hal_sys_timer_systick_hz()

#define CONFIG_SYSTICK_HZ_FLOAT     hal_sys_timer_systick_hz_float()

#define MS_TO_HWTICKS(ms)           hal_sys_timer_ms_to_ticks(ms)

#define US_TO_HWTICKS(us)           hal_sys_timer_us_to_ticks(us)

#define HWTICKS_TO_MS(tick)         hal_sys_timer_ticks_to_ms(tick)

#define HWTICKS_TO_US(tick)         hal_sys_timer_ticks_to_us(tick)

#define MS_TO_HWTICKS64(ms)         hal_sys_timer_ms_to_ticks64((uint64_t)(ms))

#define US_TO_HWTICKS64(us)         hal_sys_timer_us_to_ticks64((uint64_t)(us))

#define HWTICKS_TO_MS64(tick)       hal_sys_timer_ticks_to_ms64((uint64_t)(tick))

#define HWTICKS_TO_US64(tick)       hal_sys_timer_ticks_to_us64((uint64_t)(tick))

#else // !CALIB_SLOW_TIMER || SLOW_TIMER_USE_EXT_XTAL

#define CONFIG_SYSTICK_HZ           (CONFIG_SYSTICK_HZ_NOMINAL)

#define CONFIG_SYSTICK_HZ_FLOAT     ((float)(CONFIG_SYSTICK_HZ_NOMINAL))

#if ((CONFIG_SYSTICK_HZ_NOMINAL) % 1000)
#define __US_TO_TICKS(us)           ((us) * (uint32_t)CONFIG_SYSTICK_HZ / 1000 / 1000 + 1)

#define __TICKS_TO_US(tick)         ((tick) * (1000 * 1000) / (uint32_t)CONFIG_SYSTICK_HZ)
#else
#define __US_TO_TICKS(us)           (((us) * ((uint32_t)CONFIG_SYSTICK_HZ / 1000) + (1000 - 1)) / 1000 + 1)

#define __TICKS_TO_US(tick)         ((tick) * 1000 / ((uint32_t)CONFIG_SYSTICK_HZ / 1000))
#endif

#define __US_TO_TICKS64(us)         __US_TO_TICKS((uint64_t)(us))

#define __TICKS_TO_US64(tick)       __TICKS_TO_US((uint64_t)(tick))

#if ((CONFIG_SYSTICK_HZ_NOMINAL) % 1000)
#define MS_TO_HWTICKS(ms)           (((ms) > UINT32_MAX / (CONFIG_SYSTICK_HZ_NOMINAL)) ? \
                                        (uint32_t)__MS_TO_TICKS64(ms) : \
                                        __MS_TO_TICKS((uint32_t)(ms)))

#define HWTICKS_TO_MS(tick)         (((tick) > UINT32_MAX / 1000) ? \
                                        (uint32_t)__TICKS_TO_MS64(tick) : \
                                        __TICKS_TO_MS((uint32_t)(tick)))

#define US_TO_HWTICKS(us)           (((us) > UINT32_MAX / CONFIG_SYSTICK_HZ) ? \
                                        (uint32_t)__US_TO_TICKS64(us) : \
                                        __US_TO_TICKS((uint32_t)(us)))

#define HWTICKS_TO_US(tick)         (((tick) > UINT32_MAX / (1000 * 1000)) ? \
                                        (uint32_t)__TICKS_TO_US64(tick) : \
                                        __TICKS_TO_US((uint32_t)(tick)))
#else
#define MS_TO_HWTICKS(ms)           __MS_TO_TICKS(ms)

#define HWTICKS_TO_MS(tick)         __TICKS_TO_MS(tick)

#define US_TO_HWTICKS(us)           (((us) > (UINT32_MAX - (1000 - 1)) / ((uint32_t)CONFIG_SYSTICK_HZ / 1000)) ? \
                                        (uint32_t)__US_TO_TICKS64(us) : \
                                        __US_TO_TICKS((uint32_t)(us)))

#define HWTICKS_TO_US(tick)         (((tick) > UINT32_MAX / 1000) ? \
                                        (uint32_t)__TICKS_TO_US64(tick) : \
                                        __TICKS_TO_US((uint32_t)(tick)))
#endif

#define MS_TO_HWTICKS64(ms)         __MS_TO_TICKS64(ms)

#define US_TO_HWTICKS64(us)         __US_TO_TICKS64(us)

#define HWTICKS_TO_MS64(tick)       __TICKS_TO_MS64(tick)

#define HWTICKS_TO_US64(tick)       __TICKS_TO_US64(tick)

#endif // !CALIB_SLOW_TIMER || SLOW_TIMER_USE_EXT_XTAL

/*
 *
 * This is very confused with the common sense, because
 * MS_TO_TICKS is always refer to ms converted to os ticks
 * but here it is converted to a hardware timer's tick
 * which ticks is 16K one second;
 *
 * The same is as US_TO_TICKS, TICKS_TO_MS series;
 * They are reserved for historic reason;
 *
 * Note, don't use these macros, use MS_TO_HWTICKS/US_TO_HWTICKS/HWTICKS_TO_MS
 * alternately
 */
#define MS_TO_TICKS(ms)             MS_TO_HWTICKS(ms)

#define US_TO_TICKS(us)             US_TO_HWTICKS(us)

#define TICKS_TO_MS(tick)           HWTICKS_TO_MS(tick)

#define TICKS_TO_US(tick)           HWTICKS_TO_US(tick)

#define MS_TO_TICKS64(ms)           MS_TO_HWTICKS64(ms)

#define US_TO_TICKS64(us)           US_TO_HWTICKS64(us)

#define TICKS_TO_MS64(tick)         HWTICKS_TO_MS64(tick)

#define TICKS_TO_US64(tick)         HWTICKS_TO_US64(tick)

#define GET_CURRENT_TICKS()         hal_sys_timer_get()

#define GET_CURRENT_MS()            TICKS_TO_MS(GET_CURRENT_TICKS())

#define HAL_TIMER_LOAD_DELTA        1

enum HAL_TIMER_TYPE_T {
    HAL_TIMER_TYPE_FREERUNNING = 0,
    HAL_TIMER_TYPE_ONESHOT,
    HAL_TIMER_TYPE_PERIODIC,
    HAL_TIMER_TYPE_QTY
};

typedef void (*HAL_TIMER_IRQ_HANDLER_T)(void);

void hal_sys_timer_open(void);

void hal_sys_timer_wakeup(void);

uint32_t hal_sys_timer_get(void);

uint64_t hal_sys_timer64_get(void);

uint32_t hal_aco_timer_get(void);

uint32_t hal_sys_timer_get_in_sleep(void);

uint32_t hal_sys_timer_get_max(void);

void hal_sys_timer_delay(uint32_t ticks);

void hal_sys_timer_delay_in_sleep(uint32_t ticks);

void hal_sys_timer_delay_us(uint32_t us);

void hal_sys_timer_delay_ns(uint32_t ns);

uint32_t hal_sys_timer_calc_cpu_freq(uint32_t osc_intvl_ms, int high_res);

uint32_t flash_hal_sys_timer_get(void);

void flash_hal_sys_timer_delay(uint32_t ticks);

void hal_sys_timer_calib_start(void);

int hal_sys_timer_calib_end(void);

void hal_sys_timer_calib(void);

uint32_t hal_sys_timer_systick_hz(void);

float hal_sys_timer_systick_hz_float(void);

uint32_t hal_sys_timer_ms_to_ticks(uint32_t ms);

uint32_t hal_sys_timer_us_to_ticks(uint32_t us);

uint32_t hal_sys_timer_ticks_to_ms(uint32_t tick);

uint32_t hal_sys_timer_ticks_to_us(uint32_t tick);

uint64_t hal_sys_timer_ms_to_ticks64(uint64_t ms);

uint64_t hal_sys_timer_us_to_ticks64(uint64_t us);

uint64_t hal_sys_timer_ticks_to_ms64(uint64_t tick);

uint64_t hal_sys_timer_ticks_to_us64(uint64_t tick);

//=============================================================================
// Fast Timer

#define CONFIG_FAST_SYSTICK_HZ      (hal_cmu_get_fast_timer_freq())

#define MS_TO_FAST_TICKS(ms)        ((ms) * (CONFIG_FAST_SYSTICK_HZ / 1000))

#define FAST_TICKS_TO_MS(tick)      ((tick) / (CONFIG_FAST_SYSTICK_HZ / 1000))

#define MS_TO_FAST_TICKS64(ms)      MS_TO_FAST_TICKS((uint64_t)(ms))

#define FAST_TICKS_TO_MS64(tick)    FAST_TICKS_TO_MS((uint64_t)(tick))

#if defined(HAL_CMU_VALID_CRYSTAL_FREQ) || \
        defined(CMU_FAST_TIMER_WITH_LOW_SYS_FREQ) || \
        (HAL_CMU_DEFAULT_CRYSTAL_FREQ % (4 * 1000 * 1000))
#define __US_TO_FAST_TICKS(us)      ((us) * (CONFIG_FAST_SYSTICK_HZ / 1000 / 100) / 10)

#define __NS_TO_FAST_TICKS(ns)      ((ns) * (CONFIG_FAST_SYSTICK_HZ / 1000 / 100) / 10 / 1000)

#define __FAST_TICKS_TO_US(tick)    ((tick) * 10 / (CONFIG_FAST_SYSTICK_HZ / 1000 / 100))

#define __FAST_TICKS_TO_NS(tick)    ((tick) * 10 * 1000 / (CONFIG_FAST_SYSTICK_HZ / 1000 / 100))

// 26M / 4 / 1000 / 100 = 65
#define __US_TO_FAST_TICKS_CHK_DIV  65
#define __NS_TO_FAST_TICKS_CHK_DIV  65
#define __FAST_TICKS_TO_US_CHK_DIV  10
#define __FAST_TICKS_TO_NS_CHK_DIV  (10 * 1000)

#else // 24M crystal only
#define __US_TO_FAST_TICKS(us)      ((us) * (CONFIG_FAST_SYSTICK_HZ / 1000 / 1000))

#define __NS_TO_FAST_TICKS(ns)      ((ns) * (CONFIG_FAST_SYSTICK_HZ / 1000 / 1000) / 1000)

#define __FAST_TICKS_TO_US(tick)    ((tick) / (CONFIG_FAST_SYSTICK_HZ / 1000 / 1000))

#define __FAST_TICKS_TO_NS(tick)    ((tick) * 1000 / (CONFIG_FAST_SYSTICK_HZ / 1000 / 1000))

// 24M / 4 / 1000 / 1000 = 6
#define __US_TO_FAST_TICKS_CHK_DIV  1
#define __NS_TO_FAST_TICKS_CHK_DIV  6
#define __FAST_TICKS_TO_US_CHK_DIV  1
#define __FAST_TICKS_TO_NS_CHK_DIV  1000

#endif // 24M crystal only

#define US_TO_FAST_TICKS64(us)      __US_TO_FAST_TICKS((uint64_t)(us))

#define NS_TO_FAST_TICKS64(ns)      __NS_TO_FAST_TICKS((uint64_t)(ns))

#define FAST_TICKS_TO_US64(tick)    __FAST_TICKS_TO_US((uint64_t)(tick))

#define FAST_TICKS_TO_NS64(tick)    __FAST_TICKS_TO_NS((uint64_t)(tick))

#define US_TO_FAST_TICKS(us)        (((us) > UINT32_MAX / __US_TO_FAST_TICKS_CHK_DIV) ? \
                                        (uint32_t)US_TO_FAST_TICKS64(us) : \
                                        __US_TO_FAST_TICKS((uint32_t)(us)))

#define NS_TO_FAST_TICKS(ns)        (((ns) > UINT32_MAX / __NS_TO_FAST_TICKS_CHK_DIV) ? \
                                        (uint32_t)NS_TO_FAST_TICKS64(ns) : \
                                        __NS_TO_FAST_TICKS((uint32_t)(ns)))

#define FAST_TICKS_TO_US(tick)      (((tick) > UINT32_MAX / __FAST_TICKS_TO_US_CHK_DIV) ? \
                                        (uint32_t)FAST_TICKS_TO_US64(tick) : \
                                        __FAST_TICKS_TO_US((uint32_t)(tick)))

#define FAST_TICKS_TO_NS(tick)      (((tick) > UINT32_MAX / __FAST_TICKS_TO_NS_CHK_DIV) ? \
                                        (uint32_t)FAST_TICKS_TO_NS64(tick) : \
                                        __FAST_TICKS_TO_NS((uint32_t)(tick)))

uint32_t hal_fast_sys_timer_get(void);

uint64_t hal_fast_sys_timer64_get(void);

void hal_fast_sys_timer_set(uint32_t val);

void hal_fast_sys_timer64_set(uint64_t val);

void hal_fast_timer_sleep(void);

void hal_fast_timer_wakeup(void);

//=============================================================================
// Non-OS compatibility

#ifndef RTOS
int osDelay(uint32_t ms);
#endif

#ifdef __cplusplus
}
#endif

#endif

