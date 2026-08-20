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

#if defined(MCX_COREBRIDGE_BTH_M55)
#include "mcu_dsp_m55_app.h"
#endif
#if defined(MCX_COREBRIDGE_BTH_HIFI)
#include "mcu_dsp_hifi4_app.h"
#include "dsp_hifi4_ipc.h"
#endif
#if defined(MCX_COREBRIDGE_BTH_SENS)
#include "mcu_sensor_hub_app.h"
#endif

extern const mcx_corebridge_transport_cmd_cfg_t *g_corebridge_cmd_cfg[MCX_NODE_QTY];

#ifdef MCX_COREBRIDGE_BTH_M55
#include "app_dsp_m55.h"
/*****************************BTH to M55*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_m55_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCX_NO_RSP,
};
#endif

#ifdef MCX_COREBRIDGE_BTH_HIFI
#include "rpc_bth_dsp.h"
/*****************************BTH to HIFI*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_hifi_cfg = {
    .core        = APP_RPC_CORE_BTH_DSP,

    .rsp_cmd     = BTH_DSP_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = BTH_DSP_TASK_CMD_MCX_NO_RSP,
};
#endif

#ifdef MCX_COREBRIDGE_BTH_SENS
#include "app_sensor_hub.h"
/*****************************BTH to SENS*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_sens_cfg = {
    .core        = APP_RPC_CORE_MCU_SENSOR,

    .rsp_cmd     = BTH_SENS_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = BTH_SENS_TASK_CMD_MCX_NO_RSP,
};
#endif

void mcx_corebridge_load_cmd_cfg(void)
{
#ifdef MCX_COREBRIDGE_BTH_M55
    g_corebridge_cmd_cfg[MCX_NODE_M55] = &g_corebridge_cmd_m55_cfg;
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
    g_corebridge_cmd_cfg[MCX_NODE_HIFI] = &g_corebridge_cmd_hifi_cfg;
#endif
#ifdef MCX_COREBRIDGE_BTH_SENS
    g_corebridge_cmd_cfg[MCX_NODE_SENS] = &g_corebridge_cmd_sens_cfg;
#endif
}

#ifdef MCX_COREBRIDGE_BTH_M55
static void mcx_corebridge_node_m55_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_M55_USER_MCX);
}

static void mcx_corebridge_node_m55_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_M55_USER_MCX);
}
#endif

#ifdef MCX_COREBRIDGE_BTH_HIFI
static void mcx_corebridge_node_hifi_init(void)
{
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_MCX);
}

static void mcx_corebridge_node_hifi_deinit(void)
{
    app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_MCX);
}

static bool mcx_corebridge_node_hifi_inited(void)
{
    return app_dsp_hifi4_is_running();
}
#endif

#ifdef MCX_COREBRIDGE_BTH_SENS
static void mcx_corebridge_node_sensor_hub_init(void)
{
    app_sensor_hub_init();
}

static void mcx_corebridge_node_sensor_hub_deinit(void)
{
    app_sensor_hub_deinit();
}
#endif

mcx_status_t mcx_corebridge_node_open(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_BTH_M55
    if (node == MCX_NODE_M55){
        mcx_corebridge_node_m55_init();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_corebridge_node_hifi_init();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_SENS
    if (node == MCX_NODE_SENS) {
        mcx_corebridge_node_sensor_hub_init();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return MCX_OK;
}

bool mcx_corebridge_node_is_opened(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_BTH_M55
    if (node == MCX_NODE_M55){
        return app_dsp_m55_is_running();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        return mcx_corebridge_node_hifi_inited();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_SENS
    if (node == MCX_NODE_SENS) {
        return app_sensor_hub_is_inited();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return false;
}

bool mcx_corebridge_node_is_running(mcx_node_id_t node)
{
    // Because of M55 and HIFI4's registration init mechanism,
    // Always return false to ensure that app_dsp_m55_init is called
#ifdef MCX_COREBRIDGE_BTH_M55
    if (node == MCX_NODE_M55){
        return false;
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        return false;
    } else
#endif
    {
        return mcx_corebridge_node_is_opened(node);
    }
}

mcx_status_t mcx_corebridge_node_close(mcx_node_id_t node)
{
#ifdef MCX_COREBRIDGE_BTH_M55
    if (node == MCX_NODE_M55){
        mcx_corebridge_node_m55_deinit();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_HIFI
    if (node == MCX_NODE_HIFI) {
        mcx_corebridge_node_hifi_deinit();
    } else
#endif
#ifdef MCX_COREBRIDGE_BTH_SENS
    if (node == MCX_NODE_SENS) {
        mcx_corebridge_node_sensor_hub_deinit();
    } else
#endif
    {
        ASSERT(0, "[%s]: node %d is error", __func__, node);
    }
    return MCX_OK;
}
