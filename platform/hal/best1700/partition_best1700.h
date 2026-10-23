/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __PARTITION_BEST1700_H__
#define __PARTITION_BEST1700_H__

#ifdef CHIP_SUBSYS_BTH
#include CHIP_SPECIFIC_HDR(partition_bth)
#else
#include CHIP_SPECIFIC_HDR(partition_sys)
#endif

__STATIC_FORCEINLINE uint32_t TZ_aon_reg_secure_set(void)
{
    uint32_t lock = 0;
#if defined(ARM_CMSE) && !defined(CHIP_SUBSYS_BTH)
    if (SAU->CTRL & SAU_CTRL_ENABLE_Msk) {
        lock = int_lock();
        SAU->RNR  = 7;
        SAU->RBAR = AON_CMU_BASE & SAU_RBAR_BADDR_Msk;
        SAU->RLAR = ((AON_CMU_BASE + 0x00010000) & SAU_RLAR_LADDR_Msk) | 1U;
        __DSB();
        __ISB();
    }
#endif
    return lock;
}

__STATIC_FORCEINLINE void TZ_aon_reg_secure_clear(uint32_t lock)
{
#if defined(ARM_CMSE) && !defined(CHIP_SUBSYS_BTH)
    if (SAU->CTRL & SAU_CTRL_ENABLE_Msk) {
        SAU->RNR  = 7;
        SAU->RLAR = 0;
        __DSB();
        __ISB();
        int_unlock(lock);
    }
#endif
}

#endif
