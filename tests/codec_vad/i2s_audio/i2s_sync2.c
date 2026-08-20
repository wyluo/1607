#include <string.h>
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_codec.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_key.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "audioflinger.h"
#include "analog.h"
#include "i2s_audio.h"
#include "i2s_misc.h"

static struct i2s_aud_stream_sync_info_t ssi;
#define to_sync_info() (&ssi)

typedef void (*play_data_copy_cb_t)(uint8_t *src, uint8_t *dst, int samp_num);
static play_data_copy_cb_t play_data_copy_cb = NULL;

static uint8_t play_data_map[2];
static uint8_t record_data_map[2];

// stream handler id number
static int i2s_recv_hid = 0;
static int i2s_send_hid = 0;
static int codec_play_hid = 0;
static int codec_cap_hid = 0;

static uint32_t audio_codec_sync_data_handler(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv);

void reset_record_data_map(void)
{
    AUDLOG("%s", __func__);
    record_data_map[0] = 0;
    record_data_map[1] = 0;
}

void reset_play_data_map(void)
{
    AUDLOG("%s", __func__);
    play_data_map[0] = 0;
    play_data_map[1] = 0;
}

int setup_play_data_copy_cb(uint8_t i2s_samp_size, uint8_t i2s_chan_num,
    uint8_t dac_samp_size, uint8_t dac_chan_num)
{
    if (0) {
    } else if ((i2s_samp_size == 4)
            && (i2s_chan_num == 4)
            && (dac_samp_size == 4)
            && (dac_chan_num == 2)) {
        if (i2s_codec_dac_24bit_mode()) {
            // I2S {32b,4ch} --> DAC {24b, 2ch}
            play_data_copy_cb = audio_memcpy_to_l24_i32_stereo_from_h24_i32_stereo_4ch;
        } else {
            // I2S {32b,4ch} --> DAC {32b, 2ch}
            play_data_copy_cb = audio_memcpy_to_i32_stereo_from_i32_stereo_4ch;
        }
    } else if ((i2s_samp_size == 4)
            && (i2s_chan_num == 4)
            && (dac_samp_size == 4)
            && (dac_chan_num  == 1)) {
        if (i2s_codec_dac_24bit_mode()) {
            // I2S {32b,4ch} --> DAC {24b, 1ch}
            play_data_copy_cb = audio_memcpy_to_l24_i32_mono_from_h24_i32_stereo_4ch;
        } else {
            // I2S {32b,4ch} --> DAC {32b, 1ch}
            play_data_copy_cb = audio_memcpy_to_i32_mono_from_i32_stereo_4ch;
        }
    } else {
        ASSERT(0, "%s: invalid param: %d, %d, %d, %d", __func__, i2s_samp_size, i2s_chan_num,
            dac_samp_size, dac_chan_num);
    }
    return 0;
}

static int audio_codec_sync_play_stream_open(struct i2s_aud_stream_cfg_t *i2s_recv,
    struct i2s_aud_stream_cfg_t *codec_play)
{
    struct i2s_aud_stream_sync_info_t *i = to_sync_info();
    struct i2s_aud_stream_handler_t i2s_handler, codec_handler;

    AUDLOG("%s", __func__);

    i2s_handler.active   = true;
    i2s_handler.type     = AUD_STREAM_DATA_I2S_RECV;
    i2s_handler.priority = AUD_STREAM_PRIO_4;
    i2s_handler.priv    = NULL;
    i2s_handler.handler = audio_codec_sync_data_handler;
    i2s_recv_hid = i2s_audio_register_stream_handler(&i2s_handler);

    codec_handler.active   = true;
    codec_handler.type     = AUD_STREAM_DATA_CODEC_PLAY;
    codec_handler.priority = AUD_STREAM_PRIO_4;
    codec_handler.priv    = NULL;
    codec_handler.handler = audio_codec_sync_data_handler;
    codec_play_hid = i2s_audio_register_stream_handler(&codec_handler);

    i->i2s_recv = *i2s_recv;
    i->codec_play = *codec_play;

    reset_play_data_map();
    setup_play_data_copy_cb(i->i2s_recv.samp_size, i->i2s_recv.chan_num,
            i->codec_play.samp_size, i->codec_play.chan_num);
    return 0;
}

static int audio_codec_sync_play_stream_close(void)
{
    i2s_audio_deregister_stream_handler_by_id(codec_play_hid);
    i2s_audio_deregister_stream_handler_by_id(i2s_recv_hid);
    return 0;
}

static int audio_codec_sync_cap_stream_open(struct i2s_aud_stream_cfg_t *i2s_send,
    struct i2s_aud_stream_cfg_t *codec_cap)
{
    struct i2s_aud_stream_sync_info_t *i = to_sync_info();
    struct i2s_aud_stream_handler_t i2s_handler, codec_handler;

    AUDLOG("%s", __func__);

    i2s_handler.active   = true;
    i2s_handler.type     = AUD_STREAM_DATA_I2S_SEND;
    i2s_handler.priority = AUD_STREAM_PRIO_4;
    i2s_handler.priv    = NULL;
    i2s_handler.handler = audio_codec_sync_data_handler;
    i2s_send_hid = i2s_audio_register_stream_handler(&i2s_handler);

    codec_handler.active   = true;
    codec_handler.type     = AUD_STREAM_DATA_CODEC_CAP;
    codec_handler.priority = AUD_STREAM_PRIO_4;
    codec_handler.priv    = NULL;
    codec_handler.handler = audio_codec_sync_data_handler;
    codec_cap_hid = i2s_audio_register_stream_handler(&codec_handler);

    i->i2s_send = *i2s_send;
    i->codec_cap = *codec_cap;

    reset_record_data_map();

    return 0;
}

static int audio_codec_sync_cap_stream_close(void)
{
    i2s_audio_deregister_stream_handler_by_id(codec_cap_hid);
    i2s_audio_deregister_stream_handler_by_id(i2s_send_hid);
    return 0;
}

static uint32_t record_data_memcpy_process(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_sync_info_t *c = to_sync_info();

    uint32_t dst_samp_size = c->i2s_send.samp_size;
    uint32_t dst_max_len   = c->i2s_send.buf_size;
    uint32_t dst_chan_num  = c->i2s_send.chan_num;
    uint8_t *dst_buf       = c->i2s_send.buf;
    uint32_t src_samp_size = c->codec_cap.samp_size;
    uint32_t src_chan_num  = c->codec_cap.chan_num;
    uint8_t *src_buf       = c->codec_cap.buf;

    if (buf == c->codec_cap.buf) {
        dst_buf = dst_buf;
    } else {
        dst_buf = dst_buf + dst_max_len / 2;
    }

    (void)src_buf;
    (void)src_chan_num;
    (void)src_samp_size;
    (void)dst_chan_num;
    (void)dst_samp_size;

#ifdef CODEC_CAP_DUMP_EN
    audio_tdm_raw_data_dump("CODEC_CAP", src_samp_size,
        src_chan_num, src_buf, len,
        CODEC_CAP_DUMP_FPOS, CODEC_CAP_DUMP_FNUM, CODEC_CAP_DUMP_ALL,
        CODEC_CAP_DUMP_MASK);
#endif

    /************************************************
     * TDM_FORMAT:
     * Slot:      | 0  | 1  | 2  | 3  |
     * UP STREAM: | M1 | M2 | M3 | M4 |
     ************************************************
     */
    if(0) {
    }
    // I2S{32bits, 4ch} <-- ADC{32bits/24bits, 4ch}
    else if ((dst_chan_num == AUD_CHANNEL_NUM_4) && (dst_samp_size == 4)
        && (src_chan_num == AUD_CHANNEL_NUM_4) && (src_samp_size == 4)) {
        int32_t *src = (int32_t *)src_buf;
        int32_t *src_end = (int32_t *)(src_buf + len);
        int32_t *dst = (int32_t *)dst_buf;
        int32_t *dst_end = (int32_t *)(dst_buf + dst_max_len);
        if (i2s_codec_adc_24bit_mode()) {
            tdm_slot_mcopy_32b_4ch_from_adc_24b_4ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        } else {
            tdm_slot_mcopy_32b_4ch_from_adc_32b_4ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        }
    }
    // I2S{32bits, 4ch} <-- ADC{32bits/24bits, 3ch}
    else if ((dst_chan_num == AUD_CHANNEL_NUM_4) && (dst_samp_size == 4)
        && (src_chan_num == AUD_CHANNEL_NUM_3) && (src_samp_size == 4)) {
        int32_t *src = (int32_t *)src_buf;
        int32_t *src_end = (int32_t *)(src_buf + len);
        int32_t *dst = (int32_t *)dst_buf;
        int32_t *dst_end = (int32_t *)(dst_buf + dst_max_len);
        if (i2s_codec_adc_24bit_mode()) {
            tdm_slot_mcopy_32b_4ch_from_adc_24b_3ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        } else {
            tdm_slot_mcopy_32b_4ch_from_adc_32b_3ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        }
    }
    // I2S{32bits, 4ch} <-- ADC{32bits/24bits, 2ch}
    else if ((dst_chan_num == AUD_CHANNEL_NUM_4) && (dst_samp_size == 4)
        && (src_chan_num == AUD_CHANNEL_NUM_2) && (src_samp_size == 4)) {
        int32_t *src = (int32_t *)src_buf;
        int32_t *src_end = (int32_t *)(src_buf + len);
        int32_t *dst = (int32_t *)dst_buf;
        int32_t *dst_end = (int32_t *)(dst_buf + dst_max_len);
        if (i2s_codec_adc_24bit_mode()) {
            tdm_slot_mcopy_32b_4ch_from_adc_24b_2ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        } else {
            tdm_slot_mcopy_32b_4ch_from_adc_32b_2ch(dst, dst_end, dst_chan_num, src, src_end, src_chan_num);
        }
    }
    return 0;
}

