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

#ifndef __COMM_SLAVE_H__
#define __COMM_SLAVE_H__

#include "comm_pack.h"
#include "ecomm.h"
#include "ecomm_pack.h"

#if defined(__cplusplus)
extern "C" {
#endif

// API
struct comm_slave;
typedef enum comm_slave_event {
    COMM_SLAVE_EVENT_NONE = 0,
    COMM_SLAVE_EVENT_START_PLAY,
	COMM_SLAVE_EVENT_STOP_PLAY,
	COMM_SLAVE_EVENT_STREAM_DATA,
} comm_slave_event_t;

typedef struct comm_slave_param {
	struct comm_slave *comm_slave;
	union {
		struct {
    		unsigned int handle;
    		char extname[16];
    		long filesize;
		} start_play;
		struct {
		} stop_play;
		struct {
			ecomm_pack_t *pack;
		} stream_data;
	} p;
} comm_slave_event_param_t;

typedef int (*comm_slave_event_callback_t)(comm_slave_event_t event, comm_slave_event_param_t *param);

typedef struct comm_slave {
	void *priv;
	void *ll_obj;
    comm_slave_event_callback_t cb;
} comm_slave_t;

int comm_slave_open(comm_slave_t *comm_slave, comm_slave_event_callback_t cb);
int comm_slave_close(comm_slave_t *comm_slave);
int comm_slave_start_stream(comm_slave_t *comm_slave, unsigned int handle);
int comm_slave_seek_stream(comm_slave_t *comm_slave, unsigned int handle, unsigned int offset);
int comm_slave_ping_stream(comm_slave_t *comm_slave);
const char *comm_slave_event_2_str(comm_slave_event_t event);
int comm_slave_free_stream_pack(comm_slave_t *comm_slave, ecomm_pack_t *pack);

#if defined(__cplusplus)
}
#endif

#endif /* __COMM_SLAVE_H__ */
