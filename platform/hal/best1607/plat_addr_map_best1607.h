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
#ifndef __PLAT_ADDR_MAP_BEST1607_H__
#define __PLAT_ADDR_MAP_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware definitions */

#if defined(NO_TRUSTZONE)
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
#define SHR_RAM_TOTAL_SIZE                      (SHR_RAM_BLK_SIZE * 5)

#define AON_RAM_BASE                            0x23C00000
#define AON_RAM_SIZE                            (SHR_RAM_BLK_SIZE * 1)

/* M55 TCM CORE VIEW */
/* For MPC config */
#define M55_ITCM_START                          0x0
#define REAL_M55_DTCM_START                     0x20000000
#define M55_DTCM_START                          REAL_M55_DTCM_START

#define M55_ITCM_END                            0x00380000
#define M55C0_DTCM_END                          0x20280000
#define M55C1_DTCM_END                          0x20280000
#define M55C2_DTCM_END                          0x20280000

#define M55C0_MIN_ITCM_BASE                     (M55_ITCM_START + 0x00100000)
#define M55C0_MAX_ITCM_BASE                     (M55_ITCM_END - SHR_RAM_BLK_SIZE)
#define M55C0_MIN_ITCM_SIZE                     0x00000000
#define M55C0_MAX_ITCM_SIZE                     (M55_ITCM_END - M55C0_MIN_ITCM_BASE)

#define M55C0_MIN_DTCM_BASE                     M55_DTCM_START
#define M55C0_MAX_DTCM_BASE                     (M55C0_DTCM_END - SHR_RAM_BLK_SIZE)
#define M55C0_MIN_DTCM_SIZE                     0x00000000
#define M55C0_MAX_DTCM_SIZE                     (M55C0_DTCM_END - M55C0_MIN_DTCM_BASE)

#define M55C1_MIN_ITCM_BASE                     (M55_ITCM_START + 0x00100000)
#define M55C1_MAX_ITCM_BASE                     (M55_ITCM_END - SHR_RAM_BLK_SIZE)
#define M55C1_MIN_ITCM_SIZE                     0x00000000
#define M55C1_MAX_ITCM_SIZE                     (M55_ITCM_END - M55C1_MIN_ITCM_BASE)

#define M55C1_MIN_DTCM_BASE                     M55_DTCM_START
#define M55C1_MAX_DTCM_BASE                     (M55C1_DTCM_END - SHR_RAM_BLK_SIZE)
#define M55C1_MIN_DTCM_SIZE                     0x00000000
#define M55C1_MAX_DTCM_SIZE                     (M55C1_DTCM_END - M55C1_MIN_DTCM_BASE)

#define M55C2_MIN_ITCM_BASE                     (M55_ITCM_START + 0x00100000)
#define M55C2_MAX_ITCM_BASE                     (M55_ITCM_END - SHR_RAM_BLK_SIZE)
#define M55C2_MIN_ITCM_SIZE                     0x00000000
#define M55C2_MAX_ITCM_SIZE                     (M55_ITCM_END - M55C2_MIN_ITCM_BASE)

#define M55C2_MIN_DTCM_BASE                     M55_DTCM_START
#define M55C2_MAX_DTCM_BASE                     (M55C2_DTCM_END - SHR_RAM_BLK_SIZE)
#define M55C2_MIN_DTCM_SIZE                     0x00000000
#define M55C2_MAX_DTCM_SIZE                     (M55C2_DTCM_END - M55C2_MIN_DTCM_BASE)

/* M55 TCM AXI VIEW */
#define SYS_M55C0_ITCM_START                    0x01000000
#define SYS_M55C0_DTCM_START                    0x21000000

#define SYS_M55C0_ITCM_END                      (SYS_M55C0_ITCM_START + (M55_ITCM_END - M55_ITCM_START))
#define SYS_M55C0_DTCM_END                      (SYS_M55C0_DTCM_START + (M55C0_DTCM_END - M55_DTCM_START))

#define SYS_M55C0_MIN_ITCM_BASE                 (SYS_M55C0_ITCM_START + (M55C0_MIN_ITCM_BASE - M55_ITCM_START))
#define SYS_M55C0_MAX_ITCM_BASE                 (SYS_M55C0_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C0_MIN_ITCM_SIZE                 0x00000000
#define SYS_M55C0_MAX_ITCM_SIZE                 (SYS_M55C0_ITCM_END - SYS_M55C0_MIN_ITCM_BASE)

#define SYS_M55C0_MIN_DTCM_BASE                 SYS_M55C0_DTCM_START
#define SYS_M55C0_MAX_DTCM_BASE                 (SYS_M55C0_DTCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C0_MIN_DTCM_SIZE                 0x00000000
#define SYS_M55C0_MAX_DTCM_SIZE                 (SYS_M55C0_DTCM_END - SYS_M55C0_MIN_DTCM_BASE)

#define SYS_M55C1_ITCM_START                    0x01800000
#define SYS_M55C1_DTCM_START                    0x21800000

