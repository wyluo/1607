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
#include "i2s_sync.h"
#include "usb_audio_sync.h"

//#define DUMP_ADC_PEAK_VAL
//#define DUMP_DAC_PEAK_VAL

#define OPS_NAME "SYNC_OPS_CLASSIC"
extern struct i2s_aud_codec_sync_ops_t codec_sync_ops_classic;
static void *this = (void *)&codec_sync_ops_classic;

static volatile uint8_t dma_irq_check_status = 0;
#define audio_dma_irq_check_status_clr(id) (dma_irq_check_status &= ~(1<<id))
#define audio_dma_irq_check_status_set(id) (dma_irq_check_status |= (1<<id))
#define audio_dma_irq_check_status_get(id) (dma_irq_check_status & (1<<id))

static volatile uint8_t tune_rate_signal = 0;
static volatile uint8_t tune_rate_param = 0;
static float  rate_tune_ratio[AUD_STREAM_NUM] = {0};
static POSSIBLY_UNUSED struct USB_AUDIO_STREAM_INFO_T sync_info[AUD_STREAM_NUM];
//static int32_t g_diff_val[3] = {0};

#define to_capture_sync_info()  (&(sync_info[AUD_STREAM_CAPTURE]))
#define to_playback_sync_info() (&(sync_info[AUD_STREAM_PLAYBACK]))

uint32_t g_i2s_play_pos = 0;
uint32_t g_i2s_read_pos = 0;
uint32_t g_codec_cap_sync_cnt = 1;

uint32_t g_codec_play_pos = 0;
uint32_t g_codec_read_pos = 0;
uint32_t g_codec_play_sync_cnt = 1;

static struct i2s_aud_stream_sync_info_t ssi;

#define to_sync_info() (&ssi)

// stream handler id number
static int i2s_recv_hid = 0;
static int i2s_send_hid = 0;
static int codec_play_hid = 0;
static int codec_cap_hid = 0;

POSSIBLY_UNUSED int16_t find_peak_value_pcm16(uint8_t *buf, uint32_t len, uint32_t chan_num)
{
    int16_t *src     = (int16_t*)(buf);
    int16_t *src_end = (int16_t*)(buf+len);
    int16_t peak, tmp;

    peak = *src;
    while (src < src_end) {
        tmp = *src;
        if (peak < tmp) {
            peak = tmp;
        }
        src += chan_num;
    }
    return peak;
}

POSSIBLY_UNUSED int32_t find_peak_value_pcm32(uint8_t *buf, uint32_t len, uint32_t chan_num)
{
    int32_t *src     = (int32_t*)(buf);
    int32_t *src_end = (int32_t*)(buf+len);
    int32_t peak, tmp;

    peak = *src;
    while (src < src_end) {
        tmp = *src;
        if (peak < tmp) {
            peak = tmp;
        }
        src += chan_num;
    }
    return peak;
}

static uint32_t audio_codec_sync_data_handler(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv);
void audio_codec_sync_play_open(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_play_open();
#endif
}

void audio_codec_sync_play_close(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_play_close();
#endif
}

void audio_codec_sync_play_enable(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_play_enable();
#endif
}

void audio_codec_sync_cap_open(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_cap_open();
#endif
}

void audio_codec_sync_cap_close(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_cap_close();
#endif
}

void audio_codec_sync_cap_enable(void)
{
#ifdef CODEC_SW_SYNC
    hal_codec_sw_sync_cap_enable();
#endif
}

static void audio_dma_irq_callback(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if (!dma_irq_check_status) {
        return;
    }
    if (audio_dma_irq_check_status_get(id) && (id == AF_STREAM_ID_DNSTREAM)) {
        audio_dma_irq_check_status_clr(id);

        uint32_t lock = int_lock();
        audio_codec_sync_play_enable();
        int_unlock(lock);
        AUDLOG("codec play sync enabled: id=%d, stream=%d", id, stream);
    }
    if (audio_dma_irq_check_status_get(id) && (id == AF_STREAM_ID_UPSTREAM)) {
        audio_dma_irq_check_status_clr(id);

        uint32_t lock = int_lock();
        audio_codec_sync_cap_enable();
        int_unlock(lock);
        AUDLOG("codec cap sync enabled: id=%d, stream=%d", id, stream);
    }
}

