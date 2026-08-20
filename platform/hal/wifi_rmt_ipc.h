/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __WIFI_RMT_IPC_H__
#define __WIFI_RMT_IPC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"

enum WIFI_RMT_IPC_CORE_T {
    WIFI_RMT_IPC_CORE_WIFI_C0,
    WIFI_RMT_IPC_CORE_QTY,
};

enum WIFI_RMT_IPC_CHAN_T {
    WIFI_RMT_IPC_CHAN_0,
    WIFI_RMT_IPC_CHAN_1,
    WIFI_RMT_IPC_CHAN_2,
    WIFI_RMT_IPC_CHAN_3,

    WIFI_RMT_IPC_CHAN_QTY
};

#define WIFI_RMT_IPC_ALL_SEND_SEQ               (~0UL)

typedef void *WIFI_RMT_IPC_EP_T;

typedef unsigned int (*WIFI_RMT_IPC_RX_IRQ_HANDLER)(const void *data, unsigned int len);
typedef void (*WIFI_RMT_IPC_TX_IRQ_HANDLER)(const void *data, unsigned int len);

typedef void (*WIFI_RMT_IPC_SEND_CALLBACK)(void);

int wifi_rmt_ipc_open(enum WIFI_RMT_IPC_CORE_T core, enum WIFI_RMT_IPC_CHAN_T chan,
                     WIFI_RMT_IPC_RX_IRQ_HANDLER rxhandler, WIFI_RMT_IPC_TX_IRQ_HANDLER txhandler,
                     int manual_rx_done, WIFI_RMT_IPC_EP_T *ep_out);

int wifi_rmt_ipc_close(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_start_recv(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_stop_recv(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_send_seq(WIFI_RMT_IPC_EP_T ep, const void *data, unsigned int len, unsigned int *seq);

int wifi_rmt_ipc_send(WIFI_RMT_IPC_EP_T ep, const void *data, unsigned int len);

int wifi_rmt_ipc_rx_done(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_tx_irq_run(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_tx_active(WIFI_RMT_IPC_EP_T ep, unsigned int seq);

int wifi_rmt_ipc_opened(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_peer_opened(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_rx_irq_pending(WIFI_RMT_IPC_EP_T ep);

int wifi_rmt_ipc_get_ep(enum WIFI_RMT_IPC_CORE_T core, enum WIFI_RMT_IPC_CHAN_T chan, WIFI_RMT_IPC_EP_T *ep_out);

int wifi_rmt_ipc_update_cfg_loc(enum WIFI_RMT_IPC_CORE_T core, void *peer_loc, void *local_loc);

int wifi_rmt_ipc_register_send_callback(WIFI_RMT_IPC_EP_T ep, WIFI_RMT_IPC_SEND_CALLBACK cb);

int wifi_rmt_ipc_get_rsc_table(WIFI_RMT_IPC_EP_T ep, uint32_t *rsc_addr, uint32_t *rsc_sz);

#ifdef __cplusplus
}
#endif

#endif

