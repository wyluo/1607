/*****************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 *****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include "tinyrec.h"
#include "audioflinger.h"
#include "fs/fs.h"
#include "opus_api.h"
#include "heap_api.h"

#define TINYREC_TEST_ENC_NULL
// #define TINYREC_TEST_ENC_OPUS
// #define TINYREC_TEST_ENC_NULL_THEN_OPUS

static uint8_t *playback_buf;
static FILE    *playback_fd;
#ifdef TINYREC_TEST_ENC_NULL_THEN_OPUS
static int      play_cnt;
static FILE    *playback_fd1;
#endif

#ifdef TINYREC_TEST_ENC_NULL
static uint32_t record_playback_cb(uint8_t *buf, uint32_t len)
{
    fread(buf, 1, len, playback_fd);
    if (feof(playback_fd)) {
        fseek(playback_fd, sizeof(struct TINYREC_RAW_FILE_HEADER_T), SEEK_SET);
    }

    return 0;
}

void tinyrec_test(int record_s)
{
    int ret;
    char *src = "/dev/emmc0";
    char *dst = "/data/emmc0";
    char *record_file = "/data/emmc0/tinyrec_record0";

    mount(src, dst, "littlefs", 0, "autoformat");
    af_open();

    TINYREC_HANDLE_T handle = tinyrec_create();
    struct TINYREC_DEVICE_CFG_T device_cfg = {
        .dev_id = TINYREC_DEVICE_CODEC,
        .samprate = 48000,
        .bit_depth = 16,
        .channels = 2,
        .frame_ms = 20,
    };

    ret = tinyrec_device(handle, &device_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] config device fail %d", ret);
        return;
    }

    struct TINYREC_FILE_CFG_T file_cfg = {
        .fmt_id = TINYREC_FILE_FORMAT_RAW,
        .filename = record_file,
    };
    struct TINYREC_ENCODE_CFG_T encode_cfg = {
        .enc_id = TINYREC_ENCODE_NULL,
        .bitrate = 16000,
    };

    ret = tinyrec_record(handle, &file_cfg, &encode_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] record fail %d", ret);
        return;
    }
    TRACE(0, "[TINYREC TEST] start recording (%ds)", record_s);

    osDelay(record_s * 1000);

    tinyrec_stop(handle);
    tinyrec_destroy(handle);

    struct TINYREC_RAW_FILE_HEADER_T header;
    playback_fd = fopen(record_file, "rb");
    fread(&header, 1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), playback_fd);

    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits = header.bit_depth;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    stream_cfg.channel_num = header.channels;
    stream_cfg.sample_rate = header.samprate;
    stream_cfg.vol = 10;
    stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.handler = record_playback_cb;
    playback_buf = malloc(header.frame_size * 2);
    stream_cfg.data_ptr = playback_buf;
    stream_cfg.data_size = header.frame_size * 2;
    af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

    fread(playback_buf, 1, header.frame_size, playback_fd);

    TRACE(0, "[TINYREC TEST] start playback...");
    af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

    while (1) {
        osDelay(1000);
    }
}
#endif // TINYREC_TEST_ENC_NULL

#if defined(TINYREC_TEST_ENC_OPUS) || defined(TINYREC_TEST_ENC_NULL_THEN_OPUS)
static void *opus_decoder;
static char opus_heap_mem[36 * 1024];
static multi_heap_handle_t opus_heap;
static OpusApi_BasePort_t opus_api_port;

static void *opus_api_malloc(int size)
{
    void *ptr = heap_malloc(opus_heap, size);
    TRACE(0, "[%s] %p,%d", __func__, ptr, size);
    return ptr;
}

static void* opus_api_realloc(void *ptr, int new_size)
{
    void *new_ptr = heap_realloc(opus_heap, ptr, new_size);
    TRACE(0, "[%s] %p,%p,%d", __func__, ptr, new_ptr, new_size);
    return new_ptr;
}

static void opus_api_free(void *ptr)
{
    heap_free(opus_heap, ptr);
    TRACE(0, "[%s] %p", __func__, ptr);
}

static void opus_api_print(const char* fmt, ...)
{
    char buf[256];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    TRACE(0, "%s", buf);
}

static void opus_api_port_init(void)
{
    opus_heap = heap_register(opus_heap_mem, sizeof(opus_heap_mem));
    opus_api_port.malloc_cb  = opus_api_malloc;
    opus_api_port.realloc_cb = opus_api_realloc;
    opus_api_port.free_cb    = opus_api_free;
    opus_api_port.print_cb   = opus_api_print;
}
#endif

#ifdef TINYREC_TEST_ENC_OPUS
static uint32_t record_playback_cb(uint8_t *buf, uint32_t len)
{
    uint8_t opus_buf[40];
    int output_samples = 960;
    fread(opus_buf, 1, 40, playback_fd);
    opus_api_decoder_run(opus_decoder, (unsigned char*)opus_buf,
                40, (short int*)buf, &output_samples, false);
    if (feof(playback_fd)) {
        fseek(playback_fd, sizeof(struct TINYREC_RAW_FILE_HEADER_T), SEEK_SET);
    }

    return 0;
}

void tinyrec_test(int record_s)
{
    int ret;
    char *src = "/dev/emmc0";
    char *dst = "/data/emmc0";
    char *record_file = "/data/emmc0/tinyrec_record0";

    mount(src, dst, "littlefs", 0, "autoformat");
    af_open();

    TINYREC_HANDLE_T handle = tinyrec_create();
    struct TINYREC_DEVICE_CFG_T device_cfg = {
        .dev_id = TINYREC_DEVICE_CODEC,
        .samprate = 48000,
        .bit_depth = 16,
        .channels = 2,
        .frame_ms = 20,
    };

    ret = tinyrec_device(handle, &device_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] config device fail %d", ret);
        return;
    }

    struct TINYREC_FILE_CFG_T file_cfg = {
        .fmt_id = TINYREC_FILE_FORMAT_RAW,
        .filename = record_file,
    };
    struct TINYREC_ENCODE_CFG_T encode_cfg = {
        .enc_id = TINYREC_ENCODE_OPUS,
        .bitrate = 16000,
    };

    ret = tinyrec_record(handle, &file_cfg, &encode_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] record fail %d", ret);
        return;
    }
    TRACE(0, "[TINYREC TEST] start recording (%ds)", record_s);

    osDelay(record_s * 1000);

    tinyrec_stop(handle);
    tinyrec_destroy(handle);

    struct TINYREC_RAW_FILE_HEADER_T header;
    playback_fd = fopen(record_file, "rb");
    fread(&header, 1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), playback_fd);

    opus_api_port_init();
    OpusApiRet_t opus_ret = opus_api_create_decoder(&opus_decoder, &opus_api_port,
            header.samprate, header.channels, OPUS_API_DEC_CHOOSE_NORMAL);
    if (opus_ret != OPUS_API_RET_SUCCESS) {
        TRACE(0, "[TINYREC TEST] opus decorder create fail, %d", opus_ret);
    }

    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits = header.bit_depth;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    stream_cfg.channel_num = header.channels;
    stream_cfg.sample_rate = header.samprate;
    stream_cfg.vol = 10;
    stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.handler = record_playback_cb;
    playback_buf = malloc(header.frame_size * 2);
    stream_cfg.data_ptr = playback_buf;
    stream_cfg.data_size = header.frame_size * 2;
    af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

    TRACE(0, "[TINYREC TEST] start playback...");
    af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

    while (1) {
        osDelay(1000);
    }
}
#endif // TINYREC_TEST_ENC_OPUS

#ifdef TINYREC_TEST_ENC_NULL_THEN_OPUS
static uint32_t record_playback_cb(uint8_t *buf, uint32_t len)
{
    uint8_t opus_buf[40];
    int output_samples = 960;

    if (play_cnt % 2) {
        fread(opus_buf, 1, 40, playback_fd1);
        opus_api_decoder_run(opus_decoder, (unsigned char*)opus_buf,
                    40, (short int*)buf, &output_samples, false);
        if (feof(playback_fd1)) {
            fseek(playback_fd1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), SEEK_SET);
            play_cnt++;
        }
    } else {
        fread(buf, 1, len, playback_fd);
        if (feof(playback_fd)) {
            fseek(playback_fd, sizeof(struct TINYREC_RAW_FILE_HEADER_T), SEEK_SET);
            play_cnt++;
        }
    }

    return 0;
}

void tinyrec_test(int record_s)
{
    int ret;
    char *src = "/dev/emmc0";
    char *dst = "/data/emmc0";
    char *record_file = "/data/emmc0/tinyrec_record0";
    char *record_file1 = "/data/emmc0/tinyrec_record1";

    mount(src, dst, "littlefs", 0, "autoformat");
    af_open();

    TINYREC_HANDLE_T handle = tinyrec_create();
    struct TINYREC_DEVICE_CFG_T device_cfg = {
        .dev_id = TINYREC_DEVICE_CODEC,
        .samprate = 48000,
        .bit_depth = 16,
        .channels = 2,
        .frame_ms = 20,
    };

    ret = tinyrec_device(handle, &device_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] config device fail %d", ret);
        return;
    }

    struct TINYREC_FILE_CFG_T file_cfg = {
        .fmt_id = TINYREC_FILE_FORMAT_RAW,
        .filename = record_file,
    };
    struct TINYREC_ENCODE_CFG_T encode_cfg = {
        .enc_id = TINYREC_ENCODE_NULL,
        .bitrate = 16000,
    };

    ret = tinyrec_record(handle, &file_cfg, &encode_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] record fail %d", ret);
        return;
    }

    TRACE(0, "[TINYREC TEST] start recording (null) (%ds)", record_s);
    osDelay(record_s * 1000);
    tinyrec_stop(handle);

    file_cfg.fmt_id = TINYREC_FILE_FORMAT_RAW,
    file_cfg.filename = record_file1,

    encode_cfg.enc_id = TINYREC_ENCODE_OPUS,
    encode_cfg.bitrate = 16000,

    ret = tinyrec_record(handle, &file_cfg, &encode_cfg);
    if (ret != TINYREC_OK) {
        TRACE(0, "[TINYREC TEST] record fail %d", ret);
        return;
    }

    TRACE(0, "[TINYREC TEST] start recording (opus) (%ds)", record_s);
    osDelay(record_s * 1000);
    tinyrec_stop(handle);

    tinyrec_destroy(handle);

    struct TINYREC_RAW_FILE_HEADER_T header;
    playback_fd = fopen(record_file, "rb");
    fread(&header, 1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), playback_fd);

    playback_fd1 = fopen(record_file1, "rb");
    fread(&header, 1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), playback_fd1);

    opus_api_port_init();
    OpusApiRet_t opus_ret = opus_api_create_decoder(&opus_decoder, &opus_api_port,
            header.samprate, header.channels, OPUS_API_DEC_CHOOSE_NORMAL);
    if (opus_ret != OPUS_API_RET_SUCCESS) {
        TRACE(0, "[TINYREC TEST] opus decorder create fail, %d", opus_ret);
    }

    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits = header.bit_depth;
    stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    stream_cfg.channel_num = header.channels;
    stream_cfg.sample_rate = header.samprate;
    stream_cfg.vol = 10;
    stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.handler = record_playback_cb;
    playback_buf = malloc(header.frame_size * 2);
    stream_cfg.data_ptr = playback_buf;
    stream_cfg.data_size = header.frame_size * 2;
    af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);

    fread(playback_buf, 1, header.frame_size, playback_fd);
    play_cnt = 0;

    TRACE(0, "[TINYREC TEST] start playback...");
    af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);

    while (1) {
        osDelay(1000);
    }
}
#endif // TINYREC_TEST_ENC_NULL_THEN_OPUS
