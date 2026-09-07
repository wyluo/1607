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
#ifndef __MCPP_COMMON_H__
#define __MCPP_COMMON_H__

#include <stdint.h>
#include "app_mcpp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Framework related configuration
 */

#ifdef RTOS
#include "cmsis_os2.h"
#define MCPP_SRV_THREAD_PRIORITY             (osPriorityAboveNormal)
#define MCPP_SRV_THREAD_BOOST_PRIORITY1      (osPriorityHigh)
#define MCPP_SRV_THREAD_BOOST_PRIORITY2      (osPriorityRealtime)
#define USE_HIGH_AND_LOW_SRV_THREAD

#ifdef USE_HIGH_AND_LOW_SRV_THREAD
#define MCPP_SRV_LOW_THREAD_PRIORITY         (osPriorityNormal7)
#endif
#endif

/**
 * FIFO related configuration
 */

#define PCM_FIFO_FRAME_NUM                   (2)
#define MCPP_FIFO_USE_KFIFO

#ifdef MCPP_FIFO_USE_KFIFO
#include "kfifo.h"
#define mcpp_fifo kfifo
#else
// #include "mfifo.h"
#define mcpp_fifo mfifo
#endif

typedef struct {
    struct mcpp_fifo *in_fifo;
    uint8_t *in_fifo_mem;
    struct mcpp_fifo *out_fifo;
    uint8_t *out_fifo_mem;
} mcpp_fifo_ctx_t;

typedef struct {
    int32_t channel_num;
    uint32_t delay_buf_size[MCPP_MAX_CHANNEL_NUMBER];
    uint8_t *delay_buf[MCPP_MAX_CHANNEL_NUMBER];
} mcpp_delay_ctx_t;

typedef struct {
    char *head;
    uint32_t cmd_data_len;
} MCPP_QUICK_CMD_HEAD;

typedef struct {
    const char *name;
    uint32_t thread_signal;
    APP_MCPP_CORE_T client_core;
    APP_MCPP_STREAM_INDEX_T stream_index;
    APP_MCPP_SERVER_CORE_INDEX_T server_index;

    uint8_t *ptr;
    uint16_t ptr_len;
} MCPP_SERVER_MAILBOX_MSG_T;

typedef struct {
    int32_t ctl;
    void   *ptr;
    uint16_t ptr_len;
    APP_MCPP_SYNC_TYPE_T sync_type;
} APP_MCPP_ALGO_CTL_T;

typedef struct {
    const char *name;
    APP_MCPP_STREAM_CONFIG_T stream[APP_MCPP_STREAM_INDEX_MAX];

    uint32_t stream_fifo_cfg[APP_MCPP_STREAM_INDEX_MAX];
    mcpp_fifo_ctx_t fifo_ctx[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    app_mcpp_ctl_async_handler_t ctl_async_handler[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    app_mcpp_result_async_handler_t result_handler[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];

    APP_MCPP_CORE_T client_core;
    bool stream_opened[APP_MCPP_STREAM_INDEX_MAX];
    bool opened_flag;
} _MCPP_STRUCT_CONFIG_T;

typedef struct {
    const char *name;
    _MCPP_STRUCT_CONFIG_T *struct_cfg;
    const algo_process_stream_t *algo_ptr[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    mcpp_delay_ctx_t delay_buffer[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *process_pcm_buf[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *interlaved_pcm_buf[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *fifo_heap[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint8_t *fifo_buffer[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    int32_t register_number;
    bool server_stream_opened[APP_MCPP_STREAM_INDEX_MAX];
#ifdef MCPP_PROCESS_DEBUG
    uint32_t server_process_cnt[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX];
    uint32_t fifo_time_total_us[APP_MCPP_STREAM_INDEX_MAX][APP_MCPP_SERVER_CORE_INDEX_MAX][2];   // [0:put, 1:get]
#endif
} _MCPP_SRV_CFG_T;

#ifdef __cplusplus
}
#endif

#endif
