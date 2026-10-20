/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef RPMSG_DEVICE_ADAPTER_H
#define RPMSG_DEVICE_ADAPTER_H

#include <string.h>
#include <stdio.h>
#include "hal_trace.h"
#include "hal_timer.h"
#include "rtos_rpmsg_msg.h"

#ifdef __cplusplus
extern "C" {
#endif

#if 1
#define RPMSG_DEVICE_TRACE(n, s, ...)    TRACE(n, "[%u][WF-RPMSG]" s, TICKS_TO_MS(hal_sys_timer_get()), ##__VA_ARGS__)
#else
#define RPMSG_DEVICE_TRACE(n, s, ...)    TRACE_DUMMY(n, s, ##__VA_ARGS__)
#endif

/**
  * Handler rpmsg recv buf.
  *
  * @param uint8_t msg, msg type.
  * @param void *buf, recv data buf.
  * @param int len, recv data length.
  * @return null
  */
typedef void (*RPMSG_RECV_DATA_HANDLER)(uint8_t msg, void *buf, int len);

#ifndef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
/**
  * Get rpmsg recv buf.
  *
  * @param void **p_buf_src, the addr of buf_src.
  * @param uint8_t **p_buf, addr of rpmsg recv data buf, recv buf is from buf_src.
  * @param uint32_t size, the recv buf size.
  * @return null
  */
typedef void (*RPMSG_RECV_DATA_BUF_GET)(void **buf_src, uint8_t **buf, uint32_t size);

int rpmsg_device_data_buf_get_reg(RPMSG_RECV_DATA_BUF_GET cb);
#endif

int rpmsg_device_wifi_handle_reg(RPMSG_RECV_DATA_HANDLER cb);

int rpmsg_data_buff_init(void);

int rpmsg_send_to_peer(enum IF_RMPSG_MSG_TYPE msg, uint8_t *buf, uint32_t len, uint32_t tmo);

int rpmsg_device_send_mgmt_to_peer(struct rpmsg_ctrl_header *ctrl_hdr, bool wait);

#ifdef WIFI_RPMSG_DEVICE_TX_PREALLOC
void rpmsg_rx_realloc_when_tx_done(void);
#endif

int wait_host_data_recv_done(void);
int wait_host_evt_recv_done(void);

#ifdef __cplusplus
}
#endif

#endif
