/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "string.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "heap_api.h"
#include "tgt_hardware.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "hal_aud.h"
#include "audioflinger.h"
#include "app_utils.h"
#include "audio_relay.h"
#include "audio_relay_cmd.h"
#include "tdm_relay.h"
// comm header

#define TDM_RELAY_STREAM_DBG

#ifdef TDM_RELAY_STREAM_DBG
#define TDM_RELAY_TRACE TRACE
#else
#define TDM_RELAY_TRACE(...) do {} while(0)
#endif

#define TDM_RELAY_DEBUG_INFO()      TDM_RELAY_TRACE(0, "[%s]:", __func__);
#define TDM_RELAY_ASSERT_RET(ret)   ASSERT(ret==0, "[%s]: error ret=%d", __func__, ret);

#define CASE_ENUM(e) case e: return "["#e"]"

POSSIBLY_UNUSED static const char *cmd_type_to_str(uint8_t type)
{
    switch (type) {
    CASE_ENUM(TDM_RELAY_CMD_TYPE_START);
    CASE_ENUM(TDM_RELAY_CMD_TYPE_STOP);
    CASE_ENUM(TDM_RELAY_CMD_TYPE_QTY);
    }
    return "[]";
}

/******************** CMD Handler ********************/
static void tdm_relay_primary_cmd_msg_handler(uint8_t *buf, uint16_t len)
{
    tdm_relay_cmd_t cmd;
    memcpy(&cmd, buf, len);

    ASSERT(0, "[%s] WARNING: Deal with this case. Type: %s", __func__, cmd_type_to_str(cmd.type));

}

static void tdm_relay_secondary_cmd_msg_handler(uint8_t *buf, uint16_t len)
{
    tdm_relay_cmd_t cmd;
    memcpy(&cmd, buf, len);

    TRACE(2, "[%s] Type: %s", __func__, cmd_type_to_str(cmd.type));

    switch (cmd.type) {
    case TDM_RELAY_CMD_TYPE_START:
        audio_relay_init(AUDIO_RELAY_MODE_TDM, NULL);
        audio_relay_open();
        audio_relay_start();
        break;
    case TDM_RELAY_CMD_TYPE_STOP:
        audio_relay_stop();
        audio_relay_close();
        audio_relay_deinit();
    default:
        break;
    }
}

static void tdm_relay_primary_rsp_msg_handler(uint8_t *buf, uint32_t len)
{
    tdm_relay_cmd_t cmd;
    memcpy(&cmd, buf, len);

    ASSERT(0, "[%s] WARNING: Deal with this case. Type: %s", __func__, cmd_type_to_str(cmd.type));
}

static void tdm_relay_secondary_rsp_msg_handler(uint8_t *buf, uint32_t len)
{
    tdm_relay_cmd_t cmd;
    memcpy(&cmd, buf, len);

    ASSERT(0, "[%s] WARNING: Deal with this case. Type: %s", __func__, cmd_type_to_str(cmd.type));
}

int32_t tdm_relay_rcv_cmd_handler(uint8_t *buf, uint32_t len)
{
    ASSERT(len == sizeof(tdm_relay_cmd_t), "[%s] Invalid len: %d", __func__, len);

    if (audio_relay_role_is_primary()) {
        tdm_relay_primary_cmd_msg_handler(buf, len);
    } else if (audio_relay_role_is_secondary()) {
        tdm_relay_secondary_cmd_msg_handler(buf, len);
    }

    return 0;
}

int32_t tdm_relay_rcv_async_rsp_handler(uint8_t *buf, uint32_t len)
{
    TRACE(0, "[%s] buf=%x, len=%d", __func__, (uint32_t)buf, len);

    if (audio_relay_role_is_primary()) {
        tdm_relay_primary_rsp_msg_handler(buf, len);
    } else if (audio_relay_role_is_secondary()) {
        tdm_relay_secondary_rsp_msg_handler(buf, len);
    } else {
        ASSERT(0, "[%s] Invalid role", __func__);
    }

    return 0;
}

int32_t tdm_relay_send_async_cmd_timeout_handler(uint8_t *buf, uint32_t len)
{
    ASSERT(0, "[%s] WARNING: Deal with this case!!!", __func__);

    return 0;
}

