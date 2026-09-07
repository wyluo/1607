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
#if defined(APP_MCPP_M55_CP_SUBSYS)
#include "mcu_dsp_m55_app.h"
#endif

const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_CP_SUBSYS;

extern const MCPP_CMD_CFG_T *g_mcpp_cmd_cfg[APP_MCPP_CORE_QTY];

#ifdef APP_MCPP_M55_CP_SUBSYS
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_m55_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCPP_NO_RSP,
};
#endif

void mcpp_load_core_cmd_cfg(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS
    g_mcpp_cmd_cfg[APP_MCPP_CORE_M55] = &g_mcpp_cmd_m55_cfg;
#endif
}

#ifdef APP_MCPP_BTH_CP_SUBSYS_NO_RTOS
#include "cp_subsys.h"
static int mcpp_bth_cp_subsys_tx_data(const void *data, uint32_t len)
{
    return cp_subsys_send(data, len);
}
#endif

bool server_core_is_opened(APP_MCPP_CORE_T server)
{
    ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    return false;
}

bool server_core_is_running(APP_MCPP_CORE_T server)
{
    return server_core_is_opened(server);
}

int32_t mcpp_core_open(APP_MCPP_CORE_T server)
{
    ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    return 0;
}

int32_t mcpp_core_close(APP_MCPP_CORE_T server)
{
    ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    return 0;
}

bool mcpp_target_core_is_baremetal(APP_MCPP_CORE_T tar_core)
{
#ifdef APP_MCPP_BTH_CP_SUBSYS_NO_RTOS
    if (tar_core == APP_MCPP_CORE_BTH){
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
#ifdef APP_MCPP_BTH_CP_SUBSYS_NO_RTOS
    if (tar_core == APP_MCPP_CORE_BTH){
        ret = mcpp_bth_cp_subsys_tx_data(data, len);
    } else
#endif
    {
        return ret;
    }
}

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server)
{
    return false;
}
