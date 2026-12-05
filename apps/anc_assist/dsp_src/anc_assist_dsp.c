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
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "string.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "heap_api.h"
#include "app_utils.h"
#include "speech_utils.h"
#include "anc_assist_dsp.h"
#include "anc_assist_mic.h"
#include "app_anc_assist_comm.h"
#include "audio_dump.h"
#include "anc_assist_resample.h"
#include "anc_assist_heap.h"
#include "anc_assist_cmd.h"
#include "app_anc_assist_cfg.h"

// #define _ASSIST_THREAD_DEBUG

#define ANC_ASSIST_DSP_BASE_MIPS    (6)

#if defined(_ASSIST_THREAD_DEBUG)
#define ASSIST_THREAD_LOG_D(str, ...)       TR_DEBUG(TR_MOD(AUD), "[ASSIST_THREAD]" str, ##__VA_ARGS__)
#else
#define ASSIST_THREAD_LOG_D(str, ...)
#endif

#if (ANC_ASSIST_SAMPLE_RATE_MAX == 32000) || (ANC_ASSIST_SAMPLE_RATE_MAX == 48000)
#define HEAP_BUFF_SIZE HEAP_RESAMPLE_BUFF_SIZE
#include "ext_heap.h"
#endif

#define REASMPLE_MCPS               (3)
#define ANC_ASSIST_16K_FRAME_LEN    (120 * VOICE_ASSIST_ALGO_FRAME_CNT)
#define ANC_ASSIST_ALGO_FRAME_LEN   (ANC_ASSIST_16K_FRAME_LEN * ANC_ASSIST_SAMPLE_RATE_MAX / 16000)
#define ANC_ASSIST_ALGO_FRAME_BYTES (ANC_ASSIST_ALGO_FRAME_LEN * sizeof(float))

//#define ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
//#define ANC_ASSIST_AUDIO_DUMP_16K
#ifdef ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
#define AUDIO_DUMP_LEN  (ANC_ASSIST_ALGO_FRAME_LEN)
#elif defined (ANC_ASSIST_AUDIO_DUMP_16K)
#define AUDIO_DUMP_LEN  (ANC_ASSIST_16K_FRAME_LEN)
#endif
#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
#include "audio_dump.h"
typedef short      _DUMP_PCM_T;
static _DUMP_PCM_T audio_dump_buf[AUDIO_DUMP_LEN];
#endif

typedef struct {
    anc_assist_user_t           user;
    app_anc_assist_core_cmd_t   cmd;
    uint32_t                    ctrl;
    ANC_ASSIST_CTRL_TYPE_T      ctrl_type;
    uint32_t                    ctrl_buf_len;
    uint32_t                    *ctrl_buf;
    void                        *response_ctx;
} ANC_ASSIST_MESSAGE_T;

#ifdef ANC_ASSIST_FIFO_CORE
static float *assist_in_queue_buf[VOICE_ASSIST_CH_NUM] = {NULL};
#endif
static float *assist_process_buf[VOICE_ASSIST_CH_NUM] = {NULL};
static float g_process_buf[VOICE_ASSIST_CH_NUM][ANC_ASSIST_ALGO_FRAME_LEN];
static uint32_t g_in_queue_len = 0;
static uint8_t g_voice_assist_adc_ch_num  = VOICE_ASSIST_ADC_CH_NUM;
static uint32_t g_user_status = 0;
static uint32_t g_user_status_16k = 0;
static uint32_t g_user_status_32k = 0;
static uint32_t g_user_status_48k = 0;
static uint32_t g_frame_len = ANC_ASSIST_16K_FRAME_LEN;
static uint32_t g_sample_rate = 16000;
static uint32_t g_voice_assist_mic_cfg = 0;
static uint32_t g_voice_assist_mic_opened_chan_num = 0;
static anc_assist_fifo_t *g_fifo = NULL;

typedef struct {
    anc_assist_fifo_t *fifo;
    uint16_t fifo_index;
    APP_ANC_ASSIST_CORE_T core_cli;
} anc_assist_srv_cfg;

#ifndef ANC_ASSIST_MAIN_CORE
#error "ANC_ASSIST_MAIN_CORE must be defined to specify the main (cli) core"
#endif

static anc_assist_srv_cfg g_anc_assist_srv_cfg = {
    .fifo = NULL,
    .fifo_index = 0,
    .core_cli = ANC_ASSIST_MAIN_CORE,
};

voice_assist_user_info_t *user_info;
static voice_assist_dsp_cfg_t g_voice_assist_dsp[ANC_ASSIST_USER_MAX];

// Thread
#define ANC_ASSIST_THREAD_STACK_SIZE    (1024 * 4)
static osThreadId anc_assist_thread_tid;
static void anc_assist_thread(void const *argument);
osThreadDef(anc_assist_thread, osPriorityNormal, 1, ANC_ASSIST_THREAD_STACK_SIZE, "anc_assist");