#define SYS_M55C1_ITCM_END                      (SYS_M55C1_ITCM_START + (M55_ITCM_END - M55_ITCM_START))
#define SYS_M55C1_DTCM_END                      (SYS_M55C1_DTCM_START + (M55C1_DTCM_END - M55_DTCM_START))

#define SYS_M55C1_MIN_ITCM_BASE                 (SYS_M55C1_ITCM_START + (M55C1_MIN_ITCM_BASE - M55_ITCM_START))
#define SYS_M55C1_MAX_ITCM_BASE                 (SYS_M55C1_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C1_MIN_ITCM_SIZE                 0x00000000
#define SYS_M55C1_MAX_ITCM_SIZE                 (SYS_M55C1_ITCM_END - SYS_M55C1_MIN_ITCM_BASE)

#define SYS_M55C1_MIN_DTCM_BASE                 SYS_M55C1_DTCM_START
#define SYS_M55C1_MAX_DTCM_BASE                 (SYS_M55C1_DTCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C1_MIN_DTCM_SIZE                 0x00000000
#define SYS_M55C1_MAX_DTCM_SIZE                 (SYS_M55C1_DTCM_END - SYS_M55C1_MIN_DTCM_BASE)

#define SYS_M55C2_ITCM_START                    0x01C00000
#define SYS_M55C2_DTCM_START                    0x21C00000

#define SYS_M55C2_ITCM_END                      (SYS_M55C2_ITCM_START + (M55_ITCM_END - M55_ITCM_START))
#define SYS_M55C2_DTCM_END                      (SYS_M55C2_DTCM_START + (M55C2_DTCM_END - M55_DTCM_START))

#define SYS_M55C2_MIN_ITCM_BASE                 (SYS_M55C2_ITCM_START + (M55C2_MIN_ITCM_BASE - M55_ITCM_START))
#define SYS_M55C2_MAX_ITCM_BASE                 (SYS_M55C2_ITCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C2_MIN_ITCM_SIZE                 0x00000000
#define SYS_M55C2_MAX_ITCM_SIZE                 (SYS_M55C2_ITCM_END - SYS_M55C2_MIN_ITCM_BASE)

#define SYS_M55C2_MIN_DTCM_BASE                 SYS_M55C2_DTCM_START
#define SYS_M55C2_MAX_DTCM_BASE                 (SYS_M55C2_DTCM_END - SHR_RAM_BLK_SIZE)
#define SYS_M55C2_MIN_DTCM_SIZE                 0x00000000
#define SYS_M55C2_MAX_DTCM_SIZE                 (SYS_M55C2_DTCM_END - SYS_M55C2_MIN_DTCM_BASE)

/* SYS RAM0/1/2/3 share with M55 I/DTCM */
#define SYS_RAM0_BASE                           0x02000000
#define SYS_RAM0_NC_BASE                        0x22000000
#define SYS_RAM1_BASE                           0x02100000
#define SYS_RAM2_BASE                           0x02200000
#define SYS_RAM3_BASE                           0x02280000

#define SYS_RAM3_SIZE                           0x000A0000
#define SYS_RAM_END                             (SYS_RAM3_BASE + SYS_RAM3_SIZE)

#define SYS_MIN_RAM_BASE                        SYS_RAM0_BASE
#define SYS_MAX_RAM_BASE                        (SYS_RAM_END - SHR_RAM_BLK_SIZE)
#define SYS_MIN_RAM_SIZE                        0x00000000
#define SYS_MAX_RAM_SIZE                        (SYS_RAM_END - SYS_RAM0_BASE)

#define SYS_RAM_C_TO_NC(a)                      ((a) - SYS_RAM0_BASE + SYS_RAM0_NC_BASE)
#define SYS_RAM_NC_TO_C(a)                      ((a) - SYS_RAM0_NC_BASE + SYS_RAM0_BASE)

#define BTC_ROM_RAM_END                         (BTC_MIN_ROM_RAM_BASE + BTC_MAX_ROM_RAM_SIZE)
#define BTC_MIN_ROM_RAM_BASE                    0xC0400000
#define BTC_MAX_ROM_RAM_BASE                    (BTC_ROM_RAM_END - SHR_RAM_BLK_SIZE)
#define BTC_MIN_ROM_RAM_SIZE                    0
#define BTC_MAX_ROM_RAM_SIZE                    (SHR_RAM_BLK_SIZE * 5 + BT_RAM_SIZE)

#define WIFI_ROM_RAM_END                        (WIFI_MIN_ROM_RAM_BASE + WIFI_MAX_ROM_RAM_SIZE)
#define WIFI_MIN_ROM_RAM_BASE                   0x71100000
#define WIFI_MAX_ROM_RAM_BASE                   (WIFI_ROM_RAM_END - SHR_RAM_BLK_SIZE)
#define WIFI_MIN_ROM_RAM_SIZE                   0
#define WIFI_MAX_ROM_RAM_SIZE                   (SHR_RAM_BLK_SIZE * 4)

#define SYS_APSRAM_BASE                         0x80000000
#define SYS_APSRAM_NC_BASE                      0x60000000

#define SYS_FLASH0_BASE                         0x10000000
#define SYS_FLASH0_NC_BASE                      0x30000000

