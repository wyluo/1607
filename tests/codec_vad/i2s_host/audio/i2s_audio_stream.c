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
#include <string.h>
#include <stdlib.h>
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_i2s.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "bes3003c_cmd.h"
#include "i2s_audio_stream.h"
#include "i2s_audio_track.h"
#include "i2s_audio_frm_defs.h"
#include "i2s_audio_primitive.h"
#ifdef HOST_CMD
#include "host_cmd.h"
#endif
#ifdef I2S_DEVICE
#include "i2s_device.h"
#endif

static bool aud_inited = false;
static void *aud_param = NULL;
static uint32_t as_track_map = 0;
static I2S_AUD_STREAM_HANDLER_T i2s_aud_stream_hdlr[I2S_AUD_STREAM_ID_QTY];

#ifdef I2S_AUD_TEST_EN
//assume max size=48K*32bit*2ch*20ms=7680 B
#define TST_PATT_BUF_SIZE (48*4*2*20)
static uint8_t tst_patt_buf[TST_PATT_BUF_SIZE];
static AUD_STREAM_MEMCPY_HDLR_T aud_stream_memcpy_send_hdlr = NULL;
#endif

#define audio_clr_track_map(id) (as_track_map &= ~(1<<id))
#define audio_set_track_map(id) (as_track_map |= (1<<id))
#define audio_get_track_map()   (as_track_map)

POSSIBLY_UNUSED uint8_t as_i2s_send_buf[I2S_SEND_BUF_SIZE];
POSSIBLY_UNUSED uint32_t as_i2s_send_len;
POSSIBLY_UNUSED uint32_t as_i2s_send_samp_size;
POSSIBLY_UNUSED enum AUD_SAMPRATE_T as_i2s_send_samp_rate;
POSSIBLY_UNUSED enum AUD_BITS_T as_i2s_send_samp_bits;
POSSIBLY_UNUSED enum AUD_CHANNEL_NUM_T as_i2s_send_chan_num;

POSSIBLY_UNUSED uint8_t as_i2s_recv_buf[I2S_RECV_BUF_SIZE];
POSSIBLY_UNUSED uint32_t as_i2s_recv_len;
POSSIBLY_UNUSED uint32_t as_i2s_recv_samp_size;
POSSIBLY_UNUSED enum AUD_SAMPRATE_T as_i2s_recv_samp_rate;
POSSIBLY_UNUSED enum AUD_BITS_T as_i2s_recv_samp_bits;
POSSIBLY_UNUSED enum AUD_CHANNEL_NUM_T as_i2s_recv_chan_num;

POSSIBLY_UNUSED static uint32_t i2s_aud_debug_state = 0;

POSSIBLY_UNUSED static bool i2s_aud_24bit_send = false;
POSSIBLY_UNUSED static bool i2s_aud_24bit_recv = false;

#ifdef I2S_AUD_TEST_EN
void i2s_audio_test_init(void);
void i2s_audio_test_play_on(bool on);
#endif

#ifdef HOST_CMD
static int i2s_audio_stream_cmd_set_config(enum I2S_AUD_STREAM_ID_T id, enum I2S_AUD_FMT_T cmd);
static int i2s_audio_stream_cmd_show_config(enum I2S_AUD_STREAM_ID_T id);
#endif

static enum AS_TRACK_ID_T stream_to_track_id(enum I2S_AUD_STREAM_ID_T stream_id)
{
    enum AS_TRACK_ID_T track_id = AS_TRACK_QTY;

    switch (stream_id) {
    case I2S_AUD_STREAM_ID_PLAY:
        track_id = AS_TRACK_PLAY;
        break;
    case I2S_AUD_STREAM_ID_RECORD:
        track_id = AS_TRACK_RECORD;
        break;
    case I2S_AUD_STREAM_ID_CALL_TX:
        track_id = AS_TRACK_CALL_TX;
        break;
    case I2S_AUD_STREAM_ID_CALL_RX:
        track_id = AS_TRACK_CALL_RX;
        break;
    default:
        break;
    }
    ASSERT(track_id < AS_TRACK_QTY, "%s: not find track id, stream id: %d", __func__, stream_id);
    return track_id;
}

POSSIBLY_UNUSED static uint32_t i2s_audio_stream_data_handler(bool out, uint8_t *buf, uint32_t len)
{
    uint32_t ret = 0;
    enum I2S_AUD_STREAM_ID_T stream_id = I2S_AUD_STREAM_ID_QTY;
    uint32_t map = audio_get_track_map();

    if (out) {
        //output stream: host --> device
        if (map & (1<<AS_TRACK_PLAY)) {
            stream_id = I2S_AUD_STREAM_ID_PLAY;
        }
        else if (map & (1<<AS_TRACK_CALL_TX)) {
            stream_id = I2S_AUD_STREAM_ID_CALL_TX;
        }
    } else {
        //input stream: host <-- device
        if (map & (1<<AS_TRACK_CALL_RX)) {
            stream_id = I2S_AUD_STREAM_ID_CALL_RX;
        }
        else if (map & (1<<AS_TRACK_RECORD)) {
            stream_id = I2S_AUD_STREAM_ID_RECORD;
        }
    }

    if (stream_id != I2S_AUD_STREAM_ID_QTY) {
        I2S_AUD_STREAM_HANDLER_T handler = i2s_aud_stream_hdlr[stream_id];
        if (handler) {
            ret = handler(buf, len);
        }
    }
    return ret;
}

