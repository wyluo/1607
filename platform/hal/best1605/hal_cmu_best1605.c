/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#if !defined(CHIP_SUBSYS_BTH)

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#define CMU_HDR_CHECK_SUBSYS
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#ifdef ARM_CMSE
#include "arm_cmse.h"
#endif
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_rmt_ipc.h"
#include "hal_psc.h"
#ifdef ARM_CMNS
#include "hal_sleep.h"
#endif
#include "hal_sleep_core_pd.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sec.h"
#include "cmsis_nvic.h"
#include "pmu.h"

#if (HIFI4_ITCM_SIZE) || (HIFI4_DTCM_SIZE) || (HIFI4_SYS_RAM_SIZE)
#define HIFI4_USE_SYS_RAM
#endif

#ifdef CORE_SLEEP_POWER_DOWN
#define TIMER1_SEL_LOC                  BOOT_TEXT_SRAM_LOC
#else
#define TIMER1_SEL_LOC                  BOOT_TEXT_FLASH_LOC
#endif

enum CMU_DEBUG_REG_SEL_T {
    CMU_DEBUG_REG_SEL_MCU_PC        = 0x0,
    CMU_DEBUG_REG_SEL_MCU_LR        = 0x1,
    CMU_DEBUG_REG_SEL_MCU_SP        = 0x2,
    CMU_DEBUG_REG_SEL_CP_PC         = 0x3,
    CMU_DEBUG_REG_SEL_CP_LR         = 0x4,
    CMU_DEBUG_REG_SEL_CP_SP         = 0x5,
    CMU_DEBUG_REG_SEL_DEBUG         = 0xF,
};

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

static struct AONSEC_T * const aonsec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static struct BTHCMU_T * const POSSIBLY_UNUSED bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

#if ((defined(APSRAM_ENABLE) && defined(NO_APSRAM_INIT)) || (defined(PSRAM_ENABLE) && defined(NO_PSRAM_INIT)))
static uint16_t BOOT_DATA_LOC pll_user_map[HAL_CMU_PLL_QTY] = {(1 << HAL_CMU_PLL_USER_APSRAM)};
#else
static uint16_t BOOT_BSS_LOC pll_user_map[HAL_CMU_PLL_QTY];
#endif

STATIC_ASSERT(HAL_CMU_PLL_USER_QTY <= sizeof(pll_user_map[0]) * 8, "Too many PLL users");

#ifndef ROM_BUILD
static enum HAL_CMU_PLL_T BOOT_DATA_LOC sys_pll_sel = HAL_CMU_PLL_QTY;
#endif

#ifdef RC_CLK_ENABLE
static bool BOOT_DATA_LOC rc_enabled =
#ifdef BTH_AS_MAIN_MCU
    true;
#else
    false;
#endif
#endif

static uint32_t g_pixmhz;
static uint32_t g_qspimhz;

static HAL_CMU_BT_TRIGGER_HANDLER_T bt_trig_hdlr[HAL_CMU_BT_TRIGGER_SRC_QTY];

static enum HAL_CMU_AXI_FREQ_T dsp_user_freq[2] =
    {HAL_CMU_AXI_FREQ_32K, HAL_CMU_AXI_FREQ_32K}; // 0:dsp, 1:u55

__STATIC_FORCEINLINE void aocmu_reg_update_wait(void)
{
    // Make sure AOCMU (26M clock domain) write opertions finish before return
    aoncmu->CHIP_ID;
    __DSB();
}

int hal_cmu_clock_enable(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        cmu->HCLK_ENABLE = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        cmu->PCLK_ENABLE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        cmu->OCLK_ENABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        cmu->QCLK_ENABLE = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XCLK_ENABLE = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else  if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->MOD_CLK_ENABLE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        aoncmu->OCLK_ENABLE = (1 << (id - HAL_CMU_AON_O_WDT));
    }

    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        __DSB();
    } else {
        aocmu_reg_update_wait();
    }

    return 0;
}

int hal_cmu_clock_disable(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        cmu->HCLK_DISABLE = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        cmu->PCLK_DISABLE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        cmu->OCLK_DISABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        cmu->QCLK_DISABLE = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XCLK_DISABLE = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else  if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->MOD_CLK_DISABLE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        aoncmu->OCLK_DISABLE = (1 << (id - HAL_CMU_AON_O_WDT));
    }

    return 0;
}

enum HAL_CMU_CLK_STATUS_T hal_cmu_clock_get_status(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t status;

    if (id >= HAL_CMU_AON_MCU) {
        return HAL_CMU_CLK_DISABLED;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        status = cmu->HCLK_DISABLE & (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        status = cmu->PCLK_DISABLE & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        status = cmu->OCLK_DISABLE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        status = cmu->QCLK_DISABLE & (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = cmu->XCLK_DISABLE & (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else  if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->MOD_CLK_DISABLE & (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        status = aoncmu->OCLK_DISABLE & (1 << (id - HAL_CMU_AON_O_WDT));
    }

    return status ? HAL_CMU_CLK_ENABLED : HAL_CMU_CLK_DISABLED;
}

int hal_cmu_clock_set_mode(enum HAL_CMU_MOD_ID_T id, enum HAL_CMU_CLK_MODE_T mode)
{
    __IO uint32_t *reg;
    uint32_t val;
    uint32_t lock;

    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        reg = &cmu->HCLK_MODE;
        val = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        reg = &cmu->PCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        reg = &cmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        reg = &cmu->QCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        reg = &cmu->XCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else  if (id < HAL_CMU_AON_O_WDT) {
        reg = &aoncmu->MOD_CLK_MODE;
        val = (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        reg = &aoncmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_AON_A_CMU));
    }

    lock = int_lock();
    if (mode == HAL_CMU_CLK_MANUAL) {
        *reg |= val;
    } else {
        *reg &= ~val;
    }
    int_unlock(lock);

    return 0;
}

enum HAL_CMU_CLK_MODE_T hal_cmu_clock_get_mode(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t mode;

    if (id >= HAL_CMU_AON_MCU) {
        return HAL_CMU_CLK_AUTO;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        mode = cmu->HCLK_MODE & (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        mode = cmu->PCLK_MODE & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        mode = cmu->OCLK_MODE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        mode = cmu->QCLK_MODE & (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        mode = cmu->XCLK_MODE & (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else  if (id < HAL_CMU_AON_O_WDT) {
        mode = aoncmu->MOD_CLK_MODE & (1 << (id - HAL_CMU_AON_A_CMU));
    } else  {
        mode = aoncmu->OCLK_MODE & (1 << (id - HAL_CMU_AON_O_WDT));
    }

    return mode ? HAL_CMU_CLK_MANUAL : HAL_CMU_CLK_AUTO;
}

int hal_cmu_reset_set(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        cmu->HRESET_SET = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        cmu->PRESET_SET = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        cmu->ORESET_SET = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        cmu->QRESET_SET = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_SET = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->RESET_SET = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_SET = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        if (id == HAL_CMU_MOD_GLOBAL) {
            hal_psc_ram_ret_during_reset();
            hal_cmu_reset_osc_clock_sel();
        }
        aoncmu->GBL_RESET_SET = (1 << (id - HAL_CMU_AON_MCU));
    } else {
        if (id == HAL_CMU_BTH_H_FLASH1) {
            bthcmu->HRESET_SET = BTH_HRST_FLASH1;
        } else {
            bthcmu->ORESET_SET = BTH_ORST_FLASH1;
        }
    }

    return 0;
}

int hal_cmu_reset_clear(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        cmu->HRESET_CLR = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        cmu->PRESET_CLR = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        cmu->ORESET_CLR = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        cmu->QRESET_CLR = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_CLR = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->RESET_CLR = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_CLR = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        aoncmu->GBL_RESET_CLR = (1 << (id - HAL_CMU_AON_MCU));
    } else {
        if (id == HAL_CMU_BTH_H_FLASH1) {
            bthcmu->HRESET_CLR = BTH_HRST_FLASH1;
        } else {
            bthcmu->ORESET_CLR = BTH_ORST_FLASH1;
        }
    }

    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        __DSB();
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        aocmu_reg_update_wait();
    } else {
        bthcmu->HCLK_ENABLE;
        __DSB();
    }

    return 0;
}

enum HAL_CMU_RST_STATUS_T hal_cmu_reset_get_status(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t status;

    if (id >= HAL_CMU_MOD_QTY) {
        return HAL_CMU_RST_SET;
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        status = cmu->HRESET_SET & (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        status = cmu->PRESET_SET & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        status = cmu->ORESET_SET & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        status = cmu->QRESET_SET & (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = cmu->XRESET_SET & (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->RESET_SET & (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        status = aoncmu->ORESET_SET & (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        status = aoncmu->GBL_RESET_SET & (1 << (id - HAL_CMU_AON_MCU));
    } else {
        if (id == HAL_CMU_BTH_H_FLASH1) {
            status = bthcmu->HRESET_SET & BTH_HRST_FLASH1;
        } else {
            status = bthcmu->ORESET_SET & BTH_ORST_FLASH1;
        }
    }

    return status ? HAL_CMU_RST_CLR : HAL_CMU_RST_SET;
}

int hal_cmu_reset_pulse(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (hal_cmu_reset_get_status(id) == HAL_CMU_RST_SET) {
        return hal_cmu_reset_clear(id);
    }

    if (id < HAL_CMU_MOD_P_CMU) {
        cmu->HRESET_PULSE = (1 << id);
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        cmu->PRESET_PULSE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_MOD_Q_DISPN2D) {
        cmu->ORESET_PULSE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_X_CORE0) {
        cmu->QRESET_PULSE = (1 << (id - HAL_CMU_MOD_Q_DISPN2D));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_PULSE = (1 << (id - HAL_CMU_MOD_X_CORE0));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->RESET_PULSE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_PULSE = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        aoncmu->GBL_RESET_PULSE = (1 << (id - HAL_CMU_AON_MCU));
    } else {
        if (id == HAL_CMU_BTH_H_FLASH1) {
            bthcmu->HRESET_PULSE = BTH_HRST_FLASH1;
        } else {
            bthcmu->ORESET_PULSE = BTH_ORST_FLASH1;
        }
    }

    __DSB();
    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        // Total 3 CLK-26M cycles needed
        // AOCMU runs in 26M clock domain and its read operations consume at least 1 26M-clock cycle.
        // (Whereas its write operations will finish at 1 HCLK cycle -- finish once in async bridge fifo)
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
    } else {
        bthcmu->HCLK_ENABLE;
        bthcmu->HCLK_ENABLE;
        bthcmu->HCLK_ENABLE;
    }
    __DSB();

    return 0;
}

#ifdef CORE_SLEEP_POWER_DOWN
BOOT_TEXT_SRAM_LOC
#else
BOOT_TEXT_FLASH_LOC
#endif
void hal_cmu_timer_select_clock(uint32_t timer_base, enum HAL_CMU_TIMER_CLOCK_T sel)
{
    uint32_t lock;
    volatile uint32_t *reg;
    uint32_t val;

    reg = &cmu->PERIPH_CLK;
    if (timer_base == SYS_TIMER0_BASE) {
        val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 0));
    } else if (timer_base == SYS_TIMER1_BASE) {
        val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 1));
    } else if (timer_base == SYS_TIMER2_BASE) {
        val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
    } else if (timer_base == SYS_TIMER3_BASE) {
        val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 3));
    } else {
        return;
    }

    lock = int_lock();
    if (sel == HAL_CMU_TIMER_CLOCK_FAST) {
        // 6.5M
        *reg |= val;
    } else {
        // 16K
        *reg &= ~val;
    }
    int_unlock(lock);
}

int TIMER1_SEL_LOC hal_cmu_fast_timer_init(void)
{
    uint32_t val = 0;

#ifdef LOW_SYS_FREQ
#ifndef CMU_FAST_TIMER_WITH_LOW_SYS_FREQ
#error "CMU_FAST_TIMER_WITH_LOW_SYS_FREQ must be defined in plat_addr_map_bestxxxx.h when LOW_SYS_FREQ=1"
#endif
#ifdef LOW_SYS_FREQ_3P25M
    // Fast timer div=32
    val = 3;
#elif defined(LOW_SYS_FREQ_6P5M)
    // Fast timer div=16
    val = 2;
#else
    // Fast timer div=8
    val = 1;
#endif
#endif
    //aoncmu->CLK_OUT = SET_BITFIELD(aoncmu->CLK_OUT, AON_CMU_CFG_TIMER_FAST, val);
    cmu->PERIPH_CLK = SET_BITFIELD(cmu->PERIPH_CLK, CMU_CFG_TIMER_FAST, val);

    return 0;
}

int hal_cmu_timer_clock_enable(uint32_t timer_base)
{
    enum HAL_CMU_MOD_ID_T mod;
    enum HAL_CMU_MOD_ID_T apb;

    if (timer_base == SYS_TIMER0_BASE) {
        mod = HAL_CMU_MOD_O_TIMER0;
        apb = HAL_CMU_MOD_P_TIMER0;
    } else if (timer_base == SYS_TIMER1_BASE) {
        mod = HAL_CMU_MOD_O_TIMER1;
        apb = HAL_CMU_MOD_P_TIMER1;
    } else if (timer_base == SYS_TIMER2_BASE) {
        mod = HAL_CMU_MOD_O_TIMER2;
        apb = HAL_CMU_MOD_P_TIMER2;
    } else if (timer_base == SYS_TIMER3_BASE) {
        mod = HAL_CMU_MOD_O_TIMER3;
        apb = HAL_CMU_MOD_P_TIMER3;
    } else {
        return 1;
    }

    if (hal_cmu_clock_get_status(mod) == HAL_CMU_CLK_DISABLED) {
        hal_cmu_clock_enable(mod);
        hal_cmu_clock_enable(apb);
        hal_cmu_reset_clear(mod);
        hal_cmu_reset_clear(apb);
    }

    return 0;
}

int hal_cmu_timer_clock_disable(uint32_t timer_base)
{
    enum HAL_CMU_MOD_ID_T mod;
    enum HAL_CMU_MOD_ID_T apb;

    if (timer_base == SYS_TIMER0_BASE) {
        mod = HAL_CMU_MOD_O_TIMER0;
        apb = HAL_CMU_MOD_P_TIMER0;
    } else if (timer_base == SYS_TIMER1_BASE) {
        mod = HAL_CMU_MOD_O_TIMER1;
        apb = HAL_CMU_MOD_P_TIMER1;
    } else if (timer_base == SYS_TIMER2_BASE) {
        mod = HAL_CMU_MOD_O_TIMER2;
        apb = HAL_CMU_MOD_P_TIMER2;
    } else if (timer_base == SYS_TIMER3_BASE) {
        mod = HAL_CMU_MOD_O_TIMER3;
        apb = HAL_CMU_MOD_P_TIMER3;
    } else {
        return 1;
    }

    hal_cmu_reset_set(mod);
    hal_cmu_reset_set(apb);
    hal_cmu_clock_disable(mod);
    hal_cmu_clock_disable(apb);

    return 0;
}

#ifdef CMU_FAST_TIMER_WITH_LOW_SYS_FREQ
uint32_t BOOT_TEXT_SRAM_LOC hal_cmu_get_fast_timer_freq(void)
{
    uint32_t div = 4;

#ifdef LOW_SYS_FREQ
#ifdef LOW_SYS_FREQ_3P25M
    div = 32;
#elif defined(LOW_SYS_FREQ_6P5M)
    div = 16;
#else
    div = 8;
#endif
#endif
    return hal_cmu_get_crystal_freq() / div;
}
#endif

#if !defined(ROM_BUILD) && (defined(ARM_CMSE) || defined(ARM_CMNS))
void TZ_hal_cmu_update_sys_pll_sel_S(enum HAL_CMU_PLL_T pll);

#ifdef ARM_CMSE
CMSE_API
void TZ_hal_cmu_update_sys_pll_sel_S(enum HAL_CMU_PLL_T pll)
{
    sys_pll_sel = pll;
}
#endif
#endif

int BOOT_TEXT_FLASH_LOC hal_cmu_sys_select_pll(enum HAL_CMU_PLL_T pll)
{
    int ret;

    ret = hal_cmu_axi_sys_select_pll(pll);
    if (ret) {
        return ret;
    }
#ifndef ROM_BUILD
    sys_pll_sel = pll;
#ifdef ARM_CMNS
    TZ_hal_cmu_update_sys_pll_sel_S(pll);
#endif
#endif
    return ret;
}

int hal_cmu_get_pll_status(enum HAL_CMU_PLL_T pll)
{
    if (0) {
#ifndef ROM_BUILD
    } else if (pll == sys_pll_sel) {
        return !!(cmu->SYS_CLK_ENABLE & CMU_EN_PLL_ENABLE);
#endif
    } else if (pll == HAL_CMU_PLL_BB) {
        return !!(aoncmu->TOP_CLK_ENABLE & AON_CMU_EN_CLK_TOP_PLLBB_ENABLE);
    } else if (pll == HAL_CMU_PLL_DSI) {
        return !!(aoncmu->TOP_CLK_ENABLE & AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE);
    } else if (pll == HAL_CMU_PLL_USB) {
        return !!(aoncmu->TOP_CLK_ENABLE & AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE);
    }

    return 0;
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
int TZ_hal_cmu_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

int TZ_hal_cmu_pll_disable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

#ifdef ARM_CMSE
CMSE_API
int TZ_hal_cmu_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return hal_cmu_pll_enable(pll, user);
}

CMSE_API
int TZ_hal_cmu_pll_disable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return hal_cmu_pll_disable(pll, user);
}
#endif
#endif

BOOT_TEXT_FLASH_LOC
int hal_cmu_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
#ifdef ARM_CMNS
    return TZ_hal_cmu_pll_enable_S(pll, user);
#else // !ARM_CMNS
    uint32_t pu_val;
    uint32_t en_val;
    uint32_t en_val1;
    uint32_t lock;
    uint32_t start;
    uint32_t timeout;

    if (pll >= HAL_CMU_PLL_QTY) {
        return 1;
    }
    if (user >= HAL_CMU_PLL_USER_QTY && user != HAL_CMU_PLL_USER_ALL) {
        return 2;
    }

    if (pll == HAL_CMU_PLL_BB) {
        pu_val = AON_CMU_PU_PLLBB_ENABLE;
        en_val = AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        en_val1 = AON_CMU_EN_CLK_PLLBB_MCU_ENABLE;
    } else {
        pu_val = AON_CMU_PU_PLLUSB_ENABLE;
        en_val = AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE;
        en_val1 = AON_CMU_EN_CLK_PLLUSB_MCU_ENABLE;
    }

    lock = int_lock();
#ifdef RC_CLK_ENABLE
    if (rc_enabled) {
        uint32_t k;

        for (k = 0; k < ARRAY_SIZE(pll_user_map); k++) {
            if (pll_user_map[k]) {
                break;
            }
        }
        if (k >= ARRAY_SIZE(pll_user_map)) {
            hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_AXI_PLL);
            if (rc_enabled) {
                hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
            }
        }
    }
