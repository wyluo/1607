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
#ifndef __HAL_CMU_BEST1605_H__
#define __HAL_CMU_BEST1605_H__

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
    HAL_CMU_MOD_H_PS1_MMU,      // 5
    HAL_CMU_MOD_H_SYS_FLASH,    // 6
    HAL_CMU_MOD_H_SDMMC,        // 7
    HAL_CMU_MOD_H_USBC,         // 8
    HAL_CMU_MOD_H_USBH,         // 9
    HAL_CMU_MOD_H_CODEC_NA,     // 10
    HAL_CMU_MOD_H_SEC_ENG,      // 11
    HAL_CMU_MOD_H_GPU,          // 12
    HAL_CMU_MOD_H_BTHFC2SYS,    // 13
    HAL_CMU_MOD_H_DISPPRE,      // 14
    HAL_CMU_MOD_H_DISP,         // 15
    HAL_CMU_MOD_H_DMA2D,        // 16
    HAL_CMU_MOD_H_AHB_S,        // 17
    HAL_CMU_MOD_H_PSRAM,        // 18
    HAL_CMU_MOD_H_SPI_AHB,      // 19
    HAL_CMU_MOD_H_BTH2SYS,      // 20
    HAL_CMU_MOD_H_BTC2SYS,      // 21
    HAL_CMU_MOD_H_SYS2BTH,      // 22
    HAL_CMU_MOD_H_SYS2BTC,      // 23
    HAL_CMU_MOD_H_SYS2AON,      // 24
    HAL_CMU_MOD_H_SYS2CODEC,    // 25
    HAL_CMU_MOD_H_PS_MMU,       // 26
    HAL_CMU_MOD_H_NANDFLASH,    // 27
    HAL_CMU_MOD_H_CAMERA,       // 28
    HAL_CMU_MOD_H_I3C0,         // 29
    HAL_CMU_MOD_H_SDIO,         // 30
    HAL_CMU_MOD_H_PSRAM1,       // 31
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
    HAL_CMU_MOD_P_TRNG,         // 13
    HAL_CMU_MOD_P_I2S0,         // 14
    HAL_CMU_MOD_P_I2S1,         // 15
    HAL_CMU_MOD_P_SPDIF0,       // 16
    HAL_CMU_MOD_P_SEC_ENG,      // 17
    HAL_CMU_MOD_P_TZC,          // 18
    HAL_CMU_MOD_P_PCM,          // 19
    HAL_CMU_MOD_P_IRQCTL,       // 20
    HAL_CMU_MOD_P_PWM,          // 21
    HAL_CMU_MOD_P_TCNT,         // 22
    HAL_CMU_MOD_P_SPI2,         // 23
    HAL_CMU_MOD_P_SPI3,         // 24
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 0
    HAL_CMU_MOD_O_SYS_FLASH,    // 1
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
    HAL_CMU_MOD_O_SDIO,         // 16
    HAL_CMU_MOD_O_I2S0,         // 17
    HAL_CMU_MOD_O_I2S1,         // 18
    HAL_CMU_MOD_O_SPDIF0,       // 19
    HAL_CMU_MOD_O_USB32K,       // 20
    HAL_CMU_MOD_O_PSRAM,        // 21
    HAL_CMU_MOD_O_CORE0,        // 22
    HAL_CMU_MOD_O_CORETCM,      // 23
    HAL_CMU_MOD_O_COREROM,      // 24
    HAL_CMU_MOD_O_COREDBG,      // 25
    HAL_CMU_MOD_O_DSP,          // 26
    HAL_CMU_MOD_O_DSPTCM,       // 27
    HAL_CMU_MOD_O_GPUX1,        // 28
    HAL_CMU_MOD_O_NANDFLASH,    // 29
    HAL_CMU_MOD_O_I3C0,         // 30
    HAL_CMU_MOD_O_PSRAM1,       // 31
    // QCLK/QRST
    HAL_CMU_MOD_Q_DISPN2D,      // 0
    HAL_CMU_MOD_Q_DISTV2D,      // 1
    HAL_CMU_MOD_Q_LCDC_P,       // 2
    HAL_CMU_MOD_Q_DIS_PN,       // 3
    HAL_CMU_MOD_Q_DIS_TV,       // 4
    HAL_CMU_MOD_Q_DIS_PIX,      // 5
    HAL_CMU_MOD_Q_DIS_DSI,      // 6
    HAL_CMU_MOD_Q_DIS_QSPI,     // 7
    HAL_CMU_MOD_Q_PWM0,         // 8
    HAL_CMU_MOD_Q_PWM1,         // 9
    HAL_CMU_MOD_Q_PWM2,         // 10
    HAL_CMU_MOD_Q_PWM3,         // 11
    HAL_CMU_MOD_Q_PCM,          // 12
    HAL_CMU_MOD_Q_U55,          // 13
    HAL_CMU_MOD_Q_SPI2,         // 14
    HAL_CMU_MOD_Q_SPI3,         // 15
    HAL_CMU_MOD_Q_CPU_DUMP,     // 16
    // XCLK/XRST
    HAL_CMU_MOD_X_CORE0,        // 0
    HAL_CMU_MOD_X_DSP,          // 1
    HAL_CMU_MOD_X_GPU,          // 2
    HAL_CMU_MOD_X_DMAX,         // 3
    HAL_CMU_MOD_X_NIC,          // 4
    HAL_CMU_MOD_X_DMA2D,        // 5
    HAL_CMU_MOD_X_DISP,         // 6
    HAL_CMU_MOD_X_DISPB,        // 7
    HAL_CMU_MOD_X_EMMC,         // 8
    HAL_CMU_MOD_X_FLASH,        // 9
    HAL_CMU_MOD_X_CODEC,        // 10
    HAL_CMU_MOD_X_RAM0,         // 11
    HAL_CMU_MOD_X_RAM1,         // 12
    HAL_CMU_MOD_X_RAM2,         // 13
    HAL_CMU_MOD_X_RAM3,         // 14
    HAL_CMU_MOD_X_RAM4,         // 15
    HAL_CMU_MOD_X_RAM5,         // 16
    HAL_CMU_MOD_X_PSRAM0,       // 17
    HAL_CMU_MOD_X_PSRAM1,       // 18
    HAL_CMU_MOD_X_BTH2SYS,      // 19
    HAL_CMU_MOD_X_BTC2SYS,      // 20
    HAL_CMU_MOD_X_JPEG0,        // 21
    HAL_CMU_MOD_X_JPEG1,        // 22
    HAL_CMU_MOD_X_CPU_DUMP,     // 23
    HAL_CMU_MOD_X_SDIO_SLV,     // 24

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

    // BTH
    HAL_CMU_BTH_H_FLASH1,       // 0
    HAL_CMU_BTH_O_FLASH1,       // 1

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,

    HAL_CMU_MOD_O_PWM0 = HAL_CMU_MOD_Q_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_MOD_Q_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_MOD_Q_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_MOD_Q_PWM3,

    HAL_CMU_MOD_O_PCM = HAL_CMU_MOD_Q_PCM,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,
    HAL_CMU_MOD_O_SPI2 = HAL_CMU_MOD_Q_SPI2,
    HAL_CMU_MOD_O_SPI3 = HAL_CMU_MOD_Q_SPI3,

    HAL_CMU_MOD_H_CODEC = HAL_CMU_MOD_X_CODEC,
    HAL_CMU_MOD_H_JPEG = HAL_CMU_MOD_X_JPEG0,
    HAL_CMU_MOD_H_JPEG1 = HAL_CMU_MOD_X_JPEG1,
    HAL_CMU_MOD_H_LCDC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SDIO_SLAVE = HAL_CMU_MOD_X_SDIO_SLV,

    HAL_CMU_MOD_H_MCU = HAL_CMU_MOD_O_CORE0,

