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

#include "cmsis.h"

#include "eaudio.h"
#include "eaudio_defines.h"
#include "eaudio_stream.h"
#include "eaudio_device.h"
#include "eaudio_heap.h"
#include "eaudio_buffer.h"

#define CASE_ENUM(e) case e: return "["#e"]"; break;

static eaudio_stream_t streams[EAUDIO_STREAM_NUM];

// get track data buffer
//static audio_buffer_t *eaudio_stream_get_linear_buffer(eaudio_buffer_t *buf)
//{
//    unsigned char *ptr = NULL;
//    eaudio_buffer_t *buf = NULL;
//    int i = 0, offset = 0, ret = 0;
//    unsigned int nowrap_len = 0, total_len = 0;
//
//    ret = eaudio_buffer_get_read_ptr(buf, &ptr, &nowrap_len, &total_len);
//
//    EAUDIO_LOGD("nowrap_len=%d, total_len=%d, buff_len=%d, ret = %d", nowrap_len, total_len, buff_len, ret);
//
//    if ((ret == 0) && (total_len >= buff_len)) {
//        offset = nowrap_len<buff_len?nowrap_len:buff_len;
//        memcpy(buff, ptr, offset);
//        eaudio_buffer_read(buf, NULL, offset, 0);
//
//        if (offset < buff_len) {
//            ret = eaudio_buffer_get_read_ptr(buf, &ptr, &nowrap_len, &total_len);
//            if ( (ret == 0) && (nowrap_len >= (buff_len-offset)) ) {
//                memcpy(buff+offset, ptr, buff_len-offset);
//                eaudio_buffer_read(buf, NULL, buff_len-offset, 0);
//            }
//            else {
//                EAUDIO_LOGD("mix_tracks:warning,second time get buffer buf=0x%p data underrun", buf);
//            }
//        }
//    }
//    else {
//        EAUDIO_LOGD("mix_tracks:warning,buf=0x%p data underrun", buf);
//    }
//
//    return NULL;
//}

// resample
static void eaudio_stream_resample_track(eaudio_stream_t *stream, eaudio_track_t *track)
{
    short out_buff_len = 0;
    unsigned char *out_buff;
    unsigned char *ptr = NULL;
    unsigned int nowrap_len = 0;
    short real_in_len = 0, real_out_len = 0;

    out_buff     = track->resample_buf.buff;
    out_buff_len = track->resample_buf.buff_len;

_try_again:
    ptr = NULL;
    nowrap_len = 0;
    eaudio_buffer_get_read_ptr(track->param.buf, &ptr, &nowrap_len, NULL);

    // EAUDIO_LOGD("resample_track:get_read_ptr,ptr=0x%p,nowrap_len=%d,out_buff_len=%d", ptr, nowrap_len, out_buff_len);

    if (nowrap_len > 0) {
        eaudio_resampler_process(track->resampler, (const short *)ptr, nowrap_len,
            (short *)out_buff, out_buff_len, &real_in_len, &real_out_len);
        eaudio_buffer_read(track->param.buf, NULL, real_in_len, 0);
        eaudio_buffer_write(&track->resample_buf, NULL, real_out_len, 0);

        // EAUDIO_LOGD("resample_track:real_in_len=%d,real_out_len=%d", real_in_len, real_out_len);

        out_buff += real_out_len;
        out_buff_len -= real_out_len;
        
        if (out_buff_len > 0) {
            goto _try_again;
        }
    }

    // track is lack of data, give some warning
    if (out_buff_len > 0) {
        EAUDIO_LOGD("resample_track:warning,track=0x%p data underrun,left %d to fill", track, out_buff_len);
        if (track->param.name != NULL) {
            EAUDIO_LOGD("resample_track:warning,track_name=%s", track->param.name);
        }
    }
}

static void eaudio_mix_buffers_16(unsigned char *buff_ptr[], int bufs_count,
    unsigned int length[], unsigned int offset[], unsigned char *buff_out, unsigned int buff_out_len)
{
    int sample = 0;
    short *sample_out = NULL;
    int i = 0, j = 0, sample_num = 0;
    short *__buff_ptr = NULL;

    // mix all buffer sample by sample
    sample_num = buff_out_len/2;
    sample_out = (short *)buff_out;

    EAUDIO_LOGD("sample_num=%d,bufs_count=%d,offset=%d,length=%d", sample_num, bufs_count, offset[0], length[0]);

    // mix all samples
    for (i = 0; i < sample_num; ++i) {
        sample = 0;
        for (j = 0; j < bufs_count; ++j) {
            if (buff_ptr[j] == NULL)
                continue;

            // get ptr
            __buff_ptr = (short *)(buff_ptr[j] + offset[j]);
            // EAUDIO_LOGD("__buff_ptr=0x%p", __buff_ptr);

            sample += *__buff_ptr;

            // move offset
            offset[j] += 2;
            if (offset[j] >= length[j]) {
                offset[j] = 0;
            }
        }
        *sample_out = __SSAT(sample, 16);
        sample_out++;
    }
}

