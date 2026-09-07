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
#include "string.h"
#include "plat_types.h"
#include "hal_timer.h"
#ifdef APP_MCPP_CLI_HIFI
#include "app_rpc.h"
#else
#include "app_rpc_api.h"
#endif
#include "mcpp_cmd.h"
#include "mcpp_core.h"

#define MCPP_CMD_SIGNAL_TIMEROUT_MS (1000)
#define MCPP_baremetal_DEFAULT_WAIT_RSP_TIMEOUT_MS (500)

const MCPP_CMD_CFG_T *g_mcpp_cmd_cfg[APP_MCPP_CORE_QTY] = {NULL};
static MCPP_RPC_T *g_baremetal_rpc_ptr = NULL;
mcpp_rpc_cmd_handler_t mcpp_rsp_done_handler = NULL;

mcpp_rpc_cmd_handler_t cmd_received_client_handler = NULL;
mcpp_rpc_cmd_handler_t cmd_received_server_handler = NULL;

const MCPP_CMD_CFG_T *mcpp_get_cmd_cfg(APP_MCPP_CORE_T core)
{
    const MCPP_CMD_CFG_T *cmd_cfg = g_mcpp_cmd_cfg[core];
    ASSERT(cmd_cfg != NULL, "[%s]:core:%d error, g_mcpp_core is %d", __func__, core, g_mcpp_core);
    return cmd_cfg;
}

static POSSIBLY_UNUSED void mcpp_cmd_wait_rsp_timeout(uint8_t* ptr, uint16_t len)
{
    MCPP_LOG_I("Warning %s", __func__);
}

static POSSIBLY_UNUSED void mcpp_cmd_rsp_received_handler(uint8_t* ptr, uint16_t len)
{
    if (mcpp_rsp_done_handler) {
        mcpp_rsp_done_handler(ptr, len);
    }
}

static POSSIBLY_UNUSED void mcpp_cmd_transmit_tx_done_handler(uint16_t cmdCode, uint8_t* ptr, uint16_t len)
{
    if (mcpp_rsp_done_handler) {
        MCPP_LOG_D("%s, cmdCode:%d", __func__, cmdCode);
        mcpp_rsp_done_handler(ptr, len);
    }
}

static POSSIBLY_UNUSED void mcpp_rpc_cmd_rsp_received_cb_register(mcpp_rpc_cmd_handler_t handler)
{
    mcpp_rsp_done_handler = handler;
}

static POSSIBLY_UNUSED int32_t mcpp_cmd_received_handler(uint8_t* ptr, uint16_t len)
{
    int32_t ret = -1;
    if (cmd_received_client_handler) {
        ret = cmd_received_client_handler(ptr, len);
    }

    if ((ret == -1) && cmd_received_server_handler) {
        ret = cmd_received_server_handler(ptr, len);
    }

    if (ret == -1) {
        MCPP_LOG_I("[%s]: ERROR, please check cmd and cmd handler", __func__);
    }

    return ret;
}

void mcpp_cmd_received_client_cb_register(mcpp_rpc_cmd_handler_t handler)
{
    cmd_received_client_handler = handler;
}

void mcpp_cmd_received_server_cb_register(mcpp_rpc_cmd_handler_t handler)
{
    cmd_received_server_handler = handler;
}

bool mcpp_check_rpc_cmd(const void *data, uint16_t len)
{
    if (len == sizeof(MCPP_RPC_T) || len == sizeof(MCPP_RPC_DATA_T)) {
        if (data != NULL && ((const MCPP_RPC_T *)data)->cmd_flag == MCPP_RPC_CMD_FLAG) {
            return true;
        } else {
            return false;
        }
    } else {
        return false;
    }
}

void mcpp_package_rpc_cmd(MCPP_RPC_T *rpc_ptr, const char *name,
                        APP_MCPP_STREAM_INDEX_T stream_index,
                        APP_MCPP_SERVER_CORE_INDEX_T server_index,
                        APP_MCPP_CORE_T core_client,
                        APP_MCPP_CORE_T core_server)
{
    rpc_ptr->name = name;
    rpc_ptr->cmd_flag = MCPP_RPC_CMD_FLAG;
    rpc_ptr->stream_index = stream_index;
    rpc_ptr->server_index = server_index;
    rpc_ptr->core_client = core_client;
    rpc_ptr->core_server = core_server;
}

