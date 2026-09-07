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
//#include "partition_ARMCM.h"
//#include "pmu.h"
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
    PSC_WAKEUP_INTR_MASK_GPIO           = (1 << 0),
    PSC_WAKEUP_INTR_MASK_TIMER00        = (1 << 1),
    PSC_WAKEUP_INTR_MASK_TIMER01        = (1 << 2),
    PSC_WAKEUP_INTR_MASK_TIMER10        = (1 << 3),
    PSC_WAKEUP_INTR_MASK_TIMER11        = (1 << 4),
    PSC_WAKEUP_INTR_MASK_TIMER20        = (1 << 5),
    PSC_WAKEUP_INTR_MASK_TIMER21        = (1 << 6),
    PSC_WAKEUP_INTR_MASK_TIMER30        = (1 << 7),
    PSC_WAKEUP_INTR_MASK_TIMER31        = (1 << 8),
    PSC_WAKEUP_INTR_MASK_INTPMU         = (1 << 9),
    PSC_WAKEUP_INTR_MASK_WDT            = (1 << 10),
    PSC_WAKEUP_INTR_MASK_EXTPMU         = (1 << 11),
    PSC_WAKEUP_INTR_MASK_WF_AON         = (1 << 12),
    PSC_WAKEUP_INTR_MASK_CODEC          = (1 << 13),
    PSC_WAKEUP_INTR_MASK_SPI_WAKEUP     = (1 << 14),
    PSC_WAKEUP_INTR_MASK_BTC_AON        = (1 << 15),
    PSC_WAKEUP_INTR_MASK_WAKEUP_BTH     = (1 << 16),
    PSC_WAKEUP_INTR_MASK_WAKEUP_WF      = (1 << 17),
    PSC_WAKEUP_INTR_MASK_WAKEUP_SYS     = (1 << 18),
    PSC_WAKEUP_INTR_MASK_USB_PIN        = (1 << 19),
};

