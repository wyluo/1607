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
#ifndef __PLAT_ADDR_MAP_H__
#define __PLAT_ADDR_MAP_H__

#ifdef __cplusplus
extern "C" {
#endif

#if 0
#elif defined(CHIP_FPGA1000)
#define CHIP_ID_LITERAL                         fpga1000
#elif defined(CHIP_BEST1000)
#define CHIP_ID_LITERAL                         best1000
#elif defined(CHIP_BEST1305)
#define CHIP_ID_LITERAL                         best1305
#elif defined(CHIP_BEST1306)
#define CHIP_ID_LITERAL                         best1306
#elif defined(CHIP_BEST1306P)
#define CHIP_ID_LITERAL                         best1306p
#elif defined(CHIP_BEST1307)
#define CHIP_ID_LITERAL                         best1307
#elif defined(CHIP_BEST1400) || defined(CHIP_BEST1402)
#define CHIP_ID_LITERAL                         best1400
#elif defined(CHIP_BEST1501)
#define CHIP_ID_LITERAL                         best1501
#elif defined(CHIP_BEST1501P)
#define CHIP_ID_LITERAL                         best1501p
#elif defined(CHIP_BEST1502P)
#define CHIP_ID_LITERAL                         best1502p
#elif defined(CHIP_BEST1502X)
#define CHIP_ID_LITERAL                         best1502x
#elif defined(CHIP_BEST1503)
#define CHIP_ID_LITERAL                         best1503
#elif defined(CHIP_BEST1505)
#define CHIP_ID_LITERAL                         best1505
#elif defined(CHIP_BEST1600)
#define CHIP_ID_LITERAL                         best1600
#elif defined(CHIP_BEST1603)
#define CHIP_ID_LITERAL                         best1603
#elif defined(CHIP_BEST1605)
#define CHIP_ID_LITERAL                         best1605
#elif defined(CHIP_BEST1607)
#define CHIP_ID_LITERAL                         best1607
#elif defined(CHIP_BEST1700)
#define CHIP_ID_LITERAL                         best1700
#elif defined(CHIP_BEST1702)
#define CHIP_ID_LITERAL                         best1702
#elif defined(CHIP_BEST2000)
#define CHIP_ID_LITERAL                         best2000
#elif defined(CHIP_BEST2001)
#define CHIP_ID_LITERAL                         best2001
#elif defined(CHIP_BEST2002)
#define CHIP_ID_LITERAL                         best2002
#elif defined(CHIP_BEST2003)
#define CHIP_ID_LITERAL                         best2003
#elif defined(CHIP_BEST2005)
#define CHIP_ID_LITERAL                         best2005
#elif defined(CHIP_BEST2007) || defined(CHIP_BEST2007H)
#define CHIP_ID_LITERAL                         best2007
#elif defined(CHIP_BEST2007P)
#define CHIP_ID_LITERAL                         best2007p
#elif defined(CHIP_BEST2009)
#define CHIP_ID_LITERAL                         best2009
#elif defined(CHIP_BEST2300)
#define CHIP_ID_LITERAL                         best2300
#elif defined(CHIP_BEST2300A)
#define CHIP_ID_LITERAL                         best2300a
#elif defined(CHIP_BEST2300P)
#define CHIP_ID_LITERAL                         best2300p
#elif defined(CHIP_BEST3001) || defined(CHIP_BEST3005)
#define CHIP_ID_LITERAL                         best3001
#elif defined(CHIP_BEST3003)
#define CHIP_ID_LITERAL                         best3003
#elif defined(CHIP_BEST1501SIMU)
#define CHIP_ID_LITERAL                         best1501simu
#elif defined(CHIP_BEST1600SIMU)
#define CHIP_ID_LITERAL                         best1600simu
#else
#error "Unknown chip ID"
#endif

#define _TO_STRING_A(s)                         # s
#define _TO_STRING(s)                           _TO_STRING_A(s)

#define CONCAT_NAME_A(a, b)                     a ## b
#define CONCAT_NAME(a, b)                       CONCAT_NAME_A(a, b)
#define CONCAT_SUFFIX(a, b)                     a.b

#define CONSTRUCT_HDR_NAME_A(d, n)              d/n ## _ ## d
#define CONSTRUCT_HDR_NAME(d, n)                CONSTRUCT_HDR_NAME_A(d, n)
#define CHIP_SPECIFIC_HDR(n)                    _TO_STRING(CONSTRUCT_HDR_NAME(CHIP_ID_LITERAL, n).h)

#include CHIP_SPECIFIC_HDR(plat_addr_map)

#ifndef ROMX_BASE
#define ROMX_BASE                               ROM_BASE
#endif

#ifndef ROM_EXT_SIZE
#define ROM_EXT_SIZE                            0
#endif

#define ROM_TOTAL_SIZE                          (ROM_SIZE + ROM_EXT_SIZE)

#ifndef RAMX_SIZE
#define RAMX_SIZE                               RAM_SIZE
#endif

#ifndef RAMXRET_SIZE
#define RAMXRET_SIZE                            RAMRET_SIZE
#endif

#ifndef RAMX_NS_SIZE
#define RAMX_NS_SIZE                            RAM_NS_SIZE
#endif

#if defined(APSRAM_ENABLE) && defined(APSRAM_USE_PSRAM_CFG)
#if defined(APSRAM_BASE) && !defined(PSRAM_BASE)
#define PSRAM_BASE                              APSRAM_BASE
#define PSRAM_NC_BASE                           APSRAM_NC_BASE
#elif !defined(APSRAM_BASE) && defined(PSRAM_BASE)
#define APSRAM_BASE                             PSRAM_BASE
#define APSRAM_NC_BASE                          PSRAM_NC_BASE
#endif
#endif

#ifdef MAIN_RAM_USE_TCM
#define RAM_TO_RAMX(a)                          (a)
#define RAMX_TO_RAM(a)                          (a)
#else
#define RAM_TO_RAMX(a)                          ((a) - RAM_BASE + RAMX_BASE)
#define RAMX_TO_RAM(a)                          ((a) - RAMX_BASE + RAM_BASE)
#endif

#ifdef RAM_SECURITY_FLAG
#define RAM_NS_TO_S(a)                          ((a) | RAM_SECURITY_FLAG)
#define RAM_S_TO_NS(a)                          ((a) & ~RAM_SECURITY_FLAG)
#else
#define RAM_NS_TO_S(a)                          (a)
#define RAM_S_TO_NS(a)                          (a)
#endif

#ifdef RAM_REGION_OFFSET
#define RAM_REGION_BASE                         (RAM_BASE + RAM_REGION_OFFSET)
#else
#define RAM_REGION_BASE                         RAM_BASE
#endif
#ifndef RAM_REGION_SIZE
#define RAM_REGION_SIZE                         (RAM_BASE + RAM_SIZE - RAM_REGION_BASE)
#endif

#ifdef RAMX_REGION_OFFSET
#define RAMX_REGION_BASE                        (RAMX_BASE + RAMX_REGION_OFFSET)
#else
#define RAMX_REGION_BASE                        RAMX_BASE
#endif
#ifndef RAMX_REGION_SIZE
#define RAMX_REGION_SIZE                        (RAMX_BASE + RAMX_SIZE - RAMX_REGION_BASE)
#endif

#define FLASH_TO_FLASHX(a)                      ((a) - FLASH_BASE + FLASHX_BASE)
#define FLASHX_TO_FLASH(a)                      ((a) - FLASHX_BASE + FLASH_BASE)

#define APSRAM_TO_APSRAMX(a)                    ((a) - APSRAM_BASE + APSRAMX_BASE)
#define APSRAMX_TO_APSRAM(a)                    ((a) - APSRAMX_BASE + APSRAM_BASE)

#define PSRAM_TO_PSRAMX(a)                      ((a) - PSRAM_BASE + PSRAMX_BASE)
#define PSRAMX_TO_PSRAM(a)                      ((a) - PSRAMX_BASE + PSRAM_BASE)

#define PSRAMUHSX_TO_PSRAMUHS(a)                ((a) - PSRAMUHSX_BASE + PSRAMUHS_BASE)
#define PSRAMUHS_TO_PSRAMUHSX(a)                ((a) - PSRAMUHS_BASE + PSRAMUHSX_BASE)

#define FLASH_C_TO_NC(a)                        ((a) - FLASH_BASE + FLASH_NC_BASE)
#define FLASH_NC_TO_C(a)                        ((a) - FLASH_NC_BASE + FLASH_BASE)

#define FLASH1_C_TO_NC(a)                       ((a) - FLASH1_BASE + FLASH1_NC_BASE)
#define FLASH1_NC_TO_C(a)                       ((a) - FLASH1_NC_BASE + FLASH1_BASE)

#define FLASH2_C_TO_NC(a)                       ((a) - FLASH2_BASE + FLASH2_NC_BASE)
#define FLASH2_NC_TO_C(a)                       ((a) - FLASH2_NC_BASE + FLASH2_BASE)

#define APSRAM_C_TO_NC(a)                       ((a) - APSRAM_BASE + APSRAM_NC_BASE)
#define APSRAM_NC_TO_C(a)                       ((a) - APSRAM_NC_BASE + APSRAM_BASE)

#define PSRAM_C_TO_NC(a)                        ((a) - PSRAM_BASE + PSRAM_NC_BASE)
#define PSRAM_NC_TO_C(a)                        ((a) - PSRAM_NC_BASE + PSRAM_BASE)

#define PSRAMUHS_C_TO_NC(a)                     ((a) - PSRAMUHS_BASE + PSRAMUHS_NC_BASE)
#define PSRAMUHS_NC_TO_C(a)                     ((a) - PSRAMUHS_NC_BASE + PSRAMUHS_BASE)

#if defined(CHIP_ROLE_CP) || (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)) || \
        defined(CHIP_SUBSYS_CSP) || defined(CHIP_SUBSYS_DSP) || defined(CHIP_SUBSYS_SENS) || \
        defined(CHIP_SUBSYS_WIFI) || defined(CHIP_SUBSYS_LTE)
#define CHIP_AS_SUBSYS
#endif

#define BUILD_INFO_MAGIC                        0xBE57341D

#define TRACE_ID_STR_OFFSET                     0xFF000000

#define TRACE_ID_STR_MAX_SIZE                   0x00800000

#ifdef LINKER_SCRIPT

/* Common RAM config checks (only check in lds file, the first compiled file during build) */

#if (RAM_BASE & (0x400 - 1))
#error "RAM_BASE should be aligned on 0x400 boundary"
#endif
#if defined(RAMCP_BASE) && (RAMCP_BASE & (0x400 - 1))
#error "RAMCP_BASE should be aligned on 0x400 boundary"
#endif

#ifdef RAM_REGION_OFFSET
#if (RAM_SIZE <= RAM_REGION_OFFSET)
#error "Bad RAM_REGION_OFFSET"
#endif
#if (RAM_SIZE < RAM_REGION_OFFSET + RAM_REGION_SIZE)
#error "Bad RAM_REGION_SIZE"
#endif
#endif

#ifdef RAMX_REGION_OFFSET
#if (RAMX_SIZE <= RAMX_REGION_OFFSET)
#error "Bad RAMX_REGION_OFFSET"
#endif
#if (RAMX_SIZE < RAMX_REGION_OFFSET + RAMX_REGION_SIZE)
#error "Bad RAMX_REGION_SIZE"
#endif
#endif

#if defined(SEPARATE_RAM_RAMX) && !defined(MAIN_RAM_USE_TCM)
#if !defined(RAM_REGION_OFFSET) || !defined(RAMX_REGION_OFFSET)
#error "RAM_REGION_OFFSET and RAMX_REGION_OFFSET should be defined with SEPARATE_RAM_RAMX"
#endif
#if !((RAM_REGION_OFFSET + RAM_REGION_SIZE <= RAMX_REGION_OFFSET) || \
        (RAMX_REGION_OFFSET + RAMX_REGION_SIZE <= RAM_REGION_OFFSET))
