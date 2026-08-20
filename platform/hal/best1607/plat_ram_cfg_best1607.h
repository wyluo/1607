/***************************************************************************
 *
 * Copyright 2021-2025 BES.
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
#ifndef __PLAT_RAM_CFG_BEST1607_H__
#define __PLAT_RAM_CFG_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Avoid using M55C1/BTHC1 by default when SLEEP_PD_CURRENT_TEST=1 */
#ifndef SLEEP_PD_CURRENT_TEST
#if !defined(SYS_M55C1_ITCM_SIZE) && !defined(SYS_M55C1_DTCM_SIZE) && !defined(SYS_M55C1_AXI_RAM_SIZE)
/* Avoid using M55C1 when building ROM */
#if !defined(ROM_BUILD) || defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP)
#define M55C1_ENABLE
#endif
#endif
#endif

/* RAM config */

#ifdef SLEEP_PD_CURRENT_TEST
#define M55C0_MAIN_RAM_USE_SYS_RAM
#define SYS_M55C0_AXI_RAM_BASE                  (SYS_RAM3_BASE + SHR_RAM_BLK_SIZE * 1)
#define SYS_M55C0_AXI_RAM_SIZE                  (SHR_RAM_BLK_SIZE * 1)
#define SYS_M55C0_AXI_RAMRET_BASE               SYS_M55C0_AXI_RAM_BASE
#define SYS_M55C0_AXI_RAMRET_SIZE               SYS_M55C0_AXI_RAM_SIZE
#endif

#ifdef M55C1_ENABLE
#ifndef SYS_M55C0_DTCM_BASE
#define SYS_M55C0_DTCM_BASE                     (SYS_M55C0_MIN_DTCM_BASE)
#endif
#ifdef M55C1_MAIN_RAM_USE_SYS_RAM
#ifndef SYS_M55C1_AXI_RAM_BASE
#define SYS_M55C1_AXI_RAM_BASE                  (SYS_RAM3_BASE + SHR_RAM_BLK_SIZE * 1)
#endif
#ifndef SYS_M55C1_AXI_RAM_SIZE
#define SYS_M55C1_AXI_RAM_SIZE                  (SHR_RAM_BLK_SIZE * 1)
#endif
#else /* !M55C1_MAIN_RAM_USE_SYS_RAM */
#ifndef SYS_M55C1_ITCM_SIZE
#define SYS_M55C1_ITCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif
#ifndef SYS_M55C1_DTCM_BASE
#define SYS_M55C1_DTCM_BASE                     (SYS_M55C1_MIN_DTCM_BASE + SYS_M55C0_DTCM_SIZE)
#endif
#ifndef SYS_M55C1_DTCM_SIZE
#define SYS_M55C1_DTCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif
#endif /* !M55C1_MAIN_RAM_USE_SYS_RAM */
#endif /* M55C1_ENABLE */

#ifndef SYS_M55C0_ITCM_BASE
#define SYS_M55C0_ITCM_BASE                     SYS_M55C0_MIN_ITCM_BASE//0x01100000
#endif
#ifndef SYS_M55C0_ITCM_SIZE
#define SYS_M55C0_ITCM_SIZE                     (SHR_RAM_BLK_SIZE * 4)//(SYS_M55C0_ITCM_END - SYS_M55C0_ITCM_BASE)//0x200000
#endif
#ifndef SYS_M55C0_DTCM_BASE
#define SYS_M55C0_DTCM_BASE                     SYS_M55C0_MIN_DTCM_BASE//0x21000000
#endif
#ifndef SYS_M55C0_DTCM_SIZE
#define SYS_M55C0_DTCM_SIZE                     (SHR_RAM_BLK_SIZE * 4)
#endif

#ifndef SYS_M55C1_ITCM_BASE
#define SYS_M55C1_ITCM_BASE                     (SYS_M55C1_MIN_ITCM_BASE + SYS_M55C0_ITCM_SIZE)
#endif
#ifndef SYS_M55C1_ITCM_SIZE
#define SYS_M55C1_ITCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif
#ifndef SYS_M55C1_DTCM_BASE
#define SYS_M55C1_DTCM_BASE                     (SYS_M55C1_MIN_DTCM_BASE + SYS_M55C0_DTCM_SIZE)
#endif
#ifndef SYS_M55C1_DTCM_SIZE
#define SYS_M55C1_DTCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif

#ifndef SYS_M55C2_ITCM_BASE
#define SYS_M55C2_ITCM_BASE                     (SYS_M55C2_MIN_ITCM_BASE + SYS_M55C0_ITCM_SIZE + SYS_M55C1_ITCM_SIZE)
#endif
#ifndef SYS_M55C2_ITCM_SIZE
#define SYS_M55C2_ITCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif
#ifndef SYS_M55C2_DTCM_BASE
#define SYS_M55C2_DTCM_BASE                     (SYS_M55C2_MIN_DTCM_BASE + SYS_M55C0_DTCM_SIZE + SYS_M55C1_DTCM_SIZE)
#endif
#ifndef SYS_M55C2_DTCM_SIZE
#define SYS_M55C2_DTCM_SIZE                     (SHR_RAM_BLK_SIZE * 2)
#endif

#ifndef SYS_M55C0_AXI_RAM_BASE
#define SYS_M55C0_AXI_RAM_BASE                  SYS_RAM3_BASE
#endif
#ifndef SYS_M55C0_AXI_RAM_SIZE
#define SYS_M55C0_AXI_RAM_SIZE                  (SHR_RAM_BLK_SIZE * 1)
#endif

#ifndef SYS_M55C1_AXI_RAM_BASE
#define SYS_M55C1_AXI_RAM_BASE                  (SYS_M55C0_AXI_RAM_BASE + SYS_M55C0_AXI_RAM_SIZE)
#endif
#ifndef SYS_M55C1_AXI_RAM_SIZE
#define SYS_M55C1_AXI_RAM_SIZE                  (SHR_RAM_BLK_SIZE * 1)
#endif

#ifndef SYS_M55C2_AXI_RAM_BASE
#define SYS_M55C2_AXI_RAM_BASE                  (SYS_M55C1_AXI_RAM_BASE + SYS_M55C1_AXI_RAM_SIZE)
#endif
#ifndef SYS_M55C2_AXI_RAM_SIZE
#define SYS_M55C2_AXI_RAM_SIZE                  (SHR_RAM_BLK_SIZE * 1)
#endif

#ifndef BTC_ROM_RAM_BASE
#define BTC_ROM_RAM_BASE                        BTC_MIN_ROM_RAM_BASE
#endif

#ifndef BTC_ROM_RAM_SIZE
#define BTC_ROM_RAM_SIZE                        0
#endif

#ifndef WIFI_ROM_RAM_BASE
#define WIFI_ROM_RAM_BASE                       WIFI_MIN_ROM_RAM_BASE
#endif

#ifndef WIFI_ROM_RAM_SIZE
#define WIFI_ROM_RAM_SIZE                       0
#endif

#ifndef WIFI_RAM_BASE
#define WIFI_RAM_BASE                           WIFI_RAM0_BASE
#endif

#ifndef WIFI_RAM_SIZE
#define WIFI_RAM_SIZE                           WIFI_RAM0_SIZE
#endif

#define M55C0_AON_RAM_BASE                      AON_RAM_BASE
#ifndef M55C0_AON_RAM_SIZE
#define M55C0_AON_RAM_SIZE                      0x00000000
#endif
#if (M55C0_AON_RAM_SIZE > 0)
#define SYS_M55C0_AON_MAILBOX_BASE              (M55C0_AON_RAM_BASE + M55C0_AON_RAM_SIZE - SYS_M55C0_MAILBOX_SIZE)
#define SYS_M55C0_AON_MAILBOX_SIZE              SYS_M55C0_MAILBOX_SIZE
#endif

#define M55C1_AON_RAM_BASE                      (M55C0_AON_RAM_BASE + M55C0_AON_RAM_SIZE)
#ifndef M55C1_AON_RAM_SIZE
#define M55C1_AON_RAM_SIZE                      0x00000000
#endif
#if (M55C1_AON_RAM_SIZE > 0)
#define SYS_M55C1_AON_MAILBOX_BASE              (M55C1_AON_RAM_BASE + M55C1_AON_RAM_SIZE - SYS_M55C1_MAILBOX_SIZE)
#define SYS_M55C1_AON_MAILBOX_SIZE              SYS_M55C1_MAILBOX_SIZE
#endif

