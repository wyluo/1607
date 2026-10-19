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
#ifndef __HAL_MAINCMU_BEST1605_H__
#define __HAL_MAINCMU_BEST1605_H__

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
#if defined(AUD_PLL_DOUBLE)
    HAL_CMU_AXI_FREQ_240M,
    HAL_CMU_AXI_FREQ_290M,
    HAL_CMU_AXI_FREQ_340M,
    HAL_CMU_AXI_FREQ_390M,
#endif

    HAL_CMU_AXI_FREQ_QTY,
};

enum HAL_CMU_U55_FREQ_T {
    HAL_CMU_U55_FREQ_32K = HAL_CMU_AXI_FREQ_32K,
    HAL_CMU_U55_FREQ_3M = HAL_CMU_AXI_FREQ_3M,
    HAL_CMU_U55_FREQ_3P25M = HAL_CMU_AXI_FREQ_3P25M,
    HAL_CMU_U55_FREQ_6M = HAL_CMU_AXI_FREQ_6M,
    HAL_CMU_U55_FREQ_6P5M = HAL_CMU_AXI_FREQ_6P5M,
    HAL_CMU_U55_FREQ_12M = HAL_CMU_AXI_FREQ_12M,
    HAL_CMU_U55_FREQ_13M = HAL_CMU_AXI_FREQ_13M,
    HAL_CMU_U55_FREQ_15M = HAL_CMU_AXI_FREQ_15M,
    HAL_CMU_U55_FREQ_18M = HAL_CMU_AXI_FREQ_18M,
    HAL_CMU_U55_FREQ_21M = HAL_CMU_AXI_FREQ_21M,
    HAL_CMU_U55_FREQ_24M = HAL_CMU_AXI_FREQ_24M,
    HAL_CMU_U55_FREQ_26M = HAL_CMU_AXI_FREQ_26M,
    HAL_CMU_U55_FREQ_36M = HAL_CMU_AXI_FREQ_36M,
    HAL_CMU_U55_FREQ_42M = HAL_CMU_AXI_FREQ_42M,
    HAL_CMU_U55_FREQ_48M = HAL_CMU_AXI_FREQ_48M,
    HAL_CMU_U55_FREQ_52M = HAL_CMU_AXI_FREQ_52M,
    HAL_CMU_U55_FREQ_60M = HAL_CMU_AXI_FREQ_60M,
    HAL_CMU_U55_FREQ_72M = HAL_CMU_AXI_FREQ_72M,
    HAL_CMU_U55_FREQ_78M = HAL_CMU_AXI_FREQ_78M,
    HAL_CMU_U55_FREQ_84M = HAL_CMU_AXI_FREQ_84M,
    HAL_CMU_U55_FREQ_96M = HAL_CMU_AXI_FREQ_96M,
    HAL_CMU_U55_FREQ_104M = HAL_CMU_AXI_FREQ_104M,
    HAL_CMU_U55_FREQ_120M = HAL_CMU_AXI_FREQ_120M,
    HAL_CMU_U55_FREQ_144M = HAL_CMU_AXI_FREQ_144M,
    HAL_CMU_U55_FREQ_168M = HAL_CMU_AXI_FREQ_168M,
    HAL_CMU_U55_FREQ_192M = HAL_CMU_AXI_FREQ_192M,
    HAL_CMU_U55_FREQ_208M = HAL_CMU_AXI_FREQ_192M,
#if defined(AUD_PLL_DOUBLE)
    HAL_CMU_U55_FREQ_240M = HAL_CMU_AXI_FREQ_240M,
    HAL_CMU_U55_FREQ_290M = HAL_CMU_AXI_FREQ_290M,
    HAL_CMU_U55_FREQ_340M = HAL_CMU_AXI_FREQ_340M,
    HAL_CMU_U55_FREQ_390M = HAL_CMU_AXI_FREQ_390M,
#endif

    HAL_CMU_U55_FREQ_QTY = HAL_CMU_AXI_FREQ_QTY
};

