/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#include "hal_trace.h"
#include "partition_ARMCM.h"
#include "pmu.h"
#include CHIP_SPECIFIC_HDR(reg_aonpsc)

#if defined(JTAG_BTH) || defined(JTAG_SENS) || defined(JTAG_BT)
//#define PSC_M55_ALWAYS_ON
#endif

#define PSC_WRITE_ENABLE                    0xCAFE0000

#define MAIN_STATE_IDLE                     1
#define MAIN_STATE_POWERDN                  3
#define MAIN_STATE_POWERUP                  2
#define MAIN_STATE_IDLE_DUMMY               0

enum PSC_WAKEUP_INTR_MASK_T {
    PSC_WAKEUP_INTR_MASK_GPIO                = (1 << 0),
    PSC_WAKEUP_INTR_MASK_TIMER00             = (1 << 1),
    PSC_WAKEUP_INTR_MASK_TIMER01             = (1 << 2),
    PSC_WAKEUP_INTR_MASK_TIMER10             = (1 << 3),
    PSC_WAKEUP_INTR_MASK_TIMER11             = (1 << 4),
    PSC_WAKEUP_INTR_MASK_TIMER21             = (1 << 5),
    PSC_WAKEUP_INTR_MASK_TIMER20             = (1 << 6),
    PSC_WAKEUP_INTR_MASK_WDT1                = (1 << 7),
    PSC_WAKEUP_INTR_MASK_WDT2                = (1 << 8),
    PSC_WAKEUP_INTR_MASK_INTPMU              = (1 << 9),
    PSC_WAKEUP_INTR_MASK_WDT                 = (1 << 10),
    PSC_WAKEUP_INTR_MASK_EXTPMU              = (1 << 11),
    PSC_WAKEUP_INTR_MASK_WF_AON              = (1 << 12),
    PSC_WAKEUP_INTR_MASK_CODEC               = (1 << 13),
    PSC_WAKEUP_INTR_MASK_SPI_WAKEUP          = (1 << 14),
    PSC_WAKEUP_INTR_MASK_BTC_AON             = (1 << 15),
    PSC_WAKEUP_INTR_MASK_WAKEUP_WF_FROM_BT   = (1 << 16),
    PSC_WAKEUP_INTR_MASK_WAKEUP_WF_FROM_MCU  = (1 << 17),
    PSC_WAKEUP_INTR_MASK_WAKEUP_SYS          = (1 << 18),
    PSC_WAKEUP_INTR_MASK_USB_PIN             = (1 << 19),
    PSC_WAKEUP_INTR_MASK_VAD                 = (1 << 20),
    PSC_WAKEUP_INTR_MASK_BTC_WDT             = (1 << 21),
    PSC_WAKEUP_INTR_MASK_USB                 = (1 << 22),
    PSC_WAKEUP_INTR_MASK_SDIO                = (1 << 23),
    PSC_WAKEUP_INTR_MASK_CODEC_VAD           = (1 << 24),
    PSC_WAKEUP_INTR_MASK_AON_WF              = (1 << 25),
};

enum HAL_PSC_RET_RAM_OWNER_T {
    HAL_PSC_RET_SHAREMEM_A_0    = (1 << 0),
    HAL_PSC_RET_SHAREMEM_A_1    = (1 << 1),
    HAL_PSC_RET_SHAREMEM_B      = (1 << 2),
    HAL_PSC_RET_SHAREMEM_C      = (1 << 3),
    HAL_PSC_RET_RAM_BTC         = (1 << 4),
    HAL_PSC_RET_RAM_WF          = (1 << 5),
    HAL_PSC_RET_RAM_SYS         = (1 << 6),
};

enum HAL_PSC_PSRAM_ITF_USER_T {
    HAL_PSC_PSRAM_ITF_USER_PSRAM    = (1 << 0),
    HAL_PSC_PSRAM_ITF_USER_USB      = (1 << 1),
    HAL_PSC_PSRAM_ITF_USER_EMMC     = (1 << 2),
};

enum HAL_PSC_SYS_MEM_USER_T {
    HAL_PSC_SYS_MEM_USER_SYS        = (1 << 0),
    HAL_PSC_SYS_MEM_USER_USB        = (1 << 1),
};

enum HAL_PSC_USB_ITF_USER_T {
    HAL_PSC_USB_ITF_USER_USBPLL     = (1 << 0),
    HAL_PSC_USB_ITF_USER_USB        = (1 << 1),
};

enum HAL_CORE_ID_T {
    HAL_CORE_M55C0 = 0,
    HAL_CORE_M55C1,
    HAL_CORE_M55C2,
};

#ifdef __ICCARM__
#define psc                          ((struct AONPSC_T *)AON_PSC_BASE)
#else
static struct AONPSC_T * const psc = (struct AONPSC_T *)AON_PSC_BASE;
#endif

