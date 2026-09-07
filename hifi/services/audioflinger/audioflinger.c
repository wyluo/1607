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
#include "plat_addr_map.h"
#include "audioflinger.h"
#include "cmsis.h"
#ifdef AF_DEVICE_INT_CODEC
#include "codec_int.h"
#endif
#include "hal_cmu.h"
#include "hal_codec.h"
#include "hal_dma.h"
#include "hal_i2s.h"
#include "hal_spdif.h"
#include "hal_tdm.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"

#define AF_TRACE_DEBUG()    TRACE(2,"%s:%d\n", __func__, __LINE__)

/* config params */
#define AF_CODEC_INST                   HAL_CODEC_ID_0
#define AF_BTPCM_INST                   HAL_BTPCM_ID_0

#define PP_PINGPANG(v)                  (v == PP_PING ? PP_PANG : PP_PING)

#define MAX_AUDIO_BUFFER_COUNT          4
#define AUDIO_BUFFER_COUNT              MAX_AUDIO_BUFFER_COUNT
#if (AUDIO_BUFFER_COUNT & 0x1)
#error "AUDIO_BUFFER_COUNT must be an even number"
#endif

/* internal use */
enum AF_BOOL_T {
    AF_FALSE = 0,
    AF_TRUE = 1
};

enum AF_RESULT_T {
    AF_RES_SUCCESS = 0,
    AF_RES_FAILD = 1
};

enum AF_DAC_PA_STATE_T {
    AF_DAC_PA_NULL,
    AF_DAC_PA_ON_TRIGGER,
    AF_DAC_PA_ON_SOFT_START,
    AF_DAC_PA_OFF_TRIGGER,
    AF_DAC_PA_OFF_SOFT_END,
    AF_DAC_PA_OFF_SOFT_END_DONE,
    AF_DAC_PA_OFF_DC_START,
};

//status machine
enum AF_STATUS_T {
    AF_STATUS_NULL = 0x00,
    AF_STATUS_OPEN_CLOSE = 0x01,
    AF_STATUS_STREAM_OPEN_CLOSE = 0x02,
    AF_STATUS_STREAM_START_STOP = 0x04,
    AF_STATUS_STREAM_PAUSE_RESTART = 0x08,
    AF_STATUS_MASK = 0x0F,
};

struct af_stream_ctl_t {
    enum AF_PP_T pp_index;      //pingpong operate
    uint8_t pp_cnt;             //use to count the lost signals
    uint8_t status;             //status machine
    enum AUD_STREAM_USE_DEVICE_T use_device;

    uint32_t hdlr_intvl_ticks;
    uint32_t prev_hdlr_time;
    bool first_hdlr_proc;
    bool intvl_check_en;
};

struct af_stream_cfg_t {
    //used inside
    struct af_stream_ctl_t ctl;

    //dma buf parameters, RAM can be alloced in different way
    uint8_t *dma_buf_ptr;
    uint32_t dma_buf_size;

    //store stream cfg parameters
    struct AF_STREAM_CONFIG_T cfg;

    //dma cfg parameters
#ifdef DYNAMIC_AUDIO_BUFFER_COUNT
    uint8_t dma_desc_cnt;
#endif
    struct HAL_DMA_DESC_T dma_desc[MAX_AUDIO_BUFFER_COUNT];
    struct HAL_DMA_CH_CFG_T dma_cfg;
    uint32_t dma_base;

    //callback function
    AF_STREAM_HANDLER_T handler;
};

static struct af_stream_cfg_t af_stream[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];// = {0,};
static uint8_t af_sig_lost_cnt[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];// = {0,};

enum AF_CODEC_PLAY_HDLR_ID_T {
    AF_CODEC_PLAY_HDLR_ID_0,
#ifdef AUDIO_OUTPUT_DAC2
    AF_CODEC_PLAY_HDLR_ID_1,
#endif
#ifdef AUDIO_OUTPUT_DAC3
    AF_CODEC_PLAY_HDLR_ID_2,
#endif
    AF_CODEC_PLAY_HDLR_ID_QTY,
};

static AF_CODEC_PLAYBACK_POST_HANDLER_T codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_QTY];

#ifdef RTOS

static osThreadId af_thread_tid = NULL;

static void af_thread(void const *argument);
osThreadDef(af_thread, osPriorityAboveNormal, 1, AF_STACK_SIZE, "audio_flinger");
static int af_default_priority;

osMutexId audioflinger_mutex_id = NULL;
osMutexDef(audioflinger_mutex);

#else // !RTOS

static volatile uint32_t af_flag_lock;

#endif // RTOS

static AF_IRQ_NOTIFICATION_T irq_notif;

void af_lock_thread(void)
{
    void * POSSIBLY_UNUSED lr = __builtin_return_address(0);
#ifdef RTOS
    osMutexWait(audioflinger_mutex_id, osWaitForever);
#else
    static void * POSSIBLY_UNUSED locked_lr;
    ASSERT(af_flag_lock == 0, "audioflinger has been locked by %p. LR=%p", (void *)locked_lr, (void *)lr);
    af_flag_lock = 1;
    locked_lr = lr;
#endif
}

void af_unlock_thread(void)
{
    void * POSSIBLY_UNUSED lr = __builtin_return_address(0);
#ifdef RTOS
    osMutexRelease(audioflinger_mutex_id);
#else
    static void * POSSIBLY_UNUSED unlocked_lr;
    ASSERT(af_flag_lock == 1, "audioflinger not locked before (lastly unlocked by %p). LR=%p", (void *)unlocked_lr, (void *)lr);
    af_flag_lock = 0;
    unlocked_lr = lr;
#endif
}

static inline int af_get_role_id_stream(const struct af_stream_cfg_t *role,
                                        enum AUD_STREAM_ID_T *rid, enum AUD_STREAM_T *rstream)
{
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;

    for (id = 0; id < AUD_STREAM_ID_NUM; id++) {
        for (stream = 0; stream < AUD_STREAM_NUM; stream++) {
            if (role == &af_stream[id][stream]) {
                *rid = id;
                *rstream = stream;
                return 0;
            }
        }
    }

    return -1;
}

//used by dma irq and af_thread
static inline struct af_stream_cfg_t *af_get_stream_role(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    ASSERT(id < AUD_STREAM_ID_NUM, "[%s] Bad id=%d", __func__, id);
    ASSERT(stream < AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);

    return &af_stream[id][stream];
}

static void af_set_status(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AF_STATUS_T status)
{
    struct af_stream_cfg_t *role = NULL;

    role = af_get_stream_role(id, stream);

    role->ctl.status |= status;
}

static void af_clear_status(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AF_STATUS_T status)
{
    struct af_stream_cfg_t *role = NULL;

    role = af_get_stream_role(id, stream);

    role->ctl.status &= ~status;
}

//get current stream config parameters
uint32_t af_stream_get_cfg(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                           struct AF_STREAM_CONFIG_T **cfg, bool needlock)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;

    if (needlock) {
        af_lock_thread();
    }
    role = af_get_stream_role(id, stream);
    //check stream is open
    if (role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) {
        *cfg = &(role->cfg);
        ret = AF_RES_SUCCESS;
    } else {
        ret = AF_RES_FAILD;
    }
    if (needlock) {
        af_unlock_thread();
    }
    return ret;
}

static uint32_t POSSIBLY_UNUSED af_codec_get_sample_count(uint32_t size, enum AUD_BITS_T bits, enum AUD_CHANNEL_NUM_T chans)
{
    uint32_t div;

    if (bits <= AUD_BITS_16) {
        div = 2;
    } else {
        div = 4;
    }
    div *= chans;
    return size / div;
}

static void POSSIBLY_UNUSED af_zero_mem(void *dst, unsigned int size)
{
    uint32_t *d = dst;
    uint32_t count = size / 4;

    while (count--) {
        *d++ = 0;
    }
}

static bool af_codec_playback_pre_handler(uint8_t *buf, uint32_t len, const struct af_stream_cfg_t *role)
{
    return false;
}

static void af_codec_playback_post_handler(uint8_t *buf, uint32_t len, enum AUD_STREAM_ID_T id,
                                            const struct af_stream_cfg_t *role)
{
}

static void _config_handler_interval_check(struct af_stream_cfg_t *role, const struct AF_STREAM_CONFIG_T *cfg)
{
    uint32_t rate;
    uint32_t samp_size;
    uint32_t us;
    uint32_t ticks;
    uint32_t tmp_samp_cnt;

    if (role->ctl.use_device == AUD_STREAM_USE_DPD_RX) {
        // Not support yet
        role->ctl.intvl_check_en = false;
        return;
    }

    role->ctl.intvl_check_en = true;

    rate = cfg->sample_rate;
    if (role->ctl.use_device == AUD_STREAM_USE_BT_PCM) {
        // BT-PCM is not a real PCM stream, but a CVSD or MSBC stream
        rate = AUD_SAMPRATE_8000;
    }

    if (cfg->bits == AUD_BITS_24 || cfg->bits == AUD_BITS_32) {
        samp_size = 4;
    } else {
        samp_size = 2;
    }

    tmp_samp_cnt = cfg->data_size / 2 / samp_size / cfg->channel_num;
    us = (uint32_t)((float)(tmp_samp_cnt) * 1000 / ((float)rate / 1000) + 0.5);
#ifdef TIMER1_BASE
    ticks = US_TO_FAST_TICKS(us);
#else
    ticks = US_TO_TICKS(us);
#endif

    role->ctl.hdlr_intvl_ticks = ticks;

#if 0
    enum AUD_STREAM_ID_T id = -1;
    enum AUD_STREAM_T stream = -1;

    af_get_role_id_stream(role, &id, &stream);

    TRACE(0, "[%s] id=%d stream=%d rate=%u samp_size=%d chans=%d size=%u us=%d",
          __func__, id, stream, rate, samp_size, role->cfg.channel_num, role->cfg.data_size, us);
#endif
}

static uint32_t _get_fast_time_stamp(void)
{
#ifdef TIMER1_BASE
    return hal_fast_sys_timer_get();
#else
    return hal_sys_timer_get();
#endif
}

static uint32_t _fast_time_to_us(uint32_t ticks)
{
#ifdef TIMER1_BASE
    return FAST_TICKS_TO_US(ticks);
#else
    return TICKS_TO_US(ticks);
#endif
}

