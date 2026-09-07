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
 * @brief ULL Transport host command control module.
 *        Host chip sends UART commands via app_uart_bridge_send_cmd()
 *        to control the data transport chip (ULL_TRANSPORT_DEVICE).
 *
 * Supported transport types:
 *   - ULL BIS: Broadcast ISO stream
 *   - ULL ACL: ACL data transport
 *   - ULL CIS: Connected ISO stream
 *
 ****************************************************************************/
#ifdef ULL_TRANSPORT_HOST

#include "app_ull_trans_host.h"

#ifdef APP_UART_BRIDGE_MODULE
#include "app_uart_bridge.h"
#endif

/***************************** static variables *******************************/

/// Whether a ULL transport is currently opened (BIS/ACL/CIS are mutually exclusive).
static bool ull_trans_opened = false;

/// Transport type of the currently opened session (valid only when ull_trans_opened is true).
static uint8_t ull_trans_opened_type = ULL_TRANS_TYPE_MAX;

/***************************** function implementation ************************/

/**
 * @brief Send a command from host to data transport chip via UART bridge.
 *
 * Protocol format:
 *   [type:1][subcmd:1][payload_len:2][payload:var]
 *
 * @param trans_type   Transport type (BIS/ACL/CIS)
 * @param sub_cmd      Sub-command (OPEN/CLOSE)
 * @param payload      Command-specific payload data
 * @param payload_len  Length of payload in bytes
 *
 * @return true if the command was successfully queued for transmission,
 *         false if the UART bridge is unavailable or the send failed.
 */
static bool ull_trans_host_send_cmd(uint8_t trans_type, uint8_t sub_cmd,
                                    const uint8_t *payload, uint16_t payload_len)
{
    uint8_t cmd_buf[ULL_TRANS_CMD_HEADER_SIZE + ULL_TRANS_CMD_MAX_PAYLOAD_SIZE];

    if (payload_len > ULL_TRANS_CMD_MAX_PAYLOAD_SIZE) {
        TRACE(3, "[%s] payload too large: %u > %u, truncating",
              __func__, payload_len, ULL_TRANS_CMD_MAX_PAYLOAD_SIZE);
        payload_len = ULL_TRANS_CMD_MAX_PAYLOAD_SIZE;
    }

    cmd_buf[ULL_TRANS_CMD_TYPE_OFFSET]        = trans_type;
    cmd_buf[ULL_TRANS_CMD_SUBCMD_OFFSET]      = sub_cmd;
    cmd_buf[ULL_TRANS_CMD_PAYLOAD_LEN_OFFSET]     = (uint8_t)(payload_len >> 8);
    cmd_buf[ULL_TRANS_CMD_PAYLOAD_LEN_OFFSET + 1] = (uint8_t)(payload_len & 0xFF);

    if (payload && payload_len > 0) {
        memcpy(&cmd_buf[ULL_TRANS_CMD_PAYLOAD_OFFSET], payload, payload_len);
    }

    uint16_t total_len = ULL_TRANS_CMD_HEADER_SIZE + payload_len;

    TRACE(4, "[%s] type=%u subcmd=%u len=%u", __func__, trans_type, sub_cmd, total_len);

#ifdef APP_UART_BRIDGE_MODULE
    int32_t ret = app_uart_bridge_send_cmd(ULL_TRANS_CMD, cmd_buf, total_len);
    if (ret != 0) {
        TRACE(2, "[%s] app_uart_bridge_send_cmd failed: %d", __func__, ret);
        return false;
    }
    return true;
#else
    TRACE(1, "[%s] UART bridge not available, cmd dropped", __func__);
    return false;
#endif
}

/***************************** UART bridge integration ************************/

#ifdef APP_UART_BRIDGE_MODULE
/**
 * @brief Host-side transmit handler for UART bridge commands.
 *
 * Forwards raw data received from the data transport chip to the UART bridge
 * without waiting for a response.
 */
static void app_ull_trans_uart_cmd_transmit_handler(uint8_t *p_buff, uint16_t length)
{
    app_uart_bridge_send_data_without_waiting_rsp(ULL_TRANS_CMD, p_buff, length);
}
#endif

/***************************** public API ************************************/

