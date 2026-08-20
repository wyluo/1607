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

#if defined(ECOMM_TRANSPORT_WIN32_COMPORT)

#include <windows.h>

#include "ecomm_transport.h"
#include "eplatform_list.h"
#include "eplatform_log.h"
#include "comport.h"

eplatform_list_node_t send_list;
DWORD win32_rx_thread_id;
COMPORT port = NULL;
unsigned char rx_buffer[4096];

unsigned short tx_seq_num;
unsigned short rx_seq_num;

static HANDLE transport_lock_mutex = NULL;

static int parse_pack(unsigned char *buff, unsigned int buff_len)
{
    unsigned char channel_num = 0;
    unsigned short data_len = 0, seq_num = 0;
    unsigned int crc = 0, pack_crc = 0, pack_len = 0;

    (void)data_len;
    (void)seq_num;

    pack_len = buff_len;

    seq_num  = (buff[0]);
    channel_num  = (buff[1]);
    data_len = (buff[2]<<8)|(buff[3]<<0);
    pack_crc = (buff[pack_len-4]<<24)|(buff[pack_len-3]<<16)|(buff[pack_len-2]<<8)|(buff[pack_len-1]<<0);
    crc = eplatform_crc32(0, buff, pack_len-4);

    eplatform_logd("buff=%p,buff_len=%d,seq_num=0x%x,channel_num=0x%x,data_len=%d,pack_crc=0x%x,crc=0x%x",
        buff, buff_len, seq_num, channel_num, data_len, pack_crc, crc);

    return ((pack_crc==crc) && (crc != 0));
}

static void build_head(unsigned char *head, unsigned short pack_len, unsigned char channel)
{
    unsigned int crc = 0;

    head[0] = 0xB5;
    head[1] = 0x31;

    head[2] = (pack_len>>8)&0xFF;
    head[3] = (pack_len>>0)&0xFF;

    head[4] = (tx_seq_num>>8)&0xFF;
    head[5] = (tx_seq_num>>0)&0xFF;

    head[6] = (channel)&0xFF;
    head[7] = 0;

    crc = eplatform_crc32(0, head, 8);

    head[8] = (crc>>24)&0xFF;
    head[9] = (crc>>16)&0xFF;
    head[10] = (crc>>8)&0xFF;
    head[11] = (crc>>0)&0xFF;

    tx_seq_num++;
    if (tx_seq_num == 0)
        tx_seq_num = 1;
}

static int parse_head(unsigned char *head, unsigned short *pack_len, unsigned char *channel, unsigned short *seq_num)
{
    unsigned int crc = 0, head_crc = 0;

    crc = eplatform_crc32(0, head, 8);
    head_crc = (head[8]<<24)|(head[9]<<16)|(head[10]<<8)|(head[11]<<0);

    *pack_len = (head[2]<<8)|(head[3]);
    *seq_num  = (head[4]<<8)|(head[5]);
    *channel  = head[6];

    eplatform_logd("parse_head:crc=0x%x,head_crc=0x%x,pack_len=%d,seq_num=0x%x,channel=%d", crc, head_crc, *pack_len, *seq_num, *channel);

    return ((crc == head_crc) && (crc != 0));
}

static void parse_rx_data(ecomm_transport_t *transport, unsigned char *buff, unsigned int buff_len)
{
    unsigned char channel;
    ecomm_pack_t *pack = NULL;
    unsigned short pack_len, seq_num;
    ecomm_transport_event_param_t param;
    unsigned char *curr = buff, *end = buff + buff_len;
    while (curr < end) {
        // look for head magic
        if (curr[0] == 0xB5 && curr[1] == 0x31) {
            if (parse_head(curr, &pack_len, &channel, &seq_num)) {
                param.transport = transport;
                param.p.recv_alloc_pack.channel_num = channel;
                transport->cb(ECOMM_TRANSPORT_EVENT_RECV_ALLOC_PACK, &param);
                pack = param.p.recv_alloc_pack.ret_pack;
                if (pack != NULL) {
                    pack->pack_len = pack_len;
                    memcpy(pack->pack, curr+12, pack_len);
                    param.p.recv_indicate.pack = pack;
                    transport->cb(ECOMM_TRANSPORT_EVENT_RECV_INDICATE, &param);
                }
                else {
                    eplatform_logw("parse_rx_data:warning,no buffer for channel=%d", channel);
                }
            }
        }

        curr++;
    }
}

static DWORD WINAPI win32_rx_thread(LPVOID lpParam)
{
    DWORD ret = 0;
    ecomm_transport_t *transport = (ecomm_transport_t *)lpParam;
    while (1) {
        ret = ComPort_readData(port, rx_buffer, sizeof(rx_buffer));
        if (ret > 0) {
            parse_rx_data(transport, rx_buffer, ret);
        }
    }
    return 0;
}

int ecomm_transport_open(ecomm_transport_t *transport, ecomm_transport_callback_t cb)
{
    tx_seq_num = 1;
    rx_seq_num = 0;
    transport->cb = cb;
    transport_lock_mutex = CreateMutex(NULL,FALSE,NULL);
    port = ComPort_openComPort("\\\\.\\COM110", 921600);
    CreateThread(NULL, 0, win32_rx_thread, transport, 0, &win32_rx_thread_id);
    return 0;
}

int ecomm_transport_send(ecomm_transport_t *transport, ecomm_pack_t *pack)
{
    ecomm_transport_event_param_t param;
    build_head(pack->buff, pack->pack_len, pack->channel_num);
    ComPort_writeData(port, pack->buff, pack->pack_len + (pack->pack-pack->buff));

    param.transport = transport;
    param.p.send_done.pack = pack;
    transport->cb(ECOMM_TRANSPORT_EVENT_SEND_DONE, &param);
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
    WaitForSingleObject(transport_lock_mutex, INFINITE);
}

void ecomm_transport_unlock(ecomm_transport_t *transport)
{
    ReleaseMutex(transport_lock_mutex);
}

#endif /* ECOMM_TRANSPORT_WIN32_COMPORT */
