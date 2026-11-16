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
#ifndef __PLAT_RAM_CFG_BEST1505_H__
#define __PLAT_RAM_CFG_BEST1505_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Avoid using M33C1/BTHC1 by default when SLEEP_PD_CURRENT_TEST=1 */
#ifndef SLEEP_PD_CURRENT_TEST
#if !defined(SYS_M33C1_RAM_SIZE)
/* Avoid using M33C1 when building ROM */
#if !defined(ROM_BUILD) || defined(CP_AS_SUBSYS) || defined(CHIP_ROLE_CP)
#define M33C1_ENABLE
#endif
#endif
#endif

/* RAM config */

#ifdef SLEEP_PD_CURRENT_TEST
#define SYS_M33C0_RAM_BASE                  (RAM6_BASE)
#define SYS_M33C0_RAM_SIZE                  (RAM6_SIZE)
#define SYS_M33C0_RAMRET_BASE               SYS_M33C0_RAM_BASE
#define SYS_M33C0_RAMRET_SIZE               SYS_M33C0_RAM_SIZE
#endif

#ifdef M33C1_ENABLE
#ifndef SYS_M33C1_RAM_BASE
#define SYS_M33C1_RAM_BASE                  RAM5_BASE
#endif
#ifndef SYS_M33C1_RAM_SIZE
#define SYS_M33C1_RAM_SIZE                  RAM5_SIZE
#endif
#endif /* M33C1_ENABLE */

#ifdef __BT_PATCH_USE_SRAM__
#ifndef RAMCPX_SIZE
#define RAMCPX_SIZE                         (RAMX2_BASE - RAMX1_BASE)
#endif

#ifndef RAMCPX_BASE
#define RAMCPX_BASE                         RAMX1_BASE
#endif

#ifndef RAMCP_SIZE
#define RAMCP_SIZE                          (RAM3_BASE - RAM2_BASE)
#endif

#ifndef RAMCP_BASE
#define RAMCP_BASE                          (RAMCPX_BASE + RAMCPX_SIZE - RAMX1_BASE + RAM1_BASE)
#endif

#ifndef SYS_M33C0_RAM_BASE
#define SYS_M33C0_RAM_BASE                  RAM3_BASE
#endif

#ifndef SYS_M33C0_RAM_SIZE
#define SYS_M33C0_RAM_SIZE                  (RAM5_BASE - RAM3_BASE)
#endif
#endif /* __BT_PATCH_USE_SRAM__ */

#ifdef CP_IN_SAME_EE
#ifndef RAMCPX_SIZE
#define RAMCPX_SIZE                         (RAMX1_BASE - RAMX0_BASE)
#endif
#ifndef RAMCPX_BASE
#define RAMCPX_BASE                         RAMX0_BASE
#endif

#ifndef RAMCP_SIZE
#define RAMCP_SIZE                          (RAM2_BASE - RAM1_BASE)
#endif
#ifndef RAMCP_BASE
#define RAMCP_BASE                          (RAMCPX_BASE + RAMCPX_SIZE - RAMX0_BASE + RAM0_BASE)
#endif

#ifndef SYS_M33C0_RAM_BASE
#define SYS_M33C0_RAM_BASE                  RAM2_BASE
#endif
#ifndef SYS_M33C0_RAM_SIZE
#define SYS_M33C0_RAM_SIZE                  (RAM5_BASE - RAM2_BASE)
#endif
#endif /* CP_IN_SAME_EE */

#ifndef SYS_M33C0_RAM_BASE
#define SYS_M33C0_RAM_BASE                  RAM0_BASE
#endif
#ifndef SYS_M33C0_RAM_SIZE
#define SYS_M33C0_RAM_SIZE                  (RAM3_BASE - RAM0_BASE)
#endif

#ifndef SYS_M33C1_RAM_BASE
#define SYS_M33C1_RAM_BASE                  RAM5_BASE
#endif
#ifndef SYS_M33C1_RAM_SIZE
#define SYS_M33C1_RAM_SIZE                  RAM5_SIZE
#endif

#ifndef SYS_M33C2_RAM_BASE
#define SYS_M33C2_RAM_BASE                  RAM6_BASE
#endif
#ifndef SYS_M33C2_RAM_SIZE
#define SYS_M33C2_RAM_SIZE                  RAM6_SIZE
#endif

#ifndef BTC_ROM_RAM_BASE
#define BTC_ROM_RAM_BASE                        BTC_MIN_ROM_RAM_BASE
#endif

#ifndef BTC_ROM_RAM_SIZE
#define BTC_ROM_RAM_SIZE                        0
#endif

#define M33C0_RAM_BASE                      SYS_M33C0_RAM_BASE
#define M33C0_RAM_SIZE                      SYS_M33C0_RAM_SIZE

#define M33C1_RAM_BASE                      SYS_M33C1_RAM_BASE
#define M33C1_RAM_SIZE                      SYS_M33C1_RAM_SIZE

#define M33C2_RAM_BASE                      SYS_M33C2_RAM_BASE
#define M33C2_RAM_SIZE                      SYS_M33C2_RAM_SIZE

#ifdef __cplusplus
}
#endif

#endif
