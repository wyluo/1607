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
#ifndef __HAL_CMU_BEST1607_H__
#define __HAL_CMU_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_AHB0,         // 0
    HAL_CMU_MOD_H_AHB1,         // 1
    HAL_CMU_MOD_H_AHB2,         // 2
    HAL_CMU_MOD_H_DMA0,         // 3
    HAL_CMU_MOD_H_DMA1,         // 4
    HAL_CMU_MOD_H_AH2H_AON,     // 5
    HAL_CMU_MOD_H_REAL_FLASH0,  // 6
    HAL_CMU_MOD_H_SDMMC,        // 7
    HAL_CMU_MOD_H_USBC,         // 8
    HAL_CMU_MOD_H_USBH,         // 9
    HAL_CMU_MOD_H_CODEC_UNUSED, // 10
    HAL_CMU_MOD_H_SEC_ENG,      // 11
    HAL_CMU_MOD_H_SDMMC1,       // 12
    HAL_CMU_MOD_H_REAL_FLASH2,  // 13
    HAL_CMU_MOD_H_SOUNDWIRE,    // 14
    HAL_CMU_MOD_H_PC_DUMP,         // 15
    HAL_CMU_MOD_H_BT_DUMP_TPORT,// 16
    HAL_CMU_MOD_H_AHB_S,        // 17
    HAL_CMU_MOD_H_APSRAM,       // 18
    HAL_CMU_MOD_H_SPI_AHB,      // 19
    HAL_CMU_MOD_H_DMA2,         // 20
    HAL_CMU_MOD_H_H2X,          // 21
    HAL_CMU_MOD_H_AH2H_WF,      // 22
    HAL_CMU_MOD_H_AH2H_BTC,     // 23
    HAL_CMU_MOD_H_FLASH_COMMON,          // 24
    HAL_CMU_MOD_H_SDIO_SLV,     // 25
    HAL_CMU_MOD_H_BT_DUMP,      // 26
    HAL_CMU_MOD_H_I3C0,         // 27
    HAL_CMU_MOD_H_PS_MMU,       // 28
    HAL_CMU_MOD_H_REAL_FLASH1,  // 29
    HAL_CMU_MOD_H_CAMSPI,       // 30
    HAL_CMU_MOD_H_NPU,          // 31
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 0
    HAL_CMU_MOD_P_WDT,          // 1
    HAL_CMU_MOD_P_TIMER0,       // 2
    HAL_CMU_MOD_P_TIMER1,       // 3
    HAL_CMU_MOD_P_TIMER2,       // 4
    HAL_CMU_MOD_P_TIMER3,       // 5
    HAL_CMU_MOD_P_I2C0,         // 6
    HAL_CMU_MOD_P_I2C1,         // 7
    HAL_CMU_MOD_P_SPI0,         // 8
    HAL_CMU_MOD_P_SPI1,         // 9
    HAL_CMU_MOD_P_SPI_ITN,      // 10
    HAL_CMU_MOD_P_UART0,        // 11
    HAL_CMU_MOD_P_UART1,        // 12
    HAL_CMU_MOD_P_WDT2,         // 13
    HAL_CMU_MOD_P_I2S0,         // 14
    HAL_CMU_MOD_P_I2S1,         // 15
    HAL_CMU_MOD_P_SPDIF0,       // 16
    HAL_CMU_MOD_P_UART2,        // 17
    HAL_CMU_MOD_P_SPI2,         // 18
    HAL_CMU_MOD_P_SEC_ENG,      // 19
    HAL_CMU_MOD_P_TZC,          // 20
    HAL_CMU_MOD_P_I2C2,         // 21
    HAL_CMU_MOD_P_PCM,          // 22
    HAL_CMU_MOD_P_WDT3,         // 23
    HAL_CMU_MOD_P_PWM,          // 24
    HAL_CMU_MOD_P_TCNT,         // 25
    HAL_CMU_MOD_P_I2C3,         // 26
    HAL_CMU_MOD_P_I2C4,         // 27
    HAL_CMU_MOD_P_UART4,        // 28
    HAL_CMU_MOD_P_UART3,        // 29
    HAL_CMU_MOD_P_RSTX,         // 30
    HAL_CMU_MOD_P_SPI3,         // 31
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 0
    HAL_CMU_MOD_O_REAL_FLASH0,  // 1
    HAL_CMU_MOD_O_USB,          // 2
    HAL_CMU_MOD_O_SDMMC,        // 3
    HAL_CMU_MOD_O_WDT,          // 4
    HAL_CMU_MOD_O_TIMER0,       // 5
    HAL_CMU_MOD_O_TIMER1,       // 6
    HAL_CMU_MOD_O_TIMER2,       // 7
    HAL_CMU_MOD_O_TIMER3,       // 8
    HAL_CMU_MOD_O_I2C0,         // 9
    HAL_CMU_MOD_O_I2C1,         // 10
    HAL_CMU_MOD_O_SPI0,         // 11
    HAL_CMU_MOD_O_SPI1,         // 12
    HAL_CMU_MOD_O_SPI_ITN,      // 13
    HAL_CMU_MOD_O_UART0,        // 14
    HAL_CMU_MOD_O_UART1,        // 15
    HAL_CMU_MOD_O_WDT3,         // 16
    HAL_CMU_MOD_O_I2S0,         // 17
    HAL_CMU_MOD_O_I2S1,         // 18
    HAL_CMU_MOD_O_SPDIF0,       // 19
    HAL_CMU_MOD_O_USB32K,       // 20
    HAL_CMU_MOD_O_REAL_FLASH1,  // 21
    HAL_CMU_MOD_O_CORE0,        // 22
    HAL_CMU_MOD_O_CORE0TCM,     // 23
    HAL_CMU_MOD_O_COREROM,      // 24
    HAL_CMU_MOD_O_CORE0DBG,     // 25
    HAL_CMU_MOD_O_RSTX,         // 26
    HAL_CMU_MOD_O_RESV1,        // 27
    HAL_CMU_MOD_O_WDT4,         // 28
    HAL_CMU_MOD_O_UART2,        // 29
    HAL_CMU_MOD_O_I2C2,         // 30
    HAL_CMU_MOD_O_I2C3,         // 31
    // QCLK/QRST
    HAL_CMU_MOD_Q_BTH2SYS,      // 0
    HAL_CMU_MOD_Q_BTH2FLS,      // 1
    HAL_CMU_MOD_Q_VAD,          // 2
    HAL_CMU_MOD_Q_RESERVE0,     // 3
    HAL_CMU_MOD_Q_RESERVE1,     // 4
    HAL_CMU_MOD_Q_REAL_FLASH2,  // 5
    HAL_CMU_MOD_Q_RESERVE2,     // 6
    HAL_CMU_MOD_Q_RESERVE3,     // 7
    HAL_CMU_MOD_Q_SDMMC1,       // 8
    HAL_CMU_MOD_Q_SPI2,         // 9
    HAL_CMU_MOD_Q_SPI3,         // 10
    HAL_CMU_MOD_Q_PWM0,         // 11
    HAL_CMU_MOD_Q_PWM1,         // 12
    HAL_CMU_MOD_Q_PWM2,         // 13
    HAL_CMU_MOD_Q_PWM3,         // 14
    HAL_CMU_MOD_Q_PCM,          // 15
    HAL_CMU_MOD_Q_BTC2SYS,      // 16
    HAL_CMU_MOD_Q_I2C4,         // 17
    HAL_CMU_MOD_Q_WFDMA,        // 18
    HAL_CMU_MOD_Q_WDT1,         // 19
    HAL_CMU_MOD_Q_UART3,        // 20
    HAL_CMU_MOD_Q_WDT2,         // 21
    HAL_CMU_MOD_Q_I3C0,         // 22
    HAL_CMU_MOD_Q_CODEC,        // 23
    HAL_CMU_MOD_Q_RESERVE4,     // 24
    HAL_CMU_MOD_Q_APSRAM,       // 25
    HAL_CMU_MOD_Q_SOUNDWIRE_MST,// 26
    HAL_CMU_MOD_Q_SOUNDWIRE_DLY,// 27
    HAL_CMU_MOD_Q_NPU,          // 28
    HAL_CMU_MOD_Q_UART4,        // 29
    // UCLK/URST
    HAL_CMU_MOD_U_CORE1,        // 0
    HAL_CMU_MOD_U_CORE1TCM,     // 1
    HAL_CMU_MOD_U_CORE1DBG,     // 2
    HAL_CMU_MOD_U_CP0,          // 3
    HAL_CMU_MOD_U_CP1,          // 4
    HAL_CMU_MOD_U_L2CC,         // 5
    HAL_CMU_MOD_U_RESV,         // 6
    HAL_CMU_MOD_U_PHYDSI0,      // 7
    HAL_CMU_MOD_U_PHYDSI1,      // 8
    HAL_CMU_MOD_U_WF_TSF,       // 9
    HAL_CMU_MOD_U_PPS_CAL,      // 10
    HAL_CMU_MOD_U_SOUNDWIRE_SLV_EXT,// 11
    HAL_CMU_MOD_U_DUMP_PC,      // 12
    HAL_CMU_MOD_U_DSP,          // 13
    HAL_CMU_MOD_U_CORE2,        // 14
    HAL_CMU_MOD_U_CORE2TCM,     // 15
    HAL_CMU_MOD_U_CORE2DBG,     // 16
    HAL_CMU_MOD_U_CP2,          // 17
    HAL_CMU_MOD_U_QSPI_MCLK,    // 18
    // XCLK/XRST
    HAL_CMU_MOD_X_STORE,        // 0
    HAL_CMU_MOD_X_DSP0,         // 1
    HAL_CMU_MOD_X_CVA,          // 2
    HAL_CMU_MOD_X_DMAX,         // 3
    HAL_CMU_MOD_X_NIC,          // 4
    HAL_CMU_MOD_X_CORE3,        // 5
    HAL_CMU_MOD_X_DMA3,         // 6
    HAL_CMU_MOD_X_DMA4,         // 7
    HAL_CMU_MOD_X_U55,          // 8
    HAL_CMU_MOD_X_FLASH,        // 9
    HAL_CMU_MOD_X_CODEC,        // 10
    HAL_CMU_MOD_X_RAM0,         // 11
    HAL_CMU_MOD_X_RAM1,         // 12
    HAL_CMU_MOD_X_RAM2,         // 13
    HAL_CMU_MOD_X_RAM3,         // 14
    HAL_CMU_MOD_X_RAM4,         // 15
    HAL_CMU_MOD_X_RAM5,         // 16
    HAL_CMU_MOD_X_RAM6,         // 17
    HAL_CMU_MOD_X_RAM7,         // 18
    HAL_CMU_MOD_X_FLASH1,       // 19
    HAL_CMU_MOD_X_FLASH2,       // 20
    HAL_CMU_MOD_X_PSRAM00,      // 21
    HAL_CMU_MOD_X_WF_TSF,       // 22
    HAL_CMU_MOD_X_WF_DUMP,      // 23
    HAL_CMU_MOD_X_PS1_MMU,      // 24
    HAL_CMU_MOD_X_SH,           // 25
    HAL_CMU_MOD_X_AHB3,         // 26
    HAL_CMU_MOD_X_PSRAM01,      // 27
    HAL_CMU_MOD_X_CRC,          // 28
    HAL_CMU_MOD_X_CHS,          // 29
    HAL_CMU_MOD_X_CRCCHS,       // 30
    HAL_CMU_MOD_X_QSPI,         // 31

    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 0
    HAL_CMU_AON_A_GPIO0,        // 1
    HAL_CMU_AON_A_GPIO0_INT,    // 2
    HAL_CMU_AON_A_WDT,          // 3
    HAL_CMU_AON_A_TIMER0,       // 4
    HAL_CMU_AON_A_PSC,          // 5
    HAL_CMU_AON_A_IOMUX,        // 6
    HAL_CMU_AON_A_APBC,         // 7
    HAL_CMU_AON_A_H2H_SYS,      // 8
    HAL_CMU_AON_A_I2C_SLV,      // 9
    HAL_CMU_AON_A_TZC,          // 10
    HAL_CMU_AON_A_TIMER1,       // 11
    HAL_CMU_AON_A_GPIO1,        // 12
    HAL_CMU_AON_A_GPIO1_INT,    // 13
    HAL_CMU_AON_A_BUSMATRIX,    // 14
    HAL_CMU_AON_A_H2H_BTC2AON,  // 15
    HAL_CMU_AON_A_TIMER2,       // 16
    HAL_CMU_AON_A_TIMER3,       // 17
    HAL_CMU_AON_A_REERVE,       // 18
    HAL_CMU_AON_A_EFUSE,        // 19
    HAL_CMU_AON_A_AON_RAM,      // 20
    HAL_CMU_AON_A_AON_ACCESS_RF_INTF,// 21
    HAL_CMU_AON_A_WCI,          // 22
    HAL_CMU_AON_A_WF_AON,       // 23
    HAL_CMU_AON_A_WDT1,         // 24
    HAL_CMU_AON_A_WDT2,         // 25
    HAL_CMU_AON_A_H2H_WF2AON,   // 26
    HAL_CMU_AON_A_VAD,          // 27
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 0
    HAL_CMU_AON_O_TIMER0,       // 1
    HAL_CMU_AON_O_GPIO0,        // 2
    HAL_CMU_AON_O_IOMUX,        // 3
    HAL_CMU_AON_O_BTAON,        // 4
    HAL_CMU_AON_O_PSC,          // 5
    HAL_CMU_AON_O_TIMER1,       // 6
    HAL_CMU_AON_O_GPIO1,        // 7
    HAL_CMU_AON_O_WDT1,         // 8
    HAL_CMU_AON_O_TIMER2,       // 9
    HAL_CMU_AON_O_WDT2,         // 10
    HAL_CMU_AON_O_EFUSE,        // 11
    HAL_CMU_AON_O_SEC,          // 12
    HAL_CMU_AON_O_WF_ON_24M,    // 13
    HAL_CMU_AON_O_WF_ON_32K,    // 14
    HAL_CMU_AON_O_WAKEUP_WF,    // 15
    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 0
    HAL_CMU_AON_CODEC,          // 1
    HAL_CMU_AON_BT,             // 2
    HAL_CMU_AON_MCUCPU0,        // 3
    HAL_CMU_AON_MCUCPU1,        // 4
    HAL_CMU_AON_BTCPU,          // 5
    HAL_CMU_AON_WF,             // 6
    HAL_CMU_AON_MCUCPU2,        // 7
    HAL_CMU_AON_WFCPU,          // 8
    HAL_CMU_AON_VAD,            // 9
    HAL_CMU_AON_GLOBAL,         // 10

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,

    HAL_CMU_MOD_O_PWM0 = HAL_CMU_MOD_Q_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_MOD_Q_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_MOD_Q_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_MOD_Q_PWM3,

    HAL_CMU_MOD_O_PCM = HAL_CMU_MOD_Q_PCM,
    HAL_CMU_MOD_O_I2C4 = HAL_CMU_MOD_Q_I2C4,
    HAL_CMU_MOD_O_I3C0 = HAL_CMU_MOD_Q_I3C0,
    HAL_CMU_MOD_O_UART3 = HAL_CMU_MOD_Q_UART3,
    HAL_CMU_MOD_O_UART4 = HAL_CMU_MOD_Q_UART4,
    HAL_CMU_MOD_H_SDIO_SLAVE = HAL_CMU_MOD_H_SDIO_SLV,
    HAL_CMU_MOD_P_LM0 = HAL_CMU_MOD_P_TCNT,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,
    HAL_CMU_MOD_O_SPI2 = HAL_CMU_MOD_Q_SPI2,
    HAL_CMU_MOD_O_SPI3 = HAL_CMU_MOD_Q_SPI3,

    HAL_CMU_MOD_H_CODEC = HAL_CMU_MOD_X_CODEC,
    HAL_CMU_MOD_H_MCU = HAL_CMU_MOD_O_CORE0,

    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_REAL_FLASH0,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_REAL_FLASH0,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_REAL_FLASH1,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_REAL_FLASH1,
    HAL_CMU_MOD_H_FLASH2 = HAL_CMU_MOD_H_REAL_FLASH2,
    HAL_CMU_MOD_O_FLASH2 = HAL_CMU_MOD_Q_REAL_FLASH2,

    HAL_CMU_MOD_H_WF_TSF = HAL_CMU_MOD_X_WF_TSF,
    HAL_CMU_MOD_O_TSF = HAL_CMU_MOD_U_WF_TSF,
};

