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
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_aonpmu)
#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_wificmu)
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#include CHIP_SPECIFIC_HDR(hal_pmu)
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_norflash.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "partition_ARMCM.h"
#include "pmu.h"

#if defined(CHIP_SUBSYS_BTH) || defined(ALT_BOOT_FLASH)
#define SYS_FLASH_CFG_LOC
#define BTH_FLASH_CFG_LOC               BOOT_TEXT_SRAM_LOC
#else
#define SYS_FLASH_CFG_LOC               BOOT_TEXT_SRAM_LOC
#define BTH_FLASH_CFG_LOC
#endif

#ifndef RC_SLOW_CLK_MHZ
#define RC_SLOW_CLK_MHZ                 6
#endif

#ifdef CHIP_SUBSYS_BTH
// This is BTH
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_FLASH)
// BTH is main MCU and using sys flash
#define SYS_FLASH_IN_USE
#endif

#if defined(CHIP_DMA_CFG_IDX) && ((CHIP_DMA_CFG_IDX == 1) || (CHIP_DMA_CFG_IDX == 2)) && !defined(BTH_CODEC_REQ_SYS_DMA)
#define BTH_CODEC_REQ_SYS_DMA
#endif

#elif !defined(ALT_BOOT_FLASH) || defined(PROGRAMMER_INFLASH)
// This is M55
#ifdef BTH_AS_MAIN_MCU
// M55 is dsp
#ifdef SUBSYS_FLASH_BOOT
// M55 is dsp and running in sys flash
#define SYS_FLASH_IN_USE
#endif
#else
// M55 is main MCU
#define SYS_FLASH_IN_USE
#endif
#endif

#ifdef MEM_USE_BBPLL
#define MEM_PLL_SEL                     HAL_CMU_PLL_BB
#else
#define MEM_PLL_SEL                     HAL_CMU_PLL_SYS
#endif

#if defined(EMMC_USE_USBPLL)
#define EMMC_PLL_SEL                    HAL_CMU_PLL_USB
#elif defined(EMMC_USE_BBPLL)
#define EMMC_PLL_SEL                    HAL_CMU_PLL_BB
#else
#define EMMC_PLL_SEL                    HAL_CMU_PLL_SYS
#endif

#ifdef AUDIO_USE_USBPLL
#define AUDIO_PLL_SEL                   HAL_CMU_PLL_USB
#elif defined(AUDIO_USE_BBPLL)
#ifdef BTC_USE_BBPLL
#error "BBPLL is used by BTC and cannot be used by AUDIO"
#endif
#define AUDIO_PLL_SEL                   HAL_CMU_PLL_BB
#else
#define AUDIO_PLL_SEL                   HAL_CMU_PLL_SYS
#endif

#define SYS_WDT_NMI_SYS_WDT             (1 << 0)
#define SYS_WDT_NMI_AON_WDT             (1 << 1)

#define RF3_SLP_M55C1_CACHE             (1 << 0)
#define RF3_SLP_M55_L2CC                (1 << 1)
#define RF3_SLP_DSPC0_CACHE             (0x1F << 2)

#define AON_RESV_03C_AON_MEM_SEL        (1 << 4)
#define AON_RESV_03C_CLK_REQ_IN_OSC     (1 << 17)
#define AON_RESV_03C_CLK_REQ_IN_RC      (1 << 18)

enum SYS_TCM_CFG_TYPE_T {
    SYS_TCM_CFG_M55C0_ITCM          = 0,
    SYS_TCM_CFG_M55C0_DTCM          = 1,
    SYS_TCM_CFG_M55C1_ITCM          = 2,
    SYS_TCM_CFG_M55C1_DTCM          = 3,
    SYS_TCM_CFG_HIFI4C0_ITCM        = 4,
    SYS_TCM_CFG_HIFI4C0_DTCM        = 5,
    SYS_TCM_CFG_AXI_RAM             = 7,
};

enum AXI_MOD_USER_T {
    AXI_MOD_USER_M55C0              = 0,
    AXI_MOD_USER_M55C1,
    AXI_MOD_USER_DSPC0,
    AXI_MOD_USER_BTH,

    AXI_MOD_USER_QTY,
    AXI_MOD_USER_ALL                = AXI_MOD_USER_QTY,
};

enum CMU_STORAGE_MOD_T {
    CMU_STORAGE_MOD_USB = 0,
    CMU_STORAGE_MOD_EMMC,
    CMU_STORAGE_MOD_SDIO,
    CMU_STORAGE_MOD_SEC_ENG,
    CMU_STORAGE_MOD_SHANHAI,
    CMU_STORAGE_MOD_CRC,
    CMU_STORAGE_MOD_CHS,
    CMU_STORAGE_MOD_SPI_SLAVE,

    CMU_STORAGE_MOD_QTY,
    CMU_STORAGE_MOD_ALL = CMU_STORAGE_MOD_QTY,
};

enum CMU_CRCCHS_MOD_T {
    CMU_CRCCHS_MOD_CRC = 0,
    CMU_CRCCHS_MOD_CHS,
    CMU_CRCCHS_MOD_QTY,
};

enum CMU_USB_CLK_SRC_T {
    CMU_USB_CLK_SRC_OSC_24M_X2      = 0,
    CMU_USB_CLK_SRC_PLL             = 1,
};

enum CMU_I2S_MCLK_SEL_T {
    CMU_I2S_MCLK_SEL_MCU            = 0,
    CMU_I2S_MCLK_SEL_SENS           = 1,
    CMU_I2S_MCLK_SEL_CODEC          = 2,
};

enum CMU_DMA_REQ_T {
    CMU_DMA_REQ_CODEC_RX            = 0,
    CMU_DMA_REQ_CODEC_TX            = 1,
    CMU_DMA_REQ_I2S0_RX             = 2,
    CMU_DMA_REQ_I2S0_TX             = 3,
    CMU_DMA_REQ_FIR_RX              = 4,
    CMU_DMA_REQ_FIR_TX              = 5,
    CMU_DMA_REQ_SPDIF0_RX           = 6,
    CMU_DMA_REQ_SPDIF0_TX           = 7,
    CMU_DMA_REQ_CODEC_MC            = 8,
    CMU_DMA_REQ_CODEC_TX2           = 9,
    CMU_DMA_REQ_DSD_RX              = 10,
    CMU_DMA_REQ_DSD_TX              = 11,
    CMU_DMA_REQ_FLS0                = 12,
    CMU_DMA_REQ_SDMMC0              = 13,
    CMU_DMA_REQ_I2C0_RX             = 14,
    CMU_DMA_REQ_I2C0_TX             = 15,
    CMU_DMA_REQ_SPILCD0_RX          = 16,
    CMU_DMA_REQ_SPILCD0_TX          = 17,
    CMU_DMA_REQ_UART0_RX            = 18,
    CMU_DMA_REQ_UART0_TX            = 19,
    CMU_DMA_REQ_UART1_RX            = 20,
    CMU_DMA_REQ_UART1_TX            = 21,
    CMU_DMA_REQ_SPI_ITN_RX          = 22,
    CMU_DMA_REQ_SPI_ITN_TX          = 23,
    CMU_DMA_REQ_I2S1_RX             = 24,
    CMU_DMA_REQ_I2S1_TX             = 25,
    CMU_DMA_REQ_I2C1_RX             = 26,
    CMU_DMA_REQ_I2C1_TX             = 27,
    CMU_DMA_REQ_SPILCD1_RX          = 28,
    CMU_DMA_REQ_SPILCD1_TX          = 29,
    CMU_DMA_REQ_BTH_PCM_RX          = 30,
    CMU_DMA_REQ_BTH_PCM_TX          = 31,
    CMU_DMA_REQ_CODEC_TX3           = 32,
    CMU_DMA_REQ_CODEC_RX2           = 33,
    CMU_DMA_REQ_PCM_RX              = 34,
    CMU_DMA_REQ_PCM_TX              = 35,
    CMU_DMA_REQ_I2C2_RX             = 36,
    CMU_DMA_REQ_I2C2_TX             = 37,
    CMU_DMA_REQ_I2C3_RX             = 38,
    CMU_DMA_REQ_I2C3_TX             = 39,
    CMU_DMA_REQ_I2C4_RX             = 40,
    CMU_DMA_REQ_I2C4_TX             = 41,
    CMU_DMA_REQ_UART2_RX            = 42,
    CMU_DMA_REQ_UART2_TX            = 43,
    CMU_DMA_REQ_FLS1                = 44,
    CMU_DMA_REQ_CODEC_RX3           = 45,
    CMU_DMA_REQ_JPEG_PIX            = 46,
    CMU_DMA_REQ_JPEG_ECS            = 47,

    CMU_DMA_REQ_QTY,
    CMU_DMA_REQ_NULL                = CMU_DMA_REQ_QTY,
};

static struct CMU_T * POSSIBLY_UNUSED const cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct AONCMU_T * POSSIBLY_UNUSED const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

static struct AONSEC_T * POSSIBLY_UNUSED const aonsec = (struct AONSEC_T *)AON_SEC_CTRL_BASE;

static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static struct BTHCMU_T * const POSSIBLY_UNUSED bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

static struct WIFICMU_T * const POSSIBLY_UNUSED wificmu = (struct WIFICMU_T *)WIFI_CMU_BASE;

#ifdef RC_CLK_ENABLE
BOOT_DATA_LOC
static bool axi_rc_enabled =
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    true;
#else
    false;
#endif

BOOT_DATA_LOC
static bool bth_rc_enabled =
#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
    false;
#else
    true;
#endif

BOOT_BSS_LOC
static enum HAL_CMU_PU_OSC_USER_T pu_osc_user_map;
#endif

__STATIC_FORCEINLINE void aoncmu_reg_update_wait(void)
{
    // Make sure AOCMU (26M clock domain) write opertions finish before return
    aoncmu->CHIP_ID;
}

#if !defined(CHIP_SUBSYS_BTH) || defined(BTH_AS_MAIN_MCU)

#ifdef DCDC_CLOCK_CONTROL
static uint8_t dcdc_user_map;
STATIC_ASSERT(HAL_CMU_DCDC_CLOCK_USER_QTY <= sizeof(dcdc_user_map) * 8, "Too many DCDC clock users");
#endif

#ifndef NO_CMU_INIT
#ifdef LOW_SYS_FREQ
static enum HAL_CMU_AXI_FREQ_T BOOT_BSS_LOC cmu_axi_sys_freq;
#endif
#if !(defined(BTH_AS_MAIN_MCU) || defined(CHIP_SUBSYS_BTH))
//static uint8_t BOOT_BSS_LOC force_axi_sys_div;
#endif
#endif

static bool anc_enabled;

static uint8_t crcchs_mod_map;
STATIC_ASSERT(sizeof(crcchs_mod_map) * 8 >= CMU_CRCCHS_MOD_QTY, "store_mod_map size too small");

static uint16_t store_mod_map;
STATIC_ASSERT(sizeof(store_mod_map) * 8 >= CMU_STORAGE_MOD_QTY, "store_mod_map size too small");

#ifdef BTH_AS_MAIN_MCU
BOOT_BSS_LOC static uint8_t axi_clk_map;
STATIC_ASSERT(sizeof(axi_clk_map) * 8 >= AXI_MOD_USER_QTY, "axi_clk_map size too small");
BOOT_BSS_LOC static uint8_t axi_rst_map;
STATIC_ASSERT(sizeof(axi_rst_map) * 8 >= (AXI_MOD_USER_QTY + 1), "axi_rst_map size too small");
#endif

#ifdef __AUDIO_RESAMPLE__
static bool aud_resample_en = true;
#endif

#if defined(BTH_AS_MAIN_MCU) || !defined(ARM_CMNS)
#ifndef BTH_AS_MAIN_MCU
BOOT_BSS_LOC
#endif
static uint16_t axi_pll_user_map[HAL_CMU_PLL_QTY];
STATIC_ASSERT(HAL_CMU_PLL_USER_QTY <= sizeof(axi_pll_user_map[0]) * 8, "Too many PLL users");
#endif // BTH_AS_MAIN_MCU || !ARM_CMNS

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
static uint32_t axifreq_bundle[(HAL_CMU_AXI_FREQ_USER_QTY + 3) / 4];
static uint8_t * const axifreq_per_user = (uint8_t *)&axifreq_bundle[0];
static enum HAL_CMU_AXI_FREQ_USER_T axi_top_user = HAL_CMU_AXI_FREQ_USER_QTY;
#endif

SRAM_TEXT_LOC
uint32_t dsp_m55_addr_cpu_to_dev(uint32_t addr)
{
    if (addr == 0) {
        return addr;
    }
    if (M55_ITCM_START <= addr && addr < M55_ITCM_END) {
        addr = addr - M55_ITCM_START + SYS_M55C0_ITCM_START;
    } else if (M55_DTCM_START <= addr && addr < M55_DTCM_END) {
        addr = addr - M55_DTCM_START + SYS_M55C0_DTCM_START;
    }
    return addr;
}

SRAM_TEXT_LOC
uint32_t dsp_m55c1_addr_cpu_to_dev(uint32_t addr)
{
    if (addr == 0) {
        return addr;
    }
    if (M55_ITCM_START <= addr && addr < M55_ITCM_END) {
        addr = addr - M55_ITCM_START + SYS_M55C1_ITCM_START;
    } else if (M55_DTCM_START <= addr && addr < M55_DTCM_END) {
        addr = addr - M55_DTCM_START + SYS_M55C1_DTCM_START;
    }
    return addr;
}

SRAM_TEXT_LOC
uint32_t dsp_m55c1_addr_dev_to_cpu(uint32_t addr)
{
    if (addr == 0) {
        return addr;
    }
    if (SYS_M55C1_ITCM_START <= addr && addr < SYS_M55C1_ITCM_END) {
        addr = addr - SYS_M55C1_ITCM_START + M55_ITCM_START;
    } else if (SYS_M55C1_DTCM_START <= addr && addr < SYS_M55C1_DTCM_END) {
        addr = addr - SYS_M55C1_DTCM_START + M55_DTCM_START;
    }
    return addr;
}
#ifndef CHIP_SUBSYS_BTH
uint32_t cp_addr_cpu_to_dev(uint32_t addr) __attribute__((alias("dsp_m55c1_addr_cpu_to_dev")));
uint32_t cp_addr_dev_to_cpu(uint32_t addr) __attribute__((alias("dsp_m55c1_addr_dev_to_cpu")));
#endif

SRAM_TEXT_LOC
uint32_t dsp_hifi4_addr_cpu_to_dev(uint32_t addr)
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

void hal_cmu_audio_resample_enable(void)
{
#ifdef __AUDIO_RESAMPLE__
    aud_resample_en = true;
#endif
}

void hal_cmu_audio_resample_disable(void)
{
#ifdef __AUDIO_RESAMPLE__
    aud_resample_en = false;
#endif
}

int hal_cmu_get_audio_resample_status(void)
{
#ifdef __AUDIO_RESAMPLE__
    return aud_resample_en;
#else
    return false;
#endif
}

void hal_cmu_anc_enable(enum HAL_CMU_ANC_CLK_USER_T user)
{
    anc_enabled = true;
}

void hal_cmu_anc_disable(enum HAL_CMU_ANC_CLK_USER_T user)
{
    anc_enabled = false;
}

int hal_cmu_anc_get_status(enum HAL_CMU_ANC_CLK_USER_T user)
{
    return anc_enabled;
}

static void hal_cmu_storage_domain_enable(enum CMU_STORAGE_MOD_T mod)
{
    uint32_t lock;

    lock = int_lock();
    if (mod > CMU_STORAGE_MOD_QTY) {
        return;
    }

    if (store_mod_map == 0) {
        hal_cmu_clock_enable(HAL_CMU_MOD_X_STORE);
        hal_cmu_reset_clear(HAL_CMU_MOD_X_STORE);
    }
    store_mod_map |= (1 << mod);
    int_unlock(lock);
}

static void hal_cmu_storage_domain_disable(enum CMU_STORAGE_MOD_T mod)
{
    uint32_t lock;

    lock = int_lock();
    if (mod > CMU_STORAGE_MOD_QTY) {
        return;
    }

    if (store_mod_map == (1 << mod)) {
        hal_cmu_reset_set(HAL_CMU_MOD_X_STORE);
        hal_cmu_clock_disable(HAL_CMU_MOD_X_STORE);
    }
    store_mod_map &= ~(1 << mod);
    int_unlock(lock);
}

static void hal_cmu_crcchs_enable(enum CMU_CRCCHS_MOD_T mod)
{
    uint32_t lock;

    if (mod > CMU_CRCCHS_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (crcchs_mod_map == 0) {
        hal_cmu_clock_enable(HAL_CMU_MOD_X_CRCCHS);
        hal_cmu_reset_clear(HAL_CMU_MOD_X_CRCCHS);

        hal_cmu_clock_enable(HAL_CMU_MOD_X_CRC);
        hal_cmu_reset_clear(HAL_CMU_MOD_X_CRC);
    }
    crcchs_mod_map |= (1 << mod);
    int_unlock(lock);
}

static void hal_cmu_crcchs_disable(enum CMU_CRCCHS_MOD_T mod)
{
    uint32_t lock;

    if (mod > CMU_CRCCHS_MOD_QTY) {
        return;
    }

    lock = int_lock();
    if (crcchs_mod_map == (1 << mod)) {
        hal_cmu_reset_set(HAL_CMU_MOD_X_CRCCHS);
        hal_cmu_clock_disable(HAL_CMU_MOD_X_CRCCHS);

        hal_cmu_reset_set(HAL_CMU_MOD_X_CRC);
        hal_cmu_clock_disable(HAL_CMU_MOD_X_CRC);
    }
    crcchs_mod_map &= ~(1 << mod);
    int_unlock(lock);
}

void hal_cmu_crc_clock_enable(void)
{
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_CRC);
    hal_cmu_crcchs_enable(CMU_CRCCHS_MOD_CRC);
}

void hal_cmu_crc_clock_disable(void)
{
    hal_cmu_crcchs_disable(CMU_CRCCHS_MOD_CRC);
    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_CRC);
}

void hal_cmu_checksum_clock_enable(void)
{
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_CHS);
    hal_cmu_crcchs_enable(CMU_CRCCHS_MOD_CHS);

    hal_cmu_clock_enable(HAL_CMU_MOD_X_CHS);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_CHS);
}

void hal_cmu_checksum_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_X_CHS);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_CHS);

    hal_cmu_crcchs_disable(CMU_CRCCHS_MOD_CRC);
    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_CRC);
}

void hal_cmu_shanhai_clock_enable(void)
{
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_SHANHAI);

    hal_cmu_clock_enable(HAL_CMU_MOD_X_SH);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_SH);
}

void hal_cmu_shanhai_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_X_SH);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_SH);

    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_SHANHAI);
}

#ifdef CHIP_HAS_USB
void hal_cmu_usb_set_device_mode(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->SYS_DIV |= CMU_USB_ID;
    int_unlock(lock);
}

void hal_cmu_usb_set_host_mode(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->SYS_DIV &= ~CMU_USB_ID;
    int_unlock(lock);
}

static uint32_t hal_cmu_usb_get_clock_source(void)
{
    uint32_t src;

#ifdef USB_HIGH_SPEED
    src = CMU_USB_CLK_SRC_PLL;
#else
    src = CMU_USB_CLK_SRC_OSC_24M_X2;
#endif

    return src;
}

void hal_cmu_sys_usb_clock_enable(void)
{
    enum HAL_CMU_PLL_T pll;
    uint32_t lock;
    uint32_t src;

    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_USB);

    pll = HAL_CMU_PLL_USB;
    src = hal_cmu_usb_get_clock_source();

    if (src == CMU_USB_CLK_SRC_PLL) {
        hal_cmu_axi_pll_enable(pll, HAL_CMU_PLL_USER_USB);
    }

    lock = int_lock();
    if (src == CMU_USB_CLK_SRC_PLL) {
        cmu->SYS_DIV &= ~CMU_SEL_USB_SRC;
    } else {
        cmu->SYS_DIV |= CMU_SEL_USB_SRC;
    }
    int_unlock(lock);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_USBC);
#ifdef USB_HIGH_SPEED
    hal_cmu_clock_enable(HAL_CMU_MOD_H_USBH);
#endif
    hal_cmu_clock_enable(HAL_CMU_MOD_O_USB32K);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_USB);
    hal_cmu_reset_set(HAL_CMU_MOD_O_USB);
    hal_cmu_reset_set(HAL_CMU_MOD_O_USB32K);
#ifdef USB_HIGH_SPEED
    hal_cmu_reset_set(HAL_CMU_MOD_H_USBH);
#endif
    hal_cmu_reset_set(HAL_CMU_MOD_H_USBC);
    hal_sys_timer_delay(US_TO_TICKS(60));
    hal_cmu_reset_clear(HAL_CMU_MOD_H_USBC);
#ifdef USB_HIGH_SPEED
    hal_cmu_reset_clear(HAL_CMU_MOD_H_USBH);
#endif
    hal_cmu_reset_clear(HAL_CMU_MOD_O_USB32K);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_USB);
}

void hal_cmu_sys_usb_clock_disable(void)
{
    enum HAL_CMU_PLL_T pll;
    uint32_t src;

    pll = HAL_CMU_PLL_USB;
    src = hal_cmu_usb_get_clock_source();

    hal_cmu_reset_set(HAL_CMU_MOD_O_USB);
    hal_cmu_reset_set(HAL_CMU_MOD_O_USB32K);
#ifdef USB_HIGH_SPEED
    hal_cmu_reset_set(HAL_CMU_MOD_H_USBH);
#endif
    hal_cmu_reset_set(HAL_CMU_MOD_H_USBC);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_USB);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_USB32K);
#ifdef USB_HIGH_SPEED
    hal_cmu_clock_disable(HAL_CMU_MOD_H_USBH);
#endif
    hal_cmu_clock_disable(HAL_CMU_MOD_H_USBC);

    if (src == CMU_USB_CLK_SRC_PLL) {
        hal_cmu_axi_pll_disable(pll, HAL_CMU_PLL_USER_USB);
    }

    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_USB);
}

#ifndef CHIP_SUBSYS_BTH
void hal_cmu_usb_clock_enable(void) __attribute__((alias("hal_cmu_sys_usb_clock_enable")));
void hal_cmu_usb_clock_disable(void) __attribute__((alias("hal_cmu_sys_usb_clock_disable")));
#endif
#endif

#define SYS_PERIPH_SET_DIV_FUNC(f, F, r) \
int hal_cmu_sys_ ##f## _set_div(uint32_t div) \
{ \
    uint32_t lock; \
    int ret = 0; \
    lock = int_lock(); \
    if (div < 2 || div > ((CMU_CFG_DIV_ ##F## _MASK >> CMU_CFG_DIV_ ##F## _SHIFT) + 2)) { \
        cmu->r &= ~(CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F | CMU_SEL_PLL_ ##F | CMU_EN_PLL_ ##F); \
        ret = 1; \
    } else { \
        div -= 2; \
        cmu->r = (cmu->r & ~(CMU_CFG_DIV_ ##F## _MASK)) | CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F | \
            CMU_SEL_PLL_ ##F | CMU_CFG_DIV_ ##F(div); \
        cmu->r |= CMU_EN_PLL_ ##F; \
    } \
    int_unlock(lock); \
    return ret; \
}

SYS_PERIPH_SET_DIV_FUNC(uart0, UART0, UART_CLK);
SYS_PERIPH_SET_DIV_FUNC(uart1, UART1, UART_CLK);
SYS_PERIPH_SET_DIV_FUNC(uart2, UART2, UART_CLK);
SYS_PERIPH_SET_DIV_FUNC(spi, SPI0, SYS_DIV);
SYS_PERIPH_SET_DIV_FUNC(slcd, SPI1, SYS_DIV);
SYS_PERIPH_SET_DIV_FUNC(sdmmc0, SDMMC, PERIPH_CLK);
SYS_PERIPH_SET_DIV_FUNC(i2c, I2C, I2C_CLK);
SYS_PERIPH_SET_DIV_FUNC(i3c, I3C, I3C_CLK);

#if !defined(CHIP_SUBSYS_BTH)
int hal_cmu_uart0_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_uart0_set_div")));
int hal_cmu_uart1_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_uart1_set_div")));
int hal_cmu_uart2_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_uart2_set_div")));
int hal_cmu_spi_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_spi_set_div")));
int hal_cmu_slcd_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_slcd_set_div")));
int hal_cmu_sdmmc0_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_sdmmc0_set_div")));
int hal_cmu_i2c_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_i2c_set_div")));
int hal_cmu_i3c_set_div(uint32_t div) __attribute__((alias("hal_cmu_sys_i3c_set_div")));
#endif

#define SYS_PERIPH_SET_FREQ_FUNC(f, F, r) \
int hal_cmu_sys_ ##f## _set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) \
{ \
    uint32_t lock; \
    int ret = 0; \
    lock = int_lock(); \
    if (freq == HAL_CMU_PERIPH_FREQ_26M) { \
        cmu->r &= ~(CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F | CMU_SEL_PLL_ ##F | CMU_EN_PLL_ ##F); \
    } else if (freq == HAL_CMU_PERIPH_FREQ_52M) { \
        cmu->r = (cmu->r & ~(CMU_SEL_OSCX4_ ##F | CMU_SEL_PLL_ ##F | CMU_EN_PLL_ ##F)) | CMU_SEL_OSCX2_ ##F; \
    } else if (freq == HAL_CMU_PERIPH_FREQ_104M) { \
        cmu->r = (cmu->r & ~(CMU_SEL_PLL_ ##F | CMU_EN_PLL_ ##F)) | CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F; \
    } else { \
        ret = 1; \
    } \
    int_unlock(lock); \
    return ret; \
}

SYS_PERIPH_SET_FREQ_FUNC(uart0, UART0, UART_CLK);
SYS_PERIPH_SET_FREQ_FUNC(uart1, UART1, UART_CLK);
SYS_PERIPH_SET_FREQ_FUNC(uart2, UART2, UART_CLK);
SYS_PERIPH_SET_FREQ_FUNC(spi, SPI0, SYS_DIV);
SYS_PERIPH_SET_FREQ_FUNC(slcd, SPI1, SYS_DIV);
SYS_PERIPH_SET_FREQ_FUNC(sdmmc0, SDMMC, PERIPH_CLK);
SYS_PERIPH_SET_FREQ_FUNC(emmc, EMMC, PERIPH_CLK);
SYS_PERIPH_SET_FREQ_FUNC(i2c, I2C, I2C_CLK);
SYS_PERIPH_SET_FREQ_FUNC(i3c, I3C, I3C_CLK);

#if !defined(CHIP_SUBSYS_BTH)
int hal_cmu_uart0_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_uart0_set_freq")));
int hal_cmu_uart1_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_uart1_set_freq")));
int hal_cmu_uart2_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_uart2_set_freq")));
int hal_cmu_spi_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_spi_set_freq")));
int hal_cmu_slcd_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_slcd_set_freq")));
int hal_cmu_sdmmc0_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_sdmmc0_set_freq")));
int hal_cmu_emmc_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_emmc_set_freq")));
int hal_cmu_i2c_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_i2c_set_freq")));
int hal_cmu_i3c_set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) __attribute__((alias("hal_cmu_sys_i3c_set_freq")));
#endif

int hal_cmu_sys_pwm_set_freq(enum HAL_PWM_ID_T id, uint32_t freq)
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
        if ((div & (CMU_CFG_DIV_PWM0_MASK >> CMU_CFG_DIV_PWM0_SHIFT)) != div) {
            return 1;
        }
    }

    lock = int_lock();
    if (id == HAL_PWM_ID_0) {
        cmu->PWM01_CLK = (cmu->PWM01_CLK & ~(CMU_CFG_DIV_PWM0_MASK | CMU_SEL_OSC_PWM0 | CMU_EN_OSC_PWM0)) |
            CMU_CFG_DIV_PWM0(div) | (clk_32k ? 0 : (CMU_SEL_OSC_PWM0 | CMU_EN_OSC_PWM0));
    } else if (id == HAL_PWM_ID_1) {
        cmu->PWM01_CLK = (cmu->PWM01_CLK & ~(CMU_CFG_DIV_PWM1_MASK | CMU_SEL_OSC_PWM1 | CMU_EN_OSC_PWM1)) |
            CMU_CFG_DIV_PWM1(div) | (clk_32k ? 0 : (CMU_SEL_OSC_PWM1 | CMU_EN_OSC_PWM1));
    } else if (id == HAL_PWM_ID_2) {
        cmu->PWM23_CLK = (cmu->PWM23_CLK & ~(CMU_CFG_DIV_PWM2_MASK | CMU_SEL_OSC_PWM2 | CMU_EN_OSC_PWM2)) |
            CMU_CFG_DIV_PWM2(div) | (clk_32k ? 0 : (CMU_SEL_OSC_PWM2 | CMU_EN_OSC_PWM2));
    } else {
        cmu->PWM23_CLK = (cmu->PWM23_CLK & ~(CMU_CFG_DIV_PWM3_MASK | CMU_SEL_OSC_PWM3 | CMU_EN_OSC_PWM3)) |
            CMU_CFG_DIV_PWM3(div) | (clk_32k ? 0 : (CMU_SEL_OSC_PWM3 | CMU_EN_OSC_PWM3));
    }
    int_unlock(lock);
    return 0;
}
#ifndef CHIP_SUBSYS_BTH
int hal_cmu_pwm_set_freq(enum HAL_PWM_ID_T id, uint32_t freq) __attribute__((alias("hal_cmu_sys_pwm_set_freq")));
#endif

int hal_cmu_emmc_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t lock;
    uint32_t sel;

    if (pll == HAL_CMU_PLL_BB) {
        sel = 0;
    } else if (pll == HAL_CMU_PLL_USB) {
        sel = 1;
    } else if (pll == HAL_CMU_PLL_SYS) {
        sel = 4;
    } else {
        // OSCX4
        sel = 6;
    }

    lock = int_lock();
    cmu->PERIPH_CLK = SET_BITFIELD(cmu->PERIPH_CLK, CMU_SRC_PLL_EMMC, sel);
    int_unlock(lock);

    return 0;
}

static void hal_cmu_sys_emmc_select_clock(uint32_t freq)
{
    uint32_t lock;
    uint32_t div = 1;
    uint32_t mask;
    uint32_t val;
    uint32_t pll_src_freq = 52000000;
#ifdef OSC_26M_X4_AUD2BB
    pll_src_freq = 104000000;
#endif

    if (freq <= 26000000) {
        hal_cmu_emmc_set_freq(HAL_CMU_PERIPH_FREQ_26M);
    } else if (freq <= 52000000) {
        hal_cmu_emmc_set_freq(HAL_CMU_PERIPH_FREQ_52M);
#ifdef OSC_26M_X4_AUD2BB
    } else if (freq <= 104000000) {
        hal_cmu_emmc_select_pll(HAL_CMU_PLL_QTY);
        mask = CMU_RSTN_DIV_EMMC;
        val = CMU_SEL_PLL_EMMC | CMU_EN_PLL_EMMC | CMU_BYPASS_DIV_EMMC;
        lock = int_lock();
        cmu->PERIPH_CLK = (cmu->PERIPH_CLK & ~mask) | val;
        int_unlock(lock);
#endif
    } else {
        hal_cmu_emmc_select_pll(EMMC_PLL_SEL);
    }

    if (freq <= pll_src_freq) {
        hal_cmu_axi_pll_disable(EMMC_PLL_SEL, HAL_CMU_PLL_USER_EMMC);
    } else {
#ifdef AUD_PLL_DOUBLE
        if (freq <= 208000000) {
            div = 2;
        } else if (freq <= 104000000) {
            div = 4;
        }
#else
        if (freq <= 104000000) {
            div = 2;
        }
#endif
        hal_cmu_axi_pll_enable(EMMC_PLL_SEL, HAL_CMU_PLL_USER_EMMC);
        mask = CMU_CFG_DIV_EMMC_MASK | CMU_RSTN_DIV_EMMC | CMU_BYPASS_DIV_EMMC;
        val = CMU_SEL_PLL_EMMC | CMU_EN_PLL_EMMC;
        if (div <= 1) {
            val |= CMU_BYPASS_DIV_EMMC;
        } else {
            val |= CMU_RSTN_DIV_EMMC | CMU_CFG_DIV_EMMC(div - 2);
        }
        lock = int_lock();
        cmu->PERIPH_CLK = (cmu->PERIPH_CLK & ~mask) | val;
        int_unlock(lock);
    }
}

void hal_cmu_sys_emmc_clock_enable(uint32_t freq)
{
    hal_psc_emmc_enable();
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_EMMC);

    hal_cmu_sys_emmc_select_clock(freq);

    hal_cmu_clock_set_mode(HAL_CMU_MOD_O_EMMC, HAL_CMU_CLK_MANUAL);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_EMMC);
    hal_cmu_clock_enable(HAL_CMU_MOD_X_EMMC);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_EMMC);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_EMMC);
}

void hal_cmu_sys_emmc_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_X_EMMC);
    hal_cmu_reset_set(HAL_CMU_MOD_O_EMMC);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_EMMC);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_EMMC);

    hal_cmu_sys_emmc_select_clock(0);

    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_EMMC);
    hal_psc_emmc_disable();
}

#ifndef CHIP_SUBSYS_BTH
void hal_cmu_emmc_clock_enable(uint32_t freq) __attribute__((alias("hal_cmu_sys_emmc_clock_enable")));
void hal_cmu_emmc_clock_disable(void) __attribute__((alias("hal_cmu_sys_emmc_clock_disable")));
#endif

void hal_cmu_emmc_clock_continue(void)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_O_EMMC);
}

void hal_cmu_emmc_clock_pause(void)
{
    hal_cmu_clock_disable(HAL_CMU_MOD_O_EMMC);
}

void hal_cmu_emmc_clock_switch(uint32_t freq)
{
    enum HAL_CMU_CLK_STATUS_T st;

    st = hal_cmu_clock_get_status(HAL_CMU_MOD_O_EMMC);
    if (st == HAL_CMU_CLK_ENABLED) {
        hal_cmu_clock_disable(HAL_CMU_MOD_O_EMMC);
    }
    hal_cmu_sys_emmc_select_clock(freq);
    if (st == HAL_CMU_CLK_ENABLED) {
        hal_cmu_clock_enable(HAL_CMU_MOD_O_EMMC);
    }
}

void hal_cmu_emmc_phy_open(void)
{
    aoncmu->EMMC_CFG = AON_CMU_CFG_EMMC_LDO_PU_DR | AON_CMU_CFG_EMMC_PHY_EN | AON_CMU_CFG_EMMC_PHY_EN_DR | \
                       AON_CMU_CFG_EMMC_PU | AON_CMU_CFG_EMMC_PU_DR | AON_CMU_CFG_EMMC_PU1P8 | AON_CMU_CFG_EMMC_PU1P8_DR | \
                       AON_CMU_CFG_EMMC_CORE_PU | AON_CMU_CFG_EMMC_CORE_PU_DR | AON_CMU_CFG_EMMC_CK_EN_DR;
}

void hal_cmu_emmc_phy_close(void)
{
    aoncmu->EMMC_CFG = 0;
}

void hal_cmu_emmc_phy_start(int on)
{
    if (on) {
        aoncmu->EMMC_CFG |= AON_CMU_CFG_EMMC_PHY_EN;
    } else {
        aoncmu->EMMC_CFG &= ~AON_CMU_CFG_EMMC_PHY_EN;
    }
}

void hal_cmu_emmc_phy_sleep(void)
{
    //The 1p8 power used for internal pull-up does not turn off
    aoncmu->EMMC_CFG &= ~(AON_CMU_CFG_EMMC_PHY_EN | AON_CMU_CFG_EMMC_PU | AON_CMU_CFG_EMMC_CORE_PU);
}

void hal_cmu_emmc_phy_wakeup(void)
{
    aoncmu->EMMC_CFG |= AON_CMU_CFG_EMMC_PHY_EN | AON_CMU_CFG_EMMC_PU | AON_CMU_CFG_EMMC_CORE_PU;
}

void hal_cmu_sys_sdmmc0_clock_enable(void)
{
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_SDIO);

    hal_cmu_clock_enable(HAL_CMU_MOD_O_SDMMC);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_SDMMC);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_SDMMC);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_SDMMC);
}

void hal_cmu_sys_sdmmc0_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_SDMMC);
    hal_cmu_reset_set(HAL_CMU_MOD_O_SDMMC);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_SDMMC);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_SDMMC);

    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_SDIO);
}

#ifndef CHIP_SUBSYS_BTH
void hal_cmu_sdmmc0_clock_enable(void) __attribute__((alias("hal_cmu_sys_sdmmc0_clock_enable")));
void hal_cmu_sdmmc0_clock_disable(void) __attribute__((alias("hal_cmu_sys_sdmmc0_clock_disable")));
#endif

void hal_cmu_sys_i3c0_clock_enable(void)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_O_I3C0);
    hal_cmu_clock_enable(HAL_CMU_MOD_H_I3C0);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_I3C0);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_I3C0);
}

void hal_cmu_sys_i3c0_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_I3C0);
    hal_cmu_reset_set(HAL_CMU_MOD_O_I3C0);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_I3C0);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_I3C0);
}

#ifndef CHIP_SUBSYS_BTH
void hal_cmu_i3c0_clock_enable(void) __attribute__((alias("hal_cmu_sys_i3c0_clock_enable")));
void hal_cmu_i3c0_clock_disable(void) __attribute__((alias("hal_cmu_sys_i3c0_clock_disable")));
#endif

void hal_cmu_sec_eng_clock_enable(void)
{
    hal_cmu_storage_domain_enable(CMU_STORAGE_MOD_SEC_ENG);

    hal_cmu_clock_enable(HAL_CMU_MOD_H_SEC_ENG);
    hal_cmu_clock_enable(HAL_CMU_MOD_P_SEC_ENG);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_SEC_ENG);
    hal_cmu_reset_clear(HAL_CMU_MOD_P_SEC_ENG);
}

void hal_cmu_sec_eng_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_SEC_ENG);
    hal_cmu_reset_set(HAL_CMU_MOD_P_SEC_ENG);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_SEC_ENG);
    hal_cmu_clock_disable(HAL_CMU_MOD_P_SEC_ENG);

    hal_cmu_storage_domain_disable(CMU_STORAGE_MOD_SEC_ENG);
}

void hal_cmu_codec_dma_ack_select(enum HAL_CMU_CODEC_DMA_ACK_T ack, bool sys_dma)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t shift;
    uint32_t val;
    uint32_t sel;

    mask = HAL_CMU_CODEC_DMA_ACK_ALL;
    shift = get_lsb_pos(AON_CMU_SEL_CODEC_DMA_RX_ACK);

    lock = int_lock();
    val = aoncmu->TIMER_RC_AON;
    sel = (val & (mask << shift));
    if (sys_dma) {
        sel |= (ack << shift);
    } else {
        sel &= ~(ack << shift);
    }
    val = (val & ~(mask << shift)) | sel;
    aoncmu->TIMER_RC_AON = val;
    int_unlock(lock);
}

void hal_cmu_codec_clock_enable(void)
{
    uint32_t clk;
    uint32_t lock;
    bool sys_dma_sel = true;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#if defined(BTH_USE_SYS_PERIPH)
    // Enable codec xclk
    cmu->XCLK_ENABLE = SYS_XCLK_CODEC;
    cmu->XRESET_CLR = SYS_XRST_CODEC;
#endif
    lock = int_lock();
    // Codec select bth clock
    aoncmu->TIMER_RC_AON |= AON_CMU_SEL_CODEC_HCLK_SENS_AON;
    int_unlock(lock);

#ifdef BTH_CODEC_REQ_SYS_DMA
    // SYS DMA handle codec REQ/ACK
    sys_dma_sel = true;
#else
    // BTH DMA handle codec REQ/ACK
    sys_dma_sel = false;
#endif /* BTH_CODEC_REQ_SYS_DMA */

#else /* !defined(BTH_AS_MAIN_MCU) */
    lock = int_lock();
    aoncmu->TIMER_RC_AON &= ~AON_CMU_SEL_CODEC_HCLK_SENS_AON;
    int_unlock(lock);

    // SYS DMA handle codec REQ/ACK
    sys_dma_sel = true;
#endif

    hal_cmu_codec_dma_ack_select(HAL_CMU_CODEC_DMA_ACK_ALL, sys_dma_sel);

    clk = AON_CMU_EN_CLK_OSC_CODEC_ENABLE | AON_CMU_EN_CLK_OSCX2_CODEC_ENABLE;
#if defined(__AUDIO_RESAMPLE__) && defined(ANA_26M_X4_ENABLE)
    if (hal_cmu_get_audio_resample_status()) {
        clk |= AON_CMU_EN_CLK_OSCX4_CODEC_ENABLE;
    }
    else
#endif
    {
        clk |= AON_CMU_EN_CLK_PLL_CODEC_ENABLE;
    }
    aoncmu->TOP_CLK1_ENABLE = clk;

    hal_cmu_clock_enable(HAL_CMU_MOD_H_CODEC);
}

void hal_cmu_codec_clock_disable(void)
{
    uint32_t clk;

    hal_cmu_clock_disable(HAL_CMU_MOD_H_CODEC);

    clk = AON_CMU_EN_CLK_OSC_CODEC_DISABLE | AON_CMU_EN_CLK_OSCX2_CODEC_DISABLE;
#if defined(__AUDIO_RESAMPLE__) && defined(ANA_26M_X4_ENABLE)
    if (hal_cmu_get_audio_resample_status()) {
        clk |= AON_CMU_EN_CLK_OSCX4_CODEC_DISABLE;
    }
    else
#endif
    {
        clk |= AON_CMU_EN_CLK_PLL_CODEC_DISABLE;
    }
    aoncmu->TOP_CLK1_DISABLE = clk;

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
#if defined(BTH_USE_SYS_PERIPH)
    // Disable codec xclk
    cmu->XRESET_SET = SYS_XRST_CODEC;
    cmu->XCLK_DISABLE = SYS_XCLK_CODEC;
#endif
#endif
}

void hal_cmu_codec_reset_set(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_H_CODEC);
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_CODEC_SET;
}

void hal_cmu_codec_reset_clear(void)
{
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_CODEC_CLR;
    hal_cmu_reset_clear(HAL_CMU_MOD_H_CODEC);
    aoncmu_reg_update_wait();
}

int BOOT_TEXT_FLASH_LOC hal_cmu_axi_audio_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t lock;
    uint8_t sel;

    if (pll == HAL_CMU_PLL_SYS) {
        sel = 0;
    } else if (pll == HAL_CMU_PLL_BB) {
        sel = 2;
    } else if (pll == HAL_CMU_PLL_USB) {
        sel = 3;
    } else {
        return 1;
    }

    lock = int_lock();
    // Default codec pll is sys pll (NOTE: Codec cannot use usb pll)
    if (pll == HAL_CMU_PLL_BB) {
        aoncmu->AON_CLK &= ~AON_CMU_SEL_PLLSYS_CODEC;
    }
    cmu->I2S0_CLK = SET_BITFIELD(cmu->I2S0_CLK, CMU_SEL_PLL_AUD, sel);
    int_unlock(lock);

    return 0;
}

enum HAL_CMU_PLL_T hal_cmu_get_audio_pll(void)
{
    return AUDIO_PLL_SEL;
}

void hal_cmu_jtag_enable(void)
{
    uint32_t lock;

    lock = int_lock();
    aonsec->SEC_BOOT_ACC = (aonsec->SEC_BOOT_ACC &
        ~(AON_SEC_SECURE_BOOT_JTAG | AON_SEC_SECURE_BOOT_I2C | AON_SEC_SECURE_BOOT_SPISLV)) |
        AON_SEC_SECURE_BOOT_I2C_DR;
    int_unlock(lock);
}

