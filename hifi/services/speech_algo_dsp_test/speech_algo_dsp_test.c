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
#include "speech_algo.h"
#include "cmsis.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#include "dsp_hifi4_ipc.h"
#include "speech_algo_utils.h"
#include "speech_memory.h"

// #define ASSERT_QUEUE_STATUS

#define CALC_MIPS_CNT_THD_MS     (3000)

#if defined(_SPEECH_ALGO_DSP_DEBUG)
static uint32_t g_debug_tx_cnt = 0;
static uint32_t g_debug_rx_cnt = 0;
#endif

#define QUEUE_BUF_PCM_NUM       (SPEECH_PROCESS_FRAME_LEN_MAX * 4)

#define PRE_CACHE_OUT_PCM_2_FRAME

typedef enum {
    SPEECH_ALGO_DSP_CMD_NULL = 0,
    SPEECH_ALGO_DSP_CMD_OPEN,
    SPEECH_ALGO_DSP_CMD_CLOSE,
    SPEECH_ALGO_DSP_CMD_PROCESS,
    SPEECH_ALGO_DSP_CMD_QTY
} speech_algo_dsp_cmd_t;

typedef enum {
    SPEECH_ALGO_DSP_STATUS_OPEN,
    SPEECH_ALGO_DSP_STATUS_CLOSE,
    SPEECH_ALGO_DSP_STATUS_QTY
} speech_algo_dsp_status_t;

typedef struct {
    void    *mic;
    void    *ref;
    void    *ref2;
    void    *vpu;
    void    *out;
    int     len;
} speech_algo_dsp_pcm_t;

typedef struct {
    speech_algo_dsp_cmd_t cmd;
    union {
        speech_algo_dsp_cfg_t cfg;
        speech_algo_dsp_pcm_t pcm;
    } data;
} speech_algo_dsp_data_t;

static volatile bool g_rx_done = false;
static bool g_rmt_wait_data_flag = false;
static speech_algo_dsp_data_t *g_rmt_wait_data_ptr = NULL;
static speech_algo_dsp_cfg_t g_speech_dsp_cfg = {0};
static speech_algo_dsp_data_t g_speech_dsp_data = {0};
static speech_algo_dsp_status_t g_speech_dsp_status = SPEECH_ALGO_DSP_STATUS_CLOSE;

static uint32_t g_in_queue_len = 0;
static uint32_t g_out_queue_len = 0;

static SPEECH_PCM_T *g_in_cache_buf[PCM_CHANNEL_NUM] = {NULL};
static SPEECH_PCM_T *g_in_queue_buf[PCM_CHANNEL_NUM] = {NULL};
static SPEECH_PCM_T *g_process_buf[PCM_CHANNEL_NUM] = {NULL};
static SPEECH_PCM_T *g_process_out_buf = NULL;
static SPEECH_PCM_T *g_out_queue_buf = NULL;

// TODO: input and output share buffer. 
// NOTE: Can alloc if need to share RAM
static SPEECH_PCM_T g_in_cache_buf_impl[PCM_CHANNEL_NUM][IO_FRAME_LEN_MAX];
static SPEECH_PCM_T g_in_queue_buf_impl[PCM_CHANNEL_NUM][QUEUE_BUF_PCM_NUM];
static SPEECH_PCM_T g_process_buf_impl[PCM_CHANNEL_NUM][SPEECH_PROCESS_FRAME_LEN_MAX];
static SPEECH_PCM_T g_process_out_buf_impl[SPEECH_PROCESS_FRAME_LEN_MAX];
static SPEECH_PCM_T g_out_queue_buf_impl[QUEUE_BUF_PCM_NUM];

#ifdef SPEECH_HEAP_BUF_SIZE
static uint8_t __attribute__((aligned(8))) speech_heap_buf[SPEECH_HEAP_BUF_SIZE] = {0};
#endif

static int speech_algo_dsp_open(speech_algo_dsp_cfg_t *cfg);

static inline void _copy_pcm(SPEECH_PCM_T *dst, SPEECH_PCM_T *src, uint32_t len)
{
    memcpy(dst, src, len * sizeof(SPEECH_PCM_T));
}

