/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __HAL_CMU_BEST1505_H__
#define __HAL_CMU_BEST1505_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifdef FPGA
#define HAL_CMU_DEFAULT_CRYSTAL_FREQ        48000000
#else
#define HAL_CMU_DEFAULT_CRYSTAL_FREQ        24000000
#endif
#define HAL_CMU_VALID_CRYSTAL_FREQ          { 24000000, 26000000, }

#define HAL_CMU_USB_ROM_SELECT_CLOCK_SOURCE

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_MCU,          // 0
    HAL_CMU_MOD_H_ROM0,         // 1
    HAL_CMU_MOD_H_ROM1,         // 2
    HAL_CMU_MOD_H_REAL_FLASH1,  // 3
    HAL_CMU_MOD_H_RAM0,         // 4
    HAL_CMU_MOD_H_RAM1,         // 5
    HAL_CMU_MOD_H_RAM2,         // 6
    HAL_CMU_MOD_H_CORDIC,       // 7
    HAL_CMU_MOD_H_AHB0,         // 8
    HAL_CMU_MOD_H_AHB1,         // 9
    HAL_CMU_MOD_H_AH2H_BT,      // 10
    HAL_CMU_MOD_H_ADMA,         // 11
    HAL_CMU_MOD_H_GDMA,         // 12
    HAL_CMU_MOD_H_PSPY,         // 13
    HAL_CMU_MOD_H_REAL_FLASH,   // 14
    HAL_CMU_MOD_H_EMMC,         // 15
    HAL_CMU_MOD_H_USBC,         // 16
    HAL_CMU_MOD_H_CODEC,        // 17
    HAL_CMU_MOD_H_MCU_CP0,      // 18
    HAL_CMU_MOD_H_BT_TPORT,     // 19
    HAL_CMU_MOD_H_USBH,         // 20
    HAL_CMU_MOD_H_LCDC,         // 21
    HAL_CMU_MOD_H_BT_DUMP,      // 22
    HAL_CMU_MOD_H_CP,           // 23
    HAL_CMU_MOD_H_RAM3,         // 24
    HAL_CMU_MOD_H_RAM4,         // 25
    HAL_CMU_MOD_H_RAM5,         // 26
    HAL_CMU_MOD_H_RAM6,         // 27
    HAL_CMU_MOD_H_SEC_ENG,      // 28
    HAL_CMU_MOD_H_CACHE0,       // 29
    HAL_CMU_MOD_H_AH2H_CODEC,   // 30
    HAL_CMU_MOD_H_SPI_AHB,      // 31
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 0
    HAL_CMU_MOD_P_WDT,          // 1
    HAL_CMU_MOD_P_TIMER0,       // 2
    HAL_CMU_MOD_P_TIMER1,       // 3
    HAL_CMU_MOD_P_TIMER2,       // 4
    HAL_CMU_MOD_P_I2C0,         // 5
    HAL_CMU_MOD_P_I2C1,         // 6
    HAL_CMU_MOD_P_SPI,          // 7
    HAL_CMU_MOD_P_TRNG,         // 8
    HAL_CMU_MOD_P_SPI_ITN,      // 9
    HAL_CMU_MOD_P_UART0,        // 10
    HAL_CMU_MOD_P_UART1,        // 11
    HAL_CMU_MOD_P_UART2,        // 12
    HAL_CMU_MOD_P_PCM,          // 13
    HAL_CMU_MOD_P_I2S0,         // 14
    HAL_CMU_MOD_P_SPDIF0,       // 15
    HAL_CMU_MOD_P_I2S1,         // 16
    HAL_CMU_MOD_P_SEC_ENG,      // 17
    HAL_CMU_MOD_P_TZC,          // 18
    HAL_CMU_MOD_P_UART5,        // 19
    HAL_CMU_MOD_P_PPI,          // 20
    HAL_CMU_MOD_P_PSPY,         // 21
    HAL_CMU_MOD_P_I2C2,         // 22
    HAL_CMU_MOD_P_I2C3,         // 23
    HAL_CMU_MOD_P_I2C4,         // 24
    HAL_CMU_MOD_P_PWM,          // 25
    HAL_CMU_MOD_P_PWM1,         // 26
    HAL_CMU_MOD_P_CSI,          // 27
    HAL_CMU_MOD_P_UART3,        // 28
    HAL_CMU_MOD_P_SLCD,         // 29
    HAL_CMU_MOD_P_SPI2,         // 30
    HAL_CMU_MOD_P_RSMP,         // 31
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 0
    HAL_CMU_MOD_O_REAL_FLASH,   // 1
    HAL_CMU_MOD_O_USB,          // 2
    HAL_CMU_MOD_O_EMMC,         // 3
    HAL_CMU_MOD_O_WDT,          // 4
    HAL_CMU_MOD_O_TIMER0,       // 5
    HAL_CMU_MOD_O_TIMER1,       // 6
    HAL_CMU_MOD_O_TIMER2,       // 7
    HAL_CMU_MOD_O_I2C0,         // 8
    HAL_CMU_MOD_O_I2C1,         // 9
    HAL_CMU_MOD_O_SPI,          // 10
    HAL_CMU_MOD_O_SPI_ITN,      // 11
    HAL_CMU_MOD_O_UART0,        // 12
    HAL_CMU_MOD_O_UART1,        // 13
    HAL_CMU_MOD_O_UART2,        // 14
    HAL_CMU_MOD_O_I2S0,         // 15
    HAL_CMU_MOD_O_SPDIF0,       // 16
    HAL_CMU_MOD_O_PCM,          // 17
    HAL_CMU_MOD_O_USB32K,       // 18
    HAL_CMU_MOD_O_I2S1,         // 19
    HAL_CMU_MOD_O_REAL_FLASH1,  // 20
    HAL_CMU_MOD_O_DISPIX,       // 21
    HAL_CMU_MOD_O_DISDSI,       // 22
    HAL_CMU_MOD_O_I2C2,         // 23
    HAL_CMU_MOD_O_I2C3,         // 24
    HAL_CMU_MOD_O_SDMMC,        // 25
    HAL_CMU_MOD_O_PSRAM,        // 26
    HAL_CMU_MOD_O_DISPN,        // 27
    HAL_CMU_MOD_O_DISTV,        // 28
    HAL_CMU_MOD_O_2DPNTV,       // 29
    HAL_CMU_MOD_O_GPU,          // 30
    HAL_CMU_MOD_O_LCDC_P,       // 31
    // XCLK/XRST
    HAL_CMU_MOD_X_PSRAM,        // 0
    HAL_CMU_MOD_X_SDMMC,        // 1
    HAL_CMU_MOD_X_GPU,          // 2
    HAL_CMU_MOD_X_L2CC,         // 3
    HAL_CMU_MOD_X_VMMU,         // 4
    HAL_CMU_MOD_X_GA2D,         // 5
    HAL_CMU_MOD_X_MISC,         // 6
    HAL_CMU_MOD_X_LCDC,         // 7
    HAL_CMU_MOD_X_AHB2,         // 8
    HAL_CMU_MOD_X_CACHE1,       // 9
    HAL_CMU_MOD_X_CP1,          // 10
    HAL_CMU_MOD_X_CPUDUMP,      // 11
    HAL_CMU_MOD_X_H2H_AON,      // 12
    HAL_CMU_MOD_X_CRC,          // 13
    HAL_CMU_MOD_X_CHS,          // 14
    HAL_CMU_MOD_X_CRCCHS,       // 15
    HAL_CMU_MOD_X_CORE2,        // 16
    HAL_CMU_MOD_X_CP2,          // 17
    HAL_CMU_MOD_X_SDIOS,        // 18
    HAL_CMU_MOD_X_CAN,          // 19
    HAL_CMU_MOD_X_CSI,          // 20
    // OXCLK/OXRST
    HAL_CMU_MOD_OX_I2C4,        // 0
    HAL_CMU_MOD_OX_PWM0,        // 1
    HAL_CMU_MOD_OX_PWM1,        // 2
    HAL_CMU_MOD_OX_PWM2,        // 3
    HAL_CMU_MOD_OX_PWM3,        // 4
    HAL_CMU_MOD_OX_SPI1,        // 5
    HAL_CMU_MOD_OX_SPI2,        // 6
    HAL_CMU_MOD_OX_UART4,       // 7
    HAL_CMU_MOD_OX_UART5,       // 8
    HAL_CMU_MOD_OX_PPI,         // 9
    HAL_CMU_MOD_OX_DISQSPI,     // 10
    HAL_CMU_MOD_OX_UART3,       // 11
    HAL_CMU_MOD_OX_PWM4,        // 12
    HAL_CMU_MOD_OX_PWM5,        // 13
    HAL_CMU_MOD_OX_PWM6,        // 14
    HAL_CMU_MOD_OX_PWM7,        // 15
    HAL_CMU_MOD_OX_CAN,         // 16
    HAL_CMU_MOD_OX_CSI,         // 17
    HAL_CMU_MOD_OX_CSI_PHY,     // 18
    HAL_CMU_MOD_OX_CSI_P,       // 19
    HAL_CMU_MOD_OX_RSTX,        // 20
    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 0
    HAL_CMU_AON_A_GPIO0,        // 1
    HAL_CMU_AON_A_GPIO0_INT,    // 2
    HAL_CMU_AON_A_WDT,          // 3
    HAL_CMU_AON_A_PWM,          // 4
    HAL_CMU_AON_A_TIMER0,       // 5
    HAL_CMU_AON_A_PSC,          // 6
    HAL_CMU_AON_A_IOMUX,        // 7
    HAL_CMU_AON_A_APBC,         // 8
    HAL_CMU_AON_A_H2H_MCU,      // 9
    HAL_CMU_AON_A_H2H_BT,       // 10
    HAL_CMU_AON_A_I2C_SLV,      // 11
    HAL_CMU_AON_A_TZC,          // 12
    HAL_CMU_AON_A_GPIO1,        // 13
    HAL_CMU_AON_A_GPIO1_INT,    // 14
    HAL_CMU_AON_A_GPIO2,        // 15
    HAL_CMU_AON_A_GPIO2_INT,    // 16
    HAL_CMU_AON_A_TIMER1,       // 17
    HAL_CMU_AON_A_PWM1,         // 18
    HAL_CMU_AON_A_SPI_SLV,      // 19
    HAL_CMU_AON_A_VOLARB,       // 20
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 0
    HAL_CMU_AON_O_TIMER0,       // 1
    HAL_CMU_AON_O_GPIO0,        // 2
    HAL_CMU_AON_O_PWM0,         // 3
    HAL_CMU_AON_O_PWM1,         // 4
    HAL_CMU_AON_O_PWM2,         // 5
    HAL_CMU_AON_O_PWM3,         // 6
    HAL_CMU_AON_O_IOMUX,        // 7
    HAL_CMU_AON_O_GPIO1,        // 8
    HAL_CMU_AON_O_BTAON,        // 9
    HAL_CMU_AON_O_PSC,          // 10
    HAL_CMU_AON_O_GPIO2,        // 11
    HAL_CMU_AON_O_TIMER1,       // 12
    HAL_CMU_AON_O_PWM4,         // 13
    HAL_CMU_AON_O_PWM5,         // 14
    HAL_CMU_AON_O_PWM6,         // 15
    HAL_CMU_AON_O_PWM7,         // 16
    HAL_CMU_AON_O_USB,          // 17
    HAL_CMU_AON_O_VOLARB,       // 18

    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 0
    HAL_CMU_AON_CODEC,          // 1
    HAL_CMU_AON_SENS,           // 2
    HAL_CMU_AON_BT,             // 3
    HAL_CMU_AON_MCUCPU,         // 4
    HAL_CMU_AON_RESERVED5,      // 5
    HAL_CMU_AON_BTCPU,          // 6
    HAL_CMU_AON_GLOBAL,         // 7

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,

    HAL_CMU_MOD_O_PWM0 = HAL_CMU_MOD_OX_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_MOD_OX_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_MOD_OX_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_MOD_OX_PWM3,
    HAL_CMU_MOD_O_PWM4 = HAL_CMU_MOD_OX_PWM4,
    HAL_CMU_MOD_O_PWM5 = HAL_CMU_MOD_OX_PWM5,
    HAL_CMU_MOD_O_PWM6 = HAL_CMU_MOD_OX_PWM6,
    HAL_CMU_MOD_O_PWM7 = HAL_CMU_MOD_OX_PWM7,
    HAL_CMU_MOD_O_I2C4 = HAL_CMU_MOD_OX_I2C4,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_OX_SPI1,
    HAL_CMU_MOD_O_SPI2 = HAL_CMU_MOD_OX_SPI2,
    HAL_CMU_MOD_O_UART3 = HAL_CMU_MOD_OX_UART3,
    HAL_CMU_MOD_O_UART4 = HAL_CMU_MOD_OX_UART4,
    HAL_CMU_MOD_O_UART5 = HAL_CMU_MOD_OX_UART5,
    HAL_CMU_MOD_H_PSRAM = HAL_CMU_MOD_X_PSRAM,
    HAL_CMU_MOD_H_GPU = HAL_CMU_MOD_O_GPU,
    HAL_CMU_MOD_H_DMA2D = HAL_CMU_MOD_O_2DPNTV,
    HAL_CMU_MOD_X_DMA2D = HAL_CMU_MOD_X_GA2D,
    HAL_CMU_MOD_Q_DISPN2D = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_DISPB = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_Q_DIS_PN = HAL_CMU_MOD_O_DISPN,
    HAL_CMU_MOD_Q_DIS_TV = HAL_CMU_MOD_O_DISTV,
    HAL_CMU_MOD_Q_DIS_PIX = HAL_CMU_MOD_O_DISPIX,
    HAL_CMU_MOD_Q_DIS_DSI = HAL_CMU_MOD_O_DISDSI,
    HAL_CMU_MOD_Q_LCDC_P  = HAL_CMU_MOD_O_LCDC_P,

    HAL_CMU_MOD_H_SDMMC = HAL_CMU_MOD_X_SDMMC,
    HAL_CMU_MOD_H_SDIO_SLAVE = HAL_CMU_MOD_X_SDIOS,

    HAL_CMU_MOD_H_ICACHE = HAL_CMU_MOD_H_CACHE0,
    HAL_CMU_MOD_H_DCACHE = HAL_CMU_MOD_X_CACHE1,
    HAL_CMU_MOD_H_ICACHECP = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_DCACHECP = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_DISPPRE = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_DISP = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_DISP = HAL_CMU_MOD_QTY,

