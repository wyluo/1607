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
#include "eaudio_device_a2dp_source_thread_delay.h"

#include "cmsis_os.h"
#include "hal_timer.h"

#include "bt_service.h"

// eaudio device related defines
#define PCM_BUFF_SIZE        (3840)
#define THREAD_PEROID_MS     (18)
#define FRAME_LENGTH_SAMPLES (960)
typedef enum {
    THREAD_STATE_IDLE = 0,
    THREAD_STATE_RUNNING,
} thread_state_t;

static unsigned int last_time_ms = 0;
static unsigned char pcm_buff[PCM_BUFF_SIZE];
static void a2dp_source_thread(void const *argument);
osThreadDef(a2dp_source_thread, osPriorityNormal, 1, 1024, "eaudio_dev_a2dp_source_delay_thread");
static osThreadId a2dp_source_thread_id = NULL;
thread_state_t thread_state = THREAD_STATE_IDLE;

// a2dp source related defines
static bts_a2dp_source_t *a2dp_source = NULL;
static int eaudio_device_astd_start_stream(void);
static int eaudio_device_astd_distribute_pcm(unsigned char *pcm, unsigned int pcm_len);

// eaudio device related functions
static void a2dp_source_thread_signal_wait(void)
{
    osSignalWait(0x0, osWaitForever);
}

static void a2dp_source_thread_signal_set(void)
{
    osSignalSet(a2dp_source_thread_id, 0x0);
}

static unsigned int eaudio_device_get_ms(void)
{
    return TICKS_TO_MS(hal_sys_timer_get());
}

static void a2dp_source_process(eaudio_device_t *device)
{
    unsigned int len = 0;
    eaudio_device_event_param_t cb_param;
    unsigned int samples = 0, align_samples = 0;
    unsigned int now_ms = eaudio_device_get_ms();
    unsigned int elipse = now_ms-last_time_ms;
    last_time_ms = now_ms;

    samples = device->format->sample_rate * elipse/ 1000;
    align_samples = samples;

    len = samples * device->sample_size;
    //if (len > PCM_BUFF_SIZE)
        len = PCM_BUFF_SIZE;

    cb_param.device          = device;
    cb_param.device_data     = device->device_data;
    cb_param.p.pull.buff     = pcm_buff;
    cb_param.p.pull.buff_len = len;
    device->cb(EAUDIO_DEVICE_EVENT_PULL, &cb_param);

    EAUDIO_LOGD("a2dp_source_thread_delay:elipse %d ms, need %d samples", elipse, samples);
    EAUDIO_LOGD("a2dp_source_thread_delay:align to %d samples, final pull %d bytes", align_samples, len);

    eaudio_device_astd_distribute_pcm(pcm_buff, len);
}

static void a2dp_source_thread(void const *argument)
{
    while (1) {
        switch (thread_state) {
            case THREAD_STATE_RUNNING:
            {
                a2dp_source_process((eaudio_device_t *)argument);
                osDelay(THREAD_PEROID_MS);
            }
            break;
            case THREAD_STATE_IDLE:
            default:
            {
                a2dp_source_thread_signal_wait();
            }
            break;
        }
    }
}

static int eaudio_device_open(eaudio_device_t *device, eaudio_device_callback_t cb, void *device_data)
{
    device->cb = cb;
    device->device_data = device_data;
    device->sample_size = device->format->bits/8 * device->format->channel_num;

    thread_state = THREAD_STATE_IDLE;
    a2dp_source_thread_id = osThreadCreate(osThread(a2dp_source_thread), device);

    return 0;
}

static int eaudio_device_close(eaudio_device_t *device)
{
    thread_state = THREAD_STATE_IDLE;
    return 0;
}

static int eaudio_device_start(eaudio_device_t *device)
{
    last_time_ms = eaudio_device_get_ms();
    thread_state = THREAD_STATE_RUNNING;
    a2dp_source_thread_signal_set();
    eaudio_device_astd_start_stream();

    return 0;
}

static int eaudio_device_stop(eaudio_device_t *device)
{
    thread_state = THREAD_STATE_IDLE;
    return 0;
}

static eaudio_format_t format = {
    .bits = EAUDIO_BITS_16,
    .sample_rate = EAUDIO_SAMPLERATE_48000,
    .channel_num = EAUDIO_CHANNEL_NUM_2,
};

eaudio_device_t eaudio_device_a2dp_source_thread_delay = {
    .period_samples = FRAME_LENGTH_SAMPLES,
    .device_type = EAUDIO_DEVICE_OUT_A2DP_SOURCE,
    .format = &format,
    .open = eaudio_device_open,
    .close = eaudio_device_close,
    .start = eaudio_device_start,
    .stop = eaudio_device_stop,
};

// a2dp source related functions
static int eaudio_device_astd_start_stream(void)
{
    if (a2dp_source != NULL) {
        bts_a2dp_source_start_stream(a2dp_source);
    }

    return 0;
}

static int eaudio_device_astd_distribute_pcm(unsigned char *pcm, unsigned int pcm_len)
{
    if (a2dp_source != NULL) {
        bts_a2dp_source_write_pcm(a2dp_source, pcm, pcm_len);
    }

    return 0;
}

int eaudio_device_astd_set_a2dp_source(bts_a2dp_source_t *source)
{
    a2dp_source = source;

    return 0;
}

int eaudio_device_astd_reconfig_a2dp_source(bts_a2dp_source_t *source, int sample_rate, int channel_bum, int bits)
{
    if (a2dp_source == source) {
        // TODO
    }

    return 0;
}