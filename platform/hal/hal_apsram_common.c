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
#if defined(CHIP_HAS_APSRAM) && defined(APSRAM_ENABLE)
#include "plat_types.h"
#include "plat_addr_map.h"

#include "cmsis.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_apsram.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_cache.h"
#include "pmu.h"
#include "string.h"
#include "hal_cmu.h"
#include "plat_addr_map.h"
#include "hal_trace.h"
#include "apsram_drv.h"

// #define APSRAM_BIST_TEST

BOOT_BSS_LOC static struct APSRAM_CONFIG_T apsram_cfg_param;

#ifdef APSRAM_DPD
SRAM_DATA_LOC bool apsram_in_dpd = 0;
#endif

/********************************* hal **************************************/
void hal_apsram_pd_wakeup(enum HAL_APSRAM_ID_T id)
{
    hal_apsram_clk_gate_disable(id);
    //The powerup status of apsram is serf-refresh
    hal_apsram_init_bypass(id);
    hal_apsram_mc_init(id, apsram_cfg_param.device_cfg);
    hal_apsram_ctrl_init(id, &apsram_cfg_param);
    //set apsram run timing
    hal_apsram_set_timing(id, apsram_cfg_param.device_timing);
    hal_sys_timer_delay_us(1);

    hal_apsram_init_complete(id);

    hal_apsram_sleep_restore(id, &apsram_cfg_param);

    hal_apsram_wakeup_dr(id);
}

static void hal_apsram_internal_sleep(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    hal_apsram_mc_sleep(id, mode);

#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_apsram_pin_sleep(id);
    }
#endif
}

void hal_apsram_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_APSRAM_ID_T id;

#ifdef APSRAM_DPD
    if (apsram_in_dpd)
        return;
#endif

#if defined(CHIP_AS_SUBSYS) && defined(APSRAM1_MULTI_HOST)
    id = HAL_APSRAM_ID_1;
#else
    id = HAL_APSRAM_ID_0;
#endif

#if defined(APSRAM1_MULTI_HOST)
    hal_cmu_apsram_lock();
    for (; id < HAL_APSRAM_ID_QTY; id++) {
        if (id == HAL_APSRAM_ID_0) {
            hal_apsram_internal_sleep(id, mode);
        } else {
            if (!hal_cmu_apsram_peer_active(id)) {
                hal_apsram_internal_sleep(id, mode);
            }
            hal_cmu_apsram_user_map_clr(id);
        }
    }
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_apsram_sleep();
    }
#endif
    hal_cmu_apsram_unlock();
#else
    for (; id < HAL_APSRAM_ID_QTY; id++) {
        hal_apsram_internal_sleep(id, mode);
    }
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_apsram_sleep();
    }
#endif
#endif

    return;
}

static void hal_apsram_internal_wakeup(enum HAL_APSRAM_ID_T id, enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    if (0) {
#ifdef CORE_SLEEP_POWER_DOWN
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_apsram_pd_wakeup(id);
        hal_cmu_apsram_pin_wakeup(id);
#endif
    } else {
        hal_sys_timer_delay_us(1);
    }

    hal_apsram_mc_wakeup(id, mode);
}

void hal_apsram_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_APSRAM_ID_T id;

#ifdef APSRAM_DPD
    if (apsram_in_dpd)
        return;
#endif

#if defined(CHIP_AS_SUBSYS) && defined(APSRAM1_MULTI_HOST)
    id = HAL_APSRAM_ID_1;
#else
    id = HAL_APSRAM_ID_0;
#endif

#if defined(APSRAM1_MULTI_HOST)
    hal_cmu_apsram_lock();
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_apsram_wakeup();
    }
#endif
    for (; id < HAL_APSRAM_ID_QTY; id++) {
        if (id == HAL_APSRAM_ID_0) {
            hal_apsram_internal_wakeup(id, mode);
        } else {
            if (!hal_cmu_apsram_peer_active(id)) {
                hal_apsram_internal_wakeup(id, mode);
            }
            hal_cmu_apsram_user_map_set(id);
        }
    }
    hal_cmu_apsram_unlock();