void as_i2s_cfg_dump(void)
{
    TRACE(1,"%s:", __func__);
    TRACE(1,"as_i2s_send_buf=%x", (uint32_t)as_i2s_send_buf);
    TRACE(1,"as_i2s_send_len=%d", (uint32_t)as_i2s_send_len);
    TRACE(1,"as_i2s_send_samp_rate=%d", (uint32_t)as_i2s_send_samp_rate);
    TRACE(1,"as_i2s_send_samp_size=%d", (uint32_t)as_i2s_send_samp_size);
    TRACE(1,"as_i2s_send_samp_bits=%d", (uint32_t)as_i2s_send_samp_bits);
    TRACE(1,"as_i2s_send_chan_num=%d", (uint32_t)as_i2s_send_chan_num);

    TRACE(1,"as_i2s_recv_buf=%x", (uint32_t)as_i2s_recv_buf);
    TRACE(1,"as_i2s_recv_len=%d", (uint32_t)as_i2s_recv_len);
    TRACE(1,"as_i2s_recv_samp_rate=%d", (uint32_t)as_i2s_recv_samp_rate);
    TRACE(1,"as_i2s_recv_samp_size=%d", (uint32_t)as_i2s_recv_samp_size);
    TRACE(1,"as_i2s_recv_samp_bits=%d", (uint32_t)as_i2s_recv_samp_bits);
    TRACE(1,"as_i2s_recv_chan_num=%d", (uint32_t)as_i2s_recv_chan_num);
}

#ifdef I2S_AUD_TEST_EN
static void i2s_send_stream_setup_memcpy_handler(
    uint32_t srate,uint32_t bits, uint32_t chan, uint32_t buf_len)
{
    uint32_t ssize = bits / 8;

    audio_data_gen(tst_patt_buf, srate, ssize, 1, buf_len/2/ssize/chan);

    // 16bit, 2ch
    if ((ssize == 2) && (chan == 2)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_16bit_1ch_mono_to_16bit_2ch_stereo");
        aud_stream_memcpy_send_hdlr = memcpy_16bit_1ch_mono_to_16bit_2ch_stereo;
    }
    // 24bit, 2ch
    else if ((ssize == 3) && (chan == 2)) {
       TRACE(1, "SEND HDLR SETUP: memcpy_24bit_1ch_mono_to_h24_32bit_2ch_stereo");
       aud_stream_memcpy_send_hdlr = memcpy_24bit_1ch_mono_to_h24_32bit_2ch_stereo;
    }
    // 32bit, 2ch
    else if ((ssize == 4) && (chan == 2)) {
       TRACE(1, "SEND HDLR SETUP: memcpy_32bit_1ch_mono_to_32bit_2ch_stereo");
       aud_stream_memcpy_send_hdlr = memcpy_32bit_1ch_mono_to_32bit_2ch_stereo;
    }
    else {
        ASSERT(0, "%s: I2S not support memcpy for ssize=%d, chan=%d", __func__, ssize, chan);
    }
}

#ifdef TDM_USE_48K_16B_8CH
POSSIBLY_UNUSED bool tst_16b_8ch_h8_l16 = true;
#else
POSSIBLY_UNUSED bool tst_16b_8ch_h8_l16 = false;
#endif

static void tdm_send_stream_setup_memcpy_handler(
    uint32_t srate,uint32_t bits, uint32_t chan, uint32_t buf_len)
{
    uint32_t ssize = bits / 8;

    if (tst_16b_8ch_h8_l16)  {
        audio_data_gen(tst_patt_buf, srate, 4, 1, buf_len/2/ssize/chan);
    } else {
        audio_data_gen(tst_patt_buf, srate, ssize, 1, buf_len/2/ssize/chan);
    }
    // 16bit, 8ch
    if ((chan == AUD_CHANNEL_NUM_8) && (ssize == 2)) {
        if (tst_16b_8ch_h8_l16) {
            TRACE(1, "SEND HDLR SETUP: memcpy_24bit_1ch_to_16bit_8ch_h8_l16");
            aud_stream_memcpy_send_hdlr = memcpy_24bit_1ch_to_16bit_8ch_h8_l16;
        } else {
            TRACE(1, "SEND HDLR SETUP: memcpy_16bit_1ch_to_16bit_8ch");
            aud_stream_memcpy_send_hdlr = memcpy_16bit_1ch_to_16bit_8ch;
        }
    }
    //16bit, 4ch
    else if ((chan == AUD_CHANNEL_NUM_4) && (ssize == 2)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_16bit_1ch_to_16bit_4ch");
        aud_stream_memcpy_send_hdlr = memcpy_16bit_1ch_to_16bit_4ch;
    }
    //16bit, 2ch
    else if ((chan == AUD_CHANNEL_NUM_2) && (ssize == 2)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_16bit_1ch_to_16bit_2ch");
        aud_stream_memcpy_send_hdlr = memcpy_16bit_1ch_to_16bit_2ch;
    }
    //32bit, 8ch
    else if ((chan == AUD_CHANNEL_NUM_8) && (ssize == 4)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_32bit_1ch_to_32bit_8ch");
        aud_stream_memcpy_send_hdlr = memcpy_32bit_1ch_to_32bit_8ch;
    }
    //32bit, 4ch
    else if ((chan == AUD_CHANNEL_NUM_4) && (ssize == 4)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_32bit_1ch_to_32bit_4ch");
        aud_stream_memcpy_send_hdlr = memcpy_32bit_1ch_to_32bit_4ch;
    }
    //32bit, 2ch
    else if ((chan == AUD_CHANNEL_NUM_2) && (ssize == 4)) {
        TRACE(1, "SEND HDLR SETUP: memcpy_32bit_1ch_to_32bit_2ch");
        aud_stream_memcpy_send_hdlr = memcpy_32bit_1ch_to_32bit_2ch;
    }
    else {
        ASSERT(0, "%s: TDM not support memcpy for samp_size=%d, chan_num=%d", __func__,
            as_i2s_send_samp_size, as_i2s_send_chan_num);
    }
}
#endif

