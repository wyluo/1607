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
#include "cmsis_os.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "app_rpc_api.h"
#include "mcpp_cmd.h"
#include "mcpp_core.h"
#if defined(APP_MCPP_M55_HIFI)
#include "mcu_dsp_hifi4_app.h"
#endif
#if defined(APP_MCPP_M55_CP_SUBSYS)
#include "mcu_dsp_m55_app.h"
#endif
#if defined(APP_MCPP_M55_CP_SUBSYS1)
#include "mcu_cross_core.h"
#include "mcu_dsp_m55c1_app.h"
#include "cp_subsys1.h"
#endif
#if defined(APP_MCPP_M55_CP_SUBSYS2)
#include "mcu_cross_core.h"
#include "mcu_dsp_m55c2_app.h"
#include "cp_subsys2.h"
#endif

const APP_MCPP_CORE_T g_mcpp_core = APP_MCPP_CORE_M55;

extern const MCPP_CMD_CFG_T *g_mcpp_cmd_cfg[APP_MCPP_CORE_QTY];

#ifdef APP_MCPP_BTH_M55
#include "app_dsp_m55.h"
/*****************************BTH to M55*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_bth_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCPP_NO_RSP,
};
#endif

#ifdef APP_MCPP_M55_HIFI
#include "rpc_m55_dsp.h"
/*****************************M55 to HIFI*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_hifi_cfg = {
    .core        = APP_RPC_CORE_DSP_M55,

    .rsp_cmd     = M55_DSP_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = M55_DSP_TASK_CMD_MCPP_NO_RSP,
};
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_cp_subsys_cfg = {
    .core        = APP_RPC_CORE_BTH_M55,

    .rsp_cmd     = MCU_DSP_M55_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55_TASK_CMD_MCPP_NO_RSP,
};
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_cp_subsys1_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS1,

    .rsp_cmd     = MCU_DSP_M55C1_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C1_TASK_CMD_MCPP_NO_RSP,
};
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS2*****************************/
static const MCPP_CMD_CFG_T g_mcpp_cmd_cp_subsys2_cfg = {
    .core        = APP_RPC_CORE_M55_CP_SUBSYS2,

    .rsp_cmd     = MCU_DSP_M55C2_TASK_CMD_MCPP_RSP,
    .no_rsp_cmd  = MCU_DSP_M55C2_TASK_CMD_MCPP_NO_RSP,
};
#endif

void mcpp_load_core_cmd_cfg(void)
{
#ifdef APP_MCPP_BTH_M55
    g_mcpp_cmd_cfg[APP_MCPP_CORE_BTH] = &g_mcpp_cmd_bth_cfg;
#endif
#ifdef APP_MCPP_M55_HIFI
    g_mcpp_cmd_cfg[APP_MCPP_CORE_HIFI] = &g_mcpp_cmd_hifi_cfg;
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS
    g_mcpp_cmd_cfg[APP_MCPP_CORE_CP_SUBSYS] = &g_mcpp_cmd_cp_subsys_cfg;
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
    g_mcpp_cmd_cfg[APP_MCPP_CORE_CP_SUBSYS1] = &g_mcpp_cmd_cp_subsys1_cfg;
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
    g_mcpp_cmd_cfg[APP_MCPP_CORE_CP_SUBSYS2] = &g_mcpp_cmd_cp_subsys2_cfg;
#endif
}

#ifdef APP_MCPP_M55_HIFI
void app_mcpp_task_hifi_process_done(void)
{
    TRACE(0, "[%s]", __func__);
}

static void mcpp_srv_core_hifi_init(void)
{
    app_dsp_hifi4_init(APP_DSP_HIFI4_USER_MCPP);
}

static void mcpp_srv_core_hifi_deinit(void)
{
    app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_MCPP);
}

static bool mcpp_srv_core_hifi_inited(void)
{
    return app_dsp_hifi4_is_running();
}
#endif

#ifdef APP_MCPP_M55_CP_SUBSYS
static void mcpp_srv_core_cp_subsys_init(void)
{
    app_cross_core_init(APP_CROSS_CORE_M55_USER_MCPP);
}

static bool mcpp_srv_core_cp_subsys_inited(void)
{
    return app_dsp_m55_is_running();
}

static void mcpp_srv_core_cp_subsys_deinit(void)
{
    app_cross_core_deinit(APP_CROSS_CORE_M55_USER_MCPP);
}
#endif

#ifdef APP_MCPP_M55_CP_SUBSYS1
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
static unsigned int mcpp_m55_cp_subsys1_rx_data_handler(const void *data, unsigned int len)
{
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_received_data_handler(data, len);
        return len;
    }

    return len;
}

static void mcpp_m55_cp_subsys1_tx_data_done_handler(const void* data, unsigned int len)
{
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_send_data_done_handler(data, len);
    }
}

static int mcpp_m55_cp_subsys1_tx_data(const void *data, uint32_t len)
{
    return cp_subsys1_send(data, len);
}
#endif

static void mcpp_srv_core_cp_subsys1_init(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    int ret = 0;
    ret = cp_subsys1_open(mcpp_m55_cp_subsys1_rx_data_handler, mcpp_m55_cp_subsys1_tx_data_done_handler);
    ASSERT(ret == 0, "[%s]: cp_subsys1_open failed, ret=%d", __func__, ret);
#else
    app_cross_core_init(APP_CROSS_CORE_M55C1_USER_MCPP);
#endif
}

static void mcpp_srv_core_cp_subsys1_deinit(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    cp_subsys1_close();
#else
    app_cross_core_deinit(APP_CROSS_CORE_M55C1_USER_MCPP);
#endif
}