static inline void _set_pcm(SPEECH_PCM_T *dst, SPEECH_PCM_T val, uint32_t len)
{
    for (uint32_t i=0; i<len; i++) {
        dst[i] = val;
    }
}

static inline uint32_t POSSIBLY_UNUSED _get_in_pcm_len(void)
{
    return g_in_queue_len;
}

static inline uint32_t POSSIBLY_UNUSED _get_in_pcm_free_len(void)
{
    return QUEUE_BUF_PCM_NUM - g_in_queue_len;
}

static inline uint32_t POSSIBLY_UNUSED _get_out_pcm_len(void)
{
    return g_out_queue_len;
}

static inline uint32_t POSSIBLY_UNUSED _get_out_pcm_free_len(void)
{
    return QUEUE_BUF_PCM_NUM - g_out_queue_len;
}

static inline int32_t _write_input_queue(SPEECH_PCM_T *pcm_buf[], uint32_t frame_len)
{
#if defined(ASSERT_QUEUE_STATUS)
    ASSERT(g_in_queue_len + frame_len <= QUEUE_BUF_PCM_NUM, "[%s] queue overflow!", __func__);
#else
    if (g_in_queue_len + frame_len > QUEUE_BUF_PCM_NUM) {
        TRACE(0, "[%s] WARNING: queue overflow!", __func__);
        return -1;
    }
#endif

    uint32_t lock = int_lock();
    for (uint32_t ch = 0; ch < PCM_CHANNEL_NUM; ch++) {
        _copy_pcm(g_in_queue_buf[ch] + g_in_queue_len, pcm_buf[ch], frame_len);
    }
    g_in_queue_len += frame_len;
    int_unlock(lock);

    SPEECH_DSP_LOG_D("[%s] Size: %d", __func__, g_in_queue_len);

    return 0;
}

static inline int32_t _read_input_queue(SPEECH_PCM_T *pcm_buf[], uint32_t frame_len)
{
    int32_t ret = 0;

    uint32_t lock = int_lock();
    if (g_in_queue_len >= frame_len) {
        for (uint32_t ch = 0; ch < PCM_CHANNEL_NUM; ch++) {
            _copy_pcm(pcm_buf[ch], g_in_queue_buf[ch], frame_len);
            _copy_pcm(g_in_queue_buf[ch], g_in_queue_buf[ch] + frame_len, g_in_queue_len - frame_len);
        }
        g_in_queue_len -= frame_len;
    } else {
        ret = -1;
    }
    int_unlock(lock);

    SPEECH_DSP_LOG_D("[%s] Size: %d, ret: %d", __func__, g_in_queue_len, ret);

    return ret;
}

static inline int32_t _write_output_queue(SPEECH_PCM_T *pcm_buf, uint32_t frame_len)
{
#if defined(ASSERT_QUEUE_STATUS)
    ASSERT(g_out_queue_len + frame_len <= QUEUE_BUF_PCM_NUM, "[%s] queue overflow!", __func__);
#else
    if (g_out_queue_len + frame_len > QUEUE_BUF_PCM_NUM) {
        TRACE(0, "[%s] WARNING: queue overflow!", __func__);
        return -1;
    }
#endif

    uint32_t lock = int_lock();
    _copy_pcm(g_out_queue_buf + g_out_queue_len, pcm_buf, frame_len);
    g_out_queue_len += frame_len;
    int_unlock(lock);

    SPEECH_DSP_LOG_D("[%s] Size: %d", __func__, g_out_queue_len);

    return 0;
}

static inline int32_t _read_output_queue(SPEECH_PCM_T *pcm_buf, uint32_t frame_len)
{
#if defined(ASSERT_QUEUE_STATUS)
    ASSERT(g_out_queue_len >= frame_len, "[%s] queue underflow! Try to enable PRE_CACHE_OUT_PCM_2_FRAME or increase init delay", __func__);
#else
    if (g_out_queue_len < frame_len) {
        TRACE(0, "[%s] WARNING: queue underflow! Try to enable PRE_CACHE_OUT_PCM_2_FRAME or increase init delay", __func__);
        _set_pcm(pcm_buf, 0, frame_len);
        return -1;
    }
#endif

    uint32_t lock = int_lock();
    _copy_pcm(pcm_buf, g_out_queue_buf, frame_len);
    _copy_pcm(g_out_queue_buf, g_out_queue_buf + frame_len, g_out_queue_len - frame_len);
    g_out_queue_len -= frame_len;
    int_unlock(lock);

    SPEECH_DSP_LOG_D("[%s] Size: %d", __func__, g_out_queue_len);

    return 0;
}