#ifdef ALT_BOOT_FLASH
    HAL_CMU_MOD_H_FLASH  = HAL_CMU_MOD_H_REAL_FLASH1,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_REAL_FLASH,
    HAL_CMU_MOD_O_FLASH  = HAL_CMU_MOD_O_REAL_FLASH1,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_REAL_FLASH,
#else
    HAL_CMU_MOD_H_FLASH  = HAL_CMU_MOD_H_REAL_FLASH,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_REAL_FLASH1,
    HAL_CMU_MOD_O_FLASH  = HAL_CMU_MOD_O_REAL_FLASH,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_REAL_FLASH1,
#endif
};

enum HAL_CMU_CLOCK_OUT_ID_T {
    HAL_CMU_CLOCK_OUT_AON_32K           = 0x00,
    HAL_CMU_CLOCK_OUT_AON_OSC           = 0x01,
    HAL_CMU_CLOCK_OUT_AON_OSCX2         = 0x02,
    HAL_CMU_CLOCK_OUT_AON_DIG_OSCX2     = 0x03,
    HAL_CMU_CLOCK_OUT_AON_DIG_OSCX4     = 0x04,
    HAL_CMU_CLOCK_OUT_AON_SYS           = 0x05,
    HAL_CMU_CLOCK_OUT_AON_SYS_2         = 0x06,
    HAL_CMU_CLOCK_OUT_AON_DCDC          = 0x07,

