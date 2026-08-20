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
#ifdef CAPSENSOR_ENABLE
#ifndef __CAPSENSOR_BEST1810P_H__
#define __CAPSENSOR_BEST1810P_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "capsensor_driver.h"

void capsensor_1810p_setup_cfg(struct CAPSENSOR_CFG_T * cap_cfg);

int capsensor_1810p_get_raw_data(struct capsensor_sample_data *sample, int num);

void capsensor_1810p_fp_mode_set_mask(void);

void capsensor_1810p_fp_mode_clr_mask(void);

void capsensor_1810p_fp_mode_clear_irq(void);

#ifdef __cplusplus
}
#endif

#endif /*__CAPSENSOR_BEST1810P_H__*/
#endif /*CAPSENSOR_ENABLE*/
