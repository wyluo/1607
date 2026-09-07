/***************************************************************************
 *
 * Copyright 2020-2022 BES.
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
//#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_memsc.h"
#include "hal_psc.h"
//#include "hal_sec.h"
#include "hal_sleep.h"
#include "hal_sleep_core_pd.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
//#include "hal_spiip_v1.h"
#include "cmsis_nvic.h"
//#include "partition_ARMCM.h"
//#include "pmu.h"

#ifdef CORE_SLEEP_POWER_DOWN
#define TIMER1_SEL_LOC                  BOOT_TEXT_SRAM_LOC
#else
#define TIMER1_SEL_LOC                  BOOT_TEXT_FLASH_LOC
#endif

// First 8 bytes used by sys2bth
#define SYS_CORE_SLEEP_REQUEST_PTR      (SYS_M55C0_MAILBOX_BASE + 2 * sizeof(void *))
#define SYS_CORE_SLEEP_STATUS_PTR       (SYS_M55C0_MAILBOX_BASE + 2 * sizeof(void *) + 2)

#define SYS_CORE_SLEEP_VALID_FLAG       (1 << 7)
STATIC_ASSERT(SYS_CORE_SLEEP_VALID_FLAG >= HAL_CMU_LPU_SLEEP_MODE_QTY, "SYS_CORE_SLEEP_VALID_FLAG error");

enum CMU_DEBUG_REG_SEL_T {
    CMU_DEBUG_REG_SEL_M55C0_PC      = 0x0,
    CMU_DEBUG_REG_SEL_M55C0_LR      = 0x1,
    CMU_DEBUG_REG_SEL_M55C0_SP      = 0x2,
    CMU_DEBUG_REG_SEL_DSPC0_PC      = 0x3,
    CMU_DEBUG_REG_SEL_DSPC0_PFLT_L  = 0x4,
    CMU_DEBUG_REG_SEL_DSPC0_PFLT_H  = 0x5,
    CMU_DEBUG_REG_SEL_M55C1_PC      = 0x6,
    CMU_DEBUG_REG_SEL_M55C1_LR      = 0x7,
    CMU_DEBUG_REG_SEL_M55C1_SP      = 0x8,
    CMU_DEBUG_REG_SEL_DSPC1_PC      = 0x9,
    CMU_DEBUG_REG_SEL_DSPC1_PFLT_L  = 0xA,
    CMU_DEBUG_REG_SEL_DSPC1_PFLT_H  = 0xB,
    CMU_DEBUG_REG_SEL_IDLE_STATE    = 0xC,
    CMU_DEBUG_REG_SEL_DEBUG         = 0xD,
    CMU_DEBUG_REG_SEL_M55C0_DP      = 0xE,
    CMU_DEBUG_REG_SEL_M55C1_DP      = 0xF,
};

enum CP_TYPE_T {
    CP_TYPE_M55C1 = 0,
    CP_TYPE_DSPC0,
};

struct SYS_CORE_SLEEP_SLOT_T {
    uint8_t m55c1;
    uint8_t dspc0;
};

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

//POSSIBLY_UNUSED
//static struct AONSEC_T * const aonsec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static struct BTHCMU_T * const POSSIBLY_UNUSED bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

static struct SYS_CORE_SLEEP_SLOT_T * const sleep_req_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_REQUEST_PTR;

static struct SYS_CORE_SLEEP_SLOT_T * const sleep_status_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_STATUS_PTR;

//static struct SPI_T * const POSSIBLY_UNUSED ispi = (struct SPI_T *)ISPI_BASE;

#ifdef RC_CLK_ENABLE
static bool BOOT_DATA_LOC rc_enabled =
#ifdef BTH_AS_MAIN_MCU
    true;
#else
    false;
#endif
#endif

static uint8_t cp_type_map;

static HAL_CMU_BT_TRIGGER_HANDLER_T bt_trig_hdlr[HAL_CMU_BT_TRIGGER_SRC_QTY];

static void hal_cmu_hifi4_sleep_irq_register(void);

static void hal_cmu_hifi4_sleep_irq_deregister(void);

static void hal_cmu_hifi4_wakeup_irq_register(void);

static void hal_cmu_hifi4_wakeup_irq_deregister(void);

__STATIC_FORCEINLINE void aoncmu_reg_update_wait(void)
{
    // Make sure AOCMU (26M clock domain) write opertions finish before return
    aoncmu->CHIP_ID;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t addr_remap_cpu_to_dev(uint32_t addr)
{
    if (addr == 0) {
        return addr;
    }

    if (HIFI4_MIN_ITCM_BASE <= addr && addr < HIFI4_ITCM_END) {
        addr = addr - HIFI4_MIN_ITCM_BASE + SYS_HIFI4C0_MIN_ITCM_BASE;
    } else if (HIFI4_MIN_DTCM_BASE <= addr && addr < HIFI4_DTCM_END) {
        addr = addr - HIFI4_MIN_DTCM_BASE + SYS_HIFI4C0_MIN_DTCM_BASE;
    }

    return addr;
}

SRAM_TEXT_LOC
uint32_t addr_remap_dev_to_cpu(uint32_t addr)
{
    uint32_t itcm_start, itcm_end;
    uint32_t dtcm_start, dtcm_end;

    if (addr == 0) {
        return addr;
    }

    itcm_start = SYS_HIFI4C0_MIN_ITCM_BASE;
    itcm_end = itcm_start + (HIFI4_ITCM_END - HIFI4_MIN_ITCM_BASE);
    dtcm_start = SYS_HIFI4C0_MIN_DTCM_BASE;
    dtcm_end = dtcm_start + (HIFI4_DTCM_END - HIFI4_MIN_DTCM_BASE);
    if (itcm_start <= addr && addr < itcm_end) {
        addr = addr - itcm_start + HIFI4_MIN_ITCM_BASE;
    } else if (dtcm_start <= addr && addr < dtcm_end) {
        addr = addr - dtcm_start + HIFI4_MIN_DTCM_BASE;
    }

    return addr;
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        cmu->OCLK_ENABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        cmu->QCLK_ENABLE = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        cmu->UCLK_ENABLE = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XCLK_ENABLE = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ACLK_ENABLE = (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        aoncmu->OCLK_ENABLE = (1 << (id - HAL_CMU_AON_O_WDT));
    }

    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        __DSB();
    } else {
        aoncmu_reg_update_wait();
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        cmu->OCLK_DISABLE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        cmu->QCLK_DISABLE = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        cmu->UCLK_DISABLE = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XCLK_DISABLE = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ACLK_DISABLE = (1 << (id - HAL_CMU_AON_A_CMU));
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        status = cmu->OCLK_DISABLE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        status = cmu->QCLK_DISABLE & (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        status = cmu->UCLK_DISABLE & (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = cmu->XCLK_DISABLE & (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->ACLK_DISABLE & (1 << (id - HAL_CMU_AON_A_CMU));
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        reg = &cmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        reg = &cmu->QCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        reg = &cmu->UCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        reg = &cmu->XCLK_MODE;
        val = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        reg = &aoncmu->ACLK_MODE;
        val = (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
        reg = &aoncmu->OCLK_MODE;
        val = (1 << (id - HAL_CMU_AON_O_WDT));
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        mode = cmu->OCLK_MODE & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        mode = cmu->QCLK_MODE & (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        mode = cmu->UCLK_MODE & (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        mode = cmu->XCLK_MODE & (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        mode = aoncmu->ACLK_MODE & (1 << (id - HAL_CMU_AON_A_CMU));
    } else {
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        cmu->ORESET_SET = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        cmu->QRESET_SET = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        cmu->URESET_SET = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_SET = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_SET = (1 << (id - HAL_CMU_AON_A_CMU));
    } else if (id < HAL_CMU_AON_MCU) {
        aoncmu->ORESET_SET = (1 << (id - HAL_CMU_AON_O_WDT));
    } else if (id < HAL_CMU_BTH_H_FLASH1) {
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        cmu->ORESET_CLR = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        cmu->QRESET_CLR = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        cmu->URESET_CLR = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_CLR = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_CLR = (1 << (id - HAL_CMU_AON_A_CMU));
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
        aoncmu_reg_update_wait();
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        status = cmu->ORESET_SET & (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        status = cmu->QRESET_SET & (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        status = cmu->URESET_SET & (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        status = cmu->XRESET_SET & (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        status = aoncmu->ARESET_SET & (1 << (id - HAL_CMU_AON_A_CMU));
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
    } else if (id < HAL_CMU_MOD_Q_BTH2SYS) {
        cmu->ORESET_PULSE = (1 << (id - HAL_CMU_MOD_O_SLEEP));
    } else if (id < HAL_CMU_MOD_U_CORE1) {
        cmu->QRESET_PULSE = (1 << (id - HAL_CMU_MOD_Q_BTH2SYS));
    } else if (id < HAL_CMU_MOD_X_STORE) {
        cmu->URESET_PULSE = (1 << (id - HAL_CMU_MOD_U_CORE1));
    } else if (id < HAL_CMU_AON_A_CMU) {
        cmu->XRESET_PULSE = (1 << (id - HAL_CMU_MOD_X_STORE));
    } else if (id < HAL_CMU_AON_O_WDT) {
        aoncmu->ARESET_PULSE = (1 << (id - HAL_CMU_AON_A_CMU));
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

void BOOT_TEXT_FLASH_LOC hal_cmu_timer0_select_fast(void)
{
}

void BOOT_TEXT_FLASH_LOC hal_cmu_timer0_select_slow(void)
{
}

void TIMER1_SEL_LOC hal_cmu_timer1_select_fast(void)
{
}

void TIMER1_SEL_LOC hal_cmu_timer1_select_slow(void)
{
}

void TIMER1_SEL_LOC hal_cmu_timer2_select_fast(void)
{
}

void TIMER1_SEL_LOC hal_cmu_timer2_select_slow(void)
{
}

int TIMER1_SEL_LOC hal_cmu_fast_timer_init(void)
{
    uint32_t val = 0;

    // Select fast clock for all sys timers
    cmu->PERIPH_CLK |= CMU_SEL_TIMER_FAST_MASK;
    // If LOW_SYS_FREQ=1, at least 1 bit of CMU_SEL_TIMER_FAST_MASK must be set to enable fast time clock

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
    cmu->PERIPH_CLK = SET_BITFIELD(cmu->PERIPH_CLK, CMU_CFG_TIMER_FAST, val);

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

void SRAM_TEXT_LOC hal_cmu_fast_timer_load(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->I2C_CLK |= CMU_FREE_TIMER_LOAD;
    int_unlock(lock);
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

int hal_cmu_get_pll_status(enum HAL_CMU_PLL_T pll)
{
    if (0) {
    } else if (pll == HAL_CMU_PLL_BB) {
        return !!(cmu->PLL_CLK_ENABLE & CMU_EN_PLLBB_ENABLE);
    } else if (pll == HAL_CMU_PLL_SYS) {
        return !!(cmu->PLL_CLK_ENABLE & CMU_EN_PLLSYS_ENABLE);
    } else if (pll == HAL_CMU_PLL_USB) {
        return !!(cmu->PLL_CLK_ENABLE & CMU_EN_PLLUSB_ENABLE);
    }

    return 0;
}


void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{
#ifndef ARM_CMNS
    POSSIBLY_UNUSED enum HAL_CMU_PLL_T sys;

    hal_cmu_init_axi_pll_selection();

    sys = hal_cmu_get_axi_sys_pll();
#if !(defined(ULTRA_LOW_POWER) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(sys, HAL_CMU_PLL_USER_SYS);
#endif

    // Always select one flash pll -- CMU_PU_PLL_ENABLE will check flash pll sel as well
    enum HAL_CMU_PLL_T flash;
#ifdef ROM_BUILD
    flash = HAL_CMU_PLL_SYS;
#else
    flash = sys;
#endif
    hal_cmu_flash_select_pll(flash);

// TODO: RC192M
#if defined(FLASH_HIGH_SPEED) || \
        (defined(FLASH_SRC_FREQ_MHZ) && (FLASH_SRC_FREQ_MHZ > 104)) || \
        !(defined(FLASH_LOW_SPEED) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(flash, HAL_CMU_PLL_USER_FLASH0);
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
    cmu->DMA0_CH15_REQ = (cmu->DMA0_CH15_REQ &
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

int hal_cmu_i2s_trigger_sel(bool sys_i2s_en)
{
    if (sys_i2s_en) {
        aoncmu->TIMER_RC_AON &= ~AON_CMU_SEL_I2S0_WS_CODEC_OUT;
    } else {
        aoncmu->TIMER_RC_AON |= AON_CMU_SEL_I2S0_WS_CODEC_OUT;
    }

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

int hal_cmu_spdif_clock_enable(enum HAL_SPDIF_ID_T id)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t val;

    if (id >= HAL_SPDIF_ID_QTY) {
        return 1;
    }

    mask = CMU_EN_CLK_PLL_SPDIF0 | CMU_SEL_SPDIF0_OSCX4;
    val = CMU_EN_CLK_PLL_SPDIF0;

    lock = int_lock();
    cmu->I2S1_CLK = (cmu->I2S1_CLK & ~mask) | val;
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

    mask = CMU_EN_CLK_PLL_SPDIF0 | CMU_SEL_SPDIF0_OSCX4;

    lock = int_lock();
    cmu->I2S1_CLK &= ~mask;
    int_unlock(lock);

    return 0;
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
    if ((div & (CMU_CFG_DIV_SPDIF0_MASK >> CMU_CFG_DIV_SPDIF0_SHIFT)) != div) {
        return 2;
    }

    lock = int_lock();
    cmu->I2S1_CLK = SET_BITFIELD(cmu->I2S1_CLK, CMU_CFG_DIV_SPDIF0, div);
    int_unlock(lock);
    return 0;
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

int hal_cmu_ispi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq)
{
    uint32_t lock;
    int ret = 0;

    lock = int_lock();
    if (freq == HAL_CMU_PERIPH_FREQ_26M) {
        cmu->SYS_DIV &= ~(CMU_SEL_OSCX2_SPI2 | CMU_SEL_OSCX4_SPI2);
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) {
        cmu->SYS_DIV = (cmu->SYS_DIV & ~CMU_SEL_OSCX4_SPI2) | CMU_SEL_OSCX2_SPI2;
    } else {
        ret = 1;
    }
    int_unlock(lock);

    return ret;
}

void hal_cmu_rom_clock_init(void)
{
    aoncmu->AON_CLK |= AON_CMU_SEL_CLK_OSC | AON_CMU_SEL_PLLSYS_BTH |
        AON_CMU_SEL_PLLSYS_CODEC | AON_CMU_EN_CLK_SPI_ARB;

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
#endif
#if defined(OSC_26M_X4_AUD2BB) && !defined(BTH_AS_MAIN_MCU)
    aoncmu->CLK_SELECT &= ~AON_CMU_SEL_X4_DIG;
#endif
}

#if defined(RC_CLK_ENABLE)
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

#if !(defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH))
    hal_cmu_sys_module_init();
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    NVIC_SetResetHandler((NVIC_DEFAULT_FAULT_HANDLER_T)hal_sleep_core_power_up);
#endif
}

static void hal_cmu_cp_wake_lock(enum CP_TYPE_T cp)
{
    uint32_t lock;

    lock = int_lock();
    if (cp_type_map == 0) {
        hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_CP);
    }
    cp_type_map |= (1 << cp);
    int_unlock(lock);
}

static void hal_cmu_cp_wake_unlock(enum CP_TYPE_T cp)
{
    uint32_t lock;

    lock = int_lock();
    cp_type_map &= ~(1 << cp);
    if (cp_type_map == 0) {
        hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_CP);
    }
    int_unlock(lock);
}

SRAM_TEXT_LOC
void hal_cmu_hifi4_sleep_signal_set(void)
{
    uint32_t lock;
    uint32_t val;

    lock = iomux_lock();
    val = cmu->CPU_IDLE_GATE;
    val |= CMU_DSP0_DEEPSLEEP_EN;
    cmu->CPU_IDLE_GATE = val;
    val |= CMU_DSP0_IDLE_GATE_EN | CMU_DSP0_IDLE_FLAG | CMU_DSP0_SLP_GATE_EN | CMU_DSP0_SLP_FLAG;
    cmu->CPU_IDLE_GATE = val;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_SET0 = CMU_DSPC0_2_M55C0_DATA2_IND_SET;
}

static void hal_cmu_hifi4_sleep_signal_clear(void)
{
    cmu->M552DSP_IRQ_CLR0 = CMU_DSPC0_2_M55C0_DATA2_IND_CLR;
}

__STATIC_FORCEINLINE int hal_cmu_hifi4_sleep_signal_get(void)
{
    return !!(cmu->M552DSP_IRQ_SET0 & CMU_DSPC0_2_M55C0_DATA2_IND_SET);
}

static int hal_cmu_hifi4_in_sleep(void)
{
    uint32_t status;

    status = (cmu->CPU_IDLE_GATE & (CMU_DSP0_IDLE_GATE | CMU_DSP0_SLP_GATE));
    if (status == (CMU_DSP0_IDLE_GATE | CMU_DSP0_SLP_GATE)) {
        return true;
    } else if (status & (CMU_DSP0_IDLE_GATE | CMU_DSP0_SLP_GATE)) {
        ASSERT(false, "%s: Bad hifi4 sleep status: 0x%08X (cur=0x%08X)", __func__, status, cmu->CPU_IDLE_GATE);
    }
    return false;
}

static void hal_cmu_hifi4_wakeup_allow(void)
{
    uint32_t lock;
    uint32_t val;

    lock = iomux_lock();
    val = cmu->CPU_IDLE_GATE;
    val &= ~(CMU_DSP0_IDLE_GATE_EN | CMU_DSP0_IDLE_FLAG | CMU_DSP0_SLP_GATE_EN | CMU_DSP0_SLP_FLAG);
    cmu->CPU_IDLE_GATE = val;
    val &= ~CMU_DSP0_DEEPSLEEP_EN;
    cmu->CPU_IDLE_GATE = val;
    iomux_unlock(lock);
}

static void hal_cmu_hifi4_wakeup_allow_signal_clear(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_MSK &= ~CMU_DSP_NMI_INT;
    iomux_unlock(lock);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE void hal_cmu_hifi4_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->dspc0 = mode | SYS_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->dspc0 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_hifi4_sleep_req_clear(void)
{
    sleep_req_slot->dspc0 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_hifi4_sleep_req_get(void)
{
    return sleep_req_slot->dspc0;
}

uint32_t hal_cmu_hifi4_sleep_status_get(void)
{
    return sleep_status_slot->dspc0;
}

POSSIBLY_UNUSED
static void hifi4_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->dspc0;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_hifi4_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_DSPC0);

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_hifi4_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_hifi4_wakeup_irq_deregister();
    hal_cmu_hifi4_sleep_irq_register();
    hal_cmu_hifi4_wakeup_allow();

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        lock = int_lock();
        cmu->OCLK_MODE |= SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
        int_unlock(lock);
        cmu->OCLK_ENABLE = SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
        cmu->ORESET_CLR = SYS_ORST_DSP0 | SYS_ORST_DSP0TCM;
        __DSB();
        aoncmu_reg_update_wait();
        lock = int_lock();
        cmu->OCLK_MODE &= ~(SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM);
        int_unlock(lock);
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUDSP0_CLR;
    } else {
        lock = int_lock();
        cmu->CPU_IDLE_MSK |= CMU_DSP_NMI_INT;
        int_unlock(lock);
    }
}

POSSIBLY_UNUSED
static void hifi4_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCUDSP0_CLR) == 0) {
        hal_cmu_hifi4_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_hifi4_sleep_signal_get()) {
        return;
    }
    hal_cmu_hifi4_sleep_signal_clear();

    if (!hal_cmu_hifi4_in_sleep()) {
        return;
    }

    req = sleep_req_slot->dspc0;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_unlock(CP_TYPE_DSPC0);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_hifi4_ram_pd_sleep();
    } else {
        hal_psc_hifi4_ram_ret_sleep();
    }
    iomux_unlock(lock);

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->OCLK_DISABLE = SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
        // Change clock mode to manual after disabling it (to avoid CPU running if there is an IRQ)
        lock = int_lock();
        cmu->OCLK_MODE |= SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
        int_unlock(lock);
        // Async reset can be set after clock is disabled
        // Never reset TCM (to avoid reset clear timing error)
        cmu->ORESET_SET = SYS_ORST_DSP0;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUDSP0_SET;

        hal_psc_sys_dsp_auto_power_down();
    }

    hal_cmu_hifi4_sleep_irq_deregister();
    hal_cmu_hifi4_wakeup_irq_register();
}

static void hal_cmu_hifi4_sleep_irq_register(void)
{
#if 0
    IRQn_Type irq = DSPC0_MCU_DATA2_IRQn;

    NVIC_SetVector(irq, (uint32_t)hifi4_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
#endif
}

static void hal_cmu_hifi4_sleep_irq_deregister(void)
{
#if 0
    IRQn_Type irq = DSPC0_MCU_DATA2_IRQn;

    NVIC_DisableIRQ(irq);
#endif
}

static void hal_cmu_hifi4_wakeup_irq_register(void)
{
#if 0
    IRQn_Type irq = DSPC0_IRQn;

    NVIC_SetVector(irq, (uint32_t)hifi4_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
#endif
}

static void hal_cmu_hifi4_wakeup_irq_deregister(void)
{
#if 0
    IRQn_Type irq = DSPC0_IRQn;

    NVIC_DisableIRQ(irq);
#endif
}

void hal_cmu_hifi4_sleep_register(void)
{
    hal_cmu_hifi4_sleep_signal_clear();
    hal_cmu_hifi4_wakeup_allow_signal_clear();
    hal_cmu_hifi4_sleep_irq_register();
    hal_cmu_hifi4_wakeup_irq_deregister();
    hal_cmu_cp_wake_lock(CP_TYPE_DSPC0);
}

void hal_cmu_hifi4_sleep_deregister(void)
{
    hal_cmu_hifi4_sleep_irq_deregister();
    hal_cmu_hifi4_wakeup_irq_deregister();
    hal_cmu_hifi4_sleep_req_clear();
    hal_cmu_hifi4_wakeup_allow_signal_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_DSPC0);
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

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint32_t irqpend, irqen;

    asm volatile (
        " rsr.interrupt %0 \n\t        \
         rsr.intenable %1  "           \
         : "=r"(irqpend), "=r"(irqen)  \
    );

    if(irqen & irqpend) {
        return -1;
    }

#ifdef CORE_SLEEP_POWER_DOWN
    bool pd = false;
    //uint32_t cpu_regs[50];

    if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        pd = true;
        //NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));
    }
#endif

    // Setup wakeup mask
    uint32_t wake_mask[4];
    wake_mask[0] = NVIC_GetEnIntGroup(0);
    wake_mask[1] = NVIC_GetEnIntGroup(1);
    wake_mask[2] = NVIC_GetEnIntGroup(2);
    wake_mask[3] = NVIC_GetEnIntGroup(3);
    cmu->DSP_WAKEUP_MASK0 = wake_mask[0];
    cmu->DSP_WAKEUP_MASK1 = wake_mask[1];
    cmu->DSP_WAKEUP_MASK2 = wake_mask[2];
    cmu->DSP_WAKEUP_MASK3 = wake_mask[3];

#ifndef BTH_AS_MAIN_MCU
    hal_cmu_hifi4_sleep_req_set(mode);
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        hal_sleep_core_power_down(true);
    } else
#endif
    {
#ifndef BTH_AS_MAIN_MCU
        hal_cmu_hifi4_sleep_signal_set();
#endif
        XT_WAITI(XCHAL_EXCM_LEVEL);
        XT_RSYNC();
    }

#ifndef BTH_AS_MAIN_MCU
    // Wait until main cpu ack the sleep request
    uint32_t start_time = hal_sys_timer_get();

    while (hal_cmu_hifi4_sleep_signal_get()) {
        if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
            break;
        }
    }
    ASSERT (hal_cmu_hifi4_sleep_signal_get() == 0, "LPU_SLEEP: Failed to wait main cpu ack");

    hal_cmu_hifi4_sleep_req_clear();
    hal_cmu_hifi4_wakeup_allow_signal_clear();
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        //NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));
    }
#endif

    return 0;
}

uint32_t hal_cmu_retry_sys_timer_get(void)
{
    return hal_sys_timer_get();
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
        if (cmu->BT_STAMP_STATUS & (CMU_BT_PLAYTIME_STAMP_INTR_MSK << i)) {
            cmu->BT_STAMP_CLR = (CMU_BT_PLAYTIME_STAMP_INTR_CLR << i);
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
    cmu->BT_STAMP_CLR = (CMU_BT_PLAYTIME_STAMP_INTR_CLR << src);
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
    aoncmu->DSPC0_VTOR = (aoncmu->DSPC0_VTOR & ~AON_CMU_DSP_C0_VTOR_MASK) |
        (vector & AON_CMU_DSP_C0_VTOR_MASK);
}

#endif