static bool mcpp_srv_core_cp_subsys1_inited(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    return cp_subsys1_opened();
#else
    return app_dsp_m55c1_is_running();
#endif
}
#endif

#ifdef APP_MCPP_M55_CP_SUBSYS2
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
static unsigned int mcpp_m55_cp_subsys2_rx_data_handler(const void *data, unsigned int len)
{
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_received_data_handler(data, len);
        return len;
    }

    return len;
}

static void mcpp_m55_cp_subsys2_tx_data_done_handler(const void* data, unsigned int len)
{
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_send_data_done_handler(data, len);
    }
}

static int mcpp_m55_cp_subsys2_tx_data(const void *data, uint32_t len)
{
    return cp_subsys2_send(data, len);
}
#endif

static void mcpp_srv_core_cp_subsys2_init(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
    int ret = 0;
    ret = cp_subsys2_open(mcpp_m55_cp_subsys2_rx_data_handler, mcpp_m55_cp_subsys2_tx_data_done_handler);
    ASSERT(ret == 0, "[%s]: cp_subsys2_open failed, ret=%d", __func__, ret);
#else
    app_cross_core_init(APP_CROSS_CORE_M55C2_USER_MCPP);
#endif
}

static void mcpp_srv_core_cp_subsys2_deinit(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
    cp_subsys2_close();
#else
    app_cross_core_deinit(APP_CROSS_CORE_M55C2_USER_MCPP);
#endif
}

static bool mcpp_srv_core_cp_subsys2_inited(void)
{
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
    return cp_subsys2_opened();
#else
    return app_dsp_m55c2_is_running();
#endif
}
#endif

bool server_core_is_opened(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_M55_HIFI
    if (server == APP_MCPP_CORE_HIFI) {
        return mcpp_srv_core_hifi_inited();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS
    if (server == APP_MCPP_CORE_CP_SUBSYS) {
        return mcpp_srv_core_cp_subsys_inited();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
    if (server == APP_MCPP_CORE_CP_SUBSYS1) {
        return mcpp_srv_core_cp_subsys1_inited();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
    if (server == APP_MCPP_CORE_CP_SUBSYS2) {
        return mcpp_srv_core_cp_subsys2_inited();
    } else
#endif
    {
        ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    }
    return false;
}

bool server_core_is_running(APP_MCPP_CORE_T server)
{
    // Because of CP_SUBSYS's registration init mechanism,
    // Always return false to ensure that app_dsp_m55_init is called
#ifdef APP_MCPP_M55_CP_SUBSYS
    if (server == APP_MCPP_CORE_CP_SUBSYS){
        return false;
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
    if (server == APP_MCPP_CORE_CP_SUBSYS1) {
        return false;
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
    if (server == APP_MCPP_CORE_CP_SUBSYS2) {
        return false;
    } else
#endif
    {
        return server_core_is_opened(server);
    }
}

int32_t mcpp_core_open(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_M55_HIFI
    if (server == APP_MCPP_CORE_HIFI) {
        mcpp_srv_core_hifi_init();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS
    if (server == APP_MCPP_CORE_CP_SUBSYS) {
        mcpp_srv_core_cp_subsys_init();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
    if (server == APP_MCPP_CORE_CP_SUBSYS1) {
        mcpp_srv_core_cp_subsys1_init();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
    if (server == APP_MCPP_CORE_CP_SUBSYS2) {
        mcpp_srv_core_cp_subsys2_init();
    } else
#endif
    {
        ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    }
    return 0;
}

int32_t mcpp_core_close(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_M55_HIFI
    if (server == APP_MCPP_CORE_HIFI) {
        mcpp_srv_core_hifi_deinit();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS
    if (server == APP_MCPP_CORE_CP_SUBSYS) {
        mcpp_srv_core_cp_subsys_deinit();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS1
    if (server == APP_MCPP_CORE_CP_SUBSYS1) {
        mcpp_srv_core_cp_subsys1_deinit();
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2
    if (server == APP_MCPP_CORE_CP_SUBSYS2) {
        mcpp_srv_core_cp_subsys2_deinit();
    } else
#endif
    {
        ASSERT(0, "[%s]:dsp_server:%d is error", __func__, server);
    }
    return 0;
}

int boost_server_core_freq(APP_MCPP_CORE_T server)
{
    return 0;
}
int recover_server_core_freq(APP_MCPP_CORE_T server)
{
    return 0;
}

bool mcpp_target_core_is_baremetal(APP_MCPP_CORE_T server)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    if (server == APP_MCPP_CORE_CP_SUBSYS1){
        return true;
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
    if (server == APP_MCPP_CORE_CP_SUBSYS2){
        return true;
    } else
#endif
    {
        return false;
    }
}

int32_t mcpp_core_baremetal_send_data(APP_MCPP_CORE_T server, void *data, uint32_t len)
{
#ifdef APP_MCPP_M55_CP_SUBSYS1_NO_RTOS
    if (server == APP_MCPP_CORE_CP_SUBSYS1){
        return mcpp_m55_cp_subsys1_tx_data(data, len);
    } else
#endif
#ifdef APP_MCPP_M55_CP_SUBSYS2_NO_RTOS
    if (server == APP_MCPP_CORE_CP_SUBSYS2){
        return mcpp_m55_cp_subsys2_tx_data(data, len);
    } else
#endif
    {
        return 0;
    }
}

bool mcpp_target_core_is_coprocessor(APP_MCPP_CORE_T server)
{
    return false;
}
