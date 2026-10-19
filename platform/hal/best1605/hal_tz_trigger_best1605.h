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
#ifndef __HAL_TZ_TRIGGER_BEST1605_H__
#define __HAL_TZ_TRIGGER_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include "cmsis.h"

#ifdef ARM_CMSE
#define TZ_TRIGGER_RX_IRQ                   DSP2MCU_DATA3_IRQn
#else
#define TZ_TRIGGER_RX_IRQ                   DSP2MCU_DATA2_IRQn
#endif

static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;

static inline int hal_mcu2cp_peer_irq_set()
{
#if defined(ARM_CMSE)
    cmu->DSP2M55_IRQ_SET = CMU_DSP2M55_DATA2_IND_SET;
#else
    cmu->DSP2M55_IRQ_SET = CMU_DSP2M55_DATA3_IND_SET;
#endif
    return 0;
}

static inline int hal_mcu2cp_local_irq_clear()
{
#if defined(ARM_CMSE)
    cmu->DSP2M55_IRQ_CLR = CMU_DSP2M55_DATA3_IND_CLR;
#else
    cmu->DSP2M55_IRQ_CLR = CMU_DSP2M55_DATA2_IND_CLR;
#endif
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif


