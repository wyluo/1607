/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "cmsis_os.h"
#include "heap_api.h"
#include "app_utils.h"
#include "audioflinger.h"
#include "tgt_hardware.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "hal_aud.h"
#include "hal_tdm.h"
#include "string.h"
#include "audio_relay_frm_defs.h"
#include "audio_relay.h"
#include "audio_relay_cmd.h"
#include "audio_sync.h"

#include "audio_dump.h"
#include "signal_generator.h"

// #define AUDIO_SECONDARY_CAPTURE_DUMP
// #define AUDIO_SECONDARY_PLAYBACK_DUMP
// #define AUDIO_TEST_SYNC_AUDIO_RELAY_DUMP

#define PRIMARY_DAC_SAMPLE_DELAY

#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 0)
#define DEBUG_SYNC_PRINT_THD        (0)
#endif

#define AUDIO_RELAY_DEBUG

#ifdef AUDIO_RELAY_DEBUG
#define DBG_TRACE TRACE
#else
#define DBG_TRACE(...) do{ } while(0)
#endif

#define CHAR_BYTES          (1)
#define SHORT_BYTES         (2)
#define INT_BYTES           (4)

#define SAMPLE_BITS         (24)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#define MIC_CHANNEL_MAP     (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)

#define AF_PINGPONG         (2)

#define AUDIO_RELAY_CLOCK_USER  APP_SYSFREQ_USER_AI_VOICE

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

typedef struct {
    uint32_t role_id_stream_bits;
    uint32_t codec_cap_sample_rate;
    uint32_t codec_cap_frame_len;
    uint32_t codec_cap_ch_num;
    uint32_t codec_play_sample_rate;
    uint32_t codec_play_frame_len;
    uint32_t codec_play_ch_num;
    uint32_t tdm_sample_rate;
    uint32_t tdm_frame_len;
    uint32_t tdm_ch_num;
    uint32_t primary_delay;
    uint32_t secondary_delay;
} audio_relay_mode_cfg_t;

#define ROLE_ID_STREAM_INDEX(role, id, stream)          ((role) * 16 + (id) * AUD_STREAM_NUM + (stream))
#define ROLE_ID_STREAM_BIT(role, id, stream)            (0x01 << ROLE_ID_STREAM_INDEX(role, id, stream))
#define ROLE_ID_STREAM_CHECK(bits, role, id, stream)    (((bits) >> ROLE_ID_STREAM_INDEX(role, id, stream)) & 0x01)

static audio_sync_alloc_t g_malloc_buf = NULL;

static audio_relay_role_t g_role = AUDIO_RELAY_ROLE_QTY;

static audio_relay_mode_t g_stream_mode = AUDIO_RELAY_MODE_QTY;

static uint8_t *g_codec_capture_buf = NULL;
static uint8_t *g_codec_playback_buf = NULL;
static uint8_t *g_tdm_recv_buf = NULL;
static uint8_t *g_tdm_send_buf = NULL;

static uint8_t *g_uplink_pcm_buf = NULL;
static uint32_t g_uplink_pcm_buf_size = 0;

static uint32_t g_uplink_tdm_fs_samples = 0;
static uint32_t g_downlink_tdm_fs_samples = 0;

static uint32_t g_codec_cap_buf_size = 0;
static uint32_t g_codec_play_buf_size = 0;
static uint32_t g_tdm_recv_buf_size = 0;
static uint32_t g_tdm_send_buf_size = 0;

static uint8_t *g_downlink_pcm_buf = NULL;
static uint32_t g_downlink_pcm_buf_size = 0;

#ifdef PRIMARY_DAC_SAMPLE_DELAY
static uint8_t *g_primary_dac_sample_delay_buf = NULL;
static uint32_t g_primary_dac_sample_delay_buf_len = 0;
#endif

static POSSIBLY_UNUSED uint32_t g_tdm_samp_size = SAMPLE_BYTES;
static POSSIBLY_UNUSED uint32_t g_codec_play_samp_size = SAMPLE_BYTES;
static POSSIBLY_UNUSED uint32_t g_codec_cap_samp_size = SAMPLE_BYTES;

static bool g_codec_play_need = false;
static bool g_codec_cap_need = false;
static bool g_tdm_play_need = false;
static bool g_tdm_cap_need = false;

static uint32_t g_codec_dac_vol = TGT_VOLUME_LEVEL_MAX;

static POSSIBLY_UNUSED uint32_t g_tdm_test_cnt = 0;

#define AUDIO_RELAY_ASSERT_ROLE(role) ASSERT((role)!=AUDIO_RELAY_ROLE_QTY, "[%s]: Bad role", __func__);

#if defined(AUDIO_TEST_SYNC_AUDIO_RELAY_DUMP) || defined(AUDIO_SECONDARY_CAPTURE_DUMP) ||defined(AUDIO_SECONDARY_PLAYBACK_DUMP)
typedef short _DUMP_PCM_T;
static _DUMP_PCM_T g_audio_dump_buf[1024];
#endif

typedef void (*AUD_DATA_MEMCPY_CB_T)(uint8_t *dst, uint8_t *src, uint32_t src_len);

static audio_relay_mode_cfg_t g_mode_cfg;
static const audio_relay_mode_cfg_t g_mode_cfg_list[AUDIO_RELAY_MODE_QTY] = {
    // AUDIO_RELAY_MODE_TDM
    {
        .role_id_stream_bits =  \
            ROLE_ID_STREAM_BIT(AUDIO_RELAY_ROLE_PRIMARY,    TDM_STREAM_ID,      AUD_STREAM_PLAYBACK) | \
            ROLE_ID_STREAM_BIT(AUDIO_RELAY_ROLE_PRIMARY,    CODEC_STREAM_ID,    AUD_STREAM_PLAYBACK) | \
            ROLE_ID_STREAM_BIT(AUDIO_RELAY_ROLE_SECONDARY,  TDM_STREAM_ID,      AUD_STREAM_CAPTURE)  | \
            ROLE_ID_STREAM_BIT(AUDIO_RELAY_ROLE_SECONDARY,  CODEC_STREAM_ID,    AUD_STREAM_PLAYBACK),
        .codec_cap_sample_rate  = 0,
        .codec_cap_frame_len    = 0,
        .codec_cap_ch_num       = 0,
        .codec_play_sample_rate = CODEC_SAMPLE_RATE,
        .codec_play_frame_len   = CODEC_FRAME_LEN_SAMP,
        .codec_play_ch_num      = CODEC_CHAN_NUM,
        .tdm_sample_rate        = TDM_SAMPLE_RATE,
        .tdm_frame_len          = TDM_FRAME_LEN_SAMP,
        .tdm_ch_num             = TDM_CHAN_NUM,
        .primary_delay          = CODEC_FRAME_LEN_SAMP + TDM_FRAME_LEN_SAMP - 1,
        .secondary_delay        = 0
    },
};

static enum AUD_STREAM_T g_aud_sync_stream = AUD_STREAM_PLAYBACK;
static i2s_codec_sync_cntl_t i2s_codec_sync_cntl[AUD_STREAM_NUM];

uint32_t hal_codec_timer_us_to_ticks(uint32_t us);
void hal_codec_trigger_delay_cnt_by_ws(uint32_t cnt);
void hal_codec_trigger_by_ws_enable(void);
void hal_codec_trigger_by_ws_disable(void);
void hal_codec_set_event_trigger_callback(HAL_CODEC_EVENT_TRIGGER_CALLBACK callback);
void hal_codec_timer_set_ws_trigger_cnt(uint32_t cnt);
int  hal_codec_timer_trig_i2s_enable(enum HAL_CODEC_TIMER_TRIG_MODE_T mode, uint32_t ticks, bool periodic);

#define CASE_ENUM(e) case e: return "["#e"]"

POSSIBLY_UNUSED static const char *stream_mode_to_str(uint8_t mode)
{
    switch (mode) {
    CASE_ENUM(AUDIO_RELAY_MODE_TDM);
    CASE_ENUM(AUDIO_RELAY_MODE_QTY);
    }
    return "[]";
}

POSSIBLY_UNUSED static const char *role_to_str(uint8_t role)
{
    switch (role) {
    CASE_ENUM(AUDIO_RELAY_ROLE_PRIMARY);
    CASE_ENUM(AUDIO_RELAY_ROLE_SECONDARY);
    CASE_ENUM(AUDIO_RELAY_ROLE_QTY);
    }
    return "[]";
}

int32_t audio_relay_set_role(audio_relay_role_t role)
{
    g_role = role;
    TRACE(2, "[%s] Set role: %s", __func__, role_to_str(role));
    return 0;
}

bool audio_relay_role_is_primary(void)
{
    return (g_role == AUDIO_RELAY_ROLE_PRIMARY);
}

bool audio_relay_role_is_secondary(void)
{
    return (g_role == AUDIO_RELAY_ROLE_SECONDARY);
}

audio_relay_mode_t audio_relay_get_mode(void)
{
    return g_stream_mode;
}

#if defined(DEBUG_SYNC_PRINT_THD)
static uint32_t g_debug_sync_print_cnt = 0;
static uint32_t g_debug_sync_cnt[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];
static uint32_t g_debug_sync_tick[AUD_STREAM_ID_NUM][AUD_STREAM_NUM];

static void debug_stream_sync_init(void)
{
    g_debug_sync_print_cnt = 0;

    for (uint32_t id=0; id<AUD_STREAM_ID_NUM; id++) {
        for (uint32_t stream=0; stream<AUD_STREAM_NUM; stream++) {
            g_debug_sync_cnt[id][stream] = 0;
            g_debug_sync_tick[id][stream] = 0;
        }
    }
}

static void debug_stream_sync_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    g_debug_sync_tick[id][stream] = hal_fast_sys_timer_get();
    g_debug_sync_cnt[id][stream]++;
}

