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
#include "cmsis_os.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "app_rpc_api.h"
#include "mcx_corebridge_node.h"
#include "mcx_corebridge_transport.h"
#if defined(MCX_COREBRIDGE_M55_HIFI)
#include "mcu_dsp_hifi4_app.h"
#endif
#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS)
#include "mcu_dsp_m55_app.h"
#endif
#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS1)
#include "mcu_dsp_m55c1_app.h"
#endif
#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS2)
#include "mcu_dsp_m55c2_app.h"
#endif

extern const mcx_corebridge_transport_cmd_cfg_t *g_corebridge_cmd_cfg[MCX_NODE_QTY];

#ifdef MCX_COREBRIDGE_BTH_M55
#include "app_dsp_m55.h"
/*****************************BTH to M55*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_bth_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCX_NO_RSP,
};
#endif

#ifdef MCX_COREBRIDGE_M55_HIFI
#include "rpc_m55_dsp.h"
/*****************************M55 to HIFI*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_hifi_cfg = {
    .core        = APP_RPC_CORE_DSP_M55,

    .rsp_cmd     = M55_DSP_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = M55_DSP_TASK_CMD_MCX_NO_RSP,
};
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_cp_subsys_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCX_NO_RSP,
};
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_cp_subsys1_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS1,

    .rsp_cmd     = MCU_DSP_M55C1_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C1_TASK_CMD_MCX_NO_RSP,
};
#endif

#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS2*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_cp_subsys2_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS2,

    .rsp_cmd     = MCU_DSP_M55C2_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C2_TASK_CMD_MCX_NO_RSP,
};
#endif

void mcx_corebridge_load_cmd_cfg(void)
{
#ifdef MCX_COREBRIDGE_BTH_M55
    g_corebridge_cmd_cfg[MCX_NODE_BTH] = &g_corebridge_cmd_bth_cfg;
#endif
#ifdef MCX_COREBRIDGE_M55_HIFI
    g_corebridge_cmd_cfg[MCX_NODE_HIFI] = &g_corebridge_cmd_hifi_cfg;
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
    g_corebridge_cmd_cfg[MCX_NODE_CP_SUBSYS] = &g_corebridge_cmd_cp_subsys_cfg;
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    g_corebridge_cmd_cfg[MCX_NODE_CP_SUBSYS1] = &g_corebridge_cmd_cp_subsys1_cfg;
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
    g_corebridge_cmd_cfg[MCX_NODE_CP_SUBSYS2] = &g_corebridge_cmd_cp_subsys2_cfg;
#endif
}

#ifdef MCX_COREBRIDGE_M55_HIFI
static void mcx_corebridge_node_hifi_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_HIFI4_USER_MCX);
}

static void mcx_corebridge_node_hifi_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_HIFI4_USER_MCX);
}

static bool mcx_corebridge_node_hifi_inited(void)
{
    return app_dsp_hifi4_is_running();
}
#endif

#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
static void mcx_corebridge_node_cp_subsys_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_M55_USER_MCX);
}

static bool mcx_corebridge_node_cp_subsys_inited(void)
{
    return app_dsp_m55_is_running();
}

static void mcx_corebridge_node_cp_subsys_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_M55_USER_MCX);
}
#endif

#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
static void mcx_corebridge_node_cp_subsys1_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_M55C1_USER_MCX);
}

static bool mcx_corebridge_node_cp_subsys1_inited(void)
{
    return app_dsp_m55c1_is_running();
}

static void mcx_corebridge_node_cp_subsys1_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_M55C1_USER_MCX);
}
#endif

#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
static void mcx_corebridge_node_cp_subsys2_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_M55C2_USER_MCX);
}

static bool mcx_corebridge_node_cp_subsys2_inited(void)
{
    return app_dsp_m55c2_is_running();
}

static void mcx_corebridge_node_cp_subsys2_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_M55C2_USER_MCX);
}
#endif

bool mcx_corebridge_node_is_opened(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        return mcx_corebridge_node_hifi_inited();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        return mcx_corebridge_node_cp_subsys_inited();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        return mcx_corebridge_node_cp_subsys1_inited();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        return mcx_corebridge_node_cp_subsys2_inited();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return false;
}

bool mcx_corebridge_node_is_running(mcx_node_id_t node)
{
    // Because of all node's registration init mechanism,
    // Always return false to ensure that xxx_init is called
#ifdef MCX_COREBRIDGE_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        return false;
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS){
        return false;
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1){
        return false;
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2){
        return false;
    } else
#endif
    {
        return mcx_corebridge_node_is_opened(node);
    }
}

mcx_status_t mcx_corebridge_node_open(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_corebridge_node_hifi_init();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        mcx_corebridge_node_cp_subsys_init();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        mcx_corebridge_node_cp_subsys1_init();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        mcx_corebridge_node_cp_subsys2_init();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return MCX_OK;
}

mcx_status_t mcx_corebridge_node_close(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_M55_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_corebridge_node_hifi_deinit();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS
    if (node == MCX_NODE_CP_SUBSYS) {
        mcx_corebridge_node_cp_subsys_deinit();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    if (node == MCX_NODE_CP_SUBSYS1) {
        mcx_corebridge_node_cp_subsys1_deinit();
    } else
#endif
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS2
    if (node == MCX_NODE_CP_SUBSYS2) {
        mcx_corebridge_node_cp_subsys2_deinit();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return MCX_OK;
}
