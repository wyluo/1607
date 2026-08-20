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
#if defined(COMM_SLAVE)

#include <stdio.h>
#include <string.h>

#include "eplatform_log.h"
#include "ecomm.h"
#include "comm_slave.h"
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

const char *comm_slave_event_2_str(comm_slave_event_t event)
{
    switch (event) {
        CASE_ENUM(COMM_SLAVE_EVENT_NONE)
        CASE_ENUM(COMM_SLAVE_EVENT_START_PLAY)
        CASE_ENUM(COMM_SLAVE_EVENT_STOP_PLAY)
        CASE_ENUM(COMM_SLAVE_EVENT_STREAM_DATA)
    }

    return "[]";
}

static ecomm_pack_t *_comm_slave_get_pack(comm_slave_t *comm_slave, ecomm_channel_num_t channel, unsigned char type)
{
    ecomm_t *ecomm = comm_slave->ll_obj;
    return ecomm_alloc_pack(ecomm, channel, type);
}

static void _process_start_play(comm_slave_t *comm_slave, ecomm_pack_t *pack)
{
    comm_slave_event_param_t param;
    struct comm_pack_start_play *start = (struct comm_pack_start_play *)pack->data;

    memcpy(param.p.start_play.extname, start->extname, sizeof(param.p.start_play.extname));
    param.p.start_play.handle   = start->handle;
    param.p.start_play.filesize = start->filesize;

    param.comm_slave = comm_slave;
    comm_slave->cb(COMM_SLAVE_EVENT_START_PLAY, &param);
}

static void _process_stop_play(comm_slave_t *comm_slave, ecomm_pack_t *pack)
{
    comm_slave_event_param_t param;

    param.comm_slave = comm_slave;
    comm_slave->cb(COMM_SLAVE_EVENT_STOP_PLAY, &param);
}

static void _process_stream_data(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    comm_slave_event_param_t param;
    comm_slave_t *comm_slave = ecomm->priv;

    param.comm_slave = comm_slave;
    param.p.stream_data.pack = pack;
    comm_slave->cb(COMM_SLAVE_EVENT_STREAM_DATA, &param);
}