static void debug_stream_sync_print(void)
{
    g_debug_sync_print_cnt++;
    if (g_debug_sync_print_cnt >= DEBUG_SYNC_PRINT_THD) {
        if (g_role == AUDIO_RELAY_ROLE_PRIMARY) {
            TRACE(3, "[PRIMARY SYNC DBG] CNT: %8d, %8d; TIME DIFF: %8dus", \
                g_debug_sync_cnt[TDM_STREAM_ID][AUD_STREAM_PLAYBACK], \
                g_debug_sync_cnt[CODEC_STREAM_ID][AUD_STREAM_PLAYBACK], \
                FAST_TICKS_TO_US(g_debug_sync_tick[CODEC_STREAM_ID][AUD_STREAM_PLAYBACK] - g_debug_sync_tick[TDM_STREAM_ID][AUD_STREAM_PLAYBACK]));
        } else if (g_role == AUDIO_RELAY_ROLE_SECONDARY) {
            TRACE(3, "[SECONDARY SYNC DBG] CNT: %8d, %8d; TIME DIFF: %8dus", \
                g_debug_sync_cnt[TDM_STREAM_ID][AUD_STREAM_CAPTURE], \
                g_debug_sync_cnt[CODEC_STREAM_ID][AUD_STREAM_PLAYBACK], \
                FAST_TICKS_TO_US(g_debug_sync_tick[CODEC_STREAM_ID][AUD_STREAM_PLAYBACK] - g_debug_sync_tick[TDM_STREAM_ID][AUD_STREAM_CAPTURE]));
        } else {
            ASSERT(0, "[%s] role(%d) is invalid", __func__, g_role);
        }
        g_debug_sync_print_cnt = 0;
    }
}
#endif

#if defined(PRIMARY_DAC_SAMPLE_DELAY)
static void _sample_delay_pcm(VOICE_PCM_T *pcm_out_buf, VOICE_PCM_T *pcm_in_buf, uint32_t pcm_len, VOICE_PCM_T *delay_buf, uint32_t delay_len)
{
    ASSERT(pcm_in_buf != pcm_out_buf, "[%s] pcm_in_buf == pcm_out_buf", __func__);
    ASSERT(pcm_len <= delay_len, "[%s] pcm_len(%d) <= delay_len(%d)", __func__, pcm_len, delay_len);

    memcpy(pcm_out_buf, delay_buf, pcm_len * sizeof(VOICE_PCM_T));

    for (uint32_t i=0; i<delay_len - pcm_len; i++) {
        delay_buf[i] = delay_buf[i + pcm_len];
    }

    memcpy(delay_buf + (delay_len - pcm_len), pcm_in_buf, pcm_len * sizeof(VOICE_PCM_T));
}
#endif

static uint32_t get_af_buf_size(uint32_t frame_len, uint32_t ch_num, uint32_t samp_bytes)
{
    return (frame_len * ch_num * samp_bytes * AF_PINGPONG);
}

static uint32_t tdm_recv_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t    POSSIBLY_UNUSED pcm_len = len / sizeof(VOICE_PCM_T);
    uint32_t    POSSIBLY_UNUSED frame_len = pcm_len / g_mode_cfg.tdm_ch_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf = (VOICE_PCM_T *)buf;

    // TRACE(3, "[%s] role: %d, len: %d", __func__, g_role, len);

    if (g_role == AUDIO_RELAY_ROLE_PRIMARY) {
        memcpy(g_uplink_pcm_buf, buf, len);
    } else if (g_role == AUDIO_RELAY_ROLE_SECONDARY) {
        memcpy(g_downlink_pcm_buf, buf, len);
    } else {
        ASSERT(0, "[%s] role(%d) is invalid", __func__, g_role);
    }

    // DUMP32("%d, ", pcm_buf, 4);

    return 0;
}

static uint32_t tdm_send_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t    POSSIBLY_UNUSED pcm_len = len / sizeof(VOICE_PCM_T);
    uint32_t    POSSIBLY_UNUSED frame_len = pcm_len / g_mode_cfg.tdm_ch_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf = (VOICE_PCM_T *)buf;

    // TRACE(3, "[%s] role: %d, len: %d", __func__, g_role, len);

    if (g_role == AUDIO_RELAY_ROLE_PRIMARY) {
#ifdef TDM_SEND_TEST_1K_TONE
        signal_generator_loop_get_data(pcm_buf, frame_len);
#else
        for (uint32_t i=0; i<pcm_len; i++) {
            pcm_buf[i] = g_tdm_test_cnt++;
        }
        DUMP32("%d, ", pcm_buf, 4);
#endif

        // DAC play it
        memcpy(g_downlink_pcm_buf, buf, len);
    } else if (g_role == AUDIO_RELAY_ROLE_SECONDARY) {
        // 
    } else {
        ASSERT(0, "[%s] role(%d) is invalid", __func__, g_role);
    }

    return len;
}

static uint32_t codec_cap_data_handler(uint8_t *buf, uint32_t len)
{
    ASSERT(0, "[%s] Don't support relay ADC", __func__);

    return 0;
}

static uint32_t codec_play_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t    POSSIBLY_UNUSED pcm_len = len / sizeof(VOICE_PCM_T);
    uint32_t    POSSIBLY_UNUSED frame_len = pcm_len / g_mode_cfg.tdm_ch_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf = (VOICE_PCM_T *)buf;

    // TRACE(3, "[%s] role: %d, len: %d", __func__, g_role, len);

#if defined(DEBUG_SYNC_PRINT_THD)
    debug_stream_sync_print();
#endif

    if (g_role == AUDIO_RELAY_ROLE_PRIMARY) {
#ifdef PRIMARY_DAC_SAMPLE_DELAY
        _sample_delay_pcm( pcm_buf,
                    (VOICE_PCM_T *)g_downlink_pcm_buf,
                    pcm_len,
                    (VOICE_PCM_T *)g_primary_dac_sample_delay_buf,
                    g_primary_dac_sample_delay_buf_len / sizeof(VOICE_PCM_T));
#else
        memcpy(buf, g_downlink_pcm_buf, len);
#endif
    } else {
        memcpy(buf, g_downlink_pcm_buf, len);
    }


    return 0;
}

static void audio_sync_timer_irq_handler(void)
{
#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
    static int irq_tick = 0;
    static uint32_t last_local_time = 0;

    POSSIBLY_UNUSED uint32_t local_time;

    irq_tick++;
    local_time = hal_fast_sys_timer_get();
    if (last_local_time == 0) {
        last_local_time = local_time;
    }
    TRACE(0, "[%8d][SYNC_TIMER]: IRQ period=%d", irq_tick, FAST_TICKS_TO_US(local_time-last_local_time));
    last_local_time = local_time;
#endif

    uint32_t codec_time;

    /**
     * When IRQ happen, get the number of CODEC CLK. Then tuning PLL or Resample factor to sync.
     * 0. Set TDM BIT CLK number 1000.
     * 1. When this IRQ happen, the CODEC CLK is 1002
     * 2. Mean CODEC CLK is faster than TDM BIT CLK，then tuning resample factor to lower DAC speed.
     */
    codec_time = hal_codec_timer_get();
    audio_sync_tune_clock(g_aud_sync_stream, codec_time);
}

void audio_replay_sync_tune(float ratio)
{
#if defined(TDM_RELAY_SYNC_DBG) && (TDM_RELAY_SYNC_DBG > 1)
    // ratio = -0.00001;
    TRACE(2, "[%s] ratio*10^6=%d", __func__, (int)(ratio*1000000));
#endif

    af_stream_tune(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, ratio);
}

static int audio_relay_sync_setup(enum AUD_STREAM_T stream, enum AUD_SAMPRATE_T samp_rate, bool setup)
{
    TRACE(0, "%s: stream=%d, setup=%d", __func__, stream, setup);

    audio_sync_init(stream, &i2s_codec_sync_cntl[stream], 12);
    if (setup) {
        audio_sync_setup(stream, samp_rate, audio_replay_sync_tune);
        /**
         * Need to set codec trigger source to BT firstly
         * Then use hal_i2s_ws_codec_enable to switch trigger source to TDM
         */
        af_codec_sync_config(stream, AF_CODEC_SYNC_TYPE_BT, true);
        /* TDM can trigger codec */
        hal_i2s_ws_codec_enable(HAL_I2S_ID_0);
        /* TDM can trigger codec */
        hal_codec_trigger_by_ws_enable();

        /* TDM can trigger codec */
        audio_replay_sync_tune(0);

        /* Set TDM trigger DAC at half frame time */
        hal_codec_trigger_delay_cnt_by_ws((TDM_SAMPLE_RATE * FRAME_BUFF_MS) / 1000 / 2);
        /* Set the number of TDM BIT CLK which will be counted by codec CLK */
        hal_codec_timer_set_ws_trigger_cnt(i2s_codec_sync_cntl[stream].samp_cnt);
        /* When CODEC CLK count the pre-set number of TDM BIT CLK, trigger this IRQ periodically. */
        if (audio_relay_role_is_secondary()) {
            hal_codec_set_event_trigger_callback(audio_sync_timer_irq_handler);
        }
        audio_sync_enable(stream, true);
    } else {
        audio_sync_enable(stream, false);
        hal_codec_timer_trig_i2s_disable();
        hal_codec_set_event_trigger_callback(NULL);
        hal_codec_trigger_by_ws_disable();
        hal_i2s_ws_codec_disable(HAL_I2S_ID_0);
        af_codec_sync_config(stream, AF_CODEC_SYNC_TYPE_BT, false);
    }

    return 0;
}

