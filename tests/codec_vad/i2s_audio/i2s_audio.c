#include <string.h>
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_codec.h"
#include "hal_cmu.h"
#include "hal_aud.h"
#include "hal_sleep.h"
#include "hal_key.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "audioflinger.h"
#include "analog.h"
#include "i2s_audio.h"
#include "i2s_misc.h"
#include "i2s_itf_test.h"
#include "i2s_audio_key.h"
#include "safe_queue.h"
#include "hwtimer_list.h"
#include "aud_wave.h"
#ifdef AUDIO_ANC_FB_MC
#include "audio_mc_stream.h"
#endif

//#define ADDA_DBG

//#define I2S_AUDIO_OPEN_AF

//#define ADC_PERF_TEST_POWER_KEY

//#define I2S_AUDIO_DN_STREAM_TST
//#define I2S_AUDIO_UP_STREAM_TST
//#define I2S_AUDIO_ADDA_LOOP_TST
//#define I2S_AUDIO_RXTX_LOOP_TST

//#define HANDLER_TIME_STAMP_EN

//#define TDM_RAW_DATA_DUMP_EN

#ifdef TDM_RAW_DATA_DUMP_EN
#define TDM_RECV_DUMP_EN
#define TDM_RECV_DUMP_ALL  false
#define TDM_RECV_DUMP_FPOS 0
#define TDM_RECV_DUMP_FNUM 16
#define TDM_RECV_DUMP_MASK 3

#define TDM_SEND_DUMP_EN
#define TDM_SEND_DUMP_ALL  false
#define TDM_SEND_DUMP_FPOS 0
#define TDM_SEND_DUMP_FNUM 16
#define TDM_SEND_DUMP_MASK 0xF

#define CODEC_PLY_DUMP_EN
#define CODEC_PLY_DUMP_ALL  false
#define CODEC_PLY_DUMP_FPOS 0
#define CODEC_PLY_DUMP_FNUM 16
#define CODEC_PLY_DUMP_MASK 3

#define CODEC_CAP_DUMP_EN
#define CODEC_CAP_DUMP_ALL  false
#define CODEC_CAP_DUMP_FPOS 0
#define CODEC_CAP_DUMP_FNUM 16
#define CODEC_CAP_DUMP_MASK 3
#endif

#ifdef I2S_AUDIO_ADDA_LOOP_SPK_1K
#define AUD_WAVE_EN
#endif

#ifdef I2S_AUDIO_SEND_CONST
#ifndef I2S_AUDIO_CONST_DATA_L
#define I2S_AUDIO_CONST_DATA_L (0x1234ABCD) //0xFFFFFFFF
#endif
#ifndef I2S_AUDIO_CONST_DATA_R
#define I2S_AUDIO_CONST_DATA_R (0x567890EF) //0x00000000
#endif
#endif

#ifdef AUD_WAVE_EN
#define AUD_WAVE_BUF_SIZE (48*1024)
static float aud_wave_buf[AUD_WAVE_BUF_SIZE];

typedef struct {
    float *buf;
    uint32_t buf_size;
    uint32_t freq;
    uint32_t samp_rate;
    uint32_t samp_size;
    uint32_t samp_chan;
    uint32_t samp_count;
    uint32_t rpos;
    float amp;
    float swgain;
} aud_wave_t;

static aud_wave_t aud_wave;
#endif

#ifdef PERF_TEST_POWER_KEY
static enum HAL_CODEC_PERF_TEST_POWER_T perft_power_type;
#endif

#ifdef ADC_PERF_TEST_POWER_KEY
enum HAL_CODEC_ADC_PERF_TEST_POWER_T {
    HAL_CODEC_ADC_PERF_TEST_1000MV = 0,
    HAL_CODEC_ADC_PERF_TEST_500MV,
    HAL_CODEC_ADC_PERF_TEST_250MV,
    HAL_CODEC_ADC_PERF_TEST_89MV,
    HAL_CODEC_ADC_PERF_TEST_QTY
};
static enum HAL_CODEC_ADC_PERF_TEST_POWER_T adc_perft_power_type;
#endif

#ifdef PA_ON_OFF_KEY
static bool pa_on_off_muted = false;
#endif

#define INIT_AS_ID   (I2S_AS_UP_CALL|I2S_AS_DN_CALL)

static enum I2S_AUD_STREAM_ID cur_asid = INIT_AS_ID;
static bool adc_24bit_mode = false;
static bool dac_24bit_mode = false;
static bool is_in_call = false;

static struct i2s_aud_stream_info_t i2s_audinfo;
#define to_audinfo() (&i2s_audinfo)

static uint8_t i2s_recv_buf[I2S_RECV_BUF_SIZE];
static uint8_t i2s_send_buf[I2S_SEND_BUF_SIZE];
static uint8_t codec_play_buf[CODEC_PLAY_BUF_SIZE];
static uint8_t codec_cap_buf[CODEC_CAP_BUF_SIZE];
#ifdef AUDIO_ANC_FB_MC
#define CODEC_MC_BUF_SIZE (CODEC_PLAY_BUF_SIZE * 9)
static uint8_t codec_mc_buf[CODEC_MC_BUF_SIZE];
#endif

static volatile int i2s_audio_rs_signal = 0;
static struct aud_eng_rs_ctrl rsctrl;

#define CMD_LIST_SIZE 30
static uint32_t cmd_list[CMD_LIST_SIZE];
static uint32_t cmd_watermark;
static struct SAFE_QUEUE_T cmd_queue;

#define EXTRACT_CMD(d)           ((d) & 0xFF)
#define EXTRACT_SEQ(d)           (((d) >> 8) & 0xFF)
#define EXTRACT_ARG(d)           (((d) >> 16) & 0xFF)
#define MAKE_QUEUE_DATA(c, s, a) (((c) & 0xFF) | ((s) & 0xFF) << 8 | ((a) & 0xFF) << 16)

#define I2S_AUDIO_CPU_WAKE_USER         HAL_CPU_WAKE_LOCK_USER_3

static I2S_AUDIO_ENQUEUE_CMD_CALLBACK enqueue_cmd_cb;

// i2s audio stream handler
struct i2s_aud_stream_handler_t as_handler_list[I2S_AUD_STREAM_HANDLER_NUM];
static int as_handler_cnt = 0;
static int as_handler_num = I2S_AUD_STREAM_HANDLER_NUM;

#define CASE_ENUM(e) case e: return "["#e"]"
static const char *aud_cmd_to_str(enum AUD_CMD_T cmd)
{
    switch (cmd) {
    CASE_ENUM(AUD_CMD_START_PLAY);
    CASE_ENUM(AUD_CMD_STOP_PLAY);
    CASE_ENUM(AUD_CMD_START_CAPTURE);
    CASE_ENUM(AUD_CMD_STOP_CAPTURE);
    CASE_ENUM(AUD_CMD_START_CALL);
    CASE_ENUM(AUD_CMD_STOP_CALL);
    CASE_ENUM(AUD_CMD_SET_VOLUME);
    CASE_ENUM(AUD_CMD_SET_CAP_VOLUME);
    CASE_ENUM(AUD_CMD_MUTE_CTRL);
    CASE_ENUM(AUD_CMD_CAP_MUTE_CTRL);
    CASE_ENUM(AUD_CMD_SET_RECV_RATE);
    CASE_ENUM(AUD_CMD_SET_SEND_RATE);
    CASE_ENUM(AUD_CMD_RESET_CODEC);
    CASE_ENUM(AUD_CMD_NOISE_GATING);
    CASE_ENUM(AUD_CMD_NOISE_REDUCTION);
    CASE_ENUM(AUD_CMD_TUNE_RATE);
    CASE_ENUM(AUD_CMD_PERF_TEST_POWER);
    CASE_ENUM(AUD_CMD_PA_ON_OFF);
    CASE_ENUM(AUD_CMD_ADC_PERF_TEST_POWER);
    CASE_ENUM(AUD_CMD_SWITCH_STREAM_TYPE);
    CASE_ENUM(AUD_CMD_ADDA_LOOP_ON);
    CASE_ENUM(AUD_CMD_ADDA_LOOP_OFF);
    CASE_ENUM(AUD_CMD_ITF_TEST_ON);
    CASE_ENUM(AUD_CMD_ITF_TEST_OFF);
    }
    return "err";
}

static void audio_enqueue_cmd(uint32_t data)
{
    int ret;
    uint32_t mark;

    ret = safe_queue_put(&cmd_queue, data);
    ASSERT(ret == 0 || safe_queue_dump(&cmd_queue), "%s: cmd queue overflow", __FUNCTION__);

    hal_cpu_wake_lock(I2S_AUDIO_CPU_WAKE_USER);

    mark = safe_queue_watermark(&cmd_queue);
    if (mark > cmd_watermark) {
        cmd_watermark = mark;
        TRACE(2,"%s: new watermark %u", __FUNCTION__, mark);
    }
    if (enqueue_cmd_cb) {
        enqueue_cmd_cb(data);
    }
}

