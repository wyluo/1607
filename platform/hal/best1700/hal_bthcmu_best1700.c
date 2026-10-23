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
#ifdef CHIP_SUBSYS_BTH

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_iomux.h"
#include "hal_location.h"
#ifdef SUBSYS_FLASH_BOOT
#include "hal_norflash.h"
#endif
#include "hal_psc.h"
#include "hal_sleep.h"
#include "hal_sleep_core_pd.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif
#include "pmu.h"
#include "reg_spi.h"
#include "reg_page_spy.h"
#include "system_cp.h"

#ifdef USB_HIGH_SPEED
#ifndef USB_CLK_SRC_PLL
#define USB_CLK_SRC_PLL
#endif
#endif

#ifdef CORE_SLEEP_POWER_DOWN
#define TIMER1_SEL_LOC                  BOOT_TEXT_SRAM_LOC
#else
#define TIMER1_SEL_LOC                  BOOT_TEXT_FLASH_LOC
#endif

// First 8 bytes used by sys2bth
#define BTH_CORE_SLEEP_REQUEST_PTR      (BTHC0_MAILBOX_BASE + 2 * sizeof(void *))
#define BTH_CORE_SLEEP_STATUS_PTR       (BTHC0_MAILBOX_BASE + 2 * sizeof(void *) + 2)

#define BTH_CORE_SLEEP_VALID_FLAG       (1 << 7)
STATIC_ASSERT(BTH_CORE_SLEEP_VALID_FLAG >= HAL_CMU_LPU_SLEEP_MODE_QTY, "BTH_CORE_SLEEP_VALID_FLAG error");

/* #define WDT_NMI_DISABLED */
#define BTH_WDT_NMI_BTH_WDT             (1 << 0)
#define BTH_WDT_NMI_AON_WDT             (1 << 1)

#define LPU_HCLK_AUTO_GATE_MASK         ( \
    BTH_HCLK_CORE0 | BTH_HCLK_CACHE0 | BTH_HCLK_CACHE1 | \
    BTH_HCLK_SRAM0 | BTH_HCLK_SRAM1 | BTH_HCLK_SRAM2 | BTH_HCLK_SRAM3 | BTH_HCLK_SRAM4 | \
    BTH_HCLK_SRAM5 | BTH_HCLK_SRAM6 | \
    /* For RAM7/8 */ \
    BTH_HCLK_GDMA | BTH_HCLK_ADMA \
    )

enum BTH_CMU_DEBUG_REG_SEL_T {
    BTH_CMU_DEBUG_REG_SEL_MCU_PC    = 0,
    BTH_CMU_DEBUG_REG_SEL_MCU_LR    = 1,
    BTH_CMU_DEBUG_REG_SEL_MCU_SP    = 2,
    BTH_CMU_DEBUG_REG_SEL_CP_PC     = 3,
    BTH_CMU_DEBUG_REG_SEL_CP_LR     = 4,
    BTH_CMU_DEBUG_REG_SEL_CP_SP     = 5,
    BTH_CMU_DEBUG_REG_SEL_DEBUG     = 7,
};

enum BTH_CMU_DMA_REQ_T {
    BTH_CMU_DMA_REQ_PCM_RX          = 0,
    BTH_CMU_DMA_REQ_PCM_TX          = 1,
    BTH_CMU_DMA_REQ_I2S1_RX         = 2,
    BTH_CMU_DMA_REQ_I2S1_TX         = 3,
    BTH_CMU_DMA_REQ_SPDIF0_RX       = 4,
    BTH_CMU_DMA_REQ_SPDIF0_TX       = 5,
    BTH_CMU_DMA_REQ_SPI_ITN_RX      = 6,
    BTH_CMU_DMA_REQ_SPI_ITN_TX      = 7,
    BTH_CMU_DMA_REQ_UART0_RX        = 8,
    BTH_CMU_DMA_REQ_UART0_TX        = 9,
    BTH_CMU_DMA_REQ_UART1_RX        = 10,
    BTH_CMU_DMA_REQ_UART1_TX        = 11,
    BTH_CMU_DMA_REQ_CODEC_RX        = 12,
    BTH_CMU_DMA_REQ_CODEC_TX        = 13,
    BTH_CMU_DMA_REQ_FIR_RX          = 14,
    BTH_CMU_DMA_REQ_FIR_TX          = 15,
    BTH_CMU_DMA_REQ_CODEC_TX2       = 16,
    BTH_CMU_DMA_REQ_BTDUMP          = 17,
    BTH_CMU_DMA_REQ_CODEC_MC        = 18,
    BTH_CMU_DMA_REQ_DSD_RX          = 19,
    BTH_CMU_DMA_REQ_DSD_TX          = 20,
    BTH_CMU_DMA_REQ_FLS0            = 21,
    BTH_CMU_DMA_REQ_CODEC_TX3       = 22,
    BTH_CMU_DMA_REQ_CODEC_RX2       = 23,
    BTH_CMU_DMA_REQ_I2S0_RX         = 24,
    BTH_CMU_DMA_REQ_I2S0_TX         = 25,
    BTH_CMU_DMA_REQ_UART2_RX        = 26,
    BTH_CMU_DMA_REQ_UART2_TX        = 27,
    BTH_CMU_DMA_REQ_SPI0_RX         = 28,
    BTH_CMU_DMA_REQ_SPI0_TX         = 29,
    BTH_CMU_DMA_REQ_SPI1_RX         = 30,
    BTH_CMU_DMA_REQ_SPI1_TX         = 31,
    BTH_CMU_DMA_REQ_I2C0_RX         = 32,
    BTH_CMU_DMA_REQ_I2C0_TX         = 33,
    BTH_CMU_DMA_REQ_I2C1_RX         = 34,
    BTH_CMU_DMA_REQ_I2C1_TX         = 35,
    BTH_CMU_DMA_REQ_I2C2_RX         = 36,
    BTH_CMU_DMA_REQ_I2C2_TX         = 37,
    BTH_CMU_DMA_REQ_I2C3_RX         = 38,
    BTH_CMU_DMA_REQ_I2C3_TX         = 39,
    BTH_CMU_DMA_REQ_I2C4_RX         = 40,
    BTH_CMU_DMA_REQ_I2C4_TX         = 41,
    BTH_CMU_DMA_REQ_SDMMC           = 42,
    BTH_CMU_DMA_REQ_SYS_SDMMC       = 43,
    BTH_CMU_DMA_REQ_CODEC_RX3       = 44,

    BTH_CMU_DMA_REQ_QTY,
    BTH_CMU_DMA_REQ_NULL            = BTH_CMU_DMA_REQ_QTY,
};

struct BTH_CORE_SLEEP_SLOT_T {
    uint8_t bthc1;
};

static struct BTHCMU_T * const bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

static struct AONSEC_T * const POSSIBLY_UNUSED aonsec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static struct CMU_T * const POSSIBLY_UNUSED cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct BTH_CORE_SLEEP_SLOT_T * const sleep_req_slot = (struct BTH_CORE_SLEEP_SLOT_T *)BTH_CORE_SLEEP_REQUEST_PTR;

static struct BTH_CORE_SLEEP_SLOT_T * const sleep_status_slot = (struct BTH_CORE_SLEEP_SLOT_T *)BTH_CORE_SLEEP_STATUS_PTR;

static struct SPI_T * const POSSIBLY_UNUSED ispi = (struct SPI_T *)ISPI_BASE;

#ifndef ARM_CMNS
static uint16_t BOOT_BSS_LOC pll_user_map[HAL_CMU_PLL_QTY];
STATIC_ASSERT(HAL_CMU_PLL_USER_QTY <= sizeof(pll_user_map[0]) * 8, "Too many PLL users");
#endif

static const enum HAL_CMU_PLL_T sys_pll_sel =
#ifdef SYS_USE_BBPLL
    HAL_CMU_PLL_BB;
#ifndef AUDIO_USE_BBPLL
#error "BTH SYS and AUDIO should both use BBPLL"
#endif
#ifdef BTC_USB_BBPLL
#error "BBPLL is used by BTC and cannot be used by AUDIO"
#endif
#else
    HAL_CMU_PLL_SYS;
#if defined(AUDIO_USE_BBPLL) || defined(AUDIO_USE_USBPLL)
#error "BTH SYS and AUDIO should both use SYSPLL"
#endif
#endif

#ifndef NO_CMU_INIT
#ifdef LOW_SYS_FREQ
static enum HAL_CMU_FREQ_T BOOT_BSS_LOC cmu_sys_freq;
#endif
//static uint8_t BOOT_BSS_LOC force_sys_div;
#endif

#ifdef RC_CLK_ENABLE
static bool BOOT_DATA_LOC rc_enabled =
#ifndef BTH_AS_MAIN_MCU
    true;
#else
    false;
#endif
#endif

static uint32_t cp_entry;

static HAL_CMU_BT_TRIGGER_HANDLER_T bt_trig_hdlr[HAL_CMU_BT_TRIGGER_SRC_QTY];

static void hal_cmu_bthc1_sleep_irq_register(void);

static void hal_cmu_bthc1_sleep_irq_deregister(void);

static void hal_cmu_bthc1_wakeup_irq_register(void);

static void hal_cmu_bthc1_wakeup_irq_deregister(void);

__STATIC_FORCEINLINE void aoncmu_reg_update_wait(void)
{
    // Make sure AOCMU (26M clock domain) write opertions finish before return
    aoncmu->CHIP_ID;
}

int hal_cmu_clock_enable(enum HAL_CMU_MOD_ID_T id)
{
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((id >= HAL_CMU_AON_MCU && id <= HAL_CMU_AON_GLOBAL) ||
            id >= HAL_CMU_MOD_QTY) {
        return 1;
    }
#else
    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }
#endif

    if (id < HAL_CMU_MOD_Q_BECO0) {
        bthcmu->HCLK_ENABLE = (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        bthcmu->QCLK_ENABLE = (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        bthcmu->PCLK_ENABLE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        bthcmu->OCLK_ENABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ACLK_ENABLE = (1 << (id - HAL_CMU_AON_A_CMU));
        aoncmu_reg_update_wait();
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->OCLK_ENABLE = (1 << (id - HAL_CMU_AON_O_WDT));
        aoncmu_reg_update_wait();
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        cmu->HCLK_ENABLE = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        cmu->PCLK_ENABLE = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        cmu->OCLK_ENABLE = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        cmu->QCLK_ENABLE = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        cmu->UCLK_ENABLE = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        cmu->XCLK_ENABLE = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return 0;
}

int hal_cmu_clock_disable(enum HAL_CMU_MOD_ID_T id)
{
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((id >= HAL_CMU_AON_MCU && id <= HAL_CMU_AON_GLOBAL) ||
            id >= HAL_CMU_MOD_QTY) {
        return 1;
    }
#else
    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }
#endif

    if (id < HAL_CMU_MOD_Q_BECO0) {
        bthcmu->HCLK_DISABLE = (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        bthcmu->QCLK_DISABLE = (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        bthcmu->PCLK_DISABLE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        bthcmu->OCLK_DISABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ACLK_DISABLE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->OCLK_DISABLE = (1 << (id - HAL_CMU_AON_O_WDT));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        cmu->HCLK_DISABLE = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        cmu->PCLK_DISABLE = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        cmu->OCLK_DISABLE = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        cmu->QCLK_DISABLE = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        cmu->UCLK_DISABLE = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        cmu->XCLK_DISABLE = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return 0;
}

enum HAL_CMU_CLK_STATUS_T hal_cmu_clock_get_status(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t status = 0;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((id >= HAL_CMU_AON_MCU && id <= HAL_CMU_AON_GLOBAL) ||
            id >= HAL_CMU_MOD_QTY) {
        return HAL_CMU_CLK_DISABLED;
    }
#else
    if (id >= HAL_CMU_AON_MCU) {
        return HAL_CMU_CLK_DISABLED;
    }
#endif

    if (id < HAL_CMU_MOD_Q_BECO0) {
        status = bthcmu->HCLK_ENABLE & (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        status = bthcmu->QCLK_ENABLE & (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        status = bthcmu->PCLK_ENABLE & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = bthcmu->OCLK_ENABLE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->ACLK_ENABLE & (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        status = aoncmu->OCLK_ENABLE & (1 << (id - HAL_CMU_AON_O_WDT));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        status = cmu->HCLK_ENABLE & (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        status = cmu->PCLK_ENABLE & (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        status = cmu->OCLK_ENABLE & (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        status = cmu->QCLK_ENABLE & (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        status = cmu->UCLK_ENABLE & (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        status = cmu->XCLK_ENABLE & (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return status ? HAL_CMU_CLK_ENABLED : HAL_CMU_CLK_DISABLED;
}

int hal_cmu_clock_set_mode(enum HAL_CMU_MOD_ID_T id, enum HAL_CMU_CLK_MODE_T mode)
{
    __IO uint32_t *reg = NULL;
    uint32_t val;
    uint32_t lock;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((id >= HAL_CMU_AON_MCU && id <= HAL_CMU_AON_GLOBAL) ||
            id >= HAL_CMU_MOD_QTY) {
        return 1;
    }
#else
    if (id >= HAL_CMU_AON_MCU) {
        return 1;
    }
#endif

    if (id < HAL_CMU_MOD_Q_BECO0) {
        reg = &bthcmu->HCLK_MODE;
        val = (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        reg = &bthcmu->QCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        reg = &bthcmu->PCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        reg = &bthcmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        reg = &aoncmu->ACLK_MODE;
        val = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        reg = &aoncmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_AON_O_WDT));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        reg = &cmu->HCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        reg = &cmu->PCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        reg = &cmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        reg = &cmu->QCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        reg = &cmu->UCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        reg = &cmu->XCLK_MODE;
        val = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    if (reg) {
        lock = int_lock();
        if (mode == HAL_CMU_CLK_MANUAL) {
            *reg |= val;
        } else {
            *reg &= ~val;
        }
        int_unlock(lock);
    }

    return 0;
}

enum HAL_CMU_CLK_MODE_T hal_cmu_clock_get_mode(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t mode = 0;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if ((id >= HAL_CMU_AON_MCU && id <= HAL_CMU_AON_GLOBAL) ||
            id >= HAL_CMU_MOD_QTY) {
        return HAL_CMU_CLK_AUTO;
    }
#else
    if (id >= HAL_CMU_AON_MCU) {
        return HAL_CMU_CLK_AUTO;
    }
#endif

    if (id < HAL_CMU_MOD_Q_BECO0) {
        mode = bthcmu->HCLK_MODE & (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        mode = bthcmu->QCLK_MODE & (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        mode = bthcmu->PCLK_MODE & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        mode = bthcmu->OCLK_MODE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        mode = aoncmu->ACLK_MODE & (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        mode = aoncmu->OCLK_MODE & (1 << (id - HAL_CMU_AON_O_WDT));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        mode = cmu->HCLK_MODE & (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        mode = cmu->PCLK_MODE & (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        mode = cmu->OCLK_MODE & (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        mode = cmu->QCLK_MODE & (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        mode = cmu->UCLK_MODE & (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        mode = cmu->XCLK_MODE & (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return mode ? HAL_CMU_CLK_MANUAL : HAL_CMU_CLK_AUTO;
}

int hal_cmu_reset_set(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (id < HAL_CMU_MOD_Q_BECO0) {
        bthcmu->HRESET_SET = (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        bthcmu->QRESET_SET = (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        bthcmu->PRESET_SET = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        bthcmu->ORESET_SET = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_SET = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_SET = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id <= HAL_CMU_AON_GLOBAL) {
        if (id == HAL_CMU_AON_GLOBAL) {
            aoncmu->PD_STAB_TIMER = AON_CMU_CFG_PD_STAB_TIMER(1);
            hal_psc_ram_ret_during_reset();
        }
        aoncmu->GBL_RESET_SET = (1 << (id - HAL_CMU_AON_MCU));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        cmu->HRESET_SET = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        cmu->PRESET_SET = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        cmu->ORESET_SET = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        cmu->QRESET_SET = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        cmu->URESET_SET = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        cmu->XRESET_SET = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return 0;
}

int hal_cmu_reset_clear(enum HAL_CMU_MOD_ID_T id)
{
    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (id < HAL_CMU_MOD_Q_BECO0) {
        bthcmu->HRESET_CLR = (1 << id);
        asm volatile("nop; nop;");
    } else if (id < HAL_CMU_MOD_P_CMU) {
        bthcmu->QRESET_CLR = (1 << (id - HAL_CMU_MOD_Q_BECO0));
        asm volatile("nop; nop;");
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        bthcmu->PRESET_CLR = (1 << (id - HAL_CMU_MOD_P_CMU));
        asm volatile("nop; nop; nop; nop;");
    } else if (id < HAL_CMU_AON_A_CMU) {
        bthcmu->ORESET_CLR = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_CLR = (1 << (id - HAL_CMU_AON_A_CMU));
        aoncmu_reg_update_wait();
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_CLR = (1 << (id - HAL_CMU_AON_O_WDT));
        aoncmu_reg_update_wait();
    } else if (id <= HAL_CMU_AON_GLOBAL) {
        aoncmu->GBL_RESET_CLR = (1 << (id - HAL_CMU_AON_MCU));
        aoncmu_reg_update_wait();
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        cmu->HRESET_CLR = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        cmu->PRESET_CLR = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        cmu->ORESET_CLR = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        cmu->QRESET_CLR = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        cmu->URESET_CLR = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        cmu->XRESET_CLR = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if (HAL_CMU_SYS_H_AHB0 <= id) {
        cmu->HCLK_ENABLE;
    }
#endif

    return 0;
}

enum HAL_CMU_RST_STATUS_T hal_cmu_reset_get_status(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t status = 0;

    if (id >= HAL_CMU_MOD_QTY) {
        return HAL_CMU_RST_SET;
    }

    if (id < HAL_CMU_MOD_Q_BECO0) {
        status = bthcmu->HRESET_SET & (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        status = bthcmu->QRESET_SET & (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        status = bthcmu->PRESET_SET & (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = bthcmu->ORESET_SET & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->ARESET_SET & (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        status = aoncmu->ORESET_SET & (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id <= HAL_CMU_AON_GLOBAL) {
        status = aoncmu->GBL_RESET_SET & (1 << (id - HAL_CMU_AON_MCU));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        status = cmu->HRESET_SET & (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        status = cmu->PRESET_SET & (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        status = cmu->ORESET_SET & (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        status = cmu->QRESET_SET & (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        status = cmu->URESET_SET & (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        status = cmu->XRESET_SET & (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    return status ? HAL_CMU_RST_CLR : HAL_CMU_RST_SET;
}

int hal_cmu_reset_pulse(enum HAL_CMU_MOD_ID_T id)
{
    volatile int i;

    if (id >= HAL_CMU_MOD_QTY) {
        return 1;
    }

    if (hal_cmu_reset_get_status(id) == HAL_CMU_RST_SET) {
        return hal_cmu_reset_clear(id);
    }

    if (id < HAL_CMU_MOD_Q_BECO0) {
        bthcmu->HRESET_PULSE = (1 << id);
    } else if (id < HAL_CMU_MOD_P_CMU) {
        bthcmu->QRESET_PULSE = (1 << (id - HAL_CMU_MOD_Q_BECO0));
    } else if (id < HAL_CMU_MOD_O_SLEEP) {
        bthcmu->PRESET_PULSE = (1 << (id - HAL_CMU_MOD_P_CMU));
    } else if (id < HAL_CMU_AON_A_CMU) {
        bthcmu->ORESET_PULSE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_PULSE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_PULSE = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id <= HAL_CMU_AON_GLOBAL) {
        aoncmu->GBL_RESET_PULSE = (1 << (id - HAL_CMU_AON_MCU));
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else if (id < HAL_CMU_SYS_P_CMU) {
        cmu->HRESET_PULSE = (1 << (id - HAL_CMU_SYS_H_AHB0));
    } else if (id < HAL_CMU_SYS_O_SLEEP) {
        cmu->PRESET_PULSE = (1 << (id - HAL_CMU_SYS_P_CMU));
    } else if (id < HAL_CMU_SYS_Q_BTH2SYS) {
        cmu->ORESET_PULSE = (1 << (id - HAL_CMU_SYS_O_SLEEP));
    } else if (id < HAL_CMU_SYS_U_CORE1) {
        cmu->QRESET_PULSE = (1 << (id - HAL_CMU_SYS_Q_BTH2SYS));
    } else if (id < HAL_CMU_SYS_X_STORE) {
        cmu->URESET_PULSE = (1 << (id - HAL_CMU_SYS_U_CORE1));
    } else {
        cmu->XRESET_PULSE = (1 << (id - HAL_CMU_SYS_X_STORE));
#endif
    }

    __DSB();
    if (id < HAL_CMU_AON_A_CMU) {
        // Delay 5+ PCLK cycles (10+ HCLK cycles)
        for (i = 0; i < 3; i++);
    } else if (id <= HAL_CMU_AON_GLOBAL) {
        // Total 3 CLK-26M cycles needed
        // AOCMU runs in 26M clock domain and its read operations consume at least 1 26M-clock cycle.
        // (Whereas its write operations will finish at 1 HCLK cycle -- finish once in async bridge fifo)
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    } else {
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
#endif
    }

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

    reg = &bthcmu->PERIPH_CLK;
    if (timer_base == BTH_TIMER0_BASE) {
        val = (1 << (BTH_CMU_SEL_TIMER_FAST_SHIFT + 0));
    } else if (timer_base == BTH_TIMER1_BASE) {
        val = (1 << (BTH_CMU_SEL_TIMER_FAST_SHIFT + 1));
    } else if (timer_base == BTH_TIMER2_BASE) {
        val = (1 << (BTH_CMU_SEL_TIMER_FAST_SHIFT + 2));
    } else if (timer_base == BTH_TIMER3_BASE) {
        val = (1 << (BTH_CMU_SEL_TIMER_FAST_SHIFT + 3));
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

#ifdef CORE_SLEEP_POWER_DOWN
BOOT_TEXT_SRAM_LOC
#else
BOOT_TEXT_FLASH_LOC
#endif
int hal_cmu_fast_timer_init(void)
{
    uint32_t val = 0;

    // Select fast clock for all bth timers
    bthcmu->PERIPH_CLK |= BTH_CMU_SEL_TIMER_FAST_MASK;
    // If LOW_SYS_FREQ=1, at least 1 bit of CMU_SEL_TIMER_FAST_MASK must be set to enable fast time clock

#ifdef LOW_SYS_FREQ
#ifndef CMU_FAST_TIMER_WITH_LOW_SYS_FREQ
#error "CMU_FAST_TIMER_WITH_LOW_SYS_FREQ must be defined in plat_addr_map_bestxxxx.h when LOW_SYS_FREQ=1"
#endif
#ifdef LOW_SYS_FREQ_3P25M
    // Fast timer div=16
    val = 2;
#else
    // Fast timer div=8
    val = 1;
#endif
#endif
    bthcmu->PERIPH_CLK = SET_BITFIELD(bthcmu->PERIPH_CLK, BTH_CMU_CFG_TIMER_FAST, val);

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

void SRAM_TEXT_LOC hal_cmu_fast_timer_load(void)
{
    uint32_t lock;

    lock = int_lock();
    bthcmu->CPU_CFG |= BTH_CMU_FREE_TIMER_LOAD;
    int_unlock(lock);
}

int hal_cmu_timer_clock_enable(uint32_t timer_base)
{
    enum HAL_CMU_MOD_ID_T mod;
    enum HAL_CMU_MOD_ID_T apb;

    if (timer_base == BTH_TIMER0_BASE) {
        mod = HAL_CMU_MOD_O_TIMER0;
        apb = HAL_CMU_MOD_P_TIMER0;
    } else if (timer_base == BTH_TIMER1_BASE) {
        mod = HAL_CMU_MOD_O_TIMER1;
        apb = HAL_CMU_MOD_P_TIMER1;
    } else if (timer_base == BTH_TIMER2_BASE) {
        mod = HAL_CMU_MOD_O_TIMER2;
        apb = HAL_CMU_MOD_P_TIMER2;
    } else if (timer_base == BTH_TIMER3_BASE) {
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

    if (timer_base == BTH_TIMER0_BASE) {
        mod = HAL_CMU_MOD_O_TIMER0;
        apb = HAL_CMU_MOD_P_TIMER0;
    } else if (timer_base == BTH_TIMER1_BASE) {
        mod = HAL_CMU_MOD_O_TIMER1;
        apb = HAL_CMU_MOD_P_TIMER1;
    } else if (timer_base == BTH_TIMER2_BASE) {
        mod = HAL_CMU_MOD_O_TIMER2;
        apb = HAL_CMU_MOD_P_TIMER2;
    } else if (timer_base == BTH_TIMER3_BASE) {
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

#ifndef NO_CMU_INIT
void hal_cmu_force_sys_pll_div(uint32_t div)
{
    //force_sys_div = div;
}

int hal_cmu_sys_set_freq(enum HAL_CMU_FREQ_T freq)
{
    uint32_t enable;
    uint32_t disable;
    int div;
    uint32_t sub_div;
    uint32_t lock;

    if (freq >= HAL_CMU_FREQ_QTY) {
        return 1;
    }

#ifdef LOW_SYS_FREQ
    cmu_sys_freq = freq;
#endif

    div = -1;
    sub_div = 3;

    switch (freq) {
    case HAL_CMU_FREQ_32K:
        enable = BTH_CMU_SEL_OSCX2_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_OSC_2_BTH_DISABLE | BTH_CMU_SEL_OSC_4_BTH_DISABLE |
            BTH_CMU_SEL_SLOW_BTH_DISABLE | BTH_CMU_SEL_FAST_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
    case HAL_CMU_FREQ_6M:
#if defined(LOW_SYS_FREQ) && defined(LOW_SYS_FREQ_6P5M)
        enable = BTH_CMU_SEL_OSC_4_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_SLOW_BTH_DISABLE |
            BTH_CMU_SEL_FAST_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
#endif
    case HAL_CMU_FREQ_12M:
#ifdef LOW_SYS_FREQ
        enable = BTH_CMU_SEL_OSC_2_BTH_ENABLE | BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE |
            BTH_CMU_SEL_FAST_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
#endif
    case HAL_CMU_FREQ_15M:
    case HAL_CMU_FREQ_18M:
    case HAL_CMU_FREQ_21M:
    case HAL_CMU_FREQ_24M:
        if (freq == HAL_CMU_FREQ_15M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_FREQ_18M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_FREQ_21M) {
            sub_div = 2;
        }
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_OSC_2_BTH_DISABLE |
            BTH_CMU_SEL_FAST_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
    case HAL_CMU_FREQ_30M:
    case HAL_CMU_FREQ_36M:
    case HAL_CMU_FREQ_42M:
    case HAL_CMU_FREQ_48M:
        if (freq == HAL_CMU_FREQ_30M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_FREQ_36M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_FREQ_42M) {
            sub_div = 2;
        }
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE | BTH_CMU_SEL_FAST_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
    case HAL_CMU_FREQ_60M:
    case HAL_CMU_FREQ_72M:
    case HAL_CMU_FREQ_84M:
    case HAL_CMU_FREQ_96M:
        if (freq == HAL_CMU_FREQ_60M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_FREQ_72M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_FREQ_84M) {
            sub_div = 2;
        }
#ifdef OSC_26M_X4_AUD2BB
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_FAST_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_OSCX2_BTH_DISABLE |
            BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE |
            BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
#else
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_RSTN_DIV_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE | BTH_CMU_SEL_PLL_BTH_ENABLE;
        disable = BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
#ifdef AUD_PLL_DOUBLE
        div = 2;
#else
        div = 0;
#endif
        break;
#endif
    case HAL_CMU_FREQ_120M:
    case HAL_CMU_FREQ_144M:
    case HAL_CMU_FREQ_168M:
    case HAL_CMU_FREQ_192M:
#ifndef AUD_PLL_DOUBLE
    default:
#endif
        if (freq == HAL_CMU_FREQ_120M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_FREQ_144M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_FREQ_168M) {
            sub_div = 2;
        }
#ifdef RC_CLK_ENABLE
        if (rc_enabled) {
            enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_FAST_BTH_ENABLE |
                BTH_CMU_SEL_RCX8_BTH_ENABLE;
            disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_OSCX2_BTH_DISABLE |
                BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_PLL_BTH_DISABLE;
            break;
        }
#endif
#ifdef AUD_PLL_DOUBLE
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_RSTN_DIV_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE | BTH_CMU_SEL_PLL_BTH_ENABLE;
        disable = BTH_CMU_BYPASS_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        div = 0;
#else
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE | BTH_CMU_BYPASS_DIV_BTH_ENABLE | BTH_CMU_SEL_PLL_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
#endif
        break;
#ifdef AUD_PLL_DOUBLE
    case HAL_CMU_FREQ_240M:
    case HAL_CMU_FREQ_290M:
    case HAL_CMU_FREQ_340M:
    case HAL_CMU_FREQ_390M:
    default:
        if (freq == HAL_CMU_FREQ_240M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_FREQ_290M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_FREQ_340M) {
            sub_div = 2;
        }
        enable = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE | BTH_CMU_BYPASS_DIV_BTH_ENABLE | BTH_CMU_SEL_PLL_BTH_ENABLE;
        disable = BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
        break;
#endif
    };

#if 0
    uint8_t cur_sys_div = force_sys_div;
    if (cur_sys_div) {
        if (cur_sys_div == 1) {
            enable = (enable & ~BTH_CMU_RSTN_DIV_BTH_ENABLE) | BTH_CMU_BYPASS_DIV_BTH_ENABLE;
            disable = (disable & ~BTH_CMU_BYPASS_DIV_BTH_DISABLE) | BTH_CMU_RSTN_DIV_BTH_DISABLE;
        } else {
            div = cur_sys_div - 2;
            enable = (enable & ~BTH_CMU_BYPASS_DIV_BTH_ENABLE) | BTH_CMU_RSTN_DIV_BTH_ENABLE;
            disable = (disable & ~BTH_CMU_RSTN_DIV_BTH_DISABLE) | BTH_CMU_BYPASS_DIV_BTH_DISABLE;
        }
    }
#endif

    lock = int_lock();
    bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_SEL_SYS_GT, sub_div);
    if (div >= 0) {
        bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_CFG_DIV_BTH, div);
    }
    int_unlock(lock);

    if (enable & BTH_CMU_SEL_PLL_BTH_ENABLE) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_RSTN_DIV_BTH_ENABLE;
        if (enable & BTH_CMU_BYPASS_DIV_BTH_ENABLE) {
            bthcmu->SYS_CLK_ENABLE = BTH_CMU_BYPASS_DIV_BTH_ENABLE;
        } else {
            bthcmu->SYS_CLK_DISABLE = BTH_CMU_BYPASS_DIV_BTH_DISABLE;
        }
    }
    bthcmu->SYS_CLK_ENABLE = enable;
    if (enable & BTH_CMU_SEL_PLL_BTH_ENABLE) {
        bthcmu->SYS_CLK_DISABLE = disable;
    } else {
        bthcmu->SYS_CLK_DISABLE = disable & ~(BTH_CMU_RSTN_DIV_BTH_DISABLE | BTH_CMU_BYPASS_DIV_BTH_DISABLE);
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_BYPASS_DIV_BTH_DISABLE;
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_RSTN_DIV_BTH_DISABLE;
    }

    return 0;
}
#endif // !NO_CMU_INIT

enum HAL_CMU_FREQ_T BOOT_TEXT_SRAM_LOC hal_cmu_sys_get_freq(void)
{
    uint32_t sys_clk;
    uint32_t div;

    sys_clk = bthcmu->SYS_CLK_ENABLE;

    if (sys_clk & BTH_CMU_SEL_RCX8_BTH_ENABLE) {
        return HAL_CMU_FREQ_192M;
    } else if (sys_clk & BTH_CMU_SEL_PLL_BTH_ENABLE) {
        if (sys_clk & BTH_CMU_BYPASS_DIV_BTH_ENABLE) {
            return HAL_CMU_FREQ_192M;
        } else {
            div = GET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_CFG_DIV_BTH);
            if (div == 0) {
                return HAL_CMU_FREQ_96M;
            } else if (div == 1) {
                // (div == 1): 64M
                return HAL_CMU_FREQ_78M;
            } else {
                // (div == 2): 52M
                // (div == 3): 42M
                return HAL_CMU_FREQ_48M;
            }
        }
    } else if ((sys_clk & (BTH_CMU_SEL_FAST_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE)) ==
            (BTH_CMU_SEL_FAST_BTH_ENABLE)) {
        return HAL_CMU_FREQ_96M;
    } else if ((sys_clk & (BTH_CMU_SEL_FAST_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE)) ==
            (BTH_CMU_SEL_FAST_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE)) {
        return HAL_CMU_FREQ_48M;
    } else if (sys_clk & BTH_CMU_SEL_SLOW_BTH_ENABLE) {
        return HAL_CMU_FREQ_24M;
    } else {
        return HAL_CMU_FREQ_32K;
    }
}

int BOOT_TEXT_FLASH_LOC hal_cmu_sys_select_pll(enum HAL_CMU_PLL_T pll)
{
    // Default bth/codec pll is sys pll
    if (pll == HAL_CMU_PLL_BB) {
        aoncmu->AON_CLK &= ~(AON_CMU_SEL_PLLSYS_BTH | AON_CMU_SEL_PLLSYS_CODEC);
    }

    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_audio_select_pll(enum HAL_CMU_PLL_T pll)
{
    return 0;
}

int hal_cmu_get_pll_status(enum HAL_CMU_PLL_T pll)
{
    return !!(bthcmu->SYS_CLK_ENABLE & BTH_CMU_EN_PLL_ENABLE);
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
int TZ_hal_cmu_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

int TZ_hal_cmu_pll_disable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
int TZ_hal_cmu_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return hal_cmu_pll_enable(pll, user);
}

__attribute__((cmse_nonsecure_entry))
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
    uint32_t lock;
    uint32_t start;
    uint32_t timeout;

    if (pll >= HAL_CMU_PLL_QTY) {
        return 1;
    }
    if (user >= HAL_CMU_PLL_USER_QTY && user != HAL_CMU_PLL_USER_ALL) {
        return 2;
    }

    if (pll == sys_pll_sel) {
        pu_val = BTH_CMU_PU_PLL_ENABLE;
        en_val = BTH_CMU_EN_PLL_ENABLE;
    } else {
        return 3;
    }

    lock = int_lock();
#ifdef RC_CLK_ENABLE
    uint32_t k;

    for (k = 0; k < ARRAY_SIZE(pll_user_map); k++) {
        if (pll_user_map[k]) {
            break;
        }
    }
    if (k >= ARRAY_SIZE(pll_user_map)) {
        hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_BTH_PLL);
        if (rc_enabled) {
            hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
        }
    }
#endif
    if (pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
        bthcmu->SYS_CLK_ENABLE = pu_val;
        // Wait at least 10us for clock ready
        hal_sys_timer_delay_us(20);
        if (pll == HAL_CMU_PLL_BB) {
            aoncmu->TOP_CLK1_ENABLE = AON_CMU_PU_PLLBB_DIV_MCU_ENABLE;
        }
    }
    if (user < HAL_CMU_PLL_USER_QTY) {
        pll_user_map[pll] |= (1 << user);
    }
    int_unlock(lock);

    start = hal_sys_timer_get();
    timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
    do {
        if (bthcmu->SYS_CLK_ENABLE & en_val) {
            break;
        }
    } while ((hal_sys_timer_get() - start) < timeout);

    bthcmu->SYS_CLK_ENABLE = en_val;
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
    uint32_t lock;

    if (pll >= HAL_CMU_PLL_QTY) {
        return 1;
    }
    if (user >= HAL_CMU_PLL_USER_QTY && user != HAL_CMU_PLL_USER_ALL) {
        return 2;
    }

    if (pll == sys_pll_sel) {
        pu_val = BTH_CMU_PU_PLL_DISABLE;
        en_val = BTH_CMU_EN_PLL_DISABLE;
    } else {
        return 3;
    }

    lock = int_lock();
    if (user < HAL_CMU_PLL_USER_ALL) {
        pll_user_map[pll] &= ~(1 << user);
    }
    if (pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
        bthcmu->SYS_CLK_DISABLE = en_val;
        bthcmu->SYS_CLK_DISABLE = pu_val;
        if (pll == HAL_CMU_PLL_BB) {
            aoncmu->TOP_CLK1_DISABLE = AON_CMU_PU_PLLBB_DIV_MCU_DISABLE;
        }
    }
#ifdef RC_CLK_ENABLE
    uint32_t k;

    for (k = 0; k < ARRAY_SIZE(pll_user_map); k++) {
        if (pll_user_map[k]) {
            break;
        }
    }
    if (k >= ARRAY_SIZE(pll_user_map)) {
        hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_BTH_PLL);
    }
#endif
    int_unlock(lock);

    return 0;
#endif // !ARM_CMNS
}

void hal_cmu_low_freq_mode_enable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        low_freq = HAL_CMU_FREQ_192M;
    } else
#endif
    {
#ifdef OSC_26M_X4_AUD2BB
        low_freq = HAL_CMU_FREQ_96M;
#else
        low_freq = HAL_CMU_FREQ_48M;
#endif
    }

    if (old_freq > low_freq && new_freq <= low_freq) {
        pll = sys_pll_sel;
        hal_cmu_pll_disable(pll, HAL_CMU_PLL_USER_SYS);
    }
}

void hal_cmu_low_freq_mode_disable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
{
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (rc_enabled) {
        low_freq = HAL_CMU_FREQ_192M;
    } else
#endif
    {
#ifdef OSC_26M_X4_AUD2BB
        low_freq = HAL_CMU_FREQ_96M;
#else
        low_freq = HAL_CMU_FREQ_48M;
#endif
    }

    if (old_freq <= low_freq && new_freq > low_freq) {
        pll = sys_pll_sel;
        hal_cmu_pll_enable(pll, HAL_CMU_PLL_USER_SYS);
    }
}

void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{
#ifndef ARM_CMNS
    enum HAL_CMU_PLL_T sys;

    sys = sys_pll_sel;
    hal_cmu_sys_select_pll(sys);

#if !(defined(ULTRA_LOW_POWER) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(sys, HAL_CMU_PLL_USER_SYS);
#endif

#if defined(FLASH_HIGH_SPEED) || \
        (defined(FLASH_SRC_FREQ_MHZ) && (FLASH_SRC_FREQ_MHZ > 104)) || \
        !(defined(FLASH_LOW_SPEED) || defined(OSC_26M_X4_AUD2BB))
    enum HAL_CMU_PLL_T flash;

    flash = sys_pll_sel;
    hal_cmu_flash_all_select_pll(flash);
    hal_cmu_pll_enable(flash, HAL_CMU_PLL_USER_FLASH0);
#endif

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    hal_cmu_init_axi_pll_selection();
#endif
#endif // !ARM_CMNS
}

void hal_cmu_codec_set_fault_mask2(uint32_t msk0, uint32_t msk1)
{
    uint32_t lock;

    lock = int_lock();
    // If bit set 1, DAC will be muted when some faults occur
    bthcmu->PERIPH_CLK = SET_BITFIELD(bthcmu->PERIPH_CLK, BTH_CMU_MASK_OBS, msk0);
    int_unlock(lock);
}

void hal_cmu_i2s_clock_out_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_EN_CLK_I2S0_OUT;
    } else {
        val = BTH_CMU_EN_CLK_I2S1_OUT;
    }

    lock = int_lock();
    bthcmu->I2C_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_out_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_EN_CLK_I2S0_OUT;
    } else {
        val = BTH_CMU_EN_CLK_I2S1_OUT;
    }

    lock = int_lock();
    bthcmu->I2C_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_set_slave_mode(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_SEL_I2S0_CLKIN;
    } else {
        val = BTH_CMU_SEL_I2S1_CLKIN;
    }

    lock = int_lock();
    bthcmu->I2S_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_set_master_mode(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_SEL_I2S0_CLKIN;
    } else {
        val = BTH_CMU_SEL_I2S1_CLKIN;
    }

    lock = int_lock();
    bthcmu->I2S_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_EN_CLK_PLL_I2S0;
    } else {
        val = BTH_CMU_EN_CLK_PLL_I2S1;
    }

    lock = int_lock();
    bthcmu->I2S_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_clock_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_EN_CLK_PLL_I2S0;
    } else {
        val = BTH_CMU_EN_CLK_PLL_I2S1;
    }

    lock = int_lock();
    bthcmu->I2S_CLK &= ~val;
    int_unlock(lock);
}

void hal_cmu_i2s_resample_enable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_SEL_I2S0_OSC;
    } else {
        val = BTH_CMU_SEL_I2S1_OSC;
    }

    lock = int_lock();
    bthcmu->I2S_CLK |= val;
    int_unlock(lock);
}

void hal_cmu_i2s_resample_disable(enum HAL_I2S_ID_T id)
{
    uint32_t lock;
    uint32_t val;

    if (id == HAL_I2S_ID_0) {
        val = BTH_CMU_SEL_I2S0_OSC;
    } else {
        val = BTH_CMU_SEL_I2S1_OSC;
    }

    lock = int_lock();
    bthcmu->I2S_CLK &= ~val;
    int_unlock(lock);
}

int hal_cmu_i2s_set_div(enum HAL_I2S_ID_T id, uint32_t div)
{
    uint32_t lock;

    if (div < 2) {
        return 1;
    }

    div -= 2;
    if ((div & (BTH_CMU_CFG_DIV_I2S0_MASK >> BTH_CMU_CFG_DIV_I2S0_SHIFT)) != div) {
        return 2;
    }

    lock = int_lock();
    if (id == HAL_I2S_ID_0) {
        bthcmu->I2S_DIV = SET_BITFIELD(bthcmu->I2S_DIV, BTH_CMU_CFG_DIV_I2S0, div);
    } else {
        bthcmu->I2S_DIV = SET_BITFIELD(bthcmu->I2S_DIV, BTH_CMU_CFG_DIV_I2S1, div);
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
    if ((div & (BTH_CMU_CFG_DIV_MI2S0_MASK >> BTH_CMU_CFG_DIV_MI2S0_SHIFT)) != div) {
        return 2;
    }

    mask = BTH_CMU_CFG_DIV_MI2S0_MASK;
    val = BTH_CMU_CFG_DIV_MI2S0(div);

    if (id == HAL_I2S_ID_1) {
        mask <<= 16;
        val <<= 16;
    }

    lock = int_lock();
    bthcmu->I2S_MCLK = (bthcmu->I2S_MCLK & ~mask) | val;
    int_unlock(lock);

    return 0;
}

int hal_cmu_i2s_mclk_set_src(enum HAL_I2S_ID_T id, enum HAL_CMU_I2S_MCLK_SRC_T src)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t val;

    mask = BTH_CMU_SEL_MI2S0_OSC | BTH_CMU_SEL_MI2S0_OSCD2 | BTH_CMU_EN_CLK_PLL_MI2S0;
    if (src == HAL_CMU_I2S_MCLK_SRC_NONE) {
        val = 0;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_OSCD2) {
        val = BTH_CMU_SEL_MI2S0_OSCD2;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_OSC) {
        val = BTH_CMU_SEL_MI2S0_OSC;
    } else if (src == HAL_CMU_I2S_MCLK_SRC_PLL) {
        val = BTH_CMU_EN_CLK_PLL_MI2S0;
    } else {
        return 1;
    }

    if (id == HAL_I2S_ID_1) {
        mask <<= 16;
        val <<= 16;
    }

    lock = int_lock();
    bthcmu->I2S_MCLK = (bthcmu->I2S_MCLK & ~mask) | val;
    int_unlock(lock);

    return 0;
}

int hal_cmu_spdif_clock_enable(enum HAL_SPDIF_ID_T id)
{
    uint32_t lock;
    uint32_t mask;

    if (id >= HAL_SPDIF_ID_QTY) {
        return 1;
    }

    mask = BTH_CMU_EN_CLK_PLL_SPDIF0;

    lock = int_lock();
    bthcmu->SPDIF_CLK |= mask;
    int_unlock(lock);
    return 0;
}

int hal_cmu_spdif_clock_disable(enum HAL_SPDIF_ID_T id)
{
    uint32_t lock;
    uint32_t mask;

    if (id >= HAL_SPDIF_ID_QTY) {
        return 1;
    }

    mask = BTH_CMU_EN_CLK_PLL_SPDIF0;

    lock = int_lock();
    bthcmu->SPDIF_CLK &= ~mask;
    int_unlock(lock);

    return 0;
}

void hal_cmu_cp_beco_enable(void)
{
    bthcmu->QCLK_ENABLE = BTH_QCLK_BECO1;
    bthcmu->QRESET_CLR  = BTH_QRST_BECO1;
    aoncmu_reg_update_wait();
}

void hal_cmu_beco_enable(void)
{
    bthcmu->CPU_CFG &= ~(BTH_CMU_BECO_BYPASS_CMD_BUF_CORE0 | BTH_CMU_BECO_BYPASS_CMD_BUF_CORE1);

#ifdef CHIP_ROLE_CP
    hal_cmu_cp_beco_enable();
#else
    bthcmu->QCLK_ENABLE = BTH_QCLK_BECO0;
    bthcmu->QRESET_CLR  = BTH_QRST_BECO0;
    aoncmu_reg_update_wait();
#endif
}

void hal_cmu_cp_beco_disable(void)
{
    bthcmu->QRESET_CLR   = BTH_QRST_BECO1;
    bthcmu->QCLK_DISABLE = BTH_QCLK_BECO1;
}

void hal_cmu_beco_disable(void)
{
#ifdef CHIP_ROLE_CP
    hal_cmu_cp_beco_disable();
#else
    bthcmu->QRESET_SET   = BTH_QRST_BECO0;
    bthcmu->QCLK_DISABLE = BTH_QCLK_BECO0;
#endif
}

int hal_cmu_spdif_set_div(enum HAL_SPDIF_ID_T id, uint32_t div)
{
    uint32_t lock;

    if (id >= HAL_SPDIF_ID_QTY) {
        return 1;
    }

    if (div < 2) {
        return 2;
    }

    div -= 2;
    if ((div & (BTH_CMU_CFG_DIV_SPDIF0_MASK >> BTH_CMU_CFG_DIV_SPDIF0_SHIFT)) != div) {
        return 2;
    }

    lock = int_lock();
    bthcmu->SPDIF_CLK = SET_BITFIELD(bthcmu->SPDIF_CLK, BTH_CMU_CFG_DIV_SPDIF0, div);
    int_unlock(lock);
    return 0;
}

void hal_cmu_pcm_set_slave_mode(int clk_pol)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t cfg;

    mask = BTH_CMU_POL_CLK_PCM_IN;

    if (clk_pol) {
        cfg = BTH_CMU_POL_CLK_PCM_IN;
    } else {
        cfg = 0;
    }

    lock = int_lock();
    bthcmu->PERIPH_CLK = (bthcmu->PERIPH_CLK & ~mask) | cfg;
    int_unlock(lock);
}

void hal_cmu_pcm_set_master_mode(void)
{
}

void hal_cmu_pcm_clock_enable(void)
{
}

void hal_cmu_pcm_clock_disable(void)
{
}

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
void hal_cmu_sdmmc0_clock_enable(void)
{
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_SDIO, HAL_CMU_AXI_FREQ_48M);
    hal_cmu_sys_sdmmc0_clock_enable();
}

void hal_cmu_sdmmc0_clock_disable(void)
{
    hal_cmu_sys_sdmmc0_clock_disable();
    // Release axi freq
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_SDIO, HAL_CMU_AXI_FREQ_32K);
}

void hal_cmu_emmc_clock_enable(uint32_t freq)
{
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_EMMC, HAL_CMU_AXI_FREQ_48M);
    hal_cmu_sys_emmc_clock_enable(freq);
}

void hal_cmu_emmc_clock_disable(void)
{
    hal_cmu_sys_emmc_clock_disable();
    // Release axi freq
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_EMMC, HAL_CMU_AXI_FREQ_32K);
}

#ifdef CHIP_HAS_USB
void hal_cmu_usb_clock_enable(void)
{
    enum HAL_CMU_AXI_FREQ_T freq;

#ifdef USB_HIGH_SPEED
    freq = HAL_CMU_AXI_FREQ_96M;
#else
    freq = HAL_CMU_AXI_FREQ_48M;
#endif
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_USB, freq);

    hal_cmu_sys_usb_clock_enable();
}

void hal_cmu_usb_clock_disable(void)
{
    hal_cmu_sys_usb_clock_disable();
    // Release axi freq
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_USB, HAL_CMU_AXI_FREQ_32K);
}
#endif
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_apb_init_div(void)
{
    // Divider defaults to 2 (reg_val = div - 2)
    //bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_CFG_DIV_PCLK, 0);
}

int hal_cmu_periph_set_div(uint32_t div)
{
    uint32_t lock;
    int ret = 0;

    if (div == 0 || div > ((BTH_CMU_CFG_DIV_PER_MASK >> BTH_CMU_CFG_DIV_PER_SHIFT) + 2)) {
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_RSTN_DIV_PER_DISABLE;
        if (div > ((BTH_CMU_CFG_DIV_PER_MASK >> BTH_CMU_CFG_DIV_PER_SHIFT) + 2)) {
            ret = 1;
        }
    } else {
        lock = int_lock();
        if (div == 1) {
            bthcmu->SYS_CLK_ENABLE = BTH_CMU_BYPASS_DIV_PER_ENABLE;
        } else {
            bthcmu->SYS_CLK_DISABLE = BTH_CMU_BYPASS_DIV_PER_DISABLE;
            div -= 2;
            bthcmu->PERIPH_CLK = SET_BITFIELD(bthcmu->PERIPH_CLK, BTH_CMU_CFG_DIV_PER, div);
        }
        int_unlock(lock);
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_RSTN_DIV_PER_ENABLE;
    }

    return ret;
}

#define PERPH_SET_DIV_FUNC(f, F, r) \
int hal_cmu_ ##f## _set_div(uint32_t div) \
{ \
    uint32_t lock; \
    int ret = 0; \
    lock = int_lock(); \
    if (div < 2 || div > ((BTH_CMU_CFG_DIV_ ##F## _MASK >> BTH_CMU_CFG_DIV_ ##F## _SHIFT) + 2)) { \
        bthcmu->r &= ~(BTH_CMU_SEL_OSCX2_ ##F | BTH_CMU_SEL_OSCX4_ ##F | BTH_CMU_SEL_PLL_ ##F | BTH_CMU_EN_PLL_ ##F); \
        ret = 1; \
    } else { \
        div -= 2; \
        bthcmu->r = (bthcmu->r & ~(BTH_CMU_CFG_DIV_ ##F## _MASK)) | BTH_CMU_SEL_OSCX2_ ##F | BTH_CMU_SEL_OSCX4_ ##F | \
            BTH_CMU_SEL_PLL_ ##F | BTH_CMU_CFG_DIV_ ##F(div); \
        bthcmu->r |= BTH_CMU_EN_PLL_ ##F; \
    } \
    int_unlock(lock); \
    return ret; \
}

PERPH_SET_DIV_FUNC(uart0, UART0, UART_CLK);
PERPH_SET_DIV_FUNC(uart1, UART1, UART_CLK);
PERPH_SET_DIV_FUNC(uart2, UART2, UART_CLK);
PERPH_SET_DIV_FUNC(i3c, I3C, UART_CLK);
PERPH_SET_DIV_FUNC(sdmmc0, SDMMC, UART_CLK);
PERPH_SET_DIV_FUNC(i2c, I2C, I2C_CLK);
PERPH_SET_DIV_FUNC(spi, SPI0, I2C_CLK);
PERPH_SET_DIV_FUNC(slcd, SPI1, I2C_CLK);

#define PERPH_SET_FREQ_FUNC(f, F, r) \
int hal_cmu_ ##f## _set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) \
{ \
    uint32_t lock; \
    int ret = 0; \
    lock = int_lock(); \
    if (freq == HAL_CMU_PERIPH_FREQ_26M) { \
        bthcmu->r &= ~(BTH_CMU_SEL_OSCX2_ ##F | BTH_CMU_SEL_OSCX4_ ##F | BTH_CMU_SEL_PLL_ ##F | BTH_CMU_EN_PLL_ ##F); \
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) { \
        bthcmu->r = (bthcmu->r & ~(BTH_CMU_SEL_OSCX4_ ##F | BTH_CMU_SEL_PLL_ ##F | BTH_CMU_EN_PLL_ ##F)) | BTH_CMU_SEL_OSCX2_ ##F; \
    } else if (freq == HAL_CMU_PERIPH_FREQ_104M) { \
        bthcmu->r = (bthcmu->r & ~(BTH_CMU_SEL_PLL_ ##F | BTH_CMU_EN_PLL_ ##F)) | BTH_CMU_SEL_OSCX2_ ##F | BTH_CMU_SEL_OSCX4_ ##F; \
    } else { \
        ret = 1; \
    } \
    int_unlock(lock); \
    return ret; \
}

PERPH_SET_FREQ_FUNC(uart0, UART0, UART_CLK);
PERPH_SET_FREQ_FUNC(uart1, UART1, UART_CLK);
PERPH_SET_FREQ_FUNC(uart2, UART2, UART_CLK);
PERPH_SET_FREQ_FUNC(i3c, I3C, UART_CLK);
PERPH_SET_FREQ_FUNC(sdmmc0, SDMMC, UART_CLK);
PERPH_SET_FREQ_FUNC(i2c, I2C, I2C_CLK);
PERPH_SET_FREQ_FUNC(spi, SPI0, I2C_CLK);
PERPH_SET_FREQ_FUNC(slcd, SPI1, I2C_CLK);

int hal_cmu_ispi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq)
{
    uint32_t lock;
    int ret = 0;

    // NOTE: Assume BTH_CMU_SEL_OSCX4_SPI2 will never be set in REG_1C8

    lock = int_lock();
    if (freq == HAL_CMU_PERIPH_FREQ_26M) {
        bthcmu->PERIPH_CLK &= ~BTH_CMU_SEL_OSCX2_SPI2;
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) {
        bthcmu->PERIPH_CLK |= BTH_CMU_SEL_OSCX2_SPI2;
    } else {
        ret = 1;
    }
    int_unlock(lock);

    return ret;
}

int hal_cmu_pwm_set_freq(enum HAL_PWM_ID_T id, uint32_t freq)
{
    uint32_t lock;
    int clk_32k;
    uint32_t div;

    if (id >= HAL_PWM_ID_QTY) {
        return 1;
    }

    if (freq == 0) {
        clk_32k = 1;
        div = 0;
    } else {
        clk_32k = 0;
        div = hal_cmu_get_crystal_freq() / freq;
        if (div < 2) {
            return 1;
        }

        div -= 2;
        if ((div & (BTH_CMU_CFG_DIV_PWM0_MASK >> BTH_CMU_CFG_DIV_PWM0_SHIFT)) != div) {
            return 1;
        }
    }

    lock = int_lock();
    if (id == HAL_PWM_ID_0) {
        bthcmu->PWM01_CLK = (bthcmu->PWM01_CLK & ~(BTH_CMU_CFG_DIV_PWM0_MASK | BTH_CMU_SEL_OSC_PWM0 | BTH_CMU_EN_OSC_PWM0)) |
            BTH_CMU_CFG_DIV_PWM0(div) | (clk_32k ? 0 : (BTH_CMU_SEL_OSC_PWM0 | BTH_CMU_EN_OSC_PWM0));
    } else if (id == HAL_PWM_ID_1) {
        bthcmu->PWM01_CLK = (bthcmu->PWM01_CLK & ~(BTH_CMU_CFG_DIV_PWM1_MASK | BTH_CMU_SEL_OSC_PWM1 | BTH_CMU_EN_OSC_PWM1)) |
            BTH_CMU_CFG_DIV_PWM1(div) | (clk_32k ? 0 : (BTH_CMU_SEL_OSC_PWM1 | BTH_CMU_EN_OSC_PWM1));
    } else if (id == HAL_PWM_ID_2) {
        bthcmu->PWM23_CLK = (bthcmu->PWM23_CLK & ~(BTH_CMU_CFG_DIV_PWM2_MASK | BTH_CMU_SEL_OSC_PWM2 | BTH_CMU_EN_OSC_PWM2)) |
            BTH_CMU_CFG_DIV_PWM2(div) | (clk_32k ? 0 : (BTH_CMU_SEL_OSC_PWM2 | BTH_CMU_EN_OSC_PWM2));
    } else {
        bthcmu->PWM23_CLK = (bthcmu->PWM23_CLK & ~(BTH_CMU_CFG_DIV_PWM3_MASK | BTH_CMU_SEL_OSC_PWM3 | BTH_CMU_EN_OSC_PWM3)) |
            BTH_CMU_CFG_DIV_PWM3(div) | (clk_32k ? 0 : (BTH_CMU_SEL_OSC_PWM3 | BTH_CMU_EN_OSC_PWM3));
    }
    int_unlock(lock);
    return 0;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x2_enable(void)
{
    bool pu_on = true;

#ifdef RC_CLK_ENABLE
    if (rc_enabled) {
        pu_on = false;
    }
#endif
    if (pu_on) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSCX2_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_OSCX2_ENABLE;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    hal_cmu_axi_osc_x2_enable(pu_on);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x4_enable(void)
{
#ifdef ANA_26M_X4_ENABLE
    bool pu_on = true;

#ifdef RC_CLK_ENABLE
    if (rc_enabled) {
        pu_on = false;
    }
#endif
    if (pu_on) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSCX4_ENABLE;
        // x2 is derived from x4, and x2 has been enabled
    }
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_OSCX4_ENABLE;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    hal_cmu_axi_osc_x4_enable(pu_on);
#endif
#endif

#if defined(OSC_26M_X4_AUD2BB) && defined(BTH_AS_MAIN_MCU)
    aoncmu->CLK_SELECT &= ~AON_CMU_SEL_X4_DIG;
#endif
}

#if defined(RC_CLK_ENABLE)
void hal_cmu_acquire_x2_x4(void)
{
#ifndef ARM_CMNS
#ifdef ANA_26M_X4_ENABLE
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE;
#else
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSCX2_ENABLE;
#endif
#if defined(BTH_AS_MAIN_MCU)
    hal_cmu_axi_acquire_x2_x4();
#endif
    hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
#endif // !ARM_CMNS

    rc_enabled = false;
}

void hal_cmu_release_x2_x4(void)
{
#ifndef ARM_CMNS
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_OSCX2_DISABLE | BTH_CMU_PU_OSCX4_DISABLE;
#if defined(BTH_AS_MAIN_MCU)
    hal_cmu_axi_release_x2_x4();
#endif
#endif // !ARM_CMNS

    rc_enabled = true;
}
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_bth_periph_dma_cfg0_req_init(void)
{
    // AUDMA channel config
    bthcmu->ADMA_CH0_4_REQ =
        // codec
        BTH_CMU_ADMA_CH0_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_RX) | BTH_CMU_ADMA_CH1_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_TX) |
#ifdef CODEC_DSD
        // codec_dsd
        BTH_CMU_ADMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_DSD_RX) | BTH_CMU_ADMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_DSD_TX) |
#else
        // btpcm
        BTH_CMU_ADMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_PCM_RX) | BTH_CMU_ADMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_PCM_TX) |
#endif
        // codec2
        BTH_CMU_ADMA_CH4_REQ_IDX(BTH_CMU_DMA_REQ_SPI1_RX);
    bthcmu->ADMA_CH5_9_REQ =
        // codec2
        BTH_CMU_ADMA_CH5_REQ_IDX(BTH_CMU_DMA_REQ_SPI1_TX) |
        // uart0
        BTH_CMU_ADMA_CH6_REQ_IDX(BTH_CMU_DMA_REQ_UART0_RX) | BTH_CMU_ADMA_CH7_REQ_IDX(BTH_CMU_DMA_REQ_UART0_TX) |
        // uart1
        BTH_CMU_ADMA_CH8_REQ_IDX(BTH_CMU_DMA_REQ_UART1_RX) | BTH_CMU_ADMA_CH9_REQ_IDX(BTH_CMU_DMA_REQ_UART1_TX);
    bthcmu->ADMA_CH10_14_REQ =
        // codec3
        BTH_CMU_ADMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_I2C3_RX) |
        // codec3
        BTH_CMU_ADMA_CH11_REQ_IDX(BTH_CMU_DMA_REQ_I2C3_TX) |
        // btdump
        BTH_CMU_ADMA_CH12_REQ_IDX(BTH_CMU_DMA_REQ_BTDUMP) |
        // mc
        BTH_CMU_ADMA_CH13_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_MC) |
        // i2s0
        BTH_CMU_ADMA_CH14_REQ_IDX(BTH_CMU_DMA_REQ_I2S0_RX);
    bthcmu->GDMA_CH15_REQ =
        // i2s0
        SET_BITFIELD(bthcmu->GDMA_CH15_REQ, BTH_CMU_ADMA_CH15_REQ_IDX, BTH_CMU_DMA_REQ_I2S0_TX);

    // GPDMA channel config
    bthcmu->GDMA_CH0_4_REQ =
        // uart2
        BTH_CMU_GDMA_CH0_REQ_IDX(BTH_CMU_DMA_REQ_UART2_RX) | BTH_CMU_GDMA_CH1_REQ_IDX(BTH_CMU_DMA_REQ_UART2_TX) |
        // i2s1
        BTH_CMU_GDMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_I2S1_RX) | BTH_CMU_GDMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_I2S1_TX) |
        // spi0
        BTH_CMU_GDMA_CH4_REQ_IDX(BTH_CMU_DMA_REQ_SPI0_RX);
    bthcmu->GDMA_CH5_9_REQ =
        // spi0
        BTH_CMU_GDMA_CH5_REQ_IDX(BTH_CMU_DMA_REQ_SPI0_TX) |
        // spi1
        BTH_CMU_GDMA_CH6_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_RX2) | BTH_CMU_GDMA_CH7_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_TX2) |
        // i2c0
        BTH_CMU_GDMA_CH8_REQ_IDX(BTH_CMU_DMA_REQ_I2C0_RX) | BTH_CMU_GDMA_CH9_REQ_IDX(BTH_CMU_DMA_REQ_I2C0_TX);
    bthcmu->GDMA_CH10_14_REQ =
        // i2c1
        BTH_CMU_GDMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_I2C1_RX) | BTH_CMU_GDMA_CH11_REQ_IDX(BTH_CMU_DMA_REQ_I2C1_TX) |
        // i2c2
        BTH_CMU_GDMA_CH12_REQ_IDX(BTH_CMU_DMA_REQ_I2C2_RX) | BTH_CMU_GDMA_CH13_REQ_IDX(BTH_CMU_DMA_REQ_I2C2_TX) |
        // i2c3
        BTH_CMU_GDMA_CH14_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_RX3);
    bthcmu->GDMA_CH15_REQ =
        // i2c3
        SET_BITFIELD(bthcmu->GDMA_CH15_REQ, BTH_CMU_GDMA_CH15_REQ_IDX, BTH_CMU_DMA_REQ_CODEC_TX3);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_bth_periph_dma_cfg1_req_init(void)
{
    // DMA channel config
    bthcmu->ADMA_CH0_4_REQ =
        // codec
        BTH_CMU_GDMA_CH0_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_RX) | BTH_CMU_GDMA_CH1_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_TX) |
#ifdef CODEC_DSD
        // codec_dsd
        BTH_CMU_GDMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_DSD_RX) | BTH_CMU_GDMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_DSD_TX) |
#else
        // btpcm
        BTH_CMU_GDMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_PCM_RX) | BTH_CMU_GDMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_PCM_TX) |
#endif
        // codec2
        BTH_CMU_GDMA_CH4_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_RX2);
    bthcmu->ADMA_CH5_9_REQ =
        // null
        BTH_CMU_GDMA_CH5_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
        // uart0
        BTH_CMU_GDMA_CH6_REQ_IDX(BTH_CMU_DMA_REQ_UART0_RX) | BTH_CMU_GDMA_CH7_REQ_IDX(BTH_CMU_DMA_REQ_UART0_TX) |
        // uart1
        BTH_CMU_GDMA_CH8_REQ_IDX(BTH_CMU_DMA_REQ_UART1_RX) | BTH_CMU_GDMA_CH9_REQ_IDX(BTH_CMU_DMA_REQ_UART1_TX);
    bthcmu->ADMA_CH10_14_REQ =
#ifdef BTH_USE_SYS_PERIPH
        // sdmmc
        BTH_CMU_GDMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_SDMMC) |
#else
        BTH_CMU_GDMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
#endif
        // codec3
        BTH_CMU_GDMA_CH11_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_TX3) |
        // btdump
        BTH_CMU_GDMA_CH12_REQ_IDX(BTH_CMU_DMA_REQ_BTDUMP) |
        // mc
        BTH_CMU_GDMA_CH13_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_MC) |
        // fir
        BTH_CMU_GDMA_CH14_REQ_IDX(BTH_CMU_DMA_REQ_FIR_RX);
    bthcmu->GDMA_CH15_REQ =
        // fir
        SET_BITFIELD(bthcmu->GDMA_CH15_REQ, BTH_CMU_GDMA_CH15_REQ_IDX, BTH_CMU_DMA_REQ_FIR_TX);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_bth_periph_dma_cfg2_req_init(void)
{
    // DMA channel config
    bthcmu->ADMA_CH0_4_REQ =
        // null
        BTH_CMU_GDMA_CH0_REQ_IDX(BTH_CMU_DMA_REQ_NULL) | BTH_CMU_GDMA_CH1_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
        // btpcm
        BTH_CMU_GDMA_CH2_REQ_IDX(BTH_CMU_DMA_REQ_PCM_RX) | BTH_CMU_GDMA_CH3_REQ_IDX(BTH_CMU_DMA_REQ_PCM_TX) |
        // null
        BTH_CMU_GDMA_CH4_REQ_IDX(BTH_CMU_DMA_REQ_NULL);
    bthcmu->ADMA_CH5_9_REQ =
        // null
        BTH_CMU_GDMA_CH5_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
        // uart0
        BTH_CMU_GDMA_CH6_REQ_IDX(BTH_CMU_DMA_REQ_UART0_RX) | BTH_CMU_GDMA_CH7_REQ_IDX(BTH_CMU_DMA_REQ_UART0_TX) |
        // uart1
        BTH_CMU_GDMA_CH8_REQ_IDX(BTH_CMU_DMA_REQ_UART1_RX) | BTH_CMU_GDMA_CH9_REQ_IDX(BTH_CMU_DMA_REQ_UART1_TX);
    bthcmu->ADMA_CH10_14_REQ =
#ifdef BTH_USE_SYS_PERIPH
        // sdmmc
        BTH_CMU_GDMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_SDMMC) |
#else
        BTH_CMU_GDMA_CH10_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
#endif
        // codec3
        BTH_CMU_GDMA_CH11_REQ_IDX(BTH_CMU_DMA_REQ_CODEC_TX3) |
        // btdump
        BTH_CMU_GDMA_CH12_REQ_IDX(BTH_CMU_DMA_REQ_BTDUMP) |
        // null
        BTH_CMU_GDMA_CH13_REQ_IDX(BTH_CMU_DMA_REQ_NULL) |
        // fir
        BTH_CMU_GDMA_CH14_REQ_IDX(BTH_CMU_DMA_REQ_FIR_RX);
    bthcmu->GDMA_CH15_REQ =
        // fir
        SET_BITFIELD(bthcmu->GDMA_CH15_REQ, BTH_CMU_GDMA_CH15_REQ_IDX, BTH_CMU_DMA_REQ_FIR_TX);
}

__STATIC_FORCEINLINE void cmu_init_mpc_bypass(void)
{
    __DSB();
    // For RAM7/8
    ((struct PAGE_SPY_T *)BTH_SPY_SRAM7_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
    ((struct PAGE_SPY_T *)BTH_SPY_SRAM8_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
    // For flash access
    ((struct PAGE_SPY_T *)BTH_SPY_FLASH0_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
    ((struct PAGE_SPY_T *)BTH_SPY_FLASH0CP_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
    __DSB();
}

__STATIC_FORCEINLINE void wdt_nmi_irq_enable(void)
{
#if !defined(WDT_NMI_DISABLED) && !defined(ARM_CMSE)
    // Watchdog NMI setting
    uint32_t nmi;

#ifdef BTH_AS_MAIN_MCU
    nmi = BTH_WDT_NMI_AON_WDT;
#else
    nmi = BTH_WDT_NMI_BTH_WDT;
#endif
    bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_WDT_NMI_MASK, nmi);
#endif
}

__STATIC_FORCEINLINE void wdt_nmi_irq_disable(void)
{
#if !defined(WDT_NMI_DISABLED) && !defined(ARM_CMSE)
    bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_WDT_NMI_MASK, 0);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cmu_module_init_state(void)
{
    hal_psc_core_init_ram_ret_mask();

    // Select fast clock for all bth timers
    bthcmu->PERIPH_CLK |= BTH_CMU_SEL_TIMER_FAST_MASK;

#if !defined(ARM_CMNS)
    // Init DMA periph req
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
    hal_cmu_bth_periph_dma_cfg1_req_init();
#elif defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 2)
    hal_cmu_bth_periph_dma_cfg2_req_init();
#else
    hal_cmu_bth_periph_dma_cfg0_req_init();
#endif

#if !defined(ARM_CMSE) && !defined(ARM_CMNS)
    // For RAM7/8
    bthcmu->HCLK_MODE |= BTH_HCLK_GDMA | BTH_HCLK_ADMA;
#if 0 //ndef OTA_BOOT_IMAGE
    bthcmu->HCLK_ENABLE = BTH_HCLK_CACHE1;
    bthcmu->HRESET_CLR = BTH_HRST_CACHE1;
    bthcmu->PCLK_ENABLE = BTH_PCLK_TZC;
    bthcmu->PRESET_CLR = BTH_PRST_TZC;
#endif
    cmu_init_mpc_bypass();
#endif

    // Disable X2/X4/PLL
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_EN_OSCX2_DISABLE | BTH_CMU_PU_OSCX2_DISABLE |
                              BTH_CMU_EN_OSCX4_DISABLE | BTH_CMU_PU_OSCX4_DISABLE |
                              BTH_CMU_EN_PLL_DISABLE | BTH_CMU_PU_PLL_DISABLE;

#ifndef OTA_BOOT_IMAGE
    bthcmu->ORESET_SET = BTH_ORST_TIMER0 | BTH_ORST_TIMER1 | BTH_ORST_TIMER2 | BTH_ORST_TIMER3 |
        BTH_ORST_I2C0 | BTH_ORST_I2C1 | BTH_ORST_I2C2 | BTH_ORST_I2C3 |
        BTH_ORST_UART0 | BTH_ORST_UART1 | BTH_ORST_I2C4 |
        BTH_ORST_PCM | BTH_ORST_I2S0 | BTH_ORST_SPI0 | BTH_ORST_SPI1 |
        BTH_ORST_UART2 | BTH_ORST_PWM0 | BTH_ORST_PWM1 | BTH_ORST_PWM2 |
        BTH_ORST_PWM3 | BTH_ORST_WDT1 | BTH_ORST_I2S1 | BTH_ORST_SPDIF0 |
        BTH_ORST_CAL32K | BTH_ORST_CAL26M | BTH_ORST_I3C0 | BTH_ORST_WF_TSF |
        BTH_ORST_SDMMC |
#if !(defined(BTH_AS_MAIN_MCU) || defined(SUBSYS_FLASH_BOOT))
        BTH_ORST_FLASH1 |
#endif
#ifndef SUBSYS_WDT_ENABLE
        BTH_ORST_WDT |
#endif
#ifdef NO_ISPI
        BTH_ORST_SPI_ITN |
#endif
        0;
    bthcmu->PRESET_SET = BTH_PRST_TIMER0 | BTH_PRST_TIMER1 | BTH_PRST_TIMER2 | BTH_PRST_TIMER3 |
        BTH_PRST_I2C0 | BTH_PRST_I2C1 | BTH_PRST_I2C2| BTH_PRST_I2C3 |
        BTH_PRST_UART0 | BTH_PRST_UART1 | BTH_PRST_I2C4 |
        BTH_PRST_PCM | BTH_PRST_I2S0 | BTH_PRST_SPI0 | BTH_PRST_SPI1 |
        BTH_PRST_RSV0 | BTH_PRST_RSV1 | BTH_PRST_RSV2 |
        BTH_PRST_UART2 | BTH_PRST_PWM0 | BTH_PRST_LM0 | BTH_PRST_WDT1 |
        BTH_PRST_I2S1 | BTH_PRST_SPDIF0 |
        BTH_PRST_TZC |
#ifndef SUBSYS_WDT_ENABLE
        BTH_PRST_WDT |
#endif
#ifdef NO_ISPI
        BTH_PRST_SPI_ITN |
#endif
        0;
    bthcmu->QRESET_SET = BTH_QRST_BECO0 | BTH_QRST_BECO1 | BTH_QRST_WF_TSF |
        BTH_QRST_SDMMC | BTH_QRST_DUMP_CPU;
    bthcmu->HRESET_SET = BTH_HRST_CORE1 | BTH_HRST_CACHE1 |
        BTH_HRST_BT_TPORT | BTH_HRST_BT_DUMP |
        BTH_HRST_CODEC | BTH_HRST_SEN_ENG0 | BTH_HRST_SEN_ENG1 |
        BTH_HRST_SEN_ENG2 | BTH_HRST_SEN_ENG3 | BTH_HRST_SPI_SLV |
        BTH_HRST_CORDIC | BTH_HRST_I3C0 |
#if !(defined(BTH_AS_MAIN_MCU) || defined(SUBSYS_FLASH_BOOT))
        BTH_HRST_CACHE0 |
#ifdef ALT_BOOT_FLASH
        BTH_HRST_FLASH0 |
#else
        BTH_HRST_FLASH1 |
#endif
#endif
        0;

    bthcmu->OCLK_DISABLE = ~bthcmu->ORESET_SET;
    bthcmu->PCLK_DISABLE = ~bthcmu->PRESET_SET;
    bthcmu->QCLK_DISABLE = ~bthcmu->QRESET_SET;
    bthcmu->HCLK_DISABLE = ~bthcmu->HRESET_SET;

    bthcmu->CPU_CFG &= ~(BTH_CMU_MANUAL_EN_AON2BTH | BTH_CMU_MANUAL_EN_BTH2AON);

    bthcmu->HCLK_MODE &= ~(BTH_HCLK_GDMA | BTH_HCLK_ADMA | BTH_HCLK_AHB0 |
        BTH_HCLK_AHB1 | BTH_HCLK_AH2H_BT | BTH_HCLK_AH2H_WF |
        BTH_HCLK_AH2H_WFDMA | BTH_HCLK_AH2H_SYS | BTH_HCLK_AH2H_AON);
    bthcmu->PCLK_MODE &= ~BTH_PCLK_CMU;

    //bthcmu->HCLK_MODE = 0;
    //bthcmu->PCLK_MODE = BTH_PCLK_UART0 | BTH_PCLK_UART1;
    //bthcmu->OCLK_MODE = 0;

    //Select osc for i2c by default
    bthcmu->I2C_CLK |= BTH_CMU_SEL_OSC_I2C;
#endif

    wdt_nmi_irq_enable();

#if !defined(BTH_AS_MAIN_MCU) && defined(RC_CLK_ENABLE) && \
        defined(RC_FAST_WAKEUP) && defined(SLEEP_RC_SLOW_CLK)
    // BTH sleep clock switches to rc slow clock
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_RC1M_BTH_ENABLE;
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    hal_cmu_set_wakeup_vector(SCB->VTOR);
    NVIC_SetResetHandler(hal_sleep_core_power_up);
#endif
#endif // !ARM_CMNS

#ifdef BTH_AS_MAIN_MCU
    hal_cmu_main_module_init();
#endif

    sleep_req_slot->bthc1 = 0;
    sleep_status_slot->bthc1 = 0;
}

SRAM_TEXT_LOC
void hal_cmu_bthc1_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    bthcmu->CPU_IDLE_GATE |= BTH_CMU_CORE1_IDLE_GATE_EN | BTH_CMU_CORE1_IDLE_FLAG |
        BTH_CMU_CORE1_DEEPSLEEP_EN;
    iomux_unlock(lock);
    bthcmu->CP2MCU_IRQ_SET = BTH_CMU_CORE1TO0_DATA2_IND_SET;
}

static void hal_cmu_bthc1_sleep_signal_clear(void)
{
    bthcmu->CP2MCU_IRQ_CLR = BTH_CMU_CORE1TO0_DATA2_IND_CLR;
}

__STATIC_FORCEINLINE int hal_cmu_bthc1_sleep_signal_get(void)
{
    return !!(bthcmu->CP2MCU_IRQ_SET & BTH_CMU_CORE1TO0_DATA2_IND_SET);
}

static int hal_cmu_bthc1_in_sleep(void)
{
    return !!(bthcmu->CPU_IDLE_GATE & BTH_CMU_CORE1_IDLE_GATE);
}

static void hal_cmu_bthc1_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();
    bthcmu->CPU_IDLE_GATE &= ~(BTH_CMU_CORE1_IDLE_GATE_EN | BTH_CMU_CORE1_IDLE_FLAG |
        BTH_CMU_CORE1_DEEPSLEEP_EN);
    iomux_unlock(lock);
}

__STATIC_FORCEINLINE void hal_cmu_bthc1_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->bthc1 = mode | BTH_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->bthc1 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_bthc1_sleep_req_clear(void)
{
    sleep_req_slot->bthc1 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_bthc1_sleep_req_get(void)
{
    return sleep_req_slot->bthc1;
}

uint32_t hal_cmu_bthc1_sleep_status_get(void)
{
    return sleep_status_slot->bthc1;
}

static void bthc1_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->bthc1;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_bthc1_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & BTH_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~BTH_CORE_SLEEP_VALID_FLAG;

    hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_CP);

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_bthc1_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_bthc1_wakeup_irq_deregister();
    hal_cmu_bthc1_sleep_irq_register();
    hal_cmu_bthc1_wakeup_allow();

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        uint32_t val;

        val = BTH_HCLK_CORE1;
#ifdef BTHC1_FLASH_BOOT
        val |= BTH_HCLK_CACHE1;
#endif
        lock = int_lock();
        bthcmu->HCLK_MODE |= val;
        int_unlock(lock);
        bthcmu->HCLK_ENABLE = val;
        bthcmu->HRESET_CLR = val;
        lock = int_lock();
        bthcmu->HCLK_MODE &= ~val;
        int_unlock(lock);
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTHCPU1_CLR;
#ifdef BTHC1_FLASH_BOOT
    } else {
        // Cache1 clock does NOT have auto mode
        bthcmu->HCLK_ENABLE = BTH_HCLK_CACHE1;
#endif
    }
}

static void bthc1_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_BTHCPU1_CLR) == 0) {
        hal_cmu_bthc1_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_bthc1_sleep_signal_get()) {
        return;
    }
    hal_cmu_bthc1_sleep_signal_clear();

    if (!hal_cmu_bthc1_in_sleep()) {
        return;
    }

    req = sleep_req_slot->bthc1;
    ASSERT((req & BTH_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~BTH_CORE_SLEEP_VALID_FLAG;

    hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_CP);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_bthc1_ram_pd_sleep();
    } else {
        hal_psc_bthc1_ram_ret_sleep();
    }
    iomux_unlock(lock);

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        uint32_t val;

        val = BTH_HCLK_CORE1;
#ifdef BTHC1_FLASH_BOOT
        val |= BTH_HCLK_CACHE1;
#endif
        bthcmu->HCLK_DISABLE = val;
        // Change clock mode to manual after disabling it (to avoid CPU running if there is an IRQ)
        lock = int_lock();
        bthcmu->HCLK_MODE |= val;
        int_unlock(lock);
        // Reset at last to avoid auto clock enabled when CPU gets out of idle state during reset
        // Async reset can be set after clock is disabled
        bthcmu->HRESET_SET = val;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BTHCPU1_SET;
#ifdef BTHC1_FLASH_BOOT
    } else {
        // Cache1 clock does NOT have auto mode
        bthcmu->HCLK_DISABLE = BTH_HCLK_CACHE1;
#endif
    }
#endif

    hal_cmu_bthc1_sleep_irq_deregister();
    hal_cmu_bthc1_wakeup_irq_register();
}

static void hal_cmu_bthc1_sleep_irq_register(void)
{
    IRQn_Type irq = CP2MCU_DATA2_IRQn;

    NVIC_SetVector(irq, (uint32_t)bthc1_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_bthc1_sleep_irq_deregister(void)
{
    IRQn_Type irq = CP2MCU_DATA2_IRQn;

    NVIC_DisableIRQ(irq);
}

static void hal_cmu_bthc1_wakeup_irq_register(void)
{
    IRQn_Type irq = BTHC1_IRQn;

    NVIC_SetVector(irq, (uint32_t)bthc1_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_bthc1_wakeup_irq_deregister(void)
{
    IRQn_Type irq = BTHC1_IRQn;

    NVIC_DisableIRQ(irq);
}

void hal_cmu_bthc1_sleep_register(void)
{
    hal_cmu_bthc1_sleep_signal_clear();
    hal_cmu_bthc1_sleep_irq_register();
    hal_cmu_bthc1_wakeup_irq_deregister();
    hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_CP);
}

void hal_cmu_bthc1_sleep_deregister(void)
{
    hal_cmu_bthc1_sleep_irq_deregister();
    hal_cmu_bthc1_wakeup_irq_deregister();
    hal_cmu_bthc1_sleep_req_clear();
    hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_CP);
}

void hal_cmu_cp_subsys_enable(uint32_t sp)
{
    hal_psc_bth_c1_enable();
    hal_cmu_bthc1_sleep_register();
}

void hal_cmu_cp_start_cpu(uint32_t sp, uint32_t entry)
{
    struct CORE_STARTUP_CFG_T * cp_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    aoncmu->BTHC1_VTOR = (aoncmu->BTHC1_VTOR & ~AON_CMU_VTOR_CORE1_BTH_MASK) |
        (cfg_addr & AON_CMU_VTOR_CORE1_BTH_MASK);
    cp_cfg = (struct CORE_STARTUP_CFG_T *)cfg_addr;

    cp_cfg->stack = sp;
    cp_cfg->reset_hdlr = entry | 1;
    __DMB();

    hal_cmu_clock_enable(HAL_CMU_MOD_H_CP);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_CP);
    hal_cmu_clock_set_mode(HAL_CMU_MOD_H_CP, HAL_CMU_CLK_AUTO);
#if 1 //def BTHC1_FLASH_BOOT
    // Workaround for bthc1 accessing flash
    hal_cmu_clock_enable(HAL_CMU_MOD_H_CACHE1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_CACHE1);
#if !defined(ARM_CMSE) && !defined(ARM_CMNS)
    // FLASH0CP SPY is reset along with CACHE1
    bthcmu->PCLK_ENABLE = BTH_PCLK_TZC;
    bthcmu->PRESET_CLR = BTH_PRST_TZC;
    __DMB();
    bthcmu->PRESET_CLR;
    bthcmu->PRESET_CLR;
    bthcmu->PRESET_CLR;
    bthcmu->PRESET_CLR;
    __DMB();
    ((struct PAGE_SPY_T *)BTH_SPY_FLASH0CP_BASE)->REG_000 |= PAGE_SPY_CFG_MPC_BYPASS;
    __DMB();
    bthcmu->PRESET_SET = BTH_PRST_TZC;
    bthcmu->PCLK_DISABLE = BTH_PCLK_TZC;
#endif
#endif

    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTHCPU1_CLR;
}

void hal_cmu_cp_subsys_disable(void)
{
    hal_cmu_cp_disable();
    hal_cmu_bthc1_sleep_deregister();
}

void hal_cmu_cp_enable(uint32_t sp, uint32_t entry)
{
    hal_psc_bth_c1_enable();
    cp_entry = entry;
    hal_cmu_cp_start_cpu(sp, (uint32_t)system_cp_reset_handler);
}

void hal_cmu_cp_disable(void)
{
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BTHCPU1_SET;

#if 1 //def BTHC1_FLASH_BOOT
    hal_cmu_reset_set(HAL_CMU_MOD_H_CACHE1);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_CACHE1);
#endif
    hal_cmu_reset_set(HAL_CMU_MOD_H_CP);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_CP);
    hal_cmu_clock_set_mode(HAL_CMU_MOD_H_CP, HAL_CMU_CLK_MANUAL);
    hal_psc_bth_c1_disable();

    // Clear IPC signals
    bthcmu->CP2MCU_IRQ_CLR = CMU_MCU2CP_DATA_DONE_CLR | CMU_CP2MCU_DATA_IND_CLR |
                          CMU_MCU2CP_DATA1_DONE_CLR | CMU_CP2MCU_DATA1_IND_CLR;
}

uint32_t hal_cmu_cp_get_entry_addr(void)
{
    return cp_entry;
}

#ifndef CHIP_ROLE_CP
static uint32_t hal_cmu_get_cp_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->bthc1;
    if (req & BTH_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~BTH_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}

#ifndef ARM_CMNS
static void hal_cmu_update_sleep_status(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint8_t status;

    if (sleep_req_slot->bthc1 & BTH_CORE_SLEEP_VALID_FLAG) {
        status = sleep_status_slot->bthc1 & ~BTH_CORE_SLEEP_VALID_FLAG;
        if (status < mode) {
            status = mode;
        }
        sleep_status_slot->bthc1 = status | BTH_CORE_SLEEP_VALID_FLAG;
    }
}
#endif
#endif // !CHIP_ROLE_CP

void hal_cmu_lpu_wait_26m_ready(void)
{
    while ((bthcmu->WAKEUP_CLK_CFG & (BTH_CMU_LPU_AUTO_SWITCH26 | BTH_CMU_LPU_STATUS_26M)) ==
            BTH_CMU_LPU_AUTO_SWITCH26);
}

int hal_cmu_lpu_busy(void)
{
    if ((bthcmu->WAKEUP_CLK_CFG & (BTH_CMU_LPU_AUTO_SWITCH26 | BTH_CMU_LPU_STATUS_26M)) ==
            BTH_CMU_LPU_STATUS_26M) {
        return 1;
    }
    if ((bthcmu->WAKEUP_CLK_CFG & (BTH_CMU_LPU_AUTO_SWITCHPLL | BTH_CMU_LPU_STATUS_PLL)) ==
            BTH_CMU_LPU_STATUS_PLL) {
        return 1;
    }
    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_lpu_init(enum HAL_CMU_LPU_CLK_CFG_T cfg)
{
    uint32_t lpu_clk;
    uint32_t timer_26m;
    uint32_t timer_rc;

    timer_26m = LPU_TIMER_US(HAL_CMU_26M_READY_TIMEOUT_US);
    timer_rc = HAL_CMU_RC_READY_TIMEOUT_US ? LPU_TIMER_US(HAL_CMU_RC_READY_TIMEOUT_US) : 0;

    if (timer_26m == 0) {
        timer_26m = 1;
    }

    if (cfg >= HAL_CMU_LPU_CLK_QTY) {
        return 1;
    }
    if ((timer_26m & (AON_CMU_TIMER_WT24_MASK >> AON_CMU_TIMER_WT24_SHIFT)) != timer_26m) {
        return 2;
    }
    if ((timer_rc & (AON_CMU_TIMER_WTRC_MASK >> AON_CMU_TIMER_WTRC_SHIFT)) != timer_rc) {
        return 3;
    }
    if (hal_cmu_lpu_busy()) {
        return -1;
    }

    if (cfg == HAL_CMU_LPU_CLK_26M) {
        lpu_clk = BTH_CMU_LPU_AUTO_SWITCH26;
    } else if (cfg == HAL_CMU_LPU_CLK_PLL) {
        lpu_clk = BTH_CMU_LPU_AUTO_SWITCHPLL | BTH_CMU_LPU_AUTO_SWITCH26;
    } else {
        lpu_clk = 0;
    }
#ifdef LPU_CLK_X2_X4
    if (lpu_clk) {
        lpu_clk = BTH_CMU_LPU_AUTO_MID | BTH_CMU_LPU_AUTO_SWITCHPLL | BTH_CMU_LPU_AUTO_SWITCH26 |
            BTH_CMU_TIMER_WTPLL(LPU_TIMER_US(HAL_CMU_X4_LOCKED_TIMEOUT_US));
    }
#endif

    if (lpu_clk & BTH_CMU_LPU_AUTO_SWITCH26) {
        // Disable RAM wakeup early
        bthcmu->MCU_TIMER &= ~BTH_CMU_RAM_RETN_UP_EARLY;
        // MCU/ROM/RAM auto clock gating (which depends on RAM gating signal)
        bthcmu->HCLK_MODE &= ~LPU_HCLK_AUTO_GATE_MASK;
#ifdef BTH_AS_MAIN_MCU
        // AON_CMU enable auto switch 26M (AON_CMU must have selected 26M and disabled 52M/32K already)
        aoncmu->CLK_SELECT |= AON_CMU_LPU_AUTO_SWITCH26;
    } else {
        // AON_CMU disable auto switch 26M
        aoncmu->CLK_SELECT &= ~AON_CMU_LPU_AUTO_SWITCH26;
#endif
    }

#ifdef BTH_AS_MAIN_MCU
    aoncmu->CLK_SELECT |= AON_CMU_OSC_READY_BYPASS_SYNC |
        AON_CMU_OSC_READY_MODE_SYS | AON_CMU_EN_OSC_READY_MODE |
        AON_CMU_BYPASS_OSC_CNT_WF |
#ifdef SLOW_SYS_BYPASS
        AON_CMU_SEL_SLOW_SYS_BYPASS;
#else
        0;
#endif
    aoncmu->CLK_OUT |= AON_CMU_OSC_READY_MODE_BTH;
    if (timer_rc) {
        aoncmu->TIMER_RC_AON = SET_BITFIELD(aoncmu->TIMER_RC_AON, AON_CMU_TIMER_WTRC, timer_rc) |
            AON_CMU_DLY_EN_RC;
    } else {
        aoncmu->TIMER_RC_AON &= ~AON_CMU_DLY_EN_RC;
    }
    aoncmu->TIMER_OSC_AON = AON_CMU_TIMER_WT24_EN |
        SET_BITFIELD(aoncmu->TIMER_OSC_AON, AON_CMU_TIMER_WT24, timer_26m);
    aoncmu->TIMER_OSC_SYS = (aoncmu->TIMER_OSC_SYS & ~(AON_CMU_TIMER_WT24_SYS_MASK | AON_CMU_TIMER_WT24_BTH_MASK)) |
        AON_CMU_TIMER_WT24_SYS(timer_26m) | AON_CMU_TIMER_WT24_BTH(timer_26m);
#endif
    bthcmu->WAKEUP_CLK_CFG = lpu_clk;
    return 0;
}

#ifdef CHIP_ROLE_CP

static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_cp(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef CORE_SLEEP_POWER_DOWN
    uint32_t cpu_regs[50];
    bool pd = false;

    if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        pd = true;
        NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));
    }
#endif

    // Setup wakeup mask
    uint32_t wake_mask[4];
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
    wake_mask[3] = NVIC->ISER[3];
    bthcmu->BTHC1_WAKEUP_MASK0 = wake_mask[0];
    bthcmu->BTHC1_WAKEUP_MASK1 = wake_mask[1];
    bthcmu->BTHC1_WAKEUP_MASK2 = wake_mask[2];
    bthcmu->BTHC1_WAKEUP_MASK3 = wake_mask[3];

    hal_cmu_bthc1_sleep_req_set(mode);

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        hal_sleep_core_power_down(true);
    } else
#endif
    {
        hal_cmu_bthc1_sleep_signal_set();
        SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
        __DSB();
        __WFI();
    }

    // Wait until main cpu ack the sleep request
    while (hal_cmu_bthc1_sleep_signal_get()) {}

    hal_cmu_bthc1_sleep_req_clear();

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));
    }
#endif

    return 0;
}

#else // !CHIP_ROLE_CP

#ifdef CORE_SLEEP_POWER_DOWN
#ifndef ARM_CMNS
SRAM_TEXT_LOC
static void save_cmu_regs(struct SAVED_BTHCMU_REGS_T *sav)
{
    sav->HCLK_ENABLE            = bthcmu->HCLK_ENABLE;
    sav->PCLK_ENABLE            = bthcmu->PCLK_ENABLE;
    sav->OCLK_ENABLE            = bthcmu->OCLK_ENABLE;
    sav->HCLK_MODE              = bthcmu->HCLK_MODE;
    sav->PCLK_MODE              = bthcmu->PCLK_MODE;
    sav->OCLK_MODE              = bthcmu->OCLK_MODE;
    sav->REG_RAM_CFG0           = bthcmu->REG_RAM_CFG0;
    sav->HRESET_CLR             = bthcmu->HRESET_CLR;
    sav->PRESET_CLR             = bthcmu->PRESET_CLR;
    sav->ORESET_CLR             = bthcmu->ORESET_CLR;
    sav->I2S_MCLK               = bthcmu->I2S_MCLK;
    sav->BOOTMODE               = bthcmu->BOOTMODE;
    sav->MCU_TIMER              = bthcmu->MCU_TIMER;
    sav->SLEEP                  = bthcmu->SLEEP;
    sav->PERIPH_CLK             = bthcmu->PERIPH_CLK;
    sav->SYS_CLK_ENABLE         = bthcmu->SYS_CLK_ENABLE;
    sav->SYS_DIV                = bthcmu->SYS_DIV;
    sav->REG_RAM_CFG1           = bthcmu->REG_RAM_CFG1;
    sav->UART_CLK               = bthcmu->UART_CLK;
    sav->CPU_CFG                = bthcmu->CPU_CFG;
    sav->CPU_IDLE_GATE          = bthcmu->CPU_IDLE_GATE;
    sav->CORE_BECO              = bthcmu->CORE_BECO;
    sav->WAKEUP_CLK_CFG         = bthcmu->WAKEUP_CLK_CFG;
    sav->WFDMA_CFG              = bthcmu->WFDMA_CFG;
    sav->MCU2BT_INTMASK0        = bthcmu->MCU2BT_INTMASK0;
    sav->MCU2BT_INTMASK1        = bthcmu->MCU2BT_INTMASK1;
    sav->GDMA_CH0_4_REQ         = bthcmu->GDMA_CH0_4_REQ;
    sav->GDMA_CH5_9_REQ         = bthcmu->GDMA_CH5_9_REQ;
    sav->GDMA_CH10_14_REQ       = bthcmu->GDMA_CH10_14_REQ;
    sav->GDMA_CH15_REQ          = bthcmu->GDMA_CH15_REQ;
    sav->MISC                   = bthcmu->MISC;
    sav->MISC_0F8               = bthcmu->MISC_0F8;
    sav->REG_RAM_CFG2           = bthcmu->REG_RAM_CFG2;
    sav->TPORT_IRQ_LEN          = bthcmu->TPORT_IRQ_LEN;
    sav->TPORT_CUR_ADDR         = bthcmu->TPORT_CUR_ADDR;
    sav->TPORT_START            = bthcmu->TPORT_START;
    sav->TPORT_END              = bthcmu->TPORT_END;
    sav->TPORT_CTRL             = bthcmu->TPORT_CTRL;
    sav->BT_TOG_IRQ             = bthcmu->BT_TOG_IRQ;
    sav->ADMA_CH0_4_REQ         = bthcmu->ADMA_CH0_4_REQ;
    sav->ADMA_CH5_9_REQ         = bthcmu->ADMA_CH5_9_REQ;
    sav->ADMA_CH10_14_REQ       = bthcmu->ADMA_CH10_14_REQ;
    sav->BTH2WIFI_INTMASK0      = bthcmu->BTH2WIFI_INTMASK0;
    sav->BTH2WIFI_INTMASK1      = bthcmu->BTH2WIFI_INTMASK1;
    sav->MCU2BT_INTMASK2        = bthcmu->MCU2BT_INTMASK2;
    sav->MCU2BT_INTMASK3        = bthcmu->MCU2BT_INTMASK3;
    sav->BTH2WIFI_INTMASK2      = bthcmu->BTH2WIFI_INTMASK2;
    sav->BTH2WIFI_INTMASK3      = bthcmu->BTH2WIFI_INTMASK3;
    sav->BTH2SYS_INTMASK2       = bthcmu->BTH2SYS_INTMASK2;
    sav->BTH2SYS_INTMASK3       = bthcmu->BTH2SYS_INTMASK3;
    sav->BTHC0_WAKEUP_MASK0     = bthcmu->BTHC0_WAKEUP_MASK0;
    sav->BTHC0_WAKEUP_MASK1     = bthcmu->BTHC0_WAKEUP_MASK1;
    sav->BTHC0_WAKEUP_MASK2     = bthcmu->BTHC0_WAKEUP_MASK2;
    sav->BTHC0_WAKEUP_MASK3     = bthcmu->BTHC0_WAKEUP_MASK3;
    sav->BTHC1_WAKEUP_MASK0     = bthcmu->BTHC1_WAKEUP_MASK0;
    sav->BTHC1_WAKEUP_MASK1     = bthcmu->BTHC1_WAKEUP_MASK1;
    sav->BTHC1_WAKEUP_MASK2     = bthcmu->BTHC1_WAKEUP_MASK2;
    sav->BTHC1_WAKEUP_MASK3     = bthcmu->BTHC1_WAKEUP_MASK3;
    sav->I2C_CLK                = bthcmu->I2C_CLK;
    sav->I2S_CLK                = bthcmu->I2S_CLK;
    sav->PWM01_CLK              = bthcmu->PWM01_CLK;
    sav->PWM23_CLK              = bthcmu->PWM23_CLK;
    sav->QCLK_ENABLE            = bthcmu->QCLK_ENABLE;
    sav->QCLK_MODE              = bthcmu->QCLK_MODE;
    sav->QRESET_CLR             = bthcmu->QRESET_CLR;
    sav->OSC_EXT_TIMER          = bthcmu->OSC_EXT_TIMER;
    sav->RB_STATE               = bthcmu->RB_STATE;
    sav->RB_INTR                = bthcmu->RB_INTR;
    sav->RB_CALIB_TIMER         = bthcmu->RB_CALIB_TIMER;
    sav->SLEEP_TARGET           = bthcmu->SLEEP_TARGET;
    sav->RB_LP_TIMER32K         = bthcmu->RB_LP_TIMER32K;
    sav->I2S_DIV                = bthcmu->I2S_DIV;
    sav->SPDIF_CLK              = bthcmu->SPDIF_CLK;
    sav->TIMER_TRIG_SEL         = bthcmu->TIMER_TRIG_SEL;
    sav->SPI_SLV_CFG            = bthcmu->SPI_SLV_CFG;
    sav->PVT_CFG                = bthcmu->PVT_CFG;
    sav->PVT_COUNT              = bthcmu->PVT_COUNT;
}

