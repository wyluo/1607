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
#ifndef __PLAT_ADDR_MAP_BTH_BEST1700_H__
#define __PLAT_ADDR_MAP_BTH_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#if defined(PROGRAMMER_LOAD_RAM) || defined(ARM_CMSE) || defined(ARM_CMNS)
#define RAM_SECURITY_FLAG                       0x04000000
#endif

#ifdef PROGRAMMER_LOAD_RAM
#define LOAD_RAM_BASE                           RAM_NS_TO_S(M55C0_ITCM_BASE)
#define LOAD_RAM_SIZE                           M55C0_ITCM_SIZE
#endif

#ifdef CHIP_ROLE_CP
#define RAM0_BASE                               BTHC1_RAM_BASE
#define RAM0_SIZE                               BTHC1_RAM_SIZE
#define BTHCORE_MAILBOX_BASE                    BTHC1_MAILBOX_BASE
#else
#define RAM0_BASE                               BTHC0_RAM_BASE
#define RAM0_SIZE                               BTHC0_RAM_SIZE
#define BTHCORE_MAILBOX_BASE                    BTHC0_MAILBOX_BASE
#endif

#define RAM_TOTAL_SIZE                          (RAM0_BASE + RAM0_SIZE - RAM0_BASE)

#if defined(ARM_CMSE) || defined(ARM_CMNS)
#define RAM_S_BASE                              RAM_NS_TO_S(RAM0_BASE)
#define RAM_S_SIZE                              0x00010000

#define RAM_NS_BASE                             RAM_S_TO_NS(RAM_S_BASE + RAM_S_SIZE)
#define RAM_NS_SIZE                             (BTHC0_RAM_SIZE - RAM_S_SIZE)
#define RAMX_NS_BASE                            (RAM_NS_BASE - BTH_RAM0_BASE + BTH_RAMX0_BASE)

#ifndef FLASH_S_SIZE
#define FLASH_S_SIZE                            0x00040000
#endif

#ifdef ARM_CMSE
#ifndef NS_APP_START_OFFSET
#define NS_APP_START_OFFSET                     FLASH_S_SIZE
#endif
#ifndef FLASH_REGION_SIZE
#define FLASH_REGION_SIZE                       FLASH_S_SIZE
#endif

#define RAM_BASE                                RAM_S_BASE
#define RAM_SIZE                                RAM_S_SIZE
#else // !ARM_CMSE
#define RAM_BASE                                RAM_NS_BASE
/* Always reserve mailbox space on BTHC0 (for IPC and BTHC1 sleep ctrl) */
#define RAM_SIZE                                (BTHCORE_MAILBOX_BASE - RAM_BASE)
#endif // !ARM_CMSE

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

#else // !(ARM_CMSE || ARM_CMNS)
#define RAM_BASE                                RAM0_BASE
/* Always reserve mailbox space on BTHC0 (for IPC and BTHC1 sleep ctrl) */
#define RAM_SIZE                                (BTHCORE_MAILBOX_BASE - RAM_BASE)

#endif // !(ARM_CMSE || ARM_CMNS)

#define RAMX_BASE                               (RAM_BASE - BTH_RAM0_BASE + BTH_RAMX0_BASE)

#define FLASH_BASE                              BTH_FLASH_BASE
#define FLASH_NC_BASE                           BTH_FLASH_NC_BASE
#define FLASHX_BASE                             BTH_FLASHX_BASE
#define FLASHX_NC_BASE                          BTH_FLASHX_NC_BASE

#define FLASH1_BASE                             SYS_FLASH0_BASE
#define FLASH1_NC_BASE                          SYS_FLASH0_NC_BASE
#define FLASH1X_BASE                            SYS_FLASH0_BASE
#define FLASH1X_NC_BASE                         SYS_FLASH0_NC_BASE

#define FLASH2_BASE                             SYS_FLASH1_BASE
#define FLASH2_NC_BASE                          SYS_FLASH1_NC_BASE
#define FLASH2X_BASE                            SYS_FLASH1_BASE
#define FLASH2X_NC_BASE                         SYS_FLASH1_NC_BASE

#define WDT_BASE                                AON_WDT_BASE
#define I2C0_BASE                               BTH_I2C0_BASE
#define I2C1_BASE                               BTH_I2C1_BASE
#define I2C2_BASE                               BTH_I2C2_BASE
#define I2C3_BASE                               BTH_I2C3_BASE
#define I2C4_BASE                               BTH_I2C4_BASE
#define I3C0_BASE                               BTH_I3C_BASE
#define ISPI_BASE                               BTH_ISPI_BASE
#define UART0_BASE                              BTH_UART0_BASE
#define UART1_BASE                              BTH_UART1_BASE
#define UART2_BASE                              BTH_UART2_BASE
#define BTPCM_BASE                              BTH_BTPCM_BASE
#define BTDUMP_BASE                             BTH_BTDUMP_BASE
#define I2S0_BASE                               BTH_I2S0_BASE
#define I2S1_BASE                               BTH_I2S1_BASE
#define SPI_BASE                                BTH_SPI_BASE
#define SPILCD_BASE                             BTH_SPILCD_BASE
#define SPDIF0_BASE                             BTH_SPDIF0_BASE

