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
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_chipid.h"
#include "hal_gpio.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include CHIP_SPECIFIC_HDR(reg_psc)

// #define MCU_RAM_CE_ALWAYS_ON

#define PSC_WRITE_ENABLE                    0xCAFE0000

enum PSC_INTR_MASK3_T {
    PSC_INTR_MASK3_GPIO2_15_0   = (0xFFFF << 0),
    PSC_INTR_MASK3_TIMER0       = (1 << 16),
    PSC_INTR_MASK3_MCU2AON      = (1 << 17),
    PSC_INTR_MASK3_WDT          = (1 << 18),
    PSC_INTR_MASK3_INTPMU       = (1 << 19),
    PSC_INTR_MASK3_CHARGER      = (1 << 20),
    PSC_INTR_MASK3_CODEC        = (1 << 21),
    PSC_INTR_MASK3_WAKEUP_BT    = (1 << 22),
    PSC_INTR_MASK3_TIMER1       = (1 << 23),
    PSC_INTR_MASK3_WAKEUP_MCU   = (1 << 24),
};

static struct AONPSC_T * const psc = (struct AONPSC_T *)AON_PSC_BASE;

POSSIBLY_UNUSED
static volatile uint32_t * const m33c0_gpio_irq_mask[] = {
    &psc->REG_0D4, &psc->REG_0D8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m33c1_gpio_irq_mask[] = {
    &psc->REG_0DC, &psc->REG_0E0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m33c2_gpio_irq_mask[] = {
    &psc->REG_0E4, &psc->REG_0E8,
};

static uint16_t BOOT_BSS_LOC m33_shr_ram_map[3] = {0};

void hal_psc_jtag_select_mcu(void)
{
    psc->REG_064 &= ~PSC_AON_CODEC_RESERVED(1 << 3);
    psc->REG_064 |= PSC_AON_CODEC_RESERVED(1 << 2);
}

void hal_psc_jtag_select_bt(void)
{
    psc->REG_064 &= ~PSC_AON_CODEC_RESERVED(1 << 3);
    psc->REG_064 &= ~PSC_AON_CODEC_RESERVED(1 << 2);
}

void hal_psc_jtag_select_sens(void)
{
    psc->REG_064 |= PSC_AON_CODEC_RESERVED(1 << 3);
}

void BOOT_TEXT_FLASH_LOC hal_psc_init(void)
{
    uint32_t mcu_wake_mask = 0;
    uint32_t reg_07c;
    uint32_t reg_0b0;
    uint32_t reg_0b8;
    uint32_t reg_0fc;
    uint32_t reg_0f8;
    uint32_t reg_004;
    uint16_t ram_map;

    mcu_wake_mask |= PSC_INTR_MASK3_MCU2AON | PSC_INTR_MASK3_WDT | PSC_INTR_MASK3_INTPMU | PSC_INTR_MASK3_CODEC;

    // Setup MCU wakeup mask
    psc->REG_080 = 0;
    psc->REG_084 = 0;
    psc->REG_088 = PSC_INTR_MASK3_TIMER0 | PSC_INTR_MASK3_TIMER1 | PSC_INTR_MASK3_WAKEUP_MCU | mcu_wake_mask;

    // Setup BT wakeup mask
    psc->REG_098 = 0;
    psc->REG_09C = 0;
    psc->REG_0A0 = PSC_INTR_MASK3_WAKEUP_BT;

    // Setup power down/up timer
    psc->REG_008 = PSC_AON_MCU_POWERDN_TIMER4(3) | PSC_AON_MCU_POWERDN_TIMER5(0);
    psc->REG_00C = PSC_AON_MCU_POWERUP_TIMER2(0)| PSC_AON_MCU_POWERUP_TIMER4(0xa);

    psc->REG_048 = SET_BITFIELD(psc->REG_048, PSC_AON_MCU_RETMEM_PE_POWERDN_TIMER1, 0);

    reg_0b8 = psc->REG_0B8;
    reg_0b8 |= PSC_AON_SRAM0_ISO_EN_REG | PSC_AON_SRAM1_ISO_EN_REG | PSC_AON_SRAM2_ISO_EN_REG | PSC_AON_SRAM3_ISO_EN_REG;
    reg_0b8 &= ~(PSC_AON_SRAM0_ISO_EN_DR | PSC_AON_SRAM1_ISO_EN_DR | PSC_AON_SRAM2_ISO_EN_DR | PSC_AON_SRAM3_ISO_EN_DR);
    psc->REG_0B8 = PSC_WRITE_ENABLE | reg_0b8;

    reg_07c = psc->REG_07C;
    reg_07c |= PSC_AON_SRAM4_ISO_EN_REG | PSC_AON_SRAM5_ISO_EN_REG | PSC_AON_SRAM6_ISO_EN_REG | PSC_AON_MCU_RETMEM_ISO_EN_REG;
    reg_07c &= ~(PSC_AON_SRAM4_ISO_EN_DR | PSC_AON_SRAM5_ISO_EN_DR | PSC_AON_SRAM6_ISO_EN_DR | PSC_AON_MCU_RETMEM_ISO_EN_DR);
    psc->REG_07C = PSC_WRITE_ENABLE | reg_07c;

    reg_0b0 = psc->REG_0B0;
    reg_0b0 |= PSC_AON_SRAM0_PE_PSW_EN_REG | PSC_AON_SRAM1_PE_PSW_EN_REG | PSC_AON_SRAM2_PE_PSW_EN_REG | PSC_AON_SRAM3_PE_PSW_EN_REG;
    reg_0b0 &= ~(PSC_AON_SRAM0_CE_PSW_EN_REG | PSC_AON_SRAM1_CE_PSW_EN_REG | PSC_AON_SRAM2_CE_PSW_EN_REG | PSC_AON_SRAM3_CE_PSW_EN_REG |
            PSC_AON_SRAM0_PE_PSW_EN_DR | PSC_AON_SRAM1_PE_PSW_EN_DR | PSC_AON_SRAM2_PE_PSW_EN_DR | PSC_AON_SRAM3_PE_PSW_EN_DR);
    psc->REG_0B0 = PSC_WRITE_ENABLE | reg_0b0;

    reg_0fc = psc->REG_0FC;
    reg_0fc |= PSC_AON_SRAM4_PE_PSW_EN_REG | PSC_AON_SRAM5_PE_PSW_EN_REG | PSC_AON_SRAM6_PE_PSW_EN_REG;
    reg_0fc &= ~(PSC_AON_SRAM4_CE_PSW_EN_REG | PSC_AON_SRAM5_CE_PSW_EN_REG | PSC_AON_SRAM6_CE_PSW_EN_REG |
            PSC_AON_SRAM4_PE_PSW_EN_DR | PSC_AON_SRAM5_PE_PSW_EN_DR | PSC_AON_SRAM6_PE_PSW_EN_DR);
    psc->REG_0FC = PSC_WRITE_ENABLE | reg_0fc;

    reg_0f8 = psc->REG_0F8;
    reg_0f8 &= ~(PSC_AON_MCU_RETMEM_PE_PSW_EN_DR);
    psc->REG_0F8 = PSC_WRITE_ENABLE | reg_0f8;
    psc->REG_0EC = PSC_AON_REG_RAMRET_CFG(0xFF);

    reg_004 = psc->REG_004;
    reg_004 &= ~(PSC_AON_MCU_RESERVED(1 << 0));
    psc->REG_004 = PSC_WRITE_ENABLE | reg_004;

    // M33 SHR RAM
    if (M33C0_RAM_SIZE) {
        m33_shr_ram_map[0] = hal_psc_gen_shr_ram_mask(M33C0_RAM_BASE, M33C0_RAM_SIZE);
#ifdef CP_IN_SAME_EE
        m33_shr_ram_map[0] |= hal_psc_gen_shr_ram_mask(RAMCP_BASE, RAMCP_SIZE);
        m33_shr_ram_map[0] |= hal_psc_gen_shr_ram_mask(RAMX_TO_RAM(RAMCPX_BASE), RAMCPX_SIZE);
#endif
#if (BTC_ROM_RAM_SIZE > 0)
        m33_shr_ram_map[0] |= hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
#endif
    }
    if (M33C1_RAM_SIZE) {
        m33_shr_ram_map[1] = hal_psc_gen_shr_ram_mask(M33C1_RAM_BASE, M33C1_RAM_SIZE);
    }
    if (M33C2_RAM_SIZE) {
        m33_shr_ram_map[2] = hal_psc_gen_shr_ram_mask(M33C2_RAM_BASE, M33C2_RAM_SIZE);
    }

    ram_map = 0x7F & ~m33_shr_ram_map[0];
    hal_psc_shr_ram_config(ram_map, HAL_PSC_SHR_RAM_FORCE_PD);

    hal_psc_bt_disable();
}

uint32_t hal_psc_get_power_loop_cycle_cnt(void)
{
    return 6 + 14 + 14; // 1.5 + 4.5 + 14 + 14
}

void SRAM_TEXT_LOC hal_psc_mcu_auto_power_down(void)
{
    psc->REG_018 = PSC_WRITE_ENABLE | 0;
    psc->REG_000 = PSC_WRITE_ENABLE | PSC_AON_MCU_PG_AUTO_EN;
    psc->REG_010 = PSC_WRITE_ENABLE | PSC_AON_MCU_POWERDN_START;
}

void SRAM_TEXT_LOC hal_psc_mcu_auto_power_up(void)
{
    psc->REG_014 = PSC_WRITE_ENABLE | PSC_AON_MCU_POWERUP_START;
}

void hal_psc_m33c1_enable(void)
{
    uint32_t lock = iomux_lock();
    hal_psc_shr_ram_config(m33_shr_ram_map[1], HAL_PSC_SHR_RAM_SLEEP_PU);
    iomux_unlock(lock);
}

void hal_psc_m33c1_disable(void)
{
    uint32_t lock = iomux_lock();
    uint32_t mask = 0;

    mask = 0x7F & (~(m33_shr_ram_map[0] | m33_shr_ram_map[2]));
    hal_psc_shr_ram_config(mask, HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);
}

void hal_psc_m33c2_enable(void)
{
    uint32_t lock = iomux_lock();
    hal_psc_shr_ram_config(m33_shr_ram_map[2], HAL_PSC_SHR_RAM_SLEEP_PU);
    iomux_unlock(lock);
}

void hal_psc_m33c2_disable(void)
{
    uint32_t lock = iomux_lock();
    uint32_t mask = 0;

    mask = 0x7F & (~(m33_shr_ram_map[0] | m33_shr_ram_map[1]));
    hal_psc_shr_ram_config(mask, HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_psc_codec_enable(void)
{
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    hal_sys_timer_delay(MS_TO_TICKS(1));
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    hal_sys_timer_delay(MS_TO_TICKS(1));
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR |
        PSC_AON_CODEC_CLK_STOP_DR;
}

void BOOT_TEXT_FLASH_LOC hal_psc_codec_disable(void)
{
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_078 = PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t ram_map = 0;
#if (BTC_ROM_RAM_SIZE > 0)
    uint32_t cnt;
    uint32_t start, end;

    start = end = 0;
    if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM0_BASE)) {
        start = 0;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM1_BASE)) {
        start = 1;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM2_BASE)) {
        start = 2;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM3_BASE)) {
        start = 3;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM4_BASE)) {
        start = 4;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM5_BASE)) {
        start = 5;
    } else  if ((BTC_ROM_RAM_BASE == BTC_ROM_RAM6_BASE)) {
        start = 6;
    }

    if (((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM1_BASE)) {
        end = 0;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM2_BASE) {
        end = 1;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM3_BASE) {
        end = 2;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM4_BASE) {
        end = 3;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM5_BASE) {
        end = 4;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == BTC_ROM_RAM6_BASE) {
        end = 5;
    } else  if ((BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE) == (BTC_ROM_RAM6_BASE + BTC_ROM_RAM6_SIZE)) {
        end = 6;
    }

    cnt = (end - start + 1);
    ram_map = ((1 << cnt) - 1) << (6 - end);

#endif
    return ram_map;
}

