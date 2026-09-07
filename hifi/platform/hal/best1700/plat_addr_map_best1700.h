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
#ifndef __PLAT_ADDR_MAP_BEST1700_H__
#define __PLAT_ADDR_MAP_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware definitions */

#if defined(NO_TRUSTZONE) || defined(CHIP_SUBSYS_BTH) || defined(CHIP_SUBSYS_DSP)
#define ROM_BASE                                0x00020000
#define ROMX_BASE                               0x00020000
#else
#define ROM_BASE                                0x04020000
#define ROMX_BASE                               0x04020000
#endif

#ifndef ROM_SIZE
#define ROM_SIZE                                0x00018000
#endif
#define ROM_EXT_SIZE                            0x00000000

#define SHR_RAM_BLK_SIZE                        0x00020000
#define SHR_RAM_TOTAL_SIZE                      (SHR_RAM_BLK_SIZE * 16)

#define AON_RAM_BASE                            0x23C00000
#define AON_RAM_SIZE                            (SHR_RAM_BLK_SIZE * 1)

/* M55 TCM CORE VIEW */
/* For MPC config */
#define M55_ITCM_START                          0x0
#define REAL_M55_DTCM_START                     0x20000000
#ifdef RAM_SIMU_CMU_REG
#if defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP)
#error "RAM_SIMU_CMU_REG conflicts with CP_AS_SUBSYS/CHIP_ROLE_CP. Try to use NO_CP=1"
#endif
#define SIMU_CMU_REG_START                      REAL_M55_DTCM_START
#define SIMU_CMU_REG_SIZE                       0x00010000
#define M55_DTCM_START                          (REAL_M55_DTCM_START + SIMU_CMU_REG_SIZE)
#else
#define M55_DTCM_START                          REAL_M55_DTCM_START
#endif

#define M55_ITCM_END                            0x00200000
#define M55_DTCM_END                            0x20400000

#define M55_MIN_ITCM_BASE                       (M55_ITCM_START + 0x00100000)
#define M55_MAX_ITCM_BASE                       (M55_ITCM_END - SHR_RAM_BLK_SIZE)
#define M55_MIN_ITCM_SIZE                       0x00000000
#define M55_MAX_ITCM_SIZE                       (M55_ITCM_END - M55_MIN_ITCM_BASE)

#define M55_MIN_DTCM_BASE                       M55_DTCM_START
#define M55_MAX_DTCM_BASE                       (M55_DTCM_END - SHR_RAM_BLK_SIZE)
#define M55_MIN_DTCM_SIZE                       0x00000000
#define M55_MAX_DTCM_SIZE                       (M55_DTCM_END - M55_MIN_DTCM_BASE)

/* M55 TCM AXI VIEW */
#define SYS_M55C0_ITCM_START                    0x21800000
#define REAL_SYS_M55C0_DTCM_START               0x21000000
#ifdef RAM_SIMU_CMU_REG
#define SYS_M55C0_DTCM_START                    (REAL_SYS_M55C0_DTCM_START + SIMU_CMU_REG_SIZE)
#else
#define SYS_M55C0_DTCM_START                    REAL_SYS_M55C0_DTCM_START
#endif

#define SYS_M55C0_ITCM_END                      (SYS_M55C0_ITCM_START + (M55_ITCM_END - M55_ITCM_START))
#define SYS_M55C0_DTCM_END                      (SYS_M55C0_DTCM_START + (M55_DTCM_END - M55_DTCM_START))

#define SYS_M55C0_MIN_ITCM_BASE                 (SYS_M55C0_ITCM_START + (M55_MIN_ITCM_BASE - M55_ITCM_START))
#define SYS_M55C0_MAX_ITCM_BASE                 (SYS_M55C0_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C0_MIN_ITCM_SIZE                 0x00000000
#define SYS_M55C0_MAX_ITCM_SIZE                 (SYS_M55C0_ITCM_END - SYS_M55C0_MIN_ITCM_BASE)

#define SYS_M55C0_MIN_DTCM_BASE                 SYS_M55C0_DTCM_START
#define SYS_M55C0_MAX_DTCM_BASE                 (SYS_M55C0_DTCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C0_MIN_DTCM_SIZE                 0x00000000
#define SYS_M55C0_MAX_DTCM_SIZE                 (SYS_M55C0_DTCM_END - SYS_M55C0_MIN_DTCM_BASE)

#define SYS_M55C1_ITCM_START                    0x20E00000
#define SYS_M55C1_DTCM_START                    0x21C00000

#define SYS_M55C1_ITCM_END                      (SYS_M55C1_ITCM_START + (M55_ITCM_END - M55_ITCM_START))
#define SYS_M55C1_DTCM_END                      (SYS_M55C1_DTCM_START + (M55_DTCM_END - M55_DTCM_START))

#define SYS_M55C1_MIN_ITCM_BASE                 (SYS_M55C1_ITCM_START + (M55_MIN_ITCM_BASE - M55_ITCM_START))
#define SYS_M55C1_MAX_ITCM_BASE                 (SYS_M55C1_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C1_MIN_ITCM_SIZE                 0x00000000
#define SYS_M55C1_MAX_ITCM_SIZE                 (SYS_M55C1_ITCM_END - SYS_M55C1_MIN_ITCM_BASE)

#define SYS_M55C1_MIN_DTCM_BASE                 SYS_M55C1_DTCM_START
#define SYS_M55C1_MAX_DTCM_BASE                 (SYS_M55C1_DTCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C1_MIN_DTCM_SIZE                 0x00000000
#define SYS_M55C1_MAX_DTCM_SIZE                 (SYS_M55C1_DTCM_END - SYS_M55C1_MIN_DTCM_BASE)

/* HIFI4 TCM CORE VIEW */
#define HIFI4_ITCM_END                          0x00900000
#define HIFI4_DTCM_END                          0x20A00000

#define HIFI4_MIN_ITCM_BASE                     0x00800000
#define HIFI4_MAX_ITCM_BASE                     (HIFI4_ITCM_END - SHR_RAM_BLK_SIZE)
#define HIFI4_MIN_ITCM_SIZE                     0x00000000
#define HIFI4_MAX_ITCM_SIZE                     (HIFI4_ITCM_END - HIFI4_MIN_ITCM_BASE)

#define HIFI4_MIN_DTCM_BASE                     0x20800000
#define HIFI4_MAX_DTCM_BASE                     (HIFI4_DTCM_END - SHR_RAM_BLK_SIZE * 2)
#define HIFI4_MIN_DTCM_SIZE                     0x00000000
#define HIFI4_MAX_DTCM_SIZE                     (HIFI4_DTCM_END - HIFI4_MIN_DTCM_BASE)

/* HIFI4 TCM AXI VIEW */
#define SYS_HIFI4C0_ITCM_END                    0x20D00000
#define SYS_HIFI4C0_DTCM_END                    0x20C00000

#define SYS_HIFI4C0_MIN_ITCM_BASE               0x20C00000
#define SYS_HIFI4C0_MAX_ITCM_BASE               (SYS_HIFI4C0_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_HIFI4C0_MIN_ITCM_SIZE               0x00000000
#define SYS_HIFI4C0_MAX_ITCM_SIZE               (SYS_HIFI4C0_ITCM_END - SYS_HIFI4C0_MIN_ITCM_BASE)

#define SYS_HIFI4C0_MIN_DTCM_BASE               0x20A00000
#define SYS_HIFI4C0_MAX_DTCM_BASE               (SYS_HIFI4C0_DTCM_END - SHR_RAM_BLK_SIZE * 2)
#define SYS_HIFI4C0_MIN_DTCM_SIZE               0x00000000
#define SYS_HIFI4C0_MAX_DTCM_SIZE               (SYS_HIFI4C0_DTCM_END - SYS_HIFI4C0_MIN_DTCM_BASE)

/* SYS RAM0/1/2/3 share with M55/HIFI4 I/DTCM */
#define SYS_RAM0_BASE                           0x02000000
#define SYS_RAM0_NC_BASE                        0x22000000
#define SYS_RAM1_BASE                           0x02100000
#define SYS_RAM2_BASE                           0x02200000
#define SYS_RAM3_BASE                           0x02300000
#define SYS_RAM4_BASE                           0x02400000
#define SYS_RAM5_BASE                           0x02500000
#define SYS_RAM6_BASE                           0x02600000
#define SYS_RAM7_BASE                           0x02700000

#define SYS_RAM7_SIZE                           0x00100000
#define SYS_RAM_END                             (SYS_RAM7_BASE + SYS_RAM7_SIZE)

#define SYS_MIN_RAM_BASE                        SYS_RAM0_BASE
#define SYS_MAX_RAM_BASE                        (SYS_RAM_END - SHR_RAM_BLK_SIZE)
#define SYS_MIN_RAM_SIZE                        0x00000000
#define SYS_MAX_RAM_SIZE                        (SYS_RAM_END - SYS_RAM0_BASE)

