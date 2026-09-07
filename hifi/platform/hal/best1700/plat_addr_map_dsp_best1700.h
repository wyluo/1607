/***************************************************************************
 *
 * Copyright 2020-2023 BES.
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
#ifndef __PLAT_ADDR_MAP_DSP_BEST1700_H__
#define __PLAT_ADDR_MAP_DSP_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_TCM
#endif

#define HIFI4_ITCM_BASE                         HIFI4C0_ITCM_BASE
#define HIFI4_ITCM_SIZE                         HIFI4C0_ITCM_SIZE
#define HIFI4_DTCM_BASE                         HIFI4C0_DTCM_BASE
#define HIFI4_DTCM_SIZE                         HIFI4C0_DTCM_SIZE
#define HIFI4_SYS_RAM_BASE                      HIFI4C0_SYS_RAM_BASE
#define HIFI4_SYS_RAM_SIZE                      HIFI4C0_SYS_RAM_SIZE
#define HIFI4_MAILBOX_BASE                      SYS_HIFI4C0_MAILBOX_BASE
#define HIFI4_MAILBOX_SIZE                      SYS_HIFI4C0_MAILBOX_SIZE

/* For compatibility */
#define BTH_MAILBOX_BASE                        BTHC0_MAILBOX_BASE
#define BTH_MAILBOX_SIZE                        BTHC0_MAILBOX_SIZE

#ifdef MAIN_RAM_USE_TCM
#define RAM0_BASE                               HIFI4_DTCM_BASE
#define RAM0_SIZE                               HIFI4_DTCM_SIZE

#define RAMX0_BASE                              RAMX_BASE
#define RAMX0_SIZE                              RAMX_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NORM_BASE                           HIFI4_DTCM_BASE
#define RAM_NORM_SIZE                           (HIFI4_DTCM_SIZE - HIFI4_MAILBOX_SIZE)
#define RAMX_NORM_BASE                          HIFI4_ITCM_BASE
#define RAMX_NORM_SIZE                          HIFI4_ITCM_SIZE

#define RAM_EXTRA0_NORM_BASE                    HIFI4_SYS_RAM_BASE
#define RAM_EXTRA0_NORM_SIZE                    HIFI4_SYS_RAM_SIZE

#else // !MAIN_RAM_USE_TCM
#define RAM0_BASE                               HIFI4_SYS_RAM_BASE
#define RAM0_SIZE                               HIFI4_SYS_RAM_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NC_BASE                             SYS_RAM_C_TO_NC(RAM_NORM_BASE + RAM_NORM_SIZE)
#define RAM_NC_TOTAL_SIZE                       0x00004000
#define RAM_NC_SIZE                             (RAM_NC_TOTAL_SIZE - HIFI4_MAILBOX_SIZE)

#define RAM_NORM_BASE                           HIFI4_SYS_RAM_BASE
#define RAM_NORM_SIZE                           (HIFI4_SYS_RAM_SIZE - RAM_NC_TOTAL_SIZE)
#define RAMX_NORM_BASE                          RAM_NORM_BASE
#define RAMX_NORM_SIZE                          RAM_NORM_SIZE

#define RAM_EXTRA0_NORM_BASE                    HIFI4_ITCM_BASE
#define RAM_EXTRA0_NORM_SIZE                    HIFI4_ITCM_SIZE

#define RAM_EXTRA1_NORM_BASE                    HIFI4_DTCM_BASE
#define RAM_EXTRA1_NORM_SIZE                    HIFI4_DTCM_SIZE

#endif // !MAIN_RAM_USE_TCM

#define RAM_NS_BASE                             RAM_S_TO_NS(RAM_NORM_BASE)
#define RAM_NS_SIZE                             RAM_NORM_SIZE
#define RAMX_NS_BASE                            RAM_S_TO_NS(RAMX_NORM_BASE)
#define RAMX_NS_SIZE                            RAMX_NORM_SIZE
#define SYS_PSRAM_NS_BASE                       SYS_PSRAM0_BASE
#define SYS_PSRAM_NC_NS_BASE                    SYS_PSRAM0_NC_BASE

#define RAM_BASE                                RAM_NS_BASE
#define RAM_SIZE                                RAM_NS_SIZE
#define RAMX_BASE                               RAMX_NS_BASE
#define RAMX_SIZE                               RAMX_NS_SIZE
#define PSRAM_BASE                              SYS_PSRAM_NS_BASE
#define PSRAM_NC_BASE                           SYS_PSRAM_NC_NS_BASE
#define PSRAMX_BASE                             SYS_PSRAM_NS_BASE
#define PSRAMX_NC_BASE                          SYS_PSRAM_NC_NS_BASE
#ifdef SYS_PSRAM_NS_SIZE
#define PSRAM_REGION_SIZE                       SYS_PSRAM_NS_SIZE
#endif