#ifdef CODEC_I2S_SYNC
static void audio_sync_update_clock_rate(enum AUD_STREAM_T stream, float ratio)
{
    float rate;

    if (stream == AUD_STREAM_PLAYBACK) {
        rate = rate_tune_ratio[AUD_STREAM_PLAYBACK];
        rate = rate + ratio + rate * ratio;
        rate_tune_ratio[AUD_STREAM_PLAYBACK] = rate;
     } else {
        rate = rate_tune_ratio[AUD_STREAM_CAPTURE];
        rate = rate + ratio + rate * ratio;
        rate_tune_ratio[AUD_STREAM_CAPTURE] = rate;
    }
    tune_rate_signal = 1;
    tune_rate_param  = stream;

    AUDLOG("SET_RATE : ratio*1000000=%d, rate*1000000=%d", (int)(ratio*1000000), (int)(rate*1000000));
}
#endif

static void audio_sync_tune_rate(void)
{
    if (tune_rate_signal) {
        uint8_t arg = tune_rate_param;
        float rate = rate_tune_ratio[arg];
        tune_rate_signal = 0;

        AUDLOG("TUNE_RATE: rate*1000000=%d", (int)(rate*1000000));
        af_stream_tune(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE, rate);
    }
}

static int audio_codec_sync_run(void)
{
    audio_sync_tune_rate();
    return 0;
}

#ifdef CODEC_I2S_SYNC
uint32_t uaud_sync_time_to_ms(uint32_t time)
{
    return FAST_TICKS_TO_MS(time);
}

static void codec_play_sync_info_init(struct USB_AUDIO_STREAM_INFO_T *sync)
{
    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    uint32_t recv_data_len   = c->i2s_recv.buf_size;
    uint32_t recv_samp_size  = c->i2s_recv.samp_size;
    uint32_t recv_samp_rate  = c->i2s_recv.samp_rate;
    uint32_t recv_chan_num   = c->i2s_recv.chan_num;

    uint32_t play_data_len  = c->codec_play.buf_size;
    uint32_t play_samp_size = c->codec_play.samp_size;
    uint32_t play_chan_num  = c->codec_play.chan_num;

    AUDLOG("%s: start", __func__);

    rate_tune_ratio[AUD_STREAM_PLAYBACK] = 0;

    g_codec_play_pos = 0;
    g_codec_read_pos = 0;
    g_codec_play_sync_cnt = 1;

    sync->id = 5;
    sync->samp_cnt = recv_data_len / (recv_samp_size * recv_chan_num);
    sync->samp_rate = recv_samp_rate;
    sync->err_thresh = 20;
    sync->sync_thresh = 10;
    sync->diff_avg_cnt = 8;
    sync->time_to_ms = uaud_sync_time_to_ms;
    sync->diff_target_enabled = true;
    sync->max_target_ratio = 0.000020;
    sync->diff_target = play_data_len / (play_samp_size * play_chan_num) / 2 +
        recv_data_len / (recv_samp_size * recv_chan_num) / 2;

    AUDLOG("samp_rate=%d, samp_cnt=%d, err_thresh=%d, sync_thresh=%d, diff_target=%d",
        sync->samp_rate, sync->samp_cnt, sync->err_thresh, sync->sync_thresh, sync->diff_target);

    usb_audio_sync_reset(sync);
}

static void codec_cap_sync_info_init(struct USB_AUDIO_STREAM_INFO_T *sync)
{
    struct i2s_aud_stream_sync_info_t *c = to_sync_info();
    uint32_t send_data_len   = c->i2s_send.buf_size;
    uint32_t send_samp_size  = c->i2s_send.samp_size;
    uint32_t send_samp_rate  = c->i2s_send.samp_rate;
    uint32_t send_chan_num   = c->i2s_send.chan_num;

    uint32_t cap_data_len  = c->codec_cap.buf_size;
    uint32_t cap_samp_size = c->codec_cap.samp_size;
    uint32_t cap_chan_num  = c->codec_cap.chan_num;

    AUDLOG("%s: start", __func__);

    g_i2s_play_pos = 0;
    g_i2s_read_pos = 0;
    g_codec_cap_sync_cnt = 1;
    rate_tune_ratio[AUD_STREAM_CAPTURE] = 0;

    sync->id = 6;
    sync->samp_cnt = send_data_len / (send_samp_size * send_chan_num);
    sync->samp_rate = send_samp_rate;
    sync->err_thresh = 20;
    sync->sync_thresh = 10;
    sync->diff_avg_cnt = 8;
    sync->time_to_ms = uaud_sync_time_to_ms;
    sync->diff_target_enabled = true;
    sync->max_target_ratio = 0.000020;
    sync->diff_target = send_data_len / (send_samp_size * send_chan_num) / 2 +
                        cap_data_len / (cap_samp_size * cap_chan_num) / 2;

    AUDLOG("samp_rate=%d, samp_cnt=%d, err_thresh=%d, sync_thresh=%d, diff_target=%d",
        sync->samp_rate, sync->samp_cnt, sync->err_thresh, sync->sync_thresh, sync->diff_target);

    usb_audio_sync_reset(sync);
}
#endif

static void audio_codec_sync_info_reset(int id)
{
    if (id == AUD_STREAM_PLAYBACK) {
#ifdef CODEC_I2S_SYNC
        codec_play_sync_info_init(&sync_info[AUD_STREAM_PLAYBACK]);
#endif
    } else {
#ifdef CODEC_I2S_SYNC
        codec_cap_sync_info_init(&sync_info[AUD_STREAM_CAPTURE]);
#endif
    }
    af_stream_tune(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE, 0);
}

static int audio_codec_sync_play_stream_open(
    struct i2s_aud_stream_cfg_t *i2s_recv,
    struct i2s_aud_stream_cfg_t *codec_play)
{
    struct i2s_aud_stream_sync_info_t *i = to_sync_info();
    struct i2s_aud_stream_handler_t i2s_handler, codec_handler;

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

    AUDLOG("%s", __func__);

    i->i2s_recv = *i2s_recv;
    i->codec_play = *codec_play;

    af_set_irq_notification(audio_dma_irq_callback);
    audio_codec_sync_info_reset(AUD_STREAM_PLAYBACK);
    audio_codec_sync_play_open();
    audio_dma_irq_check_status_set(AF_STREAM_ID_DNSTREAM);
    return 0;
}

static int audio_codec_sync_play_stream_close(void)
{
    AUDLOG("%s", __func__);

    i2s_audio_deregister_stream_handler_by_id(codec_play_hid);
    i2s_audio_deregister_stream_handler_by_id(i2s_recv_hid);

    audio_codec_sync_play_close();
    audio_dma_irq_check_status_clr(AF_STREAM_ID_DNSTREAM);
    af_set_irq_notification(NULL);
    return 0;
}

static int audio_codec_sync_cap_stream_open(
    struct i2s_aud_stream_cfg_t *i2s_send,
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

    af_set_irq_notification(audio_dma_irq_callback);
    audio_codec_sync_info_reset(AUD_STREAM_CAPTURE);
    audio_codec_sync_cap_open();
    audio_dma_irq_check_status_set(AF_STREAM_ID_UPSTREAM);
    return 0;
}

static int audio_codec_sync_cap_stream_close(void)
{
    AUDLOG("%s", __func__);

    i2s_audio_deregister_stream_handler_by_id(codec_cap_hid);
    i2s_audio_deregister_stream_handler_by_id(i2s_send_hid);

    af_set_irq_notification(NULL);
    audio_dma_irq_check_status_clr(AF_STREAM_ID_UPSTREAM);
    audio_codec_sync_cap_close();
    return 0;
}

static uint32_t audio_sync_codec_play_data_handler(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_sync_info_t *si = to_sync_info();

    uint8_t *i2s_recv_buf         = si->i2s_recv.buf;
    uint32_t i2s_recv_buf_size    = si->i2s_recv.buf_size;
    uint32_t i2s_recv_samp_size   = si->i2s_recv.samp_size;
    uint32_t i2s_recv_chan_num    = si->i2s_recv.chan_num;

    uint8_t *codec_play_buf       = si->codec_play.buf;
    uint32_t codec_play_buf_size  = si->codec_play.buf_size;
    uint32_t codec_play_samp_size = si->codec_play.samp_size;
    uint32_t codec_play_chan_num  = si->codec_play.chan_num;

    int32_t i2s_pos = af_stream_get_cur_dma_pos(AF_STREAM_ID_DNSTREAM, AUD_STREAM_CAPTURE);

    if (g_codec_play_sync_cnt > 0) {
        g_codec_play_sync_cnt--;
        if (g_codec_play_sync_cnt > 0) {
            return 0;
        } else {
            i2s_pos &= ~3;
            g_codec_read_pos = i2s_pos + i2s_recv_buf_size / 2;
            if (g_codec_read_pos >= i2s_recv_buf_size) {
                g_codec_read_pos -= i2s_recv_buf_size;
            }
        }
    } else {
    }

    // I2S: 32bit, I2S_RECV_CHAN_NUM --> DAC: 32bit/24bit, 1ch/2ch
    uint32_t cur_rpos = g_codec_read_pos;

    if ((i2s_recv_samp_size == 4) && (i2s_recv_chan_num == I2S_RECV_CHAN_NUM)
        && (codec_play_samp_size == 4)) {
        int32_t *src_buf = (int32_t *)(i2s_recv_buf + cur_rpos);
        int32_t *src_end = (int32_t *)(i2s_recv_buf + i2s_recv_buf_size);
        int32_t *dst_buf = (int32_t *)buf;
        uint32_t dst_samp_cnt = len / (codec_play_samp_size * codec_play_chan_num);
        uint32_t i,j;

        if (!i2s_codec_dac_24bit_mode()) {
            for (i = 0; i < dst_samp_cnt; i++) {
                for (j = 0; j < codec_play_chan_num; j++) {
                    if (src_buf >= src_end) {
                        src_buf = (int32_t *)i2s_recv_buf;
                    }
                    *dst_buf++ = *src_buf++;
                }
                src_buf += i2s_recv_chan_num - codec_play_chan_num;
            }
#ifdef DUMP_DAC_PEAK_VAL
        AUDLOG("pcm32: dac peak=%d", find_peak_value_pcm32(buf,len,codec_play_chan_num));
#endif
        } else {
            int32_t tmp;
            for (i = 0; i < dst_samp_cnt; i++) {
                for (j = 0; j < codec_play_chan_num; j++) {
                    if (src_buf >= src_end) {
                        src_buf = (int32_t *)i2s_recv_buf;
                    }
                    tmp = *src_buf++;
                    *dst_buf++ = tmp>>8;
                }
                src_buf += i2s_recv_chan_num - codec_play_chan_num;
            }
#ifdef DUMP_DAC_PEAK_VAL
            AUDLOG("pcm24: dac peak=%d", find_peak_value_pcm32(buf,len,codec_play_chan_num));
#endif
        }
    }
    // I2S: 16bit, I2S_RECV_CHAN_NUM --> DAC: 16bit, 1ch/2ch
    else if ((i2s_recv_samp_size == 2) && (i2s_recv_chan_num == I2S_RECV_CHAN_NUM)
        && (codec_play_samp_size == 2)) {
        int16_t *src_buf = (int16_t *)(i2s_recv_buf + cur_rpos);
        int16_t *src_end = (int16_t *)(i2s_recv_buf + i2s_recv_buf_size);
        int16_t *dst_buf = (int16_t *)buf;
        uint32_t dst_samp_cnt = len / (codec_play_samp_size * codec_play_chan_num);
        uint32_t i,j;

        for (i = 0; i < dst_samp_cnt; i++) {
            for (j = 0; j < codec_play_chan_num; j++) {
                if (src_buf >= src_end) {
                    src_buf = (int16_t *)i2s_recv_buf;
                }
                *dst_buf++ = *src_buf++;
            }
            src_buf += i2s_recv_chan_num - codec_play_chan_num;
        }
#ifdef DUMP_DAC_PEAK_VAL
        AUDLOG("pcm16: dac peak=%d", find_peak_value_pcm16(buf,len,codec_play_chan_num));
#endif
    }

    // update read pos at I2S recv buffer
    g_codec_read_pos += len / (codec_play_chan_num * codec_play_samp_size) * i2s_recv_chan_num * i2s_recv_samp_size;
    if (g_codec_read_pos >= i2s_recv_buf_size) {
        g_codec_read_pos -= i2s_recv_buf_size;
    }

    // update play pos for DAC play buffer
    uint32_t play_next;
    play_next = buf - codec_play_buf + len;
    if (play_next >= codec_play_buf_size) {
        play_next -= codec_play_buf_size;
    }
    g_codec_play_pos = play_next;
    return 0;
}