enum HAL_CMU_CLOCK_OUT_ID_T {
    HAL_CMU_CLOCK_OUT_AON_16K           = 0x00,
    HAL_CMU_CLOCK_OUT_AON_32K           = 0x01,
    HAL_CMU_CLOCK_OUT_AON_OSC           = 0x02,
    HAL_CMU_CLOCK_OUT_AON_OSCX2         = 0x03,
    HAL_CMU_CLOCK_OUT_AON_OSCX4         = 0x04,
    HAL_CMU_CLOCK_OUT_AON_OSCX8         = 0x05,
    HAL_CMU_CLOCK_OUT_AON_DIG_OSCX2     = 0x06,
    HAL_CMU_CLOCK_OUT_AON_DIG_OSCX4     = 0x07,
    HAL_CMU_CLOCK_OUT_AON_DCDC          = 0x08,
    HAL_CMU_CLOCK_OUT_AON_PVT           = 0x09,
    HAL_CMU_CLOCK_OUT_AON_SYS           = 0x0A,

    HAL_CMU_CLOCK_OUT_BT_NONE           = 0x40,
    HAL_CMU_CLOCK_OUT_BT_32K            = 0x41,
    HAL_CMU_CLOCK_OUT_BT_SYS            = 0x42,
    HAL_CMU_CLOCK_OUT_BT_48M            = 0x43,
    HAL_CMU_CLOCK_OUT_BT_24M            = 0x44,
    HAL_CMU_CLOCK_OUT_BT_ADC            = 0x45,
    HAL_CMU_CLOCK_OUT_BT_ADCD3          = 0x46,
    HAL_CMU_CLOCK_OUT_BT_DAC            = 0x47,
    HAL_CMU_CLOCK_OUT_BT_ADCD10         = 0x48,
    HAL_CMU_CLOCK_OUT_BT_BLE2M          = 0x4A,

    HAL_CMU_CLOCK_OUT_SYS_32K           = 0x60,
    HAL_CMU_CLOCK_OUT_SYS_OSC           = 0x61,
    HAL_CMU_CLOCK_OUT_SYS_M55           = 0x62,
    HAL_CMU_CLOCK_OUT_SYS_U55           = 0x63,
    HAL_CMU_CLOCK_OUT_SYS_DSP           = 0x64,
    HAL_CMU_CLOCK_OUT_SYS_SYS           = 0x65,
    HAL_CMU_CLOCK_OUT_SYS_GPU           = 0x66,
    HAL_CMU_CLOCK_OUT_SYS_FLASH0        = 0x67,
    HAL_CMU_CLOCK_OUT_SYS_FLASH1        = 0x68,
    HAL_CMU_CLOCK_OUT_SYS_PSRAM         = 0x69,
    HAL_CMU_CLOCK_OUT_SYS_APSRAM        = 0x6A,
    HAL_CMU_CLOCK_OUT_SYS_LCDCP         = 0x6B,
    HAL_CMU_CLOCK_OUT_SYS_PIX           = 0x6C,
    HAL_CMU_CLOCK_OUT_SYS_QSPI          = 0x6D,
    HAL_CMU_CLOCK_OUT_SYS_DSI           = 0x6E,
    HAL_CMU_CLOCK_OUT_SYS_USB           = 0x6F,
    HAL_CMU_CLOCK_OUT_SYS_PCLK          = 0x70,
    HAL_CMU_CLOCK_OUT_SYS_I2S0          = 0x71,
    HAL_CMU_CLOCK_OUT_SYS_I2S1          = 0x72,
    HAL_CMU_CLOCK_OUT_SYS_PCM           = 0x73,
    HAL_CMU_CLOCK_OUT_SYS_SPDIF0        = 0x74,
    HAL_CMU_CLOCK_OUT_SYS_SDMMC         = 0x75,
    HAL_CMU_CLOCK_OUT_SYS_SDIO          = 0x76,
    HAL_CMU_CLOCK_OUT_SYS_I3C           = 0x77,
    HAL_CMU_CLOCK_OUT_SYS_SPI0          = 0x78,
    HAL_CMU_CLOCK_OUT_SYS_SPI1          = 0x79,
    HAL_CMU_CLOCK_OUT_SYS_SPI2          = 0x7A,
    HAL_CMU_CLOCK_OUT_SYS_SPI3          = 0x7B,
    HAL_CMU_CLOCK_OUT_SYS_ISPI          = 0x7C,
    HAL_CMU_CLOCK_OUT_SYS_UART0         = 0x7D,
    HAL_CMU_CLOCK_OUT_SYS_UART1         = 0x7E,
    HAL_CMU_CLOCK_OUT_SYS_I2C           = 0x7F,
    HAL_CMU_CLOCK_OUT_SYS_JTAG          = 0x80,
    HAL_CMU_CLOCK_OUT_SYS_JTAG1         = 0x81,
    HAL_CMU_CLOCK_OUT_SYS_PWM0          = 0x82,
    HAL_CMU_CLOCK_OUT_SYS_PWM1          = 0x83,
    HAL_CMU_CLOCK_OUT_SYS_PWM2          = 0x84,
    HAL_CMU_CLOCK_OUT_SYS_PWM3          = 0x85,
    HAL_CMU_CLOCK_OUT_SYS_TIMER0        = 0x86,
    HAL_CMU_CLOCK_OUT_SYS_TIMER1        = 0x87,
    HAL_CMU_CLOCK_OUT_SYS_TIMER2        = 0x88,
    HAL_CMU_CLOCK_OUT_SYS_TIMER3        = 0x89,
    HAL_CMU_CLOCK_OUT_SYS_WDT           = 0x8A,
    HAL_CMU_CLOCK_OUT_SYS_RC1M          = 0x8B,
    HAL_CMU_CLOCK_OUT_SYS_I3C_SCLK      = 0x8C,
    HAL_CMU_CLOCK_OUT_SYS_CAM_SPI_SCLK  = 0x8D,
    HAL_CMU_CLOCK_OUT_SYS_SPI0_SCK      = 0x8E,
    HAL_CMU_CLOCK_OUT_SYS_SPI1_SCK      = 0x8F,
    HAL_CMU_CLOCK_OUT_SYS_SPI2_SCK      = 0x90,
    HAL_CMU_CLOCK_OUT_SYS_SPI3_SCK      = 0x91,
    HAL_CMU_CLOCK_OUT_SYS_PVT_PSRAM     = 0x92,
    HAL_CMU_CLOCK_OUT_SYS_PVT           = 0x93,
    HAL_CMU_CLOCK_OUT_SYS_SPI_SLV       = 0x94,

    HAL_CMU_CLOCK_OUT_CODEC_ADC_ANA     = 0xA0,
    HAL_CMU_CLOCK_OUT_CODEC_CODEC       = 0xA1,
    HAL_CMU_CLOCK_OUT_CODEC_ANC_IIR     = 0xA2,
    HAL_CMU_CLOCK_OUT_CODEC_RS_DAC      = 0xA3,
    HAL_CMU_CLOCK_OUT_CODEC_RS_ADC      = 0xA4,
    HAL_CMU_CLOCK_OUT_CODEC_FIR         = 0xA5,
    HAL_CMU_CLOCK_OUT_CODEC_PSAP        = 0xA6,
    HAL_CMU_CLOCK_OUT_CODEC_EQ_IIR      = 0xA7,
    HAL_CMU_CLOCK_OUT_CODEC_ADC_DSF     = 0xA8,
    HAL_CMU_CLOCK_OUT_CODEC_DAC_USF     = 0xA9,
    HAL_CMU_CLOCK_OUT_CODEC_CI2S        = 0xAA,
    HAL_CMU_CLOCK_OUT_CODEC_HCLK        = 0xAB,

    HAL_CMU_CLOCK_OUT_BTH_32K           = 0xC0,
    HAL_CMU_CLOCK_OUT_BTH_SYS           = 0xC1,
    HAL_CMU_CLOCK_OUT_BTH_FLASH0        = 0xC2,
    HAL_CMU_CLOCK_OUT_BTH_PCLK          = 0xC3,
    HAL_CMU_CLOCK_OUT_BTH_ISPI          = 0xC4,
    HAL_CMU_CLOCK_OUT_BTH_SPI0          = 0xC5,
    HAL_CMU_CLOCK_OUT_BTH_SPI1          = 0xC6,
    HAL_CMU_CLOCK_OUT_BTH_SPI2          = 0xC7,
    HAL_CMU_CLOCK_OUT_BTH_UART0         = 0xC8,
    HAL_CMU_CLOCK_OUT_BTH_UART1         = 0xC9,
    HAL_CMU_CLOCK_OUT_BTH_UART2         = 0xCA,
    HAL_CMU_CLOCK_OUT_BTH_I2S0          = 0xCB,
    HAL_CMU_CLOCK_OUT_BTH_I2S1          = 0xCC,
    HAL_CMU_CLOCK_OUT_BTH_I2C           = 0xCD,
    HAL_CMU_CLOCK_OUT_BTH_SPI_SLV       = 0xCE,
    HAL_CMU_CLOCK_OUT_BTH_PVT           = 0xCF,
    HAL_CMU_CLOCK_OUT_BTH_VAD           = 0xD0,
    HAL_CMU_CLOCK_OUT_BTH_PCM           = 0xD1,
};