// packet parse : translate protocol packet to API event
static void _process_rx_pack(ecomm_t *ecomm, ecomm_pack_t *pack)
{
    int do_free = 1;
    struct comm_pack_head *head = NULL;
    comm_slave_t *comm_slave = ecomm->priv;
    (void)comm_slave;

    head = (struct comm_pack_head *)pack->data;

    switch (head->code) {
        case COMM_PACK_CODE_START_PLAY:
            _process_start_play(comm_slave, pack);
        break;
        case COMM_PACK_CODE_STOP_PLAY:
            _process_stop_play(comm_slave, pack);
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

static void _ecomm_command_channel_callback(ecomm_channel_event_t event, ecomm_channel_event_param_t *param)
{
    ecomm_pack_t *pack = NULL;
    ecomm_t *ecomm = param->ecomm;
    (void)pack;
    (void)ecomm;

    eplatform_logd("ecomm_command_callback:event=0x%x%s,param=%p", event, ecomm_channel_event_2_str(event), param);

    switch (event) {
        case ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE:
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

static void _ecomm_stream_channel_callback(ecomm_channel_event_t event, ecomm_channel_event_param_t *param)
{
    ecomm_pack_t *pack = NULL;
    ecomm_t *ecomm = param->ecomm;
    (void)pack;
    (void)ecomm;

    eplatform_logv("ecomm_stream_callback:event=0x%x%s,param=%p", event, ecomm_channel_event_2_str(event), param);

    switch (event) {
        case ECOMM_CHANNEL_EVENT_FLOW_CONTROL_UPDATE:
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
            _process_stream_data(ecomm, pack);
        }
        break;
        default:
        break;
    }
}

int comm_slave_open(comm_slave_t *comm_slave, comm_slave_event_callback_t cb)
{
    ecomm_t *ecomm = NULL;
	comm_slave->cb = cb;

    ecomm = ecomm_get_instance("bes-btwatch-slave-ecomm-1");
	comm_slave->ll_obj = ecomm;

	ecomm->priv = comm_slave;

	ecomm_setup_pack(ecomm, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND, cmd_channel_tx_packs,
        cmd_channel_tx_buff, sizeof(cmd_channel_tx_buff), COMM_MASTER_CMD_CHANNEL_TX_PACK_NUM);
	ecomm_setup_pack(ecomm, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_RECV, cmd_channel_rx_packs,
        cmd_channel_rx_buff, sizeof(cmd_channel_rx_buff), COMM_MASTER_CMD_CHANNEL_RX_PACK_NUM);

	ecomm_setup_pack(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_SEND, stream_channel_tx_packs,
        stream_channel_tx_buff, sizeof(stream_channel_tx_buff), COMM_MASTER_STREAM_CHANNEL_TX_PACK_NUM);
	ecomm_setup_pack(ecomm, COMM_MASTER_STREAM_CHANNEL, ECOMM_PACK_RECV, stream_channel_rx_packs,
        stream_channel_rx_buff, sizeof(stream_channel_rx_buff), COMM_MASTER_STREAM_CHANNEL_RX_PACK_NUM);

    ecomm_register_channel(ecomm, COMM_MASTER_CMD_CHANNEL, _ecomm_command_channel_callback, NULL);
    ecomm_register_channel(ecomm, COMM_MASTER_STREAM_CHANNEL, _ecomm_stream_channel_callback, NULL);

    return 0;
}

int comm_slave_start_stream(comm_slave_t *comm_slave, unsigned int handle)
{
#define _PACK_TYPE struct comm_pack_start_stream
    _PACK_TYPE *cpack = NULL;
    ecomm_t *ecomm = comm_slave->ll_obj;
    ecomm_pack_t *pack = _comm_slave_get_pack(comm_slave, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND);

    if (pack != NULL) {
        cpack = (_PACK_TYPE *)pack->data;
        cpack->head.code = COMM_PACK_CODE_START_STREAM;
        cpack->handle = handle;
        pack->data_len = sizeof(_PACK_TYPE);

        ecomm_send(ecomm, pack);
    }

    return 0;
#undef _PACK_TYPE
}

int comm_slave_seek_stream(comm_slave_t *comm_slave, unsigned int handle, unsigned int offset)
{
#define _PACK_TYPE struct comm_pack_seek_stream
    _PACK_TYPE *cpack = NULL;
    ecomm_t *ecomm = comm_slave->ll_obj;
    ecomm_pack_t *pack = _comm_slave_get_pack(comm_slave, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND);

    if (pack != NULL) {
        cpack = (_PACK_TYPE *)pack->data;
        cpack->head.code = COMM_PACK_CODE_SEEK_STREAM;
        cpack->handle = handle;
        cpack->offset = offset;
        pack->data_len = sizeof(_PACK_TYPE);

        ecomm_send(ecomm, pack);
    }

    return 0;
#undef _PACK_TYPE
}

int comm_slave_ping_stream(comm_slave_t *comm_slave)
{
#define _PACK_TYPE struct comm_pack_ping_stream
    _PACK_TYPE *cpack = NULL;
    ecomm_t *ecomm = comm_slave->ll_obj;
    ecomm_pack_t *pack = _comm_slave_get_pack(comm_slave, COMM_MASTER_CMD_CHANNEL, ECOMM_PACK_SEND);

    if (pack != NULL) {
        cpack = (_PACK_TYPE *)pack->data;
        cpack->head.code = COMM_PACK_CODE_PING_STREAM;
        pack->data_len = sizeof(_PACK_TYPE);

        ecomm_send(ecomm, pack);
    }

    return 0;
#undef _PACK_TYPE
}

int comm_slave_free_stream_pack(comm_slave_t *comm_slave, ecomm_pack_t *pack)
{
    ecomm_t *ecomm = (ecomm_t *)comm_slave->ll_obj;
    ecomm_free_pack(ecomm, pack, ECOMM_PACK_RECV);
    return 0;
}

int comm_slave_close(comm_slave_t *comm_slave)
{
    return 0;
}
#endif /* COMM_SLAVE */
