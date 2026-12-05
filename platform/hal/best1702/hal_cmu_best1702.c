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
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_hpcmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_psc.h"
#include "hal_sec.h"
#include "hal_sleep.h"
#include "hal_sleep_core_pd.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_spiip_v1.h"
#include "cmsis_nvic.h"
#include "hwtimer_list.h"
#include "partition_ARMCM.h"
#include "pmu.h"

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
    CMU_DEBUG_REG_SEL_IDLE_STATE    = 0xC,
    CMU_DEBUG_REG_SEL_DEBUG         = 0xD,
    CMU_DEBUG_REG_SEL_M55C2_PC      = 0x12,
    CMU_DEBUG_REG_SEL_M55C2_LR      = 0x13,
    CMU_DEBUG_REG_SEL_M55C2_SP      = 0x14,
    CMU_DEBUG_REG_SEL_M55C3_PC      = 0x15,
    CMU_DEBUG_REG_SEL_M55C3_LR      = 0x16,
    CMU_DEBUG_REG_SEL_M55C3_SP      = 0x17,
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

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static struct SYS_CORE_SLEEP_SLOT_T * const sleep_req_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_REQUEST_PTR;

static struct SYS_CORE_SLEEP_SLOT_T * const sleep_status_slot = (struct SYS_CORE_SLEEP_SLOT_T *)SYS_CORE_SLEEP_STATUS_PTR;

static struct SPI_T * const POSSIBLY_UNUSED ispi = (struct SPI_T *)ISPI_BASE;

#ifdef RC_CLK_ENABLE
static bool BOOT_DATA_LOC rc_enabled =
    false;
#endif

static uint8_t cp_type_map;

static HWTIMER_ID dsp_pd_timer = NULL;

static HAL_CMU_BT_TRIGGER_HANDLER_T bt_trig_hdlr[HAL_CMU_BT_TRIGGER_SRC_QTY];

#if defined(M55C1_AS_MAIN_MCU)
static void hal_cmu_m55c0_sleep_irq_register(void);

static void hal_cmu_m55c0_sleep_irq_deregister(void);

static void hal_cmu_m55c0_wakeup_irq_register(void);

static void hal_cmu_m55c0_wakeup_irq_deregister(void);
#else
static void hal_cmu_m55c1_sleep_irq_register(void);

static void hal_cmu_m55c1_sleep_irq_deregister(void);

static void hal_cmu_m55c1_wakeup_irq_register(void);

static void hal_cmu_m55c1_wakeup_irq_deregister(void);
#endif

static void hal_cmu_m55c2_sleep_irq_register(void);

static void hal_cmu_m55c2_sleep_irq_deregister(void);

static void hal_cmu_m55c2_wakeup_irq_register(void);

static void hal_cmu_m55c2_wakeup_irq_deregister(void);

static void hal_cmu_m55c3_sleep_irq_register(void);

static void hal_cmu_m55c3_sleep_irq_deregister(void);

static void hal_cmu_m55c3_wakeup_irq_register(void);

static void hal_cmu_m55c3_wakeup_irq_deregister(void);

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
static const uint32_t m55_itcm_base[] = { SYS_M55C0_ITCM_START, SYS_M55C1_ITCM_START, SYS_M55C2_ITCM_START};
SRAM_RODATA_LOC
static const uint32_t m55_dtcm_base[] = { SYS_M55C0_DTCM_START, SYS_M55C1_DTCM_START, SYS_M55C2_DTCM_START};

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

#ifdef FLASH2_CTRL_BASE
    if (id == HAL_CMU_MOD_O_FLASH2) {
        hal_cmu_flash2_io_enable();
    }
#endif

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
            hal_psc_ram_ret_during_reset();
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

void hal_cmu_timer_select_clock(uint32_t timer_base, enum HAL_CMU_TIMER_CLOCK_T sel)
{
    uint32_t lock;
    volatile uint32_t *reg;
    uint32_t val;

    reg = &aoncmu->CLK_OUT;
    if (timer_base == AON_TIMER0_BASE) {
        val = (1 << (AON_CMU_SEL_TIMER_FAST_SHIFT + 0));
    } else if (timer_base == AON_TIMER1_BASE) {
        val = (1 << (AON_CMU_SEL_TIMER_FAST_SHIFT + 1));
    } else {
        reg = &cmu->PERIPH_CLK;
        if (timer_base == SYS_TIMER0_BASE) {
            val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 0));
        } else if (timer_base == SYS_TIMER1_BASE) {
            val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 1));
        } else if (timer_base == SYS_TIMER2_BASE) {
            val = (1 << (CMU_SEL_TIMER_FAST_SHIFT + 2));
        } else {
            return;
        }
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

#define BECO_CORE1_RST    (1 << 6)
void hal_cmu_beco_enable(void)
{
    cmu->BECO_CFG &= ~(CMU_BECO_BYPASS_CMD_BUF_CORE0 | CMU_BECO_BYPASS_CMD_BUF_CORE1 | CMU_BECO_BYPASS_CMD_BUF_CORE2);

#ifdef CHIP_SUBSYS_M55C1
    cmu->UCLK_ENABLE = SYS_UCLK_CP1;
    cmu->URESET_CLR  = SYS_URST_CP1;
#elif defined(CHIP_SUBSYS_M55C2)
    cmu->UCLK_ENABLE = SYS_UCLK_CP2;
    cmu->URESET_CLR  = SYS_URST_CP2;
#elif defined(CHIP_SUBSYS_M55C3)
    hpcmu->BECO_CFG &= ~HPCMU_HP_M55_CORE1_BECO_BYPASS_CMD_BUF_CORE;
    hpcmu->MANUAL_GT |= (HPCMU_MANUAL_GT_HP_BECO_CORE1 | HPCMU_STATIC_MODE_HP_BECO_CORE1);
    hpcmu->SOFT_RESET &= ~BECO_CORE1_RST;
    hpcmu->SOFT_RESET |= BECO_CORE1_RST;
#else
    cmu->UCLK_ENABLE = SYS_UCLK_CP0;
    cmu->URESET_CLR  = SYS_URST_CP0;
#endif
    aoncmu_reg_update_wait();
}

void hal_cmu_beco_disable(void)
{
#ifdef CHIP_SUBSYS_M55C1
    cmu->URESET_SET   = SYS_URST_CP1;
    cmu->UCLK_DISABLE = SYS_UCLK_CP1;
#elif defined(CHIP_SUBSYS_M55C2)
    cmu->URESET_SET   = SYS_URST_CP2;
    cmu->UCLK_DISABLE = SYS_UCLK_CP2;
#elif defined(CHIP_SUBSYS_M55C3)
    hpcmu->SOFT_RESET &= ~BECO_CORE1_RST;
    hpcmu->MANUAL_GT &= ~(HPCMU_MANUAL_GT_HP_BECO_CORE1 | HPCMU_STATIC_MODE_HP_BECO_CORE1);
#else
    cmu->URESET_SET   = SYS_URST_CP0;
    cmu->UCLK_DISABLE = SYS_UCLK_CP0;
#endif
}

void hal_cmu_rom_enable_pll(void)
{
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_BB);
    hal_cmu_sys_select_pll(HAL_CMU_PLL_BB);
    hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_SYS);
}

#ifdef ARM_CMSE
BOOT_BSS_LOC
static bool cmu_ns_running;

BOOT_TEXT_SRAM_LOC
int hal_cmu_ns_running(void)
{
    return cmu_ns_running;
}

void hal_cmu_set_ns_boot_param(void)
{
    cmu_ns_running = true;
}

#elif defined(ARM_CMNS)
BOOT_TEXT_FLASH_LOC
void hal_cmu_get_ns_boot_param(void)
{
}

#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{
    POSSIBLY_UNUSED enum HAL_CMU_PLL_T sys;

    hal_cmu_init_axi_pll_selection();

    sys = hal_cmu_get_axi_sys_pll();
#if !(defined(ULTRA_LOW_POWER) || defined(OSC_26M_X4_AUD2BB))
    hal_cmu_pll_enable(sys, HAL_CMU_PLL_USER_SYS);
#endif

    // Always select one flash pll -- CMU_PU_PLL_ENABLE will check flash pll sel as well
    enum HAL_CMU_PLL_T flash;
#ifdef ROM_BUILD
    flash = HAL_CMU_PLL_BB;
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

void hal_cmu_i2s_mclk_select_external(enum HAL_I2S_ID_T id)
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

void hal_cmu_i2s_mclk_select_internal(enum HAL_I2S_ID_T id)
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
    return 0;
}

int hal_cmu_sci_set_div(uint32_t div)
{
    uint32_t lock;

    if (div < 2) {
        return 1;
    }

    div -= 2;
    if ((div & (CMU_CFG_DIV_SCI_MASK >> CMU_CFG_DIV_SCI_SHIFT)) != div) {
        return 1;
    }

    lock = int_lock();
    cmu->I3C_CLK = SET_BITFIELD(cmu->I3C_CLK, CMU_CFG_DIV_SCI, div);
    int_unlock(lock);

    return 0;
}

int hal_cmu_sci_reset(bool reset)
{
    uint32_t lock;
    lock = int_lock();
    if (reset) {
        cmu->I3C_CLK &= ~CMU_SCI_EXT_RESETN;
    } else {
        cmu->I3C_CLK |= CMU_SCI_EXT_RESETN;
    }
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

void hal_cmu_spicam_clk_enable(uint32_t spicam_base)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_H_CAMSPI);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_CAMSPI);
}

void hal_cmu_spicam_clk_disable(uint32_t spicam_base)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_CAMSPI);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_CAMSPI);
}

int hal_cmu_camera_mclk_enable(uint32_t spicam_base, uint32_t freq_mhz)
{
    uint32_t lock;
    uint32_t sel = 0;
    uint32_t div = 0;
    uint32_t val = 0;
    uint32_t mask = 0;

    if (freq_mhz <= 0) {
        return 1;
    } else if (freq_mhz <= 24) {
        sel = 0;
        div = 24 / freq_mhz;
    } else if (freq_mhz <= 48) {
        sel = 1;
        div = 48 / freq_mhz;
    } else {
        return 2;
    }

    if (div > (CMU_CAM_SPI_MCLK_DIV_MASK >> CMU_CAM_SPI_MCLK_DIV_SHIFT) + 2) {
        return 3;
    }
    mask |= CMU_CAM_SPI_MCLK_SEL_DIV | CMU_CAM_SPI_MCLK_DIV_MASK;
    if (div < 2) {
        val &= ~CMU_CAM_SPI_MCLK_SEL_DIV;
    } else {
        val |= CMU_CAM_SPI_MCLK_DIV(div - 2) | CMU_CAM_SPI_MCLK_SEL_DIV;
    }
    mask |= CMU_CAM_SPI_MCLK_MUX_SEL;
    if (sel == 0) {
        val &= ~CMU_CAM_SPI_MCLK_MUX_SEL;
    } else if (sel == 1) {
        val |= CMU_CAM_SPI_MCLK_MUX_SEL;
    } else {
        return 12;
    }
    mask |= CMU_CAM_SPI_MCLK_CG_EN;
    val |= CMU_CAM_SPI_MCLK_CG_EN;

    lock = int_lock();
    cmu->PERIPH_CLK2 = (cmu->PERIPH_CLK2 & ~mask) | val;
    int_unlock(lock);

    return 0;
}