POSSIBLY_UNUSED
static volatile uint32_t * const m55c0_gpio_irq_mask[] = {
    &psc->REG_0FC, &psc->REG_14C,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c1_gpio_irq_mask[] = {
    &psc->REG_12C, &psc->REG_154,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c2_gpio_irq_mask[] = {
    &psc->REG_134, &psc->REG_1B4,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_mask[] = {
    &psc->REG_114, &psc->REG_1AC,
};
POSSIBLY_UNUSED
static volatile uint32_t * const wf_gpio_irq_mask[] = {
    &psc->REG_144, &psc->REG_1C8,
};

POSSIBLY_UNUSED
static volatile uint32_t * const gpio_raw_irq_status[] = {
    &psc->REG_15C, &psc->REG_1C4,
};

POSSIBLY_UNUSED
static volatile uint32_t * const m55c0_gpio_irq_status[] = {
    &psc->REG_108, &psc->REG_150,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c1_gpio_irq_status[] = {
    &psc->REG_130, &psc->REG_158,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c2_gpio_irq_status[] = {
    &psc->REG_138, &psc->REG_1B8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_status[] = {
    &psc->REG_120, &psc->REG_1B0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const wf_gpio_irq_status[] = {
    &psc->REG_148, &psc->REG_1CC,
};

static uint8_t BOOT_BSS_LOC mem_mod_map;
STATIC_ASSERT(sizeof(mem_mod_map) * 8 >= HAL_PSC_MEM_MOD_QTY, "mem_mod_map size too small");

// Saved in main MCU
static uint32_t BOOT_BSS_LOC m55_tcm_ram_map[3];
static uint16_t BOOT_BSS_LOC m55_shr_ram_map[3];

// Saved in M55C0 (might be main MCU as well)
static uint32_t BOOT_BSS_LOC m55_tcm_pu[3];
static uint32_t BOOT_BSS_LOC m55_tcm_pd[3];
static uint16_t BOOT_BSS_LOC m55_shr_pu[3];
static uint16_t BOOT_BSS_LOC m55_shr_pd[3];
static uint16_t BOOT_BSS_LOC m55_shr_force_pd;

static uint32_t BOOT_BSS_LOC tcm_act_pd;
static uint32_t BOOT_BSS_LOC tcm_slp_pd;
static uint8_t BOOT_BSS_LOC shr_act_pd;
static uint8_t BOOT_BSS_LOC shr_slp_pd;

// Saved in WIFI
static uint16_t BOOT_BSS_LOC wifi_shr_pu;
static uint16_t BOOT_BSS_LOC wifi_shr_pd;

BOOT_BSS_LOC
static uint8_t m55_mod_map;
STATIC_ASSERT(sizeof(m55_mod_map) * 8 >= HAL_PSC_SYS_USER_QTY, "m55_mod_map size too small");
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (M55C2_AON_RAM_SIZE > 0)
BOOT_BSS_LOC
static uint8_t aon_ram_user_map;
#endif

BOOT_BSS_LOC
static uint8_t usb_itf_map;
STATIC_ASSERT(sizeof(usb_itf_map) >= sizeof(enum HAL_PSC_USB_ITF_USER_T), "usb_itf_map size too small");

//==============================================================
// Start of AON CMU sleep ram cfg

#include CHIP_SPECIFIC_HDR(reg_aoncmu)

#define RAM_SLP_RAM_A_0                     (1 << 0)
#define RAM_SLP_RAM_A_1                     (1 << 1)
#define RAM_SLP_RAM_A_2                     (1 << 2)
#define RAM_SLP_RAM_A_3                     (1 << 3)
#define RAM_SLP_RAM_A_4                     (1 << 4)
#define RAM_SLP_RAM_A_5                     (1 << 5)
#define RAM_SLP_RAM_A_6                     (1 << 6)
#define RAM_SLP_RAM_A_7                     (1 << 7)
#define RAM_SLP_RAM_A_8                     (1 << 0)
#define RAM_SLP_RAM_A_9                     (1 << 1)
#define RAM_SLP_RAM_A_10                    (1 << 2)
#define RAM_SLP_RAM_A_11                    (1 << 3)
#define RAM_SLP_RAM_A_12                    (1 << 4)
#define RAM_SLP_RAM_A_13                    (1 << 5)
#define RAM_SLP_RAM_A_14                    (1 << 6)
#define RAM_SLP_RAM_A_15                    (1 << 7)
#define RAM_SLP_RAM_B_0                     (1 << 0)
#define RAM_SLP_RAM_B_1                     (1 << 1)
#define RAM_SLP_RAM_B_2                     (1 << 2)
#define RAM_SLP_RAM_B_3                     (1 << 3)
#define RAM_SLP_RAM_C_0                     (1 << 0)
#define RAM_SLP_RAM_C_1                     (1 << 1)
#define RAM_SLP_RAM_C_2                     (1 << 2)
#define RAM_SLP_RAM_C_3                     (1 << 3)
#define RAM_SLP_RAM_C_4                     (1 << 4)
#define RAM_SLP_BTC_RAM0                    (1 << 0)
#define RAM_SLP_BTC_RAM1                    (1 << 1)
#define RAM_SLP_BTC_RAM2                    (1 << 2)
#define RAM_SLP_BTC_RAM3                    (1 << 3)
#define RAM_SLP_BTC_RAM4                    (1 << 4)
#define RAM_SLP_BTC_RAM5                    (1 << 5)
#define RAM_SLP_BTC_RAM6                    (1 << 6)
#define RAM_SLP_BTC_RAM7                    (1 << 7)
#define RAM_SLP_BTC_RAM8                    (1 << 8)
#define RAM_SLP_BTC_RAM9                    (1 << 9)
#define RAM_SLP_BTC_RAM10                   (1 << 10)
#define RAM_SLP_WF_RAM0                     (1 << 0)
#define RAM_SLP_WF_RAM1                     (1 << 1)
#define RAM_SLP_WF_RAM2                     (1 << 2)
#define RAM_SLP_WF_RAM3                     (1 << 3)
#define RAM_SLP_WF_RAM4                     (1 << 4)
#define RAM_SLP_WF_RAM5                     (1 << 5)
#define RAM_SLP_WF_RAM6                     (1 << 6)
#define RAM_SLP_WF_RAM7                     (1 << 7)
#define RAM_SLP_WF_RAM8                     (1 << 8)
#define RAM_SLP_WF_RAM9                     (1 << 9)
#define RAM_SLP_WF_RAM10                    (1 << 10)
#define RAM_SLP_WF_RAM11                    (1 << 11)
#define RAM_SLP_WF_RAM12                    (1 << 12)
#define RAM_SLP_WF_RAM13                    (1 << 13)
#define RAM_SLP_WF_RAM14                    (1 << 14)
#define RAM_SLP_SYS_RAM0                    (1 << 0)
#define RAM_SLP_SYS_RAM1                    (1 << 1)
#define RAM_SLP_SYS_RAM2                    (1 << 2)

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_active_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;
    uint32_t j;
    uint32_t dr_map;

#ifdef OTA_BOOT_IMAGE
    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT change ram active state in OTA_BOOT_IMAGE (default active).
    return;
#endif

    if (map == 0) {
        return;
    }

    if (pd) {
        tcm_act_pd |= map;
        dr_map = tcm_act_pd;
    } else {
        tcm_act_pd &= ~map;
        dr_map = ~tcm_act_pd;
    }

    if (!pd && dr_map) {
        mask = 0;
        for (j = 0; j < 3; j++) {
            if (j == 2) {
                if ((dr_map >> (j * 8)) & 0xF) {
                    mask |= (1 << j);
                }
            } else {
                if ((dr_map >> (j * 8)) & 0xFF) {
                    mask |= (1 << j);
                }
            }
        }
        // Cancel dr sys ram by 1MB block
        psc->REG_168 &= ~(mask | (mask << 4) | (mask << 8) | (mask << 12) );
    }

    bfv = 0;
    mask = RAM_SLP_RAM_A_0 | RAM_SLP_RAM_A_1 | RAM_SLP_RAM_A_2 | RAM_SLP_RAM_A_3 |
        RAM_SLP_RAM_A_4 | RAM_SLP_RAM_A_5 | RAM_SLP_RAM_A_6 | RAM_SLP_RAM_A_7;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D8 &= ~(PSC_AON_SHAREMEM_A_0_PG_AUTO_EN_REG(bfv));
            psc->REG_0A4 = (psc->REG_0A4 & ~(PSC_AON_SHAREMEM_A_0_RET_REG0(bfv))) | PSC_AON_SHAREMEM_A_0_PDE_REG0(bfv);
            psc->REG_0A8 = (psc->REG_0A8 & ~(PSC_AON_SHAREMEM_A_0_RET_REG1(bfv))) | PSC_AON_SHAREMEM_A_0_PDE_REG1(bfv);
        }
    }

    bfv = 0;
    mask = RAM_SLP_RAM_A_8 | RAM_SLP_RAM_A_9 | RAM_SLP_RAM_A_10 | RAM_SLP_RAM_A_11 |
        RAM_SLP_RAM_A_12 | RAM_SLP_RAM_A_13 | RAM_SLP_RAM_A_14 | RAM_SLP_RAM_A_15;
    bfv = (map >> (1 * 8)) & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D8 &= ~(PSC_AON_SHAREMEM_A_1_PG_AUTO_EN_REG(bfv));
            psc->REG_0A4 = (psc->REG_0A4 & ~(PSC_AON_SHAREMEM_A_1_RET_REG0(bfv))) | PSC_AON_SHAREMEM_A_1_PDE_REG0(bfv);
            psc->REG_0A8 = (psc->REG_0A8 & ~(PSC_AON_SHAREMEM_A_1_RET_REG1(bfv))) | PSC_AON_SHAREMEM_A_1_PDE_REG1(bfv);
        }
    }

    bfv = 0;
    mask = RAM_SLP_RAM_B_0 | RAM_SLP_RAM_B_1 | RAM_SLP_RAM_B_2 | RAM_SLP_RAM_B_3;
    bfv = (map >> (2 * 8)) & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D8 &= ~(PSC_AON_SHAREMEM_B_PG_AUTO_EN_REG(bfv));
            psc->REG_0AC = (psc->REG_0AC & ~(PSC_AON_SHAREMEM_B_RET_REG0(bfv))) | PSC_AON_SHAREMEM_B_PDE_REG0(bfv);
            psc->REG_0B0 = (psc->REG_0B0 & ~(PSC_AON_SHAREMEM_B_RET_REG1(bfv))) | PSC_AON_SHAREMEM_B_PDE_REG1(bfv);
        }
    }

    if (pd && dr_map) {
        mask = 0;
        for (j = 0; j < 3; j++) {
            if (j == 2) {
                if (((dr_map >> (j * 8)) & 0xF) == 0xF) {
                    mask |= (1 << j);
                }
            } else {
                if (((dr_map >> (j * 8)) & 0xFF) == 0xFF) {
                    mask |= (1 << j);
                }
            }
        }

        // Dr pd sys ram by 1MB block
        psc->REG_168 |= mask | (mask << 4) | (mask << 8) | (mask << 12);
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;
    uint32_t j;

    if (map == 0) {
        return;
    }

    bfv = 0;
    mask = RAM_SLP_RAM_A_0 | RAM_SLP_RAM_A_1 | RAM_SLP_RAM_A_2 | RAM_SLP_RAM_A_3 |
        RAM_SLP_RAM_A_4 | RAM_SLP_RAM_A_5 | RAM_SLP_RAM_A_6 | RAM_SLP_RAM_A_7;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D4 |= PSC_AON_SHAREMEM_A_0_POWER_MODES_REG(bfv);
        } else {
            psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_A_0_POWER_MODES_REG(bfv));
        }
        psc->REG_0D8 |= PSC_AON_SHAREMEM_A_0_PG_AUTO_EN_REG(bfv);
    }

    bfv = 0;
    mask = RAM_SLP_RAM_A_8 | RAM_SLP_RAM_A_9 | RAM_SLP_RAM_A_10 | RAM_SLP_RAM_A_11 |
        RAM_SLP_RAM_A_12 | RAM_SLP_RAM_A_13 | RAM_SLP_RAM_A_14 | RAM_SLP_RAM_A_15;
    bfv = (map >> (1 * 8)) & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D4 |= PSC_AON_SHAREMEM_A_1_POWER_MODES_REG(bfv);
        } else {
            psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_A_1_POWER_MODES_REG(bfv));
        }
        psc->REG_0D8 |= PSC_AON_SHAREMEM_A_1_PG_AUTO_EN_REG(bfv);
    }

    bfv = 0;
    mask = RAM_SLP_RAM_B_0 | RAM_SLP_RAM_B_1 | RAM_SLP_RAM_B_2 | RAM_SLP_RAM_B_3;
    bfv = (map >> (2 * 8)) & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D4 |= PSC_AON_SHAREMEM_B_POWER_MODES_REG(bfv);
        } else {
            psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_B_POWER_MODES_REG(bfv));
        }
        psc->REG_0D8 |= PSC_AON_SHAREMEM_B_PG_AUTO_EN_REG(bfv);
    }

    if (pd) {
        tcm_slp_pd |= map;
        map = tcm_slp_pd;
    } else {
        tcm_slp_pd &= ~map;
        map = ~tcm_slp_pd;
    }

    if (map == 0) {
        return;
    }

    mask = 0;
    if (pd) {
        for (j = 0; j < 3; j++) {
            if (j == 2) {
                if (((map >> (j * 8)) & 0xF) == 0xF) {
                mask |= (HAL_PSC_RET_SHAREMEM_A_0 << j);
                }
            } else {
                if (((map >> (j * 8)) & 0xFF) == 0xFF) {
                    mask |= (HAL_PSC_RET_SHAREMEM_A_0 << j);
                }
            }
        }
        // Pd sys ram in sleep by 1MB block
        psc->REG_174 |= mask;
    } else {
        for (j = 0; j < 3; j++) {
            if (j == 2) {
                if ((map >> (j * 8)) & 0xF) {
                    mask |= (HAL_PSC_RET_SHAREMEM_A_0 << j);
                }
            } else {
                if ((map >> (j * 8)) & 0xFF) {
                    mask |= (HAL_PSC_RET_SHAREMEM_A_0 << j);
                }
            }
        }
        // Pu sys ram in sleep by 1MB block
        psc->REG_174 &= ~mask;
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_shr_ram_active_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;
    uint32_t dr_map;

#ifdef OTA_BOOT_IMAGE
    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT change ram active state in OTA_BOOT_IMAGE (default active).
    return;
#endif

    if (map == 0) {
        return;
    }

    if (pd) {
        shr_act_pd |= map;
        dr_map = shr_act_pd;
    } else {
        shr_act_pd &= ~map;
        dr_map = ~shr_act_pd;
    }

    if (!pd && dr_map) {
        mask = 0;
        if (dr_map & 0x1F) {
            mask |= (1 << 3);
        }
        // Cancel dr sys ram by 1MB block
        psc->REG_168 &= ~(mask | (mask << 4) | (mask << 8) | (mask << 12));
    }

    bfv = 0;
    mask = RAM_SLP_RAM_C_0 | RAM_SLP_RAM_C_1 | RAM_SLP_RAM_C_2 | RAM_SLP_RAM_C_3 | RAM_SLP_RAM_C_4;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D8 &= ~(PSC_AON_SHAREMEM_C_PG_AUTO_EN_REG(bfv));
            psc->REG_0B4 = (psc->REG_0B4 & ~(PSC_AON_SHAREMEM_C_RET_REG0(bfv))) | PSC_AON_SHAREMEM_C_PDE_REG0(bfv);
            psc->REG_0B8 = (psc->REG_0B8 & ~(PSC_AON_SHAREMEM_C_RET_REG1(bfv))) | PSC_AON_SHAREMEM_C_PDE_REG1(bfv);
        }
    }

    if (pd && dr_map) {
        mask = 0;
        if ((dr_map & 0x1F) == 0x1F) {
            mask |= (1 << 3);
        }

        // Dr pd sys ram by 1MB block
        psc->REG_168 |= mask | (mask << 4) | (mask << 8) | (mask << 12);
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_shr_ram_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;

    if (map == 0) {
        return;
    }

    bfv = 0;
    mask = RAM_SLP_RAM_C_0 | RAM_SLP_RAM_C_1 | RAM_SLP_RAM_C_2 | RAM_SLP_RAM_C_3 | RAM_SLP_RAM_C_4;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D4 |= PSC_AON_SHAREMEM_C_POWER_MODES_REG(bfv);
        } else {
            psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_C_POWER_MODES_REG(bfv));
        }
        psc->REG_0D8 |= PSC_AON_SHAREMEM_C_PG_AUTO_EN_REG(bfv);
    }

    if (pd) {
        shr_slp_pd |= map;
        map = shr_slp_pd;
    } else {
        shr_slp_pd &= ~map;
        map = ~shr_slp_pd;
    }

    if (map == 0) {
        return;
    }

    mask = 0;
    if (pd) {
        if ((map  & 0x1F) == 0x1F) {
            mask |= HAL_PSC_RET_SHAREMEM_C;
        }
        // Pd sys ram in sleep by 1MB block
        psc->REG_174 |= mask;
    } else {
        if (map & 0x1F) {
            mask |= HAL_PSC_RET_SHAREMEM_C;
        }
        // Pu sys ram in sleep by 1MB block
        psc->REG_174 &= ~mask;
    }
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_sys_sram3_active_cfg(void)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    val = psc->REG_168;
    val |= PSC_AON_SHAREMEM_C_CE_PSW_EN_DR | PSC_AON_SHAREMEM_C_CE_PSW_EN_M_DR;
    val &= ~(PSC_AON_SHAREMEM_C_CE_PSW_EN_REG | PSC_AON_SHAREMEM_C_CE_PSW_EN_M_REG);
    psc->REG_168 = val;

    mask = RAM_SLP_RAM_C_0 | RAM_SLP_RAM_C_1 | RAM_SLP_RAM_C_2 | RAM_SLP_RAM_C_3 | RAM_SLP_RAM_C_4;
    bfv = 0x1F & mask;
    psc->REG_0D8 |= PSC_AON_SHAREMEM_C_PG_AUTO_EN_REG(bfv);//auto
    psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_C_POWER_MODES_REG(bfv));//ret
}

SRAM_TEXT_LOC
void hal_cmu_btc_ram_sleep_cfg(int pd)
{
    uint32_t bfv;

    bfv = RAM_SLP_BTC_RAM0 | RAM_SLP_BTC_RAM1 | RAM_SLP_BTC_RAM2 | RAM_SLP_BTC_RAM3 | RAM_SLP_BTC_RAM4 |
        RAM_SLP_BTC_RAM5 | RAM_SLP_BTC_RAM6 | RAM_SLP_BTC_RAM7 | RAM_SLP_BTC_RAM8 | RAM_SLP_BTC_RAM9 | RAM_SLP_BTC_RAM10;
    if (pd) {
        psc->REG_0D0 |= PSC_AON_BTC_POWER_MODES_REG(bfv);
    } else {
        psc->REG_0D0 &= ~(PSC_AON_BTC_POWER_MODES_REG(bfv));
    }
    psc->REG_0D8 |= PSC_AON_BTC_PG_AUTO_EN_REG;
}

