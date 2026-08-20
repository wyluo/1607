/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "cmsis_os.h"
#include "app_utils.h"
#include "audioflinger.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "string.h"
#include "audio_dump.h"
#include "tgt_hardware.h"
#include "i2s_playback.h"

// #define AUDIO_STREAM_TEST_AUDIO_DUMP_CAPTURE
// #define AUDIO_STREAM_TEST_AUDIO_DUMP_PLAYBACK
#define CHAR_BYTES          (1)
#define SHORT_BYTES         (2)
#define INT_BYTES           (4)

#define SAMPLE_BITS         (24)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#define FRAME_LEN           (128)

#define SAMPLE_RATE      (48000)

#define CHANNEL_NUM  (2)

#define FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define CODEC_STREAM_ID     AUD_STREAM_ID_4
#define I2S_STREAM_ID       AUD_STREAM_ID_4

#ifndef I2S_DEV_ID
#define I2S_DEV_ID          (0)
#endif

static uint8_t POSSIBLY_UNUSED dac_i2s_buf[FRAME_BUF_SIZE * CHANNEL_NUM];

extern void hal_codec_capture_enable(void);
extern void hal_codec_capture_enable_delay(void);
extern void hal_i2s_enable_delay(enum HAL_I2S_ID_T id);
extern void hal_i2s_enable(enum HAL_I2S_ID_T id);

static uint32_t g_dac_mix_to_i2s_bitmap = 0;
static bool g_i2s_playback_enable = false;

static void dac_i2s_enable(void)
{
    uint32_t lock;

    TRACE(0,"[%s]DAC_MIX_IIS Start...", __func__);

    lock = int_lock();
    hal_codec_capture_enable();
    hal_sys_timer_delay_us(1000);
    hal_i2s_enable((enum HAL_I2S_ID_T)I2S_DEV_ID);
    int_unlock(lock);
}

static uint32_t POSSIBLY_UNUSED codec_capture_callback(uint8_t *buf, uint32_t len)
{
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP_CAPTURE)
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / CHANNEL_NUM;
    audio_dump_add_channel_data_from_multi_channels(0, buf, frame_len, 2, 0);
    audio_dump_run();
#endif

    return len;
}

static uint32_t POSSIBLY_UNUSED codec_playback_callback(uint8_t *buf, uint32_t len)
{
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP_PLAYBACK)
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / CHANNEL_NUM;
    audio_dump_add_channel_data_from_multi_channels(0, buf, frame_len, 2, 0);
    audio_dump_run();
#endif

    return len;
}

int dac_mix_i2s_stream(bool on)
{
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (on) {
        TRACE(1, "[%s] ON", __func__);

        af_set_priority(AF_USER_TEST, osPriorityHigh);
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = CHANNEL_NUM;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_ECMIC_CH0 | AUD_CHANNEL_MAP_ECMIC_CH1);
        stream_cfg.data_size = FRAME_BUF_SIZE * CHANNEL_NUM;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
#if (I2S_PLAYBACK_USE_ADCX == 2)
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC2;
#elif (I2S_PLAYBACK_USE_ADCX == 3)
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC3;
#endif
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = NULL;
        stream_cfg.data_ptr = dac_i2s_buf;

        TRACE(3, "[%s] Capture: sample rate: %d, data size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = CHANNEL_NUM;
        stream_cfg.data_size = FRAME_BUF_SIZE * CHANNEL_NUM;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
#if I2S_DEV_ID == 0
        stream_cfg.device = AUD_STREAM_USE_I2S0_MASTER;
#elif I2S_DEV_ID == 1
        stream_cfg.device = AUD_STREAM_USE_I2S1_MASTER;
#else
#error "Invalid I2S_DEV_ID!!!"
#endif
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = NULL;
        stream_cfg.data_ptr = dac_i2s_buf;

        TRACE(3, "[%s] Playback: sample rate: %d, data_size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(I2S_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP_CAPTURE) || defined(AUDIO_STREAM_TEST_AUDIO_DUMP_PLAYBACK)
        audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T), 1);
#endif

        hal_codec_capture_enable_delay();
        hal_i2s_enable_delay((enum HAL_I2S_ID_T)I2S_DEV_ID);

        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_start(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);

        dac_i2s_enable();
    } else {
        af_stream_stop(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP_CAPTURE) || defined(AUDIO_STREAM_TEST_AUDIO_DUMP_PLAYBACK)
        audio_dump_deinit();
#endif

        af_stream_close(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    return 0;
}

void i2s_playback_open(enum AUD_STREAM_USE_DEVICE_T device)
{
    TRACE(0,"[%s], device: %d, g_dac_mix_to_i2s_bitmap: %d",__func__, device, g_dac_mix_to_i2s_bitmap);
    if ((!g_i2s_playback_enable) || (g_dac_mix_to_i2s_bitmap & (1 << device))) {
        return;
    }
    if (device == AUD_STREAM_USE_INT_CODEC || device == AUD_STREAM_USE_INT_CODEC2 ||
                                    device == AUD_STREAM_USE_INT_CODEC3) {
        if (g_dac_mix_to_i2s_bitmap == 0) {
            dac_mix_i2s_stream(true);
        }
        g_dac_mix_to_i2s_bitmap |= (1 << device);
    }
}

void i2s_playback_close(enum AUD_STREAM_USE_DEVICE_T device)
{
    TRACE(0,"[%s], device: %d, g_dac_mix_to_i2s_bitmap: %d",__func__, device, g_dac_mix_to_i2s_bitmap);
    if (!g_i2s_playback_enable || g_dac_mix_to_i2s_bitmap == 0) {
        return;
    }
    if (device == AUD_STREAM_USE_INT_CODEC || device == AUD_STREAM_USE_INT_CODEC2 ||
                                    device == AUD_STREAM_USE_INT_CODEC3) {
        g_dac_mix_to_i2s_bitmap &= ~(1 << device);
        if (g_dac_mix_to_i2s_bitmap == 0) {
            dac_mix_i2s_stream(false);
        }
    }
}

void i2s_playback_init()
{
    g_i2s_playback_enable = true;
}