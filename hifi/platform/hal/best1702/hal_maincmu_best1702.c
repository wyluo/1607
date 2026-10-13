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
#include CHIP_SPECIFIC_HDR(reg_aonpmu)
#include CHIP_SPECIFIC_HDR(reg_aonsec)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_hpcmu)
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_bootmode.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"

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
    CMU_DMA_REQ_SOUNDWIRE_RX        = 30,
    CMU_DMA_REQ_SOUNDWIRE_TX        = 31,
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
    CMU_DMA_REQ_FLS2                = 46,
    CMU_DMA_REQ_UART3_RX            = 47,
    CMU_DMA_REQ_UART3_TX            = 48,
    CMU_DMA_REQ_SDMMC1              = 49,
    CMU_DMA_REQ_SPILCD2_RX          = 50,
    CMU_DMA_REQ_SPILCD2_TX          = 51,
    CMU_DMA_REQ_SPILCD3_RX          = 52,
    CMU_DMA_REQ_SPILCD3_TX          = 53,
    CMU_DMA_REQ_BTDUMP              = 54,
    CMU_DMA_REQ_CODEC_TX4           = 55,

    CMU_DMA_REQ_QTY,
    CMU_DMA_REQ_NULL                = CMU_DMA_REQ_QTY,
};

static struct CMU_T * POSSIBLY_UNUSED const cmu = (struct CMU_T *)SYS_CMU_BASE;

static struct HPCMU_T * const hpcmu = (struct HPCMU_T *)HP_CMU_BASE;

static struct AONCMU_T * POSSIBLY_UNUSED const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

__STATIC_FORCEINLINE POSSIBLY_UNUSED void aoncmu_reg_update_wait(void)
{
    // Make sure AOCMU (26M clock domain) write opertions finish before return
    aoncmu->CHIP_ID;
}

SRAM_TEXT_LOC
uint32_t dsp_m55_addr_cpu_to_dev(uint32_t addr)
{
    if (addr == 0) {
        return addr;
    }
    if (M55_ITCM_START <= addr && addr < M55_ITCM_END) {
        addr = addr - M55_ITCM_START + SYS_M55C0_ITCM_START;
    } else if (M55_DTCM_START <= addr && addr < M55C0_DTCM_END) {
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
    } else if (M55_DTCM_START <= addr && addr < M55C1_DTCM_END) {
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

#define PERIPH_SET_DIV_FUNC(f, F, r) \
int hal_cmu_ ##f## _set_div(uint32_t div) \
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

#define PERIPH_SET_DIV1_FUNC(f, F, r, br) \
int hal_cmu_ ##f## _set_div(uint32_t div) \
{ \
    uint32_t lock; \
    int ret = 0; \
    lock = int_lock(); \
    if (div < 1 || div > ((CMU_CFG_DIV_ ##F## _MASK >> CMU_CFG_DIV_ ##F## _SHIFT) + 2)) { \
        cmu->r &= ~(CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F | CMU_SEL_PLL_ ##F | CMU_EN_PLL_ ##F); \
        ret = 1; \
    } else { \
        if (div == 1) { \
            cmu->br |= CMU_BYPASS_DIV_ ##F; \
        } else { \
            div -= 2; \
            cmu->br &= ~CMU_BYPASS_DIV_ ##F; \
        } \
        cmu->r = (cmu->r & ~(CMU_CFG_DIV_ ##F## _MASK)) | CMU_SEL_OSCX2_ ##F | CMU_SEL_OSCX4_ ##F | \
            CMU_SEL_PLL_ ##F | CMU_CFG_DIV_ ##F(div); \
        cmu->r |= CMU_EN_PLL_ ##F; \
    } \
    int_unlock(lock); \
    return ret; \
}

PERIPH_SET_DIV_FUNC(uart0, UART0, UART_CLK);
PERIPH_SET_DIV_FUNC(uart1, UART1, UART_CLK);
PERIPH_SET_DIV_FUNC(uart2, UART2, UART_CLK);
PERIPH_SET_DIV_FUNC(uart3, UART3, PERIPH_CLK1);
PERIPH_SET_DIV1_FUNC(spi, SPI0, SYS_DIV, I2C_CLK);
PERIPH_SET_DIV1_FUNC(slcd, SPI1, SYS_DIV, I2C_CLK);
PERIPH_SET_DIV1_FUNC(spi2, SPI2, PERIPH_CLK1, PERIPH_CLK2);
PERIPH_SET_DIV1_FUNC(spi3, SPI3, PERIPH_CLK1, PERIPH_CLK2);
PERIPH_SET_DIV_FUNC(sdmmc0, SDMMC, PERIPH_CLK);
PERIPH_SET_DIV_FUNC(sdmmc1, SDMMC1, SOUNDWIRE_CFG);
PERIPH_SET_DIV_FUNC(i2c, I2C, I2C_CLK);
PERIPH_SET_DIV_FUNC(i3c0, I3C, I3C_CLK);


#define PERIPH_SET_FREQ_FUNC(f, F, r) \
int hal_cmu_ ##f## _set_freq(enum HAL_CMU_PERIPH_FREQ_T freq) \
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

PERIPH_SET_FREQ_FUNC(uart0, UART0, UART_CLK);
PERIPH_SET_FREQ_FUNC(uart1, UART1, UART_CLK);
PERIPH_SET_FREQ_FUNC(uart2, UART2, UART_CLK);
PERIPH_SET_FREQ_FUNC(uart3, UART3, PERIPH_CLK1);
PERIPH_SET_FREQ_FUNC(spi, SPI0, SYS_DIV);
PERIPH_SET_FREQ_FUNC(slcd, SPI1, SYS_DIV);
PERIPH_SET_FREQ_FUNC(spi2, SPI2, PERIPH_CLK1);
PERIPH_SET_FREQ_FUNC(spi3, SPI3, PERIPH_CLK1);
PERIPH_SET_FREQ_FUNC(sdmmc0, SDMMC, PERIPH_CLK);
PERIPH_SET_FREQ_FUNC(sdmmc1, SDMMC1, SOUNDWIRE_CFG);
PERIPH_SET_FREQ_FUNC(i2c, I2C, I2C_CLK);
PERIPH_SET_FREQ_FUNC(i3c0, I3C, I3C_CLK);

void hal_cmu_codec_dma_ack_select(enum HAL_CMU_CODEC_DMA_ACK_T ack, bool sys_dma)
{

}

void hal_cmu_codec_clock_enable(void)
{

}

void hal_cmu_codec_clock_disable(void)
{

}

void hal_cmu_codec_reset_set(void)
{

}

void hal_cmu_codec_reset_clear(void)
{

}

void hal_cmu_dsp_set_vector(uint32_t entry)
{
    aoncmu->DSPC0_VTOR = (aoncmu->DSPC0_VTOR & ~AON_CMU_VTOR_DSP_MASK) | (entry & AON_CMU_VTOR_DSP_MASK);
}

static void hal_cmu_u55_clk_auto_gate_enable(void)
{
    hpcmu->BECO_CFG &= ~HPCMU_U55_CLK_FORCE;
}

static void hal_cmu_u55_clk_auto_gate_disable(void)
{
    hpcmu->BECO_CFG |= HPCMU_U55_CLK_FORCE;
}

void hal_cmu_u55_enable(void)
{
    // Both U55 and HiFi are in hp domain, so don't need to open hp on HiFi core
    // hal_psc_hp_u55_enable();
    // hal_cmu_hp_reset_clear(HP_MOD_USER_U55);

    hal_cmu_clock_enable(HAL_CMU_MOD_X_U55);
    hal_cmu_reset_clear(HAL_CMU_MOD_X_U55);
    hal_cmu_u55_clk_auto_gate_enable();
}

void hal_cmu_u55_disable(void)
{
    hal_cmu_u55_clk_auto_gate_disable();
    hal_cmu_reset_set(HAL_CMU_MOD_X_U55);
    hal_cmu_clock_disable(HAL_CMU_MOD_X_U55);

    // hal_cmu_hp_reset_set(HP_MOD_USER_U55);
    // hal_psc_hp_u55_disable();
}

int hal_cmu_sys_lpu_busy(void)
{
    if ((cmu->WAKEUP_CLK_CFG & (CMU_LPU_AUTO_SWITCH26 | CMU_LPU_STATUS_26M)) ==
            CMU_LPU_AUTO_SWITCH26) {
        return 1;
    }
    return 0;
}

int hal_cmu_lpu_busy(void) __attribute__((alias("hal_cmu_sys_lpu_busy")));


enum HAL_CMU_AXI_FREQ_T BOOT_TEXT_SRAM_LOC hal_cmu_hp_get_freq(void)
{
    return HAL_CMU_AXI_FREQ_32K;
}

enum HAL_CMU_AXI_FREQ_T hal_cmu_sys_get_freq(void) __attribute__((alias("hal_cmu_hp_get_freq")));

void hal_cmu_sys_periph_dma_cfg3_req_init(void)
{
#if (DMA0_BASE == SYS_DMA4_BASE)
    // DMA channel config
    cmu->DMA4_CH0_4_REQ =
        // codec
        CMU_DMA4_CH0_REQ_IDX(CMU_DMA_REQ_UART1_RX) | CMU_DMA4_CH1_REQ_IDX(CMU_DMA_REQ_UART1_TX) |
                // codec rx2 (for dma_audio/PSAP capture)
        CMU_DMA4_CH2_REQ_IDX(CMU_DMA_REQ_CODEC_RX2) | CMU_DMA4_CH3_REQ_IDX(CMU_DMA_REQ_NULL) |
        // null
        CMU_DMA4_CH4_REQ_IDX(CMU_DMA_REQ_CODEC_RX3);
    cmu->DMA4_CH5_9_REQ =
        // null
        CMU_DMA4_CH5_REQ_IDX(CMU_DMA_REQ_CODEC_TX3);
#endif
}

#if defined(CHIP_SUBSYS_DSP) || \
    (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || \
    defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_M55C1)
uint32_t BOOT_TEXT_FLASH_LOC hal_cmu_read_subsys_metal_id(void)
{
#ifdef CHIP_ROLE_CP
    hal_cmu_wdt_wakeup();
#endif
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

int hal_cmu_u55_set_freq(enum HAL_CMU_U55_FREQ_T freq)
{
    uint32_t enable;
    uint32_t disable;
    int div;
    POSSIBLY_UNUSED uint32_t sub_div;
    uint32_t lock;

    // TODO: Don't support to set u55 freq higher than 96M
    if (freq > HAL_CMU_U55_FREQ_96M) {
        return 1;
    }

    div = -1;
    sub_div = 3;

    switch (freq) {
    case HAL_CMU_U55_FREQ_32K:
        enable = HPCMU_HP_U55_SEL_MCU_OSCX2;
        disable = HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSC_2 | HPCMU_HP_U55_SEL_MCU_OSC_4 |
            HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_SEL_MCU_FAST | HPCMU_HP_U55_SEL_PLL_MCU | HPCMU_HP_U55_BYPASS_DIV_MCU |
            HPCMU_HP_U55_SEL_MCU_OSC_8 | HPCMU_HP_U55_SEL_MCU_OSCX8;
        break;
    case HAL_CMU_U55_FREQ_15M:
    case HAL_CMU_U55_FREQ_18M:
    case HAL_CMU_U55_FREQ_21M:
    case HAL_CMU_U55_FREQ_24M:
        if (freq == HAL_CMU_U55_FREQ_15M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_U55_FREQ_18M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_U55_FREQ_21M) {
            sub_div = 2;
        }
        enable = HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_SEL_MCU_OSCX2;
        disable = HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSC_2 |
            HPCMU_HP_U55_SEL_MCU_FAST | HPCMU_HP_U55_SEL_PLL_MCU | HPCMU_HP_U55_BYPASS_DIV_MCU |
            HPCMU_HP_U55_SEL_MCU_OSCX8;
        break;
    case HAL_CMU_U55_FREQ_30M:
    case HAL_CMU_U55_FREQ_36M:
    case HAL_CMU_U55_FREQ_42M:
    case HAL_CMU_U55_FREQ_48M:
        if (freq == HAL_CMU_U55_FREQ_30M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_U55_FREQ_36M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_U55_FREQ_42M) {
            sub_div = 2;
        }
        enable = HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_SEL_MCU_OSCX2 | HPCMU_HP_U55_SEL_MCU_FAST;
        disable = HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_PLL_MCU | HPCMU_HP_U55_BYPASS_DIV_MCU |
			  HPCMU_HP_U55_SEL_MCU_OSCX8;
        break;
    case HAL_CMU_U55_FREQ_60M:
    case HAL_CMU_U55_FREQ_72M:
    case HAL_CMU_U55_FREQ_84M:
    case HAL_CMU_U55_FREQ_96M:
        if (freq == HAL_CMU_U55_FREQ_60M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_U55_FREQ_72M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_U55_FREQ_84M) {
            sub_div = 2;
        }
#ifdef OSC_26M_X4_AUD2BB
        enable = HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_SEL_MCU_FAST;
        disable = HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSCX2 | HPCMU_HP_U55_BYPASS_DIV_MCU |
            HPCMU_HP_U55_SEL_PLL_MCU | HPCMU_HP_U55_SEL_MCU_OSCX8;
        break;
#else
        enable = HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSCX2 | HPCMU_HP_U55_SEL_PLL_MCU;
        disable = HPCMU_HP_U55_BYPASS_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSCX8;
        div = 0;
        break;
#endif
    case HAL_CMU_U55_FREQ_120M:
    case HAL_CMU_U55_FREQ_144M:
    case HAL_CMU_U55_FREQ_168M:
    case HAL_CMU_U55_FREQ_192M:
    default:
        if (freq == HAL_CMU_U55_FREQ_120M) {
            sub_div = 0;
        } else if (freq == HAL_CMU_U55_FREQ_144M) {
            sub_div = 1;
        } else if (freq == HAL_CMU_U55_FREQ_168M) {
            sub_div = 2;
        }
        enable = HPCMU_HP_U55_SEL_MCU_SLOW | HPCMU_HP_U55_SEL_MCU_OSCX2 | HPCMU_HP_U55_BYPASS_DIV_MCU | HPCMU_HP_U55_SEL_PLL_MCU;
        disable = HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_SEL_MCU_OSCX8;
        break;
    };

    lock = int_lock();
    hpcmu->U55_CLK_CFG = SET_BITFIELD(hpcmu->U55_CLK_CFG, HPCMU_HP_U55_SEL_SYS_GT, sub_div);
    if (div >= 0) {
        hpcmu->U55_CLK_CFG = SET_BITFIELD(hpcmu->U55_CLK_CFG, HPCMU_HP_U55_CFG_DIV_MCU, div);
    }
    int_unlock(lock);

    // TODO: Don't support to operate PLL on HiFi core
#if 0
    if (enable & HPCMU_HP_U55_SEL_PLL_MCU) {
        hal_cmu_hp_pll_enable(HAL_CMU_PLL_BB, HAL_HPCMU_PLL_USER_U55);
        hpcmu->U55_CLK_CFG |= HPCMU_HP_U55_RSTN_DIV_MCU;
        if (enable & HPCMU_HP_U55_BYPASS_DIV_MCU) {
            hpcmu->U55_CLK_CFG |= HPCMU_HP_U55_BYPASS_DIV_MCU;
        } else {
            hpcmu->U55_CLK_CFG &= ~HPCMU_HP_U55_BYPASS_DIV_MCU;
        }
    } else {
        hal_cmu_hp_pll_disable(HAL_CMU_PLL_BB, HAL_HPCMU_PLL_USER_U55);
    }
#endif

    hpcmu->U55_CLK_CFG |= enable;
    if (enable & HPCMU_HP_U55_SEL_PLL_MCU) {
        hpcmu->U55_CLK_CFG &= ~disable;
    } else {
        hpcmu->U55_CLK_CFG &= ~(disable & ~(HPCMU_HP_U55_RSTN_DIV_MCU | HPCMU_HP_U55_BYPASS_DIV_MCU));
        hpcmu->U55_CLK_CFG &= ~HPCMU_HP_U55_BYPASS_DIV_MCU;
        hpcmu->U55_CLK_CFG &= ~HPCMU_HP_U55_RSTN_DIV_MCU;
    }
    return 0;
}