SRAM_TEXT_LOC
static void restore_cmu_regs(const struct SAVED_BTHCMU_REGS_T *sav)
{
#if !defined(ARM_CMSE) && !defined(ARM_CMNS)
    cmu_init_mpc_bypass();
#endif

    bthcmu->HRESET_SET          = ~sav->HRESET_CLR;
    bthcmu->PRESET_SET          = ~sav->PRESET_CLR;
    bthcmu->ORESET_SET          = ~sav->ORESET_CLR;
    bthcmu->QRESET_SET          = ~sav->QRESET_CLR;
    bthcmu->HCLK_DISABLE        = ~sav->HCLK_ENABLE;
    bthcmu->PCLK_DISABLE        = ~sav->PCLK_ENABLE;
    bthcmu->OCLK_DISABLE        = ~sav->OCLK_ENABLE;
    bthcmu->QCLK_DISABLE        = ~sav->QCLK_ENABLE;
    bthcmu->SYS_CLK_DISABLE     = ~sav->SYS_CLK_ENABLE;

    bthcmu->HCLK_ENABLE         = sav->HCLK_ENABLE;
    bthcmu->PCLK_ENABLE         = sav->PCLK_ENABLE;
    bthcmu->OCLK_ENABLE         = sav->OCLK_ENABLE;
    bthcmu->HCLK_MODE           = sav->HCLK_MODE;
    bthcmu->PCLK_MODE           = sav->PCLK_MODE;
    bthcmu->OCLK_MODE           = sav->OCLK_MODE;
    bthcmu->REG_RAM_CFG0        = sav->REG_RAM_CFG0;
    bthcmu->HRESET_CLR          = sav->HRESET_CLR;
    bthcmu->PRESET_CLR          = sav->PRESET_CLR;
    bthcmu->ORESET_CLR          = sav->ORESET_CLR;
    bthcmu->I2S_MCLK            = sav->I2S_MCLK;
    bthcmu->BOOTMODE            = sav->BOOTMODE;
    bthcmu->MCU_TIMER           = sav->MCU_TIMER;
    bthcmu->SLEEP               = sav->SLEEP;
    bthcmu->PERIPH_CLK          = sav->PERIPH_CLK;
    bthcmu->SYS_CLK_ENABLE      = sav->SYS_CLK_ENABLE;
    bthcmu->SYS_DIV             = sav->SYS_DIV;
    bthcmu->REG_RAM_CFG1        = sav->REG_RAM_CFG1;
    bthcmu->UART_CLK            = sav->UART_CLK;
    bthcmu->CPU_CFG             = sav->CPU_CFG;
    bthcmu->CPU_IDLE_GATE       = sav->CPU_IDLE_GATE;
    bthcmu->CORE_BECO           = sav->CORE_BECO;
    bthcmu->WAKEUP_CLK_CFG      = sav->WAKEUP_CLK_CFG;
    bthcmu->WFDMA_CFG           = sav->WFDMA_CFG;
    bthcmu->MCU2BT_INTMASK0     = sav->MCU2BT_INTMASK0;
    bthcmu->MCU2BT_INTMASK1     = sav->MCU2BT_INTMASK1;
    bthcmu->GDMA_CH0_4_REQ      = sav->GDMA_CH0_4_REQ;
    bthcmu->GDMA_CH5_9_REQ      = sav->GDMA_CH5_9_REQ;
    bthcmu->GDMA_CH10_14_REQ    = sav->GDMA_CH10_14_REQ;
    bthcmu->GDMA_CH15_REQ       = sav->GDMA_CH15_REQ;
    bthcmu->MISC                = sav->MISC;
    bthcmu->MISC_0F8            = sav->MISC_0F8;
    bthcmu->REG_RAM_CFG2        = sav->REG_RAM_CFG2;
    bthcmu->TPORT_IRQ_LEN       = sav->TPORT_IRQ_LEN;
    bthcmu->TPORT_CUR_ADDR      = sav->TPORT_CUR_ADDR;
    bthcmu->TPORT_START         = sav->TPORT_START;
    bthcmu->TPORT_END           = sav->TPORT_END;
    bthcmu->TPORT_CTRL          = sav->TPORT_CTRL;
    bthcmu->BT_TOG_IRQ          = sav->BT_TOG_IRQ;
    bthcmu->ADMA_CH0_4_REQ      = sav->ADMA_CH0_4_REQ;
    bthcmu->ADMA_CH5_9_REQ      = sav->ADMA_CH5_9_REQ;
    bthcmu->ADMA_CH10_14_REQ    = sav->ADMA_CH10_14_REQ;
    bthcmu->BTH2WIFI_INTMASK0   = sav->BTH2WIFI_INTMASK0;
    bthcmu->BTH2WIFI_INTMASK1   = sav->BTH2WIFI_INTMASK1;
    bthcmu->MCU2BT_INTMASK2     = sav->MCU2BT_INTMASK2;
    bthcmu->MCU2BT_INTMASK3     = sav->MCU2BT_INTMASK3;
    bthcmu->BTH2WIFI_INTMASK2   = sav->BTH2WIFI_INTMASK2;
    bthcmu->BTH2WIFI_INTMASK3   = sav->BTH2WIFI_INTMASK3;
    bthcmu->BTH2SYS_INTMASK2    = sav->BTH2SYS_INTMASK2;
    bthcmu->BTH2SYS_INTMASK3    = sav->BTH2SYS_INTMASK3;
    bthcmu->BTHC0_WAKEUP_MASK0  = sav->BTHC0_WAKEUP_MASK0;
    bthcmu->BTHC0_WAKEUP_MASK1  = sav->BTHC0_WAKEUP_MASK1;
    bthcmu->BTHC0_WAKEUP_MASK2  = sav->BTHC0_WAKEUP_MASK2;
    bthcmu->BTHC0_WAKEUP_MASK3  = sav->BTHC0_WAKEUP_MASK3;
    bthcmu->BTHC1_WAKEUP_MASK0  = sav->BTHC1_WAKEUP_MASK0;
    bthcmu->BTHC1_WAKEUP_MASK1  = sav->BTHC1_WAKEUP_MASK1;
    bthcmu->BTHC1_WAKEUP_MASK2  = sav->BTHC1_WAKEUP_MASK2;
    bthcmu->BTHC1_WAKEUP_MASK3  = sav->BTHC1_WAKEUP_MASK3;
    bthcmu->I2C_CLK             = sav->I2C_CLK;
    bthcmu->I2S_CLK             = sav->I2S_CLK;
    bthcmu->PWM01_CLK           = sav->PWM01_CLK;
    bthcmu->PWM23_CLK           = sav->PWM23_CLK;
    bthcmu->QCLK_ENABLE         = sav->QCLK_ENABLE;
    bthcmu->QCLK_MODE           = sav->QCLK_MODE;
    bthcmu->QRESET_CLR          = sav->QRESET_CLR;
    bthcmu->OSC_EXT_TIMER       = sav->OSC_EXT_TIMER;
    bthcmu->RB_STATE            = sav->RB_STATE;
    bthcmu->RB_INTR             = sav->RB_INTR;
    bthcmu->RB_CALIB_TIMER      = sav->RB_CALIB_TIMER;
    bthcmu->SLEEP_TARGET        = sav->SLEEP_TARGET;
    bthcmu->RB_LP_TIMER32K      = sav->RB_LP_TIMER32K;
    bthcmu->I2S_DIV             = sav->I2S_DIV;
    bthcmu->SPDIF_CLK           = sav->SPDIF_CLK;
    bthcmu->TIMER_TRIG_SEL      = sav->TIMER_TRIG_SEL;
    bthcmu->SPI_SLV_CFG         = sav->SPI_SLV_CFG;
    bthcmu->PVT_CFG             = sav->PVT_CFG;
    bthcmu->PVT_COUNT           = sav->PVT_COUNT;
}
#endif // !ARM_CMNS

