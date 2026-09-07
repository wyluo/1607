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
#ifndef __PLAT_ADDR_MAP_BEST1605_H__
#define __PLAT_ADDR_MAP_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware definitions */

#if defined(NO_TRUSTZONE) || defined(CHIP_SUBSYS_BTH)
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
#define SHR_RAM_TOTAL_SIZE                      (SHR_RAM_BLK_SIZE * 13)

#define AON_RAM_BASE                            0x20A00000

/* For MPC config */
#define M55_ITCM_START                          0x0
#define M55_DTCM_START                          0x20000000

#define M55_ITCM_END                            0x00200000
#define M55_DTCM_END                            0x20200000

#define M55_MIN_ITCM_BASE                       (M55_ITCM_START + 0x00040000)
#define M55_MAX_ITCM_BASE                       (M55_ITCM_END - SHR_RAM_BLK_SIZE)
#define M55_MIN_ITCM_SIZE                       0x00000000
#define M55_MAX_ITCM_SIZE                       0x000C0000

#define M55_MIN_DTCM_BASE                       M55_DTCM_START
#define M55_MAX_DTCM_BASE                       (M55_DTCM_END - SHR_RAM_BLK_SIZE)
#define M55_MIN_DTCM_SIZE                       0x00000000
#define M55_MAX_DTCM_SIZE                       0x00200000

#define HIFI4_ITCM_END                          0x008C0000
#define HIFI4_DTCM_END                          0x20A00000

#define HIFI4_MIN_ITCM_BASE                     0x00800000
#define HIFI4_MAX_ITCM_BASE                     (HIFI4_ITCM_END - SHR_RAM_BLK_SIZE)
#define HIFI4_MIN_ITCM_SIZE                     0x00000000
#define HIFI4_MAX_ITCM_SIZE                     0x000C0000

#define HIFI4_MIN_DTCM_BASE                     0x20800000
#define HIFI4_MAX_DTCM_BASE                     (HIFI4_DTCM_END - SHR_RAM_BLK_SIZE * 2)
#define HIFI4_MIN_DTCM_SIZE                     0x00000000
#define HIFI4_MAX_DTCM_SIZE                     0x00200000

/* SYS RAM0/1 share with M55/HIFI4 I/DTCM */
#define SYS_RAM0_BASE                           0x20200000
#define SYS_RAM0_NC_BASE                        0x00200000
#define SYS_RAM1_BASE                           0x20300000
#define SYS_RAM2_BASE                           0x20400000
#define SYS_RAM3_BASE                           0x20500000

#define SYS_RAM3_SIZE                           0x000A0000
#define SYS_RAM_END                             (SYS_RAM3_BASE + SYS_RAM3_SIZE)

#define SYS_MIN_RAM_BASE                        SYS_RAM0_BASE
#define SYS_MAX_RAM_BASE                        (SYS_RAM_END - SHR_RAM_BLK_SIZE)
#define SYS_MIN_RAM_SIZE                        0x00000000
#define SYS_MAX_RAM_SIZE                        (SYS_RAM_END - SYS_RAM0_BASE)

#define SYS_RAM_C_TO_NC(a)                      ((a) - SYS_RAM0_BASE + SYS_RAM0_NC_BASE)
#define SYS_RAM_NC_TO_C(a)                      ((a) - SYS_RAM0_NC_BASE + SYS_RAM0_BASE)

#define BTH_RAM0_BASE                           0x20600000
#define BTH_RAMX0_BASE                          0x00600000
#define BTH_RAM1_BASE                           0x20640000
#define BTH_RAM2_BASE                           0x20660000
#define BTH_RAM3_BASE                           0x20680000
#define BTH_RAM4_BASE                           0x20700000
#define BTH_RAM5_BASE                           0x20780000

#define BTH_RAM5_SIZE                           0x00080000
#define BTH_RAM_END                             (BTH_RAM5_BASE + BTH_RAM5_SIZE)

#define BTH_MIN_RAM_BASE                        BTH_RAM0_BASE
#define BTH_MAX_RAM_BASE                        BTH_RAM_END /*BTH_RAM0_BASE*/
#define BTH_MIN_RAM_SIZE                        0 /*(BTH_RAM2_BASE - BTH_RAM0_BASE)*/
#define BTH_MAX_RAM_SIZE                        (BTH_RAM_END - BTH_RAM0_BASE)

#define BTC_ROM_RAM_END                         (BTC_MIN_ROM_RAM_BASE + BTC_MAX_ROM_RAM_SIZE)
#define BTC_MIN_ROM_RAM_BASE                    0xC0400000
#define BTC_MAX_ROM_RAM_BASE                    (BTC_ROM_RAM_END - SHR_RAM_BLK_SIZE)
#define BTC_MIN_ROM_RAM_SIZE                    0
#define BTC_MAX_ROM_RAM_SIZE                    (SHR_RAM_BLK_SIZE * 6 + BT_RAM_SIZE)

#define SYS_APSRAM_BASE                         0x88000000
#define SYS_APSRAM_NC_BASE                      0x80000000
#define SYS_APSRAM_END                          0x90000000
#define SYS_APSRAMX_BASE                        0x78000000
#define SYS_APSRAMX_NC_BASE                     0x70000000
#define SYS_APSRAMX_END                         0x80000000

#define SYS_PSRAM_BASE                          0x8C000000
#define SYS_PSRAM_NC_BASE                       0x84000000
#define SYS_PSRAM_END                           0x90000000
#define SYS_PSRAMX_BASE                         0x7C000000
#define SYS_PSRAMX_NC_BASE                      0x74000000
#define SYS_PSRAMX_END                          0x80000000

#define SYS_FLASH_BASE                          0x2C000000
#define SYS_FLASH_NC_BASE                       0x28000000
#define SYS_FLASHX_BASE                         0x0C000000
#define SYS_FLASHX_NC_BASE                      0x08000000

#define BTH_FLASH_BASE                          0x34000000
#define BTH_FLASH_NC_BASE                       0x30000000
#define BTH_FLASHX_BASE                         0x14000000
#define BTH_FLASHX_NC_BASE                      0x10000000

#define SYS_FLASH1_BASE                         0x3C000000
#define SYS_FLASH1_NC_BASE                      0x38000000
#define SYS_FLASH1X_BASE                        0x1C000000
#define SYS_FLASH1X_NC_BASE                     0x18000000

#define BTH_ICACHE_CTRL_BASE                    0x07FFA000
#define BTH_ICACHE_SIZE                         0x00008000
#define BTH_ICACHECP_CTRL_BASE                  0x07FFC000
#define BTH_ICACHECP_SIZE                       0x00008000

#define BTH_AUDMA_BASE                          0x40130000
#define BTH_FLASH_CTRL_BASE                     0x40140000
#define BTH_BTDUMP_BASE                         0x40150000
#define BTH_SENSOR_ENG0_BASE                    0x40160000
#define BTH_SENSOR_ENG1_BASE                    0x40170000
#define BTH_SENSOR_ENG2_BASE                    0x40180000
#define BTH_SENSOR_ENG3_BASE                    0x40190000
#define BTH_CPUDUMP_BASE                        0x401A0000
#define BTH_GPDMA_BASE                          0x401B0000

#define BTH_CMU_BASE                            0x40000000
#define BTH_WDT_BASE                            0x40001000
#define BTH_TIMER0_BASE                         0x40002000
#define BTH_TIMER1_BASE                         0x40003000
#define BTH_TIMER2_BASE                         0x40004000
#define BTH_I2C0_BASE                           0x40005000
#define BTH_I2C1_BASE                           0x40006000
#define BTH_I2C2_BASE                           0x40007000
#define BTH_I2C3_BASE                           0x40008000
#define BTH_ISPI_BASE                           0x40009000
#define BTH_I2C4_BASE                           0x4000A000
#define BTH_UART0_BASE                          0x4000B000
#define BTH_UART1_BASE                          0x4000C000
#define BTH_UART2_BASE                          0x4000D000
#define BTH_BTPCM_BASE                          0x4000E000
#define BTH_I2S0_BASE                           0x4000F000
#define BTH_I2S1_BASE                           0x40010000
#define BTH_SPI_BASE                            0x40011000
#define BTH_SPILCD_BASE                         0x40020000
#define BTH_SPIDPD_BASE                         0x40030000
#define BTH_TIMER3_BASE                         0x40040000

#ifdef ARM_CMSE
#define AON_CMU_BASE                            0x44080000
#else
#define AON_CMU_BASE                            0x40080000
#endif
#define AON_GPIO_BASE                           0x40081000
#define AON_WDT_BASE                            0x40082000
#define AON_TIMER0_BASE                         0x40083000
#define AON_PWM_BASE                            0x40084000
#ifdef ARM_CMSE
#define AON_PSC_BASE                            0x44085000
#else
#define AON_PSC_BASE                            0x40085000
#endif
#define AON_IOMUX_BASE                          0x40086000
#define I2C_SLAVE_BASE                          0x40087000
#ifdef ARM_CMSE
#define AON_SEC_CTRL_BASE                       0x44088000
#else
#define AON_SEC_CTRL_BASE                       0x40088000
#endif
#define AON_GPIO1_BASE                          0x40089000
#define AON_GPIO2_BASE                          0x4008A000
#define AON_TIMER1_BASE                         0x4008B000
#define AON_TIMER2_BASE                         0x4008C000
#define AON_PMU_BASE                            0x4008D000

#define XDMA_BASE                               0x50400000
#define AXI_GPV_BASE                            0x50500000

#define CODEC_VAD_BASE                          0x40120000
#define CODEC_BASE                              0x40300000

#define SYS_USB_BASE                            0x50100000
#define SYS_SDMMC0_BASE                         0x50150000
#define SYS_SEDMA_BASE                          0x54160000
#define SYS_SDMMC1_BASE                         0x50170000
#define SYS_SDIO_DEVICE_BASE                    0x50180000
#ifdef ARM_CMSE
#define SYS_FLASH_CTRL_BASE                     0x54190000
#else
#define SYS_FLASH_CTRL_BASE                     0x50190000
#endif
#define SYS_AUDMA_BASE                          0x501A0000
#define SYS_GPDMA_BASE                          0x501B0000
#define SYS_LCDC_BASE                           0x501C0000
#define SYS_IMGDMA_BASE                         0x501D0000
#define SYS_GPU_L2CC_BASE                       0x501D8000
#define SYS_GPU_BASE                            0x501E0000
#define SYS_DSI_BASE                            0x501F0000