#define M55C2_AON_RAM_BASE                      (M55C1_AON_RAM_BASE + M55C1_AON_RAM_SIZE)
#ifndef M55C2_AON_RAM_SIZE
#define M55C2_AON_RAM_SIZE                      0x00000000
#endif
#if (M55C2_AON_RAM_SIZE > 0)
#define SYS_M55C2_AON_MAILBOX_BASE              (M55C2_AON_RAM_BASE + M55C2_AON_RAM_SIZE - SYS_M55C2_MAILBOX_SIZE)
#define SYS_M55C2_AON_MAILBOX_SIZE              SYS_M55C2_MAILBOX_SIZE
#endif

#define SMF_AON_RAM_BASE                        (M55C2_AON_RAM_BASE + M55C2_AON_RAM_SIZE)
#ifndef SMF_AON_RAM_SIZE
#define SMF_AON_RAM_SIZE                        0x00001000
#endif

#define WIFI_AON_RAM_BASE                       (SMF_AON_RAM_BASE + SMF_AON_RAM_SIZE)
#ifndef WIFI_AON_RAM_SIZE
#define WIFI_AON_RAM_SIZE                       (AON_RAM_BASE + AON_RAM_SIZE - WIFI_AON_RAM_BASE)
#endif
#if (WIFI_AON_RAM_SIZE > 0)
#define WIFI_BTC_AON_RAM_SIZE                   0x20
#define WIFI_BTC_AON_RAM_BASE                   (WIFI_AON_RAM_BASE + WIFI_AON_RAM_SIZE - WIFI_BTC_AON_RAM_SIZE)

#define WIFI_FW_AON_RAM_SIZE                    0x20
#define WIFI_FW_AON_RAM_BASE                    (WIFI_BTC_AON_RAM_BASE - WIFI_FW_AON_RAM_SIZE)
#define WIFI_VIF_TSFOFT_OFFSET                  0
#define WIFI_VIF_TSFOFT_SIZE                    0x20

#define WIFI_HAL_RPMSG_RAM_BASE                 (WIFI_AON_RAM_BASE)
#define WIFI_HAL_RPMSG_RAM_SIZE                 (WIFI_AON_RAM_SIZE - WIFI_BTC_AON_RAM_SIZE - WIFI_FW_AON_RAM_SIZE)
#endif

#define M55C0_ITCM_BASE                         (SYS_M55C0_ITCM_BASE - SYS_M55C0_MIN_ITCM_BASE + M55C0_MIN_ITCM_BASE)
#define M55C0_ITCM_SIZE                         SYS_M55C0_ITCM_SIZE
#define M55C0_DTCM_BASE                         (SYS_M55C0_DTCM_BASE - SYS_M55C0_MIN_DTCM_BASE + M55C0_MIN_DTCM_BASE)
#define M55C0_DTCM_SIZE                         SYS_M55C0_DTCM_SIZE
#define M55C0_SYS_RAM_BASE                      SYS_M55C0_AXI_RAM_BASE
#define M55C0_SYS_RAM_SIZE                      SYS_M55C0_AXI_RAM_SIZE

#define M55C1_ITCM_BASE                         (SYS_M55C1_ITCM_BASE - SYS_M55C1_MIN_ITCM_BASE + M55C1_MIN_ITCM_BASE)
#define M55C1_ITCM_SIZE                         SYS_M55C1_ITCM_SIZE
#define M55C1_DTCM_BASE                         (SYS_M55C1_DTCM_BASE - SYS_M55C1_MIN_DTCM_BASE + M55C1_MIN_DTCM_BASE)
#define M55C1_DTCM_SIZE                         SYS_M55C1_DTCM_SIZE
#define M55C1_SYS_RAM_BASE                      SYS_M55C1_AXI_RAM_BASE
#define M55C1_SYS_RAM_SIZE                      SYS_M55C1_AXI_RAM_SIZE

#define M55C2_ITCM_BASE                         (SYS_M55C2_ITCM_BASE - SYS_M55C2_MIN_ITCM_BASE + M55C1_MIN_ITCM_BASE)
#define M55C2_ITCM_SIZE                         SYS_M55C2_ITCM_SIZE
#define M55C2_DTCM_BASE                         (SYS_M55C2_DTCM_BASE - SYS_M55C2_MIN_DTCM_BASE + M55C2_MIN_DTCM_BASE)
#define M55C2_DTCM_SIZE                         SYS_M55C2_DTCM_SIZE
#define M55C2_SYS_RAM_BASE                      SYS_M55C2_AXI_RAM_BASE
#define M55C2_SYS_RAM_SIZE                      SYS_M55C2_AXI_RAM_SIZE

#ifdef __cplusplus
}
#endif

#endif
