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
#ifdef APP_CUST_IPC
#include "app_cust_ipc.h"
#include "stdlib.h"
#include "string.h"
#include "hal_trace.h"
#include "app_dsp_m55.h"
#include "app_rpc_api.h"
#include "mcu_cross_core.h"

#define APP_CUST_CORE           APP_RPC_CORE_DSP_M55

static POSSIBLY_UNUSED cust_ipc_handler_t cust_rsp_done_handler = NULL;
static POSSIBLY_UNUSED cust_ipc_handler_t cust_received_cb_handler = NULL;
static POSSIBLY_UNUSED cust_ipc_handler_t app_cust_ipc_send_handler = NULL;

void POSSIBLY_UNUSED app_cust_ipc_onoff_notify(int on)
{
    DBG_TRACE(2, "[%s] on:%d", __func__, on);
    // todo notify customer PLAYER_OPER_START/PLAYER_OPER_STOP
}

static POSSIBLY_UNUSED void cust_rsp_cmd_transmit_handler(uint8_t* ptr, uint16_t len)
{
    DBG_TRACE(2, "[%s]", __func__);
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);

    app_dsp_m55_bridge_send_data_with_waiting_rsp(MCU_DSP_M55_TASK_CMD_CUST_RSP, ptr, len);
}

static POSSIBLY_UNUSED void cust_no_rsp_cmd_transmit_handler(uint8_t* ptr, uint16_t len)
{
    POSSIBLY_UNUSED APP_CUST_REQ_T *req = (APP_CUST_REQ_T *)ptr;
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);
    DBG_TRACE(2, "[%s] len:%d cmd:%d mode:%d lr:%d", __func__, len, req->cmd, req->mode, req->lr);
    DBG_TRACE(2, "[%s] pitch:%f roll:%f yaw:%f", __func__, (double)req->gs.pitch, (double)req->gs.roll, (double)req->gs.yaw);

    app_dsp_m55_bridge_send_data_without_waiting_rsp(MCU_DSP_M55_TASK_CMD_CUST_NO_RSP, ptr, len);
}

static POSSIBLY_UNUSED void cust_rsp_cmd_received_handler(uint8_t *data, uint16_t len)
{
    DBG_TRACE(2, "[%s] len:%d cb:%p", __func__, len, cust_received_cb_handler);

    int ret = -1;
    if (cust_received_cb_handler) {
        ret = cust_received_cb_handler(data, len);
    }
    if (ret == 0) {
        app_dsp_m55_bridge_send_rsp(MCU_DSP_M55_TASK_CMD_CUST_RSP, data, len);
    }
}

static POSSIBLY_UNUSED void cust_no_rsp_cmd_received_handler(uint8_t *data, uint16_t len)
{
    APP_CUST_REQ_T *req = (APP_CUST_REQ_T *)data;
    DBG_TRACE(2, "[%s] len:%d data:%p", __func__, len, req);

    if (req) {
        DBG_TRACE(2, "[%s] cmd:%d mode:%d lr:%d", __func__, req->cmd, req->mode, req->lr);
        DBG_TRACE(2, "[%s] pitch:%f roll:%f yaw:%f", __func__, (double)req->gs.pitch, (double)req->gs.roll, (double)req->gs.yaw);
        if (cust_received_cb_handler) {
            cust_received_cb_handler(data, len);
        }
    }
}

static POSSIBLY_UNUSED void cust_cmd_wait_rsp_timeout(uint8_t* ptr, uint16_t len)
{
    DBG_TRACE(2, "Warning %s", __func__);
}

static POSSIBLY_UNUSED void cust_cmd_rsp_received_handler(uint8_t* ptr, uint16_t len)
{
    DBG_TRACE(2, "%s, len:%d", __func__, len);
    if (cust_rsp_done_handler) {
        cust_rsp_done_handler(ptr, len);
    }
}

static POSSIBLY_UNUSED void cust_cmd_transmit_tx_done_handler(uint16_t cmdCode, uint8_t* ptr, uint16_t len)
{
    DBG_TRACE(2, "%s, cmdCode:%d", __func__, cmdCode);
    if (cust_rsp_done_handler) {
        cust_rsp_done_handler(ptr, len);
    }
}

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_CUST_RSP,
                                "MCU_DSP_M55_TASK_CMD_CUST_RSP",
                                cust_rsp_cmd_transmit_handler,
                                cust_rsp_cmd_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                cust_cmd_wait_rsp_timeout,
                                cust_cmd_rsp_received_handler,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_CUST_NO_RSP,
                                "MCU_DSP_M55_TASK_CMD_CUST_NO_RSP",
                                cust_no_rsp_cmd_transmit_handler,
                                cust_no_rsp_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);

POSSIBLY_UNUSED void app_cust_ipc_received_cb_register(cust_ipc_handler_t handler)
{
    cust_received_cb_handler = handler;
    TRACE(2, "%s addr:%p", __func__, handler);
}

POSSIBLY_UNUSED void app_cust_ipc_rsp_cb_register(cust_ipc_handler_t handler)
{
    cust_rsp_done_handler = handler;
    TRACE(2, "%s addr:%p", __func__, handler);
}

POSSIBLY_UNUSED void app_cust_ipc_send_cb_register(cust_ipc_handler_t handler)
{
    app_cust_ipc_send_handler = handler;
    TRACE(2, "%s addr:%p", __func__, handler);
}

POSSIBLY_UNUSED void app_cust_ipc_send_cmd_with_rsp(const void *data, uint16_t len)
{
    app_dsp_m55_bridge_send_cmd(MCU_DSP_M55_TASK_CMD_CUST_RSP,(uint8_t *)data, len);
}

POSSIBLY_UNUSED void app_cust_ipc_send_cmd_no_rsp(const void *data, uint16_t len)
{
    app_dsp_m55_bridge_send_cmd(MCU_DSP_M55_TASK_CMD_CUST_NO_RSP, (uint8_t *)data, len);
}

POSSIBLY_UNUSED void app_cust_ipc_init(void)
{
#ifdef DSP_M55
    app_cross_core_init(APP_CROSS_CORE_M55_USER_A2DP);
#endif
}

POSSIBLY_UNUSED void app_cust_ipc_deinit(void)
{
#ifdef DSP_M55
    app_cross_core_deinit(APP_CROSS_CORE_M55_USER_A2DP);
#endif
}

#endif