#define SYS_MMU_PSRAM0                          0x50200000
#define SYS_I3C_BASE                            0x50210000
#ifdef ARM_CMSE
#define SYS_PSRAM0_CTRL_BASE                    0x54220000
#else
#define SYS_PSRAM0_CTRL_BASE                    0x50220000
#endif
#define SYS_CAMERA_SENSOR_BASE                  0x50230000
#define SYS_JPEG0_BASE                          0x50240000
#define SYS_JPEG1_BASE                          0x50250000
#define SYS_CPUDUMP_BASE                        0x50260000
#define SYS_U55_BASE                            0x50270000
#define SYS_APSRAM_CTRL_BASE                    0x50280000
#define SYS_APSRAM_MC_BASE                      0x50290000
#define SYS_APSRAM_SCAN_BASE                    0x502A0000
#define SYS_APSRAM_MMU_BASE                     0x502B0000
#define SYS_NAND_CTRL_BASE                      0x50300000

#define CMU_BASE                                SYS_CMU_BASE
#define SYS_CMU_BASE                            0x50000000
#define SYS_WDT_BASE                            0x50001000
#define SYS_TIMER0_BASE                         0x50002000
#define SYS_TIMER1_BASE                         0x50003000
#define SYS_TIMER2_BASE                         0x50004000
#define SYS_TIMER3_BASE                         0x50005000
#define SYS_I2C0_BASE                           0x50006000
#define SYS_I2C1_BASE                           0x50007000
#define SYS_SPI_BASE                            0x50008000
#define SYS_SPILCD_BASE                         0x50009000
#define SYS_ISPI_BASE                           0x5000A000
#define SYS_UART0_BASE                          0x5000B000
#define SYS_UART1_BASE                          0x5000C000
#define SYS_TRNG_BASE                           0x5000D000
#define SYS_I2S0_BASE                           0x5000E000
#define SYS_I2S1_BASE                           0x5000F000
#define SYS_SPDIF0_BASE                         0x50010000
#define SYS_SPI2_BASE                           0x50011000
#define SYS_SPI3_BASE                           0x50020000
#define SYS_SEC_ENG_BASE                        0x54030000
#define SYS_TZC_BASE                            0x50040000
#define SYS_BTPCM_BASE                          0x50064000
#define SYS_IRQ_CTRL_BASE                       0x50068000
#define SYS_PWM_BASE                            0x5006C000
#define SYS_TCNT_BASE                           0x50070000

#define SYS_SEC_CTRL_BASE                       0x54040000
#define PPC_SPY_BTH_X2H_BASE                    0x54042000
#define PPC_SPY_BTC_X2H_BASE                    0x54044000
#define PPC_SPY_DSP_S_BASE                      0x54046000
#define SPY_M55_S_BASE                          0x54048000
#define PPC_SPY_CODEC_BASE                      0x5404A000
#define PPC_SPY_DMA_S_BASE                      0x5404C000
#define MPC_PSRAM1_S0_BASE                      0x5404E000
#define SPY_PSRAM1_S0_BASE                      0x5404F000
#define MPC_FLASH_BASE                          0x54050000
#define SPY_FLASH_BASE                          0x54051000
#define MPC_PSRAM_S0_BASE                       0x54052000
#define SPY_PSRAM_S0_BASE                       0x54053000
#define MPC_SRAM0_BASE                          0x54054000
#define SPY_SRAM0_BASE                          0x54055000
#define MPC_SRAM1_BASE                          0x54056000
#define SPY_SRAM1_BASE                          0x54057000
#define MPC_SRAM2_BASE                          0x54058000
#define SPY_SRAM2_BASE                          0x54059000
#define MPC_SRAM3_BASE                          0x5405A000
#define SPY_SRAM3_BASE                          0x5405B000
#define MPC_PSRAM_S1_BASE                       0x5405C000
#define SPY_PSRAM_S1_BASE                       0x5405D000
#define MPC_PSRAM1_S1_BASE                      0x5405E000
#define SPY_PSRAM1_S1_BASE                      0x5405F000

#ifndef BT_SUBSYS_BASE
#define BT_SUBSYS_BASE                          0xA0000000
#endif
#define BT_RAM_BASE                             0xC0000000
#define BT_RAM_SIZE                             0x00018000
#define BT_EXCH_MEM_BASE                        0xD0200000
#define BT_EXCH_MEM_SIZE                        0x00020000
#define BT_EXCH_MEM_EXT2_BASE                   0xD0240000
#define BT_EXCH_MEM_EXT2_SIZE                   0x00018000
#define SLE_EXCH_MEM_BASE                       0xD0290000
#define SLE_EXCH_MEM_SIZE                       0x00006000
#define ANT_EXCH_MEM_BASE                       0xD0270000
#define ANT_EXCH_MEM_SIZE                       0x00002000
#define BT_UART_BASE                            0xD0300000
#define BT_CMU_BASE                             0xD0330000
#define BTC_CPUDUMP_BASE                        0xD0500000

/* RAM config */

#include CHIP_SPECIFIC_HDR(plat_ram_cfg)

/* Mailbox config */