#ifdef ALT_BOOT_FLASH
    HAL_CMU_MOD_H_FLASH = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_BTH_O_FLASH1,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_SYS_FLASH,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_SYS_FLASH,
#else
    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_SYS_FLASH,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_SYS_FLASH,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_BTH_O_FLASH1,
#endif
    HAL_CMU_MOD_H_FLASH2 = HAL_CMU_MOD_H_NANDFLASH,
    HAL_CMU_MOD_O_FLASH2 = HAL_CMU_MOD_O_NANDFLASH,
};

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
#if defined(AUD_PLL_DOUBLE)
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
#define HAL_CMU_CLOCK_OUT_MCU_DISQSPI       HAL_CMU_CLOCK_OUT_SYS_PIX
#define HAL_CMU_CLOCK_OUT_MCU_DSI           HAL_CMU_CLOCK_OUT_SYS_DSI
#define HAL_CMU_CLOCK_OUT_MCU_EMMC          HAL_CMU_CLOCK_OUT_SYS_EMMC
#define HAL_CMU_CLOCK_OUT_MCU_GPU           HAL_CMU_CLOCK_OUT_SYS_GPU
#define HAL_CMU_CLOCK_OUT_MCU_LCDCP         HAL_CMU_CLOCK_OUT_SYS_LCDCP
#define HAL_CMU_CLOCK_OUT_MCU_QSPI          HAL_CMU_CLOCK_OUT_SYS_QSPI
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_SYS_PCM
#define HAL_CMU_CLOCK_OUT_MCU_I2S1          HAL_CMU_CLOCK_OUT_SYS_I2S1

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

struct HAL_CMU_NS_BOOT_PARAM_T {
    uint16_t pll_user_map[HAL_CMU_PLL_QTY];
    uint32_t pmu_vcore_req;
};

void hal_cmu_hifi4_sleep_register(void);

void hal_cmu_hifi4_sleep_deregister(void);

void hal_cmu_jpeg_clock_enable(void);

void hal_cmu_jpeg_clock_disable(void);

void hal_cmu_jpeg1_clock_enable(void);

void hal_cmu_jpeg1_clock_disable(void);

void hal_cmu_u55_enable(void);

void hal_cmu_u55_disable(void);

int hal_cmu_u55_set_freq(enum HAL_CMU_U55_FREQ_T freq);

void hal_cmu_u55_set_cfg(bool secure_en, bool privilege_en);

void hal_cpudump_clock_enable(void);

void hal_cmu_programmer_chip_init(void);

#ifdef __cplusplus
}
#endif

#endif

