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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_location.h"
#include "hal_psc.h"
#ifdef ARM_CMNS
#include "hal_sleep.h"
#endif
#include "hal_timer.h"
#include CHIP_SPECIFIC_HDR(reg_psc)

#if defined(JTAG_BTH) || defined(JTAG_BT)
#define PSC_M55_ALWAYS_ON
#endif

#define PSC_WRITE_ENABLE                    0xCAFE0000

#define MAIN_STATE_IDLE                     1
#define MAIN_STATE_POWERDN                  3
#define MAIN_STATE_POWERUP                  2
#define MAIN_STATE_IDLE_DUMMY               0

enum PSC_WAKEUP_INTR_MASK_T {
    PSC_WAKEUP_INTR_MASK_GPIO           = (1 << 0),
    PSC_WAKEUP_INTR_MASK_TIMER10        = (1 << 1),
    PSC_WAKEUP_INTR_MASK_TIMER11        = (1 << 2),
    PSC_WAKEUP_INTR_MASK_TIMER00        = (1 << 3),
    PSC_WAKEUP_INTR_MASK_TIMER01        = (1 << 4),
    PSC_WAKEUP_INTR_MASK_EXTPMU         = (1 << 5),
    PSC_WAKEUP_INTR_MASK_WDT            = (1 << 6),
    PSC_WAKEUP_INTR_MASK_INTPMU         = (1 << 7),
    PSC_WAKEUP_INTR_MASK_VAD            = (1 << 8),
    PSC_WAKEUP_INTR_MASK_CODEC          = (1 << 9),
    PSC_WAKEUP_INTR_MASK_SPI_WAKEUP     = (1 << 10),
    PSC_WAKEUP_INTR_MASK_BTC_AON     = (1 << 11),
    PSC_WAKEUP_INTR_MASK_WAKEUP_BTH     = (1 << 12),
    PSC_WAKEUP_INTR_MASK_WAKEUP_SYS     = (1 << 13),
    PSC_WAKEUP_INTR_MASK_USB_PIN        = (1 << 14),
    PSC_WAKEUP_INTR_MASK_TIMER20        = (1 << 15),
    PSC_WAKEUP_INTR_MASK_TIMER21        = (1 << 16),
    PSC_WAKEUP_INTR_MASK_BTC_WDT        = (1 << 17),
    PSC_WAKEUP_INTR_MASK_BTH_WDT        = (1 << 18),
    PSC_WAKEUP_INTR_MASK_SYS_WDT        = (1 << 19),
};

enum HAL_PSC_RET_RAM_OWNER_T {
    HAL_PSC_RET_RAM_SYS0    = (1 << 0),
    HAL_PSC_RET_RAM_SYS1    = (1 << 1),
    HAL_PSC_RET_RAM_BTC     = (1 << 2),
    HAL_PSC_RET_RAM_BTH     = (1 << 3),
    HAL_PSC_RET_RAM_SENS    = (1 << 4),
};

static struct AONPSC_T * const psc = (struct AONPSC_T *)AON_PSC_BASE;

POSSIBLY_UNUSED
static volatile uint32_t * const m55_gpio_irq_mask[] = {
    &psc->REG_184, &psc->REG_188, &psc->REG_18C,
};
POSSIBLY_UNUSED
static volatile uint32_t * const hifi4_gpio_irq_mask[] = {
    &psc->REG_19C, &psc->REG_1A0, &psc->REG_1A4,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc0_gpio_irq_mask[] = {
    &psc->REG_1B4, &psc->REG_1B8, &psc->REG_1BC,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc1_gpio_irq_mask[] = {
    &psc->REG_1CC, &psc->REG_1D0, &psc->REG_1D4,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_mask[] = {
    &psc->REG_1E4, &psc->REG_1E8, &psc->REG_1EC,
};

POSSIBLY_UNUSED
static volatile uint32_t * const gpio_raw_irq_status[] = {
    &psc->REG_11C, &psc->REG_120, &psc->REG_124,
};

POSSIBLY_UNUSED
static volatile uint32_t * const m55_gpio_irq_status[] = {
    &psc->REG_190, &psc->REG_194, &psc->REG_198,
};
POSSIBLY_UNUSED
static volatile uint32_t * const hifi4_gpio_irq_status[] = {
    &psc->REG_1A8, &psc->REG_1AC, &psc->REG_1B0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc0_gpio_irq_status[] = {
    &psc->REG_1C0, &psc->REG_1C4, &psc->REG_1C8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc1_gpio_irq_status[] = {
    &psc->REG_1D8, &psc->REG_1DC, &psc->REG_1E0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_status[] = {
    &psc->REG_1F0, &psc->REG_1F4, &psc->REG_1F8,
};

static uint8_t dis_mod_map;
STATIC_ASSERT(sizeof(dis_mod_map) * 8 >= HAL_PSC_DISPLAY_MOD_QTY, "dis_mod_map size too small");

static uint8_t store_mod_map;
STATIC_ASSERT(sizeof(store_mod_map) * 8 >= HAL_PSC_STORAGE_MOD_QTY, "store_mod_map size too small");

static uint16_t BOOT_BSS_LOC m55_tcm_ram_map;
static uint16_t BOOT_BSS_LOC m55_shr_ram_map;
static uint16_t BOOT_BSS_LOC dsp_tcm_ram_map;
static uint16_t BOOT_BSS_LOC dsp_shr_ram_map;

static uint16_t BOOT_BSS_LOC m55_tcm_pu;
static uint16_t BOOT_BSS_LOC m55_tcm_pd;
static uint16_t BOOT_BSS_LOC m55_shr_pu;
static uint16_t BOOT_BSS_LOC m55_shr_pd;

static uint16_t BOOT_BSS_LOC dsp_tcm_pu;
static uint16_t BOOT_BSS_LOC dsp_tcm_pd;
static uint16_t BOOT_BSS_LOC dsp_shr_pu;
static uint16_t BOOT_BSS_LOC dsp_shr_pd;

static uint16_t BOOT_BSS_LOC bth_shr_pu[2];
static uint16_t BOOT_BSS_LOC bth_shr_pd[2];

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
BOOT_BSS_LOC
static uint8_t sys_mod_map;
STATIC_ASSERT(sizeof(sys_mod_map) * 8 >= HAL_PSC_SYS_USER_QTY, "sys_mod_map size too small");
#endif
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
BOOT_BSS_LOC
static uint8_t sys_mem_map;
STATIC_ASSERT(sizeof(sys_mem_map) >= sizeof(enum HAL_PSC_SYS_MEM_USER_T), "sys_mem_map size too small");
#endif

//==============================================================
// Start of AON CMU sleep ram cfg

#include CHIP_SPECIFIC_HDR(reg_aoncmu)

#define SLP_SYS_RAM0                    (1 << 0)
#define SLP_SYS_RAM1                    (1 << 1)
#define SLP_SYS_RAM2                    (1 << 2)
#define SLP_SYS_RAM3                    (1 << 3)
#define SLP_SYS_RAM4                    (1 << 4)
#define SLP_SYS_RAM5                    (1 << 5)
#define SLP_SYS_RAM6                    (1 << 6)
#define SLP_SYS_RAM7                    (1 << 7)
#define SLP_SYS_RAM8                    (1 << 8)
#define SLP_SYS_RAM9                    (1 << 9)
#define SLP2_SYS_RAM10                  (1 << 0)
#define SLP2_SYS_RAM11                  (1 << 1)
#define SLP2_SYS_RAM12                  (1 << 2)
#define SLP2_SYS_RAM13                  (1 << 3)
#define SLP2_SYS_RAM14                  (1 << 4)
#define SLP2_SYS_RAM15                  (1 << 5)
#define SLP2_BTH_RAM0_0                 (1 << 6)
#define SLP2_BTH_RAM0_1                 (1 << 7)
#define SLP2_BTH_RAM0_2                 (1 << 8)
#define SLP2_BTH_RAM0_3                 (1 << 9)
#define SLP3_BTH_RAM0_4                 (1 << 0)
#define SLP3_BTH_RAM0_5                 (1 << 1)
#define SLP3_BTH_RAM0_6                 (1 << 2)
#define SLP3_BTH_RAM0_7                 (1 << 3)
#define SLP3_BTH_RAM1_0                 (1 << 4)
#define SLP3_BTH_RAM1_1                 (1 << 5)
#define SLP3_BTH_RAM1_2                 (1 << 6)
#define SLP3_BTH_RAM1_3                 (1 << 7)
#define SLP3_BTH_CACHE                  (1 << 8)
#define SLP3_BTC_RAM0                   (1 << 9)
#define SLP4_BTC_RAM1                   (1 << 0)
#define SLP4_BTC_RAM2                   (1 << 1)
#define SLP4_BTC_RAM3                   (1 << 2)
#define SLP4_BTC_RAM4                   (1 << 3)
#define SLP4_BTC_RAM5                   (1 << 4)
#define SLP4_BTC_EM_RAM0                (1 << 5)
#define SLP4_BTC_EM_RAM1                (1 << 6)
#define SLP4_BTC_EM_RAM2                (1 << 7)
#define SLP4_BTC_MDM_RAM                (1 << 8)
#define SLP4_BTC_PATCH_RAM              (1 << 9)
#define SLP5_SHR_RAM0                   (1 << 8)
#define SLP5_SHR_RAM1                   (1 << 9)
#define SLP6_SHR_RAM2                   (1 << 0)
#define SLP6_SHR_RAM3                   (1 << 1)
#define SLP6_SHR_RAM4                   (1 << 2)
#define SLP6_SHR_RAM5                   (1 << 3)
#define SLP6_SHR_RAM6                   (1 << 4)
#define SLP6_SHR_RAM7                   (1 << 5)
#define SLP6_SHR_RAM8                   (1 << 6)
#define SLP6_SHR_RAM9                   (1 << 7)
#define SLP6_SHR_RAM10                  (1 << 8)
#define SLP6_SHR_RAM11                  (1 << 9)
#define SLP7_SHR_RAM12                  (1 << 0)

static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_active_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

#ifdef OTA_BOOT_IMAGE
    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT change ram active state in OTA_BOOT_IMAGE (default active).
    return;
#endif

    bfv = 0;
    mask = SLP_SYS_RAM0 | SLP_SYS_RAM1 | SLP_SYS_RAM2 | SLP_SYS_RAM3 |
        SLP_SYS_RAM4 | SLP_SYS_RAM5 | SLP_SYS_RAM6 | SLP_SYS_RAM7;
    mask |= SLP_SYS_RAM8 | SLP_SYS_RAM9;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM_SD1(bfv);
            mask = AON_CMU_RAM_DSLP1(bfv) | AON_CMU_RAM_SLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM_SD1(bfv) | AON_CMU_RAM_DSLP1(bfv) | AON_CMU_RAM_SLP1(bfv);
        }
        aoncmu->RAM_SLP1 = (aoncmu->RAM_SLP1 & ~mask) | val;
    }

    bfv = 0;
    mask = SLP2_SYS_RAM10 | SLP2_SYS_RAM11 | SLP2_SYS_RAM12 |
        SLP2_SYS_RAM13 | SLP2_SYS_RAM14 | SLP2_SYS_RAM15;
    bfv = (map >> 10) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM2_SD1(bfv);
            mask = AON_CMU_RAM2_DSLP1(bfv) | AON_CMU_RAM2_SLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM2_SD1(bfv) | AON_CMU_RAM2_DSLP1(bfv) | AON_CMU_RAM2_SLP1(bfv);
        }
        aoncmu->RAM2_SLP1 = (aoncmu->RAM2_SLP1 & ~mask) | val;
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = 0;
    mask = SLP_SYS_RAM0 | SLP_SYS_RAM1 | SLP_SYS_RAM2 | SLP_SYS_RAM3 |
        SLP_SYS_RAM4 | SLP_SYS_RAM5 | SLP_SYS_RAM6 | SLP_SYS_RAM7;
    mask |= SLP_SYS_RAM8 | SLP_SYS_RAM9;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM_SD0(bfv);
            mask = AON_CMU_RAM_DSLP0(bfv) | AON_CMU_RAM_SLP0(bfv);
        } else {
            val = AON_CMU_RAM_DSLP0(bfv);
            mask = AON_CMU_RAM_SD0(bfv) | AON_CMU_RAM_SLP0(bfv);
        }
        aoncmu->RAM_SLP0 = (aoncmu->RAM_SLP0 & ~mask) | val;
    }

    bfv = 0;
    mask = SLP2_SYS_RAM10 | SLP2_SYS_RAM11 | SLP2_SYS_RAM12 |
        SLP2_SYS_RAM13 | SLP2_SYS_RAM14 | SLP2_SYS_RAM15;
    bfv = (map >> 10) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM2_SD0(bfv);
            mask = AON_CMU_RAM2_DSLP0(bfv) | AON_CMU_RAM2_SLP0(bfv);
        } else {
            val = AON_CMU_RAM2_DSLP0(bfv);
            mask = AON_CMU_RAM2_SD0(bfv) | AON_CMU_RAM2_SLP0(bfv);
        }
        aoncmu->RAM2_SLP0 = (aoncmu->RAM2_SLP0 & ~mask) | val;
    }
}

SRAM_TEXT_LOC
void hal_cmu_btc_ram_sleep_cfg(int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = SLP3_BTC_RAM0;
    if (pd) {
        val = AON_CMU_RAM3_SD0(bfv);
        mask = AON_CMU_RAM3_DSLP0(bfv) | AON_CMU_RAM3_SLP0(bfv);
    } else {
        val = AON_CMU_RAM3_DSLP0(bfv);
        mask = AON_CMU_RAM3_SD0(bfv) | AON_CMU_RAM3_SLP0(bfv);
    }
    aoncmu->RAM3_SLP0 = (aoncmu->RAM3_SLP0 & ~mask) | val;

    bfv = SLP4_BTC_RAM1 | SLP4_BTC_RAM2 | SLP4_BTC_RAM3 | SLP4_BTC_RAM4 |
        SLP4_BTC_RAM5 | SLP4_BTC_EM_RAM0 | SLP4_BTC_EM_RAM1 | SLP4_BTC_EM_RAM2 |
        SLP4_BTC_MDM_RAM | SLP4_BTC_PATCH_RAM;
    if (pd) {
        val = AON_CMU_RAM4_SD0(bfv);
        mask = AON_CMU_RAM4_DSLP0(bfv) | AON_CMU_RAM4_SLP0(bfv);
    } else {
        val = AON_CMU_RAM4_DSLP0(bfv);
        mask = AON_CMU_RAM4_SD0(bfv) | AON_CMU_RAM4_SLP0(bfv);
    }
    aoncmu->RAM4_SLP0 = (aoncmu->RAM4_SLP0 & ~mask) | val;
}

SRAM_TEXT_LOC
void hal_cmu_bth_ram_sleep_cfg(int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = SLP2_BTH_RAM0_0 | SLP2_BTH_RAM0_1 | SLP2_BTH_RAM0_2 | SLP2_BTH_RAM0_3;
    if (pd) {
        val = AON_CMU_RAM2_SD0(bfv);
        mask = AON_CMU_RAM2_DSLP0(bfv) | AON_CMU_RAM2_SLP0(bfv);
    } else {
        val = AON_CMU_RAM2_DSLP0(bfv);
        mask = AON_CMU_RAM2_SD0(bfv) | AON_CMU_RAM2_SLP0(bfv);
    }
    aoncmu->RAM2_SLP0 = (aoncmu->RAM2_SLP0 & ~mask) | val;

    bfv = SLP3_BTH_RAM0_4 | SLP3_BTH_RAM0_5 | SLP3_BTH_RAM0_6 | SLP3_BTH_RAM0_7 |
        SLP3_BTH_RAM1_0 | SLP3_BTH_RAM1_1 | SLP3_BTH_RAM1_2 | SLP3_BTH_RAM1_3 |
        SLP3_BTH_CACHE;
    if (pd) {
        val = AON_CMU_RAM3_SD0(bfv);
        mask = AON_CMU_RAM3_DSLP0(bfv) | AON_CMU_RAM3_SLP0(bfv);
    } else {
        val = AON_CMU_RAM3_DSLP0(bfv);
        mask = AON_CMU_RAM3_SD0(bfv) | AON_CMU_RAM3_SLP0(bfv);
    }
    aoncmu->RAM3_SLP0 = (aoncmu->RAM3_SLP0 & ~mask) | val;
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_shr_ram_active_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

#ifdef OTA_BOOT_IMAGE
    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT change ram active state in OTA_BOOT_IMAGE (default active).
    return;
#endif

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= SLP5_SHR_RAM0;
    }
    if (map & (1 << 1)) {
        bfv |= SLP5_SHR_RAM1;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM5_SD1(bfv);
            mask = AON_CMU_RAM5_DSLP1(bfv) | AON_CMU_RAM5_SLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM5_SD1(bfv) | AON_CMU_RAM5_DSLP1(bfv) | AON_CMU_RAM5_SLP1(bfv);
        }
        aoncmu->RAM5_SLP1 = (aoncmu->RAM5_SLP1 & ~mask) | val;
    }

    bfv = 0;
    mask = SLP6_SHR_RAM2 | SLP6_SHR_RAM3 | SLP6_SHR_RAM4 | SLP6_SHR_RAM5 | SLP6_SHR_RAM6 |
        SLP6_SHR_RAM7 | SLP6_SHR_RAM8 | SLP6_SHR_RAM9 | SLP6_SHR_RAM10 | SLP6_SHR_RAM11;
    bfv = (map >> 2) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM6_SD1(bfv);
            mask = AON_CMU_RAM6_DSLP1(bfv) | AON_CMU_RAM6_SLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM6_SD1(bfv) | AON_CMU_RAM6_DSLP1(bfv) | AON_CMU_RAM6_SLP1(bfv);
        }
        aoncmu->RAM6_SLP1 = (aoncmu->RAM6_SLP1 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 12)) {
        bfv |= SLP7_SHR_RAM12;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM7_SD1(bfv);
            mask = AON_CMU_RAM7_DSLP1(bfv) | AON_CMU_RAM7_SLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM7_SD1(bfv) | AON_CMU_RAM7_DSLP1(bfv) | AON_CMU_RAM7_SLP1(bfv);
        }
        aoncmu->RAM7_SLP1 = (aoncmu->RAM7_SLP1 & ~mask) | val;
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_shr_ram_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= SLP5_SHR_RAM0;
    }
    if (map & (1 << 1)) {
        bfv |= SLP5_SHR_RAM1;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM5_SD0(bfv);
            mask = AON_CMU_RAM5_DSLP0(bfv) | AON_CMU_RAM5_SLP0(bfv);
        } else {
            val = AON_CMU_RAM5_DSLP0(bfv);
            mask = AON_CMU_RAM5_SD0(bfv) | AON_CMU_RAM5_SLP0(bfv);
        }
        aoncmu->RAM5_SLP0 = (aoncmu->RAM5_SLP0 & ~mask) | val;
    }

    bfv = 0;
    mask = SLP6_SHR_RAM2 | SLP6_SHR_RAM3 | SLP6_SHR_RAM4 | SLP6_SHR_RAM5 | SLP6_SHR_RAM6 |
        SLP6_SHR_RAM7 | SLP6_SHR_RAM8 | SLP6_SHR_RAM9 | SLP6_SHR_RAM10 | SLP6_SHR_RAM11;
    bfv = (map >> 2) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM6_SD0(bfv);
            mask = AON_CMU_RAM6_DSLP0(bfv) | AON_CMU_RAM6_SLP0(bfv);
        } else {
            val = AON_CMU_RAM6_DSLP0(bfv);
            mask = AON_CMU_RAM6_SD0(bfv) | AON_CMU_RAM6_SLP0(bfv);
        }
        aoncmu->RAM6_SLP0 = (aoncmu->RAM6_SLP0 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 12)) {
        bfv |= SLP7_SHR_RAM12;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM7_SD0(bfv);
            mask = AON_CMU_RAM7_DSLP0(bfv) | AON_CMU_RAM7_SLP0(bfv);
        } else {
            val = AON_CMU_RAM7_DSLP0(bfv);
            mask = AON_CMU_RAM7_SD0(bfv) | AON_CMU_RAM7_SLP0(bfv);
        }
        aoncmu->RAM7_SLP0 = (aoncmu->RAM7_SLP0 & ~mask) | val;
    }
}

void hal_psc_ram_ret_during_reset(void)
{
    // Sleep retention
    aoncmu->RAM_SLP0 = AON_CMU_RAM_DSLP0_MASK;
    aoncmu->RAM2_SLP0 = AON_CMU_RAM2_DSLP0_MASK;
    aoncmu->RAM3_SLP0 = AON_CMU_RAM3_DSLP0_MASK;
    aoncmu->RAM4_SLP0 = AON_CMU_RAM4_DSLP0_MASK;
    aoncmu->RAM5_SLP0 = AON_CMU_RAM5_DSLP0_MASK;
    aoncmu->RAM6_SLP0 = AON_CMU_RAM6_DSLP0_MASK;
    aoncmu->RAM7_SLP0 = AON_CMU_RAM7_DSLP0_MASK;
    aoncmu->RAM7_SLP0;
    __DSB();

    // Not pd with subsys
    psc->REG_168 = (PSC_WRITE_ENABLE & 0xFC000000) | 0;
    //psc->REG_16C = (PSC_WRITE_ENABLE & 0xFF000000) | 0;
    //psc->REG_170 = (PSC_WRITE_ENABLE & 0xFF000000) | 0;

    // Sleep pu
    psc->REG_174 = 0;
    psc->REG_174;
    __DSB();
}

// End of AON CMU sleep ram cfg
//==============================================================