enum HAL_PSC_RET_RAM_OWNER_T {
    HAL_PSC_RET_RAM_SYS0    = (1 << 0),
    HAL_PSC_RET_RAM_SYS1    = (1 << 1),
    HAL_PSC_RET_RAM_SYS2    = (1 << 2),
    HAL_PSC_RET_RAM_SYS3    = (1 << 3),
    HAL_PSC_RET_RAM_SYS4    = (1 << 4),
    HAL_PSC_RET_RAM_SYS5    = (1 << 5),
    HAL_PSC_RET_RAM_BTC     = (1 << 6),
    HAL_PSC_RET_RAM_BTH     = (1 << 7),
    HAL_PSC_RET_RAM_WF      = (1 << 8),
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

void hal_psc_wifi_auto_power_down(void);

void hal_psc_shr_ram_sleep_cfg(uint32_t map, enum HAL_PSC_SHR_RAM_PD_CFG_T cfg);

static struct AONPSC_T * const psc = (struct AONPSC_T *)AON_PSC_BASE;
static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

POSSIBLY_UNUSED
static volatile uint32_t * const m55c0_gpio_irq_mask[] = {
    &psc->REG_0FC, &psc->REG_1A4, &psc->REG_1C8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c1_gpio_irq_mask[] = {
    &psc->REG_234, &psc->REG_238, &psc->REG_23C,
};
POSSIBLY_UNUSED
static volatile uint32_t * const hifi4c0_gpio_irq_mask[] = {
    &psc->REG_248, &psc->REG_24C, &psc->REG_250,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_mask[] = {
    &psc->REG_114, &psc->REG_1AC, &psc->REG_1D0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc0_gpio_irq_mask[] = {
    &psc->REG_12C, &psc->REG_1B4, &psc->REG_1D8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc1_gpio_irq_mask[] = {
    &psc->REG_270, &psc->REG_274, &psc->REG_278,
};
POSSIBLY_UNUSED
static volatile uint32_t * const wifi_gpio_irq_mask[] = {
    &psc->REG_144, &psc->REG_1BC, &psc->REG_1E0,
};

POSSIBLY_UNUSED
static volatile uint32_t * const gpio_raw_irq_status[] = {
    &psc->REG_15C, &psc->REG_1C4, &psc->REG_1E8,
};

POSSIBLY_UNUSED
static volatile uint32_t * const m55c0_gpio_irq_status[] = {
    &psc->REG_108, &psc->REG_1A8, &psc->REG_1CC,
};
POSSIBLY_UNUSED
static volatile uint32_t * const m55c1_gpio_irq_status[] = {
    &psc->REG_284, &psc->REG_288, &psc->REG_28C,
};
POSSIBLY_UNUSED
static volatile uint32_t * const hifi4c0_gpio_irq_status[] = {
    &psc->REG_298, &psc->REG_29C, &psc->REG_2A0,
};
POSSIBLY_UNUSED
static volatile uint32_t * const btc_gpio_irq_status[] = {
    &psc->REG_120, &psc->REG_1B0, &psc->REG_1D4,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc0_gpio_irq_status[] = {
    &psc->REG_138, &psc->REG_1B8, &psc->REG_1DC,
};
POSSIBLY_UNUSED
static volatile uint32_t * const bthc1_gpio_irq_status[] = {
    &psc->REG_2C0, &psc->REG_2C4, &psc->REG_2C8,
};
POSSIBLY_UNUSED
static volatile uint32_t * const wifi_gpio_irq_status[] = {
    &psc->REG_150, &psc->REG_1C0, &psc->REG_1E4,
};

static uint16_t BOOT_BSS_LOC dis_mod_map;
STATIC_ASSERT(sizeof(dis_mod_map) * 8 >= HAL_PSC_DISPLAY_MOD_QTY, "dis_mod_map size too small");

static uint8_t BOOT_BSS_LOC mem_mod_map;
STATIC_ASSERT(sizeof(mem_mod_map) * 8 >= HAL_PSC_MEM_MOD_QTY, "mem_mod_map size too small");

// Saved in main MCU
static uint64_t BOOT_BSS_LOC m55_tcm_ram_map[2];
static uint16_t BOOT_BSS_LOC m55_shr_ram_map[2];
static uint64_t BOOT_BSS_LOC dsp_tcm_ram_map;
static uint16_t BOOT_BSS_LOC dsp_shr_ram_map;

// Saved in M55C0 (might be main MCU as well)
static uint64_t BOOT_BSS_LOC m55_tcm_pu[2];
static uint64_t BOOT_BSS_LOC m55_tcm_pd[2];
static uint16_t BOOT_BSS_LOC m55_shr_pu[2];
static uint16_t BOOT_BSS_LOC m55_shr_pd[2];
static uint16_t BOOT_BSS_LOC m55_shr_force_pd;

static uint64_t BOOT_BSS_LOC dsp_tcm_pu;
static uint64_t BOOT_BSS_LOC dsp_tcm_pd;
static uint16_t BOOT_BSS_LOC dsp_shr_pu;
static uint16_t BOOT_BSS_LOC dsp_shr_pd;

#if !defined(CHIP_SUBSYS_BTH) && !defined(BTH_AS_MAIN_MCU)
static uint64_t BOOT_BSS_LOC tcm_act_pd;
static uint64_t BOOT_BSS_LOC tcm_slp_pd;
#endif

// Saved in BTH (might be main MCU as well)
static uint16_t BOOT_BSS_LOC bth_shr_pu[2];
static uint16_t BOOT_BSS_LOC bth_shr_pd[2];

// Saved in WIFI
static uint16_t BOOT_BSS_LOC wifi_shr_pu;
static uint16_t BOOT_BSS_LOC wifi_shr_pd;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
BOOT_BSS_LOC
static uint8_t sys_mod_map;
STATIC_ASSERT(sizeof(sys_mod_map) * 8 >= HAL_PSC_SYS_USER_QTY, "sys_mod_map size too small");
BOOT_BSS_LOC
static uint8_t m55_mod_map;
STATIC_ASSERT(sizeof(m55_mod_map) * 8 >= HAL_PSC_SYS_USER_QTY, "m55_mod_map size too small");
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (HIFI4C0_AON_RAM_SIZE > 0)
BOOT_BSS_LOC
static uint8_t aon_ram_user_map;
#endif
#endif

BOOT_BSS_LOC
static uint8_t psram_itf_map;
STATIC_ASSERT(sizeof(psram_itf_map) >= sizeof(enum HAL_PSC_PSRAM_ITF_USER_T), "psram_itf_map size too small");
BOOT_BSS_LOC
static uint8_t usb_itf_map;
STATIC_ASSERT(sizeof(usb_itf_map) >= sizeof(enum HAL_PSC_USB_ITF_USER_T), "usb_itf_map size too small");
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
BOOT_BSS_LOC
static uint8_t sys_mem_map;
STATIC_ASSERT(sizeof(sys_mem_map) >= sizeof(enum HAL_PSC_SYS_MEM_USER_T), "sys_mem_map size too small");
#endif

//==============================================================
// Start of AON CMU sleep ram cfg

#include CHIP_SPECIFIC_HDR(reg_aoncmu)

#define RAM_SLP_SYS_RAM0                    (1 << 0)
#define RAM_SLP_SYS_RAM1                    (1 << 1)
#define RAM_SLP_SYS_RAM2                    (1 << 2)
#define RAM_SLP_SYS_RAM3                    (1 << 3)
#define RAM_SLP_SYS_RAM4                    (1 << 4)
#define RAM_SLP_SYS_RAM5                    (1 << 5)
#define RAM_SLP_SYS_RAM6                    (1 << 6)
#define RAM_SLP_SYS_RAM7                    (1 << 7)
#define RAM_SLP_SYS_RAM8                    (1 << 8)
#define RAM_SLP_SYS_RAM9                    (1 << 9)
#define RAM_SLP_SYS_RAM10                   (1 << 10)
#define RAM_SLP_SYS_RAM11                   (1 << 11)
#define RAM_SLP_SYS_RAM12                   (1 << 12)
#define RAM_SLP_SYS_RAM13                   (1 << 13)
#define RAM_SLP_SYS_RAM14                   (1 << 14)
#define RAM_SLP_SYS_RAM15                   (1 << 15)
#define RAM2_SLP_SYS_RAM16                  (1 << 0)
#define RAM2_SLP_SYS_RAM17                  (1 << 1)
#define RAM2_SLP_SYS_RAM18                  (1 << 2)
#define RAM2_SLP_SYS_RAM19                  (1 << 3)
#define RAM2_SLP_SYS_RAM20                  (1 << 4)
#define RAM2_SLP_SYS_RAM21                  (1 << 5)
#define RAM2_SLP_SYS_RAM22                  (1 << 6)
#define RAM2_SLP_SYS_RAM23                  (1 << 7)
#define RAM2_SLP_SYS_RAM24                  (1 << 8)
#define RAM2_SLP_SYS_RAM25                  (1 << 9)
#define RAM2_SLP_SYS_RAM26                  (1 << 10)
#define RAM2_SLP_SYS_RAM27                  (1 << 11)
#define RAM2_SLP_SYS_RAM28                  (1 << 12)
#define RAM2_SLP_SYS_RAM29                  (1 << 13)
#define RAM2_SLP_SYS_RAM30                  (1 << 14)
#define RAM2_SLP_SYS_RAM31                  (1 << 15)
#define RAM3_SLP_BTH_RAM0_0                 (1 << 0)
#define RAM3_SLP_BTH_RAM0_1                 (1 << 1)
#define RAM3_SLP_BTH_RAM0_2                 (1 << 2)
#define RAM3_SLP_BTH_RAM0_3                 (1 << 3)
#define RAM3_SLP_BTH_RAM1_0                 (1 << 4)
#define RAM3_SLP_BTH_RAM1_1                 (1 << 5)
#define RAM3_SLP_BTH_RAM1_2                 (1 << 6)
#define RAM3_SLP_BTH_RAM1_3                 (1 << 7)
#define RAM3_SLP_BTC_RAM0                   (1 << 8)
#define RAM3_SLP_BTC_RAM1                   (1 << 9)
#define RAM3_SLP_BTC_RAM2                   (1 << 10)
#define RAM3_SLP_BTC_RAM3                   (1 << 11)
#define RAM3_SLP_BTC_RAM4                   (1 << 12)
#define RAM3_SLP_BTC_RAM5                   (1 << 13)
#define RAM3_SLP_BTC_RAM6                   (1 << 14)
#define RAM3_SLP_BTC_RAM7                   (1 << 15)
#define RAM4_SLP_BTC_EXC_RAM0               (1 << 0)
#define RAM4_SLP_BTC_EXC_RAM1               (1 << 1)
#define RAM4_SLP_BTC_EXC_RAM2               (1 << 2)
#define RAM4_SLP_BTC_EXC_RAM3               (1 << 3)
#define RAM4_SLP_BTC_EXC_RAM4               (1 << 4)
#define RAM4_SLP_BTC_EXC_RAM5               (1 << 5)
#define RAM4_SLP_BTC_EXC_RAM6               (1 << 6)
#define RAM4_SLP_BTC_MDM_RAM                (1 << 7)
#define RAM4_SLP_BTC_PATCH_RAM              (1 << 8)
#define RAM4_SLP_WF_RAM0                    (1 << 9)
#define RAM4_SLP_WF_RAM1                    (1 << 10)
#define RAM4_SLP_WF_RAM2                    (1 << 11)
#define RAM4_SLP_WF_RAM3                    (1 << 12)
#define RAM4_SLP_WF_RAM4                    (1 << 13)
#define RAM4_SLP_WF_RAM5                    (1 << 14)
#define RAM4_SLP_SHR_RAM0_0                 (1 << 15)
#define RAM5_SLP_SHR_RAM0_1                 (1 << 0)
#define RAM5_SLP_SHR_RAM0_2                 (1 << 1)
#define RAM5_SLP_SHR_RAM0_3                 (1 << 2)
#define RAM5_SLP_SHR_RAM1_0                 (1 << 3)
#define RAM5_SLP_SHR_RAM1_1                 (1 << 4)
#define RAM5_SLP_SHR_RAM1_2                 (1 << 5)
#define RAM5_SLP_SHR_RAM1_3                 (1 << 6)
#define RAM5_SLP_SHR_RAM2_0                 (1 << 7)
#define RAM5_SLP_SHR_RAM2_1                 (1 << 8)
#define RAM5_SLP_SHR_RAM2_2                 (1 << 9)
#define RAM5_SLP_SHR_RAM2_3                 (1 << 10)
#define RAM5_SLP_SHR_RAM3_0                 (1 << 11)
#define RAM5_SLP_SHR_RAM3_1                 (1 << 12)
#define RAM5_SLP_SHR_RAM3_2                 (1 << 13)
#define RAM5_SLP_SHR_RAM3_3                 (1 << 14)
#define RAM5_SLP_SHR_RAM4_0                 (1 << 15)
#define RAM6_SLP_SHR_RAM4_1                 (1 << 0)
#define RAM6_SLP_SHR_RAM4_2                 (1 << 1)
#define RAM6_SLP_SHR_RAM4_3                 (1 << 2)
#define RAM6_SLP_SHR_RAM5_0                 (1 << 3)
#define RAM6_SLP_SHR_RAM5_1                 (1 << 4)
#define RAM6_SLP_SHR_RAM5_2                 (1 << 5)
#define RAM6_SLP_SHR_RAM5_3                 (1 << 6)
#define RAM6_SLP_SHR_RAM6_0                 (1 << 7)
#define RAM6_SLP_SHR_RAM6_1                 (1 << 8)
#define RAM6_SLP_SHR_RAM6_2                 (1 << 9)
#define RAM6_SLP_SHR_RAM6_3                 (1 << 10)
#define RAM6_SLP_SHR_RAM7_0                 (1 << 11)
#define RAM6_SLP_SHR_RAM7_1                 (1 << 12)
#define RAM6_SLP_SHR_RAM7_2                 (1 << 13)
#define RAM6_SLP_SHR_RAM7_3                 (1 << 14)
#define RAM6_SLP_SHR_RAM8_0                 (1 << 15)
#define RAM7_SLP_SHR_RAM8_1                 (1 << 0)
#define RAM7_SLP_SHR_RAM8_2                 (1 << 1)
#define RAM7_SLP_SHR_RAM8_3                 (1 << 2)
#define RAM7_SLP_SHR_RAM9_0                 (1 << 3)
#define RAM7_SLP_SHR_RAM9_1                 (1 << 4)
#define RAM7_SLP_SHR_RAM9_2                 (1 << 5)
#define RAM7_SLP_SHR_RAM9_3                 (1 << 6)
#define RAM7_SLP_SHR_RAM10_0                (1 << 7)
#define RAM7_SLP_SHR_RAM10_1                (1 << 8)
#define RAM7_SLP_SHR_RAM10_2                (1 << 9)
#define RAM7_SLP_SHR_RAM10_3                (1 << 10)
#define RAM7_SLP_SHR_RAM11_0                (1 << 11)
#define RAM7_SLP_SHR_RAM11_1                (1 << 12)
#define RAM7_SLP_SHR_RAM11_2                (1 << 13)
#define RAM7_SLP_SHR_RAM11_3                (1 << 14)
#define RAM7_SLP_SHR_RAM12_0                (1 << 15)
#define RAM8_SLP_SHR_RAM12_1                (1 << 0)
#define RAM8_SLP_SHR_RAM12_2                (1 << 1)
#define RAM8_SLP_SHR_RAM12_3                (1 << 2)
#define RAM8_SLP_BTH_RAM2_0                 (1 << 3)
#define RAM8_SLP_BTH_RAM2_1                 (1 << 4)
#define RAM8_SLP_BTH_RAM2_2                 (1 << 5)
#define RAM8_SLP_BTH_RAM2_3                 (1 << 6)
#define RAM8_SLP_BTH_RAM2_4                 (1 << 7)
#define RAM8_SLP_BTH_RAM2_5                 (1 << 8)
#define RAM8_SLP_BTH_RAM2_6                 (1 << 9)
#define RAM8_SLP_BTH_RAM2_7                 (1 << 10)
#define RAM8_SLP_BTH_RAM3_0                 (1 << 11)
#define RAM8_SLP_BTH_RAM3_1                 (1 << 12)
#define RAM8_SLP_BTH_RAM3_2                 (1 << 13)
#define RAM8_SLP_BTH_RAM3_3                 (1 << 14)
#define RAM8_SLP_BTH_RAM3_4                 (1 << 15)
#define RAM9_SLP_BTH_RAM3_5                 (1 << 0)
#define RAM9_SLP_BTH_RAM3_6                 (1 << 1)
#define RAM9_SLP_BTH_RAM3_7                 (1 << 2)
#define RAM9_SLP_SYS_RAM32                  (1 << 3)
#define RAM9_SLP_SYS_RAM33                  (1 << 4)
#define RAM9_SLP_SYS_RAM34                  (1 << 5)
#define RAM9_SLP_SYS_RAM35                  (1 << 6)
#define RAM9_SLP_SYS_RAM36                  (1 << 7)
#define RAM9_SLP_SYS_RAM37                  (1 << 8)
#define RAM9_SLP_SYS_RAM38                  (1 << 9)
#define RAM9_SLP_SYS_RAM39                  (1 << 10)
#define RAM9_SLP_SYS_RAM40                  (1 << 11)
#define RAM9_SLP_SYS_RAM41                  (1 << 12)
#define RAM9_SLP_SYS_RAM42                  (1 << 13)
#define RAM9_SLP_SYS_RAM43                  (1 << 14)
#define RAM9_SLP_SYS_RAM44                  (1 << 15)
#define RAM10_SLP_SYS_RAM45                 (1 << 0)
#define RAM10_SLP_SYS_RAM46                 (1 << 1)
#define RAM10_SLP_SYS_RAM47                 (1 << 2)

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_active_cfg(uint64_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;
    uint32_t j;
    uint64_t dr_map;

#ifdef OTA_BOOT_IMAGE
    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT change ram active state in OTA_BOOT_IMAGE (default active).
    return;
#endif

    if (map == 0) {
        return;
    }

#if defined(CHIP_SUBSYS_BTH) || defined(BTH_AS_MAIN_MCU)
    dr_map = map;
#else
    if (pd) {
        tcm_act_pd |= map;
        dr_map = tcm_act_pd;
    } else {
        tcm_act_pd &= ~map;
        dr_map = ~tcm_act_pd;
    }
#endif

    // Make sure SD=1 when toggling RAM power state
    // RAM power up sequence:   PU -> SD=0
    // RAM power down sequence: SD=1 -> PD

    if (!pd && dr_map) {
        mask = 0;
        for (j = 0; j < 6; j++) {
            if ((dr_map >> (j * 8)) & 0xFF) {
                mask |= (1 << j);
            }
        }
        // Cancel dr sys ram by 1MB block
        psc->REG_16C &= ~((mask << 10) | (mask << 26));
    }

    bfv = 0;
    mask = RAM_SLP_SYS_RAM0 | RAM_SLP_SYS_RAM1 | RAM_SLP_SYS_RAM2 | RAM_SLP_SYS_RAM3 |
        RAM_SLP_SYS_RAM4 | RAM_SLP_SYS_RAM5 | RAM_SLP_SYS_RAM6 | RAM_SLP_SYS_RAM7 |
        RAM_SLP_SYS_RAM8 | RAM_SLP_SYS_RAM9 | RAM_SLP_SYS_RAM10 | RAM_SLP_SYS_RAM11 |
        RAM_SLP_SYS_RAM12 | RAM_SLP_SYS_RAM13 | RAM_SLP_SYS_RAM14 | RAM_SLP_SYS_RAM15;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM_SD1(bfv);
            mask = AON_CMU_RAM_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM_SD1(bfv) | AON_CMU_RAM_DSLP1(bfv);
        }
        aoncmu->RAM_SLP1 = (aoncmu->RAM_SLP1 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM2_SLP_SYS_RAM16 | RAM2_SLP_SYS_RAM17 | RAM2_SLP_SYS_RAM18 | RAM2_SLP_SYS_RAM19 |
        RAM2_SLP_SYS_RAM20 | RAM2_SLP_SYS_RAM21 | RAM2_SLP_SYS_RAM22 | RAM2_SLP_SYS_RAM23 |
        RAM2_SLP_SYS_RAM24 | RAM2_SLP_SYS_RAM25 | RAM2_SLP_SYS_RAM26 | RAM2_SLP_SYS_RAM27 |
        RAM2_SLP_SYS_RAM28 | RAM2_SLP_SYS_RAM29 | RAM2_SLP_SYS_RAM30 | RAM2_SLP_SYS_RAM31;
    bfv = (map >> 16) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM2_SD1(bfv);
            mask = AON_CMU_RAM2_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM2_SD1(bfv) | AON_CMU_RAM2_DSLP1(bfv);
        }
        aoncmu->RAM2_SLP1 = (aoncmu->RAM2_SLP1 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM9_SLP_SYS_RAM32 | RAM9_SLP_SYS_RAM33 | RAM9_SLP_SYS_RAM34 | RAM9_SLP_SYS_RAM35 |
        RAM9_SLP_SYS_RAM36 | RAM9_SLP_SYS_RAM37 | RAM9_SLP_SYS_RAM38 | RAM9_SLP_SYS_RAM39 |
        RAM9_SLP_SYS_RAM40 | RAM9_SLP_SYS_RAM41 | RAM9_SLP_SYS_RAM42 | RAM9_SLP_SYS_RAM43 |
        RAM9_SLP_SYS_RAM44;
    bfv = (map >> (32 - 3)) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM9_SD1(bfv);
            mask = AON_CMU_RAM9_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM9_SD1(bfv) | AON_CMU_RAM9_DSLP1(bfv);
        }
        aoncmu->RAM9_SLP1 = (aoncmu->RAM9_SLP1 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM10_SLP_SYS_RAM45 | RAM10_SLP_SYS_RAM46 | RAM10_SLP_SYS_RAM47;
    bfv = (map >> 45) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM10_SD1(bfv);
            mask = AON_CMU_RAM10_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM10_SD1(bfv) | AON_CMU_RAM10_DSLP1(bfv);
        }
        aoncmu->RAM10_SLP = (aoncmu->RAM10_SLP & ~mask) | val;
    }

    if (pd && dr_map) {
        mask = 0;
        for (j = 0; j < 6; j++) {
            if (((dr_map >> (j * 8)) & 0xFF) == 0xFF) {
                mask |= (1 << j);
            }
        }
        // Dr pd sys ram by 1MB block
        psc->REG_16C |= (mask << 10) | (mask << 26);
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_sys_ram_sleep_cfg(uint64_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    if (map == 0) {
        return;
    }

    bfv = 0;
    mask = RAM_SLP_SYS_RAM0 | RAM_SLP_SYS_RAM1 | RAM_SLP_SYS_RAM2 | RAM_SLP_SYS_RAM3 |
        RAM_SLP_SYS_RAM4 | RAM_SLP_SYS_RAM5 | RAM_SLP_SYS_RAM6 | RAM_SLP_SYS_RAM7 |
        RAM_SLP_SYS_RAM8 | RAM_SLP_SYS_RAM9 | RAM_SLP_SYS_RAM10 | RAM_SLP_SYS_RAM11 |
        RAM_SLP_SYS_RAM12 | RAM_SLP_SYS_RAM13 | RAM_SLP_SYS_RAM14 | RAM_SLP_SYS_RAM15;
    bfv = map & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM_SD0(bfv);
            mask = AON_CMU_RAM_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM_DSLP0(bfv);
            mask = AON_CMU_RAM_SD0(bfv);
        }
        aoncmu->RAM_SLP0 = (aoncmu->RAM_SLP0 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM2_SLP_SYS_RAM16 | RAM2_SLP_SYS_RAM17 | RAM2_SLP_SYS_RAM18 | RAM2_SLP_SYS_RAM19 |
        RAM2_SLP_SYS_RAM20 | RAM2_SLP_SYS_RAM21 | RAM2_SLP_SYS_RAM22 | RAM2_SLP_SYS_RAM23 |
        RAM2_SLP_SYS_RAM24 | RAM2_SLP_SYS_RAM25 | RAM2_SLP_SYS_RAM26 | RAM2_SLP_SYS_RAM27 |
        RAM2_SLP_SYS_RAM28 | RAM2_SLP_SYS_RAM29 | RAM2_SLP_SYS_RAM30 | RAM2_SLP_SYS_RAM31;
    bfv = (map >> 16) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM2_SD0(bfv);
            mask = AON_CMU_RAM2_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM2_DSLP0(bfv);
            mask = AON_CMU_RAM2_SD0(bfv);
        }
        aoncmu->RAM2_SLP0 = (aoncmu->RAM2_SLP0 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM9_SLP_SYS_RAM32 | RAM9_SLP_SYS_RAM33 | RAM9_SLP_SYS_RAM34 | RAM9_SLP_SYS_RAM35 |
        RAM9_SLP_SYS_RAM36 | RAM9_SLP_SYS_RAM37 | RAM9_SLP_SYS_RAM38 | RAM9_SLP_SYS_RAM39 |
        RAM9_SLP_SYS_RAM40 | RAM9_SLP_SYS_RAM41 | RAM9_SLP_SYS_RAM42 | RAM9_SLP_SYS_RAM43 |
        RAM9_SLP_SYS_RAM44;
    bfv = (map >> (32 - 3)) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM9_SD0(bfv);
            mask = AON_CMU_RAM9_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM9_DSLP0(bfv);
            mask = AON_CMU_RAM9_SD0(bfv);
        }
        aoncmu->RAM9_SLP0 = (aoncmu->RAM9_SLP0 & ~mask) | val;
    }

    bfv = 0;
    mask = RAM10_SLP_SYS_RAM45 | RAM10_SLP_SYS_RAM46 | RAM10_SLP_SYS_RAM47;
    bfv = (map >> 45) & mask;
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM10_SD0(bfv);
            mask = AON_CMU_RAM10_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM10_DSLP0(bfv);
            mask = AON_CMU_RAM10_SD0(bfv);
        }
        aoncmu->RAM10_SLP = (aoncmu->RAM10_SLP & ~mask) | val;
    }

#if !defined(CHIP_SUBSYS_BTH) && !defined(BTH_AS_MAIN_MCU)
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
#endif

    uint32_t j;

    mask = 0;
    if (pd) {
        for (j = 0; j < 6; j++) {
            if (((map >> (j * 8)) & 0xFF) == 0xFF) {
                mask |= (HAL_PSC_RET_RAM_SYS0 << j);
            }
        }
        // Pd sys ram in sleep by 1MB block
        psc->REG_174 |= mask;
    } else {
        for (j = 0; j < 6; j++) {
            if ((map >> (j * 8)) & 0xFF) {
                mask |= (HAL_PSC_RET_RAM_SYS0 << j);
            }
        }
        // Pu sys ram in sleep by 1MB block
        psc->REG_174 &= ~mask;
    }
}

SRAM_TEXT_LOC
void hal_cmu_btc_ram_sleep_cfg(int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = RAM3_SLP_BTC_RAM0 | RAM3_SLP_BTC_RAM1 | RAM3_SLP_BTC_RAM2 | RAM3_SLP_BTC_RAM3 |
        RAM3_SLP_BTC_RAM4 | RAM3_SLP_BTC_RAM5 | RAM3_SLP_BTC_RAM6 | RAM3_SLP_BTC_RAM7;
    if (pd) {
        val = AON_CMU_RAM3_SD0(bfv);
        mask = AON_CMU_RAM3_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM3_DSLP0(bfv);
        mask = AON_CMU_RAM3_SD0(bfv);
    }
    aoncmu->RAM3_SLP0 = (aoncmu->RAM3_SLP0 & ~mask) | val;

    bfv = RAM4_SLP_BTC_EXC_RAM0 | RAM4_SLP_BTC_EXC_RAM1 | RAM4_SLP_BTC_EXC_RAM2 | RAM4_SLP_BTC_EXC_RAM3 |
        RAM4_SLP_BTC_EXC_RAM4 | RAM4_SLP_BTC_EXC_RAM5 | RAM4_SLP_BTC_EXC_RAM5 | RAM4_SLP_BTC_EXC_RAM6 |
        RAM4_SLP_BTC_MDM_RAM | RAM4_SLP_BTC_PATCH_RAM;
    if (pd) {
        val = AON_CMU_RAM4_SD0(bfv);
        mask = AON_CMU_RAM4_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM4_DSLP0(bfv);
        mask = AON_CMU_RAM4_SD0(bfv);
    }
    aoncmu->RAM4_SLP0 = (aoncmu->RAM4_SLP0 & ~mask) | val;
}

SRAM_TEXT_LOC
void hal_cmu_bth_ram_sleep_cfg(int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = RAM3_SLP_BTH_RAM0_0 | RAM3_SLP_BTH_RAM0_1 | RAM3_SLP_BTH_RAM0_2 | RAM3_SLP_BTH_RAM0_3 |
        RAM3_SLP_BTH_RAM1_0 | RAM3_SLP_BTH_RAM1_1 | RAM3_SLP_BTH_RAM1_2 | RAM3_SLP_BTH_RAM1_3;
    if (pd) {
        val = AON_CMU_RAM3_SD0(bfv);
        mask = AON_CMU_RAM3_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM3_DSLP0(bfv);
        mask = AON_CMU_RAM3_SD0(bfv);
    }
    aoncmu->RAM3_SLP0 = (aoncmu->RAM3_SLP0 & ~mask) | val;

    bfv = RAM8_SLP_BTH_RAM2_0 | RAM8_SLP_BTH_RAM2_1 | RAM8_SLP_BTH_RAM2_2 | RAM8_SLP_BTH_RAM2_3 |
        RAM8_SLP_BTH_RAM2_4 | RAM8_SLP_BTH_RAM2_5 | RAM8_SLP_BTH_RAM2_6 | RAM8_SLP_BTH_RAM2_7 |
        RAM8_SLP_BTH_RAM3_0 | RAM8_SLP_BTH_RAM3_1 | RAM8_SLP_BTH_RAM3_2 | RAM8_SLP_BTH_RAM3_3 |
        RAM8_SLP_BTH_RAM3_4;
    if (pd) {
        val = AON_CMU_RAM8_SD0(bfv);
        mask = AON_CMU_RAM8_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM8_DSLP0(bfv);
        mask = AON_CMU_RAM8_SD0(bfv);
    }
    aoncmu->RAM8_SLP0 = (aoncmu->RAM8_SLP0 & ~mask) | val;

    bfv = RAM9_SLP_BTH_RAM3_5 | RAM9_SLP_BTH_RAM3_6 | RAM9_SLP_BTH_RAM3_7;
    if (pd) {
        val = AON_CMU_RAM9_SD0(bfv);
        mask = AON_CMU_RAM9_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM9_DSLP0(bfv);
        mask = AON_CMU_RAM9_SD0(bfv);
    }
    aoncmu->RAM9_SLP0 = (aoncmu->RAM9_SLP0 & ~mask) | val;
}

SRAM_TEXT_LOC
void hal_cmu_wifi_ram_sleep_cfg(int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    bfv = RAM4_SLP_WF_RAM0 | RAM4_SLP_WF_RAM1 | RAM4_SLP_WF_RAM2 | RAM4_SLP_WF_RAM3 |
        RAM4_SLP_WF_RAM4 | RAM4_SLP_WF_RAM5;
    if (pd) {
        val = AON_CMU_RAM4_SD0(bfv);
        mask = AON_CMU_RAM4_DSLP0(bfv);
    } else {
        val = AON_CMU_RAM4_DSLP0(bfv);
        mask = AON_CMU_RAM4_SD0(bfv);
    }
    aoncmu->RAM4_SLP0 = (aoncmu->RAM4_SLP0 & ~mask) | val;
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

    if (map == 0) {
        return;
    }

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= RAM4_SLP_SHR_RAM0_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM4_SD1(bfv);
            mask = AON_CMU_RAM4_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM4_DSLP1(bfv) | AON_CMU_RAM4_SD1(bfv);
        }
        aoncmu->RAM4_SLP1 = (aoncmu->RAM4_SLP1 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= RAM5_SLP_SHR_RAM0_1 | RAM5_SLP_SHR_RAM0_2 | RAM5_SLP_SHR_RAM0_3;
    }
    if (map & (1 << 1)) {
        bfv |= RAM5_SLP_SHR_RAM1_0 | RAM5_SLP_SHR_RAM1_1 | RAM5_SLP_SHR_RAM1_2 | RAM5_SLP_SHR_RAM1_3;
    }
    if (map & (1 << 2)) {
        bfv |= RAM5_SLP_SHR_RAM2_0 | RAM5_SLP_SHR_RAM2_1 | RAM5_SLP_SHR_RAM2_2 | RAM5_SLP_SHR_RAM2_3;
    }
    if (map & (1 << 3)) {
        bfv |= RAM5_SLP_SHR_RAM3_0 | RAM5_SLP_SHR_RAM3_1 | RAM5_SLP_SHR_RAM3_2 | RAM5_SLP_SHR_RAM3_3;
    }
    if (map & (1 << 4)) {
        bfv |= RAM5_SLP_SHR_RAM4_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM5_SD1(bfv);
            mask = AON_CMU_RAM5_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM5_DSLP1(bfv) | AON_CMU_RAM5_SD1(bfv);
        }
        aoncmu->RAM5_SLP1 = (aoncmu->RAM5_SLP1 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 4)) {
        bfv |= RAM6_SLP_SHR_RAM4_1 | RAM6_SLP_SHR_RAM4_2 | RAM6_SLP_SHR_RAM4_3;
    }
    if (map & (1 << 5)) {
        bfv |= RAM6_SLP_SHR_RAM5_0 | RAM6_SLP_SHR_RAM5_1 | RAM6_SLP_SHR_RAM5_2 | RAM6_SLP_SHR_RAM5_3;
    }
    if (map & (1 << 6)) {
        bfv |= RAM6_SLP_SHR_RAM6_0 | RAM6_SLP_SHR_RAM6_1 | RAM6_SLP_SHR_RAM6_2 | RAM6_SLP_SHR_RAM6_3;
    }
    if (map & (1 << 7)) {
        bfv |= RAM6_SLP_SHR_RAM7_0 | RAM6_SLP_SHR_RAM7_1 | RAM6_SLP_SHR_RAM7_2 | RAM6_SLP_SHR_RAM7_3;
    }
    if (map & (1 << 8)) {
        bfv |= RAM6_SLP_SHR_RAM8_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM6_SD1(bfv);
            mask = AON_CMU_RAM6_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM6_DSLP1(bfv) | AON_CMU_RAM6_SD1(bfv);
        }
        aoncmu->RAM6_SLP1 = (aoncmu->RAM6_SLP1 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 8)) {
        bfv |= RAM7_SLP_SHR_RAM8_1 | RAM7_SLP_SHR_RAM8_2 | RAM7_SLP_SHR_RAM8_3;
    }
    if (map & (1 << 9)) {
        bfv |= RAM7_SLP_SHR_RAM9_0 | RAM7_SLP_SHR_RAM9_1 | RAM7_SLP_SHR_RAM9_2 | RAM7_SLP_SHR_RAM9_3;
    }
    if (map & (1 << 10)) {
        bfv |= RAM7_SLP_SHR_RAM10_0 | RAM7_SLP_SHR_RAM10_1 | RAM7_SLP_SHR_RAM10_2 | RAM7_SLP_SHR_RAM10_3;
    }
    if (map & (1 << 11)) {
        bfv |= RAM7_SLP_SHR_RAM11_0 | RAM7_SLP_SHR_RAM11_1 | RAM7_SLP_SHR_RAM11_2 | RAM7_SLP_SHR_RAM11_3;
    }
    if (map & (1 << 12)) {
        bfv |= RAM7_SLP_SHR_RAM12_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM7_SD1(bfv);
            mask = AON_CMU_RAM7_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM7_DSLP1(bfv) | AON_CMU_RAM7_SD1(bfv);
        }
        aoncmu->RAM7_SLP1 = (aoncmu->RAM7_SLP1 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 12)) {
        bfv |= RAM8_SLP_SHR_RAM12_1 | RAM8_SLP_SHR_RAM12_2 | RAM8_SLP_SHR_RAM12_3;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM8_SD1(bfv);
            mask = AON_CMU_RAM8_DSLP1(bfv);
        } else {
            val = 0;
            mask = AON_CMU_RAM8_DSLP1(bfv) | AON_CMU_RAM8_SD1(bfv);
        }
        aoncmu->RAM8_SLP1 = (aoncmu->RAM8_SLP1 & ~mask) | val;
    }
}

