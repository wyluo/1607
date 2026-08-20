/*****************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 *****************************************************************************/
#ifndef __TINYREC_TYPES_H__
#define __TINYREC_TYPES_H__

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "tinyrec.h"
#include "tinyrec_list.h"
#include "tinyrec_ringbuf.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TINYRECORDER_VER                ("0.0.4")

enum TINYREC_STATE_E {
    TINYREC_STATE_IDLE = 0,
    TINYREC_STATE_READY,
    TINYREC_STATE_RECORDING,
    TINYREC_STATE_PAUSED,
    TINYREC_STATE_FLUSHING,
    TINYREC_STATE_STOPPED,
    TINYREC_STATE_ERROR,
};

struct TINYREC_OUT_BUF_T {
    uint8_t                *data;
    uint32_t                size;
    uint32_t                free_size;
};

struct TINYREC_RECORDER_CFG_T {
    struct TINYREC_DEVICE_CFG_T     device_cfg;
    struct TINYREC_ENCODE_CFG_T     encode_cfg;
    struct TINYREC_FILE_CFG_T       file_cfg;
};

#define TINYREC_RINGBUF_INITED   (1 << 0)
#define TINYREC_DEVICE_BOUND     (1 << 1)
#define TINYREC_DEVICE_OPENED    (1 << 2)
#define TINYREC_DEVICE_STARTED   (1 << 3)
#define TINYREC_FILE_BOUND       (1 << 4)
#define TINYREC_FILE_OPENED      (1 << 5)
#define TINYREC_ENCODE_BOUND     (1 << 6)
#define TINYREC_ENCODE_OPENED    (1 << 7)

enum TINYREC_WORKER_CMD_E {
    TINYREC_WORKER_CMD_NONE = 0,
    TINYREC_WORKER_CMD_DEVICE,
    TINYREC_WORKER_CMD_RECORD,
    TINYREC_WORKER_CMD_PAUSE,
    TINYREC_WORKER_CMD_RESUME,
    TINYREC_WORKER_CMD_STOP,
    TINYREC_WORKER_CMD_QUIT,
    TINYREC_WORKER_CMD_DESTROY,
};

struct TINYREC_RECORDER_T {
    struct TINYREC_RECORDER_CFG_T         cfg;
    struct TINYREC_DEVICE_CFG_T           pending_device_cfg;
    struct TINYREC_ENCODE_CFG_T           pending_encode_cfg;
    struct TINYREC_FILE_CFG_T             pending_file_cfg;
    enum TINYREC_STATE_E                  state;
    uint32_t                              resource_status;
    bool                                  worker_exit_req;
    bool                                  destroying;
    enum TINYREC_WORKER_CMD_E             worker_cmd;
    int                                   worker_result;
    int                                   first_error;
    uint32_t                              frame_size;
    struct TINYREC_RINGBUF_T              pcm_rb;
    uint8_t                              *pcm_frame_buf;
    uint8_t                              *pcm_encode_buf;  // encode buffer for one frame
    uint32_t                              pcm_encode_size; // size of encoded data
    uint32_t                              out_buf_idx;     // even: ping, odd: pong
    struct TINYREC_OUT_BUF_T              out_buf[2];      // 0: ping, 1: pong
    const struct TINYREC_DEVICE_OPS_T    *device_ops;
    void                                 *device_ctx;
    const struct TINYREC_ENCODE_OPS_T    *encode_ops;
    void                                 *encode_ctx;
    const struct TINYREC_FILE_OPS_T      *file_ops;
    void                                 *file_ctx;
    struct tinyrec_list                   node;
    osMutexId_t                           lock;
    osSemaphoreId_t                       worker_sync;
    osThreadId_t                          thread_id;
};

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_TYPES_H__ */