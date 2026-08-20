#include "cmsis.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_gpio.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_key.h"
#include "hwtimer_list.h"
#include "audioflinger.h"
#include "audio_engine.h"
#include "audio_itf.h"
#include "audio_vad.h"
#include "safe_queue.h"

const uint32_t aud_eng_trmask =
    ( TRACE_MASK_INFO
    | TRACE_MASK_DEBUG
    | TRACE_MASK_ERROR
    | TRACE_MASK_LEVEL3
    | TRACE_MASK_LEVEL4
    | TRACE_MASK_LEVEL5
    | TRACE_MASK_PLY_HDLR
    | TRACE_MASK_CAP_HDLR
    | 0xFFFFFF00);

static struct aud_engine_property aud_engine_prop;

#define to_engine_prop() (&aud_engine_prop)
#define to_engine_cfg()  (&(((struct aud_engine_property *)(&aud_engine_prop))->engine_cfg))
#define to_engine_ctrl() (&(((struct aud_engine_property *)(&aud_engine_prop))->engine_ctrl))
#define to_stream_prop() (&(((struct aud_engine_property *)(&aud_engine_prop))->stream_prop))
#define to_mute_ctrl()   (&(((struct aud_engine_property *)(&aud_engine_prop))->mute_ctrl))
#define to_key_ctrl()    (&(((struct aud_engine_property *)(&aud_engine_prop))->key_ctrl))
#define to_vad_dev()     (   (struct aud_engine_property *)(&aud_engine_prop)->private_vad)

#define ptr_to_engine_ctrl(ptr) (&(((struct aud_engine_property *)(ptr))->engine_ctrl))
#define ptr_to_mute_ctrl(ptr)   (&(((struct aud_engine_property *)(ptr))->mute_ctrl))
#define ptr_to_stream_prop(ptr) (&(((struct aud_engine_property *)(ptr))->stream_prop))

#define USB_AUDIO_CPU_WAKE_USER         HAL_CPU_WAKE_LOCK_USER_3

static void usb_audio_enqueue_cmd(struct SAFE_QUEUE_T *cmd_queue, uint32_t data)
{
    int ret;
    uint32_t mark;
    struct aud_engine_ctrl *c = to_engine_ctrl();

    ret = safe_queue_put(cmd_queue, data);
    ASSERT(ret == 0 || safe_queue_dump(cmd_queue), "%s: cmd queue overflow", __FUNCTION__);

    hal_cpu_wake_lock(USB_AUDIO_CPU_WAKE_USER);

    mark = safe_queue_watermark(cmd_queue);
    if (mark > c->cmd_watermark) {
        c->cmd_watermark = mark;
        TRACE(2,"%s: new watermark %u", __FUNCTION__, mark);
    }

#if 0
    if (enqueue_cmd_cb) {
        enqueue_cmd_cb(data);
    }
#endif
}

static void enqueue_unique_cmd_2_arg(struct SAFE_QUEUE_T *cmd_queue, enum AUDIO_CMD_T cmd,
        uint8_t seq, uint8_t arg)
{
    uint32_t last;
    uint32_t cur;
    uint32_t lock;
    bool enqueue = true;

    cur = MAKE_QUEUE_DATA(cmd, seq, arg);

    lock = int_lock();
    if (safe_queue_peek(cmd_queue, -1, &last) == 0) {
        if (last == cur) {
            enqueue = false;
        }
    }
    int_unlock(lock);

    if (enqueue) {
        usb_audio_enqueue_cmd(cmd_queue, cur);
    } else {
        TRACE(2,"%s: Skip duplicate cmd %d", __func__, cmd);
    }
}

void enqueue_unique_cmd_2(enum AUDIO_CMD_T cmd)
{
    struct aud_engine_ctrl *c = to_engine_ctrl();

    enqueue_unique_cmd_2_arg(&c->cmd_queue, cmd, c->cmd_seq++, 0);
}