BOOT_TEXT_SRAM_LOC
void hal_cmu_shr_ram_sleep_cfg(uint32_t map, int pd)
{
    uint32_t bfv;
    uint32_t val;
    uint32_t mask;

    if (map == 0) {
        return;
    }

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= RAM4_SLP_SHR_RAM0_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM4_SD0(bfv);
            mask = AON_CMU_RAM4_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM4_DSLP0(bfv);
            mask = AON_CMU_RAM4_SD0(bfv);
        }
        aoncmu->RAM4_SLP0 = (aoncmu->RAM4_SLP0 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 0)) {
        bfv |= RAM5_SLP_SHR_RAM0_1 | RAM5_SLP_SHR_RAM0_2 | RAM5_SLP_SHR_RAM0_3;
    }
    if (map & (1 << 1)) {
        bfv |= RAM5_SLP_SHR_RAM1_0 | RAM5_SLP_SHR_RAM1_1 | RAM5_SLP_SHR_RAM1_2 | RAM5_SLP_SHR_RAM1_3;
    }
    if (map & (1 << 2)) {
        bfv |= RAM5_SLP_SHR_RAM2_0 | RAM5_SLP_SHR_RAM2_1 | RAM5_SLP_SHR_RAM2_2 | RAM5_SLP_SHR_RAM2_3;
    }
    if (map & (1 << 3)) {
        bfv |= RAM5_SLP_SHR_RAM3_0 | RAM5_SLP_SHR_RAM3_1 | RAM5_SLP_SHR_RAM3_2 | RAM5_SLP_SHR_RAM3_3;
    }
    if (map & (1 << 4)) {
        bfv |= RAM5_SLP_SHR_RAM4_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM5_SD0(bfv);
            mask = AON_CMU_RAM5_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM5_DSLP0(bfv);
            mask = AON_CMU_RAM5_SD0(bfv);
        }
        aoncmu->RAM5_SLP0 = (aoncmu->RAM5_SLP0 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 4)) {
        bfv |= RAM6_SLP_SHR_RAM4_1 | RAM6_SLP_SHR_RAM4_2 | RAM6_SLP_SHR_RAM4_3;
    }
    if (map & (1 << 5)) {
        bfv |= RAM6_SLP_SHR_RAM5_0 | RAM6_SLP_SHR_RAM5_1 | RAM6_SLP_SHR_RAM5_2 | RAM6_SLP_SHR_RAM5_3;
    }
    if (map & (1 << 6)) {
        bfv |= RAM6_SLP_SHR_RAM6_0 | RAM6_SLP_SHR_RAM6_1 | RAM6_SLP_SHR_RAM6_2 | RAM6_SLP_SHR_RAM6_3;
    }
    if (map & (1 << 7)) {
        bfv |= RAM6_SLP_SHR_RAM7_0 | RAM6_SLP_SHR_RAM7_1 | RAM6_SLP_SHR_RAM7_2 | RAM6_SLP_SHR_RAM7_3;
    }
    if (map & (1 << 8)) {
        bfv |= RAM6_SLP_SHR_RAM8_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM6_SD0(bfv);
            mask = AON_CMU_RAM6_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM6_DSLP0(bfv);
            mask = AON_CMU_RAM6_SD0(bfv);
        }
        aoncmu->RAM6_SLP0 = (aoncmu->RAM6_SLP0 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 8)) {
        bfv |= RAM7_SLP_SHR_RAM8_1 | RAM7_SLP_SHR_RAM8_2 | RAM7_SLP_SHR_RAM8_3;
    }
    if (map & (1 << 9)) {
        bfv |= RAM7_SLP_SHR_RAM9_0 | RAM7_SLP_SHR_RAM9_1 | RAM7_SLP_SHR_RAM9_2 | RAM7_SLP_SHR_RAM9_3;
    }
    if (map & (1 << 10)) {
        bfv |= RAM7_SLP_SHR_RAM10_0 | RAM7_SLP_SHR_RAM10_1 | RAM7_SLP_SHR_RAM10_2 | RAM7_SLP_SHR_RAM10_3;
    }
    if (map & (1 << 11)) {
        bfv |= RAM7_SLP_SHR_RAM11_0 | RAM7_SLP_SHR_RAM11_1 | RAM7_SLP_SHR_RAM11_2 | RAM7_SLP_SHR_RAM11_3;
    }
    if (map & (1 << 12)) {
        bfv |= RAM7_SLP_SHR_RAM12_0;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM7_SD0(bfv);
            mask = AON_CMU_RAM7_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM7_DSLP0(bfv);
            mask = AON_CMU_RAM7_SD0(bfv);
        }
        aoncmu->RAM7_SLP0 = (aoncmu->RAM7_SLP0 & ~mask) | val;
    }

    bfv = 0;
    if (map & (1 << 12)) {
        bfv |= RAM8_SLP_SHR_RAM12_1 | RAM8_SLP_SHR_RAM12_2 | RAM8_SLP_SHR_RAM12_3;
    }
    if (bfv) {
        if (pd) {
            val = AON_CMU_RAM8_SD0(bfv);
            mask = AON_CMU_RAM8_DSLP0(bfv);
        } else {
            val = AON_CMU_RAM8_DSLP0(bfv);
            mask = AON_CMU_RAM8_SD0(bfv);
        }
        aoncmu->RAM8_SLP0 = (aoncmu->RAM8_SLP0 & ~mask) | val;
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
    aoncmu->RAM8_SLP0 = AON_CMU_RAM8_DSLP0_MASK;
    aoncmu->RAM9_SLP0 = AON_CMU_RAM9_DSLP0_MASK;
    aoncmu->RAM10_SLP = AON_CMU_RAM10_DSLP0_MASK;
    aoncmu->RAM_SLP0;
    __DSB();

    // Not pd with subsys
    psc->REG_168 = 0;
    // Not dr pd sys ram
    psc->REG_16C = 0;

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
    hal_psc_jtag_select_sys();
}

