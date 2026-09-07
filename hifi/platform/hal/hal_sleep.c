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
//#include "analog.h"
#include "cmsis.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_dma.h"
//#include "hal_gpadc.h"
//#include "hal_l2cache.h"
#include "hal_location.h"
//#include "hal_norflash.h"
//#include "hal_profile.h"
//#include "hal_psram.h"
//#include "hal_psramuhs.h"
#include "hal_sleep.h"
#include "hal_spi.h"
//#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_uart.h"
//#include "hal_wdt.h"
//#include "pmu.h"
#ifdef APSRAM_ENABLE
//#include "hal_apsram.h"
#endif

#ifndef CHIP_AS_SUBSYS
#define MAIN_MCU_SLEEP_CTRL
#endif
#if (defined(MAIN_MCU_SLEEP_CTRL) || defined(SUBSYS_FLASH_BOOT)) && !defined(NO_FLASH_INIT)
#define FLASH_SLEEP_CTRL
#endif

#ifdef CORE_SLEEP_POWER_DOWN
#define PM_NOTIF_HDLR_CNT                   10
#else
#define PM_NOTIF_HDLR_CNT                   3
#endif

//static uint8_t SRAM_STACK_LOC sleep_stack[128];

static HAL_SLEEP_HOOK_HANDLER sleep_hook_handler[HAL_SLEEP_HOOK_USER_QTY];
static HAL_DEEP_SLEEP_HOOK_HANDLER deep_sleep_hook_handler[HAL_DEEP_SLEEP_HOOK_USER_QTY];

static uint32_t cpu_wake_lock_map;
static uint32_t bus_wake_lock_map;
static uint32_t subsys_wake_lock_map;
#ifdef CORE_SLEEP_POWER_DOWN
static enum HAL_SLEEP_POWER_DOWN_MODE_T power_down_mode =
#ifdef CPU_PD_SUBSYS_PU
    HAL_SLEEP_POWER_DOWN_MODE_CPU;
#else
    HAL_SLEEP_POWER_DOWN_MODE_SUBSYS;
#endif
#endif

static uint8_t pm_user_cnt;
STATIC_ASSERT((1 << (sizeof(pm_user_cnt) * 8)) > PM_NOTIF_HDLR_CNT, "pm_user_cnt to small to hold PM_NOTIF_HDLR_CNT");
static enum HAL_PM_USER_TYPE_T pm_user[PM_NOTIF_HDLR_CNT];
static HAL_PM_NOTIF_HANDLER pm_notif[PM_NOTIF_HDLR_CNT];

#ifdef SLEEP_STATS_TRACE
static uint32_t stats_trace_interval;
static uint32_t stats_trace_time;
#ifdef WAKEUP_SRC_STATS
static uint32_t wakeup_start_time;
static uint32_t wakeup_src_map[(USER_IRQn_QTY + 31) / 32];
static uint32_t wakeup_multi_src_map[(USER_IRQn_QTY + 31) / 32];
static uint32_t wakeup_total_interval[USER_IRQn_QTY];
#endif
#endif
static uint32_t stats_interval;
static uint32_t stats_start_time;
static uint32_t cpu_sleep_time;
static uint32_t bus_sleep_time;
static uint32_t subsys_sleep_time;
static bool stats_started;
static bool stats_valid;
static uint8_t cpu_sleep_ratio;
static uint8_t bus_sleep_ratio;
static uint8_t subsys_sleep_ratio;
static SYSTEM_SLEEP_STAT_T system_sleep_stat_info;