#endif
    if (pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
#ifndef ROM_BUILD
        if (pll == sys_pll_sel) {
            cmu->SYS_CLK_ENABLE = CMU_PU_PLL_ENABLE;
        } else
#endif
        {
            aoncmu->TOP_CLK_ENABLE = pu_val;
        }
        // Wait at least 10us for clock ready
        hal_sys_timer_delay_us(20);
    }
    if (user < HAL_CMU_PLL_USER_QTY) {
        pll_user_map[pll] |= (1 << user);
    }
    int_unlock(lock);

    start = hal_sys_timer_get();
    timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
    do {
#ifndef ROM_BUILD
        if (pll == sys_pll_sel) {
            if (cmu->SYS_CLK_ENABLE & CMU_EN_PLL_ENABLE) {
                break;
            }
        } else
#endif
        {
            if (aoncmu->TOP_CLK_ENABLE & en_val) {
                break;
            }
        }
    } while ((hal_sys_timer_get() - start) < timeout);

#ifndef ROM_BUILD
    if (pll == sys_pll_sel) {
        cmu->SYS_CLK_ENABLE = CMU_EN_PLL_ENABLE;
    } else
#endif
    {
        aoncmu->TOP_CLK_ENABLE = en_val;
    }
    aoncmu->TOP_CLK1_ENABLE = en_val1;

    return 0;
#endif // !ARM_CMNS
}

int hal_cmu_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
#ifdef ARM_CMNS
    return TZ_hal_cmu_pll_disable_S(pll, user);
#else // !ARM_CMNS
    uint32_t pu_val;
    uint32_t en_val;
    uint32_t en_val1;
    uint32_t lock;

    if (pll >= HAL_CMU_PLL_QTY) {
        return 1;
    }
    if (user >= HAL_CMU_PLL_USER_QTY && user != HAL_CMU_PLL_USER_ALL) {
        return 2;
    }

    if (pll == HAL_CMU_PLL_BB) {
        pu_val = AON_CMU_PU_PLLBB_DISABLE;
        en_val = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE;
        en_val1 = AON_CMU_EN_CLK_PLLBB_MCU_DISABLE;
    } else {
        pu_val = AON_CMU_PU_PLLUSB_DISABLE;
        en_val = AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE;
        en_val1 = AON_CMU_EN_CLK_PLLUSB_MCU_DISABLE;
    }

    lock = int_lock();
    if (user < HAL_CMU_PLL_USER_ALL) {
        pll_user_map[pll] &= ~(1 << user);
    }
    if (pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
        aoncmu->TOP_CLK1_DISABLE = en_val1;
#ifndef ROM_BUILD
        if (pll == sys_pll_sel) {
            cmu->SYS_CLK_DISABLE = CMU_EN_PLL_DISABLE;
            cmu->SYS_CLK_DISABLE = CMU_PU_PLL_DISABLE;
        } else
#endif
        {
            aoncmu->TOP_CLK_DISABLE = en_val;
            aoncmu->TOP_CLK_DISABLE = pu_val;
        }
    }
#ifdef RC_CLK_ENABLE
    if (rc_enabled) {
        uint32_t k;

        for (k = 0; k < ARRAY_SIZE(pll_user_map); k++) {
            if (pll_user_map[k]) {
                break;
            }
        }
        if (k >= ARRAY_SIZE(pll_user_map)) {
            hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_AXI_PLL);
        }
    }
#endif
    int_unlock(lock);

    return 0;
#endif // !ARM_CMNS
}

void hal_cmu_low_freq_mode_enable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{
#ifndef ROM_BUILD
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_AXI_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        low_freq = HAL_CMU_AXI_FREQ_192M;
    } else
#endif
    {
#ifdef OSC_26M_X4_AUD2BB
        low_freq = HAL_CMU_AXI_FREQ_96M;
#else
        low_freq = HAL_CMU_AXI_FREQ_48M;
#endif
    }

    if (old_freq > low_freq && new_freq <= low_freq) {
        pll = sys_pll_sel;
        hal_cmu_pll_disable(pll, HAL_CMU_PLL_USER_SYS);
    }
#endif
}

void hal_cmu_low_freq_mode_disable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{
#ifndef ROM_BUILD
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_AXI_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        low_freq = HAL_CMU_AXI_FREQ_192M;
    } else
#endif
    {
#ifdef OSC_26M_X4_AUD2BB
        low_freq = HAL_CMU_AXI_FREQ_96M;
#else
        low_freq = HAL_CMU_AXI_FREQ_48M;
#endif
    }

    if (old_freq <= low_freq && new_freq > low_freq) {
        pll = sys_pll_sel;
        hal_cmu_pll_enable(pll, HAL_CMU_PLL_USER_SYS);
    }
#endif
}

enum HAL_CMU_DISPLAY_MOD_T {
    HAL_CMU_DISPLAY_MOD_LCDC = 0,
    HAL_CMU_DISPLAY_MOD_GPU,
    HAL_CMU_DISPLAY_MOD_JPEG,
    HAL_CMU_DISPLAY_MOD_JPEG1,

    HAL_CMU_DISPLAY_MOD_QTY,
};