#ifdef ADVANCE_FILL_ENABLED
void af_pre_fill_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t pre_fill_seq)
{
    uint8_t *buf=NULL;
    uint32_t len;
    struct af_stream_cfg_t *role=NULL;

    role = af_get_stream_role(id, stream);
    bool skip_handler = false;
    len = role->dma_buf_size / 2;
    //for cp delay
    if (0 == pre_fill_seq) {
        buf = role->dma_buf_ptr;
        role->handler(buf, len);
    } else {
        buf = role->dma_buf_ptr + (pre_fill_seq-1)*len;
        skip_handler = af_codec_playback_pre_handler(buf, len, role);
        if (!skip_handler) {
            role->handler(buf, len);
        }
        af_codec_playback_post_handler(buf, len, id, role);
    }
}
#endif

static inline void af_thread_stream_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t lock;
    struct af_stream_cfg_t *role=NULL;
    uint32_t dma_addr=0, hw_pos=0;
    uint8_t *buf=NULL;
    uint32_t len;
    uint32_t pp_cnt;
    bool codec_playback=false;
    bool skip_handler=false;
    enum AF_PP_T pp_index;

    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if (role->handler && (role->ctl.status & AF_STATUS_STREAM_START_STOP)) {
        lock = int_lock();
        pp_cnt = role->ctl.pp_cnt;
        role->ctl.pp_cnt = 0;
        int_unlock(lock);

        af_sig_lost_cnt[id][stream] = pp_cnt - 1;
        if (af_sig_lost_cnt[id][stream]) {
            TRACE(3,"af_thread:WARNING: id=%d stream=%d lost %u signals", id, stream, af_sig_lost_cnt[id][stream]);
        }

        pp_index = role->ctl.pp_index;

        // Get PP index from accurate DMA pos
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_addr = dma_rpc_get_cur_dma_addr(id, stream);
        } else
#endif
        {
            dma_addr = af_stream_get_cur_dma_addr(id, stream);
        }
        hw_pos = dma_addr - (uint32_t)role->dma_buf_ptr;
        if (hw_pos > role->dma_buf_size) {
            TRACE(3,"af_thread: Failed to get valid dma addr for id=%d stream=%d: 0x%08x", id, stream, dma_addr);
        }
#ifndef CHIP_BEST1000
        if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
            uint32_t chan_size;

            chan_size = role->dma_buf_size / role->cfg.channel_num;

            if (hw_pos <= role->dma_buf_size) {
                hw_pos = hw_pos % chan_size;
                if (hw_pos < chan_size / 2) {
                    pp_index = PP_PANG;
                } else if (hw_pos < chan_size) {
                    pp_index = PP_PING;
                }
            }
            if (pp_index == PP_PING) {
                buf = role->dma_buf_ptr;
            } else {
                buf = role->dma_buf_ptr + chan_size / 2;
            }
        } else
#endif
        {
            if (hw_pos < role->dma_buf_size / 2) {
                pp_index = PP_PANG;
            } else if (hw_pos < role->dma_buf_size) {
                pp_index = PP_PING;
            }
            if (pp_index == PP_PING) {
                buf = role->dma_buf_ptr;
            } else {
                buf = role->dma_buf_ptr + role->dma_buf_size / 2;
            }
        }

        if (role->ctl.intvl_check_en) {
            bool intvl_err = false;
            uint32_t cur_fast_time = _get_fast_time_stamp();

            if (pp_index == role->ctl.pp_index) {
                if (cur_fast_time - role->ctl.prev_hdlr_time >= 2 * role->ctl.hdlr_intvl_ticks) {
                    intvl_err = true;
                }
            } else {
                intvl_err = true;
            }
            if (role->ctl.first_hdlr_proc) {
                role->ctl.first_hdlr_proc = false;
            } else {
                if (intvl_err) {
                    TRACE(3,"af_thread:WARNING: id=%d stream=%d hdlr intvl ERROR: %u us (expecting %u)",
                          id, stream, _fast_time_to_us(cur_fast_time - role->ctl.prev_hdlr_time), _fast_time_to_us(role->ctl.hdlr_intvl_ticks));
                }
            }
            role->ctl.prev_hdlr_time = cur_fast_time;
        }

        role->ctl.pp_index = PP_PINGPANG(pp_index);

        if (stream == AUD_STREAM_PLAYBACK
                && ((role->ctl.use_device == AUD_STREAM_USE_INT_CODEC)
                    || (role->ctl.use_device == AUD_STREAM_USE_INT_CODEC2)
                    || (role->ctl.use_device == AUD_STREAM_USE_INT_CODEC3)
                    || (role->ctl.use_device == AUD_STREAM_USE_I2S0_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_I2S1_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_TDM0_MASTER)
                    || (role->ctl.use_device == AUD_STREAM_USE_TDM1_MASTER))) {
            codec_playback = true;
        } else {
            codec_playback = false;
        }

        skip_handler = false;
        len = role->dma_buf_size / 2;

        if (codec_playback) {
            skip_handler = af_codec_playback_pre_handler(buf, len, role);
        }

        if (!skip_handler) {
            role->handler(buf, len);
        }

        if (codec_playback) {
            af_codec_playback_post_handler(buf, len, id, role);
        }

#if defined(RTOS) && defined(AF_STREAM_ID_0_PLAYBACK_FADEOUT)
        if (id == AUD_STREAM_ID_0 && stream == AUD_STREAM_PLAYBACK
                && role->ctl.use_device == AUD_STREAM_USE_INT_CODEC) {
            af_stream_fadeout_process(role, buf, len);
        }
#endif

        if (role->ctl.pp_cnt) {
            TRACE(3,"af_thread:WARNING: id=%d stream=%d hdlr ran too long (pp_cnt=%u)", id, stream, role->ctl.pp_cnt);
        }
    }

    af_unlock_thread();
}

#ifdef RTOS

static void af_thread(void const *argument)
{
    osEvent evt;
    uint32_t signals = 0;
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;

    while (1) {
        //wait any signal
        evt = osSignalWait(0x0, osWaitForever);
        signals = evt.value.signals;
        // TRACE(3,"[%s] status = %x, signals = %d", __func__, evt.status, evt.value.signals);

        if (evt.status == osEventSignal) {
            for (uint8_t i=0; i<AUD_STREAM_ID_NUM * AUD_STREAM_NUM; i++) {
                if (signals & (1 << i)) {
                    id = (enum AUD_STREAM_ID_T)(i >> 1);
                    stream = (enum AUD_STREAM_T)(i & 1);
#ifdef CODEC_ERROR_HANDLING
                    af_ping_supervisor(id, stream);
#endif
                    af_thread_stream_handler(id, stream);
                }
            }
        } else {
            TRACE(2,"[%s] ERROR: evt.status = %d", __func__, evt.status);
            continue;
        }
    }
}

#else // !RTOS

#include "cmsis.h"
static volatile uint32_t af_flag_open;
static volatile uint32_t af_flag_signal;

static void af_set_flag(volatile uint32_t *flag, uint32_t set)
{
    uint32_t lock;

    lock = int_lock();
    *flag |= set;
    int_unlock(lock);
}

static void af_clear_flag(volatile uint32_t *flag, uint32_t clear)
{
    uint32_t lock;

    lock = int_lock();
    *flag &= ~clear;
    int_unlock(lock);
}

static bool af_flag_active(volatile uint32_t *flag, uint32_t bits)
{
    return !!(*flag & bits);
}

void af_thread(void const *argument)
{
    uint32_t lock;
    uint32_t i;
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;

    if (af_flag_open == 0) {
        return;
    }

    for (i = 0; i < AUD_STREAM_ID_NUM * AUD_STREAM_NUM; i++) {
        if (!af_flag_active(&af_flag_signal, 1 << i)) {
            continue;
        }
        af_clear_flag(&af_flag_signal, 1 << i);

        id = (enum AUD_STREAM_ID_T)(i >> 1);
        stream = (enum AUD_STREAM_T)(i & 1);

#ifdef CODEC_ERROR_HANDLING
        af_ping_supervisor(id, stream);
#endif
        af_thread_stream_handler(id, stream);
    }

    lock = int_lock();
    if (af_flag_signal == 0) {
        hal_cpu_wake_unlock(AF_CPU_WAKE_USER);
    }
    int_unlock(lock);
}

#endif // !RTOS

static void af_dma_irq_handler(uint8_t ch, uint32_t remain_dst_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    struct af_stream_cfg_t *role = NULL;

    //initial parameter
    for (uint8_t id = 0; id < AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream = 0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);

            if (role->dma_cfg.ch == ch) {
                role->ctl.pp_cnt++;
                // TRACE(4,"[%s] id = %d, stream = %d, ch = %d", __func__, id, stream, ch);
                // TRACE(2,"[%s] PLAYBACK pp_cnt = %d", __func__, role->ctl.pp_cnt);
                if (irq_notif) {
                    irq_notif(id, stream);
                }
#ifdef RTOS
                osSignalSet(af_thread_tid, 0x01 << (id * 2 + stream));
#else
                af_set_flag(&af_flag_signal, 0x01 << (id * 2 + stream));
                hal_cpu_wake_lock(AF_CPU_WAKE_USER);
#endif
                return;
            }
        }
    }

    //invalid dma irq
    ASSERT(0, "[%s] ERROR: channel id = %d", __func__, ch);
}

#ifdef __CODEC_ASYNC_CLOSE__
static void af_codec_async_close(void)
{
    af_lock_thread();
    codec_int_close(CODEC_CLOSE_ASYNC_REAL);
    af_unlock_thread();
}
#endif

void *af_thread_tid_get(void)
{
#ifdef RTOS
    return (void *)af_thread_tid;
#else
    return NULL;
#endif
}