// mailbox
#define ANC_ASSIST_MAIL_MAX                 (30)
static osMailQId anc_assist_mailbox = NULL;
osMailQDef (anc_assist_mailbox, ANC_ASSIST_MAIL_MAX, ANC_ASSIST_MESSAGE_T);

// Mailbox Heap
static heap_handle_t anc_assist_mailbox_heap;
static uint8_t anc_assist_mailbox_heap_pool[1024];

static uint32_t anc_assist_mailbox_cnt(void);

uint8_t *voice_assist_get_user_ptr(const uint8_t *name)
{
    for (uint8_t i=0; i<(ANC_ASSIST_USER_MAX); i++) {
        TRACE(0,"[%s] I = %d, name = %s", __func__, i, name);
        if (((g_voice_assist_dsp[i].name) != NULL) && strcmp(((const char *)g_voice_assist_dsp[i].name), ((const char *)name)) == 0) {
            TRACE(0,"[%s] user_ptr = %p", __func__, g_voice_assist_dsp[i].user_ptr);
            return g_voice_assist_dsp[i].user_ptr;
        }
    }
    return NULL;
}

uint32_t *voice_assist_get_user_mic_cfg(const uint8_t *name)
{
    for (uint8_t i=0; i<(ANC_ASSIST_USER_MAX); i++) {
        if (((g_voice_assist_dsp[i].name) != NULL) && strcmp(((const char *)g_voice_assist_dsp[i].name), ((const char *)name)) == 0) {
            return g_voice_assist_dsp[i].user_mic_cfg;
        }
    }
    return NULL;
}

static void _change_user_dsp_index(voice_assist_dsp_cfg_t  *index1, voice_assist_dsp_cfg_t  *index2)
{
    voice_assist_dsp_cfg_t  tmp;
    memcpy(&tmp, index1, sizeof(voice_assist_dsp_cfg_t ));
    memcpy(index1, index2, sizeof(voice_assist_dsp_cfg_t ));
    memcpy(index2, &tmp, sizeof(voice_assist_dsp_cfg_t ));
}

static void _match_user_index(void)
{
    for(uint8_t j=0; j<ANC_ASSIST_USER_MAX; ++j) {
        for(uint8_t i=0; i<ANC_ASSIST_USER_MAX; ++i) {
            // TRACE(0,"[%s].. line = %d i =%d j =%d", __func__, __LINE__, i, j);
            if((g_voice_assist_dsp[i].dsp != NULL) && (user_info[j].user_name != NULL)
            && (strcmp((const char *)g_voice_assist_dsp[i].name, (const char *)user_info[j].user_name) == 0)) {
                TRACE(0,"[%s] user_name %s dsp_name %s", __func__, user_info[j].user_name, g_voice_assist_dsp[i].name);
                g_voice_assist_dsp[i].user_ptr = user_info[j].user_ptr;
                g_voice_assist_dsp[i].user_mic_cfg = user_info[j].user_mic_cfg;
                g_voice_assist_dsp[i].user_cli_core = user_info[j].core_client;
                g_voice_assist_dsp[i].user_srv_core = user_info[j].core_server;
                *g_voice_assist_dsp[i].user_index = j;
                if (i != j) {
                    _change_user_dsp_index(&g_voice_assist_dsp[i], &g_voice_assist_dsp[j]);
                }
            }
        }
    }
}

int32_t app_voice_assist_dsp_register(uint32_t *user, const uint8_t *name, voice_assist_user_register_cfg *anc_assist_user_cfg)
{
    static uint32_t user_index = 0;
    g_voice_assist_dsp[user_index].dsp = anc_assist_user_cfg->assist_algo_dsp;
    g_voice_assist_dsp[user_index].name = name;
    g_voice_assist_dsp[user_index++].user_index = user;

    return 0;
}

int32_t anc_assist_dsp_send_result_to_apply(anc_assist_user_t user, uint8_t *buf, uint32_t len,  uint32_t cmd)
{
    ANC_ASSIST_RPC_T rpc_cfg;
    uint16_t send_len = sizeof(ANC_ASSIST_RPC_T) - RPC_DATA_LEN + len;

    memset(&rpc_cfg, 0, sizeof(rpc_cfg));
    rpc_cfg.cmd = cmd;
    rpc_cfg.core_client = g_voice_assist_dsp[user].user_cli_core;
    rpc_cfg.core_server = g_voice_assist_dsp[user].user_srv_core;
    rpc_cfg.user = user;

    if (len > 0) {
        ASSERT(len < sizeof(rpc_cfg.ctrl_buf), "buf is too long");
        memcpy(rpc_cfg.ctrl_buf, buf, len);
        rpc_cfg.ctrl_buf_len = len;
    }

    // TRACE(0, "[].. PRC_T_len = %d, len = %d", sizeof(ANC_ASSIST_RPC_T), len);

    anc_assist_send_no_rsp_cmd((uint8_t *)&rpc_cfg, send_len, rpc_cfg.core_client);

    TRACE(3, "[%s] user: %d, cmd: %d OK", __func__, user, cmd);
    return 0;
}

