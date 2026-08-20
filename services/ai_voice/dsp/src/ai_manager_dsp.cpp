/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#ifdef GSOUND_HOTWORD_ON_DSP
#include <stdlib.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#include "cqueue.h"
#include "ai_manager_dsp.h"
#include "ai_thread_dsp.h"
#include "gsound_hotword_dsp.h"

#define DSP_AI_CMD_WAIT_RSP_TIMEOUT_INTERVAL_MS     (1000)

POSSIBLY_UNUSED static struct AI_COMMON_REQ_DATA_T g_req_audio;
//POSSIBLY_UNUSED static struct AI_COMMON_REQ_MSG_T g_received_req_msg;

osMutexDef(ai_cmd_send_mutex);
static osMutexId dsp_ai_cmd_send_mutex_id = NULL;

osMutexDef(ai_cmd_rcv_mutex);
static osMutexId dsp_ai_cmd_rcv_mutex_id = NULL;

osSemaphoreDef(dsp_ai_cmd_sema);
osSemaphoreId dsp_ai_cmd_sema_id = NULL;

static int32_t dsp_ai_cmd_sema_wait(uint32_t timeout)
{
    int32_t ret = 0;
    if (dsp_ai_cmd_sema_id == NULL) {
        dsp_ai_cmd_sema_id = osSemaphoreCreate(osSemaphore(dsp_ai_cmd_sema), 0);
        ASSERT(dsp_ai_cmd_sema_id, "create dsp_ai_cmd_sema_id fail!");
    }

    ret = osSemaphoreAcquire(dsp_ai_cmd_sema_id, timeout);
    return ret;
}

static int32_t dsp_ai_cmd_wait_done(uint8_t *ptr, uint16_t len)
{
    if(dsp_ai_cmd_sema_id) {
        osSemaphoreRelease(dsp_ai_cmd_sema_id);
    }
    return 0;
}

void dsp_ai_create_mutex(void)
{
    if (NULL == dsp_ai_cmd_send_mutex_id)
    {
        dsp_ai_cmd_send_mutex_id = osMutexCreate((osMutex(ai_cmd_send_mutex)));
    }

    if (NULL == dsp_ai_cmd_rcv_mutex_id)
    {
        dsp_ai_cmd_rcv_mutex_id = osMutexCreate((osMutex(ai_cmd_rcv_mutex)));
    }
}

static void dsp_ai_cmd_send_lock(void)
{
    osMutexWait(dsp_ai_cmd_send_mutex_id, osWaitForever);
}

static void dsp_ai_cmd_send_unlock(void)
{
    osMutexRelease(dsp_ai_cmd_send_mutex_id);
}

POSSIBLY_UNUSED static void dsp_ai_cmd_rcv_lock(void)
{
    osMutexWait(dsp_ai_cmd_rcv_mutex_id, osWaitForever);
}

POSSIBLY_UNUSED static void dsp_ai_cmd_rcv_unlock(void)
{
    osMutexRelease(dsp_ai_cmd_rcv_mutex_id);
}

uint16_t dsp_ai_get_msg_param(uint16_t user_id, uint8_t cmd_id,
                                      void *buf, uint16_t len,
                                      struct AI_COMMON_REQ_MSG_T *req, bool isRsp)
{
    uint16_t send_len = 0;
    if (!req)
    {
        return 0;
    }

    memset(req, 0, sizeof(*req));

    req->ai_user = user_id;
    req->reply = isRsp;
    req->ai_command = cmd_id;
    req->param_len = len;
    if(len){
        memcpy(req->param_buf, buf, len);
    }
    send_len = OFFSETOF(struct AI_COMMON_REQ_MSG_T, param_buf);
    send_len += len;

    return send_len;
}

bool dsp_ai_check_init_status(void)
{
    dsp_ai_create_mutex();

#if !defined(CHIP_CORE_IS_MAIN)
    return dsp_ai_voice_get_state();
#else
    return true;
#endif
}

void dsp_ai_send_msg(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len)
{
    ASSERT((user_id >= DSP_AI_USER_INIT) && (user_id < DSP_AI_USER_COUNT), "invalid ai user: %d", user_id);

    if (!dsp_ai_check_init_status())
    {
        return;
    }

    dsp_ai_cmd_send_lock();
    struct AI_COMMON_REQ_MSG_T req;
    uint16_t send_len = dsp_ai_get_msg_param(user_id, cmd_id, buf, len, &req, false);
    app_dsp_m55_bridge_send_data_without_waiting_rsp(MCU_DSP_M55_TASK_CMD_AI_NO_RSP, (uint8_t*)&req, send_len);
    dsp_ai_cmd_send_unlock();
}

void dsp_ai_send_audio_with_waiting_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len)
{
    ASSERT((user_id >= DSP_AI_USER_INIT) && (user_id < DSP_AI_USER_COUNT), "invalid ai user:%d", user_id);
    //ASSERT(len <= AI_COMMON_REQ_MSG_MAX_SIZE, "ai msg length:%d exceed ths max size:%d", len , AI_COMMON_REQ_MSG_MAX_SIZE);

    if (!dsp_ai_check_init_status())
    {
        return;
    }

    struct AI_COMMON_REQ_DATA_T *req = &g_req_audio;
    uint16_t send_len = dsp_ai_get_msg_param(user_id, cmd_id, buf, len,
                                             (struct AI_COMMON_REQ_MSG_T *)req, false);
    app_dsp_m55_bridge_send_cmd(MCU_DSP_M55_TASK_CMD_AI_WITH_RSP, (uint8_t*)req, send_len);
    if (dsp_ai_cmd_sema_wait(DSP_AI_CMD_WAIT_RSP_TIMEOUT_INTERVAL_MS) != 0) {
        TRACE(0, "%s, user_id:%d, cmd_id:%d", __func__, user_id, cmd_id);
    }
}

void dsp_ai_send_msg_with_waiting_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len)
{
    ASSERT((user_id >= DSP_AI_USER_INIT) && (user_id < DSP_AI_USER_COUNT), "invalid ai user:%d", user_id);
    //ASSERT(len <= AI_COMMON_REQ_MSG_MAX_SIZE, "ai msg length:%d exceed ths max size:%d", len , AI_COMMON_REQ_MSG_MAX_SIZE);

    if (!dsp_ai_check_init_status())
    {
        return;
    }

    struct AI_COMMON_REQ_MSG_T req;
    uint16_t send_len = dsp_ai_get_msg_param(user_id, cmd_id, buf, len, &req, false);
    app_dsp_m55_bridge_send_cmd(MCU_DSP_M55_TASK_CMD_AI_WITH_RSP, (uint8_t*)&req, send_len);
    if (dsp_ai_cmd_sema_wait(DSP_AI_CMD_WAIT_RSP_TIMEOUT_INTERVAL_MS) != 0) {
        TRACE(0, "%s, user_id:%d, cmd_id:%d", __func__, user_id, cmd_id);
    }
}

void dsp_ai_send_rsp(uint16_t user_id, uint8_t cmd_id, void *buf, uint16_t len)
{
    ASSERT((user_id >= DSP_AI_USER_INIT) && (user_id < DSP_AI_USER_COUNT), "invalid ai user:%d", user_id);
    ASSERT(len <= AI_COMMON_REQ_MSG_MAX_SIZE, "ai msg length:%d exceed ths max size:%d", len , AI_COMMON_REQ_MSG_MAX_SIZE);
    ///ASSERT(buf && len, "%s invalid rsp", __func__);

    dsp_ai_cmd_send_lock();
    struct AI_COMMON_REQ_MSG_T req;
    uint16_t send_len = dsp_ai_get_msg_param(user_id, cmd_id, buf, len, &req, true);
    app_dsp_m55_bridge_send_rsp(MCU_DSP_M55_TASK_CMD_AI_WITH_RSP, (uint8_t*)&req, send_len);
    dsp_ai_cmd_send_unlock();
}

static void dsp_ai_cmd_received_handler(uint8_t* buf, uint16_t len)
{
    ASSERT(buf && len, "%s received invalid cmd", __func__);

    dsp_ai_cmd_rcv_lock();
    struct AI_COMMON_REQ_MSG_T *req_msg = (struct AI_COMMON_REQ_MSG_T *)buf;

    if (req_msg->reply) {
        ASSERT(false, "%s: Bad reply msg: id=%d", __func__, req_msg->ai_user);
    } else {
        switch(req_msg->ai_user)
        {
            case DSP_AI_USER_GEMINI:
#if !defined(CHIP_CORE_IS_MAIN)
                dsp_gsound_process(req_msg->ai_command, req_msg->param_buf, req_msg->param_len);
#else
                gsound_custom_recv_cmd_or_rsp_handler(req_msg->ai_command, req_msg->param_buf, req_msg->param_len);
#endif
                break;
            default:
                ASSERT(false, "%s: Bad msg: id=%d", __func__, req_msg->ai_user);
                break;
        }
    }
    dsp_ai_cmd_rcv_unlock();
}

void dsp_ai_cmd_wait_rsp_timeout_handler(uint8_t *buf, uint16_t len)
{
    TRACE(0, "gsound error: m55 wait ai rsp from mcu timeout!!!");
}

void dsp_ai_cmd_rsp_received_handler(uint8_t* buf, uint16_t len)
{
    dsp_ai_cmd_rcv_lock();
    struct AI_COMMON_REQ_MSG_T *req_msg = (struct AI_COMMON_REQ_MSG_T *)buf;
    //struct AI_COMMON_REQ_MSG_T *req_msg = &g_received_req_msg;
    //memcpy((uint8_t*)req_msg, buf, len);

    if (req_msg->reply == 0) {
        ASSERT(false, "%s: Bad reply msg: id=%d", __func__, req_msg->ai_user);
    } else {
        switch(req_msg->ai_user)
        {
#ifdef CHIP_CORE_IS_MAIN
            case DSP_AI_USER_GEMINI:
                gsound_custom_recv_cmd_or_rsp_handler(req_msg->ai_command, req_msg->param_buf, req_msg->param_len);
                break;
#endif
            default:
                ASSERT(false, "%s: Bad msg: id=%d", __func__, req_msg->ai_user);
                break;
        }
    }

    dsp_ai_cmd_wait_done(buf, len);
    dsp_ai_cmd_rcv_unlock();
}

static void dsp_ai_cmd_send_handler(uint8_t* ptr, uint16_t len)
{
    app_dsp_m55_bridge_send_data_with_waiting_rsp(MCU_DSP_M55_TASK_CMD_AI_WITH_RSP, ptr, len);
}

static void dsp_ai_cmd_send_no_rsp_handler(uint8_t* ptr, uint16_t len)
{
    app_dsp_m55_bridge_send_data_without_waiting_rsp(MCU_DSP_M55_TASK_CMD_AI_NO_RSP, ptr, len);
}

M55_CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_AI_WITH_RSP,
                                "task cmd ai",
                                dsp_ai_cmd_send_handler,
                                dsp_ai_cmd_received_handler,
                                DSP_AI_CMD_WAIT_RSP_TIMEOUT_INTERVAL_MS,
                                dsp_ai_cmd_wait_rsp_timeout_handler,
                                dsp_ai_cmd_rsp_received_handler,
                                NULL);

M55_CORE_BRIDGE_TASK_COMMAND_TO_ADD(MCU_DSP_M55_TASK_CMD_AI_NO_RSP,
                                "task cmd ai no rsp",
                                dsp_ai_cmd_send_no_rsp_handler,
                                dsp_ai_cmd_received_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif // #ifdef GSOUND_HOTWORD_ON_DSP
