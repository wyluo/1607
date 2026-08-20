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
#include <stdio.h>
#include <stdlib.h>

#include "ecomm_config.h"
#include "ecomm_platform.h"
#include "ecomm_utils.h"
#include "eplatform_list.h"
#include "ecomm_pack.h"
#include "ecomm.h"

int ecomm_init_pack(ecomm_t *ecomm)
{
    int i = 0;
    for (i = 0; i < ECOMM_CFG_CHANNEL_QTY; ++i) {
        eplatform_list_init(&ecomm->ecomm_pack_send_free_list[i]);
        eplatform_list_init(&ecomm->ecomm_pack_recv_free_list[i]);
        ecomm->ecomm_pack_send_free_count[i] = ecomm->ecomm_pack_recv_free_count[i] = 0;
    }

    return 0;
}

int ecomm_setup_pack(ecomm_t *ecomm, ecomm_channel_num_t channel_num, char send,
        ecomm_pack_t *packs, unsigned char *pack_buff, unsigned int pack_buff_len, unsigned int count)
{
    int i = 0;
    ecomm_pack_t *pack = NULL;
    eplatform_list_node_t *list = NULL;

    if (send)
        list = &ecomm->ecomm_pack_send_free_list[channel_num];
    else
        list = &ecomm->ecomm_pack_recv_free_list[channel_num];

    for (i = 0; i < count; ++i) {
        pack = &packs[i];
        pack->channel_num = channel_num;
        pack->buff = pack_buff + i*(pack_buff_len/count);
        pack->buff_len = pack->data_len = pack_buff_len/count;

        if (send) {
        	ecomm->ecomm_pack_send_free_count[channel_num]++;
        	pack->type = ECOMM_PACK_SEND;
        	pack->pack = pack->buff + ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE;
            pack->data = pack->buff + ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE + ECOMM_CFG_PACK_RESV_HEAD_SIZE;
        }
        else {
        	ecomm->ecomm_pack_recv_free_count[channel_num]++;
        	pack->type = ECOMM_PACK_RECV;
        	pack->pack = pack->buff + ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE;
            pack->data = pack->buff + ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE + ECOMM_CFG_PACK_RESV_HEAD_SIZE;
        }

        eplatform_list_add_tail(list, &pack->node);
    }

    if (!send) {
        ecomm->recv_fc_update_threshold[channel_num] = count/2;
    }

    return 0;
}

int ecomm_prepare_pack(ecomm_t *ecomm, ecomm_pack_t *pack, char send)
{
    if (send) {
        pack->type = ECOMM_PACK_SEND;
        pack->pack = pack->buff + ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE;
        pack->data = pack->buff + ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE + ECOMM_CFG_PACK_RESV_HEAD_SIZE;
    }
    else {
        pack->type = ECOMM_PACK_RECV;
        pack->pack = pack->buff + ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE;
        pack->data = pack->buff + ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE + ECOMM_CFG_PACK_RESV_HEAD_SIZE;
    }

    return 0;
}

ecomm_pack_t *ecomm_alloc_pack_irq(ecomm_t *ecomm, ecomm_channel_num_t channel, char send)
{
    int *count_list = NULL;
    ecomm_pack_t *pack = NULL;
    eplatform_list_node_t *node = NULL, *list = NULL;

    if (send) {
        list = &ecomm->ecomm_pack_send_free_list[channel];
        count_list = ecomm->ecomm_pack_send_free_count;
    }
    else {
        list = &ecomm->ecomm_pack_recv_free_list[channel];
        count_list = ecomm->ecomm_pack_recv_free_count;
    }

    node = eplatform_list_get_head(list);
    if (node != NULL) {
        count_list[channel]--;
        eplatform_list_delete(node);
        pack = eplatform_list_structure(node, ecomm_pack_t, node);
        eplatform_list_init(&pack->node);
    }

    return pack;
}

ecomm_pack_t *ecomm_alloc_pack(ecomm_t *ecomm, ecomm_channel_num_t channel, char send)
{
    ecomm_pack_t *pack = NULL;
    ecomm_impl_lock_stack();
    pack = ecomm_alloc_pack_irq(ecomm, channel, send);
    ecomm_impl_unlock_stack();

    return pack;
}

int ecomm_pack_get_free_count(ecomm_t *ecomm, ecomm_channel_num_t channel, char send)
{
	if (send)
		return ecomm->ecomm_pack_send_free_count[channel];

	return ecomm->ecomm_pack_recv_free_count[channel];
}

int ecomm_free_pack(ecomm_t *ecomm, ecomm_pack_t *pack, char send)
{
    eplatform_list_node_t *list = NULL;
    ecomm_channel_num_t channel_num = pack->channel_num;

    ecomm_impl_lock_stack();

    if (send) {
        list = &ecomm->ecomm_pack_send_free_list[channel_num];
    	ecomm->ecomm_pack_send_free_count[channel_num]++;
        eplatform_list_add_tail(list, &pack->node);
    }
    else {
        // alloc_pack for receiving maybe called in IRQ context
        // so critical protection for recv free list is essential
        ecomm_transport_lock(&ecomm->transport);
        list = &ecomm->ecomm_pack_recv_free_list[channel_num];
    	ecomm->ecomm_pack_recv_free_count[channel_num]++;
        eplatform_list_add_tail(list, &pack->node);
        ecomm_transport_unlock(&ecomm->transport);

        ecomm_update_pack_count(ecomm, channel_num, 1);
    }

    ecomm_impl_unlock_stack();

    return 0;
}