static uint32_t i2s_send_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t retval = 0;

#ifdef I2S_AUD_TEST_EN
    if (aud_stream_memcpy_send_hdlr) {
        uint32_t samp_num = len / as_i2s_send_samp_size;
        aud_stream_memcpy_send_hdlr(buf, tst_patt_buf, samp_num);
    }
#endif
    retval = i2s_audio_stream_data_handler(true, buf, len);
    return retval;
}

int audio_stream_start_i2s_send(uint8_t *buf, uint32_t len)
{
    int ret;
    struct AF_STREAM_CONFIG_T stream_cfg;

#ifdef I2S_AUD_TEST_EN
    i2s_send_stream_setup_memcpy_handler(as_i2s_send_samp_rate,
        as_i2s_send_samp_bits, as_i2s_send_chan_num, len);
#endif

    if (as_i2s_send_samp_bits == AUD_BITS_24) {
        as_i2s_send_samp_bits = AUD_BITS_32;
        i2s_aud_24bit_send = true;
    } else {
        i2s_aud_24bit_send = false;
    }

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = as_i2s_send_samp_bits;
    stream_cfg.channel_num = as_i2s_send_chan_num;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = as_i2s_send_samp_rate;
    stream_cfg.device      = AUD_ITF_DEVICE;
    stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = i2s_send_data_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

    ret = af_stream_start(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

    TRACE(1,"%s: %d", __func__, ret);
    return ret;
}

static uint32_t tdm_send_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t retval = 0;

#ifdef I2S_AUD_TEST_EN
    if (aud_stream_memcpy_send_hdlr) {
        uint32_t samp_num = len / as_i2s_send_samp_size;
        aud_stream_memcpy_send_hdlr(buf, tst_patt_buf, samp_num);
    }
//    TRACE(1,"I2S_SEND: buf=%x, len=%d", (uint32_t)buf, len);
#endif
    retval = i2s_audio_stream_data_handler(true, buf, len);
    return retval;
}

int audio_stream_start_tdm_send(uint8_t *buf, uint32_t len)
{
    int ret;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(1,"%s: start", __func__);

#ifdef I2S_AUD_TEST_EN
    tdm_send_stream_setup_memcpy_handler(as_i2s_send_samp_rate,
        as_i2s_send_samp_bits, as_i2s_send_chan_num, len);
#endif
    if (as_i2s_send_samp_bits == AUD_BITS_24) {
        as_i2s_send_samp_bits = AUD_BITS_32;
        i2s_aud_24bit_send = true;
    } else {
        i2s_aud_24bit_send = false;
    }
    memset(&stream_cfg, 0, sizeof(stream_cfg));

//    stream_cfg.i2s_master_clk_wait = false;
    stream_cfg.sync_start  = false;
    stream_cfg.slot_cycles = as_i2s_send_samp_bits;
    stream_cfg.bits        = as_i2s_send_samp_bits;
    stream_cfg.channel_num = as_i2s_send_chan_num;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = as_i2s_send_samp_rate;
    stream_cfg.device      = AUD_ITF_DEVICE;
    stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = tdm_send_data_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

    ret = af_stream_start(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

    TRACE(1,"%s: %d", __func__, ret);
    return ret;
}

static int audio_stop_send_stream(void)
{
    int ret = 0;

    ret = af_stream_stop(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
    ret += af_stream_close(I2S_AUD_STREAM_ID, AUD_STREAM_PLAYBACK);
    TRACE(1,"%s: %d", __func__, ret);
    return ret;
}

int audio_stream_stop_i2s_send(void)
{
    return audio_stop_send_stream();
}

int audio_stream_stop_tdm_send(void)
{
    return audio_stop_send_stream();
}

static uint32_t i2s_recv_data_handler(uint8_t *buf, uint32_t len)
{
#ifdef I2S_AUD_TEST_EN
    static int frmcnt = 0;

    uint32_t time = TICKS_TO_MS(hal_sys_timer_get());

    if (i2s_aud_debug_state & 0x1) {
        frmcnt++;
        if (frmcnt >= 50) {
            frmcnt = 0;
            TRACE(1, "I2S_RX:");
            audio_data_dump(buf, as_i2s_recv_samp_size, as_i2s_recv_chan_num, 64);
        }
    }
    if (i2s_aud_debug_state & 0x2) {
       TRACE(1,"[%u] I2S_RX: buf=%x, len=%d", time, (uint32_t)buf, len);
    }
#endif
    return i2s_audio_stream_data_handler(false, buf, len);
}

int audio_stream_start_i2s_recv(uint8_t *buf, uint32_t len)
{
    int ret;
    struct AF_STREAM_CONFIG_T stream_cfg;

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    if (as_i2s_recv_samp_bits == AUD_BITS_24) {
        as_i2s_recv_samp_bits = AUD_BITS_32;
        i2s_aud_24bit_recv = true;
    } else {
        i2s_aud_24bit_recv = false;
    }
    stream_cfg.bits        = as_i2s_recv_samp_bits;
    stream_cfg.channel_num = as_i2s_recv_chan_num;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = as_i2s_recv_samp_rate;
    stream_cfg.device      = AUD_ITF_DEVICE;
    stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = i2s_recv_data_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open capture failed: %d", ret);

    ret = af_stream_start(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start capture failed: %d", ret);

    TRACE(1,"%s: %d", __func__, ret);

    return ret;
}

static uint32_t tdm_recv_data_handler(uint8_t *buf, uint32_t len)
{
#ifdef I2S_AUD_TEST_EN
    static int frmcnt = 0;

    uint32_t time = TICKS_TO_MS(hal_sys_timer_get());

    if (i2s_aud_debug_state & 0x1) {
        frmcnt++;
        if (frmcnt >= 50) {
            frmcnt = 0;
            TRACE(1, "TDM_RX:");
            audio_data_dump(buf, as_i2s_recv_samp_size, as_i2s_recv_chan_num, 64);
        }
    }
    if (i2s_aud_debug_state & 0x2) {
       TRACE(1,"[%u] TDM_RX: buf=%x, len=%d", time, (uint32_t)buf, len);
    }
#endif
    return i2s_audio_stream_data_handler(false, buf, len);
}

int audio_stream_start_tdm_recv(uint8_t *buf, uint32_t len)
{
    int ret;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (as_i2s_recv_samp_bits == AUD_BITS_24) {
        as_i2s_recv_samp_bits = AUD_BITS_32;
        i2s_aud_24bit_recv = true;
    } else {
        i2s_aud_24bit_recv = false;
    }
    memset(&stream_cfg, 0, sizeof(stream_cfg));

//    stream_cfg.i2s_master_clk_wait = false;
    stream_cfg.sync_start  = false;
    stream_cfg.slot_cycles = as_i2s_recv_samp_bits;
    stream_cfg.bits        = as_i2s_recv_samp_bits;
    stream_cfg.channel_num = as_i2s_recv_chan_num;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = as_i2s_recv_samp_rate;
    stream_cfg.device      = AUD_ITF_DEVICE;
    stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = tdm_recv_data_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open capture failed: %d", ret);

    ret = af_stream_start(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start capture failed: %d", ret);

    TRACE(1,"%s: %d", __func__, ret);
    return ret;
}

static int audio_stop_recv_stream(void)
{
    int ret = 0;

    ret = af_stream_stop(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
    ret += af_stream_close(I2S_AUD_STREAM_ID, AUD_STREAM_CAPTURE);
    TRACE(1,"%s: %d", __func__, ret);
    return 0;
}

int audio_stream_stop_i2s_recv(void)
{
    return audio_stop_recv_stream();
}

int audio_stream_stop_tdm_recv(void)
{
    return audio_stop_recv_stream();
}

#ifdef HOST_CMD

#ifdef I2S_DEVICE
static int i2s_audio_stream_cmd_ping(void)
{
    int r = 0;
    i2s_device_t *dev = i2s_device_get();

    if (dev->ops->ping) {
        r = dev->ops->ping();
        if (r) {
            TRACE(1, "PING DEVICE FAILED %d", r);
        } else {
            TRACE(1, "PING DEVICE SUCCESS");
        }
    }
    return r;
}
#endif

#define HOST_AUD_NAME "host"

static cmd_desc_t cmd2_desc[] = {
#ifdef HOST_AUDIO_TEST
    {"test1", "on",     CMD_DESC_ID_TEST1_ON,  "enable ADDA loop: codec ADC -> host DAC"},
    {"test1", "off",    CMD_DESC_ID_TEST1_OFF,  "disable ADDA loop: codec ADC -> host DAC"},
#endif
    {"debug", " ",      CMD_DESC_ID_DEBUG,  "debug [0/1/3/7], set debug level"},
    {"play", "on",      CMD_DESC_ID_PLAY_ON,  "start play stream by I2S/TDM itf"},
    {"play", "off",     CMD_DESC_ID_PLAY_OFF,  "stop play stream by I2S/TDM itf"},
    {"record", "on",    CMD_DESC_ID_RECORD_ON,  "start record stream by I2S/TDM itf"},
    {"record", "off",   CMD_DESC_ID_RECORD_OFF,  "stop record stream by I2S/TDM itf"},
    {"call", "on",      CMD_DESC_ID_CALL_ON,  "start call stream by I2S/TDM itf"},
    {"call", "off",     CMD_DESC_ID_CALL_OFF,  "stop call stream by I2S/TDM itf"},
    {"anc", "on",       CMD_DESC_ID_ANC_ON, "enable ANC"},
    {"anc", "off",      CMD_DESC_ID_ANC_OFF, "disable ANC"},
    {"set_play", " ",   CMD_DESC_ID_SET_PLAY, "set play stream cfg"},
    {"get_play", " ",   CMD_DESC_ID_GET_PLAY, "get play stream cfg"},
    {"set_call", " ",   CMD_DESC_ID_SET_CALL, "set call stream cfg"},
    {"get_call", " ",   CMD_DESC_ID_GET_CALL, "get call stream cfg"},
    {"set_record", "0", CMD_DESC_ID_SET_RECORD, "set record stream cfg"},
    {"get_record", "0", CMD_DESC_ID_GET_RECORD, "get record stream cfg"},
#ifdef I2S_DEVICE
    {"ping", "device",  CMD_DESC_ID_PING_DEVICE, "ping device"},
#endif
};

static int i2s_audio_stream_term_cmd_handler(int argc, const char *argv[])
{
    const char *key = NULL;
    const char *state = NULL;
    uint32_t kval[4] = {0,0,0,0};
    uint32_t i;
    uint8_t cmd = 0;

    if (argc > 0) {
        key = argv[0];
    }
    if (argc > 1) {
        state = argv[1];
    }
    if (key != NULL) {
        if (!strcmp(key, "debug")) {
            if (state == NULL) {
                return 0;
            }
            kval[0] = strtoul(state, NULL, 16);
            cmd = CMD_DESC_ID_DEBUG;
        } else if (!strcmp(key, "set_play")) {
            if (state == NULL) {
                return 0;
            }
            kval[0] = strtoul(state, NULL, 10);
            cmd = CMD_DESC_ID_SET_PLAY;
        } else if (!strcmp(key, "get_play")) {
            cmd = CMD_DESC_ID_GET_PLAY;
        } else if (!strcmp(key, "set_call")) {
            if (state == NULL) {
                return 0;
            }
            kval[0] = strtoul(state, NULL, 10);
            cmd = CMD_DESC_ID_SET_CALL;
        } else if (!strcmp(key, "get_call")) {
            cmd = CMD_DESC_ID_GET_CALL;
        } else if (!strcmp(key, "set_record")) {
            if (state == NULL) {
                return 0;
            }
            kval[0] = strtoul(state, NULL, 10);
            cmd = CMD_DESC_ID_SET_RECORD;
        } else if (!strcmp(key, "get_record")) {
            cmd = CMD_DESC_ID_GET_RECORD;
        } else {
            if (state == NULL) {
                return 0;
            }
            for (i = 0; i < ARRAY_SIZE(cmd2_desc);i++) {
                if ((!strcmp(key, cmd2_desc[i].key)) && (!strcmp(state, cmd2_desc[i].state))) {
                    cmd = cmd2_desc[i].id;
                    break;
                }
            }
        }
    }
    TRACE(1, "%s: term cmd: %d", __func__, cmd);

    switch (cmd) {
#ifdef HOST_AUDIO_TEST
    case CMD_DESC_ID_TEST1_ON:
        i2s_audio_test_play_on(true);
        break;
    case CMD_DESC_ID_TEST1_OFF:
        i2s_audio_test_play_on(false);
        break;
#endif
    case CMD_DESC_ID_DEBUG:
        i2s_aud_debug_state = kval[0];
        TRACE(1, "debug_state=%x", i2s_aud_debug_state);
        break;
    case CMD_DESC_ID_PLAY_ON:
        i2s_audio_stream_cmd_handler(HC_CMD_START_PLAY, NULL);
        break;
    case CMD_DESC_ID_PLAY_OFF:
        i2s_audio_stream_cmd_handler(HC_CMD_STOP_PLAY, NULL);
        break;
    case CMD_DESC_ID_RECORD_ON:
        i2s_audio_stream_cmd_handler(HC_CMD_START_REC, NULL);
        break;
    case CMD_DESC_ID_RECORD_OFF:
        i2s_audio_stream_cmd_handler(HC_CMD_STOP_REC, NULL);
        break;
    case CMD_DESC_ID_CALL_ON:
        i2s_audio_stream_cmd_handler(HC_CMD_START_CALL, NULL);
        break;
    case CMD_DESC_ID_CALL_OFF:
        i2s_audio_stream_cmd_handler(HC_CMD_STOP_CALL, NULL);
        break;
    case CMD_DESC_ID_ANC_ON:
        i2s_audio_stream_cmd_handler(HC_CMD_ANC_ON, NULL);
        break;
    case CMD_DESC_ID_ANC_OFF:
        i2s_audio_stream_cmd_handler(HC_CMD_ANC_OFF, NULL);
        break;
    case CMD_DESC_ID_SET_PLAY:
        i2s_audio_stream_cmd_set_config(I2S_AUD_STREAM_ID_PLAY, kval[0]);
        break;
    case CMD_DESC_ID_GET_PLAY:
        i2s_audio_stream_cmd_show_config(I2S_AUD_STREAM_ID_PLAY);
        break;
    case CMD_DESC_ID_SET_CALL:
        i2s_audio_stream_cmd_set_config(I2S_AUD_STREAM_ID_CALL_TX, kval[0]);
        break;
    case CMD_DESC_ID_GET_CALL:
        i2s_audio_stream_cmd_show_config(I2S_AUD_STREAM_ID_CALL_TX);
        break;
    case CMD_DESC_ID_SET_RECORD:
        i2s_audio_stream_cmd_set_config(I2S_AUD_STREAM_ID_RECORD, kval[0]);
        break;
    case CMD_DESC_ID_GET_RECORD:
        i2s_audio_stream_cmd_show_config(I2S_AUD_STREAM_ID_RECORD);
        break;
#ifdef I2S_DEVICE
    case CMD_DESC_ID_PING_DEVICE:
        i2s_audio_stream_cmd_ping();
        break;
#endif
    default:
        break;
    }
    return 0;
}

static void audio_cmd_help(void);

static host_cmd_t aud_cmd = {
    .id = 0,
    .name = HOST_AUD_NAME,
    .desc = "host audio cmd: host [subcmd] [p0] [p1]",
    .cmd_handler = i2s_audio_stream_term_cmd_handler,
    .ack_handler = NULL,
    .help = audio_cmd_help,
    .priv = NULL,
};

static void audio_cmd_help(void)
{
    uint32_t i;

    TRACE(1, " ");
    TRACE(1, "%s", aud_cmd.desc);
    TRACE(1, "usage:");
    for(i = 0; i < ARRAY_SIZE(cmd2_desc); i++) {
        TRACE(1, "%s %s %s - %s", HOST_AUD_NAME, cmd2_desc[i].key, cmd2_desc[i].state, cmd2_desc[i].desc);
    }
    TRACE(1, " ");
}

#endif

void i2s_audio_stream_init(bool init, void *param)
{
    TRACE(1,"%s", __func__);

    if (aud_inited == init) {
        return;
    }
    if (init) {
#if !defined(HOST_AUDIO_SKIP_AF_OPEN)
        af_open();
#endif
        as_track_map = 0;
        memset((void *)i2s_aud_stream_hdlr, 0, sizeof(i2s_aud_stream_hdlr));
        TRACE(1, "AUDIO INTERFACE: %s", AUD_ITF_NAME_STR);
        aud_inited = true;
        aud_param = param;
#ifdef HOST_AUDIO_TEST
        TRACE(1, "AUDIO TEST ENABLED");
        i2s_audio_test_init();
#else
        TRACE(1, "AUDIO TEST DISABLED");
#endif
#ifdef HOST_CMD
        host_cmd_add(&aud_cmd);
#endif
    } else {
#if !defined(HOST_AUDIO_SKIP_AF_OPEN)
        af_close();
#endif
        aud_inited = false;
        aud_param = NULL;
    }
}

static int i2s_audio_start_play(void)
{
    int retval = 0;
    aud_stream_track_t *track;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & (1<<AS_TRACK_PLAY)) == 0) {
        track = audio_stream_get_track(AS_TRACK_PLAY);
        retval = track->ops.start();
        audio_set_track_map(AS_TRACK_PLAY);
    }
    return retval;
}

static int i2s_audio_stop_play(void)
{
    int retval = 0;
    aud_stream_track_t *track;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & (1<<AS_TRACK_PLAY))) {
        track = audio_stream_get_track(AS_TRACK_PLAY);
        retval = track->ops.stop();
        audio_clr_track_map(AS_TRACK_PLAY);
    }
    return retval;
}

static int i2s_audio_start_call(void)
{
    int retval = 0;
    aud_stream_track_t *track1, *track2;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & ((1<<AS_TRACK_CALL_TX)|(1<<AS_TRACK_CALL_RX))) == 0) {
        track1 = audio_stream_get_track(AS_TRACK_CALL_TX);
        track2 = audio_stream_get_track(AS_TRACK_CALL_RX);
        retval = track1->ops.start();
        retval += track2->ops.start();
        audio_set_track_map(AS_TRACK_CALL_TX | AS_TRACK_CALL_RX);
    }
    return retval;
}

static int i2s_audio_stop_call(void)
{
    int retval = 0;
    aud_stream_track_t *track1, *track2;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & ((1<<AS_TRACK_CALL_TX)|(1<<AS_TRACK_CALL_RX))) != 0) {
        track1 = audio_stream_get_track(AS_TRACK_CALL_TX);
        track2 = audio_stream_get_track(AS_TRACK_CALL_RX);
        retval = track1->ops.stop();
        retval += track2->ops.stop();
        audio_clr_track_map(AS_TRACK_CALL_TX | AS_TRACK_CALL_RX);
    }
    return retval;
}

static int i2s_audio_start_record(void)
{
    int retval = 0;
    aud_stream_track_t *track;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & (1<<AS_TRACK_RECORD)) == 0) {
        track = audio_stream_get_track(AS_TRACK_RECORD);
        retval = track->ops.start();
        audio_set_track_map(AS_TRACK_RECORD);
    }
    return retval;
}

static int i2s_audio_stop_record(void)
{
    int retval = 0;
    aud_stream_track_t *track;
    uint32_t map = audio_get_track_map();

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if ((map & (1<<AS_TRACK_RECORD))) {
        track = audio_stream_get_track(AS_TRACK_RECORD);
        retval = track->ops.stop();
        audio_clr_track_map(AS_TRACK_RECORD);
    }
    return retval;
}

