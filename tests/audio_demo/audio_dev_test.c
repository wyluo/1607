/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author liranzhang
 * @date 2023.10.19         v1.0
 *
 ****************************************************************************/
#ifdef AUDIO_DEMO_TEST
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif
#include "stdlib.h"
#include "hal_trace.h"
#include <stdbool.h>
#include "cmsis_os2.h"
#include "string.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "hal_location.h"
#include "cqueue.h"
#include "hal_aud.h"
#include "cmsis_os.h"

#define AUDIO_STREAM_CH             AUD_STREAM_ID_1
#define AUDIO_SAMPLE_RATE           AUD_SAMPRATE_48000
#define MIDDLE_BUFFER_SIZE          (48 *4 *2 *8)
#define CAPTURE_BUFFER_SIZE         (MIDDLE_BUFFER_SIZE * 2)
#define PLAYBACK_BUFFER_SIZE        (MIDDLE_BUFFER_SIZE * 2)
#define AUDIO_OUT_QUEUE_BUFFER_SIZE (MIDDLE_BUFFER_SIZE * 4)

static uint16_t capture_auido_trace_count = 0;
static uint16_t playback_auido_trace_count = 0;
static SRAM_BSS_LOC uint8_t capture_buffer[CAPTURE_BUFFER_SIZE];
static SRAM_BSS_LOC uint8_t playback_buffer[PLAYBACK_BUFFER_SIZE];
static SRAM_BSS_LOC uint8_t audio_output_queue_buf[AUDIO_OUT_QUEUE_BUFFER_SIZE];
static CQueue audio_output_queue;
static uint8_t af_stream_on_flag = 0;
osMutexDef(app_audio_test_mutex);
static osMutexId app_audio_test_mutex_id = NULL;

static uint32_t capture_input_cb(uint8_t *buf, uint32_t len)
{
    uint32_t queue_len = 0;
    capture_auido_trace_count++;
    static uint8_t enable_log = 0;
    if (capture_auido_trace_count == 100) {
        enable_log = 1;
        capture_auido_trace_count = 0;
        TRACE(0, "0x%2x,0x%02x ,0x%02x,0x%02x 0x%2x,0x%02x ,0x%02x,0x%02x", *buf,*(buf+1), *(buf+2),*(buf+3), *(buf+4),*(buf+5),*(buf+6),*(buf+7));
    }

    osMutexWait(app_audio_test_mutex_id, osWaitForever);
    if (CQ_OK != EnCQueue(&audio_output_queue, buf, len)) {
        TRACE(0,"capture_cb en queue error.");
    }
    queue_len = LengthOfCQueue(&audio_output_queue);
    if (enable_log) {
        TRACE(0,"[capture cb] queue_len = %d", queue_len);
        enable_log = 0;
    }
    osMutexRelease(app_audio_test_mutex_id);

    return len;
}

static uint32_t playback_output_cb(uint8_t *buf, uint32_t len)
{
    uint32_t queue_len = 0;
    playback_auido_trace_count++;
    static uint8_t enable_log = 0;
    if (playback_auido_trace_count == 100) {
        enable_log = 1;
        playback_auido_trace_count = 0;
    }
    memset(buf, 0, len);

    osMutexWait(app_audio_test_mutex_id, osWaitForever);
    if (CQ_OK != PeekCQueueToBuf(&audio_output_queue, buf, len)) {
        TRACE(0,"playback peek queue error.");
    }
    queue_len = LengthOfCQueue(&audio_output_queue);

    if (CQ_OK != DeCQueue(&audio_output_queue, NULL, len)) {
        TRACE(0,"playback de queue error.");
    }
    if (enable_log) {
        TRACE(0,"[playback cb] queue_len = %d", queue_len);
        enable_log = 0;
    }
    osMutexRelease(app_audio_test_mutex_id);
    return len;
}

static void aud_dev_off(void)
{
    if (af_stream_on_flag) {
        af_stream_stop(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);
        af_stream_close(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);
        af_stream_stop(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);
        af_stream_close(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);
        af_stream_on_flag = 0;
        osMutexDelete(app_audio_test_mutex_id);
        app_audio_test_mutex_id = NULL;
    } else {
        TRACE(0, "[%s] Warning: No audio device on.", __func__);
    }
}