#define SYS_RAM_C_TO_NC(a)                      ((a) - SYS_RAM0_BASE + SYS_RAM0_NC_BASE)
#define SYS_RAM_NC_TO_C(a)                      ((a) - SYS_RAM0_NC_BASE + SYS_RAM0_BASE)

#define SYS_GMMU0_BASE                          0x02800000
#define SYS_GMMU0_NC_BASE                       0x22800000

#define SYS_GMMU0_SIZE                          0x00400000

#define SYS_MMU_BASE                            0x02C00000
#define SYS_MMU_NC_BASE                         0x22C00000

#define SYS_MMU_SIZE                            0x00400000

/* For MPC config */
#ifdef RAM_SIMU_CMU_REG
#define BTH_SIMU_CMU_REG_START                  0x23000000
#define BTH_SIMU_CMU_REG_SIZE                   0x00010000
#define BTH_RAM0_BASE                           (BTH_SIMU_CMU_REG_START + BTH_SIMU_CMU_REG_SIZE)
#else
#define BTH_RAM0_BASE                           0x23000000
#endif

#define BTH_RAMX0_BASE                          (BTH_RAM0_BASE - 0x20000000)
#define BTH_RAM1_BASE                           0x23020000
#define BTH_RAM2_BASE                           0x23040000
#define BTH_RAM3_BASE                           0x23080000
#define BTH_RAM4_BASE                           0x230C0000
#define BTH_RAM5_BASE                           0x23100000
#define BTH_RAM6_BASE                           0x23140000
#define BTH_RAM7_BASE                           0x23180000
#define BTH_RAM8_BASE                           0x23200000

#define BTH_RAM8_SIZE                           0x00060000
#define BTH_RAM_END                             (BTH_RAM8_BASE + BTH_RAM8_SIZE)

#define BTH_MIN_RAM_BASE                        BTH_RAM0_BASE
#define BTH_MAX_RAM_BASE                        (BTH_RAM_END - SHR_RAM_BLK_SIZE)
#define BTH_MIN_RAM_SIZE                        0 /*(BTH_RAM2_BASE - BTH_RAM0_BASE)*/
#define BTH_MAX_RAM_SIZE                        (BTH_RAM_END - BTH_RAM0_BASE)

#define BTC_ROM_RAM_END                         (BTC_MIN_ROM_RAM_BASE + BTC_MAX_ROM_RAM_SIZE)
#define BTC_MIN_ROM_RAM_BASE                    0x68400000
#define BTC_MAX_ROM_RAM_BASE                    (BTC_ROM_RAM_END - SHR_RAM_BLK_SIZE)
#define BTC_MIN_ROM_RAM_SIZE                    0
#define BTC_MAX_ROM_RAM_SIZE                    (SHR_RAM_BLK_SIZE * 14 + BT_RAM_SIZE)

#define WIFI_ROM_RAM_END                        (WIFI_MIN_ROM_RAM_BASE + WIFI_MAX_ROM_RAM_SIZE)
#define WIFI_MIN_ROM_RAM_BASE                   0x71100000
#define WIFI_MAX_ROM_RAM_BASE                   (WIFI_ROM_RAM_END - SHR_RAM_BLK_SIZE)
#define WIFI_MIN_ROM_RAM_SIZE                   0
#define WIFI_MAX_ROM_RAM_SIZE                   (SHR_RAM_BLK_SIZE * 6)

#define SYS_PSRAM0_BASE                         0x18000000
#define SYS_PSRAM0_NC_BASE                      0x38000000

#define SYS_FLASH0_BASE                         0x10000000
#define SYS_FLASH0_NC_BASE                      0x30000000

#define SYS_FLASH1_BASE                         0x14000000
#define SYS_FLASH1_NC_BASE                      0x34000000

#define BTH_FLASH_BASE                          0x2C000000
#define BTH_FLASH_NC_BASE                       0x28000000
#define BTH_FLASHX_BASE                         0x0C000000
#define BTH_FLASHX_NC_BASE                      0x08000000

#define BTH_ICACHE_CTRL_BASE                    0x0338A000
#define BTH_ICACHE_SIZE                         0x00004000
#define BTH_ICACHE_RAM_BASE                     0x23380000
#define BTH_ICACHE_RAMX_BASE                    0x03380000

#define BTH_ICACHECP_CTRL_BASE                  0x0348A000
#define BTH_ICACHECP_SIZE                       0x00004000
#define BTH_ICACHECP_RAM_BASE                   0x23480000
#define BTH_ICACHECP_RAMX_BASE                  0x03480000

#define CODEC_BASE                              0x50300000

#ifdef RAM_SIMU_CMU_REG
#define SIMU_AON_CMU_BASE                       SIMU_CMU_REG_START
#define SIMU_AON_PSC_BASE                       (SIMU_CMU_REG_START + 0x00000800)
#define SIMU_AON_IOMUX_BASE                     (SIMU_CMU_REG_START + 0x00001000)
#define SIMU_AON_SEC_CTRL_BASE                  (SIMU_CMU_REG_START + 0x00001800)
#define SIMU_SYS_CMU_BASE                       (SIMU_CMU_REG_START + 0x00002000)
#define SIMU_BTH_CMU_BASE                       (SIMU_CMU_REG_START + 0x00002800)
#define SIMU_SYS_IOMUX_BASE                     (SIMU_CMU_REG_START + 0x00003000)
#endif

/* BTH AHB/APB */
#define BTH_SENSOR_ENG0_BASE                    0x50100000
#define BTH_SENSOR_ENG1_BASE                    0x50110000
#define BTH_SENSOR_ENG2_BASE                    0x50120000
#define BTH_GPDMA_BASE                          0x50130000
#define BTH_FLASH_CTRL_BASE                     0x50140000
#define BTH_BTDUMP_BASE                         0x50150000
#define BTH_SENSOR_ENG3_BASE                    0x50160000
#define BTH_AUDMA_BASE                          0x50170000
#define BTH_CORDIC_BASE                         0x50180000
#define BTH_I3C_BASE                            0x50190000
#define BTH_WF_TSF_BASE                         0x501A0000
#define BTH_SDMMC_BASE                          0x501B0000
#define BTH_CPUDUMP_BASE                        0x501C0000

#ifdef RAM_SIMU_CMU_REG
#define BTH_CMU_BASE                            SIMU_BTH_CMU_BASE
#else
#define BTH_CMU_BASE                            0x50000000
#endif
#define BTH_WDT0_BASE                           0x50001000
#define BTH_TIMER0_BASE                         0x50002000
#define BTH_TIMER1_BASE                         0x50003000
#define BTH_TIMER2_BASE                         0x50004000
#define BTH_TIMER3_BASE                         0x50005000
#define BTH_I2C0_BASE                           0x50006000
#define BTH_I2C1_BASE                           0x50007000
#define BTH_I2C2_BASE                           0x50008000
#define BTH_ISPI_BASE                           0x50009000
#define BTH_I2C3_BASE                           0x5000A000
#define BTH_UART0_BASE                          0x5000B000
#define BTH_UART1_BASE                          0x5000C000
#define BTH_I2C4_BASE                           0x5000D000
#define BTH_BTPCM_BASE                          0x5000E000
#define BTH_I2S0_BASE                           0x5000F000
#define BTH_SPI_BASE                            0x50010000
#define BTH_SPILCD_BASE                         0x50011000
#define BTH_TZC_BASE                            0x50040000
#define BTH_UART2_BASE                          0x50071000
#define BTH_PWM_BASE                            0x50072000
#define BTH_LM_SENSOR_BASE                      0x50073000
#define BTH_WDT1_BASE                           0x50074000
#define BTH_I2S1_BASE                           0x50075000
#define BTH_SPDIF0_BASE                         0x50076000

/* BTH is always non-secured */
#define BTH_MPC_FLASH0_BASE                     0x50040000
#define BTH_SPY_FLASH0_BASE                     0x50041000
#define BTH_MPC_SRAM0_BASE                      0x50042000
#define BTH_SPY_SRAM0_BASE                      0x50043000
#define BTH_MPC_SRAM1_BASE                      0x50044000
#define BTH_SPY_SRAM1_BASE                      0x50045000
#define BTH_MPC_SRAM2_BASE                      0x50046000
#define BTH_SPY_SRAM2_BASE                      0x50047000
#define BTH_MPC_SRAM3_BASE                      0x50048000
#define BTH_SPY_SRAM3_BASE                      0x50049000
#define BTH_MPC_SRAM4_BASE                      0x5004A000
#define BTH_SPY_SRAM4_BASE                      0x5004B000
#define BTH_MPC_SRAM5_BASE                      0x5004C000
#define BTH_SPY_SRAM5_BASE                      0x5004D000
#define BTH_MPC_SRAM6_BASE                      0x5004E000
#define BTH_SPY_SRAM6_BASE                      0x5004F000
#define BTH_MPC_FLASH0CP_BASE                   0x50050000
#define BTH_SPY_FLASH0CP_BASE                   0x50051000
#define BTH_MPC_SRAM7_BASE                      0x50052000
#define BTH_SPY_SRAM7_BASE                      0x50053000
#define BTH_MPC_SRAM8_BASE                      0x50054000
#define BTH_SPY_SRAM8_BASE                      0x50055000

