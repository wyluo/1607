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

/**
 * BLE PTS GATT test commands
 * Only calls interfaces from bthost/host/src/stack/
 */

#include <string.h>
#include "app_pts_bthost.h"
#include "gap_service.h"
#include "gatt_service.h"
#include "bt_common_define.h"
#include "bthost_logger.h"

#if defined(BQB_PROFILE_TEST)

/* ---------------- hex parse helper (same pattern as other pts cmd files) --------------- */

static int pts_gatt_is_hex(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static uint8_t pts_gatt_hex_val(char c)
{
    if (c >= '0' && c <= '9')
    {
        return (uint8_t)(c - '0');
    }
    if (c >= 'a' && c <= 'f')
    {
        return (uint8_t)(c - 'a' + 10);
    }
    return (uint8_t)(c - 'A' + 10);
}

static uint16_t pts_gatt_scan_hex(const char **p, const char *end, uint8_t *out, int max_len)
{
    int count = 0;
    while (count < max_len && *p < end)
    {
        while (*p < end && !pts_gatt_is_hex(**p))
        {
            (*p)++;
        }
        if (*p + 1 >= end)
        {
            break;
        }
        if (!pts_gatt_is_hex(**p) || !pts_gatt_is_hex(*(*p + 1)))
        {
            break;
        }
        out[count++] = (uint8_t)((pts_gatt_hex_val(**p) << 4) | pts_gatt_hex_val(*(*p + 1)));
        (*p) += 2;
    }
    return (uint16_t)count;
}

/* ============================================================
 *  GATT server service definition
 *
 *  Service UUID 0x187F with the following attributes:
 *  handle offset  type              UUID     permissions
 *    +0   service  pri-svc          0x187F
 *    +1   char     FFDF  RD|WR|WR_CMD       no-sec
 *    +3   char     FFE0  RD|WR|WR_CMD|NTF|IND  no-sec  (long value, 255 bytes)
 *    +4   desc     2970  RD|WR
 *    +5   cccd     2902  no-sec
 *    +6   char     FFE1  RD|WR|WR_CMD|SIGNED_WR  MITM
 *    +8   char     FFE2  no-prop                  no-sec  (cannot read/write)
 *    +10  char     FFE3  RD|WR|WR_CMD             AUTHOR  (authorization required)
 *    +12  char     FFE4  RD|WR|WR_CMD             ENC     (insufficient enc key)
 *    +14  char     FFE5  RD|WR|WR_CMD             no-sec  (invalid offset)
 *    +16  char     FFE6  RD|WR|WR_CMD|NTF|IND     no-sec  (fixed size 10 bytes)
 *    +17  cccd     2902  no-sec
 * ============================================================ */

GATT_DECL_PRI_SERVICE(g_pts_gatt_test_service, 0x187F);

GATT_DECL_CHAR(g_pts_gatt_char_7f02,
               0xFFDF,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_char_long_7f04,
               0xFFE0,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_DESCRIPTOR(g_pts_gatt_desc_7f05,
                     0x2970,
                     ATT_RD_PERM | ATT_WR_PERM);

GATT_DECL_CCCD_DESCRIPTOR(g_pts_gatt_cccd_7f06,
                          ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_mitm_auth_7f08,
               0xFFE1,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_SIGNED_WR,
               ATT_RD_MITM_AUTH | ATT_WR_MITM_AUTH);

GATT_DECL_CHAR(g_pts_gatt_no_rw_7f0a,
               0xFFE2,
               GATT_NO_PROP,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_author_7f0c,
               0xFFE3,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_RD_AUTHOR | ATT_WR_AUTHOR);

GATT_DECL_CHAR(g_pts_gatt_enc_key_7f0e,
               0xFFE4,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_RD_ENC | ATT_WR_ENC);

GATT_DECL_CHAR(g_pts_gatt_inv_offset_7f10,
               0xFFE5,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_fixed_7f12,
               0xFFE6,
               GATT_RD_REQ | GATT_WR_REQ | GATT_WR_CMD | GATT_NTF_PROP | GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_CCCD_DESCRIPTOR(g_pts_gatt_fixed_cccd_7f13,
                          ATT_SEC_NONE);

static const gatt_attribute_t g_pts_gatt_svc_attr_list[] =
{
    gatt_attribute(g_pts_gatt_test_service),
    gatt_attribute(g_pts_gatt_char_7f02),
    gatt_attribute(g_pts_gatt_char_long_7f04),
    gatt_attribute(g_pts_gatt_desc_7f05),
    gatt_attribute(g_pts_gatt_cccd_7f06),
    gatt_attribute(g_pts_gatt_mitm_auth_7f08),
    gatt_attribute(g_pts_gatt_no_rw_7f0a),
    gatt_attribute(g_pts_gatt_author_7f0c),
    gatt_attribute(g_pts_gatt_enc_key_7f0e),
    gatt_attribute(g_pts_gatt_inv_offset_7f10),
    gatt_attribute(g_pts_gatt_fixed_7f12),
    gatt_attribute(g_pts_gatt_fixed_cccd_7f13),
};

/* ============================================================
 *  GATT server callback
 * ============================================================ */

static uint8_t g_pts_gatt_long_value[0xFF];
static uint16_t g_pts_gatt_cccd_7f06_value = 0;
static uint16_t g_pts_gatt_fixed_cccd_7f13_value = 0;

static bool pts_gatt_server_callback(gatt_svc_t *svc, gatt_server_event_t event,
                                     gatt_server_callback_param_t param)
{
    if (event == GATT_SERV_EVENT_DESC_READ)
    {
        gatt_server_desc_read_t *r = param.desc_read;
        if ((uint8_t *)r->desc_attr->attr_data == g_pts_gatt_desc_7f05)
        {
            uint16_t max_len = 32;
            if (r->value_offset > max_len)
            {
                r->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0,
                                g_pts_gatt_long_value + r->value_offset, max_len - r->value_offset);
            return true;
        }
        else if ((uint8_t *)r->desc_attr->attr_data == g_pts_gatt_cccd_7f06)
        {
            uint8_t val[2] = {CO_SPLIT_UINT16_LE(g_pts_gatt_cccd_7f06_value)};
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0, val, sizeof(val));
            return true;
        }
        else if ((uint8_t *)r->desc_attr->attr_data == g_pts_gatt_fixed_cccd_7f13)
        {
            uint8_t val[2] = {CO_SPLIT_UINT16_LE(g_pts_gatt_fixed_cccd_7f13_value)};
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0, val, sizeof(val));
            return true;
        }
        return false;
    }
    else if (event == GATT_SERV_EVENT_DESC_WRITE)
    {
        gatt_server_desc_write_t *w = param.desc_write;
        if ((uint8_t *)w->desc_attr->attr_data == g_pts_gatt_desc_7f05)
        {
            if (w->value_offset > 32)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            if (w->value_offset + w->value_len > 32)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                return false;
            }
            memcpy(g_pts_gatt_long_value + w->value_offset, w->value, w->value_len);
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        else if ((uint8_t *)w->desc_attr->attr_data == g_pts_gatt_cccd_7f06)
        {
            if (w->value_len >= 2)
            {
                g_pts_gatt_cccd_7f06_value = CO_COMBINE_UINT16_LE(w->value);
            }
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        else if ((uint8_t *)w->desc_attr->attr_data == g_pts_gatt_fixed_cccd_7f13)
        {
            if (w->value_len >= 2)
            {
                g_pts_gatt_fixed_cccd_7f13_value = CO_COMBINE_UINT16_LE(w->value);
            }
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        return false;
    }
    else if (event == GATT_SERV_EVENT_CHAR_READ)
    {
        gatt_server_char_read_t *r = param.char_read;
        if (r->character == g_pts_gatt_char_7f02)
        {
            uint16_t max_len = 22; /* MTU-1 */
            if (r->value_offset > max_len)
            {
                r->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0,
                                g_pts_gatt_long_value + r->value_offset, max_len - r->value_offset);
            return true;
        }
        else if (r->character == g_pts_gatt_char_long_7f04)
        {
            uint16_t max_len = 255;
            if (r->value_offset > max_len)
            {
                r->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0,
                                g_pts_gatt_long_value + r->value_offset, max_len - r->value_offset);
            return true;
        }
        else if (r->character == g_pts_gatt_mitm_auth_7f08)
        {
            uint8_t data[2] = {0xAA, 0xBB};
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0, data, sizeof(data));
            return true;
        }
        else if (r->character == g_pts_gatt_author_7f0c)
        {
            r->rsp_error_code = ATT_ERROR_INSUFF_AUTHOR;
            return false;
        }
        else if (r->character == g_pts_gatt_enc_key_7f0e)
        {
            r->rsp_error_code = ATT_ERROR_ENC_KEY_TOO_SHORT;
            return false;
        }
        else if (r->character == g_pts_gatt_inv_offset_7f10)
        {
            r->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
            return false;
        }
        else if (r->character == g_pts_gatt_fixed_7f12)
        {
            uint16_t max_len = 10; /* < MTU-3 */
            if (r->value_offset > max_len)
            {
                r->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            gatts_send_read_rsp(r->conn->connhdl, r->token, 0,
                                g_pts_gatt_long_value + r->value_offset, max_len - r->value_offset);
            return true;
        }
    }
    else if (event == GATT_SERV_EVENT_CHAR_WRITE)
    {
        gatt_server_char_write_t *w = param.char_write;
        if (w->character == g_pts_gatt_char_7f02)
        {
            uint16_t max_len = 22; /* MTU-1 */
            if (w->value_offset > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            if (w->value_offset + w->value_len > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                return false;
            }
            if (w->value_offset + w->value_len <= sizeof(g_pts_gatt_long_value))
            {
                memcpy(g_pts_gatt_long_value + w->value_offset, w->value, w->value_len);
            }
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        else if (w->character == g_pts_gatt_char_long_7f04)
        {
            uint16_t max_len = 255;
            if (w->value_offset > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            if (w->value_offset + w->value_len > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                return false;
            }
            if (w->value_offset + w->value_len <= sizeof(g_pts_gatt_long_value))
            {
                memcpy(g_pts_gatt_long_value + w->value_offset, w->value, w->value_len);
            }
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        else if (w->character == g_pts_gatt_mitm_auth_7f08)
        {
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
        else if (w->character == g_pts_gatt_author_7f0c)
        {
            w->rsp_error_code = ATT_ERROR_INSUFF_AUTHOR;
            return false;
        }
        else if (w->character == g_pts_gatt_enc_key_7f0e)
        {
            w->rsp_error_code = ATT_ERROR_ENC_KEY_TOO_SHORT;
            return false;
        }
        else if (w->character == g_pts_gatt_inv_offset_7f10)
        {
            w->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
            return false;
        }
        else if (w->character == g_pts_gatt_fixed_7f12)
        {
            uint16_t max_len = 10; /* < MTU-3 */
            if (w->value_offset > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_OFFSET;
                return false;
            }
            if (w->value_offset + w->value_len > max_len)
            {
                w->rsp_error_code = ATT_ERROR_INVALID_ATTR_VALUE_LEN;
                return false;
            }
            if (w->value_offset + w->value_len <= sizeof(g_pts_gatt_long_value))
            {
                memcpy(g_pts_gatt_long_value + w->value_offset, w->value, w->value_len);
            }
            gatts_send_write_rsp(w->conn->connhdl, w->token, ATT_ERROR_NO_ERROR);
            return true;
        }
    }
    return false;
}

/* ============================================================
 *  GATT client profile
 * ============================================================ */

#if BLE_GATT_CLIENT_SUPPORT

typedef struct
{
    gatt_prf_t head;
    gatt_peer_service_t   *peer_service;
    gatt_peer_character_t *peer_character;
} pts_cli_prf_t;

static uint8_t  g_pts_gattc_128_uuid_le[16];
static uint16_t g_pts_gattc_read_char_uuid;
static const uint8_t *g_pts_gattc_read_char_128_uuid;
static uint8_t  g_pts_gattc_prf_id;

static bool pts_gatt_client_callback(gatt_prf_t *prf, gatt_profile_event_t event,
                                     gatt_profile_callback_param_t param)
{
    switch (event)
    {
        case GATT_PROF_EVENT_SERVICE:
        {
            gatt_profile_service_t *p = param.service;
            DEBUG_INFO(0, "pts_gattc service %p uuid %x, cmpl %d",
                       p->service, p->service_uuid, p->discover_cmpl);
            if (g_pts_gattc_read_char_uuid || g_pts_gattc_read_char_128_uuid)
            {
                gattc_read_character_by_uuid_of_service(prf,
                                                        p->service->attr_handle, p->service->end_handle,
                                                        g_pts_gattc_read_char_uuid,
                                                        g_pts_gattc_read_char_uuid ? NULL : g_pts_gattc_read_char_128_uuid);
            }
            else
            {
                gattc_discover_all_include_of_service(prf, p->service);
                if (p->service_uuid % 2 == 0)
                {
                    gattc_discover_all_real_characters(prf, p->service);
                }
                else
                {
                    gattc_discover_all_characters(prf, p->service);
                }
            }
            break;
        }
        case GATT_PROF_EVENT_INCLUDE:
        {
            POSSIBLY_UNUSED gatt_profile_include_t *p = param.incl_service;
            DEBUG_INFO(0, "pts_gattc inc svc uuid %x, cmpl %d", p->service_uuid, p->discover_cmpl);
            break;
        }
        case GATT_PROF_EVENT_CHARACTER:
        {
            gatt_profile_character_t *p = param.character;
            bool notify = (p->char_prop & GATT_NTF_PROP) ? true : false;
            bool indicate = (p->char_prop & GATT_IND_PROP) ? true : false;
            DEBUG_INFO(0, "pts_gattc char_uuid %02x val_hdl %04x cmpl %d",
                       gatt_char_16_uuid_le(p->character), p->char_value_handle, p->discover_cmpl);
            if (p->char_value_handle != 0 && gatt_char_16_uuid_le(p->character) == 0)
            {
                DUMP8_I(gatt_char_128_uuid_le(p->character), 16);
            }
            if (notify || indicate)
            {
                gattc_discover_descriptor_by_character(prf, p->character);
            }
            break;
        }
        case GATT_PROF_EVENT_DESCRIPTOR:
        {
            gatt_profile_descriptor_t *p = param.descriptor;
            uint16_t cccd_config = (p->char_prop & GATT_NTF_PROP) ? GATT_CCCD_SET_NOTIFICATION : 0;
            cccd_config |= (p->char_prop & GATT_IND_PROP) ? GATT_CCCD_SET_INDICATION : 0;
            DEBUG_INFO(0, "pts_gattc desc_uuid %04x desc_hdl %04x cmpl %d",
                       p->desc_uuid, p->desc_handle, p->discover_cmpl);
            if (p->desc_uuid_le)
            {
                DUMP8_I(p->desc_uuid_le, 16);
            }
            if (cccd_config && p->desc_uuid == GATT_DESC_UUID_CHAR_CLIENT_CONFIG)
            {
                uint8_t data_le[2] = {CO_SPLIT_UINT16_LE(cccd_config)};
                gattc_write_descriptor_by_handle(prf, p->desc_handle, data_le, sizeof(uint16_t));
            }
            break;
        }
        case GATT_PROF_EVENT_CHAR_WRITE_RSP:
        {
            gatt_profile_char_write_rsp_t *p = param.char_write_rsp;
            DEBUG_INFO(0, "pts_gattc write_rsp hdl %04x err %d op %d",
                       p->attr_handle, p->error_code, p->req_opcode);
            if (p->value_write)
            {
                DUMP8_I(p->value_write, p->value_write_len);
            }
            break;
        }
        case GATT_PROF_EVENT_DESC_WRITE_RSP:
        {
            gatt_profile_desc_write_rsp_t *p = param.desc_write_rsp;
            DEBUG_INFO(0, "pts_gattc desc_write_rsp hdl %04x err %d op %d",
                       p->attr_handle, p->error_code, p->req_opcode);
            if (p->value_write)
            {
                DUMP8_I(p->value_write, p->value_write_len);
            }
            break;
        }
        default:
            break;
    }
    return true;
}

#endif /* BLE_GATT_CLIENT_SUPPORT */

/* ============================================================
 *  Server commands
 * ============================================================ */

/* [BLE,gatts_change_service] — register PTS test service (once) */
static void pts_gatts_change_service(const char *param, uint32_t param_len)
{
    static uint8_t service_added;
    gatts_cfg_t cfg = {0};
    if (service_added)
    {
        return;
    }
    service_added = 1;
    cfg.eatt_preferred = true;
    gatts_register_service(g_pts_gatt_svc_attr_list,
                           sizeof(g_pts_gatt_svc_attr_list) / sizeof(g_pts_gatt_svc_attr_list[0]),
                           pts_gatt_server_callback, &cfg);
}

/* [BLE,gatts_send_notify|Ntf00Ind01 HandleCount CharValueHandles...]
 *   If HandleCount==0 uses default char long_7f04.
 *   Handles are 2-byte big-endian each, up to 3 handles.
 */
static void pts_gatts_send_notify(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gatt_char_notify_by_handle_t notify[3];
    uint8_t send_indication = 0;
    uint8_t handle_count = 0;
    uint8_t char_value_handles[6] = {0};
    uint8_t notify_data[21] = {0};
    uint16_t len;

    len = pts_gatt_scan_hex(&param, end, &send_indication, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_gatt_scan_hex(&param, end, &handle_count, 1);
    if (len != 1)
    {
        return;
    }

    if (handle_count)
    {
        if (handle_count > 3)
        {
            handle_count = 3;
        }
        len = pts_gatt_scan_hex(&param, end, char_value_handles, 2 * handle_count);
        if (len != 2 * handle_count)
        {
            return;
        }
        len = pts_gatt_scan_hex(&param, end, notify_data, 1);
        if (len != 1)
        {
            return;
        }
        if (notify_data[0] > sizeof(notify_data) - 1)
        {
            return;
        }
        len = pts_gatt_scan_hex(&param, end, &notify_data[1], notify_data[0]);
        if (len != notify_data[0])
        {
            return;
        }

        for (uint8_t i = 0; i < handle_count; i++)
        {
            notify[i].char_value_handle = CO_COMBINE_UINT16_BE(char_value_handles + 2 * i);
            notify[i].value_len         = notify_data[0];
            notify[i].value             = &notify_data[1];
        }

        if (send_indication)
        {
            gatts_send_indication_by_handle(GAP_ALL_CONNS, notify);
        }
        else if (handle_count == 1)
        {
            gatts_send_notification_by_handle(GAP_ALL_CONNS, notify);
        }
        else
        {
            gatts_send_multi_notifications_by_handle(GAP_ALL_CONNS, notify, handle_count);
        }
    }
    else
    {
        gatt_char_notify_t n = {0};
        n.service   = g_pts_gatt_test_service;
        n.character = g_pts_gatt_char_long_7f04;
        if (send_indication)
        {
            gatts_send_value_indication(GAP_ALL_CONNS, &n, notify_data, sizeof(notify_data));
        }
        else
        {
            gatts_send_value_notification(GAP_ALL_CONNS, &n, notify_data, sizeof(notify_data));
        }
    }
}

/* ============================================================
 *  Client commands
 * ============================================================ */

#if BLE_GATT_CLIENT_SUPPORT

/* [BLE,gattc_add_test_profile] — register PTS test profile (once) */
static void pts_gattc_add_profile(const char *param, uint32_t param_len)
{
    static uint8_t profile_added;
    gattc_cfg_t prf_cfg = {0};
    if (profile_added)
    {
        return;
    }
    profile_added = 1;
    prf_cfg.eatt_preferred = true;
    prf_cfg.enc_required   = true;
    g_pts_gattc_prf_id = gattc_register_profile(pts_gatt_client_callback, &prf_cfg);
}

/* [BLE,gattc_crate_eatt|Conidx] */
static void pts_gattc_create_eatt(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    gatt_create_eatt_bearer(gap_zero_based_ble_conidx_as_hdl(conidx));
}

/* [BLE,gattc_disconnect_eatt|Conidx] */
static void pts_gattc_disconnect_eatt(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    gatt_disconnect_eatt_bearers(gap_zero_based_ble_conidx_as_hdl(conidx), true);
}

/* [BLE,gattc_disc_all_services|Conidx] */
static void pts_gattc_discover_all_services(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    g_pts_gattc_read_char_uuid      = 0;
    g_pts_gattc_read_char_128_uuid  = NULL;
    gattc_discover_all_primary_services(g_pts_gattc_prf_id,
                                        gap_zero_based_ble_conidx_as_hdl(conidx));
}

/* [BLE,gattc_disc_service_by_uuid|Conidx_UUID16BE]  e.g. 002700 */
static void pts_gattc_discover_service_by_uuid(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, uuid_be[2] = {0};
    pts_cli_prf_t *prf;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, uuid_be, 2) != 2)
    {
        return;
    }

    prf = (pts_cli_prf_t *)gattc_get_profile(g_pts_gattc_prf_id,
                                             gap_zero_based_ble_conidx_as_hdl(conidx));
    if (!prf)
    {
        return;
    }
    gattc_discover_service(&prf->head, CO_COMBINE_UINT16_BE(uuid_be), NULL);
}

/* [BLE,gattc_disc_char_by_uuid|Conidx_UUID16BE]  or  Conidx_0000_UUID128LE */
static void pts_gattc_discover_char_by_uuid(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, uuid_be[2] = {0};

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, uuid_be, 2) != 2)
    {
        return;
    }

    g_pts_gattc_read_char_uuid = CO_COMBINE_UINT16_BE(uuid_be);
    if (g_pts_gattc_read_char_uuid == 0)
    {
        if (pts_gatt_scan_hex(&param, end, g_pts_gattc_128_uuid_le, 16) != 16)
        {
            return;
        }
        g_pts_gattc_read_char_128_uuid = g_pts_gattc_128_uuid_le;
    }
    else
    {
        g_pts_gattc_read_char_128_uuid = NULL;
    }
    gattc_discover_all_primary_services(g_pts_gattc_prf_id,
                                        gap_zero_based_ble_conidx_as_hdl(conidx));
}

/* [BLE,gattc_disc_desc_by_handle|Conidx_CharValueHandle(2B)_EndHandle(2B)] */
static void pts_gattc_discover_desc_by_handle(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, vhdl[2] = {0}, ehdl[2] = {0};
    pts_cli_prf_t *prf;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, vhdl, 2) != 2)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, ehdl, 2) != 2)
    {
        return;
    }

    prf = (pts_cli_prf_t *)gattc_get_profile(g_pts_gattc_prf_id,
                                             gap_zero_based_ble_conidx_as_hdl(conidx));
    if (!prf)
    {
        return;
    }
    gattc_discover_descriptor_by_value_handle(&prf->head,
                                              CO_COMBINE_UINT16_BE(vhdl), CO_COMBINE_UINT16_BE(ehdl), 0);
}

/* [BLE,gattc_read_char_by_uuid|Conidx_UUID16BE]  or  Conidx_0000_UUID128LE */
static void pts_gattc_read_char_by_uuid(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, uuid_be[2] = {0}, uuid_128[16] = {0};
    pts_cli_prf_t *prf;
    uint16_t UUID;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, uuid_be, 2) != 2)
    {
        return;
    }
    UUID = CO_COMBINE_UINT16_BE(uuid_be);
    if (UUID == 0)
    {
        if (pts_gatt_scan_hex(&param, end, uuid_128, 16) != 16)
        {
            return;
        }
    }

    prf = (pts_cli_prf_t *)gattc_get_profile(g_pts_gattc_prf_id,
                                             gap_zero_based_ble_conidx_as_hdl(conidx));
    if (!prf)
    {
        return;
    }
    gattc_read_character_by_uuid_of_service(&prf->head, 0x0001, 0xFFFF,
                                            UUID, UUID ? NULL : uuid_128);
}

/* [BLE,gattc_signed_write|Conidx_AttrHandle(2B)_Len_Data] */
static void pts_gattc_signed_write(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gatt_prf_t prf = {0};
    uint8_t conidx = 0, attr_hdl[2] = {0}, data_len = 0, data[32] = {0};

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, attr_hdl, 2) != 2)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &data_len, 1) != 1)
    {
        return;
    }
    if (data_len && pts_gatt_scan_hex(&param, end, data, data_len) != data_len)
    {
        return;
    }

    prf.prf_id  = g_pts_gattc_prf_id ? g_pts_gattc_prf_id : GATT_PRF_NONE;
    prf.con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);
    prf.connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    gattc_send_signed_write_cmd(&prf, CO_COMBINE_UINT16_BE(attr_hdl), data, data_len);
}

/* [BLE,gattc_read_req|Conidx_AttrHandle(2B)_Char00Desc01_EATT] */
static void pts_gattc_read_request(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gatt_prf_t prf = {0};
    uint8_t conidx = 0, attr_hdl[2] = {0}, read_desc = 0, use_eatt = 0;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, attr_hdl, 2) != 2)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &read_desc, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &use_eatt, 1) != 1)
    {
        return;
    }

    prf.prf_id  = use_eatt ? GATT_PRF_LAST_ID : GATT_PRF_NONE;
    prf.con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);
    prf.connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    if (read_desc)
    {
        gattc_read_descriptor_by_handle(&prf, CO_COMBINE_UINT16_BE(attr_hdl), true);
    }
    else
    {
        gattc_read_character_by_handle(&prf, CO_COMBINE_UINT16_BE(attr_hdl), true);
    }
}

/* [BLE,gattc_multi_read|Conidx_Count_Handles(2B each)_IsMultiVar_HasValueLens_ValueLens]
 *   up to 3 handles
 */
static void pts_gattc_multi_read(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, count = 0, attr_handles[6] = {0};
    uint8_t is_multi_var = 0, has_value_lens = 0, value_lens[3] = {0};
    pts_cli_prf_t *prf;
    uint16_t handles[3], lens[3];
    int i;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &count, 1) != 1)
    {
        return;
    }
    if (count == 0 || count > 3)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, attr_handles, count * 2) != (uint16_t)(count * 2))
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &is_multi_var, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &has_value_lens, 1) != 1)
    {
        return;
    }
    if (has_value_lens && pts_gatt_scan_hex(&param, end, value_lens, count) != count)
    {
        return;
    }

    prf = (pts_cli_prf_t *)gattc_get_profile(g_pts_gattc_prf_id,
                                             gap_zero_based_ble_conidx_as_hdl(conidx));
    if (!prf)
    {
        return;
    }
    for (i = 0; i < count; i++)
    {
        handles[i] = CO_COMBINE_UINT16_BE(attr_handles + 2 * i);
        lens[i] = has_value_lens ? value_lens[i] : 0;
    }
    gattc_read_multi_char_values(&prf->head, is_multi_var ? true : false,
                                 count, handles, has_value_lens ? lens : NULL);
}

/* [BLE,gattc_write_req|Conidx_AttrHandle(2B)_Char00Desc01_WriteCmd_DataLen_Data] */
static void pts_gattc_write_request(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gatt_prf_t prf = {0};
    uint8_t conidx = 0, attr_hdl[2] = {0};
    uint8_t write_desc = 0, write_cmd = 0, data_len = 0, data[64] = {0};

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, attr_hdl, 2) != 2)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &write_desc, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &write_cmd, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &data_len, 1) != 1)
    {
        return;
    }
    if (data_len && data_len <= 16)
    {
        if (pts_gatt_scan_hex(&param, end, data, data_len) != data_len)
        {
            return;
        }
    }

    prf.prf_id  = g_pts_gattc_prf_id ? g_pts_gattc_prf_id : GATT_PRF_NONE;
    prf.con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);
    prf.connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    if (write_desc)
    {
        gattc_write_descriptor_by_handle(&prf, CO_COMBINE_UINT16_BE(attr_hdl), data, data_len);
    }
    else
    {
        gattc_write_character_by_handle(&prf, CO_COMBINE_UINT16_BE(attr_hdl), data, data_len, write_cmd);
    }
}

/* [BLE,gattc_prep_write|Conidx_AttrHandle(2B)_Prepare00Execute01_CancelOrOffset_DataLen_Data] */
static void pts_gattc_prepare_write(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gatt_prf_t prf = {0};
    uint8_t conidx = 0, attr_hdl[2] = {0};
    uint8_t write_execute = 0, cancel_or_offset = 0, data_len = 0, data[64] = {0};

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, attr_hdl, 2) != 2)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &write_execute, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &cancel_or_offset, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &data_len, 1) != 1)
    {
        return;
    }
    if (data_len && data_len <= 16)
    {
        if (pts_gatt_scan_hex(&param, end, data, data_len) != data_len)
        {
            return;
        }
    }

    prf.prf_id  = g_pts_gattc_prf_id ? g_pts_gattc_prf_id : GATT_PRF_NONE;
    prf.con_idx = gap_zero_based_conidx_to_ble_conidx(conidx);
    prf.connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    if (write_execute)
    {
        gattc_prepare_write_execute(&prf, cancel_or_offset ? false : true);
    }
    else
    {
        gattc_prepare_write_by_handle(&prf, CO_COMBINE_UINT16_BE(attr_hdl), cancel_or_offset, data, data_len);
    }
}

/* [BLE,gattc_send_data|Conidx_Eatt_DataLen_Data] */
static void pts_gattc_send_data(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, eatt_preferred = 0, data_len = 0, data[16] = {0};

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &eatt_preferred, 1) != 1)
    {
        return;
    }
    if (pts_gatt_scan_hex(&param, end, &data_len, 1) != 1)
    {
        return;
    }
    if (!data_len)
    {
        return;
    }
    if (data_len > sizeof(data))
    {
        data_len = sizeof(data);
    }
    if (pts_gatt_scan_hex(&param, end, data, data_len) != data_len)
    {
        return;
    }
    gattc_send_l2cap_packet(gap_zero_based_ble_conidx_as_hdl(conidx), data, data_len,
                            eatt_preferred ? true : false);
}

/* [BLE,gattc_restore_cache|Conidx] — restore a fixed dummy service cache entry */
static void pts_gattc_restore_cache(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;

    if (pts_gatt_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }

    static const gattc_cache_desc_t descs =
    {
        .desc_hdl = 0x1237, .uuid_len = 2, .uuid = {0x12, 0x56},
    };
    static const gattc_cache_char_t chars =
    {
        .handle = 0x1237, .val_hdl = 0x1238, .end_hdl = 0x1239,
        .prop = 0xFF, .reliable_write = true, .writable_aux = true,
        .uuid_len = 2, .uuid = {0x12, 0x78},
        .desc_count = 1, .p_desc = &descs,
    };
    static const gattc_cache_inc_svc_t incs =
    {
        .handle = 0x1235, .start_hdl = 0x1357, .end_hdl = 0x1368,
        .uuid_len = 2, .uuid = {0x12, 0x58},
    };
    static const gattc_cache_svc_t svcs =
    {
        .shdl = 0x1234, .ehdl = 0x1256,
        .uuid_len = 2, .uuid = {0x12, 0x34},
        .inc_svc_count = 1, .char_count = 1,
        .p_inc_svc = &incs, .p_char = &chars,
    };
    gatts_client_restore_service(gap_zero_based_ble_conidx_as_hdl(conidx), 1, &svcs);
}

#endif /* BLE_GATT_CLIENT_SUPPORT */

/* ============================================================
 *  Command table
 * ============================================================ */

static const app_bt_host_cmd_table_t g_gatt_pts_cmd_table[] =
{
    /* server */
    { "gatts_change_service",       pts_gatts_change_service   },
    { "gatts_send_notify",          pts_gatts_send_notify      },
#if BLE_GATT_CLIENT_SUPPORT
    /* client */
    { "gattc_add_test_profile",     pts_gattc_add_profile            },
    { "gattc_crate_eatt",           pts_gattc_create_eatt            },
    { "gattc_disconnect_eatt",      pts_gattc_disconnect_eatt        },
    { "gattc_disc_all_services",    pts_gattc_discover_all_services  },
    { "gattc_disc_service_by_uuid", pts_gattc_discover_service_by_uuid },
    { "gattc_disc_char_by_uuid",    pts_gattc_discover_char_by_uuid  },
    { "gattc_disc_desc_by_handle",  pts_gattc_discover_desc_by_handle },
    { "gattc_read_char_by_uuid",    pts_gattc_read_char_by_uuid      },
    { "gattc_signed_write",         pts_gattc_signed_write           },
    { "gattc_read_req",             pts_gattc_read_request           },
    { "gattc_multi_read",           pts_gattc_multi_read             },
    { "gattc_write_req",            pts_gattc_write_request          },
    { "gattc_prep_write",           pts_gattc_prepare_write          },
    { "gattc_send_data",            pts_gattc_send_data              },
    { "gattc_restore_cache",        pts_gattc_restore_cache          },
#endif
};

#endif /// BQB_PROFILE_TEST

/* ============================================================
 *  Registration
 * ============================================================ */

void app_pts_ble_gatt_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_gatt_pts_cmd_table) / sizeof(g_gatt_pts_cmd_table[0]),
        g_gatt_pts_cmd_table);
#endif
}