int32_t audio_relay_stream_open(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    TRACE(0, "id=%d, stream=%d, CODEC_STREAM_ID=%d, TDM_STREAM_ID=%d", \
        id, stream, CODEC_STREAM_ID, TDM_STREAM_ID);

    if (id == CODEC_STREAM_ID) {
        if (stream == AUD_STREAM_CAPTURE) {
            stream_cfg.sample_rate = g_mode_cfg.codec_cap_sample_rate;
            stream_cfg.channel_num = g_mode_cfg.codec_cap_ch_num;
            stream_cfg.channel_map = MIC_CHANNEL_MAP;
            stream_cfg.bits        = (enum AUD_BITS_T)SAMPLE_BITS;
            stream_cfg.vol         = TGT_VOLUME_LEVEL_MAX;
            stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
            stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
            stream_cfg.data_ptr    = g_codec_capture_buf;
            stream_cfg.data_size   = g_codec_cap_buf_size;
            stream_cfg.handler     = codec_cap_data_handler;

            TRACE(0, "CODEC CAPTURE: samp_rate=%d, samp_bits=%d, chan_num=%d, buf_size=%d, buf_ptr=%x", \
                stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, \
                stream_cfg.data_size, (int)stream_cfg.data_ptr);
        } else if (stream == AUD_STREAM_PLAYBACK) {
            stream_cfg.sample_rate = g_mode_cfg.codec_play_sample_rate;
            stream_cfg.channel_num = g_mode_cfg.codec_play_ch_num;
            stream_cfg.bits        = (enum AUD_BITS_T)SAMPLE_BITS;
            stream_cfg.vol         = g_codec_dac_vol;
            stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
            stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
            stream_cfg.data_ptr    = g_codec_playback_buf;
            stream_cfg.data_size   = g_codec_play_buf_size;
            stream_cfg.handler     = codec_play_data_handler;

            TRACE(0, "CODEC PLAYBACK: samp_rate=%d, samp_bits=%d, chan_num=%d, buf_size=%d, buf_ptr=%x", \
                stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, \
                stream_cfg.data_size, (int)stream_cfg.data_ptr);
        } else {
            ASSERT(0, "[%s] CODEC: %d, %d", __func__, id, stream);
        }
    } else if (id == TDM_STREAM_ID) {
            enum AUD_STREAM_USE_DEVICE_T device;
            enum AUD_BITS_T bits;
            bits = AUD_BITS_32;
            if (g_role == AUDIO_RELAY_ROLE_PRIMARY) {
                device = AUD_STREAM_USE_TDM0_MASTER;
                TRACE(0, "device: AUD_STREAM_USE_TDM0_MASTER");
            } else if (g_role == AUDIO_RELAY_ROLE_SECONDARY) {
                device = AUD_STREAM_USE_TDM0_SLAVE;
                TRACE(0, "device: AUD_STREAM_USE_TDM0_SLAVE");
            } else {
                ASSERT(0, "[%s] TDM PLAY: g_role(%d) is invalid", __func__, g_role);
            }

            stream_cfg.sample_rate  = g_mode_cfg.tdm_sample_rate;
            stream_cfg.channel_num  = g_mode_cfg.tdm_ch_num;
            stream_cfg.channel_map  = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
            stream_cfg.bits         = bits;
            stream_cfg.device       = device;
            stream_cfg.slot_cycles  = bits;
            stream_cfg.sync_start   = false;
            stream_cfg.align        = AUD_DATA_ALIGN_LEFT_JUSTIFIED;
            stream_cfg.fs_edge      = AUD_FS_FIRST_EDGE_POS;
            //stream_cfg.fs_cycles    = HAL_TDM_FS_CYCLES_1;
        if (stream == AUD_STREAM_CAPTURE) {
            stream_cfg.vol          = TGT_VOLUME_LEVEL_MAX;
            stream_cfg.io_path      = AUD_IO_PATH_NULL;
            stream_cfg.data_ptr     = g_tdm_recv_buf;
            stream_cfg.data_size    = g_tdm_recv_buf_size;
            stream_cfg.handler      = tdm_recv_data_handler;

            TRACE(0, "TDM CAPTURE: samp_rate=%d, samp_bits=%d, chan_num=%d, buf_size=%d, buf_ptr=%x", \
                stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, \
                stream_cfg.data_size, (int)stream_cfg.data_ptr);
        } else if (stream == AUD_STREAM_PLAYBACK) {
            stream_cfg.vol       = TGT_VOLUME_LEVEL_MAX;
            stream_cfg.io_path   = AUD_IO_PATH_NULL;
            stream_cfg.data_ptr  = g_tdm_send_buf;
            stream_cfg.data_size = g_tdm_send_buf_size;
            stream_cfg.handler   = tdm_send_data_handler;

            TRACE(0, "TDM PLAYBACK: samp_rate=%d, samp_bits=%d, chan_num=%d, buf_size=%d, buf_ptr=%x", \
                stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, \
                stream_cfg.data_size, (int)stream_cfg.data_ptr);
        } else {
            ASSERT(0, "[%s] TDM: %d, %d", __func__, id, stream);
        }
    } else {
        ASSERT(0, "[%s] %d, %d", __func__, id, stream);
    }

    TRACE(6, "[%s] id=%d, stream=%d, sample rate=%d, data size=%d, channel num=%d", __func__, \
        id, \
        stream, \
        stream_cfg.sample_rate, \
        stream_cfg.data_size, \
        stream_cfg.channel_num);

    af_stream_open(id, stream, &stream_cfg);

    return 0;
}

int32_t audio_relay_stream_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    af_stream_close(id, stream);

    return 0;
}

int32_t audio_relay_stream_start(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    af_stream_start(id, stream);

    return 0;
}

int32_t audio_relay_stream_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    af_stream_stop(id, stream);

    return 0;
}

int32_t audio_relay_sync_start(void)
{
    hal_i2s_ws_codec_enable(HAL_I2S_ID_0);
    hal_codec_trigger_by_ws_enable();

    return 0;
}

int32_t audio_relay_sync_stop(void)
{
    hal_i2s_ws_codec_disable(HAL_I2S_ID_0);

    return 0;
}