BOOT_TEXT_FLASH_LOC
static void hal_psc_jtag_select_sys(void)
{
    psc->REG_060 = (psc->REG_060 & ~PSC_AON_CODEC_RESERVED(1 << 3)) |
        PSC_AON_CODEC_RESERVED(1 << 2);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_m55(void)
{
#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    hal_cmu_jtag_select_sys_m55();
#endif
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_dsp(void)
{
#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    hal_cmu_jtag_select_sys_dsp();
#endif
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_dual(void)
{
#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    hal_cmu_jtag_select_sys_dual();
#endif
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_bth(void)
{
    psc->REG_060 = (psc->REG_060 | PSC_AON_CODEC_RESERVED(1 << 2) |
        PSC_AON_CODEC_RESERVED(1 << 3));
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_bt(void)
{
    psc->REG_060 = (psc->REG_060 & ~(PSC_AON_CODEC_RESERVED(1 << 2) |
        PSC_AON_CODEC_RESERVED(1 << 3)));
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_mcu(void)
{
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_jtag_select_bth();
#else
    hal_psc_jtag_select_sys_m55();
#endif
}

__STATIC_FORCEINLINE uint32_t gen_ram_mask(uint32_t start, uint32_t end)
{
    uint32_t idx, cnt;

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    return ((1 << cnt) - 1) << idx;
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    start = ram_start - M55_MIN_ITCM_BASE;
    end = ram_start + ram_size - M55_MIN_ITCM_BASE;
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t sys_ram_size = SYS_RAM2_BASE - SYS_RAM0_BASE;

    start = ram_start - M55_MIN_DTCM_BASE;
    end = ram_start + ram_size - M55_MIN_DTCM_BASE;
    return gen_ram_mask(sys_ram_size - end, sys_ram_size - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_hifi4_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    start = ram_start - HIFI4_MIN_ITCM_BASE;
    end = ram_start + ram_size - HIFI4_MIN_ITCM_BASE;
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_hifi4_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t sys_ram_size = SYS_RAM2_BASE - SYS_RAM0_BASE;

    start = ram_start - HIFI4_MIN_DTCM_BASE;
    end = ram_start + ram_size - HIFI4_MIN_DTCM_BASE;
    return gen_ram_mask(sys_ram_size - end, sys_ram_size - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_sys_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    if (ram_start >= SYS_RAM2_BASE) {
        return 0;
    }
    start = ram_start - SYS_RAM0_BASE;
    if (ram_start + ram_size < SYS_RAM2_BASE) {
        end = ram_start + ram_size - SYS_RAM0_BASE;
    } else {
        end = SYS_RAM2_BASE - SYS_RAM0_BASE;
    }
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_psc_sys_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end, idx, cnt;
    uint32_t mask;

    if (base <= SYS_RAM2_BASE) {
        start = 0;
    } else {
        start = base - SYS_RAM2_BASE;
    }

    if (base + size <= SYS_RAM2_BASE) {
        end = 0;
    } else if (base + size <= SYS_RAM_END) {
        end = base + size - SYS_RAM2_BASE;
    } else {
        end = SYS_RAM_END - SYS_RAM2_BASE;
    }

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    mask = ((1 << cnt) - 1) << idx;
    return mask;
}


BOOT_TEXT_FLASH_LOC
uint32_t gen_bth_shr_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end, idx, cnt;
    uint32_t mask = 0;
    uint32_t i;

    if (base <= BTH_RAM2_BASE) {
        start = 0;
    } else {
        start = base - BTH_RAM2_BASE;
    }

    if (base + size <= BTH_RAM2_BASE) {
        end = 0;
    } else {
        end = base + size - BTH_RAM2_BASE;
    }

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    for(i = 0; i < cnt; i ++)
        mask |= (1 << (12 - idx - i));
    return mask;
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end, idx, cnt;
    uint32_t mask;
    uint32_t btc_shr_end = BTC_MIN_ROM_RAM_BASE + SHR_RAM_BLK_SIZE * 6;

    if (base <= BTC_MIN_ROM_RAM_BASE) {
        start = 0;
    } else {
        start = base - BTC_MIN_ROM_RAM_BASE;
    }

    if (base + size <= BTC_MIN_ROM_RAM_BASE) {
        end = 0;
    } else if (base + size < btc_shr_end) {
        end = base + size - BTC_MIN_ROM_RAM_BASE;
    } else {
        end = btc_shr_end - BTC_MIN_ROM_RAM_BASE;
    }

    idx = start / SHR_RAM_BLK_SIZE + 1;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    mask = ((1 << cnt) - 1) << idx;

    return mask;
}

static void BOOT_TEXT_FLASH_LOC hal_psc_init_ret_ram_cfg(void)
{
#if defined(MTEST_ENABLED) && !defined(SLEEP_TEST)
    return;
#endif

    // M55 ITCM
    if (M55_ITCM_SIZE) {
        m55_tcm_ram_map |= gen_m55_itcm_ram_mask(M55_ITCM_BASE, M55_ITCM_SIZE);
    }
    // M55 DTCM
    if (M55_DTCM_SIZE) {
        m55_tcm_ram_map |= gen_m55_dtcm_ram_mask(M55_DTCM_BASE, M55_DTCM_SIZE);
    }
    // M55 SYS RAM
    if (M55_SYS_RAM_SIZE && M55_SYS_RAM_BASE < SYS_RAM2_BASE) {
        m55_tcm_ram_map |= gen_sys_ram_mask(M55_SYS_RAM_BASE, M55_SYS_RAM_SIZE);
    }
    // M55 SHR RAM
    m55_shr_ram_map = hal_psc_sys_get_shared_ram_mask(M55_SYS_RAM_BASE, M55_SYS_RAM_SIZE);
    // DSP ITCM
    if (HIFI4_ITCM_SIZE) {
        dsp_tcm_ram_map |= gen_hifi4_itcm_ram_mask(HIFI4_ITCM_BASE, HIFI4_ITCM_SIZE);
    }
    // DSP DTCM
    if (HIFI4_DTCM_SIZE) {
        dsp_tcm_ram_map |= gen_hifi4_dtcm_ram_mask(HIFI4_DTCM_BASE, HIFI4_DTCM_SIZE);
    }
    // DSP SYS RAM
    if (HIFI4_SYS_RAM_SIZE && HIFI4_SYS_RAM_BASE < SYS_RAM2_BASE) {
        dsp_tcm_ram_map |= gen_sys_ram_mask(HIFI4_SYS_RAM_BASE, HIFI4_SYS_RAM_SIZE);
    }
    // DSP SHR RAM
    dsp_shr_ram_map = hal_psc_sys_get_shared_ram_mask(HIFI4_SYS_RAM_BASE, HIFI4_SYS_RAM_SIZE);

    // Init all the ram to pd with domain
    uint32_t val = 0x1FFF;
    psc->REG_168 = (PSC_WRITE_ENABLE & 0xFC000000) | val;
    //psc->REG_16C = (PSC_WRITE_ENABLE & 0xFF000000) | val;
    //psc->REG_170 = (PSC_WRITE_ENABLE & 0xFF000000) | val;
    psc->REG_174 = PSC_AON_SYS_RETMEM0_PDEN | PSC_AON_SYS_RETMEM1_PDEN |
        PSC_AON_BTC_RETMEM_PDEN |PSC_AON_BTH_RETMEM_PDEN;

    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT power down the unused ram in OTA_BOOT_IMAGE.
#ifndef OTA_BOOT_IMAGE
    uint32_t ram_map;

    // Power down unused sys ram
    ram_map = 0xFFFF & ~(m55_tcm_ram_map | dsp_tcm_ram_map);
    hal_cmu_sys_ram_active_cfg(ram_map, true);
    hal_cmu_sys_ram_sleep_cfg(ram_map, true);

    // Power down unused shared ram
    ram_map = 0;
#if (AON_RAM_SIZE > 0)
    ram_map |= (1 << 0);
    hal_psc_shr_ram_sleep_cfg((1 << 0), HAL_PSC_SHR_RAM_SLEEP_PU);
#endif
    ram_map |= m55_shr_ram_map | dsp_shr_ram_map;
    ram_map |= gen_bth_shr_ram_mask(BTHC0_RAM_BASE, BTHC0_RAM_SIZE);
#if defined(BTHC1_EXTRA_RAM_SIZE) && (BTHC1_EXTRA_RAM_SIZE > 0)
    ram_map |= gen_bth_shr_ram_mask(BTHC1_EXTRA_RAM_BASE, BTHC1_EXTRA_RAM_SIZE);
#endif
#if defined(CHIP_SUBSYS_BTH) && defined(CP_IN_SAME_EE)
    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM2_BASE) {
        ram_map |= gen_bth_shr_ram_mask(BTHC1_RAM_BASE, BTHC1_RAM_SIZE);
    }
#endif
    ram_map |= hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    ram_map = 0x1FFF & ~ram_map;
    hal_psc_shr_ram_sleep_cfg(ram_map, HAL_PSC_SHR_RAM_FORCE_PD);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_init(void)
{
#if !defined(ARM_CMNS)
    uint32_t mcu_wake_mask;

    mcu_wake_mask =
        PSC_WAKEUP_INTR_MASK_INTPMU |
        PSC_WAKEUP_INTR_MASK_WDT |
        PSC_WAKEUP_INTR_MASK_EXTPMU |
        PSC_WAKEUP_INTR_MASK_CODEC |
        PSC_WAKEUP_INTR_MASK_USB_PIN;

    // Setup SYS interrupt mask
    psc->REG_0FC = PSC_WAKEUP_INTR_MASK_GPIO | PSC_WAKEUP_INTR_MASK_TIMER10 | PSC_WAKEUP_INTR_MASK_TIMER00 |
        PSC_WAKEUP_INTR_MASK_WAKEUP_SYS |
#ifdef MCU_SPI_SLAVE_WAKEUP
        PSC_WAKEUP_INTR_MASK_SPI_WAKEUP |
#endif
        0;

    // Setup BTH interrupt mask
    psc->REG_10C = PSC_WAKEUP_INTR_MASK_GPIO | PSC_WAKEUP_INTR_MASK_TIMER01 |
    PSC_WAKEUP_INTR_MASK_WAKEUP_BTH |
#ifdef BTH_SPI_SLAVE_WAKEUP
        PSC_WAKEUP_INTR_MASK_SPI_WAKEUP |
#endif
        0;
#endif // !ARM_CMNS

    hal_psc_init_ret_ram_cfg();

#if !defined(ARM_CMNS)
#if defined(CHIP_SUBSYS_BTH)
    // This is BTH
    psc->REG_10C |= mcu_wake_mask;

#ifdef BTH_AS_MAIN_MCU
    sys_mod_map = (1 << HAL_PSC_SYS_USER_M55) | (1 << HAL_PSC_SYS_USER_DSP);
#if defined(BTH_USE_SYS_PERIPH) || defined(BTH_CODEC_I2C_SLAVE)
    sys_mod_map |= (1 << HAL_PSC_SYS_USER_PERIPH);
#endif
#endif
    // Init sys to manual on
    psc->REG_018 = PSC_WRITE_ENABLE |
        PSC_AON_SYS_MEM_PSW_EN_DR |
        PSC_AON_SYS_PSW_EN_DR |
        PSC_AON_SYS_RESETN_ASSERT_DR |
        PSC_AON_SYS_ISO_EN_DR |
        PSC_AON_SYS_CLK_STOP_DR;

#ifndef OTA_BOOT_IMAGE
    // BTH_USE_SYS_PERIPH might be defined in normal image, but not in OTA_BOOT_IMAGE.
    // In order to avoid normal image booting error,
    // we do NOT change the power state of sys domain in OTA_BOOT_IMAGE.
    hal_psc_sys_m55_disable();
#endif
#else
    // This is M55
    psc->REG_0FC |= mcu_wake_mask;
#if (defined(FLASH1_CTRL_BASE) && (!defined(FORCE_FLASH1_SLEEP) || defined(PROGRAMMER))) || defined(MCU_I2C_SLAVE)
    hal_psc_bth_enable();
#else
    hal_psc_bth_disable();
#endif
#endif

    hal_psc_sys_dsp_disable();

#ifndef PSRAM_ENABLE
    hal_psc_mem_disable();
#endif

    hal_psc_display_disable(HAL_PSC_DISPLAY_MOD_ALL);
    hal_psc_storage_disable(HAL_PSC_STORAGE_MOD_ALL);

    // Jtag select main mcu
    hal_psc_jtag_select_mcu();

    psc->REG_008 = PSC_AON_SYS_POWERDN_TIMER5(0);
    psc->REG_00C = PSC_AON_SYS_POWERUP_TIMER2(0);
    // Not to speed up power on/off process
    // (Avoid IRQ wakeup conflict when M55 has been PD but SYS is being PD)
#if 0
    psc->REG_180 |= PSC_AON_SYS_PWRON_PRE_SEL |
        PSC_AON_SYS_PWRDN_PRE_SEL |
        PSC_AON_SES_PWRON_PRE_SEL |
        PSC_AON_SES_PWRDN_PRE_SEL;
#endif
#endif // !ARM_CMNS
}

uint32_t hal_psc_get_power_loop_cycle_cnt(void)
{
    return 14;
}

__STATIC_FORCEINLINE void psc_reg_update_wait_us(uint32_t us)
{
    psc->REG_000;
    __DSB();
    if (us) {
        hal_sys_timer_delay_us(us);
    }
}

__STATIC_FORCEINLINE void psc_reg_update_wait(uint32_t ticks)
{
    psc->REG_000;
    __DSB();
    if (ticks) {
        hal_sys_timer_delay(ticks);
    }
}

__STATIC_FORCEINLINE void psc_reg_update_boot_entry_wait(uint32_t ms)
{
    psc->REG_000;
    __DSB();
    if (ms) {
        flash_hal_sys_timer_delay(__SLIM_MS_TO_TICKS(ms));
    }
}

__STATIC_FORCEINLINE void psc_reg_update_os_wait(uint32_t ms)
{
    psc->REG_000;
    __DSB();
    if (ms) {
        osDelay(ms);
    }
}

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#if defined(BTH_USE_SYS_PERIPH) && defined(CORE_SLEEP_POWER_DOWN)
BOOT_TEXT_SRAM_LOC
#else
BOOT_TEXT_FLASH_LOC
#endif
void hal_psc_sys_enable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

    if (user > HAL_PSC_SYS_USER_QTY) {
        return;
    }
    if (user < HAL_PSC_SYS_USER_QTY) {
        if (sys_mod_map & (1 << user)) {
            return;
        }
        if (sys_mod_map & ((1 << HAL_PSC_SYS_USER_M55) | (1 << HAL_PSC_SYS_USER_DSP))) {
            sys_mod_map |= (1 << user);
            return;
        }
    }

    if (sys_mod_map & (1 << HAL_PSC_SYS_USER_PERIPH)) {
        psc->REG_018 = PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR |
            PSC_AON_SYS_CLK_STOP_DR;
        psc_reg_update_wait(MS_TO_TICKS(1));
    } else {
        // sys_mod_map == 0

        val = psc->REG_018;

        if (val & PSC_AON_SYS_PSW_EN_REG) {
            psc->REG_018 = PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG |
                PSC_AON_SYS_PSW_EN_DR |
                PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
                PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
                PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
            psc_reg_update_wait(MS_TO_TICKS(1));
        }

        uint32_t mem_cfg;

        if (user == HAL_PSC_SYS_USER_PERIPH) {
            mem_cfg = PSC_AON_SYS_MEM_PSW_EN_REG;
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
            if (sys_mem_map) {
                mem_cfg = 0;
            }
#endif
        } else {
            mem_cfg = 0;

            if (val & PSC_AON_SYS_MEM_PSW_EN_REG) {
                psc->REG_018 = PSC_WRITE_ENABLE |
                    PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
                    PSC_AON_SYS_PSW_EN_DR |
                    PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
                    PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
                    PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
                psc_reg_update_wait(MS_TO_TICKS(1));
            }
        }
        if (val & PSC_AON_SYS_RESETN_ASSERT_REG) {
            psc->REG_018 = PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
                PSC_AON_SYS_PSW_EN_DR |
                PSC_AON_SYS_RESETN_ASSERT_DR |
                PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
                PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        }
        if (val & PSC_AON_SYS_ISO_EN_REG) {
            psc->REG_018 = PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
                PSC_AON_SYS_PSW_EN_DR |
                PSC_AON_SYS_RESETN_ASSERT_DR |
                PSC_AON_SYS_ISO_EN_DR |
                PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        }
        if (val & PSC_AON_SYS_CLK_STOP_REG) {
            psc->REG_018 = PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
                PSC_AON_SYS_PSW_EN_DR |
                PSC_AON_SYS_RESETN_ASSERT_DR |
                PSC_AON_SYS_ISO_EN_DR |
                PSC_AON_SYS_CLK_STOP_DR;
        }
        psc_reg_update_wait(0);
    }

    if (user < HAL_PSC_SYS_USER_QTY) {
        sys_mod_map |= (1 << user);
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
        if (user != HAL_PSC_SYS_USER_PERIPH) {
            sys_mem_map |= HAL_PSC_SYS_MEM_USER_SYS;
        }
#endif
    }
}

#if defined(BTH_USE_SYS_PERIPH) && defined(CORE_SLEEP_POWER_DOWN)
BOOT_TEXT_SRAM_LOC
#else
BOOT_TEXT_FLASH_LOC
#endif
void hal_psc_sys_disable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

    if (user > HAL_PSC_SYS_USER_QTY) {
        return;
    }
    if (user < HAL_PSC_SYS_USER_QTY) {
        if ((sys_mod_map & (1 << user)) == 0) {
            return;
        }
        sys_mod_map &= ~(1 << user);
        if (sys_mod_map & ((1 << HAL_PSC_SYS_USER_M55) | (1 << HAL_PSC_SYS_USER_DSP))) {
            return;
        }
    }

    uint32_t mem_cfg = PSC_AON_SYS_MEM_PSW_EN_REG;
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if (user < HAL_PSC_SYS_USER_QTY && user != HAL_PSC_SYS_USER_PERIPH) {
        sys_mem_map &= ~HAL_PSC_SYS_MEM_USER_SYS;
    }
    if (sys_mem_map) {
        mem_cfg = 0;
    }
#endif

    val = psc->REG_018;
    if (user < HAL_PSC_SYS_USER_QTY && sys_mod_map == (1 << HAL_PSC_SYS_USER_PERIPH)) {
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg;
    } else {
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        psc->REG_018 = val | PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR | mem_cfg |
            PSC_AON_SYS_PSW_EN_DR | PSC_AON_SYS_PSW_EN_REG |
            PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
    }
}
#endif

void SRAM_TEXT_LOC hal_psc_sys_core_ram_power_down(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    if ((owner & (HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1)) ==
            (HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1)) {
        psc->REG_018 |= PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
    }
}

void SRAM_TEXT_LOC hal_psc_sys_core_ram_power_up(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    uint32_t val;

    val = psc->REG_018;
    if (val & PSC_AON_SYS_MEM_PSW_EN_REG) {
        psc->REG_018 = (val & ~PSC_AON_SYS_MEM_PSW_EN_REG) | PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR;
        psc_reg_update_wait_us(30);
    }
}

void SRAM_TEXT_LOC hal_psc_sys_auto_power_down(int core_only)
{
    uint32_t val;
    bool mem_pd;

    val = psc->REG_018;
    if ((val & (PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG)) ==
            (PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG)) {
        val = PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
        mem_pd = true;
    } else {
        val = PSC_WRITE_ENABLE | 0;
        mem_pd = false;
    }
    psc->REG_018 = val;

    if (core_only) {
        val = PSC_WRITE_ENABLE | 0;
    } else {
        val = PSC_WRITE_ENABLE |
            PSC_AON_SYS_PG_AUTO_EN |
            PSC_AON_SYS_PG_HW_EN |
#ifdef WAIT_SYS_BUS_IDLE
            PSC_AON_SYS_BUS_SLP_ENABLE |
#endif
            0;
    }
    if (mem_pd) {
        val |= PSC_AON_SYS_BYPASS_PWR_MEM;
    }
    psc->REG_000 = val;
}

void SRAM_TEXT_LOC hal_psc_sys_auto_wakeup(void)
{
    psc->REG_000 = PSC_WRITE_ENABLE | 0;
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_m55_enable(void)
{
#ifndef PSC_M55_ALWAYS_ON
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_enable(HAL_PSC_SYS_USER_M55);
#endif
#endif

    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map, false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map, HAL_PSC_SHR_RAM_SLEEP_PD);

#ifndef PSC_M55_ALWAYS_ON
    uint32_t val;

    val = psc->REG_094;
    if (val & PSC_AON_SYSCPU0_PSW_EN_REG) {
        psc->REG_094 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU0_MEM_PSW_EN_DR | PSC_AON_SYSCPU0_MEM_PSW_EN_REG |
            PSC_AON_SYSCPU0_PSW_EN_DR |
            PSC_AON_SYSCPU0_RESETN_ASSERT_DR | PSC_AON_SYSCPU0_RESETN_ASSERT_REG |
            PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
            PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_SYSCPU0_MEM_PSW_EN_REG) {
        psc->REG_094 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU0_PSW_EN_DR |
            PSC_AON_SYSCPU0_RESETN_ASSERT_DR | PSC_AON_SYSCPU0_RESETN_ASSERT_REG |
            PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
            PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_SYSCPU0_RESETN_ASSERT_REG) {
        psc->REG_094 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU0_PSW_EN_DR |
            PSC_AON_SYSCPU0_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
            PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYSCPU0_ISO_EN_REG) {
        psc->REG_094 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU0_PSW_EN_DR |
            PSC_AON_SYSCPU0_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU0_ISO_EN_DR |
            PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYSCPU0_CLK_STOP_REG) {
        psc->REG_094 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU0_PSW_EN_DR |
            PSC_AON_SYSCPU0_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU0_ISO_EN_DR |
            PSC_AON_SYSCPU0_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
#endif

#ifdef JTAG_M55
#ifdef JTAG_DSP
    hal_psc_jtag_select_sys_dual();
#else
    hal_psc_jtag_select_sys_m55();
#endif
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_m55_disable(void)
{
#ifdef JTAG_M55
    hal_psc_jtag_select_mcu();
#endif

#ifndef PSC_M55_ALWAYS_ON
    uint32_t val;

    val = psc->REG_094;
    psc->REG_094 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU0_PSW_EN_DR |
        PSC_AON_SYSCPU0_RESETN_ASSERT_DR |
        PSC_AON_SYSCPU0_ISO_EN_DR |
        PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    psc->REG_094 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU0_PSW_EN_DR |
        PSC_AON_SYSCPU0_RESETN_ASSERT_DR |
        PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
        PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    psc->REG_094 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU0_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU0_PSW_EN_DR |
        PSC_AON_SYSCPU0_RESETN_ASSERT_DR | PSC_AON_SYSCPU0_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
        PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    psc->REG_094 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU0_MEM_PSW_EN_DR | PSC_AON_SYSCPU0_MEM_PSW_EN_REG |
        PSC_AON_SYSCPU0_PSW_EN_DR |
        PSC_AON_SYSCPU0_RESETN_ASSERT_DR | PSC_AON_SYSCPU0_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
        PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
    psc->REG_094 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU0_MEM_PSW_EN_DR | PSC_AON_SYSCPU0_MEM_PSW_EN_REG |
        PSC_AON_SYSCPU0_PSW_EN_DR | PSC_AON_SYSCPU0_PSW_EN_REG |
        PSC_AON_SYSCPU0_RESETN_ASSERT_DR | PSC_AON_SYSCPU0_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU0_ISO_EN_DR | PSC_AON_SYSCPU0_ISO_EN_REG |
        PSC_AON_SYSCPU0_CLK_STOP_DR | PSC_AON_SYSCPU0_CLK_STOP_REG;
#endif

    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map, true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map, HAL_PSC_SHR_RAM_FORCE_PD);

#ifndef PSC_M55_ALWAYS_ON
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_disable(HAL_PSC_SYS_USER_M55);
#endif
#endif
}

void SRAM_TEXT_LOC hal_psc_sys_m55_auto_power_down(void)
{
    psc->REG_094 = PSC_WRITE_ENABLE | 0;
    while (GET_BITFIELD(psc->REG_088, PSC_AON_SYSCPU0_MAIN_STATE) != MAIN_STATE_IDLE) {}
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    // Note that if sleep mode is HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K, the core will NOT
    // be powered down, for the subsys cannot go into sleep mode
    psc->REG_084 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU0_PG_AUTO_EN | PSC_AON_SYSCPU0_PG_HW_EN;
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    __DSB();
#else
    psc->REG_084 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU0_PG_AUTO_EN;
    psc->REG_08C = PSC_WRITE_ENABLE | PSC_AON_SYSCPU0_POWERDN_START;
#endif
}

void SRAM_TEXT_LOC hal_psc_sys_m55_auto_wakeup(void)
{
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_084 = PSC_WRITE_ENABLE | 0;
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_dsp_enable(void)
{
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_enable(HAL_PSC_SYS_USER_DSP);
#endif

    hal_cmu_sys_ram_active_cfg(dsp_tcm_ram_map, false);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_ram_map, HAL_PSC_SHR_RAM_SLEEP_PD);

    uint32_t val;

    val = psc->REG_0A8;
    if (val & PSC_AON_SYSCPU1_PSW_EN_REG) {
        psc->REG_0A8 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU1_MEM_PSW_EN_DR | PSC_AON_SYSCPU1_MEM_PSW_EN_REG |
            PSC_AON_SYSCPU1_PSW_EN_DR |
            PSC_AON_SYSCPU1_RESETN_ASSERT_DR | PSC_AON_SYSCPU1_RESETN_ASSERT_REG |
            PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
            PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_SYSCPU1_MEM_PSW_EN_REG) {
        psc->REG_0A8 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU1_PSW_EN_DR |
            PSC_AON_SYSCPU1_RESETN_ASSERT_DR | PSC_AON_SYSCPU1_RESETN_ASSERT_REG |
            PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
            PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_SYSCPU1_RESETN_ASSERT_REG) {
        psc->REG_0A8 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU1_PSW_EN_DR |
            PSC_AON_SYSCPU1_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
            PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYSCPU1_ISO_EN_REG) {
        psc->REG_0A8 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU1_PSW_EN_DR |
            PSC_AON_SYSCPU1_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU1_ISO_EN_DR |
            PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYSCPU1_CLK_STOP_REG) {
        psc->REG_0A8 = PSC_WRITE_ENABLE |
            PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
            PSC_AON_SYSCPU1_PSW_EN_DR |
            PSC_AON_SYSCPU1_RESETN_ASSERT_DR |
            PSC_AON_SYSCPU1_ISO_EN_DR |
            PSC_AON_SYSCPU1_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);

#ifdef JTAG_DSP
#ifdef JTAG_M55
    hal_psc_jtag_select_sys_dual();
#else
    hal_psc_jtag_select_sys_dsp();
#endif
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_dsp_disable(void)
{
#ifdef JTAG_DSP
    hal_psc_jtag_select_mcu();
#endif

    uint32_t val;

    val = psc->REG_0A8;
    psc->REG_0A8 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU1_PSW_EN_DR |
        PSC_AON_SYSCPU1_RESETN_ASSERT_DR |
        PSC_AON_SYSCPU1_ISO_EN_DR |
        PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    psc->REG_0A8 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU1_PSW_EN_DR |
        PSC_AON_SYSCPU1_RESETN_ASSERT_DR |
        PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
        PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    psc->REG_0A8 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU1_MEM_PSW_EN_DR |
        PSC_AON_SYSCPU1_PSW_EN_DR |
        PSC_AON_SYSCPU1_RESETN_ASSERT_DR | PSC_AON_SYSCPU1_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
        PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    psc->REG_0A8 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU1_MEM_PSW_EN_DR | PSC_AON_SYSCPU1_MEM_PSW_EN_REG |
        PSC_AON_SYSCPU1_PSW_EN_DR |
        PSC_AON_SYSCPU1_RESETN_ASSERT_DR | PSC_AON_SYSCPU1_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
        PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;
    psc->REG_0A8 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYSCPU1_MEM_PSW_EN_DR | PSC_AON_SYSCPU1_MEM_PSW_EN_REG |
        PSC_AON_SYSCPU1_PSW_EN_DR | PSC_AON_SYSCPU1_PSW_EN_REG |
        PSC_AON_SYSCPU1_RESETN_ASSERT_DR | PSC_AON_SYSCPU1_RESETN_ASSERT_REG |
        PSC_AON_SYSCPU1_ISO_EN_DR | PSC_AON_SYSCPU1_ISO_EN_REG |
        PSC_AON_SYSCPU1_CLK_STOP_DR | PSC_AON_SYSCPU1_CLK_STOP_REG;

    hal_cmu_sys_ram_active_cfg(dsp_tcm_ram_map, true);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_ram_map, HAL_PSC_SHR_RAM_FORCE_PD);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_disable(HAL_PSC_SYS_USER_DSP);
#endif
}

void SRAM_TEXT_LOC hal_psc_sys_dsp_auto_power_down(void)
{
    psc->REG_0A8 = PSC_WRITE_ENABLE | 0;
    while (GET_BITFIELD(psc->REG_09C, PSC_AON_SYSCPU1_MAIN_STATE) != MAIN_STATE_IDLE) {}
    psc->REG_098 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU1_PG_AUTO_EN;
    psc->REG_0A0 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU1_POWERDN_START;
}

void BOOT_TEXT_FLASH_LOC hal_psc_u55_enable(void)
{
    uint32_t val;

    val = psc->REG_080;
    if (val & PSC_AON_U55_MEM_PSW_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_U55_MEM_PSW_EN_DR |
            PSC_AON_U55_PSW_EN_DR | PSC_AON_U55_PSW_EN_REG |
            PSC_AON_U55_RESETN_ASSERT_DR | PSC_AON_U55_RESETN_ASSERT_REG |
            PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
            PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_U55_PSW_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_U55_MEM_PSW_EN_DR |
            PSC_AON_U55_PSW_EN_DR |
            PSC_AON_U55_RESETN_ASSERT_DR | PSC_AON_U55_RESETN_ASSERT_REG |
            PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
            PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_U55_RESETN_ASSERT_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_U55_MEM_PSW_EN_DR |
            PSC_AON_U55_PSW_EN_DR |
            PSC_AON_U55_RESETN_ASSERT_DR |
            PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
            PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    }
    if (val & PSC_AON_U55_ISO_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_U55_MEM_PSW_EN_DR |
            PSC_AON_U55_PSW_EN_DR |
            PSC_AON_U55_RESETN_ASSERT_DR |
            PSC_AON_U55_ISO_EN_DR |
            PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    }
    if (val & PSC_AON_U55_CLK_STOP_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_U55_MEM_PSW_EN_DR |
            PSC_AON_U55_PSW_EN_DR |
            PSC_AON_U55_RESETN_ASSERT_DR |
            PSC_AON_U55_ISO_EN_DR |
            PSC_AON_U55_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_u55_disable(void)
{
    uint32_t val;

    val = psc->REG_080;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_U55_MEM_PSW_EN_DR |
        PSC_AON_U55_PSW_EN_DR |
        PSC_AON_U55_RESETN_ASSERT_DR |
        PSC_AON_U55_ISO_EN_DR |
        PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_U55_MEM_PSW_EN_DR |
        PSC_AON_U55_PSW_EN_DR |
        PSC_AON_U55_RESETN_ASSERT_DR |
        PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
        PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_U55_MEM_PSW_EN_DR |
        PSC_AON_U55_PSW_EN_DR |
        PSC_AON_U55_RESETN_ASSERT_DR | PSC_AON_U55_RESETN_ASSERT_REG |
        PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
        PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_U55_MEM_PSW_EN_DR |
        PSC_AON_U55_PSW_EN_DR | PSC_AON_U55_PSW_EN_REG |
        PSC_AON_U55_RESETN_ASSERT_DR | PSC_AON_U55_RESETN_ASSERT_REG |
        PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
        PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_U55_MEM_PSW_EN_DR | PSC_AON_U55_MEM_PSW_EN_REG |
        PSC_AON_U55_PSW_EN_DR | PSC_AON_U55_PSW_EN_REG |
        PSC_AON_U55_RESETN_ASSERT_DR | PSC_AON_U55_RESETN_ASSERT_REG |
        PSC_AON_U55_ISO_EN_DR | PSC_AON_U55_ISO_EN_REG |
        PSC_AON_U55_CLK_STOP_DR | PSC_AON_U55_CLK_STOP_REG;
}

__STATIC_FORCEINLINE void __psc_bth_enable(int jtag_en)
{
    uint32_t val;

    val = psc->REG_044;
    if (val & PSC_AON_BTH_PSW_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_BTH_MEM_PSW_EN_DR | PSC_AON_BTH_MEM_PSW_EN_REG |
            PSC_AON_BTH_PSW_EN_DR |
            PSC_AON_BTH_RESETN_ASSERT_DR | PSC_AON_BTH_RESETN_ASSERT_REG |
            PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
            PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
        psc_reg_update_boot_entry_wait(1);
    }
    if (val & PSC_AON_BTH_MEM_PSW_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_BTH_MEM_PSW_EN_DR |
            PSC_AON_BTH_PSW_EN_DR |
            PSC_AON_BTH_RESETN_ASSERT_DR | PSC_AON_BTH_RESETN_ASSERT_REG |
            PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
            PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
        psc_reg_update_boot_entry_wait(1);
    }
    if (val & PSC_AON_BTH_RESETN_ASSERT_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_BTH_MEM_PSW_EN_DR |
            PSC_AON_BTH_PSW_EN_DR |
            PSC_AON_BTH_RESETN_ASSERT_DR |
            PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
            PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTH_ISO_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_BTH_MEM_PSW_EN_DR |
            PSC_AON_BTH_PSW_EN_DR |
            PSC_AON_BTH_RESETN_ASSERT_DR |
            PSC_AON_BTH_ISO_EN_DR |
            PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTH_CLK_STOP_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_BTH_MEM_PSW_EN_DR |
            PSC_AON_BTH_PSW_EN_DR |
            PSC_AON_BTH_RESETN_ASSERT_DR |
            PSC_AON_BTH_ISO_EN_DR |
            PSC_AON_BTH_CLK_STOP_DR;
    }

#ifdef JTAG_BTH
    if (jtag_en) {
        hal_psc_jtag_select_bth();
    }
#endif

    psc_reg_update_boot_entry_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_boot_entry_bth_enable(void)
{
    __psc_bth_enable(false);
}

void BOOT_TEXT_FLASH_LOC hal_psc_bth_enable(void)
{
    __psc_bth_enable(true);
}

void BOOT_TEXT_FLASH_LOC hal_psc_bth_disable(void)
{
#ifdef JTAG_BTH
    hal_psc_jtag_select_mcu();
#endif

    uint32_t val;

    val = psc->REG_044;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTH_MEM_PSW_EN_DR |
        PSC_AON_BTH_PSW_EN_DR |
        PSC_AON_BTH_RESETN_ASSERT_DR |
        PSC_AON_BTH_ISO_EN_DR |
        PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTH_MEM_PSW_EN_DR |
        PSC_AON_BTH_PSW_EN_DR |
        PSC_AON_BTH_RESETN_ASSERT_DR |
        PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
        PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTH_MEM_PSW_EN_DR |
        PSC_AON_BTH_PSW_EN_DR |
        PSC_AON_BTH_RESETN_ASSERT_DR | PSC_AON_BTH_RESETN_ASSERT_REG |
        PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
        PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTH_MEM_PSW_EN_DR | PSC_AON_BTH_MEM_PSW_EN_REG |
        PSC_AON_BTH_PSW_EN_DR |
        PSC_AON_BTH_RESETN_ASSERT_DR | PSC_AON_BTH_RESETN_ASSERT_REG |
        PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
        PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTH_MEM_PSW_EN_DR | PSC_AON_BTH_MEM_PSW_EN_REG |
        PSC_AON_BTH_PSW_EN_DR | PSC_AON_BTH_PSW_EN_REG |
        PSC_AON_BTH_RESETN_ASSERT_DR | PSC_AON_BTH_RESETN_ASSERT_REG |
        PSC_AON_BTH_ISO_EN_DR | PSC_AON_BTH_ISO_EN_REG |
        PSC_AON_BTH_CLK_STOP_DR | PSC_AON_BTH_CLK_STOP_REG;
}

void SRAM_TEXT_LOC hal_psc_bth_auto_power_down(void)
{
    psc->REG_044 = PSC_WRITE_ENABLE | 0;
    while (GET_BITFIELD(psc->REG_038, PSC_AON_BTH_MAIN_STATE) != MAIN_STATE_IDLE) {}
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_034 = PSC_WRITE_ENABLE | PSC_AON_BTH_PG_AUTO_EN | PSC_AON_BTH_PG_HW_EN;
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    __DSB();
#else
    psc->REG_034 = PSC_WRITE_ENABLE | PSC_AON_BTH_PG_AUTO_EN;
    psc->REG_03C = PSC_WRITE_ENABLE | PSC_AON_BTH_POWERDN_START;
#endif
}

void SRAM_TEXT_LOC hal_psc_bth_auto_wakeup(void)
{
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_034 = PSC_WRITE_ENABLE | 0;
#endif
}

void hal_psc_bth_c1_enable(void)
{
#if !(defined(CHIP_SUBSYS_BTH) && defined(CP_IN_SAME_EE))
    uint32_t mask;
    uint32_t lock;

    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM2_BASE) {
#ifdef CHIP_SUBSYS_BTH
        mask = bth_shr_pu[1] | bth_shr_pd[1];
#else
        mask = gen_bth_shr_ram_mask(BTHC1_RAM_BASE, BTHC1_RAM_SIZE);
#endif
        lock = iomux_lock();
        hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_SLEEP_PD);
        iomux_unlock(lock);
    }
#endif
}

void hal_psc_bth_c1_disable(void)
{
#if !(defined(CHIP_SUBSYS_BTH) && defined(CP_IN_SAME_EE))
    uint32_t mask;
    uint32_t lock;

    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM2_BASE) {
#ifdef CHIP_SUBSYS_BTH
        mask = bth_shr_pu[1] | bth_shr_pd[1];
#else
        mask = gen_bth_shr_ram_mask(BTHC1_RAM_BASE, BTHC1_RAM_SIZE);
#endif
        lock = iomux_lock();
        hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_FORCE_PD);
        iomux_unlock(lock);
    }
#endif
}

void SRAM_TEXT_LOC hal_psc_core_auto_power_down(int core_only)
{
#ifdef CHIP_SUBSYS_BTH
    hal_psc_bth_auto_power_down();
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_sys_dsp_auto_power_down();
#else
#ifdef ARM_CMNS
    TZ_hal_sleep_deep_sleep_S();
#else
    hal_psc_sys_auto_power_down(core_only);
    hal_psc_sys_m55_auto_power_down();
#endif
#endif
}

void SRAM_TEXT_LOC hal_psc_core_auto_wakeup(void)
{
#ifndef ARM_CMNS
#ifdef CHIP_SUBSYS_BTH
    hal_psc_bth_auto_wakeup();
#elif !defined(CHIP_SUBSYS_DSP)
    hal_psc_sys_m55_auto_wakeup();
    hal_psc_sys_auto_wakeup();
#endif
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_codec_enable(void)
{
    uint32_t val;

    val = psc->REG_06C;
    if (val & PSC_AON_CODEC_PSW_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_CODEC_MEM_PSW_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_CODEC_RESETN_ASSERT_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    if (val & PSC_AON_CODEC_ISO_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR |
            PSC_AON_CODEC_ISO_EN_DR |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    if (val & PSC_AON_CODEC_CLK_STOP_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR |
            PSC_AON_CODEC_ISO_EN_DR |
            PSC_AON_CODEC_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_codec_disable(void)
{
    uint32_t val;

    val = psc->REG_06C;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_enable(void)
{
    uint32_t val;

    hal_psc_btc_ram_ret_sleep();

    val = psc->REG_030;
    if (val & PSC_AON_BTC_PSW_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_BTC_MEM_PSW_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_BTC_RESETN_ASSERT_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTC_ISO_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTC_CLK_STOP_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR |
            PSC_AON_BTC_CLK_STOP_DR;
    }

#ifdef JTAG_BT
    hal_psc_jtag_select_bt();
#endif

    // Setup BTC interrupt mask
    psc->REG_104 = PSC_WAKEUP_INTR_MASK_BTC_AON;

    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_disable(void)
{
#ifdef JTAG_BT
    hal_psc_jtag_select_mcu();
#endif

    uint32_t val;

    // Clear BTC interrupt mask
    psc->REG_104 &= ~PSC_WAKEUP_INTR_MASK_BTC_AON;

    hal_psc_btc_ram_pd_sleep();

    val = psc->REG_030;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR |
        PSC_AON_BTC_ISO_EN_DR |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR | PSC_AON_BTC_PSW_EN_REG |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
}

void hal_psc_rf_inf_enable_auto_power_down(void)
{
    uint32_t lock;

    lock = iomux_lock();
    aoncmu->AON_CLK |= AON_CMU_RF_INTF_AUTO_MODE;
    iomux_unlock(lock);
}

void hal_psc_rf_inf_disable_auto_power_down(void)
{
    uint32_t lock;

    lock = iomux_lock();
    aoncmu->AON_CLK &= ~AON_CMU_RF_INTF_AUTO_MODE;
    iomux_unlock(lock);
}

void hal_psc_bt_enable_auto_power_down(void)
{
    psc->REG_020 = PSC_WRITE_ENABLE | PSC_AON_BTC_PG_AUTO_EN | PSC_AON_BTC_PG_HW_EN;
    psc->REG_030 = PSC_WRITE_ENABLE | 0;

    psc->REG_024 |= PSC_AON_BTC_SLEEP_NO_WFI;
}

void BOOT_TEXT_FLASH_LOC hal_psc_display_enable(enum HAL_PSC_DISPLAY_MOD_T mod)
{
    uint32_t lock;
    bool set = true;
    uint32_t val;

    if (mod > HAL_PSC_DISPLAY_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (mod < HAL_PSC_DISPLAY_MOD_ALL) {
        if (dis_mod_map) {
            set = false;
        }
        dis_mod_map |= (1 << mod);
    }
    int_unlock(lock);

    if (!set) {
        while (psc->REG_0BC & PSC_AON_DIS_ISO_EN_REG) {
            psc_reg_update_os_wait(1);
        }
        return;
    }

    val = psc->REG_0BC;
    if (val & PSC_AON_DIS_PSW_EN_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR | PSC_AON_DIS_MEM_PSW_EN_REG |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc_reg_update_os_wait(1);
    }
    if (val & PSC_AON_DIS_MEM_PSW_EN_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc_reg_update_os_wait(1);
    }
    if (val & PSC_AON_DIS_CLK_STOP_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR;
    }
#ifndef CHIP_SUBSYS_BTH
    hal_cmu_clock_enable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_GPUX1);
    hal_sys_timer_delay_us(5);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_GPUX1);
#endif
    if (val & PSC_AON_DIS_RESETN_ASSERT_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR;
    }
    if (val & PSC_AON_DIS_ISO_EN_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR |
            PSC_AON_DIS_ISO_EN_DR |
            PSC_AON_DIS_CLK_STOP_DR;
    }
    psc_reg_update_os_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_display_disable(enum HAL_PSC_DISPLAY_MOD_T mod)
{
    uint32_t lock;
    bool set = true;

    if (mod > HAL_PSC_DISPLAY_MOD_QTY) {
        return;
    }

    lock = int_lock();

    if (mod < HAL_PSC_DISPLAY_MOD_ALL) {
        dis_mod_map &= ~(1 << mod);
        if (dis_mod_map) {
            set = false;
        }
    }

    if (set) {
        uint32_t val;

        val = psc->REG_0BC;
        psc->REG_0BC = val | PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR |
            PSC_AON_DIS_ISO_EN_DR |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc->REG_0BC = val | PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc->REG_0BC = val | PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc->REG_0BC = val | PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR | PSC_AON_DIS_MEM_PSW_EN_REG |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
        psc->REG_0BC = val | PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR | PSC_AON_DIS_MEM_PSW_EN_REG |
            PSC_AON_DIS_PSW_EN_DR | PSC_AON_DIS_PSW_EN_REG |
            PSC_AON_DIS_RESETN_ASSERT_DR | PSC_AON_DIS_RESETN_ASSERT_REG |
            PSC_AON_DIS_ISO_EN_DR | PSC_AON_DIS_ISO_EN_REG |
            PSC_AON_DIS_CLK_STOP_DR | PSC_AON_DIS_CLK_STOP_REG;
    }

    int_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_psc_mem_enable(void)
{
    uint32_t val;

    val = psc->REG_0D0;
    if (val & PSC_AON_PSRAM_PSW_EN_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_PSRAM_RESETN_ASSERT_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_PSRAM_ISO_EN_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_PSRAM_CLK_STOP_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR |
            PSC_AON_PSRAM_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_mem_disable(void)
{
    uint32_t val;

    val = psc->REG_0D0;
    psc->REG_0D0 = val | PSC_WRITE_ENABLE |
        PSC_AON_PSRAM_PSW_EN_DR |
        PSC_AON_PSRAM_RESETN_ASSERT_DR |
        PSC_AON_PSRAM_ISO_EN_DR |
        PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    psc->REG_0D0 = val | PSC_WRITE_ENABLE |
        PSC_AON_PSRAM_PSW_EN_DR |
        PSC_AON_PSRAM_RESETN_ASSERT_DR |
        PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
        PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    psc->REG_0D0 = val | PSC_WRITE_ENABLE |
        PSC_AON_PSRAM_PSW_EN_DR |
        PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
        PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
        PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    psc->REG_0D0 = val | PSC_WRITE_ENABLE |
        PSC_AON_PSRAM_PSW_EN_DR | PSC_AON_PSRAM_PSW_EN_REG |
        PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
        PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
        PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
}

void BOOT_TEXT_FLASH_LOC hal_psc_storage_enable(enum HAL_PSC_STORAGE_MOD_T mod)
{
    uint32_t lock;
    bool set = true;
    uint32_t val;

    if (mod > HAL_PSC_STORAGE_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (mod < HAL_PSC_STORAGE_MOD_ALL) {
        if (store_mod_map) {
            set = false;
        }
        store_mod_map |= (1 << mod);
    }
    int_unlock(lock);

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if (sys_mem_map == 0) {
        psc->REG_018 = (psc->REG_018 & ~PSC_AON_SYS_MEM_PSW_EN_REG) |
            PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR;
    }
    sys_mem_map |= HAL_PSC_SYS_MEM_USER_USB;
#endif

    if (!set) {
        while (psc->REG_0E4 & PSC_AON_STORE_CLK_STOP_REG) {
            psc_reg_update_os_wait(1);
        }
        return;
    }

    val = psc->REG_0E4;
    if (val & PSC_AON_STORE_PSW_EN_REG) {
        psc->REG_0E4 = PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR | PSC_AON_STORE_MEM_PSW_EN_REG |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR | PSC_AON_STORE_RESETN_ASSERT_REG |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc_reg_update_os_wait(1);
    }
    if (val & PSC_AON_STORE_MEM_PSW_EN_REG) {
        psc->REG_0E4 = PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR | PSC_AON_STORE_RESETN_ASSERT_REG |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc_reg_update_os_wait(1);
    }
    if (val & PSC_AON_STORE_RESETN_ASSERT_REG) {
        psc->REG_0E4 = PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
    }
    if (val & PSC_AON_STORE_ISO_EN_REG) {
        psc->REG_0E4 = PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR |
            PSC_AON_STORE_ISO_EN_DR |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
    }
    if (val & PSC_AON_STORE_CLK_STOP_REG) {
        psc->REG_0E4 = PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR |
            PSC_AON_STORE_ISO_EN_DR |
            PSC_AON_STORE_CLK_STOP_DR;
    }
    psc_reg_update_os_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_storage_disable(enum HAL_PSC_STORAGE_MOD_T mod)
{
    uint32_t lock;
    bool set = true;

    if (mod > HAL_PSC_STORAGE_MOD_QTY) {
        return;
    }

    lock = int_lock();

    if (mod < HAL_PSC_STORAGE_MOD_ALL) {
        store_mod_map &= ~(1 << mod);
        if (store_mod_map) {
            set = false;
        }
    }

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    if (sys_mem_map == HAL_PSC_SYS_MEM_USER_USB) {
        psc->REG_018 |= PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
    }
    sys_mem_map &= ~HAL_PSC_SYS_MEM_USER_USB;
#endif

    if (set) {
        uint32_t val;

        val = psc->REG_0E4;
        psc->REG_0E4 = val | PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR |
            PSC_AON_STORE_ISO_EN_DR |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc->REG_0E4 = val | PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc->REG_0E4 = val | PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR | PSC_AON_STORE_RESETN_ASSERT_REG |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc->REG_0E4 = val | PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR | PSC_AON_STORE_MEM_PSW_EN_REG |
            PSC_AON_STORE_PSW_EN_DR |
            PSC_AON_STORE_RESETN_ASSERT_DR | PSC_AON_STORE_RESETN_ASSERT_REG |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
        psc->REG_0E4 = val | PSC_WRITE_ENABLE |
            PSC_AON_STORE_MEM_PSW_EN_DR | PSC_AON_STORE_MEM_PSW_EN_REG |
            PSC_AON_STORE_PSW_EN_DR | PSC_AON_STORE_PSW_EN_REG |
            PSC_AON_STORE_RESETN_ASSERT_DR | PSC_AON_STORE_RESETN_ASSERT_REG |
            PSC_AON_STORE_ISO_EN_DR | PSC_AON_STORE_ISO_EN_REG |
            PSC_AON_STORE_CLK_STOP_DR | PSC_AON_STORE_CLK_STOP_REG;
    }

    int_unlock(lock);
}

void hal_psc_gpio_irq_enable(enum HAL_GPIO_PIN_T pin)
{
    volatile uint32_t * const *reg;
    uint32_t index, offset;

    if (pin >= HAL_GPIO_PIN_NUM) {
        return;
    }

    index = pin / 32;
    offset = pin % 32;

#if defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_mask;
#else
    reg = bthc0_gpio_irq_mask;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4_gpio_irq_mask;
#else
    reg = m55_gpio_irq_mask;
#endif

    *reg[index] |= (1 << offset);
}

void hal_psc_gpio_irq_disable(enum HAL_GPIO_PIN_T pin)
{
    volatile uint32_t * const *reg;
    uint32_t index, offset;

    if (pin >= HAL_GPIO_PIN_NUM) {
        return;
    }

    index = pin / 32;
    offset = pin % 32;

#if defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_mask;
#else
    reg = bthc0_gpio_irq_mask;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4_gpio_irq_mask;
#else
    reg = m55_gpio_irq_mask;
#endif

    *reg[index] &= ~(1 << offset);
}

uint32_t hal_psc_gpio_irq_get_status(uint32_t *status, uint32_t cnt)
{
    volatile uint32_t * const *reg;
    const uint32_t bank_num = (HAL_GPIO_PIN_NUM + 31) / 32;

    if (cnt > bank_num) {
        cnt = bank_num;
    }

#if defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_status;
#else
    reg = bthc0_gpio_irq_status;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4_gpio_irq_status;
#else
    reg = m55_gpio_irq_status;
#endif

    for (uint32_t i = 0; i < cnt; i++) {
        status[i] = *reg[i];
    }
    return cnt;
}

BOOT_TEXT_SRAM_LOC
void hal_psc_core_ram_sleep_pd(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    psc->REG_174 |= owner;

    if (owner & (HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1)) {
        uint32_t map = 0;
        if (owner & HAL_PSC_RET_RAM_SYS0) {
            map |= 0x00FF;
        }
        if (owner & HAL_PSC_RET_RAM_SYS1) {
            map |= 0xFF00;
        }
        hal_cmu_sys_ram_sleep_cfg(map, true);
    }
    if (owner & HAL_PSC_RET_RAM_BTC) {
        hal_cmu_btc_ram_sleep_cfg(true);
    }
    if (owner & HAL_PSC_RET_RAM_BTH) {
        hal_cmu_bth_ram_sleep_cfg(true);
    }
}

SRAM_TEXT_LOC
void hal_psc_core_ram_sleep_pu(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    psc->REG_174 &= ~owner;

    if (owner & (HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1)) {
        // Allow to control the sleep state of each 128K block
    }
    if (owner & HAL_PSC_RET_RAM_BTC) {
        hal_cmu_btc_ram_sleep_cfg(false);
    }
    if (owner & HAL_PSC_RET_RAM_BTH) {
        hal_cmu_bth_ram_sleep_cfg(false);
    }
}

__STATIC_FORCEINLINE void shr_ram_psw_set(uint32_t val)
{
    __DMB();
    psc->REG_168 = (PSC_WRITE_ENABLE & 0xFC000000) | val;
    //psc->REG_16C = (PSC_WRITE_ENABLE & 0xFF000000) | val;
    //psc->REG_170 = (PSC_WRITE_ENABLE & 0xFF000000) | val;
    __DMB();
}

BOOT_TEXT_SRAM_LOC
void hal_psc_shr_ram_sleep_cfg(uint32_t map, enum HAL_PSC_SHR_RAM_PD_CFG_T cfg)
{
    uint32_t val;
    uint32_t dr_mask;

    map &= 0x1FFF;
    dr_mask = map << 13;

    val = psc->REG_168;
    if (cfg == HAL_PSC_SHR_RAM_FORCE_PU) {
        val = (val & ~map) | dr_mask;
        shr_ram_psw_set(val);
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, false);
    } else if (cfg == HAL_PSC_SHR_RAM_FORCE_PD) {
        hal_cmu_shr_ram_active_cfg(map, true);
        hal_cmu_shr_ram_sleep_cfg(map, true);
        val |= dr_mask | map;
        shr_ram_psw_set(val);
    } else if (cfg == HAL_PSC_SHR_RAM_SLEEP_PU) {
        val &= ~(dr_mask | map);
        shr_ram_psw_set(val);
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, false);
    } else {
        val = (val & ~dr_mask) | map;
        shr_ram_psw_set(val);
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, true);
    }
}

uint32_t hal_psc_btc_dpd_ram_enable(uint32_t map)
{
    uint32_t old_val;

    old_val = psc->REG_168;

    map &= 0x1FFF;
    hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_FORCE_PU);

    return old_val;
}

void hal_psc_btc_dpd_ram_disable(uint32_t sleep_cfg)
{
    uint32_t old_dr_map, cur_dr_map;
    uint32_t old_val_map, cur_val_map;
    uint32_t dr_map, val_map, map;

    old_dr_map = (sleep_cfg >> 13) & 0x1FFF;
    old_val_map = sleep_cfg & 0x1FFF;

    cur_val_map = psc->REG_168;
    cur_dr_map = (cur_val_map >> 13) & 0x1FFF;
    cur_val_map &= 0x1FFF;

    dr_map = (old_dr_map ^ cur_dr_map) & old_dr_map;
    val_map = (old_val_map ^ cur_val_map) & ~old_val_map;
    map = dr_map & val_map;
    if (map) {
        hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_FORCE_PU);
    }
    val_map = (old_val_map ^ cur_val_map) & old_val_map;
    map = dr_map & val_map;
    if (map) {
        hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_FORCE_PD);
    }
    dr_map = (old_dr_map ^ cur_dr_map) & ~old_dr_map;
    map = dr_map & val_map;
    if (map) {
        hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_SLEEP_PD);
    }
    val_map = (old_val_map ^ cur_val_map) & ~old_val_map;
    map = dr_map & val_map;
    if (map) {
        hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_SLEEP_PU);
    }
}

BOOT_TEXT_FLASH_LOC
void hal_psc_bth_init_ram_ret_mask(void)
{
    uint32_t mask;

    mask = gen_bth_shr_ram_mask(BTHC0_RAM_BASE, BTHC0_RAM_SIZE);
#if defined(BTHC1_EXTRA_RAM_SIZE) && (BTHC1_EXTRA_RAM_SIZE > 0)
    mask |= gen_bth_shr_ram_mask(BTHC1_EXTRA_RAM_BASE, BTHC1_EXTRA_RAM_SIZE);
#endif
#if defined(CORE_SLEEP_POWER_DOWN) && (defined(BTHC0_RAMRET_SIZE))
    bth_shr_pu[0] = 0;
#if defined(BTHC0_RAMRET_SIZE) && (BTHC0_RAMRET_SIZE > 0)
    bth_shr_pu[0] |= gen_bth_shr_ram_mask(BTHC0_RAMRET_BASE, BTHC0_RAMRET_SIZE);
#endif
#else
    bth_shr_pu[0] = mask;
#endif
    bth_shr_pd[0] = mask & ~bth_shr_pu[0];

    mask = gen_bth_shr_ram_mask(BTHC1_RAM_BASE, BTHC1_RAM_SIZE);
#if defined(CORE_SLEEP_POWER_DOWN) && defined(BTHC1_RAMRET_SIZE)
    bth_shr_pu[1] = gen_bth_shr_ram_mask(BTHC1_RAMRET_BASE, BTHC1_RAMRET_SIZE);
#else
    bth_shr_pu[1] = mask;
#endif
    bth_shr_pd[1] = mask & ~bth_shr_pu[1];

#if defined(CHIP_SUBSYS_BTH) && defined(CP_IN_SAME_EE)
    // CP ram is controlled by MCU
    bth_shr_pu[0] |= bth_shr_pu[1];
    bth_shr_pd[0] |= bth_shr_pd[1];
#endif
}

SRAM_TEXT_LOC
void hal_psc_bth_ram_pd_sleep(void)
{
#if defined(BTHC0_RAMRET_SIZE) && \
        ((BTHC0_RAMRET_SIZE == 0) || (BTHC0_RAMRET_BASE >= BTH_RAM2_BASE))
    hal_psc_core_ram_sleep_pd(HAL_PSC_RET_RAM_BTH);
#else
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_BTH);
#endif
    hal_psc_shr_ram_sleep_cfg(bth_shr_pu[0], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(bth_shr_pd[0], HAL_PSC_SHR_RAM_SLEEP_PD);
}

SRAM_TEXT_LOC
void hal_psc_bth_ram_ret_sleep(void)
{
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_BTH);
    hal_psc_shr_ram_sleep_cfg(bth_shr_pu[0] | bth_shr_pd[0], HAL_PSC_SHR_RAM_SLEEP_PU);
}

void hal_psc_bthc1_ram_pd_sleep(void)
{
    hal_psc_shr_ram_sleep_cfg(bth_shr_pu[1], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(bth_shr_pd[1], HAL_PSC_SHR_RAM_FORCE_PD);
}

void hal_psc_bthc1_ram_pd_wakeup(void)
{
    hal_psc_shr_ram_sleep_cfg(bth_shr_pd[1], HAL_PSC_SHR_RAM_SLEEP_PU);
}

void hal_psc_bthc1_ram_ret_sleep(void)
{
    hal_psc_shr_ram_sleep_cfg(bth_shr_pu[1] | bth_shr_pd[1], HAL_PSC_SHR_RAM_SLEEP_PU);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_hifi4_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint32_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_hifi4_itcm_ram_mask(HIFI4_ITCM_BASE, HIFI4_ITCM_SIZE);
    tcm_mask |= gen_hifi4_dtcm_ram_mask(HIFI4_DTCM_BASE, HIFI4_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(HIFI4_SYS_RAM_BASE, HIFI4_SYS_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(HIFI4_SYS_RAM_BASE, HIFI4_SYS_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(HIFI4_ITCMRET_SIZE) || defined(HIFI4_DTCMRET_SIZE) || defined(HIFI4_SYS_RAMRET_SIZE))
    dsp_tcm_pu = 0;
#ifdef HIFI4_ITCMRET_SIZE
    dsp_tcm_pu |= gen_hifi4_itcm_ram_mask(HIFI4_ITCMRET_BASE, HIFI4_ITCMRET_SIZE);
#endif
#ifdef HIFI4_DTCMRET_SIZE
    dsp_tcm_pu |= gen_hifi4_dtcm_ram_mask(HIFI4_DTCMRET_BASE, HIFI4_DTCMRET_SIZE);
#endif
#ifdef HIFI4_SYS_RAMRET_SIZE
    dsp_tcm_pu |= gen_hifi4_dsp_ram_mask(HIFI4_SYS_RAMRET_BASE, HIFI4_SYS_RAMRET_SIZE);
#else
    dsp_shr_pu = 0;
#endif
#else
    dsp_tcm_pu = tcm_mask;
    dsp_shr_pu = mask;
#endif
    dsp_tcm_pd = tcm_mask & ~dsp_tcm_pu;
    dsp_shr_pd = mask & ~dsp_shr_pu;
}

SRAM_TEXT_LOC
void hal_psc_hifi4_ram_pd_sleep(void)
{
    hal_psc_shr_ram_sleep_cfg(dsp_shr_pu, HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PD);

#ifdef NEVER_USE_M55
    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1;
    enum HAL_PSC_RET_RAM_OWNER_T owner_pu = 0;
    enum HAL_PSC_RET_RAM_OWNER_T owner_pd = mask;

    if (dsp_tcm_pu & 0x00FF) {
        owner_pu |= HAL_PSC_RET_RAM_SYS0;
    }
    if (dsp_tcm_pu & 0xFF00) {
        owner_pu |= HAL_PSC_RET_RAM_SYS1;
    }
    owner_pd &= ~owner_pu;
    if (owner_pu) {
        hal_psc_core_ram_sleep_pu(owner_pu);
        hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pu, false);
        hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pd, true);
    }
    if (owner_pd) {
        hal_psc_core_ram_sleep_pd(owner_pd);
        hal_psc_sys_core_ram_power_down(owner_pd);
    }
#else
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pu, false);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pd, true);
#endif
}

SRAM_TEXT_LOC
void hal_psc_hifi4_ram_pd_wakeup(void)
{
#ifdef NEVER_USE_M55
    hal_psc_sys_core_ram_power_up(HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1);
#endif
}

SRAM_TEXT_LOC
void hal_psc_hifi4_ram_ret_sleep(void)
{
#ifdef NEVER_USE_M55
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1);
#endif
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pu | dsp_tcm_pd, false);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_pu | dsp_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PU);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_m55_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint32_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55_itcm_ram_mask(M55_ITCM_BASE, M55_ITCM_SIZE);
    tcm_mask |= gen_m55_dtcm_ram_mask(M55_DTCM_BASE, M55_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(M55_SYS_RAM_BASE, M55_SYS_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(M55_SYS_RAM_BASE, M55_SYS_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(M55_ITCMRET_SIZE) || defined(M55_DTCMRET_SIZE) || defined(M55_SYS_RAMRET_SIZE))
    m55_tcm_pu = 0;
#ifdef M55_ITCMRET_SIZE
    m55_tcm_pu |= gen_m55_itcm_ram_mask(M55_ITCMRET_BASE, M55_ITCMRET_SIZE);
#endif
#ifdef M55_DTCMRET_SIZE
    m55_tcm_pu |= gen_m55_dtcm_ram_mask(M55_DTCMRET_BASE, M55_DTCMRET_SIZE);
#endif
#ifdef M55_SYS_RAMRET_SIZE
    m55_tcm_pu |= gen_sys_ram_mask(M55_SYS_RAMRET_BASE, M55_SYS_RAMRET_SIZE);
    m55_shr_pu = hal_psc_sys_get_shared_ram_mask(M55_SYS_RAMRET_BASE, M55_SYS_RAMRET_SIZE);
#else
    m55_shr_pu = 0;
#endif
#else
    m55_tcm_pu = tcm_mask;
    m55_shr_pu = mask;
#endif
    m55_tcm_pd = tcm_mask & ~m55_tcm_pu;
    m55_shr_pd = mask & ~m55_shr_pu;
}

SRAM_TEXT_LOC
void hal_psc_m55_ram_pd_sleep(void)
{
    hal_psc_shr_ram_sleep_cfg(m55_shr_pu, HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PD);

#ifdef BTH_AS_MAIN_MCU
    // BTH is main MCU
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu, false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd, true);
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1);
#else
    // M55 is main MCU
    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1;
    enum HAL_PSC_RET_RAM_OWNER_T owner_pu = 0;
    enum HAL_PSC_RET_RAM_OWNER_T owner_pd = mask;

    if (aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCUDSP_CLR) {
        owner_pu = mask;
    } else {
        if (m55_tcm_pu & 0x00FF) {
            owner_pu |= HAL_PSC_RET_RAM_SYS0;
        }
        if (m55_tcm_pu & 0xFF00) {
            owner_pu |= HAL_PSC_RET_RAM_SYS1;
        }
    }
    owner_pd &= ~owner_pu;
    if (owner_pu) {
        hal_psc_core_ram_sleep_pu(owner_pu);
        hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu, false);
        hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd, true);
    }
    if (owner_pd) {
        hal_psc_core_ram_sleep_pd(owner_pd);
        hal_psc_sys_core_ram_power_down(owner_pd);
    }
#endif
}

SRAM_TEXT_LOC
void hal_psc_m55_ram_pd_wakeup(void)
{
#ifndef BTH_AS_MAIN_MCU
    // M55 is main MCU
    hal_psc_sys_core_ram_power_up(HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1);
#endif
}

SRAM_TEXT_LOC
void hal_psc_m55_ram_ret_sleep(void)
{
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu | m55_tcm_pd, false);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pu | m55_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PU);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_core_init_ram_ret_mask(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_psc_bth_init_ram_ret_mask();
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_hifi4_init_ram_ret_mask();
#else
    hal_psc_m55_init_ram_ret_mask();
#endif
}

SRAM_TEXT_LOC
void hal_psc_core_ram_pd_sleep(void)
{
    uint32_t lock;

    lock = iomux_lock();

#ifdef CHIP_SUBSYS_BTH
    hal_psc_bth_ram_pd_sleep();
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_hifi4_ram_pd_sleep();
#else
    hal_psc_m55_ram_pd_sleep();
#endif

    iomux_unlock(lock);
}

SRAM_TEXT_LOC
void hal_psc_core_ram_pd_wakeup(void)
{
    uint32_t lock;

    lock = iomux_lock();

#ifdef CHIP_SUBSYS_BTH
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_hifi4_ram_pd_wakeup();
#else
    hal_psc_m55_ram_pd_wakeup();
#endif

    iomux_unlock(lock);
}

SRAM_TEXT_LOC
void hal_psc_core_ram_ret_sleep(void)
{
    uint32_t lock;

    lock = iomux_lock();

#ifdef CHIP_SUBSYS_BTH
    hal_psc_bth_ram_ret_sleep();
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_hifi4_ram_ret_sleep();
#else
    hal_psc_m55_ram_ret_sleep();
#endif

    iomux_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_btc_ram_pd_sleep(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    hal_psc_core_ram_sleep_pd(HAL_PSC_RET_RAM_BTC);

    mask = hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_SLEEP_PD);

    iomux_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_btc_ram_ret_sleep(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_BTC);

    mask = hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_SLEEP_PU);

    iomux_unlock(lock);
}