    HAL_CMU_CLOCK_OUT_BT_NONE           = 0x40,
    HAL_CMU_CLOCK_OUT_BT_32K            = 0x41,
    HAL_CMU_CLOCK_OUT_BT_SYS            = 0x42,
    HAL_CMU_CLOCK_OUT_BT_48M            = 0x43,
    HAL_CMU_CLOCK_OUT_BT_12M            = 0x44,
    HAL_CMU_CLOCK_OUT_BT_ADC            = 0x45,
    HAL_CMU_CLOCK_OUT_BT_ADCD3          = 0x46,
    HAL_CMU_CLOCK_OUT_BT_DAC            = 0x47,
    HAL_CMU_CLOCK_OUT_BT_DACD2          = 0x48,
    HAL_CMU_CLOCK_OUT_BT_DACD4          = 0x49,
    HAL_CMU_CLOCK_OUT_BT_DACD8          = 0x50,

    HAL_CMU_CLOCK_OUT_MCU_32K           = 0x60,
    HAL_CMU_CLOCK_OUT_MCU_SYS           = 0x61,
    HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH0   = 0x62,
    HAL_CMU_CLOCK_OUT_MCU_UART5         = 0x63,
    HAL_CMU_CLOCK_OUT_MCU_PCLK          = 0x64,
    HAL_CMU_CLOCK_OUT_MCU_I2S0          = 0x65,
    HAL_CMU_CLOCK_OUT_MCU_PCM           = 0x66,
    HAL_CMU_CLOCK_OUT_MCU_SPDIF0        = 0x67,
    HAL_CMU_CLOCK_OUT_MCU_UART4         = 0x68,
    HAL_CMU_CLOCK_OUT_MCU_SPI2          = 0x69,
    HAL_CMU_CLOCK_OUT_MCU_SPI1          = 0x6A,
    HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH1   = 0x6B,
    HAL_CMU_CLOCK_OUT_MCU_PSRAM         = 0x6C,
    HAL_CMU_CLOCK_OUT_MCU_PIX           = 0x6D,
    HAL_CMU_CLOCK_OUT_MCU_DSI           = 0x6E,
    HAL_CMU_CLOCK_OUT_MCU_SDMMC         = 0x6F,
    HAL_CMU_CLOCK_OUT_MCU_GPU           = 0x70,
    HAL_CMU_CLOCK_OUT_MCU_LCDCP         = 0x71,
    HAL_CMU_CLOCK_OUT_MCU_SPI3          = 0x73,
    HAL_CMU_CLOCK_OUT_MCU_SPI4          = 0x74,
    HAL_CMU_CLOCK_OUT_MCU_PPI           = 0x75,
    HAL_CMU_CLOCK_OUT_MCU_DISQSPI       = 0x76,

#ifdef ALT_BOOT_FLASH
    HAL_CMU_CLOCK_OUT_MCU_FLASH0        = HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH1,
    HAL_CMU_CLOCK_OUT_MCU_FLASH1        = HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH0,
#else
    HAL_CMU_CLOCK_OUT_MCU_FLASH0        = HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH0,
    HAL_CMU_CLOCK_OUT_MCU_FLASH1        = HAL_CMU_CLOCK_OUT_MCU_REAL_FLASH1,
#endif

    HAL_CMU_CLOCK_OUT_CODEC_ADC_ANA     = 0x80,
    HAL_CMU_CLOCK_OUT_CODEC_CODEC       = 0x81,
    HAL_CMU_CLOCK_OUT_CODEC_ANC_IIR     = 0x82,
    HAL_CMU_CLOCK_OUT_CODEC_RS_DAC      = 0x83,
    HAL_CMU_CLOCK_OUT_CODEC_RS_ADC      = 0x84,
    HAL_CMU_CLOCK_OUT_CODEC_FIR         = 0x85,
    HAL_CMU_CLOCK_OUT_CODEC_PSAP        = 0x86,
    HAL_CMU_CLOCK_OUT_CODEC_EQ_IIR      = 0x87,
    HAL_CMU_CLOCK_OUT_CODEC_HCLK        = 0x88,

    HAL_CMU_CLOCK_OUT_SENS_32K          = 0xA0,
    HAL_CMU_CLOCK_OUT_SENS_SYS          = 0xA1,
    HAL_CMU_CLOCK_OUT_SENS_PCLK         = 0xA2,
    HAL_CMU_CLOCK_OUT_SENS_PCM          = 0xA3,
    HAL_CMU_CLOCK_OUT_SENS_SPI2         = 0xA4,
    HAL_CMU_CLOCK_OUT_SENS_SPI0         = 0xA5,
    HAL_CMU_CLOCK_OUT_SENS_SPI1         = 0xA6,
    HAL_CMU_CLOCK_OUT_SENS_I2C          = 0xA7,
    HAL_CMU_CLOCK_OUT_SENS_UART0        = 0xA8,
    HAL_CMU_CLOCK_OUT_SENS_JTAG         = 0xA9,
    HAL_CMU_CLOCK_OUT_SENS_CAP          = 0xAA,
    HAL_CMU_CLOCK_OUT_SENS_ADC_ANA      = 0xAB,
    HAL_CMU_CLOCK_OUT_SENS_SAR_ADC_ANA  = 0xAC,
    HAL_CMU_CLOCK_OUT_SENS_CODEC        = 0xAD,
    HAL_CMU_CLOCK_OUT_SENS_CODEC_HCLK   = 0xAE,
    HAL_CMU_CLOCK_OUT_SENS_I2S          = 0xAF,
};