#else
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_apsram_wakeup();
    }
#endif
    for (; id < HAL_APSRAM_ID_QTY; id++) {
        hal_apsram_internal_wakeup(id, mode);
    }
#endif

    return;
}

#ifdef APSRAM_DPD
void hal_apsram_dpd(void)
{
    hal_cmu_apsram_pin_dpd(0);
    hal_cmu_apsram_clock_disable();
    hal_cmu_apsram0_set_freq(26000000);
    pmu_apsram_freq_config(26000000);
    apsram_in_dpd = 1;
}

void hal_apsram_dpd_wakeup(void)
{
    hal_cmu_apsram_pin_wakeup(0);
    hal_apsram_init();
    apsram_in_dpd = 0;
}
#endif
void hal_apsram_open(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg)
{
    hal_apsram_clk_gate_disable(id);

    //apsram die power up
    hal_apsram_power_up(id, apsram_cfg);

    hal_apsram_ctrl_init(id, apsram_cfg);
    //set apsram run timing
    hal_apsram_set_timing(id, apsram_cfg->device_timing);
    hal_sys_timer_delay_us(1);

    hal_apsram_device_init(id, apsram_cfg->apsram_size, apsram_cfg->device_cfg);

    if (apsram_cfg->apsram_data_bus == APSRAM_DATA_BUS_2X64 && id == HAL_APSRAM_ID_0) {
        APSRAM_TRACE(3, "%s:0: apsram sel 2x64 mode", __FUNCTION__);
        return;
    }
    hal_apsram_init_complete(id);

    hal_apsram_auto_lowpower_enable(id);

    hal_apsram_set_cmd_nop(id);

    // hal_apsram_mr_set(id, apsram_cfg);
#if !defined(FPGA) && !defined(SIMU)
    apsram_calib(id, apsram_cfg);
#endif

#if 1 //def CORE_SLEEP_POWER_DOWN
    hal_apsram_sleep_save(id, apsram_cfg);
#endif
    hal_apsram_clk_gate_enable(id);
}

#if defined(APSRAM1_MULTI_HOST) && defined(CHIP_AS_SUBSYS)
void hal_apsram_subsys_init(void)
{
    enum HAL_APSRAM_ID_T id = HAL_APSRAM_ID_1;

    hal_apsram_mc_set_freq(APSRAM_SPEED * 1000000);

    apsram_data_bus_init(&apsram_cfg_param);
    apsram_struct_init(&apsram_cfg_param);

    hal_apsram_get_device_cfg(id, apsram_cfg_param.device_cfg);
    hal_apsram_get_device_timing(id, apsram_cfg_param.device_timing);
    hal_apsram_sleep_save(id, &apsram_cfg_param);
}
#endif

void hal_apsram_init(void)
{
    hal_cache_wrap_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_wrap_enable(HAL_CACHE_ID_D_CACHE);
#ifndef NO_PMU
    pmu_apsram_freq_config(APSRAM_SPEED * 1000000);
#endif
    hal_cmu_apsram_clock_enable();

    hal_cmu_apsram_clock_gate_enable();

    APSRAM_TRACE(1,"APSRAM Init, APSRAM speed = %dMHz", APSRAM_SPEED);

    hal_apsram_mc_set_freq(APSRAM_SPEED * 1000000);

    apsram_data_bus_init(&apsram_cfg_param);

    apsram_struct_init(&apsram_cfg_param);

    hal_apsram_remap_cfg(&apsram_cfg_param);

    apsram_device_check(&apsram_cfg_param);

    hal_apsram_open(HAL_APSRAM_ID_0, &apsram_cfg_param);
#if defined(APSRAM1_CTRL_BASE)
    hal_apsram_open(HAL_APSRAM_ID_1, &apsram_cfg_param);
#endif

#ifdef APSRAM_BIST_TEST
    hal_apsram_bist(1);
#endif
}

#endif