#error "RAM_REGION_OFFSET and RAMX_REGION_OFFSET overlap"
#endif
#endif

#if defined(APSRAM_BASE) && defined(APSRAM_ENABLE) && !defined(APSRAM_USE_PSRAM_CFG)

#ifdef APSRAM_REGION_OFFSET
#define APSRAM_REGION_BASE                      (APSRAM_BASE + APSRAM_REGION_OFFSET)
#else
#define APSRAM_REGION_BASE                      (APSRAM_BASE)
#endif

#ifndef APSRAM_REGION_SIZE
#define APSRAM_REGION_SIZE                      (APSRAM_SIZE)
#endif

#define APSRAM_NC_REGION_BASE                   APSRAM_C_TO_NC(APSRAM_REGION_BASE)
#define APSRAMX_REGION_BASE                     APSRAM_TO_APSRAMX(APSRAM_REGION_BASE)

#if (APSRAM_REGION_BASE + APSRAM_REGION_SIZE) > (APSRAM_BASE + APSRAM_SIZE)
#error "(APSRAM_REGION_BASE + APSRAM_REGION_SIZE) should <= (APSRAM_BASE + APSRAM_SIZE)"
#endif

#endif /* APSRAM_BASE && APSRAM_ENABLE && !APSRAM_USE_PSRAM_CFG */

