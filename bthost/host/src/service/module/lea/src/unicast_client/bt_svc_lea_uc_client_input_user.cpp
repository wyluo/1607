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
#ifdef AOB_MOBILE_ENABLED

/****************************** header include ********************************/
#include <stdint.h>
#include <string.h>
#include "cmsis_os2.h"

#include "bt_service.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

#include "bt_svc_lea_uc_client.h"

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/

typedef struct
{
    uint8_t   input_type;
    uint8_t   mode;
    osMutexId mutex_id;
    uint8_t   stream_flg: 2;
} bts_lea_uc_cli_input_user_env_t;

/*****************************  variable defination *****************************/
static bts_lea_uc_cli_input_user_env_t input_user_env = {0};

/*****************************  function declaration ****************************/
static int bts_lea_uc_cli_input_user_output_state(bool started)
{
    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_user_acl_state(bool conn)
{
    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_input_user_stream_param_get(bt_svc_lea_uc_cli_audio_param_t **playback,
                                               bt_svc_lea_uc_cli_audio_param_t **capture)
{
    bt_svc_lea_uc_cli_input_param_t *input_param = NULL;

    input_param = bts_lea_uc_cli_get_input_param();

    if (playback)
    {
        *playback = &input_param->playback;
    }

    if (capture)
    {
        *capture = &input_param->capture;
    }

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_user_stream(uint8_t operate_bf, bool source, bool sink)
{
    uint8_t stop_direction = 0;
    bts_lea_uc_cli_input_user_env_t *env = &input_user_env;
    bt_svc_lea_uc_cli_stream_start_t start_param = {0};
    bt_svc_lea_uc_cli_input_param_t *input_param = NULL;

    input_param = bts_lea_uc_cli_get_input_param();

    LOG_I("[%s][%d]: %d operate:%x", __FUNCTION__, __LINE__, env->stream_flg, operate_bf);
    if (operate_bf)
    {
        if ((source) && !BTS_BT_UC_CLI_GET_BIT(env->stream_flg, BTS_LEA_UC_DIRECTION_TX))
        {
            BTS_BT_UC_CLI_SET_BIT(env->stream_flg, 1, BTS_LEA_UC_DIRECTION_TX);
            start_param.playback = &input_param->playback;
            bt_svc_lea_uc_cli_stream_start(input_user_env.stream_flg, &start_param);
        }

        if ((sink) && !BTS_BT_UC_CLI_GET_BIT(env->stream_flg, BTS_LEA_UC_DIRECTION_RX))
        {
            BTS_BT_UC_CLI_SET_BIT(env->stream_flg, 1, BTS_LEA_UC_DIRECTION_RX);
            start_param.capture = &input_param->capture;
            bt_svc_lea_uc_cli_stream_start(input_user_env.stream_flg, &start_param);
        }
    }
    else
    {
        if ((source) && BTS_BT_UC_CLI_GET_BIT(env->stream_flg, BTS_LEA_UC_DIRECTION_TX))
        {
            BTS_BT_UC_CLI_SET_BIT(env->stream_flg, 0, BTS_LEA_UC_DIRECTION_TX);
            BTS_BT_UC_CLI_SET_BIT(stop_direction, 1, BTS_LEA_UC_DIRECTION_TX);
            bt_svc_lea_uc_cli_stream_stop(stop_direction);
        }

        if ((sink) && BTS_BT_UC_CLI_GET_BIT(env->stream_flg, BTS_LEA_UC_DIRECTION_RX))
        {
            BTS_BT_UC_CLI_SET_BIT(env->stream_flg, 0, BTS_LEA_UC_DIRECTION_RX);
            BTS_BT_UC_CLI_SET_BIT(stop_direction, 1, BTS_LEA_UC_DIRECTION_RX);
            bt_svc_lea_uc_cli_stream_stop(stop_direction);
        }
    }

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_input_user_open(uint8_t input_type, uint8_t mode)
{
    LOG_I("%s start input_type:%d", __func__, input_type);

    input_user_env.input_type = input_type;
    input_user_env.mode = mode;

    return BT_SVC_ERROR_NO;
}

static int bts_lea_uc_cli_input_user_close()
{
    LOG_I("%s start", __func__);

    bts_lea_uc_cli_input_user_stream(0, 1, 1);
    memset(&input_user_env, 0, sizeof(input_user_env));
    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_input_user_func_get(bt_svc_lea_uc_cli_input_func_t *func)
{
    if (!func)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    func->open                  = bts_lea_uc_cli_input_user_open;
    func->close                 = bts_lea_uc_cli_input_user_close;
    func->conn_change           = bts_lea_uc_cli_input_user_acl_state;
    func->stream_set            = bts_lea_uc_cli_input_user_stream;
    func->stream_output_change  = bts_lea_uc_cli_input_user_output_state;
    func->stream_param_get      = bts_lea_uc_cli_input_user_stream_param_get;

    return BT_SVC_ERROR_NO;
}

#endif //AOB_MOBILE_ENABLED