#define SYS_FLASH1_BASE                         0x14000000
#define SYS_FLASH1_NC_BASE                      0x34000000

#define SYS_FLASH2_BASE                         0x18000000
#define SYS_FLASH2_NC_BASE                      0x38000000

#define CODEC_BASE                              0x50300000
#define CODEC_VAD_BASE                          0x40090000

/* AON AHB */
#if defined(ARM_CMSE)
#define AON_CMU_BASE                            0x44080000
#else
#define AON_CMU_BASE                            0x40080000
#endif
#define AON_GPIO0_BASE                          0x40081000
#define AON_WDT_BASE                            0x40082000
#define AON_TIMER0_BASE                         0x40083000
#define AON_TIMER1_BASE                         0x40084000
#if defined(ARM_CMSE)
#define AON_PSC_BASE                            0x44085000
#else
#define AON_PSC_BASE                            0x40085000
#endif
#define AON_IOMUX_BASE                          0x40086000
#define I2C_SLAVE_BASE                          0x40087000
#if defined(ARM_CMSE)
#define AON_SEC_CTRL_BASE                       0x44088000
#else
#define AON_SEC_CTRL_BASE                       0x40088000
#endif
#define AON_GPIO1_BASE                          0x40089000
#define AON_WDT1_BASE                           0x4008A000
#define AON_TIMER2_BASE                         0x4008B000
#define AON_WDT2_BASE                           0x4008C000
#define AON_PMU_BASE                            0x4008D000
#define AON_WCI_BASE                            0x4008E000
#define AON_WIFI_SLEEP_BASE                     0x4008F000
#define AON_VAD_BASE                            0x40090000
#define AON_RF_INFT_BASE                        0x400C0000

#define SYS_I3C_BASE                            0x40200000
#define SYS_CHECKSUM_BASE                       0x40210000
#define SYS_CRC_BASE                            0x40218000
#define SYS_CAMSPI_BASE                         0x40220000
#define SYS_CPUDUMP_BASE                        0x40230000
#define SYS_QSPI_BASE                           0x40240000
#define SYS_XDMA_BASE                           0x40250000
#define SYS_DMA2_BASE                           0x40260000
#define SYS_WIFI_TSF_BASE                       0x40270000
#define SYS_APSRAM0_CTRL_BASE                   0x40280000
#define SYS_APSRAM0_MC_BASE                     0x402A0000
#define SYS_APSRAM0_SCAN_BASE                   0x402B0000
#define SYS_DMA3_BASE                           0x402C0000
#define SYS_DMA4_BASE                           0x402D0000
#define SYS_U55_BASE                            0x402E0000
#define SYS_BTDUMP_TPORT_BASE                   0x402F0000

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
#define SYS_SOUNDWIRE_BASE                      0x401B0000
#define SYS_BTDUMP_BASE                         0x401C0000
#define SYS_SDIO_DEVICE_BASE                    0x401D0000
#define SYS_PSNMP_BASE                          0x401F0000
#define SYS_FLASH2_CTRL_BASE                    0x40300000

#define CMU_BASE                                SYS_CMU_BASE
#define SYS_CMU_BASE                            0x40000000
#define SYS_TIMER0_BASE                         0x40002000
#define SYS_TIMER1_BASE                         0x40003000
#define SYS_TIMER2_BASE                         0x40004000
#define SYS_I2C0_BASE                           0x40006000
#define SYS_I2C1_BASE                           0x40007000
#define SYS_SPI_BASE                            0x40008000
#define SYS_SPILCD_BASE                         0x40009000
#define SYS_ISPI_BASE                           0x4000A000
#define SYS_UART0_BASE                          0x4000B000
#define SYS_UART1_BASE                          0x4000C000
#define SYS_I2S0_BASE                           0x4000E000
#define SYS_I2S1_BASE                           0x4000F000
#define SYS_SPDIF0_BASE                         0x40010000
#define SYS_UART2_BASE                          0x40011000
#define SYS_SPI2_BASE                           0x40020000
#define SYS_SEC_ENG_BASE                        0x44030000
#define SYS_TZC_BASE                            0x40040000
#define SYS_BTPCM_BASE                          0x40071000
#define SYS_PWM_BASE                            0x40073000
#define SYS_LM_SENSOR_BASE                      0x40074000
#define SYS_I2C2_BASE                           0x40075000
#define SYS_I2C3_BASE                           0x40076000
#define SYS_I2C4_BASE                           0x40077000
#define SYS_UART4_BASE                          0x40078000
#define SYS_UART3_BASE                          0x40079000
#define SYS_RESAMPLE_BASE                       0x4007A000

