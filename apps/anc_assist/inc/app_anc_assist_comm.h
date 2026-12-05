/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __APP_ANC_ASSIST_COMM_H__
#define __APP_ANC_ASSIST_COMM_H__

#include "simo_fifo.h"
#include "anc_assist.h"
#include "mcx_comm.h"

#if defined(ANC_ASSIST_VPU_MIC)
#define VOICE_ASSIST_VPU_MIC_CH_NUM  (1)
#else
#define VOICE_ASSIST_VPU_MIC_CH_NUM  (0)
#endif

// VOICE_ASSIST_CH_NUM = mic_ch_num+ref_ch_num
#if !defined(FREEMAN_ENABLED_STERO)
#define VOICE_ASSIST_COMMON_MIC_CH_NUM  (5)
#else
#define VOICE_ASSIST_COMMON_MIC_CH_NUM  (10)
#endif

#define VOICE_ASSIST_ADC_CH_NUM  (VOICE_ASSIST_COMMON_MIC_CH_NUM + VOICE_ASSIST_VPU_MIC_CH_NUM)

#if defined(ANC_ASSIST_VPU_TDM)
#define VOICE_ASSIST_VPU_TDM_CH_NUM  (1)
#else
#define VOICE_ASSIST_VPU_TDM_CH_NUM  (0)
#endif

#define VOICE_ASSIST_CH_NUM  (VOICE_ASSIST_ADC_CH_NUM + VOICE_ASSIST_VPU_TDM_CH_NUM)
#define RESAMPLE_MIC_CHANNEL_NUM VOICE_ASSIST_ADC_CH_NUM

#define ANC_ASSIST_USER_MAX 20

#define PCM_CHANNEL_MAP_CAP_REF                 (1 << 8)
#define PCM_CHANNEL_MAP_CAP_REF2                (1 << 9)
#define PCM_CHANNEL_MAP_CAP_VPU                 (1 << 10)

#ifndef ANC_ASSIST_SAMPLE_RATE_MAX
#define ANC_ASSIST_SAMPLE_RATE_MAX 16000
#endif

#if (ANC_ASSIST_SAMPLE_RATE_MAX == 16000)
#define ASSIST_QUEUE_FRAME_LEN    (128)
#elif (ANC_ASSIST_SAMPLE_RATE_MAX == 32000)
#define ASSIST_QUEUE_FRAME_LEN    (256)
#define HEAP_RESAMPLE_BUFF_SIZE            (1024 * 3 * RESAMPLE_MIC_CHANNEL_NUM * VOICE_ASSIST_ALGO_FRAME_CNT)
#elif (ANC_ASSIST_SAMPLE_RATE_MAX == 48000)
#define ASSIST_QUEUE_FRAME_LEN    (512)
#define HEAP_RESAMPLE_BUFF_SIZE            (1024 * 7 * RESAMPLE_MIC_CHANNEL_NUM * VOICE_ASSIST_ALGO_FRAME_CNT)
#endif

#define ASSIST_QUEUE_FRAME_CNT           (VOICE_ASSIST_ALGO_FRAME_CNT * VOICE_ASSIST_ALGO_FIFO_CNT)
#define ASSIST_QUEUE_BUF_PCM_NUM         (ASSIST_QUEUE_FRAME_LEN * ASSIST_QUEUE_FRAME_CNT)

#define ANC_ASSIST_SYNC_DEFAULT_TIMEOUT_MS      (1000)
#define ANC_ASSIST_NO_WAIT                      (0)

typedef uint32_t ANC_ASSIST_RPC_CMD_T;
typedef uint32_t anc_assist_user_t;

typedef struct {
    float **adc_ch_buf;
    uint8_t adc_ch_num;
    float *vpu_mic;
    uint32_t frame_len;
} anc_assist_frame_data_t;

