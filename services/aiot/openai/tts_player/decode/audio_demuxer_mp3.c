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
#include "audio_demuxer_common.h"
#include "openai_debug.h"

#define AUDIO_INFO dprt
#ifdef AUDIO_DEMUXER_MP3_DEBUG_EN
#define AUDIO_DEMUXER_MP3_DEBUG_TRACE TRACE
#else
#define AUDIO_DEMUXER_MP3_DEUBG_TRACE(str, ...)
#endif

#define ID3_DETECT_SIZE 10

typedef minimp3_wrapper_mp3dec_t mp3_demuxer_handle_t;
typedef minimp3_wrapper_mp3d_sample_t mp3_demuxer_sample_t;
#define MP3_MAX_SAMPLES_PER_FRAME (1152 * 2)
#define MP3_SEEK_DISCARD_ITEMS  (2)

typedef struct
{
    mp3_demuxer_handle_t *mp3_demuxer_handle;
    audio_demuxer_rst_t *rst;
    void *user_arg;
    uint32_t internal_remain_len;
    uint32_t file_size;
    uint32_t bit_rate;
    uint32_t sample_rate;
    uint8_t channel_num;

    uint8_t id3v2_skip;
    uint32_t id3v2_size;
    uint32_t id3v2_offset;

    uint32_t seek_offset;

    uint8_t mp3_seek_flag;
    uint8_t discard_item_count;

    mp3_demuxer_sample_t *prepare_pcm_buf;
} audio_demuxer_mp3_t;

static audio_demuxer_handle_t *audio_demuxer_mp3_open(audio_demuxer_user_arg_t *user_arg);
static int audio_demuxer_mp3_prepare(audio_demuxer_handle_t *handle, uint8_t *buf, uint32_t len, audio_demuxer_rst_t *rst);
static int audio_demuxer_mp3_process(audio_demuxer_handle_t *handle, uint8_t *buf, uint32_t len, audio_demuxer_rst_t *rst);
static int audio_demuxer_mp3_free_frame(uint8_t *frame);
static int audio_demuxer_mp3_seek(audio_demuxer_handle_t *handle, uint32_t pos, uint8_t *input_buffer, uint32_t input_len, audio_demuxer_rst_t *rst);
static int audio_demuxer_mp3_get_seek_position(audio_demuxer_handle_t *handle, uint32_t total_time_s, uint32_t target_time_s, uint64_t *pos);
static int audio_demuxer_mp3_close(audio_demuxer_handle_t *handle);

static void audio_demuxer_mp3_ignore_tail_zero(uint8_t *data, uint32_t *data_len)
{
    if ((data == NULL) || (data_len == NULL) || (*data_len == 0)) {
        return;
    }
    uint32_t len = *data_len;
    uint8_t *ptr = data + len - 1;
    do {
        if (*ptr == 0) {
            ptr--;
            len--;
        } else {
            break;
        }
    } while (len);
    *data_len = len;
}

static int audio_demuxer_mp3_iterate_callback(void *user_data, const uint8_t *frame,
                                              int frame_size, int free_format_bytes,
                                              size_t buf_size, uint64_t offset,
                                              minimp3_wrapper_mp3dec_frame_info_t *info)
{
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)user_data;
    audio_demuxer_rst_t *rst = mp3_demuxer->rst;
    uint64_t used_input_lenth = 0;

    if (mp3_demuxer->internal_remain_len >= frame_size) {
        used_input_lenth = offset + frame_size;
    } else {
        used_input_lenth = offset;
    }

    if (frame_size == 0) {
        rst->used_input_lenth = 0;
        rst->frame_buffer = NULL;
        rst->frame_length = 0;
        return 0;
    }

    if (frame_size >= 16 * 1024) {
        AUDIO_INFO( "%s error frame_size = %d", __func__, frame_size);
        return AUDIO_DEMUXER_ERROR;
    }

    uint8_t *rst_frame = (uint8_t *)calloc(frame_size, sizeof(uint8_t));
    if (!rst_frame) {
        AUDIO_INFO( "demuxer mp3 succ, but can not alloc frame buffer. frame_size = %d", frame_size);
        return AUDIO_DEMUXER_ERROR;
    }
    memcpy(rst_frame, frame, frame_size);
    rst->frame_buffer = rst_frame;
    rst->frame_length = frame_size;
    rst->frame_bitrate_kbps = info->bitrate_kbps;
    rst->frame_channels = info->channels;
    rst->frame_sample_rate = info->hz;
    rst->used_input_lenth += used_input_lenth;
    return 1;
}