#define PPC_SPY_WF_X2H_BASE                     0x44042000
#define PPC_SPY_BTC_X2H_BASE                    0x44044000
#define SPY_M55C2_S_BASE                        0x44046000
#define SPY_M55C0_S_BASE                        0x44048000
#define SPY_M55C1_S_BASE                        0x4404A000
#define PPC_SPY_CODEC_BASE                      0x4404C000
#define MPC_FLASH0_BASE                         0x44054000
#define SPY_FLASH0_BASE                         0x44055000
#define MPC_FLASH1_BASE                         0x44056000
#define SPY_FLASH1_BASE                         0x44057000
#define MPC_FLASH2_BASE                         0x44058000
#define SPY_FLASH2_BASE                         0x44059000
#define MPC_SRAM0_BASE                          0x4405A000
#define SPY_SRAM0_BASE                          0x4405B000
#define MPC_SRAM1_BASE                          0x4405C000
#define SPY_SRAM1_BASE                          0x4405D000
#define MPC_SRAM2_BASE                          0x4405E000
#define SPY_SRAM2_BASE                          0x4405F000
#define MPC_SRAM3_BASE                          0x44060000
#define SPY_SRAM3_BASE                          0x44061000
#define MPC_APSRAM_BASE                         0x4406A000
#define SPY_APSRAM_BASE                         0x4406B000

#define BT_SUBSYS_BASE                          0xA0000000
#ifndef BT_RAM_BASE
#define BT_RAM_BASE                             0xC0000000
#endif
#ifndef BT_RAM_SIZE
#define BT_RAM_SIZE                             0x00018000
#endif

#define BT_EXCH_MEM_BASE                        0xD0200000
#define BT_EXCH_MEM_SIZE                        0x00020000

#define BT_UART_BASE                            0xD0300000
#define BT_CMU_BASE                             0xD0330000
#define BTC_CPUDUMP_BASE                        0xD0500000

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

#define WIFI_ROM_BASE                           WIFI_SUBSYS_BASE
#define WIFI_ROM_SIZE                           0x00070000
#define WIFI_RAM_BASE                           WIFI_RAM0_BASE
#define WIFI_RAMX_BASE                          (WIFI_ROM_BASE + 0x100000)
#define WIFI_RAM_SIZE                           (WIFI_RAM0_SIZE + WIFI_SHARE_RAM_SIZE)
#define WIFI_PATCH_BASE                         WIFI_RAMX_BASE

#define WIFI_RAMX_TO_RAM(a)                     ((a) - WIFI_RAMX_BASE + WIFI_RAM_BASE)
#define WIFI_RAM_TO_RAMX(a)                     ((a) - WIFI_RAM_BASE + WIFI_RAMX_BASE)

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
#define SYS_M55C0_MAILBOX_BASE                 SYS_RAM_C_TO_NC(SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE - SYS_M55C0_MAILBOX_SIZE)
#else
#define SYS_M55C0_MAILBOX_BASE                 (SYS_M55C0_DTCM_BASE + SYS_M55C0_DTCM_SIZE - SYS_M55C0_MAILBOX_SIZE)
#endif
#define SYS_M55C0_TEE_MBX_BASE                  (SYS_M55C0_MAILBOX_BASE - SYS_M55C0_TEE_MBX_SIZE)
#define SYS_M55C0_NUTTX_TEE_MBX_BASE            (SYS_M55C0_TEE_MBX_BASE - SYS_M55C0_NUTTX_TEE_MBX_SIZE)
#define SYS_M55C0_ALL_MAILBOX_BASE              SYS_M55C0_NUTTX_TEE_MBX_BASE

#define SYS_M55C1_MAILBOX_SIZE                 0x60
#ifdef M55C1_MAIN_RAM_USE_SYS_RAM
#define SYS_M55C1_MAILBOX_BASE                 SYS_RAM_C_TO_NC(SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE - SYS_M55C1_MAILBOX_SIZE)
#else
#define SYS_M55C1_MAILBOX_BASE                 (SYS_M55C1_DTCM_BASE + SYS_M55C1_DTCM_SIZE - SYS_M55C1_MAILBOX_SIZE)
#endif

#define SYS_M55C2_MAILBOX_SIZE                 0x60
#ifdef M55C2_MAIN_RAM_USE_SYS_RAM
#define SYS_M55C2_MAILBOX_BASE                 SYS_RAM_C_TO_NC(SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE - SYS_M55C2_MAILBOX_SIZE)
#else
#define SYS_M55C2_MAILBOX_BASE                 (SYS_M55C2_DTCM_BASE + SYS_M55C2_DTCM_SIZE - SYS_M55C2_MAILBOX_SIZE)
#endif

#define WIFI_MAILBOX_SIZE                       0x20
#define WIFI_MAILBOX_BASE                       (WIFI_RAM_BASE + WIFI_RAM_SIZE - WIFI_MAILBOX_SIZE)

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

#if (SYS_M55C2_ITCM_BASE < SYS_M55C2_MIN_ITCM_BASE) || (SYS_M55C2_ITCM_BASE > SYS_M55C2_MAX_ITCM_BASE)
#error "Bad SYS_M55C2_ITCM_BASE 1"
#endif
#if (SYS_M55C2_ITCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_ITCM_BASE 2"
#endif
#if (SYS_M55C2_ITCM_BASE + SYS_M55C2_ITCM_SIZE > SYS_M55C2_ITCM_END)
#error "Bad SYS_M55C2_ITCM_SIZE 3"
#endif
#if (SYS_M55C2_ITCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C1_ITCM_SIZE 4"
#endif