#if (defined(ARM_CMSE) || defined(ARM_CMNS)) && defined(__NuttX__)
#define SYS_M55C0_NUTTX_TEE_MBX_SIZE            0x3000
#else
#define SYS_M55C0_NUTTX_TEE_MBX_SIZE            0
#endif
#if defined(ARM_CMSE) || defined(ARM_CMNS)
#define SYS_M55C0_TEE_MBX_SIZE                  0x20
#else
#define SYS_M55C0_TEE_MBX_SIZE                  0
#endif
#define SYS_M55C0_MAILBOX_SIZE                  0x20
#define SYS_M55C0_ALL_MAILBOX_SIZE              (SYS_M55C0_NUTTX_TEE_MBX_SIZE + SYS_M55C0_TEE_MBX_SIZE + SYS_M55C0_MAILBOX_SIZE)
#ifdef M55C0_MAIN_RAM_USE_SYS_RAM
#define M55_MAILBOX_BASE                        (M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE - M55_MAILBOX_SIZE)
#else
#define M55_MAILBOX_BASE                        (M55_DTCM_BASE + M55_DTCM_SIZE - M55_MAILBOX_SIZE)
#endif
#define M55_MAILBOX_SIZE                        SYS_M55C0_MAILBOX_SIZE
#define SYS_M55C0_TEE_MBX_BASE                  (M55_MAILBOX_BASE - SYS_M55C0_TEE_MBX_SIZE)
#define SYS_M55C0_NUTTX_TEE_MBX_BASE            (SYS_M55C0_TEE_MBX_BASE - SYS_M55C0_NUTTX_TEE_MBX_SIZE)
#define SYS_M55C0_ALL_MAILBOX_BASE              SYS_M55C0_NUTTX_TEE_MBX_BASE

#define HIFI4_MAILBOX_SIZE                      0x20
#define HIFI4_MAILBOX_BASE                      (HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE - HIFI4_MAILBOX_SIZE)

#define BTHC0_MAILBOX_SIZE                      0x20
#define BTHC0_MAILBOX_BASE                      (BTHC0_RAM_BASE + BTHC0_RAM_SIZE - BTHC0_MAILBOX_SIZE)

#define BTHC1_MAILBOX_SIZE                      0x60
#define BTHC1_MAILBOX_BASE                      (BTHC1_RAM_BASE + BTHC1_RAM_SIZE - BTHC1_MAILBOX_SIZE)

#define BTH_MAILBOX_BASE                        BTHC0_MAILBOX_BASE
#define BTH_MAILBOX_SIZE                        BTHC0_MAILBOX_SIZE

#ifndef BTH_RAM_BASE
#define BTH_RAM_BASE                            BTHC0_RAM_BASE
#endif
#ifndef BTH_RAM_SIZE
#define BTH_RAM_SIZE                            BTHC0_RAM_SIZE
#endif

#ifdef LINKER_SCRIPT

/* RAM config checks (only check in lds file, the first compiled file during build) */

/* Self definition check */

#if (M55_ITCM_BASE < M55_MIN_ITCM_BASE) || (M55_ITCM_BASE > M55_MAX_ITCM_BASE)
#error "Bad M55_ITCM_BASE 1"
#endif
#if (M55_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_ITCM_BASE 2"
#endif
#if (M55_ITCM_BASE + M55_ITCM_SIZE > M55_ITCM_END)
#error "Bad M55_ITCM_SIZE 3"
#endif
#if (M55_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_ITCM_SIZE 4"
#endif

#if (M55_DTCM_BASE < M55_MIN_DTCM_BASE) || (M55_DTCM_BASE > M55_MAX_DTCM_BASE)
#error "Bad M55_DTCM_BASE 1"
#endif
#if (M55_DTCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_DTCM_BASE 2"
#endif
#if (M55_DTCM_BASE + M55_DTCM_SIZE > M55_DTCM_END)
#error "Bad M55_DTCM_SIZE 3"
#endif
#if (M55_DTCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_DTCM_SIZE 4"
#endif

#if (HIFI4_ITCM_BASE < HIFI4_MIN_ITCM_BASE) || (HIFI4_ITCM_BASE > HIFI4_MAX_ITCM_BASE)
#error "Bad HIFI4_ITCM_BASE 1"
#endif
#if (HIFI4_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_ITCM_BASE 2"
#endif
#if (HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE > HIFI4_ITCM_END)
#error "Bad HIFI4_ITCM_SIZE 3"
#endif
#if (HIFI4_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_ITCM_SIZE 4"
#endif

#if (HIFI4_DTCM_BASE < HIFI4_MIN_DTCM_BASE) || (HIFI4_DTCM_BASE > HIFI4_MAX_DTCM_BASE)
#error "Bad HIFI4_DTCM_BASE 1"
#endif
#if (HIFI4_DTCM_BASE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad HIFI4_DTCM_BASE 2"
#endif
#if (HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE > HIFI4_DTCM_END)
#error "Bad HIFI4_DTCM_SIZE 3"
#endif
#if (HIFI4_DTCM_SIZE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad HIFI4_DTCM_SIZE 4"
#endif

#if (M55_SYS_RAM_BASE < SYS_MIN_RAM_BASE) || (M55_SYS_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad M55_SYS_RAM_BASE 1"
#endif
#if (M55_SYS_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_SYS_RAM_BASE 2"
#endif
#if (M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE > SYS_RAM_END)
#error "Bad M55_SYS_RAM_SIZE 3"
#endif
#if (M55_SYS_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_SYS_RAM_SIZE 4"
#endif

