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
#include "plat_types.h"
#include "hal_trace.h"
#include "anc_assist_cmd.h"
#include "app_anc_assist_comm.h"
#include "app_anc_assist_cfg.h"

APP_ANC_ASSIST_CORE_T g_anc_assist_core = ANC_ASSIST_MAIN_CORE;

#if defined(ANC_ASSIST_ALGO_ON_DSP) || defined(ANC_ASSIST_DSP)

#include "mcx.h"

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
#define MCX_TYPE_NAME_ANC_ASSIST "anc_assist"
static mcx_type_t anc_assist_type = 0;
#endif

#define ANC_ASSIST_CMD_SIGNAL_TIMEROUT_MS (1000)

static anc_assist_rpc_cmd_handler_t app_anc_assist_cmd_received_client_handler = NULL;
static anc_assist_rpc_cmd_handler_t app_anc_assist_cmd_received_server_handler = NULL;

static void *g_pending_response_ctx_for_mailbox = NULL;

static int32_t anc_assist_cmd_received_handler(uint8_t *ptr, uint16_t len)
{
    if (app_anc_assist_cmd_received_client_handler) {
        return app_anc_assist_cmd_received_client_handler(ptr, len);
    }

    if (app_anc_assist_cmd_received_server_handler) {
        return app_anc_assist_cmd_received_server_handler(ptr, len);
    }

    ANC_ASSIST_LOG_I("[%s]: cmd_received_handler is NULL!", __func__);
    return -1;
}

void anc_assist_cmd_received_client_cb_register(anc_assist_rpc_cmd_handler_t handler)
{
    app_anc_assist_cmd_received_client_handler = handler;
}

void anc_assist_cmd_received_server_cb_register(anc_assist_rpc_cmd_handler_t handler)
{
    app_anc_assist_cmd_received_server_handler = handler;
}

static void anc_assist_mcx_recv_send_cb(void *buf, uint32_t len)
{
    ANC_ASSIST_LOG_D("[%s] len=%d", __func__, len);
    int32_t ret = anc_assist_cmd_received_handler((uint8_t *)buf, (uint16_t)len);
    ASSERT(ret != -1, "%s recv_send cmd error", __func__);
}

static void anc_assist_mcx_recv_request_cb(void *response_ctx, void *buf, uint32_t len)
{
    ANC_ASSIST_LOG_D("[%s] len=%d", __func__, len);
    g_pending_response_ctx_for_mailbox = response_ctx;
    int32_t ret = anc_assist_cmd_received_handler((uint8_t *)buf, (uint16_t)len);
    ASSERT(ret != -1, "%s recv_request cmd error", __func__);
}

void *anc_assist_cmd_take_response_ctx(void)
{
    void *ctx = g_pending_response_ctx_for_mailbox;
    g_pending_response_ctx_for_mailbox = NULL;
    return ctx;
}

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
static void anc_assist_register_mcx_callbacks(mcx_endpoint_t ep)
{
    mcx_status_t status;

    mcx_recv_send_register(ep, anc_assist_mcx_recv_send_cb, &status);
    ASSERT(status == MCX_OK, "[%s] register send cb failed: ep=%d, status=%d",
           __func__, ep, status);

    mcx_recv_request_register(ep, anc_assist_mcx_recv_request_cb, &status);
    ASSERT(status == MCX_OK, "[%s] register request cb failed: ep=%d, status=%d",
           __func__, ep, status);
}
#else
static void anc_assist_register_mcx_callbacks(APP_ANC_ASSIST_CORE_T peer_core)
{
    mcx_status_t status;

    status = mcx_register_rece_send_callback(MCX_TYPE_VOICE_ASSIST,
                                               (mcx_node_id_t)peer_core,
                                               anc_assist_mcx_recv_send_cb);
    ASSERT(status == MCX_OK, "[%s] register send cb failed: peer=%d, status=%d",
           __func__, peer_core, status);

    status = mcx_register_rece_request_callback(MCX_TYPE_VOICE_ASSIST,
                                                  (mcx_node_id_t)peer_core,
                                                  anc_assist_mcx_recv_request_cb);
    ASSERT(status == MCX_OK, "[%s] register request cb failed: peer=%d, status=%d",
           __func__, peer_core, status);
}
#endif

int32_t anc_assist_cmd_init(void)
{
    g_anc_assist_core = (APP_ANC_ASSIST_CORE_T)g_mcx_node;

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_status_t status = MCX_OK;
    mcx_type_alloc(MCX_TYPE_NAME_ANC_ASSIST, &anc_assist_type, &status);
    if (status != MCX_OK) {
        TRACE(0, "%s, mcx_type_alloc failed: %d", __func__, status);
        return -1;
    }
#endif

    return 0;
}

int32_t anc_assist_cmd_deinit(void)
{
    return 0;
}