#if (SYS_M55C2_DTCM_BASE < SYS_M55C2_MIN_DTCM_BASE) || (SYS_M55C2_DTCM_BASE > SYS_M55C2_MAX_DTCM_BASE)
#error "Bad SYS_M55C2_DTCM_BASE 1"
#endif
#if (SYS_M55C2_DTCM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_DTCM_BASE 2"
#endif
#if (SYS_M55C2_DTCM_BASE + SYS_M55C2_DTCM_SIZE > SYS_M55C2_DTCM_END)
#error "Bad SYS_M55C2_DTCM_SIZE 3"
#endif
#if (SYS_M55C2_DTCM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_DTCM_SIZE 4"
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

#if (SYS_M55C2_AXI_RAM_BASE < SYS_MIN_RAM_BASE) || (SYS_M55C2_AXI_RAM_BASE > SYS_MAX_RAM_BASE)
#error "Bad SYS_M55C2_AXI_RAM_BASE 1"
#endif
#if (SYS_M55C2_AXI_RAM_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_AXI_RAM_BASE 2"
#endif
#if (SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE > SYS_RAM_END)
#error "Bad SYS_M55C2_AXI_RAM_SIZE 3"
#endif
#if (SYS_M55C2_AXI_RAM_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_AXI_RAM_SIZE 4"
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

#if (M55C2_AON_RAM_SIZE > 0)
#if (M55C2_AON_RAM_BASE < AON_RAM_BASE) || (M55C2_AON_RAM_BASE + M55C2_AON_RAM_SIZE > AON_RAM_BASE + AON_RAM_SIZE)
#error "Bad M55C2_AON_RAM_BASE or M55C2_AON_RAM_SIZE"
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

#if defined(SYS_M55C2_ITCMRET_SIZE) && (SYS_M55C2_ITCMRET_SIZE > 0)
#if (SYS_M55C2_ITCMRET_BASE < SYS_M55C2_ITCM_BASE) || (SYS_M55C2_ITCMRET_BASE >= SYS_M55C2_ITCM_BASE + SYS_M55C2_ITCM_SIZE)
#error "Bad SYS_M55C2_ITCMRET_BASE 1"
#endif
#if (SYS_M55C2_ITCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_ITCMRET_BASE 2"
#endif
#if (SYS_M55C2_ITCMRET_BASE + SYS_M55C2_ITCMRET_SIZE > SYS_M55C2_ITCM_BASE + SYS_M55C2_ITCM_SIZE)
#error "Bad SYS_M55C2_ITCMRET_SIZE 3"
#endif
#if (SYS_M55C2_ITCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_ITCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C2_DTCMRET_SIZE) && (SYS_M55C2_DTCMRET_SIZE > 0)
#if (SYS_M55C2_DTCMRET_BASE < SYS_M55C2_DTCM_BASE) || (SYS_M55C2_DTCMRET_BASE >= SYS_M55C2_DTCM_BASE + SYS_M55C2_DTCM_SIZE)
#error "Bad SYS_M55C2_DTCMRET_BASE 1"
#endif
#if (SYS_M55C2_DTCMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_DTCMRET_BASE 2"
#endif
#if (SYS_M55C2_DTCMRET_BASE + SYS_M55C2_DTCMRET_SIZE > SYS_M55C2_DTCM_BASE + SYS_M55C2_DTCM_SIZE)
#error "Bad SYS_M55C2_DTCMRET_SIZE 3"
#endif
#if (SYS_M55C2_DTCMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_DTCMRET_SIZE 4"
#endif
#endif

#if defined(SYS_M55C2_AXI_RAMRET_SIZE) && (SYS_M55C2_AXI_RAMRET_SIZE > 0)
#if (SYS_M55C2_AXI_RAMRET_BASE < SYS_M55C2_AXI_RAM_BASE) || (SYS_M55C2_AXI_RAMRET_BASE >= SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE)
#error "Bad SYS_M55C2_AXI_RAMRET_BASE 1"
#endif
#if (SYS_M55C2_AXI_RAMRET_BASE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_AXI_RAMRET_BASE 2"
#endif
#if (SYS_M55C2_AXI_RAMRET_BASE + SYS_M55C2_AXI_RAMRET_SIZE > SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE)
#error "Bad SYS_M55C2_AXI_RAMRET_SIZE 3"
#endif
#if (SYS_M55C2_AXI_RAMRET_SIZE & (SHR_RAM_BLK_SIZE - 1))
#error "Bad SYS_M55C2_AXI_RAMRET_SIZE 4"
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
#define SYS_M55C1_ITCM_OFFSET_BEGIN             (SYS_M55C1_ITCM_BASE - SYS_M55C1_MIN_ITCM_BASE)
#define SYS_M55C1_ITCM_OFFSET_END               (SYS_M55C1_ITCM_BASE + SYS_M55C1_ITCM_SIZE - SYS_M55C1_MIN_ITCM_BASE)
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

#if (SYS_M55C2_ITCM_SIZE > 0)
#define SYS_M55C2_ITCM_OFFSET_BEGIN             (SYS_M55C2_ITCM_BASE - SYS_M55C2_MIN_ITCM_BASE)
#define SYS_M55C2_ITCM_OFFSET_END               (SYS_M55C2_ITCM_BASE + SYS_M55C2_ITCM_SIZE - SYS_M55C2_MIN_ITCM_BASE)
#else
#define SYS_M55C2_ITCM_OFFSET_BEGIN             0
#define SYS_M55C2_ITCM_OFFSET_END               0
#endif