enum HAL_CMU_I2S_MCLK_ID_T {
    HAL_CMU_I2S_MCLK_PER                = 0x00,
    HAL_CMU_I2S_MCLK_PLLPCM             = 0x01,
    HAL_CMU_I2S_MCLK_PLLI2S0            = 0x02,
    HAL_CMU_I2S_MCLK_PLLI2S1            = 0x03,
    HAL_CMU_I2S_MCLK_PLLSPDIF0          = 0x04,
};
#define HAL_CMU_I2S_MCLK_ID_T               HAL_CMU_I2S_MCLK_ID_T

enum HAL_PWM_ID_T {
    HAL_PWM_ID_0,
    HAL_PWM_ID_1,
    HAL_PWM_ID_2,
    HAL_PWM_ID_3,
    HAL_PWM1_ID_0,
    HAL_PWM1_ID_1,
    HAL_PWM1_ID_2,
    HAL_PWM1_ID_3,

    HAL_PWM_ID_QTY
};
#define HAL_PWM_ID_T                        HAL_PWM_ID_T

enum HAL_I2S_ID_T {
    HAL_I2S_ID_0 = 0,
    HAL_I2S_ID_1,

    HAL_I2S_ID_QTY,
};
#define HAL_I2S_ID_T                        HAL_I2S_ID_T

