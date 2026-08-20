/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __AUD_ADDA_TOOL_H__
#define __AUD_ADDA_TOOL_H__

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ADDA tool driver is used to implement CODEC hardare audio quality(such as SNR and THD) tests by
 * ADC-DAC loop.
 * When ADC-DAC loop starts, the DAC will output the sound data comes from ADC sampling interface.
 * If the ADDA tool is enabled, the DAC outputs a test wave signal, then ADC is able to sample the
 * signal back from DAC's output interface. After ADDA tool driver gets enough ADC's sampling data,
 * it starts to caculate the SNR and THD value.
 *
 * There are two wave type for adda tool driver. The ADDA_TOOL_WAVE_TYPE_OUT is the wave
 * of output from DAC interface. And ADDA_TOOL_WAVE_TYPE_IN is the wave of inputs from ADC
 * interface.
 */

/* adda tool test wave's frequency value, 1KHz as default value */
#ifndef ADDA_TOOL_TEST_WAVE_HZ
#define ADDA_TOOL_TEST_WAVE_HZ 1000
#endif

enum ADDA_TOOL_WAVE_TYPE_T {
    ADDA_TOOL_WAVE_OUT,
    ADDA_TOOL_WAVE_IN,

    ADDA_TOOL_WAVE_QTY,
};

typedef struct {
    bool start;
    bool ready;
    bool int_data;
    uint32_t skip_cnt;
} aud_ctrl_t;

typedef struct {
    float *buf;
    uint32_t buf_size;
    uint32_t freq;
    uint32_t samp_rate;
    uint32_t samp_size;
    uint32_t samp_chan;
    uint32_t samp_count;
    uint32_t rpos;
    uint32_t wpos;
    float amp;
    float swgain;
    aud_ctrl_t ctrl;
} aud_wave_t;

int adda_tool_init_wave(enum ADDA_TOOL_WAVE_TYPE_T type,
    uint32_t f, uint32_t fs, uint32_t bits, uint32_t chan_num, uint32_t ms);
int adda_tool_start(enum ADDA_TOOL_WAVE_TYPE_T type, bool on);
void adda_tool_set_play_wave_type(enum ADDA_TOOL_WAVE_TYPE_T type);
void adda_tool_print_data(const char *title, enum ADDA_TOOL_WAVE_TYPE_T type);
uint32_t adda_tool_wave_data_handler(enum ADDA_TOOL_WAVE_TYPE_T type, uint8_t *buf, uint32_t len);
void adda_tool_process(void);

#ifdef __cplusplus
}
#endif

#endif