POSSIBLY_UNUSED
static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_pd(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifndef ARM_CMNS
    uint32_t start;
    uint32_t timeout;
    uint32_t saved_hclk;
    uint32_t saved_oclk;
    uint32_t saved_clk_cfg;
    struct SAVED_BTHCMU_REGS_T cmu_regs;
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
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    struct SAVED_CMU_REGS_T sys_cmu_regs;

    save_sys_cmu_regs(&sys_cmu_regs);
    hal_psc_sys_disable(HAL_PSC_SYS_USER_PERIPH);
#endif

    save_cmu_regs(&cmu_regs);

    saved_hclk = cmu_regs.HCLK_ENABLE;
    saved_oclk = cmu_regs.OCLK_ENABLE;
    saved_clk_cfg = cmu_regs.SYS_CLK_ENABLE;

#ifdef BTH_AS_MAIN_MCU
    uint32_t saved_top_clk;

    saved_top_clk = aoncmu->TOP_CLK_ENABLE;
#endif

    // Reset sub div
    bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_SEL_SYS_GT, 3);

    // Disable memory/flash clock
    bthcmu->OCLK_DISABLE = BTH_OCLK_FLASH1;
    bthcmu->HCLK_DISABLE = BTH_HCLK_FLASH0 | BTH_HCLK_FLASH1;

