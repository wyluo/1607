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
#include "app_rpc_api.h"
#include "mcx_corebridge_node.h"
#include "mcx_corebridge_transport.h"
#if defined(MCX_COREBRIDGE_M55_CP_SUBSYS1)
#include "mcu_dsp_m55_app.h"
#endif

extern const mcx_corebridge_transport_cmd_cfg_t *g_corebridge_cmd_cfg[MCX_NODE_QTY];

#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1*****************************/
static const mcx_corebridge_transport_cmd_cfg_t g_corebridge_cmd_m55_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS1,

    .rsp_cmd     = MCU_DSP_M55C1_TASK_CMD_MCX_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C1_TASK_CMD_MCX_NO_RSP,
};
#endif

void mcx_corebridge_load_cmd_cfg(void)
{
#ifdef MCX_COREBRIDGE_M55_CP_SUBSYS1
    g_corebridge_cmd_cfg[MCX_NODE_M55] = &g_corebridge_cmd_m55_cfg;
#endif
}

bool mcx_corebridge_node_is_opened(mcx_node_id_t node)
{
    ASSERT(0, "[%s]: node %d is error", __func__, node);
    return false;
}

bool mcx_corebridge_node_is_running(mcx_node_id_t node)
{
    return mcx_corebridge_node_is_opened(node);
}

mcx_status_t mcx_corebridge_node_open(mcx_node_id_t node)
{
    ASSERT(0, "[%s]: node %d is error", __func__, node);
    return MCX_ERR_NOT_FOUND;
}

mcx_status_t mcx_corebridge_node_close(mcx_node_id_t node)
{
    ASSERT(0, "[%s]: node %d is error", __func__, node);
    return MCX_ERR_NOT_FOUND;
}
