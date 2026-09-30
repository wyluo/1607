/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "string.h"
#include "analog.h"
#include "hal_key.h"
#include "hal_aud.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_i2s.h"
#include "hal_sysfreq.h"
#include "hal_cmu.h"
#include "audioflinger.h"
#include "stream_dma_rpc.h"
#include "dma_audio_host.h"
#include "dma_audio_def.h"
#include "dma_audio_stream_conf.h"
#include "dma_audio_port.h"

#ifndef CODEC_SW_SYNC
#error "CODEC_SW_SYNC should be defined !"
#endif

#define DAUD_HOST_DBG_SYNC_VERBOSE 0

#define WS_TRIGGER_CNT 16384

#define CODEC_ALIGN_MODE_PSAP (CODEC_ALIGN_MODE_DAC1 | CODEC_ALIGN_MODE_DAC2 | CODEC_ALIGN_MODE_DAC3)

static bool dma_aud_status = false;
static bool dma_aud_inited = false;

static uint32_t dma_aud_fade_time_ms = DAUD_STREAM_FADE_MS;

static uint8_t dma_aud_rpcif_user_map = 0;

static DMA_AUD_ALGO_T g_dma_audio_algo_id = DMA_AUD_DOWN_MIXER;

static enum AUD_STREAM_USE_DEVICE_T dma_aud_sync_device[AUD_STREAM_NUM] = {0};

#define DMA_AUD_SET_SYNC_DEVICE(stream, device) { dma_aud_sync_device[stream] = device; }
#define DMA_AUD_GET_SYNC_DEVICE(stream) dma_aud_sync_device[stream]

static struct DAUD_STREAM_CONFIG_T dma_aud_cur_cfg[AUD_STREAM_NUM];

#ifdef RTOS
static osMutexId dma_aud_mutex_id = NULL;
osMutexDef(dma_aud_mutex);
#else
static int dma_aud_lock_flag = 0;
#endif

#ifdef CODEC_SW_SYNC
void hal_codec_sw_sync_low_latency_enable(uint32_t intv_us);
#endif

static void cpu_whoami(void)
{
    uint32_t cpuid = get_cpu_id();
    TRACE(1, "CPUID:%d", cpuid);
}

static void dma_audio_lock(void)
{
#ifdef RTOS
    ASSERT(dma_aud_mutex_id != NULL, "%s: null ptr", __func__);
    osMutexWait(dma_aud_mutex_id, osWaitForever);
#else
    ASSERT(dma_aud_lock_flag == 0, "%s: locked", __func__);
    dma_aud_lock_flag = 1;
#endif
}

static void dma_audio_unlock(void)
{
#ifdef RTOS
    ASSERT(dma_aud_mutex_id != NULL, "%s: null ptr", __func__);
    osMutexRelease(dma_aud_mutex_id);
#else
    ASSERT(dma_aud_lock_flag == 1, "%s: locked", __func__);
    dma_aud_lock_flag = 0;
#endif
}

bool dma_audio_msg_filter(const void *data, unsigned int len)
{
    struct DMA_MSG_HDR_T *hdr = (struct DMA_MSG_HDR_T *)data;
    uint32_t req_len = sizeof(struct DMA_RPC_REQ_MSG_T);
    uint32_t rsp_len = sizeof(struct DMA_RPC_REPLY_MSG_T);

    if (len < sizeof(struct DMA_MSG_HDR_T)) {
        return false;
    }
    if ((len != req_len) && (len != rsp_len)) {
        return false;
    }
    if (hdr->id != DMA_MSG_ID_RPC) {
        return false;
    }
    return true;
}

unsigned int dma_audio_rx_data_handler(const void *data, unsigned int len)
{
    if (!dma_audio_msg_filter(data, len)) {
//        TRACE(1, "dma_audio_host: recv unknown msg, data=%x,len=%d", (int)data, len);
        return 0;
    }
    dma_rpcif_rx_handler(data, len);
    return len;
}

void dma_audio_tx_data_handler(const void *data, unsigned int len)
{
    if (!dma_audio_msg_filter(data, len)) {
//        TRACE(1, "dma_audio_host: send unknown msg done: data=%x,len=%d", (int)data, len);
        return;
    }
    dma_rpcif_tx_handler(data, len);
}

