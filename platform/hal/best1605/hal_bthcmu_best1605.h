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
#ifndef __HAL_BTHCMU_BEST1605_H__
#define __HAL_BTHCMU_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_CORE0,        // 0
    HAL_CMU_MOD_H_CACHE0,       // 1
    HAL_CMU_MOD_H_FLASH_SYS,    // 2
    HAL_CMU_MOD_H_FLASH_BTH,    // 3
    HAL_CMU_MOD_H_GDMA,         // 4
    HAL_CMU_MOD_H_AHB0,         // 5
    HAL_CMU_MOD_H_AHB1,         // 6
    HAL_CMU_MOD_H_AH2H_BT,      // 7
    HAL_CMU_MOD_H_AH2H_SENS,    // 8
    HAL_CMU_MOD_H_DUMPCPU,      // 9
    HAL_CMU_MOD_H_BT_DUMP,      // 10
    HAL_CMU_MOD_H_CODEC,        // 11
    HAL_CMU_MOD_H_RAM0,         // 12
    HAL_CMU_MOD_H_RAM1,         // 13
    HAL_CMU_MOD_H_RAM2,         // 14
    HAL_CMU_MOD_H_RAM3,         // 15
    HAL_CMU_MOD_H_RAM4,         // 16
    HAL_CMU_MOD_H_RAM5,         // 17
    HAL_CMU_MOD_H_RAM6,         // 18
    HAL_CMU_MOD_H_AH2H_SYS,     // 19
    HAL_CMU_MOD_H_CACHE1,       // 20
    HAL_CMU_MOD_H_SENSOR_ENG0,  // 21
    HAL_CMU_MOD_H_SENSOR_ENG1,  // 22
    HAL_CMU_MOD_H_SENSOR_ENG2,  // 23
    HAL_CMU_MOD_H_SENSOR_ENG3,  // 24
    HAL_CMU_MOD_H_SPI_AHB,      // 25
    HAL_CMU_MOD_H_CACHE2TO1,    // 26
    HAL_CMU_MOD_H_CORE1,        // 27
    HAL_CMU_MOD_H_BECO0,        // 28
    HAL_CMU_MOD_H_BECO1,        // 29
    HAL_CMU_MOD_H_GDMA1,        // 30
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 0
    HAL_CMU_MOD_P_WDT,          // 1
    HAL_CMU_MOD_P_TIMER0,       // 2
    HAL_CMU_MOD_P_TIMER1,       // 3
    HAL_CMU_MOD_P_SPI_ITN,      // 4
    HAL_CMU_MOD_P_UART0,        // 5
    HAL_CMU_MOD_P_UART1,        // 6
    HAL_CMU_MOD_P_PCM,          // 7
    HAL_CMU_MOD_P_I2C0,         // 8
    HAL_CMU_MOD_P_I2S0,         // 9
    HAL_CMU_MOD_P_NULL,         // 10
    HAL_CMU_MOD_P_TIMER2,       // 11
    HAL_CMU_MOD_P_TIMER3,       // 12
    HAL_CMU_MOD_P_SPI0,         // 13
    HAL_CMU_MOD_P_SPI1,         // 14
    HAL_CMU_MOD_P_SPI2,         // 15
    HAL_CMU_MOD_P_I2S1,         // 16
    HAL_CMU_MOD_P_I2C1,         // 17
    HAL_CMU_MOD_P_I2C2,         // 18
    HAL_CMU_MOD_P_I2C3,         // 19
    HAL_CMU_MOD_P_I2C4,         // 20
    HAL_CMU_MOD_P_UART2,        // 21
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 0
    HAL_CMU_MOD_O_FLASH_BTH,    // 1
    HAL_CMU_MOD_O_WDT,          // 2
    HAL_CMU_MOD_O_TIMER0,       // 3
    HAL_CMU_MOD_O_TIMER1,       // 4
    HAL_CMU_MOD_O_SPI_ITN,      // 5
    HAL_CMU_MOD_O_UART0,        // 6
    HAL_CMU_MOD_O_UART1,        // 7
    HAL_CMU_MOD_O_PCM,          // 8
    HAL_CMU_MOD_O_I2C0,         // 9
    HAL_CMU_MOD_O_I2S0,         // 10
    HAL_CMU_MOD_O_TIMER2,       // 11
    HAL_CMU_MOD_O_TIMER3,       // 12
    HAL_CMU_MOD_O_SPI0,         // 13
    HAL_CMU_MOD_O_SPI1,         // 14
    HAL_CMU_MOD_O_SPI2,         // 15
    HAL_CMU_MOD_O_I2S1,         // 16
    HAL_CMU_MOD_O_I2C1,         // 17
    HAL_CMU_MOD_O_I2C2,         // 18
    HAL_CMU_MOD_O_I2C3,         // 19
    HAL_CMU_MOD_O_I2C4,         // 20
    HAL_CMU_MOD_O_UART2,        // 21
    HAL_CMU_MOD_O_VAD,          // 22
    // HEXTCLK/HEXTORST
    HAL_CMU_MOD_H_EXT_BTH2SYS,  // 0
    HAL_CMU_MOD_H_EXT_SYS2BTH,  // 1
    HAL_CMU_MOD_H_EXT_BTC2BTH,  // 2
    HAL_CMU_MOD_H_EXT_BTH2BTC,  // 3
    HAL_CMU_MOD_H_EXT_AON2BTH,  // 4
    HAL_CMU_MOD_H_EXT_BTH2AON,  // 5
    HAL_CMU_MOD_H_EXT_BTHCODEC, // 6
    HAL_CMU_MOD_H_EXT_BTHFC2SYS,// 7
    HAL_CMU_MOD_H_EXT_VAD,      // 8

    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 0
    HAL_CMU_AON_A_GPIO0,        // 1
    HAL_CMU_AON_A_GPIO0_INT,    // 2
    HAL_CMU_AON_A_WDT,          // 3
    HAL_CMU_AON_A_TIMER0,       // 4
    HAL_CMU_AON_A_PSC,          // 5
    HAL_CMU_AON_A_IOMUX,        // 6
    HAL_CMU_AON_A_APBC,         // 7
    HAL_CMU_AON_A_H2H_MCU,      // 8
    HAL_CMU_AON_A_I2C_SLV,      // 9
    HAL_CMU_AON_A_TZC,          // 10
    HAL_CMU_AON_A_PWM,          // 11
    HAL_CMU_AON_A_GPIO1,        // 12
    HAL_CMU_AON_A_GPIO1_INT,    // 13
    HAL_CMU_AON_A_GPIO2,        // 14
    HAL_CMU_AON_A_GPIO2_INT,    // 15
    HAL_CMU_AON_A_SYS2AON,      // 16
    HAL_CMU_AON_A_BTC2AON,      // 17
    HAL_CMU_AON_A_BTH2AON,      // 18
    HAL_CMU_AON_A_AON2BTH,      // 19
    HAL_CMU_AON_A_SRAM0,        // 20
    HAL_CMU_AON_A_TIMER1,       // 21
    HAL_CMU_AON_A_TIMER2,       // 22
    HAL_CMU_AON_A_EFUSE,        // 23
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 0
    HAL_CMU_AON_O_TIMER0,       // 1
    HAL_CMU_AON_O_GPIO0,        // 2
    HAL_CMU_AON_O_IOMUX,        // 3
    HAL_CMU_AON_O_BTAON,        // 4
    HAL_CMU_AON_O_PSC,          // 5
    HAL_CMU_AON_O_GPIO1,        // 6
    HAL_CMU_AON_O_GPIO2,        // 7
    HAL_CMU_AON_O_PWM0,         // 8
    HAL_CMU_AON_O_PWM1,         // 9
    HAL_CMU_AON_O_PWM2,         // 10
    HAL_CMU_AON_O_PWM3,         // 11
    HAL_CMU_AON_O_TIMER1,       // 12
    HAL_CMU_AON_O_TIMER2,       // 13
    HAL_CMU_AON_O_EFUSE,        // 14
    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 0
    HAL_CMU_AON_CODEC,          // 1
    HAL_CMU_AON_SENS,           // 2
    HAL_CMU_AON_BT,             // 3
    HAL_CMU_AON_MCUCPU,         // 4
    HAL_CMU_AON_SENSCPU,        // 5
    HAL_CMU_AON_BTCPU,          // 6
    HAL_CMU_AON_BTH,            // 7
    HAL_CMU_AON_BTHCPU,         // 8
    HAL_CMU_AON_MCUDSP,         // 9
    HAL_CMU_AON_GLOBAL,         // 10

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // HCLK/HRST
    HAL_CMU_SYS_H_AHB0,         // 0
    HAL_CMU_SYS_H_AHB1,         // 1
    HAL_CMU_SYS_H_AHB2,         // 2
    HAL_CMU_SYS_H_DMA0,         // 3
    HAL_CMU_SYS_H_DMA1,         // 4
    HAL_CMU_SYS_H_PS1_MMU,      // 5
    HAL_CMU_SYS_H_SYS_FLASH,    // 6
    HAL_CMU_SYS_H_SDMMC,        // 7
    HAL_CMU_SYS_H_USBC,         // 8
    HAL_CMU_SYS_H_USBH,         // 9
    HAL_CMU_SYS_H_CODEC,        // 10
    HAL_CMU_SYS_H_SEC_ENG,      // 11
    HAL_CMU_SYS_H_GPU,          // 12
    HAL_CMU_SYS_H_BTHFC2SYS,    // 13
    HAL_CMU_SYS_H_DISPPRE,      // 14
    HAL_CMU_SYS_H_DISP,         // 15
    HAL_CMU_SYS_H_DMA2D,        // 16
    HAL_CMU_SYS_H_AHB_S,        // 17
    HAL_CMU_SYS_H_PSRAM,        // 18
    HAL_CMU_SYS_H_SPI_AHB,      // 19
    HAL_CMU_SYS_H_BTH2SYS,      // 20
    HAL_CMU_SYS_H_BTC2SYS,      // 21
    HAL_CMU_SYS_H_SYS2BTH,      // 22
    HAL_CMU_SYS_H_SYS2BTC,      // 23
    HAL_CMU_SYS_H_SYS2AON,      // 24
    HAL_CMU_SYS_H_SYS2CODEC,    // 25
    HAL_CMU_SYS_H_PS_MMU,       // 26
    HAL_CMU_SYS_H_FLASH1,       // 27
    HAL_CMU_SYS_H_CAMERA,       // 28
    HAL_CMU_SYS_H_I3C0,         // 29
    HAL_CMU_SYS_H_SDIO,         // 30
    HAL_CMU_SYS_H_PSRAM1,       // 31
    // PCLK/PRST
    HAL_CMU_SYS_P_CMU,          // 0
    HAL_CMU_SYS_P_WDT,          // 1
    HAL_CMU_SYS_P_TIMER0,       // 2
    HAL_CMU_SYS_P_TIMER1,       // 3
    HAL_CMU_SYS_P_TIMER2,       // 4
    HAL_CMU_SYS_P_TIMER3,       // 5
    HAL_CMU_SYS_P_I2C0,         // 6
    HAL_CMU_SYS_P_I2C1,         // 7
    HAL_CMU_SYS_P_SPI0,         // 8
    HAL_CMU_SYS_P_SPI1,         // 9
    HAL_CMU_SYS_P_SPI_ITN,      // 10
    HAL_CMU_SYS_P_UART0,        // 11
    HAL_CMU_SYS_P_UART1,        // 12
    HAL_CMU_SYS_P_TRNG,         // 13
    HAL_CMU_SYS_P_I2S0,         // 14
    HAL_CMU_SYS_P_I2S1,         // 15
    HAL_CMU_SYS_P_SPDIF0,       // 16
    HAL_CMU_SYS_P_SEC_ENG,      // 17
    HAL_CMU_SYS_P_TZC,          // 18
    HAL_CMU_SYS_P_PCM,          // 19
    HAL_CMU_SYS_P_IRQCTL,       // 20
    HAL_CMU_SYS_P_PWM,          // 21
    HAL_CMU_SYS_P_TCNT,         // 22
    HAL_CMU_SYS_P_SPI2,         // 23
    HAL_CMU_SYS_P_SPI3,         // 24
    // OCLK/ORST
    HAL_CMU_SYS_O_SLEEP,        // 0
    HAL_CMU_SYS_O_FLASH,        // 1
    HAL_CMU_SYS_O_USB,          // 2
    HAL_CMU_SYS_O_SDMMC,        // 3
    HAL_CMU_SYS_O_WDT,          // 4
    HAL_CMU_SYS_O_TIMER0,       // 5
    HAL_CMU_SYS_O_TIMER1,       // 6
    HAL_CMU_SYS_O_TIMER2,       // 7
    HAL_CMU_SYS_O_TIMER3,       // 8
    HAL_CMU_SYS_O_I2C0,         // 9
    HAL_CMU_SYS_O_I2C1,         // 10
    HAL_CMU_SYS_O_SPI0,         // 11
    HAL_CMU_SYS_O_SPI1,         // 12
    HAL_CMU_SYS_O_SPI_ITN,      // 13
    HAL_CMU_SYS_O_UART0,        // 14
    HAL_CMU_SYS_O_UART1,        // 15
    HAL_CMU_SYS_O_SDIO,         // 16
    HAL_CMU_SYS_O_I2S0,         // 17
    HAL_CMU_SYS_O_I2S1,         // 18
    HAL_CMU_SYS_O_SPDIF0,       // 19
    HAL_CMU_SYS_O_USB32K,       // 20
    HAL_CMU_SYS_O_PSRAM,        // 21
    HAL_CMU_SYS_O_CORE0,        // 22
    HAL_CMU_SYS_O_CORETCM,      // 23
    HAL_CMU_SYS_O_COREROM,      // 24
    HAL_CMU_SYS_O_COREDBG,      // 25
    HAL_CMU_SYS_O_DSP,          // 26
    HAL_CMU_SYS_O_DSPTCM,       // 27
    HAL_CMU_SYS_O_GPUX1,        // 28
    HAL_CMU_SYS_O_FLASH1,       // 29
    HAL_CMU_SYS_O_I3C0,         // 30
    HAL_CMU_SYS_O_PSRAM1,       // 31
    // QCLK/QRST
    HAL_CMU_SYS_Q_DISPN2D,      // 0
    HAL_CMU_SYS_Q_DISTV2D,      // 1
    HAL_CMU_SYS_Q_LCDC_P,       // 2
    HAL_CMU_SYS_Q_DIS_PN,       // 3
    HAL_CMU_SYS_Q_DIS_TV,       // 4
    HAL_CMU_SYS_Q_DIS_PIX,      // 5
    HAL_CMU_SYS_Q_DIS_DSI,      // 6
    HAL_CMU_SYS_Q_DIS_QSPI,     // 7
    HAL_CMU_SYS_Q_PWM0,         // 8
    HAL_CMU_SYS_Q_PWM1,         // 9
    HAL_CMU_SYS_Q_PWM2,         // 10
    HAL_CMU_SYS_Q_PWM3,         // 11
    HAL_CMU_SYS_Q_PCM,          // 12
    HAL_CMU_SYS_Q_U55,          // 13
    HAL_CMU_SYS_Q_SPI2,         // 14
    HAL_CMU_SYS_Q_SPI3,         // 15
    HAL_CMU_SYS_Q_CPU_DUMP,     // 16
    // XCLK/XRST
    HAL_CMU_SYS_X_CORE0,        // 0
    HAL_CMU_SYS_X_DSP,          // 1
    HAL_CMU_SYS_X_GPU,          // 2
    HAL_CMU_SYS_X_DMAX,         // 3
    HAL_CMU_SYS_X_NIC,          // 4
    HAL_CMU_SYS_X_DMA2D,        // 5
    HAL_CMU_SYS_X_DISP,         // 6
    HAL_CMU_SYS_X_DISPB,        // 7
    HAL_CMU_SYS_X_EMMC,         // 8
    HAL_CMU_SYS_X_FLASH,        // 9
    HAL_CMU_SYS_X_CODEC,        // 10
    HAL_CMU_SYS_X_RAM0,         // 11
    HAL_CMU_SYS_X_RAM1,         // 12
    HAL_CMU_SYS_X_RAM2,         // 13
    HAL_CMU_SYS_X_RAM3,         // 14
    HAL_CMU_SYS_X_RAM4,         // 15
    HAL_CMU_SYS_X_RAM5,         // 16
    HAL_CMU_SYS_X_PSRAM0,       // 17
    HAL_CMU_SYS_X_PSRAM1,       // 18
    HAL_CMU_SYS_X_BTH2SYS,      // 19
    HAL_CMU_SYS_X_BTC2SYS,      // 20
    HAL_CMU_SYS_X_JPEG0,        // 21
    HAL_CMU_SYS_X_JPEG1,        // 22
    HAL_CMU_SYS_X_CPU_DUMP,     // 23
    HAL_CMU_SYS_X_SDIO_SLV,     // 24
