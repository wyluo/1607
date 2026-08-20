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
#ifndef __AUDIO_ENGINE_H__
#define __AUDIO_ENGINE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "safe_queue.h"
#include "audio_gbl.h"
#include "audio_itf.h"

#define CMD_LIST_SIZE 30

#define EXTRACT_CMD(d)                  ((d) & 0xFF)
#define EXTRACT_SEQ(d)                  (((d) >> 8) & 0xFF)
#define EXTRACT_ARG(d)                  (((d) >> 16) & 0xFF)
#define MAKE_QUEUE_DATA(c, s, a)        (((c) & 0xFF) | ((s) & 0xFF) << 8 | ((a) & 0xFF) << 16)

enum CODEC_MUTE_USER_T {
    CODEC_MUTE_USER_CMD,
    CODEC_MUTE_USER_NOISE_GATING,
    CODEC_MUTE_USER_QTY,
    CODEC_MUTE_USER_ALL = CODEC_MUTE_USER_QTY,
};

enum NOISE_GATING_CMD_T {
    NOISE_GATING_CMD_NULL,
    NOISE_GATING_CMD_MUTE,
    NOISE_GATING_CMD_UNMUTE,
};

enum AUDIO_CMD_T {
    AUDIO_CMD_START_PLAY = 0,
    AUDIO_CMD_STOP_PLAY,
    AUDIO_CMD_NOISE_GATING,
    AUDIO_CMD_SET_VOLUME,
    AUDIO_CMD_MUTE_CTRL,
    AUDIO_CMD_ANC_CTRL,
    AUDIO_CMD_VAD_START,
    AUDIO_CMD_VAD_STOP,
    AUDIO_CMD_WAKEUP_HOST,
    AUDIO_CMD_SET_RATE,
    AUDIO_CMD_RESET_CODEC,

    TEST_CMD_PERF_TEST_POWER,
    TEST_CMD_PA_ON_OFF,

    AUDIO_CMD_QTY
};

struct aud_engine_cfg {
    uint8_t *plybuf;
    uint32_t plybuf_size;
    uint8_t *capbuf;
    uint32_t capbuf_size;
};

struct aud_engine_ctrl {
    int started;
    uint32_t cmd_list[CMD_LIST_SIZE];
    uint32_t cmd_watermark;
    struct SAFE_QUEUE_T cmd_queue;
    uint32_t cmd_seq;
};

struct aud_mute_ctrl {
    uint8_t user_map;
    enum NOISE_GATING_CMD_T ng_cmd;
    uint32_t last_ng_time;
};

struct aud_key_ctrl {
    uint8_t ng   :1;
    uint8_t anc  :1;
    uint8_t rsvd :6;
};

struct aud_stream_prop {
    uint8_t play_samp_size;
    uint8_t capt_samp_size;
};

struct aud_engine_property {
    int inited;
    struct aud_engine_cfg  engine_cfg;
    struct aud_engine_ctrl engine_ctrl;
    struct aud_stream_prop stream_prop;
    struct aud_mute_ctrl   mute_ctrl;
    struct aud_key_ctrl    key_ctrl;
    void *private_vad;
    void *private_anc;
};

#define TRACE_MASK_INFO     (1<<0)
#define TRACE_MASK_DEBUG    (1<<1)
#define TRACE_MASK_ERROR    (1<<2)
#define TRACE_MASK_LEVEL3   (1<<3)
#define TRACE_MASK_LEVEL4   (1<<4)
#define TRACE_MASK_LEVEL5   (1<<5)
#define TRACE_MASK_PLY_HDLR (0<<6)
#define TRACE_MASK_CAP_HDLR (0<<7)

#define AUD_VAD_CAP_STREAM_ID AUD_STREAM_ID_0
#define AUD_VAD_PLY_STREAM_ID AUD_STREAM_ID_0
#define AUD_ENG_STREAM_ID     AUD_STREAM_ID_1

#define NOISE_GATING_THRESH_16BIT       3 // -80dB
#define NOISE_GATING_INTERVAL           MS_TO_TICKS(800)

#define I2S_CLK_DIV ((CODEC_FREQ_24P576M * 4)/(48000 * 16 * 2))

int audio_engine_app_init(struct aud_engine_cfg *cfg);
void audio_engine_app_loop(void);

#ifdef __cplusplus
}
#endif

#endif