/******************** API ********************/
int32_t tdm_relay_stream_init(tdm_relay_role_t role)
{
    TDM_RELAY_DEBUG_INFO();

    audio_relay_set_role((audio_relay_role_t)role);

    audio_relay_cmd_handler_t cmd_handler = {
        .rcv_cmd_handler = tdm_relay_rcv_cmd_handler,
        .async_rsp_handler = tdm_relay_rcv_async_rsp_handler,
        .async_cmd_timeout_handler = tdm_relay_send_async_cmd_timeout_handler
    };

    audio_relay_cmd_register_handler(&cmd_handler);

    return 0;
}

int32_t tdm_relay_stream_deinit(void)
{
    TDM_RELAY_DEBUG_INFO();

    return 0;
}

int32_t tdm_relay_stream_open(void *alloc(uint32_t))
{
    TDM_RELAY_TRACE(0, "[%s] ...", __func__);

    audio_relay_init(AUDIO_RELAY_MODE_TDM, alloc);
    audio_relay_open();

#if 1
    tdm_relay_cmd_t cmd;
    cmd.type = TDM_RELAY_CMD_TYPE_START;
    audio_relay_cmd_send_sync_msg((uint8_t *)&cmd, sizeof(tdm_relay_cmd_t));
#endif

    return 0;
}

int32_t tdm_relay_stream_start(void)
{
    TDM_RELAY_DEBUG_INFO();

    audio_relay_start();

    return 0;
}

int32_t tdm_relay_stream_stop(void)
{
    TDM_RELAY_DEBUG_INFO();

#if 1
    tdm_relay_cmd_t cmd;
    cmd.type = TDM_RELAY_CMD_TYPE_STOP;
    audio_relay_cmd_send_sync_msg((uint8_t *)&cmd, sizeof(tdm_relay_cmd_t));
#endif

    audio_relay_stop();

    return 0;
}

int32_t tdm_relay_stream_close(void)
{
    TDM_RELAY_DEBUG_INFO();

    audio_relay_close();

    return 0;
}

/******************** TEST ********************/
static bool _check_test_cmd(const char *cmd, const char *str)
{
    if (strncmp(cmd, str, strlen(str)) == 0) {
        TRACE(2, "[%s] %s ...", __func__, str);
        return true;
    } else {
        return false;
    }
}

int32_t tdm_relay_test_cmd(const char *cmd)
{
    if (_check_test_cmd(cmd, "set_primary")) {
        audio_relay_set_role(AUDIO_RELAY_ROLE_PRIMARY);
    } else if (_check_test_cmd(cmd, "set_secondary")) {
        audio_relay_set_role(AUDIO_RELAY_ROLE_SECONDARY);
    } else if (_check_test_cmd(cmd, "primary_start")) {
        tdm_relay_cmd_t cmd;
        cmd.type = TDM_RELAY_CMD_TYPE_START;
        audio_relay_cmd_send_sync_msg((uint8_t *)&cmd, sizeof(tdm_relay_cmd_t));

        audio_relay_set_role(AUDIO_RELAY_ROLE_PRIMARY);
        audio_relay_init(AUDIO_RELAY_MODE_TDM, NULL);
        audio_relay_open();
        audio_relay_start();
    } else if (_check_test_cmd(cmd, "secondary_start")) {
        audio_relay_set_role(AUDIO_RELAY_ROLE_SECONDARY);
        audio_relay_init(AUDIO_RELAY_MODE_TDM, NULL);
        audio_relay_open();
        audio_relay_start();
    } else if (_check_test_cmd(cmd, "primary_stop")) {
        tdm_relay_cmd_t cmd;
        cmd.type = TDM_RELAY_CMD_TYPE_STOP;
        audio_relay_cmd_send_sync_msg((uint8_t *)&cmd, sizeof(tdm_relay_cmd_t));

        audio_relay_stop();
        audio_relay_close();
        audio_relay_deinit();
    } else if (_check_test_cmd(cmd, "secondary_stop")) {
        audio_relay_stop();
        audio_relay_close();
        audio_relay_deinit();
    } else {
        TRACE(1, "[%s] Other ...", __func__);
    }

    return 0;
}
