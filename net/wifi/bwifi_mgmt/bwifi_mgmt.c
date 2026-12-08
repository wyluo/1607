/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include <stdlib.h>
#include "bwifi_interface_v2_i.h"
#include "bwifi_mgmt_i.h"
#include "bwifi_mgmt.h"

#include "net_system.h"
#include "hal_trace.h"

#ifndef BWIFI_MGMT_TASK_SZ
#define BWIFI_MGMT_TASK_SZ   (4 * 1024)
#endif

#define BWIFI_MGMT_QUEUE_SIZE 16

struct bwifi_mgr_ctxt bwifi_mgr = { .link_mgr = NET_LINK_MGR_CLOSED_INITIALIZER, };

static bool _bwifi_mgmt_is_worker_thread(void)
{
    return osThreadGetId() == bwifi_mgr.thread_id;
}

static int _bwifi_mgmt_send_del_pending_req(struct bwifi_req *req)
{
    if (!req)
        return BWIFI_R_COMMON_FAIL;

    return bwifi_mgmt_send_req(BWIFI_REQ_DEL_PENDING_REQ, 0, req, NULL);
}

static int _bwifi_mgmt_send(struct bwifi_req *req, uint32_t timeout)
{
    osStatus_t ret;

    if (!net_link_add_msg(&bwifi_mgr.link_mgr)) {
        TRACE(0, "%s, wifi is not init", __func__);
        return BWIFI_R_NOT_INITED;
    }

    ret = osMessageQueuePut(bwifi_mgr.queue, req, 0, timeout);
    if (ret != osOK) {
        TRACE(0, "%s fail, ret: %d", __func__, ret);
        net_link_del_msg(&bwifi_mgr.link_mgr);
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

int bwifi_mgmt_send_nonblock(int id, int sub_id, void *in)
{
    struct bwifi_req req = {
        .id = id,
        .sub_id = sub_id,
        .in = in,
    };

    return _bwifi_mgmt_send(&req, 0);
}

static int _bwifi_mgmt_send_block(struct bwifi_req *req, uint32_t timeout)
{
    int ret = 0;

    ret = _bwifi_mgmt_send(req, osWaitForever);
    if (ret)
        return ret;

    if (osSemaphoreAcquire(req->cmd_sem, timeout) != osOK)
        ret = BWIFI_R_SEMA_FAIL;

    return ret;
}

int bwifi_mgmt_send_req(int id, int sub_id, void *in, void *out)
{
    int ret;
    osSemaphoreId_t cmd_sema;
    struct bwifi_req req = {
        .id = id,
        .sub_id = sub_id,
        .in = in,
        .out = out,
        .wait_evts = 0,
        .evt_cb = NULL,
        .cmd_ret = -1,
        .self = &req,
    };

    if (_bwifi_mgmt_is_worker_thread()) {
        ASSERT(0, "%s, Prohibit nested calls to bwifi APIs", __func__);
        return BWIFI_R_COMMON_FAIL;
    }

    /* Initialize semaphore */
    cmd_sema = osSemaphoreNew(1, 0, NULL);
    if (!cmd_sema)
        return BWIFI_R_MEMORY_ERROR;

    req.cmd_sem = cmd_sema;

    ret = _bwifi_mgmt_send_block(&req, osWaitForever);
    if (!ret)
        ret = req.cmd_ret;

    osSemaphoreDelete(cmd_sema);

    return ret;
}

int bwifi_mgmt_send_req_wait(int id, int sub_id, void *in, void *out,
                             uint32_t wait_evts, bwifi_mgmt_evt_cb_t cb,
                             void *evt_ret, uint32_t timeout)
{
    int ret = 0;
    osSemaphoreId_t cmd_sema;
    struct bwifi_req req = {
        .id = id,
        .sub_id = sub_id,
        .in = in,
        .out = out,
        .wait_evts = wait_evts | EVENT_RELEASE,
        .evt_cb = cb,
        .evt_ret = evt_ret,
        .cmd_ret = -1,
        .self = &req,
    };

    if (_bwifi_mgmt_is_worker_thread()) {
        ASSERT(0, "%s, Prohibit nested calls to bwifi APIs", __func__);
        return BWIFI_R_COMMON_FAIL;
    }

    /* Initialize semaphore */
    cmd_sema = osSemaphoreNew(1, 0, NULL);
    if (!cmd_sema)
        return BWIFI_R_MEMORY_ERROR;

    req.cmd_sem = cmd_sema;

    /* Send request */
    ret = _bwifi_mgmt_send_block(&req, timeout);
    if (!ret)
        ret = req.cmd_ret;

    /* Check wait timeout */
    if (ret == BWIFI_R_SEMA_FAIL)
        _bwifi_mgmt_send_del_pending_req(&req);

    osSemaphoreDelete(req.cmd_sem);

    return ret;
}

int bwifi_mgmt_send_event(BWIFI_SYSTEM_EVENT_T *event)
{
    int ret;
    struct bwifi_bh_event *event_bh;

    if (event == NULL)
        return BWIFI_R_INVALID_ARG;

    event_bh = malloc(sizeof(*event_bh));
    if (!event_bh)
        return BWIFI_R_MEMORY_ERROR;

    memset(event_bh, 0, sizeof(*event_bh));
    event_bh->event = *event;

    ret = bwifi_mgmt_send_nonblock(BWIFI_REQ_NONBLOCK_AND_FREE, BWIFI_REQ_EVENT, event_bh);
    if (ret)
        free(event_bh);

    return ret;
}

bool bwifi_mgmt_scan_event_handler(struct bwifi_req *req, void *arg)
{
    int *scan_result = req->evt_ret;
    struct bwifi_event *event = arg;
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    BWIFI_SYSTEM_EVENT event_id = BWIFI_SYSTEM_EVENT_GET(event->event_id);

    if (!(EVENT_RELEASE & BIT(event_id)) &&
        iftype != BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id))
        return false;

    switch (event_id) {
    case EVENT_STAMODE_SCAN_DONE:
        /* Get scan result */
        if (scan_result)
            *scan_result = event->event_info.scan_done.ap_num;

        /* Reset status */
        if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE)
            bwifi_mgmt_change_status(iftype, BWIFI_PREV_STATUS(sta, iftype));

        break;

    default:
        if (scan_result)
            *scan_result = 0;
        break;
    }

    return true;
}

