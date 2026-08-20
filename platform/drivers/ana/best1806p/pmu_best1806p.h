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
#ifndef __PMU_BEST1806P_H__
#define __PMU_BEST1806P_H__

#ifdef __cplusplus
extern "C" {
#endif

extern const struct PMU_DRV_BOOT_OPS_T pmu_1806p_drv_boot_ops;

extern const struct PMU_DRV_OPS_T pmu_1806p_drv_ops;

void pmu_1806p_psc_codec_enable(int enable);

void pmu_1806p_psc_mip_enable(int enable);

void pmu_1806p_vext2_bypass_enable(int enable);

void pmu_1806p_vext2_ramp_volt(uint16_t volt_mv, uint16_t volt_mv_sleep, int8_t volt_comp);

void pmu_1806p_vdig_codec_ramp_volt(uint16_t volt_mv, int8_t volt_comp);

enum HAL_GPIO_DIR_T pmu_1806p_gpio_pin_get_dir(enum HAL_GPIO_PIN_T pin);

void pmu_1806p_gpio_pin_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir);

void pmu_1806p_gpio_pin_set_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir, uint8_t val_for_out);

void pmu_1806p_gpio_pin_set(enum HAL_GPIO_PIN_T pin);

void pmu_1806p_gpio_pin_clr(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_1806p_gpio_pin_get_input_val(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_1806p_gpio_pin_get_output_val(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_1806p_gpio_setup_irq(enum HAL_GPIO_PIN_T pin, const struct HAL_GPIO_IRQ_CFG_T *cfg);

enum HAL_GPIO_BOTH_EDGE_IRQ_TYPE_T pmu_1806p_gpio_both_edge_irq_type_get(enum HAL_GPIO_PIN_T pin);

uint32_t pmu_1806p_gpio_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);

uint32_t pmu_1806p_gpio_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val);

uint32_t pmu_1806p_gpio_set_io_bank_pull_select(uint32_t bank, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);

void pmu_1806p_gpio_set_i2c_sw(enum HAL_GPIO_PIN_T pin, int enable);

void pmu_1806p_gpio_set_connect_function(enum HAL_GPIO_PIN_T pin, int enable);

void pmu_1806p_vana_init_volt(uint16_t mv);

#ifdef __cplusplus
}
#endif

#endif
