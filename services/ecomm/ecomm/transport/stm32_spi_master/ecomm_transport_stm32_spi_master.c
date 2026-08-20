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
#if defined(ECOMM_TRANSPORT_STM32_SPI_MASTER)

#include "cmsis_os.h"

#include "stm32l4xx.h"
#include "stm32l4xx_hal.h"

#include "eplatform_list.h"
#include "eplatform_crc32.h"
#include "eplatform_log.h"
#include "ecomm_transport.h"
#include "ecomm_pack.h"
#include "bes_spi_shm.h"

#include "stm32_spi_master_device.h"
#include "spi_device_state_machine.h"

static int spi_device_tx_list_count;
static spi_device_state_t spi_device_state;
static eplatform_list_node_t spi_device_tx_list;
static spi_device_action_t spi_device_action_queue;

static unsigned char rx_head[16];

static unsigned char tx_seq_num;
static unsigned char rx_seq_num;

static ecomm_pack_t *g_tx_pack = NULL;
static ecomm_pack_t *g_pack = NULL;
static ecomm_transport_t *g_transport = NULL;

// head
static void _build_head(unsigned char *head, unsigned short pack_len, unsigned char channel)
{
    unsigned int crc = 0;
    head[0] = (tx_seq_num)&0xFF;
    head[1] = (channel)&0xFF;
    head[2] = (pack_len>>8)&0xFF;
    head[3] = (pack_len)&0xFF;
    crc = eplatform_crc32(0, head, 4);
    head[4] = (crc>>24)&0xFF;
    head[5] = (crc>>16)&0xFF;
    head[6] = (crc>>8)&0xFF;
    head[7] = (crc)&0xFF;

    eplatform_logv("transport_head_build: head tx_seq_num=0x%x", tx_seq_num);

    tx_seq_num++;
    if (tx_seq_num == 0)
        tx_seq_num = 1;
}

static int _parse_head(unsigned char *head, unsigned short *pack_len, unsigned char *channel, unsigned char *seq_num)
{
    unsigned int crc = 0, head_crc = 0;

    crc = eplatform_crc32(0, head, 4);
    head_crc = (head[4]<<24)|(head[5]<<16)|(head[6]<<8)|(head[7]);

    *pack_len = (head[2]<<8)|(head[3]);
    *seq_num  = head[0];
    *channel  = head[1];

    eplatform_logv("transport_head:crc=0x%x,head_crc=0x%x,pack_len=%d,seq_num=0x%x,channel=%d", crc, head_crc, *pack_len, *seq_num, *channel);

    return ((crc == head_crc) && (crc != 0) && (crc != 0xffffffff));
}

// State Machine
static void _spi_device_tx_next(void)
{
	ecomm_pack_t *pack;
	eplatform_list_node_t *node;
	node = eplatform_list_get_head(&spi_device_tx_list);
	spi_device_signal_tx_indicate(SPI_DEVICE_SIGNAL_RESET);

	eplatform_assert(node!=0, "spi_device_tx_next:error,node is NULL, count is not zero =%d", spi_device_tx_list_count);

	if (node != NULL) {
		g_tx_pack = pack = eplatform_list_structure(node, ecomm_pack_t, node);
		eplatform_list_delete(node);
		spi_device_tx_list_count--;

		eplatform_logv("transport_send:pack->seq_num=0x%x", pack->seq_num);

		_build_head(pack->buff + 4, pack->pack_len, pack->channel_num);
		spi_device_state = SPI_DEVICE_STATE_TX_PACK;
		spi_device_write(pack->buff, pack->pack_len + (pack->pack-pack->buff));
	}
}

static void _spi_device_rx_head(void)
{
	spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_RESET);

#if defined(SPI_DEVICE_SUPPORT_NG_SIGNAL)
	spi_device_signal_rx_ng(SPI_DEVICE_SIGNAL_RESET);
#endif

	spi_device_state = SPI_DEVICE_STATE_RX_READ_HEAD;
	spi_device_read(rx_head, sizeof(rx_head));
}

static void _spi_device_rx_body(unsigned char *buff, unsigned int buff_len)
{
	spi_device_state = SPI_DEVICE_STATE_RX_READ_BODY;
	spi_device_read(buff, buff_len);
}

static void _spi_device_idle_run(void)
{
	int do_next = 1;

	spi_device_state = SPI_DEVICE_STATE_IDLE;

	// process tx
	if (spi_device_action_queue & SPI_DEVICE_ACTION_TX_INDICATE) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_TX_INDICATE);
		if (spi_device_tx_list_count > 0) {
			do_next = 0;
			_spi_device_tx_next();
		}
		else {
			do_next = 1;
		}
	}

	// process rx
	if ( (do_next) && (spi_device_action_queue & SPI_DEVICE_ACTION_RX_INDICATE) ) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_RX_INDICATE);
		_spi_device_rx_head();
	}
}

static void _spi_device_tx_pack_run(void)
{
	// process tx complete
	if (spi_device_action_queue & SPI_DEVICE_ACTION_TX_TRANSMIT_DONE) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_TX_TRANSMIT_DONE);
		spi_device_state = SPI_DEVICE_STATE_TX_WAIT_CONFIRM;
		spi_device_signal_tx_indicate(SPI_DEVICE_SIGNAL_SET);
		spi_device_start_tx_timer();
	}
}

static void _spi_device_tx_wait_confirm_run(void)
{
	// tx OK?
	if (spi_device_action_queue & SPI_DEVICE_ACTION_TX_OK_CONFIRMED) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_TX_OK_CONFIRMED);
		spi_device_state = SPI_DEVICE_STATE_TX_CONFIRMED;
		goto _run_state_machine;
	}
	else if (spi_device_action_queue & SPI_DEVICE_ACTION_TX_NG_CONFIRMED) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_TX_NG_CONFIRMED);
		spi_device_state = SPI_DEVICE_STATE_TX_CONFIRMED;
		goto _run_state_machine;
	}
	else if (spi_device_action_queue & SPI_DEVICE_ACTION_TX_TIMEOUT) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_TX_TIMEOUT);
		spi_device_state = SPI_DEVICE_STATE_TX_CONFIRMED;
		goto _run_state_machine;
	}

	return;
_run_state_machine:
	spi_device_stop_tx_timer();
	spi_device_run_state_machine(0);
}

static void _spi_device_tx_confirmed_run(void)
{
	ecomm_pack_t *pack = NULL;
	ecomm_transport_event_param_t param;

	if (g_tx_pack != NULL) {
		param.transport = g_transport;
 		param.p.send_done.pack = g_tx_pack;
		g_tx_pack = NULL;
    	g_transport->cb(ECOMM_TRANSPORT_EVENT_SEND_DONE, &param);
	}
	
	if (spi_device_tx_list_count > 0) {
		spi_device_action_queue |= (SPI_DEVICE_ACTION_TX_INDICATE);
	}

	// process rx
	if (spi_device_action_queue & SPI_DEVICE_ACTION_RX_INDICATE) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_RX_INDICATE);

		_spi_device_rx_head();
	}
	else {
		spi_device_state = SPI_DEVICE_STATE_IDLE;
		spi_device_run_state_machine(0);
	}
}

static void _spi_device_rx_read_head_run(void)
{
	ecomm_pack_t *pack = NULL;
	ecomm_transport_event_param_t param;
	unsigned short pack_len;
	unsigned char channel, seq_num;

	// read head done
	if (spi_device_action_queue & SPI_DEVICE_ACTION_RX_TRANSMIT_DONE) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_RX_TRANSMIT_DONE);
		// head is OK
		if (_parse_head(rx_head+8, &pack_len, &channel, &seq_num)) {
			// seq num is OK
			if (seq_num != rx_seq_num) {
				rx_seq_num = seq_num;
                param.transport = g_transport;
                param.p.recv_alloc_pack.channel_num = channel;
                g_transport->cb(ECOMM_TRANSPORT_EVENT_RECV_ALLOC_PACK, &param);
                pack = param.p.recv_alloc_pack.ret_pack;

				// read body
                if (pack != NULL) {
					g_pack = pack;
					pack->pack_len = pack_len;
					_spi_device_rx_body(pack->buff, pack->pack_len + (pack->pack-pack->buff));
                }
                else {
                    eplatform_logw("parse_rx_data:warning,no buffer for channel=%d", channel);
					goto _run_state_machine;
                }				
			}
			// seq num is repeated, just signal OK
			else {
				spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_SET);
				goto _run_state_machine;
			}
		}
		// head not OK, try again
		else {
			_spi_device_rx_head();
		}
	}

	return;