static void mcpp_baremetal_set_cmd_null(MCPP_RPC_CMD_T *cmd)
{
    *cmd = MCPP_RPC_CMD_NULL;
}

static void mcpp_baremetal_send_data(uint8_t *data, uint16_t len, APP_MCPP_CORE_T tar_core, bool rsp_flag)
{
    int32_t wait_cnt = 0;
    int ret;

    MCPP_LOG_D("[%s]", __func__);

    ret = mcpp_core_baremetal_send_data(tar_core, data, len);
    ASSERT(ret == 0, "%s: Failed to send msg: %d", __func__, ret);

    while (rsp_flag) {
        MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;
        if (rpc_ptr->cmd == MCPP_RPC_CMD_NULL) {
            break;
        } else {
            hal_sys_timer_delay_us(10);
            if (wait_cnt++ > MCPP_baremetal_DEFAULT_WAIT_RSP_TIMEOUT_MS * 100) {    // 500ms
                ASSERT(0, "%s: server %d is hung", __func__, tar_core);
            }
        }
    }
}

void mcpp_baremetal_send_data_done_handler(const void *data, uint32_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    mcpp_cmd_rsp_received_handler(NULL, 0);
}

uint32_t mcpp_baremetal_received_data_handler(const void *data, uint32_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(data, len), "[%s] cmd len error:%d", __func__, len);

    g_baremetal_rpc_ptr = (MCPP_RPC_T *)data;
    int32_t ret = mcpp_cmd_received_handler((uint8_t *)g_baremetal_rpc_ptr, len);

    if (ret == 0) {
        mcpp_baremetal_set_cmd_null(&g_baremetal_rpc_ptr->cmd);
    }

    return len;
}

#ifdef RTOS
#include "cmsis_os.h"
osSemaphoreDef(mcpp_cmd_sema);
osSemaphoreId mcpp_cmd_sema_id = NULL;
static const osMutexAttr_t MCPP_Cmd_MutexAttr = {
    .name = "MCPP_CMD_MUTEX",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};
static osMutexId_t mcpp_cmd_mutex_id = NULL;
static void mcpp_cmd_mutex_lock(void)
{
    if (mcpp_cmd_mutex_id)
        osMutexAcquire(mcpp_cmd_mutex_id, osWaitForever);
}

static void mcpp_cmd_mutex_unlock(void)
{
    if (mcpp_cmd_mutex_id)
        osMutexRelease(mcpp_cmd_mutex_id);
}

static int32_t mcpp_cmd_lock_init(void)
{
    if (mcpp_cmd_sema_id == NULL) {
        mcpp_cmd_sema_id = osSemaphoreCreate(osSemaphore(mcpp_cmd_sema), 0);
        ASSERT(mcpp_cmd_sema_id, "create mcpp_cmd_sema_id fail!");
    }

    if (mcpp_cmd_mutex_id == NULL) {
        mcpp_cmd_mutex_id = osMutexNew(&MCPP_Cmd_MutexAttr);
        ASSERT(mcpp_cmd_mutex_id, "[%s]:mutex init error", __func__);
    }
    return 0;
}

static int32_t mcpp_cmd_lock_deinit(void)
{
    int32_t ret = 0;
    if(mcpp_cmd_sema_id) {
        ret = osSemaphoreDelete(mcpp_cmd_sema_id);
        mcpp_cmd_sema_id = NULL;
    }

    if (mcpp_cmd_mutex_id) {
        osMutexDelete(mcpp_cmd_mutex_id);
        mcpp_cmd_mutex_id = NULL;
    }
    return ret;
}

static int32_t mcpp_cmd_sema_wait_rsp_task(uint32_t timeout)
{
    int32_t ret = 0;
    if(mcpp_cmd_sema_id) {
        ret = osSemaphoreAcquire(mcpp_cmd_sema_id, timeout);
    }
    return ret;
}

