/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpc.h"
#include "mpc_arm.h"
#include "reg_page_spy.h"

#ifdef CHIP_SUBSYS_BTH

struct BTH_RAM_INFO_T {
    uint32_t mpc_base;
    uint32_t ram_base;
    uint32_t ram_end;
};

static const struct BTH_RAM_INFO_T bth_ram_list[] = {
    { BTH_MPC_SRAM0_BASE, BTH_RAM0_BASE, BTH_RAM1_BASE, },
    { BTH_MPC_SRAM1_BASE, BTH_RAM1_BASE, BTH_RAM2_BASE, },
    { BTH_MPC_SRAM2_BASE, BTH_RAM2_BASE, BTH_RAM3_BASE, },
    { BTH_MPC_SRAM3_BASE, BTH_RAM3_BASE, BTH_RAM4_BASE, },
    { BTH_MPC_SRAM4_BASE, BTH_RAM4_BASE, BTH_RAM5_BASE, },
    { BTH_MPC_SRAM5_BASE, BTH_RAM5_BASE, BTH_RAM6_BASE, },
    { BTH_MPC_SRAM6_BASE, BTH_RAM6_BASE, BTH_RAM7_BASE, },
#if (BTH_RAM7_BASE < RAM_NS_BASE)
    { BTH_MPC_SRAM7_BASE, BTH_RAM7_BASE, BTH_RAM8_BASE, },
#endif
#if (BTH_RAM8_BASE < RAM_NS_BASE)
    { BTH_MPC_SRAM8_BASE, BTH_RAM8_BASE, BTH_RAM_END,   },
#endif
};

static void mpc_bth_sram_setup(void)
{
    uint32_t i;

    hal_cmu_mpc_ram_clock_set_mode(true);

    for (i = 0; i < ARRAY_SIZE(bth_ram_list); i++) {
        mpc_arm_config(bth_ram_list[i].mpc_base, bth_ram_list[i].ram_base, bth_ram_list[i].ram_end,
            RAM_NS_BASE, RAM_NS_BASE + RAM_NS_SIZE);
    }

#if (BTH_RAM7_BASE >= RAM_NS_BASE)
    // Bypass MPC
    ((struct PAGE_SPY_T *)BTH_SPY_SRAM7_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
#endif
#if (BTH_RAM8_BASE >= RAM_NS_BASE)
    // Bypass MPC
    ((struct PAGE_SPY_T *)BTH_SPY_SRAM8_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
#endif

    hal_cmu_mpc_ram_clock_set_mode(false);
}

static void mpc_bth_flash_setup(void)
{
    mpc_arm_config(BTH_MPC_FLASH0_BASE, 0, FLASH_SIZE, FLASH_S_SIZE, FLASH_SIZE);
}

void mpc_setup_bth(void)
{
    mpc_bth_sram_setup();

    mpc_bth_flash_setup();
}

#else // !CHIP_SUBSYS_BTH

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
    { HAL_CMU_AXI_CLK_SRAM3, MPC_SRAM3_BASE, SPY_SRAM3_BASE, SYS_RAM3_BASE, SYS_RAM4_BASE, },
    { HAL_CMU_AXI_CLK_SRAM4, MPC_SRAM4_BASE, SPY_SRAM4_BASE, SYS_RAM4_BASE, SYS_RAM5_BASE, },
    { HAL_CMU_AXI_CLK_SRAM5, MPC_SRAM5_BASE, SPY_SRAM5_BASE, SYS_RAM5_BASE, SYS_RAM6_BASE, },
    { HAL_CMU_AXI_CLK_SRAM6, MPC_SRAM6_BASE, SPY_SRAM6_BASE, SYS_RAM6_BASE, SYS_RAM7_BASE, },
    { HAL_CMU_AXI_CLK_SRAM7, MPC_SRAM7_BASE, SPY_SRAM7_BASE, SYS_RAM7_BASE, SYS_RAM_END,   },
};

static void mpc_sys_sram_setup(void)
{
    uint32_t i;

    for (i = 0; i < ARRAY_SIZE(sys_ram_list); i++) {
        hal_cmu_axi_clock_set_mode(sys_ram_list[i].clk_id, true);

        mpc_arm_config(sys_ram_list[i].mpc_base, sys_ram_list[i].ram_base, sys_ram_list[i].ram_end,
            SYS_RAM_NS_BASE, SYS_RAM_NS_BASE + SYS_RAM_NS_SIZE);

        // Error response
        ((struct PAGE_SPY_T *)sys_ram_list[i].spy_base)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;

        hal_cmu_axi_clock_set_mode(sys_ram_list[i].clk_id, false);
    }
}

static void mpc_sys_psram_setup(void)
{
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM0, true);

    mpc_arm_config(MPC_PSRAM0_BASE, 0, PSRAM_SIZE, PSRAM_S_SIZE, PSRAM_SIZE);

    // Error response
    ((struct PAGE_SPY_T *)SPY_PSRAM0_BASE)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_PSRAM0, false);
}

