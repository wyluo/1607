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
#ifdef OPENAMP_ENABLE
#include "open-amp/rptun.h"
#ifdef USE_BES_RPCHAN
#include "rpchan/bes_rpchan.h"
#endif
#endif
#include "wifi_drv.h"
#include "rpmsg_host_adapter.h"
#include "rtos_rpmsg_msg.h"
#include "hexdump.h"
#include "net_bitops.h"

#define flsx(n) ((sizeof(n) <= sizeof(int)) ? fls(n) : fls64(n))
#define roundup_pow_of_two(n) (((n) - (n) + 1) << flsx((n) - 1))

#ifndef RPMSG_WIFI_HOST_NAME
#define RPMSG_WIFI_HOST_NAME       "mcuc0"
#endif

#ifndef RPMSG_WIFI_ENDPNT_NAME
#define RPMSG_WIFI_ENDPNT_NAME     "rpmsg-wifi-ept"
#endif

struct wifi_host_rpmsg_t {
    struct rpmsg_endpoint   ept;
};

static struct wifi_host_rpmsg_t wifi_host_priv;

static HOST_RPMSG_IRQ_HANDLER_T host_rpmsg_handler;

static struct kfifo rpmsg_recv_fifo;
static uint8_t *rpmsg_recv_fifo_buf = NULL;

static void host_rpmsg_recv_fifo_put(uint8_t *buffer, uint32_t size)
{
    int ret = 0;
    uint32_t lock;

    lock = int_lock();
    ret = kfifo_put(&rpmsg_recv_fifo, (unsigned char *)buffer, size);
    int_unlock(lock);

    RPMSG_HOST_ASSERT(ret == size, "%s get_size:%d size:%d",
                      __func__, ret, size);
}

static uint32_t host_rpmsg_recv_fifo_get(uint8_t *buffer, uint32_t size)
{
    uint32_t ret = 0;
    uint32_t lock;

    lock = int_lock();
    ret = kfifo_get(&rpmsg_recv_fifo, buffer, size);
    int_unlock(lock);

    return ret;
}

static int cache_rx_data(uint8_t *data, uint16_t len)
{
    host_rpmsg_recv_fifo_put(data, len);

    return 0;
}

/**
 *   ept_cb is the openamp rx callback, it's just like the ipc
 * callback we normally use.
 */
static int wifi_host_rpmsg_ept_cb(struct rpmsg_endpoint *ept,
                          void *data, size_t len,
                          uint32_t src, void *priv_)
{
    struct rpmsg_ctrl_header *ctrl_hdr = (struct rpmsg_ctrl_header *)data;
    struct rpmsg_data_header *data_hdr = (struct rpmsg_data_header *)(ctrl_hdr + 1);

    ASSERT(rpmsg_ctrl_header_is_valid(ctrl_hdr),
           "Invalid ctrl_hdr param.type:%d,len:%d",
           ctrl_hdr->type, ctrl_hdr->len);

    switch (ctrl_hdr->type) {
        case IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND:
        case IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND:
            cache_rx_data((uint8_t *)data_hdr, ctrl_hdr->len);

            if (host_rpmsg_handler) {
                host_rpmsg_handler(RPMSG_DRV_IRQ_RXDONE);
            }

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
            if (ctrl_hdr->type == IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND) {
                rpmsg_host_notify_data_done();
            }
#endif
            break;
    }

    return 0;
}

#ifdef WIFI_RPMSG_MASTER
/**
 *   Client will invoke this function to create a ept at first.
 */
static void wifi_host_rpmsg_created(struct rpmsg_device *rdev,
                                    void *priv)
{
    struct wifi_host_rpmsg_t *hdlr     = priv;

    hdlr->ept.priv = hdlr;

    if (strcmp(RPMSG_WIFI_HOST_NAME, rpmsg_get_cpuname(rdev)) == 0) {
        rpmsg_create_ept(&hdlr->ept, rdev, RPMSG_WIFI_ENDPNT_NAME,
                         RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
                         wifi_host_rpmsg_ept_cb, NULL);
    }
}

