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
#if defined(ECOMM_TRANSPORT_BES_SPI_SLAVE)

#include <stdio.h>
#include <string.h>
#include "cmsis.h"
#include "crc_c.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_timer.h"

#include "bes_spi_shm.h"

#include "ecomm_config.h"
#include "eplatform_crc32.h"
#include "eplatform_log.h"
#include "ecomm_transport.h"

#include "spi_device_state_machine.h"
#include "spi_slave_device.h"

static int _int_lock = 0;

static unsigned char rx_head[8];
static unsigned char tx_seq_num;
static unsigned char rx_seq_num;

static ecomm_pack_t *g_tx_pack = NULL;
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

    return ((crc == head_crc) && (crc != 0));
}

void spi_device_run_state_machine(spi_device_action_t action)
{
	ecomm_pack_t *pack = NULL;
	ecomm_transport_event_param_t param;
	unsigned short pack_len;
	unsigned char channel, seq_num;

    if (action == SPI_DEVICE_ACTION_RX_INDICATE) {
		spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_RESET);                    
        spi_device_read(rx_head, sizeof(rx_head));
		if (_parse_head(rx_head, &pack_len, &channel, &seq_num)) {
			// seq num is OK
			if (seq_num != rx_seq_num) {
				rx_seq_num = seq_num;
                param.transport = g_transport;
                param.p.recv_alloc_pack.channel_num = channel;
                g_transport->cb(ECOMM_TRANSPORT_EVENT_RECV_ALLOC_PACK, &param);
                pack = param.p.recv_alloc_pack.ret_pack;

				// read body
                if (pack != NULL) {
					pack->pack_len = pack_len;
					spi_device_read(pack->buff + (ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE-8), pack->pack_len + (pack->pack-pack->buff) - (ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE-8));
                    param.p.recv_indicate.pack = pack;
                    g_transport->cb(ECOMM_TRANSPORT_EVENT_RECV_INDICATE, &param);
		            spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_SET);                    
                }
                else {
                    eplatform_logw("parse_rx_data:warning,no buffer for channel=%d", channel);
                }				
			}
			// seq num is repeated, just signal OK
			else {
				spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_SET);
			}
		}
        else {
			spi_device_signal_rx_ok(SPI_DEVICE_SIGNAL_SET);
        }
    }
    else if (action == SPI_DEVICE_ACTION_TX_OK_CONFIRMED
        || action == SPI_DEVICE_ACTION_TX_NG_CONFIRMED
        || action == SPI_DEVICE_ACTION_TX_TIMEOUT) {

        spi_device_signal_tx_indicate(SPI_DEVICE_SIGNAL_RESET);
        if (g_tx_pack != NULL) {
		    param.transport = g_transport;
 		    param.p.send_done.pack = g_tx_pack;
            g_tx_pack = NULL;
    	    g_transport->cb(ECOMM_TRANSPORT_EVENT_SEND_DONE, &param);
        }
    }
}

int ecomm_transport_open(ecomm_transport_t *transport, ecomm_transport_callback_t cb)
{
    transport->cb = cb;
    g_transport = transport;

    tx_seq_num = 1;
    rx_seq_num = 0;

    spi_device_open();

    return 0;
}

int ecomm_transport_send(ecomm_transport_t *transport, ecomm_pack_t *pack)
{
    g_tx_pack = pack;
    eplatform_logv("transport_send:pack->seq_num=0x%x,pack=0x%p", pack->seq_num, pack);
    _build_head(pack->pack-sizeof(rx_head), pack->pack_len, pack->channel_num);
    spi_device_write(pack->pack-sizeof(rx_head), pack->pack_len+sizeof(rx_head));
    spi_device_signal_tx_indicate(SPI_DEVICE_SIGNAL_SET);

    return 0;
}

int ecomm_transport_can_send(ecomm_transport_t *transport)
{
    return (g_tx_pack==NULL);
}

int ecomm_transport_close(ecomm_transport_t *transport)
{
    return 0;
}

void ecomm_transport_lock(ecomm_transport_t *transport)
{
    _int_lock = int_lock();
}

void ecomm_transport_unlock(ecomm_transport_t *transport)
{
    int_unlock(_int_lock);
}

#endif /* ECOMM_TRANSPORT_BES_SPI_SLAVE */