enum HAL_MEMSC_ID_T {
    HAL_MEMSC_ID_0,
    HAL_MEMSC_ID_1,
    HAL_MEMSC_ID_2,
    HAL_MEMSC_ID_3,
    HAL_MEMSC_ID_4,
    HAL_MEMSC_ID_5,
    HAL_MEMSC_ID_6,
    HAL_MEMSC_ID_7,

    HAL_MEMSC_ID_QTY
};
#define HAL_MEMSC_ID_T                      HAL_MEMSC_ID_T

#define HAL_CMU_FREQ_32K                    HAL_CMU_AXI_FREQ_32K
#define HAL_CMU_FREQ_3M                     HAL_CMU_AXI_FREQ_3M
#define HAL_CMU_FREQ_3P25M                  HAL_CMU_AXI_FREQ_3P25M
#define HAL_CMU_FREQ_6M                     HAL_CMU_AXI_FREQ_6M
#define HAL_CMU_FREQ_6P5M                   HAL_CMU_AXI_FREQ_6P5M
#define HAL_CMU_FREQ_12M                    HAL_CMU_AXI_FREQ_12M
#define HAL_CMU_FREQ_13M                    HAL_CMU_AXI_FREQ_13M
#define HAL_CMU_FREQ_15M                    HAL_CMU_AXI_FREQ_15M
#define HAL_CMU_FREQ_18M                    HAL_CMU_AXI_FREQ_18M
#define HAL_CMU_FREQ_21M                    HAL_CMU_AXI_FREQ_21M
#define HAL_CMU_FREQ_24M                    HAL_CMU_AXI_FREQ_24M
#define HAL_CMU_FREQ_26M                    HAL_CMU_AXI_FREQ_26M
#define HAL_CMU_FREQ_30M                    HAL_CMU_AXI_FREQ_30M
#define HAL_CMU_FREQ_36M                    HAL_CMU_AXI_FREQ_36M
#define HAL_CMU_FREQ_42M                    HAL_CMU_AXI_FREQ_42M
#define HAL_CMU_FREQ_48M                    HAL_CMU_AXI_FREQ_48M
#define HAL_CMU_FREQ_52M                    HAL_CMU_AXI_FREQ_52M
#define HAL_CMU_FREQ_60M                    HAL_CMU_AXI_FREQ_60M
#define HAL_CMU_FREQ_72M                    HAL_CMU_AXI_FREQ_72M
#define HAL_CMU_FREQ_78M                    HAL_CMU_AXI_FREQ_78M
#define HAL_CMU_FREQ_84M                    HAL_CMU_AXI_FREQ_84M
#define HAL_CMU_FREQ_96M                    HAL_CMU_AXI_FREQ_96M
#define HAL_CMU_FREQ_104M                   HAL_CMU_AXI_FREQ_104M
#define HAL_CMU_FREQ_120M                   HAL_CMU_AXI_FREQ_120M
#define HAL_CMU_FREQ_144M                   HAL_CMU_AXI_FREQ_144M
#define HAL_CMU_FREQ_168M                   HAL_CMU_AXI_FREQ_168M
#define HAL_CMU_FREQ_192M                   HAL_CMU_AXI_FREQ_192M
#define HAL_CMU_FREQ_208M                   HAL_CMU_AXI_FREQ_208M
#if defined(AUD_PLL_DOUBLE) || (PSRAM_SPEED > 200)
#define HAL_CMU_FREQ_240M                   HAL_CMU_AXI_FREQ_240M
#define HAL_CMU_FREQ_290M                   HAL_CMU_AXI_FREQ_290M
#define HAL_CMU_FREQ_340M                   HAL_CMU_AXI_FREQ_340M
#define HAL_CMU_FREQ_390M                   HAL_CMU_AXI_FREQ_390M
#endif
#define HAL_CMU_FREQ_QTY                    HAL_CMU_AXI_FREQ_QTY
#define HAL_CMU_FREQ_T                      HAL_CMU_AXI_FREQ_T