static void hal_cmu_disppre_hclk_enable(bool ena, int mod)
{
    static uint8_t disp_mod_map = 0;
    uint32_t lock;

    if (mod >= HAL_CMU_DISPLAY_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (ena) {
        bool set = true;
        if (disp_mod_map) {
            set = false;
        }
        disp_mod_map |= (1 << mod);
        if (set) {
            hal_cmu_clock_enable(HAL_CMU_MOD_H_DISPPRE);
            hal_cmu_reset_clear(HAL_CMU_MOD_H_DISPPRE);
        }
    } else {
        disp_mod_map &= ~(1 << mod);
        if (!disp_mod_map) {
            hal_cmu_reset_set(HAL_CMU_MOD_H_DISPPRE);
            hal_cmu_clock_disable(HAL_CMU_MOD_H_DISPPRE);
        }
    }
    int_unlock(lock);
}

static void hal_cmu_dispb_xclk_enable(bool ena, int mod)
{
    static uint8_t disp_mod_map = 0;
    uint32_t lock;

    if (mod >= HAL_CMU_DISPLAY_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (ena) {
        bool set = true;
        if (disp_mod_map) {
            set = false;
        }
        disp_mod_map |= (1 << mod);
        if (set) {
            hal_cmu_clock_enable(HAL_CMU_MOD_X_DISPB);
            hal_cmu_reset_clear(HAL_CMU_MOD_X_DISPB);
        }
    } else {
        disp_mod_map &= ~(1 << mod);
        if (!disp_mod_map) {
            hal_cmu_reset_set(HAL_CMU_MOD_X_DISPB);
            hal_cmu_clock_disable(HAL_CMU_MOD_X_DISPB);
        }
    }
    int_unlock(lock);
}

void hal_cmu_gpu_set_mhz(uint32_t freqmhz)
{
    if (freqmhz == 24) {
        cmu->UART_CLK &= ~(CMU_SEL_FAST_GPU | CMU_SEL_OSCX2_GPU | CMU_SEL_PLL_GPU);
        cmu->UART_CLK |= CMU_SEL_SLOW_GPU;
    } else if (freqmhz == 48) {
        cmu->UART_CLK &= ~(CMU_SEL_PLL_GPU | CMU_SEL_SLOW_GPU);
        cmu->UART_CLK |= CMU_SEL_FAST_GPU | CMU_SEL_OSCX2_GPU;
    } else if (freqmhz == 96) {
        cmu->UART_CLK &= ~(CMU_SEL_OSCX2_GPU | CMU_SEL_PLL_GPU | CMU_SEL_SLOW_GPU);
        cmu->UART_CLK |= CMU_SEL_FAST_GPU;
    } else if (freqmhz > 0) {
#ifdef AUD_PLL_DOUBLE
        uint8_t div = (400 + freqmhz - 1) / freqmhz;
#else
        uint8_t div = (200 + freqmhz - 1) / freqmhz;
#endif

        hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_GPU);

        cmu->UART_CLK &= ~(CMU_SEL_SLOW_GPU | CMU_SEL_FAST_GPU | CMU_SEL_OSCX2_GPU);

        if (div < 2) {
            cmu->UART_CLK &= ~(CMU_RSTN_DIV_GPU);
            cmu->UART_CLK |= (CMU_SEL_PLL_GPU | CMU_BYPASS_DIV_GPU);
        } else {
            div -= 2;
            if (div > 3)
                div = 3;
            cmu->UART_CLK &= ~(CMU_BYPASS_DIV_GPU | CMU_CFG_DIV_GPU_MASK);
            cmu->UART_CLK |= (CMU_SEL_PLL_GPU | CMU_CFG_DIV_GPU(div) | CMU_RSTN_DIV_GPU);
        }
    }

    if (!(cmu->UART_CLK & CMU_SEL_PLL_GPU))
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_GPU);
}

#define GPU_USE_PLL
void hal_cmu_gpu_clock_enable(uint32_t freqmhz)
{
    #ifdef GPU_USE_PLL
    //while(0)
    {
    // CMU_CFG_DIV_GPU(value), valid value range is  0x0 ~ 0x3, gpu_clk = pll_clk/(value + 2)
    hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_GPU);
    cmu->UART_CLK |= CMU_SEL_PLL_GPU|CMU_CFG_DIV_GPU(0x0);    //200M
    //cmu->UART_CLK |= CMU_SEL_PLL_GPU|CMU_CFG_DIV_GPU(0x2);  //100M
    //cmu->UART_CLK |= CMU_SEL_PLL_GPU|CMU_CFG_DIV_GPU(0x3);   //80M
    }

    cmu->UART_CLK &=~(CMU_BYPASS_DIV_GPU);
    cmu->UART_CLK |=(CMU_RSTN_DIV_GPU);
    #else
    //cmu->UART_CLK |= CMU_SEL_SLOW_GPU; //24M
    //cmu->UART_CLK |= CMU_SEL_SLOW_GPU | CMU_SEL_OSC_2_GPU ; //12M
    cmu->UART_CLK |= CMU_SEL_FAST_GPU | CMU_SEL_OSCX2_GPU ; //48M
    #endif

    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_GPUX1);

    hal_cmu_reset_set(HAL_CMU_MOD_H_GPU);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_GPU);

    hal_cmu_reset_set(HAL_CMU_MOD_X_GPU);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_GPU);

    hal_cmu_reset_set(HAL_CMU_MOD_O_GPUX1);
    hal_sys_timer_delay(2);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_GPUX1);
}

void hal_cmu_gpu_clock_disable(void)
{
    uint32_t lock;
    uint32_t timeout = 1000;

    lock = int_lock();
    cmu->CFG_FORCE_LP |= CMU_CFG_FORCE_LP_GPU;
    int_unlock(lock);
    while (((cmu->FORCE_ACK & CMU_FORCE_ACK_GPU) == 0) && timeout--) {
        hal_sys_timer_delay_us(10);
    }
    ASSERT((cmu->FORCE_ACK & CMU_FORCE_ACK_GPU), "gpu no rsp");

    hal_cmu_reset_set(HAL_CMU_MOD_H_GPU);
    hal_cmu_reset_set(HAL_CMU_MOD_X_GPU);
    hal_cmu_reset_set(HAL_CMU_MOD_O_GPUX1);
    hal_sys_timer_delay_us(5);

    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_GPUX1);
    hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_GPU);
    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_GPU);

    lock = int_lock();
    cmu->CFG_FORCE_LP &= ~CMU_CFG_FORCE_LP_GPU;
    int_unlock(lock);
}

void hal_cmu_gpu_wakeup(void)
{
    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_GPUX1);
}

void hal_cmu_gpu_sleep(void)
{
    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_GPUX1);
}

static void hal_cmu_u55_clk_auto_gate_enable(void)
{
    cmu->DSP_CG_CFG &= ~CMU_CFG_U55_CLK_FORCE;
}

static void hal_cmu_u55_clk_auto_gate_disable(void)
{
    cmu->DSP_CG_CFG |= CMU_CFG_U55_CLK_FORCE;
}

void hal_cmu_u55_set_cfg(bool secure_en, bool privilege_en)
{
    if (secure_en) {
        aonsec->NONSEC_I2C &= ~AON_SEC_U55_SEC_PORSL;
    } else {
        aonsec->NONSEC_I2C |= AON_SEC_U55_SEC_PORSL;
    }
    if (privilege_en) {
        aonsec->NONSEC_I2C |= AON_SEC_U55_SEC_PORPL;
    } else {
        aonsec->NONSEC_I2C &= ~AON_SEC_U55_SEC_PORPL;
    }
}

int hal_cmu_u55_set_freq(enum HAL_CMU_U55_FREQ_T freq)
{
    uint32_t lock;
    lock = int_lock();
    dsp_user_freq[1] = (enum HAL_CMU_AXI_FREQ_T)freq;
    hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, MAX(dsp_user_freq[0], dsp_user_freq[1]));
    int_unlock(lock);
    return 0;
}

void hal_cmu_u55_enable(void)
{
    hal_psc_u55_enable();
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_U55);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_U55);
    hal_cmu_u55_clk_auto_gate_enable();
}

void hal_cmu_u55_disable(void)
{
    hal_cmu_u55_clk_auto_gate_disable();
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_U55);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_U55);
    hal_psc_u55_disable();
}

#ifdef BBPLL_MHZ
#define LCDC_QSPI_PLL_MHZ      BBPLL_MHZ
#elif defined(AUD_PLL_DOUBLE)
#define LCDC_QSPI_PLL_MHZ      400
#else
#define LCDC_QSPI_PLL_MHZ      200
#endif
#define LCDC_QSPI_PLL_DIV(freq) \
        ((freq == 0) ? 0xff : ((LCDC_QSPI_PLL_MHZ + freq - 1) / freq - 2))

uint32_t hal_cmu_lcdc_get_pixmhz(void)
{
    uint32_t enable = cmu->DSI_CLK_ENABLE;

    if (enable & CMU_SEL_PLL_PIX_ENABLE) {
        if (enable & CMU_BYPASS_DIV_PIX_ENABLE)
            return LCDC_QSPI_PLL_MHZ;

        uint32_t div = GET_BITFIELD(cmu->I2S1_CLK, CMU_CFG_DIV_PIX) + 2;
        uint32_t freq = LCDC_QSPI_PLL_MHZ / div;
        if (LCDC_QSPI_PLL_MHZ % div)
            freq++;
        return freq;
    } else if (enable & CMU_SEL_OSCX4_PIX_ENABLE) {
        return 96;
    } else if (enable & CMU_SEL_OSCX2_PIX_ENABLE) {
        return 48;
    } else {
        return 24;
    }
}

int hal_cmu_lcdc_set_pixmhz(uint32_t freqmhz)
{
    int ret = 0;
    uint32_t enable = 0;
    uint32_t disable = (CMU_SEL_PLL_PIX_DISABLE | CMU_RSTN_DIV_PIX_DISABLE |
                        CMU_BYPASS_DIV_PIX_DISABLE | CMU_SEL_OSCX4_PIX_DISABLE |
                        CMU_SEL_OSCX2_PIX_DISABLE);

    if (freqmhz >= 24 && freqmhz <= 25) {
        /* OSCX1 */
    } else if (freqmhz >= 48 && freqmhz <= 50) {
        /* OSCX2 */
        disable &= ~CMU_SEL_OSCX2_PIX_DISABLE;
        enable |= CMU_SEL_OSCX2_PIX_ENABLE;
    } else if (freqmhz >= 96 && freqmhz <= 104) {
        /* OSCX4 */
        disable &= ~CMU_SEL_OSCX4_PIX_DISABLE;
        enable |= CMU_SEL_OSCX4_PIX_ENABLE;
    } else {
        /* PLL */
        if (freqmhz >= LCDC_QSPI_PLL_MHZ) { /* bypass */
            disable &= ~(CMU_SEL_PLL_PIX_DISABLE | CMU_BYPASS_DIV_PIX_DISABLE);
            enable |= CMU_SEL_PLL_PIX_ENABLE | CMU_BYPASS_DIV_PIX_ENABLE;
        } else { /* with divider */
            uint32_t lock;
            uint32_t div = LCDC_QSPI_PLL_DIV(freqmhz);

            if (div > 15) {
                ret = -1;
                goto _exit;
            }

            lock = int_lock();
            cmu->I2S1_CLK = SET_BITFIELD(cmu->I2S1_CLK, CMU_CFG_DIV_PIX, div);
            int_unlock(lock);

            disable &= ~(CMU_SEL_PLL_PIX_DISABLE | CMU_RSTN_DIV_PIX_DISABLE);
            enable |= CMU_SEL_PLL_PIX_ENABLE | CMU_RSTN_DIV_PIX_ENABLE;
        }
    }

_exit:
    if (enable & CMU_SEL_PLL_PIX_ENABLE)
        hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_LCDC);

    cmu->DSI_CLK_ENABLE = enable;
    cmu->DSI_CLK_DISABLE = disable;

    if (disable & CMU_SEL_PLL_PIX_DISABLE)
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_LCDC);

    g_pixmhz = hal_cmu_lcdc_get_pixmhz();
    return ret;
}

uint32_t hal_cmu_lcdc_get_qspimhz(void)
{
    uint32_t enable = cmu->DSI_CLK_ENABLE;

    if (enable & CMU_SEL_PLL_QSPI_ENABLE) {
        if (enable & CMU_BYPASS_DIV_QSPI_ENABLE)
            return LCDC_QSPI_PLL_MHZ;

        uint32_t div = GET_BITFIELD(cmu->I2S0_CLK, CMU_CFG_DIV_QSPI) + 2;
        uint32_t freq = LCDC_QSPI_PLL_MHZ / div;
        if (LCDC_QSPI_PLL_MHZ % div)
            freq++;
        return freq;
    } else if (enable & CMU_SEL_OSCX4_QSPI_ENABLE) {
        return 96;
    } else if (enable & CMU_SEL_OSCX2_QSPI_ENABLE) {
        return 48;
    } else {
        return 24;
    }
}