static inline void rmt_write_data(speech_algo_dsp_data_t *cfg)
{
    SPEECH_PCM_T *mic_buf = (SPEECH_PCM_T *)cfg->data.pcm.mic;
    uint32_t frame_len = cfg->data.pcm.len;

    ASSERT(_get_in_pcm_free_len() >= frame_len, "[%s] frame_len: %d < %d", \
        __func__, _get_in_pcm_free_len(), frame_len);

    for (uint32_t ch=0; ch<g_speech_dsp_cfg.mic_num; ch++) {
        for (uint32_t i=0; i<frame_len; i++) {
            g_in_cache_buf[ch][i] = mic_buf[g_speech_dsp_cfg.mic_num * i + ch];
        }
    }
    if (cfg->data.pcm.ref != NULL) {
        _copy_pcm(g_in_cache_buf[PCM_CHANNEL_REF], cfg->data.pcm.ref, frame_len);
    }
#if defined(PCM_CHANNEL_REF2_ENABLE)
    if (cfg->data.pcm.ref2 != NULL) {
        _copy_pcm(g_in_cache_buf[PCM_CHANNEL_REF2], cfg->data.pcm.ref2, frame_len);
    }
#endif
#if defined(PCM_CHANNEL_VPU_ENABLE)
    if (cfg->data.pcm.vpu != NULL) {
        _copy_pcm(g_in_cache_buf[PCM_CHANNEL_VPU], cfg->data.pcm.vpu, frame_len);
    }
#endif
    _write_input_queue(g_in_cache_buf, frame_len);
}

static inline void rmt_read_data(speech_algo_dsp_data_t *cfg)
{
    uint32_t frame_len = cfg->data.pcm.len;

    ASSERT(_get_out_pcm_len() >= frame_len, "[%s] frame_len: %d < %d", \
        __func__, _get_in_pcm_free_len(), frame_len);

    _read_output_queue(cfg->data.pcm.out, frame_len);
}

static inline void rmt_wait_data_check(void)
{
    uint32_t lock = int_lock();
    if (g_rmt_wait_data_flag == true) {
        ASSERT(g_rmt_wait_data_ptr != NULL, "[%s] g_rmt_wait_data_ptr = NULL", __func__);
        int32_t frame_len = g_rmt_wait_data_ptr->data.pcm.len;
        TRACE(1, "[%s] g_rmt_wait_data_flag is true, pcm_len=%d, frame_len=%d", \
            __func__, _get_out_pcm_len(), frame_len);

        if (_get_out_pcm_len() >= frame_len) {
            TRACE(1, "[%s] Wait data successfully!", __func__);
            // FIXME: Two locks
            rmt_read_data(g_rmt_wait_data_ptr);
            g_rmt_wait_data_ptr->cmd = SPEECH_ALGO_DSP_CMD_NULL;
            g_rmt_wait_data_flag = false;
        }
    }
    int_unlock(lock);
}

static void dsp_tx_data_done_handler(const void* data, unsigned int len)
{
    SPEECH_DSP_LOG_D("[%s] len=%d", __func__, len);
}

static int dsp_tx_data(const void *data, uint32_t len)
{
    return dsp_hifi4_send(data, len);
}

