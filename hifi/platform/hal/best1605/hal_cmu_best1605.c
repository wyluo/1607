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
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_psc.h"
//#include "hal_sleep_core_pd.h"
//#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"

#define AUDIO_PLL_SEL                   HAL_CMU_PLL_AUD
#define TIMER1_SEL_LOC                  BOOT_TEXT_FLASH_LOC
#define HAL_CMU_PLL_LOCKED_TIMEOUT_US   200
#define HAL_CMU_PLL_LOCKED_TIMEOUT      US_TO_TICKS(HAL_CMU_PLL_LOCKED_TIMEOUT_US)

enum CMU_DEBUG_REG_SEL_T {
    CMU_DEBUG_REG_SEL_MCU_PC        = 0,
    CMU_DEBUG_REG_SEL_MCU_LR        = 1,
    CMU_DEBUG_REG_SEL_MCU_SP        = 2,
    CMU_DEBUG_REG_SEL_CP_PC         = 3,
    CMU_DEBUG_REG_SEL_CP_LR         = 4,
    CMU_DEBUG_REG_SEL_CP_SP         = 5,
    CMU_DEBUG_REG_SEL_DEBUG         = 7,
};

enum CMU_I2S_MCLK_SEL_T {
    CMU_I2S_MCLK_SEL_MCU            = 0,
    CMU_I2S_MCLK_SEL_SENS           = 1,
    CMU_I2S_MCLK_SEL_CODEC          = 2,
};

enum CMU_DMA_REQ_T {
    CMU_DMA_REQ_PCM_RX              = 0,
    CMU_DMA_REQ_PCM_TX              = 1,
    CMU_DMA_REQ_I2S0_RX             = 2,
    CMU_DMA_REQ_I2S0_TX             = 3,
    CMU_DMA_REQ_I2S1_RX             = 24,
    CMU_DMA_REQ_I2S1_TX             = 25,
    CMU_DMA_REQ_I2C0_RX             = 4,
    CMU_DMA_REQ_I2C0_TX             = 5,
    CMU_DMA_REQ_SPILCD0_RX          = 6,
    CMU_DMA_REQ_SPILCD0_TX          = 7,
    CMU_DMA_REQ_UART0_RX            = 18,
    CMU_DMA_REQ_UART0_TX            = 19,
    CMU_DMA_REQ_UART1_RX            = 10,
    CMU_DMA_REQ_UART1_TX            = 11,
    CMU_DMA_REQ_CODEC_RX            = 0,
    CMU_DMA_REQ_CODEC_TX            = 1,

    CMU_DMA_REQ_QTY,
    CMU_DMA_REQ_NULL                = CMU_DMA_REQ_QTY,
};

static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;

#ifdef AON_CMU_BASE
static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;
#else
static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_INVALID_CMU_BASE;
#endif

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;
static uint16_t BOOT_BSS_LOC pll_user_map[HAL_CMU_PLL_QTY];
#ifndef ROM_BUILD
static enum HAL_CMU_PLL_T BOOT_DATA_LOC sys_pll_sel = HAL_CMU_PLL_QTY;
#endif

#ifndef BTH_AS_MAIN_MCU
static void hal_cmu_hifi4_sleep_signal_set(void);
static int hal_cmu_hifi4_sleep_signal_get(void);
#endif

static inline void aocmu_reg_update_wait(void)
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
        aoncmu->GBL_RESET_SET = (1 << (id - HAL_CMU_AON_MCU));
    } else {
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
    }

    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        __DSB();
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
        aocmu_reg_update_wait();
    } else {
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
        status = 0;
    }

    return status ? HAL_CMU_RST_CLR : HAL_CMU_RST_SET;
}

int hal_cmu_reset_pulse(enum HAL_CMU_MOD_ID_T id)
{
    volatile int i;
    // Delay 5+ PCLK cycles (10+ HCLK cycles)
    for (i = 0; i < 3; i++);

    return 0;
}

