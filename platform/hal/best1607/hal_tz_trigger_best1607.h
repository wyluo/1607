/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __HAL_TZ_TRIGGER_BEST1607_H__
#define __HAL_TZ_TRIGGER_BEST1607_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include "cmsis.h"

#ifdef CHIP_SUBSYS_BTH
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#ifdef ARM_CMSE
#define TZ_TRIGGER_RX_IRQ                   CP2MCU_DATA3_IRQn
#else
#define TZ_TRIGGER_RX_IRQ                   MCU2CP_DONE3_IRQn
#endif

static struct CMU_T * const bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

#else
#include CHIP_SPECIFIC_HDR(reg_cmu)
#ifdef ARM_CMSE
#define TZ_TRIGGER_RX_IRQ                   M55C0_M55C0_DATA_IRQn
#else
#define TZ_TRIGGER_RX_IRQ                   M55C0_M55C0_DONE_IRQn
#endif

static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;

#endif

static inline int hal_mcu2cp_peer_irq_set(void)
{
#ifdef CHIP_SUBSYS_BTH
#if defined(ARM_CMSE)
    bthcmu->MCU2CP_IRQ_SET = BTH_CMU_CORE1TO0_DATA3_DONE_SET;
#else
    bthcmu->MCU2CP_IRQ_SET = BTH_CMU_CORE0TO1_DATA3_IND_SET;
#endif
#else
#if defined(ARM_CMSE)
    cmu->M552DSP_IRQ_SET1 = CMU_M55C0_2_M55C0_DATA_DONE_SET;
#else
    cmu->M552DSP_IRQ_SET1 = CMU_M55C0_2_M55C0_DATA_IND_SET;
#endif
#endif
    return 0;
}

static inline int hal_mcu2cp_local_irq_clear(void)
{
#ifdef CHIP_SUBSYS_BTH
#if defined(ARM_CMSE)
    bthcmu->MCU2CP_IRQ_CLR = BTH_CMU_CORE0TO1_DATA3_IND_CLR;
#else
    bthcmu->MCU2CP_IRQ_CLR = BTH_CMU_CORE1TO0_DATA3_DONE_CLR;
#endif
#else
#if defined(ARM_CMSE)
    cmu->M552DSP_IRQ_CLR1 = CMU_M55C0_2_M55C0_DATA_IND_CLR;
#else
    cmu->M552DSP_IRQ_CLR1 = CMU_M55C0_2_M55C0_DATA_DONE_CLR;
#endif
#endif
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif


