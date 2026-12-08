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
#ifndef RPMSG_HOST_ADAPTER_H
#define RPMSG_HOST_ADAPTER_H

#include <string.h>
#include <stdio.h>
#include "hal_trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RPMSG_HOST_DBG
#ifdef RPMSG_HOST_DBG
#define RPMSG_HOST_TRACE(n, s, ...)  TRACE(n, "[WF-RPMSG]" s , ##__VA_ARGS__)
#define RPMSG_HOST_ASSERT(n, s, ...) ASSERT(n, s , ##__VA_ARGS__)
#else
#define RPMSG_HOST_TRACE(n, s, ...)
#define RPMSG_HOST_ASSERT(n, s, ...)
#endif

/* 6 bits for len, 1~8: multiplier is 64; 9~63: multiplier is 512 */
#define RPMSG_DATA_MAX_LEN                   ((63 - 8) * 512)

#define MAX_RSP_BUF_LEN         (4096+1024)
#define HOST_MGMT_CNT           (2)
#define HOST_MGMT_SIZE          (MAX_RSP_BUF_LEN)
#define HOST_DATA_CNT           (36)
#define HOST_DATA_SIZE          (4)
#define IF_SEND_TMO             (30*1000)

#ifdef __SNIFFER_MODE__
#define SNIFFER_SINGAL_OFFSET   10
#endif

enum RPMSG_HOST_BUS_SM {
    HOST_BUS_IDLE,
    HOST_BUS_INIT,
    HOST_BUS_ERROR,
    HOST_BUS_RUNNING,
    HOST_BUS_TESTMODE,
    HOST_BUS_DEINIT,
};

enum RPMSG_DRV_IRQ_T {
    RPMSG_DRV_IRQ_RXDONE,
    RPMSG_DRV_IRQ_TXDONE,
};

/**
  * Handler data rpmsg recv.
  *
  * for
  *
  * @param uint16_t devnum , 0 is station, 1 is softap.
  * @param void *buf, rx pkt data buf.
  * @param int len, the real length of param buf.
  * @return null
  */
typedef void (*RPMSG_RECV_DATA_HANDLER)(uint8_t msg, uint8_t *buf, int len);

typedef void (*HOST_RPMSG_IRQ_HANDLER_T)(enum RPMSG_DRV_IRQ_T irq_type);

/**
 * struct rpmsg_bus_drv_ops - Driver interface API definition
 */
struct rpmsg_bus_drv_ops {
    /** Name of the driver interface */
    const char *name;
    /** One line description of the driver interface */
    const char *desc;
    int (*open)(HOST_RPMSG_IRQ_HANDLER_T cb);
    int (*read_reg)(uint32_t reg, uint8_t *rsp);
    int (*write_reg)(uint32_t reg, uint8_t val);
    int (*read_func0_reg)(uint32_t reg, uint8_t *rsp);
    int (*write_func0_reg)(uint32_t reg, uint8_t val);
    int (*read)(uint8_t *data_buff, uint32_t data_size);
    int (*write)(uint32_t addr, uint8_t *data_buff, uint32_t data_size);
    int (*close)(void);
    int (*reopen)(HOST_RPMSG_IRQ_HANDLER_T cb);
};

extern struct rpmsg_bus_drv_ops wbops;

#define RPMSG_HOST_DRV_API_CALL(func,...)    (wbops.func ? (int)wbops.func(__VA_ARGS__) : -1)

/*
 * Send a DATA (wifi date frame) message to rpmsg device to send some application data out;
 * devnum: device number, 0 for sta and 1 for softap;
 * buf:    data to be sent.
 * len:    length of data to be sent;
 */
int rpmsg_host_send_wifi_data(uint8_t devnum, uint8_t *buf, uint32_t len);

/*
 * Send WIFI MGMT to rpmsg device with unblock;
 * msg     :wifi message to send
 * req     :application data to be sent;
 * (Note: The first 4 bytes of req should be reserved for the adapter layer to automatically fill the header,
 *        and application data should be filled into the req[4]-req[req_len].
 * req_len :total length of data and header to be sent;
 */
int rpmsg_host_send_wifi_mgmt(uint8_t msg, void *req, int req_len);

int rpmsg_host_wifi_handle_reg(RPMSG_RECV_DATA_HANDLER cb);
int rpmsg_host_wifi_init(void);
int rpmsg_host_wifi_deinit(void);
int rpmsg_host_wifi_wakeup_tx(bool wakeup);
int rpmsg_host_wifi_notify_tx(void *buf);
int rpmsg_host_wifi_notify_rx_done(void *buf);
void rpmsg_host_notify_data_done(void);

#ifdef __cplusplus
}
#endif

#endif
