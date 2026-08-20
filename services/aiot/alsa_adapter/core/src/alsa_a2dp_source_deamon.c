#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "hwtimer_list.h"
#include "hal_timer.h"
#include "hal_trace.h"

#include "cmsis.h"
#include "cmsis_os2.h"
#include "kfifo.h"
#include "hal_trace.h"
#include "alsa_os.h"
#include "hal_location.h"

#include "alsa_a2dp_source_deamon.h"
#include "heap_api.h"
#include "adapter_service.h"
#include "a2dp_common_define.h"
#include "audioflinger.h"
#include "cqueue.h"
#include "bes_source_api.h"

#define MIN_CONSUMER_INTERVAL  5000
#define MAX_CONSUMER_INTERVAL  50000
#define A2DP_SOURCE_STREAM_SEND_PERIOD_US           (16000)

#define A2DP_SOURCE_I2S_CAPTURE_STREAM_ID  AUD_STREAM_ID_2
#define A2DP_SOURCE_I2S_CAPTURE_SAMPLERATE AUD_SAMPRATE_48000
#define A2DP_SOURCE_I2S_CAPTURE_BITS       AUD_BITS_16
#define A2DP_SOURCE_I2S_CAPTURE_CHNS       AUD_CHANNEL_NUM_2
#define A2DP_SOURCE_I2S_CAPTURE_FRAME_MS   16
#define A2DP_SOURCE_I2S_CAPTURE_FRAME_LEN  (A2DP_SOURCE_I2S_CAPTURE_SAMPLERATE / 1000 * A2DP_SOURCE_I2S_CAPTURE_FRAME_MS * A2DP_SOURCE_I2S_CAPTURE_CHNS)
#define A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE  (A2DP_SOURCE_I2S_CAPTURE_FRAME_LEN * A2DP_SOURCE_I2S_CAPTURE_BITS / 8 * 2)

#define pal_logd(fmt,...)   TRACE(3, fmt, ##__VA_ARGS__)
#define pal_logi(fmt,...)   TRACE(3, fmt, ##__VA_ARGS__)

typedef void (*eaudio_timer_cb)(void *param);

typedef struct
{
    float Kp;
    float Ki;
    float Kd;
} pid_para_t;

typedef struct
{
    bool                        timer_init;
    bool                        timer_run;
    uint32_t                    timeout_val;
    HWTIMER_ID                  cal_timer_id;
    eaudio_timer_cb             cb;
    void*                       usrdata;
} eaudio_timer_t;

static int64_t first_tick = -1;
static uint64_t last_tick = 0;
static int64_t cur_delta_us = 0;
static int64_t last_delta_us = 0;
// static int32_t total_delta_us = 0;

static eaudio_timer_t timer_consumer;

static pid_para_t PID_T;

static bt_bdaddr_t g_test_addr;

// extern void sysview_cmd_log(const char *str);

static void _eaudio_a2dp_timer_consumer_handler(void *param)
{
    eaudio_timer_t *cal_t = (eaudio_timer_t *)param;
    cal_t->timer_run = false;
    //pal_logd("[%s] cal_t->timer_run %d", __func__, cal_t->timer_run);
    if (cal_t->cb)
    {
        cal_t->cb(cal_t->usrdata);
    }
    // sysview_cmd_log("alsa timer irq");
}

void eaudio_a2dp_timer_consumer_init(eaudio_timer_cb cb, void* usrdata)
{
    eaudio_timer_t* timer_ins = &timer_consumer;
    if (timer_ins->timer_init == true)
    {
        pal_logi("timer_consumer has been inited");
        return;
    }
    timer_ins->timer_init = true;

    timer_ins->cal_timer_id = hwtimer_alloc(_eaudio_a2dp_timer_consumer_handler, (void *)(timer_ins));
    timer_ins->timer_run = false;
    pal_logi("eaudio_timer_consumer_init");
    timer_ins->cb = cb;
    timer_ins->usrdata = usrdata;

    PID_T.Kp = 0.8;
    PID_T.Ki = 0.1;
    PID_T.Kd = 0.1;

    first_tick = -1;
    last_delta_us = 0;
}

