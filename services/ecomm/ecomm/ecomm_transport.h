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
#ifndef __ECOMM_TRANSPORT_H__
#define __ECOMM_TRANSPORT_H__

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "ecomm_pack.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct ecomm_transport;

typedef enum {
    ECOMM_TRANSPORT_EVENT_NONE = 0,
    ECOMM_TRANSPORT_EVENT_SEND_DONE,
    ECOMM_TRANSPORT_EVENT_RECV_INDICATE,
    ECOMM_TRANSPORT_EVENT_RECV_ALLOC_PACK,
} ecomm_transport_event_t;

typedef struct {
    struct ecomm_transport *transport;
    union {
        struct {
            ecomm_pack_t *pack;
        } send_done;
        struct {
            ecomm_pack_t *pack;
        } recv_indicate;
        struct {
            ecomm_channel_num_t channel_num;
            ecomm_pack_t *ret_pack;
        } recv_alloc_pack;
    } p;
} ecomm_transport_event_param_t;

typedef void (*ecomm_transport_callback_t)(ecomm_transport_event_t event, ecomm_transport_event_param_t *param);

typedef struct ecomm_transport
{
    void *priv;
    ecomm_transport_callback_t cb;
} ecomm_transport_t;

// API
int ecomm_transport_open(ecomm_transport_t *transport, ecomm_transport_callback_t cb);
int ecomm_transport_send(ecomm_transport_t *transport, ecomm_pack_t *pack);
int ecomm_transport_can_send(ecomm_transport_t *transport);
int ecomm_transport_close(ecomm_transport_t *transport);
void ecomm_transport_lock(ecomm_transport_t *transport);
void ecomm_transport_unlock(ecomm_transport_t *transport);

#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_TRANSPORT_H__ */
