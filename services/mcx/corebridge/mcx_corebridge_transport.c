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
#include "cmsis_os2.h"
#include "string.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "mcx_corebridge_transport.h"
#include "mcx_corebridge.h"
#include "mcx_utils.h"

#ifdef MCX_TARGET_NODE_HIFI
#include "app_rpc.h"
#else
#include "app_rpc_api.h"
#endif

extern const mcx_node_id_t g_mcx_node;
const mcx_corebridge_transport_cmd_cfg_t *g_corebridge_cmd_cfg[MCX_NODE_QTY] = {NULL};
static mcx_transport_recv_cb_t g_mcx_corebridge_recv_cb = NULL;
static osMutexId_t g_mcx_corebridge_mutex_id = NULL;

static const osMutexAttr_t mcxCorebridgeMutexAttr = {
    .name = "MCX_COREBRIDGE_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

static POSSIBLY_UNUSED inline void mcx_corebridge_lock(uint32_t timeout_ms)
{
    osMutexAcquire(g_mcx_corebridge_mutex_id, timeout_ms);
}

static POSSIBLY_UNUSED inline void mcx_corebridge_unlock(void)
{
    osMutexRelease(g_mcx_corebridge_mutex_id);
}

mcx_status_t mcx_corebridge_transport_init(void *config)
{
    MCX_LOG_I("%s, mcx corebridge transport v%d.%d.%d", MCX_COREBRIDGE_BRANCH,
              MCX_COREBRIDGE_VERSION_MAJOR, MCX_COREBRIDGE_VERSION_MINOR, MCX_COREBRIDGE_VERSION_PATCH);
    mcx_corebridge_load_cmd_cfg();
    if (g_mcx_corebridge_mutex_id == NULL) {
        g_mcx_corebridge_mutex_id = osMutexNew(&mcxCorebridgeMutexAttr);
        ASSERT(g_mcx_corebridge_mutex_id, "[%s]:mutex init error", __func__);
    }

    return MCX_OK;
}

mcx_status_t mcx_corebridge_transport_deinit(void)
{
    if (g_mcx_corebridge_mutex_id != NULL) {
        osMutexDelete(g_mcx_corebridge_mutex_id);
        g_mcx_corebridge_mutex_id = NULL;
    }

    g_mcx_corebridge_recv_cb = NULL;

    for (uint32_t i = 0; i < MCX_NODE_QTY; i++) {
        g_corebridge_cmd_cfg[i] = NULL;
    }

    return MCX_OK;
}

mcx_status_t mcx_corebridge_transport_register_recv_cb(mcx_transport_recv_cb_t recv_cb)
{
    g_mcx_corebridge_recv_cb = recv_cb;
    return MCX_OK;
}

uint32_t mcx_corebridge_transport_get_max_msg_size(void)
{
    return MCX_COREBRIDGE_MAX_MSG_SIZE;
}

const mcx_corebridge_transport_cmd_cfg_t *mcx_corebridge_get_cmd_cfg(mcx_node_id_t node)
{
    ASSERT(node < MCX_NODE_QTY, "[%s]:node %d out of range", __func__, node);
    const mcx_corebridge_transport_cmd_cfg_t *cmd_cfg = g_corebridge_cmd_cfg[node];
    ASSERT(cmd_cfg != NULL, "[%s]:node:%d error, g_mcx_node is %d", __func__, node, g_mcx_node);
    return cmd_cfg;
}

static void mcx_corebridge_transmit_rsp_handler(uint8_t* ptr, uint16_t len)
{
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);
    mcx_message_t *msg_ptr = (mcx_message_t *)ptr;
    const mcx_corebridge_transport_cmd_cfg_t *cmd_cfg = mcx_corebridge_get_cmd_cfg(msg_ptr->dst_node);
    app_rpc_send_data_waiting_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, ptr, len);
}

static void mcx_corebridge_transmit_no_rsp_handler(uint8_t* ptr, uint16_t len)
{
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);
    mcx_message_t *msg_ptr = (mcx_message_t *)ptr;
    const mcx_corebridge_transport_cmd_cfg_t *cmd_cfg = mcx_corebridge_get_cmd_cfg(msg_ptr->dst_node);
    app_rpc_send_data_no_rsp(cmd_cfg->core, cmd_cfg->no_rsp_cmd, ptr, len);
}

static void mcx_corebridge_rsp_received_handler(uint8_t *data, uint16_t len)
{
    if (!mcx_is_valid_message_buffer(data, len)) {
        MCX_LOG_E("[%s] invalid msg: len=%u magic=0x%x", __func__, len,
            (data != NULL && len >= sizeof(mcx_message_t)) ? ((mcx_message_t *)data)->magic : 0);
        return;
    }

    mcx_message_t *msg_ptr = (mcx_message_t *)data;

    ASSERT(g_mcx_corebridge_recv_cb, "[%s]:g_mcx_corebridge_recv_cb is NULL", __func__);
    g_mcx_corebridge_recv_cb(msg_ptr);
    const mcx_corebridge_transport_cmd_cfg_t *cmd_cfg = mcx_corebridge_get_cmd_cfg(msg_ptr->src_node);
    app_rpc_send_cmd_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, data, len);
}

