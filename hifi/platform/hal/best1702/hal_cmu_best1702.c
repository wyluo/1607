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
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_hpcmu)
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_sleep.h"
#include "hal_sleep_core_pd.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"
#include CHIP_SPECIFIC_HDR(partition)


#ifdef CORE_SLEEP_POWER_DOWN
#define TIMER1_SEL_LOC                  BOOT_TEXT_SRAM_LOC
#else
#define TIMER1_SEL_LOC                  BOOT_TEXT_FLASH_LOC
#endif

#if defined(M55C1_AS_MAIN_MCU)
// First 8 bytes used by sys2bth
#define SYS_CORE_SLEEP_REQUEST_PTR      (SYS_M55C1_MAILBOX_BASE + 2 * sizeof(void *))
#define SYS_CORE_SLEEP_STATUS_PTR       (SYS_M55C1_MAILBOX_BASE + 2 * sizeof(void *) + 4)
#else
// First 8 bytes used by sys2bth
#define SYS_CORE_SLEEP_REQUEST_PTR      (SYS_M55C0_MAILBOX_BASE + 2 * sizeof(void *))
#define SYS_CORE_SLEEP_STATUS_PTR       (SYS_M55C0_MAILBOX_BASE + 2 * sizeof(void *) + 4)
#endif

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

#if defined(M55C1_AS_MAIN_MCU)
enum CP_TYPE_T {
    CP_TYPE_M55C0 = 0,
    CP_TYPE_M55C2,
    CP_TYPE_M55C3,
    CP_TYPE_DSPC0,
};

struct SYS_CORE_SLEEP_SLOT_T {
    uint8_t m55c0;
    uint8_t m55c2;
    uint8_t m55c3;
    uint8_t dspc0;
};
#else
enum CP_TYPE_T {
    CP_TYPE_M55C1 = 0,
    CP_TYPE_M55C2,
    CP_TYPE_M55C3,
    CP_TYPE_DSPC0,
};

struct SYS_CORE_SLEEP_SLOT_T {
    uint8_t m55c1;
    uint8_t m55c2;
    uint8_t m55c3;
    uint8_t dspc0;
};
#endif

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct HPCMU_T * const hpcmu = (struct HPCMU_T *)HP_CMU_BASE;

static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

POSSIBLY_UNUSED
static struct AONSEC_T * const aonsec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;


static struct SYS_CORE_SLEEP_SLOT_T * const sleep_req_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_REQUEST_PTR;

static struct SYS_CORE_SLEEP_SLOT_T * const sleep_status_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_STATUS_PTR;

static struct SPI_T * const POSSIBLY_UNUSED ispi = (struct SPI_T *)ISPI_BASE;

#ifdef RC_CLK_ENABLE
static bool BOOT_DATA_LOC rc_enabled =
#ifdef BTH_AS_MAIN_MCU
    true;
#else
    false;
#endif
#endif

static uint8_t cp_type_map;

POSSIBLY_UNUSED
static uint32_t lpu_wakeup_timestamp;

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

SRAM_RODATA_LOC
static const uint32_t m55_itcm_base[] = { SYS_M55C0_ITCM_START, SYS_M55C1_ITCM_START, };
SRAM_RODATA_LOC
static const uint32_t m55_dtcm_base[] = { SYS_M55C0_DTCM_START, SYS_M55C1_DTCM_START, };

SRAM_TEXT_LOC
uint32_t addr_remap_cpu_to_dev(uint32_t addr)
{
    uint32_t secure;
    uint32_t i;

    if (addr == 0) {
        return addr;
    }

    secure = addr & RAM_SECURITY_FLAG;
    addr &= ~RAM_SECURITY_FLAG;
    if (M55_ITCM_START <= addr && addr < M55_ITCM_END) {
#ifdef CP_IN_SAME_EE
        i = get_cpu_id() ? 1 : 0;
#elif defined(CHIP_SUBSYS_M55C1)
        i = 1;
#elif defined(CHIP_SUBSYS_M55C2)
        i = 2;
#else
        i = 0;
#endif
        addr = addr - M55_ITCM_START + m55_itcm_base[i];
    } else if (M55_DTCM_START <= addr && addr < M55C0_DTCM_END) {
#ifdef CP_IN_SAME_EE
        i = get_cpu_id() ? 1 : 0;
#elif defined(CHIP_SUBSYS_M55C1)
        i = 1;
#elif defined(CHIP_SUBSYS_M55C2)
        i = 2;
#else
        i = 0;
#endif
        addr = addr - M55_DTCM_START + m55_dtcm_base[i];
    }

    return (addr | secure);
}

