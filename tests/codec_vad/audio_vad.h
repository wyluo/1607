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
#ifndef __AUDIO_VAD_H__
#define __AUDIO_VAD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hwtimer_list.h"
#include "audio_recognizer.h"
#include "audio_sensor.h"

enum AUD_VAD_ID {
    AUD_VAD_ID_0,
    AUD_VAD_QTY,
};

enum AUD_VAD_CMD {
    AUD_VAD_CMD_STREAM_OPEN,
    AUD_VAD_CMD_STREAM_START,
    AUD_VAD_CMD_STREAM_STOP,
    AUD_VAD_CMD_STREAM_CLOSE,
    AUD_VAD_CMD_START_RUN,
    AUD_VAD_CMD_STOP_RUN,
    AUD_VAD_CMD_GET_STATE,
};

enum AUD_VAD_STATE {
    AUD_VAD_STATE_INACTIVE,
    AUD_VAD_STATE_ACTIVE,
    AUD_VAD_STATE_HALT,

    AUD_VAD_STATE_QTY,
};

enum AUD_VAD_STREAM_TYPE {
    VAD_STREAM_CODEC_PLAYBACK, //to codec dac
    VAD_STREAM_CODEC_CAPTURE,  //from codec adc
    VAD_STREAM_SENSOR_PLAYBACK,//to sensor serial bus
    VAD_STREAM_SENSOR_CAPTURE, //from sensor serial bus

    VAD_STREAM_TYPE_QTY,
};

enum AUD_VAD_STREAM_ID {
    VAD_STREAM_PLAYBACK,
    VAD_STREAM_CAPTURE,

    VAD_STREAM_QTY,
};

struct aud_vad_stream {
    enum AUD_VAD_STREAM_TYPE type;
    uint8_t *buf;
    uint32_t len;
    uint32_t open;
};

struct aud_vad_cmd {
    uint32_t init         : 1;
    uint32_t run          : 1;
    uint32_t halt         : 1;
    uint32_t timer_ping   : 1;
    uint32_t timer_start  : 1;
    uint32_t trigger_lock : 1;
    uint32_t trigger      : 1; //voice triggered
    uint32_t active       : 1;
    uint32_t recognize_en : 1; //start to recognize
    uint32_t recognize_cmd: 4;
    uint32_t rsvd         : 3;
    uint32_t recognize_cnt:16; //recognize counter
};

struct aud_vad_ctrl {
    enum AUD_VAD_ID id;
    enum AUD_VAD_STATE cur_state;
    enum AUD_VAD_STATE res_state;
    HWTIMER_ID timer;
    uint32_t timer_cycle;
    uint32_t last_active_time;
    void *priv;
    int32_t thres_low;
    int32_t thres_high;
    struct aud_vad_cmd cmd;
    struct aud_vad_stream stream[VAD_STREAM_QTY];
    struct aud_voice_recognizer *recognizer;
    struct aud_sensor_t *sensor;
};

struct aud_vad_device {
    void  *data;
    struct aud_vad_driver *driver;
};

struct aud_vad_driver {
    void *data;
    int (*init)(void);
    int (*cntl)(int cmd, uint32_t *arg);
    void (*run)(void);
};

struct aud_vad_device *audio_engine_get_vad(enum AUD_VAD_ID id);

#ifdef __cplusplus
}
#endif

#endif