#if (HIFI4_SYS_RAM_BASE < SYS_MIN_RAM_BASE) || (HIFI4_SYS_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad HIFI4_SYS_RAM_BASE 1"
#endif
#if (HIFI4_SYS_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_SYS_RAM_BASE 2"
#endif
#if (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE > SYS_RAM_END)
#error "Bad HIFI4_SYS_RAM_SIZE 3"
#endif
#if (HIFI4_SYS_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_SYS_RAM_SIZE 4"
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

#ifdef CORE_SLEEP_POWER_DOWN

#if defined(M55_ITCMRET_SIZE) && (M55_ITCMRET_SIZE > 0)
#if (M55_ITCMRET_BASE < M55_ITCM_BASE) || (M55_ITCMRET_BASE >= M55_ITCM_BASE + M55_ITCM_SIZE)
#error "Bad M55_ITCMRET_BASE 1"
#endif
#if (M55_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_ITCMRET_BASE 2"
#endif
#if (M55_ITCMRET_BASE + M55_ITCMRET_SIZE > M55_ITCM_BASE + M55_ITCM_SIZE)
#error "Bad M55_ITCMRET_SIZE 3"
#endif
#if (M55_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_ITCMRET_SIZE 4"
#endif
#endif

#if defined(M55_DTCMRET_SIZE) && (M55_DTCMRET_SIZE > 0)
#if (M55_DTCMRET_BASE < M55_DTCM_BASE) || (M55_DTCMRET_BASE >= M55_DTCM_BASE + M55_DTCM_SIZE)
#error "Bad M55_DTCMRET_BASE 1"
#endif
#if (M55_DTCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_DTCMRET_BASE 2"
#endif
#if (M55_DTCMRET_BASE + M55_DTCMRET_SIZE > M55_DTCM_BASE + M55_DTCM_SIZE)
#error "Bad M55_DTCMRET_SIZE 3"
#endif
#if (M55_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_DTCMRET_SIZE 4"
#endif
#endif

#if defined(M55_SYS_RAMRET_SIZE) && (M55_SYS_RAMRET_SIZE > 0)
#if (M55_SYS_RAMRET_BASE < M55_SYS_RAM_BASE) || (M55_SYS_RAMRET_BASE >= M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE)
#error "Bad M55_SYS_RAMRET_BASE 1"
#endif
#if (M55_SYS_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_SYS_RAMRET_BASE 2"
#endif
#if (M55_SYS_RAMRET_BASE + M55_SYS_RAMRET_SIZE > M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE)
#error "Bad M55_SYS_RAMRET_SIZE 3"
#endif
#if (M55_SYS_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad M55_SYS_RAMRET_SIZE 4"
#endif
#endif

#if defined(HIFI4_ITCMRET_SIZE) && (HIFI4_ITCMRET_SIZE > 0)
#if (HIFI4_ITCMRET_BASE < HIFI4_ITCM_BASE) || (HIFI4_ITCMRET_BASE >= HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE)
#error "Bad HIFI4_ITCMRET_BASE 1"
#endif
#if (HIFI4_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_ITCMRET_BASE 2"
#endif
#if (HIFI4_ITCMRET_BASE + HIFI4_ITCMRET_SIZE > HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE)
#error "Bad HIFI4_ITCMRET_SIZE 3"
#endif
#if (HIFI4_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_ITCMRET_SIZE 4"
#endif
#endif

#if defined(HIFI4_DTCMRET_SIZE) && (HIFI4_DTCMRET_SIZE > 0)
#if (HIFI4_DTCMRET_BASE < HIFI4_DTCM_BASE) || (HIFI4_DTCMRET_BASE >= HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE)
#error "Bad HIFI4_DTCMRET_BASE 1"
#endif
#if (HIFI4_DTCMRET_BASE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad HIFI4_DTCMRET_BASE 2"
#endif
#if (HIFI4_DTCMRET_BASE + HIFI4_DTCMRET_SIZE > HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE)
#error "Bad HIFI4_DTCMRET_SIZE 3"
#endif
#if (HIFI4_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE * 2 - 1))
#error "Bad HIFI4_DTCMRET_SIZE 4"
#endif
#endif

#if defined(HIFI4_SYS_RAMRET_SIZE) && (HIFI4_SYS_RAMRET_SIZE > 0)
#if (HIFI4_SYS_RAMRET_BASE < HIFI4_SYS_RAM_BASE) || (HIFI4_SYS_RAMRET_BASE >= HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE)
#error "Bad HIFI4_SYS_RAMRET_BASE 1"
#endif
#if (HIFI4_SYS_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_SYS_RAMRET_BASE 2"
#endif
#if (HIFI4_SYS_RAMRET_BASE + HIFI4_SYS_RAMRET_SIZE > HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE)
#error "Bad HIFI4_SYS_RAMRET_SIZE 3"
#endif
#if (HIFI4_SYS_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad HIFI4_SYS_RAMRET_SIZE 4"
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

#if (M55_ITCM_SIZE > 0)
#define M55_ITCM_OFFSET_BEGIN             (M55_ITCM_BASE - M55_MIN_ITCM_BASE)
#define M55_ITCM_OFFSET_END               (M55_ITCM_BASE + M55_ITCM_SIZE - M55_MIN_ITCM_BASE)
#else
#define M55_ITCM_OFFSET_BEGIN             0
#define M55_ITCM_OFFSET_END               0
#endif