POSSIBLY_UNUSED static void af_set_dac_dc_offset(void)
{
#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    int32_t dc_l, dc_r;
    uint32_t max_dc, max_scale = AF_CODEC_DC_MAX_SCALE_2;
#else
    int16_t dc_l, dc_r;
    uint16_t max_dc, max_scale = AF_CODEC_DC_MAX_SCALE;
#endif
    float attn;

#ifdef AUDIO_OUTPUT_DC_AUTO_CALIB
    // Dig DC value comes from calibration cfg structure
    hal_codec_get_dig_dc_calib_value_high_dre_gain(&dc_l, &dc_r);
#else
    // Dig DC value comes from EFUSE
    analog_aud_get_dc_calib_value(&dc_l, &dc_r);
#endif
    if (ABS(dc_l) >= ABS(dc_r)) {
        max_dc = ABS(dc_l);
    } else {
        max_dc = ABS(dc_r);
    }
    ASSERT(max_dc + 1 < max_scale, "Bad dc values: (%d, %d)", dc_l, dc_r);
    if (max_dc) {
        attn = 1 - (float)(max_dc + 1) / max_scale;
    } else {
        attn = 1;
    }
    hal_codec_set_dac_dc_gain_attn(attn);
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
    dac_dc[0] = dc_l;
    dac_dc[1] = dc_r;
#else
    hal_codec_set_dac_dc_offset(dc_l, dc_r);
#endif
}

uint32_t af_open(void)
{
    AF_TRACE_DEBUG();
    struct af_stream_cfg_t *role = NULL;

#ifdef RTOS
    if (audioflinger_mutex_id == NULL) {
        audioflinger_mutex_id = osMutexCreate((osMutex(audioflinger_mutex)));
    }
#endif

    af_lock_thread();

#ifdef AUDIO_OUTPUT_DC_CALIB
    if (!dac_dc_valid) {
        af_set_dac_dc_offset();
        dac_dc_valid = true;
    }
#endif

    af_stream_sw_gain_init();

#ifdef AUDIO_OUTPUT_SW_GAIN
    hal_codec_set_sw_output_coef_callback(af_codec_dac1_output_gain_changed);
#endif

#ifdef AUDIO_OUTPUT_DAC2_SW_GAIN
    hal_codec_set_dac2_sw_output_coef_callback(af_codec_dac2_output_gain_changed);
#endif

#ifdef AUDIO_OUTPUT_DAC3_SW_GAIN
    hal_codec_set_dac3_sw_output_coef_callback(af_codec_dac3_output_gain_changed);
#endif

#ifdef __CODEC_ASYNC_CLOSE__
    codec_int_set_close_handler(af_codec_async_close);
#endif

    //initial parameters
    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream=0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);

            if (role->ctl.status == AF_STATUS_NULL) {
                role->dma_buf_ptr = NULL;
                role->dma_buf_size = 0;
                role->ctl.status = AF_STATUS_OPEN_CLOSE;
                role->ctl.use_device = AUD_STREAM_USE_DEVICE_NULL;
                role->dma_cfg.ch = HAL_DMA_CHAN_NONE;
            } else {
                ASSERT(0, "[%s] ERROR: id = %d, stream = %d", __func__, id, stream);
            }
        }
    }

#ifdef RTOS
    if (af_thread_tid == NULL) {
        af_thread_tid = osThreadCreate(osThread(af_thread), NULL);
        af_default_priority = af_get_priority();
        osSignalSet(af_thread_tid, 0x0);
    }
#endif

    af_unlock_thread();

#ifdef CODEC_ERROR_HANDLING
    af_supervisor_init();
#endif
    return AF_RES_SUCCESS;
}

static void af_stream_update_dma_buffer(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, struct af_stream_cfg_t *role, const struct AF_STREAM_CONFIG_T *cfg)
{
    int i;
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_DESC_T *dma_desc, *next_desc;
    struct HAL_DMA_CH_CFG_T *dma_cfg;
    int irq;
    uint32_t desc_xfer_size;
    uint32_t align;
    uint8_t samp_size;
    enum HAL_DMA_WIDTH_T width;
#ifndef CHIP_BEST1000
    bool dma_2d_en;
    uint32_t chan_desc_xfer_size = 0;
#endif

    dma_desc = &role->dma_desc[0];
    dma_cfg = &role->dma_cfg;

#ifdef CODEC_DSD
    if (stream == AUD_STREAM_PLAYBACK && role->cfg.device == AUD_STREAM_USE_INT_CODEC) {
        if (dma_cfg->dst_periph == HAL_AUDMA_DSD_TX) {
            dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        } else {
            dma_cfg->dst_bsize = HAL_DMA_BSIZE_4;
        }
    }
#endif

    if (role->cfg.device == AUD_STREAM_USE_BT_PCM) {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->try_burst = 0;
    }

    role->dma_buf_ptr = cfg->data_ptr;
    role->dma_buf_size = cfg->data_size;

    if (cfg->bits == AUD_BITS_24 || cfg->bits == AUD_BITS_32) {
        width = HAL_DMA_WIDTH_WORD;
        samp_size = 4;
    } else if (cfg->bits == AUD_BITS_16) {
        width = HAL_DMA_WIDTH_HALFWORD;
        samp_size = 2;
    } else {
        ASSERT(false, "%s: Invalid stream config bits=%d", __func__, cfg->bits);
        width = HAL_DMA_WIDTH_BYTE;
        samp_size = 1;
    }

#ifdef DYNAMIC_AUDIO_BUFFER_COUNT
    uint32_t desc_cnt;

    desc_cnt = (cfg->data_size / samp_size + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE;
    if (desc_cnt < 2) {
        desc_cnt = 2;
    } else if (desc_cnt & (desc_cnt - 1)) {
        desc_cnt = 1 << (31 - __CLZ(desc_cnt) + 1);
    }
    TRACE(4,"%s: desc_cnt=%u data_size=%u samp_size=%u", __func__, desc_cnt, cfg->data_size, samp_size);
    ASSERT(MIN_AUDIO_BUFFER_COUNT <= desc_cnt && desc_cnt <= MAX_AUDIO_BUFFER_COUNT, "%s: Bad desc_cnt=%u", __func__, desc_cnt);
    role->dma_desc_cnt = desc_cnt;
#endif

    desc_xfer_size = cfg->data_size / AUDIO_BUFFER_COUNT;

#ifndef CHIP_BEST1000
    if (cfg->chan_sep_buf && cfg->channel_num > AUD_CHANNEL_NUM_1) {
        dma_2d_en = true;
    } else {
        dma_2d_en = false;
    }

    if (dma_2d_en) {
        enum HAL_DMA_BSIZE_T bsize;
        uint8_t burst_size;

        chan_desc_xfer_size = desc_xfer_size / cfg->channel_num;

        if (stream == AUD_STREAM_PLAYBACK) {
            bsize = dma_cfg->src_bsize;
        } else {
            bsize = dma_cfg->dst_bsize;
        }
        if (bsize == HAL_DMA_BSIZE_1) {
            burst_size = 1;
        } else if (bsize == HAL_DMA_BSIZE_4) {
            burst_size = 4;
        } else {
            burst_size = 8;
        }
        align = burst_size * samp_size * cfg->channel_num;
        // Ensure word-aligned too
        if (align & 0x1) {
            align *= 4;
        } else if (align & 0x2) {
            align *= 2;
        }
    } else
#endif
    {
        align = 4;
    }
    ASSERT(desc_xfer_size * AUDIO_BUFFER_COUNT == cfg->data_size && (desc_xfer_size % align) == 0,
           "%s: Dma data size is not aligned: data_size=%u AUDIO_BUFFER_COUNT=%u align=%u",
           __func__, cfg->data_size, AUDIO_BUFFER_COUNT, align);

    dma_cfg->dst_width = width;
    dma_cfg->src_width = width;
    dma_cfg->src_tsize = desc_xfer_size / samp_size;

    for (i = 0; i < AUDIO_BUFFER_COUNT; i++) {
        if (i == AUDIO_BUFFER_COUNT - 1) {
            next_desc = &dma_desc[0];
            irq = 1;
        } else {
            next_desc = &dma_desc[i + 1];
            if (i == AUDIO_BUFFER_COUNT / 2 - 1) {
                irq = 1;
            } else {
                irq = 0;
            }
        }

        if (stream == AUD_STREAM_PLAYBACK) {
#ifndef CHIP_BEST1000
            if (dma_2d_en) {
                dma_cfg->src = (uint32_t)(role->dma_buf_ptr + chan_desc_xfer_size * i);
            } else
#endif
            {
                dma_cfg->src = (uint32_t)(role->dma_buf_ptr + desc_xfer_size * i);
            }
        } else {
#ifndef CHIP_BEST1000
            if (dma_2d_en) {
                dma_cfg->dst = (uint32_t)(role->dma_buf_ptr + chan_desc_xfer_size * i);
            } else
#endif
            {
                dma_cfg->dst = (uint32_t)(role->dma_buf_ptr + desc_xfer_size * i);
            }
        }
#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_init_desc(&dma_desc[i], dma_cfg, next_desc, irq);
        } else
#endif
        {
            dma_ret = hal_audma_init_desc(&dma_desc[i], dma_cfg, next_desc, irq);
        }
        ASSERT(dma_ret == HAL_DMA_OK, "[%s] Failed to init dma desc for stream %d: ret=%d", __func__, stream, dma_ret);
    }

    _config_handler_interval_check(role, cfg);
}

// Support memory<-->peripheral
// Note: Do not support peripheral <--> peripheral

