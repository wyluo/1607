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
#ifndef __PLAT_ADDR_MAP_SYS_BEST1702_H__
#define __PLAT_ADDR_MAP_SYS_BEST1702_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CHIP_SUBSYS_M55C1
#ifdef M55C1_MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_SYS_RAM
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#ifdef M55C2_MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_SYS_RAM
#endif
#elif defined(CHIP_SUBSYS_M55C3)
#ifdef M55C3_MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_SYS_RAM
#endif
#else
#ifdef M55C0_MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_SYS_RAM
#endif
#endif

#ifndef MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_TCM
#endif

#ifdef CHIP_SUBSYS_M55C1
#define M55CX_ITCM_BASE                         M55C1_ITCM_BASE
#define M55CX_ITCM_SIZE                         M55C1_ITCM_SIZE
#define M55CX_DTCM_BASE                         M55C1_DTCM_BASE
#define M55CX_DTCM_SIZE                         M55C1_DTCM_SIZE
#define M55CX_SYS_RAM_BASE                      M55C1_SYS_RAM_BASE
#define M55CX_SYS_RAM_SIZE                      M55C1_SYS_RAM_SIZE
#if defined(M55C1_SYS_RAM1_SIZE) && (M55C1_SYS_RAM1_SIZE > 0)
#define M55CX_SYS_RAM1_BASE                     M55C1_SYS_RAM1_BASE
#define M55CX_SYS_RAM1_SIZE                     M55C1_SYS_RAM1_SIZE
#endif
#define M55CX_MAILBOX_BASE                      SYS_M55C1_ALL_MAILBOX_BASE
#define M55CX_MAILBOX_SIZE                      SYS_M55C1_ALL_MAILBOX_SIZE
#define TEE_MAILBOX_BASE                        SYS_M55C1_TEE_MBX_BASE
#define TEE_MAILBOX_SIZE                        SYS_M55C1_TEE_MBX_SIZE
#elif defined(CHIP_SUBSYS_M55C2)
#define M55CX_ITCM_BASE                         M55C2_ITCM_BASE
#define M55CX_ITCM_SIZE                         M55C2_ITCM_SIZE
#define M55CX_DTCM_BASE                         M55C2_DTCM_BASE
#define M55CX_DTCM_SIZE                         M55C2_DTCM_SIZE
#define M55CX_SYS_RAM_BASE                      M55C2_SYS_RAM_BASE
#define M55CX_SYS_RAM_SIZE                      M55C2_SYS_RAM_SIZE
#if defined(M55C2_SYS_RAM1_SIZE) && (M55C2_SYS_RAM1_SIZE > 0)
#define M55CX_SYS_RAM1_BASE                     M55C2_SYS_RAM1_BASE
#define M55CX_SYS_RAM1_SIZE                     M55C2_SYS_RAM1_SIZE
#endif
#define M55CX_MAILBOX_BASE                      SYS_M55C2_MAILBOX_BASE
#define M55CX_MAILBOX_SIZE                      SYS_M55C2_MAILBOX_SIZE
#elif defined(CHIP_SUBSYS_M55C3)
#define M55CX_SYS_RAM_BASE                      M55C3_SYS_RAM_BASE
#define M55CX_SYS_RAM_SIZE                      M55C3_SYS_RAM_SIZE
#if defined(M55C3_SYS_RAM1_SIZE) && (M55C3_SYS_RAM1_SIZE > 0)
#define M55CX_SYS_RAM1_BASE                     M55C3_SYS_RAM1_BASE
#define M55CX_SYS_RAM1_SIZE                     M55C3_SYS_RAM1_SIZE
#endif
#define M55CX_MAILBOX_BASE                      SYS_M55C3_MAILBOX_BASE
#define M55CX_MAILBOX_SIZE                      SYS_M55C3_MAILBOX_SIZE
#else
#define M55CX_ITCM_BASE                         M55C0_ITCM_BASE
#define M55CX_ITCM_SIZE                         M55C0_ITCM_SIZE
#define M55CX_DTCM_BASE                         M55C0_DTCM_BASE
#define M55CX_DTCM_SIZE                         M55C0_DTCM_SIZE
#define M55CX_SYS_RAM_BASE                      M55C0_SYS_RAM_BASE
#define M55CX_SYS_RAM_SIZE                      M55C0_SYS_RAM_SIZE
#if defined(M55C0_SYS_RAM1_SIZE) && (M55C0_SYS_RAM1_SIZE > 0)
#define M55CX_SYS_RAM1_BASE                     M55C0_SYS_RAM1_BASE
#define M55CX_SYS_RAM1_SIZE                     M55C0_SYS_RAM1_SIZE
#endif
#define M55CX_MAILBOX_BASE                      SYS_M55C0_MAILBOX_BASE
#define M55CX_MAILBOX_SIZE                      SYS_M55C0_MAILBOX_SIZE
#endif