static void mcx_corebridge_no_rsp_received_handler(uint8_t *data, uint16_t len)
{
    if (!mcx_is_valid_message_buffer(data, len)) {
        MCX_LOG_E("[%s] invalid msg: len=%u magic=0x%x", __func__, len,
            (data != NULL && len >= sizeof(mcx_message_t)) ? ((mcx_message_t *)data)->magic : 0);
        return;
    }

    mcx_message_t *msg_ptr = (mcx_message_t *)data;

    ASSERT(g_mcx_corebridge_recv_cb, "[%s]:g_mcx_corebridge_recv_cb is NULL", __func__);
    g_mcx_corebridge_recv_cb(msg_ptr);
}

mcx_status_t mcx_corebridge_transport_send(mcx_message_t *msg, uint32_t timeout_ms)
{
    ASSERT(msg != NULL, "[%s]:msg is NULL", __func__);
    const mcx_corebridge_transport_cmd_cfg_t *cmd_cfg = mcx_corebridge_get_cmd_cfg(msg->dst_node);
    app_rpc_send_cmd(cmd_cfg->core, cmd_cfg->no_rsp_cmd, (uint8_t *)msg,
        msg->payload_len + msg->extension_len + sizeof(mcx_message_t));

    return MCX_OK;
}

#if defined(MCX_COREBRIDGE_BTH_M55) || defined(MCX_COREBRIDGE_M55_CP_SUBSYS)
#include "app_dsp_m55.h"
/*****************************BTH to M55*****************************/
/*****************************M55 to CP_SUBSYS***********************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_MCX_RSP,
                                "MCU_DSP_M55_TASK_CMD_MCX_RSP",
                                mcx_corebridge_transmit_rsp_handler,
                                mcx_corebridge_rsp_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                NULL,
                                NULL,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_MCX_NO_RSP,
                                "MCU_DSP_M55_TASK_CMD_MCX_NO_RSP",
                                mcx_corebridge_transmit_no_rsp_handler,
                                mcx_corebridge_no_rsp_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS1)
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1***********************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C1_TASK_CMD_MCX_RSP,
                                "MCU_DSP_M55C1_TASK_CMD_MCX_RSP",
                                mcx_corebridge_transmit_rsp_handler,
                                mcx_corebridge_rsp_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                NULL,
                                NULL,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C1_TASK_CMD_MCX_NO_RSP,
                                "MCU_DSP_M55C1_TASK_CMD_MCX_NO_RSP",
                                mcx_corebridge_transmit_no_rsp_handler,
                                mcx_corebridge_no_rsp_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS2)
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS2***********************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C2_TASK_CMD_MCX_RSP,
                                "MCU_DSP_M55C2_TASK_CMD_MCX_RSP",
                                mcx_corebridge_transmit_rsp_handler,
                                mcx_corebridge_rsp_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                NULL,
                                NULL,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C2_TASK_CMD_MCX_NO_RSP,
                                "MCU_DSP_M55C2_TASK_CMD_MCX_NO_RSP",
                                mcx_corebridge_transmit_no_rsp_handler,
                                mcx_corebridge_no_rsp_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

#ifdef MCX_COREBRIDGE_BTH_HIFI
#include "rpc_bth_dsp.h"
/*****************************BTH to HIFI*****************************/
RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_MCX_RSP,
                            "BTH_DSP_TASK_CMD_MCX_RSP",
                            mcx_corebridge_transmit_rsp_handler,
                            mcx_corebridge_rsp_received_handler,
                            RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                            NULL,
                            NULL,
                            NULL);

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_MCX_NO_RSP,
                            "BTH_DSP_TASK_CMD_MCX_NO_RSP",
                            mcx_corebridge_transmit_no_rsp_handler,
                            mcx_corebridge_no_rsp_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);
#endif

#ifdef MCX_COREBRIDGE_M55_HIFI
#include "rpc_m55_dsp.h"
/*****************************M55 to HIFI*****************************/
RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_MCX_RSP,
                            "M55_DSP_TASK_CMD_MCX_RSP",
                            mcx_corebridge_transmit_rsp_handler,
                            mcx_corebridge_rsp_received_handler,
                            RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                            NULL,
                            NULL,
                            NULL);

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_MCX_NO_RSP,
                            "M55_DSP_TASK_CMD_MCX_NO_RSP",
                            mcx_corebridge_transmit_no_rsp_handler,
                            mcx_corebridge_no_rsp_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);
#endif

#ifdef MCX_COREBRIDGE_BTH_SENS
#include "app_sensor_hub.h"
/*****************************BTH to SENS*****************************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(BTH_SENS_TASK_CMD_MCX_RSP,
                                "BTH_SENS_TASK_CMD_MCX_RSP",
                                mcx_corebridge_transmit_rsp_handler,
                                mcx_corebridge_rsp_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                NULL,
                                NULL,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(BTH_SENS_TASK_CMD_MCX_NO_RSP,
                                "BTH_SENS_TASK_CMD_MCX_NO_RSP",
                                mcx_corebridge_transmit_no_rsp_handler,
                                mcx_corebridge_no_rsp_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

const mcx_transport_ops_t mcx_corebridge_transport_ops = {
    .init             = mcx_corebridge_transport_init,
    .deinit           = mcx_corebridge_transport_deinit,
    .send             = mcx_corebridge_transport_send,
    .register_recv_cb = mcx_corebridge_transport_register_recv_cb,
    .get_max_msg_size = mcx_corebridge_transport_get_max_msg_size,
};