void i2s_audio_cmd_enqueue_arg(enum AUD_CMD_T cmd, uint8_t seq, uint8_t arg)
{
    uint32_t last;
    uint32_t cur;
    uint32_t lock;
    bool enqueue = true;

    cur = MAKE_QUEUE_DATA(cmd, seq, arg);

    lock = int_lock();
    if (safe_queue_peek(&cmd_queue, -1, &last) == 0) {
        if (last == cur) {
            enqueue = false;
        }
    }
    int_unlock(lock);

    if (enqueue) {
        audio_enqueue_cmd(cur);
    } else {
        TRACE(2,"%s: Skip duplicate cmd %d", __FUNCTION__, cmd);
    }
}

void i2s_audio_cmd_enqueue(enum AUD_CMD_T cmd)
{
    i2s_audio_cmd_enqueue_arg(cmd, 0, 0);
}

void i2s_audio_setup_enqueue_cmd_callback(I2S_AUDIO_ENQUEUE_CMD_CALLBACK cb)
{
    enqueue_cmd_cb = cb;
}

int i2s_audio_stream_open(enum I2S_AUD_STREAM_ID id);
int i2s_audio_stream_start(enum I2S_AUD_STREAM_ID id);
int i2s_audio_stream_stop(enum I2S_AUD_STREAM_ID id);
int i2s_audio_stream_close(enum I2S_AUD_STREAM_ID id);
bool i2s_codec_adc_24bit_mode(void)
{
    return adc_24bit_mode;
}

bool i2s_codec_dac_24bit_mode(void)
{
    return dac_24bit_mode;
}

HWTIMER_ID i2s_timer;
#define I2S_TIMER_PERIOD 5000
static void timer_timeout(void *param)
{
    AUDLOG("%s:", __func__);
//    hwtimer_start(i2s_timer, MS_TO_TICKS(I2S_TIMER_PERIOD));
}

void i2s_audio_timer_start(void)
{
    AUDLOG("%s:", __func__);

    hwtimer_init();
    i2s_timer = hwtimer_alloc(timer_timeout, 0);
    hwtimer_start(i2s_timer, MS_TO_TICKS(I2S_TIMER_PERIOD));
}

static void i2s_audio_init_stream_handler(void)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;
    int i;

    for(i = 0; i < as_handler_num;i++, l++) {
        memset((void *)l, 0, sizeof(struct i2s_aud_stream_handler_t));
    }
    as_handler_cnt = 0;
    AUDLOG("%s: num=%d", __func__, as_handler_num);
}

int i2s_audio_register_stream_handler(struct i2s_aud_stream_handler_t *h)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;
    int i,k = -1;

    if (as_handler_cnt >= as_handler_num) {
        AUDLOG("%s: failed -1", __func__);
        return -1;
    }
    if (as_handler_cnt > 0) {
        for(i = 0; i < as_handler_num; i++) {
            if (l[i].handler == NULL) {
                k = i;
                break;
            }
        }
        if (k < 0) {
            AUDLOG("%s: failed -2", __func__);
            return -2;
        }
    } else {
        k = 0;
    }
    memcpy((void *)&l[k], (void *)h, sizeof(struct i2s_aud_stream_handler_t));
    as_handler_cnt++;
    AUDLOG("%s: handler[%d]=0x%x, cnt=%d", __func__, k, (int)(h->handler), as_handler_cnt);
    return k;
}

int i2s_audio_deregister_stream_handler(struct i2s_aud_stream_handler_t *h)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;
    int i, k = -1;

    if (as_handler_cnt >= as_handler_num) {
        AUDLOG("%s: failed -1", __func__);
        return -1;
    }
    if (as_handler_cnt > 0) {
        for (i = 0; i < as_handler_num; i++) {
            if (l[i].handler == h->handler) {
                k = i;
                break;
            }
        }
        if (k < 0) {
            AUDLOG("%s: failed -2", __func__);
            return -2;
        }
        memset((void *)&l[k], 0, sizeof(struct i2s_aud_stream_handler_t));
        as_handler_cnt--;
        AUDLOG("%s: handler[%d]=0x%x, cnt=%d", __func__, k, (int)(h->handler), as_handler_cnt);
    }
    return k;
}

int i2s_audio_deregister_stream_handler_by_id(int id)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;

    if (id < 0) {
        AUDLOG("%s: inalid id %d", __func__, id);
        return -1;
    }
    if (as_handler_cnt == 0) {
        AUDLOG("%s:  zero handler", __func__);
        return -2;
    }
    memset((void *)&l[id], 0, sizeof(struct i2s_aud_stream_handler_t));
    as_handler_cnt--;
    AUDLOG("%s: handler[%d]=0x%x, cnt=%d", __func__, id, (int)(l[id].handler), as_handler_cnt);
    return 0;
}

void i2s_audio_disable_stream_handler(int id)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;

    if (id < 0) {
        AUDLOG("%s: inalid id %d", __func__, id);
        return;
    }
    if (l[id].active == true) {
        l[id].active = false;
        AUDLOG("%s: l[%d]=0x%x, is disabled", __func__, id, (int)(l[id].handler));
    }
}

void i2s_audio_enable_stream_handler(int id)
{
    struct i2s_aud_stream_handler_t *l = as_handler_list;

    if (id < 0) {
        AUDLOG("%s: inalid id %d", __func__, id);
        return;
    }
    if (l[id].active == false) {
        l[id].active = true;
        AUDLOG("%s: l[%d]=0x%x, is enabled", __func__, id, (int)(l[id].handler));
    }
}

static uint32_t i2s_audio_handle_stream_data(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len)
{
    uint32_t r = 0;

    if (as_handler_cnt > 0) {
        int i, prio;
        for (prio = AUD_STREAM_PRIO_4; prio >= AUD_STREAM_PRIO_0; prio--) {
            struct i2s_aud_stream_handler_t *l = as_handler_list;
            for (i = 0; i < as_handler_num; i++,l++) {
                if ((l->priority == prio) && (l->type == type)) {
                    if (l->active && l->handler) {
                        r = l->handler(type, buf, len, l->priv);
                    }
                }
            }
        }
    }
    return r;
}

static void i2s_audio_init_test_cmds(void)
{
#ifdef I2S_AUDIO_CALL_INIT_ON
    AUDLOG("%s: call init on", __func__);
    i2s_audio_cmd_enqueue(AUD_CMD_START_CALL);
#endif
#ifdef I2S_AUDIO_PLAY_INIT_ON
    AUDLOG("%s: play init on", __func__);
    i2s_audio_cmd_enqueue(AUD_CMD_START_PLAY);
#endif
#ifdef I2S_AUDIO_RECORD_INIT_ON
    AUDLOG("%s: record init on", __func__);
    i2s_audio_cmd_enqueue(AUD_CMD_START_RECORD);
#endif
}

int i2s_audio_init(bool init)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s:", __func__);

    if (init == c->state.init) {
        AUDLOG("%s: already done", __func__);
        return 0;
    }
    if (init) {
        hal_sysfreq_print_user_freq();
        hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, I2S_AUDIO_SYS_FREQ);
        AUDLOG("sys freq=%d", hal_sys_timer_calc_cpu_freq(5,0));

#ifdef I2S_AUDIO_OPEN_AF
        hal_iomux_set_analog_i2c();
        af_open();
        analog_open();
#endif

        safe_queue_init(&cmd_queue, cmd_list, CMD_LIST_SIZE);
        i2s_audio_init_stream_handler();
#ifdef I2S_AUDIO_KEY
        i2s_audio_key_init();
#endif
        c->ops = audio_codec_sync_ops_get(AUD_CODEC_SYNC_OPS_ID_0);
        ASSERT(c->ops!=NULL,"%s:null sync ops", __func__);
        if (c->ops->codec_sync_init) {
            c->ops->codec_sync_init(true);
        }

        c->state.init = 1;
        c->state.run = 1;

        I2S_AUDIO_DEBUG_INIT(c);
        //i2s_audio_timer_start();
        i2s_audio_init_test_cmds();
    } else {
#ifdef I2S_AUDIO_OPEN_AF
        af_close();
#endif
        if (c->ops->codec_sync_init) {
            c->ops->codec_sync_init(false);
        }
        c->state.init = 0;
        c->state.run = 0;
        hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, HAL_CMU_FREQ_32K);
    }
    AUDLOG("%s: done %d", __func__, init);
    return 0;
}

enum RS_CHECK_SIGNAL_TYPE {
    RS_CHECK_SIG_CLEAR = 0,
    RS_CHECK_SIG_RESTART,
    RS_CHECK_SIG_RESET_UPLINK,
    RS_CHECK_SIG_RESET_DNLINK,
};