static int audio_demuxer_mp3_probe_decode_check(minimp3_wrapper_mp3dec_frame_info_t *info) {
    CHECK_RET_RETURN(!info, -1, "!info");
    CHECK_RET_RETURN(!(info->layer == 1 || info->layer == 2 || info->layer == 3), -1, "layer %d", info->layer);
    if (!(info->bitrate_kbps == 8 || info->bitrate_kbps == 16 || info->bitrate_kbps == 24 || info->bitrate_kbps == 32 ||
          info->bitrate_kbps == 40 || info->bitrate_kbps == 48 || info->bitrate_kbps == 56 || info->bitrate_kbps == 64 ||
          info->bitrate_kbps == 80 || info->bitrate_kbps == 96 || info->bitrate_kbps == 112 || info->bitrate_kbps == 128 ||
          info->bitrate_kbps == 144 || info->bitrate_kbps == 160 || info->bitrate_kbps == 176 || info->bitrate_kbps == 192 ||
          info->bitrate_kbps == 224 || info->bitrate_kbps == 256 || info->bitrate_kbps == 288 || info->bitrate_kbps == 320 ||
          info->bitrate_kbps == 352 || info->bitrate_kbps == 384 || info->bitrate_kbps == 416 || info->bitrate_kbps == 448)) {
        eprt( "bitrate_kbps %d", info->bitrate_kbps);
        return -1;
    }
    if (!(info->hz == 8000 || info->hz == 11025 || info->hz == 12000 ||
          info->hz == 16000 || info->hz == 22050 || info->hz == 24000 ||
          info->hz == 32000 || info->hz == 44100 || info->hz == 48000))  {
        eprt( "hz %d", info->hz);
        return -1;
    }
    return 0;
}

static int audio_demuxer_mp3_iterate_callback_for_prepare(void *user_data, const uint8_t *frame,
                                                          int frame_size, int free_format_bytes,
                                                          size_t buf_size, uint64_t offset,
                                                          minimp3_wrapper_mp3dec_frame_info_t *info)
{
    int sample_count = 0;
    minimp3_wrapper_mp3dec_frame_info_t frame_info;
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)user_data;
    audio_demuxer_rst_t *rst = mp3_demuxer->rst;
    rst->frame_bitrate_kbps = info->bitrate_kbps;
    rst->frame_channels = info->channels;
    rst->frame_sample_rate = info->hz;
    sample_count = minimp3_wrapper_mp3dec_decode_frame(mp3_demuxer->mp3_demuxer_handle, frame, frame_size, mp3_demuxer->prepare_pcm_buf, &frame_info);
    if (sample_count <= 0 && 0 != audio_demuxer_mp3_probe_decode_check(&frame_info))
    {
        return -1; /* return not 0, will notify upper break while and return */
    }
    return 1;
}

static audio_demuxer_handle_t *audio_demuxer_mp3_open(audio_demuxer_user_arg_t *user_arg)
{
    audio_demuxer_mp3_t *mp3_demuxer = NULL;
    mp3_demuxer_handle_t *mp3_demuxer_handle = NULL;
    audio_demuxer_user_arg_t *arg = user_arg;
    mp3_demuxer_sample_t *prepare_pcm_buf = NULL;
    do {
        mp3_demuxer = (audio_demuxer_mp3_t *)calloc(1, sizeof(audio_demuxer_mp3_t));
        CHECK_RET_BREAK(!mp3_demuxer, "!mp3_demuxer");
        mp3_demuxer_handle = (mp3_demuxer_handle_t *)calloc(1, sizeof(mp3_demuxer_handle_t));
        CHECK_RET_BREAK(!mp3_demuxer_handle, "!mp3_demuxer_handle");
        prepare_pcm_buf = (mp3_demuxer_sample_t *)calloc(MP3_MAX_SAMPLES_PER_FRAME, sizeof(mp3_demuxer_sample_t));
        CHECK_RET_BREAK(!prepare_pcm_buf, "!prepare_pcm_buf");
        mp3dec_init(mp3_demuxer_handle);
        mp3_demuxer->mp3_demuxer_handle = mp3_demuxer_handle;
        mp3_demuxer->rst = NULL;
        mp3_demuxer->user_arg = user_arg;
        mp3_demuxer->file_size = arg->file_size;
        mp3_demuxer->prepare_pcm_buf = prepare_pcm_buf;
        dprt("success");
        return (audio_demuxer_handle_t *)mp3_demuxer;
    } while(0);
    if (mp3_demuxer) { free(mp3_demuxer); mp3_demuxer = NULL; }
    if (mp3_demuxer_handle) { free(mp3_demuxer_handle); mp3_demuxer_handle = NULL; }
    if (prepare_pcm_buf) { free(prepare_pcm_buf); prepare_pcm_buf = NULL; }
    return NULL;
}