void hal_cmu_camera_mclk_disable(uint32_t spicam_base)
{
    uint32_t lock;

    lock = int_lock();
    cmu->PERIPH_CLK2 &= ~CMU_CAM_SPI_MCLK_CG_EN;
    int_unlock(lock);
}

int hal_cmu_spdif_clock_enable(enum HAL_SPDIF_ID_T id)
{
    uint32_t lock;
    uint32_t mask;

    if (id >= HAL_SPDIF_ID_QTY) {
        return 1;
    }

    mask = CMU_EN_CLK_PLL_SPDIF0;

    lock = int_lock();
    cmu->I2S1_CLK |= mask;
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

    mask = CMU_EN_CLK_PLL_SPDIF0;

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

int hal_cmu_qspi_set_div(uint32_t div)
{
    return 0;
}

int hal_cmu_qspi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq)
{
    return 0;
}

int hal_cmu_ispi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq)
{
    uint32_t lock;
    int ret = 0;

    lock = int_lock();
    if (freq == HAL_CMU_PERIPH_FREQ_26M) {
        cmu->SYS_DIV &= ~(CMU_SEL_OSCX2_SPI_ITN | CMU_SEL_OSCX4_SPI_ITN);
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) {
        cmu->SYS_DIV = (cmu->SYS_DIV & ~CMU_SEL_OSCX4_SPI_ITN) | CMU_SEL_OSCX2_SPI_ITN;
    } else {
        ret = 1;
    }
    int_unlock(lock);

    return ret;
}

void hal_cmu_rom_clock_init(void)
{
    aoncmu->AON_CLK |= AON_CMU_SEL_CLK_OSC |
        AON_CMU_SEL_USBPLL_CODEC | AON_CMU_EN_CLK_SPI_ARB;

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

    hal_cmu_osc_x8_enable();
}

void BOOT_TEXT_FLASH_LOC hal_cmu_osc_x8_enable(void)
{
#ifdef OSC_26M_X8_ENABLE
#ifdef RC_CLK_ENABLE
    if (!rc_enabled)
#endif
    {
        cmu->SYS_CLK_ENABLE1 = CMU_PU_OSCX8_SYS;
        // x2/x4 are derived from x8, and x2/x4 have been enabled
    }
    cmu->SYS_CLK_ENABLE1 = CMU_EN_OSCX8_SYS;
#endif
}

void hal_cmu_osc_x8_disable(void)
{
#ifdef OSC_26M_X8_ENABLE
    cmu->SYS_CLK_DISABLE1 = CMU_EN_OSCX8_SYS_CLR;
    cmu->SYS_CLK_DISABLE1 = CMU_PU_OSCX8_SYS_CLR;
#endif
}

#if defined(RC_CLK_ENABLE)
void hal_cmu_acquire_x2_x4_x8(void)
{
#ifndef ARM_CMNS
#ifdef OSC_26M_X8_ENABLE
    cmu->SYS_CLK_ENABLE1 = CMU_PU_OSCX8_SYS;
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE;
#elif defined(ANA_26M_X4_ENABLE)
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE;
#else
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE;
#endif
    hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
#endif // !ARM_CMNS

    rc_enabled = false;
}

void hal_cmu_release_x2_x4_x8(void)
{
#ifndef ARM_CMNS
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX2_DISABLE | CMU_PU_OSCX4_DISABLE;
    cmu->SYS_CLK_DISABLE1 = CMU_PU_OSCX8_SYS_CLR;
#endif // !ARM_CMNS

    rc_enabled = true;
}
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_module_init_state(void)
{
    hal_psc_core_init_ram_ret_mask();

#if !defined(ARM_CMNS)
    hal_cmu_sys_module_init();

#ifdef CORE_SLEEP_POWER_DOWN
    hal_cmu_set_wakeup_vector(SCB->VTOR);
    NVIC_SetResetHandler(hal_sleep_core_power_up);
#endif
#endif

    hal_cmu_main_module_init();

#if defined(M55C1_AS_MAIN_MCU)
    sleep_req_slot->m55c0 = 0;
    sleep_status_slot->m55c0 = 0;
#else
    sleep_req_slot->m55c1 = 0;
    sleep_status_slot->m55c1 = 0;
#endif
    sleep_req_slot->m55c2 = 0;
    sleep_req_slot->m55c3 = 0;
    sleep_req_slot->dspc0 = 0;
    sleep_status_slot->m55c2 = 0;
    sleep_status_slot->m55c3 = 0;
    sleep_status_slot->dspc0 = 0;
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

#if defined(M55C1_AS_MAIN_MCU)
SRAM_TEXT_LOC
void hal_cmu_m55c0_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();


    cmu->CPU_IDLE_GATE |= CMU_CPU0_IDLE_GATE_EN | CMU_CPU0_IDLE_FLAG |
        CMU_CPU0_SLP_GATE_EN | CMU_CPU0_SLP_FLAG | CMU_CPU0_DEEPSLEEP_EN;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_SET0 = CMU_M55C0_2_M55C1_DATA2_IND_SET;
}

static void hal_cmu_m55c0_sleep_signal_clear(void)
{
    cmu->M552DSP_IRQ_CLR0 = CMU_M55C0_2_M55C1_DATA2_IND_CLR;
}

__STATIC_FORCEINLINE int hal_cmu_m55c0_sleep_signal_get(void)
{
    return !!(cmu->M552DSP_IRQ_SET0 & CMU_M55C0_2_M55C1_DATA2_IND_SET);
}

#ifdef CHIP_ROLE_CP
SRAM_TEXT_LOC
#endif
int hal_cmu_m55c0_in_sleep(void)
{
    uint32_t status;

    status = (cmu->CPU_IDLE_GATE & (CMU_CPU0_IDLE_GATE | CMU_CPU0_SLP_GATE));
    if (status == (CMU_CPU0_IDLE_GATE | CMU_CPU0_SLP_GATE)) {
        return true;
    } else if (status & (CMU_CPU0_IDLE_GATE | CMU_CPU0_SLP_GATE)) {
        ASSERT(false, "%s: Bad m55c0 sleep status: 0x%08X (cur=0x%08X)", __func__, status, cmu->CPU_IDLE_GATE);
    }
    return false;
}

void hal_cmu_m55c0_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_GATE &= ~(CMU_CPU0_IDLE_GATE_EN | CMU_CPU0_IDLE_FLAG |
        CMU_CPU0_SLP_GATE_EN | CMU_CPU0_SLP_FLAG | CMU_CPU0_DEEPSLEEP_EN);
    iomux_unlock(lock);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE void hal_cmu_m55c0_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->m55c0 = mode | SYS_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->m55c0 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_m55c0_sleep_req_clear(void)
{
    sleep_req_slot->m55c0 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_m55c0_sleep_req_get(void)
{
    return sleep_req_slot->m55c0;
}

uint32_t hal_cmu_m55c0_sleep_status_get(void)
{
    return sleep_status_slot->m55c0;
}

static void m55c0_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->m55c0;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_m55c0_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_M55C0);

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_m55c0_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_m55c0_wakeup_irq_deregister();
    hal_cmu_m55c0_sleep_irq_register();
    hal_cmu_m55c0_wakeup_allow();

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        lock = int_lock();
        cmu->OCLK_MODE |= SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_CORE0DBG;
        int_unlock(lock);
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU0_CLR;
        aoncmu->GBL_RESET_CLR;
        cmu->OCLK_ENABLE = SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_CORE0DBG;
        cmu->ORESET_CLR = SYS_ORST_CORE0 | SYS_ORST_CORE0TCM | SYS_ORST_CORE0DBG;
        cmu->ORESET_CLR;
        __DSB();
        lock = int_lock();
        cmu->OCLK_MODE &= ~(SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_CORE0DBG);
        int_unlock(lock);
    }
#endif
}

static void m55c0_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCUCPU0_CLR) == 0) {
        hal_cmu_m55c0_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_m55c0_sleep_signal_get()) {
        return;
    }
    hal_cmu_m55c0_sleep_signal_clear();

    if (!hal_cmu_m55c0_in_sleep()) {
        return;
    }

    req = sleep_req_slot->m55c0;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_unlock(CP_TYPE_M55C0);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_m55c0_ram_pd_sleep();
    } else {
        hal_psc_m55c0_ram_ret_sleep();
    }
    iomux_unlock(lock);

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->OCLK_DISABLE = SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_CORE0DBG;
        // Change clock mode to manual after disabling it (to avoid CPU running if there is an IRQ)
        lock = int_lock();
        cmu->OCLK_MODE |= SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_CORE0DBG;
        int_unlock(lock);
        // Async reset can be set after clock is disabled
        // Never reset TCM (to avoid reset clear timing error)
        cmu->ORESET_SET = SYS_ORST_CORE0 | SYS_ORST_CORE0DBG;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU0_SET;
    }
#endif

    hal_cmu_m55c0_sleep_irq_deregister();
    hal_cmu_m55c0_wakeup_irq_register();
}

static void hal_cmu_m55c0_sleep_irq_register(void)
{
    IRQn_Type irq = M55C02M55C1_DATA2_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c0_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c0_sleep_irq_deregister(void)
{
    IRQn_Type irq = M55C02M55C1_DATA2_IRQn;

    NVIC_DisableIRQ(irq);
}

static void hal_cmu_m55c0_wakeup_irq_register(void)
{
    IRQn_Type irq = M55C0_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c0_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c0_wakeup_irq_deregister(void)
{
    IRQn_Type irq = M55C0_IRQn;

    NVIC_DisableIRQ(irq);
}

void hal_cmu_m55c0_sleep_register(void)
{
    hal_cmu_m55c0_sleep_signal_clear();
    hal_cmu_m55c0_sleep_irq_register();
    hal_cmu_m55c0_wakeup_irq_deregister();
    hal_cmu_cp_wake_lock(CP_TYPE_M55C0);
}

void hal_cmu_m55c0_sleep_deregister(void)
{
    hal_cmu_m55c0_sleep_irq_deregister();
    hal_cmu_m55c0_wakeup_irq_deregister();
    hal_cmu_m55c0_sleep_req_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_M55C0);
}
#else
SRAM_TEXT_LOC
void hal_cmu_m55c1_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_GATE |= CMU_CPU1_IDLE_GATE_EN | CMU_CPU1_IDLE_FLAG |
        CMU_CPU1_SLP_GATE_EN | CMU_CPU1_SLP_FLAG | CMU_CPU1_DEEPSLEEP_EN;
    iomux_unlock(lock);
    cmu->M552DSP_IRQ_SET0 = CMU_M55C1_2_M55C0_DATA2_IND_SET;
}

static void hal_cmu_m55c1_sleep_signal_clear(void)
{
    cmu->M552DSP_IRQ_CLR0 = CMU_M55C1_2_M55C0_DATA2_IND_CLR;
}

__STATIC_FORCEINLINE int hal_cmu_m55c1_sleep_signal_get(void)
{
    return !!(cmu->M552DSP_IRQ_SET0 & CMU_M55C1_2_M55C0_DATA2_IND_SET);
}

#ifdef CHIP_ROLE_CP
SRAM_TEXT_LOC
#endif
int hal_cmu_m55c1_in_sleep(void)
{
    uint32_t status;

    status = (cmu->CPU_IDLE_GATE & (CMU_CPU1_IDLE_GATE | CMU_CPU1_SLP_GATE));
    if (status == (CMU_CPU1_IDLE_GATE | CMU_CPU1_SLP_GATE)) {
        return true;
    } else if (status & (CMU_CPU1_IDLE_GATE | CMU_CPU1_SLP_GATE)) {
        ASSERT(false, "%s: Bad m55c1 sleep status: 0x%08X (cur=0x%08X)", __func__, status, cmu->CPU_IDLE_GATE);
    }
    return false;
}

void hal_cmu_m55c1_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_GATE &= ~(CMU_CPU1_IDLE_GATE_EN | CMU_CPU1_IDLE_FLAG |
        CMU_CPU1_SLP_GATE_EN | CMU_CPU1_SLP_FLAG | CMU_CPU1_DEEPSLEEP_EN);
    iomux_unlock(lock);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE void hal_cmu_m55c1_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->m55c1 = mode | SYS_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->m55c1 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_m55c1_sleep_req_clear(void)
{
    sleep_req_slot->m55c1 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_m55c1_sleep_req_get(void)
{
    return sleep_req_slot->m55c1;
}

uint32_t hal_cmu_m55c1_sleep_status_get(void)
{
    return sleep_status_slot->m55c1;
}

static void m55c1_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->m55c1;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_m55c1_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_M55C1);

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_m55c1_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_m55c1_wakeup_irq_deregister();
    hal_cmu_m55c1_sleep_irq_register();
    hal_cmu_m55c1_wakeup_allow();

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        lock = int_lock();
        cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
        int_unlock(lock);
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU1_CLR;
        aoncmu->GBL_RESET_CLR;
        cmu->UCLK_ENABLE = SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
        cmu->URESET_CLR = SYS_URST_CORE1 | SYS_URST_CORE1TCM | SYS_URST_CORE1DBG;
        cmu->URESET_CLR;
        __DSB();
        lock = int_lock();
        cmu->UCLK_MODE &= ~(SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG);
        int_unlock(lock);
    }
#endif
}

static void m55c1_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCUCPU1_CLR) == 0) {
        hal_cmu_m55c1_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_m55c1_sleep_signal_get()) {
        return;
    }
    hal_cmu_m55c1_sleep_signal_clear();

    if (!hal_cmu_m55c1_in_sleep()) {
        return;
    }

    req = sleep_req_slot->m55c1;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_unlock(CP_TYPE_M55C1);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_m55c1_ram_pd_sleep();
    } else {
        hal_psc_m55c1_ram_ret_sleep();
    }
    iomux_unlock(lock);

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->UCLK_DISABLE = SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
        // Change clock mode to manual after disabling it (to avoid CPU running if there is an IRQ)
        lock = int_lock();
        cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
        int_unlock(lock);
        // Async reset can be set after clock is disabled
        // Never reset TCM (to avoid reset clear timing error)
        cmu->URESET_SET = SYS_URST_CORE1 | SYS_URST_CORE1DBG;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU1_SET;
    }
#endif

    hal_cmu_m55c1_sleep_irq_deregister();
    hal_cmu_m55c1_wakeup_irq_register();
}

static void hal_cmu_m55c1_sleep_irq_register(void)
{
    IRQn_Type irq = M55C12M55C0_DATA2_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c1_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c1_sleep_irq_deregister(void)
{
    IRQn_Type irq = M55C12M55C0_DATA2_IRQn;

    NVIC_DisableIRQ(irq);
}

static void hal_cmu_m55c1_wakeup_irq_register(void)
{
    IRQn_Type irq = M55C1_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c1_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c1_wakeup_irq_deregister(void)
{
    IRQn_Type irq = M55C1_IRQn;

    NVIC_DisableIRQ(irq);
}

void hal_cmu_m55c1_sleep_register(void)
{
    hal_cmu_m55c1_sleep_signal_clear();
    hal_cmu_m55c1_sleep_irq_register();
    hal_cmu_m55c1_wakeup_irq_deregister();
    hal_cmu_cp_wake_lock(CP_TYPE_M55C1);
}

void hal_cmu_m55c1_sleep_deregister(void)
{
    hal_cmu_m55c1_sleep_irq_deregister();
    hal_cmu_m55c1_wakeup_irq_deregister();
    hal_cmu_m55c1_sleep_req_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_M55C1);
}
#endif

SRAM_TEXT_LOC
void hal_cmu_m55c2_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_GATE |= CMU_CPU2_IDLE_GATE_EN | CMU_CPU2_IDLE_FLAG |
        CMU_CPU2_SLP_GATE_EN | CMU_CPU2_SLP_FLAG | CMU_CPU2_DEEPSLEEP_EN;
    iomux_unlock(lock);
#if defined(M55C1_AS_MAIN_MCU)
    cmu->M55C22M55C1_IRQ_SET = CMU_M55C2_2_M55C1_DATA2_IND_SET;
#else
    cmu->M55C22M55C1_IRQ_SET = CMU_M55C2_2_M55C0_DATA2_IND_SET;
#endif
}

static void hal_cmu_m55c2_sleep_signal_clear(void)
{
#if defined(M55C1_AS_MAIN_MCU)
    cmu->M55C22M55C1_IRQ_CLR = CMU_M55C2_2_M55C1_DATA2_IND_CLR;
#else
    cmu->M55C22M55C1_IRQ_CLR = CMU_M55C2_2_M55C0_DATA2_IND_CLR;
#endif
}

__STATIC_FORCEINLINE int hal_cmu_m55c2_sleep_signal_get(void)
{
#if defined(M55C1_AS_MAIN_MCU)
    return !!(cmu->M55C22M55C1_IRQ_SET & CMU_M55C2_2_M55C1_DATA2_IND_SET);
#else
    return !!(cmu->M55C22M55C1_IRQ_SET & CMU_M55C2_2_M55C0_DATA2_IND_SET);
#endif
}

#ifdef CHIP_ROLE_CP
SRAM_TEXT_LOC
#endif
int hal_cmu_m55c2_in_sleep(void)
{
    uint32_t status;

    status = (cmu->CPU_IDLE_GATE & (CMU_CPU2_IDLE_GATE | CMU_CPU2_SLP_GATE));
    if (status == (CMU_CPU2_IDLE_GATE | CMU_CPU2_SLP_GATE)) {
        return true;
    } else if (status & (CMU_CPU2_IDLE_GATE | CMU_CPU2_SLP_GATE)) {
        ASSERT(false, "%s: Bad m55c2 sleep status: 0x%08X (cur=0x%08X)", __func__, status, cmu->CPU_IDLE_GATE);
    }
    return false;
}

void hal_cmu_m55c2_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();
    cmu->CPU_IDLE_GATE &= ~(CMU_CPU2_IDLE_GATE_EN | CMU_CPU2_IDLE_FLAG |
        CMU_CPU2_SLP_GATE_EN | CMU_CPU2_SLP_FLAG | CMU_CPU2_DEEPSLEEP_EN);
    iomux_unlock(lock);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE void hal_cmu_m55c2_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->m55c2 = mode | SYS_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->m55c2 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_m55c2_sleep_req_clear(void)
{
    sleep_req_slot->m55c2 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_m55c2_sleep_req_get(void)
{
    return sleep_req_slot->m55c2;
}

uint32_t hal_cmu_m55c2_sleep_status_get(void)
{
    return sleep_status_slot->m55c2;
}

static void m55c2_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->m55c2;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_m55c2_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_M55C2);

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_m55c2_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_m55c2_wakeup_irq_deregister();
    hal_cmu_m55c2_sleep_irq_register();
    hal_cmu_m55c2_wakeup_allow();

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        lock = int_lock();
        cmu->UCLK_MODE |= SYS_UCLK_CORE2 | SYS_UCLK_CORE2TCM | SYS_UCLK_CORE2DBG;
        int_unlock(lock);
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU2_CLR;
        aoncmu->GBL_RESET_CLR;
        cmu->UCLK_ENABLE = SYS_UCLK_CORE2 | SYS_UCLK_CORE2TCM | SYS_UCLK_CORE2DBG;
        cmu->URESET_CLR = SYS_URST_CORE2 | SYS_URST_CORE2TCM | SYS_URST_CORE2DBG;
        cmu->URESET_CLR;
        __DSB();
        lock = int_lock();
        cmu->UCLK_MODE &= ~(SYS_UCLK_CORE2 | SYS_UCLK_CORE2TCM | SYS_UCLK_CORE2DBG);
        int_unlock(lock);
    }
#endif
}

static void m55c2_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCUCPU2_CLR) == 0) {
        hal_cmu_m55c2_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_m55c2_sleep_signal_get()) {
        return;
    }
    hal_cmu_m55c2_sleep_signal_clear();

    if (!hal_cmu_m55c2_in_sleep()) {
        return;
    }

    req = sleep_req_slot->m55c2;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_unlock(CP_TYPE_M55C2);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_m55c2_ram_pd_sleep();
    } else {
        hal_psc_m55c2_ram_ret_sleep();
    }
    iomux_unlock(lock);

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->UCLK_DISABLE = SYS_UCLK_CORE2 | SYS_UCLK_CORE2TCM | SYS_UCLK_CORE2DBG;
        // Change clock mode to manual after disabling it (to avoid CPU running if there is an IRQ)
        lock = int_lock();
        cmu->UCLK_MODE |= SYS_UCLK_CORE2 | SYS_UCLK_CORE2TCM | SYS_UCLK_CORE2DBG;
        int_unlock(lock);
        // Async reset can be set after clock is disabled
        // Never reset TCM (to avoid reset clear timing error)
        cmu->URESET_SET = SYS_URST_CORE2 | SYS_URST_CORE2DBG;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU2_SET;
    }
#endif

    hal_cmu_m55c2_sleep_irq_deregister();
    hal_cmu_m55c2_wakeup_irq_register();
}

static void hal_cmu_m55c2_sleep_irq_register(void)
{
#if defined(M55C1_AS_MAIN_MCU)
    IRQn_Type irq = M55C22M55C1_DATA2_IRQn;
#else
    IRQn_Type irq = M55C22M55C0_DATA2_IRQn;
#endif

    NVIC_SetVector(irq, (uint32_t)m55c2_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c2_sleep_irq_deregister(void)
{
#if defined(M55C1_AS_MAIN_MCU)
    IRQn_Type irq = M55C22M55C1_DATA2_IRQn;
#else
    IRQn_Type irq = M55C22M55C0_DATA2_IRQn;
#endif
    NVIC_DisableIRQ(irq);
}

static void hal_cmu_m55c2_wakeup_irq_register(void)
{
    IRQn_Type irq = M55C2_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c2_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c2_wakeup_irq_deregister(void)
{
    IRQn_Type irq = M55C2_IRQn;

    NVIC_DisableIRQ(irq);
}

void hal_cmu_m55c2_sleep_register(void)
{
    hal_cmu_m55c2_sleep_signal_clear();
    hal_cmu_m55c2_sleep_irq_register();
    hal_cmu_m55c2_wakeup_irq_deregister();
    hal_cmu_cp_wake_lock(CP_TYPE_M55C2);
}

void hal_cmu_m55c2_sleep_deregister(void)
{
    hal_cmu_m55c2_sleep_irq_deregister();
    hal_cmu_m55c2_wakeup_irq_deregister();
    hal_cmu_m55c2_sleep_req_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_M55C2);
}


#define M55CORE3_IDLE_GATE    (1 << 0)

SRAM_TEXT_LOC
void hal_cmu_m55c3_sleep_signal_set(void)
{
    uint32_t lock;

    lock = iomux_lock();
    //cmu->CPU_IDLE_GATE |= CMU_CPU1_IDLE_GATE_EN | CMU_CPU1_IDLE_FLAG |
    //    CMU_CPU1_SLP_GATE_EN | CMU_CPU1_SLP_FLAG | CMU_CPU1_DEEPSLEEP_EN;
    hpcmu->MANUAL_GT &= ~( HPCMU_STATIC_MODE_HP_M55_CORE1 |
        HPCMU_STATIC_MODE_HP_M55_CORE1_DBG | HPCMU_STATIC_MODE_HP_BECO_CORE1 |
        HPCMU_STATIC_CKGT_SLEEP_EN);
    hpcmu->RESERVED_10C |= M55CORE3_IDLE_GATE;


    hpcmu->CPU_IDLE_MSK |= HPCMU_HP_DSP_IDLE_MASK;
    hpcmu->SYS_CLK_CFG |= HPCMU_LP_NOPD_START_EN | HPCMU_LP_NOPD_MODE_EN;
    iomux_unlock(lock);
    hpcmu->HP2SYS_IRQ_SET = HPCMU_HP2SYS_DATA6_IND_SET;
}

static void hal_cmu_m55c3_sleep_signal_clear(void)
{
    hpcmu->HP2SYS_IRQ_CLR = HPCMU_HP2SYS_DATA6_IND_CLR;
    hpcmu->HP2SYS_IRQ_CLR;
    __DSB();
}

__STATIC_FORCEINLINE int hal_cmu_m55c3_sleep_signal_get(void)
{
    return !!(hpcmu->HP2SYS_IRQ_SET & HPCMU_HP2SYS_DATA6_IND_SET);
}

#ifdef CHIP_ROLE_CP
SRAM_TEXT_LOC
#endif
int hal_cmu_m55c3_in_sleep(void)
{
    uint32_t status;
    uint32_t debug_sel;

    debug_sel = GET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL);
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, 0xc);
    status = (cmu->SIMU_RES & (1 << 5));
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, debug_sel);

    if (status == (1 << 5)) {
        return true;
    } //else if (status & (CMU_CPU1_IDLE_GATE | CMU_CPU1_SLP_GATE)) {
    //    ASSERT(false, "%s: Bad m55c1 sleep status: 0x%08X (cur=0x%08X)", __func__, status, cmu->CPU_IDLE_GATE);
    //}
    return false;
}

void hal_cmu_m55c3_wakeup_allow(void)
{
    uint32_t lock;

    lock = iomux_lock();
    hpcmu->MANUAL_GT |= ( HPCMU_STATIC_MODE_HP_M55_CORE1 |
        HPCMU_STATIC_MODE_HP_M55_CORE1_DBG | HPCMU_STATIC_MODE_HP_BECO_CORE1 |
        HPCMU_STATIC_CKGT_SLEEP_EN);
    hpcmu->RESERVED_10C &= ~M55CORE3_IDLE_GATE;
    hpcmu->SYS_CLK_CFG &= ~HPCMU_LP_NOPD_START_EN;

    iomux_unlock(lock);
}

POSSIBLY_UNUSED
__STATIC_FORCEINLINE void hal_cmu_m55c3_sleep_req_set(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    sleep_req_slot->m55c3 = mode | SYS_CORE_SLEEP_VALID_FLAG;
    sleep_status_slot->m55c3 = 0;
    __DSB();
}

__STATIC_FORCEINLINE void hal_cmu_m55c3_sleep_req_clear(void)
{
    sleep_req_slot->m55c3 = 0;
    __DSB();
}

SRAM_TEXT_LOC
uint32_t hal_cmu_m55c3_sleep_req_get(void)
{
    return sleep_req_slot->m55c3;
}

uint32_t hal_cmu_m55c3_sleep_status_get(void)
{
    return sleep_status_slot->m55c3;
}

static void m55c3_wakeup_handler(void)
{
    uint8_t req;
    uint32_t lock;

    req = sleep_req_slot->m55c3;
    if (req == 0) {
        // Core has been disabled
        hal_cmu_m55c3_wakeup_irq_deregister();
        return;
    }
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_M55C3);

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        // Wait until hp main state idle
        uint32_t start_time = hal_sys_timer_get();
        while (!hal_psc_hp_main_state_idle())
        {
            if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
                break;
            }
        }
        ASSERT(hal_psc_hp_main_state_idle() == 1, "C3 Wakeup: Hp main state not idle");
    }

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_m55c3_ram_pd_wakeup();
        iomux_unlock(lock);
    } else {
        hal_psc_m55c3_ram_ret_wakeup();
    }

    hal_cmu_m55c3_wakeup_irq_deregister();
    hal_cmu_m55c3_sleep_irq_register();
    if (req != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_cmu_m55c3_wakeup_allow();
    }

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->XCLK_ENABLE = SYS_XCLK_CORE3;
        cmu->XRESET_CLR = SYS_XRST_CORE3;
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_HP_M55_CORE3_CLR;
    }
#endif
}

static void m55c3_sleep_handler(void)
{
    uint8_t req;
    uint32_t lock;

    if ((aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_HP_M55_CORE3_CLR) == 0) {
        hal_cmu_m55c3_sleep_irq_deregister();
        return;
    }

    if (!hal_cmu_m55c3_sleep_signal_get()) {
        return;
    }
    hal_cmu_m55c3_sleep_signal_clear();

    if (!hal_cmu_m55c3_in_sleep()) {
        return;
    }

    req = sleep_req_slot->m55c3;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep req: 0x%X", __func__, req);

    //TRACE(0, "%s: req=0x%02X", __func__, req);

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_unlock(CP_TYPE_M55C3);

    lock = iomux_lock();
    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        hal_psc_m55c3_ram_pd_sleep();
    } else {
        hal_psc_m55c3_ram_ret_sleep();
    }
    iomux_unlock(lock);

#if 1 //def CP_SLEEP_RESET
    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        cmu->XCLK_DISABLE = SYS_XCLK_CORE3;
        cmu->XRESET_SET = SYS_XRST_CORE3;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_HP_M55_CORE3_SET;

        hal_psc_hp_auto_power_down();
    }
#endif

    hal_cmu_m55c3_sleep_irq_deregister();
    hal_cmu_m55c3_wakeup_irq_register();
}

static void hal_cmu_m55c3_sleep_irq_register(void)
{
    IRQn_Type irq = HP2SYS_DATA6_IRQn;

    cmu->SYS2HP_MASK_SET = CMU_HP2SYS_DATA6_MSK_SET;
    NVIC_SetVector(irq, (uint32_t)m55c3_sleep_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c3_sleep_irq_deregister(void)
{
    IRQn_Type irq = HP2SYS_DATA6_IRQn;

    NVIC_DisableIRQ(irq);
}

static void hal_cmu_m55c3_wakeup_irq_register(void)
{
    IRQn_Type irq = M55C3_IRQn;

    NVIC_SetVector(irq, (uint32_t)m55c3_wakeup_handler);
    NVIC_SetPriority(irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq);
    NVIC_EnableIRQ(irq);
}

static void hal_cmu_m55c3_wakeup_irq_deregister(void)
{
    IRQn_Type irq = M55C3_IRQn;

    NVIC_DisableIRQ(irq);
}

void hal_cmu_m55c3_sleep_register(void)
{
    hal_cmu_m55c3_sleep_signal_clear();
    hal_cmu_m55c3_sleep_irq_register();
    hal_cmu_m55c3_wakeup_irq_deregister();
    hal_cmu_cp_wake_lock(CP_TYPE_M55C3);
}

void hal_cmu_m55c3_sleep_deregister(void)
{
    hal_cmu_m55c3_sleep_irq_deregister();
    hal_cmu_m55c3_wakeup_irq_deregister();
    hal_cmu_m55c3_sleep_req_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_M55C3);
}

void hal_cmu_cp_subsys_enable(uint32_t sp)
{
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

#ifdef M55C1_AS_MAIN_MCU
    hal_psc_sys_m55_enable();
    hal_cmu_m55_clock_enable();
    hal_cmu_m55_reset_clear();
    hal_cmu_m55_cpu_reset_clear(cfg_addr);

    hal_cmu_m55c0_qos_init();
#else
    hal_psc_sys_m55c1_enable();
    hal_cmu_m55c1_clock_enable();
    hal_cmu_m55c1_reset_clear();
    hal_cmu_m55c1_cpu_reset_clear(cfg_addr);

    hal_cmu_m55c1_qos_init();
#endif
}

void hal_cmu_cp_subsys_disable(void)
{
#ifdef M55C1_AS_MAIN_MCU
    hal_cmu_m55_reset_set();
    hal_cmu_m55_clock_disable();
    hal_psc_sys_m55_disable();
#else
    hal_cmu_m55c1_reset_set();
    hal_cmu_m55c1_clock_disable();
    hal_psc_sys_m55c1_disable();
#endif
}

void hal_cmu_cp_subsys1_enable(uint32_t sp)
{
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    hal_psc_sys_m55c2_enable();
    hal_cmu_m55c2_clock_enable();
    hal_cmu_m55c2_reset_clear();
    hal_cmu_m55c2_cpu_reset_clear(cfg_addr);

    hal_cmu_m55c2_qos_init();
}

void hal_cmu_cp_subsys1_disable(void)
{
    hal_cmu_m55c2_reset_set();
    hal_cmu_m55c2_clock_disable();
    hal_psc_sys_m55c2_disable();
}

void hal_cmu_cp_subsys2_enable(uint32_t sp)
{
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    hal_psc_sys_m55c3_enable();
    hal_cmu_m55c3_clock_enable();
    hal_cmu_m55c3_reset_clear();
    hal_cmu_m55c3_cpu_reset_clear(cfg_addr);
}

void hal_cmu_cp_subsys2_disable(void)
{
    hal_cmu_m55c3_reset_set();
    hal_cmu_m55c3_clock_disable();
    hal_psc_sys_m55c3_disable();
}

void hal_cmu_cp_start_cpu(uint32_t sp, uint32_t entry)
{
    struct CORE_STARTUP_CFG_T * cp_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    cp_cfg = (struct CORE_STARTUP_CFG_T *)cp_addr_cpu_to_dev(cfg_addr);

    cp_cfg->stack = cp_addr_dev_to_cpu(sp);
    cp_cfg->reset_hdlr = entry | 1;
    __DSB();

#ifdef M55C1_AS_MAIN_MCU
    hal_cmu_m55_start_cpu();
#else
    hal_cmu_m55c1_start_cpu();
#endif
}

void hal_cmu_cp1_start_cpu(uint32_t sp, uint32_t entry)
{
    struct CORE_STARTUP_CFG_T * cp_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    cp_cfg = (struct CORE_STARTUP_CFG_T *)cp1_addr_cpu_to_dev(cfg_addr);

    cp_cfg->stack = cp1_addr_dev_to_cpu(sp);
    cp_cfg->reset_hdlr = entry | 1;
    __DSB();

    hal_cmu_m55c2_start_cpu();
}

void hal_cmu_cp2_start_cpu(uint32_t sp, uint32_t entry)
{
    struct CORE_STARTUP_CFG_T * cp_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    cp_cfg = (struct CORE_STARTUP_CFG_T *)(cfg_addr);

    cp_cfg->stack = sp;
    cp_cfg->reset_hdlr = entry | 1;
    __DSB();
    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
    hal_cmu_m55c3_start_cpu();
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

    //TRACE(0, "%s: req=0x%02X tick:%d", __func__, req, hal_sys_timer_get());

    req &= ~SYS_CORE_SLEEP_VALID_FLAG;

    hal_cmu_cp_wake_lock(CP_TYPE_DSPC0);

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        // Wait until hp main state idle
        uint32_t start_time = hal_sys_timer_get();
        while (!hal_psc_hp_dsp_state_idle()){
            if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
                break;
            }
        }
        ASSERT(hal_psc_hp_dsp_state_idle(), "hifi4 Wakeup: Hp main state not idle");
    }

    if (req == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        lock = iomux_lock();
        hal_psc_hifi4_ram_pd_wakeup();
        iomux_unlock(lock);
    }

    hal_cmu_hifi4_wakeup_irq_deregister();
    hal_cmu_hifi4_sleep_irq_register();
    hal_cmu_hifi4_wakeup_allow();

    if (req >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
        hal_cmu_hp_dsp_ram_pd_cfg(false);
        cmu->XCLK_ENABLE = SYS_XCLK_DSP0;
        cmu->XRESET_CLR = SYS_XRST_DSP0;
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_HP_DSP_CLR;
    } else {
        lock = int_lock();
        cmu->CPU_IDLE_MSK |= CMU_DSP_NMI_INT;
        int_unlock(lock);
    }
}

static void dsp_pd_timer_handler(void *param)
{
    hal_cmu_hifi4_wakeup_irq_register();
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

    hal_cmu_hifi4_sleep_irq_deregister();

    req = sleep_req_slot->dspc0;
    ASSERT((req & SYS_CORE_SLEEP_VALID_FLAG), "%s: Bad sleep sleep_req_slot:%p req: 0x%X", __func__, sleep_req_slot,req);

    //TRACE(0, "%s: sleep_req_slot=:%p req=0x%02X tick:%d", __func__, sleep_req_slot, req, hal_sys_timer_get());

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
        enum E_HWTIMER_T ret;

        cmu->XCLK_DISABLE = SYS_XCLK_DSP0;
        cmu->XRESET_SET = SYS_XRST_DSP0;
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_HP_DSP_SET;
        hal_cmu_hp_dsp_ram_pd_cfg(true);
        hal_psc_sys_dsp_auto_power_down();

        if (!dsp_pd_timer) {
            dsp_pd_timer = hwtimer_alloc(dsp_pd_timer_handler, NULL);
        }
        ASSERT(dsp_pd_timer, "Failed to alloc dsp pd timer");
        // Wait at least 2 32K-clock cycles
        ret = hwtimer_start(dsp_pd_timer, 4);
        ASSERT(ret == E_HWTIMER_OK, "Failed to start dsp pd timer: %d", ret);
    } else {
        hal_cmu_hifi4_wakeup_irq_register();
    }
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
    if (dsp_pd_timer) {
        hwtimer_stop(dsp_pd_timer);
        // No need to free
    }
    hal_cmu_hifi4_sleep_irq_deregister();
    hal_cmu_hifi4_wakeup_irq_deregister();
    hal_cmu_hifi4_sleep_req_clear();
    hal_cmu_hifi4_wakeup_allow_signal_clear();
    hal_cmu_cp_wake_unlock(CP_TYPE_DSPC0);
}

#if !defined(CHIP_SUBSYS_DSP)
#if defined(M55C1_AS_MAIN_MCU)
SRAM_TEXT_LOC
uint32_t hal_cmu_get_m55c0_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->m55c0;
    if (req & SYS_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~SYS_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}
#else
SRAM_TEXT_LOC
uint32_t hal_cmu_get_m55c1_sleep_mode(void)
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
#endif

SRAM_TEXT_LOC
uint32_t hal_cmu_get_m55c2_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->m55c2;
    if (req & SYS_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~SYS_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}

SRAM_TEXT_LOC
uint32_t hal_cmu_get_m55c3_sleep_mode(void)
{
    uint8_t req;
    uint8_t final;

    req = sleep_req_slot->m55c3;
    if (req & SYS_CORE_SLEEP_VALID_FLAG) {
        final = (req & ~SYS_CORE_SLEEP_VALID_FLAG);
    } else {
        final = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD;
    }

    return final;
}


SRAM_TEXT_LOC
uint32_t hal_cmu_get_hifi4c0_sleep_mode(void)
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
void hal_cmu_update_sleep_status(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    uint8_t status;

#if defined(M55C1_AS_MAIN_MCU)
    if (sleep_req_slot->m55c0 & SYS_CORE_SLEEP_VALID_FLAG) {
        status = sleep_status_slot->m55c0 & ~SYS_CORE_SLEEP_VALID_FLAG;
        if (status < mode) {
            status = mode;
        }
        sleep_status_slot->m55c0 = status | SYS_CORE_SLEEP_VALID_FLAG;
    }
#else
    if (sleep_req_slot->m55c1 & SYS_CORE_SLEEP_VALID_FLAG) {
        status = sleep_status_slot->m55c1 & ~SYS_CORE_SLEEP_VALID_FLAG;
        if (status < mode) {
            status = mode;
        }
        sleep_status_slot->m55c1 = status | SYS_CORE_SLEEP_VALID_FLAG;
    }
#endif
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

#ifndef NO_CMU_SLEEP
#ifdef CHIP_ROLE_CP

static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_cp(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef CORE_SLEEP_POWER_DOWN
#ifdef CHIP_SUBSYS_M55C3
    struct SAVED_HPCMU_REGS_T hpcmu_regs;
#endif
    uint32_t cpu_regs[60];
    bool pd = false;

    if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        pd = true;
        NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));
#ifdef CHIP_SUBSYS_M55C3
        save_hp_cmu_regs(&hpcmu_regs);
#endif
    }
#endif

    // Setup wakeup mask
    uint32_t wake_mask[5];
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
    wake_mask[3] = NVIC->ISER[3];
    wake_mask[4] = NVIC->ISER[4];

#ifdef CHIP_SUBSYS_M55C1
    cmu->M55C1_WAKEUP_MASK0 = wake_mask[0];
    cmu->M55C1_WAKEUP_MASK1 = wake_mask[1];
    cmu->M55C1_WAKEUP_MASK2 = wake_mask[2];
    cmu->M55C1_WAKEUP_MASK3 = wake_mask[3];
    cmu->M55C1_WAKEUP_MASK4 = wake_mask[4];

    hal_cmu_m55c1_sleep_req_set(mode);
#elif defined(CHIP_SUBSYS_M55C2)
    cmu->M55C2_WAKEUP_MASK0 = wake_mask[0];
    cmu->M55C2_WAKEUP_MASK1 = wake_mask[1];
    cmu->M55C2_WAKEUP_MASK2 = wake_mask[2];
    cmu->M55C2_WAKEUP_MASK3 = wake_mask[3];
    cmu->M55C2_WAKEUP_MASK4 = wake_mask[4];

    hal_cmu_m55c2_sleep_req_set(mode);
#elif defined(CHIP_SUBSYS_M55C3)
    hpcmu->M55C3_WAKEUP_MASK0 = wake_mask[0];
    hpcmu->M55C3_WAKEUP_MASK1 = wake_mask[1];
    hpcmu->M55C3_WAKEUP_MASK2 = wake_mask[2];
    hpcmu->M55C3_WAKEUP_MASK3 = wake_mask[3];
    cmu->M55C3_WAKEUP_MASK = wake_mask[0];
    cmu->M55C3_WAKEUP_MASK1 = wake_mask[1];
    cmu->M55C3_WAKEUP_MASK2 = wake_mask[2];
    cmu->M55C3_WAKEUP_MASK3 = wake_mask[3];

    hpcmu->DSP_WAKEUP_MASK0 = 0;
    hpcmu->DSP_WAKEUP_MASK1 = 0;
    hpcmu->DSP_WAKEUP_MASK2 = 0;
    hpcmu->DSP_WAKEUP_MASK3 = 0;

    hal_cmu_m55c3_sleep_req_set(mode);