#define RAM_EXTRA0_BASE                         RAM_EXTRA0_NORM_BASE
#define RAM_EXTRA0_SIZE                         RAM_EXTRA0_NORM_SIZE
#ifdef RAM_EXTRA1_NORM_BASE
#define RAM_EXTRA1_BASE                         RAM_EXTRA1_NORM_BASE
#define RAM_EXTRA1_SIZE                         RAM_EXTRA1_NORM_SIZE
#endif

#if (HIFI4C0_AON_RAM_SIZE > 0)
#define AON_MAILBOX_BASE                        HIFI4C0_AON_RAM_BASE
#define AON_MAILBOX_SIZE                        HIFI4C0_AON_RAM_SIZE
#endif

#ifdef BTH_AS_MAIN_MCU
#define FLASH_BASE                              (BTH_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASH_NC_BASE                           (BTH_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_BASE                             (BTH_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_NC_BASE                          (BTH_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)

#define FLASH1_BASE                             SYS_FLASH0_BASE
#define FLASH1_NC_BASE                          SYS_FLASH0_NC_BASE
#define FLASH1X_BASE                            SYS_FLASH0_BASE
#define FLASH1X_NC_BASE                         SYS_FLASH0_NC_BASE

#else
#define FLASH_BASE                              (SYS_FLASH0_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASH_NC_BASE                           (SYS_FLASH0_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_BASE                             (SYS_FLASH0_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_NC_BASE                          (SYS_FLASH0_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)

#define FLASH1_BASE                             BTH_FLASHX_NC_BASE
#define FLASH1_NC_BASE                          BTH_FLASH_NC_BASE
#define FLASH1X_BASE                            BTH_FLASHX_NC_BASE
#define FLASH1X_NC_BASE                         BTH_FLASH_NC_BASE
#endif

#define FLASH2_BASE                             SYS_FLASH1_BASE
#define FLASH2_NC_BASE                          SYS_FLASH1_NC_BASE
#define FLASH2X_BASE                            SYS_FLASH1_BASE
#define FLASH2X_NC_BASE                         SYS_FLASH1_NC_BASE

#define NOMINAL_FLASH_CTRL_BASE                 SYS_FLASH0_CTRL_BASE
#define NOMINAL_SEC_FLASH_CTRL_BASE             RAM_NS_TO_S(SYS_FLASH0_CTRL_BASE)
#define NOMINAL_FLASH1_CTRL_BASE                BTH_FLASH_CTRL_BASE
#define NOMINAL_FLASH2_CTRL_BASE                SYS_FLASH1_CTRL_BASE

#ifndef CHIP_SUBSYS_DSP
#define L2CC0_BASE                              SYS_L2CC0_BASE
#endif

#define USB_BASE                                SYS_USB_BASE
#define EMMC0_BASE                              SYS_EMMC0_BASE
#define SEDMA_BASE                              SYS_SEDMA_BASE
#define SDMMC0_BASE                             SYS_SDMMC_BASE
#define LCDC_BASE                               SYS_LCDC_BASE
#define IMGDMA_BASE                             SYS_IMGDMA_BASE
#define GPU_BASE                                SYS_GPU_BASE
#define PNG_BASE                                SYS_PNG_BASE
#define DSI_BASE                                SYS_DSI0_BASE
#define DSI1_BASE                               SYS_DSI1_BASE
#define FULLMAP_MMU0_BASE                       SYS_MMU_PSRAM0
#define SHANHAI_BASE                            SYS_SHANHAI_BASE
#define GAMU_BASE                               SYS_GMMU0_CTRL_BASE
#define GAMU_VMEM_BASE                          SYS_GMMU0_BASE
#define GAMU_VMEM_NC_BASE                       SYS_GMMU0_NC_BASE
#define WFTSF_BASE                              SYS_WF_TSF_BASE

#define WDT_BASE                                SYS_WDT1_BASE
#define TIMER0_BASE                             AON_TIMER1_BASE
#define TIMER1_BASE                             SYS_TIMER2_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              0
#define FAST_TIMER_SUB_ID_WITH_IRQ              0