void audio_engine_cmd_enqueue(enum AUDIO_CMD_T cmd, uint8_t arg)
{
    struct aud_engine_ctrl *c = to_engine_ctrl();

    enqueue_unique_cmd_2_arg(&c->cmd_queue, cmd, c->cmd_seq++, arg);
}

#ifdef NOISE_GATING
void audio_stream_process_noise_gating(uint8_t *buf, uint32_t len)
{
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    bool mute = true;
    bool set = false;
    uint32_t i;
    int16_t *samp = (int16_t *)buf;

    struct aud_mute_ctrl *c = to_mute_ctrl();
    //struct aud_stream_prop *prop = to_stream_prop();

    for(i = 0; i < len / 2; i++) {
        if (ABS(samp[i]) >= NOISE_GATING_THRESH_16BIT) {
            mute = false;
            break;
        }
    }

    if (mute) {
        if ((c->user_map & (1<<CODEC_MUTE_USER_NOISE_GATING)) == 0
                && c->ng_cmd != NOISE_GATING_CMD_MUTE) {
            if (time - c->last_ng_time >= NOISE_GATING_INTERVAL) {
                c->ng_cmd = NOISE_GATING_CMD_MUTE;
                set = true;
            }
        }
    } else {
        if ((c->user_map & (1<<CODEC_MUTE_USER_NOISE_GATING))
                && c->ng_cmd != NOISE_GATING_CMD_UNMUTE) {
            c->ng_cmd = NOISE_GATING_CMD_UNMUTE;
            c->last_ng_time = time;
            set = true;
        }
    }
    if (set) {
        enqueue_unique_cmd_2(AUDIO_CMD_NOISE_GATING);
           AUD_TRACE(7, "[%u] %s: mute", time, __func__);
    }
}
#endif

uint32_t audio_playback_stream_handler(uint8_t *buf, uint32_t len)
{
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());

#ifdef NOISE_GATING
    audio_stream_process_noise_gating(buf, len);
#endif
    AUD_TRACE(7, "[%u] %s: buf=%p len=%u", time, __func__, buf, len);

    return 0;
}

static const float pos_kd = 0.5;
static const float pos_kp = 1.0;
static int last_pos_diff;
static uint32_t play_buf_len;
static bool first_check;
static int pos_diff_avg;
static uint8_t pos_avg_cnt;

static int normalize_diff_value(int diff, uint32_t size)
{
    if (diff > 0) {
        if (diff >= size / 2) {
            diff -= size;
        }
    } else if (diff < 0) {
        if (-diff > size / 2) {
            diff += size;
        }
    }

    return diff;
}

static int get_diff_value(int a, int b, uint32_t size)
{
    int diff = a - b;

    diff = normalize_diff_value(diff, size);

    return diff;
}

static int extend_diff_value(int sign, int avg, int diff, uint32_t size)
{
    int i_size = size;
    int limit;

    if (sign > 0) {
        limit = avg - i_size / 2;
        if (diff < limit) {
            diff += size;
        }
    } else if (sign < 0) {
        limit = avg + i_size / 2;
        if (diff >= limit) {
            diff -= size;
        }
    }

    return diff;
}

