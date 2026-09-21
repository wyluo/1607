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
#include "cmsis.h"
#include "string.h"
#include "plat_types.h"
#include "mcpp_cmd.h"
#include "mcpp_core.h"

#define MCPP_CMD_SIGNAL_TIMEOUT_MS (1000)

mcpp_rpc_cmd_handler_t cmd_received_client_handler = NULL;
mcpp_rpc_cmd_handler_t cmd_received_server_handler = NULL;

static POSSIBLY_UNUSED int32_t mcpp_cmd_received_handler(uint8_t* ptr, uint16_t len, void *response_ctx)
{
    int32_t ret = -1;
    if (cmd_received_client_handler) {
        ret = cmd_received_client_handler(ptr, len, response_ctx);
    }

    if ((ret < 0) && cmd_received_server_handler) {
        ret = cmd_received_server_handler(ptr, len, response_ctx);
    }

    if (ret < 0) {
        MCPP_LOG_I("[%s]: ERROR, please check cmd and cmd handler", __func__);
    }

    return ret;
}

void mcpp_cmd_received_client_cb_register(mcpp_rpc_cmd_handler_t handler)
{
    cmd_received_client_handler = handler;
}

void mcpp_cmd_received_server_cb_register(mcpp_rpc_cmd_handler_t handler)
{
    cmd_received_server_handler = handler;
}

bool mcpp_check_rpc_cmd(const void *data, uint16_t len)
{
    if (len == sizeof(MCPP_RPC_T) || len == sizeof(MCPP_RPC_DATA_T)) {
        if (data != NULL && ((const MCPP_RPC_T *)data)->cmd_flag == MCPP_RPC_CMD_FLAG) {
            return true;
        } else {
            return false;
        }
    } else {
        return false;
    }
}

void mcpp_package_rpc_cmd(MCPP_RPC_T *rpc_ptr, const char *name,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        APP_MCPP_CORE_T core_client,
                        APP_MCPP_CORE_T core_server)
{
    rpc_ptr->name = name;
    rpc_ptr->cmd_flag = MCPP_RPC_CMD_FLAG;
    rpc_ptr->stream_index = stream_index;
    rpc_ptr->server_index = server_index;
    rpc_ptr->core_client = core_client;
    rpc_ptr->core_server = core_server;
}

#ifdef RTOS
#include "cmsis_os.h"
static const osMutexAttr_t MCPP_Cmd_MutexAttr = {
    .name = "MCPP_CMD_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t mcpp_cmd_mutex_id = NULL;
static void mcpp_cmd_mutex_lock(void)
{
    if (mcpp_cmd_mutex_id)
        osMutexAcquire(mcpp_cmd_mutex_id, osWaitForever);
}

static void mcpp_cmd_mutex_unlock(void)
{
    if (mcpp_cmd_mutex_id)
        osMutexRelease(mcpp_cmd_mutex_id);
}

static int32_t mcpp_cmd_lock_init(void)
{
    if (mcpp_cmd_mutex_id == NULL) {
        mcpp_cmd_mutex_id = osMutexNew(&MCPP_Cmd_MutexAttr);
        ASSERT(mcpp_cmd_mutex_id, "[%s]:mutex init error", __func__);
    }
    return 0;
}

static int32_t mcpp_cmd_lock_deinit(void)
{
    int32_t ret = 0;
    if (mcpp_cmd_mutex_id) {
        osMutexDelete(mcpp_cmd_mutex_id);
        mcpp_cmd_mutex_id = NULL;
    }
    return ret;
}
#else
static void mcpp_cmd_mutex_lock(void) { }
static void mcpp_cmd_mutex_unlock(void) { }
static int32_t mcpp_cmd_lock_init(void) { return 0; }
static int32_t mcpp_cmd_lock_deinit(void) { return 0; }
#endif

#ifdef MCPP_DSP_CORE
/* Forward declaration: used by mcpp_cmd_init before its definition below. */
static void mcpp_cmd_dsp_recv_setup(void);
#endif

int32_t mcpp_cmd_init(void)
{
    mcpp_cmd_lock_init();
    mcpp_mcx_setup();
#ifdef MCPP_DSP_CORE
    mcpp_cmd_dsp_recv_setup();
#endif
    return 0;
}

int32_t mcpp_cmd_deinit(void)
{
    int32_t ret = 0;
    ret = mcpp_cmd_lock_deinit();
    return ret;
}

static POSSIBLY_UNUSED void mcpp_no_rsp_cmd_received_handler(uint8_t *data, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(data, len), "[%s] cmd len error:%d", __func__, len);

    mcpp_cmd_received_handler(data, len, NULL);
}

/* Send asynchronous response to the requesting peer after the server has
 * finished processing a claimed request (ret >= 0 in mcpp_mcx_request_cb).
 * For same-core requests (response_ctx == NULL) this is a no-op. */
void mcpp_cmd_respond_async(void *response_ctx)
{
    if (response_ctx == NULL) {
        return;
    }
    mcx_status_t st = MCX_OK;
    mcx_respond(response_ctx, NULL, 0, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("%s: mcx_respond fail st:%d", __func__, st);
    }
}

