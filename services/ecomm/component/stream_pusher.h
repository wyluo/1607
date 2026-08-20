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

#ifndef __STREAM_PUSHER_H__
#define __STREAM_PUSHER_H__

#include "eindexfifo.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define STREAM_PUSHER_ACTION_QUEUE_SIZE_MAX      (16)
#define STREAM_PUSHER_PACK_SIZE_MAX (STREAM_PACK_SIZE_MAX)

typedef enum stream_pusher_state {
    STREAM_PUSHER_STATE_IDLE = 0,
    STREAM_PUSHER_STATE_WAIT,
    STREAM_PUSHER_STATE_STREAMING,
    STREAM_PUSHER_STATE_PAUSED,
    STREAM_PUSHER_STATE_STOPPED,
} stream_pusher_state_t;

typedef enum stream_pusher_event {
    STREAM_PUSHER_EVT_NONE = 0,
    STREAM_PUSHER_EVT_SEND,
	STREAM_PUSHER_EVT_SEEK,
} stream_pusher_event_t;

typedef unsigned int stream_pusher_action_t;
#define    STREAM_PUSHER_ACTION_NONE     (1)
#define    STREAM_PUSHER_ACTION_START    (2)
#define    STREAM_PUSHER_ACTION_STOP     (3)
#define    STREAM_PUSHER_ACTION_PAUSE    (4)
#define    STREAM_PUSHER_ACTION_FLUSH    (5)
#define    STREAM_PUSHER_ACTION_RESUME   (6)
#define	   STREAM_PUSHER_ACTION_SEEK     (7)

struct stream_pusher;
typedef struct stream_pusher_param {
    union {
        struct {
            int ret;
        } send;
        struct {
        	unsigned int offset;
        } seek;
    } p;
    struct stream_pusher *pusher;
} stream_pusher_event_param_t;

typedef int (*stream_pusher_event_callback_t)(stream_pusher_event_t event, stream_pusher_event_param_t *param);

typedef struct stream_pusher {
    ep_index_fifo_t action_queue;    
    stream_pusher_state_t state;
    stream_pusher_event_callback_t cb;
    ep_index_fifo_type_t action_queue_buff[STREAM_PUSHER_ACTION_QUEUE_SIZE_MAX];
    void *priv;
} stream_pusher_t;

int stream_pusher_open(stream_pusher_t *pusher, stream_pusher_event_callback_t cb);
int stream_pusher_start(stream_pusher_t *pusher);
int stream_pusher_stop(stream_pusher_t *pusher);
int stream_pusher_wait(stream_pusher_t *pusher);
int stream_pusher_kick(stream_pusher_t *pusher);
int stream_pusher_seek(stream_pusher_t *pusher, unsigned int offset);
int stream_pusher_close(stream_pusher_t *pusher);

#if defined(__cplusplus)
}
#endif

#endif /* __STREAM_PUSHER_H__ */