static void dma_audio_stream_cfg_init(void)
{
    struct DAUD_STREAM_CONFIG_T *cfg;

    TRACE(1, "[%s]: ", __func__);

    cfg = &dma_aud_cur_cfg[AUD_STREAM_PLAYBACK];
    cfg->sample_rate = DMA_AUD_SAMP_RATE;
    cfg->bits        = DMA_AUD_PLAY_SAMP_BITS;
    cfg->channel_num = DMA_AUD_PLAY_CHAN_NUM;
    cfg->channel_map = DMA_AUD_PLAY_CHAN_MAP;
    cfg->device      = DMA_AUD_PLAY_DEV;
    cfg->io_path     = AUD_OUTPUT_PATH_SPEAKER;
    cfg->vol         = 17;
    cfg->align       = DMA_AUDIO_TDM_ALIGN;
    cfg->fs_edge     = DMA_AUDIO_TDM_OUT_FS_EDGE;
    cfg->fs_cycles   = DMA_AUDIO_TDM_FS_CYCLES;
    cfg->irq_mode    = true;
    cfg->data_ptr    = NULL;
    cfg->data_size   = PLAY_BUFF_SIZE;
    TRACE(1, "[PLAY_CFG]: %d Hz,%d bit,chnum=%d,chmap=%x,dev=%d,data_size=%d",
          cfg->sample_rate, cfg->bits, cfg->channel_num, cfg->channel_map,
          cfg->device, cfg->data_size);

    cfg = &dma_aud_cur_cfg[AUD_STREAM_CAPTURE];
    cfg->sample_rate = DMA_AUD_SAMP_RATE;
    cfg->bits        = DMA_AUD_SAMP_BITS;
    cfg->channel_num = DMA_AUD_CHAN_NUM_CAP;
    cfg->channel_map = DMA_AUD_CHAN_MAP_CAP;
    cfg->device      = DMA_AUD_CAPT_DEV;
    cfg->io_path     = AUD_INPUT_PATH_MAINMIC;
    cfg->vol         = 17;
    cfg->align       = DMA_AUDIO_TDM_ALIGN;
    cfg->fs_edge     = DMA_AUDIO_TDM_IN_FS_EDGE;
    cfg->fs_cycles   = DMA_AUDIO_TDM_FS_CYCLES;
    cfg->irq_mode    = true;
    cfg->data_ptr    = NULL;
    cfg->data_size   = CAP_BUFF_SIZE;
    TRACE(1, "[CAP_CFG]: %d Hz,%d bit,chnum=%d,chmap=%x,dev=%d,data_size=%d",
          cfg->sample_rate, cfg->bits, cfg->channel_num, cfg->channel_map,
          cfg->device, cfg->data_size);
}

void dma_audio_init(void)
{
    TRACE(1, "%s:", __func__);

    if (dma_aud_inited) {
        return;
    }
#ifdef RTOS
    if (dma_aud_mutex_id == NULL) {
        dma_aud_mutex_id = osMutexCreate(osMutex(dma_aud_mutex));
    }
#endif
    dma_audio_lock();

    dma_audio_rpc_port_init(NULL, NULL);

    dma_audio_stream_cfg_init();

    cpu_whoami();

    dma_aud_status = false;
    dma_aud_inited = true;

    dma_audio_unlock();
}

bool dma_audio_started(void)
{
    return dma_aud_status;
}

#if defined(DMA_AUDIO_TDM_PLAYBACK) || defined(DMA_AUDIO_TDM_CAPTURE)
void hal_codec_trigger_by_ws_enable(void);
void hal_codec_trigger_by_ws_disable(void);
void hal_codec_timer_set_ws_trigger_cnt(uint32_t cnt);
void hal_codec_trigger_delay_cnt_by_ws(uint32_t cnt);
void hal_codec_set_event_trigger_callback(HAL_CODEC_EVENT_TRIGGER_CALLBACK callback);
int hal_codec_timer_trig_i2s_enable(enum HAL_CODEC_TIMER_TRIG_MODE_T mode, uint32_t ticks, bool periodic);
int hal_codec_timer_trig_i2s_disable(void);
void hal_i2s_ws_codec_enable(enum HAL_I2S_ID_T id);
void hal_i2s_ws_codec_disable(enum HAL_I2S_ID_T id);

WEAK void analog_aud_pll_tune_quiet(bool quiet) {}

#ifndef DMA_AUDIO_NO_CODEC_TIMER_IRQ
static void i2s_codec_sync_timer_callback(void)
{
    static uint32_t old_time = 0, old_codec_time = 0;
    static uint32_t irq_cnt = 0;

    POSSIBLY_UNUSED uint32_t time, codec_time, diff_time;

    irq_cnt++;

    time = hal_fast_sys_timer_get();
    if (old_time == 0) {
        old_time = time;
    }

    codec_time = hal_codec_timer_get();
    diff_time = codec_time - old_codec_time;
    old_codec_time = codec_time;

#if defined(DAUD_HOST_DBG_SYNC_VERBOSE) && (DAUD_HOST_DBG_SYNC_VERBOSE > 0)
    if ((irq_cnt % 500) == 0) {
        TRACE(0, "[SYNC_TIMER]: cnt=%d, period=%d, codec_time=%d, diff_time=%d",
              irq_cnt, FAST_TICKS_TO_US(time - old_time), codec_time, diff_time);
    }
#elif defined(DAUD_HOST_DBG_SYNC_VERBOSE) && (DAUD_HOST_DBG_SYNC_VERBOSE > 1)
    TRACE(0, "[SYNC_TIMER]: cnt=%d, period=%d, codec_time=%d, diff_time=%d",
          irq_cnt, FAST_TICKS_TO_US(time - old_time), codec_time, diff_time);
#endif

    old_time = time;
}
#endif /* DMA_AUDIO_NO_CODEC_TIMER_IRQ */

static uint32_t calc_tdm_ws_trigger_cnt(struct AF_STREAM_CONFIG_T *cfg)
{
    uint32_t trig_cnt = WS_TRIGGER_CNT;

    return trig_cnt;
}

