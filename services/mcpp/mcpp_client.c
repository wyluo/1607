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
#include "hal_timer.h"
#include "cmsis_os.h"
#include "string.h"
#include "mcpp_client.h"
#include "mcpp_cmd.h"
#include "mcpp_core.h"
#include "mcpp_server_cp.h"
#include "mcpp_common.h"

#define MCPP_OPEN_SERVER_CORE_WAIT_CNT  (3000) // 3s

static int32_t core_register_number[APP_MCPP_CORE_QTY] = {0};

static mcpp_cli_cmd_process_handler_t mcpp_cli_ctl_process_handler = NULL;
static mcpp_cli_cmd_process_handler_t mcpp_cli_result_process_handler = NULL;

void mcpp_cli_ctl_process_cb_register(mcpp_cli_cmd_process_handler_t handler)
{
    mcpp_cli_ctl_process_handler = handler;
}

void mcpp_cli_result_process_cb_register(mcpp_cli_cmd_process_handler_t handler)
{
    mcpp_cli_result_process_handler = handler;
}

#ifndef MCPP_CMD_SIMPLE_COMPILATION
static int32_t mcpp_cli_received_cmd_handler(uint8_t *ptr, uint16_t ptr_len)
{
    ASSERT(mcpp_check_rpc_cmd(ptr, ptr_len), "[%s] cmd len error:%d", __func__, ptr_len);

    MCPP_RPC_T *rpc_ptr = (MCPP_RPC_T *)ptr;
    if (rpc_ptr->core_client != g_mcpp_core) {
        return -1;
    }

    MCPP_LOG_I("[%s]: The user is %s, cmd is %d", __func__, rpc_ptr->name, rpc_ptr->cmd);
    int32_t ret = 1;
    switch (rpc_ptr->cmd)
    {
    case MCPP_RPC_CMD_DATA:
        if (mcpp_cli_ctl_process_handler) {
            MCPP_RPC_DATA_T *rpc_data = (MCPP_RPC_DATA_T *)ptr;
            rpc_ptr->params[0] = (uint32_t)rpc_data->data;
            rpc_ptr->params[1] = rpc_data->data_len;
            mcpp_cli_ctl_process_handler(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, rpc_ptr->params);
        }
        ret = 0;
        break;
    case MCPP_RPC_CMD_RETURN_RESULT:
        if (mcpp_cli_result_process_handler) {
            mcpp_cli_result_process_handler(rpc_ptr->name, rpc_ptr->core_server, rpc_ptr->stream_index,
                            rpc_ptr->server_index, rpc_ptr->params);
        }
        ret = 0;
        break;
    default:
        MCPP_LOG_I("%s, cmd %d is error", __func__, rpc_ptr->cmd);
        break;
    }

    rpc_ptr->core_client = rpc_ptr->core_server;
    return ret;
}
#endif

void mcpp_cli_init(void)
{
#ifndef MCPP_CMD_SIMPLE_COMPILATION
    mcpp_cmd_init();
    mcpp_cmd_received_client_cb_register(mcpp_cli_received_cmd_handler);
#endif
}

void mcpp_cli_reset(void)
{
    memset(core_register_number, 0, sizeof(core_register_number));
}

int32_t mcpp_cli_server_core_init(APP_MCPP_CORE_T core)
{
    if (core_register_number[core] == 0) {
        if (server_core_is_running(core) == false) {
            mcpp_core_open(core);
        } else {
            core_register_number[core] = 1;
        }
    }
    core_register_number[core] += 1;

    return 0;
}

int32_t mcpp_cli_wait_server_core_inited(APP_MCPP_CORE_T core)
{
    int32_t wait_cnt = 0;
    while (server_core_is_opened(core) == false) {
        osDelay(1);
        if (wait_cnt++ > MCPP_OPEN_SERVER_CORE_WAIT_CNT) {
            ASSERT(0, "%s: server core is hung, core:%d", __func__, core);
        }
    }

    return 0;
}

int32_t mcpp_cli_server_core_deinit(APP_MCPP_CORE_T core)
{
    core_register_number[core] -= 1;
    if (core_register_number[core] == 0) {
        mcpp_core_close(core);
    } else if (core_register_number[core] < 0) {
        MCPP_LOG_I("[%s]:Error, core:%d, number:%d!", __func__, core, core_register_number[core]);
    }

    return 0;
}

