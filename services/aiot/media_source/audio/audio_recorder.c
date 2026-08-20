/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "recorder.h"
#include "cmsis_pthread.h"
#include "audio_recorder.h"
#include "media_log.h"

struct pcm_frame {
    int size;
    int length;
    unsigned char* data;
};

struct callback_s {
    pcm_output_func_t output_func;
    void* user_data;
};

typedef struct rec_cfg {
    int ref_count;
    int sample_rates;
    int channels;
    int recorder_time_ms;
    int frame_size;
    int recording;
    void* pcm_recorder;
    struct pcm_frame pcm;
    cpthread_t pid;
    struct callback_s callbacks[MAX_AUDIO_STREAM_NUMBER];
} rec_cfg_t;

static rec_cfg_t rec_cfg = {    .ref_count = 0,    .channels = 1,    .sample_rates = 16000,    .recorder_time_ms = 20,    .pcm_recorder = NULL,    .pid = NULL};

static void audio_recoder_ouput(unsigned char* data, int size)
{
    int i = 0;
    for( i = 0; i < MAX_AUDIO_STREAM_NUMBER; i++) {
        if(rec_cfg.callbacks[i].output_func != NULL) {
            rec_cfg.callbacks[i].output_func(data, size, rec_cfg.callbacks[i].user_data);
        }
    }
}

static void* recoder_task(void* arg)
{
    while(rec_cfg.recording == 1) {
        /* 填充PCM buffer */
        memset(rec_cfg.pcm.data, 0, rec_cfg.pcm.size);
        recorder_read(rec_cfg.pcm_recorder, rec_cfg.pcm.data, rec_cfg.pcm.size, (unsigned int*)&rec_cfg.pcm.length);
        if(rec_cfg.pcm.length != rec_cfg.frame_size) {
            DBG_LOG_W("WARN:PCM size:%d ? %d", rec_cfg.pcm.length, rec_cfg.frame_size);
        } else {
            audio_recoder_ouput(rec_cfg.pcm.data, rec_cfg.pcm.length);
        }
    }
    rec_cfg.recording = -1;
    return NULL;
}

int audio_recorder_set_config(int sample_rates)
{
    if(rec_cfg.recording == 1) {
        DBG_LOG_W("Audio Recoder running.");
        return -1;
    }
    rec_cfg.sample_rates = sample_rates;
    return 0;
}

int audio_recorder_get_config(int* sample_rates)
{
    if(sample_rates == NULL) {
        return -1;
    }

    *sample_rates = rec_cfg.sample_rates;
    return 0;
}

int audio_recorder_start()
{
    if(rec_cfg.ref_count) {
        rec_cfg.ref_count ++;
        return 0;
    }
    rec_cfg.ref_count ++;
    /*
    PCM采集长度计算公式为：采集长度（秒）= 采样深度（位）/ 8 × 声道数 × 采样率（赫兹）
    Eg: 8000 * 2 * 1 = 16000B/s
    */
    int sencond_size = rec_cfg.sample_rates * (RECORDER_SAMPLE_BITS / 8) * rec_cfg.channels;
    rec_cfg.frame_size = (sencond_size / 1000) * rec_cfg.recorder_time_ms;
    DBG_LOG_D("PCM Size:%d", rec_cfg.frame_size);
    do {
        rec_cfg.pcm.data = (unsigned char*)malloc(rec_cfg.frame_size);
        if(rec_cfg.pcm.data == NULL) {
            DBG_LOG_E("malloc pcm frame error.");
            break;
        }

        rec_cfg.pcm.size = rec_cfg.frame_size;
        rec_cfg.pcm_recorder = recorder_open(rec_cfg.sample_rates, rec_cfg.channels);
        if(rec_cfg.pcm_recorder == NULL) {
            DBG_LOG_E("PCM recoder start error.");
            break;
        }

        recorder_start(rec_cfg.pcm_recorder);
        rec_cfg.recording = 1;

        if(cpthread_create(&rec_cfg.pid, NULL, recoder_task, NULL) < 0) {
            break;
        }

        return 0;
    } while(0);

    if(rec_cfg.pcm_recorder) {
        recorder_close(rec_cfg.pcm_recorder);
        rec_cfg.pcm_recorder = NULL;
    }

    if(rec_cfg.pcm.data) {
        free(rec_cfg.pcm.data);
        rec_cfg.pcm.data = NULL;
    }
    rec_cfg.ref_count --;
    return -1;
}

void audio_recorder_stop()
{
    rec_cfg.ref_count--;
    if(rec_cfg.ref_count != 0) {
        if(rec_cfg.ref_count < 0) {
            rec_cfg.ref_count = 0;
        }
        return;
    }

    if(rec_cfg.recording == 1) {
        rec_cfg.recording = 0;
    }

    if(rec_cfg.pid) {
        cpthread_join(rec_cfg.pid, NULL);
        rec_cfg.pid = NULL;
    }

    if(rec_cfg.pcm_recorder) {
        recorder_close(rec_cfg.pcm_recorder);
        rec_cfg.pcm_recorder = NULL;
    }

    if(rec_cfg.pcm.data) {
        free(rec_cfg.pcm.data);
        rec_cfg.pcm.data = NULL;
    }
}

int audio_recorder_register_capture(pcm_output_func_t fn, void* user_data)
{
    int i = 0;
    for( i = 0; i < MAX_AUDIO_STREAM_NUMBER; i++) {
        if(rec_cfg.callbacks[i].output_func == fn
            && rec_cfg.callbacks[i].user_data == user_data) {
            return 0;
        }
    }

    for( i = 0; i < MAX_AUDIO_STREAM_NUMBER; i++) {
        if(rec_cfg.callbacks[i].output_func == NULL) {
            rec_cfg.callbacks[i].output_func = fn;
            rec_cfg.callbacks[i].user_data = user_data;
            return 0;
        }
    }
    return -1;
}

void audio_recorder_unregister_capture(pcm_output_func_t fn, void* user_data)
{
    int i = 0;
    for( i = 0; i < MAX_AUDIO_STREAM_NUMBER; i++) {
        if(rec_cfg.callbacks[i].output_func == fn
            && rec_cfg.callbacks[i].user_data == user_data) {
            rec_cfg.callbacks[i].output_func = NULL;
            rec_cfg.callbacks[i].user_data = NULL;
        }
    }
}

int audio_recorder_opened()
{
    if(rec_cfg.ref_count > 0) {
        return 1;
    }
    return 0;
}