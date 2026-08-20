/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifdef AUDIO_ANC_FB_MC
#include "string.h"
#include "cmsis.h"
#include "tgt_hardware.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_codec.h"
#include "audioflinger.h"
#include "anc_process.h"
#include "hw_codec_iir_process.h"
#include "hw_iir_process.h"
#include "audio_mc_stream.h"

#ifdef ANC_FB_MC_96KHZ
#define DELAY_SAMPLE_MC (29*2)     //  2:ch
#define SAMPLERATE_RATIO_THRESHOLD (4)
#else
#define DELAY_SAMPLE_MC (31*2)     //  2:ch
#define SAMPLERATE_RATIO_THRESHOLD (8)
#endif

static int32_t delay_buf[DELAY_SAMPLE_MC];
static int32_t mid_p_8_old_l = 0;
static int32_t mid_p_8_old_r = 0;

static int32_t playback_sample_ratio = 0;

static enum AUD_SAMPRATE_T playback_sample_rate;
static uint8_t playback_sample_size;
static uint8_t playback_sample_bits;
static uint8_t playback_chan_num;
static uint8_t playback_vol;

static uint8_t *playback_buf;
static uint32_t playback_buf_size;
//static uint32_t playback_pos;

static enum AUD_BITS_T sample_size_to_bits(uint32_t size)
{
    if (size == 2) {
        return AUD_BITS_16;
    } else if (size == 4) {
        return AUD_BITS_24;
    } else {
        ASSERT(false, "%s: Invalid sample size: %u", __FUNCTION__, size);
    }

    return 0;
}

static uint8_t sample_bits_to_size(uint32_t bits)
{
    if (bits == 24) {
        return 4;
    } else {
        return bits / 8;
    }
}

static enum AUD_CHANNEL_NUM_T chan_num_to_enum(uint32_t num)
{
    if (num == 2) {
        return AUD_CHANNEL_NUM_2;
    } else {
        return AUD_CHANNEL_NUM_1;
    }
}