#define HAL_CMU_CLOCK_OUT_MCU_32K           HAL_CMU_CLOCK_OUT_SYS_32K
#define HAL_CMU_CLOCK_OUT_MCU_SYS           HAL_CMU_CLOCK_OUT_SYS_SYS
#define HAL_CMU_CLOCK_OUT_MCU_FLASH0        HAL_CMU_CLOCK_OUT_SYS_FLASH0
#define HAL_CMU_CLOCK_OUT_MCU_USB           HAL_CMU_CLOCK_OUT_SYS_USB
#define HAL_CMU_CLOCK_OUT_MCU_PCLK          HAL_CMU_CLOCK_OUT_SYS_PCLK
#define HAL_CMU_CLOCK_OUT_MCU_I2S0          HAL_CMU_CLOCK_OUT_SYS_I2S0
#define HAL_CMU_CLOCK_OUT_MCU_CORE          HAL_CMU_CLOCK_OUT_SYS_CORE
#define HAL_CMU_CLOCK_OUT_MCU_SPDIF0        HAL_CMU_CLOCK_OUT_SYS_SPDIF0
#define HAL_CMU_CLOCK_OUT_MCU_SDMMC         HAL_CMU_CLOCK_OUT_SYS_SDMMC
#define HAL_CMU_CLOCK_OUT_MCU_ISPI          HAL_CMU_CLOCK_OUT_SYS_ISPI
#define HAL_CMU_CLOCK_OUT_MCU_SPI1          HAL_CMU_CLOCK_OUT_SYS_SPI1
#define HAL_CMU_CLOCK_OUT_MCU_SPI0          HAL_CMU_CLOCK_OUT_SYS_SPI0
#define HAL_CMU_CLOCK_OUT_MCU_PSRAM         HAL_CMU_CLOCK_OUT_SYS_PSRAM
#define HAL_CMU_CLOCK_OUT_MCU_PIX           HAL_CMU_CLOCK_OUT_SYS_PIX
#define HAL_CMU_CLOCK_OUT_MCU_DSI           HAL_CMU_CLOCK_OUT_SYS_DSI
#define HAL_CMU_CLOCK_OUT_MCU_EMMC          HAL_CMU_CLOCK_OUT_SYS_EMMC
#define HAL_CMU_CLOCK_OUT_MCU_GPU           HAL_CMU_CLOCK_OUT_SYS_GPU
#define HAL_CMU_CLOCK_OUT_MCU_LCDCP         HAL_CMU_CLOCK_OUT_SYS_LCDCP
#define HAL_CMU_CLOCK_OUT_MCU_DISQSPI       HAL_CMU_CLOCK_OUT_SYS_QSPI
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_SYS_PCM
#define HAL_CMU_CLOCK_OUT_MCU_I2S1          HAL_CMU_CLOCK_OUT_SYS_I2S1

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