void eaudio_a2dp_timer_consumer_deinit(void)
{
    eaudio_timer_t* timer_ins = &timer_consumer;
    if (timer_ins->timer_run == true)
    {
        hwtimer_stop(timer_ins->cal_timer_id);
        timer_ins->timer_run  = false;
        pal_logi("[%s] timer_ins->timer_run %d", __func__, timer_ins->timer_run);
    }
    if (timer_ins->cal_timer_id)
    {
        hwtimer_free(timer_ins->cal_timer_id);
    }
    timer_ins->timer_init = false;
}

void eaudio_a2dp_timer_consumer_start(uint32_t timeout_val)
{
    eaudio_timer_t* timer_ins = &timer_consumer;

    if (timer_ins->timer_run == false)
    {
        hwtimer_start(timer_ins->cal_timer_id, US_TO_TICKS(timeout_val));
        timer_ins->timer_run  = true;
        pal_logi("[%s]", __func__);
    }
}

void eaudio_a2dp_timer_consumer_stop(void)
{
    eaudio_timer_t* timer_ins = &timer_consumer;

    if (timer_ins->timer_run == true)
    {
        hwtimer_stop(timer_ins->cal_timer_id);
        timer_ins->timer_run  = false;
        pal_logi("[%s]", __func__);
    }
}

// extern void sysview_cmd_log_format(const char *format, ...);

void eaudio_a2dp_timer_consumer_tune(uint32_t dest_val, uint64_t current_tick, void* usrdata)
{
    eaudio_timer_t* timer_ins = &timer_consumer;
    int32_t real_time_us =0;
    timer_ins->timeout_val = dest_val;
    timer_ins->usrdata     = usrdata;
    if(timer_ins->timer_run == true)
    {
        pal_logi("eaudio timer consumer timer is runing do not start again!!!");
        return;
    }

    real_time_us = dest_val;

    if(first_tick == -1 || current_tick == 0)
    {
        pal_logd("eaudio timer consumer first");
        first_tick = current_tick;
        last_tick = current_tick;
        cur_delta_us = 0;
        real_time_us = dest_val;
    } else
    {
        if(current_tick > last_tick)
        {
            cur_delta_us = dest_val - (current_tick - last_tick);
            real_time_us = cur_delta_us;
            if(real_time_us < MIN_CONSUMER_INTERVAL)
            {
                real_time_us = MIN_CONSUMER_INTERVAL;
                TRACE(0, "alsa : real_time_us : %d", real_time_us);
            }
            if(real_time_us > MAX_CONSUMER_INTERVAL)
            {
                real_time_us = MAX_CONSUMER_INTERVAL;
            }
        }
    }

    last_tick = current_tick;
    if(timer_ins->timer_run == false)
    {
        last_tick += real_time_us;
        hwtimer_start(timer_ins->cal_timer_id, real_time_us * 16384 / 1000 / 1000);
        // sysview_cmd_log_format("alsa timer start %d", real_time_us);
        timer_ins->timer_run  = true;
    }
}


#define ALSA_A2DP_SOURCE_USER_COUNT     4

enum packet_type
{
    PCM_DATA    =0,
    ENCODE_DATA =1,
};

typedef enum
{
    A2DP_SRC_CMD_INIT_FIFO = 0,
    A2DP_SRC_START_STREAM_CMD,
    A2DP_SRC_STOP_STREAM_CMD,
    A2DP_SRC_STREAM_DATA_CMD,
#ifdef APP_RPC_BTH_DSP_EN
    //sdk test a2dp source event
    A2DP_SRC_CONNECTED_EVENT,
    A2DP_SRC_DISCONNECTED_EVENT,
    A2DP_SRC_STREAM_START_EVENT,
    A2DP_SRC_STREAM_SUSPEND_EVENT,
#endif
    A2DP_SRC_CMD_MAX,
}A2DP_SRC_CMD_E;

typedef struct
{
    uint16_t total_len;
    uint16_t frame_send_time;
    uint16_t frame_len;
    uint8_t  frame_num;
    uint8_t  codec_type;
    bool     encoded_flag;
    uint8_t  *frame_buffer;
} bth_a2dp_src_send_info;

