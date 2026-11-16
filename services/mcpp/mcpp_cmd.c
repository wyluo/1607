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
#include "mcpp_common.h"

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
    /* Fixed-size commands are exactly sizeof(MCPP_RPC_T) long; DATA commands
     * append a variable-length payload after the header. */
    if (len >= sizeof(MCPP_RPC_T) && data != NULL &&
        ((const MCPP_RPC_T *)data)->cmd_flag == MCPP_RPC_CMD_FLAG) {
        return true;
    }
    return false;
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

int32_t mcpp_cmd_init(void)
{
    mcpp_cmd_lock_init();
    mcpp_mcx_setup();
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
 * For cross-core requests, response_ctx is an opaque mcx handle and this calls
 * mcx_respond(). For same-core OPEN/CLOSE/SET_CFG requests, response_ctx is a
 * pool-backed mcpp_srv_completion_t whose semaphore is released here to unblock
 * the caller waiting in _put_os_message_to_srv_thread(). NULL is a no-op (e.g.
 * same-core CTRL which stays async). */
void mcpp_cmd_respond_async(void *response_ctx)
{
    if (response_ctx == NULL) {
        return;
    }
#ifdef RTOS
    mcpp_srv_completion_t *comp = (mcpp_srv_completion_t *)response_ctx;
    if (comp->magic == MCPP_SRV_COMPLETION_MAGIC) {
        osSemaphoreRelease(comp->sem);
        return;
    }
#endif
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
 * scanning every possible peer.
 *
 * This is the last readiness step of DSP-side mcpp init (called at the end of
 * mcpp_srv_open): mcpp_cmd_register_recv sends REG_NOTIFY to the master, which
 * is what the master-side presence gate waits on before sending any request.
 * Until REG_NOTIFY fires the master holds back every mcpp request, so hooking
 * up here guarantees a dispatched request finds both mcpp handlers registered
 * and the reply channel open, instead of being echoed back as a fake success
 * while init is still running. Idempotent; hooked is only set after full
 * success so a failed attempt can be retried. */
void mcpp_cmd_dsp_recv_setup(void)
{
    static bool hooked = false;
    mcx_node_id_t  master;
    mcx_status_t   st = MCX_OK;
    mcx_endpoint_t ep;

    if (hooked) {
        return;
    }

    master = mcx_get_master_node();
    ep = mcx_endpoint_get(master, mcpp_get_mcx_type(), &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] endpoint_get master node:%d fail st:%d", __func__, master, st);
        return;
    }

    /* Open the reply channel BEFORE registering: once REG_NOTIFY goes out the
     * master may dispatch a request immediately, and every response then needs
     * the channel already inited. On a DSP node mcx_open only marks the reply
     * channel inited (it does not call mcx_node_open), so this also keeps the
     * first mcx_respond towards the master from being dropped as NOT_INIT. */
    mcx_open(ep, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] open master node:%d fail st:%d", __func__, master, st);
        return;
    }

    mcpp_cmd_register_recv(ep);
    hooked = true;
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

int32_t mcpp_cmd_send_rpc_data(MCPP_RPC_T *rpc_cfg, uint8_t *ptr, uint16_t info_len, APP_MCPP_CORE_T core)
{
    if (mcpp_target_core_is_coprocessor(core)) {
        return -1;
    }

    uint32_t msg_len = sizeof(MCPP_RPC_T) + info_len;

    if (core == g_mcpp_core) {
        /* Same-core: build the same [header][data] layout from the mcx heap and
         * dispatch directly; the buffer only has to outlive the handler call. */
        uint8_t *msg_buf = mcx_heap_malloc(msg_len);
        if (msg_buf == NULL) {
            MCPP_LOG_I("[%s] alloc %d fail, mcx heap free:%d", __func__, msg_len, mcx_heap_get_free_size());
            return -1;
        }

        memcpy(msg_buf, rpc_cfg, sizeof(MCPP_RPC_T));
        if (info_len > 0) {
            memcpy(msg_buf + sizeof(MCPP_RPC_T), ptr, info_len);
        }
        mcpp_no_rsp_cmd_received_handler(msg_buf, (uint16_t)msg_len);
        mcx_heap_free(msg_buf);
        return 0;
    }

    /* Cross-core: allocate an exact-size mcx message (zero-copy payload) and
     * send it. mcpp owns the buffer, so free it after mcx_msg_send returns. */
    mcx_node_id_t node = mcpp_core_to_mcx_node(core);
    if (node == MCX_NODE_NULL) {
        MCPP_LOG_I("[%s] invalid core:%d", __func__, core);
        return -1;
    }

    mcx_status_t st = MCX_OK;
    mcx_message_t *msg = mcx_msg_alloc(mcpp_get_mcx_type(), node, msg_len, 0);
    if (msg == NULL) {
        MCPP_LOG_I("[%s] msg alloc %d fail, mcx heap free:%d", __func__, msg_len, mcx_heap_get_free_size());
        return -1;
    }

    uint8_t *payload = mcx_msg_payload_ptr(msg);
    memcpy(payload, rpc_cfg, sizeof(MCPP_RPC_T));
    if (info_len > 0) {
        memcpy(payload + sizeof(MCPP_RPC_T), ptr, info_len);
    }
    mcx_msg_send(msg, &st);
    if (st != MCX_OK) {
        MCPP_LOG_I("[%s] send fail cmd:%d, st:%d", __func__, rpc_cfg->cmd, st);
    }
    mcx_msg_free(msg);

    return (st == MCX_OK) ? 0 : -1;
}