static uint32_t audio_sync_i2s_recv_data_handler(uint8_t *buf, uint32_t len)
{
#if 0
    int32_t codec_pos, i2s_pos;
    float ratio;
    uint32_t lock;
    struct i2s_aud_stream_sync_info_t *si = to_sync_info();

    lock = int_lock();
    codec_pos = af_stream_get_cur_dma_pos(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK);
    i2s_pos   = af_stream_get_cur_dma_pos(AF_STREAM_ID_DNSTREAM, AUD_STREAM_CAPTURE);
    int_unlock(lock);

    if (codec_pos >= 0 && i2s_pos >= 0) {
        uint32_t codec_play_buf_size = si->codec_play.buf_size;
        uint32_t i2s_recv_buf_size   = si->i2s_recv.buf_size;
        uint32_t next_codec_pos;

        next_codec_pos = g_codec_play_pos;
        if (codec_pos >= next_codec_pos) {
            diff_pos = codec_play_buf_size - codec_pos + next_codec_pos;
        } else {
            diff_pos = next_codec_pos - codec_pos;
        }
    }
#endif
    return 0;
}

static int audio_sync_i2s_send_data_handler(uint8_t *buf, uint32_t len)
{
    int32_t codec_pos, i2s_pos;
    uint32_t lock;
    POSSIBLY_UNUSED uint32_t check_time;
    uint32_t curtime = hal_sys_timer_get();
    struct i2s_aud_stream_sync_info_t *si = to_sync_info();

    (void)curtime;
    if (g_codec_cap_sync_cnt > 0) {
        return 0;
    }

    lock = int_lock();
    codec_pos = af_stream_get_cur_dma_pos(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE);
    i2s_pos   = af_stream_get_cur_dma_pos(AF_STREAM_ID_UPSTREAM, AUD_STREAM_PLAYBACK);
    check_time = hal_fast_sys_timer_get();
    int_unlock(lock);
#if defined(I2S_SYNC_DEBUG) && (I2S_SYNC_DEBUG == 0x1)
    AUDLOG("[%8d] I2S-SEND1: DMA : codec_pos=%4d, i2s_pos=%4d", curtime, codec_pos, i2s_pos);
#endif

    if (codec_pos >= 0 && i2s_pos >= 0) {
        uint32_t old_pos, diff_pos, play_pos, diff_samp;

        uint32_t codec_cap_buf_size  = si->codec_cap.buf_size;
        uint32_t codec_cap_chan_num  = si->codec_cap.chan_num;
        uint32_t codec_cap_samp_size = si->codec_cap.samp_size;

        uint32_t i2s_send_buf_size   = si->i2s_send.buf_size;
        uint32_t i2s_send_chan_num   = si->i2s_send.chan_num;
        uint32_t i2s_send_samp_size  = si->i2s_send.samp_size;

        old_pos = g_i2s_read_pos;
        if (codec_pos >= old_pos) {
            diff_pos = codec_pos - old_pos;
        } else {
            diff_pos = codec_cap_buf_size - old_pos + codec_pos;
        }

        // convert position diff to sample diff at ADC buffer
        diff_samp = diff_pos / (codec_cap_chan_num * codec_cap_samp_size);

        // remap play position at I2S buffer
        play_pos = g_i2s_play_pos + diff_samp * i2s_send_chan_num * i2s_send_samp_size;
        if (play_pos >= i2s_send_buf_size) {
               play_pos -= i2s_send_buf_size;
        }
        //convert position diff to sample diff
        codec_pos = play_pos / (i2s_send_chan_num * i2s_send_samp_size);
        i2s_pos   = i2s_pos / (i2s_send_chan_num * i2s_send_samp_size);
#if defined(I2S_SYNC_DEBUG) && (I2S_SYNC_DEBUG == 0x1)
        AUDLOG("[%8d] I2S-SEND2: SYNC: codec_pos=%4d, i2s_pos=%4d", curtime, codec_pos, i2s_pos);
#endif

#ifdef CODEC_I2S_SYNC
        enum UAUD_SYNC_RET_T ret;
        float ratio;
        struct USB_AUDIO_STREAM_INFO_T *sync = to_capture_sync_info();

        sync->time = check_time;
        ret = usb_audio_sync(codec_pos, i2s_pos, sync, &ratio);
        if (ret == UAUD_SYNC_START) {
            audio_sync_update_clock_rate(AUD_STREAM_CAPTURE, ratio);
        }
#endif
    }
    return 0;
}

