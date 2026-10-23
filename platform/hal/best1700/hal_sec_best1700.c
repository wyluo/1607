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
#if !(defined(CHIP_SUBSYS_DSP) || defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1) || \
    (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)))
#include "cmsis.h"
#include "plat_addr_map.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_sec.h"
#include "hal_trace.h"
#include "reg_page_spy.h"
#include CHIP_SPECIFIC_HDR(reg_aonsec)

#if (defined(ARM_CMSE) || defined(ARM_CMNS)) && defined(CHIP_SUBSYS_BTH)
#error "Trustzone not supported on BTH"
#endif

extern uint32_t __nsc_text_start__[];
extern uint32_t __nsc_text_end__[];

static struct AONSEC_T *const aon_sec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;

void hal_sec_set_m_i2c_debug(enum HAL_SEC_TYPE_T sec_type)
{
    if (sec_type == HAL_SEC_TYPE_NS)
        aon_sec->NONSEC_I2C |= AON_SEC_CFG_NONSEC_I2C_SLV;
    else
        aon_sec->NONSEC_I2C &= ~AON_SEC_CFG_NONSEC_I2C_SLV;
}

void hal_sec_set_sys_m_spi_slave(enum HAL_SEC_TYPE_T sec_type)
{
    if (sec_type == HAL_SEC_TYPE_NS)
        aon_sec->NONSEC_DMA |= AON_SEC_SYS_HNONSEC_SPI_SLV;
    else
        aon_sec->NONSEC_DMA &= ~AON_SEC_SYS_HNONSEC_SPI_SLV;
}

void hal_sec_set_bth_m_spi_slave(enum HAL_SEC_TYPE_T sec_type)
{
    if (sec_type == HAL_SEC_TYPE_NS)
        aon_sec->BTH_NONSEC_DMA |= AON_SEC_BTH_CFG_NONSEC_SPI_SLV;
    else
        aon_sec->BTH_NONSEC_DMA &= ~AON_SEC_BTH_CFG_NONSEC_SPI_SLV;
}

