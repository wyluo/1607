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
#include "hal_trace.h"
#include "i2s_audio_frm_defs.h"
#include "i2s_audio_track.h"
#include "i2s_audio_stream.h"

extern uint8_t as_i2s_send_buf[];
extern uint32_t as_i2s_send_len;
extern uint32_t as_i2s_send_samp_size;
extern enum AUD_SAMPRATE_T as_i2s_send_samp_rate;
extern enum AUD_BITS_T as_i2s_send_samp_bits;
extern enum AUD_CHANNEL_NUM_T as_i2s_send_chan_num;

extern uint8_t as_i2s_recv_buf[];
extern uint32_t as_i2s_recv_len;
extern uint32_t as_i2s_recv_samp_size;
extern enum AUD_SAMPRATE_T as_i2s_recv_samp_rate;
extern enum AUD_BITS_T as_i2s_recv_samp_bits;
extern enum AUD_CHANNEL_NUM_T as_i2s_recv_chan_num;

void as_i2s_cfg_dump(void);

static uint32_t calc_len_by_cfg(int samp_rate, int samp_size, int chan_num, int frm_num)
{
    uint32_t len;

    if (samp_rate == 44100) {
        len = (samp_rate/100*samp_size*chan_num*frm_num + 9) / 10;
    } else {
        len = samp_rate/1000 * samp_size * chan_num * frm_num;
    }
    return len;
}

static int bits_to_size(enum AUD_BITS_T bits)
{
    if (bits == AUD_BITS_8) {
        return 1;
    } else if (bits == AUD_BITS_16) {
        return 2;
    } else {
        return 4;
    }
}

static int audio_track_start_play(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_PLAY);

    TRACE(1,"%s", __func__);

    if (trk->status.on) {
        return 0;
    }

    if (trk->use_tdm) {
        as_i2s_send_samp_rate = trk->tdm_fmt.rate;
        as_i2s_send_samp_bits = trk->tdm_fmt.bits;
        as_i2s_send_samp_size = bits_to_size(as_i2s_send_samp_bits);
        as_i2s_send_chan_num  = trk->tdm_fmt.ch_num;
    } else {
        as_i2s_send_samp_rate = trk->i2s_fmt.rate;
        as_i2s_send_samp_bits = trk->i2s_fmt.bits;
        as_i2s_send_samp_size = bits_to_size(as_i2s_send_samp_bits);
        as_i2s_send_chan_num  = trk->i2s_fmt.ch_num;
    }

    as_i2s_send_len = calc_len_by_cfg(as_i2s_send_samp_rate, as_i2s_send_samp_size,
                                       as_i2s_send_chan_num, trk->data.frm_num);
    trk->data.pbuf      = as_i2s_send_buf;
    trk->data.buf_len   = as_i2s_send_len;
    trk->data.samp_size = as_i2s_send_samp_size;

    as_i2s_cfg_dump();

    if (trk->use_tdm) {
        r = audio_stream_start_tdm_send(as_i2s_send_buf, as_i2s_send_len);
    } else {
        r = audio_stream_start_i2s_send(as_i2s_send_buf, as_i2s_send_len);
    }
    if (r) {
        TRACE(1,"%s: error %d", __func__, r);
    }
    trk->status.on = 1;
    return r;
}

static int audio_track_stop_play(void)
{
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_PLAY);
    int r = 0;

    TRACE(1,"%s", __func__);

    if (trk->status.on) {
        if (trk->use_tdm) {
            r = audio_stream_stop_tdm_send();
        } else {
            r = audio_stream_stop_i2s_send();
        }
        trk->status.on = 0;
    }
    return r;
}

static int audio_track_start_record(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_RECORD);

    TRACE(1,"%s", __func__);

    if (trk->status.on) {
        return 0;
    }
    if (trk->use_tdm) {
        as_i2s_recv_samp_rate = trk->tdm_fmt.rate;
        as_i2s_recv_samp_bits = trk->tdm_fmt.bits;
        as_i2s_recv_chan_num  = trk->tdm_fmt.ch_num;
    } else {
        as_i2s_recv_samp_rate = trk->i2s_fmt.rate;
        as_i2s_recv_samp_bits = trk->i2s_fmt.bits;
        as_i2s_recv_chan_num  = trk->i2s_fmt.ch_num;
    }
    as_i2s_recv_samp_size = bits_to_size(as_i2s_recv_samp_bits);
    as_i2s_recv_len = calc_len_by_cfg(as_i2s_recv_samp_rate, as_i2s_recv_samp_size,
                                as_i2s_recv_chan_num, trk->data.frm_num);
    trk->data.pbuf = as_i2s_recv_buf;
    trk->data.buf_len = as_i2s_recv_len;
    trk->data.samp_size = as_i2s_recv_samp_size;

    as_i2s_cfg_dump();

    if (trk->use_tdm) {
        r = audio_stream_start_tdm_recv(as_i2s_recv_buf, as_i2s_recv_len);
    } else {
        r = audio_stream_start_i2s_recv(as_i2s_recv_buf, as_i2s_recv_len);
    }
    if (r) {
        TRACE(1,"%s: error %d", __func__, r);
    }
    trk->status.on = 1;
    return r;
}