enum HAL_CMU_I2S_MCLK_SRC_T {
    HAL_CMU_I2S_MCLK_SRC_NONE,
    HAL_CMU_I2S_MCLK_SRC_OSCD2,
    HAL_CMU_I2S_MCLK_SRC_OSC,
    HAL_CMU_I2S_MCLK_SRC_PLL,
};

#ifndef HAL_CMU_I2S_MCLK_ID_T
enum HAL_CMU_I2S_MCLK_ID_T {
    HAL_CMU_I2S_MCLK_PER                = 0x00,
    HAL_CMU_I2S_MCLK_OSCD2              = 0x01,
    HAL_CMU_I2S_MCLK_PLLI2S0            = 0x02,
    HAL_CMU_I2S_MCLK_PLLI2S1            = 0x03,
    HAL_CMU_I2S_MCLK_OSC                = 0x04,
    HAL_CMU_I2S_MCLK_PLLSPDIF0          = 0x05,
};
#define HAL_CMU_I2S_MCLK_ID_T               HAL_CMU_I2S_MCLK_ID_T
#endif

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
    HAL_CMU_RAM_CFG_SEL_AON,
    HAL_CMU_RAM_CFG_SEL_SYS,
};

#ifndef HAL_CMU_PLL_T
enum HAL_CMU_PLL_T {
    HAL_CMU_PLL_BB = 0,
    HAL_CMU_PLL_AUD = HAL_CMU_PLL_BB,
    HAL_CMU_PLL_USB,
    HAL_CMU_PLL_DSI,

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
    HAL_CMU_PLL_USER_GPU,
    HAL_CMU_PLL_USER_LCDC,
    HAL_CMU_PLL_USER_DSI,
    HAL_CMU_PLL_USER_IMGDMA,
    HAL_CMU_PLL_USER_FLASH,
    HAL_CMU_PLL_USER_FLASH1,
    HAL_CMU_PLL_USER_PSRAM,
    HAL_CMU_PLL_USER_APSRAM,
    HAL_CMU_PLL_USER_QSPI,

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
    HAL_CMU_AXI_CLK_AHB                  = 0,
    HAL_CMU_AXI_CLK_BTH                  = 1,
    HAL_CMU_AXI_CLK_SES                  = 2,
    HAL_CMU_AXI_CLK_DISPLAY              = 3,
    HAL_CMU_AXI_CLK_FLASH                = 4,
    HAL_CMU_AXI_CLK_FLASH1               = 5,
    HAL_CMU_AXI_CLK_GPU                  = 6,
    HAL_CMU_AXI_CLK_GPV                  = 7,
    HAL_CMU_AXI_CLK_DSP                  = 8,
    HAL_CMU_AXI_CLK_M55                  = 9,
    HAL_CMU_AXI_CLK_MAIN                 = 10,
    HAL_CMU_AXI_CLK_PSRAM_0              = 11,
    HAL_CMU_AXI_CLK_PSRAM_1              = 12,
    HAL_CMU_AXI_CLK_STORE                = 13,
    HAL_CMU_AXI_CLK_ROM                  = 14,
    HAL_CMU_AXI_CLK_SRAM0                = 15,
    HAL_CMU_AXI_CLK_SRAM1                = 16,
    HAL_CMU_AXI_CLK_SRAM2                = 17,
    HAL_CMU_AXI_CLK_SRAM3                = 18,
    HAL_CMU_AXI_CLK_BTC                  = 19,
    HAL_CMU_AXI_CLK_M55_S                = 20,
    HAL_CMU_AXI_CLK_STORE_NIC            = 21,
    HAL_CMU_AXI_CLK_AON                  = 24,
    HAL_CMU_AXI_CLK_PSRAM_MC             = 25,
    HAL_CMU_AXI_CLK_NPU_S0               = 26,
    HAL_CMU_AXI_CLK_NPU_S1               = 27,
    HAL_CMU_AXI_CLK_PSRAM1_0             = 28,
    HAL_CMU_AXI_CLK_PSRAM1_1             = 29,
    HAL_CMU_AXI_CLK_CAMEAR               = 30,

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
    HAL_CMU_CLK_SEL_OSC_USER_BTH        = (1 << 2),
    HAL_CMU_CLK_SEL_OSC_USER_BTC        = (1 << 3),
};