static void anc_assist_frequency_update(void)
{
    uint8_t i = 0;
    uint32_t freq = g_user_status ?  ANC_ASSIST_DSP_BASE_MIPS : 0;
    uint32_t status = 0;
    enum APP_SYSFREQ_FREQ_T total_freq;

    status = g_user_status;

    while(status) {
        if ((g_voice_assist_dsp[i].dsp != NULL) && ((g_user_status & (0x1 << i)) != 0)) {
            if (g_voice_assist_dsp[i].dsp->get_freq != NULL) {
                freq += g_voice_assist_dsp[i].dsp->get_freq();
            } else {
                TRACE(2, "[%s] WARNING: user(%d) don't register get_freq func", __func__, i);
            }
        }
        status &= ~(0x1 << i) ;
        i++;
    }

    if((g_sample_rate > 16000) && (g_user_status_16k != 0)) {
        freq += REASMPLE_MCPS * g_voice_assist_mic_opened_chan_num;
    }

    if (freq >= 168) {
        total_freq = APP_SYSFREQ_208M; // 192
    } else if (freq >= 144) {
        total_freq = APP_SYSFREQ_208M; // 168
    } else if (freq >= 120) {
        total_freq = APP_SYSFREQ_208M; //144
    } else if (freq >= 96) {
        total_freq = APP_SYSFREQ_208M; //120
    } else if(freq >= 72) {
        total_freq = APP_SYSFREQ_104M; //96
    } else if (freq >= 48) {
        total_freq = APP_SYSFREQ_78M; //72
    } else if (freq >= 24) {
        total_freq = APP_SYSFREQ_52M; //48
    } else if (freq >= 15) {
        total_freq = APP_SYSFREQ_26M; //24
    } else if (freq >= 6) {
        total_freq = APP_SYSFREQ_15M; //15
    } else {
        total_freq = APP_SYSFREQ_32K;
    }

    TRACE(3, "[%s] Need freq: %d; Set freq: %d", __func__, freq, total_freq);

    app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, total_freq);
}

static void anc_assist_data_clear(void)
{
    uint32_t len = simo_fifo_len(&(g_fifo->voice_assist_adc_fifo[0]), g_anc_assist_srv_cfg.fifo_index);    // Must check fifo[0]
    uint32_t loop_cnt = len / ANC_ASSIST_ALGO_FRAME_BYTES;

    for (uint32_t j=0; j<loop_cnt; j++) {
        for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
            simo_fifo_get(&(g_fifo->voice_assist_adc_fifo[i]), (uint8_t *)assist_process_buf[i], ANC_ASSIST_ALGO_FRAME_BYTES, g_anc_assist_srv_cfg.fifo_index);
        }
#if defined(ANC_ASSIST_VPU_TDM)
        simo_fifo_get(&(g_fifo->voice_assist_vpu_fifo), (uint8_t *)assist_process_buf[VOICE_ASSIST_CH_NUM - 1], ANC_ASSIST_ALGO_FRAME_BYTES, g_anc_assist_srv_cfg.fifo_index);
#endif
    }

    if (len % ANC_ASSIST_ALGO_FRAME_BYTES > 0) {
        for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
            simo_fifo_get(&(g_fifo->voice_assist_adc_fifo[i]), (uint8_t *)assist_process_buf[i], ANC_ASSIST_ALGO_FRAME_BYTES, g_anc_assist_srv_cfg.fifo_index);
        }
#if defined(ANC_ASSIST_VPU_TDM)
        simo_fifo_get(&(g_fifo->voice_assist_vpu_fifo), (uint8_t *)assist_process_buf[VOICE_ASSIST_CH_NUM - 1], ANC_ASSIST_ALGO_FRAME_BYTES, g_anc_assist_srv_cfg.fifo_index);
#endif
    }
}

#ifdef ANC_ASSIST_FIFO_CORE
static void anc_assist_simo_fifo_init(anc_assist_fifo_t *fifo)
{
    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
        fifo->voice_assist_adc_fifo_mem[i] = (uint8_t *)ADDR_CPU_TO_DEV(assist_in_queue_buf[i]);
    }
#if defined(ANC_ASSIST_VPU_TDM)
    fifo->voice_assist_vpu_fifo_mem = (uint8_t *)ADDR_CPU_TO_DEV(assist_in_queue_buf[VOICE_ASSIST_CH_NUM - 1]);
#endif

    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
        simo_fifo_init(&fifo->voice_assist_adc_fifo[i], fifo->voice_assist_adc_fifo_mem[i], ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
    }
