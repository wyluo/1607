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
#ifndef __HAL_MAINCMU_BEST1607_H__
#define __HAL_MAINCMU_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

#ifndef HAL_CMU_DEFAULT_CRYSTAL_FREQ
#define HAL_CMU_DEFAULT_CRYSTAL_FREQ        24000000
#endif

#define HAL_CMU_USB_ROM_SELECT_CLOCK_SOURCE

enum HAL_CMU_AXI_FREQ_T {
    HAL_CMU_AXI_FREQ_32K,
    HAL_CMU_AXI_FREQ_3M,
    HAL_CMU_AXI_FREQ_3P25M = HAL_CMU_AXI_FREQ_3M,
    HAL_CMU_AXI_FREQ_6M,
    HAL_CMU_AXI_FREQ_6P5M = HAL_CMU_AXI_FREQ_6M,
    HAL_CMU_AXI_FREQ_12M,
    HAL_CMU_AXI_FREQ_13M = HAL_CMU_AXI_FREQ_12M,
    HAL_CMU_AXI_FREQ_15M,
    HAL_CMU_AXI_FREQ_18M,
    HAL_CMU_AXI_FREQ_21M,
    HAL_CMU_AXI_FREQ_24M,
    HAL_CMU_AXI_FREQ_26M = HAL_CMU_AXI_FREQ_24M,
    HAL_CMU_AXI_FREQ_30M,
    HAL_CMU_AXI_FREQ_36M,
    HAL_CMU_AXI_FREQ_42M,
    HAL_CMU_AXI_FREQ_48M,
    HAL_CMU_AXI_FREQ_52M = HAL_CMU_AXI_FREQ_48M,
    HAL_CMU_AXI_FREQ_60M,
    HAL_CMU_AXI_FREQ_72M,
    HAL_CMU_AXI_FREQ_78M = HAL_CMU_AXI_FREQ_72M,
    HAL_CMU_AXI_FREQ_84M,
    HAL_CMU_AXI_FREQ_96M,
    HAL_CMU_AXI_FREQ_104M = HAL_CMU_AXI_FREQ_96M,
    HAL_CMU_AXI_FREQ_120M,
    HAL_CMU_AXI_FREQ_144M,
    HAL_CMU_AXI_FREQ_168M,
    HAL_CMU_AXI_FREQ_192M,
    HAL_CMU_AXI_FREQ_208M = HAL_CMU_AXI_FREQ_192M,
#ifdef AUD_PLL_DOUBLE
    HAL_CMU_AXI_FREQ_240M,
    HAL_CMU_AXI_FREQ_290M,
    HAL_CMU_AXI_FREQ_340M,
    HAL_CMU_AXI_FREQ_390M,
#endif

    HAL_CMU_AXI_FREQ_QTY,
};

enum HAL_CMU_U55_FREQ_T {
    HAL_CMU_U55_FREQ_32K,
    HAL_CMU_U55_FREQ_15M,
    HAL_CMU_U55_FREQ_18M,
    HAL_CMU_U55_FREQ_21M,
    HAL_CMU_U55_FREQ_24M,
    HAL_CMU_U55_FREQ_26M = HAL_CMU_U55_FREQ_24M,
    HAL_CMU_U55_FREQ_30M,
    HAL_CMU_U55_FREQ_36M,
    HAL_CMU_U55_FREQ_42M,
    HAL_CMU_U55_FREQ_48M,
    HAL_CMU_U55_FREQ_52M = HAL_CMU_U55_FREQ_48M,
    HAL_CMU_U55_FREQ_60M,
    HAL_CMU_U55_FREQ_72M,
    HAL_CMU_U55_FREQ_78M = HAL_CMU_U55_FREQ_72M,
    HAL_CMU_U55_FREQ_84M,
    HAL_CMU_U55_FREQ_96M,
    HAL_CMU_U55_FREQ_104M = HAL_CMU_U55_FREQ_96M,
    HAL_CMU_U55_FREQ_120M,
    HAL_CMU_U55_FREQ_144M,
    HAL_CMU_U55_FREQ_168M,
    HAL_CMU_U55_FREQ_192M,
    HAL_CMU_U55_FREQ_208M = HAL_CMU_U55_FREQ_192M,

    HAL_CMU_U55_FREQ_QTY,
};