static int32_t mcpp_cmd_task_process_done(uint8_t *ptr, uint16_t len)
{
    if(mcpp_cmd_sema_id) {
        osSemaphoreRelease(mcpp_cmd_sema_id);
    }
    return 0;
}

int32_t mcpp_cmd_init(void)
{
    mcpp_cmd_lock_init();
    mcpp_rpc_cmd_rsp_received_cb_register(mcpp_cmd_task_process_done);
    mcpp_load_core_cmd_cfg();
    return 0;
}

int32_t mcpp_cmd_deinit(void)
{
    int32_t ret = 0;
    ret = mcpp_cmd_lock_deinit();
    mcpp_rpc_cmd_rsp_received_cb_register(NULL);
    return ret;
}

static POSSIBLY_UNUSED void mcpp_rsp_cmd_transmit_handler(uint8_t* ptr, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);
    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)ptr;
    if (rpc_ptr->core_client == g_mcpp_core) {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(rpc_ptr->core_server);
        app_rpc_send_data_waiting_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, ptr, len);
    } else if (rpc_ptr->core_server == g_mcpp_core) {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(rpc_ptr->core_client);
        app_rpc_send_data_waiting_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, ptr, len);
    } else {
        ASSERT(false, "[%s]:core_client and core_server is wrong!", __func__);
    }
}

static POSSIBLY_UNUSED void mcpp_no_rsp_cmd_transmit_handler(uint8_t* ptr, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(ptr != NULL, "[%s]:ptr is NULL", __func__);
    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)ptr;
    if (rpc_ptr->core_client == g_mcpp_core) {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(rpc_ptr->core_server);
        app_rpc_send_data_no_rsp(cmd_cfg->core, cmd_cfg->no_rsp_cmd, ptr, len);
    } else if (rpc_ptr->core_server == g_mcpp_core) {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(rpc_ptr->core_client);
        app_rpc_send_data_no_rsp(cmd_cfg->core, cmd_cfg->no_rsp_cmd, ptr, len);
    } else {
        ASSERT(false, "[%s]:core_client and core_server is wrong!", __func__);
    }
}

static POSSIBLY_UNUSED void mcpp_rsp_cmd_received_handler(uint8_t *data, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(data, len), "[%s] cmd len error:%d", __func__, len);

    int32_t ret = mcpp_cmd_received_handler(data, len);

    if (ret == 0) {
        MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(rpc_ptr->core_client);
        app_rpc_send_cmd_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, data, len);
    }
}

static POSSIBLY_UNUSED void mcpp_no_rsp_cmd_received_handler(uint8_t *data, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    ASSERT(mcpp_check_rpc_cmd(data, len), "[%s] cmd len error:%d", __func__, len);

    mcpp_cmd_received_handler(data, len);
}

void mcpp_send_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;

    mcpp_cmd_mutex_lock();
    if (mcpp_target_core_is_baremetal(target_core)) {
        mcpp_baremetal_send_data(data, len, target_core, true);
    } else {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(target_core);
        app_rpc_send_cmd(cmd_cfg->core, cmd_cfg->rsp_cmd, data, len);
    }

    int32_t res = mcpp_cmd_sema_wait_rsp_task(MCPP_CMD_SIGNAL_TIMEROUT_MS);
    ASSERT(res == osOK, "[%s] cmd:%d, res:%d", __func__, rpc_ptr->cmd, res);
    mcpp_cmd_mutex_unlock();
}

void mcpp_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    if (target_core == g_mcpp_core) {
        mcpp_no_rsp_cmd_received_handler(data, len);
        return;
    }

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)data;

    if (mcpp_target_core_is_baremetal(target_core)) {
        mcpp_baremetal_send_data(data, len, target_core, false);
    } else {
        const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(target_core);
        app_rpc_send_cmd(cmd_cfg->core, cmd_cfg->no_rsp_cmd, data, len);
    }

    int32_t res = mcpp_cmd_sema_wait_rsp_task(MCPP_CMD_SIGNAL_TIMEROUT_MS);
    ASSERT(res == osOK, "[%s] cmd:%d, res:%d", __func__, rpc_ptr->cmd, res);
}