#define RAM_SECURITY_FLAG                       0x04000000

#ifdef M55C1_AS_MAIN_MCU
#define CP_SUBSYS_MAILBOX_BASE                  SYS_M55C0_MAILBOX_BASE
#define CP_SUBSYS_MAILBOX_SIZE                  SYS_M55C0_MAILBOX_SIZE
#else
#define CP_SUBSYS_MAILBOX_BASE                  SYS_M55C1_MAILBOX_BASE
#define CP_SUBSYS_MAILBOX_SIZE                  SYS_M55C1_MAILBOX_SIZE
#endif

#define CP_SUBSYS1_MAILBOX_BASE                 SYS_M55C2_MAILBOX_BASE
#define CP_SUBSYS1_MAILBOX_SIZE                 SYS_M55C2_MAILBOX_SIZE

#define CP_SUBSYS2_MAILBOX_BASE                 SYS_M55C3_MAILBOX_BASE
#define CP_SUBSYS2_MAILBOX_SIZE                 SYS_M55C3_MAILBOX_SIZE

#ifdef MAIN_RAM_USE_TCM
#define RAM0_BASE                               M55CX_DTCM_BASE
#define RAM0_SIZE                               M55CX_DTCM_SIZE

#define RAMX0_BASE                              RAMX_BASE
#define RAMX0_SIZE                              RAMX_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NORM_BASE                           M55CX_DTCM_BASE
/* Always reserve mailbox size for m55c1/dspc0 sleep ctrl */
#define RAM_NORM_SIZE                           (M55CX_DTCM_SIZE - M55CX_MAILBOX_SIZE)
#define RAMX_NORM_BASE                          M55CX_ITCM_BASE
#define RAMX_NORM_SIZE                          M55CX_ITCM_SIZE

#define RAM_EXTRA0_NORM_BASE                    M55CX_SYS_RAM_BASE
#define RAM_EXTRA0_NORM_SIZE                    M55CX_SYS_RAM_SIZE

#ifdef M55CX_SYS_RAM1_BASE
#define RAM_EXTRA1_NORM_BASE                    M55CX_SYS_RAM1_BASE
#define RAM_EXTRA1_NORM_SIZE                    M55CX_SYS_RAM1_SIZE
#endif

#else // !MAIN_RAM_USE_TCM
#define RAM0_BASE                               M55CX_SYS_RAM_BASE
#define RAM0_SIZE                               M55CX_SYS_RAM_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NC_BASE                             SYS_RAM_C_TO_NC(RAM_NORM_BASE + RAM_NORM_SIZE)
#define RAM_NC_TOTAL_SIZE                       0x00004000
/* Always reserve mailbox size for m55c1/dspc0 sleep ctrl */
#define RAM_NC_SIZE                             (RAM_NC_TOTAL_SIZE - M55CX_MAILBOX_SIZE)

#define RAM_NORM_BASE                           M55CX_SYS_RAM_BASE
#define RAM_NORM_SIZE                           (M55CX_SYS_RAM_SIZE - RAM_NC_TOTAL_SIZE)
#define RAMX_NORM_BASE                          RAM_NORM_BASE
#define RAMX_NORM_SIZE                          RAM_NORM_SIZE