int32_t mcpp_cli_stream_open(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    MCPP_LOG_D("[%s]:The user:%s, core:%d!", __func__, name, core);

    if (mcpp_target_core_is_coprocessor(core)) {
        mcpp_srv_cp_stream_open(name, core, stream_index, server_index, info, info_len);
        return 0;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T rpc_cfg = {0};
    mcpp_package_rpc_cmd(&rpc_cfg, name, stream_index, server_index, g_mcpp_core, core);
    rpc_cfg.cmd = MCPP_RPC_CMD_OPEN;

    rpc_cfg.params[0] = (uint32_t)ADDR_CPU_TO_DEV(info);
    rpc_cfg.params[1] = info_len;
    mcpp_send_rsp_cmd((uint8_t *)&rpc_cfg, sizeof(MCPP_RPC_T), core);
#endif

    return 0;
}

int32_t mcpp_cli_stream_close(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index)
{
    MCPP_LOG_D("[%s]:The user:%s, core:%d!", __func__, name, core);

    if (mcpp_target_core_is_coprocessor(core)) {
        mcpp_srv_cp_stream_close(name, core, stream_index, server_index);
        return 0;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T rpc_cfg = {0};
    mcpp_package_rpc_cmd(&rpc_cfg, name, stream_index, server_index, g_mcpp_core, core);
    rpc_cfg.cmd = MCPP_RPC_CMD_CLOSE;
    mcpp_send_rsp_cmd((uint8_t *)&rpc_cfg, sizeof(MCPP_RPC_T), core);
#endif

    return 0;
}

int32_t mcpp_cli_stream_process(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            void *info,
                            uint16_t info_len)
{
    if (mcpp_target_core_is_coprocessor(core)) {
        mcpp_srv_cp_stream_process(name, core, stream_index, server_index, info, info_len);
        return 0;
    }

#if 0 // ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T rpc_cfg = {0};
    mcpp_package_rpc_cmd(&rpc_cfg, name, stream_index, server_index, g_mcpp_core, core);
    rpc_cfg.cmd = MCPP_RPC_CMD_PROCESS;

    rpc_cfg.ptr = ADDR_CPU_TO_DEV(info);
    rpc_cfg.ptr_len = sizeof(APP_MCPP_ALGO_CTL_T);
    mcpp_send_rsp_cmd((uint8_t *)rpc_cfg, sizeof(MCPP_RPC_T), core);
#endif

    return 0;
}

int32_t mcpp_cli_stream_set_cfg(const char *name, APP_MCPP_CORE_T core,
                                APP_MCPP_STREAM_INDEX_T stream_index,
                                APP_MCPP_SERVER_CORE_INDEX_T server_index,
                                void *info,
                                uint16_t info_len)
{
    MCPP_LOG_I("[%s]:The user:%s, core:%d!", __func__, name, core);

    if (mcpp_target_core_is_coprocessor(core)) {
        mcpp_srv_cp_stream_set_cfg(name, core, stream_index, server_index, info, info_len);
        return 0;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_T rpc_cfg = {0};
    mcpp_package_rpc_cmd(&rpc_cfg, name, stream_index, server_index, g_mcpp_core, core);
    rpc_cfg.cmd = MCPP_RPC_CMD_SET_CFG;

    rpc_cfg.params[0] = (uint32_t)ADDR_CPU_TO_DEV(info);
    rpc_cfg.params[1] = info_len;
    mcpp_send_rsp_cmd((uint8_t *)&rpc_cfg, sizeof(MCPP_RPC_T), core);
#endif

    return 0;
}

int32_t mcpp_cli_stream_ctl(const char *name, APP_MCPP_CORE_T core,
                            APP_MCPP_STREAM_INDEX_T stream_index,
                            APP_MCPP_SERVER_CORE_INDEX_T server_index,
                            int32_t ctl,
                            void *ptr,
                            uint16_t ptr_len,
                            APP_MCPP_SYNC_TYPE_T sync_type)
{
    MCPP_LOG_I("[%s]:The user:%s, core:%d, ctl:%d!", __func__, name, core, ctl);

    if (mcpp_target_core_is_coprocessor(core)) {
        mcpp_srv_cp_stream_ctl(name, core, stream_index, server_index, ctl, ptr, ptr_len, sync_type);
        return 0;
    }

#ifndef MCPP_CMD_SIMPLE_COMPILATION
    MCPP_RPC_DATA_T rpc_data = {0};
    MCPP_RPC_T *rpc_cfg = (MCPP_RPC_T *)&rpc_data;
    mcpp_package_rpc_cmd(rpc_cfg, name, stream_index, server_index, g_mcpp_core, core);
    rpc_cfg->params[0] = (uint32_t)ADDR_CPU_TO_DEV(ptr);
    rpc_cfg->params[1] = ptr_len;
    rpc_cfg->params[2] = ctl;
    rpc_cfg->params[3] = sync_type;

    if (sync_type == APP_MCPP_NOTIFY) {
        rpc_cfg->cmd = MCPP_RPC_CMD_DATA;
        mcpp_cmd_send_rpc_data(&rpc_data, ptr, ptr_len, core);
    } else {
        rpc_cfg->cmd = MCPP_RPC_CMD_CTRL;
        mcpp_send_rsp_cmd((uint8_t *)rpc_cfg, sizeof(MCPP_RPC_T), core);
    }
#endif

    return 0;
}