static void mcpp_mcx_request_cb(void *response_ctx, void *ptr, uint32_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(ptr, (uint16_t)len), "[%s] cmd len error:%d", __func__, len);

    int32_t ret = mcpp_cmd_received_handler((uint8_t *)ptr, (uint16_t)len, response_ctx);

    /* If the handler did not claim the message (ret < 0), respond immediately
     * so the requesting peer is not blocked. Handlers that claimed the message
     * (ret >= 0) are responsible for calling mcx_respond(response_ctx, ...) when
     * processing completes, enabling asynchronous response semantics. */
    if (ret < 0) {
        mcx_status_t st = MCX_OK;
        mcx_respond(response_ctx, (uint8_t *)ptr, (uint16_t)len, &st);
        if (st != MCX_OK) {
            MCPP_LOG_I("[%s] respond fail st:%d", __func__, st);
        }
    }
}

static void mcpp_mcx_send_cb(void *buf, uint32_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(buf, (uint16_t)len), "[%s] cmd len error:%d", __func__, len);

    mcpp_cmd_received_handler((uint8_t *)buf, (uint16_t)len, NULL);
}

void mcpp_cmd_register_recv(mcx_endpoint_t ep)
{
    mcx_status_t st = MCX_OK;
    mcx_recv_request_register(ep, mcpp_mcx_request_cb, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] recv_request_register fail st:%d", __func__, st);
    }

    mcx_recv_send_register(ep, mcpp_mcx_send_cb, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] recv_send_register fail st:%d", __func__, st);
    }
}

#ifdef MCPP_DSP_CORE
/* DSP cores are passive servers: they never call mcpp_core_open_peer and only
 * ever talk to the single system master core. Resolve that master node via mcx
 * (mcx_get_master_node) and register recv callbacks against it, instead of
 * scanning every possible peer. */
static void mcpp_cmd_dsp_recv_setup(void)
{
    mcx_node_id_t  master = mcx_get_master_node();
    mcx_status_t   st     = MCX_OK;
    mcx_endpoint_t ep     = mcx_endpoint_get(master, mcpp_get_mcx_type(), &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] endpoint_get master node:%d fail st:%d", __func__, master, st);
        return;
    }

    mcpp_cmd_register_recv(ep);

    /* DSP is a passive server but still has to respond to the master. On a DSP
     * node mcx_open only marks the reply channel inited (it does not call
     * mcx_node_open), so without this the very first mcx_respond towards the
     * master is dropped as NOT_INIT. */
    mcx_open(ep, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] open master node:%d fail st:%d", __func__, master, st);
        return;
    }
}
#endif

void mcpp_send_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    if (mcpp_target_core_is_coprocessor(target_core)) {
        return;
    }

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;
    mcx_status_t st = MCX_OK;
    uint32_t resp_len = len;

    mcpp_cmd_mutex_lock();
    mcx_endpoint_t ep = mcx_endpoint_get(mcpp_core_to_mcx_node(target_core),
                                         mcpp_get_mcx_type(), &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] endpoint_get fail cmd:%d, st:%d", __func__, rpc_ptr->cmd, st);
        mcpp_cmd_mutex_unlock();
        return;
    }

    mcx_request(ep, data, len, data, &resp_len, MCPP_CMD_SIGNAL_TIMEOUT_MS, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] request fail cmd:%d, st:%d", __func__, rpc_ptr->cmd, st);
    }
    mcpp_cmd_mutex_unlock();
}

void mcpp_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    if (mcpp_target_core_is_coprocessor(target_core)) {
        return;
    }

    if (target_core == g_mcpp_core) {
        mcpp_no_rsp_cmd_received_handler(data, len);
        return;
    }

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;
    mcx_status_t st = MCX_OK;

    mcx_endpoint_t ep = mcx_endpoint_get(mcpp_core_to_mcx_node(target_core),
                                         mcpp_get_mcx_type(), &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] endpoint_get fail cmd:%d, st:%d", __func__, rpc_ptr->cmd, st);
        return;
    }

    mcx_send(ep, data, len, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] send fail cmd:%d, st:%d", __func__, rpc_ptr->cmd, st);
    }
}

int32_t mcpp_cmd_send_rpc_data(MCPP_RPC_DATA_T *rpc_data, uint8_t *ptr, uint16_t info_len, APP_MCPP_CORE_T core)
{
    rpc_data->data_pack_len = info_len;
    if (rpc_data->data_pack_len > MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE) {
        return -1;
    } else {
        rpc_data->data_pack_num = 1;
        rpc_data->data_pack_index = 0;
        rpc_data->data_len = rpc_data->data_pack_len;
        memcpy(rpc_data->data, ptr, rpc_data->data_len);
        mcpp_send_no_rsp_cmd((uint8_t *)rpc_data, sizeof(MCPP_RPC_DATA_T), core);
    }

    return 0;
}