void hal_sleep_start_stats(uint32_t stats_interval_ms, uint32_t trace_interval_ms)
{
    uint32_t lock;

    lock = int_lock();
    if (stats_interval_ms) {
        stats_interval = MS_TO_TICKS(stats_interval_ms);
        stats_start_time = hal_sys_timer_get();
        cpu_sleep_time = 0;
        bus_sleep_time = 0;
        subsys_sleep_time = 0;
        stats_valid = false;
        stats_started = true;
    } else {
        stats_started = false;
    }
    int_unlock(lock);

#ifdef SLEEP_STATS_TRACE
    if (stats_interval_ms && trace_interval_ms) {
        stats_trace_interval = MS_TO_TICKS(trace_interval_ms);
        stats_trace_time = stats_start_time;
    } else {
        stats_trace_interval = 0;
    }
#ifdef WAKEUP_SRC_STATS
    int i;

    for (i = 0; i < ARRAY_SIZE(wakeup_src_map); i++) {
        wakeup_src_map[i] = 0;
        wakeup_multi_src_map[i] = 0;
    }
    for (i = 0; i < ARRAY_SIZE(wakeup_total_interval); i++) {
        wakeup_total_interval[i] = 0;
    }
#endif
#ifdef CACHE_STATS
    hal_cache_monitor_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_monitor_enable(HAL_CACHE_ID_D_CACHE);
#endif
#endif
}

int hal_sleep_get_stats(struct CPU_USAGE_T *usage)
{
    int ret;
    uint32_t lock;

    if (!usage) {
        return -1;
    }

    lock = int_lock();
    if (stats_valid) {
        usage->cpu_sleep = cpu_sleep_ratio;
        usage->bus_sleep = bus_sleep_ratio;
        usage->subsys_sleep = subsys_sleep_ratio;
        usage->busy = 100 - (cpu_sleep_ratio + bus_sleep_ratio + subsys_sleep_ratio);
        ret = 0;
    } else {
        ret = 1;
    }
    int_unlock(lock);

    return ret;
}

#if defined(SLEEP_STATS_TRACE) && defined(WAKEUP_SRC_STATS)
static void SRAM_TEXT_LOC hal_sleep_calc_wakeup_interval(uint32_t cur_time)
{
    uint32_t interval;
    int i;
    int j;
    int index;
    uint32_t src_cnt = 0;

    interval = cur_time - wakeup_start_time;

    for (i = 0; i < ARRAY_SIZE(wakeup_src_map); i++) {
        for (j = 0; j < 32; j++) {
            if (wakeup_src_map[i] & (1 << j)) {
                index = i * 32 + j;
                if (index < ARRAY_SIZE(wakeup_total_interval)) {
                    wakeup_total_interval[index] += interval;
                    src_cnt++;
                }
            }
        }
    }

    if (src_cnt >= 2) {
        for (i = 0; i < ARRAY_SIZE(wakeup_src_map); i++) {
            wakeup_multi_src_map[i] |= wakeup_src_map[i];
        }
    }
}

static void SRAM_TEXT_LOC hal_sleep_save_wakeup_src(void)
{
    int i;

    wakeup_start_time = hal_sys_timer_get();

    for (i = 0; i < ARRAY_SIZE(wakeup_src_map); i++) {
        wakeup_src_map[i] = 0;
    }
}

static void hal_sleep_print_wakeup_src(void)
{
    int i;
    uint32_t cur_time;

    cur_time = hal_sys_timer_get();

    hal_sleep_calc_wakeup_interval(cur_time);

    // Set wakeup start time to current time
    wakeup_start_time = cur_time;

    TRACE(0, "DEEP SLEEP WAKEUP SRC STATS:");
    for (i = 0; i < ARRAY_SIZE(wakeup_total_interval); i++) {
        if (wakeup_total_interval[i]) {
            TRACE(TR_ATTR_NO_TS, "\t[%2u]: %5u ms", i, TICKS_TO_MS(wakeup_total_interval[i]));
            // Reset the total interval
            wakeup_total_interval[i] = 0;
        }
    }
    // Reset the multi src map but keep current wakeup src map
    for (i = 0; i < ARRAY_SIZE(wakeup_src_map); i++) {
        wakeup_multi_src_map[i] = 0;
    }
}
#endif