#ifndef CHIP_SUBSYS_M55C3
#define RAM_EXTRA0_NORM_BASE                    M55CX_ITCM_BASE
#define RAM_EXTRA0_NORM_SIZE                    M55CX_ITCM_SIZE

#define RAM_EXTRA1_NORM_BASE                    M55CX_DTCM_BASE
#define RAM_EXTRA1_NORM_SIZE                    M55CX_DTCM_SIZE
#endif

#endif // !MAIN_RAM_USE_TCM

#if defined(ARM_CMSE) || defined(ARM_CMNS)
#define RAM_S_BASE                              RAM_NS_TO_S(RAM_NORM_BASE)
#ifndef RAM_S_SIZE
#define RAM_S_SIZE                              0x00010000
#endif
#define RAMX_S_BASE                             RAM_NS_TO_S(RAMX_NORM_BASE)
#ifndef RAMX_S_SIZE
#define RAMX_S_SIZE                             0x00020000
#endif
#define RAM_NS_BASE                             RAM_S_TO_NS(RAM_NORM_BASE + RAM_S_SIZE)
#define RAM_NS_SIZE                             (RAM_NORM_SIZE - RAM_S_SIZE)
#define RAMX_NS_BASE                            RAM_S_TO_NS(RAMX_NORM_BASE + RAMX_S_SIZE)
#define RAMX_NS_SIZE                            (RAMX_NORM_SIZE - RAMX_S_SIZE)

#ifdef MAIN_RAM_USE_TCM
#define M55_ITCM_S_BASE                         RAMX_S_BASE
#define M55_ITCM_S_SIZE                         RAMX_S_SIZE

#define M55_DTCM_S_BASE                         RAM_S_BASE
#define M55_DTCM_S_SIZE                         RAM_S_SIZE

#define SYS_RAM_S_BASE                          RAM_NS_TO_S(M55C0_SYS_RAM_BASE)
#ifndef SYS_RAM_S_SIZE
#define SYS_RAM_S_SIZE                          0
#endif

#else /* !MAIN_RAM_USE_TCM */
#define M55_ITCM_S_BASE                         RAM_NS_TO_S(M55C0_ITCM_BASE)
#ifndef M55_ITCM_S_SIZE
#define M55_ITCM_S_SIZE                         0
#endif

#define M55_DTCM_S_BASE                         RAM_NS_TO_S(M55C0_DTCM_BASE)
#ifndef M55_DTCM_S_SIZE
#define M55_DTCM_S_SIZE                         0
#endif

#define SYS_RAM_S_BASE                          RAM_S_BASE
#define SYS_RAM_S_SIZE                          RAM_S_SIZE

#endif /* !MAIN_RAM_USE_TCM */

#define SYS_PSRAM_S_BASE                        SYS_PSRAM0_BASE
#define SYS_PSRAM_NC_S_BASE                     SYS_PSRAM0_NC_BASE
#ifndef PSRAM_S_SIZE
#define PSRAM_S_SIZE                            0
#endif
#define SYS_PSRAM_NS_BASE                       (SYS_PSRAM0_BASE + PSRAM_S_SIZE)
#define SYS_PSRAM_NC_NS_BASE                    (SYS_PSRAM0_NC_BASE + PSRAM_S_SIZE)
#define SYS_PSRAM_NS_SIZE                       (PSRAM_SIZE - PSRAM_S_SIZE)

#ifndef FLASH_S_SIZE
#define FLASH_S_SIZE                            0x00040000
#endif

#if ((RAM_S_SIZE) & (0x10000-1))
#error "RAM_S_SIZE should be 0x10000 aligned"
#endif
#if ((RAMX_S_SIZE) & (0x10000-1))
#error "RAMX_S_SIZE should be 0x10000 aligned"
#endif
#if ((PSRAM_S_SIZE) & (0x40000-1))
#error "PSRAM_S_SIZE should be 0x40000 aligned"
#endif
#if (FLASH_S_SIZE & (0x40000-1))
#error "FLASH_S_SIZE should be 0x40000 aligned"
#endif
#if (APSRAM_S_SIZE & (0x40000-1))
#error "FLASH_S_SIZE should be 0x40000 aligned"
#endif