enum HAL_CMU_ANC_CLK_USER_T {
    HAL_CMU_ANC_CLK_USER_ANC,

    HAL_CMU_ANC_CLK_USER_QTY
};

enum HAL_CMU_FREQ_T {
    HAL_CMU_FREQ_32K,
    HAL_CMU_FREQ_6P5M,
    HAL_CMU_FREQ_13M,
    HAL_CMU_FREQ_26M,
    HAL_CMU_FREQ_52M,
    HAL_CMU_FREQ_78M,
    HAL_CMU_FREQ_104M,
    HAL_CMU_FREQ_208M,

    HAL_CMU_FREQ_QTY
};
#define HAL_CMU_FREQ_T                      HAL_CMU_FREQ_T

enum HAL_CMU_RAM_CFG_SEL_T {
    HAL_CMU_RAM_CFG_SEL_MCU = 0,
    HAL_CMU_RAM_CFG_SEL_BT,
};

enum HAL_CMU_PLL_T {
    HAL_CMU_PLL_BB = 0,
    HAL_CMU_PLL_AUD = HAL_CMU_PLL_BB,
    HAL_CMU_PLL_DSI = HAL_CMU_PLL_BB,
    HAL_CMU_PLL_USB,

    HAL_CMU_PLL_QTY
};
#define HAL_CMU_PLL_T                       HAL_CMU_PLL_T