int hal_sleep_set_sleep_hook(enum HAL_SLEEP_HOOK_USER_T user, HAL_SLEEP_HOOK_HANDLER handler)
{
    if (user >= ARRAY_SIZE(sleep_hook_handler)) {
        return 1;
    }
    sleep_hook_handler[user] = handler;
    return 0;
}

static int SRAM_TEXT_LOC hal_sleep_exec_sleep_hook(void)
{
    int i;
    int ret;

    for (i = 0; i < ARRAY_SIZE(sleep_hook_handler); i++) {
        if (sleep_hook_handler[i]) {
            ret = sleep_hook_handler[i]();
            if (ret) {
                return ret;
            }
        }
    }

    return 0;
}

int hal_sleep_set_deep_sleep_hook(enum HAL_DEEP_SLEEP_HOOK_USER_T user, HAL_DEEP_SLEEP_HOOK_HANDLER handler)
{
    if (user >= ARRAY_SIZE(deep_sleep_hook_handler)) {
        return 1;
    }
    deep_sleep_hook_handler[user] = handler;
    return 0;
}

static int SRAM_TEXT_LOC hal_sleep_exec_deep_sleep_hook(void)
{
    int i;
    int ret;

    for (i = 0; i < ARRAY_SIZE(deep_sleep_hook_handler); i++) {
        if (deep_sleep_hook_handler[i]) {
            ret = deep_sleep_hook_handler[i]();
            if (ret) {
                return ret;
            }
        }
    }

    return 0;
}

int SRAM_TEXT_LOC hal_sleep_irq_pending(void)
{
    uint32_t irqpend, irqen;

    asm volatile (
        " rsr.interrupt %0 \n\t        \
         rsr.intenable %1  "           \
         : "=r"(irqpend), "=r"(irqen)  \
    );

    if(irqen & irqpend) {
        return 1;
    }

    return 0;
}

int SRAM_TEXT_LOC hal_sleep_specific_irq_pending(const uint32_t *irq, uint32_t cnt)
{
    int i;
    uint32_t check_cnt;
    uint32_t irqpend, irqen;

    check_cnt = (USER_IRQn_QTY + 31) / 32;
    if (check_cnt > cnt) {
        check_cnt = cnt;
    }

    asm volatile (
        " rsr.interrupt %0 \n\t        \
         rsr.intenable %1  "           \
         : "=r"(irqpend), "=r"(irqen)  \
    );

    for (i = 0; i < check_cnt; i++) {
        if (irqen & irqpend & irq[i]) {
            return 1;
        }
    }
    return 0;
}

static int pm_notif_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_PM_STATE_T state;
    int i;

    if (pm_user_cnt == 0) {
        return 0;
    }

    if (0) {
#ifdef CORE_SLEEP_POWER_DOWN
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        state = HAL_PM_STATE_POWER_DOWN_SLEEP;
#endif
    } else {
        state = HAL_PM_STATE_NORMAL_SLEEP;
    }

    for (i = pm_user_cnt - 1; i >= 0; i--) {
        if (pm_notif[i]) {
            pm_notif[i](state);
        }
    }

    return 0;
}

static int pm_notif_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_PM_STATE_T state;
    int i;

    if (pm_user_cnt == 0) {
        return 0;
    }

    if (0) {
#ifdef CORE_SLEEP_POWER_DOWN
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        state = HAL_PM_STATE_POWER_DOWN_WAKEUP;
#endif
    } else {
        state = HAL_PM_STATE_NORMAL_WAKEUP;
    }

    for (i = 0; i < pm_user_cnt; i++) {
        if (pm_notif[i]) {
            pm_notif[i](state);
        }
    }

    return 0;
}

static enum HAL_SLEEP_STATUS_T SRAM_TEXT_LOC hal_sleep_lowpower_mode(void)
{
    enum HAL_SLEEP_STATUS_T ret;
    enum HAL_CMU_LPU_SLEEP_MODE_T mode;
    uint32_t prev_time = 0;
    uint32_t cur_time;
    uint32_t interval;