enum HAL_I2S_ID_T i2s_device_to_id(enum AUD_STREAM_USE_DEVICE_T device)
{
    enum HAL_I2S_ID_T id = HAL_I2S_ID_QTY;

    if ((device == AUD_STREAM_USE_TDM0_SLAVE)
            || (device == AUD_STREAM_USE_I2S0_SLAVE)
            || (device == AUD_STREAM_USE_TDM0_MASTER)
            || (device == AUD_STREAM_USE_I2S0_MASTER)) {
        id = HAL_I2S_ID_0;
    } else if (device == AUD_STREAM_USE_TDM1_SLAVE
               || device == AUD_STREAM_USE_I2S1_SLAVE
               || device == AUD_STREAM_USE_TDM1_MASTER
               || device == AUD_STREAM_USE_I2S1_MASTER) {
        id = HAL_I2S_ID_1;
    } else {
        ASSERT(false, "[%s]: Bad device=%d", __func__, device);
    }
    return id;
}

static int dma_audio_i2s_trig_codec_enable(enum AUD_STREAM_T stream,
        struct AF_STREAM_CONFIG_T *cfg, bool enable)
{
    enum HAL_I2S_ID_T i2s_id = HAL_I2S_ID_0;
    enum HAL_I2S_ID_T i2s_id_out = HAL_I2S_ID_1;
    enum AUD_STREAM_T codec_stream = AUD_STREAM_PLAYBACK;
    enum AUD_STREAM_USE_DEVICE_T cap_device, play_device, codec_device;
    bool i2s_in_codec_out = false;
    bool codec_in_i2s_out = false;
    bool i2s_in_i2s_out   = false;

    codec_device = AUD_STREAM_USE_DEVICE_NULL;
    play_device = dma_aud_sync_device[AUD_STREAM_PLAYBACK];
    cap_device = dma_aud_sync_device[AUD_STREAM_CAPTURE];

    TRACE(1, "[%s]: stream=%d, enable=%d", __func__, stream, enable);

    if (dma_audio_use_codec_device(play_device) && dma_audio_use_i2s_tdm_device(cap_device)) {
        /* I2S CAPTURE, CODEC PLAYBACK */
        codec_stream = AUD_STREAM_PLAYBACK;
        codec_device = play_device;
        i2s_id = i2s_device_to_id(cap_device);
        i2s_in_codec_out = true;
        TRACE(1, "i2s_in_codec_out enabled");
    } else if (dma_audio_use_codec_device(cap_device) && dma_audio_use_i2s_tdm_device(play_device)) {
        /* CODEC CAPTURE, I2S PLAYBACK */
        codec_stream = AUD_STREAM_CAPTURE;
        codec_device = cap_device;
        i2s_id = i2s_device_to_id(play_device);
        codec_in_i2s_out = true;
        TRACE(1, "codec_in_i2s_out enabled");
    } else if (dma_audio_use_i2s_tdm_device(cap_device) && dma_audio_use_i2s_tdm_device(play_device)) {
        /* I2S CAPTURE, I2S PLAYBACK */
        i2s_id = i2s_device_to_id(cap_device);
        i2s_id_out = i2s_device_to_id(play_device);
        i2s_in_i2s_out = true;
        TRACE(1, "i2s_in_i2s_out enabled");
    } else {
        TRACE(1, "WARNING: [%s]: Bad cap_device=%d, play_device=%d", __func__, cap_device, play_device);
        return -1;
    }
    TRACE(1, "flag=[%d %d %d], device=[%d %d %d], i2s_id=[%d %d]",
          i2s_in_codec_out, codec_in_i2s_out, i2s_in_i2s_out,
          cap_device, play_device, codec_device,
          i2s_id, i2s_id_out);

    if (i2s_in_codec_out || codec_in_i2s_out) {
        if (enable) {
            uint32_t ws_trig_cnt = 0;

            if (stream == AUD_STREAM_CAPTURE) {
                ASSERT(cap_device == cfg->device, "[%s]: Bad cap_device=%d, cfg->device=%d",
                       __func__, cap_device, cfg->device);
            }

            // enable BT trigger CODEC DAC/ADC mode
            af_codec_sync_device_config(codec_device, codec_stream, AF_CODEC_SYNC_TYPE_BT, true);

            // select I2S WS trigger CODEC
            hal_codec_trigger_by_ws_enable();

            // enable I2S WS trigger CODEC
            hal_i2s_ws_codec_enable(i2s_id);

            /* setup CODEC TIMER param */
            // set trigger interval
            ws_trig_cnt = calc_tdm_ws_trigger_cnt(cfg);
            TRACE(1, "ws_trig_cnt=%d", ws_trig_cnt);
            hal_codec_timer_set_ws_trigger_cnt(ws_trig_cnt);

            hal_codec_trigger_delay_cnt_by_ws(1);
            // setup trigger callback
#ifndef DMA_AUDIO_NO_CODEC_TIMER_IRQ
            hal_codec_set_event_trigger_callback(i2s_codec_sync_timer_callback);
#endif
            if (codec_stream == AUD_STREAM_PLAYBACK) {
                // enable trigger DAC mode
                hal_codec_timer_trig_i2s_enable(HAL_CODEC_TIMER_TRIG_MODE_DAC, 0, false);
            } else {
                // enable trigger ADC mode
                hal_codec_timer_trig_i2s_enable(HAL_CODEC_TIMER_TRIG_MODE_ADC, 0, false);
            }
        } else {
            hal_codec_timer_trig_i2s_disable();
            hal_codec_set_event_trigger_callback(NULL);
            hal_codec_trigger_by_ws_disable();

            hal_i2s_ws_codec_disable(i2s_id);

            af_codec_sync_device_config(codec_device, codec_stream, AF_CODEC_SYNC_TYPE_BT, false);
        }
#if defined(DMA_AUDIO_TDM_PLAYBACK) && defined(DMA_AUDIO_TDM_CAPTURE)
#ifndef AF_ADC_I2S_SYNC
#error "AF_ADC_I2S_SYNC must be defined for audio driver!"
#endif

    } else if (i2s_in_i2s_out) {
        if (enable) {
            analog_aud_pll_tune_quiet(true);
            dma_rpc_setup_tune_clock_handler(analog_aud_pll_tune);
            hal_i2s_enable_delay(i2s_id_out);
        } else {
            hal_i2s_disable_delay(i2s_id_out);
            dma_rpc_setup_tune_clock_handler(NULL);
            analog_aud_pll_tune_quiet(false);
        }
#endif
    }
    return 0;
}
#endif /* */

