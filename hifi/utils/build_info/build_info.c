/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "plat_addr_map.h"

#ifdef SIMULATION
#define BUILD_INFO_LOCATION
#else
#define BUILD_INFO_LOCATION             __attribute__((section(".build_info")))
#endif

#define TO_STR_A(s)                     # s
#define TO_STR(s)                       TO_STR_A(s)

#ifdef TRACE_CRLF
#define NEW_LINE_STR                    "\r\n"
#else
#define NEW_LINE_STR                    "\n"
#endif

const char BUILD_INFO_LOCATION sys_build_info[] =
#if defined(ROM_BUILD) || defined(PROGRAMMER)
    __DATE__   " "   __TIME__ " " TO_STR(REVISION_INFO);
#else
    NEW_LINE_STR "CHIP=" TO_STR(CHIP)
#ifdef CHIP_SUBTYPE
    NEW_LINE_STR "CHIP_SUBTYPE=" TO_STR(CHIP_SUBTYPE)
#endif
    NEW_LINE_STR "KERNEL=" TO_STR(KERNEL)
#ifdef SOFTWARE_VERSION
    NEW_LINE_STR "SW_VER=" TO_STR(SOFTWARE_VERSION)
#endif
    NEW_LINE_STR "HIFI4_ITCM_BASE=" TO_STR(HIFI4_ITCM_BASE)
    NEW_LINE_STR "HIFI4_ITCM_SIZE=" TO_STR(HIFI4_ITCM_SIZE)
    NEW_LINE_STR "HIFI4_DTCM_BASE=" TO_STR(HIFI4_DTCM_BASE)
    NEW_LINE_STR "HIFI4_DTCM_SIZE=" TO_STR(HIFI4_DTCM_SIZE)
    NEW_LINE_STR "HIFI4_SRAM_BASE=" TO_STR(HIFI4_SRAM_BASE)
    NEW_LINE_STR "HIFI4_SRAM_SIZE=" TO_STR(HIFI4_SRAM_SIZE)
#ifdef HW_VERSION_STRING
    NEW_LINE_STR "HW_VERSION=" TO_STR(HW_VERSION_STRING)
#endif
    //--------------------
    // Add new items above
    //--------------------
    NEW_LINE_STR "BUILD_DATE=" __DATE__   " "   __TIME__
    NEW_LINE_STR "REV_INFO=" TO_STR(REVISION_INFO)
    NEW_LINE_STR "XTENSA_CORE=" TO_STR(XTENSA_CORE)
    NEW_LINE_STR;
#endif