static int audio_track_stop_record(void)
{
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_RECORD);
    int r = 0;

    TRACE(1,"%s", __func__);
    if (trk->status.on) {
        if (trk->use_tdm) {
            r = audio_stream_stop_tdm_recv();
        } else {
            r = audio_stream_stop_i2s_recv();
        }
        trk->status.on = 0;
    }
    return r;
}

static int audio_track_start_call_rx(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_CALL_RX);

    TRACE(1,"%s", __func__);

    if (trk->status.on) {
        return 0;
    }
    if (trk->use_tdm) {
        as_i2s_recv_samp_rate = trk->tdm_fmt.rate;
        as_i2s_recv_samp_bits = trk->tdm_fmt.bits;
        as_i2s_recv_chan_num  = trk->tdm_fmt.ch_num;
    } else {
        as_i2s_recv_samp_rate = trk->i2s_fmt.rate;
        as_i2s_recv_samp_bits = trk->i2s_fmt.bits;
        as_i2s_recv_chan_num  = trk->i2s_fmt.ch_num;
    }
    as_i2s_recv_samp_size = bits_to_size(as_i2s_recv_samp_bits);
    as_i2s_recv_len = calc_len_by_cfg(as_i2s_recv_samp_rate, as_i2s_recv_samp_size,
                                as_i2s_recv_chan_num, trk->data.frm_num);
    trk->data.pbuf = as_i2s_recv_buf;
    trk->data.buf_len = as_i2s_recv_len;
    trk->data.samp_size = as_i2s_recv_samp_size;

    as_i2s_cfg_dump();

    if (trk->use_tdm) {
        r = audio_stream_start_tdm_recv(as_i2s_recv_buf, as_i2s_recv_len);
    } else {
        r = audio_stream_start_i2s_recv(as_i2s_recv_buf, as_i2s_recv_len);
    }
    if (r) {
        TRACE(1,"%s: recv error %d", __func__, r);
    }
    trk->status.on = 1;
    return r;
}

static int audio_track_stop_call_rx(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_CALL_RX);

    TRACE(1,"%s", __func__);
    if (trk->status.on) {
        if (trk->use_tdm) {
            r = audio_stream_stop_tdm_recv();
        } else {
            r = audio_stream_stop_i2s_recv();
        }
        trk->status.on = 0;
    }
    return r;
}

static int audio_track_start_call_tx(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_CALL_TX);

    TRACE(1,"%s", __func__);

    if (trk->status.on) {
        return 0;
    }
    if (trk->use_tdm) {
        as_i2s_send_samp_rate = trk->tdm_fmt.rate;
        as_i2s_send_samp_bits = trk->tdm_fmt.bits;
        as_i2s_send_chan_num  = trk->tdm_fmt.ch_num;
    } else {
        as_i2s_send_samp_rate = trk->i2s_fmt.rate;
        as_i2s_send_samp_bits = trk->i2s_fmt.bits;
        as_i2s_send_chan_num  = trk->i2s_fmt.ch_num;
    }
    as_i2s_send_samp_size = bits_to_size(as_i2s_send_samp_bits);
    as_i2s_send_len = calc_len_by_cfg(as_i2s_send_samp_rate, as_i2s_send_samp_size,
                                as_i2s_send_chan_num, trk->data.frm_num);
    trk->data.pbuf = as_i2s_send_buf;
    trk->data.buf_len = as_i2s_send_len;
    trk->data.samp_size = as_i2s_send_samp_size;

    as_i2s_cfg_dump();

    if (trk->use_tdm) {
        r = audio_stream_start_tdm_send(as_i2s_send_buf, as_i2s_send_len);
    } else {
        r = audio_stream_start_i2s_send(as_i2s_send_buf, as_i2s_send_len);
    }
    if (r) {
        TRACE(1,"%s: send error %d", __func__, r);
    }
    trk->status.on = 1;
    return r;
}

static int audio_track_stop_call_tx(void)
{
    int r = 0;
    aud_stream_track_t *trk = audio_stream_get_track(AS_TRACK_CALL_TX);

    TRACE(1,"%s", __func__);
    if (trk->status.on) {
        if (trk->use_tdm) {
            r = audio_stream_stop_tdm_send();
        } else {
            r = audio_stream_stop_i2s_send();
        }
        trk->status.on = 0;
    }
    return r;
}

#define AS_TRACK_INIT_STATUS() \
    { \
        .volume = 0, \
        .on = 0, \
    }

#define AS_TRACK_INIT_DATA(_frm_num) \
    { \
        .pbuf = NULL, \
        .buf_len = 0, \
        .samp_size = 0, \
        .samp_num = 0, \
        .samp_cnt = 0, \
        .frm_num = _frm_num, \
    }