uint32_t af_stream_open(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg)
{
    AF_TRACE_DEBUG();
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;
    struct HAL_DMA_CH_CFG_T *dma_cfg = NULL;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    ASSERT(cfg->data_ptr != NULL, "[%s] ERROR: data_ptr == NULL!!!", __func__);
    ASSERT(((uint32_t)cfg->data_ptr) % 4 == 0, "[%s] ERROR: data_ptr(%p) is not align!!!", __func__, cfg->data_ptr);
    ASSERT(cfg->data_size != 0, "[%s] ERROR: data_size == 0!!!", __func__);
#ifndef CHIP_BEST1000
    if (cfg->chan_sep_buf && cfg->channel_num > AUD_CHANNEL_NUM_1) {
        ASSERT(cfg->device == AUD_STREAM_USE_INT_CODEC || cfg->device == AUD_STREAM_USE_INT_CODEC2 ||
               cfg->device == AUD_STREAM_USE_INT_CODEC3 ||
               cfg->device == AUD_STREAM_USE_I2S0_MASTER || cfg->device == AUD_STREAM_USE_I2S0_SLAVE ||
               cfg->device == AUD_STREAM_USE_I2S1_MASTER || cfg->device == AUD_STREAM_USE_I2S1_SLAVE ||
               cfg->device == AUD_STREAM_USE_TDM0_MASTER || cfg->device == AUD_STREAM_USE_TDM0_SLAVE ||
               cfg->device == AUD_STREAM_USE_TDM1_MASTER || cfg->device == AUD_STREAM_USE_TDM1_SLAVE,
               "[%s] ERROR: Unsupport chan_sep_buf for device %d", __func__, cfg->device);
    }
#endif

    ret = AF_RES_FAILD;

    af_lock_thread();

    //check af is open
    if (role->ctl.status != AF_STATUS_OPEN_CLOSE) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        goto _exit;
    }

    role->cfg = *cfg;

    device = cfg->device;
    role->ctl.use_device = device;

    dma_cfg = &role->dma_cfg;
    memset(dma_cfg, 0, sizeof(*dma_cfg));

    if (device == AUD_STREAM_USE_BT_PCM) {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->try_burst = 0;
    } else {
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_4;

#ifndef CHIP_BEST1000
        // If channel num > 1, burst size should be set to 1 for:
        // 1) all playback streams with 2D DMA enabled; or
        // 2) internal codec capture streams with 2D DMA disabled.
        if (cfg->channel_num > AUD_CHANNEL_NUM_1 &&
                ((stream == AUD_STREAM_PLAYBACK && cfg->chan_sep_buf) ||
                 (stream == AUD_STREAM_CAPTURE && !cfg->chan_sep_buf &&
                  (device == AUD_STREAM_USE_INT_CODEC
                   || device == AUD_STREAM_USE_INT_CODEC2)))) {
            dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        } else
#endif
        {
            dma_cfg->src_bsize = HAL_DMA_BSIZE_4;
        }
        dma_cfg->try_burst = 1;
    }

    dma_cfg->handler = af_dma_irq_handler;

    if (stream == AUD_STREAM_PLAYBACK) {
        AF_TRACE_DEBUG();
        dma_cfg->src_periph = (enum HAL_DMA_PERIPH_T)0;
        dma_cfg->type = HAL_DMA_FLOW_M2P_DMA;

        //open device and stream
        if (0) {
#ifdef AF_DEVICE_EXT_CODEC
        } else if (device == AUD_STREAM_USE_EXT_CODEC) {
            AF_TRACE_DEBUG();
            tlv32aic32_open();
            tlv32aic32_stream_open(stream);

            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#endif
#ifdef AF_DEVICE_I2S
        } else if (device == AUD_STREAM_USE_I2S0_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif
        } else if (device == AUD_STREAM_USE_I2S0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_I2S1_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif
        } else if (device == AUD_STREAM_USE_I2S1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#endif
#endif
#ifdef AF_DEVICE_TDM
        } else if (device == AUD_STREAM_USE_TDM0_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif
        } else if (device == AUD_STREAM_USE_TDM0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S0_TX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_TDM1_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif
        } else if (device == AUD_STREAM_USE_TDM1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->dst_periph = HAL_AUDMA_I2S1_TX;
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
        } else if (device == AUD_STREAM_USE_INT_CODEC) {
            AF_TRACE_DEBUG();
            codec_int_open();
            codec_int_stream_open(stream);

#ifdef AUDIO_OUTPUT_SW_GAIN
#ifdef AUDIO_OUTPUT_SW_LIMITER
            FLOATLIMITER_ERROR limiter_err;

            FloatLimiterP = CreateFloatLimiter(FloatLimiterMem, FL_ATTACK_DEFAULT_MS, FL_RELEASE_DEFAULT_MS, FL_THRESHOLD, MAX_CHANEL, MAX_SAMPLERATE, MAX_SAMPLEBIT);

            limiter_err = SetFloatLimiterNChannels(FloatLimiterP, cfg->channel_num);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleRate(FloatLimiterP, cfg->sample_rate);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleBit(FloatLimiterP, cfg->bits);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
#endif
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#ifdef AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC
            af_stream_sw_gain_enable(id, stream, true);
#endif
#endif


#ifdef CODEC_DSD
            if (af_dsd_enabled) {
                dma_cfg->dst_periph = HAL_AUDMA_DSD_TX;
                dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
            } else
#endif
            {
                dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX;
            }
#endif
#ifdef AUDIO_OUTPUT_DAC2
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            AF_TRACE_DEBUG();
            codec2_int_open();
            codec2_int_stream_open(stream);
            dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX2;
#ifdef AUDIO_OUTPUT_DAC2_SW_GAIN
#ifdef AUDIO_OUTPUT_DAC2_SW_LIMITER
            FLOATLIMITER_ERROR limiter_err;

            Dac2FloatLimiterP = CreateFloatLimiter(Dac2FloatLimiterMem, FL_ATTACK_DEFAULT_MS, FL_RELEASE_DEFAULT_MS, FL_THRESHOLD, MAX_CHANEL, MAX_SAMPLERATE, MAX_SAMPLEBIT);

            limiter_err = SetFloatLimiterNChannels(Dac2FloatLimiterP, cfg->channel_num);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleRate(Dac2FloatLimiterP, cfg->sample_rate);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleBit(Dac2FloatLimiterP, cfg->bits);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
#endif
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif /* #ifdef AUDIO_OUTPUT_DAC2_SW_GAIN */
#endif
#ifdef AUDIO_OUTPUT_DAC3
        } else if (device == AUD_STREAM_USE_INT_CODEC3) {
            AF_TRACE_DEBUG();
            codec3_int_open();
            codec3_int_stream_open(stream);
            dma_cfg->dst_periph = HAL_AUDMA_CODEC_TX3;
#ifdef AUDIO_OUTPUT_DAC3_SW_GAIN
#ifdef AUDIO_OUTPUT_DAC3_SW_LIMITER
            FLOATLIMITER_ERROR limiter_err;

            Dac3FloatLimiterP = CreateFloatLimiter(Dac3FloatLimiterMem, FL_ATTACK_DEFAULT_MS, FL_RELEASE_DEFAULT_MS, FL_THRESHOLD, MAX_CHANEL, MAX_SAMPLERATE, MAX_SAMPLEBIT);

            limiter_err = SetFloatLimiterNChannels(Dac3FloatLimiterP, cfg->channel_num);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleRate(Dac3FloatLimiterP, cfg->sample_rate);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
            limiter_err = SetFloatLimiterSampleBit(Dac3FloatLimiterP, cfg->bits);
            if (limiter_err != FLOATLIMIT_OK) {
                goto _exit;
            }
#endif
            af_stream_sw_gain_open(id, stream, cfg->sample_rate, cfg->bits, cfg->channel_num,
                                    AUDIO_OUTPUT_SW_GAIN_MODE_IIR);
#endif /* #ifdef AUDIO_OUTPUT_DAC3_SW_GAIN */
#endif
#ifdef AF_DEVICE_SPDIF
        } else if (device == AUD_STREAM_USE_SPDIF0) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_0, stream);
            dma_cfg->dst_periph = HAL_AUDMA_SPDIF0_TX;
#ifdef SPDIF1_BASE
        } else if (device == AUD_STREAM_USE_SPDIF1) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_1, stream);
            dma_cfg->dst_periph = HAL_AUDMA_SPDIF1_TX;
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
        } else if (device == AUD_STREAM_USE_BT_PCM) {
            AF_TRACE_DEBUG();
            hal_btpcm_open(AF_BTPCM_INST, stream);
            dma_cfg->dst_periph = HAL_AUDMA_BTPCM_TX;
#endif
#ifdef AUDIO_ANC_FB_MC
        } else if (device == AUD_STREAM_USE_MC) {
            AF_TRACE_DEBUG();
            hal_codec_mc_enable();
            dma_cfg->dst_periph = HAL_AUDMA_MC_RX;
#endif
        } else {
            ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
        }

#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_cfg->ch = dma_rpc_get_chan(dma_cfg->dst_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = dma_rpc_get_base_addr(dma_cfg->ch);
        } else
#endif
        {
            dma_cfg->ch = hal_audma_get_chan(dma_cfg->dst_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = hal_audma_get_base_addr(dma_cfg->ch);
        }

    } else { // CAPTURE
        AF_TRACE_DEBUG();
        dma_cfg->dst_periph = (enum HAL_DMA_PERIPH_T)0;
        dma_cfg->type = HAL_DMA_FLOW_P2M_DMA;

        //open device and stream
        if (0) {
#ifdef AF_DEVICE_EXT_CODEC
        } else if (device == AUD_STREAM_USE_EXT_CODEC) {
            AF_TRACE_DEBUG();
            tlv32aic32_open();
            tlv32aic32_stream_open(stream);

            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#endif
#ifdef AF_DEVICE_I2S
        } else if (device == AUD_STREAM_USE_I2S0_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
        } else if (device == AUD_STREAM_USE_I2S0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_I2S1_MASTER) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
        } else if (device == AUD_STREAM_USE_I2S1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_i2s_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
#endif
#endif
#ifdef AF_DEVICE_TDM
        } else if (device == AUD_STREAM_USE_TDM0_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
            AF_TRACE_DEBUG();
        } else if (device == AUD_STREAM_USE_TDM0_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_0, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S0_RX;
#ifdef I2S1_BASE
        } else if (device == AUD_STREAM_USE_TDM1_MASTER) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_MASTER);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
        } else if (device == AUD_STREAM_USE_TDM1_SLAVE) {
            AF_TRACE_DEBUG();
            hal_tdm_open(HAL_I2S_ID_1, stream, HAL_I2S_MODE_SLAVE);
            dma_cfg->src_periph = HAL_AUDMA_I2S1_RX;
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
        } else if (device == AUD_STREAM_USE_INT_CODEC) {
            AF_TRACE_DEBUG();
            codec_int_open();
            codec_int_stream_open(stream);
            dma_cfg->src_periph = HAL_AUDMA_CODEC_RX;
#endif
#ifdef AUDIO_OUTPUT_DAC2
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            AF_TRACE_DEBUG();
            codec2_int_open();
            codec2_int_stream_open(stream);
            dma_cfg->src_periph = HAL_AUDMA_CODEC_RX2;
#endif
#ifdef AF_DEVICE_SPDIF
        } else if (device == AUD_STREAM_USE_SPDIF0) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_0, stream);
            dma_cfg->src_periph = HAL_AUDMA_SPDIF0_RX;