POSSIBLY_UNUSED static void aud_dev_set(enum AUD_STREAM_USE_DEVICE_T device_in, enum AUD_STREAM_USE_DEVICE_T device_out)
{
    uint8_t channel = 2;
    struct AF_STREAM_CONFIG_T stream_cfg;
    TRACE(0,"%s, sample_rate = %d", __func__, AUDIO_SAMPLE_RATE);

    if (af_stream_on_flag) {
        aud_dev_off();
    }

    app_audio_test_mutex_id = osMutexCreate(osMutex(app_audio_test_mutex));
    if (app_audio_test_mutex_id == NULL) {
        TRACE(0, "Warning: failed to Create app_audio_test_mutex");
    }

    InitCQueue(&audio_output_queue, AUDIO_OUT_QUEUE_BUFFER_SIZE, (CQItemType *)audio_output_queue_buf);

    // enable audio output
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    stream_cfg.bits = AUD_BITS_16;
    if (2 == channel) {
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    } else {
        TRACE(0, "[%s] ERROR: The i2s channel config error ,support 2", __func__);
    }

    stream_cfg.sample_rate = AUDIO_SAMPLE_RATE;
    stream_cfg.vol = 10;
    stream_cfg.device = device_out;
    stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.handler = playback_output_cb;
    stream_cfg.data_ptr = playback_buffer;
    stream_cfg.data_size = PLAYBACK_BUFFER_SIZE;
    af_stream_open(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK, &stream_cfg);
    af_stream_start(AUDIO_STREAM_CH, AUD_STREAM_PLAYBACK);

    // enable audio input
    memset(&stream_cfg, 0, sizeof(stream_cfg));
    stream_cfg.bits = AUD_BITS_16;

    if (2 == channel) {
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    } else {
        TRACE(0, "[%s] EROOR: The i2s channel config error ,support 2", __func__);
    }

    stream_cfg.sample_rate = AUDIO_SAMPLE_RATE;
    stream_cfg.vol = 10;
    stream_cfg.device = device_in;
    stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.handler = capture_input_cb;
    stream_cfg.data_ptr = capture_buffer;
    stream_cfg.data_size = CAPTURE_BUFFER_SIZE;
    af_stream_open(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE, &stream_cfg);
    af_stream_start(AUDIO_STREAM_CH, AUD_STREAM_CAPTURE);

    af_stream_on_flag = 1;
}

#ifdef UTILS_ESHELL_EN
static void do_audif_test(int argc, char *argv[])
{
    //I2S0  P02:WS/LRCK  P03:SCK/BCK  P00:DATA_IN  P01:DATA_OUT
    enum AUD_STREAM_USE_DEVICE_T device_in;
    enum AUD_STREAM_USE_DEVICE_T device_out;

    if (argc > 3) {
        TRACE(0, "param err");
        return;
    }

    if (!strcmp(argv[1], "OFF")) {
        aud_dev_off();
        return;
    }

    if (!strcmp(argv[1], "I2S_IN")) {
        device_in = AUD_STREAM_USE_I2S0_SLAVE;
    } else if (!strcmp(argv[1], "ADC_IN")) {
        device_in = AUD_STREAM_USE_INT_CODEC;
    } else {
        TRACE(0, "[%s] device in err! I2S_IN or ADC_IN", __func__);
        return;
    }

    if (!strcmp(argv[2], "DAC_OUT")) {
        device_out = AUD_STREAM_USE_INT_CODEC;
    } else if (!strcmp(argv[2], "I2S_OUT")) {
        device_out = AUD_STREAM_USE_I2S0_MASTER;
    } else {
        TRACE(0, "[%s] device out err! I2S_OUT or DAC_OUT", __func__);
        return;
    }

    aud_dev_set(device_in, device_out);
    TRACE(0, "[%s] SUCCESS", __func__);
    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "aduif", "audif test", do_audif_test);

#define DEMO_STREAM_ID 1
static uint8_t audio_1k_tone[1024];
#endif

// I2S test code
static const int16_t tone_1k_samp_48k[] = {
    0,
    3422,
    6785,
    10032,
    13107,
    15958,
    18536,
    20797,
    22702,
    24219,
    25321,
    25990,
    26214,
    25990,
    25321,
    24219,
    22702,
    20797,
    18536,
    15958,
    13107,
    10032,
    6785,
    3422,
    0,
    -3422,
    -6785,
    -10032,
    -13107,
    -15958,
    -18536,
    -20797,
    -22702,
    -24219,
    -25321,
    -25990,
    -26214,
    -25990,
    -25321,
    -24219,
    -22702,
    -20797,
    -18536,
    -15958,
    -13107,
    -10032,
    -6785,
    -3422,
};

static uint32_t offset_of_1k_tone = 0;
static int16_t get_one_sample_of_1k_tone(void)
{
    int16_t sample = tone_1k_samp_48k[offset_of_1k_tone];
    uint32_t total_tone_sample_count = sizeof(tone_1k_samp_48k) / sizeof(int16_t);
    offset_of_1k_tone++;
    if (offset_of_1k_tone == total_tone_sample_count) {
        offset_of_1k_tone = 0;
    }
    return sample;
}