SRAM_TEXT_LOC
void hal_cmu_wifi_ram_sleep_cfg(int pd)
{
    uint32_t bfv;

    bfv = RAM_SLP_WF_RAM0 | RAM_SLP_WF_RAM1 | RAM_SLP_WF_RAM2 | RAM_SLP_WF_RAM3 | RAM_SLP_WF_RAM4 |
        RAM_SLP_WF_RAM5 | RAM_SLP_WF_RAM6 | RAM_SLP_WF_RAM7 | RAM_SLP_WF_RAM8 | RAM_SLP_WF_RAM9 |
        RAM_SLP_WF_RAM10 | RAM_SLP_WF_RAM11 | RAM_SLP_WF_RAM12 | RAM_SLP_WF_RAM13 | RAM_SLP_WF_RAM14;
    if (pd) {
        psc->REG_0D0 |= PSC_AON_WF_POWER_MODES_REG(bfv);
    } else {
        psc->REG_0D0 &= ~(PSC_AON_WF_POWER_MODES_REG(bfv));
    }
    psc->REG_0D8 |= PSC_AON_WF_PG_AUTO_EN_REG;
}

void hal_cmu_sys_core_cache_active_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;

    if (map == 0) {
        return;
    }

    bfv = 0;
    mask = RAM_SLP_SYS_RAM0 | RAM_SLP_SYS_RAM1 | RAM_SLP_SYS_RAM2;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D8 &= ~(PSC_AON_SYS_PG_AUTO_EN_REG(bfv));
            psc->REG_08C = (psc->REG_08C & ~(PSC_AON_SYS_RET_REG0(bfv))) | PSC_AON_SYS_PDE_REG0(bfv);
            psc->REG_090 = (psc->REG_090 & ~(PSC_AON_SYS_RET_REG1(bfv))) | PSC_AON_SYS_PDE_REG1(bfv);
        }
    }
}

void hal_cmu_sys_core_cache_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t mask;

    if (map == 0) {
        return;
    }

    bfv = 0;
    mask = RAM_SLP_SYS_RAM0 | RAM_SLP_SYS_RAM1 | RAM_SLP_SYS_RAM2;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            psc->REG_0D0 |= PSC_AON_SYS_POWER_MODES_REG(bfv);
        } else {
            psc->REG_0D0 &= ~(PSC_AON_SYS_POWER_MODES_REG(bfv));
        }
        psc->REG_0D8 |= PSC_AON_SYS_PG_AUTO_EN_REG(bfv);
    }
}

void hal_psc_ram_ret_during_reset(void)
{
    // Sleep retention
    psc->REG_0D8 |= PSC_AON_SHAREMEM_A_0_PG_AUTO_EN_REG(0xFF) | PSC_AON_SHAREMEM_A_1_PG_AUTO_EN_REG(0xFF) |
		PSC_AON_SHAREMEM_B_PG_AUTO_EN_REG(0xF) | PSC_AON_SHAREMEM_C_PG_AUTO_EN_REG(0x1F);
    psc->REG_0D4 &= ~(PSC_AON_SHAREMEM_A_0_POWER_MODES_REG(0xFF) | PSC_AON_SHAREMEM_A_1_POWER_MODES_REG(0xFF) |
		PSC_AON_SHAREMEM_B_POWER_MODES_REG(0xF) | PSC_AON_SHAREMEM_B_POWER_MODES_REG(0x1F));
    psc->REG_0D8;
    __DSB();

    // Not dr pd sys ram
    psc->REG_168 = 0;

    // Sleep pu
    if (hal_get_chip_metal_id() >= HAL_CHIP_METAL_ID_1) {
        psc->REG_20C &= ~PSC_AON_WF_RETMEM_PDEN_NEW;
    } else {
        psc->REG_174 |= PSC_AON_WF_RETMEM_PDEN;
    }
    psc->REG_174 &= ~(PSC_AON_SHAREMEM_A_0_CE_PDEN | PSC_AON_SHAREMEM_A_1_CE_PDEN |
        PSC_AON_SHAREMEM_B_0_CE_PDEN |  PSC_AON_SHAREMEM_C_CE_PDEN |
        PSC_AON_BTC_RETMEM_PDEN);
    psc->REG_174;
    __DSB();
}

// End of AON CMU sleep ram cfg
//==============================================================