#if (SYS_M55C2_DTCM_SIZE > 0)
#define SYS_M55C2_DTCM_OFFSET_BEGIN             (SYS_M55C2_DTCM_END - SYS_M55C2_DTCM_BASE - SYS_M55C2_DTCM_SIZE)
#define SYS_M55C2_DTCM_OFFSET_END               (SYS_M55C2_DTCM_END - SYS_M55C2_DTCM_BASE)
#else
#define SYS_M55C2_DTCM_OFFSET_BEGIN             0
#define SYS_M55C2_DTCM_OFFSET_END               0
#endif

#if (SYS_M55C2_AXI_RAM_SIZE > 0)
#define SYS_M55C2_AXI_RAM_OFFSET_BEGIN          (SYS_M55C2_AXI_RAM_BASE - SYS_MIN_RAM_BASE)
#define SYS_M55C2_AXI_RAM_OFFSET_END            (SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE - SYS_MIN_RAM_BASE)
#else
#define SYS_M55C2_AXI_RAM_OFFSET_BEGIN          0
#define SYS_M55C2_AXI_RAM_OFFSET_END            0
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
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C0_ITCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C0_ITCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_ITCM conflicts with SYS_M55C2_AXI_RAM"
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
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C0_DTCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C0_DTCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_DTCM conflicts with SYS_M55C2_AXI_RAM"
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
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C0_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C0_AXI_RAM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_AXI_RAM"
#endif

#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C1_DTCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C1_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C1_DTCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C1_ITCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C1_ITCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_AXI_RAM"
#endif

#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_M55C1_AXI_RAM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_M55C1_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_DTCM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C1_DTCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C1_DTCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_AXI_RAM"
#endif

#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_ITCM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_M55C2_ITCM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_ITCM"
#endif
#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C1_AXI_RAM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C1_AXI_RAM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_ITCM conflicts with SYS_M55C2_AXI_RAM"
#endif

#if (SYS_M55C2_ITCM_OFFSET_BEGIN < SYS_M55C2_DTCM_OFFSET_END) && (SYS_M55C2_ITCM_OFFSET_END > SYS_M55C2_DTCM_OFFSET_BEGIN)
#error "SYS_M55C2_ITCM conflicts with SYS_M55C2_DTCM"
#endif
#if (SYS_M55C2_ITCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C2_ITCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C2_ITCM conflicts with SYS_M55C2_AXI_RAM"
#endif

#if (SYS_M55C2_DTCM_OFFSET_BEGIN < SYS_M55C2_AXI_RAM_OFFSET_END) && (SYS_M55C2_DTCM_OFFSET_END > SYS_M55C2_AXI_RAM_OFFSET_BEGIN)
#error "SYS_M55C2_ITCM conflicts with SYS_M55C2_AXI_RAM"
#endif

/* Cross shared ram check */

#if (SYS_M55C0_AXI_RAM_SIZE > 0) && (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE > SYS_RAM3_BASE)
#if (SYS_M55C0_AXI_RAM_BASE <= SYS_RAM3_BASE)
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          0
#else
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          (SYS_M55C0_AXI_RAM_BASE - SYS_RAM3_BASE)
#endif
#define SYS_M55C0_SHR_RAM_OFFSET_END            (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE - SYS_RAM3_BASE)
#else
#define SYS_M55C0_SHR_RAM_OFFSET_BEGIN          0
#define SYS_M55C0_SHR_RAM_OFFSET_END            0
#endif

#if (SYS_M55C1_AXI_RAM_SIZE > 0) && (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE > SYS_RAM3_BASE)
#if (SYS_M55C1_AXI_RAM_BASE <= SYS_RAM3_BASE)
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          0
#else
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          (SYS_M55C1_AXI_RAM_BASE - SYS_RAM3_BASE)
#endif
#define SYS_M55C1_SHR_RAM_OFFSET_END            (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE - SYS_RAM3_BASE)
#else
#define SYS_M55C1_SHR_RAM_OFFSET_BEGIN          0
#define SYS_M55C1_SHR_RAM_OFFSET_END            0
#endif

#if (SYS_M55C2_AXI_RAM_SIZE > 0) && (SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE > SYS_RAM3_BASE)
#if (SYS_M55C2_AXI_RAM_BASE <= SYS_RAM3_BASE)
#define SYS_M55C2_SHR_RAM_OFFSET_BEGIN          0
#else
#define SYS_M55C2_SHR_RAM_OFFSET_BEGIN          (SYS_M55C2_AXI_RAM_BASE - SYS_RAM3_BASE)
#endif
#define SYS_M55C2_SHR_RAM_OFFSET_END            (SYS_M55C2_AXI_RAM_BASE + SYS_M55C2_AXI_RAM_SIZE - SYS_RAM3_BASE)
#else
#define SYS_M55C2_SHR_RAM_OFFSET_BEGIN          0
#define SYS_M55C2_SHR_RAM_OFFSET_END            0
#endif