enum HAL_CMU_CLOCK_OUT_ID_T {
    HAL_CMU_CLOCK_OUT_AON_32K                = 0x00,
    HAL_CMU_CLOCK_OUT_AON_OSC                = 0x01,
    HAL_CMU_CLOCK_OUT_AON_OSCX2              = 0x02,
    HAL_CMU_CLOCK_OUT_AON_RC1M               = 0x03,
    HAL_CMU_CLOCK_OUT_AON_DCDC               = 0x04,
    HAL_CMU_CLOCK_OUT_AON_RC                 = 0x05,
    HAL_CMU_CLOCK_OUT_AON_32K_BTC            = 0x06,
    HAL_CMU_CLOCK_OUT_AON_OSC_BTC            = 0x07,
    HAL_CMU_CLOCK_OUT_AON_OSCX2_BTC          = 0x08,
    HAL_CMU_CLOCK_OUT_AON_OSCX4_BTC          = 0x09,
    HAL_CMU_CLOCK_OUT_AON_OSCX8_BTC          = 0x0A,
    HAL_CMU_CLOCK_OUT_AON_RCX2_BTC           = 0x0B,
    HAL_CMU_CLOCK_OUT_AON_OSC_CODEC          = 0x0C,
    HAL_CMU_CLOCK_OUT_AON_OSCX2_CODEC        = 0x0D,
    HAL_CMU_CLOCK_OUT_AON_OSCX4_CODEC        = 0x0E,
    HAL_CMU_CLOCK_OUT_AON_OSCX8_CODEC        = 0x0F,
    HAL_CMU_CLOCK_OUT_AON_PLL_CODEC          = 0x10,
    HAL_CMU_CLOCK_OUT_AON_32K_SYS            = 0x11,
    HAL_CMU_CLOCK_OUT_AON_RC1M_SYS           = 0x12,
    HAL_CMU_CLOCK_OUT_AON_OSC_SYS            = 0x13,
    HAL_CMU_CLOCK_OUT_AON_OSCX2_SYS          = 0x14,
    HAL_CMU_CLOCK_OUT_AON_OSCX4_SYS          = 0x15,
    HAL_CMU_CLOCK_OUT_AON_OSC_CLEAN_SYS      = 0x16,
    HAL_CMU_CLOCK_OUT_AON_OSCX2_CLEAN_SYS    = 0x17,
    HAL_CMU_CLOCK_OUT_AON_OSCX4_CLEAN_SYS    = 0x18,
    HAL_CMU_CLOCK_OUT_AON_OSCX8_SYS          = 0x19,
    HAL_CMU_CLOCK_OUT_AON_BBPLL_SYS          = 0x1A,
    HAL_CMU_CLOCK_OUT_AON_USBPLL_SYS         = 0x1B,
    HAL_CMU_CLOCK_OUT_AON_32K_WF             = 0x1C,
    HAL_CMU_CLOCK_OUT_AON_OSC_WF             = 0x1D,
    HAL_CMU_CLOCK_OUT_AON_PLL_WF             = 0x1E,
    HAL_CMU_CLOCK_OUT_AON_PLL_HS_SYS         = 0x1F,
    HAL_CMU_CLOCK_OUT_AON_SARADC_ANA         = 0x20,
    HAL_CMU_CLOCK_OUT_AON_24M_PMU            = 0x21,
    HAL_CMU_CLOCK_OUT_AON_WAKEUP_WF          = 0x22,
    HAL_CMU_CLOCK_OUT_AON_SYS                = 0x23,

    HAL_CMU_CLOCK_OUT_BT_NONE                = 0x40,
    HAL_CMU_CLOCK_OUT_BT_32K                 = 0x41,
    HAL_CMU_CLOCK_OUT_BT_SYS                 = 0x42,
    HAL_CMU_CLOCK_OUT_BT_48M                 = 0x43,
    HAL_CMU_CLOCK_OUT_BT_12M                 = 0x44,
    HAL_CMU_CLOCK_OUT_BT_ADC                 = 0x45,
    HAL_CMU_CLOCK_OUT_BT_ADCD3               = 0x46,
    HAL_CMU_CLOCK_OUT_BT_PVT                 = 0x47,
    HAL_CMU_CLOCK_OUT_BT_FLASH               = 0x48,
    HAL_CMU_CLOCK_OUT_BT_DACD2               = 0x49,
    HAL_CMU_CLOCK_OUT_BT_OSR2BLE2M           = 0x4A,
    HAL_CMU_CLOCK_OUT_BT_SLE_POLAR_TX        = 0x4B,
    HAL_CMU_CLOCK_OUT_BT_SLE_POLAR_RX        = 0x4C,
    HAL_CMU_CLOCK_OUT_BT_SLE                 = 0x4D,
    HAL_CMU_CLOCK_OUT_BT_DAC                 = 0x4E,
    HAL_CMU_CLOCK_OUT_BT_HDT_OSCX4           = 0x4F,
    HAL_CMU_CLOCK_OUT_BT_HDT_OSCX2           = 0x50,
    HAL_CMU_CLOCK_OUT_BT_LR                  = 0x51,
    HAL_CMU_CLOCK_OUT_BT_24M_HDTP48M         = 0x53,
    HAL_CMU_CLOCK_OUT_BT_48M_HDTP96M         = 0x54,
    HAL_CMU_CLOCK_OUT_BT_ADCD10              = 0x55,

    HAL_CMU_CLOCK_OUT_SYS_NONE               = 0x60,
    HAL_CMU_CLOCK_OUT_SYS_SYS                = 0x61,
    HAL_CMU_CLOCK_OUT_SYS_FLASH0             = 0x62,
    HAL_CMU_CLOCK_OUT_SYS_USB                = 0x63,
    HAL_CMU_CLOCK_OUT_SYS_PCLK               = 0x64,
    HAL_CMU_CLOCK_OUT_SYS_I2S0               = 0x65,
    HAL_CMU_CLOCK_OUT_SYS_CORE               = 0x66,
    HAL_CMU_CLOCK_OUT_SYS_SPDIF0             = 0x67,
    HAL_CMU_CLOCK_OUT_SYS_SDMMC              = 0x68,
    HAL_CMU_CLOCK_OUT_SYS_ISPI               = 0x69,
    HAL_CMU_CLOCK_OUT_SYS_SPI1               = 0x6A,
    HAL_CMU_CLOCK_OUT_SYS_SPI0               = 0x6B,
    HAL_CMU_CLOCK_OUT_SYS_FLASH1             = 0x6C,
    HAL_CMU_CLOCK_OUT_SYS_SDIO_SLV           = 0x6E,
    HAL_CMU_CLOCK_OUT_SYS_DRAM               = 0x6E,
    HAL_CMU_CLOCK_OUT_SYS_CORE1              = 0x6F,
    HAL_CMU_CLOCK_OUT_SYS_CORE2              = 0x70,
    HAL_CMU_CLOCK_OUT_SYS_PVT                = 0x71,
    HAL_CMU_CLOCK_OUT_SYS_PCM                = 0x72,
    HAL_CMU_CLOCK_OUT_SYS_VAD                = 0x73,
    HAL_CMU_CLOCK_OUT_SYS_CODEC_I2S_SCLK     = 0x74,
    HAL_CMU_CLOCK_OUT_SYS_FLASH2             = 0x75,
    HAL_CMU_CLOCK_OUT_SYS_SDMMC1             = 0x76,
    HAL_CMU_CLOCK_OUT_SYS_SPI2               = 0x77,
    HAL_CMU_CLOCK_OUT_SYS_RSTX               = 0x78,
    HAL_CMU_CLOCK_OUT_SYS_APSRAM             = 0x79,
    HAL_CMU_CLOCK_OUT_SYS_SPI_SCLK           = 0x7A,
    HAL_CMU_CLOCK_OUT_SYS_SOUNDWIRE_MST      = 0x7B,
    HAL_CMU_CLOCK_OUT_SYS_SOUNDWIRE_SLV      = 0x7C,
    HAL_CMU_CLOCK_OUT_SYS_NPU                = 0x7D,
    HAL_CMU_CLOCK_OUT_SYS_32K                = 0x7E,
    HAL_CMU_CLOCK_OUT_SYS_I2S1               = 0x7F,