    ret = HAL_SLEEP_STATUS_LIGHT;

    // Deep sleep hook
    if (hal_sleep_exec_deep_sleep_hook() || hal_trace_busy()) {
        return ret;
    }

#ifdef SLEEP_MIN_SYS_FREQ_MHZ
    enum HAL_CMU_FREQ_T old_min_freq;

    old_min_freq = hal_sysfreq_set_min_freq(MACRO_CONCAT(MACRO_CONCAT(HAL_CMU_FREQ_, SLEEP_MIN_SYS_FREQ_MHZ), M));
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    if (power_down_mode != HAL_SLEEP_POWER_DOWN_MODE_NONE) {
        if (subsys_wake_lock_map) {
#ifdef CPU_PD_SUBSYS_PU
            mode = HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K;
#else
            mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
#endif
        } else {
            if (power_down_mode == HAL_SLEEP_POWER_DOWN_MODE_CPU) {
#ifdef CPU_PD_SUBSYS_PU
                mode = HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K;
#else
                mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
#endif
            } else {
                mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
            }
        }
    } else
#endif
    {
        if (subsys_wake_lock_map) {
            mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
        } else {
            mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K;
        }
    }

    // Stop normal modules
    pm_notif_sleep(mode);
    // End of stopping normal modules

#ifdef FAST_TIMER_COMPENSATE
    // Save fast timer
    hal_fast_timer_sleep();
#endif

    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);

    if (!hal_sleep_irq_pending()) {
        if (stats_started) {
            prev_time = hal_sys_timer_get();
#ifdef SLEEP_STATS_TRACE
#ifdef WAKEUP_SRC_STATS
            hal_sleep_calc_wakeup_interval(prev_time);
#endif
#ifdef SYSFREQ_STATS
            hal_sysfreq_add_freq_time(false, prev_time);
#endif
#endif
        }

        hal_cmu_lpu_sleep(mode);

        if (stats_started) {
            cur_time = hal_sys_timer_get();
            interval = cur_time - prev_time;
            if (subsys_wake_lock_map) {
                bus_sleep_time += interval;
            } else {
                subsys_sleep_time += interval;
            }
#ifdef SLEEP_STATS_TRACE
#ifdef WAKEUP_SRC_STATS
            hal_sleep_save_wakeup_src();
#endif
#ifdef SYSFREQ_STATS
            hal_sysfreq_add_freq_time(true, cur_time);
#endif
#endif
        }

        ret = HAL_SLEEP_STATUS_DEEP;
    }

#ifdef FAST_TIMER_COMPENSATE
    // Restore fast timer
    hal_fast_timer_wakeup();
#endif

    pm_notif_wakeup(mode);
    // End of restoring normal modules

#ifdef SLEEP_MIN_SYS_FREQ_MHZ
    hal_sysfreq_set_min_freq(old_min_freq);
#endif

    return ret;
}

static enum HAL_SLEEP_STATUS_T SRAM_TEXT_LOC NOINLINE hal_sleep_proc(int light_sleep)
{
    enum HAL_SLEEP_STATUS_T ret;
    uint32_t prev_time = 0;
    uint32_t cur_time;
    uint32_t interval;
    bool lpu_busy = false;
    bool dma_busy = false;
    POSSIBLY_UNUSED bool trace_busy = false;
    bool force_light_sleep = true;
#ifdef DSP_DEEP_SLEEP
    force_light_sleep = false;
#endif

    ret = HAL_SLEEP_STATUS_LIGHT;

