/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __BTHCI_IO_H__
#define __BTHCI_IO_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*hci_send_packet_to_host)(uint8_t* data, uint16_t length);
typedef int (*hci_rx_packet_from_host)(uint8_t* data, uint16_t length);
typedef void (*hci_send_packet_to_host_done)(void);
typedef int (*hci_io_init)(void);
typedef int (*hci_io_open)(void);
typedef int (*hci_io_close)(void);

typedef struct _bthci_io_st {
    hci_io_init io_init;
    hci_io_open io_open;
    hci_io_close io_close;
    hci_send_packet_to_host send_to_host;
    hci_send_packet_to_host_done send_done;
    hci_rx_packet_from_host rx_from_host;
} bthci_io_t;

void hci_register_io(bthci_io_t* io);
void hci_set_h5_enable(bool enable);
void bthci_send_to_host(uint8_t* data, uint16_t length);
uint32_t bthci_btc_queue_available_len(void);
void bthci_save_data_to_btc_queue(uint8_t* data, uint16_t length);
void bthci_save_data_to_btc_tx_queue(uint8_t* data, uint16_t length);
void bthci_save_data_to_bth_queue(uint8_t* buf, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif