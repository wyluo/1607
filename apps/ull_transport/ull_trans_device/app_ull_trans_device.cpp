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
 * @brief ULL Transport device-side command dispatch module.
 *        Receives UART bridge commands from the host chip and dispatches
 *        them to the appropriate transport module (BIS/ACL/CIS).
 *
 ****************************************************************************/
#ifdef ULL_TRANSPORT_DEVICE

#ifdef ULL_BIS_SUPPORT
#include "app_ull_bis.h"
#endif

#ifdef ULL_ACL_SUPPORT
#include "app_ull_acl.h"
#endif

#ifdef ULL_CIS_SUPPORT
#include "app_ull_cis.h"
#endif

#ifdef APP_UART_BRIDGE_MODULE
#include "app_uart_bridge.h"

/**
 * @brief Device-side receive handler for UART bridge commands.
 *
 * Parses the protocol header [type:1][subcmd:1][payload_len:2][payload:var]
 * and dispatches to the corresponding transport module's open/close API.
 */
static void app_ull_trans_uart_cmd_receive_handler(uint8_t *p_buff, uint16_t length)
{
    if (!p_buff || length < ULL_TRANS_CMD_HEADER_SIZE) {
        TRACE(3, "[%s] invalid cmd len=%u, min=%u", __func__,
              length, ULL_TRANS_CMD_HEADER_SIZE);
        return;
    }

    uint8_t  trans_type  = p_buff[ULL_TRANS_CMD_TYPE_OFFSET];
    uint8_t  sub_cmd     = p_buff[ULL_TRANS_CMD_SUBCMD_OFFSET];
    uint16_t payload_len = ((uint16_t)p_buff[ULL_TRANS_CMD_PAYLOAD_LEN_OFFSET] << 8) |
                            p_buff[ULL_TRANS_CMD_PAYLOAD_LEN_OFFSET + 1];
#if defined(ULL_BIS_SUPPORT) || defined(ULL_ACL_SUPPORT) || defined(ULL_CIS_SUPPORT)
    uint8_t *payload     = (payload_len > 0) ? &p_buff[ULL_TRANS_CMD_PAYLOAD_OFFSET] : NULL;
#endif

    // Validate payload length against actual received data
    if (ULL_TRANS_CMD_HEADER_SIZE + payload_len > length) {
        TRACE(3, "[%s] payload_len %u truncated to %u", __func__,
              payload_len, length - ULL_TRANS_CMD_HEADER_SIZE);
        payload_len = length - ULL_TRANS_CMD_HEADER_SIZE;
    }

    TRACE(4, "[%s] type=%u subcmd=%u payload_len=%u",
          __func__, trans_type, sub_cmd, payload_len);

    // Dispatch based on (transport_type, sub_command)
    switch (trans_type) {
#ifdef ULL_BIS_SUPPORT
    case ULL_TRANS_TYPE_BIS:
        if (sub_cmd == ULL_TRANS_CMD_OPEN) {
            const ull_trans_bis_cfg_t *p = NULL;
            enum ULL_BIS_ROLE_T role = ULL_BIS_SOURCE;

            if (payload && payload_len >= sizeof(ull_trans_bis_cfg_t)) {
                p = (const ull_trans_bis_cfg_t *)payload;
                role = (p->role == 0) ? ULL_BIS_SOURCE : ULL_BIS_SINK;

                TRACE(6, "[%s] BIS OPEN frame_us=%u chn=%u irc=%u hb=%u role=%u",
                      __func__, p->frame_us, p->mic_chn_num,
                      p->irc, p->hb_en, role);
            } else {
                TRACE(1, "[%s] BIS OPEN with defaults", __func__);
            }

            ull_bis_open(role, p);
        } else if (sub_cmd == ULL_TRANS_CMD_CLOSE) {
            TRACE(1, "[%s] BIS CLOSE", __func__);
            ull_bis_terminate_big(HCI_ERR_CONN_TERM_USER_REQ);
        } else {
            TRACE(2, "[%s] BIS unknown subcmd=%u", __func__, sub_cmd);
        }
        break;
#else
    case ULL_TRANS_TYPE_BIS:
        TRACE(1, "[%s] BIS not supported", __func__);
        break;
#endif

#ifdef ULL_ACL_SUPPORT
    case ULL_TRANS_TYPE_ACL:
        if (sub_cmd == ULL_TRANS_CMD_OPEN) {
            const ull_trans_acl_cfg_t *p = NULL;
            enum ULL_ACL_ROLE_T role = ULL_ACL_CENTRAL;

            if (payload && payload_len >= sizeof(ull_trans_acl_cfg_t)) {
                p = (const ull_trans_acl_cfg_t *)payload;
                role = (p->role == 0) ? ULL_ACL_CENTRAL : ULL_ACL_PERIPHERAL;

                TRACE(1, "[%s] ACL OPEN", __func__);
            } else {
                TRACE(1, "[%s] ACL OPEN with defaults", __func__);
            }

            ull_acl_open(role, p);
        } else if (sub_cmd == ULL_TRANS_CMD_CLOSE) {
            TRACE(1, "[%s] ACL CLOSE", __func__);
            ull_acl_close();
        } else {
            TRACE(2, "[%s] ACL unknown subcmd=%u", __func__, sub_cmd);
        }
        break;
#else
    case ULL_TRANS_TYPE_ACL:
        TRACE(1, "[%s] ACL not supported", __func__);
        break;
#endif

#ifdef ULL_CIS_SUPPORT
    case ULL_TRANS_TYPE_CIS:
        if (sub_cmd == ULL_TRANS_CMD_OPEN) {
            const ull_trans_cis_cfg_t *p = NULL;
            enum ULL_CIS_ROLE_T role = ULL_CIS_CENTRAL;

            if (payload && payload_len >= sizeof(ull_trans_cis_cfg_t)) {
                p = (const ull_trans_cis_cfg_t *)payload;
                role = (p->role == 0) ? ULL_CIS_CENTRAL : ULL_CIS_PERIPHERAL;

                TRACE(1, "[%s] CIS OPEN", __func__);
            } else {
                TRACE(1, "[%s] CIS OPEN with defaults", __func__);
            }

            ull_cis_open(role, p);
        } else if (sub_cmd == ULL_TRANS_CMD_CLOSE) {
            TRACE(1, "[%s] CIS CLOSE", __func__);
            ull_cis_close();
        } else {
            TRACE(2, "[%s] CIS unknown subcmd=%u", __func__, sub_cmd);
        }
        break;
#else
    case ULL_TRANS_TYPE_CIS:
        TRACE(1, "[%s] CIS not supported", __func__);
        break;
#endif

    default:
        TRACE(2, "[%s] unknown trans_type=%u", __func__, trans_type);
        break;
    }
}

UART_BRIDGE_TASK_COMMAND_TO_ADD(ULL_TRANS_CMD,
                                "uart cmd bridge",
                                NULL,
                                app_ull_trans_uart_cmd_receive_handler,
                                0,
                                NULL,
                                NULL,
                                NULL);
#endif

#endif