#define i2s_audio_rs_check_set_signal(v) (i2s_audio_rs_signal=(v))
#define i2s_audio_rs_check_get_signal()  (i2s_audio_rs_signal)
#define CODEC_CAP_COUNT_ADD(n)   (rsctrl.codec_cap_count  += (n))
#define CODEC_PLAY_COUNT_ADD(n)  (rsctrl.codec_play_count += (n))
#define TDM_RECV_COUNT_ADD(n)    (rsctrl.tdm_recv_count   += (n))
#define TDM_SEND_COUNT_ADD(n)    (rsctrl.tdm_send_count   += (n))
#define CODEC_CAP_COUNT_SET(n)   (rsctrl.codec_cap_count  = (n))
#define CODEC_PLAY_COUNT_SET(n)  (rsctrl.codec_play_count = (n))
#define TDM_RECV_COUNT_SET(n)    (rsctrl.tdm_recv_count   = (n))
#define TDM_SEND_COUNT_SET(n)    (rsctrl.tdm_send_count   = (n))

static void i2s_audio_rs_check_open(enum AUD_RS_CHECK_ID id,
    uint32_t i2s_frm_num, uint32_t codec_frm_num)
{
    struct aud_eng_rs_ctrl *p = &rsctrl;
    uint32_t ratio = i2s_frm_num / codec_frm_num;

    if (id == AUD_RS_CHECK_DNLINK) {
        p->tdm_recv_count = 0;
        p->codec_play_count = 0;
        p->dnlink_max_count = 100;
        p->dnlink_min_count = (ratio+1)*2;
        p->dnlink_err_thresh = 2;
        p->dnlink_frm_ratio = ratio;
        p->state.restart = 0;
        p->state.pending = 0;
        p->state.cause   = 0;
        p->state.dnlink_en = 0;
        AUDLOG("%s: DNLINK: min_count=%d, err_thresh=%d, frm_ratio=%d",
            __func__, p->dnlink_min_count,p->dnlink_err_thresh, p->dnlink_frm_ratio);
    } else {
        p->tdm_send_count = 0;
        p->codec_cap_count = 0;
        p->uplink_max_count = 100;
        p->uplink_min_count = (ratio+1)*2;
        p->uplink_err_thresh = 2;
        p->uplink_frm_ratio = ratio;
        p->state.restart = 0;
        p->state.pending = 0;
        p->state.cause   = 0;
        p->state.uplink_en = 1;
        p->restart_times = 0;
        AUDLOG("%s: UPLINK: min_count=%d, err_thresh=%d, frm_ratio=%d",
            __func__, p->uplink_min_count,p->uplink_err_thresh, p->uplink_frm_ratio);
    }
}

void i2s_audio_rs_check_close(enum AUD_RS_CHECK_ID id)
{
    struct aud_eng_rs_ctrl *p = &rsctrl;

    if (id == AUD_RS_CHECK_UPLINK) {
        p->state.dnlink_en = 0;
    } else {
        p->state.uplink_en = 0;
    }
}

static bool i2s_audio_rs_check_data_handler(enum AUD_RS_CHECK_STREAM_ID id,
        uint8_t *buf, uint32_t len)
{
    struct aud_eng_rs_ctrl *p = &rsctrl;
    uint32_t curtime = TICKS_TO_MS(hal_sys_timer_get());

#ifdef I2S_AUDIO_NO_RS_CHECK
    return true;
#endif
    if (p->restart_times > 0) {
//        return false;
    }
    switch (id) {
    case AUD_RS_CHECK_CODEC_PLAY:
    {
        uint32_t play_cnt, recv_cnt, ratio_cnt, max_cnt;

        if (!p->state.dnlink_en) {
            return false;
        }
        if (p->state.pending) {
            return false;
        }
        CODEC_PLAY_COUNT_ADD(1);
        play_cnt = p->codec_play_count;
        recv_cnt = p->tdm_recv_count;
        ASSERT(recv_cnt != 0, "%s:CODEC DAC is enabled without sync with I2S",__func__);
        if (recv_cnt < p->dnlink_min_count) {
            //AUDLOG("[%d] RS: RECV_COUNT: %d, PLAY_CNT: %d", curtime, recv_cnt, play_cnt);
            return false;
        }
        ratio_cnt = (play_cnt%100) / (recv_cnt%100);
        max_cnt = p->dnlink_err_thresh + p->dnlink_frm_ratio;
        if (ratio_cnt >= max_cnt) {
            p->state.pending = 1;
            AUDLOG("[%d] CODEC_PLAY: i2s clk missed: %d/%d >= %d", curtime, play_cnt, recv_cnt, max_cnt);
        } else {
            if (recv_cnt > p->dnlink_max_count) {
                i2s_audio_rs_check_set_signal(RS_CHECK_SIG_RESET_DNLINK);
            }
        }
    }
        break;
    case AUD_RS_CHECK_CODEC_CAP:
    {
        uint32_t cap_cnt, send_cnt, ratio_cnt, max_cnt;

        if (!p->state.uplink_en) {
            return false;
        }
        if (p->state.pending) {
            return false;
        }
        CODEC_CAP_COUNT_ADD(1);
        cap_cnt = p->codec_cap_count;
        send_cnt = p->tdm_send_count;
        ASSERT(send_cnt != 0, "%s:CODEC ADC is enabled without sync with I2S",__func__);
        ratio_cnt = cap_cnt / send_cnt;
        max_cnt = p->uplink_err_thresh + p->uplink_frm_ratio;
        if ((send_cnt < p->uplink_min_count) && (ratio_cnt < max_cnt*10)) {
            //AUDLOG("[%d] RS: SEND_COUNT: %d, CAP_CNT: %d", curtime, send_cnt, cap_cnt);
            return false;
        }
        if (ratio_cnt >= max_cnt) {
            p->state.pending = 1;
            AUDLOG("[%d] CODEC_CAP: i2s clk missed: %d/%d >= %d", curtime, cap_cnt, send_cnt, max_cnt);
        } else {
            if (send_cnt > p->uplink_max_count) {
                i2s_audio_rs_check_set_signal(RS_CHECK_SIG_RESET_UPLINK);
            }
        }
    }
        break;
    case AUD_RS_CHECK_TDM_RECV:
        if (!p->state.dnlink_en) {
            return false;
        }
        if ((!p->state.pending) && (!p->state.restart)) {
            TDM_RECV_COUNT_ADD(1);
            return false;
        }
        if (p->state.pending) {
            AUDLOG("[%d] AUD_RS_CHECK_TDM_RECV: pending", curtime);
            if (!p->state.restart) {
                p->state.pending = 0;
                p->state.restart = 1;
                i2s_audio_rs_check_set_signal(RS_CHECK_SIG_RESTART);
                AUDLOG("[%d] AUD_RS_CHECK_TDM_RECV, restart I2S itf", curtime);
            }
        }
        break;
    case AUD_RS_CHECK_TDM_SEND:
        if (!p->state.uplink_en) {
            return false;
        }
        if ((!p->state.pending) && (!p->state.restart)) {
            TDM_SEND_COUNT_ADD(1);
            return false;
        }
        if (p->state.pending) {
            AUDLOG("[%d] AUD_RS_CHECK_TDM_SEND, pending", curtime);
            if (!p->state.restart) {
                p->state.pending = 0;
                p->state.restart = 1;
                i2s_audio_rs_check_set_signal(RS_CHECK_SIG_RESTART);
                AUDLOG("[%d] AUD_RS_CHECK_TDM_SEND, restart I2S itf", curtime);
            }
        }
        break;
    default:
        break;
    }
    return true;
}

static bool i2s_audio_rs_check_process(enum RS_CHECK_SIGNAL_TYPE sig)
{
    struct aud_eng_rs_ctrl *p = &rsctrl;
    bool success = true;

//    AUDLOG("%s: cmd=%d, cause=%d", __func__, cmd, p->state.cause);

    switch (sig) {
    case RS_CHECK_SIG_RESTART:
        if (p->state.restart) {
            p->state.restart = 0;
            p->restart_times++;
            i2s_audio_stream_stop(cur_asid);
            i2s_audio_stream_close(cur_asid);
            osDelay(10);
            i2s_audio_stream_open(cur_asid);
            i2s_audio_stream_start(cur_asid);
            success = true;
        }
        break;
    case RS_CHECK_SIG_RESET_UPLINK:
        p->tdm_send_count  = 1;
        p->codec_cap_count = 1;
        break;
    case RS_CHECK_SIG_RESET_DNLINK:
        p->tdm_recv_count   = 1;
        p->codec_play_count = 1;
        break;
    case RS_CHECK_SIG_CLEAR:
        AUDLOG("sig=%d not process", sig);
    default:
        break;
    }
    return success;
}

#ifdef ANC_PROD_TEST
extern enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_l;
extern enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_l;

extern enum AUD_CHANNEL_MAP_T anc_ff_mic_ch_r;
extern enum AUD_CHANNEL_MAP_T anc_fb_mic_ch_r;
extern enum AUD_CHANNEL_MAP_T anc_tt_mic_ch_r;

uint32_t i2s_audio_calc_buf_size(enum AUD_SAMPRATE_T sr, uint32_t samp_size,
    enum AUD_CHANNEL_NUM_T chnum, uint32_t frm_num);

