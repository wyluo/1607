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
#include "hal_trace.h"
#include "cmsis_os.h"
#include "audio_relay_cmd.h"

typedef enum {
    CMD_STATUS_IDLE = 0,
    CMD_STATUS_SENDING,
    CMD_STATUS_TIMEOUT,
    CMD_STATUS_DONE
} cmd_status_t;

static audio_relay_cmd_handler_t g_cmd_handler;
static cmd_status_t g_sync_cmd_status = CMD_STATUS_IDLE;

// If use different comm method, need to modify following define
#if 0
#include "app_uart_bridge.h"
#define COMM_API_CMD            TDM_RELAY_CMD_RSP
#define COMM_API_CMD_STR        "TDM_RELAY_CMD_RSP"
#define COMM_API_CMD_TIMEOUT    APP_UART_BRIDGE_DEFAULT_WAIT_RSP_TIMEOUT_MS
#define COMM_API_TASK_ADD       UART_BRIDGE_TASK_COMMAND_TO_ADD

#define comm_send_cmd(a, b, c)              app_uart_bridge_send_cmd(a, b, c)
#define comm_send_cmd_with_rsp(a, b, c)     app_uart_bridge_send_data_with_waiting_rsp(a, b, c)
#define comm_send_rsp(a, b, c)              app_uart_bridge_send_rsp(a, b, c)
#endif

/******************** CMD Impl ********************/
#ifdef COMM_API_CMD
// cmd interface
static void comm_api_req_with_rsp_cmd_handler(uint8_t *buf, uint16_t len)
{
    g_sync_cmd_status = CMD_STATUS_SENDING;
    comm_send_cmd_with_rsp(COMM_API_CMD, buf, len);
}

static void comm_api_wait_rsp_cmd_received_handler(uint8_t *buf, uint16_t len)
{
    // TRACE(3, "[%s] ptr=%x, len=%d", __func__, (int32_t)buf, len);
    ASSERT(g_cmd_handler.rcv_cmd_handler != NULL, "[%s] rcv_cmd_handler is NULL", __func__);

    int32_t ret = g_cmd_handler.rcv_cmd_handler(buf, len);

    if (ret == 0) {
        comm_send_rsp(COMM_API_CMD, buf, len);
    }
}

static void comm_api_wait_rsp_cmd_wait_rsp_timeout(uint8_t *buf, uint16_t len)
{
    TRACE(3, "[%s] ptr=%x, len=%d", __func__, (int32_t)buf, len);

    g_sync_cmd_status = CMD_STATUS_TIMEOUT;

#if 0
    static uint8_t resend_time = RESEND_TIME;
    if(resend_time > 0)
    {
        comm_send_cmd(SET_TEST_MODE_CMD, p_buff, length);
        resend_time--;
    }
    else
    {
        resend_time = RESEND_TIME;
    }
#endif

#if 0
    ASSERT(g_cmd_handler.async_cmd_timeout_handler != NULL, "[%s] async_cmd_timeout_handler is NULL", __func__);


    int32_t ret = -1;

    ret = g_cmd_handler.async_cmd_timeout_handler()
#endif
}

static void comm_api_cmd_rsp_received_handler(uint8_t *buf, uint16_t len)
{
    TRACE(3, "[%s] ptr=%x, len=%d", __func__, (int32_t)buf, len);

    g_sync_cmd_status = CMD_STATUS_DONE;
}

COMM_API_TASK_ADD ( COMM_API_CMD,
                    COMM_API_CMD_STR,
                    comm_api_req_with_rsp_cmd_handler,
                    comm_api_wait_rsp_cmd_received_handler, // rsv cmd
                    COMM_API_CMD_TIMEOUT,
                    comm_api_wait_rsp_cmd_wait_rsp_timeout,
                    comm_api_cmd_rsp_received_handler,      // get rsp
                    NULL);
#endif

static int32_t POSSIBLY_UNUSED wait_send_sync_msg_done(void)
{
    uint32_t wait_cnt = 0;

    while (g_sync_cmd_status != CMD_STATUS_DONE) {
        osDelay(10);

        if (wait_cnt++ > 100) {     // 1s
            break;
        }
    }

    ASSERT(wait_cnt <= 100, "[%s] Failed to send sync cmd. Status: %d", __func__, g_sync_cmd_status);

    g_sync_cmd_status = CMD_STATUS_IDLE;

    return 0;
}

/******************** API ********************/
int32_t audio_relay_cmd_send_sync_msg(uint8_t *buf, uint32_t len)
{
    ASSERT(g_sync_cmd_status == CMD_STATUS_IDLE, "[%s] Invalid g_sync_cmd_status: %d", __func__, g_sync_cmd_status);
    // g_sync_cmd_status = CMD_STATUS_IDLE;

#ifdef COMM_API_CMD
    comm_send_cmd(COMM_API_CMD, buf, len);
    wait_send_sync_msg_done();
#endif

    return 0;
}

int32_t audio_relay_cmd_send_async_msg(uint8_t *buf, uint32_t len)
{
    ASSERT(0, "[%s] Don't support this API now. Will support it later", __func__);
    // audio_relay_cmd_send_cmd(COMM_API_CMD, buf, len);

    return 0;
}

int32_t audio_relay_cmd_register_handler(audio_relay_cmd_handler_t *handler)
{
    g_cmd_handler = *handler;

    return 0;
}