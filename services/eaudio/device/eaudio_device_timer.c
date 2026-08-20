/**************************************[*************************************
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eaudio.h"
#include "eaudio_defines.h"
#include "eaudio_device.h"
#include "eaudio_device_timer.h"

#include "cmsis_os.h"
#include "hal_timer.h"

#define FRAME_LENGTH_SAMPLES (960)
#define TIMER_PEROID_MS      (20)
#define TIMER_PCM_BUFF_SIZE  (4096)

static void eaudio_device_timer_handler(void const *param);
osTimerDef (eaudio_device_timer, eaudio_device_timer_handler);
static osTimerId eaudio_device_timer_id = NULL;
static unsigned int last_time_ms = 0;

static unsigned char timer_pcm_buff[TIMER_PCM_BUFF_SIZE];

unsigned int eaudio_device_timer_get_ms(void)
{
    return TICKS_TO_MS(hal_sys_timer_get());
}

static void eaudio_device_timer_handler(void const *param)
{
    unsigned int len = 0;
    eaudio_device_event_param_t cb_param;
    unsigned int samples = 0, align_samples = 0;
    eaudio_device_t *device = (eaudio_device_t *)param;
    unsigned int now_ms = eaudio_device_timer_get_ms();
    unsigned int elipse = now_ms-last_time_ms;
    last_time_ms = now_ms;

    (void)device;

    samples = device->format->sample_rate * elipse/ 1000;
    align_samples = samples;


    len = samples * device->sample_size;
    if (len > TIMER_PCM_BUFF_SIZE)
        len = TIMER_PCM_BUFF_SIZE;

    cb_param.device          = device;
    cb_param.device_data     = device->device_data;
    cb_param.p.pull.buff     = timer_pcm_buff;
    cb_param.p.pull.buff_len = len;
    device->cb(EAUDIO_DEVICE_EVENT_PULL, &cb_param);

    EAUDIO_LOGD("eaudio_device_timer:elipse %d ms, need %d samples", elipse, samples);
    EAUDIO_LOGD("eaudio_device_timer:align to %d samples, final pull %d bytes", align_samples, len);
}

static int eaudio_device_open(eaudio_device_t *device, eaudio_device_callback_t cb, void *device_data)
{
    device->cb = cb;
    device->device_data = device_data;
    device->sample_size = device->format->bits/8 * device->format->channel_num;

    eaudio_device_timer_id = osTimerCreate(osTimer(eaudio_device_timer), osTimerPeriodic, device);

    return 0;
}

static int eaudio_device_close(eaudio_device_t *device)
{
    return 0;
}

static int eaudio_device_start(eaudio_device_t *device)
{
    last_time_ms = eaudio_device_timer_get_ms();
    osTimerStart(eaudio_device_timer_id, TIMER_PEROID_MS);
    return 0;
}

static int eaudio_device_stop(eaudio_device_t *device)
{
    osTimerStop(eaudio_device_timer_id);
    return 0;
}

static eaudio_format_t timer_format = {
    .bits = EAUDIO_BITS_16,
    .sample_rate = EAUDIO_SAMPLERATE_48000,
    .channel_num = EAUDIO_CHANNEL_NUM_2,
};

eaudio_device_t eaudio_device_timer = {
    .period_samples = FRAME_LENGTH_SAMPLES,
    .device_type = EAUDIO_DEVICE_OUT_TIMER,
    .format = &timer_format,
    .open = eaudio_device_open,
    .close = eaudio_device_close,
    .start = eaudio_device_start,
    .stop = eaudio_device_stop,
};