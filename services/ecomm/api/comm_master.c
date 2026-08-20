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
#if defined(COMM_MASTER)

#include <stdio.h>
#include <string.h>

#include "eplatform_log.h"
#include "ecomm.h"
#include "comm_master.h"
#include "comm_pack.h"

#define COMM_MASTER_CMD_CHANNEL    (1)
#define COMM_MASTER_STREAM_CHANNEL (2)

// command channel
#define COMM_MASTER_CMD_CHANNEL_TX_PACK_NUM (6)
#define COMM_MASTER_CMD_CHANNEL_RX_PACK_NUM (6)

#define COMM_MASTER_CMD_CHANNEL_TX_PACK_SIZ (256)
#define COMM_MASTER_CMD_CHANNEL_RX_PACK_SIZ (256)

static unsigned char cmd_channel_tx_buff[COMM_MASTER_CMD_CHANNEL_TX_PACK_NUM*(COMM_MASTER_CMD_CHANNEL_TX_PACK_SIZ+ECOMM_CFG_SEND_BUFF_RESV_SIZE)];
static ecomm_pack_t cmd_channel_tx_packs[COMM_MASTER_CMD_CHANNEL_TX_PACK_NUM];

static unsigned char cmd_channel_rx_buff[COMM_MASTER_CMD_CHANNEL_RX_PACK_NUM*(COMM_MASTER_CMD_CHANNEL_RX_PACK_SIZ+ECOMM_CFG_RECV_BUFF_RESV_SIZE)];
static ecomm_pack_t cmd_channel_rx_packs[COMM_MASTER_CMD_CHANNEL_RX_PACK_NUM];

// stream channel
#define COMM_MASTER_STREAM_CHANNEL_TX_PACK_NUM (6)
#define COMM_MASTER_STREAM_CHANNEL_RX_PACK_NUM (6)

#define COMM_MASTER_STREAM_CHANNEL_TX_PACK_SIZ (7168)
#define COMM_MASTER_STREAM_CHANNEL_RX_PACK_SIZ (7168)

static unsigned char stream_channel_tx_buff[COMM_MASTER_STREAM_CHANNEL_TX_PACK_NUM*(COMM_MASTER_STREAM_CHANNEL_TX_PACK_SIZ+ECOMM_CFG_SEND_BUFF_RESV_SIZE)];
static ecomm_pack_t stream_channel_tx_packs[COMM_MASTER_STREAM_CHANNEL_TX_PACK_NUM];

static unsigned char stream_channel_rx_buff[COMM_MASTER_STREAM_CHANNEL_RX_PACK_NUM*(COMM_MASTER_STREAM_CHANNEL_RX_PACK_SIZ+ECOMM_CFG_RECV_BUFF_RESV_SIZE)];
static ecomm_pack_t stream_channel_rx_packs[COMM_MASTER_STREAM_CHANNEL_RX_PACK_NUM];


#define CASE_ENUM(e) case e: return "["#e"]"; break;

const char *comm_master_event_2_str(comm_master_event_t event)
{
    switch (event) {
        CASE_ENUM(COMM_MASTER_EVENT_NONE)
        CASE_ENUM(COMM_MASTER_EVENT_PLAYER_STARTED)
        CASE_ENUM(COMM_MASTER_EVENT_PLAYER_STOPPED);
        CASE_ENUM(COMM_MASTER_EVENT_START_STREAM);
        CASE_ENUM(COMM_MASTER_EVENT_SEEK_STREAM);
        CASE_ENUM(COMM_MASTER_EVENT_PING_STREAM);
        CASE_ENUM(COMM_MASTER_EVENT_FETCH_STREAM);
    }

    return "[]";
}