static unsigned int dsp_rx_data_handler(const void *data, unsigned int len)
{
    speech_algo_dsp_data_t *cfg = (speech_algo_dsp_data_t *)data;

    SPEECH_DSP_LOG_D("[%s] data addr=%p, len=%d, cmd=%d", __func__, data, len, cfg->cmd);

    if (cfg->cmd == SPEECH_ALGO_DSP_CMD_PROCESS) {
        uint32_t frame_len = cfg->data.pcm.len;

        if (g_speech_dsp_status != SPEECH_ALGO_DSP_STATUS_OPEN) {
            speech_algo_dsp_open(&g_speech_dsp_cfg);
            g_speech_dsp_status = SPEECH_ALGO_DSP_STATUS_OPEN;
        }

        rmt_write_data(cfg);

        if (_get_out_pcm_len() >= frame_len) {
            rmt_read_data(cfg);
        } else {
            SPEECH_DSP_LOG_D("[%s] Waiting data ...", __func__);
            g_rmt_wait_data_flag = true;

            g_rmt_wait_data_ptr = cfg;

            // Nofify main thread
            g_rx_done = true;

            // BTH perhaps is waiting this flag
            // cfg->cmd = SPEECH_ALGO_DSP_CMD_NULL;

            return len;
        }
    } else if (cfg->cmd == SPEECH_ALGO_DSP_CMD_OPEN) {
        g_speech_dsp_cfg = cfg->data.cfg;
    }

    g_speech_dsp_data = *cfg;

    // Nofify main thread
    g_rx_done = true;
    // BTH perhaps is waiting this flag
    cfg->cmd = SPEECH_ALGO_DSP_CMD_NULL;

    return len;
}

void dsp_core_open(void)
{
    int ret;
    ret = dsp_hifi4_ipc_open(dsp_rx_data_handler, dsp_tx_data_done_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);
}

static void dsp_core_close(void)
{
    dsp_hifi4_ipc_close();
}

int speech_algo_dsp_open(speech_algo_dsp_cfg_t *cfg)
{
    TRACE(1, "[%s] ...", __func__);

    g_speech_dsp_cfg = *cfg;

#if defined(_SPEECH_ALGO_DSP_DEBUG)
    g_debug_tx_cnt = 0;
    g_debug_rx_cnt = 0;
#endif

    // dsp_core_open();

    uint32_t lock = int_lock();
    g_rx_done = false;
    g_rmt_wait_data_flag = false;
    g_rmt_wait_data_ptr = NULL;
    memset(&g_speech_dsp_data, 0, sizeof(g_speech_dsp_data));
    int_unlock(lock);

    g_in_queue_len = 0;
    g_out_queue_len = 0;

#ifdef SPEECH_HEAP_BUF_SIZE
    speech_heap_init(speech_heap_buf, sizeof(speech_heap_buf));
#endif

    for (uint32_t ch = 0; ch < PCM_CHANNEL_NUM; ch++) {
        g_in_cache_buf[ch]  = g_in_cache_buf_impl[ch];
        g_in_queue_buf[ch]  = g_in_queue_buf_impl[ch];
        g_process_buf[ch]   = g_process_buf_impl[ch];
    }
    g_process_out_buf = g_process_out_buf_impl;
    g_out_queue_buf = g_out_queue_buf_impl;

    /**
     * Trade off between CPU Usage and delay.
     * Set bigger delay, can use more CPU usage
     */
    if (g_speech_dsp_cfg.delay == 0) {
#if defined(PRE_CACHE_OUT_PCM_2_FRAME)
        _write_output_queue(g_process_out_buf, g_speech_dsp_cfg.frame_len * 2);
#else
        _write_output_queue(g_process_out_buf, g_speech_dsp_cfg.frame_len);
#endif
    } else {
        _write_output_queue(g_process_out_buf, g_speech_dsp_cfg.delay);
    }

    ASSERT(g_speech_dsp_cfg.mic_num <= PCM_CHANNEL_MIC_NUM, \
        "[%s] mic_num(%d) > PCM_CHANNEL_MIC_NUM", __func__, g_speech_dsp_cfg.mic_num);

    ASSERT(g_speech_dsp_cfg.frame_len <= SPEECH_PROCESS_FRAME_LEN_MAX, \
        "[%s] frame_len(%d) > SPEECH_PROCESS_FRAME_LEN_MAX", __func__, g_speech_dsp_cfg.frame_len);

    speech_algo_open(&g_speech_dsp_cfg);

#if defined(CALC_MIPS_CNT_THD_MS)
    uint32_t frame_us = (g_speech_dsp_cfg.frame_len * 1000) / (g_speech_dsp_cfg.sample_rate / 1000);
    uint32_t mips_cnt_thd = (CALC_MIPS_CNT_THD_MS * 1000) / frame_us;
    calc_algo_mips_reset(frame_us, mips_cnt_thd);
    TRACE(4, "[%s] sample rate=%d, frams us=%d, cnt thd=%d", __func__, \
        g_speech_dsp_cfg.sample_rate, frame_us, mips_cnt_thd);
#endif

    return 0;
}