static void eaudio_stream_mix_tracks(eaudio_stream_t *stream, eaudio_buffer_t *bufs[], int bufs_count,
    unsigned char *buff, unsigned int buff_len)
{
    int i = 0;
    unsigned int total_len = 0;

    unsigned char *buff_base_ptr[EAUDIO_STREAM_TRACK_NUM_PER_STREAM];
    unsigned int offset[EAUDIO_STREAM_TRACK_NUM_PER_STREAM];
    unsigned int length[EAUDIO_STREAM_TRACK_NUM_PER_STREAM];

    // fetch all buffer ptr
    for (i = 0; i < bufs_count; ++i) {
        buff_base_ptr[i] = NULL;
        eaudio_buffer_get_read_ptr(bufs[i], NULL, NULL, &total_len);
        eaudio_buffer_get_read_info(bufs[i], &buff_base_ptr[i], &length[i], &offset[i]);
        if (total_len < buff_len) {
            EAUDIO_LOGD("mix_tracks:warning,buf=0x%p data underrun,want=%d,have=%d", bufs[i], buff_len, total_len);
        }
    }

    eaudio_mix_buffers_16(buff_base_ptr, bufs_count, length, offset, buff, buff_len);

    // pull all buffer
    for (i = 0; i < bufs_count; ++i) {
        eaudio_buffer_read(bufs[i], NULL, buff_len, 0);
    }
}

// pull
static void eaudio_stream_pull(eaudio_stream_t *stream, unsigned char *buff, unsigned int buff_len)
{
    int i = 0, count = 0;
    eaudio_track_t *track = NULL;
    eaudio_buffer_t *bufs[EAUDIO_STREAM_TRACK_NUM_PER_STREAM];

    // resample
    for (i = 0; i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM; ++i) {
        track = stream->tracks[i];
        if (track != NULL) {
            if (track->resampler != NULL) {
                eaudio_stream_resample_track(stream, track);
                bufs[count] = &track->resample_buf;
            }
            else {
                bufs[count] = track->param.buf;
            }
            count++;
        }
    }

    EAUDIO_LOGD("eaudio_stream_pull:count=%d", count);

    // mix
    if (count > 0) {
        eaudio_stream_mix_tracks(stream, bufs, count, buff, buff_len);
    }
}

static void eaudio_device_callback(eaudio_device_event_t event, eaudio_device_event_param_t *param)
{
    eaudio_stream_t *stream = (eaudio_stream_t *)param->device_data;

    EAUDIO_LOGD("eaudio_device_callback:event=0x%x %s", event, eaudio_device_event_2_str(event));

    switch (event) {
        case EAUDIO_DEVICE_EVENT_PULL:
            eaudio_stream_pull(stream, param->p.pull.buff, param->p.pull.buff_len);
        break;
        default:
        break;
    }
}

static void eaudio_stream_set_state(eaudio_stream_t *stream, eaudio_stream_state_t state)
{
    if (stream != NULL) {
        stream->state = state;
    }
}

int eaudio_stream_init(void)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    memset(&streams, 0, sizeof(streams));
    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        stream->inuse = 0;
        stream->state = EAUDIO_STREAM_STATE_IDLE;
    }

    return 0;
}

int eaudio_stream_set_primary(eaudio_stream_t *stream, int primary)
{
    if (stream != NULL) {
        stream->primary = primary;
    }

    return 0;
}

int eaudio_stream_start_track(eaudio_track_t *track)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        if (stream->inuse && eaudio_stream_track_is_on(stream, track)) {
            eaudio_stream_start(stream);
        }
    }

    return 0;
}

int eaudio_stream_stop_track(eaudio_track_t *track)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        if (stream->inuse && eaudio_stream_track_is_on(stream, track)) {
            eaudio_stream_stop(stream);
        }
    }

    return 0;
}


eaudio_stream_t *eaudio_stream_find_by_device(eaudio_device_type_t device)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        if (stream->inuse && (stream->device->device_type == device)) {
            break;
        }
        else {
            stream = NULL;
        }
    }

    return stream;
}

eaudio_stream_t *eaudio_stream_find_primary(void)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        if (stream->inuse && stream->primary) {
            break;
        }
        else {
            stream = NULL;
        }
    }

    return stream;
}

eaudio_stream_t *eaudio_stream_alloc(eaudio_device_t *device_instance)
{
    int i = 0;
    eaudio_stream_t *stream = NULL;

    for (i = 0; i < EAUDIO_STREAM_NUM; ++i) {
        stream = &streams[i];
        if (stream->inuse == 0) {
            break;
        }
        else {
            stream = NULL;
        }
    }

    if (stream != NULL) {
        stream->inuse  = 1;
        stream->device = device_instance;
    }

    return stream;
}

void free_stream(eaudio_stream_t *stream)
{
    if (stream != NULL) {
        stream->inuse = 0;
    }
}

const char *eaudio_stream_event_2_str(eaudio_stream_event_t event)
{
    switch (event) {
        CASE_ENUM(EAUDIO_STREAM_EVENT_DETACH_PRIMARY);
    }

    return "[]";
}