enum HAL_CMU_AXI_FREQ_USER_T {
    HAL_CMU_AXI_FREQ_USER_M55,
    HAL_CMU_AXI_FREQ_USER_DSP,
    HAL_CMU_AXI_FREQ_USER_USB,
    HAL_CMU_AXI_FREQ_USER_EMMC,
    HAL_CMU_AXI_FREQ_USER_SDIO,
    HAL_CMU_AXI_FREQ_USER_FIR,
    HAL_CMU_AXI_FREQ_USER_APP_0,
    HAL_CMU_AXI_FREQ_USER_MCPP_BOOST,

    HAL_CMU_AXI_FREQ_USER_M55_LOCK = HAL_CMU_AXI_FREQ_USER_APP_0,
    HAL_CMU_AXI_FREQ_USER_QTY,
};

enum HAL_CMU_CODEC_DMA_ACK_T {
    HAL_CMU_CODEC_ADC1_DMA_ACK = 0x01,
    HAL_CMU_CODEC_ADC2_DMA_ACK = 0x02,
    HAL_CMU_CODEC_DAC1_DMA_ACK = 0x04,
    HAL_CMU_CODEC_DAC2_DMA_ACK = 0x08,
    HAL_CMU_CODEC_DAC3_DMA_ACK = 0x10,
    // DSD/FIR/MC
    HAL_CMU_CODEC_OTHS_DMA_ACK = 0x20,

    HAL_CMU_CODEC_DMA_ACK_ALL  = 0x3F,
};

enum HAL_CMU_CPU_IDX_T {
    HAL_CMU_CPU_SYS_CORE0,
    HAL_CMU_CPU_BTH_CORE0,
    HAL_CMU_CPU_BTH_CORE1,

    HAL_CMU_CPU_IDX_QTY,
#ifdef BTH_AS_MAIN_MCU
    HAL_CMU_CPU_MCU_CORE0 = HAL_CMU_CPU_BTH_CORE0,
#else
    HAL_CMU_CPU_MCU_CORE0 = HAL_CMU_CPU_SYS_CORE0,
#endif
};

enum HAL_CMU_CPU_REG_IDX_T {
    HAL_CMU_CPU_REG_PC,
    HAL_CMU_CPU_REG_LR,
    HAL_CMU_CPU_REG_SP,

    HAL_CMU_CPU_REG_IDX_QTY,
};

enum HAL_CMU_DSP_CLOCK_SEL_T {
    HAL_CMU_DSP_CLOCK_SEL_SYS,
    HAL_CMU_DSP_CLOCK_SEL_BBPLL,
    HAL_CMU_DSP_CLOCK_SEL_USBPLL,
    HAL_CMU_DSP_CLOCK_SEL_RC,

    HAL_CMU_DSP_CLOCK_SEL_QTY,
};

enum HAL_CMU_JTAG_SEL_T {
    HAL_CMU_JTAG_SEL_M55_C0, //SYS M55 CORE0
    HAL_CMU_JTAG_SEL_BTH_C0, //BTH M33 CORE0
};

int hal_cmu_axi_freq_req(enum HAL_CMU_AXI_FREQ_USER_T user, enum HAL_CMU_AXI_FREQ_T freq);

enum HAL_CMU_AXI_FREQ_T hal_cmu_axi_freq_get(void);

int hal_cmu_fast_timer_init(void);

enum HAL_CMU_PLL_T hal_cmu_get_audio_pll(void);

void hal_cmu_anc_enable(enum HAL_CMU_ANC_CLK_USER_T user);

void hal_cmu_anc_disable(enum HAL_CMU_ANC_CLK_USER_T user);

int hal_cmu_anc_get_status(enum HAL_CMU_ANC_CLK_USER_T user);

int hal_cmu_codec_get_cmu_extra_div(void);

void hal_cmu_mcu_pdm_clock_out(uint32_t clk_map);