#ifdef BTH_AS_MAIN_MCU
    // Shutdown PLLs
    if (saved_top_clk & AON_CMU_PU_PLLSYS_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLSYS_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLSYS_DISABLE;
    }
#ifndef BTC_USE_BBPLL
    if (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLBB_DISABLE;
    }
#endif
#endif

    // Switch system freq to 26M
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_OSC_2_BTH_DISABLE | BTH_CMU_SEL_FAST_BTH_DISABLE |
        BTH_CMU_SEL_PLL_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_BYPASS_DIV_BTH_DISABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_RSTN_DIV_BTH_DISABLE;
    __DSB();
    // Shutdown system PLL
    if (saved_clk_cfg & BTH_CMU_PU_PLL_ENABLE) {
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_EN_PLL_DISABLE;
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_PLL_DISABLE;
    }
#ifdef RC_CLK_ENABLE
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_OSC_AON_DISABLE;
#endif
#endif // !ARM_CMNS

    hal_sleep_core_power_down(false);

    NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));

#ifndef ARM_CMNS
    while ((bthcmu->WAKEUP_CLK_CFG & BTH_CMU_LPU_STATUS_26M) == 0);

    // Switch system freq to 26M
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_SLOW_BTH_ENABLE |
        (saved_clk_cfg & (BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE));
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_OSC_2_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
    // System freq is 26M now and will be restored later

    hal_sys_timer_wakeup();