#ifdef SPDIF1_BASE
        } else if (device == AUD_STREAM_USE_SPDIF1) {
            AF_TRACE_DEBUG();
            hal_spdif_open(HAL_SPDIF_ID_1, stream);
            dma_cfg->src_periph = HAL_AUDMA_SPDIF1_RX;
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
        } else if (device == AUD_STREAM_USE_BT_PCM) {
            AF_TRACE_DEBUG();
            hal_btpcm_open(AF_BTPCM_INST, stream);

            dma_cfg->src_periph = HAL_AUDMA_BTPCM_RX;
#endif
#ifdef AF_DEVICE_DPD_RX
        } else if (device == AUD_STREAM_USE_DPD_RX) {
            AF_TRACE_DEBUG();
            dma_cfg->src_periph = HAL_AUDMA_DPD_RX;
#endif
        } else {
            ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
        }

#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_cfg->ch = dma_rpc_get_chan(dma_cfg->src_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = dma_rpc_get_base_addr(dma_cfg->ch);
        } else
#endif
        {
            dma_cfg->ch = hal_audma_get_chan(dma_cfg->src_periph, HAL_DMA_HIGH_PRIO);
            role->dma_base = hal_audma_get_base_addr(dma_cfg->ch);
        }
    }

    af_stream_update_dma_buffer(id, stream, role, cfg);
    role->handler = cfg->handler;

    af_set_status(id, stream, AF_STATUS_STREAM_OPEN_CLOSE);
#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
    af_set_flag(&af_flag_open, 1 << (id * 2 + stream));
#endif
#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_open(id, stream, (void *)&role->cfg);
    }
#endif

    AF_TRACE_DEBUG();
    ret = AF_RES_SUCCESS;

_exit:
    af_unlock_thread();
    if (ret == AF_RES_SUCCESS) {
        af_stream_setup(id, stream, &role->cfg);
    }

    return ret;
}

//volume, path, sample rate, channel num ...
uint32_t af_stream_setup(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, const struct AF_STREAM_CONFIG_T *cfg)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    ret = AF_RES_FAILD;

    af_lock_thread();

    //check stream is open
    if (!(role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

    if (&role->cfg != cfg) {
        bool update_dma = false;
        bool update_intvl_chk = false;

        if (role->cfg.bits != cfg->bits) {
            TRACE(4,"[%s] Change bits from %d to %d for stream %d", __func__, role->cfg.bits, cfg->bits, stream);
            update_dma = true;
        }
        if (role->cfg.data_ptr != cfg->data_ptr) {
            TRACE(4,"[%s] Change data_ptr from %p to %p for stream %d",
                  __func__, role->cfg.data_ptr, cfg->data_ptr, stream);
            update_dma = true;
        }
        if (role->cfg.data_size != cfg->data_size) {
            TRACE(4,"[%s] Change data_size from %d to %d for stream %d",
                  __func__, role->cfg.data_size, cfg->data_size, stream);
            update_dma = true;
        }
        if (update_dma) {
            // To avoid FIFO corruption, streams must be stopped before changing sample size
            ASSERT((role->ctl.status & AF_STATUS_STREAM_START_STOP) == 0,
                   "[%s] ERROR: Update dma while stream %d started", __func__, stream);

            af_stream_update_dma_buffer(id, stream, role, cfg);
        }

        if (role->cfg.sample_rate != cfg->sample_rate) {
            TRACE(4,"[%s] Change sample rate from %d to %d for stream %d",
                  __func__, role->cfg.sample_rate, cfg->sample_rate, stream);

            // To avoid L/R sample misalignment, streams must be stopped before changing sample rate
            ASSERT((role->ctl.status & AF_STATUS_STREAM_START_STOP) == 0,
                   "[%s] ERROR: Change sample rate from %d to %d while stream %d started",
                   __func__, role->cfg.sample_rate, cfg->sample_rate, stream);
        }

        if (role->cfg.sample_rate != cfg->sample_rate || role->cfg.channel_num != cfg->channel_num) {
            // Changes in data_size and/or bits have been processed in af_stream_update_dma_buffer()
            // Changes in device is forbidden
            update_intvl_chk = true;
        }

        role->cfg = *cfg;

        if (update_intvl_chk) {
            _config_handler_interval_check(role, cfg);
        }
    }

    AF_TRACE_DEBUG();
    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();

        struct tlv32aic32_config_t tlv32aic32_cfg;

        memset(&tlv32aic32_cfg, 0, sizeof(tlv32aic32_cfg));
        tlv32aic32_cfg.bits = cfg->bits;
        tlv32aic32_cfg.channel_num = cfg->channel_num;
        tlv32aic32_cfg.channel_map = cfg->channel_map;
        tlv32aic32_cfg.sample_rate = cfg->sample_rate;
        tlv32aic32_cfg.use_dma = AF_TRUE;
        tlv32aic32_cfg.chan_sep_buf = cfg->chan_sep_buf;
        tlv32aic32_cfg.sync_start = cfg->sync_start;
        tlv32aic32_cfg.slot_cycles = cfg->slot_cycles;
        tlv32aic32_stream_setup(stream, &tlv32aic32_cfg);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE
#ifdef I2S1_BASE
             || device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE
#endif
            ) {
        AF_TRACE_DEBUG();

        struct HAL_I2S_CONFIG_T i2s_cfg;
        enum HAL_I2S_ID_T i2s_id;

        i2s_id = HAL_I2S_ID_0;
#ifdef I2S1_BASE
        if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
            i2s_id = HAL_I2S_ID_1;
        }
#endif

        memset(&i2s_cfg, 0, sizeof(i2s_cfg));
        i2s_cfg.use_dma = AF_TRUE;
        i2s_cfg.chan_sep_buf = cfg->chan_sep_buf;
        i2s_cfg.sync_start = cfg->sync_start;
        i2s_cfg.cycles = cfg->slot_cycles;
        i2s_cfg.bits = cfg->bits;
        i2s_cfg.channel_num = cfg->channel_num;
        i2s_cfg.channel_map = cfg->channel_map;
        i2s_cfg.sample_rate = cfg->sample_rate;
        i2s_cfg.ext_mclk_freq = cfg->ext_mclk_freq;
        hal_i2s_setup_stream(i2s_id, stream, &i2s_cfg);
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
        if (device == AUD_STREAM_USE_I2S0_MASTER
#ifdef I2S1_BASE
            || device == AUD_STREAM_USE_I2S1_MASTER
#endif
        ) {
            sw_gain_i2s_set_volume(id, stream, cfg->vol);
        }
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE
#ifdef I2S1_BASE
             || device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE
#endif
            ) {
        AF_TRACE_DEBUG();

        struct HAL_TDM_CONFIG_T tdm_cfg;
        enum HAL_I2S_ID_T i2s_id;

        i2s_id = HAL_I2S_ID_0;
#ifdef I2S1_BASE
        if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
            i2s_id = HAL_I2S_ID_1;
        }
#endif

        memset(&tdm_cfg, 0, sizeof(tdm_cfg));
        tdm_cfg.mode = (cfg->align == AUD_DATA_ALIGN_I2S) ? HAL_TDM_MODE_FS_ASSERTED_AT_LAST : HAL_TDM_MODE_FS_ASSERTED_AT_FIRST;
        tdm_cfg.edge = (cfg->fs_edge == AUD_FS_FIRST_EDGE_NEG) ? HAL_TDM_FS_EDGE_NEGEDGE : HAL_TDM_FS_EDGE_POSEDGE;
        tdm_cfg.cycles = (cfg->channel_num * cfg->slot_cycles);
        tdm_cfg.fs_cycles = cfg->fs_cycles;
        tdm_cfg.slot_cycles = cfg->slot_cycles;
        tdm_cfg.bits = cfg->bits;
        tdm_cfg.channel_num = cfg->channel_num;
        tdm_cfg.data_offset = (cfg->align == AUD_DATA_ALIGN_RIGHT_JUSTIFIED) ? (cfg->slot_cycles - cfg->bits) : 0;
        tdm_cfg.chan_sep_buf = cfg->chan_sep_buf;
        tdm_cfg.sync_start = cfg->sync_start;
        tdm_cfg.ext_mclk_freq = cfg->ext_mclk_freq;
        TRACE(5,"%s: cycle=%d fs_cycles=%d slot_cycles=%d wait=%d",
              __func__, tdm_cfg.cycles, tdm_cfg.fs_cycles, tdm_cfg.slot_cycles,tdm_cfg.sync_start);
        hal_tdm_setup_stream(i2s_id, stream, cfg->sample_rate, &tdm_cfg);
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
        if (device == AUD_STREAM_USE_TDM0_MASTER
#ifdef I2S1_BASE
            || device == AUD_STREAM_USE_TDM1_MASTER
#endif
        ) {
            sw_gain_tdm_set_volume(id, stream, cfg->vol);
        }
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec2_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        struct HAL_CODEC_CONFIG_T codec_cfg;
        memset(&codec_cfg, 0, sizeof(codec_cfg));
        codec_cfg.bits = cfg->bits;
        codec_cfg.sample_rate = cfg->sample_rate;
        codec_cfg.channel_num = cfg->channel_num;
        codec_cfg.channel_map = cfg->channel_map;
        codec_cfg.use_dma = AF_TRUE;
        codec_cfg.vol = cfg->vol;
        codec_cfg.io_path = cfg->io_path;

        AF_TRACE_DEBUG();
        TRACE(2, "[%s] current vol:%d", __func__, cfg->vol);
        codec3_int_stream_setup(stream, &codec_cfg);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0
#ifdef SPDIF1_BASE
             || device == AUD_STREAM_USE_SPDIF1