uint32_t record_data_sync_process(enum AUD_SYNC_DATA_T type, uint8_t *buf, uint32_t len)
{
    uint8_t idx;
    uint32_t ret = 0;
    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    uint8_t *i2s_send_buf_addr  = c->i2s_send.buf;
    uint8_t *codec_cap_buf_addr = c->codec_cap.buf;
    uint32_t codec_cap_buf_len  = c->codec_cap.buf_size;

    if (type == AUD_SYNC_DATA_I2S) {
        idx = (buf == i2s_send_buf_addr) ? 0 : 1;
    } else {
        idx = (buf == codec_cap_buf_addr) ? 0 : 1;
    }

    record_data_map[idx] |= type;
    record_data_map[!idx] &= ~type;

    if ((record_data_map[idx] & AUD_SYNC_DATA_ALL) == AUD_SYNC_DATA_ALL) {
        uint8_t *codec_buf;
        uint32_t codec_len;

        codec_len = codec_cap_buf_len / 2;
        codec_buf = (idx == 0) ? codec_cap_buf_addr : (codec_cap_buf_addr + codec_len);
        ret = record_data_memcpy_process(codec_buf, codec_len);
    }
    return ret;
}

static int audio_data_to_dac_from_i2s(uint8_t *src, uint8_t *src_end,
        uint8_t *dst, uint8_t *dst_end)
{
    int samp_num = 0;
    int src_len = src_end - src, dst_len = dst_end - dst;

    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    int play_in_chan_num = c->i2s_recv.chan_num;
    int play_in_samp_size = c->i2s_recv.samp_size;
    int play_out_chan_num = c->codec_play.chan_num;
    int play_out_samp_size = c->codec_play.samp_size;

    if (src_len <= 0)
        return 0;

    if (src_len < dst_len) {
        AUDLOG("NOISE OCCUR: src_len=%d < dst_len=%d", src_len, dst_len);
        samp_num = src_len/play_in_chan_num/play_in_samp_size;
    } else {
        samp_num = dst_len/play_out_chan_num/play_out_samp_size;
    }

    if (play_data_copy_cb != NULL) {
        play_data_copy_cb(src, dst, samp_num);
    }

#ifdef CODEC_PLY_DUMP_EN
    audio_tdm_raw_data_dump("CODEC_PLY", play_out_samp_size,
        play_out_chan_num, dst, dst_len,
        CODEC_PLY_DUMP_FPOS, CODEC_PLY_DUMP_FNUM, CODEC_PLY_DUMP_ALL,
        CODEC_PLY_DUMP_MASK);
#endif
    return 0;
}

