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
#ifndef __HAL_IRQC_H__
#define __HAL_IRQC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

void hal_irqc_enable(void);

void hal_irqc_disable(void);

int hal_irqc_get_cause(uint32_t *val, uint32_t cnt);

int hal_irqc_get_status(uint32_t *val, uint32_t cnt);

int hal_irqc_get_mask(uint32_t *val, uint32_t cnt);

int hal_irqc_mask_set(uint32_t irq);

int hal_irqc_mask_clear(uint32_t irq);

int hal_irqc_cause_active(uint32_t irq);

int hal_irqc_status_active(uint32_t irq);

int hal_irqc_mask_active(uint32_t irq);

#ifdef __cplusplus
}
#endif

#endif