#endif
            ) {
        AF_TRACE_DEBUG();
        struct HAL_SPDIF_CONFIG_T spdif_cfg;
        enum HAL_SPDIF_ID_T spdif_id;

        spdif_id = HAL_SPDIF_ID_0;
#ifdef SPDIF1_BASE
        if (device == AUD_STREAM_USE_SPDIF1) {
            spdif_id = HAL_SPDIF_ID_1;
        }
#endif

        memset(&spdif_cfg, 0, sizeof(spdif_cfg));
        spdif_cfg.use_dma = AF_TRUE;
        spdif_cfg.bits = cfg->bits;
        spdif_cfg.channel_num = cfg->channel_num;
        spdif_cfg.sample_rate = cfg->sample_rate;
        hal_spdif_setup_stream(spdif_id, stream, &spdif_cfg);
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        struct HAL_BTPCM_CONFIG_T btpcm_cfg;

        memset(&btpcm_cfg, 0, sizeof(btpcm_cfg));
        btpcm_cfg.use_dma = AF_TRUE;
        btpcm_cfg.bits = cfg->bits;
        btpcm_cfg.channel_num = cfg->channel_num;
        btpcm_cfg.sample_rate = cfg->sample_rate;
        hal_btpcm_setup_stream(AF_BTPCM_INST, stream, &btpcm_cfg);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
        hal_codec_setup_mc(cfg->channel_num, cfg->bits);
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();

    ret = AF_RES_SUCCESS;

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_mute(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool mute)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_mute(stream, mute);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif//AF_DEVICE_INT_CODEC

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_set_chan_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, enum AUD_CHANNEL_MAP_T ch_map, uint8_t vol)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_set_chan_vol(stream, ch_map, vol);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif//AF_DEVICE_INT_CODEC

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_restore_chan_vol(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    AF_TRACE_DEBUG();

    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T device;

    ret = AF_RES_FAILD;
    role = af_get_stream_role(id, stream);

    af_lock_thread();

    if ((role->ctl.status & AF_STATUS_STREAM_OPEN_CLOSE) == 0) {
        TRACE(2,"[%s] ERROR: status = %d", __func__, role->ctl.status);
        goto _exit;
    }

    device = role->ctl.use_device;

#ifdef AF_DEVICE_INT_CODEC
    if (device == AUD_STREAM_USE_INT_CODEC) {
        codec_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        codec2_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        codec3_int_stream_restore_chan_vol(stream);
        ret = AF_RES_SUCCESS;
#endif
    }
#endif

_exit:
    af_unlock_thread();

    return ret;
}

#ifdef CODEC_PLAY_BEFORE_CAPTURE
static struct af_stream_cfg_t *codec_capture_role;

static void af_codec_stream_pre_start(enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role = NULL;

    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role((enum AUD_STREAM_ID_T)id, AUD_STREAM_CAPTURE);
        if (role->cfg.device == AUD_STREAM_USE_INT_CODEC &&
                role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
            hal_audma_stop(role->dma_cfg.ch);
            codec_int_stream_stop(AUD_STREAM_CAPTURE);
            codec_capture_role = role;
            return;
        }
    }
}

static void af_codec_stream_post_start(enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    if (codec_capture_role) {
        hal_audma_sg_start(&codec_capture_role->dma_desc[0], &codec_capture_role->dma_cfg);
        codec_int_stream_start(AUD_STREAM_CAPTURE);
        codec_capture_role = NULL;
    }
}

static void af_codec_stream_pre_stop(enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role = NULL;

    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    for (uint8_t id=0; id< AUD_STREAM_ID_NUM; id++) {
        role = af_get_stream_role((enum AUD_STREAM_ID_T)id, AUD_STREAM_CAPTURE);
        if (role->cfg.device == AUD_STREAM_USE_INT_CODEC &&
                role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
            hal_audma_stop(role->dma_cfg.ch);
            codec_int_stream_stop(AUD_STREAM_CAPTURE);
            codec_capture_role = role;
            return;
        }
    }
}

static void af_codec_stream_post_stop(enum AUD_STREAM_T stream)
{
    if (stream == AUD_STREAM_CAPTURE) {
        return;
    }

    if (codec_capture_role) {
        hal_audma_sg_start(&codec_capture_role->dma_desc[0], &codec_capture_role->dma_cfg);
        codec_int_stream_start(AUD_STREAM_CAPTURE);
        codec_capture_role = NULL;
    }
}
#endif

uint32_t af_stream_start(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;
    enum HAL_DMA_RET_T dma_ret;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_lock_thread();

    //check stream is open and not start.
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

    device = role->ctl.use_device;

    role->ctl.pp_index = PP_PING;
    role->ctl.pp_cnt = 0;
    role->ctl.prev_hdlr_time = _get_fast_time_stamp();
    role->ctl.first_hdlr_proc = true;

#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
#endif

    if (device == AUD_STREAM_USE_INT_CODEC && stream == AUD_STREAM_PLAYBACK) {
#ifdef AUDIO_OUTPUT_PA_ON_FADE_IN
        dac_pa_state = AF_DAC_PA_ON_TRIGGER;
        // Has the buffer been zero-ed out?
        af_zero_mem(role->dma_buf_ptr, role->dma_buf_size);
#ifdef AUDIO_OUTPUT_DC_CALIB_SW
        af_codec_playback_sw_dc_calib(role->dma_buf_ptr, role->dma_buf_size, role->cfg.bits, role->cfg.channel_num);
#endif
        dac_dc_start_time = hal_sys_timer_get();
#endif
    }

#ifndef CHIP_BEST1000
    if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
        struct HAL_DMA_2D_CFG_T *src, *dst;
        struct HAL_DMA_2D_CFG_T dma_2d_cfg;
        uint8_t burst_size = 1;
        uint32_t chan_xfer_cnt;

        src = NULL;
        dst = NULL;
        if (stream == AUD_STREAM_PLAYBACK) {
            if (role->cfg.channel_num == AUD_CHANNEL_NUM_2) {
                ASSERT(role->dma_cfg.src_bsize == HAL_DMA_BSIZE_1,
                       "Play 2D DMA: Bad src burst size: %d", role->dma_cfg.src_bsize);
                burst_size = 1;
                src = &dma_2d_cfg;
            }
        } else {
            if (role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
                ASSERT(role->dma_cfg.src_bsize == role->dma_cfg.dst_bsize,
                       "Cap 2D DMA: src burst size (%d) != dst (%d)", role->dma_cfg.src_bsize, role->dma_cfg.dst_bsize);
                if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_1) {
                    burst_size = 1;
                } else if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_4) {
                    burst_size = 4;
                } else if (role->dma_cfg.dst_bsize == HAL_DMA_BSIZE_8) {
                    burst_size = 8;
                } else {
                    ASSERT(false, "Cap 2D DMA: Bad dst burst size: %d", role->dma_cfg.dst_bsize);
                }
                dst = &dma_2d_cfg;
            }
        }

        if (src || dst) {
            chan_xfer_cnt = role->dma_cfg.src_tsize * AUDIO_BUFFER_COUNT / role->cfg.channel_num;
            dma_2d_cfg.xcount = role->cfg.channel_num;
            dma_2d_cfg.xmodify = chan_xfer_cnt - burst_size;
            dma_2d_cfg.ycount = chan_xfer_cnt / burst_size;
            dma_2d_cfg.ymodify = -chan_xfer_cnt * (role->cfg.channel_num - 1);
        }
#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_sg_2d_start(&role->dma_desc[0], &role->dma_cfg, src, dst);
        } else
#endif
        {
            dma_ret = hal_dma_sg_2d_start(&role->dma_desc[0], &role->dma_cfg, src, dst);
        }
    } else
#endif
    {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_enabled(id, stream)) {
            dma_ret = dma_rpc_sg_start(&role->dma_desc[0], &role->dma_cfg);
        } else
#endif
        {
            dma_ret = hal_dma_sg_start(&role->dma_desc[0], &role->dma_cfg);
        }
    }
    ASSERT(dma_ret == HAL_DMA_OK, "[%s] Failed to start dma for stream %d: ret=%d", __func__, stream, dma_ret);

    AF_TRACE_DEBUG();
    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_start(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        hal_i2s_start_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        hal_i2s_start_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        hal_tdm_start_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        hal_tdm_start_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_pre_start(stream);
#endif
        codec_int_stream_start(stream);
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_post_start(stream);
#endif
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        codec2_int_stream_start(stream);
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        codec3_int_stream_start(stream);
#ifdef CODEC_ERROR_HANDLING
        af_update_stream_state(id, stream, true);
#endif
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_start_stream(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_start_stream(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_start_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
        hal_btpcm_start_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();
    af_set_status(id, stream, AF_STATUS_STREAM_START_STOP);

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_sync_data(id, stream, (void *)&af_stream[id][stream], sizeof(struct af_stream_cfg_t));
        dma_rpc_stream_start(id, stream);
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_lock_thread();

    device = role->ctl.use_device;

    if (device == AUD_STREAM_USE_INT_CODEC &&
            role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP | AF_STATUS_STREAM_PAUSE_RESTART)) {
        af_clear_status(id, stream, AF_STATUS_STREAM_PAUSE_RESTART);
        goto _pause_stop;
    }

    //check stream is start and not stop
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

#ifdef CODEC_ERROR_HANDLING
    af_update_stream_state(id, stream, false);
#endif

#if defined(RTOS) && defined(AF_STREAM_ID_0_PLAYBACK_FADEOUT)
    if (id == AUD_STREAM_ID_0 && stream == AUD_STREAM_PLAYBACK) {
        af_stream_fadeout_stop();
    }
#endif

    if (device == AUD_STREAM_USE_INT_CODEC && stream == AUD_STREAM_PLAYBACK) {
#ifdef AUDIO_OUTPUT_PA_OFF_FADE_OUT
        dac_pa_state = AF_DAC_PA_OFF_TRIGGER;
        af_unlock_thread();
        while (dac_pa_state != AF_DAC_PA_NULL) {
#ifdef RTOS
            osSignalWait((1 << AF_FADE_OUT_SIGNAL_ID), 300);
            osSignalClear(fade_thread_id, (1 << AF_FADE_OUT_SIGNAL_ID));
#else
            af_thread(NULL);
#endif
        }
        af_lock_thread();
#elif defined(AUDIO_OUTPUT_PA_ON_FADE_IN)
        dac_pa_state = AF_DAC_PA_NULL;
        analog_aud_codec_speaker_enable(false);
        dac_pa_stop_time = hal_sys_timer_get();
#endif // !AUDIO_OUTPUT_PA_OFF_FADE_OUT && AUDIO_OUTPUT_PA_ON_FADE_IN
    }

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id,stream)) {
        dma_rpc_stop(role->dma_cfg.ch);
    } else
#endif
    {
        hal_audma_stop(role->dma_cfg.ch);
    }

#if defined(RTOS) && defined(AF_STREAM_ID_0_PLAYBACK_FADEOUT)
    if (id == AUD_STREAM_ID_0 && stream == AUD_STREAM_PLAYBACK) {
        af_stream_fadeout_stop();
    }
