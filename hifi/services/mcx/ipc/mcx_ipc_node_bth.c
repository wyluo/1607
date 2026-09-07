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
#include "cmsis.h"
#include "plat_types.h"
#include "mcx_ipc_node.h"
#include "mcx_ipc_transport.h"

#if defined(MCX_IPC_BTH_HIFI)
#include "mcu_dsp_hifi4_app.h"
#include "dsp_hifi4_ipc.h"
#endif
#if defined(MCX_IPC_BTH_CP_SUBSYS)
#include "cp_subsys.h"
#endif

#ifdef MCX_IPC_BTH_HIFI
#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
#include "rx_dsp_hifi4_trc.h"
#endif

static unsigned int mcx_ipc_hifi_received_handler(const void *data, unsigned int len)
{
#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
    if (dsp_hifi4_trace_rx_handler(data, len)) {
        return len;
    }
#endif

    return mcx_ipc_received_handler(data, len);
}

static void mcx_ipc_hifi_send_done_handler(const void *data, unsigned int len)
{
    mcx_ipc_send_done_handler(data, len);
}

static void mcx_ipc_node_hifi_init(void)
{
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_MCX);
    dsp_hifi4_ipc_open(mcx_ipc_hifi_received_handler, mcx_ipc_hifi_send_done_handler);
}

static void mcx_ipc_node_hifi_deinit(void)
{
    dsp_hifi4_ipc_close();
    app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_MCX);
}

static bool mcx_ipc_node_hifi_inited(void)
{
    return dsp_hifi4_ipc_opened();
}
#endif


#ifdef MCX_IPC_BTH_CP_SUBSYS
static void mcx_ipc_node_cp_subsys_init(void)
{
    int ret = 0;
    ret = cp_subsys_open(mcx_ipc_received_handler, mcx_ipc_send_done_handler);
    ASSERT(ret == 0, "[%s]: cp_subsys_open failed, ret=%d", __func__, ret);
}

static void mcx_ipc_node_cp_subsys_deinit(void)
{
    cp_subsys_close();
}

static bool mcx_ipc_node_cp_subsys_inited(void)
{
    return cp_subsys_opened();
}
#endif

mcx_status_t mcx_ipc_node_open(mcx_node_id_t node)
{
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_ipc_node_hifi_init();
    } else
#endif
#ifdef MCX_IPC_BTH_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        mcx_ipc_node_cp_subsys_init();
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return MCX_OK;
}

bool mcx_ipc_node_is_opened(mcx_node_id_t node)
{
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        return mcx_ipc_node_hifi_inited();
    } else
#endif
#ifdef MCX_IPC_BTH_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        return mcx_ipc_node_cp_subsys_inited();
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return false;
}

bool mcx_ipc_node_is_running(mcx_node_id_t node)
{
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        return false;
    } else
#endif
    {
        return mcx_ipc_node_is_opened(node);
    }
}

mcx_status_t mcx_ipc_node_close(mcx_node_id_t node)
{
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_ipc_node_hifi_deinit();
    } else
#endif
#ifdef MCX_IPC_BTH_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        mcx_ipc_node_cp_subsys_deinit();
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
#ifdef MCX_IPC_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        ret = dsp_hifi4_send(data, len);
    } else
#endif
#ifdef MCX_IPC_BTH_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        ret = cp_subsys_send(data, len);
    } else
#endif
    {
        ASSERT(0, "[%s]:node:%d is error", __func__, node);
    }
    return ret;
}