BOOT_TEXT_FLASH_LOC
void hal_psc_jtag_select_sys_dsp(void)
{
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
void hal_psc_jtag_select_wifi(void)
{
    psc->REG_060 = (psc->REG_060 & ~PSC_AON_CODEC_RESERVED(1 << 2)) |
        PSC_AON_CODEC_RESERVED(1 << 3);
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

__STATIC_FORCEINLINE uint64_t gen_ram_mask64(uint32_t start, uint32_t end)
{
    uint32_t idx, cnt;

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    return ((1ULL << cnt) - 1) << idx;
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
    uint32_t offset = SYS_RAM4_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C0_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_M55C0_MIN_DTCM_BASE;
    return gen_ram_mask(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c1_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM3_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C1_MIN_ITCM_BASE;
    end = ram_start + ram_size - SYS_M55C1_MIN_ITCM_BASE;
    return gen_ram_mask(start + offset, end + offset);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_m55c1_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM4_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_M55C1_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_M55C1_MIN_DTCM_BASE;
    return gen_ram_mask(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint64_t gen_hifi4c0_itcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM4_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_HIFI4C0_MIN_ITCM_BASE;
    end = ram_start + ram_size - SYS_HIFI4C0_MIN_ITCM_BASE;
    return gen_ram_mask64(start + offset, end + offset);
}

BOOT_TEXT_FLASH_LOC
uint64_t gen_hifi4c0_dtcm_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;
    uint32_t offset = SYS_RAM5_BASE - SYS_RAM0_BASE;

    start = ram_start - SYS_HIFI4C0_MIN_DTCM_BASE;
    end = ram_start + ram_size - SYS_HIFI4C0_MIN_DTCM_BASE;
    return gen_ram_mask64(offset - end, offset - start);
}

BOOT_TEXT_FLASH_LOC
uint64_t gen_sys_ram_mask(uint32_t ram_start, uint32_t ram_size)
{
    uint32_t start, end;

    if (ram_start >= SYS_RAM6_BASE) {
        return 0;
    }
    start = ram_start - SYS_RAM0_BASE;
    if (ram_start + ram_size < SYS_RAM6_BASE) {
        end = ram_start + ram_size - SYS_RAM0_BASE;
    } else {
        end = SYS_RAM6_BASE - SYS_RAM0_BASE;
    }
    return gen_ram_mask64(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t hal_psc_sys_get_shared_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end;

    if (base <= SYS_RAM6_BASE) {
        start = 0;
    } else {
        start = base - SYS_RAM6_BASE;
    }

    end = base + size;
    if (end <= SYS_RAM6_BASE) {
        end = 0;
    } else {
        end = end - SYS_RAM6_BASE;
    }

    return gen_ram_mask(start, end);
}

BOOT_TEXT_FLASH_LOC
uint32_t gen_bth_shr_ram_mask(uint32_t base, uint32_t size)
{
    uint32_t start, end;
    uint32_t bth_ram_size = BTH_RAM8_BASE + BTH_RAM8_SIZE - BTH_RAM4_BASE;

    if (base >= BTH_RAM4_BASE) {
        start = base - BTH_RAM4_BASE;
    } else {
        start = 0;
    }

    end = base + size;
    if (end <= BTH_RAM4_BASE) {
        end = 0;
    } else {
        end = end - BTH_RAM4_BASE;
    }

    return gen_ram_mask(bth_ram_size - end, bth_ram_size - start);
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

#ifdef WIFI_SHR_RAM_UPPER_ADDR
    start += SHR_RAM_BLK_SIZE * 7;
    end += SHR_RAM_BLK_SIZE * 7;
#endif

    return gen_ram_mask(start, end);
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
    // M55 DTCM
    if (SYS_M55C0_DTCM_SIZE) {
        m55_tcm_ram_map[0] |= gen_m55c0_dtcm_ram_mask(SYS_M55C0_DTCM_BASE, SYS_M55C0_DTCM_SIZE);
    }
    if (SYS_M55C1_DTCM_SIZE) {
        m55_tcm_ram_map[1] |= gen_m55c1_dtcm_ram_mask(SYS_M55C1_DTCM_BASE, SYS_M55C1_DTCM_SIZE);
    }
    // M55 SYS RAM
    if (SYS_M55C0_AXI_RAM_SIZE && SYS_M55C0_AXI_RAM_BASE < SYS_RAM6_BASE) {
        m55_tcm_ram_map[0] |= gen_sys_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    }
    if (SYS_M55C1_AXI_RAM_SIZE && SYS_M55C1_AXI_RAM_BASE < SYS_RAM6_BASE) {
        m55_tcm_ram_map[1] |= gen_sys_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    }
    // M55 SHR RAM
    if (SYS_M55C0_AXI_RAM_SIZE) {
        m55_shr_ram_map[0] = hal_psc_sys_get_shared_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    }
    if (SYS_M55C1_AXI_RAM_SIZE) {
        m55_shr_ram_map[1] = hal_psc_sys_get_shared_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    }

    // DSP ITCM
    if (SYS_HIFI4C0_ITCM_SIZE) {
        dsp_tcm_ram_map |= gen_hifi4c0_itcm_ram_mask(SYS_HIFI4C0_ITCM_BASE, SYS_HIFI4C0_ITCM_SIZE);
    }
    // DSP DTCM
    if (SYS_HIFI4C0_DTCM_SIZE) {
        dsp_tcm_ram_map |= gen_hifi4c0_dtcm_ram_mask(SYS_HIFI4C0_DTCM_BASE, SYS_HIFI4C0_DTCM_SIZE);
    }
    // DSP SYS RAM
    if (SYS_HIFI4C0_AXI_RAM_SIZE && SYS_HIFI4C0_AXI_RAM_BASE < SYS_RAM6_BASE) {
        dsp_tcm_ram_map |= gen_sys_ram_mask(SYS_HIFI4C0_AXI_RAM_BASE, SYS_HIFI4C0_AXI_RAM_SIZE);
    }
    // DSP SHR RAM
    if (SYS_HIFI4C0_AXI_RAM_SIZE) {
        dsp_shr_ram_map = hal_psc_sys_get_shared_ram_mask(SYS_HIFI4C0_AXI_RAM_BASE, SYS_HIFI4C0_AXI_RAM_SIZE);
    }

    // Init all the ram to pd with domain
    uint32_t val = 0xFFFF;
    psc->REG_168 = val;
    //psc->REG_170 = val;
    psc->REG_174 = PSC_AON_SYS_RETMEM0_PDEN | PSC_AON_SYS_RETMEM1_PDEN |
        PSC_AON_SYS_RETMEM2_PDEN | PSC_AON_SYS_RETMEM3_PDEN |
        PSC_AON_SYS_RETMEM4_PDEN | PSC_AON_SYS_RETMEM5_PDEN |
        PSC_AON_BTC_RETMEM_PDEN |PSC_AON_BTH_RETMEM_PDEN | PSC_AON_WF_RETMEM_PDEN;

    // The ram allocation of OTA_BOOT_IMAGE might be different from normal image.
    // In order to avoid normal image booting error,
    // we do NOT power down the unused ram in OTA_BOOT_IMAGE.
#ifndef OTA_BOOT_IMAGE
    uint64_t ram_map64;
    uint16_t ram_map16;

    // Power down sys ram of subordinate cores, and unused sys ram
#if !defined(CHIP_SUBSYS_BTH) && !defined(BTH_AS_MAIN_MCU)
    ram_map64 = ~m55_tcm_ram_map[0];
#else
    ram_map64 = ~0ULL;
#endif
    hal_cmu_sys_ram_active_cfg(ram_map64, true);
    hal_cmu_sys_ram_sleep_cfg(ram_map64, true);

    // Power down shared ram of subordinate cores, and unused shared ram
    ram_map16 = 0;
#if !defined(CHIP_SUBSYS_BTH) && !defined(BTH_AS_MAIN_MCU)
    ram_map16 |= m55_shr_ram_map[0];
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (HIFI4C0_AON_RAM_SIZE > 0) || (WIFI_AON_RAM_SIZE > 0)
    ram_map16 |= (1 << 0);
    hal_psc_shr_ram_sleep_cfg((1 << 0), HAL_PSC_SHR_RAM_SLEEP_PU);
#endif
#endif
    if (BTHC0_RAM_SIZE && BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTH_RAM4_BASE) {
        ram_map16 |= gen_bth_shr_ram_mask(BTHC0_RAM_BASE, BTHC0_RAM_SIZE);
    }
#if defined(CHIP_SUBSYS_BTH) && defined(CP_IN_SAME_EE)
    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM4_BASE) {
        ram_map16 |= gen_bth_shr_ram_mask(BTHC1_RAM_BASE, BTHC1_RAM_SIZE);
    }
#endif
    // No need to force pd btc ram, for it will be pd along with btc domain
    if (BTC_ROM_RAM_SIZE) {
        ram_map16 |= hal_cmu_btc_get_shared_ram_mask(BTC_ROM_RAM_BASE, BTC_ROM_RAM_SIZE);
    }
    // No need to force pd wifi ram, for it will be pd along with wifi domain
    if (WIFI_ROM_RAM_SIZE) {
        ram_map16 |= hal_cmu_wifi_get_shared_ram_mask(WIFI_ROM_RAM_BASE, WIFI_ROM_RAM_SIZE);
    }
    ram_map16 = 0xFFFF & ~ram_map16;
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
        PSC_WAKEUP_INTR_MASK_USB_PIN;

    // Setup SYS interrupt mask
    psc->REG_100 = PSC_WAKEUP_INTR_MASK_GPIO |
        PSC_WAKEUP_INTR_MASK_TIMER00 | PSC_WAKEUP_INTR_MASK_TIMER01 |
        PSC_WAKEUP_INTR_MASK_TIMER10 | PSC_WAKEUP_INTR_MASK_TIMER11 |
        PSC_WAKEUP_INTR_MASK_WAKEUP_SYS |
#ifdef MCU_SPI_SLAVE_WAKEUP
        PSC_WAKEUP_INTR_MASK_SPI_WAKEUP |
#endif
        0;

    // Setup BTC interrupt mask
    psc->REG_118 = PSC_WAKEUP_INTR_MASK_BTC_AON;

    // Setup BTH interrupt mask
    psc->REG_130 = PSC_WAKEUP_INTR_MASK_GPIO |
        PSC_WAKEUP_INTR_MASK_TIMER20 | PSC_WAKEUP_INTR_MASK_TIMER21 |
        PSC_WAKEUP_INTR_MASK_WAKEUP_BTH |
#ifdef BTH_SPI_SLAVE_WAKEUP
        PSC_WAKEUP_INTR_MASK_SPI_WAKEUP |
#endif
        0;

    // Setup WIFI interrupt mask
    psc->REG_148 = PSC_WAKEUP_INTR_MASK_TIMER30 | PSC_WAKEUP_INTR_MASK_WF_AON;
#endif // !ARM_CMNS

    hal_psc_init_ret_ram_cfg();

#if !defined(ARM_CMNS)
#if defined(CHIP_SUBSYS_BTH)
    // This is BTH
    psc->REG_130 |= mcu_wake_mask;

#ifdef BTH_AS_MAIN_MCU
    sys_mod_map = (1 << HAL_PSC_SYS_USER_M55C0) | (1 << HAL_PSC_SYS_USER_DSPC0);
#ifdef BTH_USE_SYS_PERIPH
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
    psc->REG_100 |= mcu_wake_mask;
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

    // Jtag select main mcu
    hal_psc_jtag_select_mcu();

    psc->REG_008 = PSC_AON_SYS_POWERDN_TIMER5(0);
    psc->REG_00C = PSC_AON_SYS_POWERUP_TIMER2(0);
    psc->REG_180 |= PSC_AON_SYS_PWRON_PRE_SEL |
        PSC_AON_SYS_PWRDN_PRE_SEL |
        PSC_AON_SES_PWRON_PRE_SEL |
        PSC_AON_SES_PWRDN_PRE_SEL;

    psc->REG_17C |= PSC_WRITE_ENABLE |
        PSC_AON_USB_INTF_PSW_EN_REG | PSC_AON_USB_INTF_ISO_EN_REG |
        PSC_AON_PSRAM_INTF_PSW_EN_REG | PSC_AON_PSRAM_INTF_ISO_EN_REG;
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
        flash_hal_sys_timer_delay(SLIM_MS_TO_TICKS(ms));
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
        if (sys_mod_map & ((1 << HAL_PSC_SYS_USER_M55C0) |
                (1 << HAL_PSC_SYS_USER_M55C1) |
                (1 << HAL_PSC_SYS_USER_DSPC0) |
                (1 << HAL_PSC_SYS_USER_DSPC1))) {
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
        if (sys_mod_map & ((1 << HAL_PSC_SYS_USER_M55C0) |
                (1 << HAL_PSC_SYS_USER_M55C1) |
                (1 << HAL_PSC_SYS_USER_DSPC0) |
                (1 << HAL_PSC_SYS_USER_DSPC1))) {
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
    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1 |
        HAL_PSC_RET_RAM_SYS2 | HAL_PSC_RET_RAM_SYS3 |
        HAL_PSC_RET_RAM_SYS4 | HAL_PSC_RET_RAM_SYS5;

    if ((owner & mask) == mask) {
        psc->REG_018 |= PSC_WRITE_ENABLE | PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
    }
}

void SRAM_TEXT_LOC hal_psc_sys_core_ram_power_up(enum HAL_PSC_RET_RAM_OWNER_T owner)
{
    uint32_t val;

    enum HAL_PSC_RET_RAM_OWNER_T mask = HAL_PSC_RET_RAM_SYS0 | HAL_PSC_RET_RAM_SYS1 |
        HAL_PSC_RET_RAM_SYS2 | HAL_PSC_RET_RAM_SYS3 |
        HAL_PSC_RET_RAM_SYS4 | HAL_PSC_RET_RAM_SYS5;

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

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
BOOT_TEXT_FLASH_LOC
static void hal_psc_aon_ram_force_pd(enum HAL_PSC_SYS_USER_T user, bool enable)
{
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (HIFI4C0_AON_RAM_SIZE > 0) || (WIFI_AON_RAM_SIZE > 0)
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
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
__STATIC_FORCEINLINE void psc_sys_m55cx_enable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

    int set = false;
    uint32_t lock;

    lock = int_lock();
    if (m55_mod_map == 0) {
        set = true;
    }
    m55_mod_map |= (1 << user);
    int_unlock(lock);

    if (!set) {
        return;
    }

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
}

__STATIC_FORCEINLINE void psc_sys_m55cx_disable(enum HAL_PSC_SYS_USER_T user)
{
    uint32_t val;

    int set = false;
    uint32_t lock;

    lock = int_lock();
    m55_mod_map &= ~(1 << user);
    if (m55_mod_map == 0) {
        set = true;
    }
    int_unlock(lock);

    if (!set) {
        return;
    }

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
}
#endif
#endif

void BOOT_TEXT_FLASH_LOC hal_psc_sys_m55_enable(void)
{
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C0, false);
#ifndef PSC_M55_ALWAYS_ON
    hal_psc_sys_enable(HAL_PSC_SYS_USER_M55C0);
#endif
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[0], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[0], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[0], HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_enable(HAL_PSC_SYS_USER_M55C0);
#endif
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

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_disable(HAL_PSC_SYS_USER_M55C0);
#endif
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[0], true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[0], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[0], HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
    hal_psc_sys_disable(HAL_PSC_SYS_USER_M55C0);
#endif
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C0, true);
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

void hal_psc_sys_m55c1_enable(void)
{
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C1, false);
    hal_psc_sys_enable(HAL_PSC_SYS_USER_M55C1);
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[1], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[1], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[1], HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_enable(HAL_PSC_SYS_USER_M55C1);
#endif
#endif
}

void hal_psc_sys_m55c1_disable(void)
{
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#ifndef PSC_M55_ALWAYS_ON
    psc_sys_m55cx_disable(HAL_PSC_SYS_USER_M55C1);
#endif
#endif

    uint32_t lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(m55_tcm_ram_map[1], true);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_ram_map[1], true);
    hal_psc_shr_ram_sleep_cfg(m55_shr_ram_map[1], HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_disable(HAL_PSC_SYS_USER_M55C1);
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_M55C1, true);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_dsp_enable(void)
{
    uint32_t lock;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_DSPC0, false);
    hal_psc_sys_enable(HAL_PSC_SYS_USER_DSPC0);
#endif

    lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(dsp_tcm_ram_map, false);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_ram_map, HAL_PSC_SHR_RAM_SLEEP_PD);
    iomux_unlock(lock);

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

    lock = int_lock();
    psc->REG_180 |= PSC_AON_SYSINT2SYSCPU1_MASK | PSC_AON_SYSCPU1_INTR_MASK;
    int_unlock(lock);

#ifdef JTAG_DSP
    hal_psc_jtag_select_sys_dsp();
#endif
}

void BOOT_TEXT_FLASH_LOC hal_psc_sys_dsp_disable(void)
{
    uint32_t lock;

#ifdef JTAG_DSP
    hal_psc_jtag_select_mcu();
#endif

    lock = int_lock();
    psc->REG_180 &= ~(PSC_AON_SYSINT2SYSCPU1_MASK | PSC_AON_SYSCPU1_INTR_MASK);
    int_unlock(lock);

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

    lock = iomux_lock();
    hal_cmu_sys_ram_active_cfg(dsp_tcm_ram_map, true);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_ram_map, true);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_ram_map, HAL_PSC_SHR_RAM_FORCE_PD);
    iomux_unlock(lock);

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_sys_disable(HAL_PSC_SYS_USER_DSPC0);
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_DSPC0, true);
#endif
}

