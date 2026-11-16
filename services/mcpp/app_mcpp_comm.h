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
#ifndef __APP_MCPP_COMM_H__
#define __APP_MCPP_COMM_H__

#include <stdint.h>
#include <stdbool.h>
#include "app_mcpp_cfg.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MCPP_VERSION_STRING                  ("V2.0.5.006_rc07_20261110")

typedef void(*app_mcpp_ctl_async_handler_t)(int32_t ctl, void *ptr, uint16_t ptr_len);
typedef void(*app_mcpp_result_async_handler_t)(unsigned char *ptr, short ptr_len);
typedef void* (*app_mcpp_memory_alloc_t)(uint32_t number, uint32_t size);
typedef void(*app_mcpp_memory_free_t)(void *ptr);

typedef enum {
    APP_MCPP_CORE_NULL,

    APP_MCPP_CORE_BTH,
    APP_MCPP_CORE_M55,
    APP_MCPP_CORE_HIFI,
    APP_MCPP_CORE_SENS,
    APP_MCPP_CORE_CP_SUBSYS,
    APP_MCPP_CORE_CP_SUBSYS1,
    APP_MCPP_CORE_CP_SUBSYS2,

    APP_MCPP_CORE_CP,

    APP_MCPP_CORE_QTY
} APP_MCPP_CORE_T;

typedef enum {
    APP_MCPP_STREAM_INDEX_1,
    APP_MCPP_STREAM_INDEX_2,

    APP_MCPP_STREAM_INDEX_MAX
} APP_MCPP_STREAM_INDEX_T;

typedef enum {
    APP_MCPP_SERVER_CORE_INDEX_1,
    APP_MCPP_SERVER_CORE_INDEX_2,

    APP_MCPP_SERVER_CORE_INDEX_MAX
} APP_MCPP_SERVER_CORE_INDEX_T;

typedef enum {
    APP_MCPP_FIFO_CORE_SERVER,
    APP_MCPP_FIFO_CORE_CLIENT,

    APP_MCPP_FIFO_CORE_MAX
} APP_MCPP_FIFO_CORE_T;

typedef enum {
    APP_MCPP_ASYNC = 0x0,
    APP_MCPP_SYNC = 0x1,
    APP_MCPP_NOTIFY = 0x2,
    APP_MCPP_SYNC_IMMED = 0x11,
} APP_MCPP_SYNC_TYPE_T;

/*
 * Sync types carrying MCPP_IMMED_TYPE_FLAG are executed immediately in the
 * dispatching context instead of being deferred to the mcpp server thread
 * (APP_MCPP_SYNC_IMMED keeps the legacy inline APP_MCPP_SYNC behaviour).
 * The flag is an attribute bit, so the same "immediate" semantics can be
 * attached to further request types.
 */
static inline bool mcpp_sync_type_is_immed(APP_MCPP_SYNC_TYPE_T sync_type)
{
    return (sync_type & MCPP_IMMED_TYPE_FLAG) != 0;
}

typedef struct {
    const char *algo_name;
    struct {
        uint32_t sample_rate;
        uint32_t sample_bytes;
        uint32_t io_frame_len;
        uint32_t algo_frame_len;
        uint32_t channel_num;
        uint32_t ch_delay[MCPP_MAX_CHANNEL_NUMBER];
        uint32_t fifo_frame_num;
    } in;

    struct {
        uint32_t sample_rate;
        uint32_t sample_bytes;
        uint32_t io_frame_len;
        uint32_t frame_len;
        uint32_t channel_num;
        uint32_t delay;
        uint32_t fifo_frame_num;
        float proc_ratio;
    } out;

    int32_t params[MCPP_PCM_PARAMS_NUMBER];
} APP_MCPP_STREAM_PCM_INFO_T;

extern const APP_MCPP_CORE_T g_mcpp_core;

typedef int32_t (*algo_process_open_t)(APP_MCPP_STREAM_PCM_INFO_T *cfg);
typedef int32_t (*algo_process_close_t)(void);
typedef int32_t (*algo_process_set_cfg_t)(uint8_t *cfg, uint32_t len);
typedef int32_t (*algo_process_ctl_t)(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len);
typedef int32_t (*algo_process_process_t)(uint8_t *in, uint8_t *out, uint32_t frame_len);
typedef int32_t (*algo_process_detection_t)(uint8_t *in, uint32_t frame_len, uint8_t **ptr, uint32_t *ptr_len);

typedef struct {
    algo_process_open_t      open;
    algo_process_close_t     close;
    algo_process_set_cfg_t   set_cfg;
    algo_process_ctl_t       ctl;
    algo_process_process_t   process;
    algo_process_detection_t detection;
} algo_process_stream_t;

typedef struct {
    const char *algo_name;
    const algo_process_stream_t *algo_ptr;
} algo_descriptor_t;

typedef enum {
    DATA_PROCESS_MODE_NONE,
    DATA_PROCESS_MODE_INTERLEAVE,
    DATA_PROCESS_MODE_DEINTERLEAVE,
    DATA_PROCESS_MODE_END = DATA_PROCESS_MODE_DEINTERLEAVE,

    // Used for output mode, need to used with detection function.
    DATA_PROCESS_MODE_QUICK_CMD,
    DATA_PROCESS_MODE_ASYNC_CMD,
} DATA_PROCESS_MODE_T;

typedef struct {
    int32_t stream_enable;

    APP_MCPP_CORE_T server_core[APP_MCPP_SERVER_CORE_INDEX_MAX];
    APP_MCPP_STREAM_PCM_INFO_T pcm_info[APP_MCPP_SERVER_CORE_INDEX_MAX];
    APP_MCPP_FIFO_CORE_T fifo_core[APP_MCPP_SERVER_CORE_INDEX_MAX];

    DATA_PROCESS_MODE_T in_data_mode[APP_MCPP_SERVER_CORE_INDEX_MAX];
    DATA_PROCESS_MODE_T out_data_mode[APP_MCPP_SERVER_CORE_INDEX_MAX];
    /*
     * Numeric thread priority per server core.
     * Backward/forward compatible: legacy code uses the bool view
     * "is_low_priority_task" (true = low priority tier, false = base tier),
     * new code uses the uint32_t view "priority" (0 = base, larger = lower
     * priority). Both views alias the same per-element storage, so writing
     * is_low_priority_task[i]=true is equivalent to priority[i]=1.
     */
    union {
        uint32_t is_low_priority_task[APP_MCPP_SERVER_CORE_INDEX_MAX];
        uint32_t priority[APP_MCPP_SERVER_CORE_INDEX_MAX];
    };
    bool wait_server_process;
    int wait_server_count;
} APP_MCPP_STREAM_CONFIG_T;

typedef struct {
    const char *name;
    APP_MCPP_STREAM_CONFIG_T stream[APP_MCPP_STREAM_INDEX_MAX];
} APP_MCPP_CONFIG_T;

typedef struct {
    void    *in;
    void    *out;
} APP_MCPP_PCM_T;

#ifdef __cplusplus
}
#endif

#endif