#define MIC_24BIT_DATA(d) ((d)<<8)

static uint32_t audio_sync_codec_cap_data_handler(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_sync_info_t *si = to_sync_info();
    uint32_t codec_cap_buf_size = si->codec_cap.buf_size;
    uint32_t i2s_send_buf_size = si->i2s_send.buf_size;

    uint32_t curtime = hal_sys_timer_get();
    int32_t codec_pos_dma = af_stream_get_cur_dma_pos(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE);

    (void)curtime;
    if (g_codec_cap_sync_cnt > 0) {
        g_codec_cap_sync_cnt--;
        if (g_codec_cap_sync_cnt > 0) {
            return 0;
        } else {
            codec_pos_dma &= ~3;
            g_i2s_read_pos = codec_cap_buf_size / 2; //initial value
        }
    } else {
#if 0
        uint32_t diff;
        uint32_t old_rpos = g_i2s_read_pos;

        // check conflict
        if (codec_pos_dma >= old_rpos) {
            diff = codec_pos_dma - old_rpos;
        } else {
            diff = codec_cap_buf_size - old_rpos + codec_pos_dma;
        }
        if (diff < len) {
            codec_pos_dma &= ~3;
            g_i2s_read_pos = codec_pos_dma + codec_cap_buf_size / 2;
            if (g_i2s_read_pos >= codec_cap_buf_size) {
                g_i2s_read_pos -= codec_cap_buf_size;
            }
            (void)old_rpos;
            AUDLOG("%s: pos conflict: codec_pos=%d, read_pos=%d, reset to %d",
                __func__, codec_pos_dma, old_rpos, g_i2s_read_pos);
        }
#endif
    }
    uint32_t dst_chan_num  = si->i2s_send.chan_num;
    uint32_t dst_samp_size = si->i2s_send.samp_size;
    uint32_t src_chan_num  = si->codec_cap.chan_num;
    uint32_t src_samp_size = si->codec_cap.samp_size;
    uint32_t dst_pos = g_i2s_play_pos;

    //ADC: 32bit/24bit, 1ch/2ch/3ch/4ch --> I2S: 32bit, I2S_RECV_CHAN_NUM
    if((dst_chan_num == I2S_RECV_CHAN_NUM) && (dst_samp_size == 4)
        && (src_samp_size == 4)) {
        uint32_t i, j;
        uint32_t src_samp_cnt = len / (src_samp_size*src_chan_num);
        int32_t *src_buf       = (int32_t *)buf;
        int32_t *dst_buf       = (int32_t *)(si->i2s_send.buf + dst_pos);
        int32_t *dst_buf_end   = (int32_t *)(si->i2s_send.buf + si->i2s_send.buf_size);
        int32_t *dst_buf_start = (int32_t *)(si->i2s_send.buf);

        if (!i2s_codec_adc_24bit_mode()) {
#ifdef DUMP_ADC_PEAK_VAL
            AUDLOG("pcm32: adc peak=%d", find_peak_value_pcm32(buf,len,src_chan_num));
#endif
            for (i = 0; i < src_samp_cnt; i++) {
                for (j = 0; j < dst_chan_num; j++) {
                    if (dst_buf >= dst_buf_end) {
                        dst_buf = dst_buf_start;
                    }
                    if (j < src_chan_num) {
                        *dst_buf++ = *(src_buf + j);
                    } else {
                        *dst_buf++ = 0x0;
                    }
                }
                src_buf += src_chan_num;
            }
        } else {
#ifdef DUMP_ADC_PEAK_VAL
            AUDLOG("pcm24: adc peak=%d", find_peak_value_pcm32(buf,len,src_chan_num));
#endif
            for (i = 0; i < src_samp_cnt; i++) {
                for (j = 0; j < dst_chan_num; j++) {
                    if (dst_buf >= dst_buf_end) {
                        dst_buf = dst_buf_start;
                    }
                    if (j < src_chan_num) {
                        *dst_buf++ = MIC_24BIT_DATA(*(src_buf + j));
                    } else {
                        *dst_buf++ = 0x0;
                    }
                }
                src_buf += src_chan_num;
            }
        }
    }
    //ADC: 16bit, 1ch/2ch/3ch/4ch --> I2S: 16bit, I2S_SEND_CHAN_NUM
    else if((dst_chan_num == I2S_SEND_CHAN_NUM) && (dst_samp_size == 2)
        && (src_samp_size == 2)) {
        uint32_t i, j;
        uint32_t src_samp_cnt = len / (src_samp_size*src_chan_num);
        int16_t *src_buf       = (int16_t *)buf;
        int16_t *dst_buf       = (int16_t *)(si->i2s_send.buf + dst_pos);
        int16_t *dst_buf_end   = (int16_t *)(si->i2s_send.buf + si->i2s_send.buf_size);
        int16_t *dst_buf_start = (int16_t *)(si->i2s_send.buf);

#ifdef DUMP_ADC_PEAK_VAL
        AUDLOG("pcm16: adc peak=%d", find_peak_value_pcm16(buf,len,src_chan_num));
#endif
        for (i = 0; i < src_samp_cnt; i++) {
            for (j = 0; j < dst_chan_num; j++) {
                if (dst_buf >= dst_buf_end) {
                    dst_buf = dst_buf_start;
                }
                if (j < src_chan_num) {
                    *dst_buf++ = *(src_buf + j);
                } else {
                    *dst_buf++ = 0x0;
                }
            }
            src_buf += src_chan_num;
        }
    }

    // update read pos for ADC buffer
    g_i2s_read_pos += len;
    if (g_i2s_read_pos >= codec_cap_buf_size) {
        g_i2s_read_pos -= codec_cap_buf_size;
    }

    // update play pos for I2S buffer
    uint32_t play_next;
    play_next = g_i2s_play_pos + len / (src_chan_num * src_samp_size) * (dst_chan_num * dst_samp_size);
    if (play_next >= i2s_send_buf_size) {
        play_next -= i2s_send_buf_size;
    }
    g_i2s_play_pos = play_next;

#if defined(I2S_SYNC_DEBUG) && (I2S_SYNC_DEBUG == 0x1)
    AUDLOG("[%8d] CODEC_CAP: buf=%x, read_pos=%4d, play_pos=%4d, codec_pos_dma=%4d",
        curtime, (int)buf, g_i2s_read_pos, g_i2s_play_pos, codec_pos_dma);
#endif

    return 0;
}