#define AS_TRACK_INIT_I2S_FMT(f) \
    { \
        .rate   = CONFIG_I2S_##f##_SR, \
        .bits   = CONFIG_I2S_##f##_DATA_BIT, \
        .ch_num = CONFIG_I2S_##f##_CHAN_NUM, \
        .ch_map = CONFIG_I2S_##f##_CHAN_MAP, \
    }

#define AS_TRACK_INIT_TDM_FMT(f) \
    { \
        .rate   = CONFIG_TDM_SR, \
        .bits   = CONFIG_TDM_DATA_BIT, \
        .ch_num = CONFIG_TDM_CHAN_NUM, \
        .ch_map = CONFIG_TDM_CHAN_MAP, \
    }

#define AS_TRACK_INIT_OPS(f) \
    { \
        .start = audio_track_start_##f, \
        .stop  = audio_track_stop_##f , \
    }

static aud_stream_track_t as_track_list[] = {
    {
        .name    = AS_TRACK_PLAY_STR,
        .id      = AS_TRACK_PLAY,
        .use_tdm = USE_TDM,
        .status  = AS_TRACK_INIT_STATUS(),
        .data    = AS_TRACK_INIT_DATA(8),
        .i2s_fmt = AS_TRACK_INIT_I2S_FMT(PLAY),
        .tdm_fmt = AS_TRACK_INIT_TDM_FMT(PLAY),
        .ops     = AS_TRACK_INIT_OPS(play),
    },
    {
        .name    = AS_TRACK_RECORD_STR,
        .id      = AS_TRACK_RECORD,
        .use_tdm = USE_TDM,
        .status  = AS_TRACK_INIT_STATUS(),
        .data    = AS_TRACK_INIT_DATA(8),
        .i2s_fmt = AS_TRACK_INIT_I2S_FMT(RECORD),
        .tdm_fmt = AS_TRACK_INIT_TDM_FMT(RECORD),
        .ops     = AS_TRACK_INIT_OPS(record),
    },
    {
        .name    = AS_TRACK_CALL_TX_STR,
        .id      = AS_TRACK_CALL_TX,
        .use_tdm = USE_TDM,
        .status  = AS_TRACK_INIT_STATUS(),
        .data    = AS_TRACK_INIT_DATA(8),
        .i2s_fmt = AS_TRACK_INIT_I2S_FMT(CALL),
        .tdm_fmt = AS_TRACK_INIT_TDM_FMT(CALL),
        .ops     = AS_TRACK_INIT_OPS(call_tx),
    },
    {
        .name    = AS_TRACK_CALL_RX_STR,
        .id      = AS_TRACK_CALL_RX,
        .use_tdm = USE_TDM,
        .status  = AS_TRACK_INIT_STATUS(),
        .data    = AS_TRACK_INIT_DATA(8),
        .i2s_fmt = AS_TRACK_INIT_I2S_FMT(CALL),
        .tdm_fmt = AS_TRACK_INIT_TDM_FMT(CALL),
        .ops     = AS_TRACK_INIT_OPS(call_rx),
    },
};

void audio_stream_track_set_frame_num(enum AS_TRACK_ID_T id, uint32_t frm_num)
{
    aud_stream_track_t *trk = audio_stream_get_track(id);
    trk->data.frm_num = frm_num;
    TRACE(1, "track %s: frm_num=%d", trk->name, frm_num);
}

void audio_stream_track_enable_tdm(enum AS_TRACK_ID_T id)
{
    aud_stream_track_t *trk = audio_stream_get_track(id);
    trk->use_tdm = true;
    TRACE(1, "track %s: USE TDM", trk->name);
}

void audio_stream_track_disable_tdm(enum AS_TRACK_ID_T id)
{
    aud_stream_track_t *trk = audio_stream_get_track(id);
    trk->use_tdm = false;
    TRACE(1, "track %s: USE I2S", trk->name);
}

void audio_stream_track_set_format(enum AS_TRACK_ID_T id, track_format_t *fmt)
{
    aud_stream_track_t *trk = audio_stream_get_track(id);
    if (trk->use_tdm) {
        trk->tdm_fmt = *fmt;
        TRACE(1, "track %s: set TDM FMT", trk->name);
    } else {
        trk->i2s_fmt = *fmt;
        TRACE(1, "track %s: set I2S FMT", trk->name);
    }
}

void audio_stream_track_get_format(enum AS_TRACK_ID_T id, track_format_t *fmt)
{
    aud_stream_track_t *trk = audio_stream_get_track(id);
    if (trk->use_tdm) {
        *fmt = trk->tdm_fmt;
        TRACE(1, "track %s: get TDM FMT", trk->name);
    } else {
        *fmt = trk->i2s_fmt;
        TRACE(1, "track %s: get I2S FMT", trk->name);
    }
}

aud_stream_track_t *audio_stream_get_track(enum AS_TRACK_ID_T id)
{
    uint32_t i;
    aud_stream_track_t *list = as_track_list;

    for (i = 0;i < ARRAY_SIZE(as_track_list); i++) {
        if (id == list[i].id) {
            return &list[i];
        }
    }
    ASSERT(0, "%s: invalid id %d", __func__, id);
    return NULL;
}