typedef struct 
{
    A2DP_SRC_CMD_E type;
    uint32_t init_fifo;
    bth_a2dp_src_send_info *send_info;
}bth_a2dp_src_cmd_t;

typedef struct
{
    enum AUD_SAMPRATE_T sample_rate;
    enum AUD_BITS_T bits;
    enum AUD_CHANNEL_NUM_T ch_num;
    uint8_t  codec_type;
    enum packet_type packet_type;
    int outputsize;
    void *a2dp_source_encoder_handle;
    uint8_t* obuffer;
    uint8_t bitpool;
} alsa_a2dp_source_codec_info;

typedef struct
{
    uint16_t total_len;
    uint16_t frame_send_time;
    uint16_t frame_len;
    uint8_t  frame_num;
    uint8_t  codec_type;
    uint16_t input_encode_len;
} alsa_a2dp_source_send_info;

typedef struct alsa_deamon_ctrl
{
    alsa_os_mutex_t interface_lock;
    alsa_os_mutex_t state_lock;
    alsa_state_t state;
    // alsa_os_semaphore_t open_sem;
    alsa_os_semaphore_t start_sem;
    alsa_os_semaphore_t stop_sem;
    // alsa_os_semaphore_t close_sem;
} alsa_a2dp_source_deamon_ctrl_t;

typedef struct
{
    uint8_t inited;
    alsa_os_thread_t send_thread;
    alsa_os_semaphore_t send_semaphore;
    //alsa_os_mq_t mq;
    alsa_os_mutex_t user_lock;
    alsa_state_t user_state[ALSA_A2DP_SOURCE_USER_COUNT];
    //alsa_a2dp_source_stream_t user_stream[ALSA_A2DP_SOURCE_USER_COUNT];
    alsa_a2dp_source_deamon_ctrl_t ctrl;
    alsa_os_mutex_t buffer_mutex;
    alsa_a2dp_source_pcm_state_changed_callback_t pcm_state_changed_cb;
    alsa_a2dp_source_playback_frome_user_callback_t playback_from_user_cb;
    alsa_a2dp_source_codec_info codec_info;
    struct kfifo  data_cache_fifo;
}alsa_a2dp_source_env_t;

typedef struct {
    uint8_t     codec_type;
    uint8_t     sample_bits;
    uint8_t     channel_num;
    uint32_t    sample_rate;
    uint8_t     addr[6];
    uint8_t     min_bitpool;
    uint8_t     max_bitpool;
} alsa_a2dp_source_dest_portinfo_t;

#define DEFAULT_PACKET_TYPE PCM_DATA

static alsa_a2dp_source_env_t a2dp_source_env;

static SRAM_BSS_LOC bth_a2dp_src_cmd_t  a2dp_src_bth_cmd;

typedef void (*audio_sink_a2dp_bt_event_callback)(bth_a2dp_src_cmd_t *src_cmd, unsigned char *addr);

static audio_sink_a2dp_bt_event_callback a2dp_bt_event_cb = NULL;

void alsa_a2dp_source_send_to_bth_handle(bth_a2dp_src_cmd_t *src_cmd, unsigned char *addr)
{
    bt_bdaddr_t bd_addr;

    memcpy(bd_addr.address, addr, 6);
    uint8_t device_id = bt_adapter_get_device_id_byaddr(&bd_addr);

    if (src_cmd->type == A2DP_SRC_START_STREAM_CMD) {
        bes_bt_source_a2dp_stream_buffer_init();
        bes_bt_source_start_a2dp_stream(device_id);
    } else if (src_cmd->type == A2DP_SRC_STOP_STREAM_CMD) {
        bes_bt_source_suspend_a2dp_stream(device_id);
        bes_bt_source_a2dp_stream_buffer_deinit();
    } else if (src_cmd->type == A2DP_SRC_STREAM_DATA_CMD) {
        bes_bt_source_write_a2dp_data(src_cmd->send_info->encoded_flag, src_cmd->send_info->codec_type,
                                src_cmd->send_info->frame_buffer, src_cmd->send_info->total_len, src_cmd->send_info->frame_len);                   
    } else {
        TRACE(1, "send to bth cmd error(%d)!!", src_cmd->type);
    }
}

