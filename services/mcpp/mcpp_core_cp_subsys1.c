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
#include "mcpp_cmd.h"
#include "app_rpc_api.h"
#include "mcpp_core.h"
#if defined(APP_MCPP_M55_CP_SUBSYS1)
#include "mcu_dsp_m55_app.h"
#endif

const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_CP_SUBSYS1;

extern const MCPP_CMD_CFG_T *g_mcpp_cmd_cfg[APP_MCPP_CORE_QTY];

#ifdef APP_MCPP_M55_CP_SUBSYS1
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_cp_subsys1_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS1,

    .rsp_cmd     = MCU_DSP_M55C1_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C1_TASK_CMD_MCPP_NO_RSP,
};
#endif

void mcpp_load_core_cmd_cfg(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1
    g_mcpp_cmd_cfg[APP_MCPP_CORE_M55] = &g_mcpp_cmd_cp_subsys1_cfg;
#endif
}

#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
#include "cp_subsys1.h"
static int mcpp_m55_cp_subsys1_tx_data(const void *data, uint32_t len)
{
    return cp_subsys1_send(data, len);
}
#endif

bool mcpp_target_core_is_baremetal(APP_MCPP_CORE_T tar_core)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    if (tar_core == APP_MCPP_CORE_M55){
        return true;
    } else
#endif
    {
        return false;
    }
}

int32_t mcpp_core_baremetal_send_data(APP_MCPP_CORE_T tar_core, void *data, uint32_t len)
{
    int ret = 0;
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    if (tar_core == APP_MCPP_CORE_M55){
        ret = mcpp_m55_cp_subsys1_tx_data(data, len);
    } else
#endif
    {
        ASSERT(0, "[%s]:dsp_server:%d is error", __func__, tar_core);
    }
    return ret;
}

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server)
{
    return false;
}