SRAM_TEXT_LOC
uint32_t addr_remap_dev_to_cpu(uint32_t addr)
{
    uint32_t secure;
    uint32_t i;
    uint32_t itcm_start, itcm_end;
    uint32_t dtcm_start, dtcm_end;

    if (addr == 0) {
        return addr;
    }

    secure = addr & RAM_SECURITY_FLAG;
    addr &= ~RAM_SECURITY_FLAG;
#ifdef CP_IN_SAME_EE
    i = get_cpu_id() ? 1 : 0;
#elif defined(CHIP_SUBSYS_M55C1)
    i = 1;
#elif defined(CHIP_SUBSYS_M55C2)
    i = 2;
#else
    i = 0;
#endif
    itcm_start = m55_itcm_base[i];
    itcm_end = itcm_start + (M55_ITCM_END - M55_ITCM_START);
    dtcm_start = m55_dtcm_base[i];
    dtcm_end = dtcm_start + (M55C0_DTCM_END - M55_DTCM_START);
    if (itcm_start <= addr && addr < itcm_end) {
        addr = addr - itcm_start + M55_ITCM_START;
    } else if (dtcm_start <= addr && addr < dtcm_end) {
        addr = addr - dtcm_start + M55_DTCM_START;
    }

    return (addr | secure);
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
    uint32_t lock = 0;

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
        if (id == HAL_CMU_AON_A_TZC || id == HAL_CMU_AON_A_EFUSE) {
            lock = TZ_aon_reg_secure_set();
        }
        aoncmu->ARESET_SET = (1 << (id - HAL_CMU_AON_A_CMU));
        if (id == HAL_CMU_AON_A_TZC || id == HAL_CMU_AON_A_EFUSE) {
            TZ_aon_reg_secure_clear(lock);
        }
    } else if (id < HAL_CMU_AON_MCU) {
        if (id == HAL_CMU_AON_O_SEC) {
            lock = TZ_aon_reg_secure_set();
        }
        aoncmu->ORESET_SET = (1 << (id - HAL_CMU_AON_O_WDT));
        if (id == HAL_CMU_AON_O_SEC) {
            TZ_aon_reg_secure_clear(lock);
        }
    } else {
        if (id == HAL_CMU_AON_MCU || id == HAL_CMU_AON_MCUCPU0 || id == HAL_CMU_AON_GLOBAL) {
            lock = TZ_aon_reg_secure_set();
        }
        if (id == HAL_CMU_AON_GLOBAL) {
            aoncmu->PD_STAB_TIMER = AON_CMU_CFG_PD_STAB_TIMER(1);
        }
        aoncmu->GBL_RESET_SET = (1 << (id - HAL_CMU_AON_MCU));
        if (id == HAL_CMU_AON_MCU || id == HAL_CMU_AON_MCUCPU0 || id == HAL_CMU_AON_GLOBAL) {
            TZ_aon_reg_secure_clear(lock);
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
    } else {
        aoncmu->GBL_RESET_CLR = (1 << (id - HAL_CMU_AON_MCU));
    }

    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        __DSB();
    } else {
        aoncmu_reg_update_wait();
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
    } else {
        status = aoncmu->GBL_RESET_SET & (1 << (id - HAL_CMU_AON_MCU));
    }

    return status ? HAL_CMU_RST_CLR : HAL_CMU_RST_SET;
}

int hal_cmu_reset_pulse(enum HAL_CMU_MOD_ID_T id)
{
    uint32_t lock = 0;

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
        if (id == HAL_CMU_AON_A_TZC || id == HAL_CMU_AON_A_EFUSE) {
            lock = TZ_aon_reg_secure_set();
        }
        aoncmu->ARESET_PULSE = (1 << (id - HAL_CMU_AON_A_CMU));
        if (id == HAL_CMU_AON_A_TZC || id == HAL_CMU_AON_A_EFUSE) {
            TZ_aon_reg_secure_clear(lock);
        }
    } else if (id < HAL_CMU_AON_MCU) {
        if (id == HAL_CMU_AON_O_SEC) {
            lock = TZ_aon_reg_secure_set();
        }
        aoncmu->ORESET_PULSE = (1 << (id - HAL_CMU_AON_O_WDT));
        if (id == HAL_CMU_AON_O_SEC) {
            TZ_aon_reg_secure_clear(lock);
        }
    } else {
        if (id == HAL_CMU_AON_MCU || id == HAL_CMU_AON_MCUCPU0 || id == HAL_CMU_AON_GLOBAL) {
            lock = TZ_aon_reg_secure_set();
        }
        aoncmu->GBL_RESET_PULSE = (1 << (id - HAL_CMU_AON_MCU));
        if (id == HAL_CMU_AON_MCU || id == HAL_CMU_AON_MCUCPU0 || id == HAL_CMU_AON_GLOBAL) {
            TZ_aon_reg_secure_clear(lock);
        }
    }

    __DSB();
    if (id < HAL_CMU_AON_A_CMU) {
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
        cmu->HCLK_ENABLE;
    } else {
        // Total 3 CLK-26M cycles needed
        // AOCMU runs in 26M clock domain and its read operations consume at least 1 26M-clock cycle.
        // (Whereas its write operations will finish at 1 HCLK cycle -- finish once in async bridge fifo)
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
        aoncmu->CHIP_ID;
    }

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
    } else if (pll == HAL_CMU_PLL_USB) {
        return !!(cmu->PLL_CLK_ENABLE & CMU_EN_PLLUSB_ENABLE);
    }

    return 0;
}