void alsa_a2dp_register_event_callback(audio_sink_a2dp_bt_event_callback cb)
{
    a2dp_bt_event_cb = cb;
}

static int set_a2dp_source_internal_state(alsa_state_t state)
{
    ASSERT((state >= ALSA_STATE_ERROR && state <= ALSA_STATE_STOP), "%s state %d error", __func__, state);
    alsa_os_mutex_wait(a2dp_source_env.ctrl.state_lock, osWaitForever);
    a2dp_source_env.ctrl.state = state;
    alsa_os_mutex_release(a2dp_source_env.ctrl.state_lock);
    return 0;
}

static alsa_state_t get_a2dp_source_internal_state(void)
{
    alsa_state_t state = ALSA_STATE_ERROR;
    alsa_os_mutex_wait(a2dp_source_env.ctrl.state_lock, osWaitForever);
    state = a2dp_source_env.ctrl.state;
    alsa_os_mutex_release(a2dp_source_env.ctrl.state_lock);
    return state;
}

static int set_a2dp_source_user_state(uint8_t user_id, alsa_state_t state)
{
    ASSERT((user_id >= 0 && user_id < ALSA_A2DP_SOURCE_USER_COUNT), "%s user_id %d error", __func__, user_id);
    ASSERT((state >= ALSA_STATE_ERROR && state <= ALSA_STATE_STOP), "%s state %d error", __func__, state);
    alsa_os_mutex_wait(a2dp_source_env.user_lock, osWaitForever);
    a2dp_source_env.user_state[user_id] = state;
    alsa_os_mutex_release(a2dp_source_env.user_lock);
    return 0;
}

static alsa_state_t get_a2dp_source_user_state(uint8_t user_id)
{
    alsa_state_t state = ALSA_STATE_ERROR;
    ASSERT((user_id >= 0 && user_id < ALSA_A2DP_SOURCE_USER_COUNT), "%s user_id %d error", __func__, user_id);
    ASSERT((state >= ALSA_STATE_ERROR && state <= ALSA_STATE_STOP), "%s state %d error", __func__, state);
    alsa_os_mutex_wait(a2dp_source_env.user_lock, osWaitForever);
    state = a2dp_source_env.user_state[user_id];
    alsa_os_mutex_release(a2dp_source_env.user_lock);
    return state;
}

static void bth_a2dp_source_consume_data_to_send(void *param)
{
    osSemaphoreRelease(a2dp_source_env.send_semaphore);
}

#include "hal_sysfreq.h"
static void bth_a2dp_src_media_send_thread(void *arg)
{
    uint32_t available_len = 0;
    bool send_to_bth_flag = false;
    alsa_state_t playback_state;
    
    TRACE(0, "bth_a2dp_src_media_send_thread entry");
    while(1) 
    {
        osSemaphoreAcquire(a2dp_source_env.send_semaphore, osWaitForever);

        playback_state = get_a2dp_source_internal_state();
        if (playback_state == ALSA_STATE_START) 
        {
            alsa_os_mutex_wait(a2dp_source_env.ctrl.interface_lock, osWaitForever);
            send_to_bth_flag = false;

            if (a2dp_source_env.playback_from_user_cb)
            {
                available_len = a2dp_source_env.playback_from_user_cb(a2dp_src_bth_cmd.send_info->frame_buffer, A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE / 2);
            }
            else 
            {
                TRACE(0, "warning playback_from_user_cb NULL");
                continue;
            }

            switch(a2dp_source_env.codec_info.packet_type)
            {
                case PCM_DATA:
                    a2dp_src_bth_cmd.send_info->codec_type = a2dp_source_env.codec_info.codec_type;
                    a2dp_src_bth_cmd.send_info->encoded_flag = 0;
                    a2dp_src_bth_cmd.send_info->total_len = available_len;
                    send_to_bth_flag = true;
                break;
                case ENCODE_DATA:
                    {
                        // to do
                    }
                break;
            }

            if(send_to_bth_flag && a2dp_bt_event_cb)
            {
                a2dp_src_bth_cmd.type = A2DP_SRC_STREAM_DATA_CMD;
                a2dp_bt_event_cb(&a2dp_src_bth_cmd, g_test_addr.address);
            }

            alsa_os_mutex_release(a2dp_source_env.ctrl.interface_lock);
            uint64_t cur_pull_bttick =  FAST_TICKS_TO_US(hal_fast_sys_timer_get());
            eaudio_a2dp_timer_consumer_tune(A2DP_SOURCE_STREAM_SEND_PERIOD_US, cur_pull_bttick, NULL);
        }
    }
    TRACE(0, "bth_a2dp_src_media_send_thread exit");
}