uint32_t hal_cmu_m55c0_sleep_req_get(void);

void hal_cmu_m55c0_wakeup_allow(void);

void hal_cmu_m55c0_sleep_signal_set(void);

int hal_cmu_m55c0_in_sleep(void);

void hal_cmu_m55c0_sleep_register(void);

void hal_cmu_m55c0_sleep_deregister(void);

uint32_t hal_cmu_m55c1_sleep_req_get(void);

void hal_cmu_m55c1_wakeup_allow(void);

void hal_cmu_m55c1_sleep_signal_set(void);

int hal_cmu_m55c1_in_sleep(void);

void hal_cmu_m55c1_sleep_register(void);

void hal_cmu_m55c1_sleep_deregister(void);

uint32_t hal_cmu_m55c2_sleep_req_get(void);

void hal_cmu_m55c2_wakeup_allow(void);

void hal_cmu_m55c2_sleep_signal_set(void);

int hal_cmu_m55c2_in_sleep(void);

void hal_cmu_m55c2_sleep_register(void);

void hal_cmu_m55c2_sleep_deregister(void);

uint32_t hal_cmu_m55c3_sleep_req_get(void);

void hal_cmu_m55c3_wakeup_allow(void);

void hal_cmu_m55c3_sleep_signal_set(void);

