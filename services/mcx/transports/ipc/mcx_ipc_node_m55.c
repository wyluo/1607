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
#include "plat_types.h"
#include "mcx_ipc_node.h"
#include "mcx_ipc_transport.h"

#if defined(MCX_IPC_M55_HIFI)
#include "mcu_dsp_hifi4_app.h"
#include "dsp_hifi4_ipc.h"
#endif
#if defined(MCX_IPC_M55_CP_SUBSYS1)
#include "cp_subsys1.h"
#endif
#if defined(MCX_IPC_M55_CP_SUBSYS2)
#include "cp_subsys2.h"
#endif

#ifdef MCX_IPC_M55_HIFI
static void mcx_ipc_node_hifi_init(void)
{
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_MCX);
}

static void mcx_ipc_node_hifi_deinit(void)
{
    app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_MCX);
}

static bool mcx_ipc_node_hifi_inited(void)
{
    return app_dsp_hifi4_is_running();
}
#endif

#ifdef MCX_IPC_M55_CP_SUBSYS1
static void mcx_ipc_node_cp_subsys1_init(void)
{
    int ret = 0;
    ret = cp_subsys1_open(mcx_ipc_received_handler, mcx_ipc_send_done_handler);
    ASSERT(ret == 0, "[%s]: cp_subsys1_open failed, ret=%d", __func__, ret);
}

static void mcx_ipc_node_cp_subsys1_deinit(void)
{
    cp_subsys1_close();
}

static bool mcx_ipc_node_cp_subsys1_inited(void)
{
    return cp_subsys1_opened();
}
#endif

#ifdef MCX_IPC_M55_CP_SUBSYS2
static void mcx_ipc_node_cp_subsys2_init(void)
{
    int ret = 0;
    ret = cp_subsys2_open(mcx_ipc_received_handler, mcx_ipc_send_done_handler);
    ASSERT(ret == 0, "[%s]: cp_subsys2_open failed, ret=%d", __func__, ret);
}

static void mcx_ipc_node_cp_subsys2_deinit(void)
{
    cp_subsys2_close();
}

static bool mcx_ipc_node_cp_subsys2_inited(void)
{
    return cp_subsys2_opened();
}
#endif

bool mcx_ipc_node_is_opened(mcx_node_id_t node)
{
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        return mcx_ipc_node_hifi_inited();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        return mcx_ipc_node_cp_subsys1_inited();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        return mcx_ipc_node_cp_subsys2_inited();
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return false;
}

bool mcx_ipc_node_is_running(mcx_node_id_t node)
{
    // Because of HIFI, CP_SUBSYS1 and CP_SUBSYS2's registration init mechanism,
    // Always return false to ensure that xxx_init is called
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        return false;
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        return false;
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        return false;
    } else
#endif
    {
        return mcx_ipc_node_is_opened(node);
    }
}

mcx_status_t mcx_ipc_node_open(mcx_node_id_t node)
{
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_ipc_node_hifi_init();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        mcx_ipc_node_cp_subsys1_init();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        mcx_ipc_node_cp_subsys2_init();
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return MCX_OK;
}

mcx_status_t mcx_ipc_node_close(mcx_node_id_t node)
{
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_ipc_node_hifi_deinit();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        mcx_ipc_node_cp_subsys1_deinit();
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        mcx_ipc_node_cp_subsys2_deinit();
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return MCX_OK;
}

int mcx_ipc_node_send(mcx_node_id_t node, uint8_t *data, uint32_t len)
{
    int ret = 0;
#ifdef MCX_IPC_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        ret = dsp_hifi4_send(data, len);
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        ret = cp_subsys1_send(data, len);
    } else
#endif
#ifdef MCX_IPC_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        ret = cp_subsys2_send(data, len);
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return ret;
}