static int audio_demuxer_mp3_close(audio_demuxer_handle_t *handle)
{
    CHECK_RET_RETURN(!handle, -1, "!handle");
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)handle;
    if (mp3_demuxer->mp3_demuxer_handle) { free(mp3_demuxer->mp3_demuxer_handle); mp3_demuxer->mp3_demuxer_handle = NULL; }
    if (mp3_demuxer->prepare_pcm_buf) { free(mp3_demuxer->prepare_pcm_buf); mp3_demuxer->prepare_pcm_buf = NULL; }
    free(mp3_demuxer);
    mp3_demuxer = NULL;
    return AUDIO_DEMUXER_SUCC;
}

static size_t audio_demuxer_mp3_get_id3v2_size(const uint8_t *buf, size_t buf_size)
{
    if (buf_size >= ID3_DETECT_SIZE && !memcmp(buf, "ID3", 3) && !((buf[5] & 15) || (buf[6] & 0x80) || (buf[7] & 0x80) || (buf[8] & 0x80) || (buf[9] & 0x80)))
    {
        size_t id3v2size = (((buf[6] & 0x7f) << 21) | ((buf[7] & 0x7f) << 14) | ((buf[8] & 0x7f) << 7) | (buf[9] & 0x7f)) + 10;
        if ((buf[5] & 16))
            id3v2size += 10;
        return id3v2size;
    }
    return 0;
}

static int audio_demuxer_mp3_prepare(audio_demuxer_handle_t *handle, uint8_t *buf, uint32_t len, audio_demuxer_rst_t *rst)
{
    if ((handle == NULL) || (buf == NULL) || (len <= 0) || (rst == NULL))
    {
        AUDIO_INFO( "%s arg error", __func__);
        return AUDIO_DEMUXER_ERROR;
    }
    int ret;
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)handle;

    memset(rst, 0, sizeof(audio_demuxer_rst_t));

    if (mp3_demuxer->id3v2_skip == 0)
    {
        if (mp3_demuxer->id3v2_offset == 0)
        {
            if (len < ID3_DETECT_SIZE)
            {
                rst->used_input_lenth = 0;
                return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
            }
            else
            {
                mp3_demuxer->id3v2_size = audio_demuxer_mp3_get_id3v2_size(buf, len);
                mp3_demuxer->id3v2_offset = mp3_demuxer->id3v2_size;
            }
        }

        if (mp3_demuxer->id3v2_offset)
        {
            // AUDIO_INFO( "mp3 id3v2_offset = %d, input data len %d", mp3_demuxer->id3v2_offset, len);

            if (len >= mp3_demuxer->id3v2_offset)
            {
                rst->used_input_lenth = mp3_demuxer->id3v2_offset;
                mp3_demuxer->id3v2_skip = 1;
                len -= mp3_demuxer->id3v2_offset;
                buf += mp3_demuxer->id3v2_offset;
                mp3_demuxer->id3v2_offset = 0;
            }
            else
            {
                rst->used_input_lenth = len;
                // dprt("used_input_lenth %llu", rst->used_input_lenth);
                mp3_demuxer->id3v2_offset = mp3_demuxer->id3v2_offset - len;
                return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
            }
        }
    }
    mp3_demuxer->rst = rst;
    mp3_demuxer->internal_remain_len = len;
    ret = minimp3_wrapper_mp3dec_iterate_buf(buf, len, audio_demuxer_mp3_iterate_callback_for_prepare, mp3_demuxer);
    if (ret != 1)
    {
        if (mp3_demuxer->id3v2_skip)
        {
            return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
        }
        return AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT;
    }
    mp3_demuxer->bit_rate = rst->frame_bitrate_kbps;
    mp3_demuxer->sample_rate = rst->frame_sample_rate;
    mp3_demuxer->channel_num = rst->frame_channels;
    rst->frame_duration = (1152 * 1000 * 1000) / rst->frame_sample_rate;
    AUDIO_INFO( "%d %d %d kbps", rst->frame_sample_rate, rst->frame_channels, rst->frame_bitrate_kbps);
    AUDIO_INFO( "file_size = %d, id3v2_size = %d", mp3_demuxer->file_size, mp3_demuxer->id3v2_size);
    return AUDIO_DEMUXER_SUCC;
}