    // Check the sleep conditions in interrupt-locked context
    if (cpu_wake_lock_map || (lpu_busy = hal_cmu_lpu_busy())) {
        // Cannot sleep
    } else {
        // Sleep hook
        if (hal_sleep_exec_sleep_hook()) {
            goto _exit_sleep;
        }

        if (force_light_sleep || bus_wake_lock_map ||
#ifndef DEEP_SLEEP_NO_SYSFREQ_CHECK
                hal_sysfreq_busy() ||
#endif
                (dma_busy = hal_dma_busy())) {
            // Light sleep

            if (stats_started) {
                prev_time = hal_sys_timer_get();
#ifdef SYSFREQ_STATS
                hal_sysfreq_add_freq_time(false, prev_time);
#endif
            }

#ifdef NO_LIGHT_SLEEP
            // WFI during USB ISO transfer might generate very weak (0.1 mV) 1K tone interference ???
            while (!hal_sleep_irq_pending());
#else
            //XT_WAITI( XCHAL_EXCM_LEVEL );
            XT_WAITI( 0 );
            XT_RSYNC();
#endif
            if (stats_started) {
                cur_time = hal_sys_timer_get();
                cpu_sleep_time += cur_time - prev_time;
#ifdef SYSFREQ_STATS
                hal_sysfreq_add_freq_time(true, cur_time);
#endif
            }
#ifdef DEBUG
        } else if ((trace_busy = hal_trace_busy())) {
            // Light sleep with trace busy only

            if (stats_started) {
                prev_time = hal_sys_timer_get();
#ifdef SYSFREQ_STATS
                hal_sysfreq_add_freq_time(false, prev_time);
#endif
            }

            // No irq will be generated when trace becomes idle, so the trace status should
            // be kept polling actively instead of entering WFI
            while (!hal_sleep_irq_pending() && hal_trace_busy());

            if (stats_started) {
                cur_time = hal_sys_timer_get();
                cpu_sleep_time += cur_time - prev_time;
#ifdef SYSFREQ_STATS
                hal_sysfreq_add_freq_time(true, cur_time);
#endif
            }

            if (!hal_sleep_irq_pending()) {
                goto _deep_sleep;
            }
#endif
        } else {
            // Deep sleep

_deep_sleep: POSSIBLY_UNUSED;

            if (light_sleep) {
                ret = HAL_SLEEP_STATUS_DEEP;
            } else {
                ret = hal_sleep_lowpower_mode();
            }
        }
    }

_exit_sleep:
    if (stats_started) {
        cur_time = hal_sys_timer_get();
        interval = cur_time - stats_start_time;
        if (interval >= stats_interval) {
            if (cpu_sleep_time > UINT32_MAX / 100) {
                cpu_sleep_ratio = (uint64_t)cpu_sleep_time * 100 / interval;
            } else {
                cpu_sleep_ratio = cpu_sleep_time * 100 / interval;
            }
            if (bus_sleep_time > UINT32_MAX / 100) {
                bus_sleep_ratio = (uint64_t)bus_sleep_time * 100 / interval;
            } else {
                bus_sleep_ratio = bus_sleep_time * 100 / interval;
            }
            if (subsys_sleep_time > UINT32_MAX / 100) {
                subsys_sleep_ratio = (uint64_t)subsys_sleep_time * 100 / interval;
            } else {
                subsys_sleep_ratio = subsys_sleep_time * 100 / interval;
            }
            stats_valid = true;
            cpu_sleep_time = 0;
            bus_sleep_time = 0;
            subsys_sleep_time = 0;
            stats_start_time = cur_time;

            system_sleep_stat_update(cpu_sleep_ratio, bus_sleep_ratio, subsys_sleep_ratio);
        }
#ifdef SLEEP_STATS_TRACE
        if (stats_valid && stats_trace_interval) {
            if (cur_time - stats_trace_time >= stats_trace_interval) {
#ifdef DEBUG_SLEEP_USER
                hal_dma_record_busy_chan();
#endif
                TRACE(0, "CPU USAGE: busy=%d cpu_sleep=%d bus_sleep=%d subsys_sleep=%d",
                    100 - (cpu_sleep_ratio + bus_sleep_ratio + subsys_sleep_ratio),
                    cpu_sleep_ratio, bus_sleep_ratio, subsys_sleep_ratio);
                stats_trace_time = cur_time;
#ifdef DEBUG_SLEEP_USER
                TRACE(0, "WAKE LOCK: cpu=0x%X bus=0x%X subsys=0x%X",
                    cpu_wake_lock_map, bus_wake_lock_map, subsys_wake_lock_map);
                TRACE(0, "BUSY: lpu=%d dma=%d trace=%d", lpu_busy, dma_busy, trace_busy);
                //hal_sysfreq_print_user_freq();
                hal_dma_print_busy_chan();
#endif
#ifdef WAKEUP_SRC_STATS
                hal_sleep_print_wakeup_src();
#endif
#ifdef CACHE_STATS
                hal_cache_print_stats();
#endif
#ifdef SYSFREQ_STATS
                hal_sysfreq_print_freq_stats();
#endif
            }
        }
#endif
    }

