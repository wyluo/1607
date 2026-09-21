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
#ifndef __MCPP_SRV_PCM_H__
#define __MCPP_SRV_PCM_H__

#include "plat_types.h"
#include "mcpp_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Shared PCM processing helpers used by both mcpp_server.c (RTOS thread pool
 * and CP_SUBSYS baremetal paths) and mcpp_server_cp.c (cp_accel path).
 *
 * Callers must provide their own g_mcpp_srv_cfg[], g_server_register_number,
 * mcpp_srv_lock/unlock, use_name_find_srv_cfg and use_algo_name_get_algo_process_cfg
 * since those differ between the two server implementations (array capacity,
 * core identity test, locking policy). */

typedef struct {
    uint32_t *(*get_register_number_ptr)(void);
    _MCPP_SRV_CFG_T *(*use_name_find_srv_cfg)(const char *name);
    const algo_process_stream_t *(*use_algo_name_get_algo_process_cfg)(const char *algo_name);
    const char *(*get_quick_cmd_head)(void);
#ifdef MCPP_SERVER_THREAD_DEBUG
    int32_t *(*get_process_time_pre_ptr)(void);
#endif
} MCPP_SRV_PCM_CTX_T;

void mcpp_srv_pcm_heap_init(const MCPP_SRV_PCM_CTX_T *ctx, const char *name);
void mcpp_srv_pcm_heap_deinit(const MCPP_SRV_PCM_CTX_T *ctx);

/* PCM lifecycle: allocate per-stream buffers, FIFOs and delay lines, then open
 * the algorithm. Locks and sysfreq requests are applied only under RTOS. */
void mcpp_srv_pcm_process_init(const MCPP_SRV_PCM_CTX_T *ctx,
                               const char *name,
                               APP_MCPP_STREAM_INDEX_T stream_index,
                               APP_MCPP_SERVER_CORE_INDEX_T server_index);

/* PCM lifecycle: close the algorithm and release all per-stream resources
 * allocated by mcpp_srv_pcm_process_init(). */
void mcpp_srv_pcm_process_deinit(const MCPP_SRV_PCM_CTX_T *ctx,
                                 const char *name,
                                 APP_MCPP_STREAM_INDEX_T stream_index,
                                 APP_MCPP_SERVER_CORE_INDEX_T server_index);

/* Check whether the input FIFO has enough data (and output FIFO has enough
 * free space when applicable) to run one processing frame. */
bool mcpp_srv_pcm_fifo_is_ready(_MCPP_STRUCT_CONFIG_T *struct_cfg,
                                uint32_t stream_index,
                                uint32_t server_index);

/* Deinterleave/interleave PCM samples between planar and interleaved layouts. */
void mcpp_srv_interlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in,
                             uint8_t *out, uint32_t ch_num, bool mode);
void mcpp_srv_deinterlaved_pcm(APP_MCPP_STREAM_PCM_INFO_T *pcm_info, uint8_t *in,
                               uint8_t *out, uint32_t ch_num, bool mode);

/* Apply per-channel delay using the delay context buffers. */
void mcpp_srv_add_pcm_delay(APP_MCPP_STREAM_PCM_INFO_T *pcm_info,
                            mcpp_delay_ctx_t *delay_ctx, uint8_t *in);

/* Run one PCM processing frame: pull from in-fifo, optionally interleave/delay,
 * call algorithm process/detection, then push to out-fifo or notify. */
void mcpp_srv_process_pcm(const MCPP_SRV_PCM_CTX_T *ctx,
                          _MCPP_SRV_CFG_T *srv_cfg,
                          uint32_t stream_index,
                          uint32_t server_index);

/* Detection result delivery, called from mcpp_srv_process_pcm.
 *
 * Dispatches at runtime based on the stream's server_core:
 *  - APP_MCPP_CORE_CP: running on the cp_accel coprocessor. The result is
 *    stored in a shared buffer and MCU is notified via cp_accel_send_event.
 *  - Otherwise: running on MCU. The result is forwarded to the client via
 *    local callback (same core) or RPC (cross core).
 *
 * This replaces the former WEAK/strong override pattern, which was broken
 * under the cp_accel shared-text/shared-RAM model where both the default
 * and the override would reside in the same binary. */
void mcpp_srv_pcm_send_detection_result(const MCPP_SRV_PCM_CTX_T *ctx,
                                        MCPP_SERVER_MAILBOX_MSG_T *msg);

/* Forward a detection result to the client from MCU context. Called by the
 * cp_accel MCU-side event handler after it picks up a result that CP stored
 * in the shared buffer. This function always takes the MCU path (local
 * callback or RPC) regardless of server_core, avoiding recursion. */
void mcpp_srv_pcm_forward_detection_result(const MCPP_SRV_PCM_CTX_T *ctx,
                                           MCPP_SERVER_MAILBOX_MSG_T *msg);
void mcpp_srv_pcm_forward_ctl_to_client(const MCPP_SRV_PCM_CTX_T *ctx,
                                        MCPP_SERVER_MAILBOX_MSG_T *msg);

#ifdef __cplusplus
}
#endif
#endif