void mcpp_cmd_send_empty_rsp(APP_MCPP_CORE_T core_client)
{
    MCPP_LOG_D("[%s]", __func__);
    const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(core_client);
    app_rpc_send_cmd_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, NULL, 0);
}

void mcpp_cmd_send_rsp(APP_MCPP_CORE_T core_client, uint8_t *data, uint16_t len)
{
    MCPP_LOG_D("[%s]", __func__);
    const MCPP_CMD_CFG_T *cmd_cfg = mcpp_get_cmd_cfg(core_client);
    app_rpc_send_cmd_rsp(cmd_cfg->core, cmd_cfg->rsp_cmd, data, len);
}

#if defined(APP_MCPP_BTH_M55) || defined(APP_MCPP_M55_CP_SUBSYS)
#include "app_dsp_m55.h"
/*****************************BTH to M55*****************************/
/*****************************M55 to CP_SUBSYS***********************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_MCPP_RSP,
                                "MCU_DSP_M55_TASK_CMD_MCPP_RSP",
                                mcpp_rsp_cmd_transmit_handler,
                                mcpp_rsp_cmd_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                mcpp_cmd_wait_rsp_timeout,
                                mcpp_cmd_rsp_received_handler,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_MCPP_NO_RSP,
                                "MCU_DSP_M55_TASK_CMD_MCPP_NO_RSP",
                                mcpp_no_rsp_cmd_transmit_handler,
                                mcpp_no_rsp_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                mcpp_cmd_transmit_tx_done_handler);
#endif

#ifdef APP_MCPP_BTH_HIFI
#include "rpc_bth_dsp.h"
/*****************************BTH to HIFI*****************************/
RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_MCPP_RSP,
                            "BTH_DSP_TASK_CMD_MCPP_RSP",
                            mcpp_rsp_cmd_transmit_handler,
                            mcpp_rsp_cmd_received_handler,
                            RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                            mcpp_cmd_wait_rsp_timeout,
                            mcpp_cmd_rsp_received_handler,
                            NULL);

RPC_BTH_DSP_TASK_CMD_TO_ADD(BTH_DSP_TASK_CMD_MCPP_NO_RSP,
                            "BTH_DSP_TASK_CMD_MCPP_NO_RSP",
                            mcpp_no_rsp_cmd_transmit_handler,
                            mcpp_no_rsp_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            mcpp_cmd_transmit_tx_done_handler);
#endif

#ifdef APP_MCPP_M55_HIFI
#include "rpc_m55_dsp.h"
/*****************************M55 to HIFI*****************************/
RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_MCPP_RSP,
                            "M55_DSP_TASK_CMD_MCPP_RSP",
                            mcpp_rsp_cmd_transmit_handler,
                            mcpp_rsp_cmd_received_handler,
                            RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                            mcpp_cmd_wait_rsp_timeout,
                            mcpp_cmd_rsp_received_handler,
                            NULL);

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_MCPP_NO_RSP,
                            "M55_DSP_TASK_CMD_MCPP_NO_RSP",
                            mcpp_no_rsp_cmd_transmit_handler,
                            mcpp_no_rsp_cmd_received_handler,
                            0,
                            NULL,
                            NULL,
                            mcpp_cmd_transmit_tx_done_handler);
#endif