#endif

    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_stop(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_stop_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_i2s_stop_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_stop_stream(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        AF_TRACE_DEBUG();
        hal_tdm_stop_stream(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_pre_stop(stream);
#endif
        codec_int_stream_stop(stream);
#ifdef CODEC_PLAY_BEFORE_CAPTURE
        af_codec_stream_post_stop(stream);
#endif
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
        codec2_int_stream_stop(stream);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
        codec3_int_stream_stop(stream);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_stop_stream(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_stop_stream(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_stop_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
        hal_btpcm_stop_stream(AF_BTPCM_INST, stream);
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

_pause_stop:
    AF_TRACE_DEBUG();
    af_clear_status(id, stream, AF_STATUS_STREAM_START_STOP);

#ifndef RTOS
    af_clear_flag(&af_flag_signal, 1 << (id * 2 + stream));
#endif

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_stop(id, stream);
        dma_rpc_sync_data(id, stream, (void *)&af_stream[id][stream], sizeof(struct af_stream_cfg_t));
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_stream_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;
    enum AF_RESULT_T ret;
    enum AUD_STREAM_USE_DEVICE_T device;

    role = af_get_stream_role(id, stream);
    TRACE(3,"[%s] id = %d, stream = %d", __func__, id, stream);

    af_lock_thread();

    //check stream is stop and not close.
    if (role->ctl.status != (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        TRACE(2,"[%s] ERROR: status = %d",__func__, role->ctl.status);
        ret = AF_RES_FAILD;
        goto _exit;
    }

    device = role->ctl.use_device;

    memset(role->dma_buf_ptr, 0, role->dma_buf_size);
#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id,stream)) {
        dma_rpc_free_chan(role->dma_cfg.ch);
    } else
#endif
    {
        hal_audma_free_chan(role->dma_cfg.ch);
    }

    //  TODO: more parameter should be set!!!
//    memset(role, 0xff, sizeof(struct af_stream_cfg_t));
    role->handler = NULL;
    role->ctl.pp_index = PP_PING;
    role->ctl.use_device = AUD_STREAM_USE_DEVICE_NULL;
    role->dma_buf_ptr = NULL;
    role->dma_buf_size = 0;

    role->dma_cfg.ch = HAL_DMA_CHAN_NONE;

    if (0) {
#ifdef AF_DEVICE_EXT_CODEC
    } else if (device == AUD_STREAM_USE_EXT_CODEC) {
        AF_TRACE_DEBUG();
        tlv32aic32_stream_close(stream);
#endif
#ifdef AF_DEVICE_I2S
    } else if (device == AUD_STREAM_USE_I2S0_MASTER || device == AUD_STREAM_USE_I2S0_SLAVE) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
        if (device == AUD_STREAM_USE_I2S0_MASTER) {
            af_stream_sw_gain_close(id, stream);
        }
#endif
        hal_i2s_close(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_I2S1_MASTER || device == AUD_STREAM_USE_I2S1_SLAVE) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_I2S_SW_GAIN
        if (device == AUD_STREAM_USE_I2S1_MASTER) {
            af_stream_sw_gain_close(id, stream);
        }
#endif
        hal_i2s_close(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_TDM
    } else if (device == AUD_STREAM_USE_TDM0_MASTER || device == AUD_STREAM_USE_TDM0_SLAVE) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
        if (device == AUD_STREAM_USE_TDM0_MASTER) {
            af_stream_sw_gain_close(id, stream);
        }
#endif
        hal_tdm_close(HAL_I2S_ID_0, stream);
#ifdef I2S1_BASE
    } else if (device == AUD_STREAM_USE_TDM1_MASTER || device == AUD_STREAM_USE_TDM1_SLAVE) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_TDM_SW_GAIN
        if (device == AUD_STREAM_USE_TDM1_MASTER) {
            af_stream_sw_gain_close(id, stream);
        }
#endif
        hal_tdm_close(HAL_I2S_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_INT_CODEC
    } else if (device == AUD_STREAM_USE_INT_CODEC) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_SW_GAIN
        af_stream_sw_gain_close(id, stream);
#endif
        codec_int_stream_close(stream);
        codec_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AUDIO_OUTPUT_DAC2
    } else if (device == AUD_STREAM_USE_INT_CODEC2) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_DAC2_SW_GAIN
        af_stream_sw_gain_close(id, stream);
#endif
        codec2_int_stream_close(stream);
        codec2_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AUDIO_OUTPUT_DAC3
    } else if (device == AUD_STREAM_USE_INT_CODEC3) {
        AF_TRACE_DEBUG();
#ifdef AUDIO_OUTPUT_DAC3_SW_GAIN
        af_stream_sw_gain_close(id, stream);
#endif
        codec3_int_stream_close(stream);
        codec3_int_close(CODEC_CLOSE_NORMAL);
#endif
#ifdef AF_DEVICE_SPDIF
    } else if (device == AUD_STREAM_USE_SPDIF0) {
        AF_TRACE_DEBUG();
        hal_spdif_close(HAL_SPDIF_ID_0, stream);
#ifdef SPDIF1_BASE
    } else if (device == AUD_STREAM_USE_SPDIF1) {
        AF_TRACE_DEBUG();
        hal_spdif_close(HAL_SPDIF_ID_1, stream);
#endif
#endif
#ifdef AF_DEVICE_BT_PCM
    } else if (device == AUD_STREAM_USE_BT_PCM) {
        AF_TRACE_DEBUG();
        hal_btpcm_close(AF_BTPCM_INST, stream);
#endif
#ifdef AF_DEVICE_DPD_RX
    } else if (device == AUD_STREAM_USE_DPD_RX) {
        AF_TRACE_DEBUG();
#endif
#ifdef AUDIO_ANC_FB_MC
    } else if (device == AUD_STREAM_USE_MC) {
        AF_TRACE_DEBUG();
        hal_codec_mc_disable();
#endif
    } else {
        ASSERT(0, "[%s] ERROR: device %d is not defined!", __func__, device);
    }

    AF_TRACE_DEBUG();
    af_clear_status(id, stream, AF_STATUS_STREAM_OPEN_CLOSE);

#ifndef RTOS
    af_clear_flag(&af_flag_open, 1 << (id * 2 + stream));
    if (af_flag_open == 0) {
        hal_cpu_wake_unlock(AF_CPU_WAKE_USER);
    }
#endif

#ifdef DMA_RPC_CLI
    if (dma_rpcif_enabled(id, stream)) {
        dma_rpc_stream_close(id, stream);
    }
#endif

    ret = AF_RES_SUCCESS;

_exit:
    af_unlock_thread();

    return ret;
}

uint32_t af_close(void)
{
    struct af_stream_cfg_t *role;

    // Avoid blocking shutdown process
    //af_lock_thread();

    for (uint8_t id=0; id < AUD_STREAM_ID_NUM; id++) {
        for (uint8_t stream=0; stream < AUD_STREAM_NUM; stream++) {
            role = af_get_stream_role((enum AUD_STREAM_ID_T)id, (enum AUD_STREAM_T)stream);
            role->ctl.status = AF_STATUS_NULL;
        }
    }

#ifdef AF_DEVICE_INT_CODEC
    codec_int_close(CODEC_CLOSE_FORCED);
#endif

    //af_unlock_thread();

    return AF_RES_SUCCESS;
}

static uint32_t _get_cur_dma_virtual_src_addr(const struct af_stream_cfg_t *role)
{
    uint32_t remain;
    uint32_t src;
    uint32_t desc_cnt;
    uint32_t desc_size;
    uint8_t idx;
    uint32_t offset;
    uint32_t addr_offset;

    hal_dma_get_cur_src_remain_and_addr(role->dma_cfg.ch, &remain, &src);
    if (role->dma_cfg.src_width == HAL_DMA_WIDTH_HALFWORD) {
        remain *= 2;
    } else if (role->dma_cfg.src_width == HAL_DMA_WIDTH_WORD) {
        remain *= 4;
    }
    if (src < (uint32_t)role->dma_buf_ptr || src >= ((uint32_t)role->dma_buf_ptr + role->dma_buf_size)) {
        return 0;
    }
    desc_cnt = AUDIO_BUFFER_COUNT;
    if (desc_cnt == 0) {
        return 0;
    }
    desc_size = role->dma_buf_size / desc_cnt;
    if (desc_size < remain) {
        return 0;
    }
    offset = desc_size - remain;
    idx = (src - (uint32_t)role->dma_buf_ptr) / desc_size;
    addr_offset = (src - (uint32_t)role->dma_buf_ptr) % desc_size;
    if (offset > addr_offset) {
        if (idx) {
            idx--;
        } else {
            idx = desc_cnt - 1;
        }
    }

    return ((uint32_t)role->dma_buf_ptr + desc_size * idx + offset);
}

uint32_t _get_cur_dma_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool virtual)
{
    struct af_stream_cfg_t *role;
    int i;
    uint32_t addr = 0;

    role = af_get_stream_role(id, stream);

    //check stream is start and not stop
    if (role->ctl.status == (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE | AF_STATUS_STREAM_START_STOP)) {
        if (role->dma_cfg.ch != HAL_DMA_CHAN_NONE) {
            for (i = 0; i < 2; i++) {
                if (stream == AUD_STREAM_PLAYBACK) {
                    if (virtual) {
                        addr = _get_cur_dma_virtual_src_addr(role);
                    } else {
                        addr = hal_audma_get_cur_src_addr(role->dma_cfg.ch);
                    }
                } else {
                    addr = hal_audma_get_cur_dst_addr(role->dma_cfg.ch);
                }
                if (addr) {
                    break;
                }
                // Previous link list item was just finished. Read current DMA address again.
            }
        }
    }

    return addr;
}