#if (M55_DTCM_SIZE > 0)
#define M55_DTCM_OFFSET_BEGIN             (M55_DTCM_END - M55_DTCM_BASE - M55_DTCM_SIZE)
#define M55_DTCM_OFFSET_END               (M55_DTCM_END - M55_DTCM_BASE)
#else
#define M55_DTCM_OFFSET_BEGIN             0
#define M55_DTCM_OFFSET_END               0
#endif

#if (M55_SYS_RAM_SIZE > 0)
#define M55_SYS_RAM_OFFSET_BEGIN          (M55_SYS_RAM_BASE - SYS_MIN_RAM_BASE)
#define M55_SYS_RAM_OFFSET_END            (M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define M55_SYS_RAM_OFFSET_BEGIN          0
#define M55_SYS_RAM_OFFSET_END            0
#endif

#if (HIFI4_ITCM_SIZE > 0)
#define HIFI4_ITCM_OFFSET_BEGIN           (HIFI4_ITCM_BASE - HIFI4_MIN_ITCM_BASE)
#define HIFI4_ITCM_OFFSET_END             (HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE - HIFI4_MIN_ITCM_BASE)
#else
#define HIFI4_ITCM_OFFSET_BEGIN           0
#define HIFI4_ITCM_OFFSET_END             0
#endif

#if (HIFI4_DTCM_SIZE > 0)
#define HIFI4_DTCM_OFFSET_BEGIN           (HIFI4_DTCM_END - HIFI4_DTCM_BASE - HIFI4_DTCM_SIZE)
#define HIFI4_DTCM_OFFSET_END             (HIFI4_DTCM_END - HIFI4_DTCM_BASE)
#else
#define HIFI4_DTCM_OFFSET_BEGIN           0
#define HIFI4_DTCM_OFFSET_END             0
#endif

#if (HIFI4_SYS_RAM_SIZE > 0)
#define HIFI4_SYS_RAM_OFFSET_BEGIN        (HIFI4_SYS_RAM_BASE - SYS_MIN_RAM_BASE)
#define HIFI4_SYS_RAM_OFFSET_END          (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define HIFI4_SYS_RAM_OFFSET_BEGIN        0
#define HIFI4_SYS_RAM_OFFSET_END          0
#endif

#if (M55_ITCM_OFFSET_BEGIN < M55_DTCM_OFFSET_END) && (M55_ITCM_OFFSET_END > M55_DTCM_OFFSET_BEGIN)
#error "M55_ITCM conflicts with M55_DTCM"
#endif
#if (M55_ITCM_OFFSET_BEGIN < M55_SYS_RAM_OFFSET_END) && (M55_ITCM_OFFSET_END > M55_SYS_RAM_OFFSET_BEGIN)
#error "M55_ITCM conflicts with M55_SYS_RAM"
#endif
#if (M55_ITCM_OFFSET_BEGIN < HIFI4_ITCM_OFFSET_END) && (M55_ITCM_OFFSET_END > HIFI4_ITCM_OFFSET_BEGIN)
#error "M55_ITCM conflicts with HIFI4_ITCM"
#endif
#if (M55_ITCM_OFFSET_BEGIN < HIFI4_DTCM_OFFSET_END) && (M55_ITCM_OFFSET_END > HIFI4_DTCM_OFFSET_BEGIN)
#error "M55_ITCM conflicts with HIFI4_DTCM"
#endif
#if (M55_ITCM_OFFSET_BEGIN < HIFI4_SYS_RAM_OFFSET_END) && (M55_ITCM_OFFSET_END > HIFI4_SYS_RAM_OFFSET_BEGIN)
#error "M55_ITCM conflicts with HIFI4_SYS_RAM"
#endif

#if (M55_DTCM_OFFSET_BEGIN < M55_SYS_RAM_OFFSET_END) && (M55_DTCM_OFFSET_END > M55_SYS_RAM_OFFSET_BEGIN)
#error "M55_DTCM conflicts with M55_SYS_RAM"
#endif
#if (M55_DTCM_OFFSET_BEGIN < HIFI4_ITCM_OFFSET_END) && (M55_DTCM_OFFSET_END > HIFI4_ITCM_OFFSET_BEGIN)
#error "M55_DTCM conflicts with HIFI4_ITCM"
#endif
#if (M55_DTCM_OFFSET_BEGIN < HIFI4_DTCM_OFFSET_END) && (M55_DTCM_OFFSET_END > HIFI4_DTCM_OFFSET_BEGIN)
#error "M55_DTCM conflicts with HIFI4_DTCM"
#endif
#if (M55_DTCM_OFFSET_BEGIN < HIFI4_SYS_RAM_OFFSET_END) && (M55_DTCM_OFFSET_END > HIFI4_SYS_RAM_OFFSET_BEGIN)
#error "M55_DTCM conflicts with HIFI4_SYS_RAM"
#endif

#if (M55_SYS_RAM_OFFSET_BEGIN < HIFI4_ITCM_OFFSET_END) && (M55_SYS_RAM_OFFSET_END > HIFI4_ITCM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with HIFI4_ITCM"
#endif
#if (M55_SYS_RAM_OFFSET_BEGIN < HIFI4_DTCM_OFFSET_END) && (M55_SYS_RAM_OFFSET_END > HIFI4_DTCM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with HIFI4_DTCM"
#endif
#if (M55_SYS_RAM_OFFSET_BEGIN < HIFI4_SYS_RAM_OFFSET_END) && (M55_SYS_RAM_OFFSET_END > HIFI4_SYS_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with HIFI4_SYS_RAM"
#endif