#if defined(ANC_ASSIST_VPU_TDM)
    simo_fifo_init(&fifo->voice_assist_vpu_fifo, fifo->voice_assist_vpu_fifo_mem, ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
#endif
    TRACE(3, "[%s] fifo addr: %p, size: %d", __func__, fifo, g_fifo->voice_assist_adc_fifo[0].size);
}
#endif

#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
static void anc_assist_audio_dump(float **adc_ch_buf)
{
    uint32_t dump_ch = 0;
    audio_dump_clear_up();
    // TODO: Use capture buf

    uint32_t ff_ch_index = 0;
    //app_anc_assist_get_mic_buf_index(ANC_FF_MIC_CH_L, &ff_ch_index);
    if(ff_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[ff_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }

    uint32_t fb_ch_index = 1;
    //app_anc_assist_get_mic_buf_index(ANC_FB_MIC_CH_L, &fb_ch_index);
    if(fb_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[fb_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }

    uint32_t talk_ch_index = 2;
    //app_anc_assist_get_mic_buf_index(ANC_TALK_MIC_CH, &talk_ch_index);
    if(talk_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[talk_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }

    uint32_t ref_ch_index = 3;
    //app_anc_assist_get_mic_buf_index(ANC_REF_MIC_CH, &ref_ch_index);
    if(ref_ch_index >= 0) {
        for (uint32_t i=0; i<AUDIO_DUMP_LEN; i++) {
            audio_dump_buf[i] = (_PCM_T)adc_ch_buf[ref_ch_index][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, audio_dump_buf, AUDIO_DUMP_LEN);
    }

    audio_dump_run();
}
#endif

static int32_t user_fs_process_frame(uint32_t user_status, anc_assist_frame_data_t process_frame_date)
{
#ifdef ANC_ASSIST_AUDIO_DUMP_32K_OR_48K
    if (((g_user_status_48k == user_status) || (g_user_status_32k == user_status)) && (user_status != 0)) {
        anc_assist_audio_dump(process_frame_date.adc_ch_buf);
    }
#elif defined (ANC_ASSIST_AUDIO_DUMP_16K)
    if ((g_user_status_16k == user_status) && (user_status != 0)) {
        anc_assist_audio_dump(process_frame_date.adc_ch_buf);
    }
#endif
    int i = 0;
    uint32_t status = user_status;
    int ret = 0;
    while(status) {
        if ((g_voice_assist_dsp[i].dsp != NULL) && ((user_status & (0x1 << i)) != 0)) {
            if (g_voice_assist_dsp[i].dsp->cap_process != NULL) {
                ret = g_voice_assist_dsp[i].dsp->cap_process(&process_frame_date);
            } else {
                TRACE(2, "[%s] WARNING: user(%d) don't register process func", __func__, i);
            }
        }
        status &= ~(0x1 << i) ;
        i++;
    }
    return ret;
}

static int32_t _process_frame(float **adc_ch_buf, uint8_t adc_ch_num,
#if defined(ANC_ASSIST_VPU_TDM)
                       float *vpu_mic,
#endif
                       uint32_t frame_len)
{
    int ret = 0;
    anc_assist_frame_data_t process_frame_date;

    process_frame_date.adc_ch_buf = adc_ch_buf;
    process_frame_date.adc_ch_num = adc_ch_num;
#if defined(ANC_ASSIST_VPU_TDM)
    process_frame_date.vpu_mic = vpu_mic;
#endif
    process_frame_date.frame_len = frame_len;

    // 32 AND 48 olny one can exist
    ret = user_fs_process_frame(g_user_status_48k, process_frame_date);
    ret = user_fs_process_frame(g_user_status_32k, process_frame_date);

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    if ((g_user_status_16k != 0) && (g_sample_rate != 16000)) {
        anc_assist_resample_process((float *)g_process_buf, frame_len, frame_len);
    }
    process_frame_date.frame_len = frame_len / (g_sample_rate / 16000);
#endif

    ret = user_fs_process_frame(g_user_status_16k, process_frame_date);

    return ret;
}

static int32_t user_reset(anc_assist_user_t user)
{
    if ((g_voice_assist_dsp[user].dsp != NULL) && ((g_user_status & (0x1 << user)) != 0)) {
        if (g_voice_assist_dsp[user].dsp->reset != NULL) {
            g_voice_assist_dsp[user].dsp->reset();
        } else {
            TRACE(2, "[%s] WARNING: user(%d) don't register reset func", __func__, user);
        }
    }

    return 0;
}

static int32_t user_ctrl(anc_assist_user_t user, uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    if ((g_voice_assist_dsp[user].dsp != NULL) && ((g_user_status & (0x1 << user)) != 0)) {
        if (g_voice_assist_dsp[user].dsp->ctrl != NULL) {
            g_voice_assist_dsp[user].dsp->ctrl(ctrl, ptr, ptr_len);
        } else {
            TRACE(2, "[%s] WARNING: user(%d) don't register ctrl func", __func__, user);
        }
        anc_assist_frequency_update();
    }

    return 0;
}

static int32_t user_get_share_info(uint8_t *ptr, uint32_t ptr_len)
{
    app_anc_assist_core_share_info_t *share_info = (app_anc_assist_core_share_info_t*)ptr;
    if ((g_sample_rate != share_info->sample_rate) || (g_voice_assist_mic_cfg != share_info->mic_cfg)) {
        g_sample_rate = share_info->sample_rate;
        g_voice_assist_mic_cfg = share_info->mic_cfg;
        g_voice_assist_mic_opened_chan_num = share_info->mic_ch_num;
        TRACE(2, "rate = %d. mic_cfg=%d ch_num=%d", g_sample_rate, g_voice_assist_mic_cfg, g_voice_assist_mic_opened_chan_num);
        g_frame_len =  (g_sample_rate / 16000) * ANC_ASSIST_16K_FRAME_LEN;
        anc_assist_frequency_update();
        anc_assist_data_clear();
    }
    return 0;
}

int32_t app_anc_assist_get_mic_buf_index(uint32_t mic_map, uint32_t *mic_index)
{
    uint32_t cfg = g_voice_assist_mic_cfg;
    uint32_t index = 0;

    if (mic_index == NULL) {
        return -1;
    }

    while (cfg && (mic_map != 0)) {
        if (cfg & 0x01) {
            if (mic_map & 0x01) {
                *mic_index = index;
                return 0;
            }
            index++;
        }
        cfg >>= 1;
        mic_map >>= 1;
    }

   // TRACE(0, "[%s] WARNING mic_map not in  g_voice_assist_mic_cfg", __func__);

    return -2;
}

int32_t app_anc_assist_get_mic_opened_ch_num()
{
    return g_voice_assist_mic_opened_chan_num;
}

static int32_t all_users_set_mode(uint32_t mode)
{
    for (uint32_t user=0; user<ANC_ASSIST_USER_MAX; user++) {
        if (g_voice_assist_dsp[user].dsp != NULL) {
            if (g_voice_assist_dsp[user].dsp->set_mode != NULL) {
                g_voice_assist_dsp[user].dsp->set_mode(mode);
            }
        }
    }
    anc_assist_frequency_update();

    return 0;
}

static uint32_t POSSIBLY_UNUSED get_all_mic_cfg(uint32_t user_status)
{
    uint32_t mic_cfg = 0;

    for (uint32_t i=0; i<ANC_ASSIST_USER_MAX; i++) {
        if ((g_voice_assist_dsp[i].dsp != NULL) && ((g_user_status & (0x1 << i)) != 0)) {
            if (g_voice_assist_dsp[i].dsp->get_cfg != NULL) {
                mic_cfg |= g_voice_assist_dsp[i].dsp->get_cfg().mic_ch_map;
            }
        }
    }

    return mic_cfg;
}

static int32_t user_open(anc_assist_user_t user)
{
    if (g_user_status == 0) {
        // to do
    }

    if ((g_voice_assist_dsp[user].dsp != NULL) && ((g_user_status & (0x1 << user)) == 0)) {
        if (g_voice_assist_dsp[user].dsp->open != NULL) {
            g_voice_assist_dsp[user].dsp->open();
        } else {
            TRACE(2, "[%s] WARNING: user(%d) don't register open func", __func__, user);
        }
        g_user_status = g_user_status | (0x1 << user);
        if (g_voice_assist_dsp[user].dsp->get_cfg != NULL) {
            if (g_voice_assist_dsp[user].dsp->get_cfg().fs == 16000) {
                g_user_status_16k = g_user_status_16k | (0x1 << user);
            } else if (g_voice_assist_dsp[user].dsp->get_cfg().fs == 32000) {
                g_user_status_32k = g_user_status_32k | (0x1 << user);
            } else if (g_voice_assist_dsp[user].dsp->get_cfg().fs == 48000) {
                g_user_status_48k = g_user_status_48k | (0x1 << user);
            }
        } else {
            TRACE(2, "[%s] WARNING: user(%d) don't register get_cfg func", __func__, user);
        }
        // TRACE(0,"[%s] line = %d g_user_status = %d user = %d", __func__, __LINE__, g_user_status, user);
        anc_assist_frequency_update();
        //g_voice_assist_mic_cfg = get_all_mic_cfg(g_user_status);
    }

    return 0;
}

static int32_t user_close(anc_assist_user_t user)
{
    if ((g_voice_assist_dsp[user].dsp != NULL) && ((g_user_status & (0x1 << user)) != 0)) {
        if (g_voice_assist_dsp[user].dsp->close != NULL) {
            g_voice_assist_dsp[user].dsp->close();
        } else {
            TRACE(2, "[%s] WARNING: user(%d) don't register close func", __func__, user);
        }
        g_user_status = g_user_status & ~(0x1 << user);
        if (g_voice_assist_dsp[user].dsp->get_cfg().fs== 16000) {
            g_user_status_16k = g_user_status_16k & ~(0x1 << user);
        } else if (g_voice_assist_dsp[user].dsp->get_cfg().fs == 32000) {
            g_user_status_32k = g_user_status_32k & ~(0x1 << user);
        } else if (g_voice_assist_dsp[user].dsp->get_cfg().fs == 48000) {
            g_user_status_48k = g_user_status_48k & ~(0x1 << user);
        }
        anc_assist_frequency_update();
        //g_voice_assist_mic_cfg = get_all_mic_cfg(g_user_status);
    }

    if (g_user_status == 0) {
        anc_assist_data_clear();
    }

    return 0;
}

static void anc_assist_mailbox_heap_init(void)
{
    anc_assist_mailbox_heap =
        heap_register(anc_assist_mailbox_heap_pool,
        sizeof(anc_assist_mailbox_heap_pool));
}

static void *anc_assist_mailbox_heap_malloc(uint32_t size)
{
    void *ptr = NULL;
    if (size){
        ptr = heap_malloc(anc_assist_mailbox_heap, size);
        ASSERT(ptr, "%s size:%d, mailboxCnt:%d", __func__, size, anc_assist_mailbox_cnt());
    }
    return ptr;
}

static void anc_assist_mailbox_heap_free(void *rmem)
{
    if (rmem){
        heap_free(anc_assist_mailbox_heap, rmem);
    }
}

static uint32_t anc_assist_mailbox_cnt(void)
{
    return osMailGetCount(anc_assist_mailbox);
}

static int anc_assist_mailbox_put(ANC_ASSIST_MESSAGE_T *msg_src)
{
    osStatus status = osOK;

    ANC_ASSIST_MESSAGE_T *msg = NULL;
    msg = (ANC_ASSIST_MESSAGE_T *)osMailAlloc(anc_assist_mailbox, 0);

    if (!msg) {
        osEvent evt;
        TRACE(0, "[ANC_ASSIST] osMailAlloc error dump");
        for (uint8_t i = 0; i < ANC_ASSIST_MAIL_MAX; i++)
        {
            evt = osMailGet(anc_assist_mailbox, 0);
            if (evt.status == osEventMail) {
                TRACE(4, "cnt:%d user:%d param:%d/%p",
                      i,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->user,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->cmd,
                      ((ANC_ASSIST_MESSAGE_T *)(evt.value.p))->ctrl_buf);
            } else {
                TRACE(2, "cnt:%d %d", i, evt.status);
                break;
            }
        }
        TRACE(0, "osMailAlloc error dump end");
        ASSERT(0, "[ANC_ASSIST] osMailAlloc error");
    } else {
        msg->user = msg_src->user;
        msg->cmd = msg_src->cmd;
        msg->ctrl = msg_src->ctrl;
        msg->ctrl_type = msg_src->ctrl_type;
        msg->ctrl_buf_len = msg_src->ctrl_buf_len;
        msg->ctrl_buf = msg_src->ctrl_buf;
        msg->response_ctx = msg_src->response_ctx;

        status = osMailPut(anc_assist_mailbox, msg);
        if (osOK != status) {
            TRACE(2, "[%s] WARNING: failed: %d", __func__, status);
        }
    }

    return (int)status;
}

static int anc_assist_mailbox_get(ANC_ASSIST_MESSAGE_T **msg)
{
    int ret = 0;
    osEvent evt;
    evt = osMailGet(anc_assist_mailbox, osWaitForever);

    if (evt.status == osEventMail) {
        *msg = (ANC_ASSIST_MESSAGE_T *)evt.value.p;
    } else {
        ret = -1;
    }

    return ret;
}

static int anc_assist_mailbox_free(ANC_ASSIST_MESSAGE_T *msg)
{
    osStatus status;

    anc_assist_mailbox_heap_free(msg->ctrl_buf);
    status = osMailFree(anc_assist_mailbox, msg);
    if (osOK != status) {
        TRACE(2, "[%s] WARNING: failed: %d", __func__, status);
    }

    return (int)status;
}

static bool anc_assist_data_is_ready(void)
{
    if (simo_fifo_len(&g_fifo->voice_assist_adc_fifo[VOICE_ASSIST_ADC_CH_NUM -1], g_anc_assist_srv_cfg.fifo_index) >= ANC_ASSIST_ALGO_FRAME_BYTES) {
        return true;
    } else {
        return false;
    }
}

extern APP_ANC_ASSIST_CORE_T g_anc_assist_core;
static void anc_assist_thread(void const *argument)
{
    ANC_ASSIST_MESSAGE_T *msg_p = NULL;
    float *adc_ch_buf[VOICE_ASSIST_ADC_CH_NUM];

    while(1) {
        if (!anc_assist_mailbox_get(&msg_p)) {
            ANC_ASSIST_LOG_D("[%s].. CMD = %d", __func__, msg_p->cmd);
            if (msg_p->cmd == APP_ANC_ASSIST_CORE_OPEN) {
                user_open(msg_p->user);
                anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_CLOSE) {
                user_close(msg_p->user);
                anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_RESET) {
                user_reset(msg_p->user);
                anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_CTRL) {
                if(msg_p->ctrl_type == ANC_ASSIST_CTRL_TYPE_PTR) {
                    user_ctrl(msg_p->user, msg_p->ctrl, (uint8_t *)msg_p->ctrl_buf[0], msg_p->ctrl_buf_len);
                } else {
                    user_ctrl(msg_p->user, msg_p->ctrl, (uint8_t *)msg_p->ctrl_buf, msg_p->ctrl_buf_len);
                }
               anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_SET_MODE) {
                all_users_set_mode(msg_p->ctrl);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_INDEX) {
                anc_assist_client_cfg *cli_cfg = (anc_assist_client_cfg *)msg_p->ctrl_buf[0];
                TRACE(0,"[%s].. cli cfg = %p,user info =%p", __func__, cli_cfg, cli_cfg->user_info);
                g_anc_assist_srv_cfg.fifo_index = g_anc_assist_core;
                if (cli_cfg->cli_supply_fifo) {
                    g_anc_assist_srv_cfg.fifo = cli_cfg->fifo;
                    g_fifo = g_anc_assist_srv_cfg.fifo;
                    TRACE(0,"[%s].. FIFO ADDR : %p srv_index = %d", __func__, &cli_cfg->fifo->voice_assist_adc_fifo, g_anc_assist_srv_cfg.fifo_index);
#ifdef ANC_ASSIST_FIFO_CORE
                } else {
                    anc_assist_simo_fifo_init(g_fifo);
                    g_anc_assist_srv_cfg.fifo = g_fifo;
                    cli_cfg->fifo = ADDR_CPU_TO_DEV(g_fifo);
#endif
                }
                user_info = cli_cfg->user_info;
                _match_user_index();
                anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            } else if (msg_p->cmd == APP_ANC_ASSIST_CORE_SHARE_INFO) {
                user_get_share_info((uint8_t *)msg_p->ctrl_buf[0], msg_p->ctrl_buf_len);
                anc_assist_cmd_ack(g_anc_assist_srv_cfg.core_cli, msg_p->response_ctx);
            }
            anc_assist_mailbox_free(msg_p);

            while (g_user_status != 0) {
                if (anc_assist_data_is_ready()) {
                    ASSIST_THREAD_LOG_D("Process run start ...");

                    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
                        adc_ch_buf[i] = assist_process_buf[i];
                    }

                    for (uint8_t i = 0; i < g_voice_assist_adc_ch_num; i++) {
                        simo_fifo_get(&(g_fifo->voice_assist_adc_fifo[i]), (uint8_t *)adc_ch_buf[i], (g_frame_len * sizeof(float)), g_anc_assist_srv_cfg.fifo_index);
                    }
#if defined(ANC_ASSIST_VPU_TDM)
                    simo_fifo_get(&(g_fifo->voice_assist_vpu_fifo), (uint8_t *)assist_process_buf[VOICE_ASSIST_CH_NUM - 1], (g_frame_len * sizeof(float) / (g_sample_rate / 16000)), g_anc_assist_srv_cfg.fifo_index);
#endif
                    _process_frame(adc_ch_buf, g_voice_assist_adc_ch_num,
#if defined(ANC_ASSIST_VPU_TDM)
                                    assist_process_buf[VOICE_ASSIST_CH_NUM - 1],
#endif
                                    g_frame_len);

                                    ASSIST_THREAD_LOG_D("Process run end ...");
                    if (anc_assist_mailbox_cnt() > 0) {
                        break;
                    }
                } else {
                    if (anc_assist_mailbox_cnt() > 0) {
                        break;
                    } else {
                        osDelay(3);
                    }
                }
            }
        }
    }
}

static int32_t anc_assist_dsp_rcv_cmd(uint8_t *buf, uint16_t len)
{
    ANC_ASSIST_MESSAGE_T msg;
    ANC_ASSIST_RPC_T *rpc_cfg = (ANC_ASSIST_RPC_T *)buf;

    memset(&msg, 0, sizeof(msg));
    msg.user         = rpc_cfg->user;
    msg.cmd          = rpc_cfg->cmd;
    msg.ctrl         = rpc_cfg->ctrl;
    msg.ctrl_buf_len = rpc_cfg->ctrl_buf_len;
    msg.ctrl_type    = rpc_cfg->ctrl_type;
    msg.response_ctx = anc_assist_cmd_take_response_ctx();

    if (msg.ctrl_type == ANC_ASSIST_CTRL_TYPE_PTR) {
        msg.ctrl_buf = (uint32_t *)anc_assist_mailbox_heap_malloc(sizeof(uint32_t *));
        msg.ctrl_buf[0] = rpc_cfg->ctrl_buf[0];
    } else {
        msg.ctrl_buf = (uint32_t *)anc_assist_mailbox_heap_malloc(msg.ctrl_buf_len);
        memcpy(msg.ctrl_buf, rpc_cfg->ctrl_buf, msg.ctrl_buf_len);
    }

    anc_assist_mailbox_put(&msg);

    TRACE(3, "[%s] user=%d cmd=%d status=0x%x type=%u len=%u buf_val=0x%x",
        __func__, msg.user, msg.cmd, g_user_status,
        msg.ctrl_type, msg.ctrl_buf_len,msg.ctrl_buf[0]);

    return 0;
}

int32_t anc_assist_dsp_open(void)
{
    TRACE(1, "[%s] START", __func__);

    g_user_status = 0;
    g_in_queue_len = 0;

    anc_assist_heap_init();

    for(uint32_t ch = 0; ch < VOICE_ASSIST_CH_NUM; ch++) {
#ifdef ANC_ASSIST_FIFO_CORE
        assist_in_queue_buf[ch] = (float *)anc_assist_heap_callloc(ASSIST_QUEUE_BUF_PCM_NUM, sizeof(float));
        ASSERT(assist_in_queue_buf[ch] != NULL, "assist_in_queue_buf is malloc error");
        memset((uint8_t *)assist_in_queue_buf[ch], 0, ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float));
#endif
        assist_process_buf[ch] = g_process_buf[ch];
    }

#ifdef ANC_ASSIST_FIFO_CORE
    g_fifo = (anc_assist_fifo_t*)anc_assist_heap_callloc(1, sizeof(anc_assist_fifo_t));
    ASSERT(g_fifo != NULL, "g_fifo is malloc error");
    TRACE(1, "[%p] g_fifo_addr", g_fifo);
#endif

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    ext_heap_init();
    anc_assist_resample_init(ANC_ASSIST_SAMPLE_RATE_MAX, ANC_ASSIST_ALGO_FRAME_LEN, &ext_allocator);
#endif

#if defined(ANC_ASSIST_AUDIO_DUMP_32K_OR_48K) || defined(ANC_ASSIST_AUDIO_DUMP_16K)
    audio_dump_init(AUDIO_DUMP_LEN, sizeof(_DUMP_PCM_T), 4);
#endif

    anc_assist_mailbox_heap_init();

    anc_assist_mailbox = osMailCreate(osMailQ(anc_assist_mailbox), NULL);
    ASSERT(anc_assist_mailbox != NULL, "[%s] Can not create mailbox", __func__);

    anc_assist_thread_tid = osThreadCreate(osThread(anc_assist_thread), NULL);
    ASSERT(anc_assist_thread_tid != NULL, "[%s] Can not create thread", __func__);

    osSignalSet(anc_assist_thread_tid, 0x0);

    anc_assist_cmd_init();
    anc_assist_cmd_received_server_cb_register(anc_assist_dsp_rcv_cmd);
    anc_assist_core_channel_open(g_anc_assist_srv_cfg.core_cli);

    ANC_ASSIST_LOG_I("Init cfg: max sample rate=%d, frame cnt=%d, fifo cnt=%d",
            ANC_ASSIST_SAMPLE_RATE_MAX,
            VOICE_ASSIST_ALGO_FRAME_CNT,
            VOICE_ASSIST_ALGO_FIFO_CNT);

    return 0;
}

int32_t anc_assist_dsp_close(void)
{
    TRACE(1, "[%s] ...", __func__);

#if (ANC_ASSIST_SAMPLE_RATE_MAX != 16000)
    anc_assist_resample_deinit(ANC_ASSIST_SAMPLE_RATE_MAX);
#endif

    return 0;
}

int32_t anc_assist_dsp_capture_set_mode(uint32_t mode)
{
    ANC_ASSIST_RPC_T rx_cmd;
    memset(&rx_cmd, 0, sizeof(rx_cmd));
    rx_cmd.cmd = APP_ANC_ASSIST_CORE_SET_MODE;
    rx_cmd.ctrl = mode;
    anc_assist_dsp_rcv_cmd((uint8_t *)&rx_cmd, sizeof(rx_cmd));

    return 0;
}

int32_t anc_assist_dsp_thread_loop_test(void)
{
    uint32_t cnt = 0;

    while (1) {
        app_sysfreq_req(APP_SYSFREQ_USER_VOICE_ASSIST, APP_SYSFREQ_26M);
        anc_assist_dsp_open();
        hal_sys_timer_delay_us(13000);

        extern void rtx_show_memory_stats(void);
        rtx_show_memory_stats();

        TRACE(2, "[%s] cnt: %d", __func__, cnt++);
    }

    return 0;
}