    return ret;
}

#ifndef __ARM_ARCH_ISA_ARM
static enum HAL_SLEEP_STATUS_T SRAM_TEXT_LOC NOINLINE USED hal_sleep_deep_sleep_wrapper(void)
{
    return 0;
}
#endif

enum HAL_SLEEP_STATUS_T SRAM_TEXT_LOC hal_sleep_enter_sleep(void)
{
    enum HAL_SLEEP_STATUS_T ret;
    uint32_t lock;

    ret = HAL_SLEEP_STATUS_LIGHT;

#ifdef NO_SLEEP
    return ret;
#endif

    lock = int_lock_global();

#if !defined(__ARM_ARCH_ISA_ARM) && !defined(__XTENSA__)
    // CONTROL.SPSEL
    if (__get_CONTROL() & (1 << 1)) {
        ret = hal_sleep_deep_sleep_wrapper();
    } else
#endif
    {
        ret = hal_sleep_proc(false);
    }

    int_unlock_global(lock);

    return ret;
}

enum HAL_SLEEP_STATUS_T SRAM_TEXT_LOC hal_sleep_light_sleep(void)
{
    enum HAL_SLEEP_STATUS_T ret;
    uint32_t lock;

    ret = HAL_SLEEP_STATUS_LIGHT;

#ifdef NO_SLEEP
    return ret;
#endif

    lock = int_lock_global();

    ret = hal_sleep_proc(true);

    int_unlock_global(lock);

    return ret;
}

int hal_cpu_wake_lock(enum HAL_CPU_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_CPU_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    cpu_wake_lock_map |= (1 << user);
    int_unlock(lock);

    return 0;
}

int hal_cpu_wake_unlock(enum HAL_CPU_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_CPU_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    cpu_wake_lock_map &= ~(1 << user);
    int_unlock(lock);

    return 0;
}

uint32_t hal_cpu_wake_lock_get(void)
{
    return cpu_wake_lock_map;
}

int hal_bus_wake_lock(enum HAL_BUS_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_BUS_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    bus_wake_lock_map |= (1 << user);
    int_unlock(lock);

    return 0;
}

int hal_bus_wake_unlock(enum HAL_BUS_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_BUS_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    bus_wake_lock_map &= ~(1 << user);
    int_unlock(lock);

    return 0;
}

uint32_t hal_bus_wake_lock_get(void)
{
    return bus_wake_lock_map;
}

int hal_subsys_wake_lock(enum HAL_SUBSYS_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_SUBSYS_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    subsys_wake_lock_map |= (1 << user);
    int_unlock(lock);

    return 0;
}

int hal_subsys_wake_unlock(enum HAL_SUBSYS_WAKE_LOCK_USER_T user)
{
    uint32_t lock;

    if (user >= HAL_SUBSYS_WAKE_LOCK_USER_QTY) {
        return 1;
    }

    lock = int_lock();
    subsys_wake_lock_map &= ~(1 << user);
    int_unlock(lock);

    return 0;
}