#if (HIFI4_ITCM_OFFSET_BEGIN < HIFI4_DTCM_OFFSET_END) && (HIFI4_ITCM_OFFSET_END > HIFI4_DTCM_OFFSET_BEGIN)
#error "HIFI4_ITCM conflicts with HIFI4_DTCM"
#endif
#if (HIFI4_ITCM_OFFSET_BEGIN < HIFI4_SYS_RAM_OFFSET_END) && (HIFI4_ITCM_OFFSET_END > HIFI4_SYS_RAM_OFFSET_BEGIN)
#error "HIFI4_ITCM conflicts with HIFI4_SYS_RAM"
#endif

#if (HIFI4_DTCM_OFFSET_BEGIN < HIFI4_SYS_RAM_OFFSET_END) && (HIFI4_DTCM_OFFSET_END > HIFI4_SYS_RAM_OFFSET_BEGIN)
#error "HIFI4_DTCM conflicts with HIFI4_SYS_RAM"
#endif

/* Cross shared ram check */

#if (M55_SYS_RAM_SIZE > 0) && (M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE > SYS_RAM2_BASE)
#if (M55_SYS_RAM_BASE <= SYS_RAM2_BASE)
#define M55_SHR_RAM_OFFSET_BEGIN          0
#else
#define M55_SHR_RAM_OFFSET_BEGIN          (M55_SYS_RAM_BASE - SYS_RAM2_BASE)
#endif
#define M55_SHR_RAM_OFFSET_END            (M55_SYS_RAM_BASE + M55_SYS_RAM_SIZE - SYS_RAM2_BASE)
#else
#define M55_SHR_RAM_OFFSET_BEGIN          0
#define M55_SHR_RAM_OFFSET_END            0
#endif

#if (HIFI4_SYS_RAM_SIZE > 0) && (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE > SYS_RAM2_BASE)
#if (HIFI4_SYS_RAM_BASE <= SYS_RAM2_BASE)
#define HIFI4_SHR_RAM_OFFSET_BEGIN        0
#else
#define HIFI4_SHR_RAM_OFFSET_BEGIN        (HIFI4_SYS_RAM_BASE - SYS_RAM2_BASE)
#endif
#define HIFI4_SHR_RAM_OFFSET_END          (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE - SYS_RAM2_BASE)
#else
#define HIFI4_SHR_RAM_OFFSET_BEGIN        0
#define HIFI4_SHR_RAM_OFFSET_END          0
#endif

#if (BTHC0_RAM_SIZE > 0) && (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTH_RAM2_BASE)
#define BTHC0_SHR_RAM_OFFSET_BEGIN              (BTH_RAM_END - BTHC0_RAM_BASE - BTHC0_RAM_SIZE)
#if (BTHC0_RAM_BASE <= BTH_RAM2_BASE)
#define BTHC0_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTH_RAM2_BASE)
#else
#define BTHC0_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTHC0_RAM_BASE)
#endif
#else
#define BTHC0_SHR_RAM_OFFSET_BEGIN              0
#define BTHC0_SHR_RAM_OFFSET_END                0
#endif

#if (BTHC1_RAM_SIZE > 0) && (BTHC1_RAM_BASE + BTHC1_RAM_SIZE > BTH_RAM2_BASE)
#define BTHC1_SHR_RAM_OFFSET_BEGIN              (BTH_RAM_END - BTHC1_RAM_BASE - BTHC1_RAM_SIZE)
#if (BTHC1_RAM_BASE <= BTH_RAM2_BASE)
#define BTHC1_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTH_RAM2_BASE)
#else
#define BTHC1_SHR_RAM_OFFSET_END                (BTH_RAM_END - BTHC1_RAM_BASE)
#endif
#else
#define BTHC1_SHR_RAM_OFFSET_BEGIN              0
#define BTHC1_SHR_RAM_OFFSET_END                0
#endif

#if (BTC_ROM_RAM_SIZE > 0)
#define BTC_SHR_RAM_OFFSET_BEGIN                (BTC_ROM_RAM_BASE - BTC_MIN_ROM_RAM_BASE + SHR_RAM_BLK_SIZE)
#define BTC_SHR_RAM_OFFSET_END                  (BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE - BTC_MIN_ROM_RAM_BASE + SHR_RAM_BLK_SIZE)
#else
#define BTC_SHR_RAM_OFFSET_BEGIN                0
#define BTC_SHR_RAM_OFFSET_END                  0
#endif

#if (AON_RAM_SIZE > 0)
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  SHR_RAM_BLK_SIZE
#else
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  0
#endif

#if (M55_SHR_RAM_OFFSET_BEGIN < HIFI4_SHR_RAM_OFFSET_END) && (M55_SHR_RAM_OFFSET_END > HIFI4_SHR_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with HIFI4_SYS_RAM"
#endif
#if (M55_SHR_RAM_OFFSET_BEGIN < BTHC0_SHR_RAM_OFFSET_END) && (M55_SHR_RAM_OFFSET_END > BTHC0_SHR_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with BTHC0_RAM"
#endif
#if (M55_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (M55_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with BTHC1_RAM"
#endif
#if (M55_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (M55_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with BTC_ROM_RAM"
#endif
#if (M55_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (M55_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "M55_SYS_RAM conflicts with AON_RAM"
#endif