static int audio_demuxer_mp3_process(audio_demuxer_handle_t *handle, uint8_t *buf, uint32_t len, audio_demuxer_rst_t *rst)
{
    if ((handle == NULL) || (buf == NULL) || (len <= 0) || (rst == NULL))
    {
        AUDIO_INFO( "%s arg error", __func__);
        return AUDIO_DEMUXER_ERROR;
    }

    uint32_t process_len = len;
    audio_demuxer_mp3_ignore_tail_zero(buf, &process_len);
    int ret;
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)handle;
    mp3_demuxer->rst = rst;
    mp3_demuxer->internal_remain_len = process_len;
    ret = minimp3_wrapper_mp3dec_iterate_buf(buf, process_len, audio_demuxer_mp3_iterate_callback, mp3_demuxer);

    if (mp3_demuxer->mp3_seek_flag == 1 && mp3_demuxer->discard_item_count < MP3_SEEK_DISCARD_ITEMS)
    {
        memset(rst->frame_buffer, 0, rst->frame_length);
        mp3_demuxer->discard_item_count++;
    }
    else
    {
        mp3_demuxer->discard_item_count = 0;
        mp3_demuxer->mp3_seek_flag = 0;
    }

    if (ret == 0 || ret == 1)
    {
        return AUDIO_DEMUXER_SUCC;
    }
    else
    {
        return AUDIO_DEMUXER_ERROR;
    }
}

static int audio_demuxer_mp3_free_frame(uint8_t *frame) {
    CHECK_RET_RETURN(!frame, -1, "!frame");
    free(frame);
    return 0;
}

static int audio_demuxer_mp3_seek(audio_demuxer_handle_t *handle, uint32_t pos, uint8_t *buf, uint32_t len, audio_demuxer_rst_t *rst)
{
    CHECK_RET_RETURN((handle == NULL) || (buf == NULL) || (len <= 0) || (rst == NULL), -1, "arg error");
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)handle;
    uint32_t offset;

    if (mp3_demuxer->seek_offset + len >= pos) {
        offset = pos - mp3_demuxer->seek_offset;
        rst->used_input_lenth = offset;
        rst->frame_length = 0;
        mp3_demuxer->seek_offset = 0;
        return AUDIO_DEMUXER_SUCC;
    } else {
        mp3_demuxer->seek_offset += len;
        rst->used_input_lenth = len;
        rst->frame_length = 0;
        dprt( "mp3_demuxer->seek_offset = %d", mp3_demuxer->seek_offset);
        return AUDIO_DEMUXER_SEEK_NEED_MORE_DATA;
    }
}

static int audio_demuxer_mp3_get_seek_position(audio_demuxer_handle_t *handle, uint32_t total_time_s, uint32_t target_time_s, uint64_t *pos)
{
    CHECK_RET_RETURN(!handle, -1, "!handle");
    CHECK_RET_RETURN(!pos, -1, "!pos");
    audio_demuxer_mp3_t *mp3_demuxer = (audio_demuxer_mp3_t *)handle;
    uint32_t target_pos = target_time_s * mp3_demuxer->bit_rate * 1000 / 8 + mp3_demuxer->id3v2_size;
    dprt( "%s target_time_s = %d, target_pos = %d", __func__, target_time_s, target_pos);
    if (target_pos > mp3_demuxer->file_size) {
        eprt( "%s target_pos = %d large than file_size = %d", __func__, target_pos, mp3_demuxer->file_size);
        *pos = 0;
        return -1;
    }
    *pos = (uint64_t)target_pos;
    mp3_demuxer->mp3_seek_flag = 1;
    return 0;
}

audio_demuxer_op_t audio_demuxer_mp3_op2 = {
    .open = audio_demuxer_mp3_open,
    .close = audio_demuxer_mp3_close,
    .prepare = audio_demuxer_mp3_prepare,
    .process = audio_demuxer_mp3_process,
    .seek = audio_demuxer_mp3_seek,
    .get_seek_position = audio_demuxer_mp3_get_seek_position,
    .free_frame = audio_demuxer_mp3_free_frame,
};