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

#ifndef __EAUDIO_STREAM_H__
#define __EAUDIO_STREAM_H__

#include "eaudio_defines.h"
#include "eaudio_device.h"
#include "eaudio_track.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct eaudio_stream;

typedef enum {
    EAUDIO_STREAM_EVENT_DETACH_PRIMARY = 0,
} eaudio_stream_event_t;

typedef struct {
    struct eaudio_stream *stream;
	void *stream_data;
    union {
        struct {
            int status;
        } detach_primary;
    } p;
} eaudio_stream_event_param_t;

typedef void (*eaudio_stream_callback_t)(eaudio_stream_event_t event, eaudio_stream_event_param_t *param);

typedef enum eaudio_stream_state {
    EAUDIO_STREAM_STATE_IDLE = 0,
    EAUDIO_STREAM_STATE_OPEN,
    EAUDIO_STREAM_STATE_FADE_IN,
    EAUDIO_STREAM_STATE_STARTING,
    EAUDIO_STREAM_STATE_STARTED,
    EAUDIO_STREAM_STATE_FADE_OUT,
    EAUDIO_STREAM_STATE_STOPPING,
    EAUDIO_STREAM_STATE_STOPPED,
    EAUDIO_STREAM_STATE_CLOSE,
} eaudio_stream_state_t;

typedef struct eaudio_stream {
    char inuse;
    char primary;
    void *stream_data;
    eaudio_device_t *device;
    eaudio_stream_callback_t cb;
    eaudio_stream_state_t state;
    eaudio_track_t *tracks[EAUDIO_STREAM_TRACK_NUM_PER_STREAM];
} eaudio_stream_t;

// stream API
int eaudio_stream_open(eaudio_stream_t *stream, eaudio_stream_callback_t cb, void *data);
int eaudio_stream_close(eaudio_stream_t *stream);
int eaudio_stream_start(eaudio_stream_t *stream);
int eaudio_stream_stop(eaudio_stream_t *stream);
int eaudio_stream_register(eaudio_stream_t *stream, eaudio_track_t *track);
int eaudio_stream_unregister(eaudio_stream_t *stream, eaudio_track_t *track);
int eaudio_stream_track_is_on(eaudio_stream_t *stream, eaudio_track_t *track);
int eaudio_stream_attach_primary(eaudio_stream_t *stream);
int eaudio_stream_detach_primary(eaudio_stream_t *stream);
const char *eaudio_stream_event_2_str(eaudio_stream_event_t event);
int eaudio_stream_set_primary(eaudio_stream_t *stream, int primary);
int eaudio_stream_is_on(eaudio_stream_t *stream);
void eaudio_stream_free(eaudio_stream_t *stream);
eaudio_stream_t *eaudio_stream_alloc(eaudio_device_t *device);
eaudio_stream_t *eaudio_stream_find_by_device(eaudio_device_type_t device);
eaudio_stream_t *eaudio_stream_find_primary(void);
int eaudio_stream_start_track(eaudio_track_t *track);
int eaudio_stream_stop_track(eaudio_track_t *track);
int eaudio_stream_init(void);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_STREAM_H__ */