#ifdef CODEC_DYN_SEL_DMA_ACK
void hal_cmu_codec_dma_ack_select(enum HAL_CMU_CODEC_DMA_ACK_T ack, bool sys_dma);
#endif

static void dma_audio_device_select_dma(enum AUD_STREAM_T stream,
                                        enum AUD_STREAM_USE_DEVICE_T device, bool select)
{
#ifdef CODEC_DYN_SEL_DMA_ACK
    int dma_ack = 0;
    bool sys_dma = false;

#ifdef DMA_RPC_SVR_CORE_BTH
    // (1) enable BTH CLOCK for CODEC
    sys_dma = (select == true) ? false : true;
#else
    // SYS M55 CPU as DSP core, select SYS DMA connect with CODEC
    sys_dma = (select == true) ? true : false;
#endif

    if (stream == AUD_STREAM_PLAYBACK) {
        if (device == AUD_STREAM_USE_INT_CODEC) {
            dma_ack = HAL_CMU_CODEC_DAC1_DMA_ACK;
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            dma_ack = HAL_CMU_CODEC_DAC2_DMA_ACK;
        } else if (device == AUD_STREAM_USE_INT_CODEC3) {
            dma_ack = HAL_CMU_CODEC_DAC3_DMA_ACK;
        }
    } else {
        if (device == AUD_STREAM_USE_INT_CODEC) {
            dma_ack = HAL_CMU_CODEC_ADC1_DMA_ACK;
        } else if (device == AUD_STREAM_USE_INT_CODEC2) {
            dma_ack = HAL_CMU_CODEC_ADC2_DMA_ACK;
#ifdef CODEC_WITH_ADC3
        } else if (device == AUD_STREAM_USE_INT_CODEC3) {
            dma_ack = HAL_CMU_CODEC_ADC3_DMA_ACK;
#endif
        }
    }
    if (dma_ack) {
        hal_cmu_codec_dma_ack_select(dma_ack, sys_dma);
    }
#endif
}

