/***************************************************************************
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
 ****************************************************************************/
#ifndef __APP_VOICE_ASSIST_ECNS_H__
#define __APP_VOICE_ASSIST_ECNS_H__

#include <stdint.h>
#include "app_mcpp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ECNS (Echo Cancellation & Noise Suppression) cross-core deployment
 *
 * Structure follows app_voice_assist_demo.c:
 *   - VOICE_ASSIST_ECNS_STREAM_ENABLED section: BTH core (client)
 *       registers stream callbacks (mic cfg / result_handler), holds the
 *       shared output buffer, and passes shared info to the DSP via
 *       app_voice_assist_stream_register
 *   - VOICE_ASSIST_ECNS_DSP_ENABLED section: algo core (server, decided by
 *       VOICE_ASSIST_ECNS = M55/HIFI/... in VOICE_ASSIST_USER_LIST)
 *       registers algo callbacks; cap_process runs on the DSP side, output
 *       is written directly into the shared buffer, and BTH is notified
 *       via anc_assist_dsp_send_result_to_apply
 *
 * Data path:
 *   BTH: mic capture -> SIMO FIFO --RPC/FIFO--> DSP cap_process
 *   DSP: ff/talk -> ECNS algo (mcpp callback table) -> shared output_buf --RPC notify--> BTH
 *   BTH: other algos read output via voice_assist_get_algo_output_buf()
 *
 * The algo itself (algo_process_stream_t) is registered by the algo owner
 * on the DSP side via app_voice_assist_ecns_algo_register(), which must be
 * called before open
 */

// Max output frame length (16k single frame 120 * VOICE_ASSIST_ALGO_FRAME_CNT, with margin)
#define VOICE_ASSIST_ALGO_OUTPUT_MAX_FRAME     (256)

// DSP -> BTH RPC notification (data itself goes through the shared buffer,
// RPC only carries meta info)
typedef struct {
    uint32_t frame_len;         // Valid output sample count (written by DSP)
    uint32_t seq;               // Frame sequence number, incremented per frame (written by DSP)
} voice_assist_ecns_notify_t;

// BTH -> DSP shared struct (delivered via stream register user_ptr)
typedef struct {
    float *output_buf;          // Dev address of voice_assist_algo_output_buf
} voice_assist_ecns_msg_t;

/*
 * Register the ECNS algo callback table (called on DSP side, before open)
 * Required: open / close / process; optional: set_cfg / ctl
 */
int32_t app_voice_assist_ecns_algo_register(const algo_process_stream_t *algo);
int32_t app_voice_assist_ecns_algo_unregister(void);

/*
 * Get algo output (1 channel, float, 24bit scale, same as framework mic data)
 * Called on BTH side; buffer content is updated on next result_handler
 */
int32_t voice_assist_get_algo_output_buf(float **buf, uint32_t *frame_len);

int32_t app_voice_assist_ecns_stream_init(void);
int32_t app_voice_assist_ecns_dsp_init(void);

// Application lifecycle (called on BTH side)
int32_t app_voice_assist_ecns_open(void);
int32_t app_voice_assist_ecns_close(void);
int32_t app_voice_assist_ecns_reset(void);
int32_t app_voice_assist_ecns_ctrl(uint32_t ctrl, uint8_t *buf, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