#if defined(ARM_CMSE)
#ifndef NS_APP_START_OFFSET
#define NS_APP_START_OFFSET                     (FLASH_S_SIZE)
#endif
#ifndef FLASH_REGION_SIZE
#define FLASH_REGION_SIZE                       FLASH_S_SIZE
#endif
#endif /* ARM_CMSE */
#else // !(ARM_CMSE || ARM_CMNS)
#define RAM_S_BASE                              RAM_NS_TO_S(RAM_NORM_BASE)
#define RAM_S_SIZE                              RAM_NORM_SIZE
#define RAMX_S_BASE                             RAM_NS_TO_S(RAMX_NORM_BASE)
#define RAMX_S_SIZE                             RAMX_NORM_SIZE
#define SYS_PSRAM_S_BASE                        SYS_PSRAM0_BASE
#define SYS_PSRAM_NC_S_BASE                     SYS_PSRAM0_NC_BASE

#define RAM_NS_BASE                             RAM_S_TO_NS(RAM_NORM_BASE)
#define RAM_NS_SIZE                             RAM_NORM_SIZE
#define RAMX_NS_BASE                            RAM_S_TO_NS(RAMX_NORM_BASE)
#define RAMX_NS_SIZE                            RAMX_NORM_SIZE
#define SYS_PSRAM_NS_BASE                       SYS_PSRAM0_BASE
#define SYS_PSRAM_NC_NS_BASE                    SYS_PSRAM0_NC_BASE
#endif // !(ARM_CMSE || ARM_CMNS)

#ifdef PROGRAMMER_LOAD_RAM
#ifndef MAIN_RAM_USE_TCM
#error "PROGRAMMER_LOAD_RAM requires MAIN_RAM_USE_TCM"
#endif
#define RAM_BASE                                M55CX_SYS_RAM_BASE
#define RAM_SIZE                                M55CX_SYS_RAM_SIZE
#define RAMX_BASE                               RAM_BASE
#define RAMX_SIZE                               RAM_SIZE
#define LOAD_RAM_BASE                           RAM_NS_TO_S(M55CX_ITCM_BASE)
#define LOAD_RAM_SIZE                           M55CX_ITCM_SIZE
#define PSRAM_BASE                              SYS_PSRAM_S_BASE
#define PSRAM_NC_BASE                           SYS_PSRAM_NC_S_BASE
#define PSRAMX_BASE                             SYS_PSRAM_S_BASE
#define PSRAMX_NC_BASE                          SYS_PSRAM_NC_S_BASE
#define PSRAM_REGION_SIZE                       PSRAM_S_SIZE
#elif defined(NO_TRUSTZONE) || defined(ARM_CMNS) || \
        !(defined(ARM_CMSE) || defined(ROM_BUILD) || defined(PROGRAMMER))
#define RAM_BASE                                RAM_NS_BASE
#define RAM_SIZE                                RAM_NS_SIZE
#define RAMX_BASE                               RAMX_NS_BASE
#define RAMX_SIZE                               RAMX_NS_SIZE
#define PSRAM_BASE                              SYS_PSRAM_NS_BASE
#define PSRAM_NC_BASE                           SYS_PSRAM_NC_NS_BASE
#define PSRAMX_BASE                             SYS_PSRAM_NS_BASE
#define PSRAMX_NC_BASE                          SYS_PSRAM_NC_NS_BASE
#ifdef SYS_PSRAM_NS_SIZE
#ifndef PSRAM_REGION_SIZE
#define PSRAM_REGION_SIZE                       SYS_PSRAM_NS_SIZE
#endif
#endif
#else
#define RAM_BASE                                RAM_S_BASE
#define RAM_SIZE                                RAM_S_SIZE
#define RAMX_BASE                               RAMX_S_BASE
#define RAMX_SIZE                               RAMX_S_SIZE
#define PSRAM_BASE                              SYS_PSRAM_S_BASE
#define PSRAM_NC_BASE                           SYS_PSRAM_NC_S_BASE
#define PSRAMX_BASE                             SYS_PSRAM_S_BASE
#define PSRAMX_NC_BASE                          SYS_PSRAM_NC_S_BASE
#ifndef PSRAM_REGION_SIZE
#define PSRAM_REGION_SIZE                       PSRAM_S_SIZE
#endif
#endif