/* AON AHB */
#ifdef RAM_SIMU_CMU_REG
#define AON_CMU_BASE                            SIMU_AON_CMU_BASE
#elif defined(ARM_CMSE) && defined(CHIP_SUBSYS_BTH)
#define AON_CMU_BASE                            0x44080000
#else
#define AON_CMU_BASE                            0x40080000
#endif
#define AON_GPIO0_BASE                          0x40081000
#define AON_WDT_BASE                            0x40082000
#define AON_TIMER0_BASE                         0x40083000
#define AON_TIMER1_BASE                         0x40084000
#ifdef RAM_SIMU_CMU_REG
#define AON_PSC_BASE                            SIMU_AON_PSC_BASE
#elif defined(ARM_CMSE) && defined(CHIP_SUBSYS_BTH)
#define AON_PSC_BASE                            0x44085000
#else
#define AON_PSC_BASE                            0x40085000
#endif
#ifdef RAM_SIMU_CMU_REG
#define AON_IOMUX_BASE                          SIMU_AON_IOMUX_BASE
#else
#define AON_IOMUX_BASE                          0x40086000
#endif
#define I2C_SLAVE_BASE                          0x40087000
#ifdef RAM_SIMU_CMU_REG
#define AON_SEC_CTRL_BASE                       SIMU_AON_SEC_CTRL_BASE
#elif defined(ARM_CMSE) && defined(CHIP_SUBSYS_BTH)
#define AON_SEC_CTRL_BASE                       0x44088000
#else
#define AON_SEC_CTRL_BASE                       0x40088000
#endif
#define AON_GPIO1_BASE                          0x40089000
#define AON_GPIO2_BASE                          0x4008A000
#define AON_TIMER2_BASE                         0x4008B000
#define AON_TIMER3_BASE                         0x4008C000
#define AON_WIFI_BASE                           0x4008D000
#define AON_PMU_BASE                            0x4008E000

/* SYS AXI/AHB/APB */
#define AXI_GPV_BASE                            0x48000000
#define AXI_GPV_CPU_BASE                        0x48100000
#define SYS_L2CC0_BASE                          0x48200000

#define SYS_I3C_BASE                            0x40200000
#define SYS_CHECKSUM_BASE                       0x40210000
#define SYS_CRC_BASE                            0x40218000
#define SYS_WF_TSF_BASE                         0x40220000
#define SYS_CPUDUMP_BASE                        0x40230000
#define SYS_QSPI_BASE                           0x40240000
#define SYS_XDMA_BASE                           0x40250000
#define SYS_DMA2_BASE                           0x40260000

#ifdef ARM_CMSE
#define SYS_PSRAM0_CTRL_BASE                    0x44320000
#else
#define SYS_PSRAM0_CTRL_BASE                    0x40320000
#endif

#define SYS_MMU_PSRAM0                          0x40300000

#define SYS_USB_BASE                            0x40100000
#define SYS_EMMC0_BASE                          0x40150000
#define SYS_SEDMA_BASE                          0x44160000
#define SYS_SDMMC_BASE                          0x40170000
#ifdef ARM_CMSE
#define SYS_SHANHAI_BASE                        0x44180000
#define SYS_FLASH0_CTRL_BASE                    0x44190000
#define SYS_FLASH1_CTRL_BASE                    0x44198000
#else
#define SYS_SHANHAI_BASE                        0x40180000
#define SYS_FLASH0_CTRL_BASE                    0x40190000
#define SYS_FLASH1_CTRL_BASE                    0x40198000
#endif
#define SYS_DMA0_BASE                           0x401A0000
#define SYS_DMA1_BASE                           0x401A8000
#define SYS_JPEG_BASE                           0x401B0000
#define SYS_LCDC_BASE                           0x401C0000
#define SYS_IMGDMA_BASE                         0x401C8000
#define SYS_DSI0_BASE                           0x401D0000
#define SYS_DSI1_BASE                           0x401D8000
#define SYS_GMMU0_CTRL_BASE                     0x401E8000

#define SYS_GPU_BASE                            0x401F0000
#define SYS_PNG_BASE                            0x401F8000

#define CMU_BASE                                SYS_CMU_BASE
#ifdef RAM_SIMU_CMU_REG
#define SYS_CMU_BASE                            SIMU_SYS_CMU_BASE
#else
#define SYS_CMU_BASE                            0x40000000
#endif
#define SYS_WDT0_BASE                           0x40001000
#define SYS_TIMER0_BASE                         0x40002000
#define SYS_TIMER1_BASE                         0x40003000
#define SYS_TIMER2_BASE                         0x40004000
#define SYS_TIMER3_BASE                         0x40005000
#define SYS_I2C0_BASE                           0x40006000
#define SYS_I2C1_BASE                           0x40007000
#define SYS_SPI_BASE                            0x40008000
#define SYS_SPILCD_BASE                         0x40009000
#define SYS_ISPI_BASE                           0x4000A000
#define SYS_UART0_BASE                          0x4000B000
#define SYS_UART1_BASE                          0x4000C000
#define SYS_WDT2_BASE                           0x4000D000
#define SYS_I2S0_BASE                           0x4000E000
#define SYS_I2S1_BASE                           0x4000F000
#define SYS_SPDIF0_BASE                         0x40010000
#define SYS_UART2_BASE                          0x40011000
#define SYS_SEC_ENG_BASE                        0x44030000
#define SYS_TZC_BASE                            0x40040000
#define SYS_BTPCM_BASE                          0x40071000
#define SYS_IRQ_CTRL_BASE                       0x40072000
#define SYS_PWM_BASE                            0x40073000
#define SYS_TCNT_BASE                           0x40074000
#define SYS_I2C2_BASE                           0x40075000
#define SYS_I2C3_BASE                           0x40076000
#define SYS_I2C4_BASE                           0x40077000
#define SYS_WDT1_BASE                           0x40078000
#define SYS_SCI_BASE                            0x40079000

#define PPC_SPY_BTH_X2H_BASE                    0x44042000
#define PPC_SPY_BTC_X2H_BASE                    0x44044000
#define PPC_SPY_WF_X2H_BASE                     0x44046000
#define SPY_M55C0_S_BASE                        0x44048000
#define SPY_M55C1_S_BASE                        0x4404A000
#define PPC_SPY_CODEC_BASE                      0x4404C000
#define PPC_SPY_DMA_S_BASE                      0x4404E000
#define PPC_SPY_DSPC0_S_BASE                    0x44050000
#define MPC_FLASH0_BASE                         0x44054000
#define SPY_FLASH0_BASE                         0x44055000
#define MPC_PSRAM0_BASE                         0x44056000
#define SPY_PSRAM0_BASE                         0x44057000
#define MPC_PSRAM1_BASE                         0x44058000
#define SPY_PSRAM1_BASE                         0x44059000
#define MPC_SRAM0_BASE                          0x4405A000
#define SPY_SRAM0_BASE                          0x4405B000
#define MPC_SRAM1_BASE                          0x4405C000
#define SPY_SRAM1_BASE                          0x4405D000
#define MPC_SRAM2_BASE                          0x4405E000
#define SPY_SRAM2_BASE                          0x4405F000
#define MPC_SRAM3_BASE                          0x44060000
#define SPY_SRAM3_BASE                          0x44061000
#define MPC_SRAM4_BASE                          0x44062000
#define SPY_SRAM4_BASE                          0x44063000
#define MPC_SRAM5_BASE                          0x44064000
#define SPY_SRAM5_BASE                          0x44065000
#define MPC_SRAM6_BASE                          0x44066000
#define SPY_SRAM6_BASE                          0x44067000
#define MPC_SRAM7_BASE                          0x44068000
#define SPY_SRAM7_BASE                          0x44069000
#define MPC_FLASH1_BASE                         0x4406A000
#define SPY_FLASH1_BASE                         0x4406B000

#define BT_SUBSYS_BASE                          0x60000000
#ifndef BT_RAM_BASE
#define BT_RAM_BASE                             0x68000000
#endif
#ifndef BT_RAM_SIZE
#define BT_RAM_SIZE                             0x00018000
#endif

#define BT_ICACHE_CTRL_BASE                     0x6500A000

#define BT_FLASH_BASE                           0x6B000000
#define BT_FLASH_NC_BASE                        0x69000000
#define BT_FLASHX_BASE                          0x63000000
#define BT_FLASHX_NC_BASE                       0x61000000

#define BT_FLASH_CTRL_BASE                      0x6D000000

#define BT_EXCH_MEM_BASE                        0x6D020000
#define BT_EXCH_MEM_SIZE                        0x0001C000