int alsa_a2dp_source_deamon_playback_open(uint8_t user_id,
                              enum AUD_SAMPRATE_T sample_rate,
                              enum AUD_BITS_T bits,
                              enum AUD_CHANNEL_NUM_T ch_num,
                              uint8_t codec_type,
                              uint8_t bitpool)
{
    alsa_os_mutex_wait(a2dp_source_env.ctrl.interface_lock, osWaitForever);
    alsa_state_t playback_state = get_a2dp_source_internal_state();
    if (playback_state == ALSA_STATE_CLOSE)
    {
        a2dp_source_env.codec_info.codec_type = codec_type;
        a2dp_source_env.codec_info.bits = bits;
        a2dp_source_env.codec_info.ch_num = ch_num;
        a2dp_source_env.codec_info.sample_rate = sample_rate;
        a2dp_source_env.codec_info.packet_type = DEFAULT_PACKET_TYPE;
        a2dp_source_env.codec_info.bitpool = bitpool;

        if(a2dp_source_env.codec_info.packet_type == ENCODE_DATA)
        {
            // to do
        }

        eaudio_a2dp_timer_consumer_init(bth_a2dp_source_consume_data_to_send, (void*)&a2dp_source_env);
        set_a2dp_source_internal_state(ALSA_STATE_OPEN);
    }
    else
    {
        TRACE(1, "%s already init", __func__);
    }
    set_a2dp_source_user_state(user_id, ALSA_STATE_OPEN);
    alsa_os_mutex_release(a2dp_source_env.ctrl.interface_lock);
    return 0;
}

int alsa_a2dp_source_deamon_playback_start(uint8_t user_id)
{
    alsa_state_t playback_state = get_a2dp_source_internal_state();
    if (playback_state == ALSA_STATE_CLOSE)
    {
        TRACE(0, "a2dp_source_deamon not support CLOSE -> START");
        return -1;
    }

    if (playback_state == ALSA_STATE_START)
    {
        // TRACE(0, "playback already start");
        return 0;
    }

    alsa_os_mutex_wait(a2dp_source_env.ctrl.interface_lock, osWaitForever);
    if (playback_state == ALSA_STATE_OPEN || playback_state == ALSA_STATE_STOP)
    {
        set_a2dp_source_internal_state(ALSA_STATE_START);
        if(a2dp_bt_event_cb)
        {
            a2dp_src_bth_cmd.type = A2DP_SRC_START_STREAM_CMD;
            a2dp_bt_event_cb(&a2dp_src_bth_cmd, g_test_addr.address);
        }

        eaudio_a2dp_timer_consumer_start(A2DP_SOURCE_STREAM_SEND_PERIOD_US);
    }

    set_a2dp_source_user_state(user_id, ALSA_STATE_START);
    alsa_os_mutex_release(a2dp_source_env.ctrl.interface_lock);
    return 0;
}