static void dma_audio_device_set_sync_mode(enum AUD_STREAM_T stream,
        enum AUD_STREAM_USE_DEVICE_T device,
        struct AF_STREAM_CONFIG_T *cfg,
        bool open)
{
    if (stream == AUD_STREAM_PLAYBACK) {
        switch (device) {
        case AUD_STREAM_USE_INT_CODEC:
            if (open) {
                hal_codec_sw_sync_play_open();
            } else {
                hal_codec_sw_sync_play_close();
            }
            break;
        case AUD_STREAM_USE_INT_CODEC2:
            if (open) {
                hal_codec_sw_sync_play2_open();
            } else {
                hal_codec_sw_sync_play2_close();
            }
            break;
#ifdef CODEC_WITH_DAC3
        case AUD_STREAM_USE_INT_CODEC3:
            if (open) {
                hal_codec_sw_sync_play3_open();
            } else {
                hal_codec_sw_sync_play3_close();
            }
            break;
#endif
#ifdef CODEC_WITH_DAC4
        case AUD_STREAM_USE_INT_CODEC4:
            if (open) {
                hal_codec_sw_sync_play4_open();
            } else {
                hal_codec_sw_sync_play4_close();
            }
            break;
#endif
#ifdef DMA_AUDIO_TDM_PLAYBACK
        case AUD_STREAM_USE_TDM0_MASTER:
        case AUD_STREAM_USE_TDM1_MASTER:
        case AUD_STREAM_USE_I2S0_MASTER:
        case AUD_STREAM_USE_I2S1_MASTER: {
            if (open) {
                dma_audio_i2s_trig_codec_enable(stream, cfg, true);
            } else {
                dma_audio_i2s_trig_codec_enable(stream, cfg, false);
            }
        }
        break;
#endif
        default:
            ASSERT(false, "[%s]: Bad playback device=%d", __func__, device);
            break;
        }
        if (open) {
            TRACE(1, "[%s]: playback device(%d) is opened", __func__, device);
        } else {
            TRACE(1, "[%s]: playback device(%d) is closed", __func__, device);
        }
    } else {
        switch (device) {
        case AUD_STREAM_USE_INT_CODEC:
            if (open) {
                hal_codec_sw_sync_cap_open();
            } else {
                hal_codec_sw_sync_cap_close();
            }
            break;
#ifdef CODEC_WITH_ADC2
        case AUD_STREAM_USE_INT_CODEC2:
            if (open) {
                hal_codec_sw_sync_cap2_open();
            } else {
                hal_codec_sw_sync_cap2_close();
            }
            break;
#endif
#ifdef CODEC_WITH_ADC3
        case AUD_STREAM_USE_INT_CODEC3:
            if (open) {
                hal_codec_sw_sync_cap3_open();
            } else {
                hal_codec_sw_sync_cap3_close();
            }
            break;
#endif
#ifdef DMA_AUDIO_TDM_CAPTURE
        case AUD_STREAM_USE_TDM0_SLAVE:
        case AUD_STREAM_USE_TDM1_SLAVE:
        case AUD_STREAM_USE_I2S0_SLAVE:
        case AUD_STREAM_USE_I2S1_SLAVE: {
            if (open) {
                dma_audio_i2s_trig_codec_enable(stream, cfg, true);
            } else {
                dma_audio_i2s_trig_codec_enable(stream, cfg, false);
            }
        }
        break;
#endif
        default:
            ASSERT(false, "[%s]: Bad capture device=%d", __func__, device);
            break;
        }
        if (open) {
            TRACE(1, "[%s]: capture device(%d) is opened", __func__, device);
        } else {
            TRACE(1, "[%s]: capture device(%d) is closed", __func__, device);
        }
    }
}

static int dma_audio_device_sync_open(enum AUD_STREAM_T stream, struct AF_STREAM_CONFIG_T *cfg)
{
    enum AUD_STREAM_USE_DEVICE_T device = cfg->device;

    dma_audio_device_select_dma(stream, device, true);

    dma_audio_device_set_sync_mode(stream, device, cfg, true);

    return 0;
}

static int dma_audio_device_sync_close(enum AUD_STREAM_T stream)
{
    enum AUD_STREAM_USE_DEVICE_T device = DMA_AUD_GET_SYNC_DEVICE(stream);

    dma_audio_device_set_sync_mode(stream, device, NULL, false);

    dma_audio_device_select_dma(stream, device, false);

    return 0;
}

static void dma_audio_play_device_sync_enable(enum AUD_STREAM_USE_DEVICE_T device)
{
    switch (device) {
    case AUD_STREAM_USE_INT_CODEC:
        hal_codec_sw_sync_play_enable();
        break;
    case AUD_STREAM_USE_INT_CODEC2:
        hal_codec_sw_sync_play2_enable();
        break;
#ifdef CODEC_WITH_DAC3
    case AUD_STREAM_USE_INT_CODEC3:
        hal_codec_sw_sync_play3_enable();
        break;
#endif
#ifdef CODEC_WITH_DAC4
    case AUD_STREAM_USE_INT_CODEC4:
        hal_codec_sw_sync_play4_enable();
        break;
#endif
    default:
        ASSERT(0, "[%s]: bad device %d", __func__, device);
        break;
    }
}

static void dma_audio_capt_device_sync_enable(enum AUD_STREAM_USE_DEVICE_T device)
{
    switch (device) {
    case AUD_STREAM_USE_INT_CODEC:
        hal_codec_sw_sync_cap_enable();
        break;
#ifdef CODEC_WITH_ADC2
    case AUD_STREAM_USE_INT_CODEC2:
        hal_codec_sw_sync_cap2_enable();
        break;
#endif
#ifdef CODEC_WITH_ADC3
    case AUD_STREAM_USE_INT_CODEC3:
        hal_codec_sw_sync_cap3_enable();
        break;
#endif
    default:
        ASSERT(0, "[%s]: bad device %d", __func__, device);
        break;
    }
}