bool bwifi_mgmt_abort_scan_event_handler(struct bwifi_req *req, void *arg)
{
    struct bwifi_event *event = arg;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (!(EVENT_RELEASE & BIT(BWIFI_SYSTEM_EVENT_GET(event->event_id))) &&
        iftype != BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id))
        return false;

    return true;
}

bool bwifi_mgmt_connect_event_handler(struct bwifi_req *req, void *arg)
{
    bool *connect_success = req->evt_ret;
    struct bwifi_event *event = arg;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (!(EVENT_RELEASE & BIT(BWIFI_SYSTEM_EVENT_GET(event->event_id))) &&
        iftype != BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id))
        return false;

    if (connect_success) {
#if LWIP_SUPPORT
        *connect_success = (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_GOT_IP);
#else
        *connect_success = (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_CONNECTED);
#endif
    }

    return true;
}

bool bwifi_mgmt_disconnect_event_handler(struct bwifi_req *req, void *arg)
{
    bool *disconned;
    struct bwifi_event *event = arg;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);

    if (!(EVENT_RELEASE & BIT(BWIFI_SYSTEM_EVENT_GET(event->event_id))) &&
        iftype != BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(event->event_id))
        return false;

    disconned = req->evt_ret;
    if (disconned)
        *disconned = (BWIFI_STATUS(sta, iftype) == BWIFI_STATUS_IDLE);

    return true;
}

#ifdef __AP_MODE__
bool bwifi_mgmt_softap_stopped_event_handler(struct bwifi_req *req, void *arg)
{
    bool *softap_close = req->evt_ret;

    if (softap_close)
        *softap_close = (BWIFI_STATUS(ap, WIFI_IF_SOFTAP) == BWIFI_SOFTAP_STATUS_OFF);

    return true;
}
#endif