typedef enum {
    MIC_INDEX_FF = 0,
    MIC_INDEX_FF_L = MIC_INDEX_FF,
    MIC_INDEX_FF_R,
    MIC_INDEX_FF1_L,
    MIC_INDEX_FF1_R,
    MIC_INDEX_FB = MIC_INDEX_FF + MAX_FF_CHANNEL_NUM,
    MIC_INDEX_FB_L = MIC_INDEX_FB,
    MIC_INDEX_FB_R,
    MIC_INDEX_TALK = MIC_INDEX_FB + MAX_FB_CHANNEL_NUM,
    MIC_INDEX_TALK_L = MIC_INDEX_TALK,
    MIC_INDEX_TALK_R,
    MIC_INDEX_REF = MIC_INDEX_TALK + MAX_TALK_CHANNEL_NUM,
    MIC_INDEX_REF_L = MIC_INDEX_REF,
    MIC_INDEX_REF_R,
#if defined(ANC_ASSIST_VPU)
    MIC_INDEX_VPU = MIC_INDEX_REF + MAX_REF_CHANNEL_NUM,
    MIC_INDEX_QTY
#else
    MIC_INDEX_QTY = MIC_INDEX_REF + MAX_REF_CHANNEL_NUM
#endif
} anc_assist_mic_index_t;

typedef enum {
    APP_ANC_ASSIST_CORE_CLOSE = 0,
    APP_ANC_ASSIST_CORE_OPEN,
    APP_ANC_ASSIST_CORE_RESET,
    APP_ANC_ASSIST_CORE_CTRL,
    APP_ANC_ASSIST_CORE_SET_MODE,
    APP_ANC_ASSIST_CORE_INDEX,
    APP_ANC_ASSIST_CORE_SHARE_INFO,
    APP_ANC_ASSIST_CORE_CMD_QTY
} app_anc_assist_core_cmd_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t mic_cfg;
    uint32_t mic_ch_num;
} app_anc_assist_core_share_info_t;

/* fs convention:
 *   16000/32000/48000 - the user consumes mic data at this sample rate
 *   0                 - the user consumes no audio data and only needs a
 *                       periodic callback (heartbeat-type user): excluded
 *                       from the max_fs decision, never triggers 16K
 *                       resampling, and its cap_process is invoked
 *                       periodically at the native capture rate */
typedef struct {
    uint32_t fs;
    uint32_t mic_ch_map;
} anc_assist_user_mic_cfg_t;

typedef enum {
    ANC_ASSIST_ASYNC = 0,
    ANC_ASSIST_SYNC  = 1,
} anc_assist_sync_mode_t;

typedef int32_t (*app_voice_assist_handler_t)(void);
typedef int32_t (*app_voice_assist_update_algo_t)(void);
typedef int32_t (*app_voice_assist_dsp_set_mode_t)(uint32_t mode);
typedef int32_t (*app_voice_assist_ctrl_t)(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len);
typedef int32_t (*app_voice_assist_capture_process_t)(anc_assist_frame_data_t *process_frame_data);
typedef int32_t (*app_voice_assist_sync_info_t)(void *buf, uint32_t len, uint32_t sub_cmd);
typedef int32_t (*app_voice_assist_result_handler_t)(void *buf, uint32_t len, void *other, uint32_t sub_cmd);
typedef anc_assist_user_mic_cfg_t (*app_voice_assist_get_mic_cfg_t)(void);

typedef struct {
    app_voice_assist_handler_t              open;
    app_voice_assist_handler_t              close;
    app_voice_assist_handler_t              reset;
    app_voice_assist_handler_t              get_freq;

    app_voice_assist_ctrl_t                 ctrl;
    app_voice_assist_capture_process_t      cap_process;
    app_voice_assist_dsp_set_mode_t         set_mode;
    app_voice_assist_get_mic_cfg_t          get_cfg;
} voice_assist_algo_callback_t;