_run_state_machine:
	spi_device_state = SPI_DEVICE_STATE_RX_DONE;
	spi_device_run_state_machine(0);
}

static void _spi_device_rx_read_body_run(void)
{
	ecomm_pack_t *pack = g_pack;
	ecomm_transport_event_param_t param;

	if (spi_device_action_queue & SPI_DEVICE_ACTION_RX_TRANSMIT_DONE) {
		spi_device_action_queue &= ~(SPI_DEVICE_ACTION_RX_TRANSMIT_DONE);
		param.transport = g_transport;
        param.p.recv_indicate.pack = pack;
        g_transport->cb(ECOMM_TRANSPORT_EVENT_RECV_INDICATE, &param);
		spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_SET);

		spi_device_state = SPI_DEVICE_STATE_RX_DONE;
		spi_device_run_state_machine(0);
	}
}

static void _spi_device_rx_done_run(void)
{
	if (spi_device_tx_list_count > 0) {
		spi_device_action_queue |= (SPI_DEVICE_ACTION_TX_INDICATE);
	}

	_spi_device_idle_run();
}

void spi_device_init_state_machine(void)
{
	spi_device_tx_list_count = 0;
	eplatform_list_init(&spi_device_tx_list);
	spi_device_state = SPI_DEVICE_STATE_IDLE;
	spi_device_action_queue = 0;

	tx_seq_num = 1;
}

void spi_device_run_state_machine(spi_device_action_t action)
{
	spi_device_action_queue |= action;

	eplatform_logv("state_machine:action=0x%x spi_device_state=0x%x spi_device_tx_list_count=%d",
				action, spi_device_state, spi_device_tx_list_count);

	switch (spi_device_state) {
		case SPI_DEVICE_STATE_IDLE:
			_spi_device_idle_run();
			break;
		case SPI_DEVICE_STATE_RX_READ_HEAD:
			_spi_device_rx_read_head_run();
			break;
		case SPI_DEVICE_STATE_RX_READ_BODY:
			_spi_device_rx_read_body_run();
			break;
		case SPI_DEVICE_STATE_RX_DONE:
			_spi_device_rx_done_run();
			break;
		case SPI_DEVICE_STATE_TX_PACK:
			_spi_device_tx_pack_run();
			break;
		case SPI_DEVICE_STATE_TX_WAIT_CONFIRM:
			_spi_device_tx_wait_confirm_run();
			break;
		case SPI_DEVICE_STATE_TX_CONFIRMED:
			_spi_device_tx_confirmed_run();
			break;
	}
}

// API
int ecomm_transport_open(ecomm_transport_t *transport, ecomm_transport_callback_t cb)
{
	transport->cb = cb;
	g_transport   = transport;

	spi_device_init_state_machine();

    spi_device_open();
    spi_device_detect();
    spi_device_dump_info();

    return 0;
}

int ecomm_transport_send(ecomm_transport_t *transport, ecomm_pack_t *pack)
{
	ecomm_transport_lock(transport);
	eplatform_logv("send:count=%d,pack->seq=0x%x", spi_device_tx_list_count, pack->seq_num);
	eplatform_list_add_tail(&spi_device_tx_list, &pack->node);
	spi_device_tx_list_count++;
	if (spi_device_state == SPI_DEVICE_STATE_IDLE) {
		spi_device_action_queue |= SPI_DEVICE_ACTION_TX_INDICATE;
		_spi_device_idle_run();
	}
	ecomm_transport_unlock(transport);
    return 0;
}

int ecomm_transport_can_send(ecomm_transport_t *transport)
{
    return 1;
}

int ecomm_transport_close(ecomm_transport_t *transport)
{
    return 0;
}

void ecomm_transport_lock(ecomm_transport_t *transport)
{
	portENTER_CRITICAL();
}

void ecomm_transport_unlock(ecomm_transport_t *transport)
{
	portEXIT_CRITICAL();
}

#endif /* ECOMM_TRANSPORT_WIN32_COMPORT */