static uint32_t play_data_memcpy_process(uint8_t *buf, uint32_t len)
{
    uint8_t *i2s_cur_buf, *i2s_buf_end;
    uint8_t *cur_buf ,*buf_end;
    uint8_t *saved_play_buf = buf;

    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    uint8_t *play_dac_buff = c->codec_play.buf;
    uint8_t *play_i2s_buff = c->i2s_recv.buf;
    uint32_t play_i2s_buf_size = c->i2s_recv.buf_size;

    // src buffer
    i2s_cur_buf = play_i2s_buff + (saved_play_buf == play_dac_buff ? 0: play_i2s_buf_size / 2);
    i2s_buf_end = play_i2s_buff + play_i2s_buf_size;

    //dst buffer
    cur_buf = buf;
    buf_end = buf+len;
    audio_data_to_dac_from_i2s(i2s_cur_buf, i2s_buf_end, cur_buf, buf_end);

    return 0;
}

uint32_t play_data_sync_process(enum AUD_SYNC_DATA_T type, uint8_t *buf, uint32_t len)
{
    uint32_t ret = 0;
    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    uint8_t *i2s_recv_buf_addr   = c->i2s_recv.buf;
    uint8_t *codec_play_buf_addr = c->codec_play.buf;
    uint32_t codec_play_buf_size = c->codec_play.buf_size;
    uint8_t idx;

    if (type == AUD_SYNC_DATA_I2S) {
        idx = (buf == i2s_recv_buf_addr) ? 0 : 1;
    } else {
        idx = (buf == codec_play_buf_addr) ? 0 : 1;
    }

    play_data_map[idx] |= type;
    play_data_map[!idx] &= ~type;

    if (((play_data_map[idx] & AUD_SYNC_DATA_ALL) == AUD_SYNC_DATA_ALL) ) {
        uint8_t *codec_buf;
        uint32_t codec_len;

        codec_len = codec_play_buf_size / 2;
        codec_buf = (idx == 0) ? codec_play_buf_addr : (codec_play_buf_addr + codec_len);
        ret = play_data_memcpy_process(codec_buf, codec_len);

        //dump_play_buffer(codec_buf, codec_len);
        //hal_codec_sdm_mute_check(codec_buf, codec_len, play_out_samp_bits, play_out_chan_num);
    }
    return ret;
}

static uint32_t audio_codec_sync_data_handler(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv)
{
    switch (type) {
    case AUD_STREAM_DATA_I2S_RECV:
        play_data_sync_process(AUD_SYNC_DATA_I2S, buf, len);
        break;
    case AUD_STREAM_DATA_I2S_SEND:
        record_data_sync_process(AUD_SYNC_DATA_I2S, buf, len);
        break;
    case AUD_STREAM_DATA_CODEC_PLAY:
        play_data_sync_process(AUD_SYNC_DATA_CODEC, buf, len);
        break;
    case AUD_STREAM_DATA_CODEC_CAP:
        record_data_sync_process(AUD_SYNC_DATA_CODEC, buf, len);
        break;
    default:
        break;
    }
    return 0;
}

static int audio_codec_sync_run(void)
{
    return 0;
}

struct i2s_aud_codec_sync_ops_t codec_sync_ops_high_quality = {
    .id = AUD_CODEC_SYNC_OPS_ID_1,
    .name = "codec_sync_ops_high_quality",
    .codec_sync_play_stream_open  = audio_codec_sync_play_stream_open,
    .codec_sync_play_stream_close = audio_codec_sync_play_stream_close,
    .codec_sync_cap_stream_open   = audio_codec_sync_cap_stream_open,
    .codec_sync_cap_stream_close  = audio_codec_sync_cap_stream_close,
    .codec_sync_run               = audio_codec_sync_run,
    .codec_sync_data_handler      = audio_codec_sync_data_handler,
};