static uint32_t audio_mc_data_playback(uint8_t *buf, uint32_t mc_len_bytes)
{
    //uint32_t begin_time;
    //uint32_t end_time;
    //begin_time = hal_sys_timer_get();
    //TRACE(1, "cancel: %d", begin_time);

    float left_gain;
    float right_gain;
    uint32_t playback_len_bytes, mc_len_bytes_run;
    int i, j,k;
    int delay_sample;

    hal_codec_get_dac_gain(&left_gain, &right_gain);

    //TRACE(1, "playback_sample_ratio:  %d", playback_sample_ratio);

    //TRACE(1, "left_gain:  %d", (int)(left_gain * (1<<12)));
    //TRACE(1, "right_gain: %d", (int)(right_gain * (1<<12)));

    playback_len_bytes = mc_len_bytes / playback_sample_ratio;

    mc_len_bytes_run = mc_len_bytes / SAMPLERATE_RATIO_THRESHOLD;

    if (playback_sample_size == 2) {
        int16_t *sour_p = (int16_t *)(playback_buf + playback_buf_size / 2);
        int16_t *mid_p = (int16_t *)(buf);
        int16_t *mid_p_8 = (int16_t *)(buf + mc_len_bytes - mc_len_bytes_run);
        int16_t *dest_p = (int16_t *)buf;
        int i, j,k;

        if (buf == (playback_buf + playback_buf_size)) {
            sour_p = (int16_t *)playback_buf;
        }

        delay_sample = DELAY_SAMPLE_MC;

        for (i = 0, j = 0; i < delay_sample; i = i + 2) {
            mid_p[j++] = delay_buf[i];
            mid_p[j++] = delay_buf[i + 1];
        }

        for (i = 0; i<playback_len_bytes / 2 - delay_sample; i = i + 2) {
            mid_p[j++] = sour_p[i];
            mid_p[j++] = sour_p[i + 1];
        }

        for (j = 0; i < playback_len_bytes / 2; i = i + 2) {
            delay_buf[j++] = sour_p[i];
            delay_buf[j++] = sour_p[i + 1];
        }

        if (playback_sample_ratio <= SAMPLERATE_RATIO_THRESHOLD) {
            for (i = 0, j = 0; i < playback_len_bytes / 2; i = i + 2 * (SAMPLERATE_RATIO_THRESHOLD / playback_sample_ratio)) {
                mid_p_8[j++] = mid_p[i];
                mid_p_8[j++] = mid_p[i + 1];
            }
        } else {
            for (i = 0, j = 0; i < playback_len_bytes / 2; i = i + 2) {
                for (k = 0; k < playback_sample_ratio / SAMPLERATE_RATIO_THRESHOLD; k++) {
                    mid_p_8[j++] = mid_p[i];
                    mid_p_8[j++] = mid_p[i + 1];
                }
            }
        }

        anc_mc_run_stereo((uint8_t *)mid_p_8, mc_len_bytes_run, left_gain, right_gain, AUD_BITS_16);

        for (i = 0, j = 0; i < (mc_len_bytes_run) / 2; i = i + 2) {
           float delta_l = (mid_p_8[i] - mid_p_8_old_l) / (float)SAMPLERATE_RATIO_THRESHOLD;
           float delta_r = (mid_p_8[i + 1] - mid_p_8_old_r) / (float)SAMPLERATE_RATIO_THRESHOLD;
            for (k = 1; k <= SAMPLERATE_RATIO_THRESHOLD; k++) {
                dest_p[j++] = mid_p_8_old_l + (int32_t)(delta_l * k);
                dest_p[j++] = mid_p_8_old_r + (int32_t)(delta_r * k);
            }
            mid_p_8_old_l = mid_p_8[i];
            mid_p_8_old_r = mid_p_8[i + 1];
        }
    } else if (playback_sample_size == 4) {
        int32_t *sour_p = (int32_t *)(playback_buf + playback_buf_size / 2);
        int32_t *mid_p = (int32_t *)(buf);
        int32_t *mid_p_8 = (int32_t *)(buf + mc_len_bytes - mc_len_bytes_run);
        int32_t *dest_p = (int32_t *)buf;

        if (buf == (playback_buf + playback_buf_size)) {
            sour_p = (int32_t *)playback_buf;
        }

        delay_sample = DELAY_SAMPLE_MC;

        for (i = 0, j = 0; i<delay_sample; i = i + 2) {
            mid_p[j++] = delay_buf[i];
            mid_p[j++] = delay_buf[i + 1];

        }

        for (i = 0; i < playback_len_bytes / 4 - delay_sample; i = i + 2) {
            mid_p[j++] = sour_p[i];
            mid_p[j++] = sour_p[i + 1];
        }

        for (j = 0; i < playback_len_bytes / 4; i = i + 2) {
            delay_buf[j++] = sour_p[i];
            delay_buf[j++] = sour_p[i + 1];
        }

        if (playback_sample_ratio <= SAMPLERATE_RATIO_THRESHOLD) {
            for (i = 0, j = 0; i < playback_len_bytes / 4; i = i + 2 * (SAMPLERATE_RATIO_THRESHOLD / playback_sample_ratio)) {
                mid_p_8[j++] = mid_p[i];
                mid_p_8[j++] = mid_p[i + 1];
            }
        } else {
            for (i = 0, j = 0; i < playback_len_bytes / 4; i = i + 2) {
                for (k = 0; k < playback_sample_ratio / SAMPLERATE_RATIO_THRESHOLD; k++) {
                    mid_p_8[j++] = mid_p[i];
                    mid_p_8[j++] = mid_p[i + 1];
                }
            }
        }

        anc_mc_run_stereo((uint8_t *)mid_p_8, mc_len_bytes_run, left_gain, right_gain, AUD_BITS_24);

        for (i = 0, j = 0; i < (mc_len_bytes_run) / 4; i = i + 2) {
           float delta_l = (mid_p_8[i] - mid_p_8_old_l) / (float)SAMPLERATE_RATIO_THRESHOLD;
           float delta_r = (mid_p_8[i + 1] - mid_p_8_old_r) / (float)SAMPLERATE_RATIO_THRESHOLD;
            for (k = 1; k <= SAMPLERATE_RATIO_THRESHOLD; k++) {
                dest_p[j++] = mid_p_8_old_l + (int32_t)(delta_l * k);
                dest_p[j++] = mid_p_8_old_r + (int32_t)(delta_r * k);
            }
            mid_p_8_old_l = mid_p_8[i];
            mid_p_8_old_r = mid_p_8[i + 1];
        }
    }

    //end_time = hal_sys_timer_get();
    //TRACE(2, "%s:run time: %d", __FUNCTION__, end_time - begin_time);

    return 0;
}

int audio_mc_stream_open(
    enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
    struct AF_STREAM_CONFIG_T *codec_stream_cfg,
    uint8_t *mc_buf, uint32_t mc_buf_size)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(1, "%s: id=%d, stream=%d, mc_buf=%x, mc_buf_size=%d",
        __func__, id, stream, (int)mc_buf, mc_buf_size);

    if (stream != AUD_STREAM_PLAYBACK) {
        return -1;
    }

    playback_sample_rate  = codec_stream_cfg->sample_rate;
    playback_sample_bits  = codec_stream_cfg->bits;
    playback_sample_size  = sample_bits_to_size(playback_sample_bits);
    playback_chan_num     = codec_stream_cfg->channel_num;
    playback_vol          = codec_stream_cfg->vol;
    playback_buf          = codec_stream_cfg->data_ptr;
    playback_buf_size     = codec_stream_cfg->data_size;

    TRACE(1, "playback_sample_rate: %d", playback_sample_rate);
    TRACE(1, "playback_sample_bits: %d", playback_sample_bits);
    TRACE(1, "playback_sample_size: %d", playback_sample_size);
    TRACE(1, "playback_chan_num   : %d", playback_chan_num);
    TRACE(1, "playback_vol        : %d", playback_vol);
    TRACE(1, "playback_buf        : %d", (int)playback_buf);
    TRACE(1, "playback_buf_size   : %d", playback_buf_size);

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = sample_size_to_bits(playback_sample_size);
    stream_cfg.sample_rate = playback_sample_rate;
    stream_cfg.channel_num = chan_num_to_enum(playback_chan_num);
    stream_cfg.device      = AUD_STREAM_USE_MC;
    stream_cfg.vol         = playback_vol;
    stream_cfg.handler     = audio_mc_data_playback;
    stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.data_ptr    = mc_buf;

    mid_p_8_old_l=0;
    mid_p_8_old_r=0;

    if (playback_sample_rate == AUD_SAMPRATE_8000) {
        playback_sample_ratio = 8 * 6;
    } else if (playback_sample_rate == AUD_SAMPRATE_16000) {
        playback_sample_ratio = 8 * 3;
    } else if ((playback_sample_rate == AUD_SAMPRATE_44100) || (playback_sample_rate == AUD_SAMPRATE_48000) || (playback_sample_rate == AUD_SAMPRATE_50781)) {
        playback_sample_ratio = 8;
    } else if ((playback_sample_rate == AUD_SAMPRATE_88200) || (playback_sample_rate == AUD_SAMPRATE_96000)) {
        playback_sample_ratio = 4;
    } else if ((playback_sample_rate == AUD_SAMPRATE_176400) || (playback_sample_rate == AUD_SAMPRATE_192000)) {
        playback_sample_ratio = 2;
    } else if (playback_sample_rate == AUD_SAMPRATE_384000) {
        playback_sample_ratio = 1;
    } else {
        playback_sample_ratio = 1;
        ASSERT(false, "Music cancel can't support playback sample rate:%d",playback_sample_rate);
    }

    anc_mc_run_init((playback_sample_rate*playback_sample_ratio)/8);

    stream_cfg.data_size = playback_buf_size * playback_sample_ratio;
    ASSERT(stream_cfg.data_size <= mc_buf_size,
        "%s: mc buf is overflow, mc_buf_size=%d, data_size=%d",
        __func__, mc_buf_size, stream_cfg.data_size);

    ret = af_stream_open(AUD_STREAM_ID_2, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);
    return 0;
}

int audio_mc_stream_start(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    int ret = 0;

    ASSERT(stream == AUD_STREAM_PLAYBACK, "%s: Invalid stream: %d", __func__, stream);

    ret = af_stream_start(id, stream);
    ASSERT(ret == 0, "%s: failed, id=%d, stream=%d, ret=%d", __func__, id, stream, ret);

    return 0;
}