#else //CHIP_SUBSYS_M55C0
    cmu->WAKEUP_MASK0 = wake_mask[0];
    cmu->WAKEUP_MASK1 = wake_mask[1];
    cmu->WAKEUP_MASK2 = wake_mask[2];
    cmu->WAKEUP_MASK3 = wake_mask[3];
    cmu->WAKEUP_MASK4 = wake_mask[4];

    hal_cmu_m55c0_sleep_req_set(mode);
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        hal_sleep_core_power_down(true);
    } else
#endif
    {
#ifdef CHIP_SUBSYS_M55C1
        hal_cmu_m55c1_sleep_signal_set();
#elif defined(CHIP_SUBSYS_M55C2)
        hal_cmu_m55c2_sleep_signal_set();
#elif defined(CHIP_SUBSYS_M55C3)
        hal_cmu_m55c3_sleep_signal_set();
#else
        hal_cmu_m55c0_sleep_signal_set();
#endif
        SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
        __DSB();
        __WFI();
#ifdef CHIP_SUBSYS_M55C1
        while (hal_cmu_m55c1_in_sleep()) {
            // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
            // Waiting M55C0 to handle M55C2 wakeup IRQ
        }
#elif defined(CHIP_SUBSYS_M55C2)
        while (hal_cmu_m55c2_in_sleep()) {
            // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
            // Waiting M55C0 to handle M55C2 wakeup IRQ
        }
#elif defined(CHIP_SUBSYS_M55C3)
        while (hal_cmu_m55c3_in_sleep()) {
            // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
            // Waiting M55C0 to handle M55C3 wakeup IRQ
        }
#else
        while (hal_cmu_m55c0_in_sleep()) {
            // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
            // Waiting M55C0 to handle M55C1 wakeup IRQ
        }
#endif
    }

    // Wait until main cpu ack the sleep request
    uint32_t start_time = hal_sys_timer_get();
#ifdef CHIP_SUBSYS_M55C1
    while (hal_cmu_m55c1_sleep_signal_get())
#elif defined(CHIP_SUBSYS_M55C2)
    while (hal_cmu_m55c2_sleep_signal_get())
#elif defined(CHIP_SUBSYS_M55C3)
    while (hal_cmu_m55c3_sleep_signal_get())
#else
    while (hal_cmu_m55c0_sleep_signal_get())
#endif
    {
        if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
            break;
        }
    }
#ifdef CHIP_SUBSYS_M55C1
    ASSERT(hal_cmu_m55c1_sleep_signal_get() == 0, "LPU_SLEEP: Failed to wait main cpu ack");
    hal_cmu_m55c1_sleep_req_clear();
#elif defined(CHIP_SUBSYS_M55C2)
    ASSERT(hal_cmu_m55c2_sleep_signal_get() == 0, "LPU_SLEEP: Failed to wait main cpu ack");
    hal_cmu_m55c2_sleep_req_clear();
#elif defined(CHIP_SUBSYS_M55C3)
    ASSERT(hal_cmu_m55c3_sleep_signal_get() == 0, "LPU_SLEEP: Failed to wait main cpu ack");
    hal_cmu_m55c3_sleep_req_clear();
#else
    ASSERT(hal_cmu_m55c0_sleep_signal_get() == 0, "LPU_SLEEP: Failed to wait main cpu ack");
    hal_cmu_m55c0_sleep_req_clear();
#endif

#ifdef CORE_SLEEP_POWER_DOWN
    if (pd) {
        NVIC_PowerDownWakeup(cpu_regs, ARRAY_SIZE(cpu_regs));
#ifdef CHIP_SUBSYS_M55C3
        restore_hp_cmu_regs(&hpcmu_regs);
#endif	
    }
#endif

    return 0;
}

#else // !CHIP_ROLE_CP

#ifdef CORE_SLEEP_POWER_DOWN
POSSIBLY_UNUSED
static int SRAM_TEXT_LOC hal_cmu_lpu_sleep_pd(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifndef ARM_CMNS
    uint32_t start;
    uint32_t timeout;
    uint32_t saved_hclk;
    uint32_t saved_xclk;
    uint32_t saved_oclk;
    uint32_t saved_qclk;
    uint32_t saved_clk_cfg;
    uint32_t saved_pll_clk;
    uint32_t pll_map;
    struct SAVED_CMU_REGS_T cmu_regs;
#endif
    const uint32_t cpu_reg_cnt =
#ifdef ARM_CMSE
        80;
#else
        60;
#endif
    uint32_t cpu_regs[cpu_reg_cnt];

#ifndef ARM_CMNS
    hal_psc_core_ram_pd_sleep();
#endif

    NVIC_PowerDownSleep(cpu_regs, ARRAY_SIZE(cpu_regs));

#ifndef ARM_CMNS
    save_sys_cmu_regs(&cmu_regs);

    saved_hclk = cmu_regs.HCLK_ENABLE;
    saved_xclk = cmu_regs.XCLK_ENABLE;
    saved_oclk = cmu_regs.OCLK_ENABLE;
    saved_qclk = cmu_regs.QCLK_ENABLE;

    saved_clk_cfg = cmu_regs.SYS_CLK_ENABLE;

    // Force FLASH IO to output status (and outputing 0)
    aoncmu->FLASH_IODRV = (aoncmu->FLASH_IODRV & ~AON_CMU_FLASH0_IOEN_MASK) |
        AON_CMU_FLASH0_IOEN_DR | AON_CMU_FLASH0_IOEN(0);
    //aoncmu->FLASH2_IODRV = (aoncmu->FLASH2_IODRV & ~AON_CMU_FLASH2_IOEN_MASK) |
    //    AON_CMU_FLASH2_IOEN_DR | AON_CMU_FLASH2_IOEN(0);

    // Reset sub div
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, 3);

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_FLASH1;
    cmu->XCLK_DISABLE = SYS_XCLK_FLASH | SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_FLASH1 | SYS_HCLK_PSRAM0;
    __DSB();

#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    // Enable LPU deep sleep
    cmu->SLEEP = (cmu->SLEEP & ~CMU_MANUAL_RAM_RETN) |
        CMU_DEEPSLEEP_EN | CMU_DEEPSLEEP_ROMRAM_EN | CMU_DEEPSLEEP_START;
#endif

    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    __DSB();

    // Shutdown PLLs
    pll_map = CMU_EN_PLLBB_DISABLE | CMU_EN_PLLSYS_DISABLE | CMU_EN_PLLUSB_DISABLE | CMU_EN_PLLDDR_DISABLE;
    cmu->PLL_CLK_DISABLE = pll_map;
    pll_map = CMU_PU_PLLBB_DISABLE | CMU_PU_PLLSYS_DISABLE | CMU_PU_PLLUSB_DISABLE | CMU_PU_PLLDDR_DISABLE;
    cmu->PLL_CLK_DISABLE = pll_map;
#ifdef RC_CLK_ENABLE
    cmu->SYS_CLK_DISABLE = CMU_PU_OSC_AON_DISABLE;
#endif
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

#ifdef RC_CLK_ENABLE
    if (rc_enabled && (saved_clk_cfg & CMU_PU_OSC_AON_ENABLE)) {
        cmu->SYS_CLK_ENABLE = CMU_PU_OSC_AON_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
    }
#endif

    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_FLASH1;
    cmu->XCLK_DISABLE = SYS_XCLK_FLASH | SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_FLASH1 | SYS_HCLK_PSRAM0;
    cmu->HCLK_DISABLE;
    __DSB();

    // Restore PLLs
    saved_pll_clk = cmu_regs.PLL_CLK_ENABLE;
    pll_map = saved_pll_clk & (CMU_PU_PLLBB_ENABLE | CMU_PU_PLLSYS_ENABLE | CMU_PU_PLLUSB_ENABLE | CMU_PU_PLLDDR_ENABLE);
    if (pll_map) {
        cmu->PLL_CLK_ENABLE = pll_map;
        cmu->PLL_CLK_ENABLE;
        __DSB();
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
    }
    cmu->PLL_CLK_ENABLE = saved_pll_clk;
    cmu->PLL_CLK_ENABLE;
    __DSB();

    if (!pll_map && (saved_clk_cfg & (CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE))) {
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }

    // Restore system freq
    cmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (CMU_RSTN_DIV_FLS0_ENABLE | CMU_RSTN_DIV_SYS_ENABLE |
        CMU_RSTN_DIV_FLS1_ENABLE);
    cmu->SYS_CLK_ENABLE = saved_clk_cfg &
        (CMU_BYPASS_DIV_FLS0_ENABLE | CMU_BYPASS_DIV_SYS_ENABLE |
        CMU_BYPASS_DIV_FLS1_ENABLE);
    cmu->SYS_CLK_ENABLE = saved_clk_cfg;
    cmu->SYS_CLK_DISABLE = ~saved_clk_cfg;

    if (saved_hclk & (SYS_HCLK_FLASH | SYS_HCLK_FLASH1 | SYS_HCLK_PSRAM0)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = saved_hclk;
        cmu->XCLK_ENABLE = saved_xclk;
        cmu->OCLK_ENABLE = saved_oclk;
        cmu->QCLK_ENABLE = saved_qclk;
        cmu->OCLK_ENABLE;
        __DSB();
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    // Let FLASH CONTROLLER take the control of FLASH IO
    aoncmu->FLASH_IODRV &=  ~(AON_CMU_FLASH0_IOEN_MASK | AON_CMU_FLASH0_IOEN_DR);
    //aoncmu->FLASH2_IODRV &=  ~(AON_CMU_FLASH2_IOEN_MASK | AON_CMU_FLASH2_IOEN_DR);

    restore_sys_cmu_regs(&cmu_regs);

    hal_psc_core_ram_pd_wakeup();

    hal_cmu_update_sleep_status(mode);
#endif // !ARM_CMNS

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
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    const uint32_t cpu_reg_cnt =
#ifdef ARM_CMSE
        80;
#else
        60;
#endif
    uint32_t cpu_regs[cpu_reg_cnt];
#endif

#ifndef ARM_CMNS
    uint32_t start;
    uint32_t timeout;
    uint32_t saved_hclk;
    uint32_t saved_xclk;
    uint32_t saved_oclk;
    uint32_t saved_qclk;
    uint32_t saved_clk_cfg;
    uint32_t saved_uart_clk;
    uint32_t saved_pll_clk;
    uint32_t wakeup_cfg;
    uint32_t pll_map;
    uint32_t wake_mask[5];

    hal_psc_core_ram_ret_sleep();

    POSSIBLY_UNUSED uint32_t saved_aon_clk;
    POSSIBLY_UNUSED uint32_t saved_top_clk;
    POSSIBLY_UNUSED bool wait_pll_locked;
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

    saved_hclk = cmu->HCLK_ENABLE;
    saved_xclk = cmu->XCLK_ENABLE;
    saved_oclk = cmu->OCLK_ENABLE;
    saved_qclk = cmu->QCLK_ENABLE;
    saved_clk_cfg = cmu->SYS_CLK_ENABLE;
    saved_uart_clk = cmu->UART_CLK;

    if (0) {
#if defined(CORE_SLEEP_POWER_DOWN) && defined(CPU_PD_SUBSYS_PU)
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        wakeup_cfg = cmu->WAKEUP_CLK_CFG;
        ASSERT(wakeup_cfg & (CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26),
            "%s: Bad LPU mode: 0x%08X", __func__, wakeup_cfg);
#endif
    } else if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
        wakeup_cfg = cmu->WAKEUP_CLK_CFG;
    } else {
        wakeup_cfg = 0;
    }

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        uint32_t map = hal_cmu_axi_get_audio_pll_in_use();
        if (map & (1 << HAL_CMU_PLL_BB)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLBB_ENABLE | AON_CMU_EN_CLK_TOP_PLLBB_ENABLE;
        }
        if (map & (1 << HAL_CMU_PLL_USB)) {
            aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_PLLUSB_ENABLE | AON_CMU_EN_CLK_TOP_PLLUSB_ENABLE;
        }
        // Avoid auto-gating OSC and OSCX2
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_OSCX2_ENABLE | AON_CMU_EN_CLK_TOP_OSC_ENABLE;
        aoncmu->TOP_CLK_ENABLE;
        __DSB();
    }

    // Reset sub div
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, 3);

    uint32_t saved_axi_manual_clk = cmu->AXI_MANUAL_CLK;
    cmu->AXI_MANUAL_CLK = 0;