    HAL_CMU_CLOCK_OUT_CODEC_HCLK             = 0x80,
    HAL_CMU_CLOCK_OUT_CODEC_CODEC            = 0x81,
    HAL_CMU_CLOCK_OUT_CODEC_ANC_IIR          = 0x82,
    HAL_CMU_CLOCK_OUT_CODEC_RS_DAC           = 0x83,
    HAL_CMU_CLOCK_OUT_CODEC_RS_ADC           = 0x84,
    HAL_CMU_CLOCK_OUT_CODEC_FIR              = 0x85,
    HAL_CMU_CLOCK_OUT_CODEC_PSAP             = 0x86,
    HAL_CMU_CLOCK_OUT_CODEC_EQ_IIR           = 0x87,
    HAL_CMU_CLOCK_OUT_CODEC_HLFIR            = 0x88,
    HAL_CMU_CLOCK_OUT_CODEC_ADC_DSF          = 0x89,
    HAL_CMU_CLOCK_OUT_CODEC_DAC_USF          = 0x8A,
    HAL_CMU_CLOCK_OUT_CODEC_CI2S             = 0x8B,
    HAL_CMU_CLOCK_OUT_CODEC_LMT              = 0x8C,
    HAL_CMU_CLOCK_OUT_CODEC_PVT              = 0x8D,

    HAL_CMU_CLOCK_OUT_WF_32K                 = 0xA0,
    HAL_CMU_CLOCK_OUT_WF_HCLK                = 0xA1,
    HAL_CMU_CLOCK_OUT_WF_PCLK                = 0xA2,
    HAL_CMU_CLOCK_OUT_WF_PLL                 = 0xA3,
    HAL_CMU_CLOCK_OUT_WF_OSC                 = 0xA5,
    HAL_CMU_CLOCK_OUT_WF_UART                = 0xA9,
    HAL_CMU_CLOCK_OUT_WF_SPI                 = 0xAA,
    HAL_CMU_CLOCK_OUT_WF_ADC                 = 0xAC,
    HAL_CMU_CLOCK_OUT_WF_TX_DAC              = 0xAD,
    HAL_CMU_CLOCK_OUT_WF_PVT                 = 0xAE,
    HAL_CMU_CLOCK_OUT_WF_PLF_ROOT            = 0xB0,
    HAL_CMU_CLOCK_OUT_WF_MAC_CORE_ROOT       = 0xB1,
    HAL_CMU_CLOCK_OUT_WF_MAC_WT_ROOT         = 0xB2,
    HAL_CMU_CLOCK_OUT_WF_REF44_ROOT          = 0xB3,
    HAL_CMU_CLOCK_OUT_WF_PHY_ROOT            = 0xB4,
    HAL_CMU_CLOCK_OUT_WF_LDPCRX_ROOT         = 0xB5,
    HAL_CMU_CLOCK_OUT_WF_VTB_ROOT            = 0xB6,
    HAL_CMU_CLOCK_OUT_WF_MPIF_ROOT           = 0xB7,
    HAL_CMU_CLOCK_OUT_WF_REF40_ROOT          = 0xB8,
    HAL_CMU_CLOCK_OUT_WF_REF80_ROOT          = 0xB9,
    HAL_CMU_CLOCK_OUT_WF_FE_ROOT             = 0xBA,
    HAL_CMU_CLOCK_OUT_WF_FEDAC_ROOT          = 0xBB,
};

enum HAL_CMU_I2S_MCLK_SRC_T {
    HAL_CMU_I2S_MCLK_SRC_NONE,
    HAL_CMU_I2S_MCLK_SRC_OSCD2,
    HAL_CMU_I2S_MCLK_SRC_OSC,
    HAL_CMU_I2S_MCLK_SRC_PLL,
};

#ifndef HAL_I2S_ID_T
enum HAL_I2S_ID_T {
    HAL_I2S_ID_0 = 0,
    HAL_I2S_ID_1,

    HAL_I2S_ID_QTY,
};
#define HAL_I2S_ID_T                        HAL_I2S_ID_T
#endif

enum HAL_CMU_ANC_CLK_USER_T {
    HAL_CMU_ANC_CLK_USER_ANC,

    HAL_CMU_ANC_CLK_USER_QTY
};