#ifdef RC_CLK_ENABLE
    if (rc_enabled && (saved_clk_cfg & BTH_CMU_PU_OSC_AON_ENABLE)) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSC_AON_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
    }
#endif

    if (saved_clk_cfg & BTH_CMU_PU_PLL_ENABLE) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_PLL_ENABLE;
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_PLL_ENABLE;
    } else if (saved_clk_cfg & (BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE)) {
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }

    // Disable memory/flash clock
    bthcmu->OCLK_DISABLE = BTH_OCLK_FLASH1;
    bthcmu->HCLK_DISABLE = BTH_HCLK_FLASH0 | BTH_HCLK_FLASH1;

#ifdef BTH_AS_MAIN_MCU
    // Restore PLLs
    if (saved_top_clk & (AON_CMU_PU_PLLBB_ENABLE | AON_CMU_PU_PLLSYS_ENABLE)) {
        bool wait_pll_locked;

        wait_pll_locked = false;
        if (saved_top_clk & AON_CMU_PU_PLLSYS_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLSYS_ENABLE;
            wait_pll_locked = true;
        }
#ifndef BTC_USE_BBPLL
        if (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE;
            wait_pll_locked = true;
        }
#endif
        if (wait_pll_locked) {
            start = hal_sys_timer_get();
            timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
            while ((hal_sys_timer_get() - start) < timeout);
        }
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE;
        }
#ifndef BTC_USE_BBPLL
        if (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLBB_ENABLE) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        }
#endif
    }
#endif

    // Restore system freq
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (BTH_CMU_RSTN_DIV_FLS0_ENABLE | BTH_CMU_RSTN_DIV_BTH_ENABLE);
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (BTH_CMU_BYPASS_DIV_FLS0_ENABLE | BTH_CMU_BYPASS_DIV_BTH_ENABLE);
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg;
    bthcmu->SYS_CLK_DISABLE = ~saved_clk_cfg;

    if (saved_hclk & (BTH_HCLK_FLASH0 | BTH_HCLK_FLASH1)) {
        // Enable memory/flash clock
        bthcmu->HCLK_ENABLE = saved_hclk;
        bthcmu->OCLK_ENABLE = saved_oclk;
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    restore_cmu_regs(&cmu_regs);

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    hal_psc_sys_enable(HAL_PSC_SYS_USER_PERIPH);

    // TODO: If LPU uses RC clock (not 32K), the delay can be reduced
    hal_sys_timer_delay_us(100);
    restore_sys_cmu_regs(&sys_cmu_regs);
#endif

    hal_psc_core_ram_pd_wakeup();

    hal_cmu_update_sleep_status(mode);
#endif // !ARM_CMNS

    // TODO:
    // 1) Register pm notif handler for all hardware modules, e.g., sdmmc
    // 2) Recover system timer in rt_suspend() and rt_resume()
    // 3) Dynamically select 32K sleep or power down sleep

    return 0;
}
#endif

static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_normal(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    const uint32_t cpu_reg_cnt =
#ifdef ARM_CMSE
        70;
#else
        50;
#endif
    uint32_t cpu_regs[cpu_reg_cnt];
#endif

#ifndef ARM_CMNS
    uint32_t start;
    uint32_t timeout;
    uint32_t saved_hclk;
    uint32_t saved_oclk;
    uint32_t wakeup_cfg;
    uint32_t saved_clk_cfg;
    uint32_t saved_sys_div;
    uint32_t wake_mask[4];

    hal_psc_core_ram_ret_sleep();

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    uint32_t sys_saved_hclk;
    uint32_t sys_saved_oclk;
    uint32_t sys_saved_clk_cfg;
    uint32_t sys_saved_uart_clk;
    uint32_t sys_wakeup_cfg;
    uint32_t sys_sleep_time;

    sys_saved_hclk = cmu->HCLK_ENABLE;
    sys_saved_oclk = cmu->OCLK_ENABLE;
    sys_saved_clk_cfg = cmu->SYS_CLK_ENABLE;
    sys_saved_uart_clk = cmu->UART_CLK;

    // Reset sub div
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, 3);

    uint32_t saved_axi_manual_clk = cmu->AXI_MANUAL_CLK;
    cmu->AXI_MANUAL_CLK = 0;

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH;

    // Setup wakeup mask (BTH_IRQn only)
#ifdef ARM_CMSE
    wake_mask[0] = NVIC->ISER[0] | NVIC_NS->ISER[0];
    wake_mask[1] = NVIC->ISER[1] | NVIC_NS->ISER[1];
    wake_mask[2] = NVIC->ISER[2] | NVIC_NS->ISER[2];
    wake_mask[3] = NVIC->ISER[3] | NVIC_NS->ISER[3];
#else
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
    wake_mask[3] = NVIC->ISER[3];
#endif
    bthcmu->BTH2SYS_INTMASK0 = wake_mask[0];
    bthcmu->BTH2SYS_INTMASK1 = wake_mask[1] | (1 << (CP2MCU_DATA3_IRQn - 32));
    bthcmu->BTH2SYS_INTMASK2 = wake_mask[2];
    bthcmu->BTH2SYS_INTMASK3 = wake_mask[3];

    uint32_t sys_wake_mask[4];
    sys_wake_mask[0] = (1 << 4);
    sys_wake_mask[1] = 0;
    sys_wake_mask[2] = 0;
    sys_wake_mask[3] = 0;
    if (wake_mask[2] & (1 << (SYS_USB_PIN_IRQn - 64))) {
        sys_wake_mask[0] |= (1 << 18);
    }
    cmu->BT_STAMP_STATUS = CMU_BTH_ALLIRQ_MASK_SET;
    cmu->WAKEUP_MASK0 = sys_wake_mask[0];
    cmu->WAKEUP_MASK1 = sys_wake_mask[1];
    cmu->WAKEUP_MASK2 = sys_wake_mask[2];
    cmu->WAKEUP_MASK3 = sys_wake_mask[3];

    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    __DSB();

    // Shutdown system PLL
    if (sys_saved_clk_cfg & CMU_PU_PLL_ENABLE) {
        cmu->SYS_CLK_DISABLE = CMU_EN_PLL_DISABLE;
        cmu->SYS_CLK_DISABLE = CMU_PU_PLL_DISABLE;
    }

    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
        sys_wakeup_cfg = cmu->WAKEUP_CLK_CFG;
    } else {
        sys_wakeup_cfg = 0;
    }
    if (sys_wakeup_cfg & (CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26)) {
        // Enable auto memory retention
        cmu->SLEEP = (cmu->SLEEP & ~CMU_MANUAL_RAM_RETN) |
            CMU_DEEPSLEEP_EN | CMU_DEEPSLEEP_ROMRAM_EN | CMU_DEEPSLEEP_START;
    } else {
        // Disable auto memory retention
        cmu->SLEEP = (cmu->SLEEP & ~CMU_DEEPSLEEP_ROMRAM_EN) |
            CMU_DEEPSLEEP_EN | CMU_MANUAL_RAM_RETN | CMU_DEEPSLEEP_START;
        // Switch system freq to 32K
        cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_4_SYS_DISABLE | CMU_SEL_SLOW_SYS_DISABLE;
    }
    sys_sleep_time = hal_sys_timer_get();
    __DSB();
#endif // BTH_AS_MAIN_MCU && BTH_USE_SYS_PERIPH

#ifdef BTH_AS_MAIN_MCU
    uint32_t saved_top_clk;
    uint32_t saved_aon_clk;
    bool pd_sys_pll = true;
#ifndef BTC_USE_BBPLL
    bool pd_bb_pll = true;
#endif
    bool wait_pll_locked;
    uint32_t saved_ispi_cs;
    uint32_t saved_ispi_senb;

    saved_aon_clk = aoncmu->AON_CLK;
    saved_top_clk = aoncmu->TOP_CLK_ENABLE;
    saved_ispi_cs = ispi->SSPCR1;
    saved_ispi_senb = ispi->SSPRXCR;

    // Set senb test mode to optimize ispi gpio floating current
    ispi->SSPCR1 = SET_BITFIELD(ispi->SSPCR1, SPI_SSPCR1_SLAVE_ID, 0);
    ispi->SSPTEST |= SPI_SSPTEST_EN;
    ispi->SSPRXCR &= ~SPI_SSPRXCR_TEST_SENB;
#endif

    saved_hclk = bthcmu->HCLK_ENABLE;
    saved_oclk = bthcmu->OCLK_ENABLE;
    saved_clk_cfg = bthcmu->SYS_CLK_ENABLE;
    saved_sys_div = bthcmu->SYS_DIV;

    if (0) {
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        wakeup_cfg = bthcmu->WAKEUP_CLK_CFG;
        ASSERT(wakeup_cfg & (BTH_CMU_LPU_AUTO_SWITCHPLL | BTH_CMU_LPU_AUTO_SWITCH26),
            "%s: Bad LPU mode: 0x%08X", __func__, wakeup_cfg);
#endif
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
        wakeup_cfg = bthcmu->WAKEUP_CLK_CFG;
    } else {
        wakeup_cfg = 0;
    }

#ifdef BTH_AS_MAIN_MCU
    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        if (pll_user_map[HAL_CMU_PLL_SYS] & (1 << HAL_CMU_PLL_USER_AUD)) {
            pd_sys_pll = false;
#ifndef ROM_BUILD
            if (sys_pll_sel == HAL_CMU_PLL_SYS) {
                aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLSYS_ENABLE | AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE;
            }
#endif
        }
#ifndef BTC_USE_BBPLL
        if (pll_user_map[HAL_CMU_PLL_BB] & (1 << HAL_CMU_PLL_USER_AUD)) {
            pd_bb_pll = false;
#ifndef ROM_BUILD
            if (sys_pll_sel == HAL_CMU_PLL_BB) {
                aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE | AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
            }
#endif
        }
#endif
        // Avoid auto-gating OSC and OSCX2
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_OSCX2_ENABLE | AON_CMU_EN_CLK_TOP_OSC_ENABLE;
    }
#endif

    // Reset sub div
    bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_SEL_SYS_GT, 3);

    // Ensure CORE/RAM clock auto gating
    uint32_t saved_hclk_mode = bthcmu->HCLK_MODE;
    bthcmu->HCLK_MODE = saved_hclk_mode & ~LPU_HCLK_AUTO_GATE_MASK;

    // Disable memory/flash clock
    bthcmu->OCLK_DISABLE = BTH_OCLK_FLASH1;
    bthcmu->HCLK_DISABLE = BTH_HCLK_FLASH0 | BTH_HCLK_FLASH1;

    uint32_t lock = iomux_lock();
    bthcmu->CPU_IDLE_GATE |= BTH_CMU_CORE0_IDLE_GATE_EN | BTH_CMU_CORE0_IDLE_FLAG;
    iomux_unlock(lock);

    // Setup wakeup mask
#ifdef ARM_CMSE
    wake_mask[0] = NVIC->ISER[0] | NVIC_NS->ISER[0];
    wake_mask[1] = NVIC->ISER[1] | NVIC_NS->ISER[1];
    wake_mask[2] = NVIC->ISER[2] | NVIC_NS->ISER[2];
    wake_mask[3] = NVIC->ISER[3] | NVIC_NS->ISER[3];
#else
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
    wake_mask[3] = NVIC->ISER[3];
#endif
    bthcmu->BTHC0_WAKEUP_MASK0 = wake_mask[0];
    bthcmu->BTHC0_WAKEUP_MASK1 = wake_mask[1];
    bthcmu->BTHC0_WAKEUP_MASK2 = wake_mask[2];
    bthcmu->BTHC0_WAKEUP_MASK3 = wake_mask[3];

    if (wakeup_cfg & (BTH_CMU_LPU_AUTO_SWITCHPLL | BTH_CMU_LPU_AUTO_SWITCH26)) {
        // Enable auto memory retention
        bthcmu->SLEEP = (bthcmu->SLEEP & ~BTH_CMU_MANUAL_RAM_RETN) |
            BTH_CMU_DEEPSLEEP_EN | BTH_CMU_DEEPSLEEP_ROMRAM_EN | BTH_CMU_DEEPSLEEP_START;
    } else {
        // Disable auto memory retention
        bthcmu->SLEEP = (bthcmu->SLEEP & ~BTH_CMU_DEEPSLEEP_ROMRAM_EN) |
            BTH_CMU_DEEPSLEEP_EN | BTH_CMU_MANUAL_RAM_RETN | BTH_CMU_DEEPSLEEP_START;
    }

#ifdef BTH_AS_MAIN_MCU
    // Shutdown PLLs
    if (pd_sys_pll && (saved_top_clk & AON_CMU_PU_PLLSYS_ENABLE)) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLSYS_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLSYS_DISABLE;
    }
#ifndef BTC_USE_BBPLL
    if (pd_bb_pll && (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE)) {
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_PLLBB_DISABLE;
    }
#endif
#endif

#ifdef LPU_CLK_X2_X4
#ifdef RC_CLK_ENABLE
    uint32_t timer_pll;

    if (rc_enabled) {
        timer_pll = 0;
    } else {
        timer_pll = LPU_TIMER_US(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }
    bthcmu->WAKEUP_CLK_CFG = SET_BITFIELD(bthcmu->WAKEUP_CLK_CFG, BTH_CMU_TIMER_WTPLL, timer_pll);
#endif
#else
    // Switch system freq to 26M
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_SLOW_BTH_ENABLE | BTH_CMU_SEL_OSCX2_BTH_ENABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_OSC_2_BTH_DISABLE | BTH_CMU_SEL_FAST_BTH_DISABLE |
        BTH_CMU_SEL_PLL_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_BYPASS_DIV_BTH_DISABLE;
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_RSTN_DIV_BTH_DISABLE;
    __DSB();
#endif

    // Shutdown system PLL
    if (saved_clk_cfg & BTH_CMU_PU_PLL_ENABLE) {
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_EN_PLL_DISABLE;
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_PLL_DISABLE;
    }
#ifdef RC_CLK_ENABLE
    bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_OSC_AON_DISABLE;
#endif
    if (wakeup_cfg & BTH_CMU_LPU_AUTO_SWITCH26) {
        // Do nothing
        // Hardware will switch system freq to 32K automatically
    } else {
#ifdef BTH_AS_MAIN_MCU
        // Manually switch AON_CMU clock to 32K
        aoncmu->AON_CLK = saved_aon_clk & ~AON_CMU_SEL_CLK_OSC;
#endif
        // Switch system freq to 32K
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_OSC_4_BTH_DISABLE | BTH_CMU_SEL_SLOW_BTH_DISABLE;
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
        if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
            SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
        } else {
            SCB->SCR = 0;
        }
        __DSB();
        __WFI();
#endif
    }

#ifndef ARM_CMNS
    // Wait for 26M ready
    if (wakeup_cfg & BTH_CMU_LPU_AUTO_SWITCH26) {
#if 0
        start = hal_sys_timer_get();
        timeout = HAL_CMU_26M_READY_TIMEOUT + HAL_CMU_LPU_EXTRA_TIMEOUT;
        while ((bthcmu->WAKEUP_CLK_CFG & BTH_CMU_LPU_STATUS_26M) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
#endif
        // Hardware has switched system freq to 26M automatically
    } else {
        if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
            timeout = HAL_CMU_26M_READY_TIMEOUT;
            hal_sys_timer_delay(timeout);
        }
        // Switch system freq to 26M
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_SLOW_BTH_ENABLE;
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_OSC_2_BTH_DISABLE | BTH_CMU_SEL_RCX8_BTH_DISABLE;
#ifdef BTH_AS_MAIN_MCU
        // Restore AON_CMU clock
        aoncmu->AON_CLK = saved_aon_clk;
#endif
    }
    // System freq is 26M now and will be restored later