enum HAL_CMU_PLL_USER_T {
    HAL_CMU_PLL_USER_SYS,
    HAL_CMU_PLL_USER_AUD,
    HAL_CMU_PLL_USER_USB,
    HAL_CMU_PLL_USER_GPU,
    HAL_CMU_PLL_USER_LCDC,
    HAL_CMU_PLL_USER_DSI,
    HAL_CMU_PLL_USER_FLASH,
    HAL_CMU_PLL_USER_FLASH1,
    HAL_CMU_PLL_USER_PSRAM,
    HAL_CMU_PLL_USER_QSPI,

    HAL_CMU_PLL_USER_QTY,
    HAL_CMU_PLL_USER_ALL = HAL_CMU_PLL_USER_QTY,
};
#define HAL_CMU_PLL_USER_T                  HAL_CMU_PLL_USER_T

enum HAL_CMU_DCDC_CLOCK_USER_T {
    HAL_CMU_DCDC_CLOCK_USER_GPADC,
    HAL_CMU_DCDC_CLOCK_USER_ADCKEY,
    HAL_CMU_DCDC_CLOCK_USER_EFUSE,
    HAL_CMU_DCDC_CLOCK_USER_EXTPMU_RC_CALIB,

    HAL_CMU_DCDC_CLOCK_USER_QTY,
};

enum HAL_CMU_PU_OSC_USER_T {
    HAL_CMU_PU_OSC_USER_SEL_OSC       = (1 << 0),
    HAL_CMU_PU_OSC_USER_PLL           = (1 << 1),
    HAL_CMU_PU_OSC_USER_RCX8_CALIB    = (1 << 2),
    HAL_CMU_PU_OSC_USER_RC2M_CALIB    = (1 << 3),
    HAL_CMU_PU_OSC_USER_PERF_MODE_MANAGER = (1 << 4),
};

enum HAL_CMU_BT_TRIGGER_SRC_T {
    HAL_CMU_BT_TRIGGER_SRC_0,
    HAL_CMU_BT_TRIGGER_SRC_1,
    HAL_CMU_BT_TRIGGER_SRC_2,
    HAL_CMU_BT_TRIGGER_SRC_3,

    HAL_CMU_BT_TRIGGER_SRC_QTY,
};

enum HAL_CMU_CLK_SEL_OSC_USER_T {
    HAL_CMU_CLK_SEL_OSC_USER_SYS      = (1 << 0),
    HAL_CMU_CLK_SEL_OSC_USER_CODEC    = (1 << 1),
    HAL_CMU_CLK_SEL_OSC_USER_BTC      = (1 << 2),
};

struct HAL_CMU_NS_BOOT_PARAM_T {
    uint16_t pll_user_map[HAL_CMU_PLL_QTY];
    uint16_t pmu_vcore_req;
};

typedef void (*HAL_CMU_BT_TRIGGER_HANDLER_T)(enum HAL_CMU_BT_TRIGGER_SRC_T src);

int hal_cmu_fast_timer_offline(void);

int hal_cmu_fast_timer_init(void);

enum HAL_CMU_PLL_T hal_cmu_get_audio_pll(void);

void hal_cmu_anc_enable(enum HAL_CMU_ANC_CLK_USER_T user);

void hal_cmu_anc_disable(enum HAL_CMU_ANC_CLK_USER_T user);

int hal_cmu_anc_get_status(enum HAL_CMU_ANC_CLK_USER_T user);

void hal_cmu_mcu_pdm_clock_out(uint32_t clk_map);

void hal_cmu_sens_pdm_clock_out(uint32_t clk_map);

uint32_t hal_cmu_get_aon_chip_id(void);

uint32_t hal_cmu_get_aon_revision_id(void);

void hal_cmu_m33c1_sleep_signal_set(void);