int hal_cmu_lcdc_set_qspimhz(uint32_t freqmhz)
{
    int ret = 0;
    uint32_t enable = 0;
    uint32_t disable = (CMU_BYPASS_DIV_QSPI_DISABLE | CMU_SEL_PLL_QSPI_DISABLE |
                        CMU_RSTN_DIV_QSPI_DISABLE | CMU_SEL_OSCX2_QSPI_DISABLE |
                        CMU_SEL_OSCX4_QSPI_DISABLE);

    if (freqmhz >= 24 && freqmhz <= 25) {
        /* OSCX1 */
    } else if (freqmhz >= 48 && freqmhz <= 50) {
        /* OSCX2 */
        disable &= ~CMU_SEL_OSCX2_QSPI_DISABLE;
        enable |= CMU_SEL_OSCX2_QSPI_ENABLE;
    } else if (freqmhz >= 96 && freqmhz <= 104) {
        /* OSCX4 */
        disable &= ~CMU_SEL_OSCX4_QSPI_DISABLE;
        enable |= CMU_SEL_OSCX4_QSPI_ENABLE;
    } else {
        /* PLL */
        if (freqmhz >= LCDC_QSPI_PLL_MHZ) { /* bypass */
            disable &= ~(CMU_SEL_PLL_QSPI_DISABLE | CMU_BYPASS_DIV_QSPI_DISABLE);
            enable |= CMU_SEL_PLL_QSPI_ENABLE | CMU_BYPASS_DIV_QSPI_ENABLE;
        } else { /* with divider */
            uint32_t lock;
            uint32_t div = LCDC_QSPI_PLL_DIV(freqmhz);

            if (div > 15) {
                ret = -1;
                goto _exit;
            }

            lock = int_lock();
            cmu->I2S0_CLK = SET_BITFIELD(cmu->I2S0_CLK, CMU_CFG_DIV_QSPI, div);
            int_unlock(lock);

            disable &= ~(CMU_SEL_PLL_QSPI_DISABLE | CMU_RSTN_DIV_QSPI_DISABLE);
            enable |= CMU_SEL_PLL_QSPI_ENABLE | CMU_RSTN_DIV_QSPI_ENABLE;
        }
    }

_exit:
    if (enable & CMU_SEL_PLL_QSPI_ENABLE)
        hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_QSPI);

    cmu->DSI_CLK_ENABLE = enable;
    cmu->DSI_CLK_DISABLE = disable;

    if (disable & CMU_SEL_PLL_QSPI_DISABLE)
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_QSPI);

    g_qspimhz = hal_cmu_lcdc_get_qspimhz();
    return ret;
}


static void hal_cmu_lcdc_clksrc_enable(uint16_t pixmhz)
{
    cmu->LCDC_CLK = (cmu->LCDC_CLK & ~(CMU_RSTN_DIV_LCDCP | CMU_SEL_PLL_LCDCP)) | CMU_SEL_OSCX4_LCDCP;

    hal_cmu_lcdc_set_pixmhz(pixmhz);
}

static void hal_cmu_lcdc_clksrc_disable(void)
{
    uint32_t enable = cmu->DSI_CLK_ENABLE;

    cmu->DSI_CLK_DISABLE = CMU_SEL_PLL_PIX_DISABLE | CMU_RSTN_DIV_PIX_DISABLE |
                           CMU_BYPASS_DIV_PIX_DISABLE | CMU_SEL_OSCX4_PIX_DISABLE |
                           CMU_SEL_OSCX2_PIX_DISABLE;

    if (enable & CMU_SEL_PLL_PIX_ENABLE)
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_LCDC);
}

static void hal_cmu_lcdc_qspi_clksrc_enable(uint16_t freqmhz)
{
    hal_cmu_lcdc_set_qspimhz(freqmhz);
}

static void hal_cmu_lcdc_qspi_clksrc_disable(void)
{
    uint32_t enable = cmu->DSI_CLK_ENABLE;

    cmu->DSI_CLK_DISABLE = CMU_BYPASS_DIV_QSPI_DISABLE | CMU_SEL_PLL_QSPI_DISABLE |
                           CMU_RSTN_DIV_QSPI_DISABLE | CMU_SEL_OSCX2_QSPI_DISABLE |
                           CMU_SEL_OSCX4_QSPI_DISABLE;

    if (enable & CMU_SEL_PLL_QSPI_ENABLE)
        hal_cmu_pll_disable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_QSPI);
}

void hal_cmu_dsi_phy_reset_set(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_DSI);
}

void hal_cmu_dsi_phy_reset_clear(void)
{
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_DSI);
}

void hal_cmu_dsi_clock_enable(void)
{
    hal_psc_display_enable(HAL_PSC_DISPLAY_MOD_DSI);
    hal_cmu_pll_enable(HAL_CMU_PLL_DSI, HAL_CMU_PLL_USER_DSI);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_DSI);

    hal_cmu_dsi_phy_reset_clear();
}

void hal_cmu_dsi_clock_disable(void)
{
    hal_cmu_dsi_phy_reset_set();

    hal_cmu_clock_disable(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_DSI);
    hal_cmu_pll_disable(HAL_CMU_PLL_DSI, HAL_CMU_PLL_USER_DSI);
    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_DSI);
}

void hal_cmu_dsi_sleep(void)
{
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_DSI);
    hal_cmu_pll_disable(HAL_CMU_PLL_DSI, HAL_CMU_PLL_USER_DSI);
}

void hal_cmu_dsi_wakeup(void)
{
    hal_cmu_pll_enable(HAL_CMU_PLL_DSI, HAL_CMU_PLL_USER_DSI);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_LCDC_P);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_DSI);
}

void hal_cmu_lcdc_clock_enable(uint32_t pixmhz)
{
    hal_cmu_lcdc_clksrc_enable(pixmhz);
    hal_psc_display_enable(HAL_PSC_DISPLAY_MOD_LCDC);

    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_dispb_xclk_enable(true, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_DISP);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_DISP);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_TV);

    hal_cmu_reset_set(HAL_CMU_MOD_H_LCDC);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_LCDC);

    hal_cmu_reset_set(HAL_CMU_MOD_H_DISP);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_DISP);

    hal_cmu_reset_set(HAL_CMU_MOD_X_DISP);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_DISP);

    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_TV);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_TV);
}

void hal_cmu_lcdc_clock_disable(void)
{
    uint32_t lock;
    uint32_t timeout = 1000;

    lock = int_lock();
    cmu->CFG_FORCE_LP |= CMU_CFG_FORCE_LP_DISPLAY;
    int_unlock(lock);
    while (((cmu->FORCE_ACK & CMU_FORCE_ACK_DISPLAY) == 0) && timeout--) {
        hal_sys_timer_delay_us(10);
    }
    ASSERT((cmu->FORCE_ACK & CMU_FORCE_ACK_DISPLAY), "disp/lcdc no rsp");

    hal_cmu_reset_set(HAL_CMU_MOD_H_LCDC);
    hal_cmu_reset_set(HAL_CMU_MOD_H_DISP);
    hal_cmu_reset_set(HAL_CMU_MOD_X_DISP);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_TV);

    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_dispb_xclk_enable(false, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_DISP);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_DISP);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_TV);
    hal_cmu_lcdc_clksrc_disable();
    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_LCDC);

    lock = int_lock();
    cmu->CFG_FORCE_LP &= ~CMU_CFG_FORCE_LP_DISPLAY;
    int_unlock(lock);
}

void hal_cmu_lcdc_sleep(void)
{
    /*
     * reset set  HAL_CMU_MOD_Q_DIS_PN HAL_CMU_MOD_Q_DIS_TV will
     * cause dsi happen some error
     */
    // hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PN);
    // hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_TV);

    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_dispb_xclk_enable(false, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_DISP);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_DISP);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_TV);
    hal_cmu_lcdc_clksrc_disable();
}

void hal_cmu_lcdc_wakeup(void)
{
    hal_cmu_lcdc_clksrc_enable(g_pixmhz);
    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_dispb_xclk_enable(true, HAL_CMU_DISPLAY_MOD_LCDC);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_DISP);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_DISP);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PN);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_TV);

    /*
     * reset set  HAL_CMU_MOD_Q_DIS_PN HAL_CMU_MOD_Q_DIS_TV will
     * cause dsi happen some error
     */
    // hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_PN);
    // hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_TV);
}

void hal_cmu_lcdc_disp_pn_reset(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PN);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_PN);

    hal_cmu_reset_set(HAL_CMU_MOD_X_DISP);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_DISP);

    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_TV);
    hal_sys_timer_delay(1);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_TV);
}

void hal_cmu_lcdc_qspi_clock_enable(uint32_t freqmhz)
{
    hal_cmu_lcdc_qspi_clksrc_enable(freqmhz);
    hal_psc_display_enable(HAL_PSC_DISPLAY_MOD_QSPI);

    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_QSPI);

    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_DIS_QSPI);
}

void hal_cmu_lcdc_qspi_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_reset_set(HAL_CMU_MOD_Q_DIS_QSPI);

    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_QSPI);
    hal_cmu_lcdc_qspi_clksrc_disable();
    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_QSPI);
}

void hal_cmu_lcdc_qspi_sleep(void)
{
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_DIS_QSPI);
    hal_cmu_lcdc_qspi_clksrc_disable();
}

void hal_cmu_lcdc_qspi_wakeup(void)
{
    hal_cmu_lcdc_qspi_clksrc_enable(g_qspimhz);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_PIX);
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_DIS_QSPI);
}

void hal_cmu_rom_enable_pll(void)
{
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_BB);
    hal_cmu_sys_select_pll(HAL_CMU_PLL_BB);
    hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_SYS);
    // Enable PLL on BTH as well
#ifdef SIMU
    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_BTH_CLR) == 0) {
        return;
    }
#endif
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_PLL_ENABLE;
    aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_PLLBB_BTH_ENABLE;
}

void hal_cmu_jpeg_clock_enable(void)
{
    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_JPEG);

    hal_psc_display_enable(HAL_PSC_DISPLAY_MOD_JPEG);

    hal_cmu_clock_enable(HAL_CMU_MOD_H_JPEG);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_JPEG);
}

void hal_cmu_jpeg_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_JPEG);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_JPEG);

    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_JPEG);
    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_JPEG);
}

void hal_cmu_jpeg1_clock_enable(void)
{
    hal_cmu_disppre_hclk_enable(true, HAL_CMU_DISPLAY_MOD_JPEG1);

    hal_psc_storage_enable(HAL_PSC_STORAGE_MOD_JPEG1);

    hal_cmu_clock_enable(HAL_CMU_MOD_H_JPEG1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_JPEG1);
}

void hal_cmu_jpeg1_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_JPEG1);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_JPEG1);

    hal_psc_storage_disable(HAL_PSC_STORAGE_MOD_JPEG1);
    hal_cmu_disppre_hclk_enable(false, HAL_CMU_DISPLAY_MOD_JPEG1);
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_get_sys_pll_sel(enum HAL_CMU_PLL_T *sel);

#ifdef ARM_CMSE
CMSE_API
void TZ_hal_cmu_get_sys_pll_sel(enum HAL_CMU_PLL_T *sel)
{
    sel = cmse_check_address_range(sel, sizeof(*sel), CMSE_NONSECURE);
    if (!sel) {
        return;
    }
    *sel = sys_pll_sel;
}
#endif
#endif

#ifdef ARM_CMSE
BOOT_BSS_LOC
static bool cmu_ns_running;

BOOT_TEXT_SRAM_LOC
int hal_cmu_ns_running(void)
{
    return cmu_ns_running;
}

STATIC_ASSERT(sizeof(struct HAL_CMU_NS_BOOT_PARAM_T) <= TEE_MAILBOX_SIZE, "TEE_MAILBOX_SIZE too small");
STATIC_ASSERT(sizeof(((struct HAL_CMU_NS_BOOT_PARAM_T *)0)->pll_user_map[0]) == sizeof(pll_user_map[0]),
    "Bad pll_user_map type");
STATIC_ASSERT(ARRAY_SIZE(((struct HAL_CMU_NS_BOOT_PARAM_T *)0)->pll_user_map) == ARRAY_SIZE(pll_user_map),
    "Bad pll_user_map array size");

void hal_cmu_set_ns_boot_param(void)
{
    struct HAL_CMU_NS_BOOT_PARAM_T *param;

    param = (struct HAL_CMU_NS_BOOT_PARAM_T *)TEE_MAILBOX_BASE;

    for (uint32_t i = 0; i < ARRAY_SIZE(pll_user_map); i++) {
        param->pll_user_map[i] = pll_user_map[i];
    }

    pmu_set_ns_vcore_req(param);

    cmu_ns_running = true;
}

