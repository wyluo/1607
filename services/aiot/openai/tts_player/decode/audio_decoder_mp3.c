/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdlib.h>
#include <string.h>
#include "minimp3_wrapper.h"
#include "audio_decoder_common.h"
#include "openai_debug.h"

#define AUDIO_INFO dprt

#ifdef AUDIO_DECODER_MP3_DEBUG_EN
#define AUDIO_DECODER_MP3_DEBUG_TARCE TRACE
#else
#define AUDIO_DECODER_MP3_DEBUG_TARCE(str, ...)
#endif

typedef minimp3_wrapper_mp3dec_t mp3_decoder_handle_t;
typedef minimp3_wrapper_mp3d_sample_t mp3_decoder_sample_t;

#define MP3_MAX_SAMPLES_PER_FRAME (1152 * 2)

typedef struct {
    mp3_decoder_handle_t *mp3_decoder_handle;
    mp3_decoder_sample_t *pcm;
    audio_decoder_rst_t *rst;
    void *user_data;
} audio_decoder_mp3_t;

static audio_decoder_handle_t *audio_decoder_mp3_open(void *user_data) {
    audio_decoder_mp3_t *audio_decoder_mp3 = NULL;
    mp3_decoder_handle_t *mp3_decoder_handle = NULL;
    mp3_decoder_sample_t *pcm = NULL;

    do {
        audio_decoder_mp3 = (audio_decoder_mp3_t *)calloc(1, sizeof(audio_decoder_mp3_t));
        CHECK_RET_BREAK(!audio_decoder_mp3, "calloc");
        mp3_decoder_handle = (mp3_decoder_handle_t *)calloc(1, sizeof(mp3_decoder_handle_t));
        CHECK_RET_BREAK(!mp3_decoder_handle, "calloc");
        pcm = (mp3_decoder_sample_t *)calloc(MP3_MAX_SAMPLES_PER_FRAME, sizeof(mp3_decoder_sample_t));
        CHECK_RET_BREAK(!pcm, "calloc");
        minimp3_wrapper_mp3dec_init(mp3_decoder_handle);

        audio_decoder_mp3->mp3_decoder_handle = mp3_decoder_handle;
        audio_decoder_mp3->rst = NULL;
        audio_decoder_mp3->user_data = user_data;
        audio_decoder_mp3->pcm = pcm;
        return (audio_decoder_handle_t *)audio_decoder_mp3;
    } while(0);

    if (audio_decoder_mp3) { free(audio_decoder_mp3); }
    if (mp3_decoder_handle) { free(mp3_decoder_handle); }
    if (pcm) { free(pcm); }
    return NULL;
}

static int audio_decoder_mp3_close(audio_decoder_handle_t *handle) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    audio_decoder_mp3_t *audio_decoder_mp3 = (audio_decoder_mp3_t *)handle;
    if (audio_decoder_mp3->mp3_decoder_handle) { free(audio_decoder_mp3->mp3_decoder_handle); }
    if (audio_decoder_mp3->pcm) { free(audio_decoder_mp3->pcm); }
    free(audio_decoder_mp3);
    return 0;
}

static int audio_decoder_mp3_process(audio_decoder_handle_t *handle, uint8_t *input_buffer, uint32_t input_len, audio_decoder_rst_t *rst)
{
    CHECK_RET_RETURN(!handle, -1, "!handle");
    audio_decoder_mp3_t *audio_decoder_mp3 = (audio_decoder_mp3_t *)handle;
    CHECK_RET_RETURN(!audio_decoder_mp3->mp3_decoder_handle, -1, "!audio_decoder_mp3->mp3_decoder_handle");
    CHECK_RET_RETURN(!rst, -1, "!rst");

    int ret = -1;
    int sample_count;
    minimp3_wrapper_mp3dec_frame_info_t frame_info;

    sample_count = minimp3_wrapper_mp3dec_decode_frame(audio_decoder_mp3->mp3_decoder_handle, input_buffer, input_len, audio_decoder_mp3->pcm, &frame_info);
    if (sample_count > 0) {
        if (frame_info.frame_bytes) {
            AUDIO_DECODER_MP3_DEBUG_TARCE(0, "sample_count = %d, frame_bytes = %d", sample_count, frame_info.frame_bytes);
            ret = 0;
            AUDIO_DECODER_MP3_DEBUG_TARCE(0, "mp3 decoder success sample_count = %d", sample_count);
            uint32_t pcm_length = sample_count * sizeof(mp3_decoder_sample_t) * frame_info.channels;
            CHECK_RET_RETURN((pcm_length == 0) || (pcm_length >= (16 * 1024)), -1, "error %s pcm_length = %d", __func__, pcm_length);
            uint8_t *pcm_data = (uint8_t *)calloc(pcm_length, sizeof(uint8_t));
            CHECK_RET_RETURN(!pcm_data, -1, "!pcm_data");
            memcpy(pcm_data, audio_decoder_mp3->pcm, pcm_length);
            rst->packet_buffer = pcm_data;
            rst->packet_length = pcm_length;
            if (frame_info.frame_bytes != input_len) {
                AUDIO_INFO( "mp3 decoder warning. fram_bytes = %d, input_len = %d", frame_info.frame_bytes, input_len);
            }
            rst->used_input_length = input_len;
            memset(audio_decoder_mp3->pcm, 0, pcm_length);
        }
    }  else if (sample_count == 0) {
        ret = 0;
        rst->packet_length = 0;
        AUDIO_INFO( "%s need more data. frame_info.frame_bytes = %d", __func__, frame_info.frame_bytes);
    } else {
        AUDIO_INFO( "mp3 decoder error: sample_count = %d, frame_info.frame_bytes = %d", sample_count, frame_info.frame_bytes);
        ret = -1;
    }
    audio_decoder_mp3->rst = rst;
    return ret;
}