#if defined(PSRAM_BASE) && defined(PSRAM_ENABLE)

#ifdef PSRAM_REGION_OFFSET
#define PSRAM_REGION_BASE                       (PSRAM_BASE + PSRAM_REGION_OFFSET)
#else
#define PSRAM_REGION_BASE                       (PSRAM_BASE)
#endif

#ifndef PSRAM_REGION_SIZE
#define PSRAM_REGION_SIZE                       (PSRAM_SIZE)
#endif

#define PSRAM_NC_REGION_BASE                    PSRAM_C_TO_NC(PSRAM_REGION_BASE)
#define PSRAMX_REGION_BASE                      PSRAM_TO_PSRAMX(PSRAM_REGION_BASE)

#if (PSRAM_REGION_BASE + PSRAM_REGION_SIZE) > (PSRAM_BASE + PSRAM_SIZE)
#error "(PSRAM_REGION_BASE + PSRAM_REGION_SIZE) should <= (PSRAM_BASE + PSRAM_SIZE)"
#endif

#endif /* PSRAM_BASE && PSRAM_ENABLE */

#if defined(PSRAMUHS_BASE) && defined(PSRAMUHS_ENABLE)

#ifdef PSRAMUHS_REGION_OFFSET
#define PSRAMUHS_REGION_BASE                    (PSRAMUHS_BASE + PSRAMUHS_REGION_OFFSET)
#else
#define PSRAMUHS_REGION_BASE                    (PSRAMUHS_BASE)
#endif

#ifndef PSRAMUHS_REGION_SIZE
#define PSRAMUHS_REGION_SIZE                    (PSRAMUHS_SIZE)
#endif

#define PSRAMUHS_NC_REGION_BASE                 PSRAMUHS_C_TO_NC(PSRAMUHS_REGION_BASE)
#define PSRAMUHSX_REGION_BASE                   PSRAMUHS_TO_PSRAMUHSX(PSRAMUHS_REGION_BASE)

#if (PSRAMUHS_REGION_BASE + PSRAMUHS_REGION_SIZE) > (PSRAMUHS_BASE + PSRAMUHS_SIZE)
#error "(PSRAMUHS_REGION_BASE + PSRAMUHS_REGION_SIZE) should <= (PSRAMUHS_BASE + PSRAMUHS_SIZE)"
#endif

#endif /* PSRAMUHS_BASE && PSRAMUHS_ENABLE */

#if defined(DDR_BASE) && defined(DDR_ENABLE)

#ifdef DDR_REGION_OFFSET
#define DDR_REGION_BASE                         (DDR_BASE + DDR_REGION_OFFSET)
#else
#define DDR_REGION_BASE                         (DDR_BASE)
#endif

#ifndef DDR_REGION_SIZE
#define DDR_REGION_SIZE                         (DDR_SIZE)
#endif

#if (DDR_REGION_BASE + DDR_REGION_SIZE) > (DDR_BASE + DDR_SIZE)
#error "(DDR_REGION_BASE + DDR_REGION_SIZE) should <= (DDR_BASE + DDR_SIZE)"
#endif

#endif /* DDR_BASE && DDR_ENABLE */

#endif /* LINKER_SCRIPT */

#ifdef __cplusplus
}
#endif

#endif