static void fill_buf_with_1k_sample(uint8_t *buf, uint32_t len)
{
    uint32_t remain_sample = len / 2 / sizeof(int16_t);
    int16_t *op_ptr = (int16_t *)buf;
    while (remain_sample) {
        int16_t sample = get_one_sample_of_1k_tone();
        op_ptr[0] = sample;
        op_ptr[1] = sample;
        op_ptr += 2;
        remain_sample -= 1;
    }
}

POSSIBLY_UNUSED static uint32_t device_playback_handle(uint8_t *buf, uint32_t len)
{
    if (capture_auido_trace_count == 10000) {
        capture_auido_trace_count = 0;
        TRACE(0,"device playback debug handle len = %d", len);
    } else {
        capture_auido_trace_count++;
    }
    fill_buf_with_1k_sample(buf, len);
    return 0;
}

POSSIBLY_UNUSED static uint32_t device_capture_handle(uint8_t *buf, uint32_t len)
{
    if (capture_auido_trace_count == 10000) {
        capture_auido_trace_count = 0;
        TRACE(0,"device capture debug handle len = %d", len);
    } else {
        capture_auido_trace_count++;
    }
    fill_buf_with_1k_sample(buf, len);
    return 0;
}

#ifdef UTILS_ESHELL_EN
static void device_playback_1k_tone_debug(int argc, char *argv[])
{
    if (argc < 2) {
        TRACE(0,"The cmd param is error:pls dev_play_1k i2s/dac");
        return;
    }
    struct AF_STREAM_CONFIG_T cfg;
    TRACE(0, "debug_ARGV[1] = %s", argv[1]);
    memset(&cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
    if (strcmp(argv[1], "i2s") == 0) {
        TRACE(0, "i2s_debug_ARGV[1] = %s", argv[1]);
        cfg.device = AUD_STREAM_USE_I2S0_MASTER;
        cfg.io_path = AUD_IO_PATH_NULL;
    } else if (strcmp(argv[1], "dac") == 0) {
        TRACE(0, "dac_debug_ARGV[1] = %s", argv[1]);
        cfg.device = AUD_STREAM_USE_INT_CODEC;
        cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
    } else {
        TRACE(0,"The device config error");
        return;
    }

    cfg.bits = AUD_BITS_16;
    cfg.sample_rate = AUD_SAMPRATE_48000;
    cfg.channel_num = AUD_CHANNEL_NUM_2;
    cfg.data_ptr = audio_1k_tone;
    cfg.data_size = 2 * sizeof(tone_1k_samp_48k);
    cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    cfg.handler = device_playback_handle;
    cfg.vol = 10;
    af_stream_open(DEMO_STREAM_ID, AUD_STREAM_PLAYBACK, &cfg);
    af_stream_start(DEMO_STREAM_ID, AUD_STREAM_PLAYBACK);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "dev_play_1k", "device playback 1k demo", device_playback_1k_tone_debug);

static void device_capture_1k_tone_debug(int argc, char *argv[])
{
    if (argc < 2) {
        TRACE(0,"The cmd param is error:pls dev_cap_1k i2s/dac");
        return;
    }
    struct AF_STREAM_CONFIG_T cfg;
    memset(&cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
    if (strcmp(argv[1], "i2s") == 0) {
        cfg.device = AUD_STREAM_USE_I2S0_SLAVE;
        cfg.io_path = AUD_IO_PATH_NULL;
    } else if (strcmp(argv[1], "adc") == 0) {
        cfg.device = AUD_STREAM_USE_INT_CODEC;
        cfg.io_path = AUD_INPUT_PATH_LINEIN;
    } else {
        TRACE(0,"The device config error");
        return;
    }
    cfg.bits = AUD_BITS_16;
    cfg.sample_rate = AUD_SAMPRATE_48000;
    cfg.channel_num = AUD_CHANNEL_NUM_2;
    cfg.data_ptr = audio_1k_tone;
    cfg.data_size = 2 * sizeof(tone_1k_samp_48k);
    cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    cfg.handler = device_capture_handle;
    cfg.vol = 10;
    af_stream_open(DEMO_STREAM_ID, AUD_STREAM_CAPTURE, &cfg);
    af_stream_start(DEMO_STREAM_ID, AUD_STREAM_CAPTURE);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "dev_cap_1k", "device capture 1k demo", device_capture_1k_tone_debug);
#endif
#endif