void hal_cmu_jtag_disable(void)
{
    uint32_t lock;

    lock = int_lock();
    aonsec->SEC_BOOT_ACC |= (AON_SEC_SECURE_BOOT_JTAG | AON_SEC_SECURE_BOOT_I2C | AON_SEC_SECURE_BOOT_SPISLV | AON_SEC_SECURE_BOOT_I2C_DR);
    int_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_m55_itcm_cfg(int enable)
{
    uint32_t val0;
    uint32_t mask0;
    POSSIBLY_UNUSED uint32_t i;
    POSSIBLY_UNUSED uint32_t start, end;
    POSSIBLY_UNUSED enum SYS_TCM_CFG_TYPE_T type;

    val0 = 0;
    mask0 = 0;

#if (SYS_M55C0_ITCM_SIZE > 0)
    start = (SYS_M55C0_ITCM_BASE - SYS_M55C0_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_M55C0_ITCM_BASE + SYS_M55C0_ITCM_SIZE - SYS_M55C0_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_M55C0_ITCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val0 |= AON_CMU_SYS_RAM_BLK0_SEL(type) << (3 * i);
        mask0 |= AON_CMU_SYS_RAM_BLK0_SEL_MASK << (3 * i);
    }
#endif

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->SYS_RAM_SEL0 = (aoncmu->SYS_RAM_SEL0 & ~mask0) | val0;
    //TZ_aon_reg_secure_clear(lock);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_m55_dtcm_cfg(int enable)
{
    uint32_t val0, val1, val2, val3;
    uint32_t mask0, mask1, mask2, mask3;
    POSSIBLY_UNUSED uint32_t i;
    POSSIBLY_UNUSED uint32_t start, end;
    POSSIBLY_UNUSED enum SYS_TCM_CFG_TYPE_T type;

    val0 = val1 = val2 = val3 = 0;
    mask0 = mask1 = mask2 = mask3 = 0;

#if (SYS_M55C0_DTCM_SIZE > 0)
    start = (SYS_M55C0_DTCM_BASE - SYS_M55C0_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE - SYS_M55C0_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_M55C0_DTCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val3 |= AON_CMU_SYS_RAM_BLK24_SEL(type) << (3 * (7 - i));
        mask3 |= AON_CMU_SYS_RAM_BLK24_SEL_MASK << (3 * (7 - i));
    }
    for (; i < 16 && i < end; i++) {
        val2 |= AON_CMU_SYS_RAM_BLK16_SEL(type) << (3 * (15 - i));
        mask2 |= AON_CMU_SYS_RAM_BLK16_SEL_MASK << (3 * (15 - i));
    }
    for (; i < 24 && i < end; i++) {
        val1 |= AON_CMU_SYS_RAM_BLK8_SEL(type) << (3 * (23 - i));
        mask1 |= AON_CMU_SYS_RAM_BLK8_SEL_MASK << (3 * (23 - i));
    }
    for (; i < 32 && i < end; i++) {
        val0 |= AON_CMU_SYS_RAM_BLK0_SEL(type) << (3 * (31 - i));
        mask0 |= AON_CMU_SYS_RAM_BLK0_SEL_MASK << (3 * (31 - i));
    }
#endif

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->SYS_RAM_SEL0 = (aoncmu->SYS_RAM_SEL0 & ~mask0) | val0;
    aoncmu->SYS_RAM_SEL1 = (aoncmu->SYS_RAM_SEL1 & ~mask1) | val1;
    aoncmu->SYS_RAM_SEL2 = (aoncmu->SYS_RAM_SEL2 & ~mask2) | val2;
    aoncmu->SYS_RAM_SEL3 = (aoncmu->SYS_RAM_SEL3 & ~mask3) | val3;
    //TZ_aon_reg_secure_clear(lock);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_m55c1_tcm_cfg(int enable)
{
    uint32_t val0, val1, val2, val3;
    uint32_t mask0, mask1, mask2, mask3;
    POSSIBLY_UNUSED uint32_t i;
    POSSIBLY_UNUSED uint32_t start, end;
    POSSIBLY_UNUSED enum SYS_TCM_CFG_TYPE_T type;

    val0 = val1 = val2 = val3 = 0;
    mask0 = mask1 = mask2 = mask3 = 0;

#if (SYS_M55C1_ITCM_SIZE > 0)
    start = (SYS_M55C1_ITCM_BASE - SYS_M55C1_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE - SYS_M55C1_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_M55C1_ITCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val3 |= AON_CMU_SYS_RAM_BLK24_SEL(type) << (3 * i);
        mask3 |= AON_CMU_SYS_RAM_BLK24_SEL_MASK << (3 * i);
    }
#endif

#if (SYS_M55C1_DTCM_SIZE > 0)
    start = (SYS_M55C1_DTCM_BASE - SYS_M55C1_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE - SYS_M55C1_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_M55C1_DTCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val3 |= AON_CMU_SYS_RAM_BLK24_SEL(type) << (3 * (7 - i));
        mask3 |= AON_CMU_SYS_RAM_BLK24_SEL_MASK << (3 * (7 - i));
    }
    for (; i < 16 && i < end; i++) {
        val2 |= AON_CMU_SYS_RAM_BLK16_SEL(type) << (3 * (15 - i));
        mask2 |= AON_CMU_SYS_RAM_BLK16_SEL_MASK << (3 * (15 - i));
    }
    for (; i < 24 && i < end; i++) {
        val1 |= AON_CMU_SYS_RAM_BLK8_SEL(type) << (3 * (23 - i));
        mask1 |= AON_CMU_SYS_RAM_BLK8_SEL_MASK << (3 * (23 - i));
    }
    for (; i < 32 && i < end; i++) {
        val0 |= AON_CMU_SYS_RAM_BLK0_SEL(type) << (3 * (31 - i));
        mask0 |= AON_CMU_SYS_RAM_BLK0_SEL_MASK << (3 * (31 - i));
    }
#endif

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->SYS_RAM_SEL0 = (aoncmu->SYS_RAM_SEL0 & ~mask0) | val0;
    aoncmu->SYS_RAM_SEL1 = (aoncmu->SYS_RAM_SEL1 & ~mask1) | val1;
    aoncmu->SYS_RAM_SEL2 = (aoncmu->SYS_RAM_SEL2 & ~mask2) | val2;
    aoncmu->SYS_RAM_SEL3 = (aoncmu->SYS_RAM_SEL3 & ~mask3) | val3;
    //TZ_aon_reg_secure_clear(lock);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_dsp_tcm_cfg(int enable)
{
    uint32_t val3, val4;
    uint32_t mask3, mask4;
    POSSIBLY_UNUSED uint32_t i;
    POSSIBLY_UNUSED uint32_t start, end;
    POSSIBLY_UNUSED enum SYS_TCM_CFG_TYPE_T type;

    val3 = val4 = 0;
    mask3 = mask4 = 0;

#if (SYS_HIFI4C0_ITCM_SIZE > 0)
    start = (SYS_HIFI4C0_ITCM_BASE - SYS_HIFI4C0_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_HIFI4C0_ITCM_BASE + SYS_HIFI4C0_ITCM_SIZE - SYS_HIFI4C0_MIN_ITCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_HIFI4C0_ITCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val4 |= AON_CMU_SYS_RAM_BLK32_SEL(type) << (3 * i);
        mask4 |= AON_CMU_SYS_RAM_BLK32_SEL_MASK << (3 * i);
    }
#endif

#if (SYS_HIFI4C0_DTCM_SIZE > 0)
    start = (SYS_HIFI4C0_DTCM_BASE - SYS_HIFI4C0_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    end = (SYS_HIFI4C0_DTCM_BASE + SYS_HIFI4C0_DTCM_SIZE - SYS_HIFI4C0_MIN_DTCM_BASE) / SHR_RAM_BLK_SIZE;
    if (enable) {
        type = SYS_TCM_CFG_HIFI4C0_DTCM;
    } else {
        type = SYS_TCM_CFG_AXI_RAM;
    }
    for (i = start; i < 8 && i < end; i++) {
        val4 |= AON_CMU_SYS_RAM_BLK32_SEL(type) << (3 * (7 - i));
        mask4 |= AON_CMU_SYS_RAM_BLK32_SEL_MASK << (3 * (7 - i));
    }
    for (; i < 16 && i < end; i++) {
        val3 |= AON_CMU_SYS_RAM_BLK24_SEL(type) << (3 * (15 - i));
        mask3 |= AON_CMU_SYS_RAM_BLK24_SEL_MASK << (3 * (15 - i));
    }
#endif

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->SYS_RAM_SEL3 = (aoncmu->SYS_RAM_SEL3 & ~mask3) | val3;
    aoncmu->SYS_RAM_SEL4 = (aoncmu->SYS_RAM_SEL4 & ~mask4) | val4;
    //TZ_aon_reg_secure_clear(lock);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_ram_cfg(void)
{
#if (SYS_M55C0_AXI_RAM_SIZE > 0) || (SYS_M55C1_AXI_RAM_SIZE > 0) || \
        (SYS_HIFI4C0_AXI_RAM_SIZE > 0)
    BOOT_RODATA_FLASH_LOC static const uint32_t start_list[] = {
        SYS_M55C0_AXI_RAM_BASE, SYS_M55C1_AXI_RAM_BASE, SYS_HIFI4C0_AXI_RAM_BASE,
    };
    BOOT_RODATA_FLASH_LOC static const uint32_t size_list[] = {
        SYS_M55C0_AXI_RAM_SIZE, SYS_M55C1_AXI_RAM_SIZE, SYS_HIFI4C0_AXI_RAM_SIZE,
    };
    uint32_t k;

    // TCM ram cfg
#if (SYS_M55C0_AXI_RAM_BASE < SYS_RAM6_BASE) || (SYS_M55C1_AXI_RAM_BASE < SYS_RAM6_BASE) || \
        (SYS_HIFI4C0_AXI_RAM_BASE < SYS_RAM6_BASE)
    uint32_t val0, val1, val2, val3, val4;
    uint32_t mask0, mask1, mask2, mask3, mask4;
    uint32_t i;
    uint32_t start, end;
    enum SYS_TCM_CFG_TYPE_T type;
    uint32_t sys_end;

    val0 = val1 = val2 = val3 = val4 = 0;
    mask0 = mask1 = mask2 = mask3 = mask4 = 0;
    type = SYS_TCM_CFG_AXI_RAM;

    for (k = 0; k < ARRAY_SIZE(start_list); k++) {
        if (size_list[k] == 0) {
            continue;
        }
        start = (start_list[k] - SYS_MIN_RAM_BASE) / SHR_RAM_BLK_SIZE;
        sys_end = start_list[k] + size_list[k];
        if (sys_end <  SYS_RAM6_BASE) {
            end = (sys_end - SYS_MIN_RAM_BASE) / SHR_RAM_BLK_SIZE;
        } else {
            end = 48;
        }
        for (i = start; i < 8 && i < end; i++) {
            val0 |= AON_CMU_SYS_RAM_BLK0_SEL(type) << (3 * i);
            mask0 |= AON_CMU_SYS_RAM_BLK0_SEL_MASK << (3 * i);
        }
        for (; i < 16 && i < end; i++) {
            val1 |= AON_CMU_SYS_RAM_BLK8_SEL(type) << (3 * (i - 8));
            mask1 |= AON_CMU_SYS_RAM_BLK8_SEL_MASK << (3 * (i - 8));
        }
        for (; i < 24 && i < end; i++) {
            val2 |= AON_CMU_SYS_RAM_BLK16_SEL(type) << (3 * (i - 16));
            mask2 |= AON_CMU_SYS_RAM_BLK16_SEL_MASK << (3 * (i - 16));
        }
        for (; i < 32 && i < end; i++) {
            val3 |= AON_CMU_SYS_RAM_BLK24_SEL(type) << (3 * (i - 24));
            mask3 |= AON_CMU_SYS_RAM_BLK24_SEL_MASK << (3 * (i - 24));
        }
        for (; i < 40 && i < end; i++) {
            val4 |= AON_CMU_SYS_RAM_BLK32_SEL(type) << (3 * (i - 32));
            mask4 |= AON_CMU_SYS_RAM_BLK32_SEL_MASK << (3 * (i - 32));
        }
#if 0
        for (; i < 48 && i < end; i++) {
            val5 |= AON_CMU_SYS_RAM_BLK40_SEL(type) << (3 * (i - 40));
            mask5 |= AON_CMU_SYS_RAM_BLK40_SEL_MASK << (3 * (i - 40));
        }
#endif
    }

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->SYS_RAM_SEL0 = (aoncmu->SYS_RAM_SEL0 & ~mask0) | val0;
    aoncmu->SYS_RAM_SEL1 = (aoncmu->SYS_RAM_SEL1 & ~mask1) | val1;
    aoncmu->SYS_RAM_SEL2 = (aoncmu->SYS_RAM_SEL2 & ~mask2) | val2;
    aoncmu->SYS_RAM_SEL3 = (aoncmu->SYS_RAM_SEL3 & ~mask3) | val3;
    aoncmu->SYS_RAM_SEL4 = (aoncmu->SYS_RAM_SEL4 & ~mask4) | val4;
    //aoncmu->SYS_RAM_SEL5 = (aoncmu->SYS_RAM_SEL5 & ~mask5) | val5;
    //TZ_aon_reg_secure_clear(lock);
#endif

    // Shared ram cfg
#if (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE > SYS_RAM6_BASE) || \
        (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE > SYS_RAM6_BASE) || \
        (SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE > SYS_RAM6_BASE)
    uint32_t map = 0;

    for (k = 0; k < ARRAY_SIZE(start_list); k++) {
        if (size_list[k] == 0) {
            continue;
        }
        map |= hal_psc_sys_get_shared_ram_mask(start_list[k], size_list[k]);
    }
    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_SYS);
#endif

#endif
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_clock_enable(enum AXI_MOD_USER_T user)
{
#ifdef BTH_AS_MAIN_MCU
    uint32_t lock;

    lock = int_lock();
    if (axi_clk_map == 0) {
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_32K_MCU_ENABLE;
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_AON_SYS_ENABLE | AON_CMU_EN_HCLK_SYS_AON_ENABLE |
#ifdef RC1M_ENABLE
            AON_CMU_EN_CLK_RC1M_MCU_ENABLE | AON_CMU_RC1M_AUTO_SYS_ENABLE |
#endif
            0;
        aoncmu_reg_update_wait();
    }
    if (user < AXI_MOD_USER_QTY) {
        axi_clk_map |= (1 << user);
    }
    int_unlock(lock);
#endif
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_clock_disable(enum AXI_MOD_USER_T user)
{
#ifdef BTH_AS_MAIN_MCU
    uint32_t lock;

    lock = int_lock();
    if (user == AXI_MOD_USER_ALL || axi_clk_map == (1 << user)) {
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_AON_SYS_DISABLE | AON_CMU_EN_HCLK_SYS_AON_DISABLE |
#ifdef RC1M_ENABLE
            AON_CMU_EN_CLK_RC1M_MCU_DISABLE | AON_CMU_RC1M_AUTO_SYS_DISABLE |
#endif
            0;
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_32K_MCU_DISABLE;
    }
    if (user < AXI_MOD_USER_QTY) {
        axi_clk_map &= ~(1 << user);
    }
    int_unlock(lock);
#endif
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_reset_set(enum AXI_MOD_USER_T user)
{
#ifdef BTH_AS_MAIN_MCU
    uint32_t lock;

    lock = int_lock();
    if (user == AXI_MOD_USER_ALL || axi_rst_map == (1 << user)) {
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCU_SET;
    }
    if (user < AXI_MOD_USER_QTY) {
        axi_rst_map &= ~(1 << user);
    }
    int_unlock(lock);
#endif
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_reset_clear(enum AXI_MOD_USER_T user)
{
#ifdef BTH_AS_MAIN_MCU
    uint32_t lock;
    int init_cmu = false;

    lock = int_lock();
    if (axi_rst_map == 0) {
        init_cmu = true;
#ifndef BTH_USE_SYS_PERIPH
        axi_rst_map |= (1 << AXI_MOD_USER_QTY);
#endif
    }
    if (user < AXI_MOD_USER_QTY) {
        axi_rst_map |= (1 << user);
    }
    int_unlock(lock);

    if (init_cmu) {
        aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCU_CLR;
        // Wait for domain releasing reset and switching to OSC clock
#ifdef BTH_USE_SYS_PERIPH
        // Delay at boot time
        hal_sys_timer_delay(MS_TO_TICKS(1));
#else
        osDelay(2);
#endif
        // Init SYS CMU
        hal_cmu_sys_module_init();
#ifdef BTH_USE_SYS_PERIPH
        // X2/X4/PLL should be kept disabled before pmu_boot_init()
#else
        bool pu_on = true;
#ifdef RC_CLK_ENABLE
        if (axi_rc_enabled) {
            pu_on = false;
        }
#endif
        hal_cmu_axi_osc_x2_enable(pu_on);
        hal_cmu_axi_osc_x4_enable(pu_on);
        hal_cmu_init_axi_pll_selection();
#endif

#ifndef BTH_USE_SYS_PERIPH
        lock = int_lock();
        axi_rst_map &= ~(1 << AXI_MOD_USER_QTY);
        int_unlock(lock);
    } else {
        while (axi_rst_map & (1 << AXI_MOD_USER_QTY)) {
            osDelay(1);
        }
#endif
    }
#endif
}

POSSIBLY_UNUSED
static void hal_cmu_subsys_axi_enable(void)
{
    hal_cmu_axi_clock_enable(AXI_MOD_USER_BTH);
    hal_cmu_axi_reset_clear(AXI_MOD_USER_BTH);
#ifdef ANA_26M_X4_ENABLE
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX2_ENABLE | CMU_EN_OSCX4_ENABLE;
#else
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX2_ENABLE;
#endif
}

POSSIBLY_UNUSED
static void hal_cmu_subsys_bth_enable(void)
{
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BTHCPU0_SET | AON_CMU_SOFT_RSTN_BTHCPU1_SET;
    hal_cmu_bth_clock_enable();
    hal_cmu_bth_reset_clear();
#ifdef ANA_26M_X4_ENABLE
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_OSCX2_ENABLE | BTH_CMU_EN_OSCX4_ENABLE;
#else
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_OSCX2_ENABLE;
#endif
}

#ifdef PROGRAMMER
void hal_cmu_programmer_enable_pll(void)
{
#ifndef PROGRAMMER_HAL_FULL_INIT
#ifdef CHIP_SUBSYS_BTH
#ifndef BTH_USE_SYS_FLASH
#error "BTH programmer (OTA in flash) must enable BTH_USE_SYS_FLASH"
#endif
    hal_cmu_subsys_axi_enable();
#else
    hal_cmu_subsys_bth_enable();
#endif
#endif

    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_SYS);
    hal_cmu_sys_select_pll(HAL_CMU_PLL_SYS);
    hal_cmu_pll_enable(HAL_CMU_PLL_SYS, HAL_CMU_PLL_USER_SYS);

#ifndef PROGRAMMER_HAL_FULL_INIT
#ifdef CHIP_SUBSYS_BTH
    cmu->PLL_CLK_ENABLE = CMU_EN_PLLSYS_ENABLE;
#else
    bthcmu->SYS_CLK_ENABLE = BTH_CMU_EN_PLL_ENABLE;
#endif

    // Enable PMU fast clock for dcdc/efuse/gpadc/calib
    aoncmu->CLK_OUT = SET_BITFIELD(aoncmu->CLK_OUT, AON_CMU_CLK_DCDC_DRV, 8);
#ifdef PMU_LOW_POWER_CLOCK
    // dcdc0 12M
    aoncmu->CLK_OUT = (aoncmu->CLK_OUT & ~(AON_CMU_BYPASS_DIV_DCDC | AON_CMU_CFG_DIV_DCDC_MASK)) | AON_CMU_CFG_DIV_DCDC(0);
#else
    // dcdc0 24M
    aoncmu->CLK_OUT |= AON_CMU_BYPASS_DIV_DCDC;
#endif
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_DCDC0_ENABLE;

    // Enable FLASH0 X8 mode by default
    aoncmu->FLASH2_IODRV |= AON_CMU_FLASH0_X8_SEL;
#endif
}
#endif

BOOT_TEXT_FLASH_LOC
void hal_cmu_sys_flash1_io_enable(void)
{
    uint32_t lock = int_lock();
    aoncmu->FLASH2_IODRV |= AON_CMU_FLASH2_GPIO_SEL;
    int_unlock(lock);

    hal_iomux_set_flash2_qspi();
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_sys_flash1_io_disable(void)
{
    uint32_t lock = int_lock();
    aoncmu->FLASH2_IODRV &= ~AON_CMU_FLASH2_GPIO_SEL;
    int_unlock(lock);

    hal_iomux_clear_flash2_qspi();
}

void hal_cmu_flash2_io_enable(void) __attribute__((alias("hal_cmu_sys_flash1_io_enable")));
void hal_cmu_flash2_io_disable(void) __attribute__((alias("hal_cmu_sys_flash1_io_disable")));

void hal_cmu_sys_flash_io_enable(void)
{
    uint32_t lock = int_lock();
    aoncmu->AON_CLK |= AON_CMU_PU_FLASH_IO((1 << 0) | (1 << 1));
    aoncmu->FLASH_IODRV &= ~AON_CMU_FLASH0_IOEN_DR;
    int_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_sys_flash_io_disable(void)
{
    // Power up flash pins (to make CEB pin become high)
    aoncmu->AON_CLK |= AON_CMU_PU_FLASH_IO((1 << 0) | (1 << 1));
    // Force IO pins to output 0 (to avoid floating leakage)
    aoncmu->FLASH_IODRV = (aoncmu->FLASH_IODRV & ~AON_CMU_FLASH0_IOEN_MASK) |
        AON_CMU_FLASH0_IOEN_DR | AON_CMU_FLASH0_IOEN(0);
}

void hal_cmu_bth_flash_io_enable(void)
{
    uint32_t lock = int_lock();
    aoncmu->AON_CLK |= AON_CMU_PU_FLASH1_IO;
    aoncmu->FLASH_IODRV &= ~AON_CMU_FLASH1_IOEN_DR;
    int_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_flash_io_disable(void)
{
    // Power up flash pins (to make CEB pin become high)
    aoncmu->AON_CLK |= AON_CMU_PU_FLASH1_IO;
    // Force IO pins to output 0 (to avoid floating leakage)
    aoncmu->FLASH_IODRV = (aoncmu->FLASH_IODRV & ~AON_CMU_FLASH1_IOEN_MASK) |
        AON_CMU_FLASH1_IOEN_DR | AON_CMU_FLASH1_IOEN(0);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_main_module_init(void)
{
#if !defined(ARM_CMNS)
    // Force flash sleep before power domain init
    POSSIBLY_UNUSED int other_domain_on;
#if defined(FLASH1_CTRL_BASE) && defined(FORCE_FLASH1_SLEEP)
#ifdef CHIP_SUBSYS_BTH
    other_domain_on = !!(aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCU_CLR);
#else
    other_domain_on = !!(aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_BTH_CLR);
#endif
    if (other_domain_on) {
        hal_norflash_force_sleep(HAL_FLASH_ID_1);
    }
#endif
#if defined(FLASH2_CTRL_BASE) && defined(FORCE_FLASH2_SLEEP)
#ifdef CHIP_SUBSYS_BTH
    other_domain_on = !!(aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_MCU_CLR);
#else
    other_domain_on = true;
#endif
    if (other_domain_on) {
        hal_cmu_flash2_io_enable();
        hal_cmu_flash2_clock_enable();
        hal_norflash_force_sleep(HAL_FLASH_ID_2);
        hal_cmu_flash2_clock_disable();
        hal_cmu_flash2_io_disable();
    }
#endif

    aoncmu->AON_CLK |= AON_CMU_SEL_CLK_OSC | AON_CMU_POL_SPI_CS_MASK | AON_CMU_CFG_SPI_ARB(2);

    // Config PMU fast clock
    aoncmu->CLK_OUT = SET_BITFIELD(aoncmu->CLK_OUT, AON_CMU_CLK_DCDC_DRV, 8);
#ifdef PMU_LOW_POWER_CLOCK
    // dcdc0 12M
    aoncmu->CLK_OUT = (aoncmu->CLK_OUT & ~(AON_CMU_BYPASS_DIV_DCDC | AON_CMU_CFG_DIV_DCDC_MASK)) | AON_CMU_CFG_DIV_DCDC(0);
#else
    // dcdc0 24M
    aoncmu->CLK_OUT |= AON_CMU_BYPASS_DIV_DCDC;
#endif

#ifdef DCDC_CLOCK_CONTROL
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_DCDC0_DISABLE;
#else
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_DCDC0_ENABLE;
#endif

    aoncmu->RESERVED_03C &= ~(AON_RESV_03C_CLK_REQ_IN_OSC | AON_RESV_03C_CLK_REQ_IN_RC);

    // Init ram sleep config (all sleep pd)
#if 0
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
#else
    aoncmu->RAM_SLP0 = AON_CMU_RAM_SD0_MASK;
    aoncmu->RAM2_SLP0 = AON_CMU_RAM2_SD0_MASK;
    aoncmu->RAM3_SLP0 = AON_CMU_RAM3_SD0_MASK;
    aoncmu->RAM4_SLP0 = AON_CMU_RAM4_SD0_MASK;
    aoncmu->RAM5_SLP0 = AON_CMU_RAM5_SD0_MASK;
    aoncmu->RAM6_SLP0 = AON_CMU_RAM6_SD0_MASK;
    aoncmu->RAM7_SLP0 = AON_CMU_RAM7_SD0_MASK;
    aoncmu->RAM8_SLP0 = AON_CMU_RAM8_SD0_MASK;
    aoncmu->RAM9_SLP0 = AON_CMU_RAM9_SD0_MASK;
    aoncmu->RAM10_SLP = AON_CMU_RAM10_SD0_MASK;
#endif
#ifdef NO_RAM_CEN_MASK
    aoncmu->CEN_MSK &= ~(AON_CMU_SYS_CEN_MSK_EN | AON_CMU_BTH_CEN_MSK_EN | AON_CMU_BTC_CEN_MSK_EN | AON_CMU_SES_CEN_MSK_EN);
#endif

#ifdef BTH_AS_MAIN_MCU
    hal_cmu_sys_m55_dtcm_cfg(true);
    hal_cmu_sys_m55_itcm_cfg(true);
    hal_cmu_sys_ram_cfg();
#else
    hal_cmu_bth_ram_cfg();
#endif
    hal_cmu_sys_m55c1_tcm_cfg(true);
    hal_cmu_sys_dsp_tcm_cfg(true);
    hal_cmu_btc_ram_cfg();
    hal_cmu_wifi_ram_cfg();
    hal_cmu_aon_ram_cfg();

    aoncmu->ORESET_SET = AON_CMU_ORESETN_SET(AON_ORST_BTAON);
    aoncmu->OCLK_DISABLE = AON_CMU_MANUAL_OCLK_DISABLE(AON_OCLK_BTAON);

#ifdef CHIP_SUBSYS_BTH
    // BTH
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU0_SET;

#if defined(FLASH1_CTRL_BASE) && defined(FORCE_FLASH1_SLEEP)
    bthcmu->HRESET_SET = BTH_HRST_FLASH0;
    bthcmu->HCLK_DISABLE = BTH_HCLK_FLASH0;
#endif
#if !defined(FLASH1_CTRL_BASE) || defined(FORCE_FLASH1_SLEEP)
    hal_cmu_sys_flash_io_disable();
#endif

#ifdef BTH_USE_SYS_PERIPH
    hal_cmu_subsys_axi_enable();
#else
    hal_cmu_axi_reset_set(AXI_MOD_USER_ALL);
    hal_cmu_axi_clock_disable(AXI_MOD_USER_ALL);
#endif

#else
    // M55
#if !defined(FLASH1_CTRL_BASE) || defined(FORCE_FLASH1_SLEEP)
    hal_cmu_bth_flash_io_disable();
#endif
#if !defined(FLASH2_CTRL_BASE) || defined(FORCE_FLASH2_SLEEP)
    hal_cmu_sys_flash1_io_disable();
#endif

#if (defined(FLASH1_CTRL_BASE) && (!defined(FORCE_FLASH1_SLEEP) || defined(PROGRAMMER))) || defined(MCU_I2C_SLAVE)
    hal_cmu_subsys_bth_enable();
#else
    hal_cmu_bth_flash_io_disable();
    hal_cmu_bth_reset_set();
    hal_cmu_bth_clock_disable();
#endif

#endif // end of M55

    // Select RC slow clock source
    uint32_t val;
#if (RC_SLOW_CLK_MHZ == 2)
#ifndef RC_SLOW_CLK_ENABLE
#error "RC_SLOW_CLK_ENABLE must be defined if RC_SLOW_CLK_MHZ=2"
#endif
    // rc1m (real freq is 2M)
    val = 3;
#elif (RC_SLOW_CLK_MHZ == 6)
#if defined(RC_SLOW_CLK_ENABLE) && defined(RC_FAST_WAKEUP)
#error "RC_SLOW_CLK_ENABLE must NOT be defined if RC_SLOW_CLK_MHZ=6 and RC_FAST_WAKEUP=1"
#endif
    // aon_osc / 4 = 24m / 4 = 6m (might be osc or rc)
    val = 0;
#elif (RC_SLOW_CLK_MHZ == 24)
#if defined(RC_SLOW_CLK_ENABLE) && defined(RC_FAST_WAKEUP)
#error "RC_SLOW_CLK_ENABLE must NOT be defined if RC_SLOW_CLK_MHZ=24 and RC_FAST_WAKEUP=1"
#endif
    // rc / 8 = 192m / 8 = 24m
    val = 2;
#else
#error "Bad RC_SLOW_CLK_MHZ"
#endif
    aoncmu->TIMER_RC_AON = SET_BITFIELD(aoncmu->TIMER_RC_AON, AON_CMU_SEL_CLK_RC1M, val);

    // Disable fast clocks which might have been enabled in ROM or OTA bootloader
    aoncmu->TOP_CLK1_DISABLE = AON_CMU_PU_PLLBB_DIV_WF_DISABLE |
                               AON_CMU_PU_PLLBB_DIV_MCU_DISABLE |
                               AON_CMU_PU_RC1M_AON_DISABLE;
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_PLLBB_DISABLE | AON_CMU_EN_CLK_TOP_PLLSYS_DISABLE |
                              AON_CMU_PU_PLLBB_DISABLE | AON_CMU_PU_PLLSYS_DISABLE |
                              AON_CMU_EN_CLK_TOP_OSCX2_DISABLE | AON_CMU_EN_CLK_TOP_OSC_DISABLE |
                              AON_CMU_EN_CLK_32K_BT_DISABLE | AON_CMU_EN_X2_DIG_DISABLE |
                              AON_CMU_EN_X4_DIG_DISABLE | AON_CMU_EN_CLK_TOP_OSCX4_DISABLE |
                              AON_CMU_EN_BT_CLK_SYS_DISABLE;

    aoncmu->ACLK_MODE = ~(AON_ACLK_CMU | AON_ACLK_PSC | AON_ACLK_IOMUX);

    aoncmu->FLASH_IODRV = SET_BITFIELD(aoncmu->FLASH_IODRV, AON_CMU_FLASH0_IODRV, 0);
    aoncmu->FLASH_IODRV = SET_BITFIELD(aoncmu->FLASH_IODRV, AON_CMU_FLASH1_IODRV, 0);
    aoncmu->FLASH2_IODRV = SET_BITFIELD(aoncmu->FLASH2_IODRV, AON_CMU_FLASH2_IODRV, 0) | AON_CMU_FLASH0_X8_SEL;
#endif // !ARM_CMNS

#ifdef ARM_CMSE
#ifdef CHIP_SUBSYS_BTH
    aonsec->CORE_VTOR_SEL = AON_SEC_BTH_CORE0_VTOR_SEL;
#else
    aonsec->CORE_VTOR_SEL = AON_SEC_SYS_CORE0_VTOR_SEL;
#endif
#elif !defined(ARM_CMNS)
    // SYS cores and BTH cores are all dr set to secured state
    aonsec->CORE_VTOR_SEL = AON_SEC_SYS_CORE0_SEC_SEL | AON_SEC_SYS_CORE1_SEC_SEL |
        AON_SEC_BTH_CORE0_SEC_SEL | AON_SEC_BTH_CORE1_SEC_SEL;
#endif

    hal_psc_init();
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_clock_enable(void)
{
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_32K_BTH_ENABLE;
    aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_AON_BTH_ENABLE | AON_CMU_EN_HCLK_BTH_AON_ENABLE |
#ifdef RC1M_ENABLE
        AON_CMU_EN_CLK_RC1M_BTH_ENABLE | AON_CMU_RC1M_AUTO_BTH_ENABLE |
#endif
        0;
    aoncmu_reg_update_wait();
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_clock_disable(void)
{
    aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_AON_BTH_DISABLE | AON_CMU_EN_HCLK_BTH_AON_DISABLE |
#ifdef RC1M_ENABLE
        AON_CMU_EN_CLK_RC1M_BTH_DISABLE | AON_CMU_RC1M_AUTO_BTH_DISABLE |
#endif
        0;
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_32K_BTH_DISABLE;
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_reset_set(void)
{
    if (aoncmu->GBL_RESET_CLR & AON_CMU_SOFT_RSTN_BTH_CLR) {
        aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BTHCPU0_SET | AON_CMU_SOFT_RSTN_BTHCPU1_SET;
        aoncmu->GBL_RESET_SET;
        __DSB();
        // Clear IPC signals
        bthcmu->BTH2SYS_IRQ_CLR = ~0UL;
    }
    //cmu->HRESET_SET = SYS_HRST_AH2H_BTH;
    //cmu->HCLK_DISABLE = SYS_HCLK_AH2H_BTH;
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BTH_SET |
        AON_CMU_SOFT_RSTN_BTHCPU0_SET |
        AON_CMU_SOFT_RSTN_BTHCPU1_SET;
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_reset_clear(void)
{
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTH_CLR;
    //cmu->HCLK_ENABLE = SYS_HCLK_AH2H_BTH;
    //cmu->HRESET_CLR = SYS_HRST_AH2H_BTH;
    aoncmu_reg_update_wait();
}

void hal_cmu_bth_start_cpu(uint32_t sp, uint32_t entry)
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

    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTHCPU0_CLR;
    aoncmu_reg_update_wait();
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_bth_ram_cfg(void)
{
#if (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTH_RAM4_BASE) || \
        (BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM4_BASE)
    uint32_t map = 0;
    uint32_t idx, cnt;
    uint32_t start, end;

    if (BTHC0_RAM_BASE < BTH_RAM4_BASE) {
        start = 0;
    } else {
        start = BTHC0_RAM_BASE - BTH_RAM4_BASE;
    }
    if (BTHC0_RAM_BASE + BTHC0_RAM_SIZE < BTH_RAM4_BASE) {
        end = 0;
    } else {
        end = BTHC0_RAM_BASE + BTHC0_RAM_SIZE - BTH_RAM4_BASE;
    }

    if (start < end) {
        idx = start / SHR_RAM_BLK_SIZE;
        cnt = (end - start) / SHR_RAM_BLK_SIZE;
        map |= ((1 << cnt) - 1) << (13 - (idx + cnt));
    }

    if (BTHC1_RAM_BASE < BTH_RAM4_BASE) {
        start = 0;
    } else {
        start = BTHC1_RAM_BASE - BTH_RAM4_BASE;
    }
    if (BTHC1_RAM_BASE + BTHC1_RAM_SIZE < BTH_RAM4_BASE) {
        end = 0;
    } else {
        end = BTHC1_RAM_BASE + BTHC1_RAM_SIZE - BTH_RAM4_BASE;
    }

    if (start < end) {
        idx = start / SHR_RAM_BLK_SIZE;
        cnt = (end - start) / SHR_RAM_BLK_SIZE;
        map |= ((1 << cnt) - 1) << (13 - (idx + cnt));
    }

    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_BTH);
#endif
}

static void hal_cmu_m55_sleep_enable(void)
{
    uint32_t lock;

    lock = int_lock();
    // Check M55C0 cpu state before sys sleep
    cmu->CPU_IDLE_MSK &= ~CMU_CPU_IDLE_MASK;
    int_unlock(lock);
}

static void hal_cmu_m55_sleep_disable(void)
{
    uint32_t lock;

    lock = int_lock();
    // Not to check M55C0 cpu state before sys sleep
    cmu->CPU_IDLE_MSK |= CMU_CPU_IDLE_MASK;
    int_unlock(lock);
}

void hal_cmu_m55_clock_enable(void)
{
    hal_cmu_axi_clock_enable(AXI_MOD_USER_M55C0);
    aoncmu_reg_update_wait();
}

void hal_cmu_m55_clock_disable(void)
{
    hal_cmu_axi_clock_disable(AXI_MOD_USER_M55C0);
}

void hal_cmu_m55_reset_set(void)
{
    uint32_t lock;
    uint32_t timeout = 1000;

    lock = int_lock();
    aoncmu->M55_COREPREQ = SET_BITFIELD(aoncmu->M55_COREPREQ, AON_CMU_M55_COREPSTATE, 0x9) |
        AON_CMU_M55_COREPREQ;
    int_unlock(lock);
    while (((cmu->M55_COREPACCEPT & CMU_M55_COREPACCEPT) == 0) && timeout--) {
        hal_sys_timer_delay_us(10);
    }

    ASSERT((cmu->M55_COREPACCEPT & CMU_M55_COREPACCEPT), "dsp_m55 no rsp");

    hal_cmu_m55_sleep_disable();
    lock = int_lock();
    cmu->OCLK_MODE |= SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG;
    int_unlock(lock);
    cmu->ORESET_SET = SYS_ORST_CORE0 | SYS_ORST_CORE0TCM | SYS_ORST_COREROM | SYS_ORST_CORE0DBG;
    cmu->OCLK_DISABLE = SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG;
    cmu->ORESET_SET = SYS_ORST_WDT | SYS_ORST_TIMER0;
    cmu->PRESET_SET = SYS_PRST_WDT | SYS_PRST_TIMER0;
    cmu->OCLK_DISABLE = SYS_OCLK_WDT | SYS_OCLK_TIMER0;
    cmu->PCLK_DISABLE = SYS_PCLK_WDT | SYS_PCLK_TIMER0;
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU0_SET;

    lock = int_lock();
    aoncmu->M55_COREPREQ = (aoncmu->M55_COREPREQ & ~(AON_CMU_M55_COREPREQ | AON_CMU_M55_COREPSTATE_MASK)) |
        AON_CMU_M55_COREPSTATE(0x18);
    int_unlock(lock);

    // Clear IPC signals
    cmu->SYS2BTH_IRQ_CLR = CMU_BTH2SYS_DATA_DONE_CLR | CMU_SYS2BTH_DATA_IND_CLR |
                           CMU_BTH2SYS_DATA_DONE_CLR | CMU_SYS2BTH_DATA1_IND_CLR;

    hal_cmu_axi_reset_set(AXI_MOD_USER_M55C0);
}

void hal_cmu_m55_reset_clear(void)
{
    uint32_t lock;

    hal_cmu_axi_reset_clear(AXI_MOD_USER_M55C0);
    aoncmu_reg_update_wait();
    lock = int_lock();
    cmu->OCLK_MODE |= SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG;
    int_unlock(lock);
    cmu->OCLK_ENABLE = SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG;
    cmu->ORESET_CLR = SYS_ORST_CORE0 | SYS_ORST_CORE0TCM | SYS_ORST_COREROM | SYS_ORST_CORE0DBG;
    cmu->OCLK_ENABLE = SYS_OCLK_WDT | SYS_OCLK_TIMER0;
    cmu->PCLK_ENABLE = SYS_PCLK_WDT | SYS_PCLK_TIMER0;
    cmu->ORESET_CLR = SYS_ORST_WDT | SYS_ORST_TIMER0;
    cmu->PRESET_CLR = SYS_PRST_WDT | SYS_PRST_TIMER0;
    hal_cmu_m55_sleep_enable();
    __DSB();
    aoncmu_reg_update_wait();
    lock = int_lock();
    cmu->OCLK_MODE &= ~(SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG);
    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE0_WAIT;
    int_unlock(lock);
}

void hal_cmu_m55_cpu_reset_set(void)
{
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU0_SET;
}

void hal_cmu_m55_cpu_reset_clear(uint32_t vector)
{
    uint32_t cfg_addr;
    uint32_t lock;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = vector & ~((1 << 7) - 1);
    ASSERT(vector == cfg_addr, "%s: Bad vector=0x%X (should be 0x%X)", __func__, vector, cfg_addr);

    aoncmu->M55C0_VTOR = (aoncmu->M55C0_VTOR & ~AON_CMU_VTOR_CORE_SYS_MASK) |
        (cfg_addr & AON_CMU_VTOR_CORE_SYS_MASK);

    lock = int_lock();
    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE0_WAIT;
    int_unlock(lock);
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU0_CLR;
    aoncmu_reg_update_wait();
}

void hal_cmu_m55_start_cpu(void)
{
    uint32_t lock;

    lock = int_lock();
    aoncmu->CORE_WAIT &= ~AON_CMU_SYS_M55_CORE0_WAIT;
    int_unlock(lock);
    aoncmu_reg_update_wait();
}

static void hal_cmu_m55c1_sleep_enable(void)
{
// TODO: Support BTH_AS_MAIN_MCU without BTH_USE_SYS_PERIPH
#if !defined(BTH_AS_MAIN_MCU)
    hal_cmu_m55c1_sleep_register();
#endif
}

static void hal_cmu_m55c1_sleep_disable(void)
{
// TODO: Support BTH_AS_MAIN_MCU without BTH_USE_SYS_PERIPH
#if !defined(BTH_AS_MAIN_MCU)
    hal_cmu_m55c1_sleep_deregister();
#endif
}

void hal_cmu_m55c1_clock_enable(void)
{
    hal_cmu_axi_clock_enable(AXI_MOD_USER_M55C1);
    aoncmu_reg_update_wait();
}

void hal_cmu_m55c1_clock_disable(void)
{
    hal_cmu_axi_clock_disable(AXI_MOD_USER_M55C1);
}

void hal_cmu_m55c1_reset_set(void)
{
    uint32_t lock;
    uint32_t timeout = 1000;

    lock = int_lock();
    aoncmu->M55_COREPREQ = SET_BITFIELD(aoncmu->M55_COREPREQ, AON_CMU_M55_C1_COREPSTATE, 0x9) |
        AON_CMU_M55_C1_COREPREQ;
    int_unlock(lock);
    while (((cmu->M55C1_COREPACCEPT & CMU_M55_C1_COREPACCEPT) == 0) && timeout--) {
        hal_sys_timer_delay_us(10);
    }

    ASSERT((cmu->M55C1_COREPACCEPT & CMU_M55_C1_COREPACCEPT), "dsp_m55c1 no rsp");

    lock = int_lock();
    cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    int_unlock(lock);
    cmu->URESET_SET = SYS_URST_CORE1 | SYS_URST_CORE1TCM | SYS_URST_CORE1DBG;
    cmu->UCLK_DISABLE = SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    cmu->QRESET_SET = SYS_QRST_WDT1;
    cmu->ORESET_SET = SYS_ORST_TIMER1;
    cmu->PRESET_SET = SYS_PRST_WDT1 | SYS_PRST_TIMER1;
    cmu->QCLK_DISABLE = SYS_QCLK_WDT1;
    cmu->OCLK_DISABLE = SYS_OCLK_TIMER1;
    cmu->PCLK_DISABLE = SYS_PCLK_WDT1 | SYS_PCLK_TIMER1;
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU1_SET;

    hal_cmu_m55c1_sleep_disable();

    lock = int_lock();
    uint32_t cache_mask = RF3_SLP_M55C1_CACHE;
    cmu->REG_RAM_CFG2 = (cmu->REG_RAM_CFG2 & ~(CMU_RF3_DSLP0(cache_mask) | CMU_RF3_DSLP1(cache_mask))) |
        CMU_RF3_SD0(cache_mask) | CMU_RF3_SD1(cache_mask);

    aoncmu->M55_COREPREQ = (aoncmu->M55_COREPREQ & ~(AON_CMU_M55_C1_COREPREQ | AON_CMU_M55_C1_COREPSTATE_MASK)) |
        AON_CMU_M55_C1_COREPSTATE(0x18);
    int_unlock(lock);

    // Clear IPC signals
    cmu->SYS2BTH_IRQ_CLR = CMU_BTH2SYS_DATA2_DONE_CLR | CMU_SYS2BTH_DATA2_IND_CLR |
                           CMU_BTH2SYS_DATA3_DONE_CLR | CMU_SYS2BTH_DATA3_IND_CLR;

    hal_cmu_axi_reset_set(AXI_MOD_USER_M55C1);
}

void hal_cmu_m55c1_reset_clear(void)
{
    uint32_t lock;

    hal_cmu_axi_reset_clear(AXI_MOD_USER_M55C1);
    aoncmu_reg_update_wait();
    lock = int_lock();
    uint32_t cache_mask = RF3_SLP_M55C1_CACHE;
    cmu->REG_RAM_CFG2 = (cmu->REG_RAM_CFG2 & ~(CMU_RF3_SD0(cache_mask) |
        CMU_RF3_DSLP1(cache_mask) | CMU_RF3_SD1(cache_mask))) |
        CMU_RF3_DSLP0(cache_mask);

    cmu->UCLK_MODE |= SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    int_unlock(lock);
    cmu->UCLK_ENABLE = SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG;
    cmu->URESET_CLR = SYS_URST_CORE1 | SYS_URST_CORE1TCM | SYS_URST_CORE1DBG;
    cmu->QCLK_ENABLE = SYS_QCLK_WDT1;
    cmu->OCLK_ENABLE = SYS_OCLK_TIMER1;
    cmu->PCLK_ENABLE = SYS_PCLK_WDT1 | SYS_PCLK_TIMER1;
    cmu->QRESET_CLR = SYS_QRST_WDT1;
    cmu->ORESET_CLR = SYS_ORST_TIMER1;
    cmu->PRESET_CLR = SYS_PRST_WDT1 | SYS_PRST_TIMER1;
    __DSB();
    aoncmu_reg_update_wait();
    lock = int_lock();
    cmu->UCLK_MODE &= ~(SYS_UCLK_CORE1 | SYS_UCLK_CORE1TCM | SYS_UCLK_CORE1DBG);
    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE1_WAIT;
    int_unlock(lock);

    hal_cmu_m55c1_sleep_enable();
}

void hal_cmu_m55c1_cpu_reset_set(void)
{
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUCPU1_SET;
}

void hal_cmu_m55c1_cpu_reset_clear(uint32_t vector)
{
    uint32_t cfg_addr;
    uint32_t lock;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = vector & ~((1 << 7) - 1);
    ASSERT(vector == cfg_addr, "%s: Bad vector=0x%X (should be 0x%X)", __func__, vector, cfg_addr);

    cfg_addr = dsp_m55c1_addr_dev_to_cpu(cfg_addr);

    aoncmu->M55C1_VTOR = (aoncmu->M55C1_VTOR & ~AON_CMU_VTOR_CORE1_SYS_MASK) |
        (cfg_addr & AON_CMU_VTOR_CORE1_SYS_MASK);

    lock = int_lock();
    aoncmu->CORE_WAIT |= AON_CMU_SYS_M55_CORE1_WAIT;
    int_unlock(lock);
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUCPU1_CLR;
    aoncmu_reg_update_wait();
}

void hal_cmu_m55c1_start_cpu(void)
{
    uint32_t lock;

    lock = int_lock();
    aoncmu->CORE_WAIT &= ~AON_CMU_SYS_M55_CORE1_WAIT;
    int_unlock(lock);
    aoncmu_reg_update_wait();
}

static void hal_cmu_dsp_sleep_enable(void)
{
// TODO: Support BTH_AS_MAIN_MCU without BTH_USE_SYS_PERIPH
#if !defined(BTH_AS_MAIN_MCU)
    hal_cmu_hifi4_sleep_register();
#endif
}

static void hal_cmu_dsp_sleep_disable(void)
{
// TODO: Support BTH_AS_MAIN_MCU without BTH_USE_SYS_PERIPH
#if !defined(BTH_AS_MAIN_MCU)
    hal_cmu_hifi4_sleep_deregister();
#endif
}

void hal_cmu_dsp_clock_enable(void)
{
    hal_cmu_axi_clock_enable(AXI_MOD_USER_DSPC0);
    aoncmu_reg_update_wait();
}

void hal_cmu_dsp_clock_disable(void)
{
    hal_cmu_axi_clock_disable(AXI_MOD_USER_DSPC0);
}

void hal_cmu_dsp_reset_set(void)
{
    uint32_t lock;
    uint32_t timeout = 1000;

    lock = int_lock();
    cmu->CFG_FORCE_LP |= CMU_CFG_FORCE_LP_DSP_C0;
    int_unlock(lock);
    while (((cmu->FORCE_ACK & CMU_FORCE_ACK_DSP_C0) == 0) && timeout--) {
        hal_sys_timer_delay_us(10);
    }

    ASSERT((cmu->FORCE_ACK & CMU_FORCE_ACK_DSP_C0), "dsp_c0 no rsp");

    hal_cmu_dsp_cpu_reset_set();

    lock = int_lock();
    cmu->OCLK_MODE |= SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
    int_unlock(lock);
    cmu->ORESET_SET = SYS_ORST_DSP0 | SYS_ORST_DSP0TCM;
    cmu->OCLK_DISABLE = SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
    cmu->QRESET_SET = SYS_QRST_WDT2;
    cmu->ORESET_SET = SYS_ORST_TIMER2;
    cmu->PRESET_SET = SYS_PRST_WDT2 | SYS_PRST_TIMER2;
    cmu->QCLK_DISABLE = SYS_QCLK_WDT2;
    cmu->OCLK_DISABLE = SYS_OCLK_TIMER2;
    cmu->PCLK_DISABLE = SYS_PCLK_WDT2 | SYS_PCLK_TIMER2;

    hal_cmu_dsp_sleep_disable();

    lock = int_lock();
    cmu->CFG_FORCE_LP &= ~CMU_CFG_FORCE_LP_DSP_C0;
    int_unlock(lock);

    // Clear IPC signals
    cmu->M552DSP_IRQ_CLR0 = CMU_M55C0_2_DSPC0_DATA_DONE_CLR | CMU_DSPC0_2_M55C0_DATA_IND_CLR |
                            CMU_M55C0_2_DSPC0_DATA1_DONE_CLR | CMU_DSPC0_2_M55C0_DATA1_IND_CLR |
                            CMU_M55C0_2_DSPC0_DATA2_DONE_CLR | CMU_DSPC0_2_M55C0_DATA2_IND_CLR;
    cmu->M552DSP_IRQ_CLR1 = CMU_M55C1_2_DSPC0_DATA_DONE_CLR | CMU_DSPC0_2_M55C1_DATA_IND_CLR |
                            CMU_M55C1_2_DSPC0_DATA1_DONE_CLR | CMU_DSPC0_2_M55C1_DATA1_IND_CLR |
                            CMU_M55C1_2_DSPC0_DATA2_DONE_CLR | CMU_DSPC0_2_M55C1_DATA2_IND_CLR;
    cmu->SYS2BTH_IRQ_CLR = CMU_BTH2SYS_DATA4_DONE_CLR | CMU_SYS2BTH_DATA4_IND_CLR |
                           CMU_BTH2SYS_DATA5_DONE_CLR | CMU_SYS2BTH_DATA5_IND_CLR;

    hal_cmu_axi_reset_set(AXI_MOD_USER_DSPC0);
}

void hal_cmu_dsp_reset_clear(void)
{
    uint32_t lock;

    hal_cmu_axi_reset_clear(AXI_MOD_USER_DSPC0);
    aoncmu_reg_update_wait();
    lock = int_lock();
    cmu->OCLK_MODE |= SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
    int_unlock(lock);
    cmu->OCLK_ENABLE = SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM;
    cmu->ORESET_CLR = SYS_ORST_DSP0 | SYS_ORST_DSP0TCM;
    cmu->QCLK_ENABLE = SYS_QCLK_WDT2;
    cmu->OCLK_ENABLE = SYS_OCLK_TIMER2;
    cmu->PCLK_ENABLE = SYS_PCLK_WDT2 | SYS_PCLK_TIMER2;
    cmu->QRESET_CLR = SYS_QRST_WDT2;
    cmu->ORESET_CLR = SYS_ORST_TIMER2;
    cmu->PRESET_CLR = SYS_PRST_WDT2 | SYS_PRST_TIMER2;
    __DSB();
    aoncmu_reg_update_wait();
    lock = int_lock();
    cmu->OCLK_MODE &= ~(SYS_OCLK_DSP0 | SYS_OCLK_DSP0TCM);
    int_unlock(lock);

    hal_cmu_dsp_sleep_enable();
}

void hal_cmu_dsp_cpu_reset_set(void)
{
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_MCUDSP0_SET;
}

void hal_cmu_dsp_cpu_reset_clear(uint32_t entry)
{
    uint32_t lock;

    hal_cmu_dsp_set_vector(entry);

    lock = int_lock();
    // 1700 CORE0 WAIT takes effect after clearing cpu reset (for clock sync)
    aoncmu->CORE_WAIT |= AON_CMU_SYS_DSP_CORE0_WAIT;
    aoncmu->DSP_RUNSTALL |= AON_CMU_DSP_C0_STATVECTORSEL;
    int_unlock(lock);

    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_MCUDSP0_CLR;
    aoncmu_reg_update_wait();
}

void hal_cmu_dsp_start_cpu(void)
{
    uint32_t lock;

    lock = int_lock();
    aoncmu->DSP_RUNSTALL &= ~AON_CMU_DSP_C0_RUNSTALL;
    aoncmu->CORE_WAIT &= ~AON_CMU_SYS_DSP_CORE0_WAIT;
    int_unlock(lock);
}

void hal_cmu_dsp_set_vector(uint32_t entry)
{
    aoncmu->DSPC0_VTOR = (aoncmu->DSPC0_VTOR & ~AON_CMU_DSP_C0_VTOR_MASK) | (entry & AON_CMU_DSP_C0_VTOR_MASK);
}

#ifdef DCDC_CLOCK_CONTROL
void hal_cmu_dcdc_clock_enable(enum HAL_CMU_DCDC_CLOCK_USER_T user)
{
    if (user >= HAL_CMU_DCDC_CLOCK_USER_QTY) {
        return;
    }

    if (user == HAL_CMU_DCDC_CLOCK_USER_GPADC) {
        pmu_big_bandgap_enable(PMU_BIG_BANDGAP_USER_GPADC, true);
    }

    if (dcdc_user_map == 0) {
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_DCDC0_ENABLE;
    }
    dcdc_user_map |= (1 << user);
}

void hal_cmu_dcdc_clock_disable(enum HAL_CMU_DCDC_CLOCK_USER_T user)
{
    if (user >= HAL_CMU_DCDC_CLOCK_USER_QTY) {
        return;
    }

    if (dcdc_user_map) {
        dcdc_user_map &= ~(1 << user);
        if (dcdc_user_map == 0) {
            aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_DCDC0_DISABLE;
        }
    }

    if (user == HAL_CMU_DCDC_CLOCK_USER_GPADC) {
        pmu_big_bandgap_enable(PMU_BIG_BANDGAP_USER_GPADC, false);
    }
}

void BOOT_TEXT_FLASH_LOC hal_cmu_boot_dcdc_clock_enable(void)
{
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_DCDC0_ENABLE;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_boot_dcdc_clock_disable(void)
{
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_DCDC0_DISABLE;
}
#endif

void hal_cmu_jtag_select_sys_m55(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->I2C_CLK &= ~CMU_JTAG_SEL_DSP;
    int_unlock(lock);
}

void hal_cmu_jtag_select_sys_dsp(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->I2C_CLK |= CMU_JTAG_SEL_DSP;
    int_unlock(lock);
}

int hal_cmu_sys_lpu_busy(void)
{
    if ((cmu->WAKEUP_CLK_CFG & (CMU_LPU_AUTO_SWITCH26 | CMU_LPU_STATUS_26M)) ==
            CMU_LPU_AUTO_SWITCH26) {
        return 1;
    }
    return 0;
}
#ifndef CHIP_SUBSYS_BTH
int hal_cmu_lpu_busy(void) __attribute__((alias("hal_cmu_sys_lpu_busy")));
#endif

int BOOT_TEXT_FLASH_LOC hal_cmu_sys_lpu_init(enum HAL_CMU_LPU_CLK_CFG_T cfg)
{
    uint32_t lpu_clk;
    uint32_t timer_26m;
    POSSIBLY_UNUSED uint32_t timer_rc;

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
    if (hal_cmu_sys_lpu_busy()) {
        return -1;
    }

    if (cfg == HAL_CMU_LPU_CLK_26M) {
        lpu_clk = CMU_LPU_AUTO_SWITCH26;
    } else if (cfg == HAL_CMU_LPU_CLK_PLL) {
        lpu_clk = CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26;
    } else {
        lpu_clk = 0;
    }
#if !(defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH))
#ifdef LPU_CLK_X2_X4
    if (lpu_clk) {
        lpu_clk = CMU_LPU_AUTO_MID | CMU_LPU_AUTO_SWITCHPLL | CMU_LPU_AUTO_SWITCH26 |
            CMU_TIMER_WTPLL(LPU_TIMER_US(HAL_CMU_X4_LOCKED_TIMEOUT_US));
    }
#endif
#endif

    if (lpu_clk & CMU_LPU_AUTO_SWITCH26) {
        // Disable RAM wakeup early
        cmu->MCU_TIMER &= ~CMU_RAM_RETN_UP_EARLY;
        // MCU/ROM/RAM auto clock gating (which depends on RAM gating signal)
        cmu->HCLK_MODE &= ~(SYS_HCLK_AHB0 | SYS_HCLK_AH2H_AON);
        cmu->OCLK_MODE &= ~(SYS_OCLK_CORE0 | SYS_OCLK_CORE0TCM | SYS_OCLK_COREROM | SYS_OCLK_CORE0DBG);
        cmu->XCLK_MODE &= ~(SYS_XCLK_RAM0 | SYS_XCLK_RAM1 | SYS_XCLK_RAM2 | SYS_XCLK_RAM3 |
            SYS_XCLK_RAM4 | SYS_XCLK_RAM5 | SYS_XCLK_RAM6 | SYS_XCLK_RAM7);
#if !(defined(CHIP_SUBSYS_BTH) || defined(BTH_AS_MAIN_MCU))
        // AON_CMU enable auto switch 26M (AON_CMU must have selected 26M and disabled 52M/32K already)
        aoncmu->CLK_SELECT |= AON_CMU_LPU_AUTO_SWITCH26;
    } else {
        // AON_CMU disable auto switch 26M
        aoncmu->CLK_SELECT &= ~AON_CMU_LPU_AUTO_SWITCH26;
#endif
    }

#if !(defined(CHIP_SUBSYS_BTH) || defined(BTH_AS_MAIN_MCU))
    aoncmu->CLK_SELECT |= AON_CMU_OSC_READY_BYPASS_SYNC |
        AON_CMU_OSC_READY_MODE_SYS | AON_CMU_EN_OSC_READY_MODE |
        AON_CMU_BYPASS_OSC_CNT_WF |
#ifdef SLOW_SYS_BYPASS
        AON_CMU_SEL_SLOW_SYS_BYPASS |
#endif
        0;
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
    cmu->WAKEUP_CLK_CFG = lpu_clk;
    return 0;
}

__STATIC_FORCEINLINE int axi_bus_set_div(uint32_t div)
{
    if (div < 1 || div > ((CMU_CFG_DIV_XCLK_MASK >> CMU_CFG_DIV_XCLK_SHIFT) + 2)) {
        return 1;
    }
    if (div == 1) {
        cmu->SYS_DIV &= ~CMU_SEL_DIV_XCLK;
    } else {
        cmu->SYS_DIV = SET_BITFIELD(cmu->SYS_DIV, CMU_CFG_DIV_XCLK, div - 2) | CMU_SEL_DIV_XCLK;
    }
    return 0;
}

int hal_cmu_axi_bus_set_div(uint32_t div)
{
    uint32_t lock;
    int ret;

    lock = int_lock();
    ret = axi_bus_set_div(div);
    int_unlock(lock);

    return ret;
}

#ifndef CHIP_SUBSYS_BTH
int hal_cmu_bus_set_div(uint32_t div) __attribute__((alias("hal_cmu_axi_bus_set_div")));
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_periph_dma_cfg0_req_init(void)
{
    // DMA channel config
    cmu->DMA0_CH0_4_REQ =
        // codec
        CMU_DMA0_CH0_REQ_IDX(CMU_DMA_REQ_CODEC_RX) | CMU_DMA0_CH1_REQ_IDX(CMU_DMA_REQ_CODEC_TX) |
        // i2s0
        CMU_DMA0_CH2_REQ_IDX(CMU_DMA_REQ_I2S0_RX) | CMU_DMA0_CH3_REQ_IDX(CMU_DMA_REQ_I2S0_TX) |
        // fir
        CMU_DMA0_CH4_REQ_IDX(CMU_DMA_REQ_FIR_RX);
    cmu->DMA0_CH5_9_REQ =
        // fir
        CMU_DMA0_CH5_REQ_IDX(CMU_DMA_REQ_FIR_TX) |
        // spdif
        CMU_DMA0_CH6_REQ_IDX(CMU_DMA_REQ_SPDIF0_RX) | CMU_DMA0_CH7_REQ_IDX(CMU_DMA_REQ_SPDIF0_TX) |
        // mc
        CMU_DMA0_CH8_REQ_IDX(CMU_DMA_REQ_CODEC_MC) |
        // codec
        CMU_DMA0_CH9_REQ_IDX(CMU_DMA_REQ_CODEC_TX2);
    cmu->DMA0_CH10_14_REQ =
        // dsd
        CMU_DMA0_CH10_REQ_IDX(CMU_DMA_REQ_DSD_RX) | CMU_DMA0_CH11_REQ_IDX(CMU_DMA_REQ_DSD_TX) |
        // flash0
        CMU_DMA0_CH12_REQ_IDX(CMU_DMA_REQ_FLS0) |
        // sdmmc
        CMU_DMA0_CH13_REQ_IDX(CMU_DMA_REQ_SDMMC0) |
        // i2c0
        CMU_DMA0_CH14_REQ_IDX(CMU_DMA_REQ_I2C0_RX);
    cmu->DMA0_CH15_REQ =
        // i2c0
        SET_BITFIELD(cmu->DMA0_CH15_REQ, CMU_DMA0_CH15_REQ_IDX, CMU_DMA_REQ_I2C0_TX);
    cmu->DMA1_CH0_4_REQ =
        // spi
        CMU_DMA1_CH0_REQ_IDX(CMU_DMA_REQ_SPILCD0_RX) | CMU_DMA1_CH1_REQ_IDX(CMU_DMA_REQ_SPILCD0_TX) |
        // uart0
        CMU_DMA1_CH2_REQ_IDX(CMU_DMA_REQ_UART0_RX) | CMU_DMA1_CH3_REQ_IDX(CMU_DMA_REQ_UART0_TX) |
        // uart1
        CMU_DMA1_CH4_REQ_IDX(CMU_DMA_REQ_UART1_RX);
    cmu->DMA1_CH5_9_REQ =
        // uart1
        CMU_DMA1_CH5_REQ_IDX(CMU_DMA_REQ_UART1_TX) |
        // ispi
        CMU_DMA1_CH6_REQ_IDX(CMU_DMA_REQ_SPI_ITN_RX) | CMU_DMA1_CH7_REQ_IDX(CMU_DMA_REQ_SPI_ITN_TX) |
        // i2s1
        CMU_DMA1_CH8_REQ_IDX(CMU_DMA_REQ_I2S1_RX) | CMU_DMA1_CH9_REQ_IDX(CMU_DMA_REQ_I2S1_TX);
    cmu->DMA1_CH10_14_REQ =
        // i2c1
        CMU_DMA1_CH10_REQ_IDX(CMU_DMA_REQ_I2C1_RX) | CMU_DMA1_CH11_REQ_IDX(CMU_DMA_REQ_I2C1_TX) |
        // spilcd
        CMU_DMA1_CH12_REQ_IDX(CMU_DMA_REQ_SPILCD1_RX) | CMU_DMA1_CH13_REQ_IDX(CMU_DMA_REQ_SPILCD1_TX) |
        // jpeg pix
        CMU_DMA1_CH14_REQ_IDX(CMU_DMA_REQ_JPEG_PIX);
    cmu->DMA1_CH15_REQ =
        // jpeg ecs
        SET_BITFIELD(cmu->DMA1_CH15_REQ, CMU_DMA1_CH15_REQ_IDX, CMU_DMA_REQ_JPEG_ECS);
    cmu->DMA2_CH0_4_REQ =
        // codec
        CMU_DMA2_CH0_REQ_IDX(CMU_DMA_REQ_CODEC_TX3) | CMU_DMA2_CH1_REQ_IDX(CMU_DMA_REQ_CODEC_RX2) |
        // btpcm
        CMU_DMA2_CH2_REQ_IDX(CMU_DMA_REQ_PCM_RX) | CMU_DMA2_CH3_REQ_IDX(CMU_DMA_REQ_PCM_TX) |
        // i2c2
        CMU_DMA2_CH4_REQ_IDX(CMU_DMA_REQ_I2C2_RX);
    cmu->DMA2_CH5_9_REQ =
        // i2c2
        CMU_DMA2_CH5_REQ_IDX(CMU_DMA_REQ_I2C2_TX) |
        // i2c3
        CMU_DMA2_CH6_REQ_IDX(CMU_DMA_REQ_I2C3_RX) | CMU_DMA2_CH7_REQ_IDX(CMU_DMA_REQ_I2C3_TX) |
        // i2c4
        CMU_DMA2_CH8_REQ_IDX(CMU_DMA_REQ_I2C4_RX) | CMU_DMA2_CH9_REQ_IDX(CMU_DMA_REQ_I2C4_TX);
    cmu->DMA2_CH10_14_REQ =
        // uart2
        CMU_DMA2_CH10_REQ_IDX(CMU_DMA_REQ_UART2_RX) | CMU_DMA2_CH11_REQ_IDX(CMU_DMA_REQ_UART2_TX) |
        // flash1
        CMU_DMA2_CH12_REQ_IDX(CMU_DMA_REQ_FLS1) |
        // null
        CMU_DMA2_CH13_REQ_IDX(CMU_DMA_REQ_CODEC_RX3) |
        // null
        CMU_DMA2_CH14_REQ_IDX(CMU_DMA_REQ_NULL);
    cmu->DMA1_CH15_REQ =
        // null
        SET_BITFIELD(cmu->DMA1_CH15_REQ, CMU_DMA2_CH15_REQ_IDX, CMU_DMA_REQ_NULL);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_periph_dma_cfg1_req_init(void)
{
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_periph_dma_cfg2_req_init(void)
{
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_periph_dma_cfg3_req_init(void)
{
    // DMA channel config
    cmu->DMA0_CH0_4_REQ =
        // sdmmc
        CMU_DMA0_CH0_REQ_IDX(CMU_DMA_REQ_FLS0) | CMU_DMA0_CH1_REQ_IDX(CMU_DMA_REQ_CODEC_RX) |
        // spi
        CMU_DMA0_CH2_REQ_IDX(CMU_DMA_REQ_CODEC_TX) | CMU_DMA0_CH3_REQ_IDX(CMU_DMA_REQ_CODEC_TX2) |
        // uart0
        CMU_DMA0_CH4_REQ_IDX(CMU_DMA_REQ_UART0_RX);
    cmu->DMA0_CH5_9_REQ =
        // uart0
        CMU_DMA0_CH5_REQ_IDX(CMU_DMA_REQ_UART0_TX) |
        // uart1
        CMU_DMA0_CH6_REQ_IDX(CMU_DMA_REQ_UART1_RX) | CMU_DMA0_CH7_REQ_IDX(CMU_DMA_REQ_UART1_TX) |
        // uart2
        CMU_DMA0_CH8_REQ_IDX(CMU_DMA_REQ_UART2_RX) |
        // uart2
        CMU_DMA0_CH9_REQ_IDX(CMU_DMA_REQ_UART2_TX);
    cmu->DMA0_CH10_14_REQ =
        // jpeg
        CMU_DMA0_CH10_REQ_IDX(CMU_DMA_REQ_JPEG_PIX) | CMU_DMA0_CH11_REQ_IDX(CMU_DMA_REQ_SDMMC0) |
        // i2c0
        CMU_DMA0_CH12_REQ_IDX(CMU_DMA_REQ_I2C0_RX) |
        // i2c0
        CMU_DMA0_CH13_REQ_IDX(CMU_DMA_REQ_I2C0_TX) |
        // i2c1
        CMU_DMA0_CH14_REQ_IDX(CMU_DMA_REQ_I2C1_RX);
    cmu->DMA0_CH15_REQ =
        // i2c1
        SET_BITFIELD(cmu->DMA0_CH15_REQ, CMU_DMA0_CH15_REQ_IDX, CMU_DMA_REQ_I2C1_TX);
    cmu->DMA1_CH0_4_REQ =
        // spilcd
        CMU_DMA1_CH0_REQ_IDX(CMU_DMA_REQ_SPILCD1_RX) | CMU_DMA1_CH1_REQ_IDX(CMU_DMA_REQ_SPILCD1_TX) |
        // null
        CMU_DMA1_CH2_REQ_IDX(CMU_DMA_REQ_CODEC_RX2) | CMU_DMA1_CH3_REQ_IDX(CMU_DMA_REQ_CODEC_TX2) |
        // null
        CMU_DMA1_CH4_REQ_IDX(CMU_DMA_REQ_CODEC_RX3);
    cmu->DMA1_CH5_9_REQ =
        // null
        CMU_DMA1_CH5_REQ_IDX(CMU_DMA_REQ_CODEC_TX3) |
        // null
        CMU_DMA1_CH6_REQ_IDX(CMU_DMA_REQ_UART0_RX) | CMU_DMA1_CH7_REQ_IDX(CMU_DMA_REQ_UART0_TX) |
        // null
        CMU_DMA1_CH8_REQ_IDX(CMU_DMA_REQ_NULL) | CMU_DMA1_CH9_REQ_IDX(CMU_DMA_REQ_NULL);
    cmu->DMA1_CH10_14_REQ =
        // null
        CMU_DMA1_CH10_REQ_IDX(CMU_DMA_REQ_NULL) | CMU_DMA1_CH11_REQ_IDX(CMU_DMA_REQ_NULL) |
        // null
        CMU_DMA1_CH12_REQ_IDX(CMU_DMA_REQ_NULL) | CMU_DMA1_CH13_REQ_IDX(CMU_DMA_REQ_NULL) |
        // null
        CMU_DMA1_CH14_REQ_IDX(CMU_DMA_REQ_NULL);
    cmu->DMA1_CH15_REQ =
        // null
        SET_BITFIELD(cmu->DMA1_CH15_REQ, CMU_DMA1_CH15_REQ_IDX, CMU_DMA_REQ_NULL);
    /* TODO: dsp use  cmu->DMA2 */
    cmu->DMA2_CH0_4_REQ =
        // codec
        CMU_DMA2_CH0_REQ_IDX(CMU_DMA_REQ_CODEC_RX) | CMU_DMA2_CH1_REQ_IDX(CMU_DMA_REQ_CODEC_TX) |
        // i2s0
        CMU_DMA2_CH2_REQ_IDX(CMU_DMA_REQ_I2S0_RX) | CMU_DMA2_CH3_REQ_IDX(CMU_DMA_REQ_I2S0_TX) |
        // i2s1
        CMU_DMA2_CH4_REQ_IDX(CMU_DMA_REQ_I2S1_RX);
    cmu->DMA2_CH5_9_REQ =
        // i2s1
        CMU_DMA2_CH5_REQ_IDX(CMU_DMA_REQ_I2S1_TX) |
#ifdef CODEC_DSD
        // dsd
        CMU_DMA2_CH6_REQ_IDX(CMU_DMA_REQ_DSD_RX) | CMU_DMA2_CH7_REQ_IDX(CMU_DMA_REQ_DSD_TX) |
#else
        // BTPCM
        CMU_DMA2_CH6_REQ_IDX(CMU_DMA_REQ_PCM_RX) | CMU_DMA2_CH7_REQ_IDX(CMU_DMA_REQ_PCM_TX) |
#endif
        // spdif
        CMU_DMA2_CH8_REQ_IDX(CMU_DMA_REQ_SPDIF0_RX) | CMU_DMA2_CH9_REQ_IDX(CMU_DMA_REQ_SPDIF0_TX);
    cmu->DMA2_CH10_14_REQ =
        // fir
        CMU_DMA2_CH10_REQ_IDX(CMU_DMA_REQ_FIR_RX) | CMU_DMA2_CH11_REQ_IDX(CMU_DMA_REQ_FIR_RX) |
        // codec
        CMU_DMA2_CH12_REQ_IDX(CMU_DMA_REQ_CODEC_RX2) |
        // codec
        CMU_DMA2_CH13_REQ_IDX(CMU_DMA_REQ_CODEC_TX2) |
        // codec
        CMU_DMA2_CH14_REQ_IDX(CMU_DMA_REQ_CODEC_RX3);
    cmu->DMA1_CH15_REQ =
        // codec
        SET_BITFIELD(cmu->DMA1_CH15_REQ, CMU_DMA2_CH15_REQ_IDX, CMU_DMA_REQ_CODEC_TX3);
}

__STATIC_FORCEINLINE void sys_wdt_nmi_irq_enable(void)
{
#if !defined(WDT_NMI_DISABLED) && !defined(ARM_CMSE)
    // Watchdog NMI setting
    uint32_t nmi;

#ifdef BTH_AS_MAIN_MCU
    nmi = SYS_WDT_NMI_SYS_WDT;
#else
    nmi = SYS_WDT_NMI_AON_WDT;
#endif
    cmu->CPU_IDLE_MSK = SET_BITFIELD(cmu->CPU_IDLE_MSK, CMU_WDT_NMI_MASK, nmi);
#endif
}

__STATIC_FORCEINLINE void sys_wdt_nmi_irq_disable(void)
{
#if !defined(WDT_NMI_DISABLED) && !defined(ARM_CMSE)
    cmu->CPU_IDLE_MSK = SET_BITFIELD(cmu->CPU_IDLE_MSK, CMU_WDT_NMI_MASK, 0);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_module_init(void)
{
    // Init AXI bus clock auto gating count
    cmu->CFG_LP_NUMBER = CMU_CFG_LP_NUMBER(0x40);
    // Init AXI bus clock div
#ifdef BUS_CLK_DIV
    axi_bus_set_div(BUS_CLK_DIV);
#endif

    // Select fast clock for all sys timers
    cmu->PERIPH_CLK |= CMU_SEL_TIMER_FAST_MASK;

    hal_pmu_security_cache_enable();

    // Init DMA request channel
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
    hal_cmu_sys_periph_dma_cfg1_req_init();
#elif defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 2)
    hal_cmu_sys_periph_dma_cfg2_req_init();
#elif defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 3)
    hal_cmu_sys_periph_dma_cfg3_req_init();
#else
    hal_cmu_sys_periph_dma_cfg0_req_init();
#endif

#ifdef NO_LPU_26M
    while (hal_cmu_sys_lpu_init(HAL_CMU_LPU_CLK_NONE) == -1);
#else
    while (hal_cmu_sys_lpu_init(HAL_CMU_LPU_CLK_26M) == -1);
#endif

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // Switch system freq to 26M
    cmu->SYS_CLK_ENABLE = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
    cmu->SYS_CLK_DISABLE = CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
    cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    __DSB();
#endif
    // Disable X2/X4/PLL
    cmu->SYS_CLK_DISABLE = CMU_EN_OSCX2_DISABLE | CMU_PU_OSCX2_DISABLE |
                           CMU_EN_OSCX4_DISABLE | CMU_PU_OSCX4_DISABLE |
                           CMU_EN_PLL_DISABLE | CMU_PU_PLL_DISABLE;
    cmu->PLL_CLK_DISABLE = CMU_EN_PLLBB_DISABLE | CMU_PU_PLLBB_DISABLE |
                           CMU_EN_PLLSYS_DISABLE | CMU_PU_PLLSYS_DISABLE |
                           CMU_EN_PLLUSB_DISABLE | CMU_PU_PLLUSB_DISABLE;

#if 1 //ndef SIMU
#ifdef SAFE_PSRAM_RESET
    cmu->CFG_FORCE_LP |= CMU_CFG_FORCE_LP_PSRAM0 | CMU_CFG_FORCE_LP_PSRAM1;
    while ((cmu->FORCE_ACK & (CMU_FORCE_ACK_PSRAM0 | CMU_FORCE_ACK_PSRAM1)) == 0) {}
#endif

    cmu->XRESET_SET = SYS_XRST_STORE | SYS_XRST_DSP0 | SYS_XRST_GPU | SYS_XRST_DMAX |
        SYS_XRST_DMA2D | SYS_XRST_DISP | SYS_XRST_DISPB | SYS_XRST_EMMC |
        SYS_XRST_CODEC | SYS_XRST_DIS_PNG | SYS_XRST_DIS_MMU |
        SYS_XRST_WF_TSF | SYS_XRST_WF_DUMP | SYS_XRST_PS1_MMU | SYS_XRST_SH |
        SYS_XRST_PSRAM00 | SYS_XRST_PSRAM01 | SYS_XRST_CRC | SYS_XRST_CHS |
        SYS_XRST_CRCCHS | SYS_XRST_QSPI |
        0;
    cmu->QRESET_SET = SYS_QRST_DISPN2D | SYS_QRST_DISTV2D | SYS_QRST_LCDC_P |
        SYS_QRST_DIS_PN | SYS_QRST_DIS_TV | SYS_QRST_DIS_PIX | SYS_QRST_DMA2D |
        SYS_QRST_DIS_QSPI | SYS_QRST_PWM0 | SYS_QRST_PWM1 | SYS_QRST_PWM2 |
        SYS_QRST_PWM3 | SYS_QRST_PCM | SYS_QRST_I2C4 | SYS_QRST_WFDMA |
#ifndef CHIP_SUBSYS_M55C1
        SYS_QRST_WDT1 |
#endif
        SYS_QRST_SCI |
#ifndef CHIP_SUBSYS_DSP
        SYS_QRST_WDT2 |
#endif
        SYS_QRST_I3C0 | SYS_QRST_CODEC | SYS_QRST_DIS_PNG |
        SYS_QRST_DIS_PIX1 | SYS_QRST_LCDC_P1 |
#if !defined(SYS_FLASH_IN_USE)
        SYS_QRST_BTH2FLS |
#endif
        0;
    cmu->URESET_SET =
#ifndef CHIP_SUBSYS_M55C1
        SYS_URST_CORE1 | SYS_URST_CORE1TCM | SYS_URST_CORE1DBG |
#endif
        SYS_URST_CP0 | SYS_URST_CP1 |
        SYS_URST_PHYDSI0 | SYS_URST_PHYDSI1 | SYS_URST_WF_TSF | SYS_URST_PPS_CAL |
        SYS_URST_EMMC32K | SYS_URST_DUMP_PC |
        SYS_URST_L2CC |
        0;
    cmu->ORESET_SET = SYS_ORST_USB | SYS_ORST_SDMMC |
#if defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_DSP)
        SYS_ORST_WDT | SYS_ORST_TIMER0 |
#elif !defined(BTH_AS_MAIN_MCU)
        // M55C0 is main mcu and uses aon_wdt
        SYS_ORST_WDT |
#endif
#ifndef CHIP_SUBSYS_M55C1
        SYS_ORST_TIMER1 |
#endif
#ifndef CHIP_SUBSYS_DSP
        SYS_ORST_TIMER2 |
#endif
        SYS_ORST_TIMER3 |
        SYS_ORST_I2C0 | SYS_ORST_I2C1 | SYS_ORST_SPI0 | SYS_ORST_SPI1 |
        SYS_ORST_UART0 | SYS_ORST_UART1 | SYS_ORST_EMMC |
        SYS_ORST_I2S0 | SYS_ORST_I2S1 | SYS_ORST_SPDIF0 |
        SYS_ORST_USB32K | SYS_ORST_DSP0 | SYS_ORST_DSP0TCM |
        SYS_ORST_GPUX1 | SYS_ORST_UART2 | SYS_ORST_I2C2 | SYS_ORST_I2C3 |
#if defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_DSP)
        SYS_ORST_CORE0 | SYS_ORST_CORE0TCM | SYS_ORST_COREROM | SYS_ORST_CORE0DBG |
#endif
#ifndef SYS_FLASH_IN_USE
        SYS_ORST_FLASH |
#endif
#ifndef PROGRAMMER
        SYS_ORST_FLASH1 |
#endif
#ifdef NO_ISPI
        SYS_ORST_SPI_ITN |
#endif
        0;
    cmu->PRESET_SET =
#if defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_M55C1) || defined(CHIP_SUBSYS_DSP)
        SYS_PRST_WDT | SYS_PRST_TIMER0 |
#elif !defined(BTH_AS_MAIN_MCU)
        // M55C0 is main mcu and uses aon_wdt
        SYS_PRST_WDT |
#endif
#ifndef CHIP_SUBSYS_M55C1
        SYS_PRST_TIMER1 | SYS_PRST_WDT1 |
#endif
#ifndef CHIP_SUBSYS_DSP
        SYS_PRST_TIMER2 | SYS_PRST_WDT2 |
#endif
        SYS_PRST_TIMER3 |
        SYS_PRST_I2C0 | SYS_PRST_I2C1 |
        SYS_PRST_SPI0 | SYS_PRST_SPI1 |
        SYS_PRST_UART0 | SYS_PRST_UART1 |
        SYS_PRST_I2S0 | SYS_PRST_I2S1 | SYS_PRST_SPDIF0 | SYS_PRST_UART2 |
        SYS_PRST_DDR | SYS_PRST_BCM | SYS_PRST_TZC | SYS_PRST_I2C2 |
        SYS_PRST_PCM | SYS_PRST_IRQCTL | SYS_PRST_PWM | SYS_PRST_TCNT |
        SYS_PRST_I2C3 | SYS_PRST_I2C4 |
        SYS_PRST_SCI |
#ifdef NO_ISPI
        SYS_PRST_SPI_ITN |
#endif
        0;
    cmu->HRESET_SET = SYS_HRST_SDMMC | SYS_HRST_USBC | SYS_HRST_USBH |
        SYS_HRST_CODEC | SYS_HRST_BCM | SYS_HRST_GPU | SYS_HRST_LCDC |
        SYS_HRST_DISPPRE | SYS_HRST_DISP | SYS_HRST_DMA2D |
        //SYS_HRST_AH2H_BTH | SYS_HRST_AH2H_BTC | SYS_HRST_AH2H_WF |
        SYS_HRST_DIS_PNG | SYS_HRST_DIS_MMU |
        SYS_HRST_I3C0 | SYS_HRST_PS_MMU |
        SYS_HRST_PSRAM0 | SYS_HRST_JPEG |
#ifndef SYS_FLASH_IN_USE
        SYS_HRST_FLASH |
#endif
#ifndef PROGRAMMER
        SYS_HRST_FLASH1 |
#endif

        0;

    cmu->XCLK_DISABLE = ~cmu->XRESET_SET;
    cmu->QCLK_DISABLE = ~cmu->QRESET_SET;
    cmu->UCLK_DISABLE = ~cmu->URESET_SET;
    cmu->OCLK_DISABLE = ~cmu->ORESET_SET;
    cmu->PCLK_DISABLE = ~cmu->PRESET_SET;
    cmu->HCLK_DISABLE = ~cmu->HRESET_SET;

#if !defined(MCU_SPI_SLAVE) && !defined(CODEC_APP)
    cmu->HRESET_SET = SYS_HRST_SPI_AHB;
    cmu->HCLK_DISABLE = SYS_HCLK_SPI_AHB;
#endif
#if defined(BTH_AS_MAIN_MCU) && !defined(BTH_USE_SYS_PERIPH)
    // Enable codec xclk (TODO: Do this when bth opening codec)
    cmu->XCLK_ENABLE = SYS_XCLK_CODEC;
    cmu->XRESET_CLR = SYS_XRST_CODEC;
#endif

    cmu->HCLK_MODE &= ~(SYS_HCLK_DMA0 | SYS_HCLK_DMA1 | SYS_HCLK_DMA2);
    cmu->PCLK_MODE &= ~SYS_PCLK_CMU;

    //cmu->HCLK_MODE = 0;
    //cmu->PCLK_MODE = SYS_PCLK_UART0 | SYS_PCLK_UART1;
    //cmu->OCLK_MODE = 0;

    uint32_t cache_mask = RF3_SLP_M55C1_CACHE | RF3_SLP_M55_L2CC;
    cmu->REG_RAM_CFG2 = (cmu->REG_RAM_CFG2 & ~(CMU_RF3_DSLP0(cache_mask) |
        CMU_RF3_DSLP1(cache_mask))) |
        CMU_RF3_SD0(cache_mask) | CMU_RF3_SD1(cache_mask);

#ifdef SAFE_PSRAM_RESET
    cmu->CFG_FORCE_LP &= ~(CMU_CFG_FORCE_LP_PSRAM0 | CMU_CFG_FORCE_LP_PSRAM1);
#endif
#endif

    sys_wdt_nmi_irq_enable();

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_USE_SYS_PERIPH)
    // Not to check bus idle status, not to check M55C0 or M55C1 or DSP sleep status
    cmu->CPU_IDLE_MSK = (cmu->CPU_IDLE_MSK & ~CMU_BUS_DEEPSLEEP_MASK) | CMU_CPU_IDLE_MASK | CMU_CPUC1_IDLE_MASK | CMU_DSP_IDLE_MASK;
#else
    // Check M55 sleep status and bus idle status, but not to check M55C1 or DSP sleep status
    // (even when M55C1 or DSP are active, for their sleep states are entirely controlled by M55C0)
    cmu->CPU_IDLE_MSK = (cmu->CPU_IDLE_MSK & ~CMU_CPU_IDLE_MASK) | CMU_CPUC1_IDLE_MASK | CMU_DSP_IDLE_MASK | CMU_BUS_DEEPSLEEP_MASK;
#endif

    cmu->CFG_CG_DSP &= ~CMU_CFG_BYPASS_AUTO_CG_DSP_CORE0;
#if 1
    cmu->AXI_MANUAL_CLK = 0;
    cmu->M55_NIC = CMU_CFG_LP_ENABLE_DSP |
                CMU_CFG_LP_ENABLE_CODEC |
                CMU_CFG_LP_ENABLE_AHB_S |
                CMU_CLK_EN_M55_NIC0_MASK |
                CMU_CLK_EN_M55_NIC1_MASK |
                CMU_CACTIVE_M55_NIC0_MASK |
                CMU_CACTIVE_M55_NIC1_MASK |
                CMU_CLK_EN_M55_S0_MASK |
                CMU_CLK_EN_M55_S1_MASK |
                CMU_CLK_EN_DSP_C0_MASK |
                CMU_CLK_EN_DSP_C1_MASK;
#else
    cmu->AXI_MANUAL_CLK = ~0;
    cmu->CFG_LP_ENABLE = 0;
#endif

#if 0
    cmu->AXI_MANUAL_CLK |= CMU_MANUAL_EN_PSRAM_MC;
    cmu->CFG_LP_ENABLE &= ~CMU_CFG_LP_ENABLE_PSRAM_MC;
#endif
}

#if !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_DSP) || defined(CHIP_SUBSYS_WIFI))
void hal_cmu_wdt_sleep(void)
{
    sys_wdt_nmi_irq_disable();
}

void hal_cmu_wdt_wakeup(void)
{
    sys_wdt_nmi_irq_enable();
}
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_init_axi_pll_selection(void)
{
    hal_cmu_axi_sys_select_pll(hal_cmu_get_axi_sys_pll());
    hal_cmu_axi_audio_select_pll(AUDIO_PLL_SEL);
}

#if !defined(BTH_AS_MAIN_MCU) && (defined(ARM_CMSE) || defined(ARM_CMNS))
int TZ_hal_cmu_axi_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

int TZ_hal_cmu_axi_pll_disable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
int TZ_hal_cmu_axi_pll_enable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return hal_cmu_axi_pll_enable(pll, user);
}

__attribute__((cmse_nonsecure_entry))
int TZ_hal_cmu_axi_pll_disable_S(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
    return hal_cmu_axi_pll_disable(pll, user);
}
#endif
#endif

#ifndef CHIP_SUBSYS_BTH
BOOT_TEXT_FLASH_LOC
#endif
int hal_cmu_axi_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
#if !defined(BTH_AS_MAIN_MCU) && defined(ARM_CMNS)
    return TZ_hal_cmu_axi_pll_enable_S(pll, user);
#else // BTH_AS_MAIN_MCU || !ARM_CMNS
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

    if (pll == HAL_CMU_PLL_BB) {
        pu_val = CMU_PU_PLLBB_ENABLE;
        en_val = CMU_EN_PLLBB_ENABLE;
    } else if (pll == HAL_CMU_PLL_SYS) {
        pu_val = CMU_PU_PLLSYS_ENABLE;
        en_val = CMU_EN_PLLSYS_ENABLE;
    } else if (pll == HAL_CMU_PLL_USB) {
        pu_val = CMU_PU_PLLUSB_ENABLE;
        en_val = CMU_EN_PLLUSB_ENABLE;
    } else {
        return 3;
    }

    lock = int_lock();
#ifdef RC_CLK_ENABLE
    uint32_t k;

    for (k = 0; k < ARRAY_SIZE(axi_pll_user_map); k++) {
        if (axi_pll_user_map[k]) {
            break;
        }
    }
    if (k >= ARRAY_SIZE(axi_pll_user_map)) {
        hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_AXI_PLL);
        if (axi_rc_enabled) {
            hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);
        }
    }
#endif
    if (axi_pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
        cmu->PLL_CLK_ENABLE = pu_val;
        // Wait at least 10us for clock ready
        hal_sys_timer_delay_us(20);
    }
    if (user < HAL_CMU_PLL_USER_QTY) {
        axi_pll_user_map[pll] |= (1 << user);
    }
    int_unlock(lock);

    start = hal_sys_timer_get();
    timeout = HAL_CMU_PLL_LOCKED_TIMEOUT;
    do {
        if (cmu->PLL_CLK_ENABLE & en_val) {
            break;
        }
    } while ((hal_sys_timer_get() - start) < timeout);

    cmu->PLL_CLK_ENABLE = en_val;
    return 0;
#endif // BTH_AS_MAIN_MCU || !ARM_CMNS
}

#ifndef CHIP_SUBSYS_BTH
int hal_cmu_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
    __attribute__((alias("hal_cmu_axi_pll_enable")));
#endif

int hal_cmu_axi_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
{
#if !defined(BTH_AS_MAIN_MCU) && defined(ARM_CMNS)
    return TZ_hal_cmu_axi_pll_disable_S(pll, user);
#else // BTH_AS_MAIN_MCU || !ARM_CMNS
    uint32_t pu_val;
    uint32_t en_val;
    uint32_t lock;

    if (pll >= HAL_CMU_PLL_QTY) {
        return 1;
    }
    if (user >= HAL_CMU_PLL_USER_QTY && user != HAL_CMU_PLL_USER_ALL) {
        return 2;
    }

    if (pll == HAL_CMU_PLL_BB) {
        pu_val = CMU_PU_PLLBB_DISABLE;
        en_val = CMU_EN_PLLBB_DISABLE;
    } else if (pll == HAL_CMU_PLL_SYS) {
        pu_val = CMU_PU_PLLSYS_DISABLE;
        en_val = CMU_EN_PLLSYS_DISABLE;
    } else if (pll == HAL_CMU_PLL_USB) {
        pu_val = CMU_PU_PLLUSB_DISABLE;
        en_val = CMU_EN_PLLUSB_DISABLE;
    } else {
        return 3;
    }

    lock = int_lock();
    if (user < HAL_CMU_PLL_USER_ALL) {
        axi_pll_user_map[pll] &= ~(1 << user);
    }
    if (axi_pll_user_map[pll] == 0 || user == HAL_CMU_PLL_USER_ALL) {
        cmu->PLL_CLK_DISABLE = en_val;
        cmu->PLL_CLK_DISABLE = pu_val;
    }
#ifdef RC_CLK_ENABLE
    uint32_t k;

    for (k = 0; k < ARRAY_SIZE(axi_pll_user_map); k++) {
        if (axi_pll_user_map[k]) {
            break;
        }
    }
    if (k >= ARRAY_SIZE(axi_pll_user_map)) {
        hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_AXI_PLL);
    }
#endif
    int_unlock(lock);

    return 0;
#endif // BTH_AS_MAIN_MCU || !ARM_CMNS
}

#ifndef CHIP_SUBSYS_BTH
int hal_cmu_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user)
    __attribute__((alias("hal_cmu_axi_pll_disable")));
#endif

#if defined(BTH_AS_MAIN_MCU) || !defined(ARM_CMNS)
SRAM_TEXT_LOC
uint32_t hal_cmu_axi_get_audio_pll_in_use(void)
{
    uint32_t map = 0;

    if (AUDIO_PLL_SEL == HAL_CMU_PLL_SYS &&
            (axi_pll_user_map[HAL_CMU_PLL_SYS] & (1 << HAL_CMU_PLL_USER_AUD))) {
        map |= (1 << HAL_CMU_PLL_SYS);
    }
#ifndef BTC_USE_BBPLL
    if (AUDIO_PLL_SEL == HAL_CMU_PLL_BB &&
            (axi_pll_user_map[HAL_CMU_PLL_BB] & (1 << HAL_CMU_PLL_USER_AUD))) {
        map |= (1 << HAL_CMU_PLL_BB);
    }
#endif

    return map;
}
#endif

#ifdef BTH_AS_MAIN_MCU
BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_osc_x2_enable(int pu_on)
{
    if (pu_on) {
#ifdef DIG_OSC_X2_ENABLE
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_X2_DIG_ENABLE;
        aoncmu->CLK_SELECT |= AON_CMU_SEL_OSCX2_DIG;
#else
        cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE;
        // x2 has been enabled by BTH
#endif
    }
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX2_ENABLE;
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_axi_osc_x4_enable(int pu_on)
{
#ifdef ANA_26M_X4_ENABLE
    if (pu_on) {
        cmu->SYS_CLK_ENABLE = CMU_PU_OSCX4_ENABLE;
    }
    // x2 is derived from x4, and x2 has been enabled
    cmu->SYS_CLK_ENABLE = CMU_EN_OSCX4_ENABLE;
#endif
}

#if defined(RC_CLK_ENABLE)
void hal_cmu_axi_acquire_x2_x4(void)
{
    if (axi_rst_map == 0) {
        return;
    }
#ifdef ANA_26M_X4_ENABLE
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE | CMU_PU_OSCX4_ENABLE;
#else
    cmu->SYS_CLK_ENABLE = CMU_PU_OSCX2_ENABLE;
#endif
    // x2/x4 has been enabled by BTH
}

void hal_cmu_axi_release_x2_x4(void)
{
    if (axi_rst_map == 0) {
        return;
    }
    cmu->SYS_CLK_DISABLE = CMU_PU_OSCX2_DISABLE | CMU_PU_OSCX4_DISABLE;
}
#endif
#endif

void hal_cmu_axi_low_freq_mode_enable(enum HAL_CMU_AXI_FREQ_T old_freq, enum HAL_CMU_AXI_FREQ_T new_freq)
{
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_AXI_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (axi_rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (axi_rc_enabled) {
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
        pll = hal_cmu_get_axi_sys_pll();
        hal_cmu_axi_pll_disable(pll, HAL_CMU_PLL_USER_SYS);
    }
}

#if !defined(CHIP_SUBSYS_BTH) && !defined(NO_CMU_INIT)
void hal_cmu_low_freq_mode_enable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
    __attribute__((alias("hal_cmu_axi_low_freq_mode_enable")));
#endif

void hal_cmu_axi_low_freq_mode_disable(enum HAL_CMU_AXI_FREQ_T old_freq, enum HAL_CMU_AXI_FREQ_T new_freq)
{
    enum HAL_CMU_PLL_T pll;
    enum HAL_CMU_AXI_FREQ_T low_freq;

#if defined(RC_CLK_ENABLE) && !defined(AUD_PLL_DOUBLE)
    if (axi_rc_enabled) {
        return;
    }
#endif

#if defined(RC_CLK_ENABLE) && defined(AUD_PLL_DOUBLE)
    if (axi_rc_enabled) {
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
        pll = hal_cmu_get_axi_sys_pll();
        hal_cmu_axi_pll_enable(pll, HAL_CMU_PLL_USER_SYS);
    }
}

#if !defined(CHIP_SUBSYS_BTH) && !defined(NO_CMU_INIT)
void hal_cmu_low_freq_mode_disable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq)
    __attribute__((alias("hal_cmu_axi_low_freq_mode_disable")));
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(BTH_AS_MAIN_MCU)
static enum HAL_CMU_AXI_FREQ_T hal_axifreq_revise_freq(enum HAL_CMU_AXI_FREQ_T freq)
{
    if (freq == HAL_CMU_AXI_FREQ_32K) {
        freq = HAL_CMU_AXI_FREQ_24M;
    }
    return freq;
}

int hal_cmu_axi_freq_req(enum HAL_CMU_AXI_FREQ_USER_T user, enum HAL_CMU_AXI_FREQ_T freq)
{
    uint32_t lock;
    enum HAL_CMU_AXI_FREQ_T cur_freq;
    enum HAL_CMU_AXI_FREQ_T real_freq;
    enum HAL_CMU_AXI_FREQ_T real_cur_freq;
    int i;

    if (user >= HAL_CMU_AXI_FREQ_USER_QTY) {
        return 1;
    }
    if (freq >= HAL_CMU_AXI_FREQ_QTY) {
        return 2;
    }

    lock = int_lock();

    cur_freq = hal_cmu_axi_freq_get();

    axifreq_per_user[user] = freq;

    if (freq == cur_freq) {
        axi_top_user = user;
    } else if (freq > cur_freq) {
        axi_top_user = user;
        real_freq = hal_axifreq_revise_freq(freq);
        real_cur_freq = hal_axifreq_revise_freq(cur_freq);
        // It is possible that revised freq <= revised cur_freq (e.g., when cur_freq=32K)
        if (real_freq != real_cur_freq) {
            pmu_axi_freq_config(real_freq);
#ifdef ULTRA_LOW_POWER
            // Enable PLL if required
            hal_cmu_axi_low_freq_mode_disable(real_cur_freq, real_freq);
#endif
            hal_cmu_axi_sys_set_freq(real_freq);
        }
    } else /* if (freq < cur_freq) */ {
        if (axi_top_user == user || axi_top_user == HAL_CMU_AXI_FREQ_USER_QTY) {
            if (axi_top_user == user) {
                freq = axifreq_per_user[0];
                user = 0;
                for (i = 1; i < HAL_CMU_AXI_FREQ_USER_QTY; i++) {
                    if (freq < axifreq_per_user[i]) {
                        freq = axifreq_per_user[i];
                        user = i;
                    }
                }
            }
            axi_top_user = user;
            if (freq != cur_freq) {
                real_freq = hal_axifreq_revise_freq(freq);
                real_cur_freq = hal_axifreq_revise_freq(cur_freq);
                // It is possible that revised freq >= revised cur_freq (e.g., when freq=32K)
                if (real_freq != real_cur_freq) {
                    hal_cmu_axi_sys_set_freq(real_freq);
#ifdef ULTRA_LOW_POWER
                    // Disable PLL if capable
                    hal_cmu_axi_low_freq_mode_enable(real_cur_freq, real_freq);
#endif
                    pmu_axi_freq_config(real_freq);
                }
            }
        }
    }

    int_unlock(lock);

    return 0;
}

enum HAL_CMU_AXI_FREQ_T hal_cmu_axi_freq_get(void)
{
    if (axi_top_user < HAL_CMU_AXI_FREQ_USER_QTY) {
        return axifreq_per_user[axi_top_user];
    } else {
        return HAL_CMU_AXI_FREQ_32K;
    }
}
#endif

#ifndef NO_CMU_INIT
#if !(defined(BTH_AS_MAIN_MCU) || defined(CHIP_SUBSYS_BTH))
void hal_cmu_force_sys_pll_div(uint32_t div)
{
    //force_axi_sys_div = div;
}
#endif

int hal_cmu_axi_sys_set_freq(enum HAL_CMU_AXI_FREQ_T freq)
{
    uint32_t enable;
    uint32_t disable;
    int div;
    POSSIBLY_UNUSED uint32_t sub_div;
    uint32_t lock;

    if (freq >= HAL_CMU_AXI_FREQ_QTY) {
        return 1;
    }

#ifdef LOW_SYS_FREQ
    cmu_axi_sys_freq = freq;
#endif

    div = -1;
    sub_div = 3;

    switch (freq) {
    case HAL_CMU_AXI_FREQ_32K:
        enable = CMU_SEL_OSCX2_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_OSC_2_SYS_DISABLE | CMU_SEL_OSC_4_SYS_DISABLE |
            CMU_SEL_SLOW_SYS_DISABLE | CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_OSC_8_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
        break;
    case HAL_CMU_AXI_FREQ_3M:
#if defined(LOW_SYS_FREQ) && defined(LOW_SYS_FREQ_3P25M)
        enable = CMU_SEL_OSC_8_SYS_ENABLE | CMU_SEL_OSC_4_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_SLOW_SYS_DISABLE |
            CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_RCX8_SYS_DISABLE;
        break;
#endif
    case HAL_CMU_AXI_FREQ_6M:
#ifdef LOW_SYS_FREQ
        enable = CMU_SEL_OSC_4_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_OSC_8_SYS_DISABLE | CMU_SEL_SLOW_SYS_DISABLE |
            CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_RCX8_SYS_DISABLE;
        break;
#endif
    case HAL_CMU_AXI_FREQ_12M:
#ifdef LOW_SYS_FREQ
        enable = CMU_SEL_OSC_2_SYS_ENABLE | CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE |
            CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_RCX8_SYS_DISABLE;
        break;
#endif
    case HAL_CMU_AXI_FREQ_15M:
    case HAL_CMU_AXI_FREQ_18M:
    case HAL_CMU_AXI_FREQ_21M:
    case HAL_CMU_AXI_FREQ_24M:
        if (freq == HAL_CMU_AXI_FREQ_15M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_AXI_FREQ_18M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_AXI_FREQ_21M) {
            sub_div = 2;
        }
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_OSC_2_SYS_DISABLE |
            CMU_SEL_FAST_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_RCX8_SYS_DISABLE;
        break;
    case HAL_CMU_AXI_FREQ_30M:
    case HAL_CMU_AXI_FREQ_36M:
    case HAL_CMU_AXI_FREQ_42M:
    case HAL_CMU_AXI_FREQ_48M:
        if (freq == HAL_CMU_AXI_FREQ_30M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_AXI_FREQ_36M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_AXI_FREQ_42M) {
            sub_div = 2;
        }
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE | CMU_SEL_FAST_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_PLL_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_RCX8_SYS_DISABLE;
        break;
    case HAL_CMU_AXI_FREQ_60M:
    case HAL_CMU_AXI_FREQ_72M:
    case HAL_CMU_AXI_FREQ_84M:
    case HAL_CMU_AXI_FREQ_96M:
        if (freq == HAL_CMU_AXI_FREQ_60M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_AXI_FREQ_72M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_AXI_FREQ_84M) {
            sub_div = 2;
        }
#ifdef OSC_26M_X4_AUD2BB
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_FAST_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_OSCX2_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
            CMU_SEL_PLL_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
        break;
#else
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_RSTN_DIV_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE | CMU_SEL_PLL_SYS_ENABLE;
        disable = CMU_BYPASS_DIV_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
#ifdef AUD_PLL_DOUBLE
        div = 2;
#else
        div = 0;
#endif
        break;
#endif
    case HAL_CMU_AXI_FREQ_120M:
    case HAL_CMU_AXI_FREQ_144M:
    case HAL_CMU_AXI_FREQ_168M:
    case HAL_CMU_AXI_FREQ_192M:
#ifndef AUD_PLL_DOUBLE
    default:
#endif
        if (freq == HAL_CMU_AXI_FREQ_120M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_AXI_FREQ_144M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_AXI_FREQ_168M) {
            sub_div = 2;
        }
#ifdef RC_CLK_ENABLE
        if (axi_rc_enabled) {
            enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_FAST_SYS_ENABLE | CMU_SEL_RCX8_SYS_ENABLE;
            disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_OSCX2_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE |
                CMU_SEL_PLL_SYS_DISABLE;
            break;
        }
#endif
#ifdef AUD_PLL_DOUBLE
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_RSTN_DIV_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE | CMU_SEL_PLL_SYS_ENABLE;
        disable = CMU_BYPASS_DIV_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
        div = 0;
#else
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE | CMU_BYPASS_DIV_SYS_ENABLE | CMU_SEL_PLL_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
#endif
        break;
#ifdef AUD_PLL_DOUBLE
    case HAL_CMU_AXI_FREQ_240M:
    case HAL_CMU_AXI_FREQ_290M:
    case HAL_CMU_AXI_FREQ_340M:
    case HAL_CMU_AXI_FREQ_390M:
    default:
        if (freq == HAL_CMU_AXI_FREQ_240M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_AXI_FREQ_290M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_AXI_FREQ_340M) {
            sub_div = 2;
        }
        enable = CMU_SEL_SLOW_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE | CMU_BYPASS_DIV_SYS_ENABLE | CMU_SEL_PLL_SYS_ENABLE;
        disable = CMU_RSTN_DIV_SYS_DISABLE | CMU_SEL_RCX8_SYS_DISABLE;
        break;
#endif
    };

#if 0
#if !(defined(BTH_AS_MAIN_MCU) || defined(CHIP_SUBSYS_BTH))
    uint8_t cur_sys_div = force_axi_sys_div;
    if (cur_sys_div) {
        if (cur_sys_div == 1) {
            enable = (enable & ~CMU_RSTN_DIV_SYS_ENABLE) | CMU_BYPASS_DIV_SYS_ENABLE;
            disable = (disable & ~CMU_BYPASS_DIV_SYS_DISABLE) | CMU_RSTN_DIV_SYS_DISABLE;
        } else {
            div = cur_sys_div - 2;
            enable = (enable & ~CMU_BYPASS_DIV_SYS_ENABLE) | CMU_RSTN_DIV_SYS_ENABLE;
            disable = (disable & ~CMU_RSTN_DIV_SYS_DISABLE) | CMU_BYPASS_DIV_SYS_DISABLE;
        }
    }
#endif
#endif

    lock = int_lock();
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_SYS_GT, sub_div);
    if (div >= 0) {
        cmu->SYS_DIV = SET_BITFIELD(cmu->SYS_DIV, CMU_CFG_DIV_SYS, div);
    }
    int_unlock(lock);

    if (enable & CMU_SEL_PLL_SYS_ENABLE) {
        cmu->SYS_CLK_ENABLE = CMU_RSTN_DIV_SYS_ENABLE;
        if (enable & CMU_BYPASS_DIV_SYS_ENABLE) {
            cmu->SYS_CLK_ENABLE = CMU_BYPASS_DIV_SYS_ENABLE;
        } else {
            cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
        }
    }
    cmu->SYS_CLK_ENABLE = enable;
    if (enable & CMU_SEL_PLL_SYS_ENABLE) {
        cmu->SYS_CLK_DISABLE = disable;
    } else {
        cmu->SYS_CLK_DISABLE = disable & ~(CMU_RSTN_DIV_SYS_DISABLE | CMU_BYPASS_DIV_SYS_DISABLE);
        cmu->SYS_CLK_DISABLE = CMU_BYPASS_DIV_SYS_DISABLE;
        cmu->SYS_CLK_DISABLE = CMU_RSTN_DIV_SYS_DISABLE;
    }

    return 0;
}

#if !defined(CHIP_SUBSYS_BTH) && !defined(NO_CMU_INIT)
int hal_cmu_sys_set_freq(enum HAL_CMU_AXI_FREQ_T freq) __attribute__((alias("hal_cmu_axi_sys_set_freq")));
#endif
#endif // !NO_CMU_INIT

enum HAL_CMU_AXI_FREQ_T BOOT_TEXT_SRAM_LOC hal_cmu_axi_sys_get_freq(void)
{
    uint32_t sys_clk;
    uint32_t div;

    sys_clk = cmu->SYS_CLK_ENABLE;

    if (sys_clk & CMU_SEL_RCX8_SYS_ENABLE) {
        return HAL_CMU_AXI_FREQ_192M;
    } else if (sys_clk & CMU_SEL_PLL_SYS_ENABLE) {
        if (sys_clk & CMU_BYPASS_DIV_SYS_ENABLE) {
            return HAL_CMU_AXI_FREQ_192M;
        } else {
            div = GET_BITFIELD(cmu->SYS_DIV, CMU_CFG_DIV_SYS);
            if (div == 0) {
                return HAL_CMU_AXI_FREQ_96M;
            } else if (div == 1) {
                // (div == 1): 64M
                return HAL_CMU_AXI_FREQ_78M;
            } else {
                // (div == 2): 48M
                // (div == 3): 38M
                return HAL_CMU_AXI_FREQ_48M;
            }
        }
    } else if ((sys_clk & (CMU_SEL_FAST_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE)) ==
            (CMU_SEL_FAST_SYS_ENABLE)) {
        return HAL_CMU_AXI_FREQ_96M;
    } else if ((sys_clk & (CMU_SEL_FAST_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE)) ==
            (CMU_SEL_FAST_SYS_ENABLE | CMU_SEL_OSCX2_SYS_ENABLE)) {
        return HAL_CMU_AXI_FREQ_48M;
    } else if (sys_clk & CMU_SEL_SLOW_SYS_ENABLE) {
        return HAL_CMU_AXI_FREQ_24M;
    } else {
        return HAL_CMU_AXI_FREQ_32K;
    }
}

#ifndef CHIP_SUBSYS_BTH
enum HAL_CMU_AXI_FREQ_T hal_cmu_sys_get_freq(void) __attribute__((alias("hal_cmu_axi_sys_get_freq")));
#endif

#if !defined(CHIP_SUBSYS_BTH) || (defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH))
uint32_t hal_cmu_axi_sys_get_freq_value(void)
{
    enum HAL_CMU_AXI_FREQ_T freq;
    uint32_t clk;

#if defined(CHIP_SUBSYS_BTH)
    freq = hal_cmu_axi_freq_get();
#else
    freq = hal_sysfreq_get();
#endif

    switch (freq) {
    case HAL_CMU_AXI_FREQ_6M:
        clk = 6 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_12M:
        clk = 12 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_15M:
        clk = 15 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_18M:
        clk = 18 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_21M:
        clk = 21 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_26M:
        clk = 24 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_30M:
        clk = 30 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_36M:
        clk = 36 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_42M:
        clk = 42 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_52M:
        clk = 48 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_60M:
        clk = 60 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_72M:
        clk = 72 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_84M:
        clk = 84 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_104M:
        clk = 96 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_120M:
        clk = 120 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_144M:
        clk = 144 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_168M:
        clk = 168 * 1000 * 1000;
        break;
    case HAL_CMU_AXI_FREQ_208M:
        clk = 192 * 1000 * 1000;
        break;
    default:
        ASSERT(false, "CPU FREQ OUTRANGE, freq level:%d", freq);
        break;
    }

    return clk;
}

#ifndef CHIP_SUBSYS_BTH
uint32_t hal_cmu_sys_get_freq_value(void) __attribute__((alias("hal_cmu_axi_sys_get_freq_value")));
#endif
#endif

enum HAL_CMU_PLL_T BOOT_TEXT_FLASH_LOC hal_cmu_get_axi_sys_pll(void)
{
    enum HAL_CMU_PLL_T sys;

#ifdef SYS_USE_USBPLL
    sys = HAL_CMU_PLL_USB;
#elif defined(SYS_USE_BBPLL)
    sys = HAL_CMU_PLL_BB;
#else
    sys = HAL_CMU_PLL_SYS;
#if defined(MCU_HIGH_PERFORMANCE_MODE) && !defined(__AUDIO_RESAMPLE__)
#error "AUDIO_RESAMPLE should be used with MCU_HIGH_PERFORMANCE_MODE"
#endif
#endif

    return sys;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_axi_sys_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t lock;
    uint8_t sel;

    if (pll == HAL_CMU_PLL_BB) {
        sel = 0;
    } else if (pll == HAL_CMU_PLL_SYS) {
        sel = 1;
    } else if (pll == HAL_CMU_PLL_USB) {
        sel = 3;
    } else {
        return 1;
    }

    lock = int_lock();
    // For PLL clock selection
    cmu->UART_CLK = SET_BITFIELD(cmu->UART_CLK, CMU_SEL_PLLSRC_SYS, sel);
    int_unlock(lock);

    return 0;
}

#ifndef CHIP_SUBSYS_BTH
int hal_cmu_sys_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_axi_sys_select_pll")));
#endif

void hal_cmu_psram_clock_enable(void)
{
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_PSRAM0X2_ENABLE | AON_CMU_EN_CLK_PSRAM0D2_ENABLE;
    aoncmu->OCLK_ENABLE = AON_OCLK_PSRAM0;
    aoncmu->OCLK_ENABLE;
    __DSB();
    cmu->HCLK_ENABLE = SYS_HCLK_PSRAM0;
    cmu->XCLK_ENABLE = SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    cmu->XCLK_ENABLE;
    __DSB();
    aoncmu->ORESET_CLR = AON_ORST_PSRAM0;
    aoncmu->ORESET_CLR;
    __DSB();
    cmu->HRESET_CLR = SYS_HRST_PSRAM0 | SYS_HRST_PS_MMU;
    cmu->XRESET_CLR = SYS_XRST_PSRAM00 | SYS_XRST_PSRAM01;
    cmu->XRESET_CLR;
    __DSB();
    aoncmu->OCLK_MODE &= ~AON_OCLK_PSRAM0;
    cmu->XCLK_MODE &= ~SYS_XCLK_PSRAM00;
    __DSB();
}

void hal_cmu_psram_clock_disable(void)
{
    cmu->HRESET_SET = SYS_HRST_PSRAM0 | SYS_HRST_PS_MMU;
    cmu->XRESET_SET = SYS_XRST_PSRAM00 | SYS_XRST_PSRAM01;
    cmu->QRESET_SET;
    aoncmu->ORESET_SET = AON_ORST_PSRAM0;
    aoncmu->ORESET_SET;
    __DSB();
    cmu->HCLK_DISABLE = SYS_HCLK_PSRAM0;
    cmu->XCLK_DISABLE = SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    aoncmu->OCLK_DISABLE = AON_OCLK_PSRAM0;
    __DSB();
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_PSRAM0X2_DISABLE | AON_CMU_EN_CLK_PSRAM0D2_DISABLE;
}

void hal_cmu_psram_soft_reset(void)
{
    uint32_t lock;

    lock = int_lock();
    cmu->CFG_FORCE_LP |= CMU_CFG_FORCE_LP_PSRAM0 | CMU_CFG_FORCE_LP_PSRAM1;
    int_unlock(lock);
    while ((cmu->FORCE_ACK & (CMU_FORCE_ACK_PSRAM0 | CMU_FORCE_ACK_PSRAM1)) == 0) {}

    cmu->HRESET_SET = SYS_HRST_PSRAM0;
    cmu->XRESET_SET = SYS_XRST_PSRAM00 | SYS_XRST_PSRAM01;
    cmu->QRESET_SET;
    aoncmu->ORESET_SET = AON_ORST_PSRAM0;
    aoncmu->ORESET_SET;
    __DSB();
    hal_sys_timer_delay_us(2);
    aoncmu->ORESET_CLR = AON_ORST_PSRAM0;
    aoncmu->ORESET_CLR;
    __DSB();
    cmu->HRESET_CLR = SYS_HRST_PSRAM0;
    cmu->XRESET_CLR = SYS_XRST_PSRAM00 | SYS_XRST_PSRAM01;
    cmu->XRESET_CLR;
    __DSB();

    lock = int_lock();
    cmu->CFG_FORCE_LP &= ~(CMU_CFG_FORCE_LP_PSRAM0 | CMU_CFG_FORCE_LP_PSRAM1);
    int_unlock(lock);
}

int hal_cmu_psram_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t lock;

    if (pll != HAL_CMU_PLL_BB && pll != HAL_CMU_PLL_SYS) {
        return 1;
    }

    lock = int_lock();
    if (pll == HAL_CMU_PLL_BB) {
        aoncmu->AON_CLK &= ~AON_CMU_SEL_PLLSRC_PSRAM0;
    } else {
        aoncmu->AON_CLK |= AON_CMU_SEL_PLLSRC_PSRAM0;
    }
    int_unlock(lock);

    return 0;
}

static void hal_cmu_psram_pll_enable(void)
{
    enum HAL_CMU_PLL_T mem;

    mem = MEM_PLL_SEL;
    hal_cmu_psram_select_pll(mem);
    hal_cmu_axi_pll_enable(mem, HAL_CMU_PLL_USER_PSRAM0);
}

static void hal_cmu_psram_pll_disable(void)
{
    enum HAL_CMU_PLL_T mem;

    mem = MEM_PLL_SEL;
    hal_cmu_axi_pll_disable(mem, HAL_CMU_PLL_USER_PSRAM0);
}

int hal_cmu_psram_set_freq(enum HAL_CMU_FREQ_T freq)
{
    uint32_t mask;
    uint32_t val;
    uint32_t prev_en;
    uint32_t lock;
    bool clk_en;
#ifdef RC_CLK_ENABLE
    uint32_t enable;
    uint32_t disable;
#endif

    if (freq >= HAL_CMU_FREQ_QTY) {
        return 1;
    }

    mask = AON_CMU_SEL_PLL_PSRAM0 | AON_CMU_SEL_PSRAM0_OSCX2 |
        AON_CMU_SEL_PSRAM0_OSCX4 | AON_CMU_SEL_RCX8_PSRAM0 |
        AON_CMU_SEL_PSRAM0_OSCD2 | AON_CMU_SEL_PSRAM0_OSCD4;
    val = 0;
#ifdef RC_CLK_ENABLE
    enable = 0;
    disable = CMU_SEL_RCX8_SYS_DISABLE;
#endif

    if (freq <= HAL_CMU_FREQ_6M) {
        val = AON_CMU_SEL_PSRAM0_OSCD2 | AON_CMU_SEL_PSRAM0_OSCD4;
    } else if (freq <= HAL_CMU_FREQ_12M) {
        val = AON_CMU_SEL_PSRAM0_OSCD2;
    } else if (freq <= HAL_CMU_FREQ_24M) {
    } else if (freq <= HAL_CMU_FREQ_48M) {
        val = AON_CMU_SEL_PSRAM0_OSCX2;
    } else {
#ifdef RC_CLK_ENABLE
        if (axi_rc_enabled) {
            if (freq <= HAL_CMU_FREQ_96M) {
                val = AON_CMU_SEL_PSRAM0_OSCX4;
            } else if (freq <= HAL_CMU_FREQ_208M) {
                val = AON_CMU_SEL_RCX8_PSRAM0;
                enable = CMU_SEL_RCX8_SYS_ENABLE;
                disable = 0;
            } else {
                val = AON_CMU_SEL_PLL_PSRAM0;
            }
        } else
#endif
        {
#ifdef OSC_26M_X4_AUD2BB
            if (freq <= HAL_CMU_FREQ_96M) {
                val = AON_CMU_SEL_PSRAM0_OSCX4;
            } else
#endif
            {
                // NOTE: PLL-DIV is set in SYSPLL or BBPLL analog divider
                val = AON_CMU_SEL_PLL_PSRAM0;
            }
        }
    }

#ifdef RC_CLK_ENABLE
    if (enable) {
        cmu->SYS_CLK_ENABLE = enable;
    }
    if (disable) {
        cmu->SYS_CLK_DISABLE = disable;
    }
#endif
    clk_en = !!(aoncmu->OCLK_DISABLE & AON_OCLK_PSRAM0);
    if (clk_en) {
        cmu->HCLK_DISABLE = SYS_HCLK_PSRAM0;
        cmu->XCLK_DISABLE = SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
        aoncmu->OCLK_DISABLE = AON_OCLK_PSRAM0;
        aoncmu->OCLK_DISABLE;
        __DSB();
    }
    prev_en = aoncmu->AON_CLK;
    if ((val & AON_CMU_SEL_PLL_PSRAM0) && (prev_en & AON_CMU_SEL_PLL_PSRAM0) == 0) {
        hal_cmu_psram_pll_enable();
    }

    lock = int_lock();
    aoncmu->AON_CLK = (aoncmu->AON_CLK & ~mask) | val;
    int_unlock(lock);
    aoncmu->AON_CLK;
    __DSB();

    if (clk_en) {
        aoncmu->OCLK_ENABLE = AON_OCLK_PSRAM0;
        cmu->HCLK_ENABLE = SYS_HCLK_PSRAM0;
        cmu->XCLK_ENABLE = SYS_XCLK_PSRAM00 | SYS_XCLK_PSRAM01;
    }
    __DSB();
    if ((val & AON_CMU_SEL_PLL_PSRAM0) == 0 && (prev_en & AON_CMU_SEL_PLL_PSRAM0)) {
        hal_cmu_psram_pll_disable();
    }
    return 0;
}
int hal_cmu_mem_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_psram_set_freq")));

void hal_cmu_psram_dll_clock_enable(void)
{
    aoncmu->PSRAM_PHY_CFG0 |= AON_CMU_REG_PSRAM_DLL_CK_RDY;
    aoncmu->PSRAM_PHY_CFG1 |= AON_CMU_REG_PSRAM_DLL_CK_RDY_DR;
}

void hal_cmu_psram_dll_clock_disable(void)
{
    aoncmu->PSRAM_PHY_CFG0 &= ~AON_CMU_REG_PSRAM_DLL_CK_RDY;
    aoncmu->PSRAM_PHY_CFG1 |= AON_CMU_REG_PSRAM_DLL_CK_RDY_DR;
}

void hal_cmu_psram_dll_reset_set(void)
{
    aoncmu->PSRAM_PHY_CFG0 = AON_CMU_REG_PSRAM_DLL_RESETB;
    aoncmu->PSRAM_PHY_CFG1 |= AON_CMU_REG_PSRAM_DLL_RESETB_DR;
}

void hal_cmu_psram_dll_reset_clear(void)
{
    aoncmu->PSRAM_PHY_CFG0 &= ~AON_CMU_REG_PSRAM_DLL_RESETB;
    aoncmu->PSRAM_PHY_CFG1 |= AON_CMU_REG_PSRAM_DLL_RESETB_DR;
}

void hal_cmu_psram_phy_init(int dual)
{
    hal_cmu_psram_phy_wakeup(dual);
}

void hal_cmu_psram_phy_bypass_cfg(void)
{
    aoncmu->PSRAM_PHY_CFG0 = 0;

    aoncmu->PSRAM_PHY_CFG1 = AON_CMU_REG_PSRAM_LDO_PU_DR | AON_CMU_REG_PSRAM_PU_DVDD_DR |
        AON_CMU_REG_PSRAM_PU_VCORE_DR | AON_CMU_REG_PSRAM_PU_DVDD2_DR | AON_CMU_REG_PSRAM_PU_VCORE2_DR;
}

void hal_cmu_psram_phy_sleep(void)
{
    aoncmu->PSRAM_PHY_CFG0 = AON_CMU_REG_PSRAM_PU_CEB | AON_CMU_REG_PSRAM_PU_CEB2;

    aoncmu->PSRAM_PHY_CFG1 = AON_CMU_REG_PSRAM_PHY_P2S_BYPASS_DR | AON_CMU_REG_PSRAM_PHY_ANA_BYPASS_DR |
        AON_CMU_REG_PSRAM_PHY_P2S_BYPASS2_DR | AON_CMU_REG_PSRAM_PHY_ANA_BYPASS2_DR | AON_CMU_REG_PSRAM_LDO_PU_DR|
        AON_CMU_REG_PSRAM_LDO_PRECHARGE_DR | AON_CMU_REG_PSRAM_PU_AVDDQ_DR | AON_CMU_REG_PSRAM_PU_DVDD_DR |
        AON_CMU_REG_PSRAM_PU_VCORE_DR | AON_CMU_REG_PSRAM_PU_CEB_DR | AON_CMU_REG_PSRAM_PAD_EN_SEL_DR |
        AON_CMU_REG_PSRAM_PU_AVDDQ2_DR | AON_CMU_REG_PSRAM_PU_DVDD2_DR | AON_CMU_REG_PSRAM_PU_VCORE2_DR |
        AON_CMU_REG_PSRAM_PU_CEB2_DR | AON_CMU_REG_PSRAM_PAD_EN_SEL2_DR | AON_CMU_REG_PSRAM_DLL_CK_RDY_DR |
        AON_CMU_REG_PSRAM_DLL_RESETB_DR | AON_CMU_REG_PSRAM_PHY_RSTN_DR | AON_CMU_REG_PSRAM_PHY_RSTN2_DR;
}

void hal_cmu_psram_phy_wakeup(int dual)
{
    aoncmu->PSRAM_PHY_CFG0 = AON_CMU_REG_PSRAM_PU_VCORE;
    if (dual) {
        aoncmu->PSRAM_PHY_CFG0 |= AON_CMU_REG_PSRAM_PU_VCORE2;
    }

    aoncmu->PSRAM_PHY_CFG1 = AON_CMU_REG_PSRAM_LDO_PU_DR | AON_CMU_REG_PSRAM_PU_DVDD_DR | AON_CMU_REG_PSRAM_PU_VCORE_DR;
    if (dual) {
        aoncmu->PSRAM_PHY_CFG1 |= (AON_CMU_REG_PSRAM_PU_DVDD2_DR | AON_CMU_REG_PSRAM_PU_VCORE2_DR);
    }
}

void hal_cmu_psram_auto_lp_cfg_set(void)
{
}

void hal_cmu_psram_auto_lp_cfg_clear(void)
{
}

uint32_t hal_cmu_axi_clock_set_mode(enum HAL_CMU_AXI_CLK_ID_T id, uint32_t manual)
{
    uint32_t ret;

    if (id >= HAL_CMU_AXI_CLK_QTY)
        return 1;

    ret = cmu->AXI_MANUAL_CLK;
    if (manual) {
        cmu->AXI_MANUAL_CLK = ret | (1 << id);
    } else {
        cmu->AXI_MANUAL_CLK = ret & ~(1 << id);
    }
    __DSB();
    return (ret & (1 << id));
}

SRAM_TEXT_LOC
uint32_t hal_cmu_axi_clock_mode_all_manual(void)
{
    uint32_t ret = cmu->AXI_MANUAL_CLK;
    cmu->AXI_MANUAL_CLK = ~0UL;
    return ret;
}

SRAM_TEXT_LOC
void hal_cmu_axi_clock_mode_restore(uint32_t val)
{
    cmu->AXI_MANUAL_CLK = val;
}

#ifdef CORE_SLEEP_POWER_DOWN
SRAM_TEXT_LOC
void save_sys_cmu_regs(struct SAVED_CMU_REGS_T *sav)
{
    sav->HCLK_ENABLE            = cmu->HCLK_ENABLE;
    sav->PCLK_ENABLE            = cmu->PCLK_ENABLE;
    sav->OCLK_ENABLE            = cmu->OCLK_ENABLE;
    sav->HCLK_MODE              = cmu->HCLK_MODE;
    sav->PCLK_MODE              = cmu->PCLK_MODE;
    sav->OCLK_MODE              = cmu->OCLK_MODE;
    sav->REG_RAM_CFG0           = cmu->REG_RAM_CFG0;
    sav->HRESET_CLR             = cmu->HRESET_CLR;
    sav->PRESET_CLR             = cmu->PRESET_CLR;
    sav->ORESET_CLR             = cmu->ORESET_CLR;
    sav->M55C1_WAKEUP_MASK0     = cmu->M55C1_WAKEUP_MASK0;
    sav->MCU_TIMER              = cmu->MCU_TIMER;
    sav->SLEEP                  = cmu->SLEEP;
    sav->PERIPH_CLK             = cmu->PERIPH_CLK;
    sav->SYS_CLK_ENABLE         = cmu->SYS_CLK_ENABLE;
    sav->DMA0_CH15_REQ          = cmu->DMA0_CH15_REQ;
    sav->REG_RAM_CFG1           = cmu->REG_RAM_CFG1;
    sav->UART_CLK               = cmu->UART_CLK;
    sav->I2C_CLK                = cmu->I2C_CLK;
    sav->SYS2WIFI_INTMASK0      = cmu->SYS2WIFI_INTMASK0;
    sav->SYS2WIFI_INTMASK1      = cmu->SYS2WIFI_INTMASK1;
    sav->WAKEUP_CLK_CFG         = cmu->WAKEUP_CLK_CFG;
    sav->BT_STAMP_STATUS        = cmu->BT_STAMP_STATUS;
    sav->SYS_DIV                = cmu->SYS_DIV;
    sav->M55C1_WAKEUP_MASK1     = cmu->M55C1_WAKEUP_MASK1;
    sav->SYS2BTH_INTMASK0       = cmu->SYS2BTH_INTMASK0;
    sav->SYS2BTH_INTMASK1       = cmu->SYS2BTH_INTMASK1;
    sav->BT_TRIG_STATUS         = cmu->BT_TRIG_STATUS;
    sav->PLL_CLK_ENABLE         = cmu->PLL_CLK_ENABLE;
    sav->SYS2BTH_IRQ_RX_STATUS  = cmu->SYS2BTH_IRQ_RX_STATUS;
    sav->MISC                   = cmu->MISC;
    sav->MISC_0F8               = cmu->MISC_0F8;
    sav->SYS2WIFI_INTMASK3      = cmu->SYS2WIFI_INTMASK3;
    sav->DSI_CLK_ENABLE         = cmu->DSI_CLK_ENABLE;
    sav->M55C1_WAKEUP_MASK2     = cmu->M55C1_WAKEUP_MASK2;
    sav->I2S0_CLK               = cmu->I2S0_CLK;
    sav->I2S1_CLK               = cmu->I2S1_CLK;
    sav->REG_RAM_CFG2           = cmu->REG_RAM_CFG2;
    sav->M55_TCM_CFG            = cmu->M55_TCM_CFG;
    sav->PWM01_CLK              = cmu->PWM01_CLK;
    sav->PWM23_CLK              = cmu->PWM23_CLK;
    sav->M55_CODEC_OBS0         = cmu->M55_CODEC_OBS0;
    sav->M55_GPIO_OBS0          = cmu->M55_GPIO_OBS0;
    sav->LCDC_CLK               = cmu->LCDC_CLK;
    sav->SYS2BTC_INTMASK0       = cmu->SYS2BTC_INTMASK0;
    sav->SYS2BTC_INTMASK1       = cmu->SYS2BTC_INTMASK1;
    sav->AXI_MANUAL_CLK         = cmu->AXI_MANUAL_CLK;
    sav->DSP_WAKEUP_MASK0       = cmu->DSP_WAKEUP_MASK0;
    sav->DSP_WAKEUP_MASK1       = cmu->DSP_WAKEUP_MASK1;
    sav->DSP_WAKEUP_MASK2       = cmu->DSP_WAKEUP_MASK2;
    sav->QCLK_ENABLE            = cmu->QCLK_ENABLE;
    sav->QCLK_MODE              = cmu->QCLK_MODE;
    sav->QRESET_CLR             = cmu->QRESET_CLR;
    sav->XCLK_ENABLE            = cmu->XCLK_ENABLE;
    sav->XCLK_MODE              = cmu->XCLK_MODE;
    sav->XRESET_CLR             = cmu->XRESET_CLR;
    sav->SYS2BTH_INTMASK3       = cmu->SYS2BTH_INTMASK3;
    sav->CPU_IDLE_MSK           = cmu->CPU_IDLE_MSK;
    sav->M55_COREPACCEPT        = cmu->M55_COREPACCEPT;
    sav->CFG_LP_ENABLE          = cmu->CFG_LP_ENABLE;
    sav->CFG_FORCE_LP           = cmu->CFG_FORCE_LP;
    sav->CFG_BYPASS_CLKEN       = cmu->CFG_BYPASS_CLKEN;
    sav->CFG_LP_NUMBER          = cmu->CFG_LP_NUMBER;
    sav->FORCE_ACK              = cmu->FORCE_ACK;
    sav->DMA2_CH0_4_REQ         = cmu->DMA2_CH0_4_REQ;
    sav->DMA2_CH5_9_REQ         = cmu->DMA2_CH5_9_REQ;
    sav->DMA2_CH10_14_REQ       = cmu->DMA2_CH10_14_REQ;
    sav->M55C1_COREPACCEPT      = cmu->M55C1_COREPACCEPT;
    sav->SYS2WIFI_INTMASK2      = cmu->SYS2WIFI_INTMASK2;
    sav->SYS2BTH_INTMASK2       = cmu->SYS2BTH_INTMASK2;
    sav->SYS2BTC_INTMASK2       = cmu->SYS2BTC_INTMASK2;
    sav->WAKEUP_MASK2           = cmu->WAKEUP_MASK2;
    sav->L2CC_CFG               = cmu->L2CC_CFG;
    sav->CPU_IDLE_GATE          = cmu->CPU_IDLE_GATE;
    sav->SYS2BTC_INTMASK3       = cmu->SYS2BTC_INTMASK3;
    sav->M55C1_TCM_CFG          = cmu->M55C1_TCM_CFG;
    sav->REG_RAM_CFG3           = cmu->REG_RAM_CFG3;
    sav->SPI_SLV_CFG            = cmu->SPI_SLV_CFG;
    sav->TIMER_TRIG_SEL         = cmu->TIMER_TRIG_SEL;
    sav->WAKEUP_MASK3           = cmu->WAKEUP_MASK3;
    sav->DSP_WAKEUP_MASK3       = cmu->DSP_WAKEUP_MASK3;
    sav->BECO_CFG               = cmu->BECO_CFG;
    sav->L2CC_BASE              = cmu->L2CC_BASE;
    sav->I2S_MCLK               = cmu->I2S_MCLK;
    sav->I3C_CLK                = cmu->I3C_CLK;
    sav->CFG_CG_DSP             = cmu->CFG_CG_DSP;
    sav->REG_RAM_CFG4           = cmu->REG_RAM_CFG4;
    sav->M55_NIC                = cmu->M55_NIC;
    sav->UCLK_ENABLE            = cmu->UCLK_ENABLE;
    sav->UCLK_MODE              = cmu->UCLK_MODE;
    sav->URESET_CLR             = cmu->URESET_CLR;
    sav->PVT_SYS                = cmu->PVT_SYS;
    sav->PVT_DSP                = cmu->PVT_DSP;
    sav->PVT_NPU                = cmu->PVT_NPU;
    sav->PVT_SEL                = cmu->PVT_SEL;
    sav->DMA0_CH0_4_REQ         = cmu->DMA0_CH0_4_REQ;
    sav->DMA0_CH5_9_REQ         = cmu->DMA0_CH5_9_REQ;
    sav->DMA0_CH10_14_REQ       = cmu->DMA0_CH10_14_REQ;
    sav->DMA1_CH0_4_REQ         = cmu->DMA1_CH0_4_REQ;
    sav->DMA1_CH5_9_REQ         = cmu->DMA1_CH5_9_REQ;
    sav->DMA1_CH10_14_REQ       = cmu->DMA1_CH10_14_REQ;
    sav->DMA1_CH15_REQ          = cmu->DMA1_CH15_REQ;
    sav->M55C1_WAKEUP_MASK3     = cmu->M55C1_WAKEUP_MASK3;
    sav->NPU_COREQREQN          = cmu->NPU_COREQREQN;
    sav->CLKEN_MASK             = cmu->CLKEN_MASK;
    sav->MMU_ENTRY[0]           = cmu->MMU_ENTRY[0];
    sav->MMU_ENTRY[1]           = cmu->MMU_ENTRY[1];
    sav->MMU_ENTRY[2]           = cmu->MMU_ENTRY[2];
    sav->MMU_ENTRY[3]           = cmu->MMU_ENTRY[3];
    sav->MMU_ENTRY[4]           = cmu->MMU_ENTRY[4];
    sav->MMU_ENTRY[5]           = cmu->MMU_ENTRY[5];
    sav->MMU_ENTRY[6]           = cmu->MMU_ENTRY[6];
    sav->MMU_ENTRY[7]           = cmu->MMU_ENTRY[7];
    sav->SH_OTP                 = cmu->SH_OTP;
    sav->DMA3_CH0_4_REQ         = cmu->DMA3_CH0_4_REQ;
    sav->DMA3_CH5_9_REQ         = cmu->DMA3_CH5_9_REQ;
    sav->DMA3_CH10_14_REQ       = cmu->DMA3_CH10_14_REQ;
}

SRAM_TEXT_LOC
void restore_sys_cmu_regs(const struct SAVED_CMU_REGS_T *sav)
{
    cmu->HRESET_SET             = ~sav->HRESET_CLR;
    cmu->PRESET_SET             = ~sav->PRESET_CLR;
    cmu->ORESET_SET             = ~sav->ORESET_CLR;
    cmu->QRESET_SET             = ~sav->QRESET_CLR;
    cmu->XRESET_SET             = ~sav->XRESET_CLR;
    cmu->URESET_SET             = ~sav->URESET_CLR;
    cmu->HCLK_DISABLE           = ~sav->HCLK_ENABLE;
    cmu->PCLK_DISABLE           = ~sav->PCLK_ENABLE;
    cmu->OCLK_DISABLE           = ~sav->OCLK_ENABLE;
    cmu->QCLK_DISABLE           = ~sav->QCLK_ENABLE;
    cmu->XCLK_DISABLE           = ~sav->XCLK_ENABLE;
    cmu->UCLK_DISABLE           = ~sav->UCLK_ENABLE;
    cmu->SYS_CLK_DISABLE        = ~sav->SYS_CLK_ENABLE;
    cmu->PLL_CLK_DISABLE        = ~sav->PLL_CLK_ENABLE;
    cmu->DSI_CLK_DISABLE        = ~sav->DSI_CLK_ENABLE;

    cmu->HCLK_ENABLE            = sav->HCLK_ENABLE;
    cmu->PCLK_ENABLE            = sav->PCLK_ENABLE;
    cmu->OCLK_ENABLE            = sav->OCLK_ENABLE;
    cmu->HCLK_MODE              = sav->HCLK_MODE;
    cmu->PCLK_MODE              = sav->PCLK_MODE;
    cmu->OCLK_MODE              = sav->OCLK_MODE;
    cmu->REG_RAM_CFG0           = sav->REG_RAM_CFG0;
    cmu->HRESET_CLR             = sav->HRESET_CLR;
    cmu->PRESET_CLR             = sav->PRESET_CLR;
    cmu->ORESET_CLR             = sav->ORESET_CLR;
    cmu->M55C1_WAKEUP_MASK0     = sav->M55C1_WAKEUP_MASK0;
    cmu->MCU_TIMER              = sav->MCU_TIMER;
    cmu->SLEEP                  = sav->SLEEP;
    cmu->PERIPH_CLK             = sav->PERIPH_CLK;
    cmu->SYS_CLK_ENABLE         = sav->SYS_CLK_ENABLE;
    cmu->DMA0_CH15_REQ          = sav->DMA0_CH15_REQ;
    cmu->REG_RAM_CFG1           = sav->REG_RAM_CFG1;
    cmu->UART_CLK               = sav->UART_CLK;
    cmu->I2C_CLK                = sav->I2C_CLK;
    cmu->SYS2WIFI_INTMASK0      = sav->SYS2WIFI_INTMASK0;
    cmu->SYS2WIFI_INTMASK1      = sav->SYS2WIFI_INTMASK1;
    cmu->WAKEUP_CLK_CFG         = sav->WAKEUP_CLK_CFG;
    cmu->BT_STAMP_STATUS        = sav->BT_STAMP_STATUS;
    cmu->SYS_DIV                = sav->SYS_DIV;
    cmu->M55C1_WAKEUP_MASK1     = sav->M55C1_WAKEUP_MASK1;
    cmu->SYS2BTH_INTMASK0       = sav->SYS2BTH_INTMASK0;
    cmu->SYS2BTH_INTMASK1       = sav->SYS2BTH_INTMASK1;
    cmu->BT_TRIG_STATUS         = sav->BT_TRIG_STATUS;
    cmu->PLL_CLK_ENABLE         = sav->PLL_CLK_ENABLE;
    cmu->SYS2BTH_IRQ_RX_STATUS  = sav->SYS2BTH_IRQ_RX_STATUS;
    cmu->MISC                   = sav->MISC;
    cmu->MISC_0F8               = sav->MISC_0F8;
    cmu->SYS2WIFI_INTMASK3      = sav->SYS2WIFI_INTMASK3;
    cmu->DSI_CLK_ENABLE         = sav->DSI_CLK_ENABLE;
    cmu->M55C1_WAKEUP_MASK2     = sav->M55C1_WAKEUP_MASK2;
    cmu->I2S0_CLK               = sav->I2S0_CLK;
    cmu->I2S1_CLK               = sav->I2S1_CLK;
    cmu->REG_RAM_CFG2           = sav->REG_RAM_CFG2;
    cmu->M55_TCM_CFG            = sav->M55_TCM_CFG;
    cmu->PWM01_CLK              = sav->PWM01_CLK;
    cmu->PWM23_CLK              = sav->PWM23_CLK;
    cmu->M55_CODEC_OBS0         = sav->M55_CODEC_OBS0;
    cmu->M55_GPIO_OBS0          = sav->M55_GPIO_OBS0;
    cmu->LCDC_CLK               = sav->LCDC_CLK;
    cmu->SYS2BTC_INTMASK0       = sav->SYS2BTC_INTMASK0;
    cmu->SYS2BTC_INTMASK1       = sav->SYS2BTC_INTMASK1;
    cmu->AXI_MANUAL_CLK         = sav->AXI_MANUAL_CLK;
    cmu->DSP_WAKEUP_MASK0       = sav->DSP_WAKEUP_MASK0;
    cmu->DSP_WAKEUP_MASK1       = sav->DSP_WAKEUP_MASK1;
    cmu->DSP_WAKEUP_MASK2       = sav->DSP_WAKEUP_MASK2;
    cmu->QCLK_ENABLE            = sav->QCLK_ENABLE;
    cmu->QCLK_MODE              = sav->QCLK_MODE;
    cmu->QRESET_CLR             = sav->QRESET_CLR;
    cmu->XCLK_ENABLE            = sav->XCLK_ENABLE;
    cmu->XCLK_MODE              = sav->XCLK_MODE;
    cmu->XRESET_CLR             = sav->XRESET_CLR;
    cmu->SYS2BTH_INTMASK3       = sav->SYS2BTH_INTMASK3;
    cmu->CPU_IDLE_MSK           = sav->CPU_IDLE_MSK;
    cmu->M55_COREPACCEPT        = sav->M55_COREPACCEPT;
    cmu->CFG_LP_ENABLE          = sav->CFG_LP_ENABLE;
    cmu->CFG_FORCE_LP           = sav->CFG_FORCE_LP;
    cmu->CFG_BYPASS_CLKEN       = sav->CFG_BYPASS_CLKEN;
    cmu->CFG_LP_NUMBER          = sav->CFG_LP_NUMBER;
    cmu->FORCE_ACK              = sav->FORCE_ACK;
    cmu->DMA2_CH0_4_REQ         = sav->DMA2_CH0_4_REQ;
    cmu->DMA2_CH5_9_REQ         = sav->DMA2_CH5_9_REQ;
    cmu->DMA2_CH10_14_REQ       = sav->DMA2_CH10_14_REQ;
    cmu->M55C1_COREPACCEPT      = sav->M55C1_COREPACCEPT;
    cmu->SYS2WIFI_INTMASK2      = sav->SYS2WIFI_INTMASK2;
    cmu->SYS2BTH_INTMASK2       = sav->SYS2BTH_INTMASK2;
    cmu->SYS2BTC_INTMASK2       = sav->SYS2BTC_INTMASK2;
    cmu->WAKEUP_MASK2           = sav->WAKEUP_MASK2;
    cmu->L2CC_CFG               = sav->L2CC_CFG;
    cmu->CPU_IDLE_GATE          = sav->CPU_IDLE_GATE;
    cmu->SYS2BTC_INTMASK3       = sav->SYS2BTC_INTMASK3;
    cmu->M55C1_TCM_CFG          = sav->M55C1_TCM_CFG;
    cmu->REG_RAM_CFG3           = sav->REG_RAM_CFG3;
    cmu->SPI_SLV_CFG            = sav->SPI_SLV_CFG;
    cmu->TIMER_TRIG_SEL         = sav->TIMER_TRIG_SEL;
    cmu->WAKEUP_MASK3           = sav->WAKEUP_MASK3;
    cmu->DSP_WAKEUP_MASK3       = sav->DSP_WAKEUP_MASK3;
    cmu->BECO_CFG               = sav->BECO_CFG;
    cmu->L2CC_BASE              = sav->L2CC_BASE;
    cmu->I2S_MCLK               = sav->I2S_MCLK;
    cmu->I3C_CLK                = sav->I3C_CLK;
    cmu->CFG_CG_DSP             = sav->CFG_CG_DSP;
    cmu->REG_RAM_CFG4           = sav->REG_RAM_CFG4;
    cmu->M55_NIC                = sav->M55_NIC;
    cmu->UCLK_ENABLE            = sav->UCLK_ENABLE;
    cmu->UCLK_MODE              = sav->UCLK_MODE;
    cmu->URESET_CLR             = sav->URESET_CLR;
    cmu->PVT_SYS                = sav->PVT_SYS;
    cmu->PVT_DSP                = sav->PVT_DSP;
    cmu->PVT_NPU                = sav->PVT_NPU;
    cmu->PVT_SEL                = sav->PVT_SEL;
    cmu->DMA0_CH0_4_REQ         = sav->DMA0_CH0_4_REQ;
    cmu->DMA0_CH5_9_REQ         = sav->DMA0_CH5_9_REQ;
    cmu->DMA0_CH10_14_REQ       = sav->DMA0_CH10_14_REQ;
    cmu->DMA1_CH0_4_REQ         = sav->DMA1_CH0_4_REQ;
    cmu->DMA1_CH5_9_REQ         = sav->DMA1_CH5_9_REQ;
    cmu->DMA1_CH10_14_REQ       = sav->DMA1_CH10_14_REQ;
    cmu->DMA1_CH15_REQ          = sav->DMA1_CH15_REQ;
    cmu->M55C1_WAKEUP_MASK3     = sav->M55C1_WAKEUP_MASK3;
    cmu->NPU_COREQREQN          = sav->NPU_COREQREQN;
    cmu->CLKEN_MASK             = sav->CLKEN_MASK;
    cmu->MMU_ENTRY[0]           = sav->MMU_ENTRY[0];
    cmu->MMU_ENTRY[1]           = sav->MMU_ENTRY[1];
    cmu->MMU_ENTRY[2]           = sav->MMU_ENTRY[2];
    cmu->MMU_ENTRY[3]           = sav->MMU_ENTRY[3];
    cmu->MMU_ENTRY[4]           = sav->MMU_ENTRY[4];
    cmu->MMU_ENTRY[5]           = sav->MMU_ENTRY[5];
    cmu->MMU_ENTRY[6]           = sav->MMU_ENTRY[6];
    cmu->MMU_ENTRY[7]           = sav->MMU_ENTRY[7];
    cmu->SH_OTP                 = sav->SH_OTP;
    cmu->DMA3_CH0_4_REQ         = sav->DMA3_CH0_4_REQ;
    cmu->DMA3_CH5_9_REQ         = sav->DMA3_CH5_9_REQ;
    cmu->DMA3_CH10_14_REQ       = sav->DMA3_CH10_14_REQ;
}
#endif // CORE_SLEEP_POWER_DOWN

#endif // !CHIP_SUBSYS_BTH || BTH_AS_MAIN_MCU

SYS_FLASH_CFG_LOC
int hal_cmu_sys_flash0_set_freq(enum HAL_CMU_FREQ_T freq)
{
    uint32_t lock;
    uint32_t enable;
    uint32_t disable;
    bool clk_en;
    int div = -1;
    if (freq >= HAL_CMU_FREQ_QTY) {
        return 1;
    }
    if (freq <= HAL_CMU_FREQ_24M) {
        enable = 0;
        disable = CMU_SEL_OSCX2_FLS0_DISABLE | CMU_SEL_OSCX4_FLS0_DISABLE |
            CMU_SEL_PLL_FLS0_DISABLE | CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE |
            CMU_SEL_RCX8_FLS0_DISABLE;
    } else if (freq <= HAL_CMU_FREQ_48M) {
        enable = CMU_SEL_OSCX2_FLS0_ENABLE;
        disable = CMU_SEL_OSCX4_FLS0_DISABLE | CMU_SEL_PLL_FLS0_DISABLE |
            CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE |
            CMU_SEL_RCX8_FLS0_DISABLE;
    } else {
#ifdef RC_CLK_ENABLE
        if (axi_rc_enabled) {
            if (freq <= HAL_CMU_FREQ_96M) {
                enable = CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = CMU_SEL_PLL_FLS0_DISABLE | CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE |
                    CMU_SEL_RCX8_FLS0_DISABLE;
            } else {
                enable = CMU_SEL_OSCX4_FLS0_ENABLE | CMU_SEL_RCX8_FLS0_ENABLE;
                disable = CMU_SEL_PLL_FLS0_DISABLE | CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE;
            }
        } else
#endif
        {
            if (freq <= HAL_CMU_FREQ_78M) {
#if defined(OSC_26M_X4_AUD2BB) && !defined(FREQ_78M_USE_PLL)
                enable = CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = CMU_SEL_PLL_FLS0_DISABLE | CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE |
                    CMU_SEL_RCX8_FLS0_DISABLE;
#else
                enable = CMU_SEL_PLL_FLS0_ENABLE | CMU_RSTN_DIV_FLS0_ENABLE;
                disable = CMU_BYPASS_DIV_FLS0_DISABLE | CMU_SEL_RCX8_FLS0_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 3;
#else
                div = 1;
#endif
#endif
            } else if (freq <= HAL_CMU_FREQ_96M) {
#ifdef OSC_26M_X4_AUD2BB
                enable = CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = CMU_SEL_PLL_FLS0_DISABLE | CMU_RSTN_DIV_FLS0_DISABLE | CMU_BYPASS_DIV_FLS0_DISABLE |
                    CMU_SEL_RCX8_FLS0_DISABLE;
#else
                enable = CMU_SEL_PLL_FLS0_ENABLE | CMU_RSTN_DIV_FLS0_ENABLE;
                disable = CMU_BYPASS_DIV_FLS0_DISABLE | CMU_SEL_RCX8_FLS0_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 2;
#else
                div = 0;
#endif
#endif
#ifdef AUD_PLL_DOUBLE
            } else if (freq <= HAL_CMU_FREQ_192M) {
                enable = CMU_SEL_PLL_FLS0_ENABLE | CMU_RSTN_DIV_FLS0_ENABLE;
                disable = CMU_BYPASS_DIV_FLS0_DISABLE | CMU_SEL_RCX8_FLS0_DISABLE;
                if (freq <= HAL_CMU_FREQ_144M) {
                    div = 1;
                } else {
                    div = 0;
                }
#endif
            } else {
                enable = CMU_SEL_PLL_FLS0_ENABLE | CMU_BYPASS_DIV_FLS0_ENABLE;
                disable = CMU_RSTN_DIV_FLS0_DISABLE | CMU_SEL_RCX8_FLS0_DISABLE;
            }
        }
    }
    clk_en = !!(cmu->OCLK_DISABLE & SYS_OCLK_FLASH);
    if (clk_en) {
        cmu->OCLK_DISABLE = SYS_OCLK_FLASH;
        cmu->HCLK_DISABLE = SYS_HCLK_FLASH;
        cmu->HCLK_DISABLE;
        __DSB();
    }
    if (div >= 0) {
        lock = int_lock();
        cmu->SYS_DIV = SET_BITFIELD(cmu->SYS_DIV, CMU_CFG_DIV_FLS0, div);
        int_unlock(lock);
    }
    cmu->SYS_CLK_ENABLE = enable;
    cmu->SYS_CLK_DISABLE = disable;
    if (clk_en) {
        cmu->HCLK_ENABLE = SYS_HCLK_FLASH;
        cmu->OCLK_ENABLE = SYS_OCLK_FLASH;
    }
    cmu->SYS_CLK_ENABLE;
    __DSB();
    return 0;
}

int hal_cmu_sys_flash1_set_freq(enum HAL_CMU_FREQ_T freq)
{
    uint32_t lock;
    uint32_t enable;
    uint32_t disable;
    bool clk_en;
    int div = -1;
    if (freq >= HAL_CMU_FREQ_QTY) {
        return 1;
    }
    if (freq <= HAL_CMU_FREQ_24M) {
        enable = 0;
        disable = CMU_SEL_OSCX2_FLS1_DISABLE | CMU_SEL_OSCX4_FLS1_DISABLE |
            CMU_SEL_PLL_FLS1_DISABLE | CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE |
            CMU_SEL_RCX8_FLS1_DISABLE;
    } else if (freq <= HAL_CMU_FREQ_48M) {
        enable = CMU_SEL_OSCX2_FLS1_ENABLE;
        disable = CMU_SEL_OSCX4_FLS1_DISABLE | CMU_SEL_PLL_FLS1_DISABLE |
            CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE |
            CMU_SEL_RCX8_FLS1_DISABLE;
    } else {
#ifdef RC_CLK_ENABLE
        if (axi_rc_enabled) {
            if (freq <= HAL_CMU_FREQ_96M) {
                enable = CMU_SEL_OSCX4_FLS1_ENABLE;
                disable = CMU_SEL_PLL_FLS1_DISABLE | CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE |
                    CMU_SEL_RCX8_FLS1_DISABLE;
            } else {
                enable = CMU_SEL_OSCX4_FLS1_ENABLE | CMU_SEL_RCX8_FLS1_ENABLE;
                disable = CMU_SEL_PLL_FLS1_DISABLE | CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE;
            }
        } else
#endif
        {
            if (freq <= HAL_CMU_FREQ_78M) {
#if defined(OSC_26M_X4_AUD2BB) && !defined(FREQ_78M_USE_PLL)
                enable = CMU_SEL_OSCX4_FLS1_ENABLE;
                disable = CMU_SEL_PLL_FLS1_DISABLE | CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE |
                    CMU_SEL_RCX8_FLS1_DISABLE;
#else
                enable = CMU_SEL_PLL_FLS1_ENABLE | CMU_RSTN_DIV_FLS1_ENABLE;
                disable = CMU_BYPASS_DIV_FLS1_DISABLE | CMU_SEL_RCX8_FLS1_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 3;
#else
                div = 1;
#endif
#endif
            } else if (freq <= HAL_CMU_FREQ_96M) {
#ifdef OSC_26M_X4_AUD2BB
                enable = CMU_SEL_OSCX4_FLS1_ENABLE;
                disable = CMU_SEL_PLL_FLS1_DISABLE | CMU_RSTN_DIV_FLS1_DISABLE | CMU_BYPASS_DIV_FLS1_DISABLE |
                    CMU_SEL_RCX8_FLS1_DISABLE;
#else
                enable = CMU_SEL_PLL_FLS1_ENABLE | CMU_RSTN_DIV_FLS1_ENABLE;
                disable = CMU_BYPASS_DIV_FLS1_DISABLE | CMU_SEL_RCX8_FLS1_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 2;
#else
                div = 0;
#endif
#endif
#ifdef AUD_PLL_DOUBLE
            } else if (freq <= HAL_CMU_FREQ_192M) {
                enable = CMU_SEL_PLL_FLS1_ENABLE | CMU_RSTN_DIV_FLS1_ENABLE;
                disable = CMU_BYPASS_DIV_FLS1_DISABLE | CMU_SEL_RCX8_FLS1_DISABLE;
                if (freq <= HAL_CMU_FREQ_144M) {
                    div = 1;
                } else {
                    div = 0;
                }
#endif
            } else {
                enable = CMU_SEL_PLL_FLS1_ENABLE | CMU_BYPASS_DIV_FLS1_ENABLE;
                disable = CMU_RSTN_DIV_FLS1_DISABLE | CMU_SEL_RCX8_FLS1_DISABLE;
            }
        }
    }
    clk_en = !!(cmu->OCLK_DISABLE & SYS_OCLK_FLASH1);
    if (clk_en) {
        cmu->OCLK_DISABLE = SYS_OCLK_FLASH1;
        cmu->HCLK_DISABLE = SYS_HCLK_FLASH1;
        cmu->HCLK_DISABLE;
        __DSB();
    }
    if (div >= 0) {
        lock = int_lock();
        cmu->LCDC_CLK = SET_BITFIELD(cmu->LCDC_CLK, CMU_CFG_DIV_FLS1, div);
        int_unlock(lock);
    }
    cmu->SYS_CLK_ENABLE = enable;
    cmu->SYS_CLK_DISABLE = disable;
    if (clk_en) {
        cmu->HCLK_ENABLE = SYS_HCLK_FLASH1;
        cmu->OCLK_ENABLE = SYS_OCLK_FLASH1;
    }
    cmu->SYS_CLK_ENABLE;
    __DSB();
    return 0;
}

BTH_FLASH_CFG_LOC
int hal_cmu_bth_flash_set_freq(enum HAL_CMU_FREQ_T freq)
{
    uint32_t lock;
    uint32_t enable;
    uint32_t disable;
    bool clk_en;
    int div = -1;
    if (freq >= HAL_CMU_FREQ_QTY) {
        return 1;
    }
    if (freq <= HAL_CMU_FREQ_24M) {
        enable = 0;
        disable = BTH_CMU_SEL_OSCX2_FLS0_DISABLE | BTH_CMU_SEL_OSCX4_FLS0_DISABLE |
            BTH_CMU_SEL_PLL_FLS0_DISABLE | BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE |
            BTH_CMU_SEL_RCX8_FLS0_DISABLE;
    } else if (freq <= HAL_CMU_FREQ_48M) {
        enable = BTH_CMU_SEL_OSCX2_FLS0_ENABLE;
        disable = BTH_CMU_SEL_OSCX4_FLS0_DISABLE | BTH_CMU_SEL_PLL_FLS0_DISABLE |
            BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE |
            BTH_CMU_SEL_RCX8_FLS0_DISABLE;
    } else {
#ifdef RC_CLK_ENABLE
        if (bth_rc_enabled) {
            if (freq <= HAL_CMU_FREQ_96M) {
                enable = BTH_CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = BTH_CMU_SEL_PLL_FLS0_DISABLE | BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE |
                    BTH_CMU_SEL_RCX8_FLS0_DISABLE;
            } else {
                enable = BTH_CMU_SEL_OSCX4_FLS0_ENABLE | BTH_CMU_SEL_RCX8_FLS0_ENABLE;
                disable = BTH_CMU_SEL_PLL_FLS0_DISABLE | BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE;
            }
        } else
#endif
        {
            if (freq <= HAL_CMU_FREQ_78M) {
#ifdef OSC_26M_X4_AUD2BB
                enable = BTH_CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = BTH_CMU_SEL_PLL_FLS0_DISABLE | BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE |
                    BTH_CMU_SEL_RCX8_FLS0_DISABLE;
#else
                enable = BTH_CMU_SEL_PLL_FLS0_ENABLE | BTH_CMU_RSTN_DIV_FLS0_ENABLE;
                disable = BTH_CMU_BYPASS_DIV_FLS0_DISABLE | BTH_CMU_SEL_RCX8_FLS0_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 3;
#else
                div = 1;
#endif
#endif
            } else if (freq <= HAL_CMU_FREQ_96M) {
#ifdef OSC_26M_X4_AUD2BB
                enable = BTH_CMU_SEL_OSCX4_FLS0_ENABLE;
                disable = BTH_CMU_SEL_PLL_FLS0_DISABLE | BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_BYPASS_DIV_FLS0_DISABLE |
                    BTH_CMU_SEL_RCX8_FLS0_DISABLE;
#else
                enable = BTH_CMU_SEL_PLL_FLS0_ENABLE | BTH_CMU_RSTN_DIV_FLS0_ENABLE;
                disable = BTH_CMU_BYPASS_DIV_FLS0_DISABLE | BTH_CMU_SEL_RCX8_FLS0_DISABLE;
#ifdef AUD_PLL_DOUBLE
                div = 2;
#else
                div = 0;
#endif
#endif
#ifdef AUD_PLL_DOUBLE
            } else if (freq <= HAL_CMU_FREQ_192M) {
                enable = BTH_CMU_SEL_PLL_FLS0_ENABLE | BTH_CMU_RSTN_DIV_FLS0_ENABLE;
                disable = BTH_CMU_BYPASS_DIV_FLS0_DISABLE | BTH_CMU_SEL_RCX8_FLS0_DISABLE;
                if (freq <= HAL_CMU_FREQ_144M) {
                    div = 1;
                } else {
                    div = 0;
                }
#endif
            } else {
                enable = BTH_CMU_SEL_PLL_FLS0_ENABLE | BTH_CMU_BYPASS_DIV_FLS0_ENABLE;
                disable = BTH_CMU_RSTN_DIV_FLS0_DISABLE | BTH_CMU_SEL_RCX8_FLS0_DISABLE;
            }
        }
    }
    clk_en = !!(bthcmu->OCLK_DISABLE & BTH_OCLK_FLASH1);
    if (clk_en) {
        bthcmu->OCLK_DISABLE = BTH_OCLK_FLASH1;
        bthcmu->HCLK_DISABLE = BTH_HCLK_FLASH1;
        bthcmu->HCLK_DISABLE;
        __DSB();
    }
    if (div >= 0) {
        lock = int_lock();
        bthcmu->SYS_DIV = SET_BITFIELD(bthcmu->SYS_DIV, BTH_CMU_CFG_DIV_FLS0, div);
        int_unlock(lock);
    }
    bthcmu->SYS_CLK_ENABLE = enable;
    bthcmu->SYS_CLK_DISABLE = disable;
    if (clk_en) {
        bthcmu->HCLK_ENABLE = BTH_HCLK_FLASH1;
        bthcmu->OCLK_ENABLE = BTH_OCLK_FLASH1;
    }
    bthcmu->SYS_CLK_ENABLE;
    __DSB();
    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_sys_flash0_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t sel;
    uint32_t lock;

    if (pll == HAL_CMU_PLL_BB) {
        sel = 0;
    } else if (pll == HAL_CMU_PLL_SYS) {
        sel = 1;
    } else {
        // PLL_USB
        sel = 3;
    }

    lock = int_lock();
    cmu->LCDC_CLK = SET_BITFIELD(cmu->LCDC_CLK, CMU_SEL_PLLSRC_FLS0, sel);
    int_unlock(lock);

    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_sys_flash1_select_pll(enum HAL_CMU_PLL_T pll)
{
    uint32_t sel;
    uint32_t lock;

    if (pll == HAL_CMU_PLL_BB) {
        sel = 0;
    } else if (pll == HAL_CMU_PLL_SYS) {
        sel = 1;
    } else {
        // PLL_USB
        sel = 3;
    }

    lock = int_lock();
    cmu->LCDC_CLK = SET_BITFIELD(cmu->LCDC_CLK, CMU_SEL_PLLSRC_FLS1, sel);
    int_unlock(lock);

    return 0;
}

int BOOT_TEXT_FLASH_LOC hal_cmu_bth_flash_select_pll(enum HAL_CMU_PLL_T pll)
{
    return 0;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_flash1_clock_enable(void)
{
    cmu->HCLK_ENABLE = SYS_HCLK_FLASH1;
    cmu->OCLK_ENABLE = SYS_OCLK_FLASH1;
    __DSB();
    cmu->HRESET_CLR = SYS_HRST_FLASH1;
    cmu->ORESET_CLR = SYS_ORST_FLASH1;
}

void BOOT_TEXT_FLASH_LOC hal_cmu_sys_flash1_clock_disable(void)
{
    cmu->ORESET_SET = SYS_ORST_FLASH1;
    cmu->HRESET_SET = SYS_HRST_FLASH1;
    __DSB();
    cmu->OCLK_DISABLE = SYS_OCLK_FLASH1;
    cmu->HCLK_DISABLE = SYS_HCLK_FLASH1;
}

#if defined(CHIP_SUBSYS_BTH) || defined(ALT_BOOT_FLASH)
int hal_cmu_flash_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_bth_flash_set_freq")));
int hal_cmu_flash1_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_sys_flash0_set_freq")));
int hal_cmu_flash_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_bth_flash_select_pll")));
int hal_cmu_flash1_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_sys_flash0_select_pll")));
#else
int hal_cmu_flash_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_sys_flash0_set_freq")));
int hal_cmu_flash1_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_bth_flash_set_freq")));
int hal_cmu_flash_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_sys_flash0_select_pll")));
int hal_cmu_flash1_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_bth_flash_select_pll")));
#endif
int hal_cmu_flash2_set_freq(enum HAL_CMU_FREQ_T freq) __attribute__((alias("hal_cmu_sys_flash1_set_freq")));
int hal_cmu_flash2_select_pll(enum HAL_CMU_PLL_T pll) __attribute__((alias("hal_cmu_sys_flash1_select_pll")));
void hal_cmu_flash2_clock_enable(void) __attribute__((alias("hal_cmu_sys_flash1_clock_enable")));
void hal_cmu_flash2_clock_disable(void) __attribute__((alias("hal_cmu_sys_flash1_clock_disable")));

uint32_t hal_cmu_get_aon_chip_id(void)
{
    return aoncmu->CHIP_ID;
}

uint32_t BOOT_TEXT_FLASH_LOC hal_cmu_get_aon_revision_id(void)
{
    return GET_BITFIELD(aoncmu->CHIP_ID, AON_CMU_REVISION_ID);
}

int hal_cmu_clock_out_enable(enum HAL_CMU_CLOCK_OUT_ID_T id)
{
    uint32_t lock;
    uint32_t sel;
    uint32_t cfg;

    enum CMU_CLK_OUT_SEL_T {
        CMU_CLK_OUT_SEL_NONE    = 0,
        CMU_CLK_OUT_SEL_CODEC   = 1,
        CMU_CLK_OUT_SEL_BT      = 2,
        CMU_CLK_OUT_SEL_SYS     = 3,
        CMU_CLK_OUT_SEL_WLAN    = 4,
        CMU_CLK_OUT_SEL_BTH     = 5,
        CMU_CLK_OUT_SEL_AON     = 6,

        CMU_CLK_OUT_SEL_QTY
    };

    sel = CMU_CLK_OUT_SEL_QTY;
    cfg = 0;

    if (HAL_CMU_CLOCK_OUT_AON_32K <= id && id <= HAL_CMU_CLOCK_OUT_AON_SYS) {
        sel = CMU_CLK_OUT_SEL_AON;
        cfg = id - HAL_CMU_CLOCK_OUT_AON_32K;
    } else if (HAL_CMU_CLOCK_OUT_SYS_32K <= id && id <= HAL_CMU_CLOCK_OUT_SYS_I2S1) {
        sel = CMU_CLK_OUT_SEL_SYS;
        lock = int_lock();
        cmu->PERIPH_CLK = SET_BITFIELD(cmu->PERIPH_CLK, CMU_CFG_CLK_OUT, id - HAL_CMU_CLOCK_OUT_SYS_32K);
        int_unlock(lock);
#if !(defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU))
    } else if (HAL_CMU_CLOCK_OUT_CODEC_HCLK <= id && id <= HAL_CMU_CLOCK_OUT_CODEC_CI2S) {
        sel = CMU_CLK_OUT_SEL_CODEC;
        hal_codec_select_clock_out(id - HAL_CMU_CLOCK_OUT_CODEC_HCLK);
#endif
    } else if (HAL_CMU_CLOCK_OUT_BT_NONE <= id && id <= HAL_CMU_CLOCK_OUT_BT_ADCD10) {
        sel = CMU_CLK_OUT_SEL_BT;
        btcmu->CLK_OUT = SET_BITFIELD(btcmu->CLK_OUT, BT_CMU_CFG_CLK_OUT, id - HAL_CMU_CLOCK_OUT_BT_NONE);
    } else if (HAL_CMU_CLOCK_OUT_WF_32K <= id && id <= HAL_CMU_CLOCK_OUT_WF_FEDAC_ROOT) {
        sel = CMU_CLK_OUT_SEL_WLAN;
        if(HAL_CMU_CLOCK_OUT_WF_32K <= id && id <= HAL_CMU_CLOCK_OUT_WF_TX_DAC)
            wificmu->CLK_OUT = (wificmu->CLK_OUT & ~(WLAN_CMU_CFG_CLK_OUT_MASK | WLAN_CMU_CFG_AX_CRM_CLK_OUT_MASK)) |
                WLAN_CMU_CFG_CLK_OUT(id - HAL_CMU_CLOCK_OUT_WF_32K) | WLAN_CMU_CFG_AX_CRM_CLK_OUT(0xF);
        else
            wificmu->CLK_OUT = SET_BITFIELD(wificmu->CLK_OUT, WLAN_CMU_CFG_AX_CRM_CLK_OUT, id - HAL_CMU_CLOCK_OUT_WF_PLF_ROOT);
    } else if (HAL_CMU_CLOCK_OUT_BTH_32K <= id && id <= HAL_CMU_CLOCK_OUT_BTH_SPDIF0) {
        sel = CMU_CLK_OUT_SEL_BTH;
        bthcmu->PERIPH_CLK = SET_BITFIELD(bthcmu->PERIPH_CLK, BTH_CMU_CFG_CLK_OUT, id - HAL_CMU_CLOCK_OUT_BTH_32K);
    }

    if (sel < CMU_CLK_OUT_SEL_QTY) {
        lock = iomux_lock();
        aoncmu->CLK_OUT = (aoncmu->CLK_OUT & ~(AON_CMU_SEL_CLK_OUT_MASK | AON_CMU_CFG_CLK_OUT_MASK)) |
            AON_CMU_SEL_CLK_OUT(sel) | AON_CMU_CFG_CLK_OUT(cfg) | AON_CMU_EN_CLK_OUT;
        iomux_unlock(lock);

        return 0;
    }
    return 1;
}

void hal_cmu_clock_out_disable(void)
{
    uint32_t lock;

    lock = iomux_lock();
    aoncmu->CLK_OUT &= ~AON_CMU_EN_CLK_OUT;
    iomux_unlock(lock);
}

static inline uint32_t hal_cmu_jtag_cur_cpu_sel(void)
{
    uint32_t sel;

#ifdef CHIP_SUBSYS_BTH
#ifdef CHIP_ROLE_CP
    sel = AON_CMU_EN_CLK_JTAG_BTH1;
#else
    sel = AON_CMU_EN_CLK_JTAG_BTH0;
#endif
#else
#ifdef CHIP_SUBSYS_M55C1
    sel = AON_CMU_EN_CLK_JTAG_SYS1;
#else
    sel = AON_CMU_EN_CLK_JTAG_SYS0;
#endif
#endif

    return sel;
}

void hal_cmu_jtag_clock_enable(void)
{
    uint32_t sel;
    uint32_t lock;

    sel = hal_cmu_jtag_cur_cpu_sel();

    lock = iomux_lock();
    aoncmu->SEL_JTAG |= sel;
    iomux_unlock(lock);
}

void hal_cmu_jtag_clock_disable(void)
{
    uint32_t sel;
    uint32_t lock;

    sel = hal_cmu_jtag_cur_cpu_sel();

    lock = iomux_lock();
    aoncmu->SEL_JTAG &= ~sel;
    iomux_unlock(lock);
}

#ifdef RC_CLK_ENABLE
#ifdef RC_FAST_WAKEUP
static void hal_cmu_update_wait_timer(int sleep_rc)
{
    uint32_t timer_26m;
    uint32_t timer_rc;

    if (sleep_rc) {
        timer_26m = HAL_CMU_26M_READY_TIMEOUT_US * RC_SLOW_CLK_MHZ;
        timer_rc = HAL_CMU_RC_READY_TIMEOUT_US * RC_SLOW_CLK_MHZ;
    } else {
        timer_26m = LPU_TIMER_US(HAL_CMU_26M_READY_TIMEOUT_US);
        timer_rc = HAL_CMU_RC_READY_TIMEOUT_US ? LPU_TIMER_US(HAL_CMU_RC_READY_TIMEOUT_US) : 0;
    }

    if (timer_26m == 0) {
        timer_26m = 1;
    }

    ASSERT(timer_26m <= (AON_CMU_TIMER_WT24_MASK >> AON_CMU_TIMER_WT24_SHIFT), "Bad timer_26m=%u", timer_26m);
    ASSERT(timer_rc <= (AON_CMU_TIMER_WTRC_MASK >> AON_CMU_TIMER_WTRC_SHIFT), "Bad timer_rc=%u", timer_rc);

    aoncmu->TIMER_OSC_AON = SET_BITFIELD(aoncmu->TIMER_OSC_AON, AON_CMU_TIMER_WT24, timer_26m);
    aoncmu->TIMER_RC_AON = SET_BITFIELD(aoncmu->TIMER_RC_AON, AON_CMU_TIMER_WTRC, timer_rc);

    hal_psc_update_power_timer(sleep_rc, RC_SLOW_CLK_MHZ);
}
#endif

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_update_rc_status_S(bool axi_en, bool bth_en, bool update, bool acquire);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
void TZ_hal_cmu_update_rc_status_S(bool axi_en, bool bth_en, bool update, bool acquire)
{
    axi_rc_enabled = axi_en;
    bth_rc_enabled = bth_en;
    if (update) {
        if (acquire) {
            hal_cmu_acquire_x2_x4();
        } else {
            hal_cmu_release_x2_x4();
        }
    }
}
#endif
#endif

void hal_cmu_pu_osc_enable(enum HAL_CMU_PU_OSC_USER_T user)
{
    if (pu_osc_user_map == 0) {
#ifdef CHIP_SUBSYS_BTH
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_PU_OSC_AON_ENABLE;
#elif !defined(CHIP_SUBSYS_WIFI)
        cmu->SYS_CLK_ENABLE = CMU_PU_OSC_AON_ENABLE;
#endif
    }
    pu_osc_user_map |= user;
}

void hal_cmu_pu_osc_disable(enum HAL_CMU_PU_OSC_USER_T user)
{
    if (pu_osc_user_map == user) {
#ifdef CHIP_SUBSYS_BTH
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_PU_OSC_AON_DISABLE;
#elif !defined(CHIP_SUBSYS_WIFI)
        cmu->SYS_CLK_DISABLE = CMU_PU_OSC_AON_DISABLE;
#endif
    }
    pu_osc_user_map &= ~user;
}

void hal_cmu_select_rc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user)
{
    uint32_t val_sel = 0;
    uint32_t val_pu = 0;
    uint32_t lock;
    bool self_update = false;
#ifdef RC_FAST_WAKEUP
    uint32_t cur_sel;
    const uint32_t all_sel =
        AON_CMU_SEL_CLK_OSC_MCU_ENABLE |
        AON_CMU_SEL_CLK_OSC_CODEC_ENABLE |
        AON_CMU_SEL_CLK_OSC_BTH_ENABLE |
        AON_CMU_SEL_CLK_OSC_BTC_ENABLE |
        AON_CMU_SEL_CLK_OSC_WF_ENABLE;
#endif

    lock = iomux_lock();

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_SEL_OSC);

#ifdef RC_FAST_WAKEUP
    cur_sel = aoncmu->TOP_CLK_DISABLE;
#endif

    aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_RC_AON_ENABLE;
    hal_sys_timer_delay_us(HAL_CMU_RC_STABLE_TIME);

    if (user & HAL_CMU_CLK_SEL_OSC_USER_SYS) {
        val_sel |= AON_CMU_SEL_CLK_OSC_MCU_DISABLE;
        val_pu |= AON_CMU_OSC_MCU_ON;
#if !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_WIFI))
        self_update = !axi_rc_enabled;
#endif
        axi_rc_enabled = true;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_CODEC) {
        val_sel |= AON_CMU_SEL_CLK_OSC_CODEC_DISABLE;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTH) {
        val_sel |= AON_CMU_SEL_CLK_OSC_BTH_DISABLE;
        val_pu |= AON_CMU_OSC_BTH_ON;
#ifdef CHIP_SUBSYS_BTH
        self_update = !bth_rc_enabled;
#endif
        bth_rc_enabled = true;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTC) {
        val_sel |= AON_CMU_SEL_CLK_OSC_BTC_DISABLE;
        val_pu |= AON_CMU_OSC_BTC_ON;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_WIFI) {
        val_sel |= AON_CMU_SEL_CLK_OSC_WF_DISABLE;
        val_pu |= AON_CMU_OSC_WF_ON;
    }

    if (val_sel) {
        // Disable AON peripheral OSC
        val_sel |= AON_CMU_SEL_CLK_OSC_AON_DISABLE;
        val_pu |= AON_CMU_OSC_PSC_ON | AON_CMU_OSC_OTHR_ON;
    }

    aoncmu->TOP_CLK_DISABLE = val_sel;
    aoncmu->OSC_SEL &= ~val_pu;
    hal_sys_timer_delay_us(2);

    aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_RC_AON_DISABLE;

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_SEL_OSC);

    if (self_update) {
        hal_cmu_release_x2_x4();
    }

#ifdef ARM_CMNS
    TZ_hal_cmu_update_rc_status_S(axi_rc_enabled, bth_rc_enabled, self_update, false);
#endif

#ifdef RC_FAST_WAKEUP
#if !(defined(SLEEP_CLK_GATE) || defined(SLEEP_RC_SLOW_CLK))
#error "SLEEP_CLK_GATE or SLEEP_RC_SLOW_CLK must be defined if RC_FAST_WAKEUP enabled"
#endif
    if (user & HAL_CMU_CLK_SEL_OSC_USER_SYS) {
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_RC1M_MCU_ENABLE;
        // 1) SYS LPU uses rc slow clock
        // 2) Pu fast wakeup clock (rc1m and/or rc) when SYS wakeup signal is on
        aoncmu->TIMER_OSC_SYS |= AON_CMU_SEL_SLEEP_CLK_SYS | AON_CMU_EN_PU_FAST_SYS;
        // Pu rc when SYS PSC wakeup signal is on (and SYS is pd)
        aoncmu->TIMER_OSC_AON |= AON_CMU_EN_PU_FAST_SYS_PSC;
#ifdef SLEEP_CLK_GATE
        // SYS sleep clock auto gate
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_SYS_CLK_SYS_ENABLE;
#ifdef SLEEP_RC_SLOW_CLK
        // SYS rc slow clock auto gate
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_RC1M_AUTO_SYS_ENABLE;
#else
        // SYS osc auto gate
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_OSC_AUTO_SYS_ENABLE;
#endif
#endif
#if defined(SLEEP_RC_SLOW_CLK) && \
    !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_WIFI))
        // SYS sleep clock switches to rc slow clock
        cmu->SYS_CLK_ENABLE = CMU_SEL_RC1M_SYS_ENABLE;
#endif
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTH) {
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_RC1M_BTH_ENABLE;
        // 1) BTH LPU uses rc slow clock
        // 2) Pu fast wakeup clock (rc1m and/or rc) when BTH wakeup signal is on
        aoncmu->TIMER_OSC_SYS |= AON_CMU_SEL_SLEEP_CLK_BTH | AON_CMU_EN_PU_FAST_BTH;
        // Pu rc when BTH PSC wakeup signal is on (and BTH is pd)
        aoncmu->TIMER_OSC_AON |= AON_CMU_EN_PU_FAST_BTH_PSC;
#ifdef SLEEP_CLK_GATE
        // BTH sleep clock auto gate
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_BTH_CLK_SYS_ENABLE;
#ifdef SLEEP_RC_SLOW_CLK
        // BTH rc slow clock auto gate
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_RC1M_AUTO_BTH_ENABLE;
#else
        // BTH osc auto gate
        aoncmu->TOP_CLK1_ENABLE = AON_CMU_OSC_AUTO_BTH_ENABLE;
#endif
#endif
#if defined(SLEEP_RC_SLOW_CLK) && defined(CHIP_SUBSYS_BTH)
        // BTH sleep clock switches to rc slow clock
        bthcmu->SYS_CLK_ENABLE = BTH_CMU_SEL_RC1M_BTH_ENABLE;
#endif
    }
    if ((cur_sel & all_sel) == all_sel && val_sel) {
        uint32_t val = 0;
        // AON LPU uses rc slow clock
        val |= AON_CMU_SEL_SLEEP_CLK;
        // Enable GPIO/TIMER fast wakeup check
        // (otherwise rc slow clock must be always on to generate pu rc/osc signal)
        val |= AON_CMU_EN_PU_FAST_GPIO | AON_CMU_EN_PU_FAST_TIMER;
#ifdef RC_SLOW_CLK_ENABLE
        // 1) Auto pu rc1m if pu_rc or pu_osc is on
        // 2) Pu rc1m if pu fast wakeup clock is on
        val |= (AON_CMU_EN_PU_RC1M_AUTO | AON_CMU_EN_PU_RC1M_FAST);
        // Enable rc1m AON root clock gate
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_RC1M_ENABLE;
#else
        // Pu rc if pu fast wakeup clock is on
        val |= AON_CMU_EN_PU_RC_FAST;
#endif
        aoncmu->TIMER_RC_AON |= val;
        // PSC uses rc slow clock
        aoncmu->PD_STAB_TIMER |= AON_CMU_SEL_32K_PSC;
        // Enable AON RC (when all subsys pd)
        aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_TOP_RC_ENABLE;
        hal_cmu_update_wait_timer(true);
    }
#endif

    iomux_unlock(lock);
}

void hal_cmu_select_osc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user)
{
    uint32_t val_sel = 0;
    uint32_t val_pu = 0;
    uint32_t cur_sel;
    uint32_t lock;
    uint32_t local_lock;
    bool self_update = false;
    const uint32_t all_sel =
        AON_CMU_SEL_CLK_OSC_MCU_ENABLE |
        AON_CMU_SEL_CLK_OSC_CODEC_ENABLE |
        AON_CMU_SEL_CLK_OSC_BTH_ENABLE |
        AON_CMU_SEL_CLK_OSC_BTC_ENABLE;

    local_lock = int_lock();

    hal_cmu_pu_osc_enable(HAL_CMU_PU_OSC_USER_SEL_OSC);
    hal_sys_timer_delay_us(HAL_CMU_OSC_STABLE_TIME);

    lock = iomux_lock();

    cur_sel = aoncmu->TOP_CLK_ENABLE;

    aoncmu->TOP_CLK_ENABLE = AON_CMU_PU_RC_AON_ENABLE;

    if (user & HAL_CMU_CLK_SEL_OSC_USER_SYS) {
        val_sel |= AON_CMU_SEL_CLK_OSC_MCU_ENABLE;
        val_pu |= AON_CMU_OSC_MCU_ON;
#if !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_WIFI))
        self_update = axi_rc_enabled;
#endif
        axi_rc_enabled = false;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_CODEC) {
        val_sel |= AON_CMU_SEL_CLK_OSC_CODEC_ENABLE;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTH) {
        val_sel |= AON_CMU_SEL_CLK_OSC_BTH_ENABLE;
        val_pu |= AON_CMU_OSC_BTH_ON;
#ifdef CHIP_SUBSYS_BTH
        self_update = bth_rc_enabled;
#endif
        bth_rc_enabled = false;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTC) {
        val_sel |= AON_CMU_SEL_CLK_OSC_BTC_ENABLE;
        val_pu |= AON_CMU_OSC_BTC_ON;
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_WIFI) {
        val_sel |= AON_CMU_SEL_CLK_OSC_WF_ENABLE;
        val_pu |= AON_CMU_OSC_WF_ON;
    }

    if (((cur_sel | val_sel) & all_sel) == all_sel) {
        // Enable AON peripheral OSC
        val_sel |= AON_CMU_SEL_CLK_OSC_AON_ENABLE;
        val_pu |= AON_CMU_OSC_PSC_ON | AON_CMU_OSC_OTHR_ON;
    }

    if (self_update) {
        hal_cmu_acquire_x2_x4();
    }

#ifdef ARM_CMNS
    TZ_hal_cmu_update_rc_status_S(axi_rc_enabled, bth_rc_enabled, self_update, true);
#endif

    aoncmu->TOP_CLK_ENABLE = val_sel;
    aoncmu->OSC_SEL |= val_pu;
    hal_sys_timer_delay_us(2);

#ifdef RC_FAST_WAKEUP
    if (user & HAL_CMU_CLK_SEL_OSC_USER_SYS) {
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_RC1M_MCU_DISABLE;
        // SYS LPU uses 32k clock
        aoncmu->TIMER_OSC_SYS &= ~AON_CMU_SEL_SLEEP_CLK_SYS;
        // Not to pu rc when SYS PSC wakeup signal is on (and SYS is pd)
        aoncmu->TIMER_OSC_AON &= ~AON_CMU_EN_PU_FAST_SYS_PSC;
#ifdef SLEEP_CLK_GATE
        // SYS sleep clock no auto gate
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_SYS_CLK_SYS_DISABLE;
#ifdef SLEEP_RC_SLOW_CLK
        // SYS rc slow clock no auto gate
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_RC1M_AUTO_SYS_DISABLE;
#else
        // SYS osc no auto gate
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_OSC_AUTO_SYS_DISABLE;
#endif
#endif
#if defined(SLEEP_RC_SLOW_CLK) && \
    !(defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_WIFI))
        // SYS sleep clock switches to 32k clock
        cmu->SYS_CLK_DISABLE = CMU_SEL_RC1M_SYS_DISABLE;
#endif
    }
    if (user & HAL_CMU_CLK_SEL_OSC_USER_BTH) {
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_RC1M_BTH_DISABLE;
        // BTH LPU uses 32k clock
        aoncmu->TIMER_OSC_SYS &= ~AON_CMU_SEL_SLEEP_CLK_BTH;
        // Not to pu rc when BTH PSC wakeup signal is on (and BTH is pd)
        aoncmu->TIMER_OSC_AON &= ~AON_CMU_EN_PU_FAST_BTH_PSC;
#ifdef SLEEP_CLK_GATE
        // BTH sleep clock no auto gate
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_BTH_CLK_SYS_DISABLE;
#ifdef SLEEP_RC_SLOW_CLK
        // BTH rc slow clock no auto gate
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_RC1M_AUTO_BTH_DISABLE;
#else
        // BTH osc no auto gate
        aoncmu->TOP_CLK1_DISABLE = AON_CMU_OSC_AUTO_BTH_DISABLE;
#endif
#endif
#if defined(SLEEP_RC_SLOW_CLK) && defined(CHIP_SUBSYS_BTH)
        // BTH sleep clock switches to 32k clock
        bthcmu->SYS_CLK_DISABLE = BTH_CMU_SEL_RC1M_BTH_DISABLE;
#endif
    }
    if (((cur_sel | val_sel) & all_sel) == all_sel) {
        uint32_t val = 0;
        // AON LPU uses 32k clock
        val |= AON_CMU_SEL_SLEEP_CLK;
        // Disable GPIO/TIMER fast wakeup check
        val |= AON_CMU_EN_PU_FAST_GPIO | AON_CMU_EN_PU_FAST_TIMER;
#ifdef RC_SLOW_CLK_ENABLE
        // 1) No auto pu rc1m if pu_rc or pu_osc is on
        // 2) No auto pu rc1m if GPIO/TIMER/IPC fast wakeup signal is on
        val |= (AON_CMU_EN_PU_RC1M_AUTO | AON_CMU_EN_PU_RC1M_FAST);
        // Disable rc1m AON root clock gate
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_RC1M_DISABLE;
#else
        // No auto pu rc if GPIO/TIMER/IPC fast wakeup signal is on
        val |= AON_CMU_EN_PU_RC_FAST;
#endif
        aoncmu->TIMER_RC_AON &= ~val;
        // PSC uses 32k clock
        aoncmu->PD_STAB_TIMER &= ~AON_CMU_SEL_32K_PSC;
        // Disable AON RC
        aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_TOP_RC_DISABLE;
        hal_cmu_update_wait_timer(false);
    }
#endif

    aoncmu->TOP_CLK_DISABLE = AON_CMU_PU_RC_AON_DISABLE;

    iomux_unlock(lock);

    hal_cmu_pu_osc_disable(HAL_CMU_PU_OSC_USER_SEL_OSC);

    int_unlock(local_lock);
}
#endif

void hal_cmu_bt_rc_wakeup(int enable)
{
    uint32_t lock;

    // Assuming PSC is using rc slow clock
    lock = iomux_lock();
    if (enable) {
        // Pu fast wakeup clock when BTC wakeup signal is on
        aoncmu->TIMER_OSC_AON |= AON_CMU_EN_PU_FAST_BTC_PSC;
    } else {
        aoncmu->TIMER_OSC_AON &= ~AON_CMU_EN_PU_FAST_BTC_PSC;
    }
    iomux_unlock(lock);
}

void hal_cmu_wifi_rc_wakeup(int enable)
{
    uint32_t lock;

    // Assuming PSC is using rc slow clock
    lock = iomux_lock();
    if (enable) {
        // Pu fast wakeup clock when WIFI wakeup signal is on
        aoncmu->TIMER_OSC_AON |= AON_CMU_EN_PU_FAST_WF_PSC;
    } else {
        aoncmu->TIMER_OSC_AON &= ~AON_CMU_EN_PU_FAST_WF_PSC;
    }
    iomux_unlock(lock);
}

static uint32_t fast_wakeup_gpio_to_bit(enum HAL_GPIO_PIN_T pin)
{
    uint32_t pu_pin;

    if (pin == HAL_GPIO_PIN_P2_0 || pin == HAL_GPIO_PIN_P2_1) {
        pu_pin = 1 << (pin - HAL_GPIO_PIN_P2_0);
    } else if (pin == HAL_GPIO_PIN_P5_0 || pin == HAL_GPIO_PIN_P5_1) {
        pu_pin = 1 << (pin - HAL_GPIO_PIN_P5_0 + 2);
    } else if (HAL_GPIO_PIN_P7_4 <= pin && pin <= HAL_GPIO_PIN_P7_7) {
        pu_pin = 1 << (pin - HAL_GPIO_PIN_P7_4 + 4);
    } else if (HAL_GPIO_PIN_P9_0 <= pin && pin <= HAL_GPIO_PIN_P11_7) {
        pu_pin = 1 << (pin - HAL_GPIO_PIN_P9_0 + 8);
    } else {
        pu_pin = -1UL;
    }

    return pu_pin;
}

int hal_cmu_gpio_fast_wakeup_enable(uint32_t pin, uint32_t pol)
{
    uint32_t pu_pin;
    uint32_t lock;

    pu_pin = fast_wakeup_gpio_to_bit((enum HAL_GPIO_PIN_T)pin);
    if (pu_pin == -1UL) {
        return 1;
    }

    lock = iomux_lock();
    if ((enum HAL_GPIO_IRQ_POLARITY_T)pol == HAL_GPIO_IRQ_POLARITY_LOW_FALLING) {
        aoncmu->GPIO_RC1M_POL |= pu_pin;
    } else {
        aoncmu->GPIO_RC1M_POL &= ~pu_pin;
    }
    aoncmu->GPIO_RC1M_MASK |= pu_pin;
    iomux_unlock(lock);

    return 0;
}

int hal_cmu_gpio_fast_wakeup_disable(uint32_t pin)
{
    uint32_t pu_pin;
    uint32_t lock;

    pu_pin = fast_wakeup_gpio_to_bit((enum HAL_GPIO_PIN_T)pin);
    if (pu_pin == -1UL) {
        return 1;
    }

    lock = iomux_lock();
    aoncmu->GPIO_RC1M_MASK &= ~pu_pin;
    iomux_unlock(lock);

    return 0;
}

uint32_t hal_cmu_get_osc_ready_cycle_cnt(void)
{
    uint32_t cnt;

    // Always return OSC stable time because BTC only uses OSC (not RC)
    cnt = LPU_TIMER_US(HAL_CMU_OSC_STABLE_TIME);

    return cnt;
}

uint32_t hal_cmu_get_osc_switch_overhead(void)
{
    return 0;
}

void hal_cmu_bt_clock_enable(void)
{
    aoncmu->OCLK_ENABLE = AON_OCLK_BTAON;
    aoncmu_reg_update_wait();
    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_CLK_32K_BT_ENABLE;
    aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_AON_BTC_ENABLE;
    aoncmu_reg_update_wait();
}

void hal_cmu_bt_clock_disable(void)
{
    aoncmu->OCLK_DISABLE = AON_OCLK_BTAON;
    aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_AON_BTC_DISABLE;
    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_CLK_32K_BT_DISABLE;
}

void hal_cmu_bt_reset_set(void)
{
#ifdef CHIP_SUBSYS_BTH
    bthcmu->HRESET_SET = BTH_HRST_AH2H_BT;
    bthcmu->HCLK_DISABLE = BTH_HCLK_AH2H_BT;
#else
    cmu->HRESET_SET = SYS_HRST_AH2H_BTC;
    cmu->HCLK_DISABLE = SYS_HCLK_AH2H_BTC;
#endif
    aoncmu->ORESET_SET = AON_ORST_BTAON;
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_BT_SET | AON_CMU_SOFT_RSTN_BTCPU_SET;
}

void hal_cmu_bt_reset_clear(void)
{
    hal_cmu_bt_sys_reset_clear();
    hal_cmu_bt_cpu_reset_clear();
}

void hal_cmu_bt_sys_reset_clear(void)
{
    aoncmu->ORESET_CLR = AON_ORST_BTAON;
    aoncmu_reg_update_wait();
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BT_CLR;
#ifdef CHIP_SUBSYS_BTH
    bthcmu->HCLK_ENABLE = BTH_HCLK_AH2H_BT;
    bthcmu->HRESET_CLR = BTH_HRST_AH2H_BT;
#else
    cmu->HCLK_ENABLE = SYS_HCLK_AH2H_BTC;
    cmu->HRESET_CLR = SYS_HRST_AH2H_BTC;
#endif
    aoncmu_reg_update_wait();
}

void hal_cmu_bt_cpu_reset_clear(void)
{
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_BTCPU_CLR;
    aoncmu_reg_update_wait();
}

void hal_cmu_btc_start_cpu(uint32_t sp, uint32_t entry)
{
    volatile struct CORE_STARTUP_CFG_T *core_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);
    aoncmu->BTC_VTOR = (aoncmu->BTC_VTOR & ~AON_CMU_VTOR_CORE_BTC_MASK) | (cfg_addr & AON_CMU_VTOR_CORE_BTC_MASK);
    core_cfg = (volatile struct CORE_STARTUP_CFG_T *)cfg_addr;
    core_cfg->stack = sp;
    core_cfg->reset_hdlr = entry;
    // Flush previous write operation
    __DSB();
    hal_cmu_bt_cpu_reset_clear();
}

void hal_cmu_bt_module_init(void)
{
#ifdef SIMU
    btcmu->CLK_MODE |= (1 << 8);
#endif
#if (BTC_ROM_RAM_SIZE > 0)
    btcmu->CLK_MODE |= (1 << 9);
#endif
    btcmu->CPU_CFG |= (BT_CMU_MANUAL_EN_BTC2BTH | BT_CMU_MANUAL_EN_BTC2SYS | BT_CMU_MANUAL_EN_BTC2WIFI);
}

void hal_cmu_bt_sys_set_freq(enum HAL_CMU_FREQ_T freq)
{
}

void hal_cmu_bt_sys_clock_force_on(void)
{
    uint32_t lock;

    aoncmu->TOP_CLK_ENABLE = AON_CMU_EN_BT_CLK_SYS_ENABLE;
    lock = int_lock();
    aoncmu->CEN_MSK |= AON_CMU_DSLP_FORCE_ON_BT;
    int_unlock(lock);
    aoncmu_reg_update_wait();
}

void hal_cmu_bt_sys_clock_auto(void)
{
    uint32_t lock;

    aoncmu->TOP_CLK_DISABLE = AON_CMU_EN_BT_CLK_SYS_DISABLE;
    lock = int_lock();
    aoncmu->CEN_MSK &= ~AON_CMU_DSLP_FORCE_ON_BT;
    int_unlock(lock);
}

void hal_cmu_btpcm_sel_cfg(bool sel_sys_pcm)
{
    if (sel_sys_pcm)
        btcmu->SEL_SYS_GT |= BT_CMU_SEL_PCM_SYS;
    else
        btcmu->SEL_SYS_GT &= ~BT_CMU_SEL_PCM_SYS;
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_btc_ram_cfg(void)
{
#if (BTC_ROM_RAM_SIZE > 0)
    uint32_t map;
    uint32_t idx, cnt;
    uint32_t start, end;

    start = BTC_ROM_RAM_BASE - BTC_MIN_ROM_RAM_BASE;
    end = start + BTC_ROM_RAM_SIZE;

    idx = start / SHR_RAM_BLK_SIZE;
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    map = ((1 << cnt) - 1) << idx;

    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_BTC);
#endif
}

void hal_cmu_btc_dpd_ram_enable(uint32_t *old_ram_sel, uint32_t *old_sleep_cfg)
{
    uint32_t map;

    *old_ram_sel = aoncmu->RAM_CFG_SEL;

    map = (1 << 10);
    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_BTC);
    btcmu->CLK_MODE |= (1 << 9);

    *old_sleep_cfg = hal_psc_btc_dpd_ram_enable(map);
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_btc_dpd_ram_disable_S(uint32_t old_ram_sel, uint32_t old_sleep_cfg);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
void TZ_hal_cmu_btc_dpd_ram_disable_S(uint32_t old_ram_sel, uint32_t old_sleep_cfg)
{
    hal_cmu_btc_dpd_ram_disable(old_ram_sel, old_sleep_cfg);
}
#endif
#endif

void hal_cmu_btc_dpd_ram_disable(uint32_t old_ram_sel, uint32_t old_sleep_cfg)
{
#ifdef ARM_CMNS
    TZ_hal_cmu_btc_dpd_ram_disable_S(old_ram_sel, old_sleep_cfg);
#else
    uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->RAM_CFG_SEL = old_ram_sel;
    TZ_aon_reg_secure_clear(lock);

    hal_psc_btc_dpd_ram_disable(old_sleep_cfg);

    aoncmu_reg_update_wait();
    aoncmu_reg_update_wait();
#endif
}

void hal_cmu_wifi_dpd_ram_enable(uint32_t map, uint32_t *old_ram_sel, uint32_t *old_sleep_cfg)
{
    *old_ram_sel = aoncmu->RAM_CFG_SEL;

    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_WIFI);

    *old_sleep_cfg = hal_psc_btc_dpd_ram_enable(map);
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_wifi_dpd_ram_disable_S(uint32_t old_ram_sel, uint32_t old_sleep_cfg);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
void TZ_hal_cmu_wifi_dpd_ram_disable_S(uint32_t old_ram_sel, uint32_t old_sleep_cfg)
{
    hal_cmu_wifi_dpd_ram_disable(old_ram_sel, old_sleep_cfg);
}
#endif
#endif

void hal_cmu_wifi_dpd_ram_disable(uint32_t old_ram_sel, uint32_t old_sleep_cfg)
{
#ifdef ARM_CMNS
    TZ_hal_cmu_wifi_dpd_ram_disable_S(old_ram_sel, old_sleep_cfg);
#else
    uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->RAM_CFG_SEL = old_ram_sel;
    TZ_aon_reg_secure_clear(lock);

    hal_psc_btc_dpd_ram_disable(old_sleep_cfg);

    aoncmu_reg_update_wait();
    aoncmu_reg_update_wait();
#endif
}

void hal_cmu_aon_wifi_sleep_clock_enable(void)
{
    hal_cmu_clock_enable(HAL_CMU_AON_O_WF_AON_32K);
    hal_cmu_clock_enable(HAL_CMU_AON_O_WF_AON_24M);
    hal_cmu_clock_enable(HAL_CMU_AON_A_WF_AON);
    hal_cmu_reset_clear(HAL_CMU_AON_O_WF_AON_32K);
    hal_cmu_reset_clear(HAL_CMU_AON_O_WF_AON_24M);
    hal_cmu_reset_clear(HAL_CMU_AON_A_WF_AON);
}

void hal_cmu_aon_wifi_sleep_clock_disable(void)
{
    hal_cmu_reset_set(HAL_CMU_AON_O_WF_AON_32K);
    hal_cmu_reset_set(HAL_CMU_AON_O_WF_AON_24M);
    hal_cmu_reset_set(HAL_CMU_AON_A_WF_AON);
    hal_cmu_clock_disable(HAL_CMU_AON_O_WF_AON_32K);
    hal_cmu_clock_disable(HAL_CMU_AON_O_WF_AON_24M);
    hal_cmu_clock_disable(HAL_CMU_AON_A_WF_AON);
}

void hal_cmu_wifi_clock_enable(void)
{
    // enable aon wifi sleep func
    hal_cmu_aon_wifi_sleep_clock_enable();

    aoncmu->TOP_CLK1_ENABLE = AON_CMU_EN_CLK_32K_WF_ENABLE | AON_CMU_EN_CLK_AON_WF_ENABLE;
    aoncmu_reg_update_wait();
}

void hal_cmu_wifi_clock_disable(void)
{
    aoncmu->TOP_CLK1_DISABLE = AON_CMU_EN_CLK_32K_WF_DISABLE | AON_CMU_EN_CLK_AON_WF_DISABLE;

    // disable aon wifi sleep func
    hal_cmu_aon_wifi_sleep_clock_disable();
    aoncmu_reg_update_wait();
}

void hal_cmu_wifi_reset_set(void)
{
#ifdef CHIP_SUBSYS_BTH
    bthcmu->HRESET_SET = BTH_HRST_AH2H_WF | BTH_HRST_AH2H_WFDMA;
    bthcmu->HCLK_DISABLE = BTH_HCLK_AH2H_WF | BTH_HCLK_AH2H_WFDMA;
#else
    cmu->QRESET_SET = SYS_QRST_WFDMA;
    cmu->HRESET_SET = SYS_HRST_AH2H_WF;
    cmu->QCLK_DISABLE = SYS_QCLK_WFDMA;
    cmu->HCLK_DISABLE = SYS_HCLK_AH2H_WF;
#endif
    aoncmu->GBL_RESET_SET = AON_CMU_SOFT_RSTN_WF_SET | AON_CMU_SOFT_RSTN_WFCPU_SET;
}

void hal_cmu_wifi_reset_clear(void)
{
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_WF_CLR;
#ifdef CHIP_SUBSYS_BTH
    bthcmu->HCLK_ENABLE = BTH_HCLK_AH2H_WF | BTH_HCLK_AH2H_WFDMA;
    bthcmu->HRESET_CLR = BTH_HRST_AH2H_WF | BTH_HRST_AH2H_WFDMA;
#else
    cmu->HCLK_ENABLE = SYS_HCLK_AH2H_WF;
    cmu->QCLK_ENABLE = SYS_QCLK_WFDMA;
    cmu->HRESET_CLR = SYS_HRST_AH2H_WF;
    cmu->QRESET_CLR = SYS_QCLK_WFDMA;
#endif
    aoncmu_reg_update_wait();
}

void hal_cmu_wifi_cpu_reset_clear(void)
{
    aoncmu->GBL_RESET_CLR = AON_CMU_SOFT_RSTN_WFCPU_CLR;
    aoncmu_reg_update_wait();
}

void hal_cmu_wifi_start_cpu(uint32_t sp, uint32_t entry)
{
    volatile struct CORE_STARTUP_CFG_T *core_cfg;
    uint32_t cfg_addr;

    // Use (sp - 128) as the default vector. The Address must aligned to 128-byte boundary.
    cfg_addr = (sp - (1 << 7)) & ~((1 << 7) - 1);

    aoncmu->WIFI_VTOR = (aoncmu->WIFI_VTOR & ~AON_CMU_VTOR_CORE_WF_MASK) |
        (cfg_addr & AON_CMU_VTOR_CORE_WF_MASK);

    core_cfg = (volatile struct CORE_STARTUP_CFG_T *)cfg_addr;

    core_cfg->stack = sp;
    core_cfg->reset_hdlr = entry;
    // Flush previous write operation
    __DSB();

    hal_cmu_wifi_cpu_reset_clear();
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_wifi_ram_cfg(void)
{
#if (WIFI_ROM_RAM_SIZE > 0)
    uint32_t map;
    uint32_t idx, cnt;
    uint32_t start, end;

    start = WIFI_ROM_RAM_BASE - WIFI_MIN_ROM_RAM_BASE;
    end = start + WIFI_ROM_RAM_SIZE;

    idx = start / SHR_RAM_BLK_SIZE;
#ifdef WIFI_SHR_RAM_UPPER_ADDR
    idx += 7;
#endif
    cnt = (end - start) / SHR_RAM_BLK_SIZE;
    map = ((1 << cnt) - 1) << idx;

    hal_cmu_ram_cfg_sel_update(map, HAL_CMU_RAM_CFG_SEL_WIFI);
#endif
}

BOOT_TEXT_FLASH_LOC
void hal_cmu_aon_ram_cfg(void)
{
#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (HIFI4C0_AON_RAM_SIZE > 0)
    // SHR RAM BLK-0 is SYS RAM by default, and is powered on after reset
    // If it has been shutdown, it must be powered on again here, in order to
    // meet RAM power-up sequence: PU -> SD=0

    // Select AON MEM before switching to BTC, otherwise RAM will be powered down (BTC is off) and
    // then powered on (switching to AON)
    aoncmu->RESERVED_03C |= AON_RESV_03C_AON_MEM_SEL;

    //uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->RAM_CFG_SEL = SET_BITFIELD(aoncmu->RAM_CFG_SEL, AON_CMU_SRAM0_CFG_SEL, HAL_CMU_RAM_CFG_SEL_BTC);
    //TZ_aon_reg_secure_clear(lock);
#endif
}

#if defined(ARM_CMSE) || defined(ARM_CMNS)
void TZ_hal_cmu_ram_cfg_sel_update_S(uint32_t map, enum HAL_CMU_RAM_CFG_SEL_T sel);

#ifdef ARM_CMSE
__attribute__((cmse_nonsecure_entry))
void TZ_hal_cmu_ram_cfg_sel_update_S(uint32_t map, enum HAL_CMU_RAM_CFG_SEL_T sel)
{
    hal_cmu_ram_cfg_sel_update(map, sel);
}
#endif
#endif

void BOOT_TEXT_FLASH_LOC hal_cmu_ram_cfg_sel_update(uint32_t map, enum HAL_CMU_RAM_CFG_SEL_T sel)
{
#ifdef ARM_CMNS
    TZ_hal_cmu_ram_cfg_sel_update_S(map, sel);
#else
    uint32_t val;
    int i;

    val = aoncmu->RAM_CFG_SEL;

    for (i = 0; i < 13; i++) {
        if (map & (1 << i)) {
            val = (val & ~(AON_CMU_SRAM0_CFG_SEL_MASK << (2 * i))) |
                (AON_CMU_SRAM0_CFG_SEL(sel) << (2 * i));
        }
    }

    uint32_t lock = TZ_aon_reg_secure_set();
    aoncmu->RAM_CFG_SEL = val;
    TZ_aon_reg_secure_clear(lock);

    aoncmu_reg_update_wait();
    aoncmu_reg_update_wait();
#endif
}

uint32_t hal_cmu_get_cpu_reg(enum HAL_CMU_CPU_IDX_T core, enum HAL_CMU_CPU_REG_IDX_T reg)
{
    if (core == HAL_CMU_CPU_SYS_M55C0) {
        cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, reg);
        return cmu->SIMU_RES;
    } else if (core == HAL_CMU_CPU_SYS_HIFI4C0) {
        cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, reg + 3);
        return cmu->SIMU_RES;
    } else if (core == HAL_CMU_CPU_SYS_M55C1) {
        cmu->MCU_TIMER = SET_BITFIELD(cmu->MCU_TIMER, CMU_DEBUG_REG_SEL, reg + 6);
        return cmu->SIMU_RES;
    } else if (core == HAL_CMU_CPU_BTH_CORE0) {
        bthcmu->MCU_TIMER = SET_BITFIELD(bthcmu->MCU_TIMER, BTH_CMU_DEBUG_REG_SEL, reg);
        return bthcmu->SIMU_RES;
    } else if (core == HAL_CMU_CPU_BTH_CORE1) {
        bthcmu->MCU_TIMER = SET_BITFIELD(bthcmu->MCU_TIMER, BTH_CMU_DEBUG_REG_SEL, reg + 3);
        return bthcmu->SIMU_RES;
    }
    return 0;
}

void hal_cmu_spi_slave_select(int sel_bth)
{
    if (sel_bth) {
        aoncmu->SEL_JTAG |= AON_CMU_SEL_SPI_SLV_SENB_BTH;
    } else {
        aoncmu->SEL_JTAG &= ~AON_CMU_SEL_SPI_SLV_SENB_BTH;
    }
}

void hal_cmu_l2cache_ram_force_pd(int enable)
{
    uint32_t cache_mask = RF3_SLP_M55_L2CC;
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    if (enable) {
        mask = CMU_RF3_DSLP0(cache_mask) | CMU_RF3_DSLP1(cache_mask);
        val = CMU_RF3_SD0(cache_mask) | CMU_RF3_SD1(cache_mask);
    } else {
        mask = CMU_RF3_SD0(cache_mask) | CMU_RF3_DSLP1(cache_mask) |
            CMU_RF3_SD1(cache_mask);
        val = CMU_RF3_DSLP0(cache_mask);
    }

    lock = int_lock();
    cmu->REG_RAM_CFG2 = (cmu->REG_RAM_CFG2 & ~mask) | val;
    int_unlock(lock);
}

void hal_cmu_l2cache_target_cfg(enum HAL_CMU_L2CACHE_TARGET_T tgt, int enable)
{
    uint32_t val = 0;
    uint32_t lock;

    if (tgt & HAL_CMU_L2CACHE_TARGET_M55C0_FLASH) {
        val |= AON_CMU_SYS_M55C0_FLASH_REMAP;
    }
    if (tgt & HAL_CMU_L2CACHE_TARGET_M55C0_PSRAM) {
        val |= AON_CMU_SYS_M55C0_PSRAM_REMAP;
    }
    if (tgt & HAL_CMU_L2CACHE_TARGET_M55C1_FLASH) {
        val |= AON_CMU_SYS_M55C1_FLASH_REMAP;
    }
    if (tgt & HAL_CMU_L2CACHE_TARGET_M55C1_PSRAM) {
        val |= AON_CMU_SYS_M55C1_PSRAM_REMAP;
    }
    if (val == 0) {
        return;
    }
    lock = int_lock();
    if (enable) {
        aoncmu->CORE_WAIT |= val;
    } else {
        aoncmu->CORE_WAIT &= ~val;
    }
    int_unlock(lock);
}

void hal_cmu_clock_req_in_for_osc(int enable)
{
    uint32_t lock;

    lock = int_lock();
    if (enable) {
        aoncmu->RESERVED_03C |= AON_RESV_03C_CLK_REQ_IN_OSC;
    } else {
        aoncmu->RESERVED_03C &= ~AON_RESV_03C_CLK_REQ_IN_OSC;
    }
    int_unlock(lock);
}

void hal_cmu_clock_req_in_for_rc(int enable)
{
    uint32_t lock;

    lock = int_lock();
    if (enable) {
        aoncmu->RESERVED_03C |= AON_RESV_03C_CLK_REQ_IN_RC;
    } else {
        aoncmu->RESERVED_03C &= ~AON_RESV_03C_CLK_REQ_IN_RC;
    }
    int_unlock(lock);
}

uint32_t hal_cmu_cpudump_get_sys_last_pc_addr(void)
{
    uint32_t addr = SYS_DUMPPC_TOTAL_NUM;

    if (aoncmu->LAST_PC0 & AON_CMU_SYS_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC0, AON_CMU_SYS_LAST_PC_ADDR) & 0x3F;
    }

    return addr;
}

uint32_t hal_cmu_cpudump_get_sys_last_lr_addr(void)
{
    uint32_t addr = SYS_DUMPLR_TOTAL_NUM;

    if (aoncmu->LAST_PC0 & AON_CMU_SYS_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC0, AON_CMU_SYS_LAST_PC_ADDR) >> 6;
    }

    return addr;
}

uint32_t hal_cmu_cpudump_get_bth_last_pc_addr(void)
{
    uint32_t addr = BTH_DUMPPC_TOTAL_NUM;

    if (aoncmu->LAST_PC0 & AON_CMU_BTH_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC0, AON_CMU_BTH_LAST_PC_ADDR) & 0x3F;
    }

    return addr;
}

uint32_t hal_cmu_cpudump_get_bth_last_lr_addr(void)
{
    uint32_t addr = BTH_DUMPLR_TOTAL_NUM;

    if (aoncmu->LAST_PC0 & AON_CMU_BTH_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC0, AON_CMU_BTH_LAST_PC_ADDR) >> 6;
    }

    return addr;
}

uint32_t hal_cmu_cpudump_get_btc_last_pc_addr(void)
{
    uint32_t addr = BTC_DUMPPC_TOTAL_NUM;

    if (aoncmu->LAST_PC1 & AON_CMU_BTC_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC1, AON_CMU_BTC_LAST_PC_ADDR);
    }

    return addr;
}

