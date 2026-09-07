/***************************************************************************
 *
 * Copyright 2021-2023 BES.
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
#ifndef __DSP_IRQC_H__
#define __DSP_IRQC_H__

#include "plat_addr_map.h"
#include "cmsis.h"

#ifdef __cplusplus
extern "C" {
#endif

void dsp_irqc_print(void);

int dsp_irqc_register(IRQn_Type irq, void(*cb)(void*priv), void*priv);

int dsp_irqc_enable(IRQn_Type irq);

int dsp_irqc_disable(IRQn_Type irq);

int dsp_irqc_get_active(IRQn_Type irq);

#ifdef __cplusplus
}
#endif

#endif
