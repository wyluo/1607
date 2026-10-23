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
#ifndef __MCPP_SRV_HEAP_H__
#define __MCPP_SRV_HEAP_H__

#include "plat_types.h"
#include "hal_location.h"
#include "hal_cmu.h"

#if defined(AON_MAILBOX_SIZE) && (AON_MAILBOX_SIZE > 0)
#if defined(CHIP_BEST1700) && defined(BTH_AS_MAIN_MCU)
#define FIFO_USE_AON_RAM
#endif
#endif

#if defined(CHIP_BEST1607) || defined(CHIP_BEST1702)
#ifdef CHIP_SUBSYS_M55C1
#ifdef M55C1_MAIN_RAM_USE_SYS_RAM
#define FIFO_USE_UNCACHE_SRAM
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#ifdef M55C2_MAIN_RAM_USE_SYS_RAM
#define FIFO_USE_UNCACHE_SRAM
#endif
#else
#ifdef M55C0_MAIN_RAM_USE_SYS_RAM
#define FIFO_USE_UNCACHE_SRAM
#endif
#endif
#endif

#if defined(CHIP_BEST1702)
#ifdef CHIP_SUBSYS_M55C3
#ifdef M55C3_MAIN_RAM_USE_SYS_RAM
#define FIFO_USE_UNCACHE_SRAM
#endif
#endif
#endif

#ifdef FIFO_USE_UNCACHE_SRAM
#define MCPP_SRV_HEAP_LOC          SRAM_NC_BSS_LOC
#define MCPP_ADDR_CPU_TO_DEV(a)    SYS_RAM_C_TO_NC(a)
#define MCPP_ADDR_DEV_TO_CPU(a)    SYS_RAM_NC_TO_C(a)
#define MCPP_SRV_CROSS_HEAP_POST_FUNC(buffer, size)    \
    SCB_CleanDCache_by_Addr(buffer, size); \
    __DSB()
#else
#define MCPP_SRV_HEAP_LOC
#define MCPP_ADDR_CPU_TO_DEV(a)    ADDR_CPU_TO_DEV(a)
#define MCPP_ADDR_DEV_TO_CPU(a)    ADDR_DEV_TO_CPU(a)
#define MCPP_SRV_CROSS_HEAP_POST_FUNC(buffer, size)
#endif

/* HIFI workaround: use SYNC_FLAGS_LOC as heap location */
#ifdef APP_MCPP_CLI_HIFI
#undef MCPP_SRV_HEAP_LOC
#undef MCPP_ADDR_CPU_TO_DEV
#undef MCPP_ADDR_DEV_TO_CPU

#define MCPP_SRV_HEAP_LOC          SYNC_FLAGS_LOC
#define MCPP_ADDR_CPU_TO_DEV(a)    ADDR_CPU_TO_DEV(a)
#define MCPP_ADDR_DEV_TO_CPU(a)    ADDR_DEV_TO_CPU(a)
#endif

#ifdef __cplusplus
extern "C" {
#endif

void mcpp_srv_heap_init(const char *name);
void mcpp_srv_heap_deinit(void);
void *mcpp_srv_heap_calloc(size_t nmemb, size_t size, int32_t mode);
void mcpp_srv_heap_free(void *p, int32_t mode);
void mcpp_srv_heap_set_reuse_status(bool reuse);

#ifdef __cplusplus
}
#endif

#endif
