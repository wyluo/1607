/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#ifndef __AI_MANAGER_DSP_H__
#define __AI_MANAGER_DSP_H__

#include "gsound_target_audio_config.h"
#include "gsound_custom_hotword_external.h"

#ifdef __cplusplus
extern "C"{
#endif

#define MODULE_TRACE_LIMIT                          TR_LEVEL_DEBUG
#define GSOUND_SHARE_MEM_SIZE                       (4096 * 2)

enum DSP_AI_USER{
    DSP_AI_USER_INIT = 0,
    DSP_AI_USER_GEMINI,
    DSP_AI_USER_ALEXA,
    DSP_AI_USER_TENCENT,
    DSP_AI_USER_COUNT,
};

enum DSP_AI_COMMON_CMD{
    DSP_AI_COMMON_CMD_OPEN_MIC = 0,
    DSP_AI_COMMON_CMD_CLOSE_MIC,
    DSP_AI_COMMON_CMD_SHARE_MEMORY,
};

enum DSP_AI_GSOUND_CMD{
    DSP_AI_GSOUND_CMD_INIT                  = 0,
    DSP_AI_GSOUND_CMD_OPEN_MIC              = 1,
    DSP_AI_GSOUND_CMD_CLOSE_MIC             = 2,
    DSP_AI_GSOUND_CMD_AUDIO_INTERFACE_INIT  = 3,
    DSP_AI_GSOUND_CMD_REQUEST_DATA          = 4,
    DSP_AI_GSOUND_CMD_SET_REQ_DATA_FLAG     = 5,
    DSP_AI_GSOUND_CMD_DATA_CONSUMED         = 6,
    DSP_AI_GSOUND_CMD_MIC_DATA              = 7,
    DSP_AI_GSOUND_CMD_UPSTREAM_DATA         = 8,
    DSP_AI_GSOUND_CMD_MODEL_FILE_REQ        = 9,
    DSP_AI_GSOUND_CMD_SYNC_MODEL_FILE       = 10,
    DSP_AI_GSOUND_CMD_HW_START_DETECTION    = 11,
    DSP_AI_GSOUND_CMD_HW_START_STREAM       = 12,
    DSP_AI_GSOUND_CMD_HW_STOP_STREAM        = 13,
    DSP_AI_GSOUND_CMD_HW_STOP_DETECTION     = 14,
    DSP_AI_GSOUND_CMD_HW_MODEL_ACTIVATE     = 15,
    DSP_AI_GSOUND_CMD_HW_DETECTED           = 16,
    DSP_AI_GSOUND_CMD_HW_NEW_DATA_AVAILABLE = 17,
    DSP_AI_GSOUND_CMD_HW_PROCESS_DONE       = 18,
};

enum DSP_GSOUND_MSG_E {
    DSP_GSOUND_MSG_INIT                  = 0,
    DSP_GSOUND_MSG_OPEN_MIC              = 1,
    DSP_GSOUND_MSG_CLOSE_MIC             = 2,
    DSP_GSOUND_MSG_MIC_DATA              = 3,
    DSP_GSOUND_MSG_HW_START_DETECTION    = 4,
    DSP_GSOUND_MSG_HW_STOP_DETECTION     = 5,
    DSP_GSOUND_MSG_HW_MODEL_ACTIVATE     = 6,
    DSP_GSOUND_MSG_SYNC_MODEL_FILE       = 7,
    DSP_GSOUND_MSG_HW_START_STREAM       = 8,
    DSP_GSOUND_MSG_HW_STOP_STREAM        = 9,
    DSP_GSOUND_MSG_MODEL_ACTIVATE        = 10,
};

enum DSP_AI_INIT_CMD {
    DSP_AI_INIT_CMD_SWITCH_OVERLAY          = 0,
};

#define AI_USER_TO_STR(user) \
    ((user == DSP_AI_USER_INIT)    ?  "AI_USER_INIT"    \
   : (user == DSP_AI_USER_GEMINI)  ?  "AI_USER_GSOUND"  \
   : (user == DSP_AI_USER_ALEXA)   ?  "AI_USER_ALEXA"   \
   : (user == DSP_AI_USER_TENCENT) ?  "AI_USER_TENCENT" \
   : "AI_USER_INVLAID")

#define AI_COMMON_REQ_MSG_MAX_SIZE       (64)
#define AI_COMMON_REQ_DATA_MAX_SIZE      (512+16)

struct AI_COMMON_REQ_MSG_T{
    uint8_t ai_user;
    uint8_t reply;
    uint16_t ai_command;
    uint16_t param_len;
    uint8_t param_buf[AI_COMMON_REQ_MSG_MAX_SIZE];
};

struct AI_COMMON_REQ_DATA_T{
    uint8_t ai_user;
    uint8_t reply;
    uint16_t ai_command;
    uint16_t param_len;
    uint8_t param_buf[AI_COMMON_REQ_DATA_MAX_SIZE];
};

typedef struct{
    uint32_t max_num_bytes;
    uint32_t bytes_per_frame;
} AI_GSOUND_CMD_REQUEST_DATA_REQ_T;

typedef struct{
    GSoundTargetHotwordDataMsg sync_hw_data_out;
    bool ready_now_out;
    bool valid;
} AI_GSOUND_CMD_REQUEST_DATA_RSP_T;

typedef struct{
    uint8_t* in_ptr;
    uint8_t* out_ptr;
    uint32_t length;
} GSOUND_PCM_TO_M55_T;

typedef struct{
    uint8_t* raw_data_ptr;
    uint32_t raw_data_len;
    uint8_t* encode_data_ptr;
    uint32_t encode_data_len;
    uint32_t output_sbc_frame_len;
} GSOUND_UPSTREAM_DATA_T;

typedef struct{
    bool needUpdateMdl;
    uint8_t modelId[GSOUND_HOTWORD_MODEL_ID_BYTES];
} GSOUND_MODEL_REQ_T;

typedef struct{
    uint32_t startAddr;
    uint32_t len;
    bool     isLast;
} GSOUND_SYNC_MODEL_INFO_T;

typedef struct{
    osThreadId dsp_ai_voice_tid;
    osMailQId aiv_mailbox;
    osMutexId dsp_ai_cmd_send_mutex_id;
    osMutexId dsp_ai_cmd_rcv_mutex_id;
} GSOUND_SYNC_THREAD_INFO_T;

typedef struct{
    GSOUND_SYNC_THREAD_INFO_T threadInfo;
    uint32_t memPtr;
} GSOUND_INIT_RSP_INFO_T;

typedef struct{
    MODEL_INFO_T modelInfo;
    GSoundTargetAudioInSettings audioSetting;
} GSOUND_START_DECT_INFO_T;

typedef struct
{
    uint32_t id;
    union
    {
        GSOUND_SYNC_MODEL_INFO_T syncInfo;
        GSOUND_START_DECT_INFO_T startDectInfo;
    } p;
} DSP_AI_MESSAGE_BLOCK;

void dsp_ai_send_msg(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len);

void dsp_ai_send_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len);

void dsp_ai_send_msg_with_waiting_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len);

void dsp_ai_send_audio_with_waiting_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif // #ifndef __AI_MANAGER_DSP_H__