static int dma_audio_device_sync_start(void)
{
    enum AUD_STREAM_USE_DEVICE_T play_device, cap_device;

    play_device = DMA_AUD_GET_SYNC_DEVICE(AUD_STREAM_PLAYBACK);
    cap_device  = DMA_AUD_GET_SYNC_DEVICE(AUD_STREAM_CAPTURE);

    TRACE(1, "[%s]:play_device=%d, cap_device=%d", __func__, play_device, cap_device);

    if (dma_audio_use_codec_device(play_device) && dma_audio_use_codec_device(cap_device)) {
        uint32_t dly_us = DAUD_ADDA_INTV_US;
        // CODEC capture --> CODEC play
        if (cap_device == AUD_STREAM_USE_INT_CODEC2 && play_device == AUD_STREAM_USE_INT_CODEC3) {
            hal_codec_sw_sync_low_latency_enable(dly_us);
        } else {
            uint32_t lock;
            lock = int_lock();
            dma_audio_capt_device_sync_enable(cap_device);
            if (dly_us > 0) {
                hal_sys_timer_delay_us(dly_us);
            }
            dma_audio_play_device_sync_enable(play_device);
            int_unlock(lock);
        }
    } else if (dma_audio_use_codec_device(play_device) && dma_audio_use_i2s_tdm_device(cap_device)) {
        // I2S recv --> CODEC play
        dma_audio_play_device_sync_enable(play_device);
    } else if (dma_audio_use_i2s_tdm_device(play_device) && dma_audio_use_codec_device(cap_device)) {
        // CODEC capture  --> I2S send
        dma_audio_capt_device_sync_enable(cap_device);
    } else if (dma_audio_use_i2s_tdm_device(play_device) && dma_audio_use_i2s_tdm_device(cap_device)) {
    } else {
        ASSERT(0, "[%s]: Bad cap_device=%d, play_device=%d", __func__, cap_device, play_device);
    }
    return 0;
}

static int dma_audio_device_sync_stop(void)
{
    return 0;
}

