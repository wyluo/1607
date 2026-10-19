/***************************************************************************
 *
 * Copyright 2024-2024 BES.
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
#ifndef __PLAT_RAM_CFG_BEST1605_H__
#define __PLAT_RAM_CFG_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

/* RAM config */

#ifdef SLEEP_PD_CURRENT_TEST
#define BTHC0_RAM_BASE                          BTH_RAM2_BASE
#ifndef BTHC0_RAM_SIZE
#define BTHC0_RAM_SIZE                          (SHR_RAM_BLK_SIZE * 1)
#endif
#define BTHC0_RAMRET_BASE                       BTHC0_RAM_BASE
#define BTHC0_RAMRET_SIZE                       BTHC0_RAM_SIZE

#define M55C0_MAIN_RAM_USE_SYS_RAM
#define M55_SYS_RAM_BASE                        (SYS_RAM2_BASE + SHR_RAM_BLK_SIZE)
#define M55_SYS_RAM_SIZE                        (SHR_RAM_BLK_SIZE * 1)
#define M55_SYS_RAMRET_BASE                     M55_SYS_RAM_BASE
#define M55_SYS_RAMRET_SIZE                     M55_SYS_RAM_SIZE
#endif

#ifndef AON_RAM_SIZE
#define AON_RAM_SIZE                            0
#endif

#ifndef M55_ITCM_BASE
#define M55_ITCM_BASE                           M55_MIN_ITCM_BASE
#endif
#ifndef M55_ITCM_SIZE
#define M55_ITCM_SIZE                           0x00080000
#endif
#ifndef M55_DTCM_BASE
#define M55_DTCM_BASE                           M55_MIN_DTCM_BASE
#endif
#ifndef M55_DTCM_SIZE
#define M55_DTCM_SIZE                           (M55_DTCM_END - M55_DTCM_BASE - M55_ITCM_SIZE)
#endif

#ifndef HIFI4_ITCM_BASE
#define HIFI4_ITCM_BASE                         HIFI4_MIN_ITCM_BASE
#endif
#ifndef HIFI4_ITCM_SIZE
#define HIFI4_ITCM_SIZE                         0x00000000
#endif
#ifndef HIFI4_DTCM_BASE
#define HIFI4_DTCM_BASE                         HIFI4_MIN_DTCM_BASE
#endif
#ifndef HIFI4_DTCM_SIZE
#define HIFI4_DTCM_SIZE                         0x00000000
#endif

#ifndef BTC_ROM_RAM_BASE
#define BTC_ROM_RAM_BASE                        BTC_MIN_ROM_RAM_BASE
#endif

#ifndef BTC_ROM_RAM_SIZE
#define BTC_ROM_RAM_SIZE                        0
#endif

#ifndef BTHC0_RAM_BASE
#define BTHC0_RAM_BASE                          BTH_RAM0_BASE
#endif
#ifndef BTHC0_RAM_SIZE
#define BTHC0_RAM_SIZE                          (BTH_RAM2_BASE - BTHC0_RAM_BASE)
#endif

#ifndef BTHC1_RAM_BASE
#define BTHC1_RAM_BASE                          (BTHC0_RAM_BASE + BTHC0_RAM_SIZE)
#endif
#ifndef BTHC1_RAM_SIZE
#define BTHC1_RAM_SIZE                          (SHR_RAM_BLK_SIZE * 2)
#endif

#if (AON_RAM_SIZE > 0)
#define SYS_BTH_SHR_RAM_END                     (SYS_RAM2_BASE + SHR_RAM_BLK_SIZE)
#else
#define SYS_BTH_SHR_RAM_END                     SYS_RAM2_BASE
#endif

#ifndef M55_SYS_RAM_BASE
#define M55_SYS_RAM_BASE                        SYS_BTH_SHR_RAM_END
#endif

#ifndef M55_SYS_RAM_SIZE
#define M55_SYS_RAM_SIZE                        0
#endif

#ifndef HIFI4_SYS_RAM_BASE
#define HIFI4_SYS_RAM_BASE                      SYS_BTH_SHR_RAM_END
#endif

#ifndef HIFI4_SYS_RAM_SIZE
#define HIFI4_SYS_RAM_SIZE                      0
#endif

#ifdef __cplusplus
}
#endif

#endif