BOOT_TEXT_FLASH_LOC
static void hal_psc_jtag_select_sys(void)
{
    psc->REG_164 = PSC_AON_JTAG_SEL_CFG(0);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_m55(void)
{
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_dsp(void)
{
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_hp(void)
{
    psc->REG_164 = PSC_AON_JTAG_SEL_CFG(1);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_bt(void)
{
    psc->REG_164 = PSC_AON_JTAG_SEL_CFG(2);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_mcu(void)
{
    hal_psc_jtag_select_sys_m55();
}

__STATIC_FORCEINLINE uint32_t gen_ram_mask(uint32_t start, uint32_t end)
{
    uint32_t idx, cnt;

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    return ((1 << cnt) - 1) << idx;
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c0_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    start = ram_start - SYS_M55C0_MIN_ITCM_BASE;
    end = ram_start + ram_size - SYS_M55C0_MIN_ITCM_BASE;
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c0_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM3_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C0_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_M55C0_MIN_DTCM_BASE;
    return gen_ram_mask(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c1_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    start = ram_start - SYS_M55C1_MIN_ITCM_BASE;
    end = ram_start + ram_size - SYS_M55C1_MIN_ITCM_BASE;
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c1_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM3_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C1_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_M55C1_MIN_DTCM_BASE;
    return gen_ram_mask(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c2_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    start = ram_start - SYS_M55C2_MIN_ITCM_BASE;
    end = ram_start + ram_size - SYS_M55C2_MIN_ITCM_BASE;
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c2_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM3_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C2_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_M55C2_MIN_DTCM_BASE;
    return gen_ram_mask(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_sys_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    if (ram_start >= SYS_RAM3_BASE) {
        return 0;
    }
    start = ram_start - SYS_RAM0_BASE;
    if (ram_start + ram_size < SYS_RAM3_BASE) {
        end = ram_start + ram_size - SYS_RAM0_BASE;
    } else {
        end = SYS_RAM3_BASE - SYS_RAM0_BASE;
    }
    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_psc_sys_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end;

    if (base <= SYS_RAM3_BASE) {
        start = 0;
    } else {
        start = base - SYS_RAM3_BASE;
    }

    end = base + size;
    if (end <= SYS_RAM3_BASE) {
        end = 0;
    } else {
        end = end - SYS_RAM3_BASE;
    }

    return gen_ram_mask(start, end);
}


BOOT_TEXT_FLASH_LOC
uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end;

    if (base <= BTC_MIN_ROM_RAM_BASE) {
        start = 0;
    } else {
        start = base - BTC_MIN_ROM_RAM_BASE;
    }

    end = base + size;
    if (end <= BTC_MIN_ROM_RAM_BASE) {
        end = 0;
    } else {
        end = end - BTC_MIN_ROM_RAM_BASE;
    }

    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_cmu_wifi_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end;
    uint32_t mask;

    if (base <= WIFI_MIN_ROM_RAM_BASE) {
        start = 0;
    } else {
        start = base - WIFI_MIN_ROM_RAM_BASE;
    }

    end = base + size;
    if (end <= WIFI_MIN_ROM_RAM_BASE) {
        end = 0;
    } else {
        end = end - WIFI_MIN_ROM_RAM_BASE;
    }
    mask = gen_ram_mask(WIFI_MAX_ROM_RAM_SIZE - end, WIFI_MAX_ROM_RAM_SIZE - start);
    mask |= (1 << 4);

    return mask;
}

static void BOOT_TEXT_FLASH_LOC hal_psc_init_ret_ram_cfg(void)
{
    // M55 ITCM
    if (SYS_M55C0_ITCM_SIZE) {
        m55_tcm_ram_map[0] |= gen_m55c0_itcm_ram_mask(SYS_M55C0_ITCM_BASE, SYS_M55C0_ITCM_SIZE);
    }
    if (SYS_M55C1_ITCM_SIZE) {
        m55_tcm_ram_map[1] |= gen_m55c1_itcm_ram_mask(SYS_M55C1_ITCM_BASE, SYS_M55C1_ITCM_SIZE);
    }
    if (SYS_M55C2_ITCM_SIZE) {
        m55_tcm_ram_map[2] |= gen_m55c2_itcm_ram_mask(SYS_M55C2_ITCM_BASE, SYS_M55C2_ITCM_SIZE);
    }
    // M55 DTCM
    if (SYS_M55C0_DTCM_SIZE) {
        m55_tcm_ram_map[0] |= gen_m55c0_dtcm_ram_mask(SYS_M55C0_DTCM_BASE, SYS_M55C0_DTCM_SIZE);
    }
    if (SYS_M55C1_DTCM_SIZE) {
        m55_tcm_ram_map[1] |= gen_m55c1_dtcm_ram_mask(SYS_M55C1_DTCM_BASE, SYS_M55C1_DTCM_SIZE);
    }
    if (SYS_M55C2_DTCM_SIZE) {
        m55_tcm_ram_map[2] |= gen_m55c2_dtcm_ram_mask(SYS_M55C2_DTCM_BASE, SYS_M55C2_DTCM_SIZE);
    }

    // M55 SYS RAM
    if (SYS_M55C0_AXI_RAM_SIZE && SYS_M55C0_AXI_RAM_BASE < SYS_RAM3_BASE) {
        m55_tcm_ram_map[0] |= gen_sys_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    }
    if (SYS_M55C1_AXI_RAM_SIZE && SYS_M55C1_AXI_RAM_BASE < SYS_RAM3_BASE) {
        m55_tcm_ram_map[1] |= gen_sys_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    }
    if (SYS_M55C2_AXI_RAM_SIZE && SYS_M55C2_AXI_RAM_BASE < SYS_RAM3_BASE) {
        m55_tcm_ram_map[2] |= gen_sys_ram_mask(SYS_M55C2_AXI_RAM_BASE, SYS_M55C2_AXI_RAM_SIZE);
    }

    // M55 SHR RAM
    if (SYS_M55C0_AXI_RAM_SIZE) {
        m55_shr_ram_map[0] = hal_psc_sys_get_shared_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    }
    if (SYS_M55C1_AXI_RAM_SIZE) {
        m55_shr_ram_map[1] = hal_psc_sys_get_shared_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    }
    if (SYS_M55C2_AXI_RAM_SIZE) {
        m55_shr_ram_map[2] = hal_psc_sys_get_shared_ram_mask(SYS_M55C2_AXI_RAM_BASE, SYS_M55C2_AXI_RAM_SIZE);
    }

    // Init all the ram to pd with domain
    uint32_t val = 0xF0F;
    psc->REG_168 = val;
    //psc->REG_170 = val;
    psc->REG_174 = PSC_AON_SHAREMEM_A_0_CE_PDEN | PSC_AON_SHAREMEM_A_1_CE_PDEN |
        PSC_AON_SHAREMEM_B_0_CE_PDEN |  PSC_AON_SHAREMEM_C_CE_PDEN |
        PSC_AON_BTC_RETMEM_PDEN;
    if (hal_get_chip_metal_id() >= HAL_CHIP_METAL_ID_1) {
        psc->REG_20C |= PSC_AON_WF_RETMEM_PDEN_NEW;
    } else {
        psc->REG_174 |= PSC_AON_WF_RETMEM_PDEN;
    }

    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT power down the unused ram in OTA_BOOT_IMAGE.
#ifndef OTA_BOOT_IMAGE
    uint32_t ram_map32;
    uint16_t ram_map16;

    // Power down sys ram of subordinate cores, and unused sys ram
    ram_map32 = ~m55_tcm_ram_map[0];
    hal_cmu_sys_ram_active_cfg(ram_map32, true);

    // Power down shared ram of subordinate cores, and unused shared ram
    ram_map16 = 0;
    ram_map16 |= m55_shr_ram_map[0];
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (M55C2_AON_RAM_SIZE > 0)
    ram_map16 |= (1 << 0);
    hal_psc_shr_ram_sleep_cfg((1 << 0), HAL_PSC_SHR_RAM_SLEEP_PU);
#endif

    // No need to force pd btc ram, for it will be pd along with btc domain
    if (BTC_ROM_RAM_SIZE) {
        ram_map16 |= hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    }
    // No need to force pd wifi ram, for it will be pd along with wifi domain
    if (WIFI_ROM_RAM_SIZE) {
        ram_map16 |= hal_cmu_wifi_get_shared_ram_mask(WIFI_ROM_RAM_BASE, WIFI_ROM_RAM_SIZE);
    }
    ram_map16 = 0x1F & ~ram_map16;
    hal_psc_shr_ram_sleep_cfg(ram_map16, HAL_PSC_SHR_RAM_FORCE_PD);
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
        PSC_WAKEUP_INTR_MASK_USB_PIN |
        PSC_WAKEUP_INTR_MASK_CODEC_VAD;

    // Setup SYS interrupt mask
    psc->REG_100 = PSC_WAKEUP_INTR_MASK_GPIO |
        PSC_WAKEUP_INTR_MASK_TIMER00 | PSC_WAKEUP_INTR_MASK_TIMER01 |
        PSC_WAKEUP_INTR_MASK_TIMER10 | PSC_WAKEUP_INTR_MASK_TIMER11 |
        PSC_WAKEUP_INTR_MASK_TIMER20 | PSC_WAKEUP_INTR_MASK_TIMER21 |
        PSC_WAKEUP_INTR_MASK_WAKEUP_SYS |
#ifdef MCU_SPI_SLAVE_WAKEUP
        PSC_WAKEUP_INTR_MASK_SPI_WAKEUP |
#endif
        0;

    // Setup VAD interrupt mask
    psc->REG_104 |= PSC_AON_VAD_WAKEUP_INTR_MASK(1 << 20);

    // Setup BTC interrupt mask
    psc->REG_118 = PSC_WAKEUP_INTR_MASK_BTC_AON;

    // Setup WIFI interrupt mask
    psc->REG_198 = PSC_WAKEUP_INTR_MASK_WF_AON;
#endif // !ARM_CMNS

    hal_psc_init_ret_ram_cfg();

#if !defined(ARM_CMNS)
    // This is M55
    psc->REG_100 |= mcu_wake_mask;

    // Jtag select main mcu
    hal_psc_jtag_select_mcu();

    psc->REG_008 = PSC_AON_SYS_POWERDN_TIMER5(0);
    psc->REG_00C = PSC_AON_SYS_POWERUP_TIMER2(0);
    psc->REG_180 |= PSC_AON_SYS_PWRON_PRE_SEL |
        PSC_AON_SYS_PWRDN_PRE_SEL;

    psc->REG_17C |= PSC_WRITE_ENABLE |
        PSC_AON_USB_INTF_PSW_EN_REG | PSC_AON_USB_INTF_ISO_EN_REG;
#endif // !ARM_CMNS
}

void hal_psc_update_power_timer(int sleep_rc, unsigned rc_clock_mhz)
{
    uint32_t timer5;
    uint32_t timer2;
    const uint32_t power_timer_rc_us = 5;

    if (sleep_rc) {
        timer5 = power_timer_rc_us * rc_clock_mhz;
        timer2 = power_timer_rc_us * rc_clock_mhz;
    } else {
        timer5 = 0;
        timer2 = 0;
    }

    psc->REG_008 = SET_BITFIELD(psc->REG_008, PSC_AON_SYS_POWERDN_TIMER5, timer5);
    psc->REG_00C = SET_BITFIELD(psc->REG_00C, PSC_AON_SYS_POWERUP_TIMER2, timer2);

    if (sleep_rc) {
        if (timer5 > (PSC_AON_SYS_POWERDN_TIMER5_MASK >> PSC_AON_SYS_POWERDN_TIMER5_SHIFT)) {
            timer5 -= (PSC_AON_SYS_POWERDN_TIMER5_MASK >> PSC_AON_SYS_POWERDN_TIMER5_SHIFT);
        } else {
            timer5 = 0;
        }
        if (timer2 > (PSC_AON_SYS_POWERUP_TIMER2_MASK >> PSC_AON_SYS_POWERUP_TIMER2_SHIFT)) {
            timer2 -= (PSC_AON_SYS_POWERUP_TIMER2_MASK >> PSC_AON_SYS_POWERUP_TIMER2_SHIFT);
        } else {
            timer2 = 0;
        }
        if (timer5 || timer2) {
            psc->REG_180 = (psc->REG_180 &
                ~(PSC_AON_SYS_POWERDN_TIMER5_PLUS_MASK | PSC_AON_SYS_POWERUP_TIMER2_PLUS_MASK)) |
                PSC_AON_SYS_POWERDN_TIMER5_PLUS(timer5) | PSC_AON_SYS_POWERUP_TIMER2_PLUS(timer2);
        }
    }
}

uint32_t hal_psc_get_power_loop_cycle_cnt(void)
{
    return 0;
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

BOOT_TEXT_FLASH_LOC
void hal_psc_sys_enable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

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
    if (val & PSC_AON_SYS_MEM_PSW_EN_REG) {
        psc->REG_018 = PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_SYS_RESETN_ASSERT_REG) {
        psc->REG_018 = PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYS_ISO_EN_REG) {
        psc->REG_018 = PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR |
            PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
    }
    if (val & PSC_AON_SYS_CLK_STOP_REG) {
        psc->REG_018 = PSC_WRITE_ENABLE |
            PSC_AON_SYS_MEM_PSW_EN_DR |
            PSC_AON_SYS_PSW_EN_DR |
            PSC_AON_SYS_RESETN_ASSERT_DR |
            PSC_AON_SYS_ISO_EN_DR |
            PSC_AON_SYS_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_sys_disable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

    if (user > HAL_PSC_SYS_USER_QTY) {
        return;
    }

    val = psc->REG_018;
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
        PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG |
        PSC_AON_SYS_PSW_EN_DR |
        PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
        PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
        PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
    psc->REG_018 = val | PSC_WRITE_ENABLE |
        PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG |
        PSC_AON_SYS_PSW_EN_DR | PSC_AON_SYS_PSW_EN_REG |
        PSC_AON_SYS_RESETN_ASSERT_DR | PSC_AON_SYS_RESETN_ASSERT_REG |
        PSC_AON_SYS_ISO_EN_DR | PSC_AON_SYS_ISO_EN_REG |
        PSC_AON_SYS_CLK_STOP_DR | PSC_AON_SYS_CLK_STOP_REG;
}

void SRAM_TEXT_LOC hal_psc_sys_core_ram_power_down(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_SHAREMEM_A_0 | HAL_PSC_RET_SHAREMEM_A_1 |
        HAL_PSC_RET_SHAREMEM_B;

    if ((owner & mask) == mask) {
        psc->REG_018 |= PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
    }
}

void SRAM_TEXT_LOC hal_psc_sys_core_ram_power_up(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    uint32_t val;

    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_SHAREMEM_A_0 | HAL_PSC_RET_SHAREMEM_A_1 |
        HAL_PSC_RET_SHAREMEM_B;

    if (owner & mask) {
        val = psc->REG_018;
        if (val & PSC_AON_SYS_MEM_PSW_EN_REG) {
            psc->REG_018 = (val & ~PSC_AON_SYS_MEM_PSW_EN_REG) | PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR;
            psc_reg_update_wait_us(30);
        }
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
    uint32_t lock = TZ_aon_reg_secure_set();
    psc->REG_018 = val;
    TZ_aon_reg_secure_clear(lock);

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

BOOT_TEXT_FLASH_LOC
static void hal_psc_aon_ram_force_pd(enum HAL_PSC_SYS_USER_T user, bool enable)
{
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (M55C2_AON_RAM_SIZE > 0)
    uint32_t llock, glock;
    enum HAL_PSC_SHR_RAM_PD_CFG_T pd_cfg;
    bool update = false;

    pd_cfg = enable ? HAL_PSC_SHR_RAM_FORCE_PD : HAL_PSC_SHR_RAM_SLEEP_PU;

    llock = int_lock();

    if (enable) {
        if (aon_ram_user_map == (1 << user)) {
            update = true;
        }
        aon_ram_user_map &= ~(1 << user);
    } else {
        if (aon_ram_user_map == 0) {
            update = true;
        }
        aon_ram_user_map |= (1 << user);
    }

    if (update) {
        glock = iomux_lock();
        hal_psc_shr_ram_sleep_cfg((1 << 0), pd_cfg);
        iomux_unlock(glock);
    }

    int_unlock(llock);
#endif
}

#ifndef PSC_M55_ALWAYS_ON
__STATIC_FORCEINLINE void psc_sys_m55cx_enable(enum HAL_PSC_SYS_USER_T user)
{
}

__STATIC_FORCEINLINE void psc_sys_m55cx_disable(enum HAL_PSC_SYS_USER_T user)
{
}
#endif

void BOOT_TEXT_FLASH_LOC hal_psc_sys_m55_enable(void)
{
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C0, false);
#ifndef PSC_M55_ALWAYS_ON
    hal_psc_sys_enable(HAL_PSC_SYS_USER_M55C0);
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[0], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[0], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[0], HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);

#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_enable(HAL_PSC_SYS_USER_M55C0);
#endif

#ifdef JTAG_M55
    hal_psc_jtag_select_sys_m55();
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_m55_disable(void)
{
#ifdef JTAG_M55
    hal_psc_jtag_select_mcu();
#endif

#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_disable(HAL_PSC_SYS_USER_M55C0);
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[0], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[0], HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);

#ifndef PSC_M55_ALWAYS_ON
    hal_psc_sys_disable(HAL_PSC_SYS_USER_M55C0);
#endif
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C0, true);
}

void SRAM_TEXT_LOC hal_psc_sys_m55_auto_power_down(void)
{
    uint32_t lock = TZ_aon_reg_secure_set();
    psc->REG_094 = PSC_WRITE_ENABLE | 0;
    TZ_aon_reg_secure_clear(lock);
    //while (GET_BITFIELD(psc->REG_088, PSC_AON_SYSCPU0_MAIN_STATE) != MAIN_STATE_IDLE) {}
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    // Note that if sleep mode is HAL_CMU_LPU_SLEEP_MODE_CPU_PD_BUS_32K, the core will NOT
    // be powered down, for the subsys cannot go into sleep mode
    psc->REG_084 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU0_PG_AUTO_EN | PSC_AON_SYSCPU0_PG_HW_EN;
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    __DSB();
#else

    psc->REG_000 = PSC_WRITE_ENABLE | PSC_AON_SYS_PG_AUTO_EN;
    lock = TZ_aon_reg_secure_set();
    psc->REG_010 = PSC_WRITE_ENABLE | PSC_AON_SYS_POWERDN_START;
    TZ_aon_reg_secure_clear(lock);
#endif
}

void SRAM_TEXT_LOC hal_psc_sys_m55_auto_wakeup(void)
{
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_084 = PSC_WRITE_ENABLE | 0;
#endif
}

void hal_psc_sys_m55c1_enable(void)
{
    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[1], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[1], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[1], HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);
}

void hal_psc_sys_m55c1_disable(void)
{
    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[1], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[1], HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);
}

void hal_psc_sys_m55c2_enable(void)
{
    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[2], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[2], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[2], HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);
}

void hal_psc_sys_m55c2_disable(void)
{
    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[2], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[2], HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);
}

void SRAM_TEXT_LOC hal_psc_core_auto_power_down(int core_only)
{
#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_auto_power_down();
#else
#ifdef CHIP_ROLE_CP
#ifdef CHIP_SUBSYS_M55C1
    hal_cmu_m55c1_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m55c1_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M55C1
        while (1);
    }
#elif defined(CHIP_SUBSYS_M55C2)
    hal_cmu_m55c2_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m55c2_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M55C1
        while (1);
    }
#else
    hal_cmu_m55c0_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m55c0_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M55C2
        while (1);
    }
#endif
#else
#ifdef ARM_CMNS
    hal_sleep_se_enter_sleep();
#else
    hal_psc_sys_auto_power_down(core_only);
    hal_psc_sys_m55_auto_power_down();
#endif
#endif
#endif
}

