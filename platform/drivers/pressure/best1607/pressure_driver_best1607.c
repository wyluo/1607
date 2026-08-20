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

#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "analog.h"
#include CHIP_SPECIFIC_HDR(pressure_driver)
#include "hal_timer.h"
#include "hal_trace.h"
#include "pressure_core.h"

/* Ensure that 'sample_num' does not exceed the actual buffer size of 'sample'. */
void pressure_sensor_adc_raw_get(struct pressure_sample_data *sample, uint8_t sample_num)
{
    if (sample == NULL || sample_num == 0 || sample_num > PRESSURE_RAW_DATA) {
        ASSERT(false, "%s: invalid input! sample=%p, sample_num=%d", __func__, sample, sample_num);
    }
    uint32_t raw_data;
    analog_aud_sar_adc_press_enable(true);
    for (uint8_t i = 0; i < sample_num; i++) {
        raw_data = analog_aud_sar_adc_pressure_data_get();
        sample[i].value = raw_data;
        hal_sys_timer_delay_us(6);
    }

    analog_aud_sar_adc_press_enable(false);
}

void pressure_sensor_init(struct PRESSURE_CFG_T * press_cfg)
{

}

void pressure_sensor_deinit(void)
{

}

int pressure_sensor_irq_get_active(void)
{
    return 0;
}

void pressure_sensor_irq_clr(void)
{
}

void pressure_sensor_irq_enable(bool en)
{
}