static int i2s_audio_up_stream_setup_anc_prod_resource(enum I2S_AUD_STREAM_ID id, bool setup)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    if (setup) {
        AUDLOG("%s: fix cfg: id=%d, setup=%d", __func__, id, setup);
        c->i2s_send.samp_rate = I2S_SEND_SAMP_RATE;
        c->i2s_send.samp_bits = I2S_SEND_SAMP_BITS;
        c->i2s_send.samp_size = I2S_SEND_SAMP_SIZE;
        c->i2s_send.chan_num  = I2S_SEND_CHAN_NUM;
        c->i2s_send.chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
        c->i2s_send.frm_num   = I2S_SEND_FRM_NUM;
        c->i2s_send.buf_size  = I2S_SEND_BUF_SIZE;
        c->i2s_send.buf       = i2s_send_buf;

        c->codec_cap.samp_rate = CODEC_CAP_SAMP_RATE;
        c->codec_cap.samp_bits = CODEC_CAP_SAMP_BITS;
        c->codec_cap.samp_size = CODEC_CAP_SAMP_SIZE;
        c->codec_cap.chan_num  = CODEC_CAP_CHAN_NUM;
        c->codec_cap.chan_map  = CODEC_CAP_CHAN_MAP;
        c->codec_cap.frm_num   = CODEC_CAP_FRM_NUM;
        c->codec_cap.buf_size  = CODEC_CAP_BUF_SIZE;
        c->codec_cap.buf       = codec_cap_buf;

        uint32_t mic_cnt = 0;
        uint32_t mic_map = 0;
        uint32_t buf_size = 0;
        uint32_t i;

        TRACE(0, "ANC RESOURCE: anc_ff_mic_ch_l=%x, anc_fb_mic_ch_l=%x, anc_tt_mic_ch_l=%x",
                anc_ff_mic_ch_l, anc_fb_mic_ch_l, anc_tt_mic_ch_l);

        mic_map |= (anc_ff_mic_ch_l | anc_fb_mic_ch_l | anc_tt_mic_ch_l);
        for (i = 0; i < 32; i++) {
            if (mic_map & (1<<i)) {
                mic_cnt++;
            }
        }
        ASSERT(mic_cnt <= c->codec_cap.chan_num, "[%s]: Bad L chan_num=%d, mic_cnt=%d",
            __func__, c->codec_cap.chan_num, mic_cnt);

        c->codec_cap.chan_num = mic_cnt;
        c->codec_cap.chan_map = (enum AUD_CHANNEL_MAP_T)mic_map;

        buf_size = i2s_audio_calc_buf_size(c->codec_cap.samp_rate, c->codec_cap.samp_size,
            c->codec_cap.chan_num, c->codec_cap.frm_num);
        ASSERT(buf_size <= CODEC_CAP_BUF_SIZE, "[%s]: Bad buf_size=%d, max_size=%d",
            __func__, buf_size, CODEC_CAP_BUF_SIZE);
        c->codec_cap.buf_size = buf_size;
        TRACE(0, "ANC RESOURCE: chan_num=%d, chan_map=%x, buf_size=%d",
            c->codec_cap.chan_num, c->codec_cap.chan_map, c->codec_cap.buf_size);
    } else {
    }
    return 0;

}

#else
static int i2s_audio_up_stream_setup_common_resource(enum I2S_AUD_STREAM_ID id, bool setup)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    if (setup) {
#ifndef I2S_AUDIO_DYN_CFG
        AUDLOG("%s: fix cfg: id=%d, setup=%d", __func__, id, setup);
        c->i2s_send.samp_rate = I2S_SEND_SAMP_RATE;
        c->i2s_send.samp_bits = I2S_SEND_SAMP_BITS;
        c->i2s_send.samp_size = I2S_SEND_SAMP_SIZE;
        c->i2s_send.chan_num  = I2S_SEND_CHAN_NUM;
        c->i2s_send.chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
        c->i2s_send.frm_num   = I2S_SEND_FRM_NUM;
        c->i2s_send.buf_size  = I2S_SEND_BUF_SIZE;
        c->i2s_send.buf       = i2s_send_buf;

        c->codec_cap.samp_rate = CODEC_CAP_SAMP_RATE;
        c->codec_cap.samp_bits = CODEC_CAP_SAMP_BITS;
        c->codec_cap.samp_size = CODEC_CAP_SAMP_SIZE;
        c->codec_cap.chan_num  = CODEC_CAP_CHAN_NUM;
        c->codec_cap.chan_map  = CODEC_CAP_CHAN_MAP;
        c->codec_cap.frm_num   = CODEC_CAP_FRM_NUM;
        c->codec_cap.buf_size  = CODEC_CAP_BUF_SIZE;
        c->codec_cap.buf       = codec_cap_buf;
#else
        AUDLOG("%s: dyn cfg: id=%d, setup=%d", __func__, id, setup);
        i2s_audio_get_dyn_cfg(id, &c->i2s_send, &c->codec_cap);
        c->i2s_send.buf       = i2s_send_buf;
        c->codec_cap.buf      = codec_cap_buf;
#endif
    } else {
    }
    return 0;
}
#endif /* ANC_PROD_TEST */

static int i2s_audio_up_stream_setup_resource(enum I2S_AUD_STREAM_ID id, bool setup)
{
    int ret = 0;
    struct i2s_aud_stream_info_t *c = to_audinfo();

#ifdef ANC_PROD_TEST
    ret = i2s_audio_up_stream_setup_anc_prod_resource(id, setup);
#else
    ret = i2s_audio_up_stream_setup_common_resource(id, setup);
#endif
    dump_stream_info(c, true);
    return ret;
}

static int i2s_audio_dn_stream_setup_resource(enum I2S_AUD_STREAM_ID id, bool setup)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s", __func__);

    if (setup) {
#ifndef I2S_AUDIO_DYN_CFG
        c->i2s_recv.samp_rate = I2S_RECV_SAMP_RATE;
        c->i2s_recv.samp_bits = I2S_RECV_SAMP_BITS;
        c->i2s_recv.samp_size = I2S_RECV_SAMP_SIZE;
        c->i2s_recv.chan_num  = I2S_RECV_CHAN_NUM;
        c->i2s_recv.chan_map  = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
        c->i2s_recv.frm_num   = I2S_RECV_FRM_NUM;
        c->i2s_recv.buf_size  = I2S_RECV_BUF_SIZE;
        c->i2s_recv.buf       = i2s_recv_buf;

        c->codec_play.samp_rate = CODEC_PLAY_SAMP_RATE;
        c->codec_play.samp_bits = CODEC_PLAY_SAMP_BITS;
        c->codec_play.samp_size = CODEC_PLAY_SAMP_SIZE;
        c->codec_play.chan_num  = CODEC_PLAY_CHAN_NUM;
        c->codec_play.chan_map  = CODEC_PLAY_CHAN_MAP;
        c->codec_play.frm_num   = CODEC_PLAY_FRM_NUM;
        c->codec_play.buf_size  = CODEC_PLAY_BUF_SIZE;
        c->codec_play.buf       = codec_play_buf;
#else
        AUDLOG("%s: dyn cfg: id=%d, setup=%d", __func__, id, setup);
        i2s_audio_get_dyn_cfg(id, &c->i2s_recv, &c->codec_play);
        c->i2s_recv.buf       = i2s_recv_buf;
        c->codec_play.buf     = codec_play_buf;
#endif
    } else {
    }
    dump_stream_info(c, false);
    return 0;
}

#ifdef I2S_AUDIO_SEND_CONST
uint32_t i2s_audio_send_const_data(uint8_t *buf, uint32_t len)
{
    int32_t *p = (int32_t *)buf;
    uint32_t i;

    for(i = 0; i < len / 4; i += 2) {
        p[i+0] = I2S_AUDIO_CONST_DATA_L;
        p[i+1] = I2S_AUDIO_CONST_DATA_R;
    }
    return 0;
}
#endif

static uint32_t audio_i2s_send_data_handler(uint8_t *buf, uint32_t len)
{
    int ret = 0;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    I2S_AUDIO_SENDCNT_INC(c);

#ifdef HANDLER_TIME_STAMP_EN
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    AUDLOG("[%u] I2S SEND:   buf=%x,len=%d",time,(uint32_t)buf,len);
#endif

    i2s_audio_rs_check_data_handler(AUD_RS_CHECK_TDM_SEND, buf, len);

    i2s_audio_handle_stream_data(AUD_STREAM_DATA_I2S_SEND, buf, len);

#ifdef I2S_AUDIO_SEND_CONST
    i2s_audio_send_const_data(buf, len);
#endif

#ifdef TDM_SEND_DUMP_EN
    audio_tdm_raw_data_dump("TDM_SEND", 4,
        4, buf, len,
        TDM_SEND_DUMP_FPOS, TDM_SEND_DUMP_FNUM, TDM_SEND_DUMP_ALL,
        TDM_SEND_DUMP_MASK);
#endif
    return ret;
}

static uint32_t audio_codec_cap_data_handler(uint8_t *buf, uint32_t len)
{
    int ret = 0;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    I2S_AUDIO_CAPTCNT_INC(c);

#ifdef HANDLER_TIME_STAMP_EN
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    AUDLOG("[%u] CODEC CAPT: buf=%x,len=%d",time,(uint32_t)buf,len);
#endif

    i2s_audio_rs_check_data_handler(AUD_RS_CHECK_CODEC_CAP, buf, len);

    i2s_audio_handle_stream_data(AUD_STREAM_DATA_CODEC_CAP, buf, len);
    return ret;
}

#ifdef AUD_WAVE_EN
int i2s_audio_init_wave_data(uint32_t f, uint32_t fs, uint32_t bits, uint32_t chan_num)
{
    aud_wave_t *wave = &aud_wave;
    int rlen;

    AUDLOG("%s: f=%d Hz, fs=%d Hz, bits=%d, chan_num=%d",
        __func__, f, fs, bits, chan_num);

    wave->buf = aud_wave_buf;
    wave->buf_size = sizeof(aud_wave_buf);
    wave->freq = f;
    wave->samp_rate = fs;
    wave->samp_size = (bits == 24 ? 4 : (bits / 8));
    wave->samp_chan = chan_num;
    wave->rpos = 0;
    wave->amp = 1000;
    wave->swgain = 1.0;
    rlen = audio_wave_gen_sin(wave->buf, ARRAY_SIZE(aud_wave_buf), (float)f, (float)fs, wave->amp);
    ASSERT(rlen > 0, "%s: invalid rlen=%d", __func__, rlen);
    wave->samp_count = rlen;
    AUDLOG("%s: wave samp count=%d", __func__, wave->samp_count);
    return 0;
}

uint32_t i2s_audio_fill_wave_data(uint8_t *buf, uint32_t len)
{
    aud_wave_t *wave = &aud_wave;
    float *src_start = &(wave->buf[0]);
    float *src       = &(wave->buf[wave->rpos]);
    float *src_end   = &(wave->buf[wave->samp_count]);
    uint32_t i;

    if (wave->samp_size == 2) {
        int16_t *dst     = (int16_t *)buf;
        int16_t *dst_end = (int16_t *)(buf+len);
        int32_t samp_val;

        while (dst < dst_end) {
            if (src == src_end) {
                src = src_start;
            }
            samp_val = (int32_t)(wave->swgain*(*src++));
            for (i = 0; i < wave->samp_chan; i++) {
                *dst++ = (int16_t)samp_val;
            }
        }
        wave->rpos += (len / wave->samp_chan / sizeof(int16_t));
        if (wave->rpos >= wave->samp_count) {
            wave->rpos -= wave->samp_count;
        }
    } else {
        ASSERT(false, "%s: invalid wave samp_size=%d", __func__, wave->samp_size);
    }
    return 0;
}
#endif

static uint32_t cap_rpos;
static uint32_t cap_wpos;
struct i2s_aud_stream_cfg_t adda_play_cfg;
struct i2s_aud_stream_cfg_t adda_cap_cfg;

static uint32_t audio_codec_adda_play_data_handler(uint8_t *buf, uint32_t len)
{
    int16_t *src;
    int16_t *dst;
    int16_t *src_end;
    int16_t *dst_end;
    uint32_t avail;

    struct i2s_aud_stream_cfg_t *p = &adda_play_cfg, *c = &adda_cap_cfg;
    uint32_t cap_buf_size = c->buf_size;
    uint8_t *cap_buf = c->buf;
    uint32_t play_chnum = p->chan_num;
    uint32_t cap_chnum  = c->chan_num;

#ifdef I2S_AUDIO_ADDA_LOOP_SPK_1K
    return i2s_audio_fill_wave_data(buf, len);
#endif

#ifdef ADDA_DBG
    uint32_t cur_time = TICKS_TO_MS(hal_sys_timer_get());
#endif
    if (cap_wpos >= cap_rpos) {
        avail = cap_wpos - cap_rpos;
    } else {
        avail = cap_buf_size + cap_wpos - cap_rpos;
    }

    if (avail * play_chnum / cap_chnum >= len) {
        src     = (int16_t *)(cap_buf + cap_rpos);
        src_end = (int16_t *)(cap_buf + cap_buf_size);
        dst     = (int16_t *)buf;
        dst_end = (int16_t *)(buf + len);

        while (dst < dst_end) {
            *dst++ = *src++;
            if (src == src_end) {
                src = (int16_t *)cap_buf;
            }
            if ((play_chnum == 2) && (cap_chnum == 1)) {
                *dst = *(dst - 1);
                dst++;
            }
        }
        cap_rpos = (uint32_t)src - (uint32_t)cap_buf;
    } else {
        memset(buf, 0, len);
    }
#ifdef I2S_AUDIO_ADDA_LOOP_SPK_MUTE
    memset(buf, 0, len);
#endif

#ifdef ADDA_DBG
    TRACE(5,"[%8u] playback: len=%4u wpos=%4u rpos=%4u avail=%4u", cur_time, len, cap_wpos, cap_rpos, avail);
#endif
    return 0;
}

static uint32_t audio_codec_adda_cap_data_handler(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_cfg_t *c = &adda_cap_cfg;
    uint32_t cap_buf_size = c->buf_size;
#ifdef ADDA_DBG
    uint32_t cur_time = TICKS_TO_MS(hal_sys_timer_get());
#endif
    cap_wpos += len;
    if (cap_wpos >= cap_buf_size) {
        cap_wpos = 0;
    }
#ifdef ADDA_DBG
    TRACE(4,"[%8u] capture : len=%4u wpos=%4u rpos=%4u", cur_time, len, cap_wpos, cap_rpos);
#endif
    return 0;
}

static uint32_t audio_codec_adda_data_handler(enum AUD_STREAM_DATA_T type, uint8_t *buf, uint32_t len, void *priv)
{
    if (type == AUD_STREAM_DATA_CODEC_CAP) {
        return audio_codec_adda_cap_data_handler(buf, len);
    } else if (type == AUD_STREAM_DATA_CODEC_PLAY) {
        return audio_codec_adda_play_data_handler(buf, len);
    }
    return 0;
}

static int i2s_audio_adda_loop_stream_open(struct i2s_aud_stream_cfg_t *play,
    struct i2s_aud_stream_cfg_t *cap, bool on)
{
    struct i2s_aud_stream_handler_t h_codec_cap, h_codec_play;
    static int hid_codec_cap = -1, hid_codec_play = -1;

    AUDLOG("%s: on=%d", __func__, on);
#ifdef I2S_AUDIO_ADDA_LOOP_SPK_MUTE
    AUDLOG("play mute data");
#endif
    if (on) {
        adda_play_cfg = *play;
        adda_cap_cfg  = *cap;
        cap_rpos = 0;
        cap_wpos = 0;
#ifdef I2S_AUDIO_ADDA_LOOP_SPK_1K
        i2s_audio_init_wave_data(1000, play->samp_rate, play->samp_bits, play->chan_num);
#endif
        if (hid_codec_cap < 0) {
            h_codec_cap.active   = true;
            h_codec_cap.type     = AUD_STREAM_DATA_CODEC_CAP;
            h_codec_cap.priority = AUD_STREAM_PRIO_0;
            h_codec_cap.priv     = NULL;
            h_codec_cap.handler  = audio_codec_adda_data_handler;
            hid_codec_cap = i2s_audio_register_stream_handler(&h_codec_cap);
            AUDLOG("register: hid_codec_cap=%d", hid_codec_cap);
        }
        if (hid_codec_play < 0) {
            h_codec_play.active   = true;
            h_codec_play.type     = AUD_STREAM_DATA_CODEC_PLAY;
            h_codec_play.priority = AUD_STREAM_PRIO_0;
            h_codec_play.priv     = NULL;
            h_codec_play.handler  = audio_codec_adda_data_handler;
            hid_codec_play = i2s_audio_register_stream_handler(&h_codec_play);
            AUDLOG("register hid_codec_play=%d", hid_codec_play);
        }
    } else {
        if (hid_codec_cap >= 0) {
            AUDLOG("deregister: hid_codec_cap=%d", hid_codec_cap);
            i2s_audio_deregister_stream_handler_by_id(hid_codec_cap);
            hid_codec_cap = -1;
        }
        if (hid_codec_cap >= 0) {
            AUDLOG("deregister hid_codec_play=%d", hid_codec_play);
            i2s_audio_deregister_stream_handler_by_id(hid_codec_play);
            hid_codec_play = -1;
        }
    }
    return 0;
}

static int i2s_audio_up_stream_start(bool i2s_stream_en, bool codec_stream_en)
{
    uint32_t ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s: i2s_stream_en=%d, codec_stream_en=%d",
        __func__, i2s_stream_en, codec_stream_en);

    if (i2s_stream_en && c->state.sstart_send) {
        AUDLOG("%s: i2s send already started", __func__);
        return 0;
    }
    if (codec_stream_en && c->state.sstart_cap) {
        AUDLOG("%s: codec cap already started", __func__);
        return 0;
    }

    if (i2s_stream_en) {
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.bits              = c->i2s_send.samp_bits;
        stream_cfg.slot_cycles       = c->i2s_send.samp_bits;
        stream_cfg.align             = AUD_DATA_ALIGN_I2S;
#ifdef I2S_AUDIO_PROD_TEST
        stream_cfg.fs_edge           = AUD_FS_FIRST_EDGE_NEG;
#else
        stream_cfg.fs_edge           = AUD_FS_FIRST_EDGE_POS;
#endif
        if (is_in_call) {
            stream_cfg.sync_start = true;
        }
        stream_cfg.channel_num       = c->i2s_send.chan_num;
        stream_cfg.channel_map       = c->i2s_send.chan_map;
        stream_cfg.sample_rate       = c->i2s_send.samp_rate;
        stream_cfg.vol               = 10;
#if defined(I2S_AUDIO_PROD_TEST) || defined(I2S_AUDIO_I2S_MASTER)
        stream_cfg.device            = AUD_STREAM_USE_I2S0_MASTER;
#elif defined(I2S_AUDIO_I2S_SLAVE)
        stream_cfg.device            = AUD_STREAM_USE_I2S0_SLAVE;
#elif defined(I2S_AUDIO_TDM_SLAVE)
        stream_cfg.device            = AUD_STREAM_USE_TDM0_SLAVE;
#elif defined(I2S_AUDIO_TDM_MASTER)
        stream_cfg.device            = AUD_STREAM_USE_TDM0_MASTER;
#else
        stream_cfg.device            = AUD_STREAM_USE_TDM0_SLAVE;
#endif
        stream_cfg.handler           = audio_i2s_send_data_handler;
        stream_cfg.io_path           = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.data_ptr          = c->i2s_send.buf;
        stream_cfg.data_size         = c->i2s_send.buf_size;

        ret = af_stream_open(AF_STREAM_ID_UPSTREAM, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "open upstream play failed: %d", ret);
    }

    if (codec_stream_en) {
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        if (c->codec_cap.samp_bits == AUD_BITS_24) {
            adc_24bit_mode = true;
        } else {
            adc_24bit_mode = false;
        }
        stream_cfg.bits        = c->codec_cap.samp_bits;
        stream_cfg.channel_num = c->codec_cap.chan_num;
        stream_cfg.channel_map = c->codec_cap.chan_map;
        stream_cfg.sample_rate = c->codec_cap.samp_rate;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = CODEC_CAP_ADC_VOL;
        stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler     = audio_codec_cap_data_handler;
        stream_cfg.data_ptr    = c->codec_cap.buf;
        stream_cfg.data_size   = c->codec_cap.buf_size;

        ret = af_stream_open(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "open upstream capt failed: %d", ret);
    }
    if (codec_stream_en) {
        ret = af_stream_start(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "start upstream capt failed: %d", ret);
        c->state.sstart_cap  = 1;
    }

    if (i2s_stream_en) {
        ret = af_stream_start(AF_STREAM_ID_UPSTREAM, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "start upstream play failed: %d", ret);
        c->state.sstart_send = 1;
    }

    AUDLOG("%s done %d", __func__, ret);
    return ret;
}

static int i2s_audio_up_stream_stop(void)
{
    int ret = 0;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s", __func__);

    if (c->state.sstart_send) {
        ret += af_stream_stop(AF_STREAM_ID_UPSTREAM, AUD_STREAM_PLAYBACK);
        ret += af_stream_close(AF_STREAM_ID_UPSTREAM, AUD_STREAM_PLAYBACK);
        c->state.sstart_send = 0;
    }
    if (c->state.sstart_cap) {
        ret += af_stream_stop(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE);
        ret += af_stream_close(AF_STREAM_ID_UPSTREAM, AUD_STREAM_CAPTURE);
        c->state.sstart_cap  = 0;
    }
    return ret;
}

static uint32_t audio_i2s_recv_data_handler(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    I2S_AUDIO_RECVCNT_INC(c);

#ifdef HANDLER_TIME_STAMP_EN
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    AUDLOG("[%u] I2S RECV:   buf=%x,len=%d",time,(uint32_t)buf,len);
#endif

    i2s_audio_rs_check_data_handler(AUD_RS_CHECK_TDM_RECV, buf, len);

#ifdef TDM_RECV_DUMP_EN
    audio_tdm_raw_data_dump("TDM_RECV", 4,
        4, buf, len,
        TDM_RECV_DUMP_FPOS, TDM_RECV_DUMP_FNUM, TDM_RECV_DUMP_ALL,
        TDM_RECV_DUMP_MASK);
#endif

    i2s_audio_handle_stream_data(AUD_STREAM_DATA_I2S_RECV, buf, len);
    return 0;
}

static uint32_t audio_codec_play_data_handler(uint8_t *buf, uint32_t len)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    I2S_AUDIO_PLAYCNT_INC(c);

#ifdef HANDLER_TIME_STAMP_EN
    uint32_t time = FAST_TICKS_TO_US(hal_fast_sys_timer_get());
    AUDLOG("[%u] CODEC PLAY: buf=%x,len=%d",time,(uint32_t)buf,len);
#endif

    i2s_audio_rs_check_data_handler(AUD_RS_CHECK_CODEC_PLAY, buf, len);

    i2s_audio_handle_stream_data(AUD_STREAM_DATA_CODEC_PLAY, buf, len);
    return 0;
}

