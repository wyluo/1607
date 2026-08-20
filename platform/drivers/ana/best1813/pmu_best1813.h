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
#ifndef __PMU_BEST1813_H__
#define __PMU_BEST1813_H__

#ifdef __cplusplus
extern "C" {
#endif

extern const struct PMU_DRV_BOOT_OPS_T pmu_1813_drv_boot_ops;

extern const struct PMU_DRV_OPS_T pmu_1813_drv_ops;

void pmu_1813_config_power_protect(void);

uint8_t pmu_1813_get_vcore_abort_source(void);

uint8_t pmu_1813_get_vana_abort_source(void);

uint8_t pmu_1813_get_vhppa_abort_source(void);

void pmu_1813p_vana_init_volt(uint16_t mv);

void pmu_1813_vdig_codec_ramp_volt(uint16_t volt_mv, int8_t volt_comp);

void pmu_1813_vdig_codec_enable(void);

void pmu_1813_set_buck_vana_vref_sel_0p3(bool enable);

#ifdef __cplusplus
}
#endif

#endif