int alsa_a2dp_source_deamon_playback_stop(uint8_t user_id, uint8_t immediate)
{
    alsa_os_mutex_wait(a2dp_source_env.ctrl.interface_lock, osWaitForever);
    uint8_t need_stop_codec = 1;
    for (int i = 0; i < ALSA_A2DP_SOURCE_USER_COUNT; i++)
    {
        alsa_state_t user_state = get_a2dp_source_user_state(i);
        if(user_state == ALSA_STATE_START && i != user_id)
        {
            TRACE(0, "%s not need stop codec. user_state = %d", __func__, user_state);
            need_stop_codec = 0;
            break;
        }
    }
    if(need_stop_codec)
    {
        alsa_state_t playback_state = get_a2dp_source_internal_state();
        if (playback_state != ALSA_STATE_START)
        {
            TRACE(0, "%s not need stop codec. playback_state = %d", __func__, playback_state);
            need_stop_codec = 0;
        }
    }
    if(need_stop_codec)
    {
        if(a2dp_bt_event_cb)
        {
            a2dp_src_bth_cmd.type = A2DP_SRC_STOP_STREAM_CMD;
            a2dp_bt_event_cb(&a2dp_src_bth_cmd, g_test_addr.address);
        }
        eaudio_a2dp_timer_consumer_stop();
        set_a2dp_source_internal_state(ALSA_STATE_STOP);
    }
    set_a2dp_source_user_state(user_id, ALSA_STATE_STOP);
    alsa_os_mutex_release(a2dp_source_env.ctrl.interface_lock);
    return 0;
}

int alsa_a2dp_source_deamon_playback_close(uint8_t user_id)
{
    alsa_os_mutex_wait(a2dp_source_env.ctrl.interface_lock, osWaitForever);
    uint8_t close_codec = 1;
    set_a2dp_source_user_state(user_id, ALSA_STATE_CLOSE);
    for (int i = 0; i < ALSA_A2DP_SOURCE_USER_COUNT; i++)
    {
        alsa_state_t user_state = get_a2dp_source_user_state(i);
        if (!(user_state == ALSA_STATE_CLOSE || user_state == ALSA_STATE_STOP))
        {
            TRACE(0, "user %d state %d, so alsa_deamon cannot close", i, user_state);
            close_codec = 0;
            break;
        }
    }
    if (close_codec)
    {
        //close codec
        set_a2dp_source_internal_state(ALSA_STATE_CLOSE);
        eaudio_a2dp_timer_consumer_deinit();
    }
    alsa_os_mutex_release(a2dp_source_env.ctrl.interface_lock);

    return 0;
}

static int alsa_a2dp_source_deamon_ctrl_init(alsa_a2dp_source_deamon_ctrl_t *ctrl)
{
    if (!ctrl)
    {
        TRACE(0, "%s ctrl NULL error", __func__);
        return -1;
    }

    alsa_os_mutex_t interface_lock = NULL;
    alsa_os_mutex_t state_lock = NULL;
    alsa_os_semaphore_t start_sem = NULL;
    alsa_os_semaphore_t stop_sem = NULL;

    interface_lock = alsa_os_mutex_create();
    if (!interface_lock)
    {
        TRACE(0, "%s interface_lock create error", __func__);
        goto error_exit;
    }

    state_lock = alsa_os_mutex_create();
    if (!state_lock)
    {
        TRACE(0, "%s state_lock create error", __func__);
        goto error_exit;
    }
    start_sem = alsa_os_semaphore_create(1, 0);
    if(!start_sem)
    {
        TRACE(0, "%s start_sem create error", __func__);
        goto error_exit; 
    }
    stop_sem = alsa_os_semaphore_create(1, 0);
    if(!stop_sem)
    {
        TRACE(0, "%s stop_sem create error", __func__);
        goto error_exit; 
    }

    ctrl->interface_lock = interface_lock;
    ctrl->state_lock = state_lock;
    ctrl->start_sem = start_sem;
    ctrl->stop_sem = stop_sem;

    return 0;

error_exit:
    if (interface_lock)
    {
        alsa_os_mutex_delete(interface_lock);
    }
    if (state_lock)
    {
        alsa_os_mutex_delete(state_lock);
    }
    if(start_sem)
    {
        alsa_os_semaphore_delete(start_sem);
    }
    if(stop_sem)
    {
        alsa_os_semaphore_delete(stop_sem);
    }
    return -1;
}