void SRAM_TEXT_LOC hal_psc_core_auto_wakeup(void)
{
#ifndef CHIP_ROLE_CP
#ifndef ARM_CMNS
#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_auto_wakeup();
#else
    hal_psc_sys_m55_auto_wakeup();
    hal_psc_sys_auto_wakeup();
#endif
#endif
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_codec_enable(void)
{
    uint32_t val;

    psc->REG_1E4 = PSC_AON_CODEC_MEM_CCE_DR | PSC_AON_CODEC_MEM_CCE_REG | PSC_AON_CODEC_MEM_CPE_DR;
    val = psc->REG_06C;
    if (val & PSC_AON_CODEC_PSW_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
            PSC_AON_CODEC_PSW_EN_M_DR | PSC_AON_CODEC_PSW_EN_M_REG |
            PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_CODEC_PSW_EN_M_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
            PSC_AON_CODEC_PSW_EN_M_DR |
            PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    if (val & PSC_AON_CODEC_MEM_PSW_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
            PSC_AON_CODEC_PSW_EN_M_DR |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_CODEC_MEM_PSW_EN_M_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR |
            PSC_AON_CODEC_PSW_EN_M_DR |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    psc->REG_1E4 = PSC_AON_CODEC_MEM_CCE_DR | PSC_AON_CODEC_MEM_CPE_DR;
    if (val & PSC_AON_CODEC_RESETN_ASSERT_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR |
            PSC_AON_CODEC_PSW_EN_M_DR |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR |
            PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    if (val & PSC_AON_CODEC_ISO_EN_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR |
            PSC_AON_CODEC_PSW_EN_M_DR |
            PSC_AON_CODEC_MEM_PSW_EN_DR |
            PSC_AON_CODEC_PSW_EN_DR |
            PSC_AON_CODEC_RESETN_ASSERT_DR |
            PSC_AON_CODEC_ISO_EN_DR |
            PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    }
    if (val & PSC_AON_CODEC_CLK_STOP_REG) {
        psc->REG_06C = PSC_WRITE_ENABLE |
            PSC_AON_CODEC_MEM_PSW_EN_M_DR |
            PSC_AON_CODEC_PSW_EN_M_DR |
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
        PSC_AON_CODEC_MEM_PSW_EN_M_DR |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_1E4 = PSC_AON_CODEC_MEM_CCE_DR | PSC_AON_CODEC_MEM_CCE_REG | PSC_AON_CODEC_MEM_CPE_DR;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
        PSC_AON_CODEC_PSW_EN_M_DR |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_06C = val | PSC_WRITE_ENABLE |
        PSC_AON_CODEC_MEM_PSW_EN_M_DR | PSC_AON_CODEC_MEM_PSW_EN_M_REG |
        PSC_AON_CODEC_PSW_EN_M_DR | PSC_AON_CODEC_PSW_EN_M_REG |
        PSC_AON_CODEC_MEM_PSW_EN_DR | PSC_AON_CODEC_MEM_PSW_EN_REG |
        PSC_AON_CODEC_PSW_EN_DR | PSC_AON_CODEC_PSW_EN_REG |
        PSC_AON_CODEC_RESETN_ASSERT_DR | PSC_AON_CODEC_RESETN_ASSERT_REG |
        PSC_AON_CODEC_ISO_EN_DR | PSC_AON_CODEC_ISO_EN_REG |
        PSC_AON_CODEC_CLK_STOP_DR | PSC_AON_CODEC_CLK_STOP_REG;
    psc->REG_1E4 = PSC_AON_CODEC_MEM_CCE_DR | PSC_AON_CODEC_MEM_CPE_DR;
}

void BOOT_TEXT_FLASH_LOC hal_psc_u55_enable(void)
{
    uint32_t val;

    psc->REG_050 = PSC_AON_NPU_MEM_CCE_DR | PSC_AON_NPU_MEM_CCE_REG | PSC_AON_NPU_MEM_CPE_DR;
    val = psc->REG_218;
    if (val & PSC_AON_NPU_PSW_EN_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
            PSC_AON_NPU_PSW_EN_M_DR | PSC_AON_NPU_PSW_EN_M_REG |
            PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
            PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_NPU_PSW_EN_M_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
            PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    }
    if (val & PSC_AON_NPU_MEM_PSW_EN_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
            PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_NPU_MEM_PSW_EN_M_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
            PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    }
    psc->REG_050 = PSC_AON_NPU_MEM_CCE_DR | PSC_AON_NPU_MEM_CPE_DR;
    if (val & PSC_AON_NPU_RESETN_ASSERT_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR |
            PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    }
    hal_cmu_u55_reset_clear();
    if (val & PSC_AON_NPU_ISO_EN_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR |
            PSC_AON_NPU_ISO_EN_DR |
            PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    }
    if (val & PSC_AON_NPU_CLK_STOP_REG) {
        psc->REG_218 = PSC_WRITE_ENABLE |
            PSC_AON_NPU_MEM_PSW_EN_M_DR |
            PSC_AON_NPU_PSW_EN_M_DR |
            PSC_AON_NPU_MEM_PSW_EN_DR |
            PSC_AON_NPU_PSW_EN_DR |
            PSC_AON_NPU_RESETN_ASSERT_DR |
            PSC_AON_NPU_ISO_EN_DR |
            PSC_AON_NPU_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_u55_disable(void)
{
    uint32_t val;

    val = psc->REG_218;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR |
        PSC_AON_NPU_PSW_EN_DR |
        PSC_AON_NPU_RESETN_ASSERT_DR |
        PSC_AON_NPU_ISO_EN_DR |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR |
        PSC_AON_NPU_PSW_EN_DR |
        PSC_AON_NPU_RESETN_ASSERT_DR |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    hal_cmu_u55_reset_set();
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR |
        PSC_AON_NPU_PSW_EN_DR |
        PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_050 = PSC_AON_NPU_MEM_CCE_DR | PSC_AON_NPU_MEM_CCE_REG | PSC_AON_NPU_MEM_CPE_DR;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
        PSC_AON_NPU_PSW_EN_DR |
        PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
        PSC_AON_NPU_PSW_EN_DR |
        PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
        PSC_AON_NPU_PSW_EN_M_DR |
        PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
        PSC_AON_NPU_PSW_EN_DR | PSC_AON_NPU_PSW_EN_REG |
        PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_218 = val | PSC_WRITE_ENABLE |
        PSC_AON_NPU_MEM_PSW_EN_M_DR | PSC_AON_NPU_MEM_PSW_EN_M_REG |
        PSC_AON_NPU_PSW_EN_M_DR | PSC_AON_NPU_PSW_EN_M_REG |
        PSC_AON_NPU_MEM_PSW_EN_DR | PSC_AON_NPU_MEM_PSW_EN_REG |
        PSC_AON_NPU_PSW_EN_DR | PSC_AON_NPU_PSW_EN_REG |
        PSC_AON_NPU_RESETN_ASSERT_DR | PSC_AON_NPU_RESETN_ASSERT_REG |
        PSC_AON_NPU_ISO_EN_DR | PSC_AON_NPU_ISO_EN_REG |
        PSC_AON_NPU_CLK_STOP_DR | PSC_AON_NPU_CLK_STOP_REG;
    psc->REG_050 = PSC_AON_NPU_MEM_CCE_DR | PSC_AON_NPU_MEM_CPE_DR;
}

void BOOT_TEXT_FLASH_LOC hal_psc_apsram_enable(void)
{
    uint32_t val;

    psc->REG_04C = PSC_AON_APSRAM_MEM_CCE_DR | PSC_AON_APSRAM_MEM_CCE_REG | PSC_AON_APSRAM_MEM_CPE_DR;
    val = psc->REG_204;
    if (val & PSC_AON_APSRAM_PSW_EN_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
            PSC_AON_APSRAM_PSW_EN_M_DR | PSC_AON_APSRAM_PSW_EN_M_REG |
            PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
            PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_APSRAM_PSW_EN_M_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
            PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_APSRAM_MEM_PSW_EN_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
            PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_APSRAM_MEM_PSW_EN_M_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
            PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    }
    psc->REG_04C = PSC_AON_APSRAM_MEM_CCE_DR | PSC_AON_APSRAM_MEM_CPE_DR;
    if (val & PSC_AON_APSRAM_RESETN_ASSERT_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR |
            PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    }
    hal_cmu_apsram_reset_clear();
    if (val & PSC_AON_APSRAM_ISO_EN_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR |
            PSC_AON_APSRAM_ISO_EN_DR |
            PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_APSRAM_CLK_STOP_REG) {
        psc->REG_204 = PSC_WRITE_ENABLE |
            PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
            PSC_AON_APSRAM_PSW_EN_M_DR |
            PSC_AON_APSRAM_MEM_PSW_EN_DR |
            PSC_AON_APSRAM_PSW_EN_DR |
            PSC_AON_APSRAM_RESETN_ASSERT_DR |
            PSC_AON_APSRAM_ISO_EN_DR |
            PSC_AON_APSRAM_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_apsram_disable(void)
{
    uint32_t val;

    val = psc->REG_204;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR |
        PSC_AON_APSRAM_PSW_EN_DR |
        PSC_AON_APSRAM_RESETN_ASSERT_DR |
        PSC_AON_APSRAM_ISO_EN_DR |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR |
        PSC_AON_APSRAM_PSW_EN_DR |
        PSC_AON_APSRAM_RESETN_ASSERT_DR |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    hal_cmu_apsram_reset_set();
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR |
        PSC_AON_APSRAM_PSW_EN_DR |
        PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_04C= PSC_AON_APSRAM_MEM_CCE_DR | PSC_AON_APSRAM_MEM_CCE_REG | PSC_AON_APSRAM_MEM_CPE_DR;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
        PSC_AON_APSRAM_PSW_EN_DR |
        PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
        PSC_AON_APSRAM_PSW_EN_DR |
        PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
        PSC_AON_APSRAM_PSW_EN_M_DR |
        PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
        PSC_AON_APSRAM_PSW_EN_DR | PSC_AON_APSRAM_PSW_EN_REG |
        PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_204 = val | PSC_WRITE_ENABLE |
        PSC_AON_APSRAM_MEM_PSW_EN_M_DR | PSC_AON_APSRAM_MEM_PSW_EN_M_REG |
        PSC_AON_APSRAM_PSW_EN_M_DR | PSC_AON_APSRAM_PSW_EN_M_REG |
        PSC_AON_APSRAM_MEM_PSW_EN_DR | PSC_AON_APSRAM_MEM_PSW_EN_REG |
        PSC_AON_APSRAM_PSW_EN_DR | PSC_AON_APSRAM_PSW_EN_REG |
        PSC_AON_APSRAM_RESETN_ASSERT_DR | PSC_AON_APSRAM_RESETN_ASSERT_REG |
        PSC_AON_APSRAM_ISO_EN_DR | PSC_AON_APSRAM_ISO_EN_REG |
        PSC_AON_APSRAM_CLK_STOP_DR | PSC_AON_APSRAM_CLK_STOP_REG;
    psc->REG_04C= PSC_AON_APSRAM_MEM_CCE_DR | PSC_AON_APSRAM_MEM_CPE_DR;
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_enable(void)
{
    uint32_t val;

    psc->REG_1D8 |= PSC_AON_BTC_MEM_CCE_REG;
    val = psc->REG_030;
    if (val & PSC_AON_BTC_PSW_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR | PSC_AON_BTC_PSW_EN_M_REG |
            PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_BTC_PSW_EN_M_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_BTC_MEM_PSW_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_BTC_MEM_PSW_EN_M_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    psc->REG_1D8 &= ~PSC_AON_BTC_MEM_CCE_REG;
    if (val & PSC_AON_BTC_RESETN_ASSERT_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTC_ISO_EN_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR |
            PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    }
    if (val & PSC_AON_BTC_CLK_STOP_REG) {
        psc->REG_030 = PSC_WRITE_ENABLE |
            PSC_AON_BTC_MEM_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_DR |
            PSC_AON_BTC_PSW_EN_M_DR |
            PSC_AON_BTC_MEM_PSW_EN_M_DR |
            PSC_AON_BTC_RESETN_ASSERT_DR |
            PSC_AON_BTC_ISO_EN_DR |
            PSC_AON_BTC_CLK_STOP_DR;
    }

    hal_psc_btc_ram_ret_sleep();

#ifdef JTAG_BT
    hal_psc_jtag_select_bt();
#endif

#ifdef BT_LOG_POWEROFF
    psc->REG_004 = 0;
#endif

    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_bt_disable(void)
{
#ifdef JTAG_BT
    hal_psc_jtag_select_mcu();
#endif

    uint32_t val;

    hal_psc_btc_ram_pd_sleep();

    val = psc->REG_030;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR |
        PSC_AON_BTC_ISO_EN_DR |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_1D8 |= PSC_AON_BTC_MEM_CCE_DR;
    psc->REG_1D8 |= PSC_AON_BTC_MEM_CCE_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR | PSC_AON_BTC_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_M_DR |
        PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_030 = val | PSC_WRITE_ENABLE |
        PSC_AON_BTC_MEM_PSW_EN_DR | PSC_AON_BTC_MEM_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_DR | PSC_AON_BTC_PSW_EN_REG |
        PSC_AON_BTC_PSW_EN_M_DR | PSC_AON_BTC_PSW_EN_M_REG |
        PSC_AON_BTC_MEM_PSW_EN_M_DR | PSC_AON_BTC_MEM_PSW_EN_M_REG |
        PSC_AON_BTC_RESETN_ASSERT_DR | PSC_AON_BTC_RESETN_ASSERT_REG |
        PSC_AON_BTC_ISO_EN_DR | PSC_AON_BTC_ISO_EN_REG |
        PSC_AON_BTC_CLK_STOP_DR | PSC_AON_BTC_CLK_STOP_REG;
    psc->REG_1D8 &= ~PSC_AON_BTC_MEM_CCE_REG;
}

void hal_psc_bt_enable_auto_power_down(void)
{
    psc->REG_020 = PSC_WRITE_ENABLE | PSC_AON_BTC_PG_AUTO_EN | PSC_AON_BTC_PG_HW_EN;
    psc->REG_030 = PSC_WRITE_ENABLE | 0;
    psc->REG_1D8 &= ~(PSC_AON_BTC_MEM_CCE_DR | PSC_AON_BTC_MEM_CPE_DR);

    psc->REG_024 |= PSC_AON_BTC_SLEEP_NO_WFI;
}

static void BOOT_TEXT_FLASH_LOC hal_psc_wifi_retention_mem_poweron(void)
{
    uint32_t chip_id = hal_get_chip_metal_id();

    if (chip_id >= HAL_CHIP_METAL_ID_2) {
        psc->REG_20C &= ~PSC_AON_WF_RETMEM_PDEN_NEW;
        psc->REG_184 &= ~(PSC_AON_WF_RETMEM_PE_PSW_EN_DR | PSC_AON_WF_RETMEM_PE_PSW_EN_M_DR | PSC_AON_WF_RETMEM_ISO_EN_DR);
    } else if (chip_id >= HAL_CHIP_METAL_ID_1) {
        psc->REG_20C &= ~PSC_AON_WF_RETMEM_PDEN_NEW;
        psc->REG_184 |= PSC_AON_WF_RETMEM_PE_PSW_EN_DR | PSC_AON_WF_RETMEM_PE_PSW_EN_M_DR | PSC_AON_WF_RETMEM_ISO_EN_DR;
    } else {
        psc->REG_174 &= ~PSC_AON_WF_RETMEM_PDEN;
        psc->REG_184 |= PSC_AON_WF_RETMEM_PE_PSW_EN_DR | PSC_AON_WF_RETMEM_PE_PSW_EN_M_DR | PSC_AON_WF_RETMEM_ISO_EN_DR;
    }
    psc->REG_184 &= ~PSC_AON_WF_RETMEM_PE_PSW_EN_REG;
    psc->REG_184 &= ~PSC_AON_WF_RETMEM_PE_PSW_EN_M_REG;
    psc->REG_1DC &= ~PSC_AON_WF_RETMEM_CPE_REG;
    hal_sys_timer_delay_us(40);
    psc->REG_184 &= ~PSC_AON_WF_RETMEM_ISO_EN_REG;
    psc->REG_0D8 |= PSC_AON_WF_PG_AUTO_EN_REG;
}

static void BOOT_TEXT_FLASH_LOC hal_psc_wifi_retention_mem_powerdown(void)
{
    uint32_t chip_id = hal_get_chip_metal_id();

    psc->REG_1DC |= PSC_AON_WF_RETMEM_CPE_REG;
    if (chip_id >= HAL_CHIP_METAL_ID_1) {
        psc->REG_20C |= PSC_AON_WF_RETMEM_PDEN_NEW;
    } else {
        psc->REG_174 |= PSC_AON_WF_RETMEM_PDEN;
    }
    psc->REG_184 |= PSC_AON_WF_RETMEM_PE_PSW_EN_DR | PSC_AON_WF_RETMEM_PE_PSW_EN_M_DR | PSC_AON_WF_RETMEM_ISO_EN_DR;
    psc->REG_184 |= PSC_AON_WF_RETMEM_PE_PSW_EN_REG;
    psc->REG_184 |= PSC_AON_WF_RETMEM_PE_PSW_EN_M_REG;
    hal_sys_timer_delay_us(40);
    psc->REG_184 |= PSC_AON_WF_RETMEM_ISO_EN_REG;
}

void BOOT_TEXT_FLASH_LOC hal_psc_wifi_enable(void)
{
    uint32_t val;

    psc->REG_1DC |= PSC_AON_WF_MEM_CCE_REG;
    psc->REG_184 |= PSC_AON_WF_RETMEM_ISO_EN_DR;
    psc->REG_184 |= PSC_AON_WF_RETMEM_ISO_EN_REG;
    val = psc->REG_080;
    if (val & PSC_AON_WF_PSW_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR | PSC_AON_WF_PSW_EN_M_REG |
            PSC_AON_WF_MEM_PSW_EN_M_DR | PSC_AON_WF_MEM_PSW_EN_M_REG |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_WF_PSW_EN_M_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR | PSC_AON_WF_MEM_PSW_EN_M_REG |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_WF_MEM_PSW_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR | PSC_AON_WF_MEM_PSW_EN_M_REG |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_WF_MEM_PSW_EN_M_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    psc->REG_1DC |= PSC_AON_WF_RETMEM_CPE_REG;
    psc->REG_1DC &= ~PSC_AON_WF_MEM_CCE_REG;
    if (val & PSC_AON_WF_RESETN_ASSERT_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    }
    if (val & PSC_AON_WF_ISO_EN_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    }
    if (val & PSC_AON_WF_CLK_STOP_REG) {
        psc->REG_080 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_M_DR |
            PSC_AON_WF_MEM_PSW_EN_M_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR |
            PSC_AON_WF_CLK_STOP_DR;
    }

    hal_psc_wifi_retention_mem_poweron();
#ifdef JTAG_WIFI
    hal_psc_jtag_select_wifi();
#endif

    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_wifi_disable(void)
{
    uint32_t val;

    // Before deinit wifi, prevent wifi mem from entering sleep process.
    val = psc->REG_070;
    psc->REG_070 = PSC_WRITE_ENABLE | (val & ~(PSC_AON_WF_PG_HW_EN));

#ifdef JTAG_WIFI
    hal_psc_jtag_select_mcu();
#endif

    hal_psc_wifi_retention_mem_powerdown();
    val = psc->REG_080;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR |
        PSC_AON_WF_RESETN_ASSERT_DR |
        PSC_AON_WF_ISO_EN_DR |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR |
        PSC_AON_WF_RESETN_ASSERT_DR |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_1DC |= PSC_AON_WF_MEM_CCE_DR;
    psc->REG_1DC |= PSC_AON_WF_MEM_CCE_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR |PSC_AON_WF_MEM_PSW_EN_M_REG |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_1DC &= ~PSC_AON_WF_RETMEM_CPE_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR | PSC_AON_WF_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_M_DR |
        PSC_AON_WF_MEM_PSW_EN_M_DR | PSC_AON_WF_MEM_PSW_EN_M_REG |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_080 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR | PSC_AON_WF_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_M_DR | PSC_AON_WF_PSW_EN_M_REG |
        PSC_AON_WF_MEM_PSW_EN_M_DR | PSC_AON_WF_MEM_PSW_EN_M_REG |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_1DC &= ~PSC_AON_WF_MEM_CCE_REG;
}

void SRAM_TEXT_LOC hal_psc_wifi_auto_power_down(void)
{
    psc->REG_080 = PSC_WRITE_ENABLE | 0;
    psc->REG_1DC &= ~(PSC_AON_WF_MEM_CCE_DR | PSC_AON_WF_MEM_CPE_DR |
        PSC_AON_WF_RETMEM_CCE_DR | PSC_AON_WF_RETMEM_CPE_DR);
    psc->REG_184 &= ~(PSC_AON_WF_RETMEM_ISO_EN_DR |PSC_AON_WF_RETMEM_PE_PSW_EN_DR | PSC_AON_WF_RETMEM_PE_PSW_EN_M_DR);
    while (GET_BITFIELD(psc->REG_074, PSC_AON_WF_MAIN_STATE) != MAIN_STATE_IDLE) {}
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_070 = PSC_WRITE_ENABLE | PSC_AON_WF_PG_AUTO_EN | PSC_AON_WF_PG_HW_EN;
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    __DSB();
#else
    psc->REG_070 = PSC_WRITE_ENABLE | PSC_AON_WF_PG_AUTO_EN;
    psc->REG_078 = PSC_WRITE_ENABLE | PSC_AON_WF_POWERDN_START;
#endif
}

void SRAM_TEXT_LOC hal_psc_wifi_auto_wakeup(void)
{
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_070 = PSC_WRITE_ENABLE | 0;
#endif
}

__STATIC_FORCEINLINE void usb_itf_enable(enum HAL_PSC_USB_ITF_USER_T user)
{
    uint32_t lock;

    if (usb_itf_map == 0) {
        pmu_usbpll_codec_clock_buf_config(true);

        lock = int_lock();
        pmu_itn_reset_usb_itf(true);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_USB_INTF_PSW_EN_REG);
        __DMB();
        psc->REG_17C;
        psc->REG_17C;
        __DMB();
        pmu_itn_reset_usb_itf(false);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_USB_INTF_ISO_EN_REG);
        int_unlock(lock);

        psc_reg_update_wait(2);
    }
    usb_itf_map |= user;
};

__STATIC_FORCEINLINE void usb_itf_disable(enum HAL_PSC_USB_ITF_USER_T user)
{
    uint32_t lock;

    if (usb_itf_map == user) {
        lock = int_lock();
        psc->REG_17C |= PSC_WRITE_ENABLE | PSC_AON_USB_INTF_PSW_EN_REG | PSC_AON_USB_INTF_ISO_EN_REG;
        int_unlock(lock);

        pmu_usbpll_codec_clock_buf_config(false);
    }
    usb_itf_map &= ~user;
};

void hal_psc_usb_enable(void)
{
    usb_itf_enable(HAL_PSC_USB_ITF_USER_USB);
}

void hal_psc_usb_disable(void)
{
    usb_itf_disable(HAL_PSC_USB_ITF_USER_USB);
}

void hal_psc_usbpll_enable(void)
{
    usb_itf_enable(HAL_PSC_USB_ITF_USER_USBPLL);
}

void hal_psc_usbpll_disable(void)
{
    usb_itf_disable(HAL_PSC_USB_ITF_USER_USBPLL);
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

#ifdef CHIP_SUBSYS_WIFI
    reg = wifi_gpio_irq_mask;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_M55C2)
    reg = m55c2_gpio_irq_mask;
#else
    reg = m55c0_gpio_irq_mask;
#endif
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

#ifdef CHIP_SUBSYS_WIFI
    reg = wf_gpio_irq_mask;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_M55C2)
    reg = m55c2_gpio_irq_mask;
#else
    reg = m55c0_gpio_irq_mask;
#endif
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

#ifdef CHIP_SUBSYS_WIFI
    reg = wf_gpio_irq_status;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_status;
#elif defined(CHIP_SUBSYS_M55C2)
    reg = m55c2_gpio_irq_status;
#else
    reg = m55c0_gpio_irq_status;
#endif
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

    if (owner & HAL_PSC_RET_RAM_BTC) {
        hal_cmu_btc_ram_sleep_cfg(true);
    }
    if (owner & HAL_PSC_RET_RAM_WF) {
        hal_cmu_wifi_ram_sleep_cfg(true);
    }
}

SRAM_TEXT_LOC
void hal_psc_core_ram_sleep_pu(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    psc->REG_174 &= ~owner;

    if (owner & HAL_PSC_RET_RAM_BTC) {
        hal_cmu_btc_ram_sleep_cfg(false);
    }
    if (owner & HAL_PSC_RET_RAM_WF) {
        hal_cmu_wifi_ram_sleep_cfg(false);
    }
}

__STATIC_FORCEINLINE void shr_ram_psw_set(uint32_t val)
{
    __DMB();
    psc->REG_168 = val;
    __DMB();
}

BOOT_TEXT_SRAM_LOC
void hal_psc_shr_ram_sleep_cfg(uint32_t map, enum HAL_PSC_SHR_RAM_PD_CFG_T cfg)
{
    map &= 0xFF;

    if (map == 0) {
        return;
    }

    if (cfg == HAL_PSC_SHR_RAM_FORCE_PU) {
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, false);
    } else if (cfg == HAL_PSC_SHR_RAM_FORCE_PD) {
        hal_cmu_shr_ram_active_cfg(map, true);
    } else if (cfg == HAL_PSC_SHR_RAM_SLEEP_PU) {
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, false);
    } else {
        hal_cmu_shr_ram_active_cfg(map, false);
        hal_cmu_shr_ram_sleep_cfg(map, true);
    }
}

uint32_t hal_psc_btc_dpd_ram_enable(uint32_t map)
{
#if 0
    uint32_t old_val;

    old_val = psc->REG_168;

    map &= 0x1FFF;
    hal_psc_shr_ram_sleep_cfg(map, HAL_PSC_SHR_RAM_FORCE_PU);

    return old_val;
#else
    return 0;
#endif
}

void hal_psc_btc_dpd_ram_disable(uint32_t sleep_cfg)
{
#if 0
    uint32_t old_dr_map, cur_dr_map;
    uint32_t old_val_map, cur_val_map;
    uint32_t dr_map, val_map, map;

    old_dr_map = sleep_cfg >> 16;
    old_val_map = sleep_cfg & 0xFFFF;

    cur_val_map = psc->REG_168;
    cur_dr_map = cur_val_map >> 16;
    cur_val_map &= 0xFFFF;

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
#endif
}

uint32_t hal_psc_wifi_dpd_ram_enable(uint32_t map)
{
    uint32_t old_val;

    old_val = psc->REG_168;

    map &= 0xF;
    hal_cmu_sys_ram_active_cfg((map << 16), false);
    hal_cmu_sys_ram_sleep_cfg((map << 16), false);

    return old_val;
}

void hal_psc_wifi_dpd_ram_disable(uint32_t map, uint32_t sleep_cfg)
{
    map &= 0xF;
    hal_cmu_sys_ram_active_cfg((map << 16), true);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_m55c0_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint32_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55c0_itcm_ram_mask(SYS_M55C0_ITCM_BASE, SYS_M55C0_ITCM_SIZE);
    tcm_mask |= gen_m55c0_dtcm_ram_mask(SYS_M55C0_DTCM_BASE, SYS_M55C0_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_M55C0_ITCMRET_SIZE) || defined(SYS_M55C0_DTCMRET_SIZE) || defined(SYS_M55C0_AXI_RAMRET_SIZE))
#if !defined(SYS_M55C0_ITCMRET_SIZE) || !defined(SYS_M55C0_DTCMRET_SIZE) || !defined(SYS_M55C0_AXI_RAMRET_SIZE)
#error "All retention ram must be defined"
#endif
    m55_tcm_pu[0] = 0;
#ifdef SYS_M55C0_ITCMRET_SIZE
    m55_tcm_pu[0] |= gen_m55c0_itcm_ram_mask(SYS_M55C0_ITCMRET_BASE, SYS_M55C0_ITCMRET_SIZE);
#endif
#ifdef SYS_M55C0_DTCMRET_SIZE
    m55_tcm_pu[0] |= gen_m55c0_dtcm_ram_mask(SYS_M55C0_DTCMRET_BASE, SYS_M55C0_DTCMRET_SIZE);
#endif
#ifdef SYS_M55C0_AXI_RAMRET_SIZE
    m55_tcm_pu[0] |= gen_sys_ram_mask(SYS_M55C0_AXI_RAMRET_BASE, SYS_M55C0_AXI_RAMRET_SIZE);
    m55_shr_pu[0] = hal_psc_sys_get_shared_ram_mask(SYS_M55C0_AXI_RAMRET_BASE, SYS_M55C0_AXI_RAMRET_SIZE);
#endif
#else
    m55_tcm_pu[0] = tcm_mask;
    m55_shr_pu[0] = mask;
#endif
    m55_tcm_pd[0] = tcm_mask & ~m55_tcm_pu[0];
    m55_shr_pd[0] = mask & ~m55_shr_pu[0];
}

int hal_psc_m55_shr_ram_pd_dr(uint32_t start, uint32_t size)
{
    uint32_t mask;
    mask = 0;

    if (start < SYS_RAM3_BASE || start + size > SYS_RAM_END)
        return 1;

    if ((start >= SYS_M55C0_AXI_RAM_BASE) && (start + size <= SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)) {
        mask = hal_psc_sys_get_shared_ram_mask(start, size);
        if (mask == 0) {
            return 2;
        }
        if (mask & ~m55_shr_pd[0]) {
            return 3;
        }
        hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_FORCE_PD);
        m55_shr_force_pd = mask;
    }

    return 0;
}

int hal_psc_m55_shr_ram_pu_dr(uint32_t start, uint32_t size)
{
    uint32_t mask;
    mask = 0;

    if (start < SYS_RAM3_BASE || start + size > SYS_RAM_END)
        return 1;

    if ((start >= SYS_M55C0_AXI_RAM_BASE) && (start + size <= SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)) {
        mask = hal_psc_sys_get_shared_ram_mask(start, size);
        if (mask == 0) {
            return 2;
        }
        if (mask & ~m55_shr_pd[0]) {
            return 3;
        }
        hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_FORCE_PU);
        m55_shr_force_pd &= ~mask;
    }

    return 0;
}

int hal_psc_m55_shr_ram_pd_auto(uint32_t start, uint32_t size)
{
    uint32_t mask;
    mask = 0;

    if (start < SYS_RAM3_BASE || start + size > SYS_RAM_END)
        return 1;

    if ((start >= SYS_M55C0_AXI_RAM_BASE) && (start + size <= SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)) {
        mask = hal_psc_sys_get_shared_ram_mask(start, size);
        if (mask == 0) {
            return 2;
        }
        if (mask & ~m55_shr_pd[0]) {
            return 3;
        }
        hal_psc_shr_ram_sleep_cfg(mask, HAL_PSC_SHR_RAM_SLEEP_PD);
        m55_shr_force_pd &= ~mask;
    }

    return 0;
}

BOOT_TEXT_FLASH_LOC
void hal_psc_m55c1_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint32_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55c1_itcm_ram_mask(SYS_M55C1_ITCM_BASE, SYS_M55C1_ITCM_SIZE);
    tcm_mask |= gen_m55c1_dtcm_ram_mask(SYS_M55C1_DTCM_BASE, SYS_M55C1_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_M55C1_ITCMRET_SIZE) || defined(SYS_M55C1_DTCMRET_SIZE) || defined(SYS_M55C1_AXI_RAMRET_SIZE))
#if !defined(SYS_M55C1_ITCMRET_SIZE) || !defined(SYS_M55C1_DTCMRET_SIZE) || !defined(SYS_M55C1_AXI_RAMRET_SIZE)
#error "All retention ram must be defined"
#endif
    m55_tcm_pu[1] = 0;
#ifdef SYS_M55C1_ITCMRET_SIZE
    m55_tcm_pu[1] |= gen_m55c1_itcm_ram_mask(SYS_M55C1_ITCMRET_BASE, SYS_M55C1_ITCMRET_SIZE);
#endif
#ifdef SYS_M55C1_DTCMRET_SIZE
    m55_tcm_pu[1] |= gen_m55c1_dtcm_ram_mask(SYS_M55C1_DTCMRET_BASE, SYS_M55C1_DTCMRET_SIZE);
#endif
#ifdef SYS_M55C1_AXI_RAMRET_SIZE
    m55_tcm_pu[1] |= gen_sys_ram_mask(SYS_M55C1_AXI_RAMRET_BASE, SYS_M55C1_AXI_RAMRET_SIZE);
    m55_shr_pu[1] = hal_psc_sys_get_shared_ram_mask(SYS_M55C1_AXI_RAMRET_BASE, SYS_M55C1_AXI_RAMRET_SIZE);
#endif
#else
    m55_tcm_pu[1] = tcm_mask;
    m55_shr_pu[1] = mask;
#endif
    m55_tcm_pd[1] = tcm_mask & ~m55_tcm_pu[1];
    m55_shr_pd[1] = mask & ~m55_shr_pu[1];
}

void hal_psc_m55c2_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint32_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55c2_itcm_ram_mask(SYS_M55C2_ITCM_BASE, SYS_M55C2_ITCM_SIZE);
    tcm_mask |= gen_m55c2_dtcm_ram_mask(SYS_M55C2_DTCM_BASE, SYS_M55C2_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_M55C2_AXI_RAM_BASE, SYS_M55C2_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_M55C2_AXI_RAM_BASE, SYS_M55C2_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_M55C2_ITCMRET_SIZE) || defined(SYS_M55C2_DTCMRET_SIZE) || defined(SYS_M55C2_AXI_RAMRET_SIZE))
#if !defined(SYS_M55C2_ITCMRET_SIZE) || !defined(SYS_M55C2_DTCMRET_SIZE) || !defined(SYS_M55C2_AXI_RAMRET_SIZE)
#error "All retention ram must be defined"
#endif
    m55_tcm_pu[2] = 0;
#ifdef SYS_M55C2_ITCMRET_SIZE
    m55_tcm_pu[2] |= gen_m55c2_itcm_ram_mask(SYS_M55C2_ITCMRET_BASE, SYS_M55C2_ITCMRET_SIZE);
#endif
#ifdef SYS_M55C2_DTCMRET_SIZE
    m55_tcm_pu[2] |= gen_m55c2_dtcm_ram_mask(SYS_M55C2_DTCMRET_BASE, SYS_M55C2_DTCMRET_SIZE);
#endif
#ifdef SYS_M55C2_AXI_RAMRET_SIZE
    m55_tcm_pu[2] |= gen_sys_ram_mask(SYS_M55C2_AXI_RAMRET_BASE, SYS_M55C2_AXI_RAMRET_SIZE);
    m55_shr_pu[2] = hal_psc_sys_get_shared_ram_mask(SYS_M55C2_AXI_RAMRET_BASE, SYS_M55C2_AXI_RAMRET_SIZE);
#endif
#else
    m55_tcm_pu[2] = tcm_mask;
    m55_shr_pu[2] = mask;
#endif
    m55_tcm_pd[2] = tcm_mask & ~m55_tcm_pu[2];
    m55_shr_pd[2] = mask & ~m55_shr_pu[2];
}

static void psc_print32(const char *name, uint32_t val)
{
    TRACE(0, "%16s: 0x%08X", name, val);
}

void hal_psc_show_mem_map(void)
{
    psc_print32("m55 tcm pu 0", m55_tcm_pu[0]);
    psc_print32("m55 tcm pd 0", m55_tcm_pd[0]);
    psc_print32("m55 shr pu 0", m55_shr_pu[0]);
    psc_print32("m55 shr pd 0", m55_shr_pd[0]);

    psc_print32("m55 tcm pu 1", m55_tcm_pu[1]);
    psc_print32("m55 tcm pd 1", m55_tcm_pd[1]);
    psc_print32("m55 shr pu 1", m55_shr_pu[1]);
    psc_print32("m55 shr pd 1", m55_shr_pd[1]);

    psc_print32("m55 tcm pu 2", m55_tcm_pu[2]);
    psc_print32("m55 tcm pd 2", m55_tcm_pd[2]);
    psc_print32("m55 shr pu 2", m55_shr_pu[2]);
    psc_print32("m55 shr pd 2", m55_shr_pd[2]);
}

#if !defined(CHIP_SUBSYS_WIFI)
BOOT_TEXT_FLASH_LOC
void hal_psc_m55_init_ram_ret_mask(void)
{
    hal_psc_m55c0_init_ram_ret_mask();
    hal_psc_m55c1_init_ram_ret_mask();
    hal_psc_m55c2_init_ram_ret_mask();
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_pd_sleep(void)
{
    hal_cmu_sys_core_cache_sleep_cfg(RAM_SLP_SYS_RAM0, true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[0], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd[0], true);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[0], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd[0] & ~m55_shr_force_pd, HAL_PSC_SHR_RAM_SLEEP_PD);
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_pd_wakeup(void)
{
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[0] | m55_tcm_pd[0], false);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[0] | (m55_shr_pd[0] & ~m55_shr_force_pd), HAL_PSC_SHR_RAM_SLEEP_PU);
}