int hal_cmu_m33c1_in_sleep(void);

void hal_cmu_m33c2_sleep_signal_set(void);

int hal_cmu_m33c2_in_sleep(void);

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

void hal_cmu_ram_cfg_sel_update(uint32_t map, enum HAL_CMU_RAM_CFG_SEL_T sel);

int hal_cmu_sys_is_using_audpll(void);

int hal_cmu_sys_is_using_bbpll(void);

int hal_cmu_flash_is_using_audpll(void);

int hal_cmu_flash_is_using_bbpll(void);

void hal_cmu_beco_enable(void);

void hal_cmu_beco_disable(void);

void hal_cmu_cp_beco_enable(void);

void hal_cmu_cp_beco_disable(void);

void hal_cmu_dcdc_clock_enable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_dcdc_clock_disable(enum HAL_CMU_DCDC_CLOCK_USER_T user);

void hal_cmu_pu_osc_enable(enum HAL_CMU_PU_OSC_USER_T user);

void hal_cmu_pu_osc_disable(enum HAL_CMU_PU_OSC_USER_T user);

int hal_cmu_gpio_fast_wakeup_enable(uint32_t pin, uint32_t pol);

int hal_cmu_gpio_fast_wakeup_disable(uint32_t pin);

void hal_cmu_select_rc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

void hal_cmu_select_osc_clock(enum HAL_CMU_CLK_SEL_OSC_USER_T user);

uint32_t hal_cmu_get_osc_ready_cycle_cnt(void);

uint32_t hal_cmu_get_osc_switch_overhead(void);

void hal_cmu_boot_dcdc_clock_enable(void);

void hal_cmu_boot_dcdc_clock_disable(void);

int hal_cmu_bt_trigger_set_handler(enum HAL_CMU_BT_TRIGGER_SRC_T src, HAL_CMU_BT_TRIGGER_HANDLER_T hdlr);

int hal_cmu_bt_trigger_enable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

int hal_cmu_bt_trigger_disable(enum HAL_CMU_BT_TRIGGER_SRC_T src);

void hal_cmu_btc_ram_cfg(void);

void hal_cmu_btc_start_cpu(uint32_t sp, uint32_t entry);

uint32_t hal_cmu_btc_get_shared_ram_mask(uint32_t base, uint32_t size);

void hal_cmu_ispi_access_init(void);

void hal_cmu_rf_access_set_apb_mode(void);

bool hal_cmu_rf_apb_access_enabled(void);

void hal_cmu_cpudump_clock_enable(void);

void hal_cmu_cpudump_clock_disable(void);

uint32_t hal_cmu_cpudump_get_last_pc_addr(void);

uint32_t hal_cmu_cpudump_get_last_lr_addr(void);

void hal_cmu_cpudump_select_core(uint32_t core);

void hal_cmu_dsi_sleep(void);

void hal_cmu_dsi_wakeup(void);

void hal_cmu_dsi_phy_reset_set(void);

void hal_cmu_dsi_phy_reset_clear(void);

void hal_cmu_dsi_clock_enable(void);

void hal_cmu_dsi_clock_disable(void);

void hal_cmu_lcdc_sleep(void);

void hal_cmu_lcdc_wakeup(void);

void hal_cmu_force_sys_pll_div(uint32_t div);

void hal_cmu_jpeg_clock_enable(void);

void hal_cmu_jpeg_clock_disable(void);

int hal_cmu_osc_wakeup_test_reload_wt24m_us(uint32_t us);

void hal_cmu_programmer_chip_init(void);

void hal_cmu_cp_sleep_signal_set(void);

void hal_cmu_low_freq_mode_enable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq);

void hal_cmu_low_freq_mode_disable(enum HAL_CMU_FREQ_T old_freq, enum HAL_CMU_FREQ_T new_freq);

void hal_cmu_pmu_sel_ext(bool sel);

void hal_cmu_dcdc_sync_clock_enable(void);

bool hal_cmu_ispi_mux_is_ext_selected(void);

#ifdef __cplusplus
}
#endif

#endif