int hal_cmu_m55c3_in_sleep(void);

void hal_cmu_m55c3_sleep_register(void);

void hal_cmu_m55c3_sleep_deregister(void);

uint32_t hal_cmu_hifi4_sleep_req_get(void);

void hal_cmu_beco_enable(void);

void hal_cmu_beco_disable(void);

void hal_cmu_hifi4_sleep_signal_set(void);

void hal_cmu_hifi4_sleep_register(void);

void hal_cmu_hifi4_sleep_deregister(void);

uint32_t hal_cmu_sys_get_freq_value(void);

void hal_cmu_programmer_chip_init(void);

void hal_cmu_jpeg_clock_enable(void);

void hal_cmu_jpeg_clock_disable(void);

void hal_cmu_png_clock_enable(uint16_t freqmhz);

void hal_cmu_png_clock_disable(void);

void hal_cmu_u55_reset_clear(void);

void hal_cmu_u55_reset_set(void);

void hal_cmu_u55_enable(void);

void hal_cmu_u55_disable(void);

void hal_cmu_apsram_reset_clear(void);

void hal_cmu_apsram_reset_set(void);

void hal_cmu_apsram_enable(void);

void hal_cmu_apsram_disable(void);

void hal_cmu_wci_sel_btc(bool extern_btc);

int hal_xdma_m2m_trans(uint32_t src_addr, uint32_t dst_addr, uint32_t length, void *hdr);

#ifdef __cplusplus
}
#endif

#endif