int speech_algo_dsp_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    speech_algo_close();

    // dsp_core_close();

    memset(&g_speech_dsp_cfg, 0, sizeof(g_speech_dsp_cfg));

    return 0;
}

int speech_algo_dsp_process(SPEECH_PCM_T *in[PCM_CHANNEL_NUM], SPEECH_PCM_T *out, uint32_t frame_len)
{
#if defined(_SPEECH_ALGO_DSP_DEBUG)
    g_debug_rx_cnt++;
    if (g_debug_rx_cnt > 300) {
        SPEECH_DSP_LOG_D("[%s] Heartbeat ...", __func__);
        g_debug_rx_cnt = 0;
    }
#endif

    speech_algo_capture_process(in, out, frame_len);

    return 0;
}

void speech_algo_dsp_test_loop(void)
{
    // dsp_core_open();

    // Notify bth, Hifi is ready to receive cmd
    speech_algo_dsp_cmd_t cmd = SPEECH_ALGO_DSP_CMD_NULL;
    dsp_tx_data(&cmd, sizeof(uint32_t));

    for(;;) {
        if (g_rx_done == false) {
            /* TRACE(0, "wait for cmd"); */
            __asm__ volatile ("waiti 0");
            continue;
        }

        uint32_t lock = int_lock();
        g_rx_done = false;
        speech_algo_dsp_data_t _dsp_data = g_speech_dsp_data;
        g_speech_dsp_data.cmd = SPEECH_ALGO_DSP_CMD_NULL;
        int_unlock(lock);

        static uint32_t cnt = 0;
        if (cnt++ > 300) {
            TRACE(0, "[%s] Heartbeat ...", __func__);
            cnt = 0;
        }

        SPEECH_DSP_LOG_D("Loop cmd=%d", _dsp_data.cmd);

        // FIXME: Complete status switch
        if (_dsp_data.cmd == SPEECH_ALGO_DSP_CMD_OPEN) {
            // if (g_speech_dsp_status == SPEECH_ALGO_DSP_STATUS_CLOSE) {
                uint32_t lock = int_lock();
                speech_algo_dsp_open(&_dsp_data.data.cfg);
                g_speech_dsp_status = SPEECH_ALGO_DSP_STATUS_OPEN;
                int_unlock(lock);
            // }
        } else if (_dsp_data.cmd == SPEECH_ALGO_DSP_CMD_CLOSE) {
            // if (g_speech_dsp_status == SPEECH_ALGO_DSP_STATUS_OPEN) {
                g_speech_dsp_status = SPEECH_ALGO_DSP_STATUS_CLOSE;
                speech_algo_dsp_close();
            // }
        } else if (_dsp_data.cmd == SPEECH_ALGO_DSP_CMD_PROCESS) {
            while (1) {
                if (!_read_input_queue(g_process_buf, g_speech_dsp_cfg.frame_len) &&
                    (_get_out_pcm_len() + g_speech_dsp_cfg.frame_len <=  QUEUE_BUF_PCM_NUM)) {
                    SPEECH_DSP_LOG_D("Loop Process Start");

#if defined(CALC_MIPS_CNT_THD_MS)
                    uint32_t start_ticks = hal_fast_sys_timer_get();
#endif
                    speech_algo_dsp_process(g_process_buf, g_process_out_buf, g_speech_dsp_cfg.frame_len);

#if defined(CALC_MIPS_CNT_THD_MS)
                    uint32_t end_ticks = hal_fast_sys_timer_get();
                    calc_algo_mips(start_ticks, end_ticks);
#endif

                    _write_output_queue(g_process_out_buf, g_speech_dsp_cfg.frame_len);

                    rmt_wait_data_check();
                } else {
                    SPEECH_DSP_LOG_D("Loop Process End");
                    break;
                }
            }
        }
    }
}
