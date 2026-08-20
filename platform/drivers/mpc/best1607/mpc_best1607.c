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
#include "plat_types.h"
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpc.h"
#include "mpc_arm.h"
#include "partition_ARMCM.h"
#include "reg_page_spy.h"

struct SYS_RAM_INFO_T {
    enum HAL_CMU_AXI_CLK_ID_T clk_id;
    uint32_t mpc_base;
    uint32_t spy_base;
    uint32_t ram_base;
    uint32_t ram_end;
};

static const struct SYS_RAM_INFO_T sys_ram_list[] = {
    { HAL_CMU_AXI_CLK_SRAM0, MPC_SRAM0_BASE, SPY_SRAM0_BASE, SYS_RAM0_BASE, SYS_RAM1_BASE, },
    { HAL_CMU_AXI_CLK_SRAM1, MPC_SRAM1_BASE, SPY_SRAM1_BASE, SYS_RAM1_BASE, SYS_RAM2_BASE, },
    { HAL_CMU_AXI_CLK_SRAM2, MPC_SRAM2_BASE, SPY_SRAM2_BASE, SYS_RAM2_BASE, SYS_RAM3_BASE, },
    { HAL_CMU_AXI_CLK_SRAM3, MPC_SRAM3_BASE, SPY_SRAM3_BASE, SYS_RAM3_BASE - 0x80000, SYS_RAM_END, },
};

static void mpc_sys_sram_setup(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(sys_ram_list); i++) {
        hal_cmu_axi_clock_set_force(sys_ram_list[i].clk_id, true);

        mpc_arm_config(sys_ram_list[i].mpc_base, sys_ram_list[i].ram_base, sys_ram_list[i].ram_end,
            RAM_S_TO_NS(SYS_RAM_S_BASE), RAM_S_TO_NS(SYS_RAM_S_BASE) + SYS_RAM_S_SIZE);

        // Error response
        ((struct PAGE_SPY_T *)sys_ram_list[i].spy_base)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;
        // not bypass security check
        ((struct PAGE_SPY_T *)sys_ram_list[i].spy_base)->REG_000 &= ~PAGE_SPY_CFG_NONSEC_BYPASS;

        hal_cmu_axi_clock_set_force(sys_ram_list[i].clk_id, false);
    }
}

static void mpc_sys_apsram_setup(void)
{
#ifdef APSRAM_ENABLE
    hal_cmu_axi_clock_set_force(HAL_CMU_AXI_CLK_PSRAM0, true);
    hal_cmu_clock_set_mode(HAL_CMU_MOD_Q_APSRAM, HAL_CMU_CLK_MANUAL);

    mpc_arm_config(MPC_APSRAM_BASE, 0, PSRAM_SIZE, 0, PSRAM_S_SIZE);

    // Error response
    ((struct PAGE_SPY_T *)SPY_APSRAM_BASE)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;

    hal_cmu_clock_set_mode(HAL_CMU_MOD_Q_APSRAM, HAL_CMU_CLK_AUTO);
    hal_cmu_axi_clock_set_force(HAL_CMU_AXI_CLK_PSRAM0, false);
#endif
}

static void mpc_sys_flash_setup(void)
{
    hal_cmu_axi_clock_set_force(HAL_CMU_AXI_CLK_FLASH, true);
    hal_cmu_clock_set_mode(HAL_CMU_MOD_H_REAL_FLASH0, HAL_CMU_CLK_MANUAL);

    mpc_arm_config(MPC_FLASH0_BASE, 0, FLASH_SIZE, 0, FLASH_S_SIZE);

    // Error response
    ((struct PAGE_SPY_T *)SPY_FLASH0_BASE)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;
    // not bypass security check
    ((struct PAGE_SPY_T *)SPY_FLASH0_BASE)->REG_000 &= ~PAGE_SPY_CFG_NONSEC_BYPASS;

    hal_cmu_clock_set_mode(HAL_CMU_MOD_H_REAL_FLASH0, HAL_CMU_CLK_AUTO);
    hal_cmu_axi_clock_set_force(HAL_CMU_AXI_CLK_FLASH, false);
}

static void ppc_sys_setup(void)
{
    uint32_t i;
    struct PAGE_SPY_T *ppc;
    uint32_t mode;

    mode = hal_cmu_axi_clock_mode_all_manual();
    __DSB();

    static const uint32_t ns_ppc_base[] = {
        PPC_SPY_WF_X2H_BASE, PPC_SPY_BTC_X2H_BASE,
        PPC_SPY_CODEC_BASE,
    };

    // Bypass security check -- all can be accessed
    for (i = 0; i < ARRAY_SIZE(ns_ppc_base); i++) {
        ppc = (struct PAGE_SPY_T *)ns_ppc_base[i];
        ppc->REG_000 |= PAGE_SPY_CFG_NONSEC_BYPASS;
    }

    __DSB();
    hal_cmu_axi_clock_mode_restore(mode);
}

static void mpc_setup_internal(void)
{
    TZ_TGU_Setup();

    mpc_sys_sram_setup();

    mpc_sys_apsram_setup();

    mpc_sys_flash_setup();

    ppc_sys_setup();
}

#ifdef CORE_SLEEP_POWER_DOWN
static int mpc_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    if (state == HAL_PM_STATE_POWER_DOWN_WAKEUP) {
        mpc_setup_internal();
        TZ_SAU_Ctrl_Init();
    }

    return 0;
}
#endif

int mpc_init(void)
{
#ifdef CORE_SLEEP_POWER_DOWN
    hal_pm_notif_register(HAL_PM_USER_HAL, mpc_pm_notif_handler);
#endif

    mpc_setup_internal();

    TRACE(0, "MPC init successfully");
    return 0;
}