enum HAL_CMU_RAM_CFG_SEL_T {
    HAL_CMU_RAM_CFG_SEL_BTH = 0,
    HAL_CMU_RAM_CFG_SEL_BTC,
    HAL_CMU_RAM_CFG_SEL_WIFI,
    HAL_CMU_RAM_CFG_SEL_SYS,
};

enum SYS_RAM_CFG_TYPE_T {
    SYS_RAM_CFG_M55C0_ITCM          = 0,
    SYS_RAM_CFG_M55C0_DTCM          = 1,
    SYS_RAM_CFG_M55C1_ITCM          = 2,
    SYS_RAM_CFG_M55C1_DTCM          = 3,
    SYS_RAM_CFG_M55C2_ITCM          = 4,
    SYS_RAM_CFG_M55C2_DTCM          = 5,
    SYS_RAM_CFG_AXI_RAM             = 6,
};

enum SHR_RAM_C_CFG_TYPE_T {
    SHR_RAM_C_CFG_AON_RAM          = 0,
    SHR_RAM_C_CFG_BTC_RAM          = 1,
    SHR_RAM_C_CFG_WIFI_RAM         = 2,
    SHR_RAM_C_CFG_AXI_RAM          = 3,
};

#ifndef HAL_CMU_PLL_T
enum HAL_CMU_PLL_T {
    HAL_CMU_PLL_BB = 0,
    HAL_CMU_PLL_AUD = HAL_CMU_PLL_BB,
    HAL_CMU_PLL_DSI = HAL_CMU_PLL_BB,
    HAL_CMU_PLL_USB,

    HAL_CMU_PLL_QTY
};
#define HAL_CMU_PLL_T                       HAL_CMU_PLL_T
#endif

#ifndef HAL_CMU_PLL_USER_T
enum HAL_CMU_PLL_USER_T {
    HAL_CMU_PLL_USER_SYS,
    HAL_CMU_PLL_USER_AUD,
    HAL_CMU_PLL_USER_USB,
    HAL_CMU_PLL_USER_EMMC,
    HAL_CMU_PLL_USER_PNG,
    HAL_CMU_PLL_USER_FLASH0,
    HAL_CMU_PLL_USER_FLASH1,
    HAL_CMU_PLL_USER_PSRAM0,
    HAL_CMU_PLL_USER_QSPI,
    HAL_CMU_PLL_USER_DSI1,
    HAL_CMU_PLL_USER_CPSUBSYS,
    HAL_CMU_PLL_USER_CPSUBSYS1,
    HAL_CMU_PLL_USER_U55,

    HAL_CMU_PLL_USER_QTY,
    HAL_CMU_PLL_USER_ALL = HAL_CMU_PLL_USER_QTY,
};
#define HAL_CMU_PLL_USER_T                  HAL_CMU_PLL_USER_T
#endif

enum HAL_CMU_DCDC_CLOCK_USER_T {
    HAL_CMU_DCDC_CLOCK_USER_GPADC,
    HAL_CMU_DCDC_CLOCK_USER_ADCKEY,
    HAL_CMU_DCDC_CLOCK_USER_EFUSE,
    HAL_CMU_DCDC_CLOCK_USER_PMUIO,
    HAL_CMU_DCDC_CLOCK_USER_CODEC,
    HAL_CMU_DCDC_CLOCK_USER_MIP,
    HAL_CMU_DCDC_CLOCK_USER_DCDC,
    HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB,

    HAL_CMU_DCDC_CLOCK_USER_QTY,
};

enum HAL_CMU_BT_TRIGGER_SRC_T {
    HAL_CMU_BT_TRIGGER_SRC_0,
    HAL_CMU_BT_TRIGGER_SRC_1,
    HAL_CMU_BT_TRIGGER_SRC_2,
    HAL_CMU_BT_TRIGGER_SRC_3,

    HAL_CMU_BT_TRIGGER_SRC_QTY,
};

typedef void (*HAL_CMU_BT_TRIGGER_HANDLER_T)(enum HAL_CMU_BT_TRIGGER_SRC_T src);

enum HAL_CMU_AXI_CLK_ID_T {
    HAL_CMU_AXI_CLK_AHB                 = 0,
    HAL_CMU_AXI_CLK_BTH                 = 1,
    HAL_CMU_AXI_CLK_WF                  = 2,
    HAL_CMU_AXI_CLK_DISPLAY             = 3,
    HAL_CMU_AXI_CLK_FLASH               = 4,
    HAL_CMU_AXI_CLK_GPU                 = 5,
    HAL_CMU_AXI_CLK_GPV                 = 6,
    HAL_CMU_AXI_CLK_DSP                 = 7,
    HAL_CMU_AXI_CLK_M55                 = 8,
    HAL_CMU_AXI_CLK_MAIN                = 9,
    HAL_CMU_AXI_CLK_PSRAM0              = 10,
    HAL_CMU_AXI_CLK_STORE               = 11,
    HAL_CMU_AXI_CLK_M55_S1              = 12,
    HAL_CMU_AXI_CLK_SRAM0               = 13,
    HAL_CMU_AXI_CLK_SRAM1               = 14,
    HAL_CMU_AXI_CLK_SRAM2               = 15,
    HAL_CMU_AXI_CLK_SRAM3               = 16,
    HAL_CMU_AXI_CLK_BTC                 = 17,
    HAL_CMU_AXI_CLK_M55_S0              = 18,
    HAL_CMU_AXI_CLK_STORE_NIC           = 19,
    HAL_CMU_AXI_BYPASS_CG_ROM           = 20,
    HAL_CMU_AXI_BYPASS_CG_RAM           = 21,
    HAL_CMU_AXI_CLK_AON                 = 22,
    HAL_CMU_AXI_CLK_PSRAM_MC            = 23,
    HAL_CMU_AXI_CLK_SRAM4               = 24,
    HAL_CMU_AXI_CLK_SRAM5               = 25,
    HAL_CMU_AXI_CLK_SRAM_G0             = 26,
    HAL_CMU_AXI_CLK_WF_M                = 27,
    HAL_CMU_AXI_CLK_PSRAM1              = 28,
    HAL_CMU_AXI_CLK_SRAM6               = 29,
    HAL_CMU_AXI_CLK_SRAM7               = 30,
    HAL_CMU_AXI_CLK_SRAM_G1             = 31,