int32_t anc_assist_core_channel_open(APP_ANC_ASSIST_CORE_T peer_core)
{
    mcx_status_t status = MCX_OK;

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_endpoint_t ep = mcx_endpoint_get((mcx_node_id_t)peer_core, anc_assist_type, NULL);
    anc_assist_register_mcx_callbacks(ep);
    mcx_open(ep, &status);

    if (status != MCX_OK) {
        TRACE(0, "[%s] mcx_open failed: ep=%d, status=%d", __func__, ep, status);
        return -1;
    }
#else
    status = mcx_type_init(MCX_TYPE_VOICE_ASSIST, (mcx_node_id_t)peer_core);
    if (status != MCX_OK) {
        TRACE(0, "[%s] mcx_type_init failed: peer=%d, status=%d", __func__, peer_core, status);
        return -1;
    }

    anc_assist_register_mcx_callbacks(peer_core);
#endif

    TRACE(0, "[%s] peer_core=%d opened", __func__, peer_core);
    return 0;
}

int32_t anc_assist_core_channel_close(APP_ANC_ASSIST_CORE_T peer_core)
{
    mcx_status_t status = MCX_OK;

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_endpoint_t ep = mcx_endpoint_get((mcx_node_id_t)peer_core, anc_assist_type, NULL);
    mcx_recv_send_register(ep, NULL, NULL);
    mcx_recv_request_register(ep, NULL, NULL);
    mcx_close(ep, &status);

    if (status != MCX_OK) {
        TRACE(0, "[%s] mcx_close failed: ep=%d, status=%d", __func__, ep, status);
        return -1;
    }
#else
    status = mcx_type_deinit(MCX_TYPE_VOICE_ASSIST, (mcx_node_id_t)peer_core);
    if (status != MCX_OK) {
        TRACE(0, "[%s] mcx_type_deinit failed: peer=%d, status=%d", __func__, peer_core, status);
        return -1;
    }
#endif

    TRACE(0, "[%s] peer_core=%d closed", __func__, peer_core);
    return 0;
}

void anc_assist_send_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core)
{
    TRACE(0, "[%s] target_core=%d, g_core=%d", __func__, target_core, g_anc_assist_core);

    ANC_ASSIST_RPC_T *rpc_ptr = (ANC_ASSIST_RPC_T *)data;
    mcx_status_t status = MCX_OK;
    uint8_t resp_buf[4];
    uint32_t resp_len = sizeof(resp_buf);

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_endpoint_t ep = mcx_endpoint_get((mcx_node_id_t)target_core, anc_assist_type, NULL);
    mcx_request(ep, data, len, resp_buf, &resp_len, ANC_ASSIST_CMD_SIGNAL_TIMEROUT_MS, &status);
#else
    status = mcx_request(MCX_TYPE_VOICE_ASSIST,
                        (mcx_node_id_t)target_core,
                        data, len,
                        resp_buf, &resp_len,
                        ANC_ASSIST_CMD_SIGNAL_TIMEROUT_MS);
#endif

    ASSERT(status == MCX_OK, "[%s] mcx_request failed: cmd=%d, status=%d",
           __func__, rpc_ptr->cmd, status);
}

void anc_assist_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core)
{
    if (target_core == g_anc_assist_core) {
        ANC_ASSIST_LOG_D("[%s] local dispatch", __func__);
        int32_t ret = anc_assist_cmd_received_handler(data, len);
        ASSERT(ret != -1, "%s local cmd error", __func__);
        return;
    }

    mcx_status_t status = MCX_OK;

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_endpoint_t ep = mcx_endpoint_get((mcx_node_id_t)target_core, anc_assist_type, NULL);
    mcx_send(ep, data, len, &status);
#else
    status = mcx_send(MCX_TYPE_VOICE_ASSIST,
                        (mcx_node_id_t)target_core,
                        data, len);
#endif

    ASSERT(status == MCX_OK, "[%s] mcx_send failed: status=%d", __func__, status);
}

void anc_assist_cmd_ack(APP_ANC_ASSIST_CORE_T core_client, void *response_ctx)
{
    ANC_ASSIST_LOG_D("[%s]", __func__);

    ASSERT(response_ctx != NULL, "[%s] no pending response ctx", __func__);

    mcx_status_t status;

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_respond(response_ctx, NULL, 0, &status);
#else
    status = mcx_send_response(MCX_TYPE_VOICE_ASSIST,
                                    response_ctx,
                                    NULL, 0);
#endif

    ASSERT(status == MCX_OK, "[%s] mcx_respond failed: status=%d", __func__, status);
}

#else

void anc_assist_cmd_received_client_cb_register(anc_assist_rpc_cmd_handler_t handler)
{
    (void)handler;
}

void anc_assist_cmd_received_server_cb_register(anc_assist_rpc_cmd_handler_t handler)
{
    (void)handler;
}

int32_t anc_assist_cmd_init(void)
{
    return 0;
}

int32_t anc_assist_cmd_deinit(void)
{
    return 0;
}

int32_t anc_assist_core_channel_open(APP_ANC_ASSIST_CORE_T peer_core)
{
    (void)peer_core;
    return 0;
}

int32_t anc_assist_core_channel_close(APP_ANC_ASSIST_CORE_T peer_core)
{
    (void)peer_core;
    return 0;
}

void anc_assist_send_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core)
{
    (void)data;
    (void)len;
    (void)target_core;
}

void anc_assist_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_ANC_ASSIST_CORE_T target_core)
{
    (void)data;
    (void)len;
    (void)target_core;
}

void anc_assist_cmd_ack(APP_ANC_ASSIST_CORE_T core_client, void *response_ctx)
{
    (void)core_client;
}

#endif