#define BT_UART_BASE                            0x6E000000
#define BT_CMU_BASE                             0x6E030000
#define BTC_CPUDUMP_BASE                        0x6E100000

#define WIFI_SUBSYS_BASE                        0x70000000
#define WIFI_CMU_BASE                           0x7C000000
#define WIFI_CPUDUMP_BASE                       0x7D100000

#define WIFI_PATCH_CTRL_BASE                    0x70080000
#define WIFI_PATCH_DATA_BASE                    0x70080200
#define WIFI_PATCH_SIZE                         0x40000

#define WIFI_RAM0_BASE                          0x71000000
#define WIFI_RAM0_SIZE                          0x00020000

#ifndef WIFI_SHARE_RAM_SIZE
#define WIFI_SHARE_RAM_SIZE                     0
#endif

/* RAM config */

#include CHIP_SPECIFIC_HDR(plat_ram_cfg)

/* Mailbox config */

#define SYS_M55C0_MAILBOX_SIZE                 0x20
#ifdef MAIN_RAM_USE_SYS_RAM
#endif
#ifdef M55C0_MAIN_RAM_USE_SYS_RAM
#define SYS_M55C0_MAILBOX_BASE                 SYS_RAM_C_TO_NC(SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE - SYS_M55C0_MAILBOX_SIZE)
#else
#define SYS_M55C0_MAILBOX_BASE                 (SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE - SYS_M55C0_MAILBOX_SIZE)
#endif

#define SYS_M55C1_MAILBOX_SIZE                 0x60
#ifdef M55C1_MAIN_RAM_USE_SYS_RAM
#define SYS_M55C1_MAILBOX_BASE                 SYS_RAM_C_TO_NC(SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE - SYS_M55C1_MAILBOX_SIZE)
#else
#define SYS_M55C1_MAILBOX_BASE                 (SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE - SYS_M55C1_MAILBOX_SIZE)
#endif

#define SYS_HIFI4C0_MAILBOX_SIZE                0x60
#define SYS_HIFI4C0_MAILBOX_BASE                (SYS_HIFI4C0_DTCM_BASE + SYS_HIFI4C0_DTCM_SIZE - SYS_HIFI4C0_MAILBOX_SIZE)

#define BTHC0_MAILBOX_SIZE                      0x20
#define BTHC0_MAILBOX_BASE                      (BTHC0_RAM_BASE + BTHC0_RAM_SIZE - BTHC0_MAILBOX_SIZE)

#define BTHC1_MAILBOX_SIZE                      0x20
#define BTHC1_MAILBOX_BASE                      (BTHC1_RAM_BASE + BTHC1_RAM_SIZE - BTHC1_MAILBOX_SIZE)

#define WIFI_MAILBOX_SIZE                       0x20
#define WIFI_MAILBOX_BASE                       (WIFI_RAM_BASE + WIFI_RAM_SIZE + WIFI_SHARE_RAM_SIZE - WIFI_MAILBOX_SIZE)

#ifdef LINKER_SCRIPT

/* RAM config checks (only check in lds file, the first compiled file during build) */

/* Self definition check */

#if (SYS_M55C0_ITCM_BASE < SYS_M55C0_MIN_ITCM_BASE) || (SYS_M55C0_ITCM_BASE > SYS_M55C0_MAX_ITCM_BASE)
#error "Bad SYS_M55C0_ITCM_BASE 1"
#endif
#if (SYS_M55C0_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_ITCM_BASE 2"
#endif
#if (SYS_M55C0_ITCM_BASE + SYS_M55C0_ITCM_SIZE > SYS_M55C0_ITCM_END)
#error "Bad SYS_M55C0_ITCM_SIZE 3"
#endif
#if (SYS_M55C0_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_ITCM_SIZE 4"
#endif

#if (SYS_M55C0_DTCM_BASE < SYS_M55C0_MIN_DTCM_BASE) || (SYS_M55C0_DTCM_BASE > SYS_M55C0_MAX_DTCM_BASE)
#error "Bad SYS_M55C0_DTCM_BASE 1"
#endif
#if (SYS_M55C0_DTCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_DTCM_BASE 2"
#endif
#if (SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE > SYS_M55C0_DTCM_END)
#error "Bad SYS_M55C0_DTCM_SIZE 3"
#endif
#if (SYS_M55C0_DTCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_DTCM_SIZE 4"
#endif

#if (SYS_M55C1_ITCM_BASE < SYS_M55C1_MIN_ITCM_BASE) || (SYS_M55C1_ITCM_BASE > SYS_M55C1_MAX_ITCM_BASE)
#error "Bad SYS_M55C1_ITCM_BASE 1"
#endif
#if (SYS_M55C1_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_ITCM_BASE 2"
#endif
#if (SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE > SYS_M55C1_ITCM_END)
#error "Bad SYS_M55C1_ITCM_SIZE 3"
#endif
#if (SYS_M55C1_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_ITCM_SIZE 4"
#endif

#if (SYS_M55C1_DTCM_BASE < SYS_M55C1_MIN_DTCM_BASE) || (SYS_M55C1_DTCM_BASE > SYS_M55C1_MAX_DTCM_BASE)
#error "Bad SYS_M55C1_DTCM_BASE 1"
#endif
#if (SYS_M55C1_DTCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_DTCM_BASE 2"
#endif
#if (SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE > SYS_M55C1_DTCM_END)
#error "Bad SYS_M55C1_DTCM_SIZE 3"
#endif
#if (SYS_M55C1_DTCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_DTCM_SIZE 4"
#endif
#if (SYS_M55C1_DTCM_SIZE > 0) && (SYS_M55C1_DTCM_BASE <= 0x21EA0000 && (SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE) >= 0x21EC0000)
#error "M55C1 DTCM cannot use SYS SRAM 10 [0x21EA0000, 0x21EC0000)"
#endif

#if (SYS_HIFI4C0_ITCM_BASE < SYS_HIFI4C0_MIN_ITCM_BASE) || (SYS_HIFI4C0_ITCM_BASE > SYS_HIFI4C0_MAX_ITCM_BASE)
#error "Bad SYS_HIFI4C0_ITCM_BASE 1"
#endif
#if (SYS_HIFI4C0_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_ITCM_BASE 2"
#endif
#if (SYS_HIFI4C0_ITCM_BASE + SYS_HIFI4C0_ITCM_SIZE > SYS_HIFI4C0_ITCM_END)
#error "Bad SYS_HIFI4C0_ITCM_SIZE 3"
#endif
#if (SYS_HIFI4C0_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_ITCM_SIZE 4"
#endif

#if (SYS_HIFI4C0_DTCM_BASE < SYS_HIFI4C0_MIN_DTCM_BASE) || (SYS_HIFI4C0_DTCM_BASE > SYS_HIFI4C0_MAX_DTCM_BASE)
#error "Bad SYS_HIFI4C0_DTCM_BASE 1"
#endif
#if (SYS_HIFI4C0_DTCM_BASE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad SYS_HIFI4C0_DTCM_BASE 2"
#endif
#if (SYS_HIFI4C0_DTCM_BASE + SYS_HIFI4C0_DTCM_SIZE > SYS_HIFI4C0_DTCM_END)
#error "Bad SYS_HIFI4C0_DTCM_SIZE 3"
#endif
#if (SYS_HIFI4C0_DTCM_SIZE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad SYS_HIFI4C0_DTCM_SIZE 4"
#endif

#if (SYS_M55C0_AXI_RAM_BASE < SYS_MIN_RAM_BASE) || (SYS_M55C0_AXI_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad SYS_M55C0_AXI_RAM_BASE 1"
#endif
#if (SYS_M55C0_AXI_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_AXI_RAM_BASE 2"
#endif
#if (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE > SYS_RAM_END)
#error "Bad SYS_M55C0_AXI_RAM_SIZE 3"
#endif
#if (SYS_M55C0_AXI_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_AXI_RAM_SIZE 4"
#endif

#if (SYS_M55C1_AXI_RAM_BASE < SYS_MIN_RAM_BASE) || (SYS_M55C1_AXI_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad SYS_M55C1_AXI_RAM_BASE 1"
#endif
#if (SYS_M55C1_AXI_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_AXI_RAM_BASE 2"
#endif
#if (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE > SYS_RAM_END)
#error "Bad SYS_M55C1_AXI_RAM_SIZE 3"
#endif
#if (SYS_M55C1_AXI_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_AXI_RAM_SIZE 4"
#endif

#if (SYS_HIFI4C0_AXI_RAM_BASE < SYS_MIN_RAM_BASE) || (SYS_HIFI4C0_AXI_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad SYS_HIFI4C0_AXI_RAM_BASE 1"
#endif
#if (SYS_HIFI4C0_AXI_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_AXI_RAM_BASE 2"
#endif
#if (SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE > SYS_RAM_END)
#error "Bad SYS_HIFI4C0_AXI_RAM_SIZE 3"
#endif
#if (SYS_HIFI4C0_AXI_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_AXI_RAM_SIZE 4"
#endif

