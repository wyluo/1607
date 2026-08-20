/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifdef I2S_AUDIO_KEY
#include <string.h>
#include "hal_trace.h"
#include "hal_key.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "i2s_audio_key.h"

#ifdef IIC_KEY
static void uart_i2c_switch(void)
{
    static int flag = 0;

    flag ^= 1;

    if (flag) {
        hal_iomux_set_analog_i2c();
        TRACE(1, "i2c on");
    } else {
        hal_iomux_set_uart0();
        TRACE(1, "uart0 on");
    }
}
#endif

int i2s_audio_key_event_process(uint32_t key_code, uint8_t key_event)
{
    TRACE(1, "%s: code=0x%X, event=%u", __func__, key_code, key_event);

    struct i2s_aud_stream_info_t *c = to_audinfo();
    bool i2s_started = c->state.sstart_recv;
    bool codec_started = c->state.sstart_play;

    if (key_event == HAL_KEY_EVENT_CLICK) {
        if (i2s_started && codec_started) {
#ifdef PERF_TEST_POWER_KEY
            if (key_code == PERF_TEST_POWER_KEY) {
                i2s_audio_cmd_enqueue(AUD_CMD_PERF_TEST_POWER);
            }
#endif
#ifdef PA_ON_OFF_KEY
            if (key_code == PA_ON_OFF_KEY) {
                i2s_audio_cmd_enqueue(AUD_CMD_PA_ON_OFF);
            }
#endif
#ifdef ADC_PERF_TEST_POWER_KEY
            if (key_code == HAL_KEY_CODE_PWR) {
                i2s_audio_cmd_enqueue(AUD_CMD_ADC_PERF_TEST_POWER);
            }
#endif
        }
    }
    if (key_event == HAL_KEY_EVENT_LONGPRESS) {
#ifdef PA_ON_OFF_KEY
        if (key_code == PA_ON_OFF_KEY) {
#if 0
            i2s_audio_cmd_enqueue(AUD_CMD_STOP_CALL);
            i2s_audio_cmd_enqueue(AUD_CMD_SWITCH_STREAM_TYPE);
            i2s_audio_cmd_enqueue(AUD_CMD_START_CALL);
#endif
        }
#endif
    }

#ifdef IIC_KEY
    if (key_event == HAL_KEY_EVENT_CLICK) {
        if (key_code == HAL_KEY_CODE_FN1) {
            uart_i2c_switch();
        }
    }
#endif
    return 0;
}

void i2s_audio_key_on(bool on)
{
    if (on) {
        hal_key_open(false, i2s_audio_key_event_process);
    } else {
		hal_key_close();
	}
    TRACE(1, "%s: done", __func__);
}

void i2s_audio_key_init(void)
{
#ifdef I2S_AUDIO_KEY_ON
    i2s_audio_key_on(true);
#endif
}

#endif /* I2S_AUDIO_KEY */
