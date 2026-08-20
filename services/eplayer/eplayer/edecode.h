/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifndef __EDECODE_H__
#define __EDECODE_H__

#include "edecoder.h"
#include "esource.h"
#include "esink.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EDECODE_ACTION_QUEUE_SIZE_MAX (16)

typedef enum ep_decode_event {
    EP_DECODE_EVT_NONE = 0,
    EP_DECODE_EVT_STARTED,
    EP_DECODE_EVT_PAUSED,
    EP_DECODE_EVT_STOPPED,
    EP_DECODE_EVT_WAIT,
} ep_decode_event_t;

struct ep_decode;
typedef struct ep_decode_event_param {
    union {
        struct {
        } started;
        struct {
        } stoped;
    } p;
    struct ep_decode *decode;
} ep_decode_event_param_t;

typedef int (*ep_decode_event_callback_t)(ep_decode_event_t event, ep_decode_event_param_t *param);

typedef enum ep_decode_state {
    EP_DECODE_ST_IDLE = 0,
    EP_DECODE_ST_STARTED,
    EP_DECODE_ST_PAUSED,
    EP_DECODE_ST_STOPPED,
} ep_decode_state_t;

typedef enum ep_decode_action {
    EP_DECODE_ACTION_NONE = 0,
    EP_DECODE_ACTION_START,
    EP_DECODE_ACTION_STOP,
    EP_DECODE_ACTION_PAUSE,
    EP_DECODE_ACTION_NEXT,
} ep_decode_action_t;

typedef struct ep_decode {
    ep_decode_event_callback_t cb;
    ep_decoder_t *decoder;
    ep_decode_state_t state;
    ep_index_fifo_type_t action_queue_buff[EDECODE_ACTION_QUEUE_SIZE_MAX];
    ep_index_fifo_t action_queue;
    void *priv;
} ep_decode_t;

int ep_decode_open(ep_decode_t *ed, ep_decode_event_callback_t cb);
int ep_decode_start(ep_decode_t *ed);
int ep_decode_pause(ep_decode_t *ed);
int ep_decode_stop(ep_decode_t *ed);
int ep_decode_process(ep_decode_t *ed);
const char *ep_decode_evt_2_str(ep_decode_event_t evt);

#ifdef __cplusplus
}
#endif


#endif // __EDECODE_H__