uint32_t hal_subsys_wake_lock_get(void)
{
    return subsys_wake_lock_map;
}

int hal_sleep_power_down_mode_set(enum HAL_SLEEP_POWER_DOWN_MODE_T mode)
{
#ifdef CORE_SLEEP_POWER_DOWN
    int ret = 0;
#ifndef CPU_PD_SUBSYS_PU
    if (mode == HAL_SLEEP_POWER_DOWN_MODE_CPU) {
        mode = HAL_SLEEP_POWER_DOWN_MODE_NONE;
        ret = -1;
    }
#endif
    power_down_mode = mode;
#ifdef ARM_CMNS
    TZ_hal_sleep_power_down_mode_set_S(mode);
#endif
    return ret;
#else
    return 1;
#endif
}

enum HAL_SLEEP_POWER_DOWN_MODE_T hal_sleep_power_down_mode_get(void)
{
#ifdef CORE_SLEEP_POWER_DOWN
    return power_down_mode;
#else
    return HAL_SLEEP_POWER_DOWN_MODE_NONE;
#endif
}

int hal_pm_notif_register(enum HAL_PM_USER_TYPE_T user, HAL_PM_NOTIF_HANDLER handler)
{
    int i;
    uint32_t lock;
    int ret;

    if (handler == NULL) {
        ASSERT(false, "%s: handler cannot be NULL: user=%d", __func__, user);
        return 1;
    }

    ret = 0;

    lock = int_lock();

    if (pm_user_cnt >= PM_NOTIF_HDLR_CNT) {
        ASSERT(false, "%s: handler list full: user=%d handler=%p curCnt=%u", __func__, user, handler, pm_user_cnt);
        ret = 2;
        goto _exit;
    }

    for (i = 0; i < pm_user_cnt; i++) {
        if (pm_notif[i] == handler) {
            ASSERT(false, "%s: handler already registered: user=%d handler=%p existedUser=%d", __func__, user, handler, pm_user[i]);
            ret = 3;
            goto _exit;
        }
    }

    if (pm_user_cnt == 0) {
        pm_user[i] = user;
        pm_notif[i] = handler;
    } else {
        for (i = pm_user_cnt; i >= 0; i--) {
            if (i == 0 || pm_user[i - 1] > user) {
                pm_user[i] = user;
                pm_notif[i] = handler;
                break;
            } else {
                pm_user[i] = pm_user[i - 1];
                pm_notif[i] = pm_notif[i - 1];
            }
        }
    }
    pm_user_cnt++;

_exit:
    int_unlock(lock);

    return ret;
}

int hal_pm_notif_deregister(enum HAL_PM_USER_TYPE_T user, HAL_PM_NOTIF_HANDLER handler)
{
    int i;
    uint32_t lock;
    int ret;

    if (handler == NULL) {
        return 1;
    }

    ret = 0;

    lock = int_lock();

    for (i = 0; i < pm_user_cnt; i++) {
        if (pm_notif[i] == handler) {
            break;
        }
    }

    if (i >= pm_user_cnt) {
        ret = 2;
        goto _exit;
    }

    for (; (i + 1) < pm_user_cnt; i++) {
        pm_user[i] = pm_user[i + 1];
        pm_notif[i] = pm_notif[i + 1];
    }
    pm_user_cnt--;

_exit:
    int_unlock(lock);

    return ret;
}

WEAK SYSTEM_SLEEP_STAT_T* system_sleep_stat_get(void)
{
    return &system_sleep_stat_info;
}

WEAK void system_sleep_stat_update(uint8_t cpu_sleep, uint8_t bus_sleep, uint8_t subsys_sleep)
{
    system_sleep_stat_info.cpu_sleep_ratio = cpu_sleep;
    system_sleep_stat_info.bus_sleep_ratio = bus_sleep;
    system_sleep_stat_info.subsys_sleep_ratio = subsys_sleep;
}