// packet parse : translate protocol packet to API event
static void _process_rx_pack(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    int do_free = 1;
    comm_master_event_param_t param;
    struct comm_pack_head *head = NULL;
    comm_master_t *comm_master = ecomm->priv;
    (void)comm_master;

    head = (struct comm_pack_head *)pack->data;
    param.comm_master = comm_master;

    switch (head->code) {
        case COMM_PACK_CODE_START_STREAM:
        {
            struct comm_pack_start_stream *cpack = (struct comm_pack_start_stream *)pack->data;

            param.p.start_stream.handle = cpack->handle;
            comm_master->cb(COMM_MASTER_EVENT_START_STREAM, &param);
        }
        break;
        case COMM_PACK_CODE_SEEK_STREAM:
        {
            struct comm_pack_seek_stream *cpack = (struct comm_pack_seek_stream *)pack->data;

            param.p.seek_stream.handle = cpack->handle;
            param.p.seek_stream.offset = cpack->offset;
            comm_master->cb(COMM_MASTER_EVENT_SEEK_STREAM, &param);
        }
        break;
        case COMM_PACK_CODE_FETCH_STREAM:
        {
            struct comm_pack_fetch_stream *cpack = (struct comm_pack_fetch_stream *)pack->data;

            param.p.fetch_stream.handle = cpack->handle;
            param.p.fetch_stream.offset = cpack->offset;
            comm_master->cb(COMM_MASTER_EVENT_FETCH_STREAM, &param);
        }
        break;
        case COMM_PACK_CODE_PING_STREAM:
        {
            struct comm_pack_ping_stream *cpack = (struct comm_pack_ping_stream *)pack->data;

            param.p.fetch_stream.handle = cpack->handle;
            comm_master->cb(COMM_MASTER_EVENT_PING_STREAM, &param);
        }
        break;
        case COMM_PACK_CODE_TX_TEST:
        break;
        default:
        break;
    }

    if (do_free) {
        ecomm_free_pack(ecomm, pack, ECOMM_PACK_RECV);
    }
}

static void _ecomm_callback(ecomm_event_t event, ecomm_event_param_t *param)
{
    ecomm_pack_t *pack = NULL;
    ecomm_t *ecomm = param->ecomm;
    (void)pack;
    (void)ecomm;

    eplatform_logd("ecomm_callback:event=0x%x%s,param=%p", event, ecomm_event_2_str(event), param);

    switch (event) {
        default:
        break;
    }
}

static void _ecomm_channel_callback(ecomm_channel_event_t event, ecomm_channel_event_param_t *param)
{
    ecomm_pack_t *pack = NULL;
    ecomm_t *ecomm = param->ecomm;
    comm_master_event_param_t master_param;
    comm_master_t *comm_master = (comm_master_t *)ecomm->priv;

    master_param.comm_master = comm_master;

    (void)pack;
    (void)ecomm;

    eplatform_logd("ecomm_command_callback:event=0x%x%s,param=%p", event, ecomm_channel_event_2_str(event), param);

    switch (event) {
        case ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE:
        {
            comm_master->cb(COMM_MASTER_EVENT_FLOW_CONTROL_UPDATE, &master_param);
        }
        break;
        case ECOMM_CHANNEL_EVENT_SEND_DONE:
        {
            pack = param->p.send_done.pack;
            ecomm_free_pack(ecomm, pack, ECOMM_PACK_SEND);
        }
        break;
        case ECOMM_CHANNEL_EVENT_RECV_INDICATE:
        {
            pack = param->p.recv_indicate.pack;
            _process_rx_pack(ecomm, pack);
        }
        break;
        default:
        break;
    }
}

static ecomm_pack_t *_comm_master_get_pack(comm_master_t *comm_master, ecomm_channel_num_t channel, unsigned char type)
{
    ecomm_t *ecomm = comm_master->ll_obj;
    return ecomm_alloc_pack(ecomm, channel, type);
}