SRAM_TEXT_LOC
void hal_cmu_get_se_sleep_param(void)
{
    const struct HAL_CMU_NS_BOOT_PARAM_T *param;

    param = (struct HAL_CMU_NS_BOOT_PARAM_T *)TEE_MAILBOX_BASE;

    for (uint32_t i = 0; i < ARRAY_SIZE(pll_user_map); i++) {
        pll_user_map[i] = param->pll_user_map[i];
    }
}

#elif defined(ARM_CMNS)
BOOT_TEXT_FLASH_LOC
void hal_cmu_get_ns_boot_param(void)
{
    const struct HAL_CMU_NS_BOOT_PARAM_T *param;

    param = (struct HAL_CMU_NS_BOOT_PARAM_T *)TEE_MAILBOX_BASE;

    for (uint32_t i = 0; i < ARRAY_SIZE(pll_user_map); i++) {
        pll_user_map[i] = param->pll_user_map[i];
    }

    pmu_get_ns_vcore_req(param);

#ifndef ROM_BUILD
    sys_pll_sel = hal_cmu_get_axi_sys_pll();
#endif
}

SRAM_TEXT_LOC
void hal_cmu_set_se_sleep_param(void)
{
    struct HAL_CMU_NS_BOOT_PARAM_T *param;

    param = (struct HAL_CMU_NS_BOOT_PARAM_T *)TEE_MAILBOX_BASE;

    for (uint32_t i = 0; i < ARRAY_SIZE(pll_user_map); i++) {
        param->pll_user_map[i] = pll_user_map[i];
    }
}

#endif



void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{
#ifdef ARM_CMNS
    TZ_hal_cmu_get_sys_pll_sel(&sys_pll_sel);
#else // !ARM_CMNS
    enum HAL_CMU_PLL_T sys;

    hal_cmu_init_axi_pll_selection();

    // Select twice to set sys_pll_sel
    sys = hal_cmu_get_axi_sys_pll();
    hal_cmu_sys_select_pll(sys);

#if !(defined(ULTRA_LOW_POWER) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(sys, HAL_CMU_PLL_USER_SYS);
#endif

    // Always select one flash pll -- CMU_PU_PLL_ENABLE will check flash pll sel as well
    enum HAL_CMU_PLL_T flash;
#ifdef ROM_BUILD
    flash = HAL_CMU_PLL_BB;
#elif 0 //defined(MCU_HIGH_PERFORMANCE_MODE)
    // System is using AUDPLL (alias of BBPLL).
    // CAUTION: If sys is changed to use BBPLL as well, flash needs a large divider
    //          and high performance mode controlling codes should be located in RAM
    flash = (sys == HAL_CMU_PLL_AUD) ? HAL_CMU_PLL_DSI : HAL_CMU_PLL_AUD;
#else
    flash = sys;
#endif
    hal_cmu_flash_select_pll(flash);

#if defined(FLASH_HIGH_SPEED) || \
        (defined(FLASH_SRC_FREQ_MHZ) && (FLASH_SRC_FREQ_MHZ > 104)) || \
        !(defined(FLASH_LOW_SPEED) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(flash, HAL_CMU_PLL_USER_FLASH);
#endif
#endif // !ARM_CMNS
}

void hal_cmu_codec_set_fault_mask2(uint32_t msk0, uint32_t msk1)
{
    uint32_t lock;

    lock = int_lock();
    // If bit set 1, DAC will be muted when some faults occur
    cmu->M55_CODEC_OBS0 = SET_BITFIELD(cmu->M55_CODEC_OBS0, CMU_MASK_OBS0_CODEC_M55, msk0);
    cmu->M55_GPIO_OBS0 = SET_BITFIELD(cmu->M55_GPIO_OBS0, CMU_MASK_OBS0_GPIO_M55, msk0);
    cmu->ADMA_CH15_REQ = (cmu->ADMA_CH15_REQ &
        ~(CMU_MASK_OBS1_CODEC_M55_MASK | CMU_MASK_OBS1_GPIO_M55_MASK)) |
        CMU_MASK_OBS1_CODEC_M55(msk1) | CMU_MASK_OBS1_GPIO_M55(msk1);
    int_unlock(lock);
}

void hal_cmu_i2s_clock_out_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_EN_CLK_I2S0_OUT;
    } else {
        val = CMU_EN_CLK_I2S1_OUT;
    }

    lock = int_lock();
    cmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_out_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_EN_CLK_I2S0_OUT;
    } else {
        val = CMU_EN_CLK_I2S1_OUT;
    }

    lock = int_lock();
    cmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_pol_clock_out_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_POL_CLK_I2S0_OUT;
    } else {
        val = CMU_POL_CLK_I2S1_OUT;
    }

    lock = int_lock();
    cmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_pol_clock_out_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_POL_CLK_I2S0_OUT;
    } else {
        val = CMU_POL_CLK_I2S1_OUT;
    }

    lock = int_lock();
    cmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_set_slave_mode(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_CLKIN;
    } else {
        val = CMU_SEL_I2S1_CLKIN;
    }

    lock = int_lock();
    cmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_set_master_mode(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_CLKIN;
    } else {
        val = CMU_SEL_I2S1_CLKIN;
    }

    lock = int_lock();
    cmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;
    volatile uint32_t *reg;

    if (id == HAL_I2S_ID_0) {
        val = CMU_EN_CLK_PLL_I2S0;
        reg = &cmu->I2S0_CLK;
    } else {
        val = CMU_EN_CLK_PLL_I2S1;
        reg = &cmu->I2S1_CLK;
    }

    lock = int_lock();
    *reg |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;
    volatile uint32_t *reg;

    if (id == HAL_I2S_ID_0) {
        val = CMU_EN_CLK_PLL_I2S0;
        reg = &cmu->I2S0_CLK;
    } else {
        val = CMU_EN_CLK_PLL_I2S1;
        reg = &cmu->I2S1_CLK;
    }

    lock = int_lock();
    *reg &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_resample_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_OSC;
    } else {
        val = CMU_SEL_I2S1_OSC;
    }
    lock = int_lock();
    cmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_resample_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_OSC;
    } else {
        val = CMU_SEL_I2S1_OSC;
    }
    lock = int_lock();
    cmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_select_external(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_IN;
    } else {
        val = CMU_SEL_I2S1_IN;
    }

    lock = int_lock();
    cmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_select_internal(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = CMU_SEL_I2S0_IN;
    } else {
        val = CMU_SEL_I2S1_IN;
    }

    lock = int_lock();
    cmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

int hal_cmu_i2s_set_div(enum HAL_I2S_ID_T id, uint32_t div)
{
    uint32_t lock;

    if (div < 2) {
        return 1;
    }

    div -= 2;
    if ((div & (CMU_CFG_DIV_I2S0_MASK >> CMU_CFG_DIV_I2S0_SHIFT)) != div) {
        return 1;
    }

    lock = int_lock();
    if (id == HAL_I2S_ID_0) {
        cmu->I2S0_CLK = SET_BITFIELD(cmu->I2S0_CLK, CMU_CFG_DIV_I2S0, div);
    } else {
        cmu->I2S1_CLK = SET_BITFIELD(cmu->I2S1_CLK, CMU_CFG_DIV_I2S1, div);
    }
    int_unlock(lock);

    return 0;
}

int hal_cmu_i2s_mclk_set_div(enum HAL_I2S_ID_T id, uint32_t div)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t val;

    if (div < 2) {
        return 1;
    }

    div -= 2;
    if ((div & (CMU_CFG_DIV_MI2S0_MASK >> CMU_CFG_DIV_MI2S0_SHIFT)) != div) {
        return 2;
    }

    mask = CMU_CFG_DIV_MI2S0_MASK;
    val = CMU_CFG_DIV_MI2S0(div);

    if (id == HAL_I2S_ID_1) {
        mask <<= 16;
        val <<= 16;
    }

    lock = int_lock();
    cmu->I2S_MCLK = (cmu->I2S_MCLK & ~mask) | val;
    int_unlock(lock);

    return 0;
}

int hal_cmu_i2s_mclk_set_src(enum HAL_I2S_ID_T id, enum HAL_CMU_I2S_MCLK_SRC_T src)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t val;

    mask = CMU_SEL_MI2S0_OSC | CMU_SEL_MI2S0_OSCD2 | CMU_EN_CLK_PLL_MI2S0;
    if (src == HAL_CMU_I2S_MCLK_SRC_NONE) {
        val = 0;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_OSCD2) {
        val = CMU_SEL_MI2S0_OSCD2;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_OSC) {
        val = CMU_SEL_MI2S0_OSC;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_PLL) {
        val = CMU_EN_CLK_PLL_MI2S0;
    } else {
        return 1;
    }

    if (id == HAL_I2S_ID_1) {
        mask <<= 16;
        val <<= 16;
    }

    lock = int_lock();
    cmu->I2S_MCLK = (cmu->I2S_MCLK & ~mask) | val;
    int_unlock(lock);

    return 0;
}

void hal_cmu_pcm_set_slave_mode(int clk_pol)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t cfg;

    mask = CMU_POL_CLK_PCM_IN;

    if (clk_pol) {
        cfg = CMU_POL_CLK_PCM_IN;
    } else {
        cfg = 0;
    }

    lock = int_lock();
    cmu->I2C_CLK = (cmu->I2C_CLK & ~mask) | cfg;
    int_unlock(lock);
}

void hal_cmu_pcm_clock_enable(void)
{
}

void hal_cmu_pcm_clock_disable(void)
{
}

#if defined(CHIP_HAS_USB) && defined(ROM_BUILD)
enum HAL_CMU_USB_CLOCK_SEL_T hal_cmu_usb_rom_select_clock_source(int pll_en, unsigned int crystal)
{
    return HAL_CMU_USB_CLOCK_SEL_24M_X2;
}

void hal_cmu_usb_rom_set_clock_source(enum HAL_CMU_USB_CLOCK_SEL_T sel)
{
}
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_apb_init_div(void)
{
    // Divider defaults to 2 (reg_val = div - 2)
    //cmu->SYS_DIV = SET_BITFIELD(cmu->SYS_DIV, CMU_CFG_DIV_PCLK, 0);
}

int hal_cmu_periph_set_div(uint32_t div)
{
    uint32_t lock;
    int ret = 0;

    if (div == 0 || div > ((CMU_CFG_DIV_PER_MASK >> CMU_CFG_DIV_PER_SHIFT) + 2)) {
        cmu->DSI_CLK_DISABLE = CMU_RSTN_DIV_PER_DISABLE;
        if (div > ((CMU_CFG_DIV_PER_MASK >> CMU_CFG_DIV_PER_SHIFT) + 2)) {
            ret = 1;
        }
    } else {
        lock = int_lock();
        if (div == 1) {
            cmu->DSI_CLK_ENABLE = CMU_BYPASS_DIV_PER_ENABLE;
        } else {
            cmu->DSI_CLK_DISABLE = CMU_BYPASS_DIV_PER_DISABLE;
            div -= 2;
            cmu->I2S0_CLK = SET_BITFIELD(cmu->I2S0_CLK, CMU_CFG_DIV_PER, div);
        }
        int_unlock(lock);
        cmu->DSI_CLK_ENABLE = CMU_RSTN_DIV_PER_ENABLE;
    }

    return ret;
}

void hal_cmu_programmer_chip_init(void)
{
    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    //disbale x2 osc
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX2_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_EN_OSCX2_DISABLE;
    //disbale x4 osc
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX4_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_EN_OSCX4_DISABLE;
    // Disable fast clocks which might have been enabled
    aoncmu->TOP_CLK1_DISABLE = ~0UL;
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE | AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE |
                              AON_CMU_EN_CLK_TOP_PLLDSI_DISABLE | AON_CMU_PU_PLLDSI_DISABLE |
                              AON_CMU_PU_PLLBB_DISABLE | AON_CMU_PU_PLLUSB_DISABLE |
                              AON_CMU_EN_CLK_TOP_OSCX2_DISABLE | AON_CMU_EN_CLK_TOP_OSC_DISABLE |
                              AON_CMU_EN_CLK_32K_BT_DISABLE | AON_CMU_EN_X2_DIG_DISABLE |
                              AON_CMU_EN_X4_DIG_DISABLE | AON_CMU_EN_CLK_TOP_OSCX4_DISABLE |
                              AON_CMU_EN_BT_CLK_SYS_DISABLE | AON_CMU_EN_CLK_32K_CODEC_DISABLE;
}


int hal_cmu_ispi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq)
{
    uint32_t lock;
    int ret = 0;

    lock = int_lock();
    if (freq == HAL_CMU_PERIPH_FREQ_26M) {
        cmu->SYS_DIV &= ~CMU_SEL_OSCX2_SPI2;
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) {
        cmu->SYS_DIV |= CMU_SEL_OSCX2_SPI2;
    } else {
        ret = 1;
    }
    int_unlock(lock);

    return ret;
}

void hal_cmu_rom_clock_init(void)
{
    aoncmu->AON_CLK |= AON_CMU_SEL_CLK_OSC | AON_CMU_EN_CLK_SPI_ARB;
    // Enable PMU fast clock
    aoncmu->CLK_OUT |= AON_CMU_BYPASS_DIV_DCDC;
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_DCDC0_ENABLE;
    // Ignore subsystem 26M ready timer
    aoncmu->CLK_SELECT |= AON_CMU_OSC_READY_MODE;

    // Debug Select CMU REG F4
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, CMU_DEBUG_REG_SEL_DEBUG);

    hal_cmu_sys_periph_dma_cfg0_req_init();
}

void hal_cmu_init_chip_feature(uint16_t feature)
{
    aoncmu->CHIP_FEATURE = feature | AON_CMU_EFUSE_LOCK;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x2_enable(void)
{
#ifdef RC_CLK_ENABLE
    if (!rc_enabled)
#endif
    {
#ifdef DIG_OSC_X2_ENABLE
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_X2_DIG_ENABLE;
        aoncmu->CLK_SELECT |= AON_CMU_SEL_OSCX2_DIG;
#else
        cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
#endif
    }
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX2_ENABLE;
#ifdef ROM_BUILD
    // Enable X2 on BTH as well
#ifdef SIMU
    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_BTH_CLR) == 0) {
        return;
    }
#endif
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_OSCX2_ENABLE;
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x4_enable(void)
{
#ifdef ANA_26M_X4_ENABLE
#ifdef RC_CLK_ENABLE
    if (!rc_enabled)
#endif
    {
        cmu->SYS_CLK_ENABLE = CMU_PU_OSCX4_ENABLE;
        // x2 is derived from x4, and x2 has been enabled
    }
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX4_ENABLE;
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX8_ENABLE;
#endif
#if defined(OSC_26M_X4_AUD2BB) && !defined(BTH_AS_MAIN_MCU)
    aoncmu->CLK_SELECT &= ~AON_CMU_SEL_X4_DIG;
#endif
}

#if defined(RC_CLK_ENABLE)
#if !((defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)))
#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_acquire_x2_x4_S(void);

#ifdef ARM_CMSE
CMSE_API
void TZ_hal_cmu_acquire_x2_x4_S(void)
{
    return hal_cmu_acquire_x2_x4();
}
#endif
#endif

void hal_cmu_acquire_x2_x4(void)
{
#ifndef ARM_CMNS
#ifdef ANA_26M_X4_ENABLE
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE;
#else
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE;
#endif
    hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
#endif // !ARM_CMNS

    rc_enabled = false;
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_release_x2_x4_S(void);

#ifdef ARM_CMSE
CMSE_API
void TZ_hal_cmu_release_x2_x4_S(void)
{
    return hal_cmu_release_x2_x4();
}
#endif
#endif
#endif

void hal_cmu_release_x2_x4(void)
{
#ifndef ARM_CMNS
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX2_DISABLE | CMU_PU_OSCX4_DISABLE;
#endif // !ARM_CMNS

    rc_enabled = true;
}
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_module_init_state(void)
{
    hal_psc_core_init_ram_ret_mask();

#if !defined(ARM_CMNS)
#if !(defined(BTH_AS_MAIN_MCU) && (defined(BTH_USE_SYS_PERIPH) || defined(BTH_CODEC_I2C_SLAVE)))
    hal_cmu_sys_module_init();
#endif

#if defined(BTH_AS_MAIN_MCU) && defined(RC_CLK_ENABLE) && \
        defined(RC_FAST_WAKEUP) && defined(SLEEP_RC_SLOW_CLK)
    // SYS sleep clock switches to rc slow clock
    cmu->SYS_CLK_ENABLE = CMU_SEL_RC1M_SYS_ENABLE;
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    hal_cmu_set_wakeup_vector(SCB->VTOR);
    NVIC_SetResetHandler(hal_sleep_core_power_up);
#endif
#endif

#ifndef BTH_AS_MAIN_MCU
    hal_cmu_main_module_init();
#endif
}

void hal_cmu_lpu_wait_26m_ready(void)
{
    while ((cmu->WAKEUP_CLK_CFG & (CMU_LPU_AUTO_SWITCH26 | CMU_LPU_STATUS_26M)) ==
            CMU_LPU_AUTO_SWITCH26);
}

int BOOT_TEXT_FLASH_LOC hal_cmu_lpu_init(enum HAL_CMU_LPU_CLK_CFG_T cfg)
{
    // Done in hal_cmu_sys_module_init();
    return 0;
}

#ifdef CORE_SLEEP_POWER_DOWN
POSSIBLY_UNUSED
static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_pd(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifndef ARM_CMNS
    uint32_t start;
    uint32_t timeout;
    uint32_t saved_hclk;
    uint32_t saved_oclk;
    uint32_t saved_clk_cfg;
    struct SAVED_CMU_REGS_T cmu_regs;
#endif
    const uint32_t cpu_reg_cnt =
#ifdef ARM_CMSE
        70;
#else
        50;
#endif
    uint32_t cpu_regs[cpu_reg_cnt];

#ifndef ARM_CMNS
    hal_psc_core_ram_pd_sleep();
#endif

    NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));

#ifndef ARM_CMNS
#ifdef ARM_CMSE
    hal_sec_sleep();
#endif
    save_sys_cmu_regs(&cmu_regs);

    saved_hclk = cmu_regs.HCLK_ENABLE;
    saved_oclk = cmu_regs.OCLK_ENABLE;

    saved_clk_cfg = cmu_regs.SYS_CLK_ENABLE;

#ifndef BTH_AS_MAIN_MCU
    uint32_t saved_top_clk;

    saved_top_clk = aoncmu->TOP_CLK_ENABLE;
#endif

    // Force FLASH IO to output status (and outputing 0)
    aoncmu->FLASH_IODRV = (aoncmu->FLASH_IODRV & ~(AON_CMU_FLASH0_IOEN_MASK)) |
        AON_CMU_FLASH0_IOEN_DR | AON_CMU_FLASH0_IOEN(0);

    // Reset sub div
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, 3);

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_PSRAM | SYS_HCLK_PSRAM1;
    cmu->HCLK_DISABLE;
    __DSB();

#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    // Enable LPU deep sleep
    cmu->SLEEP = (cmu->SLEEP & ~CMU_MANUAL_RAM_RETN) |
        CMU_DEEPSLEEP_EN | CMU_DEEPSLEEP_ROMRAM_EN | CMU_DEEPSLEEP_START;
#endif

#ifndef BTH_AS_MAIN_MCU
    // Shutdown PLLs
    if (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLBB_DISABLE;
    }
    if (saved_top_clk & AON_CMU_PU_PLLUSB_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLUSB_DISABLE;
    }
    if (saved_top_clk & AON_CMU_PU_PLLDSI_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLDSI_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLDSI_DISABLE;
    }
#endif

    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    __DSB();
    // Shutdown system PLL
    if (saved_clk_cfg & CMU_PU_PLL_ENABLE) {
        cmu->SYS_CLK_DISABLE = CMU_EN_PLL_DISABLE;
        cmu->SYS_CLK_DISABLE = CMU_PU_PLL_DISABLE;
    }

    cmu->SYS_CLK_ENABLE;
    __DSB();
#endif // !ARM_CMNS

    hal_sleep_core_power_down(false);

    NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));

#ifndef ARM_CMNS
    while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_26M) == 0);

    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE |
        (saved_clk_cfg & (CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE));
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE;
    cmu->SYS_CLK_ENABLE;
    __DSB();
    // System freq is 26M now and will be restored later

    hal_sys_timer_wakeup();

    hal_cache_wakeup(HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD);

    if (saved_clk_cfg & CMU_PU_PLL_ENABLE) {
        cmu->SYS_CLK_ENABLE = CMU_PU_PLL_ENABLE;
        cmu->SYS_CLK_ENABLE;
        __DSB();
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
        cmu->SYS_CLK_ENABLE = CMU_EN_PLL_ENABLE;
    }

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_PSRAM | SYS_HCLK_PSRAM1;
    cmu->HCLK_DISABLE;
    __DSB();

#ifndef BTH_AS_MAIN_MCU
    // Restore PLLs
    if (saved_top_clk & (AON_CMU_PU_PLLUSB_ENABLE | AON_CMU_PU_PLLBB_ENABLE | AON_CMU_PU_PLLDSI_ENABLE)) {
        bool wait_pll_locked;

        wait_pll_locked = false;
        if (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE;
            wait_pll_locked = true;
        }
        if (saved_top_clk & AON_CMU_PU_PLLUSB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLUSB_ENABLE;
            wait_pll_locked = true;
        }
        if (saved_top_clk & AON_CMU_PU_PLLDSI_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLDSI_ENABLE;
            wait_pll_locked = true;
        }
        if (wait_pll_locked) {
            start = hal_sys_timer_get();
            timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
            while ((hal_sys_timer_get() - start) < timeout);
        }
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLBB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        }
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE;
        }
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE;
        }
        aoncmu->TOP_CLK_ENABLE;
        __DSB();
    }