#ifdef RAM_EXTRA0_NORM_BASE
#define RAM_EXTRA0_BASE                         RAM_EXTRA0_NORM_BASE
#define RAM_EXTRA0_SIZE                         RAM_EXTRA0_NORM_SIZE
#endif
#ifdef RAM_EXTRA1_NORM_BASE
#define RAM_EXTRA1_BASE                         RAM_EXTRA1_NORM_BASE
#define RAM_EXTRA1_SIZE                         RAM_EXTRA1_NORM_SIZE
#endif

#ifdef CHIP_SUBSYS_M55C1
#if (M55C1_AON_RAM_SIZE > 0)
#define AON_MAILBOX_BASE                        M55C1_AON_RAM_BASE
#define AON_MAILBOX_SIZE                        M55C1_AON_RAM_SIZE
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#if (M55C2_AON_RAM_SIZE > 0)
#define AON_MAILBOX_BASE                        M55C2_AON_RAM_BASE
#define AON_MAILBOX_SIZE                        M55C2_AON_RAM_SIZE
#endif
#elif defined(CHIP_SUBSYS_M55C3)
#if (M55C3_AON_RAM_SIZE > 0)
#define AON_MAILBOX_BASE                        M55C3_AON_RAM_BASE
#define AON_MAILBOX_SIZE                        M55C3_AON_RAM_SIZE
#endif
#else
#if (M55C0_AON_RAM_SIZE > 0)
#define AON_MAILBOX_BASE                        M55C0_AON_RAM_BASE
#define AON_MAILBOX_SIZE                        M55C0_AON_RAM_SIZE
#endif
#endif

/* To program SYS flash images */
#define FLASH_BASE                              SYS_FLASH0_BASE
#define FLASH_NC_BASE                           SYS_FLASH0_NC_BASE
#define FLASHX_BASE                             SYS_FLASH0_BASE
#define FLASHX_NC_BASE                          SYS_FLASH0_NC_BASE

#define FLASH1_BASE                             SYS_FLASH1_BASE
#define FLASH1_NC_BASE                          SYS_FLASH1_NC_BASE
#define FLASH1X_BASE                            SYS_FLASH1_BASE
#define FLASH1X_NC_BASE                         SYS_FLASH1_NC_BASE

#define FLASH2_BASE                             SYS_FLASH2_BASE
#define FLASH2_NC_BASE                          SYS_FLASH2_NC_BASE
#define FLASH2X_BASE                            SYS_FLASH2_BASE
#define FLASH2X_NC_BASE                         SYS_FLASH2_NC_BASE

#define NOMINAL_FLASH_CTRL_BASE                 SYS_FLASH0_CTRL_BASE
#define NOMINAL_SEC_FLASH_CTRL_BASE             RAM_NS_TO_S(SYS_FLASH0_CTRL_BASE)
#define NOMINAL_FLASH1_CTRL_BASE                SYS_FLASH1_CTRL_BASE
#define NOMINAL_FLASH2_CTRL_BASE                SYS_FLASH2_CTRL_BASE

