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
#ifndef __PMU_BEST1810P_H__
#define __PMU_BEST1810P_H__

#ifdef __cplusplus
extern "C" {
#endif

extern const struct PMU_DRV_BOOT_OPS_T pmu_1810p_drv_boot_ops;

extern const struct PMU_DRV_OPS_T pmu_1810p_drv_ops;

void pmu_1810p_psc_codec_enable(int enable);

void pmu_1810p_psc_capsensor_enable(int enable);

void pmu_1810p_psc_fuel_gauge_enable(int enable);

void pmu_1810p_psc_pwm_enable(int enable);

void pmu_1810p_psc_sdio_enable(int enable);

uint16_t pmu_1810p_vext2vsensor_mv_to_val(uint16_t mv);

void pmu_1810p_vext2vsensor_set_volt(enum PMU_VEXT2VSENSOR_ID_T id, uint16_t volt);

void pmu_1810p_vext2vsensor2_enable(int enable);

void pmu_1810p_vext2vsensor3_enable(int enable);

void pmu_1810p_vext2vsensor4_enable(int enable);

void pmu_1810p_vext2vsensor5_enable(int enable);

uint16_t pmu_1810p_vaon_mv_to_val(uint16_t mv);

void pmu_1810p_vaon_enable(int enable);

void pmu_1810p_vaon_set_volt(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);

void pmu_1810p_pogo_ac_present_set_irq_handler(PMU_POGO_AC_PRESENT_IRQ_HANDLER_T handler);

void pmu_1810p_pogo_ac_present_init(void);

void pmu_1810p_pogo_standby_set_irq_handler(PMU_POGO_STANDBY_IRQ_HANDLER_T handler);

void pmu_1810p_pogo_standby_init(void);

void pmu_1810p_pogo_over_charger_set_irq_handler(PMU_POGO_OVER_CHARGER_IRQ_HANDLER_T handler);

void pmu_1810p_pogo_over_charger_init(void);

uint8_t pmu_1810p_get_vhppa_abort_source(void);

void pmu_1810p_buck_vhppa_oscp_enable(void);

#ifdef __cplusplus
}
#endif

#endif
