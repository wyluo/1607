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
#ifndef __HAL_PSC_BEST1702_H__
#define __HAL_PSC_BEST1702_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"
#include "hal_gpio.h"

enum HAL_PSC_DISPLAY_MOD_T {
    HAL_PSC_DISPLAY_MOD_IMGDMA = 0,
    HAL_PSC_DISPLAY_MOD_GPU,
    HAL_PSC_DISPLAY_MOD_LCDC,
    HAL_PSC_DISPLAY_MOD_QSPI,
    HAL_PSC_DISPLAY_MOD_DSI,
    HAL_PSC_DISPLAY_MOD_PNG,
    HAL_PSC_DISPLAY_MOD_JPEG,
    HAL_PSC_DISPLAY_MOD_DSI1,
    HAL_PSC_DISPLAY_MOD_GAMU,

    HAL_PSC_DISPLAY_MOD_QTY,
    HAL_PSC_DISPLAY_MOD_ALL = HAL_PSC_DISPLAY_MOD_QTY,
};

enum HAL_PSC_MEM_MOD_T {
    HAL_PSC_MEM_MOD_PSRAM0 = 0,
    HAL_PSC_MEM_MOD_PSRAM1,
    HAL_PSC_MEM_MOD_PS0_MMU,
    HAL_PSC_MEM_MOD_PS1_MMU,

    HAL_PSC_MEM_MOD_QTY,
    HAL_PSC_MEM_MOD_ALL = HAL_PSC_MEM_MOD_QTY,
};

enum HAL_PSC_SYS_USER_T {
    HAL_PSC_SYS_USER_M55C0,
    HAL_PSC_SYS_USER_M55C1,
    HAL_PSC_SYS_USER_M55C2,
    HAL_PSC_SYS_USER_M55C3,
    HAL_PSC_SYS_USER_DSPC0,

    HAL_PSC_SYS_USER_QTY,
};

enum HAL_PSC_HP_USER_T {
    HAL_PSC_HP_USER_M55C3,
    HAL_PSC_HP_USER_DSPC0,
    HAL_PSC_HP_USER_U55,
    HAL_PSC_HP_USER_CVA,

    HAL_PSC_HP_USER_QTY,
};

enum HAL_PSC_SHR_RAM_PD_CFG_T {
    HAL_PSC_SHR_RAM_FORCE_PU = 0,
    HAL_PSC_SHR_RAM_FORCE_PD,
    HAL_PSC_SHR_RAM_SLEEP_PU,
    HAL_PSC_SHR_RAM_SLEEP_PD,
};

void hal_psc_ram_ret_during_reset(void);

void hal_psc_sys_enable(enum HAL_PSC_SYS_USER_T user);

void hal_psc_sys_disable(enum HAL_PSC_SYS_USER_T user);

void hal_psc_sys_m55_enable(void);

void hal_psc_sys_m55_disable(void);

void hal_psc_sys_m55c1_enable(void);

void hal_psc_sys_m55c1_disable(void);

void hal_psc_sys_m55c2_enable(void);

void hal_psc_sys_m55c2_disable(void);

void hal_psc_sys_m55c3_enable(void);

void hal_psc_sys_m55c3_disable(void);

void hal_psc_hp_cva_enable(void);

void hal_psc_hp_cva_disable(void);

void hal_psc_hp_u55_enable(void);

void hal_psc_hp_u55_disable(void);

void hal_psc_hp_powerdown(void);

void hal_psc_sys_dsp_enable(void);

void hal_psc_sys_dsp_disable(void);

void hal_psc_boot_entry_bth_enable(void);

void hal_psc_bth_enable(void);

void hal_psc_bth_disable(void);

void hal_psc_bth_c1_enable(void);

void hal_psc_bth_c1_disable(void);

void hal_psc_display_enable(enum HAL_PSC_DISPLAY_MOD_T mod);

void hal_psc_display_disable(enum HAL_PSC_DISPLAY_MOD_T mod);

void hal_psc_mem_enable(void);

void hal_psc_mem_disable(void);

void hal_psc_usb_enable(void);

void hal_psc_usb_disable(void);

void hal_psc_usbpll_enable(void);

