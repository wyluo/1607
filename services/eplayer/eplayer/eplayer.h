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

#ifndef __EPLAYER_H__
#define __EPLAYER_H__

#include "eplatform.h"
#include "evf.h"
#include "ehandle.h"
#include "ehandlemgr.h"
#include "edecode.h"
#include "eplaymode.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EPLAYER_ACTION_QUEUE_SIZE_MAX (32)

struct eplayer;

typedef enum ep_event {
    EPLAYER_EVT_NONE = 0,
    EPLAYER_EVT_STARTED,
    EPLAYER_EVT_STOPPED,
} eplayer_event_t;

typedef struct eplayer_event_param {
    struct eplayer *eplayer;
    union {
        struct {
            ep_handle_t *handle;
        } started;
    } p;
} eplayer_event_param_t;

typedef int (*eplayer_event_callback_t)(eplayer_event_t event, eplayer_event_param_t *param);

typedef unsigned int eplayer_action_t;
#define EPLAYER_ACTION_NONE    (0)
#define EPLAYER_ACTION_START   (1)
#define EPLAYER_ACTION_STOP    (2)
#define EPLAYER_ACTION_PAUSE   (3)
#define EPLAYER_ACTION_NEXT    (4)
typedef enum eplayer_state {
    EPLAYER_ST_IDLE = 0,
    EPLAYER_ST_HANDLE_PREPARING,
    EPLAYER_ST_HANDLE_READY,
    EPLAYER_ST_DECODE_STARTING,
    EPLAYER_ST_DECODE_STARTED,
    EPLAYER_ST_DECODE_PAUSING,
    EPLAYER_ST_DECODE_PAUSED,
    EPLAYER_ST_DECODE_STOPPING,
    EPLAYER_ST_DECODE_STOPPED,
} eplayer_state_t;

typedef struct eplayer_config {
    char decode_task;
} eplayer_config_t;

typedef struct eplayer {
    ep_decode_t ed;
    ep_handle_mgr_t eh;
    eplayer_state_t state;
    eplayer_event_callback_t cb;
    ep_index_fifo_type_t action_queue_buff[EPLAYER_ACTION_QUEUE_SIZE_MAX];
    ep_index_fifo_t action_queue;
    eplayer_config_t config;
    ep_play_mode_t play_mode;
    ep_handle_t *preparing_handle;
    ep_handle_t *curr_handle;
    ep_handle_t *next_handle;
} eplayer_t;

int eplayer_open(eplayer_t *ep, eplayer_event_callback_t cb, eplayer_config_t *config);
ep_handle_t *eplayer_setup_handle(eplayer_t *ep, ep_source_t *source, ep_sink_t *sink, void *priv);
int eplayer_prepare_handle(eplayer_t *ep, ep_handle_t *handle);
int eplayer_start(eplayer_t *ep, ep_handle_t *handle);
int eplayer_stop(eplayer_t *ep);
int eplayer_close(eplayer_t *ep);
const char *eplayer_event_2_str(eplayer_event_t event);
int eplayer_close(eplayer_t *ep);

#ifdef __cplusplus
}
#endif


#endif // __EPLAYER_H__