void hal_sec_set_m_spi_slave(enum HAL_SEC_TYPE_T sec_type)
{
#ifdef CHIP_SUBSYS_BTH
    hal_sec_set_bth_m_spi_slave(sec_type);
#else
    hal_sec_set_sys_m_spi_slave(sec_type);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_sec_init(void)
{
    uint32_t val;

    hal_cmu_clock_enable(HAL_CMU_MOD_P_TZC);
    hal_cmu_clock_enable(HAL_CMU_AON_A_TZC);
    hal_cmu_reset_clear(HAL_CMU_MOD_P_TZC);
    hal_cmu_reset_clear(HAL_CMU_AON_A_TZC);

    val = 0;
    // I2C slave is non-secured
    val |= AON_SEC_CFG_NONSEC_I2C_SLV;
    // Access from WIFI/BTC to AON is non-secured
    val |= AON_SEC_CFG_NONSEC_WF | AON_SEC_CFG_NONSEC_BTC;
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    // 1) Access from SYS to AON is non-secured
    // 2) Access to SYS M55 TCM will not check security
    // 3) Access to SYS debug regs (pc/lr/sp/...) will not check security
    val |= AON_SEC_CFG_NONSEC_SYS | AON_SEC_SEL_NONSEC_SYS_DR |
        AON_SEC_CFG_NONSEC_BYPASS_PROT_M55TCM | AON_SEC_SYS_CFG_PPROT_BYPASS;
#else
    // 1) Access from BTH to AON is non-secured
    // 2) Access to BTH debug regs (pc/lr/sp/...) will not check security
    val |= AON_SEC_CFG_NONSEC_BTH | AON_SEC_SEL_NONSEC_BTH_DR | AON_SEC_BTH_CFG_PPROT_BYPASS;
    // Allow secured access to non-secured SYS M55 TCM
    val |= AON_SEC_CFG_SEC2NSEC_PROT_M55TCM;
#endif
    aon_sec->NONSEC_I2C = val;

    // Access to AON APB0 modules (CMU/PSC/TIMER/GPIO/...) will not check security,
    // except for AON_SEC_CTRL, which is always secured and not configurable
    aon_sec->NONSEC_BYPASS_PROT = AON_SEC_CFG_NONSEC_BYPASS_PROT_APB0_MASK;

    // AON_SEC_CFG_NONSEC_APB_PROT=0: AON CMU/PSC is secured
    // AON_SEC_CFG_NONSEC_APB_PROT=1: AON CMU/PSC secure states depend on
    //  individual bitfields (some are forced to be secured)
    aon_sec->SEC_BOOT_ACC |= AON_SEC_CFG_NONSEC_APB_PROT |
        AON_SEC_CFG_NONSEC_APB_PROT_PSC | AON_SEC_CFG_NONSEC_APB_PROT_EFUSE;

    // Access to SYS APB0 modules (except for secure engine) will not check security
    aon_sec->NONSEC_BYPASS_APB0 = AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0_MASK &
        ~AON_SEC_SYS_CFG_NONSEC_BYPASS_APB0(1 << 19);

    // Access to SYS AHB1 modules (except for secure engine DMA, SHANHAI, and FLASH)
    // will not check security
    val = (1 << 6) | (1 << 8);
#if !(defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU))
    val |= (1 << 9);
#endif
    aon_sec->NONSEC_BYPASS_AHB1 = AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1_MASK &
        ~AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB1(val);
    // Access to SYS AHB2 modules will not check security
    // aon_sec->NONSEC_BYPASS_AHB2 = AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB2_MASK;

    // 1) Access out from secure engine is secured
    // 2) Access out from USB/EMMC is non-secured
    aon_sec->NONSEC_SEC_ENG = AON_SEC_SYS_CFG_NONSEC_USB | AON_SEC_SYS_CFG_NONSEC_EMMC;

    // Access from SYS bus masters is non-secured
    // (SYS-CORE0/1 settings need to check dr cfg)
    val = ~0UL;
    // Access from AXI DMA is non-secured
    val &= ~(AON_SEC_SYS_CFG_WR_SEC_DMA_MASK | AON_SEC_SYS_CFG_RD_SEC_DMA_MASK);
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    // Access from BTH to AXI will check security
    val &= ~AON_SEC_SYS_HNONSEC_BTH_H2X;
#endif
    aon_sec->NONSEC_DMA = val;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    // Enable all debug access for core0/1
    aon_sec->IDAU_EN = AON_SEC_SYS_DBGEN_CORE0 | AON_SEC_SYS_SPIDEN_CORE0 | AON_SEC_SYS_DAPEN_CORE0 |
        AON_SEC_SYS_DBGEN_CORE1 | AON_SEC_SYS_SPIDEN_CORE1 | AON_SEC_SYS_DAPEN_CORE1;
#else
    aon_sec->IDAU_CAL_ADDR = (uint32_t)__nsc_text_start__;
    // Core0: Enable IDAU and IDAU_CAL_ADDR, enable non-secure debug access
    // Core1: Enable all debug access
    aon_sec->IDAU_EN = AON_SEC_SYS_IDAU_EN_CORE0 | AON_SEC_SYS_IDAU_CALL_EN |
        AON_SEC_SYS_DBGEN_CORE0 | AON_SEC_SYS_DAPEN_CORE0 |
        AON_SEC_SYS_DBGEN_CORE1 | AON_SEC_SYS_SPIDEN_CORE1 | AON_SEC_SYS_DAPEN_CORE1;
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    // Access to BTH AHB1 modules (except for FLASH) will not check security
    aon_sec->BTH_NONSEC_BYPASS_AHB1 = AON_SEC_BTH_CFG_NONSEC_BYPASS_AHB1_MASK &
        ~AON_SEC_BTH_CFG_NONSEC_BYPASS_AHB1(1 << 4);
#endif

    // Access from BTH bus masters is non-secured
    // (BTH-CORE0/1 settings need to check dr cfg)
    val = ~0UL;
#ifndef BTH_AS_MAIN_MCU
    // BTH-CORE0 starts without security extention (no trustzone)
    val &= ~AON_SEC_BTH_CFG_SECEXT_CORE0;
#endif
    // BTH-CORE1 starts without security extention (no trustzone)
    val &= ~AON_SEC_BTH_CFG_SECEXT_CORE1;
    aon_sec->BTH_NONSEC_DMA = val;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    aon_sec->BTH_IDAU_CAL_ADDR = (uint32_t)__nsc_text_start__;
    // Core0: Enable IDAU and BTH_IDAU_CAL_ADDR, enable non-secure debug access
    // Core1: Enable all debug access
    aon_sec->BTH_IDAU_EN = AON_SEC_BTH_IDAU_EN_CORE0 | AON_SEC_BTH_IDAU_CALL_EN |
        AON_SEC_BTH_DBGEN_CORE0 | AON_SEC_BTH_DAPEN_CORE0 |
        AON_SEC_BTH_DBGEN_CORE1 | AON_SEC_BTH_SPIDEN_CORE1 | AON_SEC_BTH_DAPEN_CORE1;
#else
    // Enable all debug access for core0/1
    aon_sec->BTH_IDAU_EN = AON_SEC_BTH_DBGEN_CORE0 | AON_SEC_BTH_SPIDEN_CORE0 | AON_SEC_BTH_DAPEN_CORE0 |
        AON_SEC_BTH_DBGEN_CORE1 | AON_SEC_BTH_SPIDEN_CORE1 | AON_SEC_BTH_DAPEN_CORE1;
#endif

    // DR cfg for SYS or BTH CORE0/1
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    aon_sec->CORE_VTOR_SEL |= AON_SEC_SYS_CORE0_SEC_SEL | AON_SEC_SYS_CORE1_SEC_SEL |
        AON_SEC_BTH_CORE1_SEC_SEL;
#else
    aon_sec->CORE_VTOR_SEL |= AON_SEC_SYS_CORE1_SEC_SEL | AON_SEC_BTH_CORE0_SEC_SEL |
        AON_SEC_BTH_CORE1_SEC_SEL;
#endif

#if 0
    // Enable BTH MPC
    val = AON_SEC_BTH_MPC_FLASH_EN |
        AON_SEC_BTH_MPC_FLASH1_EN |
        AON_SEC_BTH_MPC_SRAM0_EN |
        AON_SEC_BTH_MPC_SRAM1_EN |
        AON_SEC_BTH_MPC_SRAM2_EN |
        AON_SEC_BTH_MPC_SRAM3_EN |
        AON_SEC_BTH_MPC_SRAM4_EN |
        AON_SEC_BTH_MPC_SRAM5_EN |
        AON_SEC_BTH_MPC_SRAM6_EN |
        AON_SEC_BTH_MPC_SRAM7_EN |
        AON_SEC_BTH_MPC_SRAM8_EN;
    // Enable SYS MPC
    val |= AON_SEC_SYS_MPC_FLASH0_EN |
        AON_SEC_SYS_MPC_FLASH1_EN |
        AON_SEC_SYS_MPC_PSRAM0_EN |
        AON_SEC_SYS_MPC_PSRAM1_EN |
        AON_SEC_SYS_MPC_SRAM6_EN |
        AON_SEC_SYS_MPC_SRAM7_EN |
        AON_SEC_SYS_MPC_SRAM0_EN |
        AON_SEC_SYS_MPC_SRAM1_EN |
        AON_SEC_SYS_MPC_SRAM2_EN |
        AON_SEC_SYS_MPC_SRAM3_EN |
        AON_SEC_SYS_MPC_SRAM4_EN |
        AON_SEC_SYS_MPC_SRAM5_EN;
    // Enable PPC
    val |= AON_SEC_SYS_PPC_BTH_EN |
        AON_SEC_SYS_PPC_BTC_EN |
        AON_SEC_SYS_PPC_WF_EN |
        AON_SEC_SYS_PPC_CODEC_EN |
        AON_SEC_SYS_PPC_DMA_EN |
        AON_SEC_SYS_PPC_DSPC0_EN |
        AON_SEC_SYS_PPC_DSPC1_EN |
        AON_SEC_SYS_PPC_M55C0_EN |
        AON_SEC_SYS_PPC_M55C1_EN;
    aon_sec->PPC_EN = val;
#endif

    // Avoid dumping secured PC address by default
    aon_sec->SECURE_DUMP = 0;

#if !(defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU))
    // Access to SYS AHB3 modules (except for PSRAM0)
    // will not check security
    aon_sec->NONSEC_BYPASS_AHB3 = AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB3_MASK &
        ~AON_SEC_SYS_CFG_NONSEC_BYPASS_AHB3((1 << 2));
#endif

    // AON SRAM is unpriviledged, non-secured
    // Access to AON SRAM will no check security
    aon_sec->AON_SRAM_CFG = AON_SEC_CFG_NONSEC_AON_SRAM | AON_SEC_CFG_NONSEC_BYPASS_AON_SRAM;

#if !(defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU))
    uint32_t i;
    struct PAGE_SPY_T *ppc;
    uint32_t mode;

    mode = hal_cmu_axi_clock_mode_all_manual();
    __DSB();

    static const uint32_t ns_ppc_base[] = {
        PPC_SPY_BTH_X2H_BASE, PPC_SPY_BTC_X2H_BASE, PPC_SPY_WF_X2H_BASE, PPC_SPY_CODEC_BASE,
        PPC_SPY_DMA_S_BASE, PPC_SPY_DSPC0_S_BASE,
    };

    // Bypass security check -- all can be accessed
    for (i = 0; i < ARRAY_SIZE(ns_ppc_base); i++) {
        ppc = (struct PAGE_SPY_T *)ns_ppc_base[i];
        ppc->REG_000 |= PAGE_SPY_CFG_NONSEC_BYPASS;
    }

    __DSB();
    hal_cmu_axi_clock_mode_restore(mode);
#endif
}

void hal_sec_get_spy_base_list(const uint32_t **base, uint32_t *cnt)
{
    static const uint32_t spy_base[] = {
#ifdef CHIP_SUBSYS_BTH
        BTH_SPY_FLASH0_BASE, BTH_SPY_SRAM0_BASE, BTH_SPY_SRAM1_BASE, BTH_SPY_SRAM2_BASE,
        BTH_SPY_SRAM3_BASE, BTH_SPY_SRAM4_BASE, BTH_SPY_SRAM5_BASE, BTH_SPY_SRAM6_BASE,
        BTH_SPY_FLASH0CP_BASE, BTH_SPY_SRAM7_BASE, BTH_SPY_SRAM8_BASE,
#else
        PPC_SPY_BTH_X2H_BASE, PPC_SPY_BTC_X2H_BASE, PPC_SPY_WF_X2H_BASE, SPY_M55C0_S_BASE,
        SPY_M55C1_S_BASE, PPC_SPY_CODEC_BASE, PPC_SPY_DMA_S_BASE, PPC_SPY_DSPC0_S_BASE,
        SPY_FLASH0_BASE, SPY_PSRAM0_BASE, SPY_PSRAM1_BASE, SPY_SRAM0_BASE,
        SPY_SRAM1_BASE, SPY_SRAM2_BASE, SPY_SRAM3_BASE, SPY_SRAM4_BASE,
        SPY_SRAM5_BASE, SPY_SRAM6_BASE, SPY_SRAM7_BASE, SPY_FLASH1_BASE,
#endif
    };

    *base = spy_base;
    *cnt = ARRAY_SIZE(spy_base);

    // Enable clock for all PAGE SPY modules
    hal_cmu_clock_enable(HAL_CMU_MOD_P_TZC);
    hal_cmu_reset_clear(HAL_CMU_MOD_P_TZC);
#ifdef CHIP_SUBSYS_BTH
    hal_cmu_bth_clock_mode_all_manual();
#else
    hal_cmu_axi_clock_mode_all_manual();
#endif
}

int hal_sec_spy_irq_on(uint32_t spy_base)
{
    uint32_t mask = 0;

#ifdef CHIP_SUBSYS_BTH
    if (spy_base == BTH_SPY_FLASH0_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SPINOR;
    } else if (spy_base == BTH_SPY_SRAM0_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM0;
    } else if (spy_base == BTH_SPY_SRAM1_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM1;
    } else if (spy_base == BTH_SPY_SRAM2_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM2;
    } else if (spy_base == BTH_SPY_SRAM3_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM3;
    } else if (spy_base == BTH_SPY_SRAM4_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM4;
    } else if (spy_base == BTH_SPY_SRAM5_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM5;
    } else if (spy_base == BTH_SPY_SRAM6_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM6;
    } else if (spy_base == BTH_SPY_FLASH0CP_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SPINOR1;
    } else if (spy_base == BTH_SPY_SRAM7_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM7;
    } else if (spy_base == BTH_SPY_SRAM8_BASE) {
        mask = AON_SEC_BTH_SPY_IRQ_SRAM8;
    }
    return !!(aon_sec->BTH_MPC_IRQ & mask);
#else
    if (spy_base == PPC_SPY_BTH_X2H_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_BTH_X2H;
    } else if (spy_base == PPC_SPY_BTC_X2H_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_BTC_X2H;
    } else if (spy_base == PPC_SPY_WF_X2H_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_WF_X2H;
    } else if (spy_base == SPY_M55C0_S_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_M55_C0_S;
    } else if (spy_base == SPY_M55C1_S_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_M55_C1_S;
    } else if (spy_base == PPC_SPY_CODEC_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_CODEC;
    } else if (spy_base == PPC_SPY_DMA_S_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_DMA_S;
    } else if (spy_base == PPC_SPY_DSPC0_S_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_DSP_C0_S;
    } else if (spy_base == SPY_FLASH0_BASE || spy_base ==  SPY_FLASH1_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_FLASH;
    } else if (spy_base == SPY_PSRAM0_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_PSRAM0;
    } else if (spy_base == SPY_PSRAM1_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_PSRAM1;
    } else if (spy_base == SPY_SRAM0_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM0;
    } else if (spy_base == SPY_SRAM1_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM1;
    } else if (spy_base == SPY_SRAM2_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM2;
    } else if (spy_base == SPY_SRAM3_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM3;
    } else if (spy_base == SPY_SRAM4_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM4;
    } else if (spy_base == SPY_SRAM5_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM5;
    } else if (spy_base == SPY_SRAM6_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM6;
    } else if (spy_base == SPY_SRAM7_BASE) {
        mask = AON_SEC_SYS_SPY_IRQ_SRAM7;
    }
    return !!(aon_sec->SPY_IRQ & mask);
#endif
}

#endif
