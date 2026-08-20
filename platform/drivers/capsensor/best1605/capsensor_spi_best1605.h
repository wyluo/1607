/***************************************************************************
 *
 * Copyright 2024-2024 BES.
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
#ifndef __CAPSENSOR_SPI_BEST1605_H__
#define __CAPSENSOR_SPI_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_gpio.h"
#include "capsensor_driver.h"

enum CAP_IRQ_MODE_T{
    FP_MODE_RD_INT, //0
    PRESS_INT,      //1
};

#define DURATION_HIGH       900
#define DURATION_LOW        600
#define HAL_GPIO_I2C_DELAY(duration)    hal_sys_timer_delay_ns(duration);

struct GPIO_CAPSPI_CONFIG_T {
    enum HAL_GPIO_PIN_T clk;
    enum HAL_GPIO_PIN_T cs;
    enum HAL_GPIO_PIN_T tx;
    enum HAL_GPIO_PIN_T rx;
    uint32_t speed;
    uint8_t isOpen;  // initial value is 0
};

#define CAPSENSOR_BASELINE_DOWN     false
#define CAPSENSOR_BASELINE_UP       true

enum CAPSENSOR_BASELINE_GEAR_T {
    CAPSENSOR_BASELINE_GEAR_LOW    = 0,
    CAPSENSOR_BASELINE_GEAR_MID    = 1,
    CAPSENSOR_BASELINE_GEAR_HIGH   = 2,
};

struct BASELINE_CALIB_POSITION_T {
    uint16_t baseline_val;
    float baseline_c_dac;
    float sdm_c_dac;
    int32_t sdm_compensate_value;
};

typedef void (*CAPSENSOR_RAW_DATA_PROCESS_CALLBACK)(struct capsensor_sample_data *sample, uint8_t cap_num);

typedef void (*CAPSENSOR_BASELINE_ADJUST_CALLBACK)(uint8_t ch, bool is_baseline_up, enum CAPSENSOR_BASELINE_GEAR_T gear, uint16_t baseline);

void capsensor_register_raw_data_process_callback(CAPSENSOR_RAW_DATA_PROCESS_CALLBACK callback);

void capsensor_sdm_range_extension_process_register(void);

void capsensor_fp_mode_set_mask(void);

void capsensor_fp_mode_clr_mask(void);

void capsensor_fp_mode_clear_irq(void);

int capsensor_spi_init(void);

void capsensor_baseline_dr(uint32_t* baseline_value_p, uint32_t* baseline_value_n);

void capsensor_baseline_reg_read(uint32_t* baseline_value_p, uint32_t* baseline_value_n);

void capsensor_set_baseline_dr_flag(bool m_baseline_dr_flag);

void capsensor_set_baseline_position_calibration_enabled(bool m_calib_baseline_position_flag);

void capsensor_set_baseline_adjust_callback(CAPSENSOR_BASELINE_ADJUST_CALLBACK cb);

void capsensor_get_baseline_calib_table_info(uint32_t *table_bytes, uint32_t *entry_count);

void capsensor_get_baseline_calib_table(struct BASELINE_CALIB_POSITION_T *table, uint32_t table_bytes);

struct BASELINE_CALIB_POSITION_T *capsensor_get_baseline_calib_table_ptr(void);

void capsensor_set_baseline_calib_table(const struct BASELINE_CALIB_POSITION_T *table, uint32_t table_bytes);

void capsensor_clear_baseline_calib_table(void);

#ifdef __cplusplus
}
#endif

#endif

