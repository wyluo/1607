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
#include "eaudio_track.h"
#include "eaudio_stream.h"
#include "eaudio_policy.h"
#include "eaudio_device.h"
#include "eaudio_heap.h"
#include "eaudio_resampler.h"

#define CASE_ENUM(e) case e: return "["#e"]"; break;

#define EAUDIO_TRACK_NUM    (EAUDIO_STREAM_NUM*EAUDIO_STREAM_TRACK_NUM_PER_STREAM)

static eaudio_track_t tracks[EAUDIO_TRACK_NUM];

static eaudio_device_type_t eaudio_devices = 0;
static eaudio_device_type_t primary_out_device = EAUDIO_DEVICE_OUT_AUDIO_PCM_PLAYER;

static void eaudio_stream_migrate_primary_tracks(void)
{
    int i = 0;
    eaudio_track_t *track = NULL;
    eaudio_stream_t *stream = NULL;
    eaudio_stream_t *primary_stream = NULL;
    eaudio_device_type_t primary_device = 0, old_primary_device = 0;

    // select primary stream
    primary_device = eaudio_policy_select_primary_output(eaudio_devices);
    primary_stream = eaudio_stream_find_primary();

    // migrate tracks
    if (primary_stream != NULL) {
        if (primary_device != primary_out_device) {
            stream = eaudio_stream_find_by_device(primary_device);
            EAUDIO_LOGD("eaudio_stream_migrate_primay:move all tracks to new primary stream=0x%p!", stream);
            for (i = 0;i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM; ++i) {
                track = primary_stream->tracks[i];
                if (track != NULL) {
                    EAUDIO_LOGD("track=0x%p,device_type=0x%x", track, track->param.device_type);
                }
                if ((track != NULL)
                    && (track->param.device_type == EAUDIO_DEVICE_OUT_PRIMARY)) {
                    eaudio_stream_unregister(primary_stream, track);
                    eaudio_stream_register(stream, track);
                }
            }
            EAUDIO_LOGD("eaudio_stream_migrate_primay:migrate done, device change from=0x%x to=0x%x",
                primary_out_device, primary_device);
            old_primary_device      = primary_out_device;
            primary_out_device      = primary_device;
            eaudio_stream_set_primary(primary_stream, 0);
            eaudio_stream_set_primary(stream, 1);

            if (eaudio_policy_auto_start_after_change_primary(old_primary_device, primary_device)) {
                eaudio_stream_start(stream);
            }
        }
        else {
            EAUDIO_LOGD("eaudio_stream_migrate_primay:device same, do nothing!");
        }
    }
}

static void eaudio_stream_callback(eaudio_stream_event_t event, eaudio_stream_event_param_t *param)
{
    eaudio_stream_t *stream = param->stream;
    (void)stream;

    EAUDIO_LOGD("eaudio_stream_callback:event=0x%x %s", event, eaudio_stream_event_2_str(event));

    switch (event) {
        case EAUDIO_STREAM_EVENT_DETACH_PRIMARY:
            eaudio_stream_migrate_primary_tracks();
        break;
        default:
        break;
    }
}

const char *eaudio_track_event_2_str(eaudio_track_event_t event)
{
    switch (event) {
        CASE_ENUM(EAUDIO_TRACK_EVENT_PULL);
    }

    return "[]";
}

int eaudio_track_write(eaudio_track_t *track, unsigned char *buff, unsigned int buff_len)
{
    return eaudio_buffer_write(track->param.buf, buff, buff_len, 0);
}

eaudio_track_t *eaudio_track_alloc(eaudio_track_param_t *param, eaudio_track_callback_t cb, void *data)
{
    int i = 0;
    eaudio_track_t *track = NULL;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_TRACK_NUM; ++i) {
        track = &tracks[i];
        if (track->inuse == 0) {
            track->inuse = 1;
            memcpy(&track->param, param, sizeof(eaudio_track_param_t));
            eaudio_buffer_init(param->buf);
            track->cb         = cb;
            track->track_data = data;
            break;
        }
        else {
            track = NULL;
        }
    }

    if (track != NULL) {
        // TODO for track wants to output on multiple device, create mirror buffer on streams

        if (param->device_type & EAUDIO_DEVICE_OUT_PRIMARY)
            stream = eaudio_stream_find_primary();
        else
            stream = eaudio_stream_find_by_device(param->device_type);

        if (stream != NULL) {
            eaudio_stream_register(stream, track);
        }
    }

    return track;
}

int eaudio_track_free(eaudio_track_t *track)
{
    if (track != NULL) {
        track->inuse = 0;
    }

    return 0;
}

int eaudio_track_stop(eaudio_track_t *track)
{
    return eaudio_stream_stop_track(track);
}

int eaudio_track_start(eaudio_track_t *track)
{
    return eaudio_stream_start_track(track);
}

int eaudio_init(void)
{
    int i = 0;
    eaudio_track_t *track = NULL;

    // tracks
    memset(&tracks, 0, sizeof(tracks));
    for (i = 0; i < EAUDIO_TRACK_NUM; ++i) {
        track = &tracks[i];
        track->inuse = 0;
    }

    eaudio_heap_init();
    eaudio_stream_init();
    eaudio_device_init();
    eaudio_resampler_init();

    return 0;
}

int eaudio_open(void)
{
    // plug in primary device default
    eaudio_device_update(primary_out_device, EAUDIO_DEVICE_PLUG_IN);

    return 0;
}

int eaudio_device_update(eaudio_device_type_t device, int plug_in)
{
    eaudio_stream_t *stream = NULL;
    eaudio_stream_t *primary_stream = NULL;
    eaudio_device_type_t primary_device = 0;
    eaudio_device_t *device_instance = NULL;

    // mark state
    if (plug_in == EAUDIO_DEVICE_PLUG_IN)
        eaudio_devices |= device;
    else
        eaudio_devices &= ~device;

    stream = eaudio_stream_find_by_device(device);

    if (stream != NULL) {
        if ( eaudio_stream_is_on(stream) && (plug_in == EAUDIO_DEVICE_PLUG_IN) ) {
            EAUDIO_LOGD("eaudio_update_device: warning,device=0x%x plug in, but stream already on!", device);
            return -1;
        }
        else if ( !eaudio_stream_is_on(stream) && (plug_in == EAUDIO_DEVICE_PLUG_OUT) ) {
            EAUDIO_LOGD("eaudio_update_device: warning,device=0x%x plug out, but stream already off!", device);
            return -2;
        }
    }

    // update stream
    if (plug_in == EAUDIO_DEVICE_PLUG_IN) {
        device_instance = eaudio_device_get(device);
        stream = eaudio_stream_find_by_device(device);
        if (stream == NULL) {
            stream = eaudio_stream_alloc(device_instance);
        }
        if (stream != NULL) {
            eaudio_stream_open(stream, eaudio_stream_callback, NULL);
        }
        else {
            EAUDIO_LOGD("eaudio_update_device:error,device=0x%x,alloc stream fail!", device);
        }
    }

    // select primary stream
    primary_device = eaudio_policy_select_primary_output(eaudio_devices);
    primary_stream = eaudio_stream_find_primary();

    // migrate tracks
    if (primary_stream == NULL) {
        primary_stream = stream;

        eaudio_stream_set_primary(stream, 1);
        primary_out_device = primary_device;
        eaudio_stream_attach_primary(stream);
    }
    else {
        // detach old primary stream, detach is async process, rest action will perform in detach callback
        // EAUDIO_STREAM_EVENT_DETACH_PRIMARY
        if (primary_device != primary_out_device) {
            eaudio_stream_detach_primary(primary_stream);
        }
    }

    return 0;
}