void hal_cmu_sens_pdm_clock_out(uint32_t clk_map);

void hal_cmu_mcu_pdm_data_in(uint32_t data_map);

void hal_cmu_sens_pdm_data_in(uint32_t data_map);

uint32_t hal_cmu_get_aon_chip_id(void);

uint32_t hal_cmu_get_aon_revision_id(void);

void hal_cmu_cp_enable(uint32_t sp, uint32_t entry);

void hal_cmu_cp_subsys_wakeup_safe(void);

void hal_cmu_cp_subsys_enable(uint32_t sp);

void hal_cmu_cp_subsys_disable(void);

void hal_cmu_cp_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_cp_disable(void);

uint32_t hal_cmu_cp_get_entry_addr(void);

uint32_t hal_cmu_get_ram_boot_addr(void);

void hal_cmu_bth_clock_enable(void);

void hal_cmu_bth_clock_disable(void);

void hal_cmu_bth_reset_set(void);

void hal_cmu_bth_reset_clear(void);

void hal_cmu_bth_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_jtag_select(enum HAL_CMU_JTAG_SEL_T sel, bool shared);

void hal_cmu_bth_ram_cfg(void);

void hal_cmu_btc_dpd_ram_enable(uint32_t *old_ram_sel, uint32_t *old_sleep_cfg);

void hal_cmu_btc_dpd_ram_disable(uint32_t old_ram_sel, uint32_t old_sleep_cfg);

void hal_cmu_btc_ram_cfg(void);

void hal_cmu_btc_start_cpu(uint32_t sp, uint32_t entry);

void hal_cmu_aon_ram_cfg(void);

void hal_cmu_ram_cfg_sel_update(uint32_t map, enum HAL_CMU_RAM_CFG_SEL_T sel);

uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size);

int hal_cmu_sys_is_using_audpll(void);

int hal_cmu_flash_is_using_audpll(void);

void hal_cmu_sys_flash_io_enable(void);

void hal_cmu_bth_flash_io_enable(void);

void hal_cmu_codec_set_fault_mask2(uint32_t msk0, uint32_t msk1);

void hal_cmu_codec_dma_ack_select(enum HAL_CMU_CODEC_DMA_ACK_T ack, bool sys_dma);

int hal_cmu_i2s_mclk_set_div(enum HAL_I2S_ID_T id, uint32_t div);

int hal_cmu_i2s_mclk_set_src(enum HAL_I2S_ID_T id, enum HAL_CMU_I2S_MCLK_SRC_T src);

void hal_cmu_dcdc_clock_enable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_dcdc_clock_disable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_auto_switch_rc_enable(void);

void hal_cmu_auto_switch_rc_disable(void);

uint8_t hal_cmu_get_rc_slow_clock_freq_mhz(void);

int hal_cmu_gpio_fast_wakeup_enable(uint32_t pin, uint32_t pol);

int hal_cmu_gpio_fast_wakeup_disable(uint32_t pin);

void hal_cmu_set_rc_div(uint32_t div);

void hal_cmu_select_rc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

void hal_cmu_select_osc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

void hal_cmu_reset_osc_clock_sel(void);

void hal_cmu_pu_osc_enable(enum HAL_CMU_PU_OSC_USER_T user);

void hal_cmu_pu_osc_disable(enum HAL_CMU_PU_OSC_USER_T user);

uint32_t hal_cmu_get_osc_ready_cycle_cnt(void);

uint32_t hal_cmu_get_osc_switch_overhead(void);

void hal_cmu_boot_dcdc_clock_enable(void);

void hal_cmu_boot_dcdc_clock_disable(void);

int hal_cmu_bt_trigger_set_handler(enum HAL_CMU_BT_TRIGGER_SRC_T src, HAL_CMU_BT_TRIGGER_HANDLER_T hdlr);

int hal_cmu_bt_trigger_enable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

int hal_cmu_bt_trigger_disable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

void hal_cmu_main_module_init(void);

void hal_cmu_bth_ram_cfg(void);

void hal_cmu_jtag_select_sys_m55(void);

void hal_cmu_jtag_select_sys_dsp(void);

void hal_cmu_jtag_select_sys_dual(void);

void hal_cmu_sys_m55_itcm_cfg(int enable);

void hal_cmu_sys_m55_dtcm_cfg(int enable);

void hal_cmu_sys_dsp_tcm_cfg(int enable);