void alsa_a2dp_source_deamon_init(alsa_a2dp_source_playback_frome_user_callback_t playback_from_user_cb,
                      alsa_a2dp_source_capture_to_user_callback_t capture_to_user_cb,
                      alsa_a2dp_source_pcm_state_changed_callback_t pcm_state_changed_cb)
{
    if(a2dp_source_env.inited)
    {
        TRACE(0, "%s inited", __func__);
        return;
    }
    ASSERT(playback_from_user_cb, "%s %d error", __func__, __LINE__);

    memset(&a2dp_source_env, 0, sizeof(alsa_a2dp_source_env_t));
    a2dp_source_env.playback_from_user_cb = playback_from_user_cb;
    a2dp_source_env.pcm_state_changed_cb = pcm_state_changed_cb;

    a2dp_source_env.user_lock = alsa_os_mutex_create();
    if(a2dp_source_env.user_lock == NULL)
    {
        TRACE(0, "%s user_lock create error", __func__);
        goto error_exit;        
    }

    a2dp_source_env.buffer_mutex = alsa_os_mutex_create();
    if (!a2dp_source_env.buffer_mutex)
    {
        TRACE(0, "%s buffer_mutex create error", __func__);
        goto error_exit;
    }

    a2dp_src_bth_cmd.send_info = (bth_a2dp_src_send_info *)calloc(1, sizeof(bth_a2dp_src_send_info));
    if (a2dp_src_bth_cmd.send_info == NULL)
    {
        TRACE(0, "%s send_info calloc failed", __func__);
        goto error_exit;
    }

    a2dp_src_bth_cmd.send_info->frame_buffer = (uint8_t *)calloc(1, A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE);
    if(a2dp_src_bth_cmd.send_info->frame_buffer == NULL)
    {
        TRACE(0, "%s send_info frame_buffer calloc failed", __func__);
        goto error_exit;
    }
    
    ASSERT(!alsa_a2dp_source_deamon_ctrl_init(&a2dp_source_env.ctrl), "%s deamon_ctrl_init error", __func__);

   //init thread
    a2dp_source_env.send_semaphore = alsa_os_semaphore_create(65535u, 0);
    if(a2dp_source_env.send_semaphore == NULL)
    {
        TRACE(0, "%s send_semaphore create error", __func__);
        goto error_exit;
    }
    a2dp_source_env.send_thread = alsa_os_thread_create(bth_a2dp_src_media_send_thread, "bth_a2dp_media_send", (4 * 1024), osPriorityHigh, NULL);
    ASSERT(a2dp_source_env.send_thread, "%s %d error", __func__, __LINE__);
    a2dp_source_env.inited = true;
    return;
error_exit:
    if(a2dp_source_env.user_lock != NULL)
    {
        alsa_os_mutex_delete(a2dp_source_env.user_lock);
    }
    if (a2dp_source_env.buffer_mutex != NULL)
    {
        alsa_os_mutex_delete(a2dp_source_env.buffer_mutex);
    }
    if (a2dp_src_bth_cmd.send_info != NULL)
    {
        free(a2dp_src_bth_cmd.send_info);
    }
    if (a2dp_src_bth_cmd.send_info->frame_buffer != NULL)
    {
        free(a2dp_src_bth_cmd.send_info->frame_buffer);
    }
    if(a2dp_source_env.send_semaphore != NULL)
    {
        alsa_os_semaphore_release(a2dp_source_env.send_semaphore);
    }
    if(a2dp_source_env.send_thread != NULL)
    {
        alsa_os_thread_delete(a2dp_source_env.send_thread);
    }
}

#ifdef UTILS_ESHELL_EN
#include "eshell.h"

static SRAM_BSS_LOC uint8_t __attribute__((aligned(4))) i2s_capture_buffer[A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE];
CQueue i2s_loop_output_queue;
#define I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE (A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE * 4)
static SRAM_BSS_LOC uint8_t i2s_loop_output_queue_buf[I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE];
static uint32_t i2s_capture_handle(uint8_t *buf, uint32_t len)
{
    uint32_t available_queue_len = AvailableOfCQueue(&i2s_loop_output_queue);
    int ret = 0;
    if (available_queue_len >= len) {
        ret = EnCQueue(&i2s_loop_output_queue, buf, len);
        if (CQ_OK != ret)
        {
            TRACE(2,"en queue error. ret %d", ret);
        }
        alsa_a2dp_source_deamon_playback_start(0);
    } else {
        TRACE(0, "queue overflow!!, len:%d", len);
    }
    
    return 0;
}

