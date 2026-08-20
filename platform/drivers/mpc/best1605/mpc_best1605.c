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
#include "cmsis.h"
#include "plat_addr_map.h"
#include "hal_cmu.h"
#include "hal_sec.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpc.h"
#include "mpc_arm.h"
#include "partition_ARMCM.h"

static void mpc_sys_sram0_setup(void)
{
    uint32_t val;
    uint32_t addr;
    uint32_t block_size, block_num;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM0, true);

    *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x0) &= ~( 1<<8 );
    val = *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x14);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x20000
    val = *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x10);
    block_num = 32 * (val + 1);
    //TRACE(0, "%s, block_size:0x%x, block_num:0x%x", __func__, block_size, block_num);
    for (addr = SYS_RAM0_NS_BASE - SYS_RAM0_BASE;
        addr < SYS_RAM0_NS_BASE + SYS_RAM0_NS_SIZE - SYS_RAM0_BASE; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_idx;
        bit_offset = addr / block_size;
        reg_idx = bit_offset / 32;
        ASSERT(reg_idx <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x18) = reg_idx;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x1c) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)(MPC_SRAM0_BASE + 0x0) |= (1 << 31); //lock down
    *(volatile uint32_t *)(SPY_SRAM0_BASE + 0x0) |= (1 << 2);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM0, false);
}

static void mpc_sys_sram1_setup(void)
{
    uint32_t val;
    uint32_t addr;
    uint32_t block_size, block_num;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM1, true);

    *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x0) &= ~( 1<<8 );
    val = *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x14);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x20000
    val = *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x10);
    block_num = 32 * (val + 1);
    //TRACE(0, "%s, block_size:0x%x, block_num:0x%x", __func__, block_size, block_num);
    for (addr = SYS_RAM1_NS_BASE - SYS_RAM1_BASE;
        addr < SYS_RAM1_NS_BASE + SYS_RAM1_NS_SIZE - SYS_RAM1_BASE; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_idx;
        bit_offset = addr / block_size;
        reg_idx = bit_offset / 32;
        ASSERT(reg_idx <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x18) = reg_idx;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x1c) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)(MPC_SRAM1_BASE + 0x0) |= (1 << 31); //lock down
    *(volatile uint32_t *)(SPY_SRAM1_BASE + 0x0) |= (1 << 2);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM1, false);
}

static void mpc_sys_sram2_setup(void)
{
    uint32_t val;
    uint32_t addr;
    uint32_t block_size, block_num;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM2, true);

    *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x0) &= ~( 1<<8 );
    val = *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x14);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x20000
    val = *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x10);
    block_num = 32 * (val + 1);
    //TRACE(0, "%s, block_size:0x%x, block_num:0x%x", __func__, block_size, block_num);
    for (addr = SYS_RAM2_NS_BASE - SYS_RAM2_BASE;
        addr < SYS_RAM2_NS_BASE + SYS_RAM2_NS_SIZE - SYS_RAM2_BASE; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_idx;
        bit_offset = addr / block_size;
        reg_idx = bit_offset / 32;
        ASSERT(reg_idx <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x18) = reg_idx;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x1c) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)(MPC_SRAM2_BASE + 0x0) |= (1 << 31); //lock down
    *(volatile uint32_t *)(SPY_SRAM2_BASE + 0x0) |= (1 << 2);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM2, false);
}

static void mpc_sys_sram3_setup(void)
{
    uint32_t val;
    uint32_t addr;
    uint32_t block_size, block_num;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM3, true);

    *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x0) &= ~( 1<<8 );
    val = *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x14);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x20000
    val = *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x10);
    block_num = 32 * (val + 1);
    //TRACE(0, "%s, block_size:0x%x, block_num:0x%x", __func__, block_size, block_num);
    for (addr = SYS_RAM3_NS_BASE - SYS_RAM3_BASE;
        addr < SYS_RAM3_NS_BASE + SYS_RAM3_NS_SIZE - SYS_RAM3_BASE; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_idx;
        bit_offset = addr / block_size;
        reg_idx = bit_offset / 32;
        ASSERT(reg_idx <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x18) = reg_idx;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x1c) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)(MPC_SRAM3_BASE + 0x0) |= (1 << 31); //lock down
    *(volatile uint32_t *)(SPY_SRAM3_BASE + 0x0) |= (1 << 2);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_SRAM3, false);
}

static void mpc_sys_apsram0_setup(void)
{
#if defined(APSRAM_ENABLE)
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM1_0, true);

#if defined(APSRAM_USE_PSRAM_CFG)
    mpc_arm_config(MPC_PSRAM1_S0_BASE, 0, PSRAM_SIZE, 0, PSRAM_S_SIZE);
#else
    mpc_arm_config(MPC_PSRAM1_S0_BASE, 0, APSRAM_SIZE, 0, APSRAM_S_SIZE);
#endif

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM1_0, false);
#endif
}

static void mpc_sys_apsram1_setup(void)
{
#if defined(APSRAM_ENABLE)
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM1_1, true);

#if defined(APSRAM_USE_PSRAM_CFG)
    mpc_arm_config(MPC_PSRAM1_S1_BASE, 0, PSRAM_SIZE, 0, PSRAM_S_SIZE);
#else
    mpc_arm_config(MPC_PSRAM1_S1_BASE, 0, APSRAM_SIZE, 0, APSRAM_S_SIZE);
#endif

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM1_1, false);
#endif
}

static void mpc_sys_psram0_setup(void)
{
#if defined(PSRAM_ENABLE) && !defined(APSRAM_USE_PSRAM_CFG)
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM_0, true);

    mpc_arm_config(MPC_PSRAM_S0_BASE, 0, PSRAM_SIZE, 0, PSRAM_S_SIZE);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM_0, false);
#endif
}

static void mpc_sys_psram1_setup(void)
{
#if defined(PSRAM_ENABLE) && !defined(APSRAM_USE_PSRAM_CFG)
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM_1, true);

    mpc_arm_config(MPC_PSRAM_S1_BASE, 0, PSRAM_SIZE, 0, PSRAM_S_SIZE);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM_1, false);
#endif
}

static void mpc_sys_flash_setup(void)
{
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_FLASH, true);

    mpc_arm_config(MPC_FLASH_BASE, 0, FLASH_SIZE, 0, FLASH_S_SIZE);

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_FLASH, false);
}

static void mpc_setup_internal(void)
{
    TZ_TGU_Setup();

    mpc_sys_sram0_setup();
    mpc_sys_sram1_setup();
    mpc_sys_sram2_setup();
    mpc_sys_sram3_setup();

    mpc_sys_apsram0_setup();
    mpc_sys_apsram1_setup();

    mpc_sys_psram0_setup();
    mpc_sys_psram1_setup();

    mpc_sys_flash_setup();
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