void SRAM_TEXT_LOC hal_psc_sys_dsp_auto_power_down(void)
{
#ifdef CHIP_SUBSYS_DSP
#ifndef BTH_AS_MAIN_MCU
    hal_cmu_hifi4_sleep_signal_set();
#endif
    XT_WAITI(XCHAL_EXCM_LEVEL);
    XT_RSYNC();
#else
    // This is M55C0 and now power down HIFI4C0
    psc->REG_0A8 = PSC_WRITE_ENABLE | 0;
    while (GET_BITFIELD(psc->REG_09C, PSC_AON_SYSCPU1_MAIN_STATE) != MAIN_STATE_IDLE) {}
    psc->REG_098 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU1_PG_AUTO_EN;
    psc->REG_0A0 = PSC_WRITE_ENABLE | PSC_AON_SYSCPU1_POWERDN_START;
#endif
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

    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM4_BASE) {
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

    if (BTHC1_RAM_SIZE && BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM4_BASE) {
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
#if defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    hal_cmu_bthc1_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_bthc1_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting BTHC0 to reset BTHC1
        while (1);
    }
#else
#ifdef ARM_CMNS
    TZ_hal_sleep_deep_sleep_S();
#else
    hal_psc_bth_auto_power_down();
#endif
#endif
#elif defined(CHIP_SUBSYS_DSP)
    hal_psc_sys_dsp_auto_power_down();
#elif defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_auto_power_down();
#else
#ifdef CHIP_ROLE_CP
    hal_cmu_m55c1_sleep_signal_set();
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    if (hal_cmu_m55c1_in_sleep()) {
        // Fake gating status (there is a error window between gating and irq, about 2 or 3 clocks)
        // Waiting M55C0 to reset M55C1
        while (1);
    }
#else
#ifdef ARM_CMNS
    TZ_hal_sleep_deep_sleep_S();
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
#if defined(CHIP_SUBSYS_BTH)
    hal_psc_bth_auto_wakeup();
#elif defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_auto_wakeup();
#elif !defined(CHIP_SUBSYS_DSP)
    hal_psc_sys_m55_auto_wakeup();
    hal_psc_sys_auto_wakeup();
#endif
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

void hal_psc_bt_enable_auto_power_down(void)
{
    psc->REG_020 = PSC_WRITE_ENABLE | PSC_AON_BTC_PG_AUTO_EN | PSC_AON_BTC_PG_HW_EN;
    psc->REG_030 = PSC_WRITE_ENABLE | 0;

    psc->REG_024 |= PSC_AON_BTC_SLEEP_NO_WFI;
}

void BOOT_TEXT_FLASH_LOC hal_psc_wifi_enable(void)
{
    uint32_t val;

    val = psc->REG_058;
    if (val & PSC_AON_WF_PSW_EN_REG) {
        psc->REG_058 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_WF_MEM_PSW_EN_REG) {
        psc->REG_058 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_WF_RESETN_ASSERT_REG) {
        psc->REG_058 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    }
    if (val & PSC_AON_WF_ISO_EN_REG) {
        psc->REG_058 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR |
            PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    }
    if (val & PSC_AON_WF_CLK_STOP_REG) {
        psc->REG_058 = PSC_WRITE_ENABLE |
            PSC_AON_WF_MEM_PSW_EN_DR |
            PSC_AON_WF_PSW_EN_DR |
            PSC_AON_WF_RESETN_ASSERT_DR |
            PSC_AON_WF_ISO_EN_DR |
            PSC_AON_WF_CLK_STOP_DR;
    }

#ifdef JTAG_WIFI
    hal_psc_jtag_select_wifi();
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_WIFI, false);
#endif

    psc_reg_update_wait(0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_wifi_disable(void)
{
    uint32_t val;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    hal_psc_aon_ram_force_pd(HAL_PSC_SYS_USER_WIFI, true);
#endif

#ifdef JTAG_WIFI
    hal_psc_jtag_select_mcu();
#endif

    val = psc->REG_058;
    psc->REG_058 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_RESETN_ASSERT_DR |
        PSC_AON_WF_ISO_EN_DR |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_058 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_RESETN_ASSERT_DR |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_058 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_058 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
    psc->REG_058 = val | PSC_WRITE_ENABLE |
        PSC_AON_WF_MEM_PSW_EN_DR | PSC_AON_WF_MEM_PSW_EN_REG |
        PSC_AON_WF_PSW_EN_DR | PSC_AON_WF_PSW_EN_REG |
        PSC_AON_WF_RESETN_ASSERT_DR | PSC_AON_WF_RESETN_ASSERT_REG |
        PSC_AON_WF_ISO_EN_DR | PSC_AON_WF_ISO_EN_REG |
        PSC_AON_WF_CLK_STOP_DR | PSC_AON_WF_CLK_STOP_REG;
}

void SRAM_TEXT_LOC hal_psc_wifi_auto_power_down(void)
{
    psc->REG_058 = PSC_WRITE_ENABLE | 0;
    while (GET_BITFIELD(psc->REG_04C, PSC_AON_WF_MAIN_STATE) != MAIN_STATE_IDLE) {}
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_048 = PSC_WRITE_ENABLE | PSC_AON_WF_PG_AUTO_EN | PSC_AON_WF_PG_HW_EN;
    SCB->SCR = SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    __WFI();
    __DSB();
#else
    psc->REG_048 = PSC_WRITE_ENABLE | PSC_AON_WF_PG_AUTO_EN;
    psc->REG_050 = PSC_WRITE_ENABLE | PSC_AON_WF_POWERDN_START;
#endif
}

void SRAM_TEXT_LOC hal_psc_wifi_auto_wakeup(void)
{
#ifdef POWER_DOWN_VIA_DEEP_SLEEP
    psc->REG_048 = PSC_WRITE_ENABLE | 0;
#endif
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
    // 1) Let GPU reset work before stopping isolation
    // 2) Avoid CPU hung when accessing DSI/GPU registers when they are in sleep (HCLK only)
    hal_cmu_clock_enable(HAL_CMU_MOD_H_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_GPU);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_GPUX1);
    psc_reg_update_wait_us(5);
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
#ifndef CHIP_SUBSYS_BTH
    lock = int_lock();
#endif
    if (val & PSC_AON_DIS_ISO_EN_REG) {
        psc->REG_0BC = PSC_WRITE_ENABLE |
            PSC_AON_DIS_MEM_PSW_EN_DR |
            PSC_AON_DIS_PSW_EN_DR |
            PSC_AON_DIS_RESETN_ASSERT_DR |
            PSC_AON_DIS_ISO_EN_DR |
            PSC_AON_DIS_CLK_STOP_DR;
    }
#ifndef CHIP_SUBSYS_BTH
    hal_cmu_clock_disable(HAL_CMU_MOD_H_GPU);
    int_unlock(lock);
#endif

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

__STATIC_FORCEINLINE void psram_itf_enable(enum HAL_PSC_PSRAM_ITF_USER_T user)
{
    if (psram_itf_map == 0) {
        //pmu_itn_reset_psram_itf(true);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_PSRAM_INTF_PSW_EN_REG);
        __DMB();
        psc->REG_17C;
        psc->REG_17C;
        __DMB();
        //pmu_itn_reset_psram_itf(false);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_PSRAM_INTF_ISO_EN_REG);
    }
    psram_itf_map |= user;
};

__STATIC_FORCEINLINE void psram_itf_disable(enum HAL_PSC_PSRAM_ITF_USER_T user)
{
    if (psram_itf_map == user) {
        psc->REG_17C |= PSC_WRITE_ENABLE | PSC_AON_PSRAM_INTF_PSW_EN_REG | PSC_AON_PSRAM_INTF_ISO_EN_REG;
    }
    psram_itf_map &= ~user;
};

static void BOOT_TEXT_FLASH_LOC hal_psc_mem_enable_internal(enum HAL_PSC_MEM_MOD_T mod)
{
    uint32_t lock;
    bool set = true;
    uint32_t val;

    if (mod > HAL_PSC_MEM_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (mod == HAL_PSC_MEM_MOD_PSRAM0) {
        psram_itf_enable(HAL_PSC_PSRAM_ITF_USER_PSRAM);
    }

    if (mod < HAL_PSC_MEM_MOD_ALL) {
        if (mem_mod_map) {
            set = false;
        }
        mem_mod_map |= (1 << mod);
    }
    int_unlock(lock);

    if (!set) {
        while (psc->REG_0D0 & PSC_AON_PSRAM_CLK_STOP_REG) {
            psc_reg_update_os_wait(1);
        }
        return;
    }

    val = psc->REG_0D0;
    if (val & PSC_AON_PSRAM_PSW_EN_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR | PSC_AON_PSRAM_MEM_PSW_EN_REG |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_PSRAM_MEM_PSW_EN_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc_reg_update_wait(MS_TO_TICKS(1));
    }
    if (val & PSC_AON_PSRAM_RESETN_ASSERT_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_PSRAM_ISO_EN_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    }
    if (val & PSC_AON_PSRAM_CLK_STOP_REG) {
        psc->REG_0D0 = PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR |
            PSC_AON_PSRAM_CLK_STOP_DR;
    }
    psc_reg_update_wait(0);
}

static void BOOT_TEXT_FLASH_LOC hal_psc_mem_disable_internal(enum HAL_PSC_MEM_MOD_T mod)
{
    uint32_t lock;
    bool set = true;
    uint32_t val;

    if (mod > HAL_PSC_MEM_MOD_QTY) {
        return;
    }

    lock = int_lock();

    if (mod == HAL_PSC_MEM_MOD_PSRAM0) {
        psram_itf_disable(HAL_PSC_PSRAM_ITF_USER_PSRAM);
    }

    if (mod < HAL_PSC_MEM_MOD_ALL) {
        mem_mod_map &= ~(1 << mod);
        if (mem_mod_map) {
            set = false;
        }
    }

    if (set) {
        val = psc->REG_0D0;
        psc->REG_0D0 = val | PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc->REG_0D0 = val | PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc->REG_0D0 = val | PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc->REG_0D0 = val | PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR | PSC_AON_PSRAM_MEM_PSW_EN_REG |
            PSC_AON_PSRAM_PSW_EN_DR |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
        psc->REG_0D0 = val | PSC_WRITE_ENABLE |
            PSC_AON_PSRAM_MEM_PSW_EN_DR | PSC_AON_PSRAM_MEM_PSW_EN_REG |
            PSC_AON_PSRAM_PSW_EN_DR | PSC_AON_PSRAM_PSW_EN_REG |
            PSC_AON_PSRAM_RESETN_ASSERT_DR | PSC_AON_PSRAM_RESETN_ASSERT_REG |
            PSC_AON_PSRAM_ISO_EN_DR | PSC_AON_PSRAM_ISO_EN_REG |
            PSC_AON_PSRAM_CLK_STOP_DR | PSC_AON_PSRAM_CLK_STOP_REG;
    }

    int_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_psc_mem_enable(void)
{
    hal_psc_mem_enable_internal(HAL_PSC_MEM_MOD_PSRAM0);
}

void BOOT_TEXT_FLASH_LOC hal_psc_mem_disable(void)
{
    hal_psc_mem_disable_internal(HAL_PSC_MEM_MOD_PSRAM0);
}

__STATIC_FORCEINLINE void usb_itf_enable(enum HAL_PSC_USB_ITF_USER_T user)
{
    uint32_t lock;

    if (usb_itf_map == 0) {
        //pmu_usbpll_codec_clock_buf_config(true);

        lock = int_lock();
        psram_itf_enable(HAL_PSC_PSRAM_ITF_USER_USB);
        //pmu_itn_reset_usb_itf(true);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_USB_INTF_PSW_EN_REG);
        __DMB();
        psc->REG_17C;
        psc->REG_17C;
        __DMB();
        //pmu_itn_reset_usb_itf(false);
        psc->REG_17C = PSC_WRITE_ENABLE | (psc->REG_17C & ~PSC_AON_USB_INTF_ISO_EN_REG);
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
        if (sys_mem_map == 0) {
            psc->REG_018 = (psc->REG_018 & ~PSC_AON_SYS_MEM_PSW_EN_REG) |
                PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR;
        }
        sys_mem_map |= HAL_PSC_SYS_MEM_USER_USB;
#endif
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
        psram_itf_disable(HAL_PSC_PSRAM_ITF_USER_USB);
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
        if (sys_mem_map == HAL_PSC_SYS_MEM_USER_USB) {
            psc->REG_018 |= PSC_WRITE_ENABLE |
                PSC_AON_SYS_MEM_PSW_EN_DR | PSC_AON_SYS_MEM_PSW_EN_REG;
        }
        sys_mem_map &= ~HAL_PSC_SYS_MEM_USER_USB;
#endif
        int_unlock(lock);

        //pmu_usbpll_codec_clock_buf_config(false);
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

void BOOT_TEXT_FLASH_LOC hal_psc_usbpll_enable(void)
{
    usb_itf_enable(HAL_PSC_USB_ITF_USER_USBPLL);
}

void BOOT_TEXT_FLASH_LOC hal_psc_usbpll_disable(void)
{
    usb_itf_disable(HAL_PSC_USB_ITF_USER_USBPLL);
}

void hal_psc_emmc_enable(void)
{
    uint32_t lock;

    lock = int_lock();
    psram_itf_enable(HAL_PSC_PSRAM_ITF_USER_EMMC);
    int_unlock(lock);

    psc_reg_update_wait(0);
}

void hal_psc_emmc_disable(void)
{
    uint32_t lock;

    lock = int_lock();
    psram_itf_disable(HAL_PSC_PSRAM_ITF_USER_EMMC);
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

#ifdef CHIP_SUBSYS_WIFI
    reg = wifi_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_mask;
#else
    reg = bthc0_gpio_irq_mask;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4c0_gpio_irq_mask;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_mask;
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
    reg = wifi_gpio_irq_mask;
#elif defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_mask;
#else
    reg = bthc0_gpio_irq_mask;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4c0_gpio_irq_mask;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_mask;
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
    reg = wifi_gpio_irq_status;
#elif defined(CHIP_SUBSYS_BTH)
#ifdef CHIP_ROLE_CP
    reg = bthc1_gpio_irq_status;
#else
    reg = bthc0_gpio_irq_status;
#endif
#elif defined(CHIP_SUBSYS_DSP)
    reg = hifi4c0_gpio_irq_status;
#else
#ifdef CHIP_SUBSYS_M55C1
    reg = m55c1_gpio_irq_status;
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
    if (owner & HAL_PSC_RET_RAM_BTH) {
        hal_cmu_bth_ram_sleep_cfg(true);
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
    if (owner & HAL_PSC_RET_RAM_BTH) {
        hal_cmu_bth_ram_sleep_cfg(false);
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
    uint32_t val;
    uint32_t dr_mask;

    map &= 0xFFFF;
    dr_mask = map << 16;

    if (map == 0) {
        return;
    }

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
}

BOOT_TEXT_FLASH_LOC
void hal_psc_bth_init_ram_ret_mask(void)
{
    uint32_t mask;

    mask = gen_bth_shr_ram_mask(BTHC0_RAM_BASE, BTHC0_RAM_SIZE);
#if defined(CORE_SLEEP_POWER_DOWN) && defined(BTHC0_RAMRET_SIZE)
    bth_shr_pu[0] = gen_bth_shr_ram_mask(BTHC0_RAMRET_BASE, BTHC0_RAMRET_SIZE);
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

#ifdef CHIP_SUBSYS_BTH
SRAM_TEXT_LOC
void hal_psc_bthc0_ram_pd_sleep(void)
{
    // TODO: Cfg each ram block in BTH core ram
#if defined(BTHC0_RAMRET_SIZE) && \
        ((BTHC0_RAMRET_SIZE == 0) || (BTHC0_RAMRET_BASE >= BTH_RAM4_BASE))
    uint32_t bthc1_use_core_ram = 0;

#if !(defined(BTHC0_RAMRET_SIZE) && \
        ((BTHC1_RAMRET_SIZE == 0) || (BTHC1_RAMRET_BASE >= BTH_RAM4_BASE)))
    bthc1_use_core_ram = hal_cmu_bthc1_sleep_req_get();
#endif
    if (!bthc1_use_core_ram) {
        hal_psc_core_ram_sleep_pd(HAL_PSC_RET_RAM_BTH);
    } else
#endif
    {
        hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_BTH);
    }
    hal_psc_shr_ram_sleep_cfg(bth_shr_pu[0], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(bth_shr_pd[0], HAL_PSC_SHR_RAM_SLEEP_PD);
}

SRAM_TEXT_LOC
void hal_psc_bthc0_ram_pd_wakeup(void)
{
    if (psc->REG_174 & HAL_PSC_RET_RAM_BTH) {
        hal_psc_core_ram_sleep_pu(HAL_PSC_RET_RAM_BTH);
    }
}

SRAM_TEXT_LOC
void hal_psc_bthc0_ram_ret_sleep(void)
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
#endif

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

BOOT_TEXT_FLASH_LOC
void hal_psc_hifi4_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint64_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_hifi4c0_itcm_ram_mask(SYS_HIFI4C0_ITCM_BASE, SYS_HIFI4C0_ITCM_SIZE);
    tcm_mask |= gen_hifi4c0_dtcm_ram_mask(SYS_HIFI4C0_DTCM_BASE, SYS_HIFI4C0_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_HIFI4C0_AXI_RAM_BASE, SYS_HIFI4C0_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_HIFI4C0_AXI_RAM_BASE, SYS_HIFI4C0_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_HIFI4C0_ITCMRET_SIZE) || defined(SYS_HIFI4C0_DTCMRET_SIZE) || defined(SYS_HIFI4C0_SYS_RAMRET_SIZE))
    dsp_tcm_pu = 0;
#ifdef SYS_HIFI4C0_ITCMRET_SIZE
    dsp_tcm_pu |= gen_hifi4c0_itcm_ram_mask(SYS_HIFI4C0_ITCMRET_BASE, SYS_HIFI4C0_ITCMRET_SIZE);
#endif
#ifdef SYS_HIFI4C0_DTCMRET_SIZE
    dsp_tcm_pu |= gen_hifi4c0_dtcm_ram_mask(SYS_HIFI4C0_DTCMRET_BASE, SYS_HIFI4C0_DTCMRET_SIZE);
#endif
#ifdef SYS_HIFI4C0_AXI_RAMRET_SIZE
    dsp_tcm_pu |= gen_hifi4c0_dsp_ram_mask(SYS_HIFI4C0_SYS_RAMRET_BASE, SYS_HIFI4C0_SYS_RAMRET_SIZE);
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

void hal_psc_hifi4_ram_pd_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pu, false);
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pd, true);
    hal_cmu_sys_ram_active_cfg(dsp_tcm_pd, true);

    hal_psc_shr_ram_sleep_cfg(dsp_shr_pu, HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(dsp_shr_pd, HAL_PSC_SHR_RAM_FORCE_PD);
}

void hal_psc_hifi4_ram_pd_wakeup(void)
{
    hal_cmu_sys_ram_active_cfg(dsp_tcm_pd, false);
}

void hal_psc_hifi4_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(dsp_tcm_pu | dsp_tcm_pd, false);

    hal_psc_shr_ram_sleep_cfg(dsp_shr_pu | dsp_shr_pd, HAL_PSC_SHR_RAM_SLEEP_PU);
}

BOOT_TEXT_FLASH_LOC
void hal_psc_m55c0_init_ram_ret_mask(void)
{
    uint32_t mask;
    uint64_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55c0_itcm_ram_mask(SYS_M55C0_ITCM_BASE, SYS_M55C0_ITCM_SIZE);
    tcm_mask |= gen_m55c0_dtcm_ram_mask(SYS_M55C0_DTCM_BASE, SYS_M55C0_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_M55C0_AXI_RAM_BASE, SYS_M55C0_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_M55C0_ITCMRET_SIZE) || defined(SYS_M55C0_DTCMRET_SIZE) || defined(SYS_M55C0_AXI_RAMRET_SIZE))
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
#else
    m55_shr_pu[0] = 0;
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

    if (start < SYS_RAM6_BASE || start + size > SYS_RAM_END)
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

    if (start < SYS_RAM6_BASE || start + size > SYS_RAM_END)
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

    if (start < SYS_RAM6_BASE || start + size > SYS_RAM_END)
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
    uint64_t tcm_mask;

    tcm_mask = 0;
    tcm_mask |= gen_m55c1_itcm_ram_mask(SYS_M55C1_ITCM_BASE, SYS_M55C1_ITCM_SIZE);
    tcm_mask |= gen_m55c1_dtcm_ram_mask(SYS_M55C1_DTCM_BASE, SYS_M55C1_DTCM_SIZE);
    tcm_mask |= gen_sys_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);
    mask = hal_psc_sys_get_shared_ram_mask(SYS_M55C1_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_SIZE);

#if defined(CORE_SLEEP_POWER_DOWN) && \
        (defined(SYS_M55C1_ITCMRET_SIZE) || defined(SYS_M55C1_DTCMRET_SIZE) || defined(SYS_M55C1_AXI_RAMRET_SIZE))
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
#else
    m55_shr_pu[1] = 0;
#endif
#else
    m55_tcm_pu[1] = tcm_mask;
    m55_shr_pu[1] = mask;
#endif
    m55_tcm_pd[1] = tcm_mask & ~m55_tcm_pu[1];
    m55_shr_pd[1] = mask & ~m55_shr_pu[1];
}

static void psc_print64(const char *name, uint64_t val)
{
    TRACE(0, "%16s: 0x%08X-%08X", name, (uint32_t)(val >> 32), (uint32_t)val);
}

static void psc_print32(const char *name, uint64_t val)
{
    TRACE(0, "%16s: 0x%08X", name, (uint32_t)val);
}

void hal_psc_show_mem_map(void)
{
    psc_print64("m55 tcm pu 0", m55_tcm_pu[0]);
    psc_print64("m55 tcm pd 0", m55_tcm_pd[0]);
    psc_print32("m55 shr pu 0", m55_shr_pu[0]);
    psc_print32("m55 shr pd 0", m55_shr_pd[0]);

    psc_print64("m55 tcm pu 1", m55_tcm_pu[1]);
    psc_print64("m55 tcm pd 1", m55_tcm_pd[1]);
    psc_print32("m55 shr pu 1", m55_shr_pu[1]);
    psc_print32("m55 shr pd 1", m55_shr_pd[1]);

    psc_print64("dsp tcm pu", dsp_tcm_pu);
    psc_print64("dsp tcm pd", dsp_tcm_pd);
    psc_print32("dsp shr pu", dsp_shr_pu);
    psc_print32("dsp shr pd", dsp_shr_pd);
}

#if !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_WIFI))
BOOT_TEXT_FLASH_LOC
void hal_psc_m55_init_ram_ret_mask(void)
{
    hal_psc_m55c0_init_ram_ret_mask();
    hal_psc_m55c1_init_ram_ret_mask();
    hal_psc_hifi4_init_ram_ret_mask();
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_pd_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[0], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd[0], true);
    hal_cmu_sys_ram_active_cfg(m55_tcm_pd[0], true);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[0], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd[0] & ~m55_shr_force_pd, HAL_PSC_SHR_RAM_SLEEP_PD);
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_pd_wakeup(void)
{
    hal_cmu_sys_ram_active_cfg(m55_tcm_pd[0], false);
}

SRAM_TEXT_LOC
void hal_psc_m55c0_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[0] | m55_tcm_pd[0], false);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[0] | (m55_shr_pd[0] & ~m55_shr_force_pd), HAL_PSC_SHR_RAM_SLEEP_PU);
}