// TODO: FLASH2
    // Disable memory/flash clock
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH | SYS_OCLK_FLASH1;
    cmu->XCLK_DISABLE = SYS_XCLK_FLASH | SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH | SYS_HCLK_FLASH1 | SYS_HCLK_PSRAM0;
    cmu->HCLK_DISABLE;
    __DSB();

    uint32_t lock = iomux_lock();
    cmu->CPU_IDLE_GATE |= CMU_CPU0_IDLE_GATE_EN | CMU_CPU0_IDLE_FLAG |
        CMU_CPU0_SLP_GATE_EN | CMU_CPU0_SLP_FLAG;
    iomux_unlock(lock);

    // Setup wakeup mask
#ifdef ARM_CMSE
    wake_mask[0] = NVIC->ISER[0] | NVIC_NS->ISER[0];
    wake_mask[1] = NVIC->ISER[1] | NVIC_NS->ISER[1];
    wake_mask[2] = NVIC->ISER[2] | NVIC_NS->ISER[2];
    wake_mask[3] = NVIC->ISER[3] | NVIC_NS->ISER[3];
    wake_mask[4] = NVIC->ISER[4] | NVIC_NS->ISER[4];
#else
    wake_mask[0] = NVIC->ISER[0];
    wake_mask[1] = NVIC->ISER[1];
    wake_mask[2] = NVIC->ISER[2];
    wake_mask[3] = NVIC->ISER[3];
    wake_mask[4] = NVIC->ISER[4];
#endif
#if defined(CHIP_SUBSYS_M55C1) && defined(M55C1_AS_MAIN_MCU)
    cmu->M55C1_WAKEUP_MASK0 = wake_mask[0];
    cmu->M55C1_WAKEUP_MASK1 = wake_mask[1];
    cmu->M55C1_WAKEUP_MASK2 = wake_mask[2];
    cmu->M55C1_WAKEUP_MASK3 = wake_mask[3];
    cmu->M55C1_WAKEUP_MASK4 = wake_mask[4];
#else
    cmu->WAKEUP_MASK0 = wake_mask[0];
    cmu->WAKEUP_MASK1 = wake_mask[1];
    cmu->WAKEUP_MASK2 = wake_mask[2];
    cmu->WAKEUP_MASK3 = wake_mask[3];
    cmu->WAKEUP_MASK4 = wake_mask[4];
#endif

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

#ifdef LPU_CLK_X2_X4
#ifdef RC_CLK_ENABLE
    uint32_t timer_pll;

    if (rc_enabled) {
        timer_pll = 0;
    } else {
        timer_pll = LPU_TIMER_US(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }
    cmu->WAKEUP_CLK_CFG = SET_BITFIELD(cmu->WAKEUP_CLK_CFG, CMU_TIMER_WTPLL, timer_pll);
#endif
#else
    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    __DSB();
#endif

    // Shutdown PLLs
    saved_pll_clk = cmu->PLL_CLK_ENABLE;
    pll_map = CMU_EN_PLLBB_DISABLE | CMU_EN_PLLSYS_DISABLE | CMU_EN_PLLUSB_DISABLE | CMU_EN_PLLDDR_DISABLE;
    cmu->PLL_CLK_DISABLE = pll_map;
    pll_map = CMU_PU_PLLBB_DISABLE | CMU_PU_PLLSYS_DISABLE | CMU_PU_PLLUSB_DISABLE | CMU_PU_PLLDDR_DISABLE;
    cmu->PLL_CLK_DISABLE = pll_map;
#ifdef RC_CLK_ENABLE
    cmu->SYS_CLK_DISABLE = CMU_PU_OSC_AON_DISABLE;
#endif
    __DSB();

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
    if (wakeup_cfg & CMU_LPU_AUTO_SWITCH26) {
#if 0
        start = hal_sys_timer_get();
        timeout = HAL_CMU_26M_READY_TIMEOUT + HAL_CMU_LPU_EXTRA_TIMEOUT;
        while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_26M) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
#endif
        // Hardware has switched system freq to 26M automatically
    } else {
        if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K) {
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

#ifdef RC_CLK_ENABLE
    if (rc_enabled && (saved_clk_cfg & CMU_PU_OSC_AON_ENABLE)) {
        cmu->SYS_CLK_ENABLE = CMU_PU_OSC_AON_ENABLE;
        hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
    }
#endif

    if (saved_clk_cfg & (CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE)) {
        cmu->SYS_CLK_ENABLE = (saved_clk_cfg & (CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE));
    }

    // Restore PLLs
    pll_map = saved_pll_clk & (CMU_PU_PLLBB_ENABLE | CMU_PU_PLLSYS_ENABLE | CMU_PU_PLLUSB_ENABLE | CMU_PU_PLLDDR_ENABLE);
    if (pll_map) {
        cmu->PLL_CLK_ENABLE = pll_map;
        cmu->PLL_CLK_ENABLE;
        __DSB();
        start = hal_sys_timer_get();
        timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
        while ((hal_sys_timer_get() - start) < timeout);
    }
    if (saved_pll_clk & (CMU_EN_PLLBB_ENABLE | CMU_EN_PLLSYS_ENABLE | CMU_EN_PLLUSB_ENABLE | CMU_EN_PLLDDR_ENABLE)) {
        cmu->PLL_CLK_ENABLE = saved_pll_clk;
        cmu->PLL_CLK_ENABLE;
        __DSB();
    }

    if (!pll_map && (saved_clk_cfg & (CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE)) &&
#ifdef LPU_CLK_X2_X4
            (wakeup_cfg & CMU_LPU_AUTO_MID) == 0
#else
            true
#endif
            ) {
        hal_sys_timer_delay_us(HAL_CMU_X4_LOCKED_TIMEOUT_US);
    }

#ifdef LPU_CLK_X2_X4
    if (wakeup_cfg & CMU_LPU_AUTO_MID) {
        // Wait for X2/X4 ready
        start = hal_sys_timer_get();
        timeout = US_TO_TICKS(HAL_CMU_X4_LOCKED_TIMEOUT_US) + HAL_CMU_LPU_EXTRA_TIMEOUT;
        while ((cmu->WAKEUP_CLK_CFG & CMU_LPU_STATUS_PLL) == 0 &&
            (hal_sys_timer_get() - start) < timeout);
        // Hardware has switched system freq to X2/X4 automatically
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

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K && mode != HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
        // Restore the original top clock settings
        aoncmu->TOP_CLK_DISABLE = ~saved_top_clk;
        aoncmu->TOP_CLK_DISABLE;
        __DSB();
    }

    // Clear senb test mode and restore ispi regs
    ispi->SSPTEST &= ~SPI_SSPTEST_EN;
    ispi->SSPCR1 = saved_ispi_cs;
    ispi->SSPRXCR = saved_ispi_senb;

    if (saved_hclk & (SYS_HCLK_FLASH | SYS_HCLK_FLASH1 | SYS_HCLK_PSRAM0)) {
        // Enable memory/flash clock
        cmu->HCLK_ENABLE = saved_hclk;
        cmu->XCLK_ENABLE = saved_xclk;
        cmu->OCLK_ENABLE = saved_oclk;
        cmu->QCLK_ENABLE = saved_qclk;
        cmu->OCLK_ENABLE;
        __DSB();
        // Wait until memory/flash clock ready
        hal_sys_timer_delay_us(2);
    }

    cmu->AXI_MANUAL_CLK = saved_axi_manual_clk;

    hal_cmu_update_sleep_status(mode);
#endif // !ARM_CMNS

    return 0;
}

#endif // !CHIP_ROLE_CP
#endif // !NO_CMU_SLEEP

int SRAM_TEXT_LOC hal_cmu_lpu_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
#ifdef NO_CMU_SLEEP
    __DSB();
    // Light sleep only
    SCB->SCR = 0;
    __DSB();
    __WFI();

    return 0;
#elif defined(CHIP_ROLE_CP)
    return hal_cmu_lpu_sleep_cp(mode);
#else // !NO_CMU_SLEEP && !CHIP_ROLE_CP
#if defined(M55C1_AS_MAIN_MCU)
    enum HAL_CMU_LPU_SLEEP_MODE_T m55c0_mode;
#else
    enum HAL_CMU_LPU_SLEEP_MODE_T m55c1_mode;
#endif
    enum HAL_CMU_LPU_SLEEP_MODE_T m55c2_mode;
    enum HAL_CMU_LPU_SLEEP_MODE_T m55c3_mode;
    enum HAL_CMU_LPU_SLEEP_MODE_T hifi4c0_mode;

#if defined(M55C1_AS_MAIN_MCU)
    m55c0_mode = hal_cmu_get_m55c0_sleep_mode();
#else
    m55c1_mode = hal_cmu_get_m55c1_sleep_mode();
#endif
    m55c2_mode = hal_cmu_get_m55c2_sleep_mode();
    m55c3_mode = hal_cmu_get_m55c3_sleep_mode();
    hifi4c0_mode = hal_cmu_get_hifi4c0_sleep_mode();

#ifdef CORE_SLEEP_POWER_DOWN
    if (
#if defined(M55C1_AS_MAIN_MCU)
	     m55c0_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            m55c0_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
#else
	     m55c1_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            m55c1_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
#endif
            m55c2_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K ||
            hifi4c0_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
            hifi4c0_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K) {
#ifdef CPU_PD_SUBSYS_PU
        if (mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K &&
#if defined(M55C1_AS_MAIN_MCU)
            m55c0_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K &&
#else
            m55c1_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K &&
#endif
            m55c2_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K &&
            m55c3_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K &&
        ) {
            mode = HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K;
        } else
#endif
        {
            mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
        }
    } else if (
#if defined(M55C1_AS_MAIN_MCU)
	     m55c0_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            m55c0_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
#else
	     m55c1_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            m55c1_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
#endif
            m55c2_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            m55c2_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K ||
            hifi4c0_mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K ||
            hifi4c0_mode == HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
#ifdef CPU_PD_SUBSYS_PU
        if (mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K &&
#if defined(M55C1_AS_MAIN_MCU)
            m55c0_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K &&
#else
            m55c1_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K &&
#endif
            m55c2_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K &&
            m55c3_mode >= HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K) {
            mode = HAL_CMU_LPU_SLEEP_MODE_CPU_PD_SUBSYS_32K;
        } else
#endif
        {
            mode = HAL_CMU_LPU_SLEEP_MODE_SUBSYS_32K;
        }
    }
    if (mode == HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return hal_cmu_lpu_sleep_pd(mode);
    }
#else // !CORE_SLEEP_POWER_DOWN
    if (
#if defined(M55C1_AS_MAIN_MCU)
        m55c0_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
#else
        m55c1_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
#endif
        m55c2_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
        m55c3_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K ||
        hifi4c0_mode == HAL_CMU_LPU_SLEEP_MODE_BUS_32K) {
        mode = HAL_CMU_LPU_SLEEP_MODE_BUS_32K;
    }
#endif // !CORE_SLEEP_POWER_DOWN

    return hal_cmu_lpu_sleep_normal(mode);
#endif // !NO_CMU_SLEEP && !CHIP_ROLE_CP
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

int hal_cmu_address_cacheable(uint32_t addr)
{
    return (M55_ITCM_END < addr) && (addr < M55_DTCM_START);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_set_wakeup_vector(uint32_t vector)
{
#ifdef CHIP_SUBSYS_M55C1
#ifdef ARM_CMSE
    aonsec->CORE1_VTOR = (aonsec->CORE1_VTOR & ~AON_SEC_VTOR_M55_CORE1_SEC_MASK) |
        (vector & AON_SEC_VTOR_M55_CORE1_SEC_MASK);
#else
    aoncmu->M55C1_VTOR = (aoncmu->M55C1_VTOR & ~AON_CMU_VTOR_M55_CORE1_MASK) |
        (vector & AON_CMU_VTOR_M55_CORE1_MASK);
#endif
#elif defined(CHIP_SUBSYS_M55C2)
    aoncmu->M55C2_VTOR = (aoncmu->M55C2_VTOR & ~AON_CMU_VTOR_M55_CORE2_MASK) |
        (vector & AON_CMU_VTOR_M55_CORE2_MASK);
#elif defined(CHIP_SUBSYS_M55C3)
    aoncmu->M55C3_VTOR = (aoncmu->M55C3_VTOR & ~AON_CMU_VTOR_M55_CORE3_MASK) |
        (vector & AON_CMU_VTOR_M55_CORE3_MASK);
#else
#ifdef ARM_CMSE
    aonsec->CORE0_VTOR = (aonsec->CORE0_VTOR & ~AON_SEC_VTOR_M55_CORE0_SEC_MASK) |
        (vector & AON_SEC_VTOR_M55_CORE0_SEC_MASK);
#else
    aoncmu->M55C0_VTOR = (aoncmu->M55C0_VTOR & ~AON_CMU_VTOR_M55_CORE0_MASK) |
        (vector & AON_CMU_VTOR_M55_CORE0_MASK);
#endif
#endif
}

uint32_t hal_cmu_get_ram_boot_addr(void)
{
    return aoncmu->DEBUG_RESERVED;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_cpudump_clock_enable(void)
{
    cmu->UCLK_ENABLE = SYS_UCLK_DUMP_PC;
    cmu->URESET_CLR  = SYS_URST_DUMP_PC;
}

void hal_cmu_cpudump_clock_disable(void)
{
    cmu->URESET_SET   = SYS_UCLK_DUMP_PC;
    cmu->UCLK_DISABLE = SYS_URST_DUMP_PC;
}

void hal_cmu_cpudump_select_core(uint32_t core)
{
    uint32_t lock;

    lock = int_lock();
    cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DUMP_CPU_SEL, core);
    int_unlock(lock);
}

#ifdef SEC_ENG_OTP_ENABLE
void BOOT_TEXT_SRAM_LOC hal_cmu_shanhai_otp_enable(void)
{
    cmu->SH_OTP |= CMU_SH_OTP_READY;
}
#endif

void BOOT_TEXT_SRAM_LOC hal_cmu_boot_flash_reset_pulse(void)
{
    cmu->ORESET_SET = SYS_ORST_FLASH;
    cmu->HRESET_SET = SYS_HRST_FLASH;
    hal_sys_timer_delay_us(2);
    cmu->ORESET_CLR = SYS_ORST_FLASH;
    cmu->HRESET_CLR = SYS_HRST_FLASH;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_boot_cfg_sp_ram(void)
{
    hal_cmu_sys_sram6_active_cfg();
}

#if defined(CHIP_SUBSYS_M55C1) && defined(M55C1_AS_MAIN_MCU)
void BOOT_TEXT_FLASH_LOC NORETURN hal_cmu_boot_start_m55c1_cpu(uint32_t sp, uint32_t entry)
{
    uint32_t cfg_addr;
    volatile uint32_t *vector_base;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    sp &= ~RAM_SECURITY_FLAG;
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

#ifdef DSP_M55C1_ADDR_CPU_TO_DEV
    cfg_addr = dsp_m55c1_addr_cpu_to_dev(cfg_addr);
#endif
    vector_base = (volatile uint32_t *)cfg_addr;

    aoncmu->M55C1_VTOR = (aoncmu->M55C1_VTOR & ~AON_CMU_VTOR_M55_CORE1_MASK) |
        (cfg_addr & AON_CMU_VTOR_M55_CORE1_MASK);

    hal_cmu_sys_core_cache_active_cfg(2, false);
    hal_cmu_sys_core_cache_sleep_cfg(2, false);
    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE1_WAIT;
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU1_CLR;
    aoncmu_reg_update_wait();

    cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    cmu->UCLK_ENABLE = SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    cmu->URESET_CLR =  SYS_URST_CORE1TCM;
    cmu->URESET_CLR = SYS_URST_CORE1 | SYS_URST_CORE1DBG;
    cmu->QCLK_ENABLE = SYS_QCLK_WDT2;
    cmu->OCLK_ENABLE = SYS_OCLK_TIMER1;
    cmu->PCLK_ENABLE = SYS_PCLK_WDT2 | SYS_PCLK_TIMER1;
    cmu->QRESET_CLR = SYS_QRST_WDT2;
    cmu->ORESET_CLR = SYS_ORST_TIMER1;
    cmu->PRESET_CLR = SYS_PRST_WDT2 | SYS_PRST_TIMER1;
    __DSB();
    aoncmu_reg_update_wait();

    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE1_WAIT;
    aoncmu_reg_update_wait();
    cmu->UCLK_MODE &= ~(SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG);

    vector_base[0] = sp;
    vector_base[1] = (entry | 1);
    // Flush previous write operation
    __DSB();

    cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    aoncmu->CORE_WAIT &= ~AON_CMU_SYS_M55_CORE1_WAIT;
    aoncmu_reg_update_wait();
    cmu->UCLK_MODE &= ~(SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG);
    __DSB();

    while (1) {
        __WFI();
    }
}

void NAKED BOOT_TEXT_FLASH_LOC hal_cmu_boot_m55c0_start_m55c1(void)
{
 asm volatile(
        "movs r4, lr;"
        // Use axi ram as temporary sp
#ifndef ROM_BUILD
        "bl hal_cmu_boot_cfg_sp_ram;"
#endif
        "ldr r0, =" TO_STRING(SYS_RAM6_BASE + SHR_RAM_BLK_SIZE) ";"
        "msr msp, r0;"
        "ldr r0, =" TO_STRING(SYS_RAM6_BASE) ";"
        "msr msplim, r0;"
        // Init tcm cfg
        "movs r0, #1;"
        "bl hal_cmu_sys_m55c1_tcm_cfg;"
        // Init sys ram cfg
        "bl hal_cmu_sys_ram_cfg;"
        "ldr r0, = __StackTop;"
         "movs r1, r4;"
         "bl hal_cmu_boot_start_m55c1_cpu;"
    );
}
void boot_loader_entry_hook(void) __attribute__((alias("hal_cmu_boot_m55c0_start_m55c1")));
#else
void NAKED BOOT_TEXT_FLASH_LOC hal_cmu_boot_setup_sp_ram(void)
{
#ifdef __ICCARM__
    asm volatile("mov r4, lr \n");
    hal_cmu_boot_cfg_sp_ram();
    __set_MSP(SYS_RAM6_BASE + SHR_RAM_BLK_SIZE);
    __set_MSPLIM(SYS_RAM6_BASE);
    hal_cmu_sys_m55_dtcm_cfg(1);
    hal_cmu_sys_m55_itcm_cfg(1);
    hal_cmu_sys_ram_cfg();
    asm volatile(
        "mov lr, r4 \n"
        "bx lr \n"
    );
#else // !ICCARM
    asm volatile(
        "movs r4, lr;"
        // Use axi ram as temporary sp
#ifndef ROM_BUILD
        "bl hal_cmu_boot_cfg_sp_ram;"
#endif
        "ldr r0, =" TO_STRING(SYS_RAM6_BASE + SHR_RAM_BLK_SIZE) ";"
        "msr msp, r0;"
        "ldr r0, =" TO_STRING(SYS_RAM6_BASE) ";"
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
#endif // !ICCARM
}

void boot_loader_entry_hook(void) __attribute__((alias("hal_cmu_boot_setup_sp_ram")));
#if defined(ROM_BUILD) && defined(USE_MEM_CFG)
void rom_entry_hook(void) __attribute__((alias("hal_cmu_boot_setup_sp_ram")));
#endif
#endif
