/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#include <openamp/open_amp.h>
#include <metal/alloc.h>
#include <rpmsg_api.h>
#include <reset.h>
#include "bes_platform.h"
#include "hal_trace.h"
#include "rpmsg_workqueue.h"
#include "hal_cmu.h"

#define dev_info(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_reginfo(...)  TR_INFO( TR_MOD(NONE), __VA_ARGS__)
#define dev_rep(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_warn(...)   TR_WARN( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_err(...)   TR_ERROR( TR_MOD(NONE), "//" __VA_ARGS__)

static struct rpmsg_endpoint ept;

enum bes_rpmsg_reset_cmd {
    BES_ASSERT,
    BES_DEASSERT,
    BES_RESET,
    BES_STATUS,
};

enum bes_resp {
    BES_SUCCESS,
    BES_FAILED,
    BES_UNSURPPORT,
};

struct bes_reset_rpmsg {
    u32 id;
    u32 reset_cmd;
    u8 response;
    u32 status;
};

/*
*   reset event handler
*/
static int rpmsg_reset_endpoint_cb(struct rpmsg_endpoint *ept, void *data,
                        size_t len, uint32_t src, void *priv)
{
    int ret = BES_UNSURPPORT;

    if (!ept || !data) {
        dev_err("%s, endpoint or data error\n", __func__);
        return ret;
    }

    struct bes_reset_rpmsg *msg = (struct bes_reset_rpmsg *)data;
    struct reset_rpmsg_device *rdev = (struct reset_rpmsg_device *)ept->priv;

    dev_info("%s get from%d: cmd:%d, id:%d\n", __func__, src,
		 msg->reset_cmd, msg->id);

    switch (msg->reset_cmd) {
    case BES_ASSERT:
        ret = rdev->ops->bes_assert(msg->id);
        if (!ret)
            msg->response = BES_SUCCESS;
        break;
    case BES_DEASSERT:
        ret = rdev->ops->bes_deassert(msg->id);
        if (!ret)
            msg->response = BES_SUCCESS;
        break;
    case BES_RESET:
        ret = rdev->ops->bes_reset(msg->id);
        if (!ret)
            msg->response = BES_SUCCESS;
        break;
    case BES_STATUS:
        msg->status = rdev->ops->bes_reset_status(msg->id);
        if (msg->status == HAL_CMU_RST_SET || msg->status == HAL_CMU_RST_CLR)
            msg->response = BES_SUCCESS;
        break;
    default:
        dev_err("%s, invalid reset command: %x", __func__, msg->reset_cmd);
        msg->response = BES_FAILED;
    }

    rpmsg_send(ept, msg, len);

    return 0;
}

struct reset_event {
    struct rpmsg_endpoint *ept;
    void *data;
    size_t len;
    uint32_t src;
    void *priv;
};

static struct rpmsg_work_queue *work;

static void event_poll_handler(void *rproc)
{
    dev_info("%s", __func__);
    struct reset_event *event;
    work = create_work_queue(3, sizeof(struct reset_event));

    while (work->wait_event(work)) {
        event = (struct reset_event *)work->peek_event(work);
        if (event) {
            rpmsg_reset_endpoint_cb(event->ept, event->data,
                            event->len, event->src, event->priv);
            work->dequeue(work);
        }
    }
}

static uint64_t os_thread_def_stack_reg_thread[ROUND_UP(4012, 8) /
					       sizeof(uint64_t)];

static const osThreadAttr_t ThreadAttr = {
    .name = "rpmsg_reset_task",
    .attr_bits = osThreadDetached,
    .cb_mem =   NULL,
    .cb_size = 0U,
    .stack_mem = os_thread_def_stack_reg_thread,
    .stack_size = ROUND_UP(1024, 8),
    .priority = osPriorityHigh,
    .tz_module = 1U,
    .reserved = 0U,
};

/* create rproc poll thread*/
static int reset_poll_start(void *platform)
{
    osThreadId_t thread_tid;
    thread_tid = osThreadNew(event_poll_handler, NULL, &ThreadAttr);
    if (!thread_tid) {
        dev_err("Fail to create reset rproc poll thread.\n");
        return -1;
    }
    return 0;
}

static int rpmsg_endpoint_cb(struct rpmsg_endpoint *ept, void *data,
                size_t len, uint32_t src, void *priv)
{
    struct reset_event event;
    event.ept = ept;
    event.data = data;
    event.len = len;
    event.priv = priv;
    work->enqueue(work, &event);
    work->event_notify(work);
    return 0;
}

static void rpmsg_service_unbind(struct rpmsg_endpoint *ept)
{
    (void)ept;
    dev_info("unexpected Remote endpoint destroy\r\n");
}

int rpmsg_reset_probe(struct reset_rpmsg_device *dev)
{
    int ret;

    /* Init rpmsg framework */
    dev_info("Try to create reset rpmsg endpoint.\n");
    ret = reset_poll_start(dev);
    if (ret) {
        return ret;
    }

    ret = rpmsg_create_ept(&ept, dev->rdev, RPMSG_RESET_SERVICE_NAME,
                            RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
                            rpmsg_endpoint_cb, rpmsg_service_unbind);
    if (ret) {
        dev_err("Fail to create reset endpoint.\n");
        return -1;
    }

    ept.priv = dev;
    return 0;
}

/*-----------------------------------------------------------------------------
 *  Application entry point
 *-----------------------------------------------------------------------------
 */

void rpmsg_reset_driver_init(void)
{
    dev_info("start to rpmsg reset driver init\n");
    struct reset_rpmsg_device *dev = get_reset_rpmsg_device();
    if (!dev) {
        dev_err("fail to get reset rpmsg device\n");
        return;
    }
    rpmsg_reset_probe(dev);
}