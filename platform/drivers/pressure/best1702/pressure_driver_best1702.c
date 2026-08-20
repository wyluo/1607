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
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(pressure_driver)
#include "hal_timer.h"
#include "audioflinger.h"
#include "hal_aud.h"
#include "codec_int.h"
#include "string.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "tgt_hardware.h"
#include "pressure_core.h"

static int pressure_adc_enable(bool on)
{
    if (on) {
        codec_pressure_open(AUD_SAMPRATE_8000);
    } else {
        codec_pressure_close();
    }
    return 0;
}

/* Ensure that 'sample_num' does not exceed the actual buffer size of 'sample'. */
void pressure_sensor_adc_raw_get(struct pressure_sample_data *sample, uint8_t sample_num)
{
    if (sample == NULL || sample_num == 0 || sample_num > PRESSURE_RAW_DATA) {
        ASSERT(false, "%s: invalid input! sample=%p, sample_num=%d", __func__, sample, sample_num);
    }
    uint32_t raw_data;
    af_lock_thread();
    pressure_adc_enable(true);
    af_unlock_thread();
    osDelay(3);

    for (uint8_t i = 0; i < sample_num; i++) {
        raw_data = hal_codec_adc_pressure_data();

        sample[i].value = ((int32_t)(raw_data << 11)) >> 11;

        hal_sys_timer_delay_us(125);

        // TRACE(0, "pressure value: %d (raw: 0x%X)", sample[i].value, raw_data);
    }

    af_lock_thread();
    pressure_adc_enable(false);
    af_unlock_thread();
}

void pressure_sensor_init(struct PRESSURE_CFG_T * press_cfg)
{
    analog_aud_adc_force_precharge_enable(PRESSURE_MIC_CH, false);
    analog_aud_adc_set_op3_ibit_for_pressure(PRESSURE_MIC_CH);
}

void pressure_sensor_deinit(void)
{
    analog_aud_adc_force_precharge_disable(PRESSURE_MIC_CH);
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
