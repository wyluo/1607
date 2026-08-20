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
#include "cmsis.h"
#include "analog.h"
#include "pmu.h"
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(extanalog)
#include CHIP_SPECIFIC_HDR(pressure_driver)
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_gpio.h"

static const EXT_ANA_IF_T *press_curr_driver = NULL;

static void pressure_ext_driver_init(void)
{
    uint32_t pmu_type = pmu_get_chip_type();
    switch (pmu_type) {

        case PMU_CHIP_TYPE_1809:
            press_curr_driver = &analog1809_driver;
            break;

        default:
            press_curr_driver = NULL;
            break;
    }
}

//reg_sar_press_delta_thre[15:0]
static void pressure_sensor_threshold_set(uint16_t threshold)
{
    if (press_curr_driver != NULL) {
        press_curr_driver->aud_press_delta_threshold_set(threshold);
    }
}

int pressure_sensor_irq_get_active(void)
{
    if (press_curr_driver != NULL) {
        return press_curr_driver->aud_press_irq_get_active();
    }
    return 1;
}

void pressure_sensor_irq_clr(void)
{
    if (press_curr_driver != NULL) {
        press_curr_driver->aud_press_irq_clr();
    }
}

void pressure_sensor_irq_enable(bool en)
{
    if (press_curr_driver != NULL) {
        press_curr_driver->aud_press_irq_enable(en);
    }
}

static void pressure_sensor_adc_raw_previous_get(struct pressure_sample_data *sample, uint8_t num)
{
    if (press_curr_driver != NULL) {
        for(int i=0; i<num; i++) {
            sample[i].value = press_curr_driver->aud_press_adc_raw_ch1_previous_get(i);
            // TRACE(0, "sample[%d].value:%x", i, sample[i].value);
        }
    }
}

void pressure_sensor_adc_raw_get(struct pressure_sample_data *sample, uint8_t num)
{
    if (press_curr_driver != NULL) {
        pressure_sensor_adc_raw_previous_get(sample, num-1);
        sample[num-1].value = press_curr_driver->aud_press_adc_raw_ch1_get();
        // TRACE(0, "sample[%d].value:%x", num-1, sample[num-1].value);
    }
}

void pressure_sensor_bias(bool en)
{
    static bool init_done = false;
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_tport[] = {
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    if (press_curr_driver != NULL) {
        if (!init_done) {
            for (int i=0;i<sizeof(iomux_tport)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP);i++){
                hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&iomux_tport[i], 1);
                hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)iomux_tport[i].pin, HAL_GPIO_DIR_OUT, 0);
            }
            init_done = true;
        }

        if (en) {
            hal_gpio_pin_set(HAL_GPIO_PIN_P2_6);
        } else {
            hal_gpio_pin_clr(HAL_GPIO_PIN_P2_6);
        }
    }
}

void pressure_sensor_init(struct PRESSURE_CFG_T * press_cfg)
{
    pressure_ext_driver_init();
    if (press_curr_driver != NULL) {
        pressure_sensor_threshold_set(0x150);
        pressure_sensor_bias(true);
        press_curr_driver->aud_sar_press_detector_config(press_cfg->num_sel, press_cfg->done_time, press_cfg->det_period, press_cfg->wait_time);
        press_curr_driver->aud_press_det_en();
    }
}