void hal_cmu_m55_clock_enable(void);

void hal_cmu_m55_clock_disable(void);

void hal_cmu_m55_reset_set(void);

void hal_cmu_m55_reset_clear(void);

void hal_cmu_m55_cpu_reset_set(void);

void hal_cmu_m55_cpu_reset_clear(uint32_t vector);

void hal_cmu_m55_start_cpu(void);

void hal_cmu_hifi4_wakeup_safe(void);

void hal_cmu_dsp_clock_enable(void);

void hal_cmu_dsp_clock_disable(void);

int hal_cmu_dsp_clock_select(enum HAL_CMU_DSP_CLOCK_SEL_T sel);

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

void hal_cmu_psram_phy_sleep(void);

void hal_cmu_psram_phy_wakeup(int dual);

void hal_cmu_psram_auto_lp_cfg_set(void);

void hal_cmu_psram_auto_lp_cfg_clear(void);

void hal_cmu_apsram_clock_gate_enable(void);

void hal_cmu_apsram_clock_gate_disable(void);

void hal_cmu_apsram_pin_sleep(uint32_t id);

void hal_cmu_apsram_pin_wakeup(uint32_t id);

void hal_cmu_apsram_sleep(void);

void hal_cmu_apsram_wakeup(void);

void hal_cmu_apsram_clock_enable(void);

void hal_cmu_apsram_clock_disable(void);

void hal_cmu_apsram_reset_set(void);

void hal_cmu_apsram_reset_clear(void);

void hal_cmu_dsi_phy_reset_set(void);

void hal_cmu_dsi_phy_reset_clear(void);

void hal_cmu_dsi_clock_enable(void);

void hal_cmu_dsi_clock_disable(void);

void hal_cmu_dsi_sleep(void);

void hal_cmu_dsi_wakeup(void);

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

void hal_cmu_sys_sdmmc1_clock_enable(void);

void hal_cmu_sys_sdmmc1_clock_disable(void);

int hal_cmu_axi_sys_set_freq(enum HAL_CMU_AXI_FREQ_T freq);

enum HAL_CMU_AXI_FREQ_T hal_cmu_axi_sys_get_freq(void);

enum HAL_CMU_PLL_T hal_cmu_get_axi_sys_pll(void);

int hal_cmu_axi_sys_select_pll(enum HAL_CMU_PLL_T pll);

void hal_cmu_init_axi_pll_selection(void);

uint32_t hal_cmu_axi_clock_set_mode(enum HAL_CMU_AXI_CLK_ID_T id, uint32_t manual);

void hal_cmu_osc_x8_enable(void);

void hal_cmu_osc_x8_disable(void);

void hal_cmu_acquire_x2_x4_x8(void);

void hal_cmu_release_x2_x4_x8(void);

void hal_cmu_axi_acquire_x2_x4_x8(void);

void hal_cmu_axi_release_x2_x4_x8(void);

void hal_cmu_boot_flash_reset_pulse(void);

void hal_cmu_force_sys_pll_div(uint32_t div);

uint32_t hal_cmu_axi_clock_mode_all_manual(void);

void hal_cmu_axi_clock_mode_restore(uint32_t val);

int hal_cmu_axi_pll_enable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

int hal_cmu_axi_pll_disable(enum HAL_CMU_PLL_T pll, enum HAL_CMU_PLL_USER_T user);

void hal_cmu_axi_osc_x2_enable(int pu_on);

void hal_cmu_axi_osc_x4_enable(int pu_on);

void hal_cmu_btpcm_sel_cfg(bool sel_sys_pcm);

uint32_t hal_cmu_get_cpu_reg(enum HAL_CMU_CPU_IDX_T core, enum HAL_CMU_CPU_REG_IDX_T reg);

uint32_t hal_cmu_cpudump_get_bth_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_sys_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_bth_last_lr_addr(void);

uint32_t hal_cmu_cpudump_get_sys_last_lr_addr(void);

void hal_cmu_beco_enable(void);

void hal_cmu_beco_disable(void);

void hal_cmu_cp_beco_enable(void);

void hal_cmu_cp_beco_disable(void);

void hal_cmu_boot_pu_usbpll_enable(void);

void hal_cmu_boot_pu_usbpll_disable(void);

#ifdef __cplusplus
}
#endif

#endif
