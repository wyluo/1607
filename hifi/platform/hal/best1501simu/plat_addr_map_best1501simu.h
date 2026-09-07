/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#ifndef __PLAT_ADDR_MAP_BEST1501_H__
#define __PLAT_ADDR_MAP_BEST1501_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HIFI4_ITCM_BASE
#define HIFI4_ITCM_BASE                         HIFI4_MIN_ITCM_BASE
#endif
#ifndef HIFI4_ITCM_SIZE
#define HIFI4_ITCM_SIZE                         0x00020000
#endif
#ifndef HIFI4_DTCM_BASE
#define HIFI4_DTCM_BASE                         HIFI4_MIN_DTCM_BASE
#endif
#ifndef HIFI4_DTCM_SIZE
#define HIFI4_DTCM_SIZE                         0x00040000
#endif
#ifndef HIFI4_SRAM_BASE
#define HIFI4_SRAM_BASE                         0x20220000
#endif
#ifndef HIFI4_SRAM_SIZE
#define HIFI4_SRAM_SIZE                         0x001A0000
#endif

#define HIFI4_SRAM_NC_BASE                      (0x00220000 & ~(0x20000000))

#define SHR_RAM_BLK_SIZE                        0x00020000
#define SHR_RAM_TOTAL_SIZE                      (SHR_RAM_BLK_SIZE * 16)

#define HIFI4_ITCM_END                          0x008C0000
#define HIFI4_DTCM_END                          0x20A00000
#define HIFI4_SRAM_END                          0x20420000

#define HIFI4_MIN_ITCM_BASE                     0x00800000
#define HIFI4_MAX_ITCM_BASE                     (HIFI4_ITCM_END - SHR_RAM_BLK_SIZE)
#define HIFI4_MIN_ITCM_SIZE                     0x00000000
#define HIFI4_MAX_ITCM_SIZE                     0x000C0000

#define HIFI4_MIN_DTCM_BASE                     0x20800000
#define HIFI4_MAX_DTCM_BASE                     (HIFI4_DTCM_END - SHR_RAM_BLK_SIZE * 2)
#define HIFI4_MIN_DTCM_SIZE                     0x00000000
#define HIFI4_MAX_DTCM_SIZE                     0x00200000

#define HIFI4_MIN_SRAM_BASE                     0x20220000
#define HIFI4_MAX_SRAM_BASE                     (HIFI4_SRAM_END)
#define HIFI4_MIN_SRAM_SIZE                     0x00000000
#define HIFI4_MAX_SRAM_SIZE                     0x00200000

#define HIFI4_MAILBOX_SIZE                      0x10
#define HIFI4_MAILBOX_BASE                      (HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE - HIFI4_MAILBOX_SIZE)

#define BTH_CMU_BASE                            0x40000000

#define DSP_CMU_BASE                            0x50000000
#define DSP_WDT_BASE                            0x50001000
#define DSP_TIMER0_BASE                         0x50002000
#define DSP_TIMER1_BASE                         0x50003000
#define DSP_TIMER2_BASE                         0x50004000
#define DSP_TIMER3_BASE                         0x50005000
#define DSP_SPI0_BASE                           0x50008000
#define DSP_SPI1_BASE                           0x50009000
#define DSP_ISPI_BASE                           0x5000A000
#define DSP_UART0_BASE                          0x5000B000
#define DSP_UART1_BASE                          0x5000C000
#define DSP_I2S0_BASE                           0x5000E000
#define DSP_I2S1_BASE                           0x5000F000
#define DSP_IOMUX_BASE                          0x50060000

#define BT_CMU_BASE                             0xD0330000

#define AON_CMU_BASE                            0x40080000
#define AON_TIMER0_BASE                         0x40083000
#define AON_TIMER1_BASE                         0x40084000

#define AUDMA_BASE                              0x501A0000//0x40120000
#define GPDMA_BASE                              0x501A0000//0x40130000//0x501B0000

#define TIMER0_BASE                             AON_TIMER1_BASE
#define TIMER1_BASE                             DSP_TIMER2_BASE
#define TIMER2_BASE                             DSP_TIMER3_BASE
#ifndef CMU_FREE_TIMER
#define TIMER3_BASE                             AON_TIMER0_BASE
#endif

#define WDT_BASE                                DSP_WDT_BASE

/* For module features */
#define CMU_FREE_TIMER

/* For boot struct version */
#ifndef SECURE_BOOT_VER
#define SECURE_BOOT_VER                         3
#endif

#ifdef __cplusplus
}
#endif

#endif