#endif

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,
    HAL_CMU_MOD_P_SPI_DPD = HAL_CMU_MOD_P_SPI2,
    HAL_CMU_MOD_O_SPI_DPD = HAL_CMU_MOD_O_SPI2,
    HAL_CMU_MOD_P_PWM = HAL_CMU_AON_A_PWM,
    HAL_CMU_MOD_O_PWM0 = HAL_CMU_AON_O_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_AON_O_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_AON_O_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_AON_O_PWM3,

    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_FLASH_BTH,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_FLASH_BTH,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_FLASH_SYS,
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_SYS_O_FLASH,
#else
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_QTY,
#endif
    HAL_CMU_MOD_H_ICACHE = HAL_CMU_MOD_H_CACHE0,
    HAL_CMU_MOD_H_DCACHE = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_CP = HAL_CMU_MOD_H_CORE1,

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    HAL_CMU_MOD_X_EMMC = HAL_CMU_SYS_X_EMMC,
    HAL_CMU_MOD_H_USBC = HAL_CMU_SYS_H_USBC,
    HAL_CMU_MOD_H_USBH = HAL_CMU_SYS_H_USBH,
    HAL_CMU_MOD_O_USB = HAL_CMU_SYS_O_USB,
    HAL_CMU_MOD_O_USB32K = HAL_CMU_SYS_O_USB32K,
    HAL_CMU_MOD_H_I3C0 = HAL_CMU_SYS_H_I3C0,
    HAL_CMU_MOD_O_I3C0 = HAL_CMU_SYS_O_I3C0,
    HAL_CMU_MOD_H_SDMMC = HAL_CMU_SYS_H_SDMMC,
    HAL_CMU_MOD_O_SDMMC = HAL_CMU_SYS_O_SDMMC,
    HAL_CMU_MOD_H_SDIO = HAL_CMU_SYS_H_SDIO,
    HAL_CMU_MOD_O_SDIO = HAL_CMU_SYS_O_SDIO,
    HAL_CMU_MOD_H_SEC_ENG = HAL_CMU_SYS_H_SEC_ENG,
    HAL_CMU_MOD_P_SEC_ENG = HAL_CMU_SYS_P_SEC_ENG,
    HAL_CMU_MOD_P_TRNG = HAL_CMU_SYS_P_TRNG,
    HAL_CMU_MOD_P_SPDIF0 = HAL_CMU_SYS_P_SPDIF0,
    HAL_CMU_MOD_O_SPDIF0 = HAL_CMU_SYS_O_SPDIF0,
    HAL_CMU_MOD_H_SDIO_SLAVE = HAL_CMU_SYS_X_SDIO_SLV,
#else
    HAL_CMU_MOD_O_EMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_EMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_I3C0 = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_O_I3C0 = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SDMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_O_SDMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SDIO = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_O_SDIO = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SEC_ENG = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_P_SEC_ENG = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SDIO_SLAVE = HAL_CMU_MOD_QTY,
#endif
};

enum HAL_CMU_FREQ_T {
    HAL_CMU_FREQ_32K,
    HAL_CMU_FREQ_6M,
    HAL_CMU_FREQ_6P5M = HAL_CMU_FREQ_6M,
    HAL_CMU_FREQ_12M,
    HAL_CMU_FREQ_13M = HAL_CMU_FREQ_12M,
    HAL_CMU_FREQ_15M,
    HAL_CMU_FREQ_18M,
    HAL_CMU_FREQ_21M,
    HAL_CMU_FREQ_24M,
    HAL_CMU_FREQ_26M = HAL_CMU_FREQ_24M,
    HAL_CMU_FREQ_30M,
    HAL_CMU_FREQ_36M,
    HAL_CMU_FREQ_42M,
    HAL_CMU_FREQ_48M,
    HAL_CMU_FREQ_52M = HAL_CMU_FREQ_48M,
    HAL_CMU_FREQ_60M,
    HAL_CMU_FREQ_72M,
    HAL_CMU_FREQ_78M = HAL_CMU_FREQ_72M,
    HAL_CMU_FREQ_84M,
    HAL_CMU_FREQ_96M,
    HAL_CMU_FREQ_104M = HAL_CMU_FREQ_96M,
    HAL_CMU_FREQ_120M,
    HAL_CMU_FREQ_144M,
    HAL_CMU_FREQ_168M,
    HAL_CMU_FREQ_192M,
    HAL_CMU_FREQ_208M = HAL_CMU_FREQ_192M,
#ifdef AUD_PLL_DOUBLE
    HAL_CMU_FREQ_240M,
    HAL_CMU_FREQ_290M,
    HAL_CMU_FREQ_340M,
    HAL_CMU_FREQ_390M,
#endif

    HAL_CMU_FREQ_QTY
};
#define HAL_CMU_FREQ_T                      HAL_CMU_FREQ_T
#define HAL_CMU_FREQ_6M                     HAL_CMU_FREQ_6M
#define HAL_CMU_FREQ_12M                    HAL_CMU_FREQ_12M
#define HAL_CMU_FREQ_15M                    HAL_CMU_FREQ_15M
#define HAL_CMU_FREQ_18M                    HAL_CMU_FREQ_18M
#define HAL_CMU_FREQ_21M                    HAL_CMU_FREQ_21M
#define HAL_CMU_FREQ_30M                    HAL_CMU_FREQ_30M
#define HAL_CMU_FREQ_36M                    HAL_CMU_FREQ_36M
#define HAL_CMU_FREQ_42M                    HAL_CMU_FREQ_42M
#define HAL_CMU_FREQ_60M                    HAL_CMU_FREQ_60M
#define HAL_CMU_FREQ_84M                    HAL_CMU_FREQ_84M
#define HAL_CMU_FREQ_120M                   HAL_CMU_FREQ_120M
#define HAL_CMU_FREQ_144M                   HAL_CMU_FREQ_144M
#define HAL_CMU_FREQ_168M                   HAL_CMU_FREQ_168M
#ifdef AUD_PLL_DOUBLE
#define HAL_CMU_FREQ_240M                   HAL_CMU_FREQ_240M
#define HAL_CMU_FREQ_290M                   HAL_CMU_FREQ_290M
#define HAL_CMU_FREQ_340M                   HAL_CMU_FREQ_340M
#define HAL_CMU_FREQ_390M                   HAL_CMU_FREQ_390M
#endif

#define HAL_CMU_CLOCK_OUT_MCU_32K           HAL_CMU_CLOCK_OUT_BTH_32K
#define HAL_CMU_CLOCK_OUT_MCU_SYS           HAL_CMU_CLOCK_OUT_BTH_SYS
#define HAL_CMU_CLOCK_OUT_MCU_FLASH0        HAL_CMU_CLOCK_OUT_BTH_FLASH0
#define HAL_CMU_CLOCK_OUT_MCU_PCLK          HAL_CMU_CLOCK_OUT_BTH_PCLK
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_BTH_PCM
#define HAL_CMU_CLOCK_OUT_MCU_ISPI          HAL_CMU_CLOCK_OUT_BTH_ISPI
#define HAL_CMU_CLOCK_OUT_MCU_I2S0          HAL_CMU_CLOCK_OUT_SYS_I2S0
#define HAL_CMU_CLOCK_OUT_MCU_SPDIF0        HAL_CMU_CLOCK_OUT_SYS_SPDIF0

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

#ifdef __cplusplus
}
#endif

#endif