int eaudio_stream_is_on(eaudio_stream_t *stream)
{
    if (stream == NULL)
        return 0;
    
    switch (stream->state) {
        case EAUDIO_STREAM_STATE_IDLE:
        case EAUDIO_STREAM_STATE_OPEN:
        case EAUDIO_STREAM_STATE_FADE_IN:
        case EAUDIO_STREAM_STATE_STARTING:
        case EAUDIO_STREAM_STATE_STARTED:
        case EAUDIO_STREAM_STATE_FADE_OUT:
        case EAUDIO_STREAM_STATE_STOPPING:
        return 1;
        case EAUDIO_STREAM_STATE_STOPPED:
        case EAUDIO_STREAM_STATE_CLOSE:
        return 0;
    }

    return 0;
}

int eaudio_stream_open(eaudio_stream_t *stream, eaudio_stream_callback_t cb, void *data)
{
    if (stream != NULL && stream->device != NULL) {
        stream->cb          = cb;
        stream->stream_data = data;
        eaudio_stream_set_state(stream, EAUDIO_STREAM_STATE_OPEN);
        return stream->device->open(stream->device, eaudio_device_callback, stream);
    }

    return -1;
}

int eaudio_stream_close(eaudio_stream_t *stream)
{
    if (stream != NULL && stream->device != NULL) {
        eaudio_stream_set_state(stream, EAUDIO_STREAM_STATE_CLOSE);
        return stream->device->close(stream->device);
    }

    return -1;
}

int eaudio_stream_register(eaudio_stream_t *stream, eaudio_track_t *track)
{
    int i = 0;
    for (i = 0; i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM; ++i) {
        if (stream->tracks[i] == NULL) {
            break;
        }
    }

    if (i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM) {
        stream->tracks[i] = track;
        if (track->resampler != NULL) {
            eaudio_resampler_free(track->resampler);
            track->resampler = NULL;
        }

        if (track->param.format.sample_rate != stream->device->format->sample_rate) {
            track->resampler = eaudio_resampler_alloc(track->param.format.channel_num, track->param.format.bits,
                track->param.format.sample_rate, stream->device->format->sample_rate);
            EAUDIO_ASSERT(track->resampler!=NULL, "eaudio_stream_register:error,alloc resampler fail,channel_num=%d, bits=%d, src_sample_rate=%d, dst_sample_rate=%d",
                track->param.format.channel_num, track->param.format.bits, track->param.format.sample_rate, stream->device->format->sample_rate);

            track->resample_buf.buff_len = stream->device->period_samples*stream->device->sample_size;
            track->resample_buf.buff     = eaudio_heap_alloc(track->resample_buf.buff_len);
            eaudio_buffer_init(&track->resample_buf);

            EAUDIO_LOGD("eaudio_stream_register:init resampler,src_sample_rate=%d,dst_sample_rate=%d,resample_buff_len=%d",
                track->param.format.sample_rate, stream->device->format->sample_rate, track->resample_buf.buff_len);
            EAUDIO_LOGD("eaudio_stream_register:resample_buff_len=%d,peroid_samples=%d,sample_size=%d",
                track->resample_buf.buff_len, stream->device->period_samples, stream->device->sample_size);
        }
    }
    return -1;
}

int eaudio_stream_unregister(eaudio_stream_t *stream, eaudio_track_t *track)
{
    int i = 0;
    for (i = 0; i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM; ++i) {
        if (stream->tracks[i] == track) {
            stream->tracks[i] = NULL;
            if (track->resampler != NULL) {
                eaudio_resampler_free(track->resampler);
                eaudio_heap_free(track->resample_buf.buff);
                track->resampler         = NULL;
                track->resample_buf.buff = NULL;
            }
        }
    }
    return 0;
}

int eaudio_stream_start(eaudio_stream_t *stream)
{
    if (stream != NULL && stream->device != NULL) {
        eaudio_stream_set_state(stream, EAUDIO_STREAM_STATE_STARTED);
        return stream->device->start(stream->device);
    }

    return -1;
}

int eaudio_stream_stop(eaudio_stream_t *stream)
{
    if (stream != NULL && stream->device != NULL) {
        eaudio_stream_set_state(stream, EAUDIO_STREAM_STATE_STOPPED);
        return stream->device->stop(stream->device);
    }

    return -1;
}

int eaudio_stream_track_is_on(eaudio_stream_t *stream, eaudio_track_t *track)
{
    int i = 0;
    for (i = 0; i < EAUDIO_STREAM_TRACK_NUM_PER_STREAM; ++i) {
        if (stream->tracks[i] == track) {
            return 1;
        }
    }
    return 0;
}

int eaudio_stream_attach_primary(eaudio_stream_t *stream)
{
    return 0;
}

int eaudio_stream_detach_primary(eaudio_stream_t *stream)
{
    eaudio_stream_event_param_t param;
    // TODO fadeout

    eaudio_stream_stop(stream);

    param.stream      = stream;
    param.stream_data = stream->stream_data;
    param.p.detach_primary.status = 0;

    stream->cb(EAUDIO_STREAM_EVENT_DETACH_PRIMARY, &param);

    return 0;
}