    HAL_CMU_AXI_CLK_QTY,
};

enum HAL_CMU_PU_OSC_USER_T {
    HAL_CMU_PU_OSC_USER_SEL_OSC         = (1 << 0),
    HAL_CMU_PU_OSC_USER_BTH_PLL         = (1 << 1),
    HAL_CMU_PU_OSC_USER_AXI_PLL         = (1 << 2),
    HAL_CMU_PU_OSC_USER_RCX8_CALIB      = (1 << 3),
    HAL_CMU_PU_OSC_USER_RC2M_CALIB      = (1 << 4),
    HAL_CMU_PU_OSC_USER_EXTPMU_RC_CALIB = (1 << 5),
};

enum HAL_CMU_CLK_SEL_OSC_USER_T {
    HAL_CMU_CLK_SEL_OSC_USER_SYS        = (1 << 0),
    HAL_CMU_CLK_SEL_OSC_USER_CODEC      = (1 << 1),
    HAL_CMU_CLK_SEL_OSC_USER_BTC        = (1 << 2),
};

enum HAL_CMU_AXI_FREQ_USER_T {
    HAL_CMU_AXI_FREQ_USER_M55C0,
    HAL_CMU_AXI_FREQ_USER_M55C1,
    HAL_CMU_AXI_FREQ_USER_M55C2,
    HAL_CMU_AXI_FREQ_USER_USB,
    HAL_CMU_AXI_FREQ_USER_EMMC,
    HAL_CMU_AXI_FREQ_USER_SDIO,
    HAL_CMU_AXI_FREQ_USER_APP_0,

    HAL_CMU_AXI_FREQ_USER_QTY,
    HAL_CMU_AXI_FREQ_USER_M55 = HAL_CMU_AXI_FREQ_USER_M55C0,
};

enum HAL_CMU_CODEC_DMA_ACK_T {
    HAL_CMU_CODEC_ADC1_DMA_ACK          = (1 << 0),
    HAL_CMU_CODEC_ADC2_DMA_ACK          = (1 << 1),
    HAL_CMU_CODEC_DAC1_DMA_ACK          = (1 << 2),
    HAL_CMU_CODEC_DAC2_DMA_ACK          = (1 << 3),
    HAL_CMU_CODEC_DAC3_DMA_ACK          = (1 << 4),
    HAL_CMU_CODEC_ADC3_DMA_ACK          = (1 << 5),

    HAL_CMU_CODEC_DMA_ACK_ALL           = (0x3F << 0),
};

enum HAL_MEMSC_AON_ID_T {
    HAL_MEMSC_AON_ID_0,
    HAL_MEMSC_AON_ID_1,
    HAL_MEMSC_AON_ID_2,
    HAL_MEMSC_AON_ID_3,
    HAL_MEMSC_AON_ID_4,
    HAL_MEMSC_AON_ID_5,
    HAL_MEMSC_AON_ID_6,
    HAL_MEMSC_AON_ID_7,
    HAL_MEMSC_AON_ID_8,
    HAL_MEMSC_AON_ID_9,
    HAL_MEMSC_AON_ID_10,
    HAL_MEMSC_AON_ID_11,
    HAL_MEMSC_AON_ID_12,
    HAL_MEMSC_AON_ID_13,
    HAL_MEMSC_AON_ID_14,
    HAL_MEMSC_AON_ID_15,

    HAL_MEMSC_AON_ID_QTY
};
#define HAL_MEMSC_AON_ID_T                  HAL_MEMSC_AON_ID_T

enum HAL_CMU_CPU_IDX_T {
    HAL_CMU_CPU_SYS_M55C0,
    HAL_CMU_CPU_SYS_M55C1,
    HAL_CMU_CPU_SYS_M55C2,

    HAL_CMU_CPU_IDX_QTY,
    HAL_CMU_CPU_MCU_CORE0 = HAL_CMU_CPU_SYS_M55C0,
    HAL_CMU_CPU_SYS_CORE0 = HAL_CMU_CPU_SYS_M55C0,
    HAL_CMU_CPU_SYS_CORE1 = HAL_CMU_CPU_SYS_M55C1,
    HAL_CMU_CPU_SYS_CORE2 = HAL_CMU_CPU_SYS_M55C2,
};

enum HAL_CMU_CPU_REG_IDX_T {
    HAL_CMU_CPU_REG_PC,
    HAL_CMU_CPU_REG_LR,
    HAL_CMU_CPU_REG_SP,

    HAL_CMU_CPU_REG_IDX_QTY,
};

enum HAL_CMU_L2CACHE_TARGET_T {
    HAL_CMU_L2CACHE_TARGET_M55C0_FLASH = (1 << 0),
    HAL_CMU_L2CACHE_TARGET_M55C0_PSRAM = (1 << 1),
    HAL_CMU_L2CACHE_TARGET_M55C1_FLASH = (1 << 2),
    HAL_CMU_L2CACHE_TARGET_M55C1_PSRAM = (1 << 3),
};