static int audio_decoder_mp3_free_packet(uint8_t *packet)
{
    if (packet) { free(packet); }
    return 0;
}

audio_decoder_op_t audio_decoder_mp3_op2 = {
    .open = audio_decoder_mp3_open,
    .close = audio_decoder_mp3_close,
    .process = audio_decoder_mp3_process,
    .free_packet = audio_decoder_mp3_free_packet,
};

// test
#if 0
#include "cmsis_os2.h"
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

unsigned int audio_decoder_mp3_test_file[] = {
#include "cjml_mp3"
};

typedef struct
{
    uint32_t input_length;
    uint32_t used_length;
} mp3_dec_test_t;

static int audio_demuxer_mp3_iterate_callback(void *user_data, const uint8_t *frame,
                                            int frame_size, int free_format_bytes,
                                            size_t buf_size, uint64_t offset,
                                            minimp3_wrapper_mp3dec_frame_info_t *info)
{
    mp3_dec_test_t *test_info = (mp3_dec_test_t *)user_data;
    static uint32_t frame_count = 0;
    if (frame_size)
    {
        frame_count++;
        TRACE(0, "%s frame_size = %d, frame %p, buf_size = %d, offset = %d, sample_rate %d, chnanals %d, bitrate %d, frame_count [ %d ]", __func__, frame_size, frame, buf_size, (uint32_t)offset, info->hz, info->channels, info->bitrate_kbps, frame_count);
        osDelay(10);
        if (frame_size > test_info->input_length)
            test_info->used_length = offset;
        else
            test_info->used_length = offset + frame_size;
    }
#if 0
    return 0;
#else
    return 1;
#endif
}

static int mp3_demuxer_test(uint8_t *buf, uint32_t size)
{
    uint32_t remain_len = size;
    uint32_t offset = 0;

    mp3_dec_test_t test_info;

    while (remain_len)
    {
        test_info.input_length = remain_len;
        if (0 == minimp3_wrapper_mp3dec_iterate_buf(buf + offset, remain_len, audio_demuxer_mp3_iterate_callback, &test_info))
        {
            TRACE(0, "demuxer finish");
            break;
        }
        offset += test_info.used_length;
        remain_len -= test_info.used_length;
        TRACE(0, "used_length = %d", test_info.used_length);
    }

    return size - remain_len;
    return 0;
}

static int read_offset = 0;
int test_read_data(uint8_t *data, int32_t size)
{
    uint8_t *test_raw_data = (uint8_t *)audio_decoder_mp3_test_file;
    uint32_t remain_size = sizeof(audio_decoder_mp3_test_file) - read_offset;
    uint32_t read_size = size > remain_size ? remain_size : size;

    memcpy(data, test_raw_data + read_offset, read_size);
    read_offset += read_size;

    if (read_offset == sizeof(audio_decoder_mp3_test_file))
    {
        read_offset = 0;
        // (*flags) |= DATA_FLAG_EOS;
        return 0;
    }

    return read_size;
}

void audio_decoder_mp3_test(void)
{
    // uint8_t *buf = (uint8_t *)audio_decoder_mp3_test_file;
    // uint32_t size = sizeof(audio_decoder_mp3_test_file);
    // minimp3_wrapper_mp3dec_iterate_buf(buf, size, audio_demuxer_mp3_iterate_callback, NULL);

    uint8_t *buf = (uint8_t *)audio_decoder_mp3_test_file;
    // uint32_t size = 2048;
    uint32_t size = sizeof(audio_decoder_mp3_test_file);
    mp3_demuxer_test(buf, size);

    // #define READ_SIZE_EVERY_TIME (2048)
    // uint8_t *buf = (uint8_t *)calloc(2048, sizeof(uint8_t));
    // while (1)
    // {
    // 	uint32_t size = test_read_data(buf, READ_SIZE_EVERY_TIME);
    // 	if(size == 0)
    // 	{
    // 		break;
    // 	}
    // 	TRACE(0, "test_read_data_size = %d", size);
    // 	uint32_t used_size = mp3_demuxer_test(buf, size);
    // 	read_offset -= (size-used_size);
    // 	TRACE(0, "used_size = %d, read_offset = %d", used_size, read_offset);
    // }
    // free(buf);
}
#endif