#if (HIFI4_SHR_RAM_OFFSET_BEGIN < BTHC0_SHR_RAM_OFFSET_END) && (HIFI4_SHR_RAM_OFFSET_END > BTHC0_SHR_RAM_OFFSET_BEGIN)
#error "HIFI4_SYS_RAM conflicts with BTHC0_RAM"
#endif
#if (HIFI4_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (HIFI4_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "HIFI4_SYS_RAM conflicts with BTHC1_RAM"
#endif
#if (HIFI4_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (HIFI4_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "HIFI4_SYS_RAM conflicts with BTC_ROM_RAM"
#endif
#if (HIFI4_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (HIFI4_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "HIFI4_SYS_RAM conflicts with AON_RAM"
#endif

#if (BTHC0_SHR_RAM_OFFSET_BEGIN < BTHC1_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > BTHC1_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with BTHC1_RAM"
#endif
#if (BTHC0_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with BTC_ROM_RAM"
#endif
#if (BTHC0_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTHC0_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTHC0_RAM conflicts with AON_RAM"
#endif

#if (BTHC1_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (BTHC1_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "BTHC1_RAM conflicts with BTC_ROM_RAM"
#endif
#if (BTHC1_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTHC1_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTHC1_RAM conflicts with AON_RAM"
#endif

#if (BTC_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTC_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with AON_RAM"
#endif

/* Bth ram check */

#if (BTHC0_RAM_SIZE > 0) && (BTHC1_RAM_SIZE > 0)
#if (BTHC0_RAM_BASE < BTHC1_RAM_BASE + BTHC1_RAM_SIZE) && (BTHC0_RAM_BASE + BTHC0_RAM_SIZE > BTHC1_RAM_BASE)
#error "BTHC0_RAM conflicts with BTHC1_RAM in BTH dedicated RAM"
#endif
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

/* For linker scripts */

#if defined(CHIP_SUBSYS_BTH)
#define VECTOR_SECTION_SIZE                     460
#else
#define VECTOR_SECTION_SIZE                     440
#endif
#define REBOOT_PARAM_SECTION_SIZE               64
#define ROM_BUILD_INFO_SECTION_SIZE             40
#define ROM_EXPORT_FN_SECTION_SIZE              128
#ifdef CHIP_SUBSYS_BTH
#define BT_INTESYS_MEM_OFFSET                   0x00004000
#else
#define BT_INTESYS_MEM_OFFSET                   0x00004020
#endif
#define MCU2BTC_MSG_CHAN_CNT                    4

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
#define GPADC_CTRL_VER                          5
#define GPADC_DYNAMIC_DATA_BITS
#define GPADC_HAS_EXT_SLOPE_CAL
#define GPADC_CUSTOM_CHAN_IRQ_CLEAR
#define GPADC_CUSTOM_CHAN_ENABLE
#define GPADC_SAR_INPUT_BUF_CTRL
#define GPIO_HAS_BOTH_EDGE_IRQ
#define SEC_ENG_HAS_HASH
#define SEC_ENG_HAS_ZMODP
#define SEC_ENG_HAS_ECP
#define DCDC_CLOCK_CONTROL
#define CMU_FREE_TIMER
#define CMU_FREE_TIMER64
#ifndef ARM_CMSE
#define DMA_TRIG_TIMER
#endif
#define ASYNC_TIMER_V1
/* #define CMU_FAST_TIMER_WITH_LOW_SYS_FREQ */
#ifndef AUD_SECTION_STRUCT_VERSION
#define AUD_SECTION_STRUCT_VERSION              4
#endif
#define PAGE_SPY_VER                            2
#define RSA_RAW_KEY_ENABLE
#define RMT_IPC_API_ENABLE
#define SYS_DUMPPC_TOTAL_NUM                    64
#define SYS_DUMPLR_TOTAL_NUM                    32
#define BTH_DUMPPC_TOTAL_NUM                    64
#define BTH_DUMPLR_TOTAL_NUM                    32
#ifdef CHIP_SUBSYS_BTH
#define DUMPPC_TOTAL_NUM                        BTH_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        BTH_DUMPLR_TOTAL_NUM
#else
#define DUMPPC_TOTAL_NUM                        SYS_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        SYS_DUMPLR_TOTAL_NUM
#endif
#define RMT_IPC_SESSION_CALLBACK
#define RMT_IPC_SEND_CALLBACK

/* workaround for dec/tiled/tvg layer video mode issue */
#define LCDC_TVG_WORKAROUND

#define CODEC_VAD_VER                           1

/* #define FLASH_CACHE_DOUBLE_LINEFILL */
/* #define PSRAM_CACHE_DOUBLE_LINEFILL */

/* #define CODEC_DAC_VOL_FLOAT */
/* #define CODEC_ADC_VOL_FLOAT */

/* For boot struct version */
#ifndef SECURE_BOOT_VER
#define SECURE_BOOT_VER                         5
#endif

/* For ROM export functions */
#define NO_MEMMOVE
#define NO_EXPORT_QSORT
#define NO_EXPORT_BSEARCH
#define NO_EXPORT_VSSCANF

#define APSRAM_CTRL_BASE                        SYS_APSRAM_CTRL_BASE
#define APSRAM_MC_BASE                          SYS_APSRAM_MC_BASE
#define APSRAM_SCAN_BASE                        SYS_APSRAM_SCAN_BASE

#ifdef __cplusplus
}
#endif

#endif