enum HAL_CMU_JTAG_SEL_T {
    HAL_CMU_JTAG_SEL_M55_C0, //M55 CORE0
    HAL_CMU_JTAG_SEL_M55_C1, //M55 CORE1
    HAL_CMU_JTAG_SEL_M55_C2, //M55 CORE2
};

enum HAL_CMU_CP_SUBSYS_ID_T {
    HAL_CMU_CP_SUBSYS_ID_0,
    HAL_CMU_CP_SUBSYS_ID_1,

    HAL_CMU_CP_SUBSYS_ID_QTY
};

enum HAL_CMU_CPU_ID_T {
    HAL_CMU_CPU0,
    HAL_CMU_CPU1,
    HAL_CMU_CPU2,

    HAL_CMU_CPU_QTY,
};

struct HAL_CMU_NS_BOOT_PARAM_T {
    uint16_t pll_user_map[HAL_CMU_PLL_QTY];
    uint32_t pmu_vcore_req;
};

#define DSP_M55_ADDR_CPU_TO_DEV
uint32_t dsp_m55_addr_cpu_to_dev(uint32_t addr);

#define DSP_M55C1_ADDR_CPU_TO_DEV
uint32_t dsp_m55c1_addr_cpu_to_dev(uint32_t addr);

#define DSP_M55C2_ADDR_CPU_TO_DEV
uint32_t dsp_m55c2_addr_cpu_to_dev(uint32_t addr);

#define DSP_HIFI4_ADDR_CPU_TO_DEV
uint32_t dsp_hifi4_addr_cpu_to_dev(uint32_t addr);

#define CP_ADDR_CPU_TO_DEV
uint32_t cp_addr_cpu_to_dev(uint32_t addr);

uint32_t cp_addr_dev_to_cpu(uint32_t addr);

#define CP1_ADDR_CPU_TO_DEV
uint32_t cp1_addr_cpu_to_dev(uint32_t addr);

uint32_t cp1_addr_dev_to_cpu(uint32_t addr);

int hal_cmu_axi_freq_req(enum HAL_CMU_AXI_FREQ_USER_T user, enum HAL_CMU_AXI_FREQ_T freq);

enum HAL_CMU_AXI_FREQ_T hal_cmu_axi_freq_get(void);

int hal_cmu_fast_timer_init(void);

int hal_cmu_axi_bus_set_div(uint32_t div);

int hal_cmu_bus_set_div(uint32_t div);

enum HAL_CMU_PLL_T hal_cmu_get_audio_pll(void);

void hal_cmu_anc_enable(enum HAL_CMU_ANC_CLK_USER_T user);

void hal_cmu_anc_disable(enum HAL_CMU_ANC_CLK_USER_T user);

int hal_cmu_anc_get_status(enum HAL_CMU_ANC_CLK_USER_T user);

uint32_t hal_cmu_get_aon_chip_id(void);

void hal_cmu_pdm_clock_out(uint32_t clk_map, bool vad_clk_en);

void hal_cmu_vad_pdm_data_in(uint32_t data_map);

uint32_t hal_cmu_get_aon_revision_id(void);

void hal_cmu_cp_subsys_wakeup_safe(void);

void hal_cmu_cp_subsys_enable(uint32_t sp);

void hal_cmu_cp_subsys_disable(void);

void hal_cmu_cp_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_cp_subsys1_wakeup_safe(void);

void hal_cmu_cp_subsys1_enable(uint32_t sp);

void hal_cmu_cp_subsys1_disable(void);

void hal_cmu_cp1_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_cp_enable(uint32_t sp, uint32_t entry);

void hal_cmu_cp_disable(void);

uint32_t hal_cmu_cp_get_entry_addr(void);

uint32_t hal_cmu_get_ram_boot_addr(void);

void hal_cmu_sens_clock_enable(void);

void hal_cmu_sens_clock_disable(void);

void hal_cmu_sens_reset_set(void);

void hal_cmu_sens_reset_clear(void);

void hal_cmu_sens_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_sens_ram_cfg(void);

void hal_cmu_bth_clock_enable(void);

void hal_cmu_bth_clock_disable(void);

void hal_cmu_bth_reset_set(void);

void hal_cmu_bth_reset_clear(void);

void hal_cmu_bth_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_bth_ram_cfg(void);

void hal_cmu_btc_dpd_ram_enable(uint32_t *old_ram_sel, uint32_t *old_sleep_cfg);

void hal_cmu_btc_dpd_ram_disable(uint32_t old_ram_sel, uint32_t old_sleep_cfg);

void hal_cmu_btc_ram_cfg(void);

void hal_cmu_btc_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_ram_cfg_sel_update(uint32_t map, enum SHR_RAM_C_CFG_TYPE_T sel);

uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size);

void hal_cmu_wifi_clock_enable(void);

void hal_cmu_wifi_clock_disable(void);

void hal_cmu_wifi_reset_set(void);

void hal_cmu_wifi_reset_clear(void);

void hal_cmu_wifi_cpu_reset_clear(void);

void hal_cmu_wifi_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_wifi_dpd_ram_enable(uint32_t map, uint32_t *old_ram_sel, uint32_t *old_sleep_cfg);

void hal_cmu_wifi_dpd_ram_disable(uint32_t map, uint32_t old_ram_sel, uint32_t old_sleep_cfg);

void  hal_cmu_sys_ramb_sel_c0itcm(uint32_t map);

void hal_cmu_wifi_ram_cfg(void);