static void i2s_capture_open(void)
{
    struct AF_STREAM_CONFIG_T cfg;
    memset(&cfg, 0, sizeof(struct AF_STREAM_CONFIG_T));
    cfg.device = AUD_STREAM_USE_I2S0_MASTER;
    cfg.io_path = AUD_IO_PATH_NULL;

    cfg.bits = A2DP_SOURCE_I2S_CAPTURE_BITS;
    cfg.sample_rate = A2DP_SOURCE_I2S_CAPTURE_SAMPLERATE;
    cfg.channel_num = A2DP_SOURCE_I2S_CAPTURE_CHNS;
    cfg.data_ptr = i2s_capture_buffer;
    cfg.data_size =  A2DP_SOURCE_I2S_CAPTURE_DATA_SIZE;
    cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
    cfg.handler = i2s_capture_handle;
    cfg.vol = 10;
    af_stream_open(A2DP_SOURCE_I2S_CAPTURE_STREAM_ID, AUD_STREAM_CAPTURE, &cfg);
    af_stream_start(A2DP_SOURCE_I2S_CAPTURE_STREAM_ID, AUD_STREAM_CAPTURE);
}

static void i2s_capture_close(void)
{
    af_stream_stop(A2DP_SOURCE_I2S_CAPTURE_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_close(A2DP_SOURCE_I2S_CAPTURE_STREAM_ID, AUD_STREAM_CAPTURE);
}

uint32_t alsa_a2dp_source_playback_from_user_callback_test(uint8_t *buf, uint32_t len)
{
    static uint32_t count = 0;
    uint32_t queue_len = LengthOfCQueue(&i2s_loop_output_queue);

    if (queue_len > len) {
        if (CQ_OK != PullCQueue(&i2s_loop_output_queue, buf, len))
        {
            TRACE(0,"PULL queue error.");
        }
        // TRACE(0,"len-%d-%d", queue_len, len);
        // DUMP16("%d ", (uint16_t *)buf, 16);
    } else {
        memset(buf, 0x0, len);
        TRACE(0, "queue underflow!!");
    }

    if (0 == count % 100) {
        TRACE(0,"len-%d-%d", queue_len, len);
        DUMP16("%d ", (uint16_t *)buf, 16);
    }
    count++;

    return len;
}

int alsa_a2dp_source_pcm_state_changed_callback_test(alsa_a2dp_source_stream_t stream, alsa_pcm_state_t state, uint8_t len)
{
    return 0;
}

static void alsa_a2dp_source_test(int argc, char *argv[])
{
    static bool on_off = true;

    if (on_off) {
        if (argc != 2) {
            eshell_putstring_nl("input parameter error!!!");
            return;
        }
        char *param = argv[1];
        eshell_param_macstr_get_array(param, 0, (unsigned char *)&g_test_addr);
        eshell_putstring_nl("alsa_a2dp_source_test 0x%02x %02x %02x %02x %02x %02x", \
                            g_test_addr.address[0], g_test_addr.address[1], g_test_addr.address[2], g_test_addr.address[3], g_test_addr.address[4], g_test_addr.address[5]);

        hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
        alsa_a2dp_register_event_callback(alsa_a2dp_source_send_to_bth_handle);
        InitCQueue(&i2s_loop_output_queue, I2S_LOOP_OUTPUT_QUEUE_BUFFER_SIZE, (CQItemType *)i2s_loop_output_queue_buf);
        i2s_capture_open();
        alsa_a2dp_source_deamon_init(alsa_a2dp_source_playback_from_user_callback_test, NULL,
                                        alsa_a2dp_source_pcm_state_changed_callback_test);
        alsa_a2dp_source_deamon_playback_open(0, AUD_SAMPRATE_48000, AUD_BITS_16, AUD_CHANNEL_NUM_2, BT_A2DP_CODEC_TYPE_SBC, 39);
    } else {
        i2s_capture_close();
        alsa_a2dp_source_deamon_playback_stop(0, 0);
        alsa_a2dp_source_deamon_playback_close(0);
        alsa_a2dp_register_event_callback(NULL);
    }
    on_off = !on_off;

}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "alsa_a2dp_source_test", "alsa_a2dp_source_test [mac addr]", alsa_a2dp_source_test);
#endif