static int i2s_audio_get_config(enum I2S_AUD_STREAM_ID_T id, i2s_aud_stream_cfg_t *cfg)
{
    int retval = 0;

    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);

    if (cfg) {
        track_format_t fmt;
        enum AS_TRACK_ID_T track_id = stream_to_track_id(id);

        audio_stream_track_get_format(track_id, &fmt);
        cfg->samp_rate = fmt.rate;
        cfg->samp_bits = fmt.bits;
        cfg->chan_num  = fmt.ch_num;
        cfg->chan_map  = fmt.ch_map;
    }
    return retval;
}

#ifdef HOST_CMD
static int i2s_audio_stream_cmd_show_config(enum I2S_AUD_STREAM_ID_T id)
{
    i2s_aud_stream_cfg_t cfg;

    TRACE(0, "%s: id=%d", __func__, id);

    i2s_audio_get_config(id, &cfg);

    TRACE(0, "audio stream config:");
    TRACE(0, "sample_rate: %d, samp_bits: %d, chan_num: %d, chan_map: 0x%x",
        cfg.samp_rate, cfg.samp_bits, cfg.chan_num, cfg.chan_map);

    TRACE(0, " ");
    TRACE(0, "config list: host set_{play,call,record} [id]");
    TRACE(0, "I2S_AUD_FMT_48K_32B_2CH   = 1");
    TRACE(0, "I2S_AUD_FMT_48K_24B_2CH   = 2");
    TRACE(0, "I2S_AUD_FMT_48K_16B_2CH   = 3");
    TRACE(0, "I2S_AUD_FMT_16K_32B_2CH   = 4");
    TRACE(0, "I2S_AUD_FMT_16K_24B_2CH   = 5");
    TRACE(0, "I2S_AUD_FMT_16K_16B_2CH   = 6");
    TRACE(0, "I2S_AUD_FMT_44P1K_32B_2CH = 7");
    TRACE(0, "I2S_AUD_FMT_44P1K_24B_2CH = 8");
    TRACE(0, "I2S_AUD_FMT_44P1K_16B_2CH = 9");
    TRACE(0, "I2S_AUD_FMT_384K_32B_2CH  = 10");
    TRACE(0, " ");
    return 0;
}
#endif

