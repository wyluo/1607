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
#if defined(APP_CUST_IPC) && defined(UTILS_ESHELL_EN)
#include "app_cust_ipc.h"
#include "stdlib.h"
#include "string.h"
#include "hal_trace.h"
#include "app_dsp_m55.h"
#include "app_rpc_api.h"
#include "mcu_cross_core.h"
#include "eshell.h"
#include "app_eshell.h"

APP_CUST_REQ_T send_req;

static APP_CUST_REQ_T *app_cust_ipc_get_input(void)
{
    APP_CUST_REQ_T *req = &send_req;
    req->cmd = APP_CUST_ALL_CMD;
    req->mode = 1;
    req->lr = 2;
    req->gs.pitch = 0.4;
    req->gs.roll = 0.5;
    req->gs.yaw = 0.6;
    TRACE(2, "[%s] will send cmd:%d mode:%d lr:%d", __func__, req->cmd, req->mode, req->lr);
    // DBG_TRACE(2, "[%s] pitch:%f roll:%f yaw:%f", __func__, (double)req->gs.pitch, (double)req->gs.roll, (double)req->gs.yaw);
    return req;
}

WEAK int app_cust_ipc_cb_hook(uint8_t *ptr, uint16_t len)
{
    APP_CUST_REQ_T *req = (APP_CUST_REQ_T *)ptr;
    TRACE(2, "[%s] len:%d req:%p", __func__, len, req);
    if (req) {
        TRACE(2, "[%s] cmd:%d mode:%d lr:%d", __func__, req->cmd, req->mode, req->lr);
        DBG_TRACE(2, "[%s] pitch:%f roll:%f yaw:%f", __func__, (double)req->gs.pitch, (double)req->gs.roll, (double)req->gs.yaw);
    }
    return 0;
}

int app_cust_ipc_send_cb_hook(uint8_t *ptr, uint16_t len)
{
    static uint32_t scnt = 0;
    scnt ++;
    TRACE(2, "[%s] enter:%d", __func__, scnt);
    APP_CUST_REQ_T *req = app_cust_ipc_get_input();
    app_cust_ipc_send_cmd_no_rsp((const void*)req, sizeof(APP_CUST_REQ_T));
    return 0;
}
static void app_cust_ipc_test(int argc, char *argv[])
{
    APP_CUST_REQ_T *req = NULL;
    if (argc < 2) {
        eshell_putstring("%s app_ipc_test <on/off/tx/rsp> <mode> <lr>\n", __func__);
        return;
    }

    if (strncmp(argv[1], "on", 2) == 0) {
        app_cust_ipc_init();
    } else if (strncmp(argv[1], "off", 3) == 0) {
        app_cust_ipc_deinit();
    } else if (strcmp(argv[1], "tx") == 0) {
        req = app_cust_ipc_get_input();
        app_cust_ipc_send_cmd_no_rsp((const void*)req, sizeof(APP_CUST_REQ_T));
    } else if (strcmp(argv[1], "rsp") == 0) {
        req = app_cust_ipc_get_input();
        app_cust_ipc_send_cmd_with_rsp((const void*)req, sizeof(APP_CUST_REQ_T));
    } else if (strcmp(argv[1], "rxcb") == 0) {
        app_cust_ipc_received_cb_register(app_cust_ipc_cb_hook);
    } else if (strcmp(argv[1], "sendcb") == 0) {
        app_cust_ipc_send_cb_register(app_cust_ipc_send_cb_hook);
    }
    eshell_putstring("%s app_ipc_test %s end cb:%p\n", __func__, argv[1], app_cust_ipc_send_cb_hook);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "app_ipc_test", "core bridge custom cmd test", app_cust_ipc_test);

#endif
