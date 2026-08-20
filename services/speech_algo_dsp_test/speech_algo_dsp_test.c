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
#include "string.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "speech_algo_dsp_test.h"
#include "dsp_hifi4_ipc.h"
#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
#include "rx_dsp_hifi4_trc.h"
#endif
#ifdef DSP_HIFI4
#include "dsp_loader.h"
#endif

// #define _SPEECH_ALGO_DSP_DEBUG

#if defined(_SPEECH_ALGO_DSP_DEBUG)
#define SPEECH_DSP_LOG_D(str, ...)          TR_DEBUG(TR_MOD(AUD), "[SPEECH_ALGO_DSP]" str, ##__VA_ARGS__)
#else
#define SPEECH_DSP_LOG_D(str, ...)
#endif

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
    speech_algo_dsp_cmd_t cmd;
    union {
        speech_algo_dsp_cfg_t cfg;
        speech_algo_dsp_pcm_t pcm;
    } data;
} speech_algo_dsp_data_t;

static uint32_t g_debug_tx_cnt = 0;
static uint32_t g_debug_rx_cnt = 0;

static speech_algo_dsp_cmd_t g_cmd;
static volatile speech_algo_dsp_data_t g_speech_dsp_data ={0};
static volatile uint32_t g_rx_done = false;

static unsigned int bth_dsp_rx_data_handler(const void *data, unsigned int len)
{
    SPEECH_DSP_LOG_D("[%s] len=%d", __func__, len);

#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
    if (dsp_hifi4_trace_rx_handler(data, len)) {
        return len;
    }
#endif

    ASSERT(len == sizeof(uint32_t), "[%s] Invalid len: %d", __func__, len);
    g_cmd = *((speech_algo_dsp_cmd_t *)data);

    g_rx_done = true;

    return len;
}

static void bth_dsp_tx_data_done_handler(const void* data, unsigned int len)
{
    SPEECH_DSP_LOG_D("[%s] len=%d", __func__, len);
}

static int bth_dsp_tx_data(const void *data, uint32_t len)
{
    return dsp_hifi4_send(data, len);
}

static void bth_dsp_core_open(void)
{
    int ret;
    // uint32_t s_tick = 0;
    // uint32_t e_tick = 0;

    g_cmd = SPEECH_ALGO_DSP_CMD_QTY;

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_DSP, HAL_CMU_AXI_FREQ_96M);
    TRACE(2, "[%s] Set DSP freq: %d", __func__, hal_cmu_axi_freq_get());
#endif

//     s_tick = hal_fast_sys_timer_get();
#ifdef DSP_HIFI4
    dsp_open();
#endif
//     e_tick = hal_fast_sys_timer_get();
//     TRACE(2, "[%s] DSP startup: %dus", __func__, FAST_TICKS_TO_US(e_tick - s_tick));

    ret = dsp_hifi4_ipc_open(bth_dsp_rx_data_handler, bth_dsp_tx_data_done_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);
}

static POSSIBLY_UNUSED void bth_dsp_core_close(void)
{
    dsp_hifi4_ipc_close();

#ifdef DSP_HIFI4
    dsp_close();
#endif

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // After Hifi shut down, AXI freq is sync with bth.
    // If BTH is actived, AXI freq is 24M
    // If BTH is 32k, AXI freq is 32k
    hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_DSP, HAL_CMU_AXI_FREQ_32K);
#endif

    g_cmd = SPEECH_ALGO_DSP_CMD_QTY;
}

int32_t speech_algo_dsp_test_open(speech_algo_dsp_cfg_t *cfg)
{
    uint32_t wait_cnt = 0;
    int ret;

    TRACE(5, "[%s] data_addr=%p, sample_rate=%d, frame_len=%d, mic_num=%d", \
        __func__, \
        &g_speech_dsp_data, \
        cfg->sample_rate, \
        cfg->frame_len, \
        cfg->mic_num);

    g_debug_tx_cnt = 0;
    g_debug_rx_cnt = 0;

    // Setup Hifi before stream open
    // bth_dsp_core_open();

    while(g_cmd != SPEECH_ALGO_DSP_CMD_NULL) {
        SPEECH_DSP_LOG_D("[%s] %d, Init wait cnt: %d", __func__, g_cmd, wait_cnt);
        hal_sys_timer_delay_us(10);
        if (wait_cnt++ > 100000) {      // 1s timeout
            ASSERT(0, "DSP Init failed!");
        }
    };

    g_speech_dsp_data.cmd = SPEECH_ALGO_DSP_CMD_OPEN;
    memcpy((void *)&g_speech_dsp_data.data.cfg, cfg, sizeof(speech_algo_dsp_cfg_t));
    ret = bth_dsp_tx_data((uint8_t*)&g_speech_dsp_data, sizeof(g_speech_dsp_data));
    ASSERT(ret == 0, "%s: Failed to send msg: %d", __func__, ret);

    return 0;
}

int32_t speech_algo_dsp_test_close(void)
{
    int ret;

    TRACE(2, "[%s] data_addr=%p", __func__, &g_speech_dsp_data);

    memset((void *)&g_speech_dsp_data, 0, sizeof(g_speech_dsp_data));
    g_speech_dsp_data.cmd = SPEECH_ALGO_DSP_CMD_CLOSE;
    ret = bth_dsp_tx_data((uint8_t*)&g_speech_dsp_data, sizeof(g_speech_dsp_data));
    ASSERT(ret == 0, "%s: Failed to send msg: %d", __func__, ret);

    // NOTE: DSP will set this value. Perhaps you can wait this flag
    // g_speech_dsp_data.cmd = SPEECH_ALGO_DSP_CMD_NULL;

    bth_dsp_core_close();

    return 0;
}

int32_t speech_algo_dsp_test_process(speech_algo_dsp_pcm_t *pcm_cfg)
{
    int ret;
    uint32_t wait_cnt = 0;

    SPEECH_DSP_LOG_D("[%s] frame_len=%d", __func__, pcm_cfg->len);

    volatile speech_algo_dsp_data_t data_process;
    data_process.cmd = SPEECH_ALGO_DSP_CMD_PROCESS;
    memcpy((void *)&data_process.data.pcm, pcm_cfg, sizeof(speech_algo_dsp_pcm_t));
    // SPEECH_DSP_LOG_D("[%s] data addr=%p", __func__, &data_process);
    ret = bth_dsp_tx_data((uint8_t*)&data_process, sizeof(data_process));
    ASSERT(ret == 0, "%s: Failed to send msg: %d", __func__, ret);

    while(data_process.cmd != SPEECH_ALGO_DSP_CMD_NULL) {
        SPEECH_DSP_LOG_D("[%s] Process wait cnt: %d", __func__, wait_cnt);
        hal_sys_timer_delay_us(10);
        if (wait_cnt++ > 100000) {      // 1s timeout
            ASSERT(0, "DSP is hung");
        }
    };

    return 0;
}

int32_t speech_algo_dsp_test_init(void)
{
    TRACE(2, "[%s] ...", __func__);

    bth_dsp_core_open();

    return 0;
}

int32_t speech_algo_dsp_test_tx_data(void)
{
    int ret;
    uint8_t data[4] = {0, 1, 2, 3};

    ret = bth_dsp_tx_data(data, sizeof(data));
    ASSERT(ret == 0, "%s: Failed to send msg: %d", __func__, ret);

    return 0;
}