void hal_cmu_codec_set_fault_mask2(uint32_t msk0, uint32_t msk1)
{
}

void hal_cmu_i2s_clock_out_enable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_clock_out_disable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_pol_clock_out_enable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_pol_clock_out_disable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_set_slave_mode(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_set_master_mode(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_clock_enable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_clock_disable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_resample_enable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_resample_disable(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_clock_select_external(enum HAL_I2S_ID_T id)
{
}

void hal_cmu_i2s_clock_select_internal(enum HAL_I2S_ID_T id)
{
}

int hal_cmu_i2s_set_div(enum HAL_I2S_ID_T id, uint32_t div)
{
    return 0;
}

int hal_cmu_i2s_mclk_set_div(enum HAL_I2S_ID_T id, uint32_t div)
{
    return 0;
}

int hal_cmu_i2s_mclk_set_src(enum HAL_I2S_ID_T id, enum HAL_CMU_I2S_MCLK_SRC_T src)
{
    return 0;
}

int hal_cmu_i2s_trigger_sel(bool sys_i2s_en)
{
    return 0;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_module_init_state(void)
{
    hpcmu->BECO_CFG &= ~HPCMU_DSP_SLV_CLK_FORCE;

#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 3)
    hal_cmu_sys_periph_dma_cfg3_req_init();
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

#define DSP_IDLE_GATE    (1 << 1)

SRAM_TEXT_LOC
void hal_cmu_hifi4_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    //atuo clk config must  before wif
    //auto clk gate en
    hpcmu->MANUAL_GT &= ~( HPCMU_STATIC_MODE_HP_DSP |
                           HPCMU_STATIC_CKGT_SLEEP_EN);
    //auto clk gate after wfi
    hpcmu->RESERVED_10C |= DSP_IDLE_GATE;

    //skip m55 status, to do: move to system init
    hpcmu->CPU_IDLE_MSK |= HPCMU_HP_M55_IDLE_MASK;
    hpcmu->CPU_IDLE_MSK &= ~HPCMU_HP_DSP_IDLE_MASK;
    //allow hp switch to 32k
    hpcmu->SYS_CLK_CFG |= HPCMU_LP_NOPD_START_EN | HPCMU_LP_NOPD_MODE_EN;
    iomux_unlock(lock);

    hpcmu->HP2SYS_IRQ_SET = HPCMU_HP2SYS_DATA10_IND_SET;
}

static void hal_cmu_hifi4_sleep_signal_clear(void)
{
    hpcmu->HP2SYS_IRQ_CLR = HPCMU_HP2SYS_DATA10_IND_CLR;
}

__STATIC_FORCEINLINE int hal_cmu_hifi4_sleep_signal_get(void)
{
    return !!(hpcmu->HP2SYS_IRQ_SET & HPCMU_HP2SYS_DATA10_IND_SET);
}

static int hal_cmu_hifi4_in_sleep(void)
{
    uint32_t lock;
    uint32_t status;
    uint32_t debug_sel;

    lock = iomux_lock();
    debug_sel = GET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL);
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, 0xc);
    status = (cmu->SIMU_RES & (1 << 1));
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, debug_sel);
    iomux_unlock(lock);

    if (status == (1 << 1)) {
        return true;
    }

    return false;
}

static void hal_cmu_hifi4_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();

    cmu->CPU_IDLE_MSK |= CMU_DSP_NMI_INT;

    hpcmu->MANUAL_GT |= ( HPCMU_STATIC_MODE_HP_DSP |
                          HPCMU_STATIC_CKGT_SLEEP_EN);
    hpcmu->RESERVED_10C &= ~DSP_IDLE_GATE;

    hpcmu->SYS_CLK_CFG &= ~HPCMU_LP_NOPD_START_EN;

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

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_HP_DSP_CLR;
    }
