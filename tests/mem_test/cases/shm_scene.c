/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifdef SHM_CNTL
#include "plat_types.h"
#include "string.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hal_analogif.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "mem_test.h"
#include "pmu.h"
#include "string.h"
#include "tool_msg.h"
#include "reloc_run.h"
#include "shm_cntl.h"

//#define SHM_DEBUG

#ifdef SHM_DEBUG
#define SHM_TRACE TRACE
#else
#define SHM_TRACE(...) do { } while (0)
#endif

static uint32_t btc_pwr_user_map;
static uint32_t bth_pwr_user_map;
static uint32_t sens_pwr_user_map;
static uint32_t sys_pwr_user_map;

static void btc_power_up(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_cmu_bt_clock_enable();
    hal_cmu_bt_reset_clear();
}

static void btc_power_down(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_cmu_bt_reset_set();
    hal_cmu_bt_clock_disable();
}

static void bth_power_up(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_psc_bth_enable();
    hal_cmu_bth_clock_enable();
    hal_cmu_bth_reset_clear();
}

static void bth_power_down(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_cmu_bth_reset_set();
    hal_cmu_bth_clock_disable();
    hal_psc_bth_disable();
}

static void sens_power_up(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_psc_sens_enable();
    hal_cmu_sens_clock_enable();
    hal_cmu_sens_reset_clear();
}

static void sens_power_down(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

    hal_cmu_sens_reset_set();
    hal_cmu_sens_clock_disable();
    hal_psc_sens_disable();
}

static void sys_power_up(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

#ifndef PROGRAMMER
    hal_psc_sys_enable();
    hal_cmu_m55_clock_enable();
    hal_cmu_m55_reset_clear();
#endif
}

static void sys_power_down(void)
{
    SHM_TRACE(0, "[%s]:", __func__);

#ifndef PROGRAMMER
    hal_cmu_m55_reset_set();
    hal_cmu_m55_clock_disable();
    hal_psc_sys_disable();
#endif
}

void shm_scene_power_off_all(void)
{
    btc_power_down();
    bth_power_down();
    sens_power_down();
    sys_power_down();
}

void hal_cmu_sys_ram_active_cfg(uint32_t map, int pd);
void hal_cmu_sys_ram_sleep_cfg(uint32_t map, int pd);

void shm_scene_power_up(void)
{
    uint32_t addr;

    addr = 0x40085168;
    *(volatile uint32_t *)addr = 0xCA0007FF;
//    hal_cmu_sys_ram_active_cfg(0, true);
//    hal_cmu_sys_ram_sleep_cfg(0, true);
}

static uint8_t shm_scn_tws_btc[] = {
    MEM_OWNER_BTH,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
    MEM_OWNER_BTC,
};

static uint8_t shm_scn_tws_bth[] = {
    MEM_OWNER_BTH,
    MEM_OWNER_BTH,
    MEM_OWNER_BTH,
    MEM_OWNER_BTH,
    MEM_OWNER_SYS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
};

static uint8_t shm_scn_wth_bth[] = {
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
    MEM_OWNER_SENS,
};

static uint8_t shm_scn_wth_max[] = {
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_SYS,
    MEM_OWNER_NUL,
    MEM_OWNER_NUL,
    MEM_OWNER_NUL,
};