#if (BTHC0_RAM_BASE < BTH_MIN_RAM_BASE) || (BTHC0_RAM_BASE > BTH_MAX_RAM_BASE)
#error "Bad BTHC0_RAM_BASE 1"
#endif
#if (BTHC0_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC0_RAM_BASE 2"
#endif
#if (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTH_RAM_END)
#error "Bad BTHC0_RAM_SIZE 3"
#endif
#if (BTHC0_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC0_RAM_SIZE 4"
#endif

#if (BTHC1_RAM_BASE < BTH_MIN_RAM_BASE) || (BTHC1_RAM_BASE > BTH_MAX_RAM_BASE)
#error "Bad BTHC1_RAM_BASE 1"
#endif
#if (BTHC1_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC1_RAM_BASE 2"
#endif
#if (BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM_END)
#error "Bad BTHC1_RAM_SIZE 3"
#endif
#if (BTHC1_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC1_RAM_SIZE 4"
#endif

#if (BTC_ROM_RAM_BASE < BTC_MIN_ROM_RAM_BASE) || (BTC_ROM_RAM_BASE > BTC_MAX_ROM_RAM_BASE)
#error "Bad BTC_ROM_RAM_BASE 1"
#endif
#if (BTC_ROM_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTC_ROM_RAM_BASE 2"
#endif
#if (BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE > BTC_ROM_RAM_END)
#error "Bad BTC_ROM_RAM_SIZE 3"
#endif
#if (BTC_ROM_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTC_ROM_RAM_SIZE 4"
#endif

#if (WIFI_ROM_RAM_BASE < WIFI_MIN_ROM_RAM_BASE) || (WIFI_ROM_RAM_BASE > WIFI_MAX_ROM_RAM_BASE)
#error "Bad WIFI_ROM_RAM_BASE 1"
#endif
#if (WIFI_ROM_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad WIFI_ROM_RAM_BASE 2"
#endif
#if (WIFI_ROM_RAM_BASE + WIFI_ROM_RAM_SIZE > WIFI_ROM_RAM_END)
#error "Bad WIFI_ROM_RAM_SIZE 3"
#endif
#if (WIFI_ROM_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad WIFI_ROM_RAM_SIZE 4"
#endif

#if (M55C0_AON_RAM_SIZE > 0)
#if (M55C0_AON_RAM_BASE < AON_RAM_BASE) || (M55C0_AON_RAM_BASE + M55C0_AON_RAM_SIZE > AON_RAM_BASE + AON_RAM_SIZE)
#error "Bad M55C0_AON_RAM_BASE or M55C0_AON_RAM_SIZE"
#endif
#endif

#if (M55C1_AON_RAM_SIZE > 0)
#if (M55C1_AON_RAM_BASE < AON_RAM_BASE) || (M55C1_AON_RAM_BASE + M55C1_AON_RAM_SIZE > AON_RAM_BASE + AON_RAM_SIZE)
#error "Bad M55C1_AON_RAM_BASE or M55C1_AON_RAM_SIZE"
#endif
#endif

#if (HIFI4C0_AON_RAM_SIZE > 0)
#if (HIFI4C0_AON_RAM_BASE < AON_RAM_BASE) || (HIFI4C0_AON_RAM_BASE + HIFI4C0_AON_RAM_SIZE > AON_RAM_BASE + AON_RAM_SIZE)
#error "Bad HIFI4C0_AON_RAM_BASE or HIFI4C0_AON_RAM_SIZE"
#endif
#endif

#ifdef CORE_SLEEP_POWER_DOWN

#if defined(SYS_M55C0_ITCMRET_SIZE) && (SYS_M55C0_ITCMRET_SIZE > 0)
#if (SYS_M55C0_ITCMRET_BASE < SYS_M55C0_ITCM_BASE) || (SYS_M55C0_ITCMRET_BASE >= SYS_M55C0_ITCM_BASE + SYS_M55C0_ITCM_SIZE)
#error "Bad SYS_M55C0_ITCMRET_BASE 1"
#endif
#if (SYS_M55C0_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_ITCMRET_BASE 2"
#endif
#if (SYS_M55C0_ITCMRET_BASE + SYS_M55C0_ITCMRET_SIZE > SYS_M55C0_ITCM_BASE + SYS_M55C0_ITCM_SIZE)
#error "Bad SYS_M55C0_ITCMRET_SIZE 3"
#endif
#if (SYS_M55C0_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_ITCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C0_DTCMRET_SIZE) && (SYS_M55C0_DTCMRET_SIZE > 0)
#if (SYS_M55C0_DTCMRET_BASE < SYS_M55C0_DTCM_BASE) || (SYS_M55C0_DTCMRET_BASE >= SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE)
#error "Bad SYS_M55C0_DTCMRET_BASE 1"
#endif
#if (SYS_M55C0_DTCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_DTCMRET_BASE 2"
#endif
#if (SYS_M55C0_DTCMRET_BASE + SYS_M55C0_DTCMRET_SIZE > SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE)
#error "Bad SYS_M55C0_DTCMRET_SIZE 3"
#endif
#if (SYS_M55C0_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_DTCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C0_AXI_RAMRET_SIZE) && (SYS_M55C0_AXI_RAMRET_SIZE > 0)
#if (SYS_M55C0_AXI_RAMRET_BASE < SYS_M55C0_AXI_RAM_BASE) || (SYS_M55C0_AXI_RAMRET_BASE >= SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)
#error "Bad SYS_M55C0_AXI_RAMRET_BASE 1"
#endif
#if (SYS_M55C0_AXI_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_AXI_RAMRET_BASE 2"
#endif
#if (SYS_M55C0_AXI_RAMRET_BASE + SYS_M55C0_AXI_RAMRET_SIZE > SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)
#error "Bad SYS_M55C0_AXI_RAMRET_SIZE 3"
#endif
#if (SYS_M55C0_AXI_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C0_AXI_RAMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C1_ITCMRET_SIZE) && (SYS_M55C1_ITCMRET_SIZE > 0)
#if (SYS_M55C1_ITCMRET_BASE < SYS_M55C1_ITCM_BASE) || (SYS_M55C1_ITCMRET_BASE >= SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE)
#error "Bad SYS_M55C1_ITCMRET_BASE 1"
#endif
#if (SYS_M55C1_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_ITCMRET_BASE 2"
#endif
#if (SYS_M55C1_ITCMRET_BASE + SYS_M55C1_ITCMRET_SIZE > SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE)
#error "Bad SYS_M55C1_ITCMRET_SIZE 3"
#endif
#if (SYS_M55C1_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_ITCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C1_DTCMRET_SIZE) && (SYS_M55C1_DTCMRET_SIZE > 0)
#if (SYS_M55C1_DTCMRET_BASE < SYS_M55C1_DTCM_BASE) || (SYS_M55C1_DTCMRET_BASE >= SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE)
#error "Bad SYS_M55C1_DTCMRET_BASE 1"
#endif
#if (SYS_M55C1_DTCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_DTCMRET_BASE 2"
#endif
#if (SYS_M55C1_DTCMRET_BASE + SYS_M55C1_DTCMRET_SIZE > SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE)
#error "Bad SYS_M55C1_DTCMRET_SIZE 3"
#endif
#if (SYS_M55C1_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_DTCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C1_AXI_RAMRET_SIZE) && (SYS_M55C1_AXI_RAMRET_SIZE > 0)
#if (SYS_M55C1_AXI_RAMRET_BASE < SYS_M55C1_AXI_RAM_BASE) || (SYS_M55C1_AXI_RAMRET_BASE >= SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE)
#error "Bad SYS_M55C1_AXI_RAMRET_BASE 1"
#endif
#if (SYS_M55C1_AXI_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_AXI_RAMRET_BASE 2"
#endif
#if (SYS_M55C1_AXI_RAMRET_BASE + SYS_M55C1_AXI_RAMRET_SIZE > SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE)
#error "Bad SYS_M55C1_AXI_RAMRET_SIZE 3"
#endif
#if (SYS_M55C1_AXI_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_AXI_RAMRET_SIZE 4"
#endif
#endif