#define I2C0_BASE                               SYS_I2C0_BASE
#define I2C1_BASE                               SYS_I2C1_BASE
#define I2C2_BASE                               SYS_I2C2_BASE
#define I2C3_BASE                               SYS_I2C3_BASE
#define I2C4_BASE                               SYS_I2C4_BASE
#define I3C0_BASE                               SYS_I3C_BASE
#define SPI_BASE                                SYS_SPI_BASE
#define SPILCD_BASE                             SYS_SPILCD_BASE
#define ISPI_BASE                               SYS_ISPI_BASE
#define UART0_BASE                              SYS_UART0_BASE
#define UART1_BASE                              SYS_UART1_BASE
#define UART2_BASE                              SYS_UART2_BASE
#define I2S0_BASE                               SYS_I2S0_BASE
#define I2S1_BASE                               SYS_I2S1_BASE
#define SPDIF0_BASE                             SYS_SPDIF0_BASE
#define SCI_BASE                                SYS_SCI_BASE
#define GPIO_BASE                               AON_GPIO0_BASE
#define GPIO1_BASE                              AON_GPIO1_BASE
#define GPIO2_BASE                              AON_GPIO2_BASE
#define SEC_ENG_BASE                            SYS_SEC_ENG_BASE
#define TZC_BASE                                SYS_TZC_BASE
#define BTPCM_BASE                              SYS_BTPCM_BASE
#define CRC_BASE                                SYS_CRC_BASE
#define CHECKSUM_BASE                           SYS_CHECKSUM_BASE
#define JPEG_BASE                               SYS_JPEG_BASE
/*
#define BTDUMP_BASE                             BTH_BTDUMP_BASE
*/
#define PWM_BASE                                SYS_PWM_BASE
#define CPUDUMP_BASE                            SYS_CPUDUMP_BASE
#define QSPI_BASE                               SYS_QSPI_BASE
#define IRQ_CTRL_BASE                           SYS_IRQ_CTRL_BASE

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

#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 3)
#define DMA0_BASE                               SYS_DMA2_BASE
#endif

#define HIFI4_ITCM_BASE                         HIFI4C0_ITCM_BASE
#define HIFI4_ITCM_SIZE                         HIFI4C0_ITCM_SIZE
#define HIFI4_DTCM_BASE                         HIFI4C0_DTCM_BASE
#define HIFI4_DTCM_SIZE                         HIFI4C0_DTCM_SIZE
#define HIFI4_SYS_RAM_BASE                      HIFI4C0_SYS_RAM_BASE
#define HIFI4_SYS_RAM_SIZE                      HIFI4C0_SYS_RAM_SIZE
#define HIFI4_MAILBOX_SIZE                      SYS_HIFI4C0_MAILBOX_SIZE
#define HIFI4_MAILBOX_BASE                      SYS_HIFI4C0_MAILBOX_BASE

#define HIFI4_SRAM_BASE                         HIFI4_SYS_RAM_BASE
#define HIFI4_SRAM_SIZE                         HIFI4_SYS_RAM_SIZE

#define HIFI4_SRAM_NC_BASE                      SYS_RAM_C_TO_NC(HIFI4_SRAM_BASE)

/* For module features */
#define CPU_TO_DEV_ADDR_REMAP
#define DMA_FIFO_SIZE                           64
#if defined(BTH_AS_MAIN_MCU) && defined(DMA0_BASE)
#define DMA_CUST_SET_DMACONFIG
#endif

/* #define AHB_DMA_MULTI_MASTER */
/* #define AHB_DMA_WRITE_EARLY_RESP */

#if XCHAL_HAVE_MPU
#include <xtensa/hal.h>

#define MPU_INIT_TABLE                          \
    /* DSP-ITCM */ \
    XTHAL_MPU_ENTRY(HIFI4_MIN_ITCM_BASE,        1, XTHAL_AR_RWXrwx, XTHAL_MEM_NON_CACHEABLE), \
    /* SYS RAM */ \
    XTHAL_MPU_ENTRY(SYS_MIN_RAM_BASE,           1, XTHAL_AR_RWXrwx, XTHAL_MEM_WRITEBACK), \
    /* SYS FLASH0 */ \
    /* XTHAL_MPU_ENTRY(SYS_FLASH0_BASE,            1, XTHAL_AR_RWXrwx, XTHAL_MEM_WRITEBACK), */ \
    /* SYS PSRAM */ \
    /* XTHAL_MPU_ENTRY(PSRAM_BASE,                 1, XTHAL_AR_RWXrwx, XTHAL_MEM_WRITEBACK), */ \
    /* M55-DTCM, DSP-DTCM, BTH RAM */ \
    XTHAL_MPU_ENTRY(M55_MIN_DTCM_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* BTH FLASH NC */ \
    /* XTHAL_MPU_ENTRY(BTH_FLASH_NC_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), */ \
    /* SYS FLASH0 NC */ \
    /* XTHAL_MPU_ENTRY(SYS_FLASH0_NC_BASE,         1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), */ \
    /* SYS FLASH1 NC */ \
    /* XTHAL_MPU_ENTRY(SYS_FLASH1_NC_BASE,         1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), */ \
    /* SYS PSRAM NC */ \
    /* XTHAL_MPU_ENTRY(PSRAM_NC_BASE,              1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), */ \
    /* BT RAM */ \
    /* XTHAL_MPU_ENTRY(BT_RAM_BASE,                1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), */ \
    XTHAL_MPU_ENTRY(0xE0000000,                 0, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE),
#endif

#ifdef __cplusplus
}
#endif

#endif
