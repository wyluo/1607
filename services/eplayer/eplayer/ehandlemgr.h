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

#ifndef __EHANDLEMGR_H__
#define __EHANDLEMGR_H__

#include "ehandle.h"
#include "emediainfo.h"
#include "eplaymode.h"
#include "eindexfifo.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EP_HANDLE_NUM_MAX (10)

typedef enum ep_handlemgr_event {
    EP_HANDLE_MGR_EVT_NONE = 0,
    EP_HANDLE_MGR_EVT_HANDLE_STATUS,
} ep_handle_mgr_event_t;

struct ep_handle_mgr;
typedef struct ep_handle_mgr_event_param {
    union {
        struct {
            char status;
            ep_handle_t *handle;
        } handle_status;
    } p;
    struct ep_handle_mgr *handle_mgr;
} ep_handle_mgr_event_param_t;

typedef int (*ep_handle_mgr_event_callback_t)(ep_handle_mgr_event_t event, ep_handle_mgr_event_param_t *param);

typedef struct ep_handle_mgr {
    ep_handle_t handle_pool[EP_HANDLE_NUM_MAX];
    unsigned int handle_list_buff[EP_HANDLE_NUM_MAX];
    ep_index_fifo_t handle_list;
    ep_handle_mgr_event_callback_t cb;
    ep_handle_t *curr_handle;
    ep_handle_t *next_handle;
    void *priv;
} ep_handle_mgr_t;

ep_handle_t *ep_handle_alloc(ep_handle_mgr_t *handle_mgr);
void ep_handle_free(ep_handle_t *handle);

int ep_handle_mgr_lock(ep_handle_mgr_t *handle_mgr);
int ep_handle_mgr_unlock(ep_handle_mgr_t *handle_mgr);

int ep_handle_mgr_open(ep_handle_mgr_t *handle_mgr, ep_handle_mgr_event_callback_t cb);
int ep_handle_mgr_touch(ep_handle_mgr_t *handle_mgr, ep_handle_t *handle);

#ifdef __cplusplus
}
#endif


#endif // __EHANDLEMGR_H__