static int i2s_audio_set_config(enum I2S_AUD_STREAM_ID_T id, i2s_aud_stream_cfg_t *cfg, uint32_t ms)
{
    int retval = 0;

    TRACE(1,"%s", __func__);

    ASSERT(aud_inited==true, "%s: no init", __func__);
    if (cfg) {
        track_format_t fmt;
        enum AS_TRACK_ID_T track_id = stream_to_track_id(id);

        fmt.rate   = cfg->samp_rate;
        fmt.bits   = cfg->samp_bits;
        fmt.ch_num = cfg->chan_num;
        fmt.ch_map = cfg->chan_map;
        if ((track_id == AS_TRACK_CALL_TX) || (track_id == AS_TRACK_CALL_RX)) {
            audio_stream_track_set_format(AS_TRACK_CALL_RX, &fmt);
            audio_stream_track_set_format(AS_TRACK_CALL_TX, &fmt);
            audio_stream_track_set_frame_num(AS_TRACK_CALL_RX, ms);
            audio_stream_track_set_frame_num(AS_TRACK_CALL_TX, ms);
        } else {
            audio_stream_track_set_format(track_id, &fmt);
            audio_stream_track_set_frame_num(track_id, ms);
        }
    }
    return retval;
}

#ifdef HOST_CMD
static int i2s_audio_stream_cmd_set_config(enum I2S_AUD_STREAM_ID_T id, enum I2S_AUD_FMT_T cmd)
{
    track_format_t fmt, old_fmt;
    enum AS_TRACK_ID_T track_id = stream_to_track_id(id);
    uint32_t update = 0;

    if ((cmd == I2S_AUD_FMT_48K_32B_2CH)
        ||(cmd == I2S_AUD_FMT_48K_24B_2CH)
        ||(cmd == I2S_AUD_FMT_48K_16B_2CH)) {

        fmt.rate   = AUD_SAMPRATE_48000;
        fmt.ch_num = AUD_CHANNEL_NUM_2;
        fmt.ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
        if (cmd == I2S_AUD_FMT_48K_32B_2CH) {
            fmt.bits   = AUD_BITS_32;
        } else if (cmd == I2S_AUD_FMT_48K_24B_2CH) {
            fmt.bits   = AUD_BITS_24;
        } else {
            fmt.bits   = AUD_BITS_16;
        }
    } else if ((cmd == I2S_AUD_FMT_16K_32B_2CH)
        ||(cmd == I2S_AUD_FMT_16K_24B_2CH)
        ||(cmd == I2S_AUD_FMT_16K_16B_2CH)) {

        fmt.rate   = AUD_SAMPRATE_16000;
        fmt.ch_num = AUD_CHANNEL_NUM_2;
        fmt.ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
        if (cmd == I2S_AUD_FMT_48K_32B_2CH) {
            fmt.bits   = AUD_BITS_32;
        } else if (cmd == I2S_AUD_FMT_48K_24B_2CH) {
            fmt.bits   = AUD_BITS_24;
        } else {
            fmt.bits   = AUD_BITS_16;
        }
    } else if ((cmd == I2S_AUD_FMT_44P1K_32B_2CH)
        ||(cmd == I2S_AUD_FMT_44P1K_24B_2CH)
        ||(cmd == I2S_AUD_FMT_44P1K_16B_2CH)) {

        fmt.rate   = AUD_SAMPRATE_44100;
        fmt.ch_num = AUD_CHANNEL_NUM_2;
        fmt.ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
        if (cmd == I2S_AUD_FMT_48K_32B_2CH) {
            fmt.bits   = AUD_BITS_32;
        } else if (cmd == I2S_AUD_FMT_48K_24B_2CH) {
            fmt.bits   = AUD_BITS_24;
        } else {
            fmt.bits   = AUD_BITS_16;
        }
    } else {
        TRACE(1, "%s: not support stream: %d, cmd: %d", __func__, id, cmd);
        return -1;
    }

    audio_stream_track_get_format(track_id, &old_fmt);
    if (old_fmt.rate != fmt.rate) {
        update |= 0x01;
        TRACE(1, "update samprate %d --> %d", old_fmt.rate, fmt.rate);
    }
    if (old_fmt.bits != fmt.bits) {
        update |= 0x02;
        TRACE(1, "update sample bits %d --> %d", old_fmt.bits, fmt.bits);
    }
    if (old_fmt.ch_num != fmt.ch_num) {
        update |= 0x04;
        TRACE(1, "update chan num %d --> %d", old_fmt.ch_num, fmt.ch_num);
    }
    if (old_fmt.ch_map != fmt.ch_map) {
        update |= 0x08;
        TRACE(1, "update chan map %d --> %d", old_fmt.ch_map, fmt.ch_map);
    }
    if (update) {
        if ((track_id == AS_TRACK_CALL_TX) || (track_id == AS_TRACK_CALL_RX)) {
            audio_stream_track_set_format(AS_TRACK_CALL_RX, &fmt);
            audio_stream_track_set_format(AS_TRACK_CALL_TX, &fmt);
        } else {
            audio_stream_track_set_format(track_id, &fmt);
        }
        TRACE(1, "UPDATE STREAM CONFIG SUCCESS");
    }
    return 0;
}
#endif