uint32_t audio_capture_stream_handler(uint8_t *buf, uint32_t len)
{
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    int16_t *p;
    uint16_t max = 0;

    uint32_t lock;
    int codec_pos, i2s_pos;
    int pos_diff, diff_to_best, diff_to_last;
    float factor;

    lock = int_lock();
    codec_pos = af_stream_get_cur_dma_pos(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    i2s_pos = af_stream_get_cur_dma_pos(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    int_unlock(lock);

    if (codec_pos >= 0 && i2s_pos >= 0) {
        pos_diff = get_diff_value(codec_pos, i2s_pos, play_buf_len);
        if (pos_avg_cnt == 0) {
            pos_diff_avg = pos_diff;
        } else {
            int avg = pos_diff_avg / pos_avg_cnt;
            int ex_diff = extend_diff_value(pos_diff_avg, avg, pos_diff, play_buf_len);
            pos_diff_avg += ex_diff;
        }
        pos_avg_cnt++;
        if (pos_avg_cnt >= 10) {
            pos_diff_avg /= pos_avg_cnt;
            pos_diff_avg = normalize_diff_value(pos_diff_avg, play_buf_len);
            if (first_check) {
                first_check = 0;
                last_pos_diff = pos_diff_avg;
            }
            diff_to_best = get_diff_value(pos_diff_avg, play_buf_len / 2, play_buf_len);
            diff_to_last = get_diff_value(pos_diff_avg, last_pos_diff, play_buf_len);
            factor = (diff_to_best * pos_kp + diff_to_last * pos_kd) * 0.0000001;
            //TRACE(5,"to_best=%5d to_last=%5d factor=%8d pos=%4d/%4d", diff_to_best, diff_to_last, (int)(factor * 1000000 * 1000), codec_pos, i2s_pos);
            if (factor > 0.000010) {
                //factor = 0.000010;
            } else if (factor < -0.000010) {
                //factor = -0.000010;
            }
            //hal_codec_tune_resample_ppm(factor);
            last_pos_diff = pos_diff_avg;
            pos_avg_cnt = 0;
            pos_diff_avg = 0;
        }
    } else {
        pos_avg_cnt = 0;
        pos_diff_avg = 0;
    }

    p = (int16_t *)buf;
    for (int i = 0; i < len / 2; i++) {
        if (max < ABS(*p)) {
            max = ABS(*p);
        }
        ++p;
    }

#if 0
    static unsigned int cap_cc  = 0;
    cap_cc++;
    if (cap_cc % 1000 == 0) {
        buf[len/2] = 0x88;
        AUD_TRACE(6, "[%u] %s: buf=%p len=%u max=0x%04X, cap_cc=%d", time, __func__, buf, len, max, cap_cc);
    }
#endif
    AUD_TRACE(6, "[%u] %s: buf=%p len=%u max=0x%04X", time, __func__, buf, len, max);
    return 0;
}

int audio_engine_start_play(uint8_t *buf, uint32_t len)
{
    uint32_t ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    AUD_TRACE(1, "%s", __func__);

    i2s_clock_enable(1);

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    play_buf_len = len;
    first_check  = 1;
    pos_avg_cnt  = 0;
    pos_diff_avg = 0;
//    hal_codec_reset_resample_coef();

    stream_cfg.bits        = AUD_BITS_16;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = AUD_SAMPRATE_48000;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = TGT_VOLUME_LEVEL_MAX;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = audio_playback_stream_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(AUD_ENG_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = AUD_BITS_16;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.sample_rate = AUD_SAMPRATE_48000;
#ifdef I2S_MASTER
    stream_cfg.device      = AUD_STREAM_USE_I2S0_MASTER;
#else
    stream_cfg.device      = AUD_STREAM_USE_I2S0_SLAVE;
#endif
    stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
    stream_cfg.io_path     = AUD_IO_PATH_NULL;
    stream_cfg.handler     = audio_capture_stream_handler;
    stream_cfg.data_ptr    = buf;
    stream_cfg.data_size   = len;

    ret = af_stream_open(AUD_ENG_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open capture failed: %d", ret);

#if !defined(USE_PLL)
    i2s_clock_update_divider(I2S_CLK_DIV);
#endif

    ret = af_stream_start(AUD_ENG_STREAM_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

    osDelay(3);

    ret = af_stream_start(AUD_ENG_STREAM_ID, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start capture failed: %d", ret);

    AUD_TRACE(1, "%s done %d", __func__, ret);

#if 1
    //hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_26M);
    //AUD_TRACE(1, "CPU freq: %u", hal_sys_timer_calc_cpu_freq(5,0));
#endif
    return ret;
}

int audio_engine_stop_play(void)
{
    int ret = 0;

    AUD_TRACE(1, "%s", __func__);

    ret = af_stream_stop(AUD_ENG_STREAM_ID, AUD_STREAM_PLAYBACK);
    ret += af_stream_close(AUD_ENG_STREAM_ID, AUD_STREAM_PLAYBACK);
    ret += af_stream_stop(AUD_ENG_STREAM_ID, AUD_STREAM_CAPTURE);
    ret += af_stream_close(AUD_ENG_STREAM_ID, AUD_STREAM_CAPTURE);

    i2s_clock_enable(0);

    AUD_TRACE(1, "%s done %d", __func__, ret);

    return ret;
}

static int usb_audio_cmd_start_play(void)
{
    struct aud_engine_ctrl *c = to_engine_ctrl();
    struct aud_engine_cfg *cfg = to_engine_cfg();

    if (!c->started) {
        int r = audio_engine_start_play(cfg->plybuf, cfg->plybuf_size);
        if (r) {
            return r;
        }
        c->started = 1;
    }
    return 0;
}

static int usb_audio_cmd_stop_play(void)
{
    struct aud_engine_ctrl *c = to_engine_ctrl();

    if (c->started) {
        int r = audio_engine_stop_play();
        if (r) {
            return r;
        }
        c->started = 0;
    }
    return 0;
}

int audio_engine_playback_started(void)
{
    struct aud_engine_ctrl *c = to_engine_ctrl();

    return c->started;
}

#ifdef NOISE_GATING
static void usb_audio_codec_mute(enum AUD_STREAM_ID_T id, enum CODEC_MUTE_USER_T user, uint8_t *map)
{
    TRACE(0, "%s: user=%d map=0x%02X", __FUNCTION__, user, *map);

    if (user >= CODEC_MUTE_USER_QTY || *map == 0) {
        af_stream_mute(id, AUD_STREAM_PLAYBACK, true);
    }
    if (user < CODEC_MUTE_USER_QTY) {
        *map = (*map) | (1 << user);
    }
}

static void usb_audio_codec_unmute(enum AUD_STREAM_ID_T id, enum CODEC_MUTE_USER_T user, uint8_t *map)
{
    uint8_t old_map;

    STATIC_ASSERT(sizeof(old_map) * 8 >= CODEC_MUTE_USER_QTY, "old_map size too small");

    AUD_TRACE(0, "%s: user=%d map=0x%02X", __FUNCTION__, user, *map);

    old_map = *map;

    if (user < CODEC_MUTE_USER_QTY) {
        *map = *map & (~(1 << user));
    }
    if (user >= CODEC_MUTE_USER_QTY || (old_map && (*map == 0))) {
        af_stream_mute(id, AUD_STREAM_PLAYBACK, false);
    }
}

static int usb_audio_cmd_noise_gating(void)
{
    uint32_t lock;
    uint8_t user_map;
    enum NOISE_GATING_CMD_T cmd;
    struct aud_mute_ctrl *ctrl = to_mute_ctrl();

    lock = int_lock();
    user_map = ctrl->user_map;
    cmd = ctrl->ng_cmd;
    ctrl->ng_cmd = NOISE_GATING_CMD_NULL;
    int_unlock(lock);

    AUD_TRACE(0, "%s: cmd=%d map=0x%02X", __FUNCTION__, cmd, user_map);

    if (cmd == NOISE_GATING_CMD_MUTE) {
        if ((user_map & (1 << CODEC_MUTE_USER_NOISE_GATING)) == 0) {
            usb_audio_codec_mute(AUD_ENG_STREAM_ID, CODEC_MUTE_USER_NOISE_GATING, &user_map);
        }
    } else if (cmd == NOISE_GATING_CMD_UNMUTE) {
        if (user_map & (1 << CODEC_MUTE_USER_NOISE_GATING)) {
            usb_audio_codec_unmute(AUD_ENG_STREAM_ID, CODEC_MUTE_USER_NOISE_GATING, &user_map);
        }
    }
    ctrl->user_map = user_map;
    return 0;
}
#endif

#ifdef AUDIO_ENG_VAD_EN
int audio_engine_vad_start(void);
int audio_engine_vad_stop(void);
#endif

int usb_audio_cmd_wakeup(int cmd, uint32_t arg)
{
    //TODO: set gpio pin 1 or 0 ?
    return 0;
}

static int audio_engine_exec_cmd(enum AUDIO_CMD_T cmd, uint8_t arg, uint8_t seq)
{
    int ret = 0;

    AUD_TRACE(2, "%s: seq=%d,cmd=%d,arg=%d", __func__, seq, cmd, arg);

    switch(cmd) {
    case AUDIO_CMD_START_PLAY:
        ret = usb_audio_cmd_start_play();
        break;
    case AUDIO_CMD_STOP_PLAY:
        ret = usb_audio_cmd_stop_play();
        break;
#ifdef NOISE_GATING
    case AUDIO_CMD_NOISE_GATING:
        ret = usb_audio_cmd_noise_gating();
        break;
#endif
    case AUDIO_CMD_SET_VOLUME:
        break;
    case AUDIO_CMD_MUTE_CTRL:
        break;
    case AUDIO_CMD_ANC_CTRL:
        break;
#ifdef AUDIO_ENG_VAD_EN
    case AUDIO_CMD_VAD_START:
        ret = audio_engine_vad_start();
        break;
    case AUDIO_CMD_VAD_STOP:
        ret = audio_engine_vad_stop();
        break;
#endif
    case AUDIO_CMD_WAKEUP_HOST:
        ret = usb_audio_cmd_wakeup(cmd, arg);
        break;
    case AUDIO_CMD_SET_RATE:
        break;
    case AUDIO_CMD_RESET_CODEC:
        break;
    case TEST_CMD_PERF_TEST_POWER:
        break;
    case TEST_CMD_PA_ON_OFF:
        break;
    default:
        break;
    }
    if (ret) {
        AUD_TRACE(1, "%s: fail cmd=%d,arg=%d", __func__, cmd, arg);
    }
    return ret;
}

static int audio_engine_get_cmd(enum AUDIO_CMD_T *cmd, uint8_t *arg, uint8_t *seq)
{
    int r;
    uint32_t data=0;
    struct aud_engine_ctrl *c = to_engine_ctrl();

    r = safe_queue_get(&c->cmd_queue, &data);

    if (!r) {
        enum AUDIO_CMD_T c;
        uint8_t a, s;

        c = EXTRACT_CMD(data);
        a = EXTRACT_ARG(data);
        s = EXTRACT_CMD(data);

        *cmd = c;
        *arg = a;
        *seq = s;

        AUD_TRACE(2, "%s: seq=%d,cmd=%d,arg=%d", __func__, *seq, *cmd, *arg);
        return 1;
    }
    return 0;
}

void audio_engine_base_init(struct aud_engine_property *p, struct aud_engine_cfg *cfg)
{
    struct aud_engine_ctrl *c = ptr_to_engine_ctrl(p);

    p->engine_cfg = *cfg;

    safe_queue_init(&c->cmd_queue, c->cmd_list, CMD_LIST_SIZE);
}

void audio_engine_cmd_run(void)
{
    int success = 0;

    do {
        enum AUDIO_CMD_T cmd;
        uint8_t seq = 0, arg = 0;

        success = audio_engine_get_cmd(&cmd, &arg, &seq);
        if (success) {
            audio_engine_exec_cmd(cmd, arg, seq);
        }
    } while(success);
}

#if 0
extern uint32_t gbl_i2s_mode;

void audio_engine_i2s_data_cleaner(void)
{
    static uint32_t bad_cnt = 0;

    if (gbl_i2s_mode == 2) {
        uint32_t ldata = *(volatile uint32_t *)0x40000020;
        uint32_t rdata = *(volatile uint32_t *)0x40000024;

        if ((ldata == 0x1 || ldata == 0xffff) || (rdata == 0x1 || rdata == 0xffff)) {
            bad_cnt++;
        } else {
            bad_cnt=0;
        }
        if (bad_cnt > 100) {
            struct aud_engine_cfg *cfg = to_engine_cfg();
            memset(cfg->plybuf, 0x0, cfg->plybuf_size);
            AUD_TRACE(1, "i2s data clear");
        }
    }
}
#endif

void audio_engine_key_event(uint32_t code, uint32_t event)
{
#if 0
    struct aud_key_ctrl *c = to_key_ctrl();

    AUD_TRACE(1, "%s: code=%x, event=%x", __func__, code, event);

    if ((code == HAL_KEY_CODE_FN10) && (event == HAL_KEY_EVENT_CLICK)) {
        if (c->ng == 1) {
            enqueue_unique_cmd_2(AUDIO_CMD_NOISE_GATING);
            c->ng = 0;
        }
    }
#endif
}

void audio_engine_clock_init(void)
{
#if defined(AUDIO_ENG_VAD_EN) && defined(USE_CYB_LIB)
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_104M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_26M);
#endif
    // AUD_TRACE(1, "CPU freq: %u", hal_sys_timer_calc_cpu_freq(5,0));
}

#ifdef AUDIO_ENG_TST_EN
void audio_engine_test_start(void)
{
    usb_audio_cmd_start_play();
}
#endif

//////////////////////////////// VAD Driver /////////////////////////
#ifdef AUDIO_ENG_VAD_EN
int audio_engine_vad_init(struct aud_engine_property *p, struct aud_engine_cfg *cfg)
{
    struct aud_vad_device *d;

    d = audio_engine_get_vad(AUD_VAD_ID_0);
    if (!d) {
        return -1;
    }
    p->private_vad = (void *)d;

    if (d->driver->init) {
        d->driver->init();
    }
    return 0;
}

int audio_engine_vad_is_running(void)
{
    struct aud_vad_device *vad = (struct aud_vad_device *)to_vad_dev();

    return vad->driver->cntl(AUD_VAD_CMD_GET_STATE, NULL);
}

int audio_engine_vad_start(void)
{
    struct aud_vad_device *vad = (struct aud_vad_device *)to_vad_dev();

    return vad->driver->cntl(AUD_VAD_CMD_START_RUN, NULL);
}

int audio_engine_vad_stop(void)
{
    struct aud_vad_device *vad = (struct aud_vad_device *)to_vad_dev();

    return vad->driver->cntl(AUD_VAD_CMD_STOP_RUN, NULL);
}

void audio_engine_vad_run()
{
    struct aud_vad_device *d = (struct aud_vad_device *)to_vad_dev();

    if (d && d->driver->run) {
        d->driver->run();
    }
}
#endif

//////////////////////////////// MBox Driver /////////////////////////
int audio_engine_mbox_init(struct aud_engine_property *p,
        struct aud_engine_cfg *cfg)
{
    return 0;
}

void audio_engine_mbox_reader(void)
{
}

void audio_engine_monitor(void)
{
    if(audio_engine_playback_started()) {
#ifdef AUDIO_ENG_VAD_EN
        if (audio_engine_vad_is_running()) {
            audio_engine_vad_stop();
        }
#endif
    }
    audio_engine_mbox_reader();
}

//////////////////////////////// Apps /////////////////////////
int audio_engine_app_init(struct aud_engine_cfg *cfg)
{
    int r = 0;
    struct aud_engine_property *p;

    if (!cfg) {
        return -1;
    }
    p = to_engine_prop();
    memset(p, 0x0, sizeof(struct aud_engine_property));

    audio_engine_clock_init();

    audio_engine_base_init(p, cfg);
    audio_engine_mbox_init(p, cfg);
#ifdef AUDIO_ENG_VAD_EN
    audio_engine_vad_init(p, cfg);
    audio_engine_cmd_enqueue(AUDIO_CMD_VAD_START, 0);
#endif

#ifdef AUDIO_ENG_TST_EN
    audio_engine_test_start();
#endif

    p->inited = 1;
    AUD_TRACE(0, "%s: done", __func__);
    return r;
}

void audio_engine_app_loop(void)
{
    struct aud_engine_property *p = to_engine_prop();

    if (!p->inited) {
        return;
    }
    audio_engine_monitor();

    audio_engine_cmd_run();
#ifdef AUDIO_ENG_VAD_EN
    audio_engine_vad_run();
#endif
//    audio_engine_i2s_data_cleaner();
}