#ifdef DMA_AUDIO_GPIO_TRIG_CODEC
static const struct HAL_IOMUX_PIN_FUNCTION_MAP codec_trig_iomux[] = {
    {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
};

void hal_codec_hw_sync_dac1_uh_disable(void);
void hal_codec_hw_sync_dac1_uh_enable(enum HAL_CODEC_SYNC_TYPE_T type);

void dma_audio_gpio_trigger_codec_open(void)
{
    hal_iomux_init(codec_trig_iomux, ARRAY_SIZE(codec_trig_iomux));
    hal_gpio_pin_set_dir(codec_trig_iomux[0].pin, HAL_GPIO_DIR_OUT, 1);
    hal_iomux_set_codec_gpio_trigger(codec_trig_iomux[0].pin, false);

    hal_codec_hw_sync_dac1_uh_enable(HAL_CODEC_SYNC_TYPE_GPIO);
}

void dma_audio_gpio_trigger_codec_close(void)
{
    hal_codec_hw_sync_dac1_uh_disable();
}

void dma_audio_gpio_trigger_codec_start(void)
{
    hal_gpio_pin_set(codec_trig_iomux[0].pin);
    hal_sys_timer_delay_us(5);
    hal_gpio_pin_clr(codec_trig_iomux[0].pin);
}
#endif /* DMA_AUDIO_GPIO_TRIG_CODEC */

#ifdef AUDIO_OUTPUT_MULTI_DAC_SW_MERGE
#define CODEC_REG_READ(addr)          (*(volatile uint32_t *)(addr))
#define CODEC_REG_WRITE(addr, val)    ((*(volatile uint32_t *)(addr)) = (val))

void dma_audio_echo_path_enable(bool enable)
{
    uint32_t addr, val;
    struct HAL_CODEC_ECHO_CHAN_CONFIG_T ec_cfg[2];

    memset(&ec_cfg[0], 0, sizeof(ec_cfg[0]));
    memset(&ec_cfg[1], 0, sizeof(ec_cfg[1]));

    TRACE(1, "[%s]: enable = %d", __func__, enable);

    if (enable) {
        ec_cfg[0].chan = AUD_CHANNEL_MAP_CH0;
        ec_cfg[0].rate = HAL_CODEC_ECHO_RATE_384K;
        ec_cfg[0].data = HAL_CODEC_ECHO_CHAN_DAC_SND_DATA;
        ec_cfg[0].enable = true;

        ec_cfg[1].chan = AUD_CHANNEL_MAP_CH1;
        ec_cfg[1].rate = HAL_CODEC_ECHO_RATE_384K;
        ec_cfg[1].data = HAL_CODEC_ECHO_CHAN_DAC_TRI_DATA;
        ec_cfg[1].enable = true;

        hal_codec_echo2_chan_config(&ec_cfg[0]);
        hal_codec_echo2_chan_config(&ec_cfg[1]);

        hal_codec_set_echo_ch(HAL_CODEC_ECHO_CHAN_DAC_TRI_DATA);
        hal_codec_set_echo_ch1(HAL_CODEC_ECHO_CHAN_DAC_TRI_DATA);

        addr = 0x403000AC;
        val = CODEC_REG_READ(addr);
        TRACE(1, "CODEC_REG: [%x] = %x", addr, val);
        addr = 0x40300780;
        val = CODEC_REG_READ(addr);
        TRACE(1, "CODEC_REG: [%x] = %x", addr, val);

    } else {

        ec_cfg[0].chan = AUD_CHANNEL_MAP_CH0;
        ec_cfg[0].rate = HAL_CODEC_ECHO_RATE_48K;
        ec_cfg[0].data = HAL_CODEC_ECHO_CHAN_DAC_DATA_OUT_L;
        ec_cfg[0].enable = false;

        ec_cfg[1].chan = AUD_CHANNEL_MAP_CH1;
        ec_cfg[1].rate = HAL_CODEC_ECHO_RATE_48K;
        ec_cfg[1].data = HAL_CODEC_ECHO_CHAN_DAC_DATA_OUT_L;
        ec_cfg[1].enable = false;

        hal_codec_set_echo_ch(HAL_CODEC_ECHO_CHAN_DAC_DATA_OUT_L);
        hal_codec_set_echo_ch1(HAL_CODEC_ECHO_CHAN_DAC_DATA_OUT_R);

        hal_codec_echo2_chan_config(&ec_cfg[0]);
        hal_codec_echo2_chan_config(&ec_cfg[1]);
    }
}
#endif

void dma_audio_rpcif_open(enum DMA_AUD_RPCIF_USER_T user)
{
    if (!dma_aud_rpcif_user_map) {
        dma_rpcif_open(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        dma_rpcif_open(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    dma_aud_rpcif_user_map |= (1 << user);
}

void dma_audio_rpcif_close(enum DMA_AUD_RPCIF_USER_T user)
{
    dma_aud_rpcif_user_map &= ~(1 << user);
    if (!dma_aud_rpcif_user_map) {
        dma_rpcif_close(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        dma_rpcif_close(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
    }
}

void dma_audio_stream_set_fade_time(uint32_t ms)
{
    TRACE(1, "%s: fade time: %d ms", __func__, ms);
    dma_aud_fade_time_ms = ms;
}

void dma_audio_setup_algo(DMA_AUD_ALGO_T id)
{
    TRACE(0, "[%s] user id:%d", __func__, id);

    g_dma_audio_algo_id = id;

    return;
}

void dma_audio_on(bool on, struct DAUD_STREAM_CONFIG_T *cap_cfg, struct DAUD_STREAM_CONFIG_T *play_cfg)
{
    int ret = 0;

    ASSERT(dma_aud_inited == true, "[%s]: dma audio not inited", __func__);
    TRACE(1, "%s: on=%d", __func__, on);
    if (dma_aud_status == on) {
        return;
    }

    dma_audio_lock();
    if (on) {
        struct AF_STREAM_CONFIG_T stream_cfg;
        struct DAUD_STREAM_CONFIG_T daud_cfg;

        dma_audio_request_freq(DAUD_FREQ_USER_STREAM);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        memset(&daud_cfg, 0, sizeof(daud_cfg));

        dma_audio_rpcif_open(DMA_AUD_RPCIF_USER_APP);

        if (g_dma_audio_algo_id != DMA_AUD_DOWN_MIXER) {
            dma_rpc_set_algo_cfg(0, 0, (void *)g_dma_audio_algo_id, 0);
        }

        /*
         * To setup playback stream cfg to DSP domain.
         * The DSP sub-sys will allocate audio buffer by stream format info.
         */
        if (play_cfg) {
            play_cfg->handler = NULL;
            play_cfg->data_ptr = NULL;
            dma_aud_cur_cfg[AUD_STREAM_PLAYBACK] = *play_cfg;
        }
        dma_rpc_set_stream_cfg(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, (void *)&dma_aud_cur_cfg[AUD_STREAM_PLAYBACK]);

        /*
         * To setup capture stream cfg to DSP domain.
         * The DSP sub-sys will allocate audio buffer by stream format info.
         */
        if (cap_cfg) {
            cap_cfg->handler = NULL;
            cap_cfg->data_ptr = NULL;
            dma_aud_cur_cfg[AUD_STREAM_CAPTURE] = *cap_cfg;
        }
        dma_rpc_set_stream_cfg(DAUD_STREAM_ID, AUD_STREAM_CAPTURE, (void *)&dma_aud_cur_cfg[AUD_STREAM_CAPTURE]);

        DMA_AUD_SET_SYNC_DEVICE(AUD_STREAM_PLAYBACK, dma_aud_cur_cfg[AUD_STREAM_PLAYBACK].device);
        DMA_AUD_SET_SYNC_DEVICE(AUD_STREAM_CAPTURE, dma_aud_cur_cfg[AUD_STREAM_CAPTURE].device);

        /*
         * Get playback stream cfg from DSP domain and audio data buffer has been allocated.
         */
        dma_rpc_get_stream_cfg(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, (void *)&daud_cfg);

        stream_cfg.sample_rate = daud_cfg.sample_rate;
        stream_cfg.bits        = daud_cfg.bits;
        stream_cfg.channel_num = daud_cfg.channel_num;
        stream_cfg.channel_map = daud_cfg.channel_map;
        stream_cfg.device      = daud_cfg.device;
        stream_cfg.io_path     = daud_cfg.io_path;
        stream_cfg.vol         = daud_cfg.vol;
        stream_cfg.handler     = daud_cfg.handler;
        stream_cfg.data_ptr    = daud_cfg.data_ptr;
        stream_cfg.data_size   = daud_cfg.data_size;
        stream_cfg.sync_start  = true;
        if (dma_audio_use_tdm_device(stream_cfg.device)) {
            stream_cfg.sync_start  = daud_cfg.sync_start;
            stream_cfg.slot_cycles = daud_cfg.slot_cycles;
            stream_cfg.align       = daud_cfg.align;
            stream_cfg.fs_edge     = daud_cfg.fs_edge;
            stream_cfg.fs_cycles   = daud_cfg.fs_cycles;
        } else if (dma_audio_use_i2s_device(stream_cfg.device)) {
            stream_cfg.sync_start  = daud_cfg.sync_start;
            stream_cfg.slot_cycles = daud_cfg.slot_cycles;
        }

        TRACE(1, "[dma_audio]: playback: rate=%d,bits=%d data_ptr=%x, data_size=%d",
              stream_cfg.sample_rate, stream_cfg.bits,
              (uint32_t)stream_cfg.data_ptr, stream_cfg.data_size);

#ifndef VOICE_ASSIST_LL_HOWLING
        ret = af_stream_open(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

        ret = dma_audio_device_sync_open(AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "sync_open playback failed: %d", ret);
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        memset(&daud_cfg, 0, sizeof(daud_cfg));

        /*
         * Get capture stream cfg from DSP domain and audio data buffer has been allocated.
         */
        dma_rpc_get_stream_cfg(DAUD_STREAM_ID, AUD_STREAM_CAPTURE, (void *)&daud_cfg);

        stream_cfg.sample_rate = daud_cfg.sample_rate;
        stream_cfg.bits        = daud_cfg.bits;
        stream_cfg.channel_num = daud_cfg.channel_num;
        stream_cfg.channel_map = daud_cfg.channel_map;
        stream_cfg.device      = daud_cfg.device;
        stream_cfg.io_path     = daud_cfg.io_path;
        stream_cfg.vol         = daud_cfg.vol;
        stream_cfg.handler     = daud_cfg.handler;
        stream_cfg.data_ptr    = daud_cfg.data_ptr;
        stream_cfg.data_size   = daud_cfg.data_size;
        stream_cfg.sync_start  = true;
        if (dma_audio_use_tdm_device(stream_cfg.device)) {
            stream_cfg.sync_start  = daud_cfg.sync_start;
            stream_cfg.slot_cycles = daud_cfg.slot_cycles;
            stream_cfg.align       = daud_cfg.align;
            stream_cfg.fs_edge     = daud_cfg.fs_edge;
            stream_cfg.fs_cycles   = daud_cfg.fs_cycles;
        } else if (dma_audio_use_i2s_device(stream_cfg.device)) {
            stream_cfg.sync_start  = daud_cfg.sync_start;
            stream_cfg.slot_cycles = daud_cfg.slot_cycles;
        }

        TRACE(1, "[dma_audio]: capture: rate=%d,bits=%d data_ptr=%x, data_size=%d",
              stream_cfg.sample_rate, stream_cfg.bits,
              (uint32_t)stream_cfg.data_ptr, stream_cfg.data_size);

        ret = af_stream_open(DAUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "af_stream_open capture failed: %d", ret);

#ifdef AUDIO_OUTPUT_MULTI_DAC_SW_MERGE
        hal_codec_set_align_mode_status(CODEC_ALIGN_USER_PSAP, CODEC_ALIGN_MODE_PSAP, true);
        dma_audio_echo_path_enable(true);
#endif

#ifdef DMA_AUDIO_GPIO_TRIG_CODEC
        dma_audio_gpio_trigger_codec_open();
#endif
        ret = dma_audio_device_sync_open(AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "sync_open capture failed: %d", ret);

#ifndef VOICE_ASSIST_LL_HOWLING
        ret = af_stream_start(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);
#endif

        ret = af_stream_start(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "af_stream_start capture failed: %d", ret);
        TRACE(1, "====> dma audio on");

        dma_audio_device_sync_start();

#ifdef DMA_AUDIO_GPIO_TRIG_CODEC
        dma_audio_gpio_trigger_codec_start();
#endif
        if (dma_aud_fade_time_ms) {
            TRACE(1, "====> dma audio fade in %d ms", dma_aud_fade_time_ms);
            dma_rpc_stream_fadein(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, dma_aud_fade_time_ms);
        }
    } else {
        if (dma_aud_fade_time_ms > 0) {
            TRACE(1, "====> dma audio fade out %d ms", dma_aud_fade_time_ms);
            dma_rpc_stream_fadeout(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, dma_aud_fade_time_ms);
            //wait fade out done, reserve ms to avoid incomplete fadeout
            osDelay(dma_aud_fade_time_ms + DAUD_STREAM_FADE_OUT_EXT_MS);
            TRACE(1, "====> fade out done");
        }

        af_stream_stop(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_stop(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);

        dma_audio_device_sync_stop();

        dma_audio_device_sync_close(AUD_STREAM_CAPTURE);
        dma_audio_device_sync_close(AUD_STREAM_PLAYBACK);

#ifdef AUDIO_OUTPUT_MULTI_DAC_SW_MERGE
        dma_audio_echo_path_enable(false);
        hal_codec_set_align_mode_status(CODEC_ALIGN_USER_PSAP, CODEC_ALIGN_MODE_PSAP, false);
#endif

#ifdef DMA_AUDIO_GPIO_TRIG_CODEC
        dma_audio_gpio_trigger_codec_close();
#endif

        af_stream_close(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);

        dma_audio_rpcif_close(DMA_AUD_RPCIF_USER_APP);

        dma_audio_release_freq(DAUD_FREQ_USER_STREAM);
        TRACE(1, "====> dma audio off");
    }
    dma_aud_status = on;
    dma_audio_unlock();
}