static void _bwifi_mgmt_thread_stop(void)
{
    struct bwifi_req req;

    /* Close queue and handle remaining messages */
    net_link_set_close(&bwifi_mgr.link_mgr);

    /* Release all events */
    if (!dlist_empty(&bwifi_mgr.pending_reqs)) {
        struct bwifi_event event = { .event_id = EVENT_WIFI_DEINIT, };
        bwifi_mgmt_process_pending_req(&event);
    }

    while (!(net_link_check_idle(&bwifi_mgr.link_mgr) &&
           (osMessageQueueGetCount(bwifi_mgr.queue) == 0))) {
        osStatus_t status = osMessageQueueGet(bwifi_mgr.queue, &req, NULL, 100);
        if (status != osOK)
            continue;

        bwifi_mgmt_req_handler(&req);
    }
}

static void _bwifi_mgmt_worker_thread(void *argument)
{
    struct bwifi_req req;
    osStatus_t status;

    /* Initialize pending request list */
    dlist_init(&bwifi_mgr.pending_reqs);
    memset(&bwifi_mgr.intf, 0, sizeof(bwifi_mgr.intf));

    /* Initialize low-power configuration */
    for (int i = 0; i < WIFI_IF_MAX; i++)
        bwifi_mgr.intf[i].ps_cfg = 0xFF;

    memset(&bwifi_mgr.intf[WIFI_IF_STATION].sta.lp_cfg, 0xFF,
           sizeof(bwifi_mgr.intf[WIFI_IF_STATION].sta.lp_cfg));
#ifdef __STA_AUX_SUPPORT__
    memset(&bwifi_mgr.intf[WIFI_IF_STA_AUX].sta.lp_cfg, 0xFF,
           sizeof(bwifi_mgr.intf[WIFI_IF_STA_AUX].sta.lp_cfg));
#endif

    /* Start receiving messages */
    bwifi_mgr.terminate = false;

    while (!bwifi_mgr.terminate) {
        status = osMessageQueueGet(bwifi_mgr.queue, &req, NULL, osWaitForever);
        if (status != osOK)
            continue;

        bwifi_mgmt_req_handler(&req);
    }

    /* Stop thread and handle remaining messages */
    _bwifi_mgmt_thread_stop();

    osThreadExit();
}

int bwifi_mgmt_thread_init(void)
{
    int ret = BWIFI_R_MEMORY_ERROR;
    osThreadAttr_t attr = {
        .name = "wifi_mgmt",
        .stack_size = BWIFI_MGMT_TASK_SZ,
        .priority = osPriorityAboveNormal,
    };

    if (net_link_mgr_init(&bwifi_mgr.link_mgr)) {
        TRACE(0, "%s initialize link manager failed!", __func__);
        return BWIFI_R_MEMORY_ERROR;
    }

    bwifi_mgr.queue = osMessageQueueNew(BWIFI_MGMT_QUEUE_SIZE, sizeof(struct bwifi_req), NULL);
    if (bwifi_mgr.queue == NULL) {
        TRACE(0, "%s, create message queue fail\n", __func__);
        goto create_queue_fail;
    }

    bwifi_mgr.thread_id = osThreadNew(_bwifi_mgmt_worker_thread, NULL, &attr);
    if (!bwifi_mgr.thread_id) {
        TRACE(0, "%s, create worker thread fail\n", __func__);
        goto create_thread_fail;
    }

    net_link_mgr_start(&bwifi_mgr.link_mgr);

    return BWIFI_R_OK;

create_thread_fail:
    osMessageQueueDelete(bwifi_mgr.queue);
    bwifi_mgr.queue = NULL;
create_queue_fail:
    net_link_mgr_deinit(&bwifi_mgr.link_mgr);

    return ret;
}

void bwifi_mgmt_thread_deinit(void)
{
    int ret = 0;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_TERMINATE, 0, NULL, NULL);
    if (ret) {
        TRACE(0, "%s terminate mgmt thread fail, ret: %d", __func__, ret);
        return;
    }

    net_link_mgr_stop(&bwifi_mgr.link_mgr);

    bwifi_mgr.thread_id = NULL;

    osMessageQueueDelete(bwifi_mgr.queue);
    bwifi_mgr.queue = NULL;

    net_link_mgr_deinit(&bwifi_mgr.link_mgr);

    TRACE(0, "bwifi_mgmt_thread_deinit\n");
}
