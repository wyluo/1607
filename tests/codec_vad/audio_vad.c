#include "cmsis.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_gpio.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hwtimer_list.h"
#include "audioflinger.h"
#include "audio_engine.h"
#include "audio_itf.h"
#include "audio_vad.h"
#include "safe_queue.h"

#define VAD_USED_SENSOR_ID (TIM_SENSOR_ID)
//#define VAD_USED_SENSOR_ID (GS_ADXL345_ID)

#define ADDA_LOOP_TEST

//#define VAD_CODEC_STREAM_EN
//#define VAD_SENSOR_STREAM_EN
#define VAD_TEST_STREAM_EN

#define VAD_TIMER_PERIOD_MS (10000)

static struct aud_vad_ctrl aud_vadctrl;

#define to_vad_ctrl() ((struct aud_vad_ctrl *)&(aud_vadctrl))

void vad_recognizer_enable(void);
void vad_recognizer_disable(void);
void vad_recognizer_listen(uint8_t *buf, uint32_t len);
int vad_recognizer_voice_trigger(void);
int vad_recognizer_voice_process(void);
void vad_recognizer_state_reset(void);

int vad_sensor_stream_type(void);
void vad_sensor_enable(void);
void vad_sensor_disable(void);

void vad_codec_voice_trigger(uint8_t *buf, uint32_t len)
{
    uint32_t i;
    struct aud_vad_ctrl *c = to_vad_ctrl();
    int16_t *samp = (int16_t *)buf;
    int16_t level;

    if (c->cur_state == AUD_VAD_STATE_ACTIVE) {
        level = c->thres_low;
    } else {
        level = c->thres_high;
    }
    c->cmd.trigger_lock = 1;
    for(i = 0; i < len / 2; i++) {
        if (ABS(samp[i]) >= level) {
            c->cmd.trigger = 1;
            //AUD_TRACE(1, "voice triggered, level=%d", level);
            break;
        }
    }
    c->cmd.trigger_lock = 0;
}

//////////////////////// CODEC Stream Driver ////////////////////////
#define ADDA_SAMPLE_RATE                16000
#define ADDA_SAMPLE_SIZE                2

#define ADDA_PLAYBACK_CHAN              2
#define ADDA_CAPTURE_CHAN               2

#define RATE_TO_SIZE(n)                 (((n) + (1000 - 1)) / 1000)

#define ADDA_PLAYBACK_FRAME_SIZE        (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_PLAYBACK_CHAN)
#define ADDA_CAPTURE_FRAME_SIZE         (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_CAPTURE_CHAN)

#define PLAYBACK_FRAME_NUM              4
#define CAPTURE_FRAME_NUM               8

#define ADDA_NON_EXP_ALIGN(val, exp)    (((val) + ((exp) - 1)) / (exp) * (exp))
#define BUFF_ALIGN                      (4 * 4)

#define PLAYBACK_SIZE                   ADDA_NON_EXP_ALIGN(ADDA_PLAYBACK_FRAME_SIZE * PLAYBACK_FRAME_NUM, BUFF_ALIGN)
#define CAPTURE_SIZE                    ADDA_NON_EXP_ALIGN(ADDA_CAPTURE_FRAME_SIZE * CAPTURE_FRAME_NUM, BUFF_ALIGN)

#define ALIGNED4                        ALIGNED(4)

static uint8_t ALIGNED4 adda_playback_buf[PLAYBACK_SIZE];
static uint8_t ALIGNED4 adda_capture_buf[CAPTURE_SIZE];

static uint32_t cap_rpos;
static uint32_t cap_wpos;

static enum AUD_BITS_T sample_size_to_enum(uint32_t size)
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

static enum AUD_CHANNEL_NUM_T chan_num_to_enum(uint32_t num)
{
    if (num == 2) {
        return AUD_CHANNEL_NUM_2;
    } else if (num == 1) {
        return AUD_CHANNEL_NUM_1;
    } else {
        ASSERT(false, "%s: Invalid channel num: %u", __FUNCTION__, num);
    }

    return 0;
}

void vad_codec_stream_loopback(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time;

    cur_time = hal_sys_timer_get();

    cap_wpos += len;
    if (cap_wpos >= sizeof(adda_capture_buf)) {
        cap_wpos = 0;
    }

    AUD_TRACE(6, "[%X] capture : len=% 4u wpos=% 4u rpos=% 4u", cur_time, len, cap_wpos, cap_rpos);
}

static uint32_t vad_codec_playback_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time;
    int16_t *src;
    int16_t *dst;
    int16_t *src_end;
    int16_t *dst_end;
    uint32_t avail;

    cur_time = hal_sys_timer_get();

    if (cap_wpos >= cap_rpos) {
        avail = cap_wpos - cap_rpos;
    } else {
        avail = sizeof(adda_capture_buf) + cap_wpos - cap_rpos;
    }

    if (avail * ADDA_PLAYBACK_CHAN / ADDA_CAPTURE_CHAN >= len) {
        src = (int16_t *)(adda_capture_buf + cap_rpos);
        src_end = (int16_t *)(adda_capture_buf + sizeof(adda_capture_buf));
        dst = (int16_t *)buf;
        dst_end = (int16_t *)(buf + len);

        while (dst < dst_end) {
            *dst++ = *src++;
            if (src == src_end) {
                src = (int16_t *)adda_capture_buf;
            }
#if (ADDA_PLAYBACK_CHAN == 2) && (ADDA_CAPTURE_CHAN == 1)
            *dst = *(dst - 1);
            dst++;
#endif
        }

        cap_rpos = (uint32_t)src - (uint32_t)adda_capture_buf;
    } else {
        memset(buf, 0, len);
    }

    AUD_TRACE(7,"[%X] playback: len=% 4u wpos=% 4u rpos=% 4u avail=% 4u",
            cur_time, len, cap_wpos, cap_rpos, avail);
    return 0;
}

static uint32_t vad_codec_capture_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time, end_time;

    cur_time = hal_sys_timer_get();

#ifdef ADDA_LOOP_TEST
    vad_codec_stream_loopback(buf, len);
#endif
    //vad_codec_voice_trigger(buf, len);
    vad_recognizer_listen(buf, len);

    end_time = hal_sys_timer_get();
    AUD_TRACE(6, "[%8X-%8X] capture: buf=%08x,len=%d", cur_time, end_time, (uint32_t)buf, len);
    return 0;
}

void vad_codec_stream_open(int stream_id, uint8_t *buf, uint32_t len)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    //hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_26M);

    memset(&stream_cfg, 0, sizeof(stream_cfg));
    if (stream_id == VAD_STREAM_PLAYBACK) {
        stream_cfg.bits        = sample_size_to_enum(ADDA_SAMPLE_SIZE);
        stream_cfg.channel_num = chan_num_to_enum(ADDA_PLAYBACK_CHAN);
        stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = 15;
        stream_cfg.handler     = vad_codec_playback_data_handler;
        stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.data_ptr    = adda_playback_buf;
        stream_cfg.data_size   = sizeof(adda_playback_buf);
        ret = af_stream_open(AUD_VAD_PLY_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

        AUD_TRACE(0, "%s: playback sample_rate: %d, bits = %d", __func__,
            stream_cfg.sample_rate, stream_cfg.bits);
    } else {
        stream_cfg.bits        = sample_size_to_enum(ADDA_SAMPLE_SIZE);
        stream_cfg.channel_num = chan_num_to_enum(ADDA_PLAYBACK_CHAN);
        stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = 15;
        stream_cfg.handler     = vad_codec_capture_data_handler;
        stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.data_ptr    = adda_capture_buf;
        stream_cfg.data_size   = sizeof(adda_capture_buf);
        ret = af_stream_open(AUD_VAD_CAP_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open catpure failed: %d", ret);

        AUD_TRACE(0, "[%s] capture sample_rate: %d, bits = %d", __func__,
            stream_cfg.sample_rate, stream_cfg.bits);
    }
}

void vad_codec_stream_start(int stream_id)
{
    int ret;

    if (stream_id == VAD_STREAM_PLAYBACK) {
        ret = af_stream_start(AUD_VAD_PLY_STREAM_ID, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);
    } else {
        ret = af_stream_start(AUD_VAD_CAP_STREAM_ID, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_start catpure failed: %d", ret);
    }
}

void vad_codec_stream_stop(int stream_id)
{
    if (stream_id == VAD_STREAM_CAPTURE) {
        af_stream_stop(AUD_VAD_CAP_STREAM_ID, AUD_STREAM_CAPTURE);
    } else {
           af_stream_stop(AUD_VAD_PLY_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
//    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_32K);
}

void vad_codec_stream_close(int stream_id)
{
    if (stream_id == VAD_STREAM_CAPTURE) {
        af_stream_close(AUD_VAD_CAP_STREAM_ID, AUD_STREAM_CAPTURE);
    } else {
        af_stream_close(AUD_VAD_PLY_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
}

//////////////////////// Sensor Stream Driver ////////////////////////
void vad_sensor_stream_open(int stream_id, uint8_t *buf, uint32_t len)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    switch(c->sensor->id) {
    case GS_ADXL345_ID:
    case TIM_SENSOR_ID:
        vad_codec_stream_open(stream_id, buf, len);
        break;
    default:
        break;
    }
}

void vad_sensor_stream_start(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    switch(c->sensor->id) {
    case GS_ADXL345_ID:
    case TIM_SENSOR_ID:
        vad_codec_stream_start(stream_id);
        break;
    default:
        break;
    }
}

void vad_sensor_stream_stop(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    switch(c->sensor->id) {
    case GS_ADXL345_ID:
    case TIM_SENSOR_ID:
        vad_codec_stream_stop(stream_id);
        break;
    default:
        break;
    }
}

void vad_sensor_stream_close(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    switch(c->sensor->id) {
    case GS_ADXL345_ID:
    case TIM_SENSOR_ID:
        vad_codec_stream_close(stream_id);
        break;
    default:
        break;
    }
}

//////////////////////// Timer Driver ////////////////////////
static void vad_timer_callback(void *param)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if (c->cmd.timer_start) {
        c->cmd.timer_ping = 1;
        //AUD_TRACE(1, "%s: ping, %d", __func__, c->timer_cycle);
    }
}

static int vad_timer_fired(struct aud_vad_ctrl *c)
{
    return c->cmd.timer_ping;
}

static int vad_timer_start(struct aud_vad_ctrl *c)
{
    //AUD_TRACE(1, "%s", __func__);

    if (!c->cmd.timer_start) {
        if (!c->timer) {
            c->timer = hwtimer_alloc(vad_timer_callback, NULL);
            if (!c->timer) {
                return -1;
            }
        }
        if (c->timer_cycle == 0) {
            c->timer_cycle = 0xffffffff;
        }
        c->cmd.timer_start = 1;
        c->cmd.timer_ping  = 0;
        hwtimer_start(c->timer, MS_TO_TICKS(c->timer_cycle));
    }
    return 0;
}

static int vad_timer_stop(struct aud_vad_ctrl *c)
{
    //AUD_TRACE(1, "%s", __func__);

    if (c->cmd.timer_start) {
        if (c->timer) {
            hwtimer_stop(c->timer);
        }
        c->cmd.timer_start = 0;
    }
    return 0;
}

//////////////////////// VAD Stream Driver ////////////////////////
int vad_stream_open(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    struct aud_vad_stream *ps;

    AUD_TRACE(1, "%s: %d", __func__, stream_id);

    ps = &c->stream[stream_id];

    if (ps->type == VAD_STREAM_CODEC_PLAYBACK
        || ps->type == VAD_STREAM_CODEC_CAPTURE) {
        vad_codec_stream_open(stream_id, ps->buf, ps->len);
    } else {
        vad_sensor_stream_open(stream_id, ps->buf, ps->len);
    }
    return 0;
}

int vad_stream_start(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    struct aud_vad_stream *ps;

    AUD_TRACE(1, "%s: %d", __func__, stream_id);

    ps = &c->stream[stream_id];

    if (ps->type == VAD_STREAM_CODEC_PLAYBACK
        || ps->type == VAD_STREAM_CODEC_CAPTURE) {
        vad_codec_stream_start(stream_id);
    } else {
        vad_sensor_stream_start(stream_id);
    }
    return 0;
}

int vad_stream_stop(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    struct aud_vad_stream *ps;

    AUD_TRACE(1, "%s: %d", __func__, stream_id);

    ps = &c->stream[stream_id];

    if (ps->type == VAD_STREAM_CODEC_PLAYBACK
        || ps->type == VAD_STREAM_CODEC_CAPTURE) {
        vad_codec_stream_stop(stream_id);
    } else {
        vad_sensor_stream_stop(stream_id);
    }
    return 0;
}

int vad_stream_close(int stream_id)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    struct aud_vad_stream *ps;

    AUD_TRACE(1, "%s", __func__);

    ps = &c->stream[stream_id];

    if (ps->type == VAD_STREAM_CODEC_PLAYBACK
        || ps->type == VAD_STREAM_CODEC_CAPTURE) {
        vad_codec_stream_close(stream_id);
    } else {
        vad_sensor_stream_close(stream_id);
    }
    return 0;
}

//////////////////////// VAD Core ////////////////////////
static enum AUD_VAD_STATE vad_process_active_state(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    enum AUD_VAD_STATE state = AUD_VAD_STATE_ACTIVE;

//    AUD_TRACE(1, "%s", __func__);

    if (!c->cmd.init) {
        return AUD_VAD_STATE_INACTIVE;
    }

    if (vad_recognizer_voice_trigger()) {
        // vad triggered, stop timer
        if (c->cmd.timer_start) {
            vad_timer_stop(c);
        }
        //process voice
        vad_recognizer_voice_process();
    } else {
        // vad isn't triggered, if start timer
        if (!c->cmd.timer_start) {
            vad_timer_start(c);
        }
        // vad isn't triggered and timer fired, then goto inactive state
        if (vad_timer_fired(c)) {
            vad_timer_stop(c);
            vad_stream_stop(AUD_STREAM_CAPTURE);
            vad_stream_stop(AUD_STREAM_PLAYBACK);
            vad_stream_close(AUD_STREAM_CAPTURE);
            vad_stream_close(AUD_STREAM_PLAYBACK);
            vad_recognizer_disable();
            vad_sensor_enable();
            state = AUD_VAD_STATE_INACTIVE;
        }
    }
    return state;
}

void vad_set_active(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->cmd.active = 1;
}

static enum AUD_VAD_STATE vad_process_inactive_state(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    enum AUD_VAD_STATE state = AUD_VAD_STATE_INACTIVE;

//    AUD_TRACE(1, "%s", __func__);

    if (!c->cmd.init) {
        return AUD_VAD_STATE_INACTIVE;
    }
    if (c->cmd.active) {
        c->cmd.active = 0;
        state = AUD_VAD_STATE_ACTIVE;
    }
    return state;
}

static enum AUD_VAD_STATE vad_process_halt_state(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    enum AUD_VAD_STATE state = AUD_VAD_STATE_HALT;

//    AUD_TRACE(1, "%s", __func__);

    if (!c->cmd.init) {
        return AUD_VAD_STATE_HALT;
    }
    if (c->cmd.active) {
        c->cmd.active = 0;
    }
    if (c->cmd.timer_start) {
        vad_timer_stop(c);
    }
    vad_recognizer_state_reset();
    vad_stream_stop(AUD_STREAM_CAPTURE);
    vad_stream_stop(AUD_STREAM_PLAYBACK);
    vad_stream_close(AUD_STREAM_CAPTURE);
    vad_stream_close(AUD_STREAM_PLAYBACK);
    if (vad_sensor_stream_type()) {
        vad_sensor_disable();
    }
    return state;
}

void vad_scheduler(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    enum AUD_VAD_STATE new_state, state;

    if (c->cmd.run) {
        int stop = 0;

        do {
            state = c->cur_state;
            switch(state) {
            case AUD_VAD_STATE_ACTIVE:
                new_state = vad_process_active_state();
                break;
            case AUD_VAD_STATE_INACTIVE:
                new_state = vad_process_inactive_state();
                break;
            case AUD_VAD_STATE_HALT:
            default:
                new_state = vad_process_halt_state();
                break;
            }
            if (state == AUD_VAD_STATE_HALT) {
                c->cmd.run = 0;
                break;
            }
            if (new_state != state) {
                c->cur_state = new_state;
                AUD_TRACE(1, "%s, state %d->%d", __func__, state, new_state);
            } else {
                stop = 1;
            }
        } while(!stop);
    }
}

//////////////////////// VAD Recognizer Driver ////////////////////////
void vad_recognizer_state_reset(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->cmd.trigger       = 0;
    c->cmd.trigger_lock  = 0;
    c->cmd.recognize_en  = 0;
    c->cmd.recognize_cmd = 0;
    c->cmd.recognize_cnt = 0;
}

void vad_recognizer_enable(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    c->cmd.recognize_en = 1;
}

void vad_recognizer_disable(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    c->cmd.recognize_en = 0;
}

void vad_recognizer_listen(uint8_t *buf, uint32_t len)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if (!c->cmd.recognize_en) {
        return;
    }
    if (c->recognizer->parse) {
        c->recognizer->parse(buf, len);
    }
//    AUD_TRACE(1, "%s: buf=%08x,len=%d", __func__, (uint32_t)buf, len);
}

int vad_recognizer_voice_trigger(void)
{
    int trigger = 0;
    uint32_t lock;
    struct aud_vad_ctrl *c = to_vad_ctrl();

    while(c->cmd.trigger_lock == 1);

    lock = int_lock();
    trigger = c->cmd.trigger;
    if (trigger)
        c->cmd.trigger = 0;
    int_unlock(lock);

//    AUD_TRACE(1, "%s, trigger=%d", __func__, trigger);
    return trigger;
}

int vad_recognizer_voice_process(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    // TODO: to process voice command
    AUD_TRACE(1, "%s $$$$$$$$$$$ VOICE CMD=%d", __func__,c->cmd.recognize_cmd);

    return 0;
}

void vad_recognizer_cmd_handler(int words, int score)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->cmd.recognize_cmd = words;
    c->cmd.trigger = 1;
    c->cmd.recognize_cnt++;
    AUD_TRACE(1, "########## %s ########, words=%d, score=%d, cnt=%d",
        __func__, words, score, c->cmd.recognize_cnt);
}

int vad_recognizer_init(struct aud_vad_ctrl *c)
{
    int r;
    struct aud_voice_recognizer *rec;

    rec = vad_get_recognizer(0);
    c->recognizer = rec;

    if (c->recognizer->init) {
        r = c->recognizer->init(true, vad_recognizer_cmd_handler);
        ASSERT(r==0, "%s failed %d", __func__, r);
    }
    AUD_TRACE(1, "%s done", __func__);
    return 0;
}

/////////////////////////////// VAD Sensor Driver ////////////////////////
int vad_sensor_data_trigger(int16_t *pd, uint32_t len)
{
    int success = 0;
    int16_t max[3], min[3];
    uint32_t i;

    max[0] = pd[0];
    max[1] = pd[1];
    max[2] = pd[2];

    min[0] = pd[0];
    min[1] = pd[1];
    min[2] = pd[2];

    for(i = 3; i < len; i += 3 ) {
        if (pd[i+0] > max[0]) {
            max[0] = pd[i+0];
        }
        if (pd[i+1] > max[1]) {
            max[1] = pd[i+1];
        }
        if (pd[i+2] > max[2]) {
            max[2] = pd[i+2];
        }
        if (pd[i+0] < min[0]) {
            min[0] = pd[i+0];
        }
        if (pd[i+1] < min[1]) {
            min[1] = pd[i+1];
        }
        if (pd[i+2] < min[2]) {
            min[2] = pd[i+2];
        }
    }
    for(i = 0; i < 3; i++) {
        if (ABS(max[i]) - ABS(min[i]) > 100) {
            success = 1;
            break;
        }
    }
    if (success) {
        AUD_TRACE(1, "gs data: max=[%4d, %4d, %4d], min[%4d, %4d, %4d]",
        max[0],max[1],max[2], min[0],min[1],min[2]);
    }

    return success;
}

void vad_sensor_enable(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->sensor->cntl(AUD_SENSOR_CMD_SLEEP_ON,NULL);
    c->sensor->cntl(AUD_SENSOR_CMD_START_RUN,NULL);
}

void vad_sensor_disable(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->sensor->cntl(AUD_SENSOR_CMD_SLEEP_OFF,NULL);
    c->sensor->cntl(AUD_SENSOR_CMD_STOP_RUN, NULL);
}

void vad_sensor_capture_data_handler(uint8_t *buf, uint32_t len)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();
    int16_t *pd = (int16_t *)buf;
    int success = 0;

#if 0
    uint32_t i;
    for(i = 0; i < len; i += 3) {
        AUD_TRACE(1, "gs data: [%4d, %4d, %4d]", pd[i+0], pd[i+1], pd[i+2]);
    }
#endif
    if (c->sensor->id == GS_ADXL345_ID) {
        // check gsensor triggering
        // if gsensor triggered, stop gsensor running
        // enable recognizer
        // open ADC stream for recving data from micphone
        success = vad_sensor_data_trigger(pd, len / 2);
        if (success) {
            vad_sensor_disable();
            vad_set_active();
            vad_recognizer_enable();
            vad_stream_open(VAD_STREAM_PLAYBACK);
            vad_stream_open(VAD_STREAM_CAPTURE);
            vad_stream_start(VAD_STREAM_PLAYBACK);
            vad_stream_start(VAD_STREAM_CAPTURE);
        }
    } else if (c->sensor->id == GS_LIS25BA_ID) {
        //TODO: open TDM stream and save it to memory
    } else if (c->sensor->id == TIM_SENSOR_ID) {
        vad_sensor_disable();
        vad_set_active();
        vad_recognizer_enable();
        vad_stream_open(VAD_STREAM_PLAYBACK);
        vad_stream_open(VAD_STREAM_CAPTURE);
        vad_stream_start(VAD_STREAM_PLAYBACK);
        vad_stream_start(VAD_STREAM_CAPTURE);
    }
}

int vad_sensor_init(struct aud_vad_ctrl *c)
{
    struct aud_sensor_t *s;

    s = audio_sensor_get(VAD_USED_SENSOR_ID);

    if (s->init) {
        s->init(true, vad_sensor_capture_data_handler);
    }
    c->sensor = s;

    AUD_TRACE(1, "%s done", __func__);
    return 0;
}

void vad_sensor_run(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if (c->sensor->run) {
        c->sensor->run();
    }
}

//////////////////////////////////// VAD Driver ///////////////////////////////
void vad_cntl_state_reset(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    c->cmd.run    = 0;
    c->cmd.halt   = 0;
    c->cmd.active = 0;
    c->cmd.timer_ping = 0;
    c->cmd.timer_start = 0;

    c->cur_state  = AUD_VAD_STATE_INACTIVE;
    c->res_state  = AUD_VAD_STATE_INACTIVE;
    c->thres_low   = NOISE_GATING_THRESH_16BIT * 500;
    c->thres_high  = NOISE_GATING_THRESH_16BIT * 1000;
    c->timer_cycle = VAD_TIMER_PERIOD_MS;
}

int vad_sensor_stream_type(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if ((c->stream[VAD_STREAM_CAPTURE].type == VAD_STREAM_SENSOR_CAPTURE)
        ||(c->stream[VAD_STREAM_PLAYBACK].type == VAD_STREAM_SENSOR_PLAYBACK)) {
        return 1;;
    }
    return 0;
}

static int vad_driver_init(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    AUD_TRACE(1, "%s", __func__);

    if (!c->cmd.init) {
        memset((void *)c, 0x0, sizeof(*c));

#if defined(VAD_CODEC_STREAM_EN)
        c->stream[VAD_STREAM_CAPTURE].type  = VAD_STREAM_CODEC_CAPTURE;
        c->stream[VAD_STREAM_CAPTURE].buf   = adda_capture_buf;
        c->stream[VAD_STREAM_CAPTURE].len   = sizeof(adda_capture_buf);
        c->stream[VAD_STREAM_PLAYBACK].type = VAD_STREAM_CODEC_PLAYBACK;
        c->stream[VAD_STREAM_PLAYBACK].buf  = adda_playback_buf;
        c->stream[VAD_STREAM_PLAYBACK].len  = sizeof(adda_playback_buf);
#elif defined(VAD_SENSOR_STREAM_EN)
        c->stream[VAD_STREAM_CAPTURE].type  = VAD_STREAM_SENSOR_CAPTURE;
        c->stream[VAD_STREAM_CAPTURE].buf   = adda_capture_buf;
        c->stream[VAD_STREAM_CAPTURE].len   = sizeof(adda_capture_buf);
        c->stream[VAD_STREAM_PLAYBACK].type = VAD_STREAM_SENSOR_PLAYBACK;
        c->stream[VAD_STREAM_PLAYBACK].buf  = adda_playback_buf;
        c->stream[VAD_STREAM_PLAYBACK].len  = sizeof(adda_playback_buf);
#elif defined(VAD_TEST_STREAM_EN)
        c->stream[VAD_STREAM_CAPTURE].type  = VAD_STREAM_SENSOR_CAPTURE;
        c->stream[VAD_STREAM_CAPTURE].buf   = adda_capture_buf;
        c->stream[VAD_STREAM_CAPTURE].len   = sizeof(adda_capture_buf);
        c->stream[VAD_STREAM_PLAYBACK].type = VAD_STREAM_CODEC_PLAYBACK;
        c->stream[VAD_STREAM_PLAYBACK].buf  = adda_playback_buf;
        c->stream[VAD_STREAM_PLAYBACK].len  = sizeof(adda_playback_buf);
#endif
        c->cmd.init    = 1;
        vad_cntl_state_reset();
        vad_recognizer_state_reset();
        vad_recognizer_init(c);

        if (vad_sensor_stream_type()) {
            vad_sensor_init(c);
        }
    }
    return 0;
}

static int vad_cntl_cmd_stream_open(int open, int stream)
{
    int r = 0;
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if (open == c->stream[stream].open) {
        return 0;
    }
    if (open) {
        r = vad_stream_open(stream);
        r += vad_stream_start(stream);
    } else {
        r = vad_stream_stop(stream);
        r += vad_stream_close(stream);
    }
    if (!r) {
       c->stream[stream].open = 1;
    }
    return r;
}

static int vad_cntl_cmd_halt(int halt)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    AUD_TRACE(1, "%s: halt=%d", __func__, halt);

    if (c->cmd.halt == halt) {
        return 0;
    }

    if (halt) {
        c->res_state = c->cur_state;
        c->cur_state = AUD_VAD_STATE_HALT;
    } else {
        c->cur_state = AUD_VAD_STATE_INACTIVE;
    }
    c->cmd.halt = halt;
    return 0;
}

static int vad_cntl_cmd_run(int run)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    AUD_TRACE(1, "%s: run=%d", __func__, run);

    if (run == c->cmd.run) {
        return 0;
    }

    if (run) {
        vad_cntl_cmd_halt(0);
        if (vad_sensor_stream_type()) {
            vad_sensor_enable();
        } else {
            vad_recognizer_enable();
            vad_cntl_cmd_stream_open(1,0);
            vad_cntl_cmd_stream_open(1,1);
        }
    } else {
        vad_cntl_cmd_halt(1);
        vad_scheduler();
        if (vad_sensor_stream_type()) {
            vad_sensor_disable();
        }
    }
    c->cmd.run = run;
    return 0;
}

static int vad_cntl_cmd_get_state(int s)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    return c->cmd.run;
}

static int vad_driver_cntl(int cmd, uint32_t *arg)
{
    int r = 0;

    switch(cmd) {
    case AUD_VAD_CMD_STREAM_OPEN:
    case AUD_VAD_CMD_STREAM_START:
    {
        int stream;

        if (arg == NULL) {
            return -1;
        }
        stream = arg[0] & 0x1; //stream_id: playback=0, capture=1
        r = vad_cntl_cmd_stream_open(1, stream);
    }
        break;
    case AUD_VAD_CMD_STREAM_CLOSE:
    case AUD_VAD_CMD_STREAM_STOP:
    {
        int stream;

        if (arg == NULL) {
            return -1;
        }
        stream = arg[0] & 0x1; //stream_id: playback=0, capture=1
        r = vad_cntl_cmd_stream_open(0, stream);
    }
        break;
    case AUD_VAD_CMD_START_RUN:
        r = vad_cntl_cmd_run(1);
        break;
    case AUD_VAD_CMD_STOP_RUN:
        r = vad_cntl_cmd_run(0);
        break;
    case AUD_VAD_CMD_GET_STATE:
        r = vad_cntl_cmd_get_state(0);
        break;
    default:
        r = -1;
        break;
    }
    AUD_TRACE(1, "%s: done %d", __func__, r);
    return 0;
}

static void vad_driver_run(void)
{
    struct aud_vad_ctrl *c = to_vad_ctrl();

    if ((c->stream[VAD_STREAM_CAPTURE].type == VAD_STREAM_SENSOR_CAPTURE)
        ||(c->stream[VAD_STREAM_PLAYBACK].type == VAD_STREAM_SENSOR_PLAYBACK)) {
        vad_sensor_run();
    }
    vad_scheduler();
}

static struct aud_vad_driver vad_drv = {
    .data  = (void *)&aud_vadctrl,
    .init  = vad_driver_init,
    .cntl  = vad_driver_cntl,
    .run   = vad_driver_run,
};

static struct aud_vad_device vad_dev = {
    .data = NULL,
    .driver = &vad_drv,
};

struct aud_vad_device *audio_engine_get_vad(enum AUD_VAD_ID id)
{
    return &vad_dev;
}