/**
 *   Client will invoke this function when unregister callback
 */
static void wifi_host_rpmsg_destroy(struct rpmsg_device *rdev,
                                    void *priv)
{
    struct wifi_host_rpmsg_t *hdlr = priv;

    rpmsg_destroy_ept(&hdlr->ept);
}
#else
/**
 *   When client ept destoried, servere will get ept unbind message,
 * so just destory ept, delete node and release resource
 */
static void wifi_host_rpmsg_unbind(struct rpmsg_endpoint *ept)
{
    rpmsg_destroy_ept(ept);
}

/**
 *   After match return `true`, server will create the ept that has
 * the same name with client.
 */
static void wifi_host_rpmsg_bind(struct rpmsg_device *rdev,
                                void *priv_, const char *name,
                                uint32_t dest)
{
    struct wifi_host_rpmsg_t *hdlr = priv_;

    hdlr->ept.priv = hdlr;
    rpmsg_create_ept(&hdlr->ept, rdev, RPMSG_WIFI_ENDPNT_NAME,
                     RPMSG_ADDR_ANY, dest,
                     wifi_host_rpmsg_ept_cb,
                     wifi_host_rpmsg_unbind);
    RPMSG_HOST_TRACE(0, "### wifi_host_rpmsg_bind success name/%s", name);
}

/**
 *   Before ept bind in server, openamp need to
 * match ept name for make sure bind is right.
 */
static bool wifi_host_rpmsg_match(struct rpmsg_device *rdev,
                                 void *priv_, const char *name,
                                 uint32_t dest)
{
    return !strcmp(name, RPMSG_WIFI_ENDPNT_NAME);
}
#endif

int wifi_host_rpmsg_init(void)
{
    int ret;

#ifdef WIFI_RPMSG_MASTER
    ret = rpmsg_register_callback(&wifi_host_priv,
                                  wifi_host_rpmsg_created,
                                  wifi_host_rpmsg_destroy,
                                  NULL,
                                  NULL);
#else
    ret = rpmsg_register_callback(&wifi_host_priv,
                                  NULL,
                                  NULL,
                                  wifi_host_rpmsg_match,
                                  wifi_host_rpmsg_bind);
#endif
    return ret;
}

static int rpmsg_bus_drv_open(HOST_RPMSG_IRQ_HANDLER_T cb)
{
    unsigned int rpmsg_recv_fifo_buf_size = roundup_pow_of_two(RPMSG_IF_HOST_RING_FIFO_CNT * RPMSG_DATA_HEADER_LEN);

    rpmsg_recv_fifo_buf = (uint8_t *)malloc(rpmsg_recv_fifo_buf_size);
    if (!rpmsg_recv_fifo_buf) {
        RPMSG_HOST_TRACE(0, "%s ring fifo buffer malloc failed!", __func__);
        return -1;
    }

    kfifo_init(&rpmsg_recv_fifo, rpmsg_recv_fifo_buf, rpmsg_recv_fifo_buf_size);

    host_rpmsg_handler = cb;

    return 0;
}

static int rpmsg_bus_drv_read(uint8_t *data_buff, uint32_t data_size)
{
    return host_rpmsg_recv_fifo_get(data_buff, data_size);
}

static int rpmsg_bus_drv_write(uint32_t addr, uint8_t *data_buff, uint32_t data_size)
{
    return (rpmsg_send(&wifi_host_priv.ept, data_buff, data_size) < 0);
}

static int rpmsg_bus_drv_close(void)
{
    free(rpmsg_recv_fifo_buf);
    rpmsg_recv_fifo_buf = NULL;

    host_rpmsg_handler = NULL;

    return 0;
}

struct rpmsg_bus_drv_ops wbops = {
    .name = "wifi host bus driver",
    .desc = "wifi host bus driver of rpmsg",
    .open = rpmsg_bus_drv_open,
    .read = rpmsg_bus_drv_read,
    .write = rpmsg_bus_drv_write,
    .close = rpmsg_bus_drv_close,
};