#if (BTC_ROM_RAM_SIZE > 0)
#define BTC_SHR_RAM_OFFSET_BEGIN                (BTC_ROM_RAM_BASE - BTC_MIN_ROM_RAM_BASE)
#define BTC_SHR_RAM_OFFSET_END                  (BTC_ROM_RAM_BASE + BTC_ROM_RAM_SIZE - BTC_MIN_ROM_RAM_BASE)
#else
#define BTC_SHR_RAM_OFFSET_BEGIN                0
#define BTC_SHR_RAM_OFFSET_END                  0
#endif

#if (WIFI_ROM_RAM_SIZE > 0)
#define WIFI_SHR_RAM_OFFSET_BEGIN               (WIFI_ROM_RAM_END - WIFI_ROM_RAM_BASE - WIFI_ROM_RAM_SIZE)
#define WIFI_SHR_RAM_OFFSET_END                 (WIFI_ROM_RAM_END - WIFI_ROM_RAM_BASE)
#else
#define WIFI_SHR_RAM_OFFSET_BEGIN               0
#define WIFI_SHR_RAM_OFFSET_END                 0
#endif

#if (M55C0_AON_RAM_SIZE > 0) || (M55C1_AON_RAM_SIZE > 0) || (M55C2_AON_RAM_SIZE > 0)
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  SHR_RAM_BLK_SIZE
#else
#define AON_SHR_RAM_OFFSET_BEGIN                0
#define AON_SHR_RAM_OFFSET_END                  0
#endif

#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < SYS_M55C1_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > SYS_M55C1_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C1_AXI_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < SYS_M55C2_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > SYS_M55C2_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with SYS_M55C2_AXI_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C0_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_M55C0_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C0_AXI_RAM conflicts with AON_RAM"
#endif

#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < SYS_M55C2_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > SYS_M55C2_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with SYS_M55C2_AXI_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C1_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_M55C1_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C1_AXI_RAM conflicts with AON_RAM"
#endif

#if (SYS_M55C2_SHR_RAM_OFFSET_BEGIN < BTC_SHR_RAM_OFFSET_END) && (SYS_M55C2_SHR_RAM_OFFSET_END > BTC_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C2_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C2_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (SYS_M55C2_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C2_AXI_RAM conflicts with BTC_ROM_RAM"
#endif
#if (SYS_M55C2_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (SYS_M55C2_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "SYS_M55C2_AXI_RAM conflicts with AON_RAM"
#endif

#if (BTC_SHR_RAM_OFFSET_BEGIN < WIFI_SHR_RAM_OFFSET_END) && (BTC_SHR_RAM_OFFSET_END > WIFI_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with AON_RAM"
#endif
#if (BTC_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (BTC_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with AON_RAM"
#endif

#if (WIFI_SHR_RAM_OFFSET_BEGIN < AON_SHR_RAM_OFFSET_END) && (WIFI_SHR_RAM_OFFSET_END > AON_SHR_RAM_OFFSET_BEGIN)
#error "BTC_ROM_RAM conflicts with AON_RAM"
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

#if (M55C2_AON_RAM_SIZE > 0)
#define SYS_M55C2_AON_RAM_BEGIN                 M55C2_AON_RAM_BASE
#define SYS_M55C2_AON_RAM_END                   (M55C2_AON_RAM_BASE + M55C2_AON_RAM_SIZE)
#else
#define SYS_M55C1_AON_RAM_BEGIN                 0
#define SYS_M55C1_AON_RAM_END                   0
#endif

#if (SYS_M55C0_AON_RAM_BEGIN < SYS_M55C1_AON_RAM_END) && (SYS_M55C0_AON_RAM_END > SYS_M55C1_AON_RAM_BEGIN)
#error "M55C0_AON_RAM conflicts with M55C1_AON_RAM"
#endif
#if (SYS_M55C0_AON_RAM_BEGIN < SYS_M55C2_AON_RAM_END) && (SYS_M55C0_AON_RAM_END > SYS_M55C2_AON_RAM_BEGIN)
#error "M55C0_AON_RAM conflicts with M55C2_AON_RAM"
#endif

#if (SYS_M55C1_AON_RAM_BEGIN < SYS_M55C2_AON_RAM_END) && (SYS_M55C1_AON_RAM_END > SYS_M55C2_AON_RAM_BEGIN)
#error "M55C1_AON_RAM conflicts with M55C2_AON_RAM"
#endif

#endif /* LINKER_SCRIPT */

/* Chip subtype definitions */
#include CHIP_SPECIFIC_HDR(plat_addr_map_sys)

/* For compatibility */
#define M55_ITCM_BASE                           M55C0_ITCM_BASE
#define M55_ITCM_SIZE                           M55C0_ITCM_SIZE
#define M55_DTCM_BASE                           M55C0_DTCM_BASE
#define M55_DTCM_SIZE                           M55C0_DTCM_SIZE
#define M55_SYS_RAM_BASE                        M55C0_SYS_RAM_BASE
#define M55_SYS_RAM_SIZE                        M55C0_SYS_RAM_SIZE
#define M55_MAILBOX_BASE                        SYS_M55C0_MAILBOX_BASE
#define M55_MAILBOX_SIZE                        SYS_M55C0_MAILBOX_SIZE

#define DSP_M55_ITCM_BASE                       M55C0_ITCM_BASE
#define DSP_M55_ITCM_SIZE                       M55C0_ITCM_SIZE
#define DSP_M55_DTCM_BASE                       M55C0_DTCM_BASE
#define DSP_M55_DTCM_SIZE                       M55C0_DTCM_SIZE
#define DSP_M55_SYS_RAM_BASE                    M55C0_SYS_RAM_BASE
#define DSP_M55_SYS_RAM_SIZE                    M55C0_SYS_RAM_SIZE
#define DSP_M55_MAILBOX_BASE                    SYS_M55C0_MAILBOX_BASE
#define DSP_M55_MAILBOX_SIZE                    SYS_M55C0_MAILBOX_SIZE

#define DSP_M55C1_ITCM_BASE                     M55C1_ITCM_BASE
#define DSP_M55C1_ITCM_SIZE                     M55C1_ITCM_SIZE
#define DSP_M55C1_DTCM_BASE                     M55C1_DTCM_BASE
#define DSP_M55C1_DTCM_SIZE                     M55C1_DTCM_SIZE
#define DSP_M55C1_SYS_RAM_BASE                  M55C1_SYS_RAM_BASE
#define DSP_M55C1_SYS_RAM_SIZE                  M55C1_SYS_RAM_SIZE
#define DSP_M55C1_MAILBOX_BASE                  M55C1_MAILBOX_BASE

#define DSP_M55C2_ITCM_BASE                     M55C2_ITCM_BASE
#define DSP_M55C2_ITCM_SIZE                     M55C2_ITCM_SIZE
#define DSP_M55C2_DTCM_BASE                     M55C2_DTCM_BASE
#define DSP_M55C2_DTCM_SIZE                     M55C2_DTCM_SIZE
#define DSP_M55C2_SYS_RAM_BASE                  M55C2_SYS_RAM_BASE
#define DSP_M55C2_SYS_RAM_SIZE                  M55C2_SYS_RAM_SIZE
#define DSP_M55C2_MAILBOX_BASE                  M55C2_MAILBOX_BASE

/* For linker scripts */

#define VECTOR_SECTION_SIZE                     1024
#define REBOOT_PARAM_SECTION_SIZE               64
#define ROM_BUILD_INFO_SECTION_SIZE             40
#define ROM_EXPORT_FN_SECTION_SIZE              128
#define BT_INTESYS_MEM_OFFSET                   0x00004020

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
#define I2S_HAS_CMU_MCLK
#define I2S_TX_MULTI_CHAN
#define I2S_RX_MULTI_CHAN
#define GPADC_CTRL_VER                          5
#define GPADC_DYNAMIC_DATA_BITS
#define GPADC_HAS_EXT_SLOPE_CAL
#define GPADC_CUSTOM_CHAN_IRQ_CLEAR
#define GPADC_CUSTOM_CHAN_ENABLE
#define SEC_ENG_HAS_HASH
#define DCDC_CLOCK_CONTROL
#define PERIPH_HAS_OSC_X4
#define SPI_HAS_PLL_BYPASS
#define SUBSYS_INDEPENDENT_FREQ
#define ASYNC_TIMER_V1
#ifndef RAM_SIMU_CMU_REG
#define CMU_FREE_TIMER
#define CMU_FREE_FAST_TIMER
#define CMU_FREE_TIMER64
#define CMU_FAST_TIMER_WITH_LOW_SYS_FREQ
#define CP_SUBSYS_DMA_IDX                       3
#define CP_SUBSYS1_DMA_IDX                      4
#endif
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
#define BTC_DUMPPC_TOTAL_NUM                    256
#define BTC_DUMPLR_TOTAL_NUM                    0
#define WIFI_DUMPPC_TOTAL_NUM                   256
#define WIFI_DUMPLR_TOTAL_NUM                   0
#if defined(CHIP_SUBSYS_WIFI)
#define DUMPPC_TOTAL_NUM                        WIFI_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        WIFI_DUMPLR_TOTAL_NUM
#else
#define DUMPPC_TOTAL_NUM                        SYS_DUMPPC_TOTAL_NUM
#define DUMPLR_TOTAL_NUM                        SYS_DUMPLR_TOTAL_NUM
#endif
#define RSA_RAW_KEY_ENABLE
/* #define RSA_RAW_KEY_IN_ROM */
/* #define VENDOR_KEY_HASH */

#define CHIP_WIFITSF_VER                        4
#define CHIP_WIFI_CSICAP_VER                    3

/* For boot struct version */
#ifndef SECURE_BOOT_VER
#define SECURE_BOOT_VER                         5
#endif

#define CODEC_VAD_VER                           2

/* For ROM export functions */
#define NO_MEMMOVE
#define NO_EXPORT_QSORT
#define NO_EXPORT_BSEARCH
#define NO_EXPORT_VSSCANF

#ifdef __cplusplus
}
#endif

#endif