typedef struct {
    app_voice_assist_get_mic_cfg_t         get_mic_cfg;
    app_voice_assist_handler_t             get_spk_ch_map;
    app_voice_assist_handler_t             get_vpu_tdm_cfg;
    app_voice_assist_sync_info_t           sync_info;
    app_voice_assist_result_handler_t      result_handler;
} voice_assist_stream_callback_t;

typedef enum {
    APP_ANC_ASSIST_CORE_BTH        = MCX_NODE_BTH,
    APP_ANC_ASSIST_CORE_M55        = MCX_NODE_M55,
    APP_ANC_ASSIST_CORE_HIFI       = MCX_NODE_HIFI,
    APP_ANC_ASSIST_CORE_SENS       = MCX_NODE_SENS,
    APP_ANC_ASSIST_CORE_CP_SUBSYS  = MCX_NODE_CP_SUBSYS,
    APP_ANC_ASSIST_CORE_CP_SUBSYS1 = MCX_NODE_CP_SUBSYS1,
    APP_ANC_ASSIST_CORE_CP_SUBSYS2 = MCX_NODE_CP_SUBSYS2,
    APP_ANC_ASSIST_CORE_CP         = MCX_NODE_CP,

    APP_ANC_ASSIST_CORE_QTY        = MCX_NODE_QTY
} APP_ANC_ASSIST_CORE_T;

typedef enum {
    ANC_ASSIST_CTRL_TYPE_PTR,
    ANC_ASSIST_CTRL_TYPE_BUF
} ANC_ASSIST_CTRL_TYPE_T;

// the lageest size depend on the corebridge
#define RPC_DATA_LEN (RPC_DATA_SIZE * sizeof(uint32_t))
#define RPC_DATA_SIZE (128)
typedef struct {
    ANC_ASSIST_RPC_CMD_T     cmd;
    uint32_t                 user;
    uint32_t                 ctrl;
    APP_ANC_ASSIST_CORE_T    core_client;
    APP_ANC_ASSIST_CORE_T    core_server;

    uint32_t                 ctrl_type;
    uint32_t                 ctrl_buf_len;
    uint32_t                 ctrl_buf[RPC_DATA_SIZE];
} ANC_ASSIST_RPC_T;

typedef struct {
    struct simo_fifo voice_assist_adc_fifo[VOICE_ASSIST_ADC_CH_NUM];
    uint8_t *voice_assist_adc_fifo_mem[VOICE_ASSIST_ADC_CH_NUM];
    struct simo_fifo voice_assist_vpu_fifo;
    uint8_t *voice_assist_vpu_fifo_mem;
} anc_assist_fifo_t;

typedef struct {
    const uint8_t *user_name;
    uint8_t *user_ptr;
    uint32_t *user_mic_cfg;

    APP_ANC_ASSIST_CORE_T core_client;
    APP_ANC_ASSIST_CORE_T core_server;
} voice_assist_user_info_t;

typedef struct {
    const voice_assist_stream_callback_t *voice_assist_callback;
    const voice_assist_algo_callback_t *assist_algo_dsp;

    APP_ANC_ASSIST_CORE_T user_cli_core;
    APP_ANC_ASSIST_CORE_T user_srv_core;
} voice_assist_user_register_cfg;

typedef struct {
    voice_assist_user_info_t *user_info;
    anc_assist_fifo_t *fifo;
    uint16_t fifo_num;
    uint16_t fifo_index;
    bool fifo_on;
    bool cli_supply_fifo;
} anc_assist_client_cfg;

typedef int32_t (*anc_assist_rpc_cmd_handler_t)(uint8_t *ptr, uint16_t len);

uint8_t *voice_assist_get_user_ptr(const uint8_t *name);
uint32_t *voice_assist_get_user_mic_cfg(const uint8_t *name);
int32_t app_voice_assist_dsp_register(uint32_t *user, const uint8_t *name, voice_assist_user_register_cfg* voice_assist_callback);

#endif
