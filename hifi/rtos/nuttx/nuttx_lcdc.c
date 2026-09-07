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
#include <stdio.h>
#include "string.h"
#include "plat_addr_map.h"
#include "hal_sysfreq.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "hal_cache.h"

#include <nuttx/config.h>

#ifdef CONFIG_LCD

void bes_lcdc_sysfreq_lock(void)
{
#if defined(CONFIG_ARCH_CORTEXA7)
    return;
#endif
#if defined(CONFIG_ARCH_CHIP_BES2003)
    hal_sysfreq_req(HAL_SYSFREQ_USER_LCDC, HAL_CMU_FREQ_390M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_LCDC, HAL_CMU_FREQ_104M);
#endif
}

void bes_lcdc_sysfreq_unlock(void)
{
#if defined(CONFIG_ARCH_CORTEXA7)
    return;
#endif
    hal_sysfreq_req(HAL_SYSFREQ_USER_LCDC, HAL_CMU_FREQ_32K);
}

int bes_lcdc_get_te_pin(void)
{
    return hal_iomux_get_dsi_te_pin();
}

bool bes_lcdc_cached_check(uint32_t addr)
{
#if defined(PSRAM_NC_BASE) && defined(PSRAM_SIZE) && (PSRAM_SIZE > 0)
    if (addr >= PSRAM_NC_BASE && addr < (PSRAM_NC_BASE+PSRAM_SIZE))
        return false;
#endif
#if defined(PSRAMUHS_NC_BASE) && defined(PSRAMUHS_SIZE) && (PSRAMUHS_SIZE > 0)
    if (addr >= PSRAMUHS_NC_BASE && addr < (PSRAMUHS_NC_BASE+PSRAMUHS_SIZE))
        return false;
#endif
#if defined(M55_DTCM_BASE) && defined(M55_DTCM_SIZE) && (M55_DTCM_SIZE > 0)
    if (addr >= M55_DTCM_BASE && addr < (M55_DTCM_BASE+M55_DTCM_SIZE))
        return false;
#endif
#if defined(M55C0_DTCM_BASE) && defined(M55C0_DTCM_SIZE) && (M55C0_DTCM_SIZE > 0)
    if (addr >= M55C0_DTCM_BASE && addr < (M55C0_DTCM_BASE+M55C0_DTCM_SIZE))
        return false;
#endif
#if defined(M55C1_DTCM_BASE) && defined(M55C1_DTCM_SIZE) && (M55C1_DTCM_SIZE > 0)
    if (addr >= M55C1_DTCM_BASE && addr < (M55C1_DTCM_BASE+M55C1_DTCM_SIZE))
        return false;
#endif
    return true;
}

int bes_lcdc_hal_cache_sync(uint32_t addr, uint32_t len)
{
    return hal_cache_sync(HAL_CACHE_ID_D_CACHE, addr, len);
}

#endif