SRAM_TEXT_LOC
void hal_psc_m55c1_ram_pd_sleep(void)
{
    hal_cmu_sys_core_cache_sleep_cfg(RAM_SLP_SYS_RAM1, true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[1], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd[1], true);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[1], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd[1] & ~m55_shr_force_pd, HAL_PSC_SHR_RAM_FORCE_PD);
}

SRAM_TEXT_LOC
void hal_psc_m55c1_ram_pd_wakeup(void)
{
}

SRAM_TEXT_LOC
void hal_psc_m55c1_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[1] | m55_tcm_pd[1], false);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[1] | (m55_shr_pd[1] & ~m55_shr_force_pd), HAL_PSC_SHR_RAM_SLEEP_PU);
}

SRAM_TEXT_LOC
void hal_psc_m55c2_ram_pd_sleep(void)
{
    hal_cmu_sys_core_cache_sleep_cfg(RAM_SLP_SYS_RAM1, true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[2], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd[2], true);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[2], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd[2], HAL_PSC_SHR_RAM_FORCE_PD);
}

SRAM_TEXT_LOC
void hal_psc_m55c2_ram_pd_wakeup(void)
{
}

SRAM_TEXT_LOC
void hal_psc_m55c2_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[2] | m55_tcm_pd[2], false);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[2] | (m55_shr_pd[2] & ~m55_shr_force_pd), HAL_PSC_SHR_RAM_SLEEP_PU);
}
#endif