#if defined(SYS_HIFI4C0_ITCMRET_SIZE) && (SYS_HIFI4C0_ITCMRET_SIZE > 0)
#if (SYS_HIFI4C0_ITCMRET_BASE < SYS_HIFI4C0_ITCM_BASE) || (SYS_HIFI4C0_ITCMRET_BASE >= SYS_HIFI4C0_ITCM_BASE + SYS_HIFI4C0_ITCM_SIZE)
#error "Bad SYS_HIFI4C0_ITCMRET_BASE 1"
#endif
#if (SYS_HIFI4C0_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_ITCMRET_BASE 2"
#endif
#if (SYS_HIFI4C0_ITCMRET_BASE + SYS_HIFI4C0_ITCMRET_SIZE > SYS_HIFI4C0_ITCM_BASE + SYS_HIFI4C0_ITCM_SIZE)
#error "Bad SYS_HIFI4C0_ITCMRET_SIZE 3"
#endif
#if (SYS_HIFI4C0_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_ITCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_HIFI4C0_DTCMRET_SIZE) && (SYS_HIFI4C0_DTCMRET_SIZE > 0)
#if (SYS_HIFI4C0_DTCMRET_BASE < SYS_HIFI4C0_DTCM_BASE) || (SYS_HIFI4C0_DTCMRET_BASE >= SYS_HIFI4C0_DTCM_BASE + SYS_HIFI4C0_DTCM_SIZE)
#error "Bad SYS_HIFI4C0_DTCMRET_BASE 1"
#endif
#if (SYS_HIFI4C0_DTCMRET_BASE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad SYS_HIFI4C0_DTCMRET_BASE 2"
#endif
#if (SYS_HIFI4C0_DTCMRET_BASE + SYS_HIFI4C0_DTCMRET_SIZE > SYS_HIFI4C0_DTCM_BASE + SYS_HIFI4C0_DTCM_SIZE)
#error "Bad SYS_HIFI4C0_DTCMRET_SIZE 3"
#endif
#if (SYS_HIFI4C0_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad SYS_HIFI4C0_DTCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_HIFI4C0_AXI_RAMRET_SIZE) && (SYS_HIFI4C0_AXI_RAMRET_SIZE > 0)
#if (SYS_HIFI4C0_AXI_RAMRET_BASE < SYS_HIFI4C0_AXI_RAM_BASE) || (SYS_HIFI4C0_AXI_RAMRET_BASE >= SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE)
#error "Bad SYS_HIFI4C0_AXI_RAMRET_BASE 1"
#endif
#if (SYS_HIFI4C0_AXI_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_AXI_RAMRET_BASE 2"
#endif
#if (SYS_HIFI4C0_AXI_RAMRET_BASE + SYS_HIFI4C0_AXI_RAMRET_SIZE > SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE)
#error "Bad SYS_HIFI4C0_AXI_RAMRET_SIZE 3"
#endif
#if (SYS_HIFI4C0_AXI_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_HIFI4C0_AXI_RAMRET_SIZE 4"
#endif
#endif

#if defined(BTHC0_RAMRET_SIZE) && (BTHC0_RAMRET_SIZE > 0)
#if (BTHC0_RAMRET_BASE < BTHC0_RAM_BASE) || (BTHC0_RAMRET_BASE >= BTHC0_RAM_BASE + BTHC0_RAM_SIZE)
#error "Bad BTHC0_RAMRET_BASE 1"
#endif
#if (BTHC0_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC0_RAMRET_BASE 2"
#endif
#if (BTHC0_RAMRET_BASE + BTHC0_RAMRET_SIZE > BTHC0_RAM_BASE + BTHC0_RAM_SIZE)
#error "Bad BTHC0_RAMRET_SIZE 3"
#endif
#if (BTHC0_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC0_RAMRET_SIZE 4"
#endif
#endif

#if defined(BTHC1_RAMRET_SIZE) && (BTHC1_RAMRET_SIZE > 0)
#if (BTHC1_RAMRET_BASE < BTHC1_RAM_BASE) || (BTHC1_RAMRET_BASE >= BTHC1_RAM_BASE + BTHC1_RAM_SIZE)
#error "Bad BTHC1_RAMRET_BASE 1"
#endif
#if (BTHC1_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC1_RAMRET_BASE 2"
#endif
#if (BTHC1_RAMRET_BASE + BTHC1_RAMRET_SIZE > BTHC1_RAM_BASE + BTHC1_RAM_SIZE)
#error "Bad BTHC1_RAMRET_SIZE 3"
#endif
#if (BTHC1_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad BTHC1_RAMRET_SIZE 4"
#endif
#endif

#endif /* CORE_SLEEP_POWER_DOWN */

/* Cross sys ram check */

#if (SYS_M55C0_ITCM_SIZE > 0)
#define SYS_M55C0_ITCM_OFFSET_BEGIN             (SYS_M55C0_ITCM_BASE - SYS_M55C0_MIN_ITCM_BASE)
#define SYS_M55C0_ITCM_OFFSET_END               (SYS_M55C0_ITCM_BASE + SYS_M55C0_ITCM_SIZE - SYS_M55C0_MIN_ITCM_BASE)
#else
#define SYS_M55C0_ITCM_OFFSET_BEGIN             0
#define SYS_M55C0_ITCM_OFFSET_END               0
#endif

#if (SYS_M55C0_DTCM_SIZE > 0)
#define SYS_M55C0_DTCM_OFFSET_BEGIN             (SYS_M55C0_DTCM_END - SYS_M55C0_DTCM_BASE - SYS_M55C0_DTCM_SIZE)
#define SYS_M55C0_DTCM_OFFSET_END               (SYS_M55C0_DTCM_END - SYS_M55C0_DTCM_BASE)
#else
#define SYS_M55C0_DTCM_OFFSET_BEGIN             0
#define SYS_M55C0_DTCM_OFFSET_END               0
#endif

#if (SYS_M55C0_AXI_RAM_SIZE > 0)
#define SYS_M55C0_AXI_RAM_OFFSET_BEGIN          (SYS_M55C0_AXI_RAM_BASE - SYS_MIN_RAM_BASE)
#define SYS_M55C0_AXI_RAM_OFFSET_END            (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define SYS_M55C0_AXI_RAM_OFFSET_BEGIN          0
#define SYS_M55C0_AXI_RAM_OFFSET_END            0
#endif

#if (SYS_M55C1_ITCM_SIZE > 0)
#define SYS_M55C1_ITCM_OFFSET_BEGIN             (SYS_RAM3_BASE - SYS_RAM0_BASE + SYS_M55C1_ITCM_BASE - SYS_M55C1_MIN_ITCM_BASE)
#define SYS_M55C1_ITCM_OFFSET_END               (SYS_RAM3_BASE - SYS_RAM0_BASE + SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE - SYS_M55C1_MIN_ITCM_BASE)
#else
#define SYS_M55C1_ITCM_OFFSET_BEGIN             0
#define SYS_M55C1_ITCM_OFFSET_END               0
#endif

#if (SYS_M55C1_DTCM_SIZE > 0)
#define SYS_M55C1_DTCM_OFFSET_BEGIN             (SYS_M55C1_DTCM_END - SYS_M55C1_DTCM_BASE - SYS_M55C1_DTCM_SIZE)
#define SYS_M55C1_DTCM_OFFSET_END               (SYS_M55C1_DTCM_END - SYS_M55C1_DTCM_BASE)
#else
#define SYS_M55C1_DTCM_OFFSET_BEGIN             0
#define SYS_M55C1_DTCM_OFFSET_END               0
#endif

#if (SYS_M55C1_AXI_RAM_SIZE > 0)
#define SYS_M55C1_AXI_RAM_OFFSET_BEGIN          (SYS_M55C1_AXI_RAM_BASE - SYS_MIN_RAM_BASE)
#define SYS_M55C1_AXI_RAM_OFFSET_END            (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define SYS_M55C1_AXI_RAM_OFFSET_BEGIN          0
#define SYS_M55C1_AXI_RAM_OFFSET_END            0
#endif

#if (SYS_HIFI4C0_ITCM_SIZE > 0)
#define SYS_HIFI4C0_ITCM_OFFSET_BEGIN           (SYS_RAM4_BASE - SYS_RAM0_BASE + SYS_HIFI4C0_ITCM_BASE - SYS_HIFI4C0_MIN_ITCM_BASE)
#define SYS_HIFI4C0_ITCM_OFFSET_END             (SYS_RAM4_BASE - SYS_RAM0_BASE + SYS_HIFI4C0_ITCM_BASE + SYS_HIFI4C0_ITCM_SIZE - SYS_HIFI4C0_MIN_ITCM_BASE)
#else
#define SYS_HIFI4C0_ITCM_OFFSET_BEGIN           0
#define SYS_HIFI4C0_ITCM_OFFSET_END             0
#endif

#if (SYS_HIFI4C0_DTCM_SIZE > 0)
#define SYS_HIFI4C0_DTCM_OFFSET_BEGIN           (SYS_RAM3_BASE - SYS_RAM0_BASE + SYS_HIFI4C0_DTCM_END - SYS_HIFI4C0_DTCM_BASE - SYS_HIFI4C0_DTCM_SIZE)
#define SYS_HIFI4C0_DTCM_OFFSET_END             (SYS_RAM3_BASE - SYS_RAM0_BASE + SYS_HIFI4C0_DTCM_END - SYS_HIFI4C0_DTCM_BASE)
#else
#define SYS_HIFI4C0_DTCM_OFFSET_BEGIN           0
#define SYS_HIFI4C0_DTCM_OFFSET_END             0
#endif

#if (SYS_HIFI4C0_AXI_RAM_SIZE > 0)
#define SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN        (SYS_HIFI4C0_AXI_RAM_BASE - SYS_MIN_RAM_BASE)
#define SYS_HIFI4C0_AXI_RAM_OFFSET_END          (SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN        0
#define SYS_HIFI4C0_AXI_RAM_OFFSET_END          0
#endif

#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C0_DTCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C0_DTCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C0_AXI_RAM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C0_AXI_RAM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C1_ITCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C1_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C1_ITCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C1_DTCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C1_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C1_DTCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C0_AXI_RAM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C0_AXI_RAM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C1_ITCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C1_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C1_ITCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C1_DTCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C1_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C1_DTCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C1_ITCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C1_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C1_ITCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C1_DTCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C1_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C1_DTCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C1_DTCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C1_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C1_DTCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_DTCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C1_DTCM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_DTCM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_DTCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_ITCM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_HIFI4C0_ITCM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with SYS_HIFI4C0_ITCM"
#endif
#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_HIFI4C0_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_DTCM_OFFSET_END) && (SYS_HIFI4C0_ITCM_OFFSET_END > SYS_HIFI4C0_DTCM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_ITCM conflicts with SYS_HIFI4C0_DTCM"
#endif
#if (SYS_HIFI4C0_ITCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_HIFI4C0_ITCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_ITCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

#if (SYS_HIFI4C0_DTCM_OFFSET_BEGIN < SYS_HIFI4C0_AXI_RAM_OFFSET_END) && (SYS_HIFI4C0_DTCM_OFFSET_END > SYS_HIFI4C0_AXI_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_DTCM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif

/* Cross shared ram check */

#if (SYS_M55C0_AXI_RAM_SIZE > 0) && (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE > SYS_RAM6_BASE)
#if (SYS_M55C0_AXI_RAM_BASE <= SYS_RAM6_BASE)
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          0
#else
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          (SYS_M55C0_AXI_RAM_BASE - SYS_RAM6_BASE)
#endif
#define SYS_M55C0_SHR_RAM_OFFSET_END            (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE - SYS_RAM6_BASE)
#else
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          0
#define SYS_M55C0_SHR_RAM_OFFSET_END            0
#endif

#if (SYS_M55C1_AXI_RAM_SIZE > 0) && (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE > SYS_RAM6_BASE)
#if (SYS_M55C1_AXI_RAM_BASE <= SYS_RAM6_BASE)
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          0
#else
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          (SYS_M55C1_AXI_RAM_BASE - SYS_RAM6_BASE)
#endif
#define SYS_M55C1_SHR_RAM_OFFSET_END            (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE - SYS_RAM6_BASE)
#else
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          0
#define SYS_M55C1_SHR_RAM_OFFSET_END            0
#endif

#if (SYS_HIFI4C0_AXI_RAM_SIZE > 0) && (SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE > SYS_RAM6_BASE)
#if (SYS_HIFI4C0_AXI_RAM_BASE <= SYS_RAM6_BASE)
#define SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN        0
#else
#define SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN        (SYS_HIFI4C0_AXI_RAM_BASE - SYS_RAM6_BASE)
#endif
#define SYS_HIFI4C0_SHR_RAM_OFFSET_END          (SYS_HIFI4C0_AXI_RAM_BASE + SYS_HIFI4C0_AXI_RAM_SIZE - SYS_RAM6_BASE)
#else
#define SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN        0
#define SYS_HIFI4C0_SHR_RAM_OFFSET_END          0
#endif

#if (BTHC0_RAM_SIZE > 0) && (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTH_RAM4_BASE)
#define BTHC0_SHR_RAM_OFFSET_BEGIN              (BTH_RAM_END - BTHC0_RAM_BASE - BTHC0_RAM_SIZE)
#if (BTHC0_RAM_BASE <= BTH_RAM4_BASE)
#define BTHC0_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTH_RAM4_BASE)
#else
#define BTHC0_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTHC0_RAM_BASE)
#endif
#else
#define BTHC0_SHR_RAM_OFFSET_BEGIN              0
#define BTHC0_SHR_RAM_OFFSET_END                0
#endif

#if (BTHC1_RAM_SIZE > 0) && (BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM4_BASE)
#define BTHC1_SHR_RAM_OFFSET_BEGIN              (BTH_RAM_END - BTHC1_RAM_BASE - BTHC1_RAM_SIZE)
#if (BTHC1_RAM_BASE <= BTH_RAM4_BASE)
#define BTHC1_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTH_RAM4_BASE)
#else
#define BTHC1_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTHC1_RAM_BASE)
#endif
#else
#define BTHC1_SHR_RAM_OFFSET_BEGIN              0
#define BTHC1_SHR_RAM_OFFSET_END                0
#endif

#if (BTC_ROM_RAM_SIZE > 0)
#define BTC_SHR_RAM_OFFSET_BEGIN                (BTC_ROM_RAM_BASE - BTC_MIN_ROM_RAM_BASE)
#define BTC_SHR_RAM_OFFSET_END                  (BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE - BTC_MIN_ROM_RAM_BASE)
#else
#define BTC_SHR_RAM_OFFSET_BEGIN                0
#define BTC_SHR_RAM_OFFSET_END                  0
#endif

#if (WIFI_ROM_RAM_SIZE > 0)
#ifdef WIFI_SHR_RAM_UPPER_ADDR
#define WIFI_SHR_RAM_OFFSET_BEGIN               (SHR_RAM_BLK_SIZE * 7 + WIFI_ROM_RAM_BASE - WIFI_MIN_ROM_RAM_BASE)
#define WIFI_SHR_RAM_OFFSET_END                 (SHR_RAM_BLK_SIZE * 7 + WIFI_ROM_RAM_BASE + WIFI_ROM_RAM_SIZE - WIFI_MIN_ROM_RAM_BASE)
#else
#define WIFI_SHR_RAM_OFFSET_BEGIN               (WIFI_ROM_RAM_BASE - WIFI_MIN_ROM_RAM_BASE)
#define WIFI_SHR_RAM_OFFSET_END                 (WIFI_ROM_RAM_BASE + WIFI_ROM_RAM_SIZE - WIFI_MIN_ROM_RAM_BASE)
#endif
#else
#define WIFI_SHR_RAM_OFFSET_BEGIN               0
#define WIFI_SHR_RAM_OFFSET_END                 0
#endif

#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (HIFI4C0_AON_RAM_SIZE > 0)
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  SHR_RAM_BLK_SIZE
#else
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  0
#endif

#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < SYS_M55C1_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > SYS_M55C1_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < SYS_HIFI4C0_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < BTHC0_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > BTHC0_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with BTHC0_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with BTHC1_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with AON_RAM"
#endif

#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < SYS_HIFI4C0_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with SYS_HIFI4C0_AXI_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < BTHC0_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > BTHC0_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with BTHC0_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with BTHC1_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with AON_RAM"
#endif

#if (SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN < BTHC0_SHR_RAM_OFFSET_END) && (SYS_HIFI4C0_SHR_RAM_OFFSET_END > BTHC0_SHR_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_AXI_RAM conflicts with BTHC0_RAM"
#endif
#if (SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (SYS_HIFI4C0_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_AXI_RAM conflicts with BTHC1_RAM"
#endif
#if (SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_HIFI4C0_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_HIFI4C0_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_AXI_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (SYS_HIFI4C0_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_HIFI4C0_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_HIFI4C0_AXI_RAM conflicts with AON_RAM"
#endif

#if (BTHC0_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with BTHC1_RAM"
#endif
#if (BTHC0_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with BTC_ROM_RAM"
#endif
#if (BTHC0_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (BTHC0_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with AON_RAM"
#endif

#if (BTHC1_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (BTHC1_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "BTHC1_RAM conflicts with BTC_ROM_RAM"
#endif
#if (BTHC1_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (BTHC1_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "BTHC1_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (BTHC1_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTHC1_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTHC1_RAM conflicts with AON_RAM"
#endif

#if (BTC_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (BTC_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with WIFI_ROM_RAM"
#endif
#if (BTC_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTC_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with AON_RAM"
#endif

#if (WIFI_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (WIFI_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "WIFI_ROM_RAM conflicts with AON_RAM"
#endif

/* Bth ram check */

#if (BTHC0_RAM_SIZE > 0) && (BTHC1_RAM_SIZE > 0)
#if (BTHC0_RAM_BASE < BTHC1_RAM_BASE + BTHC1_RAM_SIZE) && (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTHC1_RAM_BASE)
#error "BTHC0_RAM conflicts with BTHC1_RAM in BTH dedicated RAM"
#endif
#endif

/* Aon mbx internal check */

#if (M55C0_AON_RAM_SIZE > 0)
#define SYS_M55C0_AON_RAM_BEGIN                 M55C0_AON_RAM_BASE
#define SYS_M55C0_AON_RAM_END                   (M55C0_AON_RAM_BASE + M55C0_AON_RAM_SIZE)
#else
#define SYS_M55C0_AON_RAM_BEGIN                 0
#define SYS_M55C0_AON_RAM_END                   0
#endif

#if (M55C1_AON_RAM_SIZE > 0)
#define SYS_M55C1_AON_RAM_BEGIN                 M55C1_AON_RAM_BASE
#define SYS_M55C1_AON_RAM_END                   (M55C1_AON_RAM_BASE + M55C1_AON_RAM_SIZE)
#else
#define SYS_M55C1_AON_RAM_BEGIN                 0
#define SYS_M55C1_AON_RAM_END                   0
#endif

#if (HIFI4C0_AON_RAM_SIZE > 0)
#define SYS_HIFI4C0_AON_RAM_BEGIN               HIFI4C0_AON_RAM_BASE
#define SYS_HIFI4C0_AON_RAM_END                 (HIFI4C0_AON_RAM_BASE + HIFI4C0_AON_RAM_SIZE)
#else
#define SYS_HIFI4C0_AON_RAM_BEGIN               0
#define SYS_HIFI4C0_AON_RAM_END                 0
#endif

#if (SYS_M55C0_AON_RAM_BEGIN < SYS_M55C1_AON_RAM_END) && (SYS_M55C0_AON_RAM_END > SYS_M55C1_AON_RAM_BEGIN)
#error "M55C0_AON_RAM conflicts with M55C1_AON_RAM"
#endif
#if (SYS_M55C0_AON_RAM_BEGIN < SYS_HIFI4C0_AON_RAM_END) && (SYS_M55C0_AON_RAM_END > SYS_HIFI4C0_AON_RAM_BEGIN)
#error "M55C0_AON_RAM conflicts with HIFI4C0_AON_RAM"
#endif

#if (SYS_M55C1_AON_RAM_BEGIN < SYS_HIFI4C0_AON_RAM_END) && (SYS_M55C1_AON_RAM_END > SYS_HIFI4C0_AON_RAM_BEGIN)
#error "M55C1_AON_RAM conflicts with HIFI4C0_AON_RAM"
#endif

#endif /* LINKER_SCRIPT */

/* Chip subtype definitions */

#ifdef CHIP_SUBSYS_BTH

#include CHIP_SPECIFIC_HDR(plat_addr_map_bth)

#elif defined(CHIP_SUBSYS_DSP)

#include CHIP_SPECIFIC_HDR(plat_addr_map_dsp)

#else

#include CHIP_SPECIFIC_HDR(plat_addr_map_sys)

#endif

/* For compatibility */
#define M55_ITCM_BASE                           M55C0_ITCM_BASE
#define M55_ITCM_SIZE                           M55C0_ITCM_SIZE
#define M55_DTCM_BASE                           M55C0_DTCM_BASE
#define M55_DTCM_SIZE                           M55C0_DTCM_SIZE
#define M55_SYS_RAM_BASE                        M55C0_SYS_RAM_BASE
#define M55_SYS_RAM_SIZE                        M55C0_SYS_RAM_SIZE
#define M55_MAILBOX_BASE                        SYS_M55C0_MAILBOX_BASE
#define M55_MAILBOX_SIZE                        SYS_M55C0_MAILBOX_SIZE

#define HIFI4_ITCM_BASE                         HIFI4C0_ITCM_BASE
#define HIFI4_ITCM_SIZE                         HIFI4C0_ITCM_SIZE
#define HIFI4_DTCM_BASE                         HIFI4C0_DTCM_BASE
#define HIFI4_DTCM_SIZE                         HIFI4C0_DTCM_SIZE
#define HIFI4_SYS_RAM_BASE                      HIFI4C0_SYS_RAM_BASE
#define HIFI4_SYS_RAM_SIZE                      HIFI4C0_SYS_RAM_SIZE
#define HIFI4_MAILBOX_BASE                      SYS_HIFI4C0_MAILBOX_BASE
#define HIFI4_MAILBOX_SIZE                      SYS_HIFI4C0_MAILBOX_SIZE

#ifndef BTH_RAM_BASE
#define BTH_RAM_BASE                            BTHC0_RAM_BASE
#endif
#ifndef BTH_RAM_SIZE
#define BTH_RAM_SIZE                            BTHC0_RAM_SIZE
#endif

#define BTH_MAILBOX_BASE                        BTHC0_MAILBOX_BASE
#define BTH_MAILBOX_SIZE                        BTHC0_MAILBOX_SIZE

/* For linker scripts */

#if defined(CHIP_SUBSYS_BTH)
#define VECTOR_SECTION_SIZE                     1024
#else
#define VECTOR_SECTION_SIZE                     1024
#endif
#define REBOOT_PARAM_SECTION_SIZE               64
#define ROM_BUILD_INFO_SECTION_SIZE             40
#define ROM_EXPORT_FN_SECTION_SIZE              128
#if defined(INTERSYS_V2)
#ifdef CHIP_SUBSYS_BTH
#define BT_INTESYS_MEM_OFFSET                   0x00004000
#else
#define BT_INTESYS_MEM_OFFSET                   0x00004020
#endif
#else
#define BT_INTESYS_MEM_OFFSET                   0x00004000
#endif

/* For module features */
#define CODEC_FREQ_CRYSTAL                      CODEC_FREQ_24M
#define CODEC_FREQ_EXTRA_DIV                    2
#define CODEC_PLL_DIV                           16
#ifdef AUD_PLL_DOUBLE
#define CODEC_CMU_DIV                           16
#else
#define CODEC_CMU_DIV                           8
#endif
#define CODEC_PLAYBACK_BIT_DEPTH                24
#define CODEC_HAS_FIR
#define CODEC_ECHO_PATH_VER                     2
#define I2S_MCLK_FROM_CMU
#define GPADC_CTRL_VER                          5
#define GPADC_DYNAMIC_DATA_BITS
#define GPADC_HAS_VSYS_DIV
#define GPADC_HAS_EXT_SLOPE_CAL2
#define GPADC_CUSTOM_CHAN_IRQ_CLEAR
#define GPADC_CUSTOM_CHAN_ENABLE
#define PMU_SE_SLEEP_CTRL
#define SEC_ENG_HAS_HASH
#define DCDC_CLOCK_CONTROL
#define PERIPH_HAS_OSC_X4
#define SPI_HAS_PLL_BYPASS
#define ASYNC_TIMER_V1
#ifndef RAM_SIMU_CMU_REG
#define CMU_FREE_TIMER
#define CMU_FREE_FAST_TIMER
#define CMU_FREE_TIMER64
#endif
/* #define CMU_FAST_TIMER_WITH_LOW_SYS_FREQ */
#define MCU2BTC_MSG_CHAN_CNT                    4
#ifndef AUD_SECTION_STRUCT_VERSION
#define AUD_SECTION_STRUCT_VERSION              4
#endif
#define PAGE_SPY_VER                            2
#define RMT_IPC_API_ENABLE
#define RMT_IPC_SEND_DATA_RELAY
#define CHIP_PWM_VER                            2
/* #define FLASH_CACHE_DOUBLE_LINEFILL */
/* #define PSRAM_CACHE_DOUBLE_LINEFILL */

#define SYS_DUMPPC_TOTAL_NUM                    64
#define SYS_DUMPLR_TOTAL_NUM                    32
#define BTH_DUMPPC_TOTAL_NUM                    64
#define BTH_DUMPLR_TOTAL_NUM                    32
#define BTC_DUMPPC_TOTAL_NUM                    256
#define BTC_DUMPLR_TOTAL_NUM                    0
#define WIFI_DUMPPC_TOTAL_NUM                   256
#define WIFI_DUMPLR_TOTAL_NUM                   0
#ifdef CHIP_SUBSYS_BTH
#define DUMPPC_TOTAL_NUM                        BTH_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        BTH_DUMPLR_TOTAL_NUM
#elif defined(CHIP_SUBSYS_WIFI)
#define DUMPPC_TOTAL_NUM                        WIFI_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        WIFI_DUMPLR_TOTAL_NUM
#else
#define DUMPPC_TOTAL_NUM                        SYS_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        SYS_DUMPLR_TOTAL_NUM
#endif

#define LCDC_HAS_RGBIF
#define LCDC_HAS_QSPI1

#define RSA_RAW_KEY_ENABLE
/* #define RSA_RAW_KEY_IN_ROM */
/* #define VENDOR_KEY_HASH */

#define CHIP_WIFITSF_VER                        2

/* For boot struct version */
#ifndef SECURE_BOOT_VER
#define SECURE_BOOT_VER                         5
#endif

/* For ROM export functions */
#define NO_MEMMOVE
#define NO_EXPORT_QSORT
#define NO_EXPORT_BSEARCH
#define NO_EXPORT_VSSCANF

#ifdef __cplusplus
}
#endif

#endif