static int i2s_audio_dn_stream_start(bool i2s_stream_en, bool codec_stream_en)
{
    uint32_t ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s: i2s_stream_en=%d, codec_stream_en=%d",
        __func__, i2s_stream_en, codec_stream_en);

    if (codec_stream_en && c->state.sstart_play) {
        AUDLOG("%s: codec play already started", __func__);
        return 0;
    }
    if (i2s_stream_en && c->state.sstart_recv) {
        AUDLOG("%s: i2s recv already started", __func__);
        return 0;
    }

    if (codec_stream_en) {
        if (c->codec_play.samp_bits == AUD_BITS_24) {
            dac_24bit_mode = true;
        } else {
            dac_24bit_mode = false;
        }
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.bits        = c->codec_play.samp_bits;
        stream_cfg.channel_num = c->codec_play.chan_num;
        stream_cfg.channel_map = c->codec_play.chan_map;
        stream_cfg.sample_rate = c->codec_play.samp_rate;
        stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.vol         = TGT_VOLUME_LEVEL_MAX;
        stream_cfg.io_path     = AUD_IO_PATH_NULL;
        stream_cfg.handler     = audio_codec_play_data_handler;
        stream_cfg.data_ptr    = c->codec_play.buf;
        stream_cfg.data_size   = c->codec_play.buf_size;

        ret = af_stream_open(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);
#ifdef AUDIO_ANC_FB_MC
        audio_mc_stream_open(AF_STREAM_ID_MCSTREAM, AUD_STREAM_PLAYBACK, &stream_cfg,
            codec_mc_buf, sizeof(codec_mc_buf));
#endif
    }
    if (i2s_stream_en) {
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        stream_cfg.sync_start  = false;
        stream_cfg.slot_cycles = c->i2s_recv.samp_bits;
        stream_cfg.bits        = c->i2s_recv.samp_bits;
        stream_cfg.channel_num = c->i2s_recv.chan_num;
        stream_cfg.channel_map = c->i2s_recv.chan_map;
        stream_cfg.sample_rate = c->i2s_recv.samp_rate;
        stream_cfg.align       = AUD_DATA_ALIGN_I2S;
#ifdef I2S_AUDIO_PROD_TEST
        stream_cfg.fs_edge     = AUD_FS_FIRST_EDGE_NEG;
#else
        stream_cfg.fs_edge     = AUD_FS_FIRST_EDGE_POS;
#endif

#if defined(I2S_AUDIO_PROD_TEST) || defined(I2S_AUDIO_I2S_MASTER)
        stream_cfg.device            = AUD_STREAM_USE_I2S0_MASTER;
#elif defined(I2S_AUDIO_I2S_SLAVE)
        stream_cfg.device            = AUD_STREAM_USE_I2S0_SLAVE;
#elif defined(I2S_AUDIO_TDM_SLAVE)
        stream_cfg.device            = AUD_STREAM_USE_TDM0_SLAVE;
#elif defined(I2S_AUDIO_TDM_MASTER)
        stream_cfg.device            = AUD_STREAM_USE_TDM0_MASTER;
#else
        stream_cfg.device            = AUD_STREAM_USE_TDM0_SLAVE;
#endif

        stream_cfg.vol         = TGT_ADC_VOL_LEVEL_15;
        stream_cfg.io_path     = AUD_IO_PATH_NULL;
        stream_cfg.handler     = audio_i2s_recv_data_handler;
        stream_cfg.data_ptr    = c->i2s_recv.buf;
        stream_cfg.data_size   = c->i2s_recv.buf_size;

        ret = af_stream_open(AF_STREAM_ID_DNSTREAM, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open capture failed: %d", ret);
    }
    if (codec_stream_en) {
        ret = af_stream_start(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);
#ifdef AUDIO_ANC_FB_MC
        audio_mc_stream_start(AF_STREAM_ID_MCSTREAM, AUD_STREAM_PLAYBACK);
#endif
        c->state.sstart_play = 1;
    }
    if (i2s_stream_en) {
        ret = af_stream_start(AF_STREAM_ID_DNSTREAM, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_start capture failed: %d", ret);
        c->state.sstart_recv = 1;
    }

    AUDLOG("%s done %d", __func__, ret);
    return ret;
}

static int i2s_audio_dn_stream_stop(void)
{
    int ret = 0;
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s", __func__);

    if (c->state.sstart_recv) {
        ret += af_stream_stop(AF_STREAM_ID_DNSTREAM,  AUD_STREAM_CAPTURE);
        ret += af_stream_close(AF_STREAM_ID_DNSTREAM, AUD_STREAM_CAPTURE);
        c->state.sstart_recv = 0;
    }
    if (c->state.sstart_play) {
#ifdef AUDIO_ANC_FB_MC
        audio_mc_stream_stop(AF_STREAM_ID_MCSTREAM, AUD_STREAM_PLAYBACK);
        audio_mc_stream_close(AF_STREAM_ID_MCSTREAM, AUD_STREAM_PLAYBACK);
#endif
        ret += af_stream_stop(AF_STREAM_ID_DNSTREAM,  AUD_STREAM_PLAYBACK);
        ret += af_stream_close(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK);
        c->state.sstart_play = 0;
    }
    return ret;
}

int i2s_audio_stream_open(enum I2S_AUD_STREAM_ID id)
{
    AUDLOG("%s", __func__);
    return 0;
}

int i2s_audio_stream_start(enum I2S_AUD_STREAM_ID id)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();
    bool up_stream = false, dn_stream = false;
    enum I2S_AUD_STREAM_ID up_sid = I2S_AS_LOOP_ADC, dn_sid = I2S_AS_LOOP_DAC;

#ifdef I2S_AUDIO_PROD_TEST
    id = I2S_AS_UP_CALL;
#endif
    AUDLOG("%s", __func__);

    //allocate resource
    if (id & I2S_AS_LOOP_ADC) {
        up_sid = I2S_AS_LOOP_ADC;
        up_stream = true;
    } else if (id & I2S_AS_LOOP_TX) {
        up_sid = I2S_AS_LOOP_TX;
        up_stream = true;
    } else if (id & I2S_AS_UP_RECORD) {
        up_sid = I2S_AS_UP_RECORD;
        up_stream = true;
    } else if (id & I2S_AS_UP_CALL) {
        up_sid = I2S_AS_UP_CALL;
        up_stream = true;
    } else if (id & I2S_AS_UP_ANC) {
        up_sid = I2S_AS_UP_ANC;
        up_stream = true;
    } else {
        ASSERT(false, "%s: up: invalid id=%x", __func__, id);
    }
    if (id & I2S_AS_LOOP_DAC) {
        dn_sid = I2S_AS_LOOP_DAC;
        dn_stream = true;
    } else if (id & I2S_AS_LOOP_RX) {
        dn_sid = I2S_AS_LOOP_RX;
        dn_stream = true;
    } else if(id & I2S_AS_DN_PLAY) {
        dn_sid = I2S_AS_DN_PLAY;
        dn_stream = true;
    } else if(id & I2S_AS_DN_ANC) {
        dn_sid = I2S_AS_DN_ANC;
        dn_stream = true;
    } else if(id & I2S_AS_DN_CALL) {
        dn_sid = I2S_AS_DN_CALL;
        dn_stream = true;
    } else {
#ifndef I2S_AUDIO_PROD_TEST
        ASSERT(false, "%s: dn: invalid id=%x", __func__, id);
#endif
    }
    if (up_stream) {
        i2s_audio_up_stream_setup_resource(up_sid, true);
    }
    if (dn_stream) {
        i2s_audio_dn_stream_setup_resource(dn_sid, true);
    }

    if (IS_AUD_UPSTREAM(id)) {
#ifdef I2S_AUDIO_PROD_TEST
        i2s_audio_up_stream_start(true, false);
#else
        // open restart check for uplink(codec capture, i2s send)
        i2s_audio_rs_check_open(AUD_RS_CHECK_UPLINK,
            c->i2s_send.frm_num, c->codec_cap.frm_num);
        // open codec capture stream sync
        if (c->ops && c->ops->codec_sync_cap_stream_open) {
            c->ops->codec_sync_cap_stream_open(&c->i2s_send, &c->codec_cap);
        }
        // start up link stream
        i2s_audio_up_stream_start(true, true);
#endif
    }
    if (IS_AUD_DNSTREAM(id)) {
        // open restart checking for dnlink(i2s recv, codec play)
        i2s_audio_rs_check_open(AUD_RS_CHECK_DNLINK,
            c->i2s_recv.frm_num, c->codec_play.frm_num);
        // open codec playback stream sync
        if (c->ops && c->ops->codec_sync_play_stream_open) {
            c->ops->codec_sync_play_stream_open(&c->i2s_recv, &c->codec_play);
        }
        // start down link stream
        i2s_audio_dn_stream_start(true, true);
    }
    if (IS_AUD_ADDA_LOOP_STREAM(id)) {
        i2s_audio_adda_loop_stream_open(&c->codec_play, &c->codec_cap, true);
        i2s_audio_dn_stream_start(false, true); //codec play
        i2s_audio_up_stream_start(false, true); //codec capt
    }
    if (IS_AUD_RXTX_LOOP_STREAM(id)) {
        i2s_audio_up_stream_start(true, false); //i2s send
        i2s_audio_dn_stream_start(true, false); //i2s recv
    }
    return 0;
}

int i2s_audio_stream_stop(enum I2S_AUD_STREAM_ID id)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    AUDLOG("%s", __func__);

    if (IS_AUD_UPSTREAM(id)) {
        i2s_audio_up_stream_stop();
        if (c->ops && c->ops->codec_sync_cap_stream_close) {
            c->ops->codec_sync_cap_stream_close();
        }
        i2s_audio_rs_check_close(AUD_RS_CHECK_UPLINK);
    }
    if (IS_AUD_DNSTREAM(id)) {
        i2s_audio_dn_stream_stop();
        if (c->ops && c->ops->codec_sync_play_stream_close) {
            c->ops->codec_sync_play_stream_close();
        }
        i2s_audio_rs_check_close(AUD_RS_CHECK_DNLINK);
    }
    if (IS_AUD_ADDA_LOOP_STREAM(id)) {
        i2s_audio_adda_loop_stream_open(0, 0, false);
        i2s_audio_up_stream_stop();
        i2s_audio_dn_stream_stop();
    }
    if (IS_AUD_RXTX_LOOP_STREAM(id)) {
        i2s_audio_up_stream_stop();
        i2s_audio_dn_stream_stop();
    }
    i2s_audio_up_stream_setup_resource(id, false);
    i2s_audio_dn_stream_setup_resource(id, false);
    return 0;
}

int i2s_audio_stream_close(enum I2S_AUD_STREAM_ID id)
{
    AUDLOG("%s", __func__);
    return 0;
}

int i2s_audio_stream_on(enum I2S_AUD_STREAM_ID id, bool on)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    if (c->state.on == on) {
        AUDLOG("%s: already on=%d", __func__, on);
        return 0;
    }
    if (!c->state.init) {
        i2s_audio_init(true);
    }
    if (on) {
        i2s_audio_stream_open(id);
        i2s_audio_stream_start(id);
        c->state.on = 1;
    } else {
        i2s_audio_stream_stop(id);
        i2s_audio_stream_close(id);
        c->state.on = 0;
    }
    return 0;
}

int i2s_audio_on(bool on)
{
    AUDLOG("%s: on=%d", __func__, on);
#if defined(I2S_AUDIO_DN_STREAM_TST)
    cur_asid = I2S_AS_DN_ANC;
    AUDLOG("I2S_AS_DN_ANC");
#elif defined(I2S_AUDIO_UP_STREAM_TST)
    cur_asid = I2S_AS_UP_ANC;
    AUDLOG("I2S_AS_UP_ANC");
#elif defined(I2S_AUDIO_ADDA_LOOP_TST)
    cur_asid = I2S_AS_LOOP_ADC | I2S_AS_LOOP_DAC;
    AUDLOG("I2S_AS_LOOP_ADC | I2S_AS_LOOP_DAC");
#ifdef I2S_AUDIO_ADDA_LOOP_SPK_MUTE
    AUDLOG("I2S_AUDIO_ADDA_LOOP_SPK_MUTE");
#endif
#else
    cur_asid = I2S_AS_UP_ANC | I2S_AS_DN_ANC;
    AUDLOG("I2S_AS_UP_ANC | I2S_AS_DN_ANC");
#endif
    i2s_audio_stream_on(cur_asid, on);
    return 0;
}

static void i2s_audio_sync_process(void)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    if (c->ops && c->ops->codec_sync_run) {
        c->ops->codec_sync_run();
    }
}

#if 0
static int check_mem_cmd(void)
{
    int cmd = 0;
    uint32_t val = *(volatile uint32_t *)0x20000000;
    if (val & 0x80) {
        TRACE(0, "%s; val=%x", __func__, val);
        *(volatile uint32_t *)0x20000000 = 0x0;
        if (val & 0x01) {
            cmd= 1;
        }
    } else if (val > 0) {
        *(volatile uint32_t *)0x20000000 = 0x0;
    }
    return cmd;
}
#endif

static void i2s_audio_monitor(void)
{
    int signal = i2s_audio_rs_check_get_signal();
    bool success;

    if (signal > 0) {
        success = i2s_audio_rs_check_process(signal);
        if (success) {
            i2s_audio_rs_check_set_signal(0);
        }
    }
#if 0
    int cmd = check_mem_cmd();
    if (cmd == 0x1) {
        i2s_audio_cmd_enqueue(AUD_CMD_STOP_CALL);
        i2s_audio_cmd_enqueue(AUD_CMD_SWITCH_STREAM_TYPE);
        i2s_audio_cmd_enqueue(AUD_CMD_START_CALL);
    }
#endif
}

static void i2s_audio_player(void)
{
#ifndef RTOS
extern void af_thread(void const *argument);
        af_thread(NULL);
#endif
}

#ifdef PERF_TEST_POWER_KEY
static void test_cmd_perf_test_power(void)
{
    perft_power_type++;
    if (perft_power_type >= HAL_CODEC_PERF_TEST_QTY) {
        perft_power_type = 0;
    }

    TRACE(2,"%s: %d", __func__, perft_power_type);

    af_codec_set_perf_test_power(perft_power_type);
}
#endif

#ifdef ADC_PERF_TEST_POWER_KEY
static void test_cmd_adc_perf_test_power(void)
{
    uint32_t ana_gain = 0;
    uint32_t dig_gain = 0;
    int32_t dig_dac_gain = 0;

    adc_perft_power_type++;
    if (adc_perft_power_type >= HAL_CODEC_ADC_PERF_TEST_QTY) {
        adc_perft_power_type = 0;
    }

    switch (adc_perft_power_type) {
    case HAL_CODEC_ADC_PERF_TEST_1000MV:
        dig_dac_gain = 0;
        ana_gain = -3;
        dig_gain = 0;
        break;
    case HAL_CODEC_ADC_PERF_TEST_500MV:
        dig_dac_gain = -7;
        ana_gain = 3;
        dig_gain = 0;
        break;
    case HAL_CODEC_ADC_PERF_TEST_250MV:
        dig_dac_gain = -4;
        ana_gain = 3;
        dig_gain = 6;
        break;
    case HAL_CODEC_ADC_PERF_TEST_89MV:
        dig_dac_gain = 0;
        ana_gain = 3;
        dig_gain = 15;
        break;
    default:
        adc_perft_power_type = 0;
        ana_gain = -3;
        dig_gain = 0;
        break;
    }
    // Delete static for following functions in hal_codec_bestxxxx.c
    extern void analog_aud_set_adc_gain_direct(enum AUD_CHANNEL_MAP_T ch_map, int gain);
    extern void hal_codec_set_dig_adc_gain(enum AUD_CHANNEL_MAP_T map, int32_t gain);
    extern void hal_codec_set_dig_dac_gain(enum AUD_CHANNEL_MAP_T map, int32_t gain);

    analog_aud_set_adc_gain_direct(CODEC_CAP_CHAN_MAP, ana_gain + 6); // 6: Hack issue.
    hal_codec_set_dig_adc_gain(CODEC_CAP_CHAN_MAP, dig_gain);
    hal_codec_set_dig_dac_gain(CODEC_PLAY_CHAN_MAP, dig_dac_gain);

    TRACE(2,"%s: type=%d, ana_gain=%ddB, dig_gain=%ddB, dac_gain=%ddB", __func__, adc_perft_power_type, ana_gain, dig_gain, dig_dac_gain);
}
#endif

#ifdef PA_ON_OFF_KEY
static void test_cmd_pa_on_off(void)
{
    pa_on_off_muted = !pa_on_off_muted;

    TRACE(2,"%s: %d", __func__, pa_on_off_muted);

    if (pa_on_off_muted) {
        af_stream_mute(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK, true);
    } else {
        af_stream_mute(AF_STREAM_ID_DNSTREAM, AUD_STREAM_PLAYBACK, false);
    }
}
#endif

static void i2s_audio_cmd_handler(void *param)
{
    uint32_t data;
    enum AUD_CMD_T cmd;
    uint8_t seq;
    uint8_t POSSIBLY_UNUSED arg;

    hal_cpu_wake_unlock(I2S_AUDIO_CPU_WAKE_USER);

    while (safe_queue_get(&cmd_queue, &data) == 0) {
        cmd = EXTRACT_CMD(data);
        seq = EXTRACT_SEQ(data);
        arg = EXTRACT_ARG(data);

        TRACE(4,"%s: cmd=%s[%d] seq=%d arg=%d",
            __func__, aud_cmd_to_str(cmd), cmd, seq, arg);

        switch (cmd) {
        case AUD_CMD_START_PLAY:
            break;
        case AUD_CMD_STOP_PLAY:
            break;
        case AUD_CMD_START_CAPTURE:
            break;
        case AUD_CMD_STOP_CAPTURE:
            break;
        case AUD_CMD_START_CALL:
            //i2s_audio_stream_on(cur_asid, true);
            i2s_audio_stream_open(cur_asid);
            i2s_audio_stream_start(cur_asid);
            break;
        case AUD_CMD_STOP_CALL:
            //i2s_audio_stream_on(cur_asid, false);
            i2s_audio_stream_stop(cur_asid);
            i2s_audio_stream_close(cur_asid);
            osDelay(10);
            break;
        case AUD_CMD_ADDA_LOOP_ON:
            cur_asid = I2S_AS_LOOP_ADC | I2S_AS_LOOP_DAC;
            i2s_audio_stream_open(cur_asid);
            i2s_audio_stream_start(cur_asid);
            break;
        case AUD_CMD_ADDA_LOOP_OFF:
            cur_asid = I2S_AS_LOOP_ADC | I2S_AS_LOOP_DAC;
            i2s_audio_stream_stop(cur_asid);
            i2s_audio_stream_close(cur_asid);
            break;
        case AUD_CMD_ITF_TEST_ON:
            i2s_audio_test_stream_start(0, 0, true);
            break;
        case AUD_CMD_ITF_TEST_OFF:
            i2s_audio_test_stream_start(0, 0, false);
            break;
        case AUD_CMD_SET_VOLUME:
            break;
        case AUD_CMD_SET_CAP_VOLUME:
            break;
        case AUD_CMD_MUTE_CTRL:
            break;
        case AUD_CMD_CAP_MUTE_CTRL:
            break;
        case AUD_CMD_SET_RECV_RATE:
            break;
        case AUD_CMD_SET_SEND_RATE:
            break;
        case AUD_CMD_RESET_CODEC:
            break;
        case AUD_CMD_NOISE_GATING:
            break;
        case AUD_CMD_NOISE_REDUCTION:
            break;
        case AUD_CMD_TUNE_RATE:
            break;
        case AUD_CMD_SWITCH_STREAM_TYPE:
            break;
#ifdef PERF_TEST_POWER_KEY
        case AUD_CMD_PERF_TEST_POWER:
            test_cmd_perf_test_power();
            break;
#endif
#ifdef PA_ON_OFF_KEY
        case AUD_CMD_PA_ON_OFF:
            test_cmd_pa_on_off();
            break;
#endif
#ifdef ADC_PERF_TEST_POWER_KEY
        case AUD_CMD_ADC_PERF_TEST_POWER:
            test_cmd_adc_perf_test_power();
            break;
#endif
        default:
            ASSERT(false, "%s: Invalid cmd %d", __FUNCTION__, cmd);
            break;
        }
    }
}

void i2s_audio_run(void)
{
    struct i2s_aud_stream_info_t *c = to_audinfo();

    if (c->state.run) {
        I2S_AUDIO_HEARTBEAT_INC(c);
        i2s_audio_monitor();
        i2s_audio_cmd_handler(NULL);
        i2s_audio_sync_process();
        i2s_audio_player();
    }
}

#ifdef I2S_AUDIO_APP
static int i2s_app_state = 0;
static int i2s_app_flag = 0;

void i2s_audio_app(bool on)
{
    i2s_app_flag = on ? 1 : 0;
}

void i2s_audio_app_loop(void)
{
    int flag = i2s_app_flag;

    if (flag != i2s_app_state) {
        i2s_app_state = flag;
        i2s_audio_on(!!i2s_app_state);
    }
    i2s_audio_run();
}

int i2s_audio_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event)
{
    if (code == HAL_KEY_CODE_PWR) {
        if (event == HAL_KEY_EVENT_CLICK) {
            i2s_app_flag ^= 1;
            return 0;
        }
    }
    return 1;
}

#endif
