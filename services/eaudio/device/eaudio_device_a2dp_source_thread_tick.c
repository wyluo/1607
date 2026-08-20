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
#include "eaudio_device_a2dp_source_thread_tick.h"

#include "cmsis_os.h"
#include "hal_timer.h"
#include "hwtimer_list.h"

#include "bt_service.h"

//#define TICK_USE_OS_TIMER
#define TICK_USE_HW_TIMER

//#define PCM_BUFF_SIZE        (3840)
#define PCM_BUFF_SIZE        (3528)
#define TICK_PEROID_MS       (24)
//#define FRAME_LENGTH_SAMPLES (960)
#define FRAME_LENGTH_SAMPLES (882)

static unsigned char pcm_buff[PCM_BUFF_SIZE];

static void ast_thread(void const *argument);
osThreadDef(ast_thread, osPriorityHigh, 1, 1024, "eaudio_dev_a2dp_source_tick_thread");
static osThreadId ast_thread_id = NULL;

osSemaphoreDef(ast_signal);
static osSemaphoreId ast_signal_id = NULL;

#if defined(TICK_USE_OS_TIMER)
static void ast_timer_handler(void const *param);
osTimerDef (ast_timer, ast_timer_handler);
static osTimerId ast_timer_id = NULL;
#elif defined(TICK_USE_HW_TIMER)
HWTIMER_ID ast_hw_timer_id = NULL;
#endif

static bts_a2dp_source_t *a2dp_source = NULL;
static int eaudio_device_astt_start_stream(void);
static int eaudio_device_astt_distribute_pcm(unsigned char *pcm, unsigned int pcm_len);

static unsigned int tick_curr  = 0;
static unsigned int tick_total = 0;

static void ast_signal_init(void)
{
    ast_signal_id = osSemaphoreCreate(osSemaphore(ast_signal), 0);
}

static void ast_signal_wait(void)
{
    osSemaphoreAcquire(ast_signal_id, osWaitForever);
}

static void ast_signal_set(void)
{
    osSemaphoreRelease(ast_signal_id);
}

#if defined(TICK_USE_OS_TIMER)
static void ast_timer_handler(void const *param)
{
    tick_total++;
    ast_signal_set();
}
#elif defined(TICK_USE_HW_TIMER)
static void ast_hw_timer_handler(void *param)
{
    tick_total++;
    ast_signal_set();
    hwtimer_start(ast_hw_timer_id, MS_TO_TICKS(TICK_PEROID_MS));
}
#endif

static void ast_tick_init(void)
{
    tick_curr = tick_total = 0;
#if defined(TICK_USE_OS_TIMER)
    ast_timer_id = osTimerCreate(osTimer(ast_timer), osTimerPeriodic, NULL);
#elif defined(TICK_USE_HW_TIMER)
    if (ast_hw_timer_id == NULL)
        ast_hw_timer_id = hwtimer_alloc((HWTIMER_CALLBACK_T)ast_hw_timer_handler, NULL);
#elif defined(TICK_USE_BT_TIMER)
#endif
}

static void ast_tick_start(void)
{
#if defined(TICK_USE_OS_TIMER)
    osTimerStart(ast_timer_id, TICK_PEROID_MS);
#elif defined(TICK_USE_HW_TIMER)
    hwtimer_start(ast_hw_timer_id, MS_TO_TICKS(TICK_PEROID_MS));
#elif defined(TICK_USE_BT_TIMER)
#endif
}

static void ast_tick_stop(void)
{
#if defined(TICK_USE_OS_TIMER)
    osTimerStop(ast_timer_id);
#elif defined(TICK_USE_HW_TIMER)
    hwtimer_stop(ast_hw_timer_id);
#elif defined(TICK_USE_BT_TIMER)
#endif
}

static void ast_process(eaudio_device_t *device)
{
    unsigned int len = 0;
    unsigned int samples = 0;
    eaudio_device_event_param_t cb_param;

    // samples = device->format->sample_rate * (TICK_PEROID_MS) / 1000;
    samples = FRAME_LENGTH_SAMPLES;

    len = samples * device->sample_size;

    if (len > PCM_BUFF_SIZE)
        len = PCM_BUFF_SIZE;

    cb_param.device          = device;
    cb_param.device_data     = device->device_data;
    cb_param.p.pull.buff     = pcm_buff;
    cb_param.p.pull.buff_len = len;

    device->cb(EAUDIO_DEVICE_EVENT_PULL, &cb_param);

    EAUDIO_LOGD("ast_proc:total tick %d, current proc tick %d, tick peroid =%d samples", tick_total, tick_curr, samples);

    eaudio_device_astt_distribute_pcm(pcm_buff, len);

    ++tick_curr;
}

static void ast_thread(void const *argument)
{
    ast_signal_init();

    while (1) {
        ast_signal_wait();
        ast_process((eaudio_device_t *)argument);
    }
}

static int eaudio_device_open(eaudio_device_t *device, eaudio_device_callback_t cb, void *device_data)
{
    device->cb = cb;
    device->device_data = device_data;
    device->sample_size = device->format->bits/8 * device->format->channel_num;

    ast_tick_init();

    ast_thread_id = osThreadCreate(osThread(ast_thread), device);

    return 0;
}

static int eaudio_device_close(eaudio_device_t *device)
{
    return 0;
}

static int eaudio_device_start(eaudio_device_t *device)
{
    ast_tick_start();

    eaudio_device_astt_start_stream();
    return 0;
}

static int eaudio_device_stop(eaudio_device_t *device)
{
    ast_tick_stop();

    return 0;
}

static eaudio_format_t format = {
    .bits = EAUDIO_BITS_16,
    //.sample_rate = EAUDIO_SAMPLERATE_48000,
    .sample_rate = EAUDIO_SAMPLERATE_44100,
    .channel_num = EAUDIO_CHANNEL_NUM_2,
};

eaudio_device_t eaudio_device_a2dp_source_thread_tick = {
    .period_samples = FRAME_LENGTH_SAMPLES,
    .device_type = EAUDIO_DEVICE_OUT_A2DP_SOURCE,
    .format = &format,
    .open = eaudio_device_open,
    .close = eaudio_device_close,
    .start = eaudio_device_start,
    .stop = eaudio_device_stop,
};

// a2dp source related functions
static int eaudio_device_astt_start_stream(void)
{
    if (a2dp_source != NULL) {
        bts_a2dp_source_start_stream(a2dp_source);
    }

    return 0;
}

static int eaudio_device_astt_distribute_pcm(unsigned char *pcm, unsigned int pcm_len)
{
    if (a2dp_source != NULL) {
        bts_a2dp_source_write_pcm(a2dp_source, pcm, pcm_len);
    }

    return 0;
}

int eaudio_device_astt_set_a2dp_source(bts_a2dp_source_t *source)
{
    a2dp_source = source;

    return 0;
}

int eaudio_device_astt_reconfig_a2dp_source(bts_a2dp_source_t *source, int sample_rate, int channel_bum, int bits)
{
    if (a2dp_source == source) {
        // TODO
    }

    return 0;
}