BOOT_TEXT_FLASH_LOC
void hal_psc_btc_ram_pd_sleep(void)
{
    uint32_t mask;
    uint32_t lock;
    uint32_t reg_0f8;

    lock = iomux_lock();
    reg_0f8 = psc->REG_0F8;
    reg_0f8  |= PSC_AON_BTC_RETMEM_PDEN;
    psc->REG_0F8 = PSC_WRITE_ENABLE | reg_0f8;
    mask = hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    hal_psc_shr_ram_config(mask, HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_btc_ram_ret_sleep(void)
{
    uint32_t mask;
    uint32_t lock;
    uint32_t reg_0f8;

    lock = iomux_lock();
    reg_0f8 = psc->REG_0F8;
    reg_0f8 &= ~PSC_AON_BTC_RETMEM_PDEN;
    psc->REG_0F8 = PSC_WRITE_ENABLE | reg_0f8;
    mask = hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    hal_cmu_ram_cfg_sel_update(mask, HAL_CMU_RAM_CFG_SEL_BT);
    hal_psc_shr_ram_config(mask, HAL_PSC_SHR_RAM_SLEEP_PU);
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_enable(void)
{
    psc->REG_038 = PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR | PSC_AON_BT_PSW_EN_REG |
        PSC_AON_BT_RESETN_ASSERT_DR | PSC_AON_BT_RESETN_ASSERT_REG |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    hal_sys_timer_delay(MS_TO_TICKS(1));
    psc->REG_038 = PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR | PSC_AON_BT_RESETN_ASSERT_REG |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    hal_sys_timer_delay(MS_TO_TICKS(1));
    psc->REG_038 = PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR |
        PSC_AON_BT_ISO_EN_DR |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR |
        PSC_AON_BT_ISO_EN_DR |
        PSC_AON_BT_CLK_STOP_DR;

        hal_psc_btc_ram_ret_sleep();

#ifdef JTAG_BT
    hal_psc_jtag_select_bt();
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_disable(void)
{
#ifdef JTAG_BT
    hal_psc_jtag_select_mcu();
#endif
    uint32_t val;

    hal_psc_btc_ram_pd_sleep();

    val = psc->REG_038;
    psc->REG_038 = val | PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR |
        PSC_AON_BT_ISO_EN_DR |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = val | PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = val | PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR |
        PSC_AON_BT_RESETN_ASSERT_DR | PSC_AON_BT_RESETN_ASSERT_REG |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = val | PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR |
        PSC_AON_BT_PSW_EN_DR | PSC_AON_BT_PSW_EN_REG |
        PSC_AON_BT_RESETN_ASSERT_DR | PSC_AON_BT_RESETN_ASSERT_REG |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
    psc->REG_038 = val | PSC_WRITE_ENABLE |
        PSC_AON_BT_MEM_PSW_EN_DR | PSC_AON_BT_MEM_PSW_EN_REG |
        PSC_AON_BT_PSW_EN_DR | PSC_AON_BT_PSW_EN_REG |
        PSC_AON_BT_RESETN_ASSERT_DR | PSC_AON_BT_RESETN_ASSERT_REG |
        PSC_AON_BT_ISO_EN_DR | PSC_AON_BT_ISO_EN_REG |
        PSC_AON_BT_CLK_STOP_DR | PSC_AON_BT_CLK_STOP_REG;
}

void hal_psc_bt_enable_auto_power_down(void)
{
    psc->REG_020 = PSC_WRITE_ENABLE | PSC_AON_BT_PG_AUTO_EN | PSC_AON_BT_PG_HW_EN;
    psc->REG_038 = PSC_WRITE_ENABLE | 0;

    psc->REG_024 |= PSC_AON_BT_SLEEP_NO_WFI;
}

void hal_psc_rf_inf_enable_auto_power_down(void)
{
    uint32_t reg_044 = 0;

    reg_044 = psc->REG_044;
    reg_044 &= ~(PSC_AON_REG_PU_RF_INF_DR);
    psc->REG_044 = PSC_WRITE_ENABLE | reg_044;
}

void hal_psc_rf_inf_disable_auto_power_down(void)
{
    uint32_t reg_044 = 0;

    reg_044 = psc->REG_044;
    reg_044 |= PSC_AON_REG_PU_RF_INF_DR | PSC_AON_REG_PU_RF_INF;
    psc->REG_044 = PSC_WRITE_ENABLE | reg_044;
}

void SRAM_TEXT_LOC hal_psc_core_auto_power_down(int core_only)
{
#ifdef CHIP_ROLE_CP
#ifdef CHIP_SUBSYS_M33C1
    hal_cmu_m33c1_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m33c1_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M33C1
        while (1);
    }
#else
    hal_cmu_m33c2_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m33c2_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M33C2
        while (1);
    }
#endif
#else
#ifdef ARM_CMNS
    hal_sleep_se_enter_sleep();
#else
    hal_psc_mcu_auto_power_down();
#endif
#endif
}

void SRAM_TEXT_LOC hal_psc_core_auto_wakeup(void)
{
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_psc_gen_shr_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start = 0;
    uint32_t end = 0;
    uint32_t cnt = 0;
    uint32_t mask = 0;

    if ((base >= RAM0_BASE) && (base < RAM1_BASE)) {
        start = 0;
    } else  if ((base >= RAM1_BASE) && (base < RAM2_BASE)) {
        start = 1;
    } else  if ((base >= RAM2_BASE) && (base < RAM3_BASE)) {
        start = 2;
    } else  if ((base >= RAM3_BASE) && (base < RAM4_BASE)) {
        start = 3;
    } else  if ((base >= RAM4_BASE) && (base < RAM5_BASE)) {
        start = 4;
    } else  if ((base >= RAM5_BASE) && (base < RAM6_BASE)) {
        start = 5;
    } else {
        start = 6;
    }

    if (((base + size) > RAM0_BASE) && ((base + size) <= RAM1_BASE)) {
        end = 0;
    } else  if (((base + size) > RAM1_BASE) && ((base + size) <= RAM2_BASE)) {
        end = 1;
    } else  if (((base + size) > RAM2_BASE) && ((base + size) <= RAM3_BASE)) {
        end = 2;
    } else  if (((base + size) > RAM3_BASE) && ((base + size) <= RAM4_BASE)) {
        end = 3;
    } else  if (((base + size) > RAM4_BASE) && ((base + size) <= RAM5_BASE)) {
        end = 4;
    } else  if (((base + size) > RAM5_BASE) && ((base + size) <= RAM6_BASE)) {
        end = 5;
    } else {
        end = 6;
    }

    cnt = end - start + 1;
    mask = ((1 << cnt) - 1) << start;
    return mask;
}

BOOT_TEXT_SRAM_LOC
void hal_psc_shr_ram_config(uint32_t map, enum HAL_PSC_SHR_RAM_PD_CFG_T cfg)
{
    uint32_t reg_0b0 = 0;
    uint32_t bfv_0b0 = 0;
    uint32_t dr_mask_0b0 = 0;
    uint32_t reg_0fc = 0;
    uint32_t bfv_0fc = 0;
    uint32_t dr_mask_0fc = 0;
    uint32_t i = 0;

    reg_0b0 = psc->REG_0B0;
    reg_0fc = psc->REG_0FC;

    for (i = 0; i < 4; i++) {
        if (map & (1 << i)) {
            bfv_0b0 |= (PSC_AON_SRAM0_PE_PSW_EN_REG << i)  | (PSC_AON_SRAM0_CE_PSW_EN_REG << i);
            dr_mask_0b0 |= (PSC_AON_SRAM0_PE_PSW_EN_DR << i);
        }
    }
    for (i = 4; i < 7; i++) {
        if (map & (1 << i)) {
            bfv_0fc |= (PSC_AON_SRAM4_PE_PSW_EN_REG << (i - 4)) | (PSC_AON_SRAM4_CE_PSW_EN_REG << (i - 4));
            dr_mask_0fc |= (PSC_AON_SRAM4_PE_PSW_EN_DR << (i - 4));
        }
    }

    if (cfg == HAL_PSC_SHR_RAM_FORCE_PU) {
        reg_0b0 |= dr_mask_0b0;
        reg_0b0 &= ~bfv_0b0;
        reg_0fc |= dr_mask_0fc;
        reg_0fc &= ~bfv_0fc;
    } else if (cfg == HAL_PSC_SHR_RAM_FORCE_PD) {
        reg_0b0 |= dr_mask_0b0 | bfv_0b0;
        reg_0fc |= dr_mask_0fc | bfv_0fc;
    } else if (cfg == HAL_PSC_SHR_RAM_SLEEP_PU) {
        reg_0b0 &= ~dr_mask_0b0;
        reg_0b0 &= ~bfv_0b0;
        reg_0fc &= ~dr_mask_0fc;
        reg_0fc &= ~bfv_0fc;
    } else {
        reg_0b0 &= ~dr_mask_0b0;
        reg_0b0 |= bfv_0b0;
        reg_0fc &= ~dr_mask_0fc;
        reg_0fc |= bfv_0fc;
    }
    psc->REG_0B0 = PSC_WRITE_ENABLE | reg_0b0;
    psc->REG_0FC = PSC_WRITE_ENABLE | reg_0fc;
}

void hal_psc_mcu_gpio_irq_enable(enum HAL_GPIO_PIN_T pin)
{
    volatile uint32_t * const *reg;
    uint32_t index, offset;

    if (pin >= HAL_GPIO_PIN_NUM) {
        return;
    }

    index = pin / 32;
    offset = pin % 32;

    if (pin < HAL_GPIO_PIN_P4_0) {
        psc->REG_080 |= (1 << pin);
    } else if (pin < HAL_GPIO_PIN_NUM) {
        psc->REG_084 |= (1 << (pin - HAL_GPIO_PIN_P4_0));
    }

#ifdef CHIP_SUBSYS_M33C1
    reg = m33c1_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_M33C2)
    reg = m33c2_gpio_irq_mask;
#else
    reg = m33c0_gpio_irq_mask;
#endif

    *reg[index] |= (1 << offset);
}

void hal_psc_mcu_gpio_irq_disable(enum HAL_GPIO_PIN_T pin)
{
    volatile uint32_t * const *reg;
    uint32_t index, offset;

    if (pin >= HAL_GPIO_PIN_NUM) {
        return;
    }

    index = pin / 32;
    offset = pin % 32;

    if (pin < HAL_GPIO_PIN_P4_0) {
        psc->REG_080 &= ~(1 << pin);
    } else if (pin < HAL_GPIO_PIN_NUM) {
        psc->REG_084 &= ~(1 << (pin - HAL_GPIO_PIN_P4_0));
    }

#ifdef CHIP_SUBSYS_M33C1
    reg = m33c1_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_M33C2)
    reg = m33c2_gpio_irq_mask;
#else
    reg = m33c0_gpio_irq_mask;
#endif

    *reg[index] &= ~(1 << offset);
}

uint32_t hal_psc_mcu_gpio_irq_get_status(uint32_t *status, uint32_t cnt)
{
    volatile uint32_t * const irq_status[] = {
        &psc->REG_08C,
        &psc->REG_090,
        &psc->REG_094,
    };
    const uint32_t irq_tab_sz = ARRAY_SIZE(irq_status);
    uint32_t i;

    if (cnt > irq_tab_sz) {
        cnt = irq_tab_sz;
    }
    for (i = 0; i < cnt; i++) {
        status[i] = *irq_status[i];
        if (i == (irq_tab_sz - 1))
            status[i] &= PSC_INTR_MASK3_GPIO2_15_0;
    }

    return cnt;
}

void hal_psc_gpio_irq_enable(enum HAL_GPIO_PIN_T pin)
{
    hal_psc_mcu_gpio_irq_enable(pin);
}

void hal_psc_gpio_irq_disable(enum HAL_GPIO_PIN_T pin)
{
    hal_psc_mcu_gpio_irq_disable(pin);
}

uint32_t hal_psc_gpio_irq_get_status(uint32_t *status, uint32_t cnt)
{
    return hal_psc_mcu_gpio_irq_get_status(status, cnt);
}

void hal_psc_mcu_mem_fastwakeup_enable(int enable)
{
    uint32_t reg_004;

    reg_004 = psc->REG_004;
    if (enable) {
        reg_004 |= (PSC_AON_MCU_RESERVED(1 << 0));
    } else {
        reg_004 &= ~(PSC_AON_MCU_RESERVED(1 << 0));
    }
    psc->REG_004 = PSC_WRITE_ENABLE | reg_004;
}