void hal_psc_usbpll_disable(void);

void hal_psc_emmc_enable(void);

void hal_psc_emmc_disable(void);

void hal_psc_gpio_irq_enable(enum HAL_GPIO_PIN_T pin);

void hal_psc_gpio_irq_disable(enum HAL_GPIO_PIN_T pin);

uint32_t hal_psc_gpio_irq_get_status(uint32_t *status, uint32_t cnt);

uint32_t hal_psc_get_power_loop_cycle_cnt(void);

void hal_psc_core_init_ram_ret_mask(void);

void hal_psc_core_ram_pd_sleep(void);

void hal_psc_core_ram_pd_wakeup(void);

void hal_psc_core_ram_ret_sleep(void);

uint32_t hal_psc_sys_get_shared_ram_mask(uint32_t base, uint32_t size);

void hal_psc_bthc0_ram_pd_sleep(void);

void hal_psc_bthc0_ram_pd_wakeup(void);

void hal_psc_bthc0_ram_ret_sleep(void);

void hal_psc_bthc1_ram_pd_sleep(void);

void hal_psc_bthc1_ram_pd_wakeup(void);

void hal_psc_bthc1_ram_ret_sleep(void);

void hal_psc_btc_ram_pd_sleep(void);

void hal_psc_btc_ram_ret_sleep(void);

uint32_t hal_psc_btc_dpd_ram_enable(uint32_t map);

void hal_psc_btc_dpd_ram_disable(uint32_t sleep_cfg);

void hal_psc_m55c0_ram_pd_sleep(void);

void hal_psc_m55c0_ram_pd_wakeup(void);

void hal_psc_m55c0_ram_ret_sleep(void);

void hal_psc_m55c1_ram_pd_sleep(void);

void hal_psc_m55c1_ram_pd_wakeup(void);

void hal_psc_m55c1_ram_ret_sleep(void);

void hal_psc_m55c2_ram_pd_sleep(void);

void hal_psc_m55c2_ram_pd_wakeup(void);

void hal_psc_m55c2_ram_ret_sleep(void);

void hal_psc_m55c3_ram_pd_sleep(void);

void hal_psc_m55c3_ram_pd_wakeup(void);

void hal_psc_m55c3_ram_ret_sleep(void);

void hal_psc_m55c3_ram_ret_wakeup(void);

void hal_psc_hifi4_ram_pd_sleep(void);

void hal_psc_hifi4_ram_pd_wakeup(void);

void hal_psc_hifi4_ram_ret_sleep(void);

void hal_cmu_hp_core3_ram_ret_cfg(int ret);

void hal_cmu_hp_core3_ram_pd_cfg(int pd);

void hal_cmu_hp_dsp_ram_pd_cfg(int pd);

int hal_psc_hp_dsp_state_idle(void);

void hal_cmu_hp_dsp_ram_pd_cfg(int pd);

void hal_psc_sys_dsp_auto_power_down(void);

void hal_psc_hp_auto_power_down(void);

int hal_psc_hp_main_state_idle(void);

void hal_psc_hp_enable(enum HAL_PSC_HP_USER_T user);

void hal_psc_hp_disable(enum HAL_PSC_HP_USER_T user);

void hal_psc_update_power_timer(int sleep_rc, unsigned rc_clock_mhz);

int hal_psc_m55_shr_ram_pd_dr(uint32_t start, uint32_t size);

int hal_psc_m55_shr_ram_pu_dr(uint32_t start, uint32_t size);

int hal_psc_m55_shr_ram_pd_auto(uint32_t start, uint32_t size);

void hal_cmu_sys_ram_sleep_cfg(uint64_t map, int pd);

void hal_cmu_sys_ram_active_cfg(uint64_t map, int pd);

void hal_cmu_sys_sram6_active_cfg(void);

void hal_cmu_sys_core_cache_active_cfg(uint32_t map, int pd);

void hal_cmu_sys_core_cache_sleep_cfg(uint32_t map, int pd);

void hal_psc_shr_ram_sleep_cfg(uint32_t map, enum HAL_PSC_SHR_RAM_PD_CFG_T cfg);

#ifdef __cplusplus
}
#endif

#endif