static void mpc_sys_flash_setup(void)
{
    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_FLASH, true);

    mpc_arm_config(MPC_FLASH0_BASE, 0, FLASH_SIZE, FLASH_S_SIZE, FLASH_SIZE);

    // Error response
    ((struct PAGE_SPY_T *)SPY_FLASH0_BASE)->REG_000 |= PAGE_SPY_CFG_SEC_RESP;

    hal_cmu_axi_clock_set_mode(HAL_CMU_AXI_CLK_FLASH, false);
}

void tz_TGU_setup (void)
{
    uint32_t val;
    uint32_t addr;
    uint32_t block_size, block_num;

    val = *(volatile uint32_t *)(ITGU_BASE + 4);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x10000
    block_num = (val >> 8)&0xF;
    //ASSERT(block_num == 4, "error block num:%d", block_num);
    block_num = 1 << block_num;
    //TRACE(0, "ITGU block_size:0x%x block_num:0x%x", block_size, block_num);
    //setup ns ITCM region
    for (addr = RAMX_NS_BASE - M55_ITCM_START;
        addr < RAMX_NS_BASE + RAMX_NS_SIZE - M55_ITCM_START; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_offset;
        bit_offset = addr / block_size;
        ASSERT(bit_offset <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        reg_offset = 4 * (bit_offset / 32) + 0x10;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(ITGU_BASE + reg_offset) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)ITGU_BASE = 0x3;

    val = *(volatile uint32_t *)(DTGU_BASE + 4);
    block_size = val & 0xF;
    block_size = 1 << (5 + block_size); //0x10000
    block_num = (val >> 8) & 0xF;
    block_num = 1 << block_num;
    //TRACE(0, "DTGU block_size:0x%x block_num:0x%x", block_size, block_num);
    //setup ns DTCM region
    for (addr = RAM_NS_BASE - M55_DTCM_START;
        addr < RAM_NS_BASE + RAM_NS_SIZE - M55_DTCM_START; addr += block_size) {
        //TRACE(0, "addr:0x%x", addr);
        uint32_t bit_offset;
        uint32_t reg_offset;
        bit_offset = addr / block_size;
        ASSERT(bit_offset <= block_num, "Error, addr:0x%x, block_size:0x%x, block_num:0x%x",
            addr, block_size, block_num);
        reg_offset = 4 * (bit_offset / 32) + 0x10;
        bit_offset = bit_offset % 32;
        *(volatile uint32_t *)(DTGU_BASE + reg_offset) |= (1UL << bit_offset);
    }
    *(volatile uint32_t *)DTGU_BASE = 0x3;
}

void mpc_setup_sys(void)
{
    tz_TGU_setup();

    mpc_sys_sram_setup();

    mpc_sys_psram_setup();

    mpc_sys_flash_setup();
}

#endif // !CHIP_SUBSYS_BTH

void mpc_setup_internal(void)
{
#ifdef CHIP_SUBSYS_BTH
    mpc_setup_bth();
#else
    mpc_setup_sys();
#endif
}

#ifdef CORE_SLEEP_POWER_DOWN
static int mpc_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    if (state == HAL_PM_STATE_POWER_DOWN_WAKEUP) {
        mpc_setup_internal();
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