int _get_cur_dma_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool virtual)
{
    struct af_stream_cfg_t *role;
    uint32_t addr;
    int pos;

    role = af_get_stream_role(id, stream);

    addr = _get_cur_dma_addr(id, stream, virtual);

    pos = addr - (uint32_t)role->dma_buf_ptr;

    if (pos < 0 || pos > role->dma_buf_size) {
        return -1;
    }

#ifndef CHIP_BEST1000
    if (role->cfg.chan_sep_buf && role->cfg.channel_num > AUD_CHANNEL_NUM_1) {
        uint32_t chan_size;
        uint8_t chan_idx;
        uint8_t desc_idx;
        uint16_t chan_desc_offset;
        uint16_t chan_desc_xfer_size;
        uint32_t chan_offset;

        chan_size = role->dma_buf_size / role->cfg.channel_num;
        chan_desc_xfer_size = chan_size / AUDIO_BUFFER_COUNT;

        chan_idx = pos / chan_size;
        chan_offset = pos % chan_size;
        desc_idx = chan_offset / chan_desc_xfer_size;
        chan_desc_offset = chan_offset % chan_desc_xfer_size;

        pos = desc_idx * (role->dma_buf_size / AUDIO_BUFFER_COUNT) + chan_idx * chan_desc_xfer_size + chan_desc_offset;
    }
#endif

    return pos;
}

uint32_t af_stream_get_cur_dma_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_addr(id, stream, false);
}

int af_stream_get_cur_dma_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_pos(id, stream, false);
}

uint32_t af_stream_get_cur_dma_virtual_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_addr(id, stream, true);
}

int af_stream_get_cur_dma_virtual_pos(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return _get_cur_dma_pos(id, stream, true);
}

int af_stream_buffer_error(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    return af_sig_lost_cnt[id][stream];
}

uint32_t af_stream_dma_tc_irq_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_rpc_tc_irq_enable(role->dma_cfg.ch);
        } else
#endif
        {
            hal_dma_tc_irq_enable(role->dma_cfg.ch);
        }
        return AF_RES_SUCCESS;
    }

    return AF_RES_FAILD;
}

uint32_t af_stream_dma_tc_irq_disable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
#ifdef DMA_RPC_CLI
        if (dma_rpcif_forward_enabled(id, stream)) {
            dma_rpc_tc_irq_disable(role->dma_cfg.ch);
        } else
#endif
        {
            hal_dma_tc_irq_disable(role->dma_cfg.ch);
        }
        return AF_RES_SUCCESS;
    }

    return AF_RES_FAILD;
}

uint32_t af_stream_get_dma_base_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t addr = 0;
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        addr = role->dma_base;
    }
    return addr;
}

uint8_t af_stream_get_dma_chan(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct af_stream_cfg_t *role;

    role = af_get_stream_role(id, stream);

    // Check if opened
    if ((role->ctl.status & (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) ==
            (AF_STATUS_OPEN_CLOSE | AF_STATUS_STREAM_OPEN_CLOSE)) {
        return role->dma_cfg.ch;
    }

    return HAL_DMA_CHAN_NONE;
}

void af_set_irq_notification(AF_IRQ_NOTIFICATION_T notif)
{
    irq_notif = notif;
}

#ifdef RTOS
static int af_priority[AF_USER_NUM];

void af_set_priority(AF_USER_E user, int priority)
{
    uint8_t i = 0;
    int max_priority = 0;
    af_priority[user] = priority;

    for (i=0; i<AF_USER_NUM; i++) {
        if (max_priority < af_priority[i]) {
            max_priority = af_priority[i];
        }
    }

    if (max_priority != af_get_priority()) {
        osThreadSetPriority(af_thread_tid, max_priority);
    }
}

int af_get_priority(void)
{
    return (int)osThreadGetPriority(af_thread_tid);
}

int af_get_default_priority(void)
{
    return af_default_priority;
}

void af_reset_priority(void)
{
    osThreadSetPriority(af_thread_tid, af_default_priority);
}
#endif

void af_codec_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec_direct_tune_resample_rate(stream, ratio);

    af_unlock_thread();
}

void af_codec_direct_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    ASSERT(stream < AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);

    hal_codec_tune_resample_rate(stream, ratio);
}

void af_codec_tune_both_resample_rate(float ratio)
{
    af_lock_thread();

    hal_codec_tune_both_resample_rate(ratio);

    af_unlock_thread();
}

void af_codec_tune_pll(float ratio)
{
    af_lock_thread();

    af_unlock_thread();
}

void af_codec_tune_xtal(float ratio)
{
    af_lock_thread();

    af_unlock_thread();
}

void af_codec_tune(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec_direct_tune(stream, ratio);

    af_unlock_thread();
}

void af_codec_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
    ASSERT(stream <= AUD_STREAM_NUM, "[%s] Bad stream=%d", __func__, stream);
}

#ifdef AUDIO_OUTPUT_DAC2
void af_codec2_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec2_direct_tune_resample_rate(stream, ratio);

    af_unlock_thread();
}

void af_codec2_direct_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_tune_dac2_resample_rate(stream, ratio);
    } else {
        hal_codec_tune_adc2_resample_rate(stream, ratio);
    }
}

void af_codec2_tune(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec2_direct_tune(stream, ratio);

    af_unlock_thread();
}

void af_codec2_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        af_codec2_direct_tune_resample_rate(stream, ratio);
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}
#endif

#ifdef AUDIO_OUTPUT_DAC3
void af_codec3_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec3_direct_tune_resample_rate(stream, ratio);

    af_unlock_thread();
}

void af_codec3_direct_tune_resample_rate(enum AUD_STREAM_T stream, float ratio)
{
    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_tune_dac3_resample_rate(stream, ratio);
    } else {
        ASSERT(false, "[%s]: Invalid stream %d", __func__, stream);
    }
}

void af_codec3_tune(enum AUD_STREAM_T stream, float ratio)
{
    af_lock_thread();

    af_codec3_direct_tune(stream, ratio);

    af_unlock_thread();
}

void af_codec3_direct_tune(enum AUD_STREAM_T stream, float ratio)
{
#ifdef __AUDIO_RESAMPLE__
    if (hal_cmu_get_audio_resample_status()) {
        af_codec3_direct_tune_resample_rate(stream, ratio);
    } else
#endif
    {
        analog_aud_pll_tune(ratio);
    }
}
#endif
#if 0
void af_codec_set_perf_test_power(int type)
{
    af_lock_thread();

    hal_codec_dac_gain_m60db_check((enum HAL_CODEC_PERF_TEST_POWER_T)type);

    af_unlock_thread();
}

void af_codec_set_noise_reduction(bool enable)
{
    af_lock_thread();

    hal_codec_set_noise_reduction(enable);

    af_unlock_thread();
}
#endif
void af_codec_bt_trigger_config(bool en, AF_CODEC_BT_TRIGGER_CALLBACK callback)
{
    if (en) {
        hal_codec_set_bt_trigger_callback(callback);
        hal_codec_bt_trigger_start();
    } else {
        hal_codec_bt_trigger_stop();
    }
}

void af_codec_set_bt_sync_source(enum AUD_STREAM_T stream, uint32_t src)
{
#ifndef CHIP_BEST1000
#ifdef AF_DEVICE_INT_CODEC
    af_lock_thread();
    if (stream == AUD_STREAM_PLAYBACK) {
        hal_codec_set_dac_bt_sync_source(src);
    } else {
        hal_codec_set_adc_bt_sync_source(src);
    }
    af_unlock_thread();
#endif
#endif
}

void af_codec_sync_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
#ifndef CHIP_BEST1000
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_disable();
        }
    }

    af_unlock_thread();
#endif
}

void af_i2s_sync_config(enum AUD_STREAM_T stream, enum AF_I2S_SYNC_TYPE_T type, bool enable)
{
#if defined(HW_I2S_TDM_TRIGGER)
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_i2s_clk_sync_enable((enum HAL_I2S_SYNC_TYPE_T)type);
        } else {
            hal_i2s_clk_sync_disable();
        }
    } else {
        if (enable) {
            hal_i2s_clk_sync_enable((enum HAL_I2S_SYNC_TYPE_T)type);
        } else {
            hal_i2s_clk_sync_disable();
        }
    }

    af_unlock_thread();
#endif
}

void af_codec_sync_resample_rate_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_resample_rate_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_resample_rate_disable();
        }
    }

    af_unlock_thread();
}

void af_codec_sync_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac_gain_disable();
        }
    } else {
        if (enable) {
            hal_codec_sync_adc_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_adc_gain_disable();
        }
    }

    af_unlock_thread();
}

#ifdef AUDIO_OUTPUT_DAC2
void af_codec_sync_dac2_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_disable();
        }
    }

    af_unlock_thread();
}

void af_codec_sync_dac2_resample_rate_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_resample_rate_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_resample_rate_disable();
        }
    }

    af_unlock_thread();
}

void af_codec_sync_dac2_gain_config(enum AUD_STREAM_T stream, enum AF_CODEC_SYNC_TYPE_T type, bool enable)
{
    af_lock_thread();

    if (stream == AUD_STREAM_PLAYBACK) {
        if (enable) {
            hal_codec_sync_dac2_gain_enable((enum HAL_CODEC_SYNC_TYPE_T)type);
        } else {
            hal_codec_sync_dac2_gain_disable();
        }
    }

    af_unlock_thread();
}
#endif

void af_codec_swap_output(bool swap)
{
    af_lock_thread();

    hal_codec_swap_output(swap);

    af_unlock_thread();
}

void af_codec_set_playback_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_0] = hdlr;
}

#ifdef AUDIO_OUTPUT_DAC2
void af_codec_set_playback2_post_handler(AF_CODEC_PLAYBACK_POST_HANDLER_T hdlr)
{
    codec_play_post_hdlr[AF_CODEC_PLAY_HDLR_ID_1] = hdlr;
}
#endif

void af_codec_min_phase_mode_enable(enum AUD_STREAM_T stream)
{
    af_lock_thread();

    hal_codec_min_phase_mode_enable(stream);

    af_unlock_thread();
}

void af_codec_min_phase_mode_disable(enum AUD_STREAM_T stream)
{
    af_lock_thread();

    hal_codec_min_phase_mode_disable(stream);

    af_unlock_thread();
}
#if 0
int af_anc_open(enum ANC_TYPE_T type, enum AUD_SAMPRATE_T play_rate, enum AUD_SAMPRATE_T capture_rate, AF_ANC_HANDLER handler)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    codec_anc_open(type, play_rate, capture_rate, handler);

    af_unlock_thread();

    return AF_RES_SUCCESS;
}

int af_anc_close(enum ANC_TYPE_T type)
{
    FUNC_ENTRY_TRACE();

    af_lock_thread();

    codec_anc_close(type);

    af_unlock_thread();

    return AF_RES_SUCCESS;
}
#endif