void hal_psc_m55c1_ram_pd_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[1], false);
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pd[1], true);
    hal_cmu_sys_ram_active_cfg(m55_tcm_pd[1], true);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[1], HAL_PSC_SHR_RAM_SLEEP_PU);
    hal_psc_shr_ram_sleep_cfg(m55_shr_pd[1], HAL_PSC_SHR_RAM_FORCE_PD);
}

void hal_psc_m55c1_ram_pd_wakeup(void)
{
    hal_cmu_sys_ram_active_cfg(m55_tcm_pd[1], false);
}

void hal_psc_m55c1_ram_ret_sleep(void)
{
    hal_cmu_sys_ram_sleep_cfg(m55_tcm_pu[1] | m55_tcm_pd[1], false);

    hal_psc_shr_ram_sleep_cfg(m55_shr_pu[1] | m55_shr_pd[1], HAL_PSC_SHR_RAM_SLEEP_PU);
}
#endif

BOOT_TEXT_FLASH_LOC
void hal_psc_core_init_ram_ret_mask(void)
{
#if defined(CHIP_SUBSYS_DSP) || defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
    return;
#endif

#if defined(CHIP_SUBSYS_BTH)
    hal_psc_bth_init_ram_ret_mask();
#elif defined(CHIP_SUBSYS_WIFI)
    hal_psc_wifi_init_ram_ret_mask();
#else
    hal_psc_m55_init_ram_ret_mask();
#endif
}

SRAM_TEXT_LOC
void hal_psc_core_ram_pd_sleep(void)
{
    uint32_t lock;

#if defined(CHIP_SUBSYS_DSP) || defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
    return;
#endif

    lock = iomux_lock();

#if defined(CHIP_SUBSYS_BTH)
    hal_psc_bthc0_ram_pd_sleep();
#elif defined(CHIP_SUBSYS_WIFI)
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

#if defined(CHIP_SUBSYS_DSP) || defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
    return;
#endif

    lock = iomux_lock();

#ifdef CHIP_SUBSYS_BTH
    hal_psc_bthc0_ram_pd_wakeup();
#elif defined(CHIP_SUBSYS_WIFI)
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

#if defined(CHIP_SUBSYS_DSP) || defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
    return;
#endif

    lock = iomux_lock();

#if defined(CHIP_SUBSYS_BTH)
    hal_psc_bthc0_ram_ret_sleep();
#elif defined(CHIP_SUBSYS_WIFI)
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