int audio_mc_stream_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    int ret = 0;

    ASSERT(stream == AUD_STREAM_PLAYBACK, "%s: Invalid stream: %d", __func__, stream);

    ret = af_stream_stop(id, stream);
    ASSERT(ret == 0, "%s: failed, id=%d, stream=%d, ret=%d", __func__, id, stream, ret);
    return 0;
}

int audio_mc_stream_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    int ret = 0;

    ASSERT(stream == AUD_STREAM_PLAYBACK, "%s: Invalid stream: %d", __func__, stream);

    ret = af_stream_close(id, stream);
    ASSERT(ret == 0, "%s: failed, id=%d, stream=%d, ret=%d", __func__, id, stream, ret);

    return 0;
}

int audio_mc_stream_set_volume(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t vol)
{
    uint8_t old_vol;
    uint32_t ret;

    ASSERT(stream == AUD_STREAM_PLAYBACK, "%s: Invalid stream: %d", __func__, stream);

    ret = af_stream_get_vol(id, stream, &old_vol, true);
    if (ret != 0) {
        TRACE(1, "%s: get_vol failed: %d", __func__, ret);
        return (int)ret;
    }

    if (old_vol != vol) {
        af_stream_set_vol(id, stream, vol);
    }

    return 0;
}

int audio_mc_stream_update(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
    struct AF_STREAM_CONFIG_T *new_cfg)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T cur_cfg;

    ASSERT(stream == AUD_STREAM_PLAYBACK, "%s: Invalid stream: %d", __func__, stream);

    ret = af_stream_get_cfg(id, stream, &cur_cfg, true);
    ASSERT(ret == 0, "%s: failed, id=%d, stream=%d, ret=%d", __func__, id, stream, ret);

    // update stream parameter
    if (cur_cfg.sample_rate != new_cfg->sample_rate) {
        cur_cfg.sample_rate = new_cfg->sample_rate;
    }
    if (cur_cfg.bits != new_cfg->bits) {
        cur_cfg.bits = new_cfg->bits;
    }
    if (cur_cfg.channel_num != new_cfg->channel_num) {
        cur_cfg.channel_num = new_cfg->channel_num;
    }
    if (cur_cfg.vol != new_cfg->vol) {
        cur_cfg.vol = new_cfg->vol;
    }
    cur_cfg.data_ptr = playback_buf + playback_buf_size;
    cur_cfg.data_size = playback_buf_size * playback_sample_ratio;
    ASSERT(cur_cfg.data_ptr != NULL, "%s: null ptr, line=%d", __func__, __LINE__);
    ASSERT(cur_cfg.data_size != 0, "%s: zero data size, line=%d", __func__, __LINE__);

    // setup global varible
    playback_sample_rate = cur_cfg.sample_rate;
    playback_sample_bits = cur_cfg.bits;
    playback_chan_num    = cur_cfg.channel_num;
    playback_vol         = cur_cfg.vol;
    playback_sample_size = sample_bits_to_size(playback_sample_bits);

    if (playback_sample_rate == AUD_SAMPRATE_8000) {
        playback_sample_ratio = 8*6;
    } else if (playback_sample_rate == AUD_SAMPRATE_16000) {
        playback_sample_ratio = 8*3;
    } else if ((playback_sample_rate == AUD_SAMPRATE_44100) || (playback_sample_rate == AUD_SAMPRATE_48000) || (playback_sample_rate == AUD_SAMPRATE_50781)) {
        playback_sample_ratio = 8;
    } else if ((playback_sample_rate == AUD_SAMPRATE_88200) || (playback_sample_rate == AUD_SAMPRATE_96000)) {
        playback_sample_ratio = 4;
    } else if ((playback_sample_rate == AUD_SAMPRATE_176400) || (playback_sample_rate == AUD_SAMPRATE_192000)) {
        playback_sample_ratio = 2;
    } else if (playback_sample_rate == AUD_SAMPRATE_384000) {
        playback_sample_ratio = 1;
    } else {
        playback_sample_ratio = 1;
        ASSERT(false, "Music cancel can't support playback sample rate:%d",playback_sample_rate);
    }

    af_stream_setup(id, stream, &cur_cfg);
    anc_mc_run_setup((playback_sample_rate * playback_sample_ratio) / 8);
    return 0;
}
#endif /* AUDIO_ANC_FB_MC */