uint32_t hal_cmu_cpudump_get_wf_last_pc_addr(void)
{
    uint32_t addr = WIFI_DUMPPC_TOTAL_NUM;

    if (aoncmu->LAST_PC1 & AON_CMU_WF_LAST_PC_EN) {
        addr = GET_BITFIELD(aoncmu->LAST_PC1, AON_CMU_WF_LAST_PC_ADDR);
    }

    return addr;
}

void hal_cmu_qspi_iomux_sel(uint8_t id)
{
    if (id) {
        cmu->I2C_CLK |= CMU_QSPI_SEL(2);
    } else {
        cmu->I2C_CLK |= CMU_QSPI_SEL(1);
    }
}

#ifdef CHIP_SUBSYS_BTH
uint32_t hal_cmu_cpudump_get_last_pc_addr(void) __attribute__((alias("hal_cmu_cpudump_get_bth_last_pc_addr")));
uint32_t hal_cmu_cpudump_get_last_lr_addr(void) __attribute__((alias("hal_cmu_cpudump_get_bth_last_lr_addr")));
#elif defined(CHIP_SUBSYS_WIFI)
uint32_t hal_cmu_cpudump_get_last_pc_addr(void) __attribute__((alias("hal_cmu_cpudump_get_wf_last_pc_addr")));
#else
uint32_t hal_cmu_cpudump_get_last_pc_addr(void) __attribute__((alias("hal_cmu_cpudump_get_sys_last_pc_addr")));
uint32_t hal_cmu_cpudump_get_last_lr_addr(void) __attribute__((alias("hal_cmu_cpudump_get_sys_last_lr_addr")));
#endif

#if defined(CHIP_SUBSYS_WIFI) || defined(CHIP_SUBSYS_DSP) || \
    (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || \
    defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
uint32_t BOOT_TEXT_FLASH_LOC hal_cmu_read_subsys_metal_id(void)
{
    return (aoncmu->SW_INFO & 0xFF);
}
uint32_t read_hw_metal_id(void) __attribute__((alias("hal_cmu_read_subsys_metal_id")));

#else
void BOOT_TEXT_FLASH_LOC hal_cmu_save_subsys_metal_id(uint32_t id)
{
    aoncmu->SW_INFO = (aoncmu->SW_INFO & ~0xFF) | (id & 0xFF);
}
void save_hw_metal_id(uint32_t id) __attribute__((alias("hal_cmu_save_subsys_metal_id")));

#endif