int comm_master_open(comm_master_t *comm_master, comm_master_event_callback_t cb)
{
    ecomm_t *ecomm = NULL;
	comm_master->cb = cb;

    ecomm = ecomm_get_instance("bes-btwatch-slave-ecomm-1");
	comm_master->ll_obj = ecomm;
    ecomm->priv = comm_master;

	ecomm_setup_pack(ecomm, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND, cmd_channel_tx_packs,
        cmd_channel_tx_buff, sizeof(cmd_channel_tx_buff), COMM_MASTER_CMD_CHANNEL_TX_PACK_NUM);
	ecomm_setup_pack(ecomm, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_RECV, cmd_channel_rx_packs,
        cmd_channel_rx_buff, sizeof(cmd_channel_rx_buff), COMM_MASTER_CMD_CHANNEL_RX_PACK_NUM);

	ecomm_setup_pack(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_SEND, stream_channel_tx_packs,
        stream_channel_tx_buff, sizeof(stream_channel_tx_buff), COMM_MASTER_STREAM_CHANNEL_TX_PACK_NUM);
	ecomm_setup_pack(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_RECV, stream_channel_rx_packs,
        stream_channel_rx_buff, sizeof(stream_channel_rx_buff), COMM_MASTER_STREAM_CHANNEL_RX_PACK_NUM);

    ecomm_register_channel(ecomm, COMM_MASTER_CMD_CHANNEL, _ecomm_channel_callback, NULL);
    ecomm_register_channel(ecomm, COMM_MASTER_STREAM_CHANNEL, _ecomm_channel_callback, NULL);

    return 0;
}

int comm_master_can_send_stream(comm_master_t *comm_master)
{
    ecomm_t *ecomm = NULL;
	ecomm = (ecomm_t *)comm_master->ll_obj;

    if (ecomm_pack_get_free_count(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_SEND) < 1)
        return 0;

    return ecomm_can_send(ecomm, COMM_MASTER_STREAM_CHANNEL);
}

int comm_master_send_start_play(comm_master_t *comm_master, unsigned int handle, const char *filename, long filesize)
{
#define _PACK_TYPE struct comm_pack_start_play
	int len = 0, i = 0;
	const char *ext = NULL;

    _PACK_TYPE *cpack = NULL;
    ecomm_t *ecomm = comm_master->ll_obj;
    ecomm_pack_t *pack = _comm_master_get_pack(comm_master, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND);

    if (pack != NULL) {
        cpack = (_PACK_TYPE *)pack->data;

        ext = NULL;
        len = strlen(filename);
        for (i = len-1; i >= 0; --i) {
            if (filename[i] == '.') {
                ext = filename + i;
                break;
            }
        }
        if (ext != NULL) {
            strncpy(cpack->extname, ext, sizeof(cpack->extname));
        }
        else {
            memset(cpack->extname, '\0', sizeof(cpack->extname));
        }
        cpack->handle = 0xffffffff;
        cpack->filesize = filesize;

        cpack->head.code = COMM_PACK_CODE_START_PLAY;
        pack->data_len = sizeof(_PACK_TYPE);

        ecomm_send(ecomm, pack);
    }

    return 0;
#undef _PACK_TYPE
}

int comm_master_send_test_cmd(comm_master_t *comm_master)
{
#define _PACK_TYPE struct comm_pack_tx_test
    _PACK_TYPE *cpack = NULL;
    ecomm_t *ecomm = comm_master->ll_obj;
    ecomm_pack_t *pack = _comm_master_get_pack(comm_master, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND);

    if (pack != NULL) {
        cpack = (_PACK_TYPE *)pack->data;
        cpack->head.code = COMM_PACK_CODE_TX_TEST;
        pack->data_len = sizeof(_PACK_TYPE);

        ecomm_send(ecomm, pack);
    }

    return 0;
#undef _PACK_TYPE
}

ecomm_pack_t *comm_master_alloc_stream_pack(comm_master_t *comm_master)
{
    ecomm_t *ecomm = NULL;
	ecomm = (ecomm_t *)comm_master->ll_obj;

    return ecomm_alloc_pack(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_SEND);
}

int comm_master_send_stream_pack(comm_master_t *comm_master, ecomm_pack_t *pack)
{
    ecomm_t *ecomm = NULL;
	ecomm = (ecomm_t *)comm_master->ll_obj;
	return ecomm_send(ecomm, pack);
}

int comm_master_close(comm_master_t *comm_master)
{
    return 0;
}


#endif /* COMM_MASTER */