void hal_cmu_wifi_ram_cfg_disable(void);

void hal_cmu_aon_ram_cfg(void);

int hal_cmu_sys_is_using_audpll(void);

int hal_cmu_flash_is_using_audpll(void);

void hal_cmu_sys_flash_io_enable(void);

void hal_cmu_bth_flash_io_enable(void);

void hal_cmu_codec_set_fault_mask2(uint32_t msk0, uint32_t msk1);

void hal_cmu_codec_dma_ack_select(enum HAL_CMU_CODEC_DMA_ACK_T ack, bool sys_dma);

int hal_cmu_i2s_mclk_set_div(enum HAL_I2S_ID_T id, uint32_t div);

int hal_cmu_i2s_mclk_set_src(enum HAL_I2S_ID_T id, enum HAL_CMU_I2S_MCLK_SRC_T src);

int hal_cmu_i2s_trigger_sel(bool sys_i2s_en);

void hal_cmu_dcdc_clock_enable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_dcdc_clock_disable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_dcdc_clock_init(uint32_t id);

void hal_cmu_auto_switch_rc_enable(void);

void hal_cmu_auto_switch_rc_disable(void);

void hal_cmu_pu_osc_enable(enum HAL_CMU_PU_OSC_USER_T user);

void hal_cmu_pu_osc_disable(enum HAL_CMU_PU_OSC_USER_T user);

void hal_cmu_select_rc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

void hal_cmu_select_osc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

void hal_cmu_bt_rc_wakeup(int enable);

void hal_cmu_wifi_rc_wakeup(int enable);

int hal_cmu_gpio_fast_wakeup_enable(uint32_t pin, uint32_t pol);

int hal_cmu_gpio_fast_wakeup_disable(uint32_t pin);

uint32_t hal_cmu_get_osc_ready_cycle_cnt(void);

uint32_t hal_cmu_get_osc_switch_overhead(void);

int hal_cmu_bt_trigger_set_handler(enum HAL_CMU_BT_TRIGGER_SRC_T src, HAL_CMU_BT_TRIGGER_HANDLER_T hdlr);

int hal_cmu_bt_trigger_enable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

int hal_cmu_bt_trigger_disable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

void hal_cmu_main_module_init(void);

void hal_cmu_bth_ram_cfg(void);

void hal_cmu_sys_m55_itcm_cfg(int enable);

void hal_cmu_sys_m55_dtcm_cfg(int enable);

void hal_cmu_sys_m55c1_tcm_cfg(int enable);

void hal_cmu_sys_ram_cfg(void);

void hal_cmu_sys_dsp_tcm_cfg(int enable);

void hal_cmu_m55_clock_enable(void);

void hal_cmu_m55_clock_disable(void);

void hal_cmu_m55_reset_set(void);

void hal_cmu_m55_reset_clear(void);

void hal_cmu_m55_cpu_reset_set(void);

void hal_cmu_m55_cpu_reset_clear(uint32_t vector);

void hal_cmu_m55_start_cpu(void);

void hal_cmu_m55c1_clock_enable(void);

void hal_cmu_m55c1_clock_disable(void);

void hal_cmu_m55c1_reset_set(void);

void hal_cmu_m55c1_reset_clear(void);

void hal_cmu_m55c1_cpu_reset_set(void);

void hal_cmu_m55c1_cpu_reset_clear(uint32_t vector);

void hal_cmu_m55c1_start_cpu(void);

void hal_cmu_m55c2_clock_enable(void);

void hal_cmu_m55c2_clock_disable(void);

void hal_cmu_m55c2_reset_set(void);

void hal_cmu_m55c2_reset_clear(void);

void hal_cmu_m55c2_cpu_reset_set(void);

void hal_cmu_m55c2_cpu_reset_clear(uint32_t vector);

void hal_cmu_m55c2_start_cpu(void);

void hal_cmu_m55c3_clock_enable(void);

void hal_cmu_m55c3_clock_disable(void);

void hal_cmu_m55c3_reset_set(void);

void hal_cmu_m55c3_reset_clear(void);

void hal_cmu_m55c3_cpu_reset_set(void);

void hal_cmu_m55c3_cpu_reset_clear(uint32_t vector);

void hal_cmu_m55c3_start_cpu(void);

void hal_cmu_dsp_clock_enable(void);

void hal_cmu_dsp_clock_disable(void);

void hal_cmu_dsp_reset_set(void);

void hal_cmu_dsp_reset_clear(void);

void hal_cmu_dsp_cpu_reset_set(void);

void hal_cmu_dsp_cpu_reset_clear(uint32_t entry);

void hal_cmu_dsp_start_cpu(void);

void hal_cmu_dsp_set_vector(uint32_t entry);

void hal_cmu_psram_clock_enable(void);

void hal_cmu_psram_clock_disable(void);

void hal_cmu_psram_soft_reset(void);

void hal_cmu_psram_dll_clock_enable(void);

void hal_cmu_psram_dll_clock_disable(void);

void hal_cmu_psram_dll_reset_set(void);

void hal_cmu_psram_dll_reset_clear(void);

void hal_cmu_psram_phy_init(int dual);

void hal_cmu_psram_phy_bypass_cfg(void);

void hal_cmu_psram_phy_sleep(void);

void hal_cmu_psram_phy_wakeup(int dual);

void hal_cmu_psram_auto_lp_cfg_set(void);

void hal_cmu_psram_auto_lp_cfg_clear(void);

void hal_cmu_apsram_clock_enable(void);

void hal_cmu_apsram_clock_disable(void);

void hal_cmu_apsram_clock_gate_enable(void);