#endif

    // Restore system freq
    cmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (CMU_RSTN_DIV_FLS0_ENABLE | CMU_RSTN_DIV_PSRAM_ENABLE |
        CMU_RSTN_DIV_DSI_ENABLE | CMU_RSTN_DIV_SYS_ENABLE);
    cmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (CMU_BYPASS_DIV_FLS0_ENABLE | CMU_BYPASS_DIV_PSRAM_ENABLE |
        CMU_BYPASS_DIV_DSI_ENABLE | CMU_BYPASS_DIV_SYS_ENABLE);
    cmu->SYS_CLK_ENABLE = saved_clk_cfg;
    cmu->SYS_CLK_DISABLE = ~saved_clk_cfg;

    if (saved_oclk & (SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = saved_hclk;
        cmu->OCLK_ENABLE = saved_oclk;
        cmu->OCLK_ENABLE;
        __DSB();
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    // Let FLASH CONTROLLER take the control of FLASH IO
    aoncmu->FLASH_IODRV &=  ~(AON_CMU_FLASH0_IOEN_MASK | AON_CMU_FLASH0_IOEN_DR);

    restore_sys_cmu_regs(&cmu_regs);

#ifdef ARM_CMSE
    hal_sec_wakeup();
#endif
#endif // !ARM_CMNS

#ifndef ARM_CMNS
    hal_psc_core_ram_pd_wakeup();
#endif

    __DSB();

    // TODO:
    // 1) Register pm notif handler for all hardware modules, e.g., sdmmc
    // 2) Recover system timer in rt_suspend() and rt_resume()
    // 3) Dynamically select 32K sleep or power down sleep

    return 0;
}
#endif

static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_normal(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    POSSIBLY_UNUSED int32_t start;
    POSSIBLY_UNUSED int32_t timeout;
    POSSIBLY_UNUSED int32_t saved_hclk;
    POSSIBLY_UNUSED int32_t saved_oclk;
    POSSIBLY_UNUSED int32_t saved_clk_cfg;
    POSSIBLY_UNUSED int32_t saved_uart_clk;
    POSSIBLY_UNUSED int32_t wakeup_cfg;
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    uint32_t cpu_regs[50];
#endif

#ifndef ARM_CMNS
    hal_psc_core_ram_ret_sleep();
#endif

#ifndef BTH_AS_MAIN_MCU
    POSSIBLY_UNUSED uint32_t saved_aon_clk;
    POSSIBLY_UNUSED uint32_t saved_top_clk;
    POSSIBLY_UNUSED bool pd_bb_pll;
    POSSIBLY_UNUSED bool pd_usb_pll;
    POSSIBLY_UNUSED bool wait_pll_locked;

    pd_bb_pll = true;
    pd_usb_pll = true;

    saved_aon_clk = aoncmu->AON_CLK;
    saved_top_clk = aoncmu->TOP_CLK_ENABLE;
#endif

    saved_hclk = cmu->HCLK_ENABLE;
    saved_oclk = cmu->OCLK_ENABLE;
    saved_clk_cfg = cmu->SYS_CLK_ENABLE;
    saved_uart_clk = cmu->UART_CLK;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // Disable memory/flash clock
#if defined(BTH_USE_SYS_FLASH) && !defined(FORCE_FLASH1_SLEEP)
    cmu->OCLK_DISABLE = SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1;
    cmu->HCLK_DISABLE = SYS_HCLK_PSRAM | SYS_HCLK_PSRAM1;
#else
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_PSRAM | SYS_HCLK_PSRAM1;
#endif
    cmu->HCLK_DISABLE;
    __DSB();

    // Light sleep only
    SCB->SCR = 0;
    __DSB();
    __WFI();

    if (saved_oclk & (SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = saved_hclk;
        cmu->OCLK_ENABLE = saved_oclk;
        cmu->OCLK_ENABLE;
        __DSB();
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    return 0;
#endif

#ifndef ARM_CMNS
    if (0) {
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        wakeup_cfg = cmu->WAKEUP_CLK_CFG;
        ASSERT(wakeup_cfg & (CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26),
            "%s: Bad LPU mode: 0x%08X", __func__, wakeup_cfg);
#endif
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_CHIP) {
        wakeup_cfg = cmu->WAKEUP_CLK_CFG;
    } else {
        // SYS_32K
        wakeup_cfg = 0;
    }

#ifndef BTH_AS_MAIN_MCU
    if (mode != HAL_CMU_LPU_SLEEP_MODE_CHIP && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        if (pll_user_map[HAL_CMU_PLL_BB] & (1 << HAL_CMU_PLL_USER_AUD)) {
            pd_bb_pll = false;
#ifndef ROM_BUILD
            if (sys_pll_sel == HAL_CMU_PLL_BB) {
                aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE | AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
            }
#endif
        }
        if (pll_user_map[HAL_CMU_PLL_USB] & (1 << HAL_CMU_PLL_USER_AUD)) {
            pd_usb_pll = false;
#ifndef ROM_BUILD
            if (sys_pll_sel == HAL_CMU_PLL_USB) {
                aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLUSB_ENABLE | AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE;
            }
#endif
        }
        // Avoid auto-gating OSC and OSCX2
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_OSCX2_ENABLE | AON_CMU_EN_CLK_TOP_OSC_ENABLE;
        aoncmu->TOP_CLK_ENABLE;
        __DSB();
    }
#endif

    // Reset sub div
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, 3);

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_PSRAM | SYS_HCLK_PSRAM1;
    cmu->HCLK_DISABLE;
    __DSB();

    // Setup wakeup mask
    uint32_t wake_mask[3];
#ifdef ARM_CMSE
    wake_mask[0] = NVIC->ISER[0] | NVIC_NS->ISER[0];
    wake_mask[1] = NVIC->ISER[1] | NVIC_NS->ISER[1];
    wake_mask[2] = NVIC->ISER[2] | NVIC_NS->ISER[2];
#else
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
#endif
    cmu->WAKEUP_MASK0 = wake_mask[0];
    cmu->WAKEUP_MASK1 = wake_mask[1];
    cmu->WAKEUP_MASK2 = wake_mask[2];

    if (wakeup_cfg & (CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26)) {
        // Enable auto memory retention
        cmu->SLEEP = (cmu->SLEEP & ~CMU_MANUAL_RAM_RETN) |
            CMU_DEEPSLEEP_EN | CMU_DEEPSLEEP_ROMRAM_EN | CMU_DEEPSLEEP_START;
    } else {
        // Disable auto memory retention
        uint32_t val;

        val = cmu->SLEEP;
        val &= ~CMU_DEEPSLEEP_ROMRAM_EN;
        val |= CMU_DEEPSLEEP_EN | CMU_MANUAL_RAM_RETN;
        if (mode != HAL_CMU_LPU_SLEEP_MODE_BUS_32K && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
            val |= CMU_DEEPSLEEP_START;
        }
        cmu->SLEEP = val;
    }

#ifndef BTH_AS_MAIN_MCU
    // Shutdown PLLs
    if (pd_bb_pll && (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE)) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLBB_DISABLE;
    }
    if (pd_usb_pll && (saved_top_clk & AON_CMU_PU_PLLUSB_ENABLE)) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLUSB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLUSB_DISABLE;
    }
    if (saved_top_clk & AON_CMU_PU_PLLDSI_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLDSI_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLDSI_DISABLE;
    }
#endif

    if (wakeup_cfg & CMU_LPU_AUTO_SWITCHPLL) {
        // Do nothing
        // Hardware will switch system freq to 32K and shutdown PLLs automatically
    } else {
        // Switch system freq to 26M
        cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
        cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE;
        cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
        cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
        __DSB();
        // Shutdown system PLL
        if (saved_clk_cfg & CMU_PU_PLL_ENABLE) {
            cmu->SYS_CLK_DISABLE = CMU_EN_PLL_DISABLE;
            cmu->SYS_CLK_DISABLE = CMU_PU_PLL_DISABLE;
        }
        if (wakeup_cfg & CMU_LPU_AUTO_SWITCH26) {
            // Do nothing
            // Hardware will switch system freq to 32K automatically
        } else {
#ifndef BTH_AS_MAIN_MCU
            // Manually switch AON_CMU clock to 32K
            aoncmu->AON_CLK = saved_aon_clk & ~AON_CMU_SEL_CLK_OSC;
            aoncmu->AON_CLK;
#endif
            // Switch system freq to 32K
            cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_4_SYS_DISABLE | CMU_SEL_SLOW_SYS_DISABLE;
        }
        cmu->SYS_CLK_ENABLE;
        __DSB();
    }
#endif // !ARM_CMNS

#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K || mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));

        hal_sleep_core_power_down(true);

        NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));
    } else
#endif
    {
#ifdef ARM_CMNS
        TZ_hal_sleep_deep_sleep_S();
#else
        if (mode == HAL_CMU_LPU_SLEEP_MODE_CHIP) {
            SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
        } else {
            SCB->SCR = 0;
        }
        __DSB();
        __WFI();
#endif
    }

#ifndef ARM_CMNS
    if (wakeup_cfg & CMU_LPU_AUTO_SWITCHPLL) {
        start = hal_sys_timer_get();
        timeout = HAL_CMU_26M_READY_TIMEOUT + HAL_CMU_PLL_LOCKED_TIMEOUT + HAL_CMU_LPU_EXTRA_TIMEOUT;
        while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_PLL) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
        // !!! CAUTION !!!
        // Hardware will switch system freq to PLL divider and enable PLLs automatically
    } else {
        // Wait for 26M ready
        if (wakeup_cfg & CMU_LPU_AUTO_SWITCH26) {
            start = hal_sys_timer_get();
            timeout = HAL_CMU_26M_READY_TIMEOUT + HAL_CMU_LPU_EXTRA_TIMEOUT;
            while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_26M) == 0 &&
                (hal_sys_timer_get() - start) < timeout);
            // Hardware will switch system freq to 26M automatically
        } else {
            if (mode == HAL_CMU_LPU_SLEEP_MODE_CHIP) {
                timeout = HAL_CMU_26M_READY_TIMEOUT;
                hal_sys_timer_delay(timeout);
            }
            // Switch system freq to 26M
            cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE;
            cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE;
            cmu->SYS_CLK_ENABLE;
#ifndef BTH_AS_MAIN_MCU
            // Restore AON_CMU clock
            aoncmu->AON_CLK = saved_aon_clk;
            aoncmu->AON_CLK;
#endif
            __DSB();
        }
        // System freq is 26M now and will be restored later
        if (saved_clk_cfg & CMU_PU_PLL_ENABLE) {
            cmu->SYS_CLK_ENABLE = CMU_PU_PLL_ENABLE;
            cmu->SYS_CLK_ENABLE;
            __DSB();
            start = hal_sys_timer_get();
            timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
            while ((hal_sys_timer_get() - start) < timeout);
            cmu->SYS_CLK_ENABLE = CMU_EN_PLL_ENABLE;
            cmu->SYS_CLK_ENABLE;
            __DSB();
        }
    }

#ifndef BTH_AS_MAIN_MCU
    // Restore PLLs
    if (saved_top_clk & (AON_CMU_PU_PLLUSB_ENABLE | AON_CMU_PU_PLLBB_ENABLE | AON_CMU_PU_PLLDSI_ENABLE)) {
        wait_pll_locked = false;
        if (pd_bb_pll && (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE;
            wait_pll_locked = true;
        }
        if (pd_usb_pll && (saved_top_clk & AON_CMU_PU_PLLUSB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLUSB_ENABLE;
            wait_pll_locked = true;
        }
        if (saved_top_clk & AON_CMU_PU_PLLDSI_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLDSI_ENABLE;
            wait_pll_locked = true;
        }
        if (wait_pll_locked) {
            start = hal_sys_timer_get();
            timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
            while ((hal_sys_timer_get() - start) < timeout);
        }
        if (pd_bb_pll && (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLBB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        }
        if (pd_usb_pll && (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE;
        }
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLDSI_ENABLE;
        }
        aoncmu->TOP_CLK_ENABLE;
        __DSB();
    }
#endif

    // Restore system freq
    cmu->SYS_CLK_ENABLE = saved_clk_cfg & CMU_RSTN_DIV_SYS_ENABLE;
    cmu->SYS_CLK_ENABLE = saved_clk_cfg & CMU_BYPASS_DIV_SYS_ENABLE;
    cmu->SYS_CLK_ENABLE = saved_clk_cfg;
    cmu->SYS_CLK_DISABLE = ~saved_clk_cfg;
    cmu->UART_CLK = saved_uart_clk;
    cmu->UART_CLK;
    __DSB();

#ifndef BTH_AS_MAIN_MCU
    if (mode != HAL_CMU_LPU_SLEEP_MODE_CHIP && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        // Restore the original top clock settings
        aoncmu->TOP_CLK_DISABLE = ~saved_top_clk;
        aoncmu->TOP_CLK_DISABLE;
        __DSB();
    }
#endif

    if (saved_oclk & (SYS_OCLK_FLASH | SYS_OCLK_PSRAM | SYS_OCLK_PSRAM1)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = saved_hclk;
        cmu->OCLK_ENABLE = saved_oclk;
        cmu->OCLK_ENABLE;
        __DSB();
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }
#endif // !ARM_CMNS

    return 0;
}

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_POWER_DOWN) {
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
#ifdef CPU_PD_SUBSYS_PU
        mode = HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K;
#else
        mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K;
#endif
#else
        return hal_cmu_lpu_sleep_pd(mode);
#endif
    }
#endif
    return hal_cmu_lpu_sleep_normal(mode);
}

uint32_t hal_cmu_retry_timer_elapsed_time(void)
{
#if !defined(NO_CMU_SLEEP) && !defined(CHIP_ROLE_CP)
#ifndef ARM_CMNS
#ifdef RC_FAST_WAKEUP
    if (hal_sys_timer_get() - lpu_wakeup_timestamp <= 2) {
        hal_sys_timer_delay_us(40);
    }
#endif
#endif
#endif
    extern uint32_t hal_timer_get_elapsed_time(void);
    return hal_timer_get_elapsed_time();
}

int hal_cmu_bt_trigger_set_handler(enum HAL_CMU_BT_TRIGGER_SRC_T src, HAL_CMU_BT_TRIGGER_HANDLER_T hdlr)
{
    if (src >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        return 1;
    }

    bt_trig_hdlr[src] = hdlr;
    return 0;
}

static void hal_cmu_bt_trigger_irq_handler(void)
{
    for (uint32_t i = 0; i < HAL_CMU_BT_TRIGGER_SRC_QTY; i++) {
        if (cmu->ISIRQ_SET & (CMU_BT_PLAYTIME_STAMP_INTR_MSK << i)) {
            cmu->ISIRQ_CLR = (CMU_BT_PLAYTIME_STAMP_INTR_CLR << i);
            if (bt_trig_hdlr[i]) {
                bt_trig_hdlr[i]((enum HAL_CMU_BT_TRIGGER_SRC_T)i);
            }
        }
    }
}

int hal_cmu_bt_trigger_enable(enum HAL_CMU_BT_TRIGGER_SRC_T src)
{
    uint32_t lock;
    uint32_t val;
    uint32_t i;

    if (src >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        return 1;
    }

    lock = int_lock();
    cmu->ISIRQ_CLR = (CMU_BT_PLAYTIME_STAMP_INTR_CLR << src);
    val = cmu->PERIPH_CLK;
    cmu->PERIPH_CLK = val | (CMU_BT_PLAYTIME_STAMP_MASK << src);
    for (i = 0; i < HAL_CMU_BT_TRIGGER_SRC_QTY; i++) {
        if (val & (CMU_BT_PLAYTIME_STAMP_MASK << i)) {
            break;
        }
    }
    if (i >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        NVIC_SetVector(BT_STAMP_IRQn, (uint32_t)hal_cmu_bt_trigger_irq_handler);
        NVIC_SetPriority(BT_STAMP_IRQn, IRQ_PRIORITY_NORMAL);
        NVIC_ClearPendingIRQ(BT_STAMP_IRQn);
        NVIC_EnableIRQ(BT_STAMP_IRQn);
    }
    int_unlock(lock);

    return 0;
}

