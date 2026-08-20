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
#include "cmsis.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "mcpp_cmd.h"
#include "mcpp_core.h"

const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_HIFI;

#ifdef RTOS
#include "cmsis_os.h"
#include "app_rpc.h"
extern const MCPP_CMD_CFG_T *g_mcpp_cmd_cfg[APP_MCPP_CORE_QTY];

#ifdef APP_MCPP_BTH_HIFI
#include "rpc_bth_dsp.h"
/*****************************BTH to HIFI*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_bth_cfg = {
    .core        = APP_RPC_CORE_BTH_DSP,

    .rsp_cmd     = BTH_DSP_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = BTH_DSP_TASK_CMD_MCPP_NO_RSP,
};
#endif

#ifdef APP_MCPP_M55_HIFI
#include "rpc_m55_dsp.h"
/*****************************M55 to HIFI*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_m55_cfg = {
    .core        = APP_RPC_CORE_DSP_M55,

    .rsp_cmd     = M55_DSP_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = M55_DSP_TASK_CMD_MCPP_NO_RSP,
};
#endif

void mcpp_load_core_cmd_cfg(void)
{
#ifdef APP_MCPP_BTH_HIFI
    g_mcpp_cmd_cfg[APP_MCPP_CORE_BTH] = &g_mcpp_cmd_bth_cfg;
#endif
#ifdef APP_MCPP_M55_HIFI
    g_mcpp_cmd_cfg[APP_MCPP_CORE_M55] = &g_mcpp_cmd_m55_cfg;
#endif
}
#else
#ifdef APP_MCPP_BTH_HIFI_NO_RTOS
#include "dsp_hifi4_ipc.h"
static int mcpp_bth_dsp_tx_data(const void *data, uint32_t len)
{
    return dsp_hifi4_send(data, len);
}
#endif
#endif

bool mcpp_target_core_is_baremetal(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_BTH_HIFI_NO_RTOS
    if (server == APP_MCPP_CORE_BTH){
        return true;
    } else
#endif
    {
        return false;
    }
}

int32_t mcpp_core_baremetal_send_data(APP_MCPP_CORE_T server, void *data, uint32_t len)
{
#ifdef APP_MCPP_BTH_HIFI_NO_RTOS
    if (server == APP_MCPP_CORE_BTH){
        mcpp_bth_dsp_tx_data(data, len);
    } else
#endif
    {
        ASSERT(0, "[%s]:target_core:%d is error", __func__, server);
    }
    return 0;
}

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server)
{
    return false;
}