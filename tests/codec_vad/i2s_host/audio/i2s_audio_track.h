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
#ifndef __I2S_AUDIO_TRACK_H__
#define __I2S_AUDIO_TRACK_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"
#include "i2s_host.h"

#define AS_TRACK_PLAY_STR       "play"
#define AS_TRACK_CALL_TX_STR    "call_tx"
#define AS_TRACK_CALL_RX_STR    "call_rx"
#define AS_TRACK_RECORD_STR     "record"

enum TDM_ITF_MODE {
    TDM_ITF_PLAY,
    TDM_ITF_REC,
    TDM_ITF_CALL,
};

enum AS_TRACK_ID_T {
    AS_TRACK_PLAY = 0,//host --> device
    AS_TRACK_RECORD,  //host <-- device
    AS_TRACK_CALL_TX, //host --> device
    AS_TRACK_CALL_RX, //host <-- device

    AS_TRACK_QTY,
};

typedef struct {
    uint32_t volume : 8;
    uint32_t on     : 1;
    uint32_t resved : 23;
} track_status_t;

typedef struct {
    enum AUD_SAMPRATE_T rate;      //sample rate
    enum AUD_BITS_T bits;          //sample bits
    enum AUD_CHANNEL_MAP_T ch_map; //channel map
    enum AUD_CHANNEL_NUM_T ch_num; //channel number
} track_format_t;

typedef struct {
    uint8_t *pbuf;      //the start address of sample value buffer
    uint32_t buf_len;   //the bytes number of sample value buffer
    uint32_t samp_size; //the bytes number of each sample value
    uint32_t samp_num;  //the number of total sample value
    uint32_t samp_cnt;  //the number of hardware ADC/DAC sampling times
    uint32_t frm_num;
} track_data_t;

typedef struct {
    int (*start)(void);
    int (*stop)(void);
} track_ops_t;

typedef struct {
    const char *name;
    int id;
    bool use_tdm;
    track_status_t status;
    track_data_t data;
    track_format_t i2s_fmt;
    track_format_t tdm_fmt;
    track_ops_t ops;
} aud_stream_track_t;

aud_stream_track_t *audio_stream_get_track(enum AS_TRACK_ID_T id);
void audio_stream_track_set_frame_num(enum AS_TRACK_ID_T id, uint32_t frm_num);
void audio_stream_track_enable_tdm(enum AS_TRACK_ID_T id);
void audio_stream_track_disable_tdm(enum AS_TRACK_ID_T id);
void audio_stream_track_set_format(enum AS_TRACK_ID_T id, track_format_t *fmt);
void audio_stream_track_get_format(enum AS_TRACK_ID_T id, track_format_t *fmt);

#ifdef __cplusplus
}
#endif

#endif