#define USB_BASE                                SYS_USB_BASE
#define EMMC0_BASE                              SYS_EMMC0_BASE
#define SEDMA_BASE                              SYS_SEDMA_BASE
#define SDMMC0_BASE                             SYS_SDMMC_BASE
#define SDMMC1_BASE                             SYS_SDMMC1_BASE
#define SHANHAI_BASE                            SYS_SHANHAI_BASE
#define GAMU_VMEM_BASE                          SYS_GMMU0_BASE
#define GAMU_VMEM_NC_BASE                       SYS_GMMU0_NC_BASE
#define SDIO_DEVICE_BASE                        SYS_SDIO_DEVICE_BASE

#ifdef CHIP_SUBSYS_M55C1
#ifdef M55C1_AS_MAIN_MCU
#define WDT_BASE                                AON_WDT_BASE
#else
#define WDT_BASE                                SYS_WDT2_BASE
#endif
#define TIMER0_BASE                             AON_TIMER1_BASE
#define TIMER1_BASE                             SYS_TIMER1_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              0
#define FAST_TIMER_SUB_ID_WITH_IRQ              0
#elif defined(CHIP_SUBSYS_M55C2)
#define WDT_BASE                                SYS_WDT3_BASE
#define TIMER0_BASE                             AON_TIMER2_BASE
#define TIMER1_BASE                             SYS_TIMER2_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              0
#define FAST_TIMER_SUB_ID_WITH_IRQ              0
#elif defined(CHIP_SUBSYS_M55C3)
#define WDT_BASE                                SYS_WDT4_BASE
#define TIMER0_BASE                             AON_TIMER2_BASE
#define TIMER1_BASE                             SYS_TIMER2_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              1
#define FAST_TIMER_SUB_ID_WITH_IRQ              1
#else
#ifdef M55C1_AS_MAIN_MCU
#define WDT_BASE                                SYS_WDT0_BASE
#else
#define WDT_BASE                                AON_WDT_BASE
#endif
#define TIMER0_BASE                             AON_TIMER0_BASE
#define TIMER1_BASE                             SYS_TIMER0_BASE
#ifdef ARM_CMSE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              0
#define FAST_TIMER_SUB_ID_WITH_IRQ              0
#else
#define SLOW_TIMER_SUB_ID_WITH_IRQ              1
#define FAST_TIMER_SUB_ID_WITH_IRQ              1
#endif
#endif
#define I2C0_BASE                               SYS_I2C0_BASE
#define I2C1_BASE                               SYS_I2C1_BASE
#define I2C2_BASE                               SYS_I2C2_BASE
#define I2C3_BASE                               SYS_I2C3_BASE
#define I2C4_BASE                               SYS_I2C4_BASE
#define I3C0_BASE                               SYS_I3C_BASE
#define SPI_BASE                                SYS_SPI_BASE
#define SPILCD_BASE                             SYS_SPILCD_BASE
#define SPI2_BASE                               SYS_SPI2_BASE
#define SPI3_BASE                               SYS_SPI3_BASE
#define ISPI_BASE                               SYS_ISPI_BASE
#define UART0_BASE                              SYS_UART0_BASE
#define UART1_BASE                              SYS_UART1_BASE
#define UART2_BASE                              SYS_UART2_BASE
#define UART3_BASE                              SYS_UART3_BASE
#define I2S0_BASE                               SYS_I2S0_BASE
#define I2S1_BASE                               SYS_I2S1_BASE
#define SPDIF0_BASE                             SYS_SPDIF0_BASE
#define GPIO_BASE                               AON_GPIO0_BASE
#define GPIO1_BASE                              AON_GPIO1_BASE
#define SPICAM0_BASE                            SYS_CAMSPI_BASE
#ifndef ARM_CMNS
#define SEC_ENG_BASE                            SYS_SEC_ENG_BASE
#endif
#define TZC_BASE                                SYS_TZC_BASE
#define BTPCM_BASE                              SYS_BTPCM_BASE
#define CRC_BASE                                SYS_CRC_BASE
#define CHECKSUM_BASE                           SYS_CHECKSUM_BASE
#define BTDUMP_BASE                             SYS_BTDUMP_BASE
#define PWM_BASE                                SYS_PWM_BASE
#define CPUDUMP_BASE                            SYS_CPUDUMP_BASE
#define CVA0_BASE                               HP_CVA0_BASE
#define CVA1_BASE                               HP_CVA1_BASE
#define U55_BASE                                HP_U55_BASE