BOOT_TEXT_FLASH_LOC
void hal_psc_core_init_ram_ret_mask(void)
{
#if defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2)
    return;
#endif

#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_init_ram_ret_mask();
#else
    hal_psc_m55_init_ram_ret_mask();
#endif
}

SRAM_TEXT_LOC
void hal_psc_core_ram_pd_sleep(void)
{
    uint32_t lock;

#if defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2)
    return;
#endif

    lock = iomux_lock();
#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_ram_pd_sleep();
#else
    hal_psc_m55c0_ram_pd_sleep();
#endif
    iomux_unlock(lock);
}

SRAM_TEXT_LOC
void hal_psc_core_ram_pd_wakeup(void)
{
    uint32_t lock;

#if defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2)
    return;
#endif

    lock = iomux_lock();
#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_ram_pd_wakeup();
#else
    hal_psc_m55c0_ram_pd_wakeup();
#endif
    iomux_unlock(lock);
}

SRAM_TEXT_LOC
void hal_psc_core_ram_ret_sleep(void)
{
    uint32_t lock;

#if defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_M55C2)
    return;
#endif

    lock = iomux_lock();
#if defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_ram_ret_sleep();
#else
    hal_psc_m55c0_ram_ret_sleep();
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

BOOT_TEXT_FLASH_LOC
void hal_psc_wifi_init_ram_ret_mask(void)
{
    uint32_t mask;

    mask = hal_cmu_wifi_get_shared_ram_mask(WIFI_ROM_RAM_BASE, WIFI_ROM_RAM_SIZE);
#if defined(CORE_SLEEP_POWER_DOWN) && defined(WIFI_ROM_RAMRET_SIZE)
    wifi_shr_pu = hal_cmu_wifi_get_shared_ram_mask(WIFI_ROM_RAMRET_BASE, WIFI_ROM_RAMRET_SIZE);
#else
    wifi_shr_pu = mask;
#endif
    wifi_shr_pd = mask & ~wifi_shr_pu;
}

SRAM_TEXT_LOC
void hal_psc_wifi_ram_pd_sleep(void)
{
#if defined(WIFI_ROM_RAMRET_SIZE) && \
        ((WIFI_ROM_RAMRET_SIZE == 0) || (WIFI_ROM_RAMRET_BASE >= WIFI_ROM_RAM2_BASE))
    hal_psc_core_ram_sleep_pd(HAL_PSC_RET_RAM_WF);
#else
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_WF);
#endif
    hal_psc_shr_ram_sleep_cfg(wifi_shr_pu, HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(wifi_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PD);
}

SRAM_TEXT_LOC
void hal_psc_wifi_ram_pd_wakeup(void)
{
#if defined(WIFI_ROM_RAMRET_SIZE) && \
        ((WIFI_ROM_RAMRET_SIZE == 0) || (WIFI_ROM_RAMRET_BASE >= WIFI_ROM_RAM2_BASE))
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_WF);
#endif
}