void shm_power_set(enum SHM_PWR_DOMAIN_T domain, uint32_t user, bool on)
{
    uint32_t lock;

    SHM_TRACE(0, "[%s]: domain=%d, user=%d, on=%d", __func__, domain, user, on);

    lock = int_lock();
    if (domain == SHM_PWR_DOMAIN_BTH) {
        if (on) {
            if (bth_pwr_user_map == 0) {
                bth_power_up();
            }
            bth_pwr_user_map |= (1<<user);
        } else {
            bth_pwr_user_map &= ~(1<<user);
            if (bth_pwr_user_map == 0) {
                bth_power_down();
            }
        }
    } else if (domain == SHM_PWR_DOMAIN_BTC) {
        if (on) {
            if (btc_pwr_user_map == 0) {
                btc_power_up();
            }
            btc_pwr_user_map |= (1<<user);
        } else {
            btc_pwr_user_map &= ~(1<<user);
            if (btc_pwr_user_map == 0) {
                btc_power_down();
            }
        }
    } else if (domain == SHM_PWR_DOMAIN_SENS) {
        if (on) {
            if (sens_pwr_user_map == 0) {
                sens_power_up();
            }
            sens_pwr_user_map |= (1<<user);
        } else {
            sens_pwr_user_map &= ~(1<<user);
            if (sens_pwr_user_map == 0) {
                sens_power_down();
            }
        }
    } else if (domain == SHM_PWR_DOMAIN_SYS) {
        if (on) {
            if (sys_pwr_user_map == 0) {
                sys_power_up();
            }
            sys_pwr_user_map |= (1<<user);
        } else {
            sys_pwr_user_map &= ~(1<<user);
            if (sys_pwr_user_map == 0) {
                sys_power_down();
            }
        }
    }
    int_unlock(lock);
    SHM_TRACE(0, "bth_pwr_user_map=%x", bth_pwr_user_map);
    SHM_TRACE(0, "btc_pwr_user_map=%x", btc_pwr_user_map);
    SHM_TRACE(0, "sens_pwr_user_map=%x", sens_pwr_user_map);
    SHM_TRACE(0, "sys_pwr_user_map=%x", sys_pwr_user_map);
}

static void scn_tws_btc_power_up(void)
{
    shm_power_set(SHM_PWR_DOMAIN_BTC, SHM_SCN_TWS_BTC, true);
    shm_power_set(SHM_PWR_DOMAIN_BTH, SHM_SCN_TWS_BTC, true);
}

static void scn_tws_btc_power_down(void)
{
    shm_power_set(SHM_PWR_DOMAIN_BTC, SHM_SCN_TWS_BTC, false);
    shm_power_set(SHM_PWR_DOMAIN_BTH, SHM_SCN_TWS_BTC, false);
}

static void scn_tws_bth_power_up(void)
{
    shm_power_set(SHM_PWR_DOMAIN_BTH,  SHM_SCN_TWS_BTH, true);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_TWS_BTH, true);
}

static void scn_tws_bth_power_down(void)
{
    shm_power_set(SHM_PWR_DOMAIN_BTH,  SHM_SCN_TWS_BTH, false);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_TWS_BTH, false);
}

static void scn_wth_bth_power_up(void)
{
    shm_power_set(SHM_PWR_DOMAIN_SYS,  SHM_SCN_WTH_BTH, true);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_WTH_BTH, true);
}

static void scn_wth_bth_power_down(void)
{
    shm_power_set(SHM_PWR_DOMAIN_SYS,  SHM_SCN_WTH_BTH, false);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_WTH_BTH, false);
}

static void scn_wth_max_power_up(void)
{
    shm_power_set(SHM_PWR_DOMAIN_SYS,  SHM_SCN_WTH_MAX, true);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_WTH_MAX, true);
}

static void scn_wth_max_power_down(void)
{
    shm_power_set(SHM_PWR_DOMAIN_SYS,  SHM_SCN_WTH_MAX, false);
    shm_power_set(SHM_PWR_DOMAIN_SENS, SHM_SCN_WTH_MAX, false);
}

static struct shm_scene_ops_t scn_ops[] = {
    {
        .scn_id = SHM_SCN_TWS_BTC,
        .scn_cfg = shm_scn_tws_btc,
        .power_up = scn_tws_btc_power_up,
        .power_down = scn_tws_btc_power_down,
    },
    {
        .scn_id = SHM_SCN_TWS_BTH,
        .scn_cfg = shm_scn_tws_bth,
        .power_up = scn_tws_bth_power_up,
        .power_down = scn_tws_bth_power_down,
    },
    {
        .scn_id = SHM_SCN_WTH_BTH,
        .scn_cfg = shm_scn_wth_bth,
        .power_up = scn_wth_bth_power_up,
        .power_down = scn_wth_bth_power_down,
    },
    {
        .scn_id = SHM_SCN_WTH_MAX,
        .scn_cfg = shm_scn_wth_max,
        .power_up = scn_wth_max_power_up,
        .power_down = scn_wth_max_power_down,
    },
};

struct shm_scene_ops_t *shm_get_scene_ops(enum SHM_SCN_T scn)
{
    uint32_t i;

    for(i = 0; i < ARRAY_SIZE(scn_ops); i++) {
        if (scn_ops[i].scn_id == scn) {
            return &scn_ops[i];
        }
    }
    return NULL;
}

#endif