int hal_cmu_bt_trigger_disable(enum HAL_CMU_BT_TRIGGER_SRC_T src)
{
    uint32_t lock;
    uint32_t val;
    uint32_t i;

    if (src >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        return 1;
    }

    lock = int_lock();
    val = cmu->PERIPH_CLK;
    val &= ~(CMU_BT_PLAYTIME_STAMP_MASK << src);
    cmu->PERIPH_CLK = val;
    for (i = 0; i < HAL_CMU_BT_TRIGGER_SRC_QTY; i++) {
        if (val & (CMU_BT_PLAYTIME_STAMP_MASK << i)) {
            break;
        }
    }
    if (i >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        NVIC_DisableIRQ(BT_STAMP_IRQn);
    }
    int_unlock(lock);

    return 0;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_set_wakeup_vector(uint32_t vector)
{
    aonsec->CORE_VTOR = (aonsec->CORE_VTOR & ~AON_SEC_VTOR_CORE_SYS_MASK) | (vector & AON_SEC_VTOR_CORE_SYS_MASK);
}

uint32_t hal_cmu_get_ram_boot_addr(void)
{
    return aoncmu->DEBUG_RESERVED;
}

void BOOT_TEXT_FLASH_LOC hal_cpudump_clock_enable(void)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_Q_CPU_DUMP);
    hal_cmu_reset_clear(HAL_CMU_MOD_Q_CPU_DUMP);
}

void hal_cmu_cpudump_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_Q_CPU_DUMP);
    hal_cmu_clock_disable(HAL_CMU_MOD_Q_CPU_DUMP);
}

#ifndef BTH_AS_MAIN_MCU
void BOOT_TEXT_SRAM_LOC hal_cmu_boot_flash_reset_pulse(void)
{
#ifdef ALT_BOOT_FLASH
    bthcmu->ORESET_SET = BTH_ORST_FLASH1;
    bthcmu->HRESET_SET = BTH_HRST_FLASH1;
    hal_sys_timer_delay_us(2);
    bthcmu->ORESET_CLR = BTH_ORST_FLASH1;
    bthcmu->HRESET_CLR = BTH_HRST_FLASH1;
#else
    cmu->ORESET_SET = SYS_ORST_FLASH;
    cmu->HRESET_SET = SYS_HRST_FLASH;
    hal_sys_timer_delay_us(2);
    cmu->ORESET_CLR = SYS_ORST_FLASH;
    cmu->HRESET_CLR = SYS_HRST_FLASH;
#endif
}

#if !defined(BTH_AS_MAIN_MCU) && defined(DSP_DEEP_SLEEP)

POSSIBLY_UNUSED
static void hal_cmu_hifi4_sleep_signal_set(void)
{
    cmu->DSP2M55_IRQ_SET = CMU_DSP2M55_DATA2_IND_SET;
}

static void hal_cmu_hifi4_sleep_signal_clear(void)
{
    cmu->DSP2M55_IRQ_CLR = CMU_DSP2M55_DATA2_IND_CLR;
}

POSSIBLY_UNUSED
static int hal_cmu_hifi4_sleep_signal_get(void)
{
    return !!(cmu->DSP2M55_IRQ_SET & CMU_DSP2M55_DATA2_IND_SET);
}

static void hal_cmu_hifi4_wakeup_allow_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_MSK |= CMU_DSP_NMI_INT;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_SET = CMU_DSP2M55_DATA2_DONE_SET;
}

POSSIBLY_UNUSED
static void hal_cmu_hifi4_wakeup_allow_signal_clear(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_MSK &= ~CMU_DSP_NMI_INT;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_CLR = CMU_DSP2M55_DATA2_DONE_CLR;
}

POSSIBLY_UNUSED
static int hal_cmu_hifi4_wakeup_allow_signal_get(void)
{
    return !!(cmu->M552DSP_IRQ_SET & CMU_DSP2M55_DATA2_DONE_SET);
}

static void hal_cmu_hifi4_wakeup_mask_get(uint32_t mask[3])
{
    mask[0] = cmu->DSP_WAKEUP_MASK0;
    mask[1] = cmu->DSP_WAKEUP_MASK1;
    mask[2] = cmu->DSP_WAKEUP_MASK2;
}

static void dsp_sysfreq_req(enum HAL_CMU_FREQ_T freq)
{
    dsp_user_freq[0] = freq;
    hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, MAX(dsp_user_freq[0], dsp_user_freq[1]));
}

static enum HAL_CMU_FREQ_T dsp_sysfreq_get(void)
{
    return hal_sysfreq_get_user_freq(HAL_SYSFREQ_USER_DSP);
}

static void dsp_allow_wakeup(void)
{
    hal_cmu_hifi4_wakeup_allow_signal_set();
    dsp_sysfreq_req(HAL_CMU_FREQ_26M);
}

static uint32_t dsp_irq_mask[3];
static HAL_RMT_IPC_EP_T rmt_ipc_ep;

static void dsp_wakeup_handler(void)
{
    TRACE(0, "%s in", __func__);

    uint32_t i, j;
    IRQn_Type irq;

    if (dsp_sysfreq_get() != HAL_CMU_FREQ_32K) {
        return;
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 32; j++) {
            if (dsp_irq_mask[i] & (1 << j)) {
                irq = i * 32 + j;
                NVIC_DisableIRQ(irq);
            }
        }
    }

    dsp_allow_wakeup();

    TRACE(0, "%s out", __func__);
}

static void dsp_sleep_handler(void)
{
    TRACE(0, "%s in", __func__);

    uint32_t i, j;
    uint32_t mask[3];
    IRQn_Type irq;

    // Clearing irq
    hal_cmu_hifi4_sleep_signal_clear();
    hal_cmu_hifi4_wakeup_allow_signal_clear();

    // Check msg sending state
    if (hal_rmt_ipc_tx_any_active(rmt_ipc_ep)) {
        dsp_allow_wakeup();
        return;
    }

    dsp_sysfreq_req(HAL_CMU_FREQ_32K);

    // Get wakeup irq mask
    hal_cmu_hifi4_wakeup_mask_get(mask);
    dsp_irq_mask[0] = mask[0];
    dsp_irq_mask[1] = mask[1];
    dsp_irq_mask[2] = mask[2];
    dsp_irq_mask[0] &= ~((1 << 24) | (1 << 25));
    dsp_irq_mask[0] &= ~((1 << 30) | (1 << 31));
    dsp_irq_mask[2] &= ~(1 << (69 - 64));
    dsp_irq_mask[2] &= ~(1 << (70 - 64));
    // AON timer 10/11 irq
    if (mask[0] & ((1 << 24) | (1 << 25))) {
        dsp_irq_mask[2] |= (1 << (69 - 64));
    }
    // SYS timer 30/31 irq
    if (mask[0] & ((1 << 30) | (1 << 31))) {
        dsp_irq_mask[2] |= (1 << (70 - 64));
    }
    // AON timer 00/01 irq
    if (mask[2] & (1 << (69 - 64))) {
        dsp_irq_mask[0] |= ((1 << 30) | (1 << 31));
    }
    // SYS timer 00/01 irq
    if (mask[2] & (1 << (70 - 64))) {
        dsp_irq_mask[0] |= ((1 << 24) | (1 << 25));
    }

    // Register wakeup handler
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 32; j++) {
            if (dsp_irq_mask[i] & (1 << j)) {
                irq = i * 32 + j;
                if (NVIC_GetEnableIRQ(irq)) {
                    dsp_irq_mask[i] &= ~(1 << j);
                    continue;
                }
                //TRACE(0, "Register dsp wakeup irq: %u", irq);
                NVIC_SetVector(irq, (uint32_t)dsp_wakeup_handler);
                NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
                NVIC_ClearPendingIRQ(irq);
                NVIC_EnableIRQ(irq);
            }
        }
    }

    TRACE(0, "%s out", __func__);
}

static void mcu2dsp_send_callback(void)
{
    uint32_t lock;

    lock = int_lock();
    if (dsp_sysfreq_get() == HAL_CMU_FREQ_32K) {
        dsp_wakeup_handler();
    }
    int_unlock(lock);
}
#endif /* !BTH_AS_MAIN_MCU && DSP_DEEP_SLEEP */

void hal_cmu_hifi4_sleep_register(void)
{
#if !defined(BTH_AS_MAIN_MCU) && defined(DSP_DEEP_SLEEP)
    int ret;

    dsp_sysfreq_req(HAL_CMU_FREQ_26M);

    hal_cmu_hifi4_sleep_signal_clear();

    hal_cmu_hifi4_wakeup_allow_signal_clear();

    ret = hal_rmt_ipc_get_ep(HAL_RMT_IPC_CORE_SYS_HIFIC0, HAL_MCU2DSP_ID_1, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_get_ep failed: %d", ret);
    hal_rmt_ipc_register_send_callback(rmt_ipc_ep, mcu2dsp_send_callback);

    NVIC_SetVector(DSP2MCU_DATA2_IRQn, (uint32_t)dsp_sleep_handler);
    NVIC_SetPriority(DSP2MCU_DATA2_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(DSP2MCU_DATA2_IRQn);
    NVIC_EnableIRQ(DSP2MCU_DATA2_IRQn);
#endif
}

void hal_cmu_hifi4_sleep_deregister(void)
{
#if !defined(BTH_AS_MAIN_MCU) && defined(DSP_DEEP_SLEEP)
    uint32_t i, j;
    IRQn_Type irq;

    hal_cmu_hifi4_sleep_signal_clear();

    hal_cmu_hifi4_wakeup_allow_signal_clear();

    NVIC_ClearPendingIRQ(DSP2MCU_DATA2_IRQn);
    NVIC_DisableIRQ(DSP2MCU_DATA2_IRQn);

    if (dsp_sysfreq_get() != HAL_CMU_FREQ_32K) {
        return;
    }

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 32; j++) {
            if (dsp_irq_mask[i] & (1 << j)) {
                irq = i * 32 + j;
                NVIC_DisableIRQ(irq);
            }
        }
    }
#endif
}

void NAKED BOOT_TEXT_FLASH_LOC hal_cmu_boot_setup_sp_ram(void)
{
#ifdef JUMP_TO_ALT_FLASH
    // Workaround for reboot:
    // First read might fail when FLASH in continous read mode.

    // First read (and also flush the controller prefetch buffer)
    *(volatile uint32_t *)(FLASH1_NC_BASE + 0x1000);

    // Second read
    if (*(volatile uint32_t *)FLASH1_NC_BASE != ~0UL) {
        (*(void (*)(void))(FLASH1_BASE + 0x11))();
    }
    while (1) {}
#else
    asm volatile(
        "movs r4, lr;"
        // Use BTH dedicated ram as temporary sp
#ifndef ROM_BUILD
        "bl hal_psc_boot_entry_bth_enable;"
        "bl hal_cmu_bth_clock_enable;"
        "bl hal_cmu_bth_reset_clear;"
#endif
        "ldr r0, =" TO_STRING(BTH_RAM2_BASE) ";"
        "msr msp, r0;"
        "ldr r0, =" TO_STRING(BTH_RAM1_BASE) ";"
        "msr msplim, r0;"
        // Init dtcm cfg
        "movs r0, #1;"
        "bl hal_cmu_sys_m55_dtcm_cfg;"
        // Init itcm cfg
        "movs r0, #1;"
        "bl hal_cmu_sys_m55_itcm_cfg;"
        // Init sys ram cfg
        "bl hal_cmu_sys_ram_cfg;"
        // Return
        "bx r4;"
    );
#endif
}

void boot_loader_entry_hook(void) __attribute__((alias("hal_cmu_boot_setup_sp_ram")));
#if defined(ROM_BUILD) && defined(USE_MEM_CFG)
#ifdef RAM_SIMU_CMU_REG
#error "USE_MEM_CFG conflicts with RAM_SIMU_CMU_REG"
#endif
void rom_entry_hook(void) __attribute__((alias("hal_cmu_boot_setup_sp_ram")));
#endif

#endif

#endif