#ifdef CHIP_ROLE_CP
#define ICACHE_CTRL_BASE                        BTH_ICACHECP_CTRL_BASE
#define ICACHE_SIZE                             BTH_ICACHECP_SIZE
#define TIMER0_BASE                             AON_TIMER2_BASE
#define TIMER1_BASE                             BTH_TIMER2_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              1
#define FAST_TIMER_SUB_ID_WITH_IRQ              0
#else
#define DMA0_BASE                               BTH_AUDMA_BASE
#define DMA1_BASE                               BTH_GPDMA_BASE
#define ICACHE_CTRL_BASE                        BTH_ICACHE_CTRL_BASE
#define ICACHE_SIZE                             BTH_ICACHE_SIZE
#ifndef CP_AS_SUBSYS
#define ICACHECP_CTRL_BASE                      BTH_ICACHECP_CTRL_BASE
#define ICACHECP_SIZE                           BTH_ICACHECP_SIZE
#endif
#define TIMER0_BASE                             AON_TIMER2_BASE
#define TIMER1_BASE                             BTH_TIMER0_BASE
#define TIMER2_BASE                             BTH_TIMER1_BASE
#define SLOW_TIMER_SUB_ID_WITH_IRQ              0
#define FAST_TIMER_SUB_ID_WITH_IRQ              0
#endif

#define FLASH_CTRL_BASE                         BTH_FLASH_CTRL_BASE

#define GPIO_BASE                               AON_GPIO0_BASE
#define GPIO1_BASE                              AON_GPIO1_BASE
#define GPIO2_BASE                              AON_GPIO2_BASE
#define PWM_BASE                                BTH_PWM_BASE

#define SENSOR_ENG0_BASE                        BTH_SENSOR_ENG0_BASE
#define SENSOR_ENG1_BASE                        BTH_SENSOR_ENG1_BASE
#define SENSOR_ENG2_BASE                        BTH_SENSOR_ENG2_BASE
#define SENSOR_ENG3_BASE                        BTH_SENSOR_ENG3_BASE

#define WFTSF_BASE                              BTH_WF_TSF_BASE
#define SDMMC0_BASE                             BTH_SDMMC_BASE
#define CPUDUMP_BASE                            BTH_CPUDUMP_BASE

#ifdef BTH_USE_SYS_PERIPH
#ifdef BTH_AS_MAIN_MCU
#define USB_BASE                                SYS_USB_BASE
#define EMMC_BASE                               SYS_EMMC_BASE
#define SEDMA_BASE                              SYS_SEDMA_BASE
#define SEC_ENG_BASE                            SYS_SEC_ENG_BASE
#endif /* BTH_AS_MAIN_MCU */
#endif /* BTH_USE_SYS_PERIPH */

#ifdef BTH_USE_SYS_FLASH
#define FLASH1_CTRL_BASE                        SYS_FLASH0_CTRL_BASE
#define FLASH2_CTRL_BASE                        SYS_FLASH1_CTRL_BASE
#endif

#if defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP)
#define CP_SUBSYS_MAILBOX_BASE                  BTHC1_MAILBOX_BASE
#define CP_SUBSYS_MAILBOX_SIZE                  BTHC1_MAILBOX_SIZE
#elif defined(CP_IN_SAME_EE)
#ifndef RAMCPX_SIZE
#define RAMCPX_SIZE                             (SHR_RAM_BLK_SIZE * 1)
#endif
#define RAMCPX_BASE                             (BTHC1_RAM_BASE - BTH_RAM0_BASE + BTH_RAMX0_BASE)

#ifndef RAMCP_SIZE
#if (BTHC1_RAM_SIZE <= RAMCPX_SIZE)
#error "BTHC1_RAM_SIZE should be larger than RAMCPX_SIZE"
#endif
#define RAMCP_SIZE                              (BTHC1_RAM_SIZE - RAMCPX_SIZE)
#endif
#define RAMCP_BASE                              (BTHC1_RAM_BASE + RAMCPX_SIZE)
#endif

#define DSP_M55_ITCM_BASE                       M55_ITCM_BASE
#define DSP_M55_ITCM_SIZE                       M55_ITCM_SIZE
#define DSP_M55_DTCM_BASE                       M55_DTCM_BASE
#define DSP_M55_DTCM_SIZE                       M55_DTCM_SIZE
#define DSP_M55_SYS_RAM_BASE                    M55_SYS_RAM_BASE
#define DSP_M55_SYS_RAM_SIZE                    M55_SYS_RAM_SIZE
#define DSP_M55_MAILBOX_BASE                    M55_MAILBOX_BASE

#define DSP_M55C1_ITCM_BASE                     M55C1_ITCM_BASE
#define DSP_M55C1_ITCM_SIZE                     M55C1_ITCM_SIZE
#define DSP_M55C1_DTCM_BASE                     M55C1_DTCM_BASE
#define DSP_M55C1_DTCM_SIZE                     M55C1_DTCM_SIZE
#define DSP_M55C1_SYS_RAM_BASE                  M55C1_SYS_RAM_BASE
#define DSP_M55C1_SYS_RAM_SIZE                  M55C1_SYS_RAM_SIZE
#define DSP_M55C1_MAILBOX_BASE                  M55C1_MAILBOX_BASE

/* For module features */
#define PAGE_SPY_HAS_IRQ
#define CP_IPC_MODE_CROSS_DOMAIN
#define CACHE_CTRL_NO_CROSS_ACCESS
#ifdef BTH_AS_MAIN_MCU
#define SUBSYS_CUSTOMIZED_COPY
#endif

/* MPU table */
#define BTH_MPU_RAM_ENTRY                       \
    { BTH_RAMX0_BASE, BTH_MAX_RAM_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    { BTH_RAM0_BASE, BTH_MAX_RAM_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    { AON_RAM_BASE, AON_RAM_SIZE, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, }, \

#define BTH_MPU_FLASH_ENTRY                     \
    { BTH_FLASH_BASE, 0x04000000, MPU_ATTR_READ_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    { BTH_FLASH_NC_BASE, 0x04000000, MPU_ATTR_READ_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    { BTH_FLASHX_BASE, 0x04000000, MPU_ATTR_READ_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    /* { BTH_FLASHX_NC_BASE, 0x04000000, MPU_ATTR_READ_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, */

#define BTH_MPU_DEV_BTC_WIFI_ENTRY              \
    { 0x40000000, 0xA0000000, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, },

#define BTH_MPU_DEV_HIFI_WIFI_ENTRY              \
    { 0x20a00000, 0x000c0000, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK }, \

#define BTH_MPU_DEV_M55_ENTRY              \
    { 0x21300000, 0x000c0000, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK }, \

#define BTH_MPU_DEV_REGS_ENTRY                  \
    { 0x40000000, 0x11000000, MPU_ATTR_READ_WRITE, MEM_ATTR_NORMAL_NON_CACHEABLE, },

#ifdef CP_FLASH_ACCESS
#define BTH_MPU_FLASHCP_ENTRY                   \
    BTH_MPU_FLASH_ENTRY                         \
    { BTH_ICACHECP_CTRL_BASE, 0x00001000, MPU_ATTR_READ_WRITE, MEM_ATTR_DEVICE, }, \
    /* { BTH_ICACHECP_RAM_BASE, BTH_ICACHECP_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_NON_CACHEABLE, }, */
#else
#define BTH_MPU_FLASHCP_ENTRY
#endif

#define CP_MPU_INIT_TABLE                       \
    BTH_MPU_RAM_ENTRY                           \
    BTH_MPU_FLASHCP_ENTRY                       \
    BTH_MPU_DEV_REGS_ENTRY                      \
    { BTH_ICACHECP_CTRL_BASE, 0x00001000, MPU_ATTR_READ_WRITE, MEM_ATTR_DEVICE, },

#ifdef CHIP_ROLE_CP

#define MPU_INIT_TABLE                          CP_MPU_INIT_TABLE

#else /* !CHIP_ROLE_CP */

#ifdef ARM_CMSE
#define BTH_MPU_SEC_RAM_ENTRY                   \
    { BTH_RAMX0_BASE | RAM_SECURITY_FLAG, BTH_MAX_RAM_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, }, \
    { BTH_RAM0_BASE | RAM_SECURITY_FLAG, BTH_MAX_RAM_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_WRITE_BACK, },
#else
#define BTH_MPU_SEC_RAM_ENTRY
#endif

#define MPU_INIT_TABLE                          \
    BTH_MPU_SEC_RAM_ENTRY                       \
    BTH_MPU_RAM_ENTRY                           \
    BTH_MPU_FLASH_ENTRY                         \
    BTH_MPU_DEV_HIFI_WIFI_ENTRY                 \
    BTH_MPU_DEV_M55_ENTRY                       \
    { BTH_ICACHE_CTRL_BASE, 0x00001000, MPU_ATTR_READ_WRITE, MEM_ATTR_DEVICE, }, \
    /* { BTH_ICACHE_RAM_BASE, BTH_ICACHE_SIZE, MPU_ATTR_READ_WRITE_EXEC, MEM_ATTR_NORMAL_NON_CACHEABLE, }, */ \
    BTH_MPU_DEV_BTC_WIFI_ENTRY

#endif /* !CHIP_ROLE_CP */

#ifdef __cplusplus
}
#endif

#endif
