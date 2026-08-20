/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifdef HOST_AUDIO_TEST
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_sysfreq.h"
#include "audioflinger.h"
#include "i2s_audio_stream.h"

#define LOOP_I2S_TO_DAC

static i2s_aud_stream_ops_t *aud_ops = NULL;
static i2s_aud_stream_cfg_t aud_cfg;

//assume max size=48K*32bit*2ch*8ms = 3072B
#define CAP_BUFF_MAX_SIZE  (48000/1000 * 4 * 2 * 8)
#define PLAY_BUFF_MAX_SIZE (48000/1000 * 4 * 2 * 4)

POSSIBLY_UNUSED static uint32_t wpos = 0;
POSSIBLY_UNUSED static uint32_t rpos = 0;
POSSIBLY_UNUSED static uint32_t cap_buff_size = 0;
POSSIBLY_UNUSED static uint32_t play_buff_size = 0;

POSSIBLY_UNUSED static uint32_t src_chan_num;
POSSIBLY_UNUSED static uint32_t src_samp_size;

static bool i2s_aud_data_hdlr_en = false;

static uint8_t cap_buff[CAP_BUFF_MAX_SIZE];
static uint8_t play_buff[PLAY_BUFF_MAX_SIZE];

static uint32_t audio_test_codec_play_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t avail = 0;

    if (!i2s_aud_data_hdlr_en) {
        return 0;
    }
    if (wpos >= rpos) {
        avail = wpos - rpos;
    } else {
        avail = cap_buff_size - rpos + wpos;
    }
    if (avail >= len) {
        if (src_samp_size == 2) {
            int16_t *src     = (int16_t *)(cap_buff+rpos);
            int16_t *src_end = (int16_t *)(cap_buff+cap_buff_size);
            int16_t *dst     = (int16_t *)buf;
            int16_t *dst_end = (int16_t *)(buf + len);

            while (dst < dst_end) {
                if (src == src_end) {
                    src = (int16_t *)cap_buff;
                }
                *dst++ = *src++;
            }
            rpos += len;
            if (rpos >= cap_buff_size) {
                rpos -= cap_buff_size;
            }
        }
        else if (src_samp_size == 4) {
            int32_t *src     = (int32_t *)(cap_buff+rpos);
            int32_t *src_end = (int32_t *)(cap_buff+cap_buff_size);
            int32_t *dst     = (int32_t *)buf;
            int32_t *dst_end = (int32_t *)(buf + len);

            while (dst < dst_end) {
                if (src == src_end) {
                    src = (int32_t *)cap_buff;
                }
                *dst++ = *src++;
            }
            rpos += len;
            if (rpos >= cap_buff_size) {
                rpos -= cap_buff_size;
            }
        }
    } else {
        memset(buf, 0, len);
        TRACE(1, "CODEC PLAY: zero data");
    }
    return 0;
}

static uint32_t audio_test_i2s_recv_data_handler(uint8_t *buf, uint32_t len)
{
    if (!i2s_aud_data_hdlr_en) {
        return 0;
    }
    if (src_samp_size == 2) {
        int16_t *src     = (int16_t *)buf;
        int16_t *src_end = (int16_t *)(buf + len);
        int16_t *dst     = (int16_t *)(cap_buff+wpos);
        int16_t *dst_end = (int16_t *)(cap_buff+cap_buff_size);

        while (src < src_end) {
            if (dst == dst_end) {
                dst = (int16_t *)cap_buff;
            }
            *dst++ = *src++;
        }
        wpos += len;
        if (wpos >= cap_buff_size) {
            wpos -= cap_buff_size;
        }
    } else  {
        int32_t *src     = (int32_t *)buf;
        int32_t *src_end = (int32_t *)(buf + len);
        int32_t *dst     = (int32_t *)(cap_buff+wpos);
        int32_t *dst_end = (int32_t *)(cap_buff+cap_buff_size);

        while (src < src_end) {
            if (dst == dst_end) {
                dst = (int32_t *)cap_buff;
            }
            *dst++ = *src++;
        }
        wpos += len;
        if (wpos >= cap_buff_size) {
            wpos -= cap_buff_size;
        }
    }
    return 0;
}

void i2s_audio_test_play_on(bool on)
{
    int ret;

    TRACE(3, "%s:on=%d", __func__,on);

    aud_ops = i2s_audio_stream_get_ops();

    if (on) {
        struct AF_STREAM_CONFIG_T stream_cfg;

        hal_sysfreq_req(HAL_SYSFREQ_USER_APP_3, HAL_CMU_FREQ_104M);

        aud_ops->setup_stream_handler(I2S_AUD_STREAM_ID_RECORD, audio_test_i2s_recv_data_handler);
        aud_ops->get_config(I2S_AUD_STREAM_ID_RECORD, &aud_cfg);

        src_chan_num = aud_cfg.chan_num;
        if (aud_cfg.samp_bits == AUD_BITS_16) {
            src_samp_size = 2;
        } else {
            src_samp_size = 4;
        }
        cap_buff_size = CAP_BUFF_MAX_SIZE;

        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.bits        = aud_cfg.samp_bits;
        stream_cfg.channel_num = aud_cfg.chan_num;
        if (aud_cfg.chan_num == 1) {
            stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0;
        } else {
            stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
        }
        stream_cfg.sample_rate = aud_cfg.samp_rate;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = 15;
        stream_cfg.handler     = audio_test_codec_play_data_handler;
        stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.data_ptr    = play_buff;
        stream_cfg.data_size   = sizeof(play_buff);

        TRACE(3," sample_rate=%d, bits=%d", stream_cfg.sample_rate, stream_cfg.bits);
        TRACE(3, "playback_buff=%x, size=%d", (int)play_buff, sizeof(play_buff));
        TRACE(3, "capture_buff=%x, size=%d", (int)cap_buff, sizeof(cap_buff));

        ret = af_stream_open(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);
        ret = af_stream_start(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);
        i2s_aud_data_hdlr_en = true;
    } else {
        af_stream_stop(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);
        af_stream_close(AUD_STREAM_ID_1, AUD_STREAM_PLAYBACK);
        hal_sysfreq_req(HAL_SYSFREQ_USER_APP_3, HAL_CMU_FREQ_32K);
        i2s_aud_data_hdlr_en = false;
    }
}

void i2s_audio_test_init(void)
{
    TRACE(1, "%s", __func__);
}
#endif