static uint32_t audio_codec_sync_data_handler(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv)
{
    switch (type) {
    case AUD_STREAM_DATA_I2S_RECV:
        audio_sync_i2s_recv_data_handler(buf, len);
        break;
    case AUD_STREAM_DATA_I2S_SEND:
        audio_sync_i2s_send_data_handler(buf, len);
        break;
    case AUD_STREAM_DATA_CODEC_PLAY:
        audio_sync_codec_play_data_handler(buf, len);
        break;
    case AUD_STREAM_DATA_CODEC_CAP:
        audio_sync_codec_cap_data_handler(buf, len);
        break;
    default:
        break;
    }
    return 0;
}

static int audio_codec_sync_init(bool init)
{
    if (init) {
        AUDLOG("%s: this=%x, ops %s, init done",__func__,(int)this, OPS_NAME);
    } else {
    }
    return 0;
}

struct i2s_aud_codec_sync_ops_t codec_sync_ops_classic = {
    .id = AUD_CODEC_SYNC_OPS_ID_0,
    .name = OPS_NAME,
    .codec_sync_init              = audio_codec_sync_init,
    .codec_sync_play_stream_open  = audio_codec_sync_play_stream_open,
    .codec_sync_play_stream_close = audio_codec_sync_play_stream_close,
    .codec_sync_cap_stream_open   = audio_codec_sync_cap_stream_open,
    .codec_sync_cap_stream_close  = audio_codec_sync_cap_stream_close,
    .codec_sync_run               = audio_codec_sync_run,
    .codec_sync_data_handler      = audio_codec_sync_data_handler,
};