#ifdef RC_CLK_ENABLE
    if (rc_enabled && (saved_clk_cfg & BTH_CMU_PU_OSC_AON_ENABLE)) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSC_AON_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
    }
#endif
    if (saved_clk_cfg & (BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE)) {
        bthcmu->SYS_CLK_ENABLE = (saved_clk_cfg & (BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE));
    }
    if (saved_clk_cfg & BTH_CMU_PU_PLL_ENABLE) {
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_PLL_ENABLE;
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_PLL_ENABLE;
    } else if ((saved_clk_cfg & (BTH_CMU_PU_OSCX2_ENABLE | BTH_CMU_PU_OSCX4_ENABLE)) &&
#ifdef LPU_CLK_X2_X4
            (wakeup_cfg & BTH_CMU_LPU_AUTO_MID) == 0
#else
            true
#endif
            ) {
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }

#ifdef BTH_AS_MAIN_MCU
    // Restore PLLs
    if (saved_top_clk & (AON_CMU_PU_PLLBB_ENABLE | AON_CMU_PU_PLLSYS_ENABLE)) {
        wait_pll_locked = false;
        if (pd_sys_pll && (saved_top_clk & AON_CMU_PU_PLLSYS_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLSYS_ENABLE;
            wait_pll_locked = true;
        }
#ifndef BTC_USE_BBPLL
        if (pd_bb_pll && (saved_top_clk & AON_CMU_PU_PLLBB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE;
            wait_pll_locked = true;
        }
#endif
        if (wait_pll_locked) {
            start = hal_sys_timer_get();
            timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
            while ((hal_sys_timer_get() - start) < timeout);
        }
        if (pd_sys_pll && (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLSYS_ENABLE;
        }
#ifndef BTC_USE_BBPLL
        if (pd_bb_pll && (saved_top_clk & AON_CMU_EN_CLK_TOP_PLLBB_ENABLE)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        }
#endif
    }
#endif

#ifdef LPU_CLK_X2_X4
    if (wakeup_cfg & BTH_CMU_LPU_AUTO_MID) {
        // Wait for X2/X4 ready
        start = hal_sys_timer_get();
        timeout = US_TO_TICKS(HAL_CMU_X4_LOCKED_TIMEOUT_US) + HAL_CMU_LPU_EXTRA_TIMEOUT;
        while ((bthcmu->WAKEUP_CLK_CFG & BTH_CMU_LPU_STATUS_PLL) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
        // Hardware has switched system freq to X2/X4 automatically
    }
#endif

    // Restore system freq
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg & BTH_CMU_RSTN_DIV_BTH_ENABLE;
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg & BTH_CMU_BYPASS_DIV_BTH_ENABLE;
    bthcmu->SYS_CLK_ENABLE = saved_clk_cfg;
    bthcmu->SYS_CLK_DISABLE = ~saved_clk_cfg;
    bthcmu->SYS_DIV = saved_sys_div;

#ifdef BTH_AS_MAIN_MCU
    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        // Restore the original top clock settings
#ifdef BTC_USE_BBPLL
        aoncmu->TOP_CLK_DISABLE = ~(saved_top_clk | AON_CMU_PU_PLLBB_ENABLE | AON_CMU_EN_CLK_TOP_PLLBB_ENABLE);
#else
        aoncmu->TOP_CLK_DISABLE = ~saved_top_clk;
#endif
    }

    // Clear senb test mode and restore ispi regs
    ispi->SSPTEST &= ~SPI_SSPTEST_EN;
    ispi->SSPCR1 = saved_ispi_cs;
    ispi->SSPRXCR = saved_ispi_senb;
#endif

    if (saved_hclk & (BTH_HCLK_FLASH0 | BTH_HCLK_FLASH1)) {
        // Enable memory/flash clock
        bthcmu->HCLK_ENABLE = saved_hclk;
        bthcmu->OCLK_ENABLE = saved_oclk;
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    bthcmu->HCLK_MODE = saved_hclk_mode;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // Set an IRQ that can be seen by SYS (BTHC1 IRQ cannot be seen by SYS)
    bthcmu->CP2MCU_IRQ_SET = BTH_CMU_CORE1TO0_DATA3_IND_SET;

    // Avoid error when SYS enters sleep while BTH skips sleep
    // SYS needs 3.5 cycles of 32K clock to enter sleep (and then LPU_STATUS is valid)
    while (hal_sys_timer_get() - sys_sleep_time < 3) {}

    if (sys_wakeup_cfg & CMU_LPU_AUTO_SWITCHPLL) {
        start = hal_sys_timer_get();
        timeout = US_TO_TICKS(300);
        while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_PLL) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
    } else {
        // Wait for 26M ready
        if (sys_wakeup_cfg & CMU_LPU_AUTO_SWITCH26) {
            start = hal_sys_timer_get();
            timeout = US_TO_TICKS(300);
            while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_26M) == 0 &&
                (hal_sys_timer_get() - start) < timeout);
            // Hardware will switch system freq to 26M automatically
        } else {
            // Switch system freq to 26M
            cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE;
            cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE;
        }
    }
    // System freq is 26M now and will be restored later
    if (sys_saved_clk_cfg & CMU_PU_PLL_ENABLE) {
        cmu->SYS_CLK_ENABLE = CMU_PU_PLL_ENABLE;
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
        cmu->SYS_CLK_ENABLE = CMU_EN_PLL_ENABLE;
    }
    // Restore system freq
    cmu->SYS_CLK_ENABLE = sys_saved_clk_cfg & CMU_RSTN_DIV_SYS_ENABLE;
    cmu->SYS_CLK_ENABLE = sys_saved_clk_cfg & CMU_BYPASS_DIV_SYS_ENABLE;
    cmu->SYS_CLK_ENABLE = sys_saved_clk_cfg;
    cmu->SYS_CLK_DISABLE = ~sys_saved_clk_cfg;
    cmu->UART_CLK = sys_saved_uart_clk;

    if (sys_saved_oclk & (SYS_OCLK_FLASH)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = sys_saved_hclk;
        cmu->OCLK_ENABLE = sys_saved_oclk;
    }

    cmu->AXI_MANUAL_CLK = saved_axi_manual_clk;

    // Clear auxiliary IRQ to SYS
    bthcmu->CP2MCU_IRQ_CLR = BTH_CMU_CORE1TO0_DATA3_IND_CLR;
#endif

    hal_cmu_update_sleep_status(mode);
#endif // !ARM_CMNS

    return 0;
}

#endif // !CHIP_ROLE_CP

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef CHIP_ROLE_CP
    return hal_cmu_lpu_sleep_cp(mode);
#else // !CHIP_ROLE_CP
    enum HAL_CMU_LPU_SLEEP_MODE_T cp_mode;

    cp_mode = hal_cmu_get_cp_sleep_mode();

#ifdef CORE_SLEEP_POWER_DOWN
#ifdef CPU_PD_SUBSYS_PU
#error "CPU_PD_SUBSYS_PU not supported for BTHC0"
#endif
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K;
    }
#endif

    if (cp_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            cp_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
    } else if (cp_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            cp_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K;
    }

    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return hal_cmu_lpu_sleep_pd(mode);
    }
#else // !CORE_SLEEP_POWER_DOWN
    if (cp_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            cp_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
            mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
        }
    }
#endif // !CORE_SLEEP_POWER_DOWN

    return hal_cmu_lpu_sleep_normal(mode);
#endif // !CHIP_ROLE_CP
}

void hal_cmu_wdt_sleep(void)
{
    wdt_nmi_irq_disable();
}

void hal_cmu_wdt_wakeup(void)
{
    wdt_nmi_irq_enable();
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
        if (bthcmu->ISIRQ_SET & (BTH_CMU_BT_PLAYTIME_STAMP_INTR_MSK << i)) {
            bthcmu->ISIRQ_CLR = (BTH_CMU_BT_PLAYTIME_STAMP_INTR_CLR << i);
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
    bthcmu->ISIRQ_CLR = (BTH_CMU_BT_PLAYTIME_STAMP_INTR_CLR << src);
    val = bthcmu->PERIPH_CLK;
    bthcmu->PERIPH_CLK = val | (BTH_CMU_BT_PLAYTIME_STAMP_MASK << src);
    for (i = 0; i < HAL_CMU_BT_TRIGGER_SRC_QTY; i++) {
        if (val & (BTH_CMU_BT_PLAYTIME_STAMP_MASK << i)) {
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
    val = bthcmu->PERIPH_CLK;
    val &= ~(BTH_CMU_BT_PLAYTIME_STAMP_MASK << src);
    bthcmu->PERIPH_CLK = val;
    for (i = 0; i < HAL_CMU_BT_TRIGGER_SRC_QTY; i++) {
        if (val & (BTH_CMU_BT_PLAYTIME_STAMP_MASK << i)) {
            break;
        }
    }
    if (i >= HAL_CMU_BT_TRIGGER_SRC_QTY) {
        NVIC_DisableIRQ(BT_STAMP_IRQn);
    }
    int_unlock(lock);

    return 0;
}

void hal_cmu_set_wakeup_vector(uint32_t vector)
{
#ifdef CHIP_ROLE_CP
    aoncmu->BTHC1_VTOR = (aoncmu->BTHC1_VTOR & ~AON_CMU_VTOR_CORE1_BTH_MASK) |
        (vector & AON_CMU_VTOR_CORE1_BTH_MASK);
#else
#ifdef ARM_CMSE
    aonsec->BTH_CORE_VTOR = (aonsec->BTH_CORE_VTOR & ~AON_SEC_VTOR_CORE_BTH_MASK) |
        (vector & AON_SEC_VTOR_CORE_BTH_MASK);
#else
    aoncmu->BTHC0_VTOR = (aoncmu->BTHC0_VTOR & ~AON_CMU_VTOR_CORE_BTH_MASK) |
        (vector & AON_CMU_VTOR_CORE_BTH_MASK);
#endif
#endif
}

void hal_cmu_mpc_ram_clock_set_mode(int manual)
{
    uint32_t val;

    val = BTH_HCLK_SRAM0 | BTH_HCLK_SRAM1 | BTH_HCLK_SRAM2 | BTH_HCLK_SRAM3 | BTH_HCLK_SRAM4 |
        BTH_HCLK_SRAM5 | BTH_HCLK_SRAM6;
    val |= BTH_HCLK_GDMA | BTH_HCLK_ADMA;
    if (manual) {
       bthcmu->HCLK_MODE |= val;
    } else {
#if (BTH_RAM7_BASE < RAM_NS_BASE)
        // Keep MPC RAM7 in manual mode
        val &= ~BTH_HCLK_GDMA;
#endif
#if (BTH_RAM8_BASE < RAM_NS_BASE)
        // Keep MPC RAM8 in manual mode
        val &= ~BTH_HCLK_ADMA;
#endif
        bthcmu->HCLK_MODE &= ~val;
    }

#if 0
    val = BTH_QCLK_SRAM7 | BTH_QCLK_SRAM8;
    if (manual) {
        bthcmu->QCLK_MODE |= val;
    } else {
        bthcmu->QCLK_MODE &= ~val;
    }
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cpudump_clock_enable(void)
{
    bthcmu->QCLK_ENABLE = BTH_QCLK_DUMP_CPU;
    bthcmu->QRESET_CLR  = BTH_QRST_DUMP_CPU;
}

void hal_cpudump_clock_disable(void)
{
    bthcmu->QRESET_SET   = BTH_QCLK_DUMP_CPU;
    bthcmu->QCLK_DISABLE = BTH_QRST_DUMP_CPU;
}

void hal_cpudump_select_core(uint32_t core)
{
    uint32_t lock;

    lock = int_lock();
    if (core == 1) {
        bthcmu->MCU_TIMER |= BTH_CMU_DUMP_CPU_SEL;
    } else {
        bthcmu->MCU_TIMER &= ~BTH_CMU_DUMP_CPU_SEL;
    }
    int_unlock(lock);
}

BOOT_TEXT_SRAM_LOC
int hal_cmu_dma_mem_addr_valid(uint32_t addr)
{
    // Change to DATA address space
    if (addr < 0x20000000) {
        addr |= 0x20000000;
    }
    if (BTH_RAM0_BASE <= addr && addr < (BTH_RAM0_BASE + BTH_MAX_RAM_SIZE)) {
        return 1;
    }
#ifdef ARM_CMSE
    if ((BTH_RAM0_BASE | RAM_SECURITY_FLAG) <= addr &&
            addr < ((BTH_RAM0_BASE + BTH_MAX_RAM_SIZE) | RAM_SECURITY_FLAG)) {
        return 1;
    }
#endif
    if (addr >= BT_SUBSYS_BASE) {
        return 1;
    }
    if (BTH_FLASH_NC_BASE <= addr && addr < (BTH_FLASH_NC_BASE + 0x04000000 * 2)) {
        return 1;
    }
    return 0;
}

uint32_t hal_cmu_bth_clock_mode_all_manual(void)
{
    uint32_t hclk_mask = BTH_HCLK_CACHE0 | BTH_HCLK_CACHE1 |
        BTH_HCLK_SRAM0 | BTH_HCLK_SRAM1 | BTH_HCLK_SRAM2 |
        BTH_HCLK_SRAM3 | BTH_HCLK_SRAM4 | BTH_HCLK_SRAM5 |
        BTH_HCLK_SRAM6 |
        // For RAM7/8
        BTH_HCLK_GDMA | BTH_HCLK_ADMA;
    uint32_t ret = bthcmu->HCLK_MODE;

    bthcmu->HCLK_MODE = ret | hclk_mask;
    return ret;
}

void hal_cmu_bth_clock_mode_restore(uint32_t val)
{
    bthcmu->HCLK_MODE = val;
}

#ifdef BTH_AS_MAIN_MCU
void BOOT_TEXT_SRAM_LOC hal_cmu_boot_flash_reset_pulse(void)
{
#ifdef ALT_BOOT_FLASH
    cmu->ORESET_SET = SYS_ORST_FLASH;
    bthcmu->HRESET_SET = BTH_HRST_FLASH0;
    hal_sys_timer_delay_us(2);
    cmu->ORESET_CLR = SYS_ORST_FLASH;
    bthcmu->HRESET_CLR = BTH_HRST_FLASH0;
#else
    bthcmu->ORESET_SET = BTH_ORST_FLASH1;
    bthcmu->HRESET_SET = BTH_HRST_FLASH1;
    hal_sys_timer_delay_us(2);
    bthcmu->ORESET_CLR = BTH_ORST_FLASH1;
    bthcmu->HRESET_CLR = BTH_HRST_FLASH1;
#endif
}

#ifdef SWITCH_MAIN_MCU
void BOOT_TEXT_FLASH_LOC NORETURN hal_cmu_boot_start_bth_cpu(uint32_t sp, uint32_t entry)
{
    volatile struct CORE_STARTUP_CFG_T *core_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    aoncmu->BTHC0_VTOR = (aoncmu->BTHC0_VTOR & ~AON_CMU_VTOR_CORE_BTH_MASK) |
        (cfg_addr & AON_CMU_VTOR_CORE_BTH_MASK);
    core_cfg = (volatile struct CORE_STARTUP_CFG_T *)cfg_addr;

    core_cfg->stack = sp;
    core_cfg->reset_hdlr = entry;
    // Flush previous write operation
    __DSB();
    core_cfg->reset_hdlr;

    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTHCPU0_CLR;

    while (1) {
        __WFI();
    }
}

void BOOT_TEXT_FLASH_LOC hal_cmu_boot_m55_start_bth(void)
{
#ifdef JUMP_TO_ALT_FLASH
#ifdef JUMP_VIA_ROM
#define _rom_norflash_waked                     (*(bool *)0x24001efb)
#define _rom_flash_boot_struct                  (*(const struct boot_struct_t **)0x240020cc)
#define _rom_norflash_rom_set_flash_ctrl_id     (*(void (*)(enum HAL_FLASH_ID_T id))0x0402615d)
#define _rom_boot_from_flash                    (*(void (*)(void))0x04027e11)

    _rom_norflash_waked = false;
    _rom_flash_boot_struct = NULL;
    _rom_norflash_rom_set_flash_ctrl_id(HAL_FLASH_ID_0);
    _rom_boot_from_flash();
#else
    // Workaround for reboot:
    // First read might fail when FLASH in continous read mode.

    // First read (and also flush the controller prefetch buffer)
    *(volatile uint32_t *)(FLASH1_NC_BASE + 0x1000);

    // Second read
    if (*(volatile uint32_t *)FLASH1_NC_BASE != ~0UL) {
        (*(void (*)(void))(FLASH1_BASE + 0x11))();
    }
#endif
    while (1) {}
#else
    uint32_t code_start;
    uint32_t entry;
    uint32_t sp;
    extern uint32_t __StackTop[];

    code_start = (uint32_t)__builtin_return_address(0);
#if defined(PROGRAMMER) && !defined(PROGRAMMER_INFLASH)
    code_start = RAM_S_TO_NS(code_start);
#endif

    hal_cmu_bth_ram_cfg();

    sp = (uint32_t)__StackTop;
    entry = (code_start | 1);

    hal_cmu_boot_start_bth_cpu(sp, entry);
#endif
}
void boot_loader_entry_hook(void) __attribute__((weak, alias("hal_cmu_boot_m55_start_bth")));

#else // !SWITCH_MAIN_MCU

void BOOT_TEXT_FLASH_LOC hal_cmu_boot_bth_setup_ram_cfg(void)
{
    hal_cmu_bth_ram_cfg();
}
void boot_loader_entry_hook(void) __attribute__((alias("hal_cmu_boot_bth_setup_ram_cfg")));

#endif // !SWITCH_MAIN_MCU
#endif // BTH_AS_MAIN_MCU

#endif
