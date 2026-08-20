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

#ifndef __EAUDIO_TRACK_H__
#define __EAUDIO_TRACK_H__

#include "eaudio_defines.h"
#include "eaudio_buffer.h"
#include "eaudio_resampler.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define EAUDIO_TRACK_NAME_LEN    (32)

struct eaudio_track;

typedef enum {
    EAUDIO_TRACK_EVENT_PULL = 0,
} eaudio_track_event_t;

typedef struct {
    struct eaudio_track *track;
	void *track_data;
    union {
        struct {
            eaudio_buffer_t *buf;
        } pull;
    } p;
} eaudio_track_event_param_t;

typedef void (*eaudio_track_callback_t)(eaudio_track_event_t event, eaudio_track_event_param_t *param);

typedef struct eaudio_track_param {
    char *name;
    eaudio_buffer_t *buf;
    eaudio_format_t format;
    eaudio_action_type_t action_type;
    eaudio_device_type_t device_type;
} eaudio_track_param_t;

typedef struct eaudio_track {
    int inuse;
    void *track_data;
    eaudio_track_param_t param;
    eaudio_track_callback_t cb;
    eaudio_buffer_t resample_buf;
    eaudio_resampler_t *resampler;
} eaudio_track_t;

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_TRACK_H__ */