void ull_trans_host_open(uint8_t trans_type, uint8_t role, const void *cfg)
{
    TRACE(3, "[%s] type=%u role=%u", __func__, trans_type, role);

    if (trans_type >= ULL_TRANS_TYPE_MAX) {
        TRACE(2, "[%s] invalid trans_type=%u", __func__, trans_type);
        return;
    }

    if (ull_trans_opened) {
        TRACE(1, "[%s] a ULL transport is already open, close it first", __func__);
        return;
    }

    // Build the transport-specific parameter structure from role + cfg
    uint8_t payload[ULL_TRANS_CMD_MAX_PAYLOAD_SIZE];
    uint16_t payload_len = 0;

    switch (trans_type) {
#ifdef ULL_BIS_SUPPORT
    case ULL_TRANS_TYPE_BIS:
    {
        ull_trans_bis_cfg_t *p = (ull_trans_bis_cfg_t *)payload;
        if (cfg) {
            memcpy(p, cfg, sizeof(ull_trans_bis_cfg_t));
        } else {
            memset(p, 0, sizeof(ull_trans_bis_cfg_t));
        }
        p->role = role;
        payload_len = sizeof(ull_trans_bis_cfg_t);
        break;
    }
#endif
#ifdef ULL_ACL_SUPPORT
    case ULL_TRANS_TYPE_ACL:
    {
        ull_trans_acl_cfg_t *p = (ull_trans_acl_cfg_t *)payload;
        if (cfg) {
            memcpy(p, cfg, sizeof(ull_trans_acl_cfg_t));
        } else {
            memset(p, 0, sizeof(ull_trans_acl_cfg_t));
        }
        p->role = role;
        payload_len = sizeof(ull_trans_acl_cfg_t);
        break;
    }
#endif
#ifdef ULL_CIS_SUPPORT
    case ULL_TRANS_TYPE_CIS:
    {
        ull_trans_cis_cfg_t *p = (ull_trans_cis_cfg_t *)payload;
        if (cfg) {
            memcpy(p, cfg, sizeof(ull_trans_cis_cfg_t));
        } else {
            memset(p, 0, sizeof(ull_trans_cis_cfg_t));
        }
        p->role = role;
        payload_len = sizeof(ull_trans_cis_cfg_t);
        break;
    }
#endif
    default:
        TRACE(2, "[%s] unsupported trans_type=%u", __func__, trans_type);
        return;
    }

    if (!ull_trans_host_send_cmd(trans_type, ULL_TRANS_CMD_OPEN, payload, payload_len)) {
        TRACE(1, "[%s] failed to send OPEN command", __func__);
        return;
    }
    ull_trans_opened = true;
    ull_trans_opened_type = trans_type;
}

void ull_trans_host_close(uint8_t trans_type)
{
    TRACE(2, "[%s] type=%u", __func__, trans_type);

    if (trans_type >= ULL_TRANS_TYPE_MAX) {
        TRACE(2, "[%s] invalid trans_type=%u", __func__, trans_type);
        return;
    }

    if (!ull_trans_opened) {
        TRACE(1, "[%s] no ULL transport open", __func__);
        return;
    }

    if (trans_type != ull_trans_opened_type) {
        TRACE(3, "[%s] type mismatch: requested %u but opened %u", __func__,
              trans_type, ull_trans_opened_type);
        return;
    }

    if (!ull_trans_host_send_cmd(trans_type, ULL_TRANS_CMD_CLOSE, NULL, 0)) {
        TRACE(1, "[%s] failed to send CLOSE command", __func__);
        return;
    }
    ull_trans_opened = false;
    ull_trans_opened_type = ULL_TRANS_TYPE_MAX;
}

#ifdef APP_UART_BRIDGE_MODULE
/**
 * @brief UART bridge command handler registration.
 *
 * Registered at compile-time so that when the host receives a UART message
 * carrying ULL_TRANS_CMD, the data is dispatched to
 * ull_trans_host_uart_cmd_handler().
 */
UART_BRIDGE_TASK_COMMAND_TO_ADD(ULL_TRANS_CMD,
                                "ULL_TRANS_HOST",
                                app_ull_trans_uart_cmd_transmit_handler,
                                NULL,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

#endif /* ULL_TRANSPORT_HOST */
