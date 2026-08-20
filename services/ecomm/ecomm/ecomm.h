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

#ifndef __ECOMM_H__
#define __ECOMM_H__

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "ecomm_pack.h"
#include "ecomm_transport.h"
#include "eplatform_list.h"
#include "ecomm_utils.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct ecomm;
struct ecomm_channel;

typedef enum {
	ECOMM_CHANNEL_STATE_NONE = 0,
	ECOMM_CHANNEL_STATE_IDLE,
	ECOMM_CHANNEL_STATE_INUSE,
} ecomm_channel_state_t;

typedef enum {
    ECOMM_CHANNEL_EVENT_NONE = 0,
    ECOMM_CHANNEL_EVENT_SEND_DONE,
    ECOMM_CHANNEL_EVENT_RECV_INDICATE,
    ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE,
} ecomm_channel_event_t;

typedef struct {
    struct ecomm *ecomm;
	void *channel_data;
    union {
        struct {
            ecomm_pack_t *pack;
        } recv_indicate;
        struct {
            ecomm_pack_t *pack;
        } send_done;
    } p;
} ecomm_channel_event_param_t;

typedef void (*ecomm_channel_callback_t)(ecomm_channel_event_t event, ecomm_channel_event_param_t *param);

typedef struct ecomm_channel {
	ecomm_channel_state_t state;
    ecomm_channel_callback_t cb;
    void *channel_data;
} ecomm_channel_t;

typedef enum {
    ECOMM_EVENT_NONE = 0,
} ecomm_event_t;

typedef struct {
    struct ecomm *ecomm;
    union {
    } p;
} ecomm_event_param_t;

typedef void (*ecomm_callback_t)(ecomm_event_t event, ecomm_event_param_t *param);

typedef struct ecomm {
    void *priv;
    ecomm_callback_t cb;
    unsigned char send_seq_counter;
    unsigned char recv_seq_counter;
    ecomm_transport_t transport;
    eplatform_list_node_t send_list;
    eplatform_list_node_t recv_list;
    eplatform_list_node_t sent_list;

    // channels
    ecomm_channel_t channels[ECOMM_CFG_CHANNEL_QTY];

    // flow control & response
    unsigned char fc[ECOMM_CFG_CHANNEL_QTY];
    unsigned char recv_pack_free_counter[ECOMM_CFG_CHANNEL_QTY];
    unsigned char recv_fc_update_threshold[ECOMM_CFG_CHANNEL_QTY];
    unsigned char fc_doing;
    unsigned char fc_seq_num;
    unsigned char fc_pack_buff[ECOMM_CFG_INTERNAL_SEND_PACK_SIZE];
    ecomm_pack_t fc_pack;
    unsigned char fc_response_seq_num;
    unsigned char fc_response_doing;
    unsigned char fc_response_pack_buff[ECOMM_CFG_INTERNAL_SEND_PACK_SIZE];
    ecomm_pack_t fc_response_pack;

    unsigned char last_recv_fc_seq_num;

    // pack management
    eplatform_list_node_t ecomm_pack_send_free_list[ECOMM_CFG_CHANNEL_QTY];
    eplatform_list_node_t ecomm_pack_recv_free_list[ECOMM_CFG_CHANNEL_QTY];
    int ecomm_pack_send_free_count[ECOMM_CFG_CHANNEL_QTY];
    int ecomm_pack_recv_free_count[ECOMM_CFG_CHANNEL_QTY];

    // internal pack
    unsigned char internal_recv_pack_buff[ECOMM_CFG_INTERNAL_RECV_PACK_NUM*(ECOMM_CFG_INTERNAL_RECV_PACK_SIZE+ECOMM_CFG_RECV_BUFF_RESV_SIZE)];
    ecomm_pack_t internal_recv_packs[ECOMM_CFG_INTERNAL_RECV_PACK_NUM];
} ecomm_t;

// up layer API
int ecomm_close(ecomm_t *ecomm);
void ecomm_process(ecomm_t *ecomm);
int ecomm_send(ecomm_t *ecomm, ecomm_pack_t *pack);
int ecomm_open(ecomm_t *ecomm, ecomm_callback_t cb);
int ecomm_can_send(ecomm_t *ecomm, ecomm_channel_num_t channel);
const char *ecomm_event_2_str(ecomm_event_t event);
ecomm_t *ecomm_get_instance(const char *name);
int ecomm_unregister_instance(ecomm_t *ecomm);
int ecomm_register_instance(const char *name, ecomm_t *ecomm);

// channel layer API
int ecomm_init_channels(ecomm_t *ecomm);
int ecomm_register_channel(ecomm_t *ecomm, ecomm_channel_num_t channel, ecomm_channel_callback_t cb, void *channel_data);
int ecomm_unregister_channel(ecomm_t *ecomm, ecomm_channel_num_t channel);
ecomm_channel_t *ecomm_get_channel(ecomm_t *ecomm, ecomm_channel_num_t channel);
const char *ecomm_channel_event_2_str(ecomm_channel_event_t event);

// transport layer use API
int ecomm_recv_indicate(ecomm_t *ecomm, ecomm_pack_t *pack);
int ecomm_recv_indicate_irq(ecomm_t *ecomm, ecomm_pack_t *pack);
int ecomm_send_done(ecomm_t *ecomm, ecomm_pack_t *pack);
int ecomm_send_done_irq(ecomm_t *ecomm, ecomm_pack_t *pack);

// packet layer API
void ecomm_update_pack_count(ecomm_t *ecomm, ecomm_channel_num_t channel, int num);

// implement to implement API
int ecomm_impl_init(ecomm_t *ecomm);
int ecomm_impl_lock_stack(void);
int ecomm_impl_unlock_stack(void);
int ecomm_impl_process_sleep(void);
int ecomm_impl_process_wakeup(void);
int ecomm_impl_start_send_internal_pack_timer(void (*timeout_callback)(void *arg), unsigned int timeout_ms, void *arg);
int ecomm_impl_stop_send_internal_pack_timer(void);

// pack API
int ecomm_init_pack(ecomm_t *ecomm);
int ecomm_prepare_pack(ecomm_t *ecomm, ecomm_pack_t *pack, char send);
int ecomm_setup_pack(ecomm_t *ecomm, ecomm_channel_num_t channel, char send, ecomm_pack_t *packs, \
    unsigned char *pack_buff, unsigned int pack_buff_len, unsigned int count);
ecomm_pack_t *ecomm_alloc_pack(ecomm_t *ecomm, ecomm_channel_num_t ch, char send);
ecomm_pack_t *ecomm_alloc_pack_irq(ecomm_t *ecomm, ecomm_channel_num_t ch, char send);
int ecomm_pack_get_free_count(ecomm_t *ecomm, ecomm_channel_num_t ch, char send);
int ecomm_free_pack(ecomm_t *ecomm, ecomm_pack_t *pack, char send);

// internal pack API
int ecomm_init_internal_pack(ecomm_t *ecomm);

#if defined(__cplusplus)
}
#endif

#endif /* __ECOMM_H_ */