#if defined(NO_TRUSTZONE) || defined(ARM_CMNS) || \
        !(defined(ARM_CMSE) || defined(ROM_BUILD) || defined(PROGRAMMER))
#define FLASH_CTRL_BASE                         NOMINAL_FLASH_CTRL_BASE
#else
#define FLASH_CTRL_BASE                         NOMINAL_SEC_FLASH_CTRL_BASE
#endif
#ifdef NOMINAL_FLASH1_CTRL_BASE
#define FLASH1_CTRL_BASE                        NOMINAL_FLASH1_CTRL_BASE
#endif
#ifdef NOMINAL_FLASH2_CTRL_BASE
#define FLASH2_CTRL_BASE                        NOMINAL_FLASH2_CTRL_BASE
#endif

#ifdef CHIP_SUBSYS_M55C1
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
#define DMA0_BASE                               SYS_DMA0_BASE
#define DMA1_BASE                               SYS_DMA1_BASE
#else
#define DMA0_BASE                               SYS_DMA2_BASE
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#define DMA0_BASE                               SYS_DMA3_BASE
#elif defined(CHIP_SUBSYS_M55C3)
#define DMA0_BASE                               SYS_DMA4_BASE
#else  // CHIP_SUBSYS_M55C0
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
#define DMA0_BASE                               SYS_DMA2_BASE
#else
#define DMA0_BASE                               SYS_DMA0_BASE
#define DMA1_BASE                               SYS_DMA1_BASE
#endif
#endif

/*HIFI use SYS_DMA2_BASE */

/* For module features */
#define PAGE_SPY_HAS_IRQ
#define CPU_TO_DEV_ADDR_REMAP
#define EMMC0_HAS_PHY
#define DMA_FIFO_SIZE                           64

#define AHB_DMA_MULTI_MASTER
/* #define AHB_DMA_WRITE_EARLY_RESP */

/* #define L1CACHE_API_CTRL_L2CACHE */

#define BTC_INTERSYS_DATA_RELAY

/* MPU table */

#ifdef RAM_NC_BASE
#define MPU_RAM_NC_ENTRY                        \
    { SYS_RAM_C_TO_NC(M55CX_SYS_RAM_BASE), M55CX_SYS_RAM_SIZE, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, },
#else
#define MPU_RAM_NC_ENTRY
#endif

/* TODO: Generate mpu table for:
   (1) NO_MPU_DEFAULT_MAP
   (2) ARM_CMSE
   (3) ARM_CMNS
*/
#define MPU_RAM_NORMAL_CODE                     \
    { RAM_S_TO_NS(ROM_BASE), (M55CX_ITCM_END - RAM_S_TO_NS(ROM_BASE)), MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_THROUGH, },
#define MPU_RAM_NORMAL_DATA                     \
    { RAM_S_TO_NS(M55CX_MIN_DTCM_BASE), (SYS_RAM_END - RAM_S_TO_NS(M55CX_MIN_DTCM_BASE)), MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, },

#define  ZERO_ADDR_ENTRY                        \
    /* using two overlaped region to simu no access */ \
    { 0, 0x020000, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, }, \
    { 0, 0x020000, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, },

#define MPU_INIT_TABLE                          \
    ZERO_ADDR_ENTRY \
    MPU_RAM_NC_ENTRY \
    /* Cached code and data */ \
    /* { 0x00000000, 0x20000000, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, */ \
    /* Uncached data */ \
    /* { 0x20000000, 0x20000000, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, }, */ \
    /* BT RAM */ \
    { BT_RAM_BASE, BT_RAM_SIZE, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, }, \
    /* BT EXCH RAM */ \
    { BT_EXCH_MEM_BASE, BT_EXCH_MEM_SIZE, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, }, \

#ifdef __cplusplus
}
#endif

#endif