static int i2s_audio_switch_interface(enum I2S_AUD_STREAM_ID_T id, bool use_tdm)
{
    enum AS_TRACK_ID_T track_id = stream_to_track_id(id);

    TRACE(1,"%s", __func__);

    if (use_tdm) {
        audio_stream_track_enable_tdm(track_id);
    } else {
        audio_stream_track_disable_tdm(track_id);
    }
    return 0;
}

static int i2s_audio_start_anc(void)
{
    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);
    return 0;
}

static int i2s_audio_stop_anc(void)
{
    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);
    return 0;
}

static int i2s_audio_ctrl_anc(void *param)
{
    TRACE(1,"%s", __func__);
    ASSERT(aud_inited==true, "%s: no init", __func__);
    return 0;
}

static int i2s_audio_loop(void)
{
    if (as_track_map) {
#if !defined(RTOS) && !defined(USB_AUDIO_APP)
void af_thread(void const *argument);
        af_thread(NULL);
#endif
    }
    return 0;
}

static int i2s_audio_setup_stream_handler(enum I2S_AUD_STREAM_ID_T id, I2S_AUD_STREAM_HANDLER_T handler)
{
    int retval = 0;

    ASSERT(aud_inited==true, "%s: no init", __func__);
    ASSERT(id < I2S_AUD_STREAM_ID_QTY, "%s: invalid id %d", __func__, id);
    TRACE(1, "%s: id=%d, handler=0x%x", __func__, id, (int)handler);
    i2s_aud_stream_hdlr[id] = handler;
    return retval;
}

static int i2s_audio_remove_stream_handler(enum I2S_AUD_STREAM_ID_T id)
{
    int retval = 0;

    ASSERT(aud_inited==true, "%s: no init", __func__);
    ASSERT(id < I2S_AUD_STREAM_ID_QTY, "%s: invalid id %d", __func__, id);
    TRACE(1, "%s: id=%d", __func__, id);
    i2s_aud_stream_hdlr[id] = NULL;
    return retval;
}

i2s_aud_stream_ops_t i2s_aud_stream_ops = {
    .start_play   = i2s_audio_start_play,
    .stop_play    = i2s_audio_stop_play,
    .start_call   = i2s_audio_start_call,
    .stop_call    = i2s_audio_stop_call,
    .start_record = i2s_audio_start_record,
    .stop_record  = i2s_audio_stop_record,
    .start_anc    = i2s_audio_start_anc,
    .stop_anc     = i2s_audio_stop_anc,
    .ctrl_anc     = i2s_audio_ctrl_anc,
    .exec         = i2s_audio_loop,
    .switch_interface = i2s_audio_switch_interface,
    .set_config   = i2s_audio_set_config,
    .get_config   = i2s_audio_get_config,
    .setup_stream_handler = i2s_audio_setup_stream_handler,
    .remove_stream_handler = i2s_audio_remove_stream_handler,
};

i2s_aud_stream_ops_t *i2s_audio_stream_get_ops(void)
{
    return &i2s_aud_stream_ops;
}

void i2s_audio_stream_cmd_handler(uint32_t cmd, void *param)
{
    i2s_aud_stream_ops_t *aud_ops = i2s_audio_stream_get_ops();

    TRACE(1, "%s: cmd=0x%x", __func__, cmd);

    switch (cmd) {
    case HC_CMD_START_PLAY:
        aud_ops->start_play();
        break;
    case HC_CMD_STOP_PLAY:
        aud_ops->stop_play();
        break;
    case HC_CMD_START_CALL:
        aud_ops->start_call();
        break;
    case HC_CMD_STOP_CALL:
        aud_ops->stop_call();
        break;
    case HC_CMD_START_REC:
        aud_ops->start_record();
        break;
    case HC_CMD_STOP_REC:
        aud_ops->stop_record();
        break;
    case HC_CMD_ANC_ON:
        aud_ops->start_anc();
        break;
    case HC_CMD_ANC_OFF:
        aud_ops->stop_anc();
        break;
    case HC_CMD_ANC_CTRL:
        aud_ops->ctrl_anc(param);
        break;
    default:
        break;
    }
}

