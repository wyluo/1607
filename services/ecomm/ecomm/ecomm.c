/**************************************[*************************************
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "eplatform_crc32.h"
#include "ecomm_utils.h"
#include "eplatform_list.h"
#include "eplatform_log.h"
#include "ecomm_pack.h"
#include "ecomm_internal_pack.h"

#include "ecomm.h"
#include "ecomm_transport.h"

#define ECOMM_INSTANCE_NUM                  (8)
#define ECOMM_FLOW_CONTROL_PACK_TIMEOUT_MS  (500)

#define CASE_ENUM(e) case e: return "["#e"]"; break;

typedef struct {
    const char *name;
    ecomm_t *ecomm;
} ecomm_instance_t;

static ecomm_instance_t instances[ECOMM_INSTANCE_NUM];

const char *ecomm_event_2_str(ecomm_event_t event)
{
    switch (event) {
        CASE_ENUM(ECOMM_EVENT_NONE);
    }

    return "[]";
}

static void _ecomm_send_flow_control_update_pack(ecomm_t *ecomm)
{
    int i = 0;

    ecomm_pack_t *pack = &ecomm->fc_pack;
    unsigned char *buff = pack->data;
    struct ecomm_internal_fc_update *fc = NULL;

    if (!ecomm->fc_doing) {
        ecomm->fc_doing = 1;
        buff[0] = ECOMM_INTERNAL_CODE_FC_UPDATE;
        fc = (struct ecomm_internal_fc_update *)(buff + 1);
        fc->seq_num = ecomm->fc_seq_num;
        for (i = 0; i < ECOMM_CFG_CHANNEL_QTY; ++i) {
            fc->inc_num[i] = ecomm->recv_pack_free_counter[i];
            ecomm->recv_pack_free_counter[i] = 0;
        }
        pack->data_len = 1 + sizeof(struct ecomm_internal_fc_update);
        ecomm->fc_seq_num++;
        if (ecomm->fc_seq_num == 0)
            ecomm->fc_seq_num = 1;

        eplatform_logd("ecomm:send fc update,seq=0x%x,pack=%p!", fc->seq_num, pack);

        ecomm_send(ecomm, pack);
    }
}

static void _ecomm_send_flow_control_update_response_pack(ecomm_t *ecomm, unsigned short seq_num)
{
    ecomm_pack_t *pack = &ecomm->fc_response_pack;
    unsigned char *buff = pack->data;
    struct ecomm_internal_response *response = NULL;

    eplatform_logd("ecomm:send fc response,seq=0x%x, doing=%d!", ecomm->fc_response_seq_num, ecomm->fc_response_doing);

    if (!ecomm->fc_response_doing) {
        ecomm->fc_response_doing = 1;
        buff[0] = ECOMM_INTERNAL_CODE_RESPONSE;
        response = (struct ecomm_internal_response *)(buff + 1);
        response->seq_num = ecomm->fc_response_seq_num;
        response->response_seq_num = seq_num;
        response->status = 0;
        pack->data_len = 1 + sizeof(struct ecomm_internal_fc_update);

        ecomm->fc_response_seq_num++;
        if (ecomm->fc_response_seq_num == 0)
            ecomm->fc_response_seq_num = 1;

        ecomm_send(ecomm, pack);
    }
}

static void _ecomm_process_flow_control_update_pack(ecomm_t *ecomm, unsigned char *data, int data_len, unsigned short seq_num)
{
    int i = 0;
    ecomm_channel_t *channel = NULL;
    ecomm_channel_event_param_t param;
    struct ecomm_internal_fc_update *fc = (struct ecomm_internal_fc_update *)data;

    eplatform_logd("ecomm:recv fc update,last_seq=0x%x,seq=0x%x!", ecomm->last_recv_fc_seq_num, fc->seq_num);

    ecomm->last_recv_fc_seq_num = fc->seq_num;

    for (i = 1; i < ECOMM_CFG_CHANNEL_QTY; ++i) {
        ecomm->fc[i] += fc->inc_num[i];
        eplatform_logd("ecomm:fc update,ch=%d,inc=%d,total=%d", i, fc->inc_num[i], ecomm->fc[i]);

        // channel flow control update event
        if (fc->inc_num[i] > 0) {
            channel = ecomm_get_channel(ecomm, i);
            if (channel != NULL) {
                param.ecomm = (struct ecomm *)ecomm;
                param.channel_data = channel->channel_data;
                channel->cb(ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE, &param);
            }
            else {
                eplatform_logw("ecomm_proc_fc_update:warning,no channel num=%d to handle sent pack!", i);
            }
        }
    }

    _ecomm_send_flow_control_update_response_pack(ecomm, fc->seq_num);
}

static void _ecomm_process_flow_control_update_response_pack(ecomm_t *ecomm, unsigned char *data, int data_len)
{
    struct ecomm_internal_response *response = (struct ecomm_internal_response *)data;
    eplatform_logv("ecomm_proc_fc_response:pack_seq_num=0x%x,resp_seq_num=0x%x!",
        response->seq_num, response->response_seq_num);

    ecomm_impl_stop_send_internal_pack_timer();
    ecomm->fc_doing = 0;
    // trigger next time update, counter may changed during the response
    ecomm_update_pack_count(ecomm, 1, 0);
}

static void _ecomm_send_flow_control_pack_timeout_callback(void *arg)
{
    ecomm_t *ecomm = (ecomm_t *)arg;
    ecomm_impl_lock_stack();
    eplatform_logd("ecomm_fc_timeout:warning,doing=%d", ecomm->fc_doing);
    if (ecomm->fc_doing) {
        ecomm_send(ecomm, &ecomm->fc_pack);
    }
    ecomm_impl_unlock_stack();
}

void ecomm_update_pack_count(ecomm_t *ecomm, ecomm_channel_num_t channel, int num)
{
    ecomm->recv_pack_free_counter[channel] += num;

    if (channel != ECOMM_INTERNAL_CHANNEL) {
        // 0 -> 1 or free_counter >= update threshold
        //if ( (ecomm->recv_pack_free_counter[channel] == 1)
        //    || (ecomm->recv_pack_free_counter[channel] >= ecomm->recv_fc_update_threshold[channel]) )
        if ( ecomm->recv_pack_free_counter[channel] >= ecomm->recv_fc_update_threshold[channel] ) {
            _ecomm_send_flow_control_update_pack(ecomm);
        }
    }
}


static void _ecomm_process_internal_pack(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    unsigned char *buff = pack->data;
    switch (buff[0]) {
    case ECOMM_INTERNAL_CODE_RESPONSE:
         _ecomm_process_flow_control_update_response_pack(ecomm, buff+1, pack->data_len-1);
        break;
    case ECOMM_INTERNAL_CODE_FC_UPDATE:
        _ecomm_process_flow_control_update_pack(ecomm, buff+1, pack->data_len-1, pack->seq_num);
        break;
    default:
        break;
    }

    ecomm_free_pack(ecomm, pack, ECOMM_PACK_RECV);
}

int ecomm_parse_pack(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    unsigned char channel_num = 0;
    unsigned char *buff = pack->pack;
    unsigned short data_len = 0, seq_num = 0;
    unsigned int crc = 0, pack_crc = 0, pack_len = 0;

    (void)data_len;
    (void)seq_num;

    pack_len = pack->pack_len;

    seq_num  = (buff[0]);
    channel_num  = (buff[1]);
    data_len = (buff[2]<<8)|(buff[3]<<0);
    pack_crc = (buff[pack_len-4]<<24)|(buff[pack_len-3]<<16)|(buff[pack_len-2]<<8)|(buff[pack_len-1]<<0);
    crc = eplatform_crc32(0, buff, pack_len-4);

    pack->seq_num  = seq_num;
    pack->data_len = data_len;
    pack->channel_num  = channel_num;

    return ((pack_crc==crc) && (crc != 0) && (crc != 0xffffffff));
}

static int ecomm_build_pack(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    unsigned int pack_len = 0,crc = 0;
    unsigned char *buff = pack->pack;

    pack_len = (((4 + 4 + pack->data_len) + 3)/4) * 4; // 4 + is for crc, 4 + is 16bit data_len + 16bit seq number, + 3 is for 4 bytes padding

    if (pack->type == ECOMM_PACK_RECV) {
        eplatform_assert((pack_len+ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE)<=pack->buff_len,
                        "ecomm_pack_build:error,recv,pack_len=%d,transport_resv_len=%d is too long,buff_len=%d",
                        pack_len, ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE, pack->buff_len);
    }
    else {
        eplatform_assert((pack_len+ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE)<=pack->buff_len,
                        "ecomm_pack_build:error,send,pack_len=%d,transport_resv_len=%d is too long,buff_len=%d",
                        pack_len, ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE, pack->buff_len);
    }

    pack->pack_len = pack_len;
    pack->seq_num  = ecomm->send_seq_counter;

    // clear the padding data
    memset(pack->data + pack->data_len, 0, pack->pack_len-pack->data_len);

    // fill data_len
    buff[0] = (ecomm->send_seq_counter)&0xFF;
    buff[1] = (pack->channel_num)&0xFF;
    buff[2] = (pack->data_len>>8)&0xFF;
    buff[3] = (pack->data_len>>0)&0xFF;

    // calculate CRC
    crc = eplatform_crc32(0, pack->pack, pack_len-4);

    buff[pack_len-4] = (crc>>24)&0xFF;
    buff[pack_len-3] = (crc>>16)&0xFF;
    buff[pack_len-2] = (crc>>8)&0xFF;
    buff[pack_len-1] = (crc>>0)&0xFF;

    ecomm->send_seq_counter++;

    if (ecomm->send_seq_counter == 0)
        ecomm->send_seq_counter = 1;

    return 0;
}

static void _ecomm_process_sent(ecomm_t *ecomm)
{
    ecomm_pack_t *pack = NULL;
    ecomm_channel_t *channel = NULL;
    ecomm_channel_event_param_t param;
    eplatform_list_node_t *node = NULL;
    eplatform_list_node_t *list = NULL;

    ecomm_transport_lock(&ecomm->transport);
    list = &ecomm->sent_list;
    node = eplatform_list_get_head(list);
    if (node != NULL) {
        eplatform_logv("node=0x%p,node->prev=0x%p,node->next=0x%p,list=0x%p", node, node->prev, node->next, list);
        eplatform_list_delete(node);
        pack = eplatform_list_structure(node, ecomm_pack_t, node);
    }
    ecomm_transport_unlock(&ecomm->transport);

    if (pack != NULL) {

        if (pack == &ecomm->fc_pack) {
            ecomm_impl_start_send_internal_pack_timer(_ecomm_send_flow_control_pack_timeout_callback, ECOMM_FLOW_CONTROL_PACK_TIMEOUT_MS, ecomm);
        }
        else if (pack == &ecomm->fc_response_pack) {
            ecomm->fc_response_doing = 0;
        }
        else {
            channel = ecomm_get_channel(ecomm, pack->channel_num);
            if (channel != NULL) {
                param.ecomm = (struct ecomm *)ecomm;
                param.p.send_done.pack = pack;
                param.channel_data = channel->channel_data;
                channel->cb(ECOMM_CHANNEL_EVENT_SEND_DONE, &param);
            }
            else {
                eplatform_logw("ecomm_proc_sent:warning,no channel num=%d to handle sent pack!", pack->channel_num);
            }
        }
    }
}

static void _ecomm_process_recv(ecomm_t *ecomm)
{
    int do_free = 0;
    ecomm_pack_t *pack = NULL;
    ecomm_channel_t *channel = NULL;
    ecomm_channel_event_param_t param;
    eplatform_list_node_t *node = NULL;
    eplatform_list_node_t *list = NULL;

    ecomm_transport_lock(&ecomm->transport);
    list = &ecomm->recv_list;
    node = eplatform_list_get_head(list);
    if (node != NULL) {
        eplatform_list_delete(node);
        pack = eplatform_list_structure(node, ecomm_pack_t, node);
    }
    ecomm_transport_unlock(&ecomm->transport);

    if (pack != NULL) {

        if (ecomm_parse_pack(ecomm, pack)) {
            if (ecomm->recv_seq_counter != pack->seq_num) {
                if (pack->channel_num == ECOMM_INTERNAL_CHANNEL) {
                    _ecomm_process_internal_pack(ecomm, pack);
                }
                else {
                    channel = ecomm_get_channel(ecomm, pack->channel_num);
                    if (channel != NULL) {
                        param.ecomm = (struct ecomm *)ecomm;
                        param.channel_data = channel->channel_data;
                        param.p.recv_indicate.pack = pack;
                        channel->cb(ECOMM_CHANNEL_EVENT_RECV_INDICATE, &param);
                    }
                }
                ecomm->recv_seq_counter = pack->seq_num;
            }
            else {
                do_free = 1;
                eplatform_logw("ecomm_proc_recv:warning,seq num is repeated, last seq=0x%x, now seq=0x%x!", ecomm->recv_seq_counter, pack->seq_num);
            }
        }
        else {
            do_free = 1;
            eplatform_logw("ecomm_proc_recv:warning,crc not miatch or crc is 0!");
        }
    }

    if (do_free) {
        ecomm_free_pack(ecomm, pack, ECOMM_PACK_RECV);
    }
}

static void _ecomm_process_send(ecomm_t *ecomm)
{
    ecomm_pack_t *pack = NULL;
    eplatform_list_node_t *node = NULL;
    eplatform_list_node_t *list = &ecomm->send_list;

    if (!ecomm_transport_can_send(&ecomm->transport)) {
        return;
    }

    eplatform_list_iterate(node, list)
    {
        pack = NULL;
        if (node == NULL)
            break;
        pack = eplatform_list_structure(node, ecomm_pack_t, node);

        if (ecomm_can_send(ecomm, pack->channel_num)) {
            break;
        }
        else {
            eplatform_logd("fc ch=%d,seq_num=0x%x", pack->channel_num, pack->seq_num);
            pack = NULL;
        }
    }

    if (pack != NULL) {
        if (pack->channel_num != ECOMM_INTERNAL_CHANNEL) {
            ecomm->fc[pack->channel_num]--;
        }
        eplatform_list_delete(node);
        ecomm_transport_send(&ecomm->transport, pack);
    }
}

int ecomm_recv_indicate(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    ecomm_impl_lock_stack();
    eplatform_list_add_tail(&ecomm->recv_list, &pack->node);
    ecomm_impl_unlock_stack();

    ecomm_impl_process_wakeup();
    return 0;
}

int ecomm_recv_indicate_irq(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    eplatform_list_add_tail(&ecomm->recv_list, &pack->node);

    ecomm_impl_process_wakeup();
    return 0;
}

int ecomm_send_done(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    ecomm_impl_lock_stack();
    eplatform_list_add_tail(&ecomm->sent_list, &pack->node);
    ecomm_impl_unlock_stack();

    ecomm_impl_process_wakeup();
    return 0;
}

int ecomm_send_done_irq(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    eplatform_list_add_tail(&ecomm->sent_list, &pack->node);

    ecomm_impl_process_wakeup();
    return 0;
}

// !!! This maybe in IRQ context, so no blocking interface can be called!!!
static void _ecomm_transport_callback(ecomm_transport_event_t event, ecomm_transport_event_param_t *param)
{
    int in_irq = 0;
    ecomm_t *ecomm = NULL;
    ecomm_pack_t *pack = NULL;
    ecomm_transport_t *transport = param->transport;

    ecomm = transport->priv;
    (void)ecomm;

#if defined(ECOMM_CFG_SEND_RECV_IN_IRQ_CONTEXT)
    in_irq = 1;
#endif

    switch (event) {
    case ECOMM_TRANSPORT_EVENT_RECV_ALLOC_PACK:
        {
            if (in_irq)
                pack = ecomm_alloc_pack_irq(ecomm, param->p.recv_alloc_pack.channel_num, ECOMM_PACK_RECV);
            else
                pack = ecomm_alloc_pack(ecomm, param->p.recv_alloc_pack.channel_num, ECOMM_PACK_RECV);
            eplatform_assert(pack!=NULL, "ecomm_transport_callback:error,rx oom,channel=%d!", param->p.recv_alloc_pack.channel_num);
            param->p.recv_alloc_pack.ret_pack = pack;
        }
        break;
    case ECOMM_TRANSPORT_EVENT_RECV_INDICATE:
        {
            pack = param->p.recv_indicate.pack;
            if (in_irq)
                ecomm_recv_indicate_irq(ecomm, pack);
            else
                ecomm_recv_indicate(ecomm, pack);
        }
        break;
    case ECOMM_TRANSPORT_EVENT_SEND_DONE:
        {
            pack = param->p.send_done.pack;
            if (in_irq)
                ecomm_send_done_irq(ecomm, pack);
            else
                ecomm_send_done(ecomm, pack);
        }
        break;
    default:
        break;
    }
}

// API
int ecomm_open(ecomm_t *ecomm, ecomm_callback_t cb)
{
    int i = 0;
    ecomm->cb = cb;
    ecomm->send_seq_counter = 1;
    ecomm->recv_seq_counter = 0;

    for (i = 0; i < ECOMM_INSTANCE_NUM; ++i) {
        instances[i].name  = NULL;
        instances[i].ecomm = NULL;
    }

    for (i = 0; i < ECOMM_CFG_CHANNEL_QTY; ++i) {
        ecomm->fc[i] = 6;
        ecomm->recv_pack_free_counter[i] = 0;
    }

    ecomm->fc_doing = 0;
    ecomm->fc_seq_num = 1;
    ecomm->fc_pack.buff = ecomm->fc_pack_buff;
    ecomm->fc_pack.buff_len = sizeof(ecomm->fc_pack_buff);
    ecomm_prepare_pack(ecomm, &ecomm->fc_pack, ECOMM_PACK_SEND);
    ecomm->fc_response_doing = 0;
    ecomm->fc_response_seq_num = 1;
    ecomm->fc_response_pack.buff = ecomm->fc_response_pack_buff;
    ecomm->fc_response_pack.buff_len = sizeof(ecomm->fc_response_pack_buff);
    ecomm_prepare_pack(ecomm, &ecomm->fc_response_pack, ECOMM_PACK_SEND);

    ecomm_impl_init(ecomm);
    ecomm_init_pack(ecomm);
    ecomm_init_internal_pack(ecomm);

    ecomm_init_channels(ecomm);

    eplatform_list_init(&ecomm->send_list);
    eplatform_list_init(&ecomm->recv_list);
    eplatform_list_init(&ecomm->sent_list);

    ecomm->transport.priv = ecomm;

    ecomm_transport_open(&ecomm->transport, _ecomm_transport_callback);

    return 0;
}

int ecomm_send(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    int ret = 0;
    ecomm_impl_lock_stack();
    ecomm_build_pack(ecomm, pack);
    eplatform_list_add_tail(&ecomm->send_list, &pack->node);
    ecomm_impl_unlock_stack();

    ecomm_impl_process_wakeup();
    return ret;
}

int ecomm_can_send(ecomm_t *ecomm, ecomm_channel_num_t channel)
{
    return ecomm->fc[channel] > 0;
}

void ecomm_process(ecomm_t *ecomm)
{
    ecomm_impl_lock_stack();
    _ecomm_process_sent(ecomm);
    _ecomm_process_recv(ecomm);
    _ecomm_process_send(ecomm);
    ecomm_impl_unlock_stack();
}

int ecomm_close(ecomm_t *ecomm)
{
    return 0;
}

ecomm_t *ecomm_get_instance(const char *name)
{
    int i = 0;
    for (i = 0; i < ECOMM_INSTANCE_NUM; ++i) {
        if (instances[i].name != NULL) {
            if (strcmp(instances[i].name, name) == 0) {
                return instances[i].ecomm;
            }
        }
    }

    return NULL;
}

int ecomm_register_instance(const char *name, ecomm_t *ecomm)
{
    int i = 0;
    for (i = 0; i < ECOMM_INSTANCE_NUM; ++i) {
        if (instances[i].name == NULL) {
            instances[i].name = name;
            instances[i].ecomm= ecomm;
        }
    }

    return 0;
}

int ecomm_unregister_instance(ecomm_t *ecomm)
{
    int i = 0;
    for (i = 0; i < ECOMM_INSTANCE_NUM; ++i) {
        if (instances[i].ecomm == ecomm) {
            instances[i].name = NULL;
            instances[i].ecomm= NULL;
        }
    }

    return 0;
}