SRAM_TEXT_LOC
void hal_psc_wifi_ram_ret_sleep(void)
{
    hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_WF);
    hal_psc_shr_ram_sleep_cfg(wifi_shr_pu | wifi_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PU);
}

void BOOT_TEXT_FLASH_LOC hal_psc_vad_enable(void)
{
    uint32_t val;
    psc->REG_1E0 = PSC_AON_VAD_MEM_CCE_DR | PSC_AON_VAD_MEM_CCE_REG | PSC_AON_VAD_MEM_CPE_DR;

    val = psc->REG_044;
    if (val & PSC_AON_VAD_PSW_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
            PSC_AON_VAD_PSW_EN_M_DR | PSC_AON_VAD_PSW_EN_M_REG |
            PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
            PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_VAD_PSW_EN_M_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
            PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    }
    if (val & PSC_AON_VAD_MEM_PSW_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
            PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_VAD_MEM_PSW_EN_M_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
            PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    }
    psc->REG_1E0 = PSC_AON_VAD_MEM_CCE_DR | PSC_AON_VAD_MEM_CPE_DR;

    if (val & PSC_AON_VAD_RESETN_ASSERT_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR |
            PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    }
    if (val & PSC_AON_VAD_ISO_EN_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR |
            PSC_AON_VAD_ISO_EN_DR |
            PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    }
    if (val & PSC_AON_VAD_CLK_STOP_REG) {
        psc->REG_044 = PSC_WRITE_ENABLE |
            PSC_AON_VAD_MEM_PSW_EN_M_DR |
            PSC_AON_VAD_PSW_EN_M_DR |
            PSC_AON_VAD_MEM_PSW_EN_DR |
            PSC_AON_VAD_PSW_EN_DR |
            PSC_AON_VAD_RESETN_ASSERT_DR |
            PSC_AON_VAD_ISO_EN_DR |
            PSC_AON_VAD_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_vad_disable(void)
{
    uint32_t val;

    val = psc->REG_044;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR |
        PSC_AON_VAD_PSW_EN_DR |
        PSC_AON_VAD_RESETN_ASSERT_DR |
        PSC_AON_VAD_ISO_EN_DR |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR |
        PSC_AON_VAD_PSW_EN_DR |
        PSC_AON_VAD_RESETN_ASSERT_DR |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR |
        PSC_AON_VAD_PSW_EN_DR |
        PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_1E0 = PSC_AON_VAD_MEM_CCE_DR | PSC_AON_VAD_MEM_CCE_REG | PSC_AON_VAD_MEM_CPE_DR;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
        PSC_AON_VAD_PSW_EN_DR |
        PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
        PSC_AON_VAD_PSW_EN_DR |
        PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
        PSC_AON_VAD_PSW_EN_M_DR |
        PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
        PSC_AON_VAD_PSW_EN_DR | PSC_AON_VAD_PSW_EN_REG |
        PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_044 = val | PSC_WRITE_ENABLE |
        PSC_AON_VAD_MEM_PSW_EN_M_DR | PSC_AON_VAD_MEM_PSW_EN_M_REG |
        PSC_AON_VAD_PSW_EN_M_DR | PSC_AON_VAD_PSW_EN_M_REG |
        PSC_AON_VAD_MEM_PSW_EN_DR | PSC_AON_VAD_MEM_PSW_EN_REG |
        PSC_AON_VAD_PSW_EN_DR | PSC_AON_VAD_PSW_EN_REG |
        PSC_AON_VAD_RESETN_ASSERT_DR | PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_DR | PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_DR | PSC_AON_VAD_CLK_STOP_REG;
    psc->REG_1E0 = PSC_AON_VAD_MEM_CCE_DR | PSC_AON_VAD_MEM_CPE_DR;
}

void BOOT_TEXT_FLASH_LOC hal_psc_vad_dr_disable(void)
{
    psc->REG_044 = PSC_WRITE_ENABLE |
        PSC_AON_VAD_PSW_EN_REG |
        PSC_AON_VAD_RESETN_ASSERT_REG |
        PSC_AON_VAD_ISO_EN_REG |
        PSC_AON_VAD_CLK_STOP_REG;

    psc->REG_034 = PSC_WRITE_ENABLE | PSC_AON_VAD_PG_AUTO_EN;

    psc->REG_1E0 = PSC_WRITE_ENABLE | (psc->REG_1E0 & ~(PSC_AON_VAD_MEM_CCE_DR | PSC_AON_VAD_MEM_CPE_DR));
}

void BOOT_TEXT_FLASH_LOC hal_psc_vad_auto_power_down(void)
{
    // vad auto pwr down
    psc->REG_03C = PSC_WRITE_ENABLE | PSC_AON_VAD_POWERDN_START;
}

void BOOT_TEXT_FLASH_LOC hal_psc_vad_auto_wakeup(void)
{
    // vad auto pwr down
    psc->REG_040 = PSC_WRITE_ENABLE | PSC_AON_VAD_POWERDN_START;
}
