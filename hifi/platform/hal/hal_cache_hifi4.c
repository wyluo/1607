/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#include "hal_cache.h"
#include <xtensa/hal.h>
#include <xtensa/core-macros.h>


/* HiFi4 DTCM/ITCM are non-cacheable. Skip cache maintenance for TCM addresses
 * to avoid bus errors from xthal dcache region operations.
 * addr=0 means whole-cache operation, should not be skipped. */
static inline int hal_cache_addr_in_tcm(uint32_t addr)
{
    if (addr == 0)
        return 0;
    if (addr >= HIFI4_DTCM_BASE && addr < HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE)
        return 1;
    if (addr >= HIFI4_ITCM_BASE && addr < HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE)
        return 1;
    return 0;
}

uint8_t hal_cache_enable(enum HAL_CACHE_ID_T id)
{
    return 0;
}

uint8_t hal_cache_disable(enum HAL_CACHE_ID_T id)
{
    return 0;
}

uint8_t hal_cache_invalidate(enum HAL_CACHE_ID_T id, uint32_t addr, uint32_t size) {
    if (hal_cache_addr_in_tcm(addr))
        return 0;
    if (id == HAL_CACHE_ID_D_CACHE)
        xthal_dcache_region_invalidate((void*)addr, size);
    else if (id == HAL_CACHE_ID_I_CACHE)
        xthal_icache_region_invalidate((void*)addr, size);
    else
        return -1;
    return 0;
}

uint8_t hal_cache_writeback(enum HAL_CACHE_ID_T id, uint32_t addr, uint32_t size) {
    if (hal_cache_addr_in_tcm(addr))
        return 0;
    if (id == HAL_CACHE_ID_D_CACHE)
        xthal_dcache_region_writeback((void*)addr, size);
    else
        return -1;
    return 0;
}

uint8_t hal_cache_sync(enum HAL_CACHE_ID_T id, uint32_t addr, uint32_t size) {
    if (hal_cache_addr_in_tcm(addr))
        return 0;
    if (id == HAL_CACHE_ID_D_CACHE)
        xthal_dcache_region_writeback_inv((void*)addr, size);
    else
        return -1;
    return 0;
}

uint8_t hal_cache_flush(enum HAL_CACHE_ID_T id, uint32_t addr, uint32_t size) {
    return hal_cache_sync(id, addr, size);
}

uint8_t hal_cache_invalidate_all(enum HAL_CACHE_ID_T id)
{
    if (id == HAL_CACHE_ID_D_CACHE) {
        xthal_dcache_all_invalidate();
    } else if (id == HAL_CACHE_ID_I_CACHE) {
        xthal_icache_all_invalidate();
    }

    return 0;
}

uint8_t hal_cache_sync_all(enum HAL_CACHE_ID_T id)
{
    if (id == HAL_CACHE_ID_D_CACHE) {
        xthal_dcache_all_writeback_inv();
    } else if (id == HAL_CACHE_ID_I_CACHE) {
        xthal_icache_all_invalidate();
        xthal_icache_sync();
    }

    return 0;
}