#ifdef APP_MCPP_BTH_SENS
#include "app_sensor_hub.h"
/*****************************BTH to M55*****************************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(BTH_SENS_TASK_CMD_MCPP_RSP,
                                "BTH_SENS_TASK_CMD_MCPP_RSP",
                                mcpp_rsp_cmd_transmit_handler,
                                mcpp_rsp_cmd_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                mcpp_cmd_wait_rsp_timeout,
                                mcpp_cmd_rsp_received_handler,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(BTH_SENS_TASK_CMD_MCPP_NO_RSP,
                                "BTH_SENS_TASK_CMD_MCPP_NO_RSP",
                                mcpp_no_rsp_cmd_transmit_handler,
                                mcpp_no_rsp_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                mcpp_cmd_transmit_tx_done_handler);
#endif

#if defined(APP_MCPP_M55_CP_SUBSYS1)
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS1*****************************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C1_TASK_CMD_MCPP_RSP,
                                "MCU_DSP_M55C1_TASK_CMD_MCPP_RSP",
                                mcpp_rsp_cmd_transmit_handler,
                                mcpp_rsp_cmd_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                mcpp_cmd_wait_rsp_timeout,
                                mcpp_cmd_rsp_received_handler,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C1_TASK_CMD_MCPP_NO_RSP,
                                "MCU_DSP_M55C1_TASK_CMD_MCPP_NO_RSP",
                                mcpp_no_rsp_cmd_transmit_handler,
                                mcpp_no_rsp_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                mcpp_cmd_transmit_tx_done_handler);
#endif

#if defined(APP_MCPP_M55_CP_SUBSYS2)
#include "app_dsp_m55.h"
/*****************************M55 to CP_SUBSYS2*****************************/
CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C2_TASK_CMD_MCPP_RSP,
                                "MCU_DSP_M55C2_TASK_CMD_MCPP_RSP",
                                mcpp_rsp_cmd_transmit_handler,
                                mcpp_rsp_cmd_received_handler,
                                RPC_CMD_DEFAULT_WAIT_RSP_TIMEOUT_MS,
                                mcpp_cmd_wait_rsp_timeout,
                                mcpp_cmd_rsp_received_handler,
                                NULL);

CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55C2_TASK_CMD_MCPP_NO_RSP,
                                "MCU_DSP_M55C2_TASK_CMD_MCPP_NO_RSP",
                                mcpp_no_rsp_cmd_transmit_handler,
                                mcpp_no_rsp_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                mcpp_cmd_transmit_tx_done_handler);
#endif
#else
void mcpp_send_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    if (mcpp_target_core_is_baremetal(target_core)) {
        mcpp_baremetal_send_data(data, len, target_core, true);
    }
}

void mcpp_send_no_rsp_cmd(uint8_t *data, uint16_t len, APP_MCPP_CORE_T target_core)
{
    if (mcpp_target_core_is_baremetal(target_core)) {
        mcpp_baremetal_send_data(data, len, target_core, false);
    }
}

void mcpp_cmd_send_empty_rsp(APP_MCPP_CORE_T core_client)
{
    MCPP_LOG_D("[%s]", __func__);
    mcpp_baremetal_set_cmd_null(&g_baremetal_rpc_ptr->cmd);
}
#endif

int32_t mcpp_cmd_send_rpc_data(MCPP_RPC_DATA_T *rpc_data, uint8_t *ptr, uint16_t info_len, APP_MCPP_CORE_T core)
{
    rpc_data->data_pack_len = info_len;
    if (rpc_data->data_pack_len > MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE) {
        return -1;
        // package
        // rpc_data->data_pack_num = rpc_data->data_pack_len / MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE;
        // if (rpc_data->data_pack_len % MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE > 0) {
        //     rpc_data->data_pack_num += 1;
        // }
        // rpc_data->data_pack_index = 0;
        // while (rpc_data->data_pack_index < rpc_data->data_pack_num) {
        //     uint32_t remain_data_len = rpc_data->data_pack_len - (MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE * rpc_data->data_pack_index);
        //     rpc_data->data_len = MIN(MCPP_RPC_DATA_CMD_PACKAGE_MAX_SIZE, remain_data_len);
        //     memcpy(rpc_data->data, ptr, rpc_data->data_len);
        //     mcpp_send_no_rsp_cmd((uint8_t *)rpc_data, sizeof(MCPP_RPC_DATA_T), core);
        //     ptr += rpc_data->data_len;
        //     rpc_data->data_pack_index += 1;
        // }
    } else {
        rpc_data->data_pack_num = 1;
        rpc_data->data_pack_index = 0;
        rpc_data->data_len = rpc_data->data_pack_len;
        memcpy(rpc_data->data, ptr, rpc_data->data_len);
        mcpp_send_no_rsp_cmd((uint8_t *)rpc_data, sizeof(MCPP_RPC_DATA_T), core);
    }

    return 0;
}
