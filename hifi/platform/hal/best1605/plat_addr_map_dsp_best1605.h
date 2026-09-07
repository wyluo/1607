/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __PLAT_ADDR_MAP_DSP_BEST1605_H__
#define __PLAT_ADDR_MAP_DSP_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MAIN_RAM_USE_SYS_RAM
#define MAIN_RAM_USE_TCM
#endif

#ifdef MAIN_RAM_USE_TCM
#define RAM0_BASE                               HIFI4_DTCM_BASE
#define RAM0_SIZE                               HIFI4_DTCM_SIZE

#define RAMX0_BASE                              RAMX_BASE
#define RAMX0_SIZE                              RAMX_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NORM_BASE                           HIFI4_DTCM_BASE
#ifdef BTH_AS_MAIN_MCU
#define RAM_NORM_SIZE                           (HIFI4_MAILBOX_BASE - RAM_NORM_BASE)
#else
#define RAM_NORM_SIZE                           (HIFI4_DTCM_SIZE - HIFI4_MAILBOX_SIZE)
#endif
#define RAMX_NORM_BASE                          HIFI4_ITCM_BASE
#define RAMX_NORM_SIZE                          HIFI4_ITCM_SIZE

#define EXTRA_RAM0_NORM_BASE                    HIFI4_SYS_RAM_BASE
#define EXTRA_RAM0_NORM_SIZE                    HIFI4_SYS_RAM_SIZE

#else // !MAIN_RAM_USE_TCM
#define RAM0_BASE                               HIFI4_SYS_RAM_BASE
#define RAM0_SIZE                               HIFI4_SYS_RAM_SIZE

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#define RAM_NC_BASE                             (RAM_NORM_BASE + RAM_NORM_SIZE)
#define RAM_NC_TOTAL_SIZE                       0x00004000
#ifdef BTH_AS_MAIN_MCU
#define RAM_NC_SIZE                             (RAM_NC_TOTAL_SIZE - HIFI4_MAILBOX_SIZE)
#else
#define RAM_NC_SIZE                             RAM_NC_TOTAL_SIZE
#endif

#define RAM_NORM_BASE                           HIFI4_SYS_RAM_BASE
#define RAM_NORM_SIZE                           (HIFI4_MAILBOX_BASE - RAM_NORM_BASE)
#define RAMX_NORM_BASE                          RAM_NORM_BASE
#define RAMX_NORM_SIZE                          RAM_NORM_SIZE

#define EXTRA_RAM0_NORM_BASE                    HIFI4_ITCM_BASE
#define EXTRA_RAM0_NORM_SIZE                    HIFI4_ITCM_SIZE

#define EXTRA_RAM1_NORM_BASE                    HIFI4_DTCM_BASE
#define EXTRA_RAM1_NORM_SIZE                    HIFI4_DTCM_SIZE

#endif // !MAIN_RAM_USE_TCM

#define RAM_BASE                                RAM_NORM_BASE
#define RAM_SIZE                                RAM_NORM_SIZE
#define RAMX_BASE                               RAMX_NORM_BASE
#define RAMX_SIZE                               RAMX_NORM_SIZE
#ifdef APSRAM_USE_PSRAM_CFG
#define PSRAM_BASE                              SYS_APSRAM_BASE
#define PSRAM_NC_BASE                           SYS_APSRAM_NC_BASE
#define PSRAM_END                               SYS_APSRAM_END
#define PSRAMX_BASE                             SYS_APSRAM_BASE
#define PSRAMX_NC_BASE                          SYS_APSRAM_NC_BASE
#define PSRAMX_END                              SYS_APSRAMX_END
#else
#define PSRAM_BASE                              SYS_PSRAM_BASE
#define PSRAM_NC_BASE                           SYS_PSRAM_NC_BASE
#define PSRAM_END                               SYS_PSRAM_END
#define PSRAMX_BASE                             SYS_PSRAM_BASE
#define PSRAMX_NC_BASE                          SYS_PSRAM_NC_BASE
#define PSRAMX_END                              SYS_PSRAMX_END
#endif
#ifndef PSRAM_REGION_SIZE
#define PSRAM_REGION_SIZE                       0
#endif

#define EXTRA_RAM0_BASE                         EXTRA_RAM0_NORM_BASE
#define EXTRA_RAM0_SIZE                         EXTRA_RAM0_NORM_SIZE
#ifdef EXTRA_RAM1_NORM_BASE
#define EXTRA_RAM1_BASE                         EXTRA_RAM1_NORM_BASE
#define EXTRA_RAM1_SIZE                         EXTRA_RAM1_NORM_SIZE
#endif

/* RAM config */

#define HIFI4_SRAM_BASE                         HIFI4_SYS_RAM_BASE
#define HIFI4_SRAM_SIZE                         HIFI4_SYS_RAM_SIZE /*(HIFI4_SYS_RAM_SIZE - RAM_NC_TOTAL_SIZE)*/

#define HIFI4_SRAM_NC_BASE                      (HIFI4_SRAM_BASE & ~(0x20000000))

#define HIFI4_SRAM_END                          SYS_RAM_END

#define HIFI4_MIN_SRAM_BASE                     SYS_RAM0_BASE
#define HIFI4_MAX_SRAM_BASE                     (SYS_MAX_RAM_BASE)
#define HIFI4_MIN_SRAM_SIZE                     SYS_MIN_RAM_SIZE
#define HIFI4_MAX_SRAM_SIZE                     SYS_MAX_RAM_SIZE


#define WDT_BASE                                SYS_WDT_BASE
#define TIMER0_BASE                             AON_TIMER1_BASE
#define TIMER1_BASE                             SYS_TIMER2_BASE
#define TIMER2_BASE                             SYS_TIMER3_BASE

#define SPI0_BASE                               SYS_SPI_BASE
#define SPI1_BASE                               SYS_SPILCD_BASE
#define ISPI_BASE                               SYS_ISPI_BASE
#define UART0_BASE                              SYS_UART0_BASE
#define UART1_BASE                              SYS_UART1_BASE
#define I2S0_BASE                               SYS_I2S0_BASE
#define I2S1_BASE                               SYS_I2S1_BASE
#define IOMUX_BASE                              SYS_IOMUX_BASE
#define IRQ_CTRL_BASE                           SYS_IRQ_CTRL_BASE
#define BTPCM_BASE                              SYS_BTPCM_BASE
#define SPDIF0_BASE                             SYS_SPDIF0_BASE

#ifdef BTH_AS_MAIN_MCU
#define FLASH_BASE                              (BTH_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASH_NC_BASE                           (BTH_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_BASE                             (BTH_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_NC_BASE                          (BTH_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#else // !BTH_AS_MAIN_MCU
#define FLASH_BASE                              (SYS_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASH_NC_BASE                           (SYS_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_BASE                             (SYS_FLASH_BASE + DSP_LOGIC_SROM_BASE_OFFSET)
#define FLASHX_NC_BASE                          (SYS_FLASH_NC_BASE + DSP_LOGIC_SROM_BASE_OFFSET)

#endif // !BTH_AS_MAIN_MCU

#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
#define AUDMA_BASE                              SYS_AUDMA_BASE
#else
#define AUDMA_BASE                              SYS_AUDMA_BASE
#define GPDMA_BASE                              SYS_GPDMA_BASE
#endif

/* For boot struct version */
#define SECURE_BOOT_VER                         5

#define SLOW_TIMER_SUB_ID_WITH_IRQ              0

#if XCHAL_HAVE_MPU
#include <xtensa/hal.h>

#ifndef BTH_AS_MAIN_MCU
#define PSRAM_MPU_ENTRY \
    XTHAL_MPU_ENTRY(PSRAM_NC_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(PSRAM_BASE,             1, XTHAL_AR_RWXrwx, XTHAL_MEM_WRITEBACK), \
    XTHAL_MPU_ENTRY(PSRAM_END,              1, XTHAL_AR_RWrw, XTHAL_MEM_DEVICE),
#else
#define PSRAM_MPU_ENTRY \
    XTHAL_MPU_ENTRY(PSRAM_NC_BASE,          1, XTHAL_AR_NONE, XTHAL_MEM_DEVICE), \
    XTHAL_MPU_ENTRY(PSRAM_END,              1, XTHAL_AR_RWrw, XTHAL_MEM_DEVICE),
#endif


#define MPU_INIT_TABLE                          \
    /* DSP-ITCM */ \
    XTHAL_MPU_ENTRY(HIFI4_MIN_ITCM_BASE,        1, XTHAL_AR_RWXrwx, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(HIFI4_ITCM_END,             1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* M55-DTCM */ \
    XTHAL_MPU_ENTRY(M55_MIN_DTCM_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(M55_DTCM_END,               1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* SYS RAM */ \
    XTHAL_MPU_ENTRY(SYS_MIN_RAM_BASE,           1, XTHAL_AR_RWXrwx, XTHAL_MEM_WRITEBACK), \
    XTHAL_MPU_ENTRY(SYS_RAM_END,                1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* BTH RAM, SENS RAM, DSP-DTCM */ \
    XTHAL_MPU_ENTRY(BTH_MIN_RAM_BASE,           1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(HIFI4_DTCM_END,             1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* SYS FLASH NC */ \
    XTHAL_MPU_ENTRY(SYS_FLASH_NC_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(SYS_FLASH_BASE,             1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* BTH FLASH NC */ \
    XTHAL_MPU_ENTRY(BTH_FLASH_NC_BASE,          1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(BTH_FLASH_BASE,             1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* SYS PSRAM NC */ \
    PSRAM_MPU_ENTRY \
    /* BT RAM */ \
    XTHAL_MPU_ENTRY(BT_RAM_BASE,                1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(BT_RAM_BASE + BT_RAM_SIZE,  1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    /* BT EXCH RAM */ \
    XTHAL_MPU_ENTRY(BT_EXCH_MEM_BASE,           1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE), \
    XTHAL_MPU_ENTRY(BT_EXCH_MEM_BASE + BT_EXCH_MEM_SIZE, 1, XTHAL_AR_RWrw, XTHAL_MEM_NON_CACHEABLE),
#endif

#ifdef __cplusplus
}
#endif

#endif