int hal_cmu_timer_set_div(enum HAL_CMU_TIMER_ID_T id, uint32_t div)
{
    return 0;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_timer0_select_fast(void)
{
}

void BOOT_TEXT_FLASH_LOC hal_cmu_timer0_select_slow(void)
{
}

void hal_cmu_timer1_select_fast(void)
{
    uint32_t lock;

    lock = int_lock();
#if(CHIP_SUBSYS_DSP)
    cmu->PERIPH_CLK |= (1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
#else
    cmu->PERIPH_CLK |= (1 << (CMU_SEL_TIMER_FAST_SHIFT + 1));
#endif
    int_unlock(lock);
}

void hal_cmu_timer1_select_slow(void)
{
    uint32_t lock;

    lock = int_lock();
#if(CHIP_SUBSYS_DSP)
    cmu->PERIPH_CLK &= ~(1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
#else
    cmu->PERIPH_CLK &= ~(1 << (CMU_SEL_TIMER_FAST_SHIFT + 1));
#endif
    int_unlock(lock);
}

void hal_cmu_timer2_select_fast(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->PERIPH_CLK |= (1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
    int_unlock(lock);
}

void hal_cmu_timer2_select_slow(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->PERIPH_CLK &= ~(1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
    int_unlock(lock);
}

int TIMER1_SEL_LOC hal_cmu_fast_timer_init(void)
{
    uint32_t val = 0;

#ifdef CMU_FAST_TIMER_WITH_LOW_SYS_FREQ
#ifdef LOW_SYS_FREQ
#ifdef LOW_SYS_FREQ_3P25M
    // Fast timer div=16
    val = 2;
#else
    // Fast timer div=8
    val = 1;
#endif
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
    div = 16;
#else
    div = 8;
#endif
#endif
    return hal_cmu_get_crystal_freq() / div;
}
#endif

int hal_cmu_sdmmc_set_pll_div(uint32_t div)
{
    return 0;
}

#ifdef LOW_SYS_FREQ
void hal_cmu_low_sys_clock_set(enum HAL_CMU_LOW_SYS_FREQ_T freq)
{
}

int hal_cmu_fast_timer_offline(void)
{
    return 0;
}
#endif

// hal_cmu_flash_select_pll() requires in BOOT_TEXT_SRAM_LOC
int BOOT_TEXT_SRAM_LOC hal_cmu_sys_select_pll(enum HAL_CMU_PLL_T pll)
{
    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_audio_select_pll(enum HAL_CMU_PLL_T pll)
{
    return 0;
}

int hal_cmu_get_pll_status(enum HAL_CMU_PLL_T pll)
{
    return 0;
}

int hal_cmu_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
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
}

int hal_cmu_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return 0;
}

void hal_cmu_low_freq_mode_enable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{

}

void hal_cmu_low_freq_mode_disable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{

}

void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{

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

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x4_enable_internal(void)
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

void hal_cmu_osc_x4_disable_internal(void)
{
#ifndef RC48M_X2_ENABLE
    cmu->SYS_CLK_DISABLE = CMU_EN_OSCX4_DISABLE;
#endif
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX4_DISABLE;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x4_enable(void)
{
#ifdef RC48M_ENABLE
    if (!rc_enabled)
#endif
    {
        hal_cmu_osc_x4_enable_internal();
    }
}

void BOOT_TEXT_FLASH_LOC hal_cmu_module_init_state(void)
{
    hal_psc_core_init_ram_ret_mask();

    hal_cmu_timer1_select_fast();
#ifdef DMA_APPLIED_ON_HIFI
#if !defined(CHIP_DMA_CFG_IDX)
    //FIXME: init all DMA channels
    cmu->ADMA_CH0_4_REQ =
        CMU_DMA0_CH0_REQ_IDX(CMU_DMA_REQ_UART0_RX) | CMU_DMA0_CH1_REQ_IDX(CMU_DMA_REQ_UART0_TX)
      | CMU_DMA0_CH2_REQ_IDX(CMU_DMA_REQ_I2S0_RX)  | CMU_DMA0_CH3_REQ_IDX(CMU_DMA_REQ_I2S0_TX)
      | CMU_DMA0_CH4_REQ_IDX(CMU_DMA_REQ_I2S1_RX);
    cmu->ADMA_CH5_9_REQ =
        CMU_DMA0_CH5_REQ_IDX(CMU_DMA_REQ_I2S1_TX);
    cmu->ADMA_CH10_14_REQ =
        CMU_DMA0_CH10_REQ_IDX(CMU_DMA_REQ_CODEC_RX) | CMU_DMA0_CH11_REQ_IDX(CMU_DMA_REQ_CODEC_TX);
#endif
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    NVIC_SetResetHandler(hal_sleep_core_power_up);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cmu_ema_init(void)
{
    // Never change EMA
}

void hal_cmu_lpu_wait_26m_ready(void)
{
}
/*
int hal_cmu_lpu_busy(void)
{
    return 0;
}
*/
int BOOT_TEXT_FLASH_LOC hal_cmu_lpu_init(enum HAL_CMU_LPU_CLK_CFG_T cfg)
{
    return 0;
}

#ifndef BTH_AS_MAIN_MCU
static void hal_cmu_hifi4_sleep_signal_set(void)
{
    cmu->DSP2M55_IRQ_SET = CMU_DSP2M55_DATA2_IND_SET;
}

void hal_cmu_hifi4_sleep_signal_clear(void)
{
    cmu->DSP2M55_IRQ_CLR = CMU_DSP2M55_DATA2_IND_CLR;
}

POSSIBLY_UNUSED
static int hal_cmu_hifi4_sleep_signal_get(void)
{
    return !!(cmu->DSP2M55_IRQ_SET & CMU_DSP2M55_DATA2_IND_SET);
}

void hal_cmu_hifi4_wakeup_allow_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_MSK |= CMU_DSP_NMI_INT;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_SET = CMU_DSP2M55_DATA2_DONE_SET;
}

void hal_cmu_hifi4_wakeup_allow_signal_clear(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_MSK &= ~CMU_DSP_NMI_INT;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_CLR = CMU_DSP2M55_DATA2_DONE_CLR;
}

int hal_cmu_hifi4_wakeup_allow_signal_get(void)
{
    return !!(cmu->M552DSP_IRQ_SET & CMU_DSP2M55_DATA2_DONE_SET);
}
#endif

#ifdef CORE_SLEEP_POWER_DOWN
POSSIBLY_UNUSED
static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_pd(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    hal_psc_core_ram_pd_sleep();

    hal_sleep_core_power_down();

    hal_psc_core_ram_pd_wakeup();

    return 0;
}
#endif

static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_normal(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    //uint32_t ps;
    uint32_t irqpend, irqen;

    asm volatile (
        " rsr.interrupt %0 \n\t        \
         rsr.intenable %1  "           \
         : "=r"(irqpend), "=r"(irqen)  \
    );

    if(irqen & irqpend) {
        return -1;
    }

    hal_psc_core_ram_ret_sleep();

#ifndef BTH_AS_MAIN_MCU
    // Setup wakeup mask
    cmu->DSP_WAKEUP_MASK0 = NVIC_GetEnIntGroup(0);
    cmu->DSP_WAKEUP_MASK1 = NVIC_GetEnIntGroup(1);
    cmu->DSP_WAKEUP_MASK2 = NVIC_GetEnIntGroup(2);

    hal_cmu_hifi4_sleep_signal_set();
#endif

    XT_WAITI( XCHAL_EXCM_LEVEL );

    XT_RSYNC();

#ifndef BTH_AS_MAIN_MCU
    // Wait until main cpu allows to wakeup
    uint32_t start_time = hal_sys_timer_get();

    while(!hal_cmu_hifi4_wakeup_allow_signal_get()) {
        if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
            break;
        }
    }
    ASSERT (hal_cmu_hifi4_wakeup_allow_signal_get(), "LPU_SLEEP: Failed to wait main cpu to allow wakeup");

    hal_cmu_hifi4_wakeup_allow_signal_clear();
#endif

    return 0;
}

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef CORE_SLEEP_POWER_DOWN
    if (mode == HAL_CMU_LPU_SLEEP_MODE_POWER_DOWN) {
#if defined(CORE_PD_SUBSYS_PU) || defined(BTH_USE_SYS_PERIPH)
        mode = HAL_CMU_LPU_SLEEP_MODE_CORE_POWER_DOWN;
#else
        return hal_cmu_lpu_sleep_pd(mode);
#endif
    }
#endif
    return hal_cmu_lpu_sleep_normal(mode);
}

#endif