#endif
}

static void hifi4_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_HP_DSP_CLR) == 0) {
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

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_HP_DSP_SET;

        hal_psc_sys_dsp_auto_power_down();
    }
#endif

    hal_cmu_hifi4_sleep_irq_deregister();
    hal_cmu_hifi4_wakeup_irq_register();
}

static void hal_cmu_hifi4_sleep_irq_register(void)
{
    IRQn_Type irq = HP2SYS_DATA10_IRQn;

    cmu->SYS2HP_MASK_SET = CMU_HP2SYS_DATA10_MSK_SET;

    NVIC_SetVector(irq, (uint32_t)hifi4_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_hifi4_sleep_irq_deregister(void)
{
    IRQn_Type irq = HP2SYS_DATA10_IRQn;

    cmu->SYS2HP_MASK_CLR = CMU_HP2SYS_DATA10_MSK_CLR;
    cmu->SYS2HP_MASK_CLR;

    NVIC_DisableIRQ(irq);
}

static void hal_cmu_hifi4_wakeup_irq_register(void)
{
    IRQn_Type irq = DSP_IRQn;

    NVIC_SetVector(irq, (uint32_t)hifi4_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_hifi4_wakeup_irq_deregister(void)
{
    IRQn_Type irq = DSP_IRQn;

    NVIC_DisableIRQ(irq);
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

#if !defined(CHIP_SUBSYS_M55C1) && !defined(CHIP_SUBSYS_DSP)
SRAM_TEXT_LOC
static uint32_t hal_cmu_get_m55c1_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->m55c1;
    if (req & SYS_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~SYS_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}

SRAM_TEXT_LOC
static uint32_t hal_cmu_get_hifi4c0_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->dspc0;
    if (req & SYS_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~SYS_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}

#ifndef ARM_CMNS
SRAM_TEXT_LOC
static void hal_cmu_update_sleep_status(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint8_t status;

    if (sleep_req_slot->m55c1 & SYS_CORE_SLEEP_VALID_FLAG) {
        status = sleep_status_slot->m55c1 & ~SYS_CORE_SLEEP_VALID_FLAG;
        if (status < mode) {
            status = mode;
        }
        sleep_status_slot->m55c1 = status | SYS_CORE_SLEEP_VALID_FLAG;
    }
    if (sleep_req_slot->dspc0 & SYS_CORE_SLEEP_VALID_FLAG) {
        status = sleep_status_slot->dspc0 & ~SYS_CORE_SLEEP_VALID_FLAG;
        if (status < mode) {
            status = mode;
        }
        sleep_status_slot->dspc0 = status | SYS_CORE_SLEEP_VALID_FLAG;
    }
}
#endif
#endif // !CHIP_SUBSYS_M55C1 && !CHIP_SUBSYS_DSP

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    for (uint32_t i = 0; i < (DSP_CORE_IRQ_CNT + 31) / 32; i++) {
        if (xthal_get_interrupt_extd(i) & xthal_get_intenable_extd(i)) {
            return -1;
        }
    }

#ifdef CORE_SLEEP_POWER_DOWN
    bool pd = false;


    if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        pd = true;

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
    cmu->DSP_WAKEUP_MASK4 = 0;

    cmu->DSP_WAKEUP_MASK0 = 0;
    cmu->DSP_WAKEUP_MASK1 = 0;
    cmu->DSP_WAKEUP_MASK2 = 0;
    cmu->DSP_WAKEUP_MASK3 = 0;
    cmu->DSP_WAKEUP_MASK4 = 0;
    cmu->DSP_WAKEUP_MASK2 = (1 << 1 |1 << 2);

//need move to hp power up
    hpcmu->M55C3_WAKEUP_MASK0 = 0;
    hpcmu->M55C3_WAKEUP_MASK1 = 0;
    hpcmu->M55C3_WAKEUP_MASK2 = 0;
    hpcmu->M55C3_WAKEUP_MASK3 = 0;

    hpcmu->DSP_WAKEUP_MASK0 = 0;
    hpcmu->DSP_WAKEUP_MASK1 = 0;
    hpcmu->DSP_WAKEUP_MASK2 = 0;
    hpcmu->DSP_WAKEUP_MASK3 = (1 << 23 |1 << 24);

    hal_cmu_hifi4_sleep_req_set(mode);

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        hal_sleep_core_power_down(true);
    } else
#endif
    {
        hal_cmu_hifi4_sleep_signal_set();
        XT_WAITI(XCHAL_EXCM_LEVEL);
        XT_RSYNC();
    }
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

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
    }
#endif

    return 0;
}
