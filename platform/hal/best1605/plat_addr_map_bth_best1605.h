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
#ifndef __PLAT_ADDR_MAP_BTH_BEST1605_H__
#define __PLAT_ADDR_MAP_BTH_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifdef PROGRAMMER_LOAD_RAM
#define RAM_SECURITY_FLAG                       0x04000000
#define LOAD_RAM_BASE                           RAM_NS_TO_S(M55_ITCM_BASE)
#define LOAD_RAM_SIZE                           M55_ITCM_SIZE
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

#define RAM_BASE                                RAM0_BASE
/* Always reserve mailbox space on BTHC0 (for IPC and BTHC1 sleep ctrl) */
#define RAM_SIZE                                (BTHCORE_MAILBOX_BASE - RAM_BASE)

#define RAMX_BASE                               (RAM_BASE - BTH_RAM0_BASE + BTH_RAMX0_BASE)

#ifdef ALT_BOOT_FLASH
/* NOTE: Only switch flash address space and not to touch the flash controller */
#define FLASH_BASE                              SYS_FLASH_BASE
#define FLASH_NC_BASE                           SYS_FLASH_NC_BASE
#define FLASHX_BASE                             SYS_FLASHX_BASE
#define FLASHX_NC_BASE                          SYS_FLASHX_NC_BASE

#define FLASH1_BASE                             BTH_FLASH_BASE
#define FLASH1_NC_BASE                          BTH_FLASH_NC_BASE
#define FLASH1X_BASE                            BTH_FLASHX_BASE
#define FLASH1X_NC_BASE                         BTH_FLASHX_NC_BASE
#else
#define FLASH_BASE                              BTH_FLASH_BASE
#define FLASH_NC_BASE                           BTH_FLASH_NC_BASE
#define FLASHX_BASE                             BTH_FLASHX_BASE
#define FLASHX_NC_BASE                          BTH_FLASHX_NC_BASE

#define FLASH1_BASE                             SYS_FLASH_BASE
#define FLASH1_NC_BASE                          SYS_FLASH_NC_BASE
#define FLASH1X_BASE                            SYS_FLASHX_BASE
#define FLASH1X_NC_BASE                         SYS_FLASHX_NC_BASE
#endif

#define WDT_BASE                                AON_WDT_BASE
#define TIMER0_BASE                             AON_TIMER0_BASE
#define TIMER1_BASE                             BTH_TIMER0_BASE
#define TIMER2_BASE                             BTH_TIMER1_BASE
#define I2C0_BASE                               BTH_I2C0_BASE
#define I2C1_BASE                               BTH_I2C1_BASE
#define I2C2_BASE                               BTH_I2C2_BASE
#define I2C3_BASE                               BTH_I2C3_BASE
#define I2C4_BASE                               BTH_I2C4_BASE
#define ISPI_BASE                               BTH_ISPI_BASE
#define SPI_BASE                                BTH_SPI_BASE
#define SPILCD_BASE                             BTH_SPILCD_BASE
#define SPIDPD_BASE                             BTH_SPIDPD_BASE
#define UART0_BASE                              BTH_UART0_BASE
#define UART1_BASE                              BTH_UART1_BASE
#define UART2_BASE                              BTH_UART2_BASE
#define I2S0_BASE                               BTH_I2S0_BASE
#define I2S1_BASE                               BTH_I2S1_BASE
#define BTPCM_BASE                              BTH_BTPCM_BASE
#define BTDUMP_BASE                             BTH_BTDUMP_BASE
#define CPUDUMP_BASE                            BTH_CPUDUMP_BASE

#define ICACHE_CTRL_BASE                        BTH_ICACHE_CTRL_BASE
#define ICACHE_SIZE                             BTH_ICACHE_SIZE

#define GPIO_BASE                               AON_GPIO_BASE
#define GPIO1_BASE                              AON_GPIO1_BASE
#define GPIO2_BASE                              AON_GPIO2_BASE
#define PWM_BASE                                AON_PWM_BASE

#define FLASH_CTRL_BASE                         BTH_FLASH_CTRL_BASE
#define AUDMA_BASE                              BTH_AUDMA_BASE
#define GPDMA_BASE                              BTH_GPDMA_BASE

#ifdef BTH_USE_SYS_PERIPH
#define SDMMC0_BASE                             SYS_SDMMC0_BASE

#ifdef BTH_AS_MAIN_MCU
#define USB_BASE                                SYS_USB_BASE
#define SEDMA_BASE                              SYS_SEDMA_BASE

#define TRNG_BASE                               SYS_TRNG_BASE
#define SPDIF0_BASE                             SYS_SPDIF0_BASE
#define SEC_ENG_BASE                            SYS_SEC_ENG_BASE
#define I3C_BASE                                SYS_I3C_BASE

#endif /* BTH_AS_MAIN_MCU */
#endif /* BTH_USE_SYS_PERIPH */

#ifdef BTH_USE_SYS_FLASH
#define FLASH1_CTRL_BASE                        SYS_FLASH_CTRL_BASE
#endif

#if defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP)
#define CP_SUBSYS_MAILBOX_BASE                  BTHC1_MAILBOX_BASE
#define CP_SUBSYS_MAILBOX_SIZE                  BTHC1_MAILBOX_SIZE
#elif defined(CP_IN_SAME_EE)
#ifndef RAMCPX_SIZE
#define RAMCPX_SIZE                             (SHR_RAM_BLK_SIZE * 1)
#endif

#ifndef RAMCPX_BASE
#define RAMCPX_BASE                             (BTHC1_RAM_BASE - BTH_RAM0_BASE + BTH_RAMX0_BASE)
#endif
#define RAMCPX_PHY_BASE                         (RAMCPX_BASE - BTH_RAMX0_BASE + BTH_RAM0_BASE)

#if (RAMCPX_PHY_BASE + RAMCPX_SIZE > BTH_RAM_END)
#error "RAMCPX region exceeds the end of BTH RAM"
#endif

#ifndef RAMCP_SIZE
#if (BTHC1_RAM_SIZE <= RAMCPX_SIZE)
#error "BTHC1_RAM_SIZE should be larger than RAMCPX_SIZE"
#endif
#define RAMCP_SIZE                              (BTHC1_RAM_SIZE - RAMCPX_SIZE)
#endif
#ifndef RAMCP_BASE
#define RAMCP_BASE                              (BTHC1_RAM_BASE + RAMCPX_SIZE)
#endif
#endif

#define DSP_M55_MIN_ITCM_BASE                   M55_MIN_ITCM_BASE
#define DSP_M55_MIN_DTCM_BASE                   M55_MIN_DTCM_BASE
#define DSP_M55_ITCM_BASE                       M55_ITCM_BASE
#define DSP_M55_ITCM_SIZE                       M55_ITCM_SIZE
#define DSP_M55_DTCM_BASE                       M55_DTCM_BASE
#define DSP_M55_DTCM_SIZE                       M55_DTCM_SIZE
#define DSP_M55_SYS_RAM_BASE                    M55_SYS_RAM_BASE
#define DSP_M55_SYS_RAM_SIZE                    M55_SYS_RAM_SIZE
#define DSP_M55_MAILBOX_BASE                    M55_MAILBOX_BASE

/* For module features */
#define CP_IPC_MODE_CROSS_DOMAIN
#ifdef BTH_USE_SYS_PERIPH
#ifdef BTH_AS_MAIN_MCU
#define EMMC0_HAS_PHY
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif
