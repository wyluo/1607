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

#ifndef __COMM_MASTER_H__
#define __COMM_MASTER_H__

#include "ecomm.h"
#include "ecomm_pack.h"

#if defined(__cplusplus)
extern "C" {
#endif

// API
struct comm_master;
typedef enum comm_master_event {
    COMM_MASTER_EVENT_NONE = 0,
    COMM_MASTER_EVENT_PLAYER_STARTED,
    COMM_MASTER_EVENT_PLAYER_STOPPED,
    COMM_MASTER_EVENT_START_STREAM,
    COMM_MASTER_EVENT_SEEK_STREAM,
    COMM_MASTER_EVENT_PING_STREAM,
    COMM_MASTER_EVENT_FETCH_STREAM,
    COMM_MASTER_EVENT_FLOW_CONTROL_UPDATE,
} comm_master_event_t;

typedef struct comm_master_param {
	struct comm_master *comm_master;
    union {
        struct {
        } started;
        struct {
        } error;
        struct {
            unsigned int handle;
        } start_stream;
        struct {
            unsigned int handle;
            unsigned int offset;
        } seek_stream;
        struct {
            unsigned int handle;
        } ping_stream;
        struct {
            unsigned int handle;
	        unsigned int offset;
	        unsigned int size;
        } fetch_stream;
    } p;
} comm_master_event_param_t;

typedef int (*comm_master_event_callback_t)(comm_master_event_t event, comm_master_event_param_t *param);

typedef struct comm_master {
    void *priv;
	void *ll_obj;
    comm_master_event_callback_t cb;
} comm_master_t;

// API
int comm_master_open(comm_master_t *comm_master, comm_master_event_callback_t cb);
int comm_master_can_send_stream(comm_master_t *comm_master);
ecomm_pack_t *comm_master_alloc_stream_pack(comm_master_t *comm_master);
int comm_master_send_stream_pack(comm_master_t *comm_master, ecomm_pack_t *pack);

// command wrapper
int comm_master_send_start_play(comm_master_t *comm_master, unsigned int handle, const char *filename, long filesize);
int comm_master_send_stop_play(comm_master_t *comm_master);
int comm_master_send_test_cmd(comm_master_t *comm_master);
int comm_master_close(comm_master_t *comm_master);
const char *comm_master_event_2_str(comm_master_event_t event);

#if defined(__cplusplus)
}
#endif

#endif /* __COMM_MASTER_H__ */