int32_t audio_relay_open(void)
{
    if (g_codec_play_need) {
        audio_relay_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_codec_cap_need) {
        audio_relay_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    if (g_tdm_play_need) {
        audio_relay_stream_open(TDM_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_cap_need) {
        audio_relay_stream_open(TDM_STREAM_ID, AUD_STREAM_CAPTURE);
    }

    audio_relay_sync_setup(g_aud_sync_stream, CODEC_SAMPLE_RATE, true);

    return 0;
}

int32_t audio_relay_close(void)
{
    if (g_codec_cap_need) {
        audio_relay_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    if (g_codec_play_need) {
        audio_relay_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_play_need) {
        audio_relay_stream_close(TDM_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_cap_need) {
        audio_relay_stream_close(TDM_STREAM_ID, AUD_STREAM_CAPTURE);
    }

    audio_relay_sync_setup(g_aud_sync_stream, CODEC_SAMPLE_RATE, false);

    return 0;
}

int32_t audio_relay_start(void)
{
    if (g_codec_play_need) {
        audio_relay_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_codec_cap_need) {
        audio_relay_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    if (g_tdm_play_need) {
        audio_relay_stream_start(TDM_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_cap_need) {
        audio_relay_stream_start(TDM_STREAM_ID, AUD_STREAM_CAPTURE);
    }

    audio_relay_sync_start();

    return 0;
}

int32_t audio_relay_stop(void)
{
    if (g_codec_cap_need) {
        audio_relay_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    if (g_codec_play_need) {
        audio_relay_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_play_need) {
        audio_relay_stream_stop(TDM_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    if (g_tdm_cap_need) {
        audio_relay_stream_stop(TDM_STREAM_ID, AUD_STREAM_CAPTURE);
    }

    audio_relay_sync_stop();

    return 0;
}

POSSIBLY_UNUSED static void _dump_stream_cfg(const char *s, audio_relay_mode_cfg_t *cfg)
{
    TRACE(0, "-------- %s: --------", s);
    TRACE(0, "role_id_stream_bits    =%x", cfg->role_id_stream_bits    );
    TRACE(0, "codec_cap_sample_rate  =%d", cfg->codec_cap_sample_rate  );
    TRACE(0, "codec_cap_frame_len    =%d", cfg->codec_cap_frame_len    );
    TRACE(0, "codec_cap_ch_num       =%d", cfg->codec_cap_ch_num       );
    TRACE(0, "codec_play_sample_rate =%d", cfg->codec_play_sample_rate );
    TRACE(0, "codec_play_frame_len   =%d", cfg->codec_play_frame_len   );
    TRACE(0, "codec_play_ch_num      =%d", cfg->codec_play_ch_num      );
    TRACE(0, "tdm_sample_rate        =%d", cfg->tdm_sample_rate        );
    TRACE(0, "tdm_frame_len          =%d", cfg->tdm_frame_len          );
    TRACE(0, "tdm_ch_num             =%d", cfg->tdm_ch_num             );
    TRACE(0, "primary_delay          =%d", cfg->primary_delay          );
    TRACE(0, "secondary_delay        =%d", cfg->secondary_delay        );
    TRACE(0, "-------- END --------");
}

POSSIBLY_UNUSED static void _dump_buf_size(const char *s)
{
    TRACE(0, "------- %s --------", s);
    TRACE(0, "role         : %s", role_to_str(g_role));
    TRACE(0, "CODEC play   : %x, size=%d", (uint32_t)g_codec_playback_buf,  g_codec_play_buf_size);
    TRACE(0, "CODEC cap    : %x, size=%d", (uint32_t)g_codec_capture_buf,   g_codec_cap_buf_size );
    TRACE(0, "TDM   send   : %x, size=%d", (uint32_t)g_tdm_send_buf,        g_tdm_send_buf_size);
    TRACE(0, "TDM   recv   : %x, size=%d", (uint32_t)g_tdm_recv_buf,        g_tdm_recv_buf_size);
    TRACE(0, "TDM   dnlink : %x, size=%d", (uint32_t)g_downlink_pcm_buf,    g_downlink_pcm_buf_size);
    TRACE(0, "TDM   uplink : %x, size=%d", (uint32_t)g_uplink_pcm_buf,      g_uplink_pcm_buf_size);
    TRACE(0, "-------- END --------");
}

static uint32_t g_malloc_buf_size = 0;

static void _malloc_buf_reset(void)
{
    g_malloc_buf_size = 0;
    TRACE(1, "[%s]: ", __func__);
}

static void _malloc_buf_info(void)
{
    TRACE(1, "[%s] RAM usage: %d bytes", __func__, g_malloc_buf_size);
}

static void *_malloc_buf(uint32_t size)
{
    void *pbuf = NULL;

    if (size > 0) {
        if (size % 4) {
            size = size + (4 - size % 4);
        }
        ASSERT(g_malloc_buf!=NULL, "[%s]: null func", __func__);
        pbuf = g_malloc_buf(size);
        if (pbuf != NULL) {
            g_malloc_buf_size += size;
        }
        ASSERT(pbuf!=NULL, "[%s]: null ptr, size=%d", __func__, size);
    }
    //TRACE(0, "[%s]: pbuf=%x, size=%d", __func__, (int)pbuf, size);
    return (void *)pbuf;
}

static void audio_relay_buffer_init(void)
{
    audio_relay_mode_cfg_t *cfg = &g_mode_cfg;

    TRACE(0, "[%s]: ", __func__);

    //_dump_stream_cfg("AUDIO STREAM CFG INFO", cfg);

    g_codec_play_buf_size = 0;
    g_codec_cap_buf_size = 0;
    g_tdm_send_buf_size = 0;
    g_tdm_recv_buf_size = 0;
#ifdef PRIMARY_DAC_SAMPLE_DELAY
    g_primary_dac_sample_delay_buf_len = 0;
#endif

    if (g_codec_play_need) {
        g_codec_play_buf_size = get_af_buf_size(
            cfg->codec_play_frame_len,
            cfg->codec_play_ch_num,
            g_codec_play_samp_size);
#ifdef PRIMARY_DAC_SAMPLE_DELAY
        if (audio_relay_role_is_primary()) {
            g_primary_dac_sample_delay_buf_len = cfg->primary_delay * cfg->codec_play_ch_num * g_codec_play_samp_size;
        }
#endif
    }
    if (g_codec_cap_need) {
        g_codec_cap_buf_size = get_af_buf_size(
            cfg->codec_cap_frame_len,
            cfg->codec_cap_ch_num,
            g_codec_cap_samp_size);
    }
    if (g_tdm_play_need) {
        g_tdm_send_buf_size = get_af_buf_size(
            cfg->tdm_frame_len,
            cfg->tdm_ch_num,
            g_tdm_samp_size);
    }
    if (g_tdm_cap_need) {
        g_tdm_recv_buf_size = get_af_buf_size(
            cfg->tdm_frame_len,
            cfg->tdm_ch_num,
            g_tdm_samp_size);
    }

    g_downlink_pcm_buf_size = get_af_buf_size(cfg->tdm_frame_len, cfg->tdm_ch_num, g_tdm_samp_size) / AF_PINGPONG;
    g_uplink_pcm_buf_size = g_downlink_pcm_buf_size;

    _malloc_buf_reset();
    g_codec_playback_buf = (uint8_t *)_malloc_buf(g_codec_play_buf_size);
    g_codec_capture_buf  = (uint8_t *)_malloc_buf(g_codec_cap_buf_size);
    g_tdm_send_buf       = (uint8_t *)_malloc_buf(g_tdm_send_buf_size);
    g_tdm_recv_buf       = (uint8_t *)_malloc_buf(g_tdm_recv_buf_size);
    g_downlink_pcm_buf   = (uint8_t *)_malloc_buf(g_downlink_pcm_buf_size);
    g_uplink_pcm_buf     = (uint8_t *)_malloc_buf(g_uplink_pcm_buf_size);
#ifdef PRIMARY_DAC_SAMPLE_DELAY
    if (g_primary_dac_sample_delay_buf_len != 0) {
        g_primary_dac_sample_delay_buf  = (uint8_t *)_malloc_buf(g_primary_dac_sample_delay_buf_len);
        memset(g_primary_dac_sample_delay_buf, 0, g_primary_dac_sample_delay_buf_len);
    } 
#endif
    _malloc_buf_info();

    //_dump_buf_size("AUDIO BUFFER INFO[1]");
}

static void audio_relay_buffer_deinit(void)
{
    g_codec_capture_buf = NULL;
    g_codec_playback_buf = NULL;
    g_tdm_recv_buf = NULL;
    g_tdm_send_buf = NULL;

    g_uplink_pcm_buf = NULL;
    g_downlink_pcm_buf = NULL;
    TRACE(7, "[%s]: done", __func__);
}

static int audio_relay_request_clock_by_mode(audio_relay_mode_t mode)
{
    enum APP_SYSFREQ_USER_T user = AUDIO_RELAY_CLOCK_USER;

    TRACE(0, "[%s]: mode=%s", __func__, stream_mode_to_str(mode));
    // FIXME: Will fix this
    app_sysfreq_req(user, APP_SYSFREQ_104M);

#if 0
    // FIXME: PCLK = SYS_CLK/2 > sample_rate * bits * channel_num
    hal_cmu_axi_sys_set_freq(HAL_CMU_AXI_FREQ_48M);
    // TRACE(2, "[%s] sys freq calc : %d\n", __func__, hal_sys_timer_calc_cpu_freq(5, 0));
#endif

    return 0;
}

static int audio_relay_release_clock(void)
{
    app_sysfreq_req(AUDIO_RELAY_CLOCK_USER, APP_SYSFREQ_32K);
    return 0;
}

uint32_t audio_relay_get_trigger_delay(bool secondary)
{
    uint32_t delay = 0;

    ASSERT(g_stream_mode < AUDIO_RELAY_MODE_QTY, "[%s] mode(%d) is invalid", __func__, g_stream_mode);
    if (secondary) {
        delay = g_mode_cfg.secondary_delay;
    } else {
        delay = g_mode_cfg.primary_delay;
    }
    TRACE(1, "[%s]: current role=%d, mode=%d, delay=%d", __func__, g_role, g_stream_mode, delay);
    return delay;
}

int32_t audio_relay_init(audio_relay_mode_t mode, audio_sync_alloc_t alloc)
{
    TRACE(3, "[%s] role: %s, mode: %s, vol=%d", __func__,
        role_to_str(g_role), stream_mode_to_str(mode), g_codec_dac_vol);

    audio_relay_request_clock_by_mode(mode);

    ASSERT(mode < AUDIO_RELAY_MODE_QTY, "[%s] mode(%d) is invalid", __func__, mode);
    g_mode_cfg = g_mode_cfg_list[mode];
    g_stream_mode = mode;

    if (alloc == NULL) {
        syspool_init();
        g_malloc_buf = syspool_malloc;
        TRACE(1, "Use syspool, %x", (int)g_malloc_buf);
    } else {
        g_malloc_buf = alloc;
        TRACE(1, "Use ext buf func, %x",  (int)g_malloc_buf);
    }

    g_codec_play_need   = ROLE_ID_STREAM_CHECK(g_mode_cfg.role_id_stream_bits, g_role, CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    g_codec_cap_need    = ROLE_ID_STREAM_CHECK(g_mode_cfg.role_id_stream_bits, g_role, CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    g_tdm_play_need     = ROLE_ID_STREAM_CHECK(g_mode_cfg.role_id_stream_bits, g_role, TDM_STREAM_ID, AUD_STREAM_PLAYBACK);
    g_tdm_cap_need      = ROLE_ID_STREAM_CHECK(g_mode_cfg.role_id_stream_bits, g_role, TDM_STREAM_ID, AUD_STREAM_CAPTURE);

    g_aud_sync_stream = (g_codec_play_need==true) ? AUD_STREAM_PLAYBACK : AUD_STREAM_CAPTURE;
    TRACE(5, "====> aud_sync_stream: %d", g_aud_sync_stream);

    TRACE(5, "====> stream need: codec_play=%d, codec_cap=%d tdm_play=%d, tdm_cap=%d",
        g_codec_play_need, g_codec_cap_need, g_tdm_play_need, g_tdm_cap_need);

    audio_relay_buffer_init();

    audio_relay_mode_cfg_t *cfg = &g_mode_cfg;
    if (cfg->codec_play_sample_rate >= cfg->tdm_sample_rate) {

        ASSERT(cfg->codec_cap_frame_len % cfg->tdm_frame_len == 0,
            "[%s] Bad cap_frame_len=%d, tdm_frame_len=%d", __func__,
            cfg->codec_cap_frame_len, cfg->tdm_frame_len);

        ASSERT(g_mode_cfg.codec_play_frame_len % g_mode_cfg.tdm_frame_len == 0,
            "[%s] Bad play_frame_len=%d, tdm_frame_len=%d", __func__,
                g_mode_cfg.codec_play_frame_len, g_mode_cfg.tdm_frame_len);

        g_uplink_tdm_fs_samples = (cfg->codec_cap_frame_len * cfg->codec_cap_ch_num) / cfg->tdm_frame_len;
        g_downlink_tdm_fs_samples = (cfg->codec_play_frame_len * cfg->codec_play_ch_num) / cfg->tdm_frame_len;
    } else {
        g_uplink_tdm_fs_samples = 1;
        g_downlink_tdm_fs_samples = 1;
    }
    ASSERT(g_uplink_tdm_fs_samples <= cfg->tdm_ch_num,
        "[%s] Bad uplink_tdm_fs_samples=%d > %d", __func__,
        g_uplink_tdm_fs_samples, cfg->tdm_ch_num);

    ASSERT(g_downlink_tdm_fs_samples <= cfg->tdm_ch_num,
        "[%s] Bad downlink_tdm_fs_samples=%d > %d", __func__,
        g_downlink_tdm_fs_samples, cfg->tdm_ch_num);
    TRACE(3, "====> uplink_tdm_fs_samples  : %d", g_uplink_tdm_fs_samples);
    TRACE(3, "====> downlink_tdm_fs_samples: %d", g_downlink_tdm_fs_samples);

    af_set_priority(AF_USER_TEST, osPriorityHigh);

#if defined(DEBUG_SYNC_PRINT_THD)
    debug_stream_sync_init();
    af_set_irq_notification(debug_stream_sync_handler);
#endif

#if defined(AUDIO_TEST_SYNC_AUDIO_RELAY_DUMP) || defined(AUDIO_SECONDARY_CAPTURE_DUMP)
    audio_dump_init(g_mode_cfg.codec_cap_frame_len, sizeof(_DUMP_PCM_T), g_mode_cfg.codec_cap_ch_num);
#endif

#if defined(AUDIO_SECONDARY_PLAYBACK_DUMP)
    audio_dump_init(g_mode_cfg.codec_play_frame_len, sizeof(_DUMP_PCM_T), g_mode_cfg.codec_play_ch_num);
#endif

#ifdef TDM_SEND_TEST_1K_TONE
    signal_generator_init(SG_TYPE_TONE_SIN_1K, g_mode_cfg.tdm_sample_rate, SAMPLE_BITS, g_mode_cfg.tdm_ch_num, -12.0);
#endif

    TRACE(0, "[%s]: done", __func__);
    return 0;
}

int32_t audio_relay_deinit(void)
{
    TRACE(2, "[%s] role=%d", __func__, g_role);

#ifdef TDM_SEND_TEST_1K_TONE
    signal_generator_deinit();
#endif

    // Be careful other application use sys core
    // hal_cmu_axi_sys_set_freq(HAL_CMU_AXI_FREQ_32K);

    af_set_irq_notification(NULL);
    af_set_priority(AF_USER_TEST, osPriorityAboveNormal);

    audio_relay_buffer_deinit();

    g_malloc_buf = NULL;

    g_stream_mode = AUDIO_RELAY_MODE_QTY;

    audio_relay_release_clock();

    return 0;
}
