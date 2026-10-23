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
#ifndef __HAL_PMU_BEST1700_H__
#define __HAL_PMU_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

void hal_pmu_set_model_id(unsigned int id);

void hal_pmu_set_device_id(unsigned int id);

void hal_pmu_security_cache_enable(void);

void hal_pmu_security_cache_disable(void);

void hal_pmu_rf_tst_buf_enable(void);

void hal_pmu_rf_tst_buf_disable(void);

#ifdef __cplusplus
}
#endif

#endif