void hal_cmu_apsram_pin_dpd(uint32_t id);

void hal_cmu_apsram_pin_sleep(uint32_t id);

void hal_cmu_apsram_pin_wakeup(uint32_t id);

void hal_cmu_apsram_sleep(void);

void hal_cmu_apsram_wakeup(void);

void hal_cmu_jtag_select(enum HAL_CMU_JTAG_SEL_T sel, bool shared);

void hal_cmu_dsi_phy_reset_set(void);

void hal_cmu_dsi_phy_reset_clear(void);

void hal_cmu_dsi_clock_enable(void);

void hal_cmu_dsi_clock_disable(void);

void hal_cmu_dsi_sleep(void);

void hal_cmu_dsi_wakeup(void);

void hal_cmu_dsi1_phy_reset_set(void);

void hal_cmu_dsi1_phy_reset_clear(void);

void hal_cmu_dsi1_clock_enable(void);

void hal_cmu_dsi1_clock_disable(void);

void hal_cmu_dsi1_sleep(void);

void hal_cmu_dsi1_wakeup(void);

void hal_cmu_lcdc_sleep(void);

void hal_cmu_lcdc_wakeup(void);

void hal_cmu_sys_periph_dma_cfg0_req_init(void);

void hal_cmu_sys_module_init(void);

void hal_cmu_sys_usb_clock_enable(void);

void hal_cmu_sys_usb_clock_disable(void);

void hal_cmu_sys_emmc0_clock_enable(uint32_t freq);

void hal_cmu_sys_emmc0_clock_disable(void);

void hal_cmu_sys_sdmmc0_clock_enable(void);

void hal_cmu_sys_sdmmc0_clock_disable(void);

int hal_cmu_axi_sys_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

enum HAL_CMU_AXI_FREQ_T hal_cmu_axi_sys_get_freq(void);

enum HAL_CMU_PLL_T hal_cmu_get_axi_sys_pll(void);

int hal_cmu_axi_sys_select_pll(enum HAL_CMU_PLL_T pll);

void hal_cmu_init_axi_pll_selection(void);

uint32_t hal_cmu_axi_get_audio_pll_in_use(void);

uint32_t hal_cmu_axi_clock_set_mode(enum HAL_CMU_AXI_CLK_ID_T id, uint32_t manual);

void hal_cmu_axi_clock_set_force(enum HAL_CMU_AXI_CLK_ID_T id, uint32_t manual);

int hal_cmu_m55c1_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

int hal_cmu_m55c2_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

void hal_cmu_m55c0_qos_init(void);

void hal_cmu_m55c1_qos_init(void);

void hal_cmu_m55c2_qos_init(void);

void hal_cmu_m55c3_qos_init(void);

int hal_cmu_u55_set_freq(enum HAL_CMU_U55_FREQ_T freq);

void hal_cmu_osc_x8_enable(void);

void hal_cmu_osc_x8_disable(void);

void hal_cmu_acquire_x2_x4_x8(void);

void hal_cmu_release_x2_x4_x8(void);

void hal_cmu_boot_flash_reset_pulse(void);

void hal_cmu_force_sys_pll_div(uint32_t div);

uint32_t hal_cmu_axi_clock_mode_all_manual(void);

void hal_cmu_axi_clock_mode_restore(uint32_t val);

int hal_cmu_axi_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

int hal_cmu_axi_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

void hal_cmu_axi_osc_x2_enable(int pu_on);

void hal_cmu_axi_osc_x4_enable(int pu_on);

void hal_cmu_btpcm_sel_cfg(bool sel_sys_pcm);

void hal_cmu_axi_acquire_x2_x4(void);

void hal_cmu_axi_release_x2_x4(void);

uint32_t hal_cmu_get_cpu_reg(enum HAL_CMU_CPU_IDX_T core, enum HAL_CMU_CPU_REG_IDX_T reg);

void hal_cmu_fast_timer_load(void);

void hal_cmu_spi_slave_select(int sel_bth);

void hal_cmu_flash2_clock_enable(void);

void hal_cmu_flash2_clock_disable(void);

void hal_cmu_clock_req_in_for_osc(int enable);

void hal_cmu_clock_req_in_for_rc(int enable);

uint32_t hal_cmu_cpudump_get_sys_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_sys_last_lr_addr(void);

uint32_t hal_cmu_cpudump_get_bth_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_bth_last_lr_addr(void);

uint32_t hal_cmu_cpudump_get_btc_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_wf_last_pc_addr(void);

void hal_cmu_qspi_iomux_sel(uint8_t id);

uint32_t hal_cmu_aon_24m_force_enable(void);

void hal_cmu_aon_24m_restore(uint32_t val);

int hal_cmu_cp_subsys_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

int hal_cmu_cp_subsys1_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

int hal_subsysfreq_req(enum HAL_CMU_CP_SUBSYS_ID_T subsys_id, enum HAL_CMU_FREQ_T freq);

void hal_cmu_coex_init();

void hal_cmu_coex_get(void* coexbuf, uint8_t star_pos, uint8_t len);

void hal_cmu_coex_set(void* coexbuf, uint8_t star_pos, uint8_t len);

void hal_cmu_vad_clk_ch_sel(bool pdm_sel);

void hal_cmu_vad_clock_enable(void);

void hal_cmu_vad_clock_disable(void);

void hal_cmu_vad_reset_set(void);

void hal_cmu_vad_reset_clear(void);

void hal_cmu_crypto_clock_enable(void);

void hal_cmu_crypto_clock_disable(void);

#ifdef __cplusplus
}
#endif

#endif
