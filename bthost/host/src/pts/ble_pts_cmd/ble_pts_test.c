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

/*
 * PTS BLE GAP/GATT standard service implementation.
 *
 * Registers the mandatory GAP and GATT primary services (and their characteristics)
 * required for PTS/BQB certification, plus a GATT client profile that discovers and
 * reads the peer's GAP/GATT services.
 *
 * This is intentionally minimal: it mirrors app_ble_gatt_standard_service_init()
 * from bthost/host/src/service/ble_app_new/src/app_ble.c but has no dependency on
 * the application layer.  Only interfaces under bthost/host/src/stack/ are used.
 *
 * External entry points (declared in ble_pts_test_cmd.h are NOT added here —
 * call pts_ble_gap_gatt_service_init() / pts_ble_gap_gatt_service_deinit() directly):
 *
 *   void pts_ble_gap_gatt_service_init(void)
 *   void pts_ble_gap_gatt_service_deinit(void)
 *   void pts_ble_gap_gatt_mtu_exchange(uint16_t connhdl, uint16_t preferred_mtu)
 *   void pts_ble_gap_gatt_discover(uint16_t connhdl)
 */

#include "gap_service.h"
#include "gap_i.h"
#include "gatt_service.h"
#include "bt_common_define.h"
#include "bthost_logger.h"
#include "app_pts_bthost.h"
#include "gaf_prf.h"

#if defined(BQB_PROFILE_TEST)

#ifndef BTHOST_MIDDLEWARE
extern void app_gaf_earbuds_deinit(void);
extern void app_gaf_mobile_deinit(void);
extern void app_ble_deinit(void);
#endif

extern void pts_bap_service_init(void);
extern void pts_mcp_service_init(void);
extern void pts_ccp_service_init(void);
extern void pts_vcp_service_init(void);
extern void pts_micp_service_init(void);
extern void pts_vap_service_init(void);
extern void pts_csip_service_init(void);

uint8_t g_local_pts_irk[GAP_KEY_LEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10};
uint8_t g_local_pts_csrk[GAP_KEY_LEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10};
uint8_t g_local_pts_ltk[GAP_KEY_LEN] = {0x00};

/* -------------------------------------------------------------------------

 * GAP Service attribute declarations
 * Mirrors app_ble.c g_gap_service_attr_list (mandatory chars + optional chars).
 * ------------------------------------------------------------------------- */

GATT_DECL_PRI_SERVICE(g_pts_gap_service, GATT_UUID_GAP_SERVICE);

GATT_DECL_CHAR(g_pts_gap_device_name,
               GATT_CHAR_UUID_DEVICE_NAME,
               GATT_RD_REQ | GATT_WR_REQ,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gap_appearance,
               GATT_CHAR_UUID_APPEARANCE,
               GATT_RD_REQ | GATT_WR_REQ,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gap_central_addr_reso,
               GATT_CHAR_UUID_CENTRAL_ADDRESS_RESOLUTION,
               GATT_RD_REQ,
               ATT_SEC_NONE);

GATT_DECL_OPTIONAL_CHAR_WITH_CONST_VALUE(g_pts_gap_rpa_only,
                                         GATT_CHAR_UUID_RPA_ONLY,
                                         GATT_RD_REQ,
                                         ATT_SEC_NONE,
                                         0x00);

GATT_DECL_OPTIONAL_CHAR(g_pts_gap_ppcp,
                        GATT_CHAR_UUID_PERIPH_PREFER_CONN_PARAMS,
                        GATT_RD_REQ,
                        ATT_SEC_NONE);

static const gatt_attribute_t g_pts_gap_service_attr_list[] =
{
    gatt_attribute(g_pts_gap_service),
    gatt_attribute(g_pts_gap_device_name),
    gatt_attribute(g_pts_gap_appearance),
    gatt_attribute(g_pts_gap_central_addr_reso),
    gatt_attribute(g_pts_gap_rpa_only),
    gatt_attribute(g_pts_gap_ppcp),
};

/* -------------------------------------------------------------------------
 * GATT Service attribute declarations
 * Mirrors app_ble.c g_gatt_service_attr_list.
 * ------------------------------------------------------------------------- */

GATT_DECL_PRI_SERVICE(g_pts_gatt_service, GATT_UUID_GATT_SERVICE);

GATT_DECL_CHAR(g_pts_gatt_service_changed,
               GATT_CHAR_UUID_SERVICE_CHANGED,
               GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_CCCD_DESCRIPTOR(g_pts_gatt_service_changed_cccd,
                          ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_client_supp_features,
               GATT_CHAR_UUID_CLIENT_SUPP_FEATURES,
               GATT_RD_REQ | GATT_WR_REQ,
               ATT_SEC_NONE);

GATT_DECL_CHAR(g_pts_gatt_server_supp_features,
               GATT_CHAR_UUID_SERVER_SUPP_FEATURES,
               GATT_RD_REQ,
               ATT_SEC_NONE);

GATT_DECL_OPTIONAL_CHAR(g_pts_gatt_database_hash,
                        GATT_CHAR_UUID_DATABASE_HASH,
                        GATT_RD_REQ,
                        ATT_SEC_NONE);

static const gatt_attribute_t g_pts_gatt_service_attr_list[] =
{
    gatt_attribute(g_pts_gatt_service),
    gatt_attribute(g_pts_gatt_service_changed),
    gatt_attribute(g_pts_gatt_service_changed_cccd),
    gatt_attribute(g_pts_gatt_client_supp_features),
    gatt_attribute(g_pts_gatt_server_supp_features),
    gatt_attribute(g_pts_gatt_database_hash), /* keep last */
};

#define PTS_GATT_SVC_ATTR_COUNT  (sizeof(g_pts_gatt_service_attr_list) / \
                                  sizeof(g_pts_gatt_service_attr_list[0]))

/* -------------------------------------------------------------------------
 * Module state
 * ------------------------------------------------------------------------- */

typedef struct
{
    uint8_t  gatt_user_lid;
    uint8_t  gattc_profile_id;
    bool     initialized;
    uint32_t hash_read_token[BLE_CONNECTION_MAX];
} pts_gap_gatt_state_t;

static pts_gap_gatt_state_t g_pts_gg =
{
    .gatt_user_lid    = GATT_SRV_USR_INVALID,
    .gattc_profile_id = 0xFF,
    .initialized      = false,
};

/* GAP GATT Service API */

/* -------------------------------------------------------------------------
 * GATT Server callback
 * Handles GAP and GATT service read/write events for PTS.
 * ------------------------------------------------------------------------- */

static void pts_gatt_gen_local_hash_complete(uint16_t connhdl, int error_code, const uint8_t *hash)
{
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);
    if (conn == NULL)
    {
        return;
    }

    uint8_t conidx = gap_zero_based_conidx(conn->con_idx);
    uint32_t token = g_pts_gg.hash_read_token[conidx < BLE_CONNECTION_MAX ? conidx : 0];

    if (error_code || hash == NULL)
    {
        DEBUG_INFO(0, "pts db hash gen failed err %d", error_code);
        gatts_send_read_rsp(connhdl, token, ATT_ERROR_DATABASE_OUT_OF_SYNC, NULL, 0);
        return;
    }

    DEBUG_INFO(0, "pts db hash connhdl %04x hash[0..3] %08x", connhdl,
               CO_COMBINE_UINT32_BE(hash));
    gatts_send_read_rsp(connhdl, token, 0, hash, GAP_KEY_LEN);
}

static void pts_gatt_recv_database_hash_request(uint8_t conidx, uint16_t connhdl, uint32_t token)
{
    uint8_t safe_idx = gap_zero_based_conidx(conidx);
    g_pts_gg.hash_read_token[safe_idx < BLE_CONNECTION_MAX ? safe_idx : 0] = token;
    gatts_gen_visible_svc_database_hash(connhdl, pts_gatt_gen_local_hash_complete);
}

static bool pts_gatt_server_callback(gatt_svc_t *svc,
                                     gatt_server_event_t event,
                                     gatt_server_callback_param_t param)
{
    gap_config_t cfg = gap_get_config();

    switch (event)
    {
        case GATT_SERV_EVENT_REG_SRVC_CMP:
            DEBUG_INFO(0, "pts gap/gatt svc registered status %d", param.reg_svc_cmp->status);
            break;

        case GATT_SERV_EVENT_CONN_OPENED:
            DEBUG_INFO(0, "pts gap/gatt svc conn opened svc %p", (void *)param.opened->service);
            break;

        case GATT_SERV_EVENT_CONN_CLOSED:
            break;

        case GATT_SERV_EVENT_MTU_CHANGED:
            DEBUG_INFO(0, "pts gatt mtu changed connhdl %04x mtu %d",
                       param.mtu_changed->conn->connhdl,
                       param.mtu_changed->mtu);
            break;

        case GATT_SERV_EVENT_CHAR_READ:
        {
            gatt_server_char_read_t *p = param.char_read;
            const uint8_t *c = p->character;

            if (c == g_pts_gap_device_name)
            {
                uint8_t name_len = 0;
                const char *name = gap_local_le_name(&name_len);
                if (name == NULL || name_len == 0 || p->value_offset > name_len)
                {
                    return false;
                }
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0,
                                    (const uint8_t *)name + p->value_offset,
                                    name_len - p->value_offset);
                return true;
            }
            else if (c == g_pts_gap_appearance)
            {
                /* Report unknown appearance (0x0000) */
                uint8_t appearance[2] = {0x00, 0x00};
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, appearance, sizeof(appearance));
                return true;
            }
            else if (c == g_pts_gap_central_addr_reso)
            {
                uint8_t reso = cfg.address_reso_support ? 1 : 0;
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &reso, sizeof(reso));
                return true;
            }
            else if (c == g_pts_gap_ppcp)
            {
                /* All fields 0xFFFF = no specific preference */
                uint8_t ppcp[8];
                memset(ppcp, 0xFF, sizeof(ppcp));
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, ppcp, sizeof(ppcp));
                return true;
            }
            else if (c == g_pts_gatt_client_supp_features)
            {
                gap_conn_item_t *conn = p->conn;
                if (conn)
                {
                    uint8_t peer_client_supp_features = 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_eatt_bearer ? GATT_CLIENT_FEAT_EATT_BEARER : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_robust_caching ? GATT_CLIENT_FEAT_ROBUST_CACHING : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_recv_multi_notify ? GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY : 0;
                    gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &peer_client_supp_features, sizeof(uint8_t));
                    return true;
                }
            }
            else if (c == g_pts_gatt_server_supp_features)
            {
                uint8_t features = GATT_SERVER_FEAT_EATT_BEARER;
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &features, sizeof(uint8_t));
                return true;
            }
            else if (c == g_pts_gatt_database_hash)
            {
                pts_gatt_recv_database_hash_request(svc->con_idx, svc->connhdl, p->token);
                return true;
            }
            break;
        }

        case GATT_SERV_EVENT_CHAR_WRITE:
        {
            gatt_server_char_write_t *p = param.char_write;
            const uint8_t *c = p->character;

            if (c == g_pts_gap_device_name)
            {
                if (p->value_offset == 0 && p->value_len && p->value)
                {
                    DEBUG_INFO(0, "pts gap device name written len %d", p->value_len);
                }
                else
                {
                    p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                }
            }
            else if (c == g_pts_gap_appearance)
            {
                if (p->value_offset == 0 && p->value_len == sizeof(uint16_t))
                {
                    DEBUG_INFO(0, "pts gap appearance written %04x", CO_COMBINE_UINT16_LE(p->value));
                }
                else
                {
                    p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                }
            }
            else if (c == g_pts_gatt_client_supp_features)
            {
                if (p->conn && p->value_offset == 0 && p->value_len)
                {
                    /* Spec: client shall not clear bits it has already set */
                    uint8_t cur = 0;
                    cur |= p->conn->peer.gatt_client_supp_eatt_bearer     ? GATT_CLIENT_FEAT_EATT_BEARER    : 0;
                    cur |= p->conn->peer.gatt_client_supp_robust_caching  ? GATT_CLIENT_FEAT_ROBUST_CACHING : 0;
                    cur |= p->conn->peer.gatt_client_supp_recv_multi_notify ? GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY : 0;
                    if ((p->value[0] & cur) == cur)
                    {
                        uint8_t new_feat = p->value[0];
                        p->conn->peer.gatt_client_supp_eatt_bearer      = (new_feat & GATT_CLIENT_FEAT_EATT_BEARER)      ? 1 : 0;
                        p->conn->peer.gatt_client_supp_robust_caching   = (new_feat & GATT_CLIENT_FEAT_ROBUST_CACHING)   ? 1 : 0;
                        p->conn->peer.gatt_client_supp_recv_multi_notify = (new_feat & GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY) ? 1 : 0;
                        DEBUG_INFO(0, "pts gatt client supp features %02x connhdl %04x", new_feat, p->conn->connhdl);
                    }
                    else
                    {
                        p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                    }
                }
            }

            /* Always send write response — error code already set in p->rsp_error_code */
            gatts_send_write_rsp(p->conn->connhdl, p->token, p->rsp_error_code);
            break;
        }

        case GATT_SERV_EVENT_DESC_READ:
        {
            /* CCCD read: return the current subscription state (default: 0x0000) */
            gatt_server_desc_read_t *p = param.desc_read;
            uint16_t cccd_val = 0x0002; /* indicate enabled for service-changed */
            gatts_send_read_rsp(p->conn->connhdl, p->token, 0,
                                (uint8_t *)&cccd_val, sizeof(cccd_val));
            break;
        }

        case GATT_SERV_EVENT_DESC_WRITE:
        {
            /* CCCD write — stack handles subscription tracking; just ack */
            gatt_server_desc_write_t *p = param.desc_write;
            gatts_send_write_rsp(p->conn->connhdl, p->token, p->rsp_error_code);
            break;
        }

        case GATT_SERV_EVENT_INDICATE_CFM:
            DEBUG_INFO(0, "pts gatt indicate cfm connhdl %04x",
                       param.confirm->conn->connhdl);
            break;

        case GATT_SERV_EVENT_NTF_TX_DONE:
        case GATT_SERV_EVENT_CONN_UPDATED:
        case GATT_SERV_EVENT_CONN_ENCRYPTED:
        case GATT_SERV_EVENT_EATT_CREATED:
        default:
            break;
    }
    return false;
}

/* -------------------------------------------------------------------------
 * GATT Client profile callback
 * Discovers GAP/GATT service characteristics and logs read responses.
 * ------------------------------------------------------------------------- */

#if BLE_GATT_CLIENT_SUPPORT

static bool pts_gatt_client_callback(gatt_prf_t *prf,
                                     gatt_profile_event_t event,
                                     gatt_profile_callback_param_t param)
{
    switch (event)
    {
        case GATT_PROF_EVENT_OPENED:
            DEBUG_INFO(0, "pts gattc opened connhdl %04x conidx %d",
                       prf->connhdl, prf->con_idx);
            /* Kick off MTU exchange + GAP/GATT service discovery */
            gatt_start_att_mtu_exchange(prf->connhdl, 0);
            gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
            gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);
            break;

        case GATT_PROF_EVENT_CLOSED:
            DEBUG_INFO(0, "pts gattc closed connhdl %04x", prf->connhdl);
            break;

        case GATT_PROF_EVENT_MTU_CHANGED:
            DEBUG_INFO(0, "pts gattc mtu changed connhdl %04x mtu %d",
                       prf->connhdl,
                       param.mtu_changed ? param.mtu_changed->mtu : 0);
            break;

        case GATT_PROF_EVENT_CONN_ENCRYPTED:
            /* Re-discover on encryption to pick up any new handles */
            gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
            gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);
            break;

        case GATT_PROF_EVENT_SERVICE_CHANGED:
            DEBUG_INFO(0, "pts gattc peer service changed connhdl %04x", prf->connhdl);
            gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
            gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);
            break;

        case GATT_PROF_EVENT_SERVICE:
        {
            gatt_profile_service_t *p = param.service;
            if (p->error_code != ATT_ERROR_NO_ERROR)
            {
                DEBUG_INFO(0, "pts gattc svc uuid %04x not found err %02x",
                           p->service_uuid, p->error_code);
                break;
            }
            DEBUG_INFO(0, "pts gattc svc uuid %04x found handles %04x-%04x",
                       p->service_uuid,
                       p->service ? p->service->attr_handle : 0,
                       p->service ? p->service->end_handle   : 0);
            gattc_discover_all_characters(prf, p->service);
            break;
        }

        case GATT_PROF_EVENT_CHARACTER:
        {
            gatt_profile_character_t *p = param.character;
            if (p->error_code != ATT_ERROR_NO_ERROR)
            {
                DEBUG_INFO(0, "pts gattc char uuid %04x err %02x",
                           p->char_uuid, p->error_code);
                break;
            }
            DEBUG_INFO(0, "pts gattc char uuid %04x val_hdl %04x prop %02x",
                       p->char_uuid,
                       p->character ? p->character->char_value_handle : 0,
                       p->character ? p->character->char_prop : 0);

            if (p->service->service_uuid == GATT_UUID_GAP_SERVICE)
            {
                /* Read all readable GAP characteristics */
                if (p->char_uuid == GATT_CHAR_UUID_DEVICE_NAME         ||
                        p->char_uuid == GATT_CHAR_UUID_APPEARANCE           ||
                        p->char_uuid == GATT_CHAR_UUID_CENTRAL_ADDRESS_RESOLUTION ||
                        p->char_uuid == GATT_CHAR_UUID_RPA_ONLY             ||
                        p->char_uuid == GATT_CHAR_UUID_PERIPH_PREFER_CONN_PARAMS)
                {
                    gattc_read_character_value(prf, p->character);
                }
            }
            else if (p->service->service_uuid == GATT_UUID_GATT_SERVICE)
            {
                if (p->char_uuid == GATT_CHAR_UUID_SERVICE_CHANGED)
                {
                    /* Subscribe to Service Changed indications */
                    gattc_write_cccd_descriptor(prf, p->character, false, true);
                }
                else if (p->char_uuid == GATT_CHAR_UUID_CLIENT_SUPP_FEATURES)
                {
                    /* Advertise EATT + robust caching support */
                    uint8_t feat = GATT_CLIENT_FEAT_EATT_BEARER |
                                   GATT_CLIENT_FEAT_ROBUST_CACHING;
                    gattc_write_character_value(prf, p->character, &feat, sizeof(feat));
                }
                else if (p->char_uuid == GATT_CHAR_UUID_SERVER_SUPP_FEATURES ||
                         p->char_uuid == GATT_CHAR_UUID_DATABASE_HASH)
                {
                    gattc_read_character_value(prf, p->character);
                }
            }
            break;
        }

        case GATT_PROF_EVENT_CHAR_READ_RSP:
        {
            gatt_profile_char_read_rsp_t *p = param.char_read_rsp;
            uint16_t uuid = gatt_char_16_uuid_le(p->character);
            bool ok = (p->error_code == ATT_ERROR_NO_ERROR) && p->value_len;

            if (!ok)
            {
                DEBUG_INFO(0, "pts gattc read rsp uuid %04x err %02x",
                           uuid, p->error_code);
                break;
            }

            switch (uuid)
            {
                case GATT_CHAR_UUID_DEVICE_NAME:
                    DEBUG_INFO(0, "pts gattc peer name len %d", p->value_len);
                    break;
                case GATT_CHAR_UUID_APPEARANCE:
                    DEBUG_INFO(0, "pts gattc peer appearance %04x",
                               CO_COMBINE_UINT16_LE(p->value));
                    break;
                case GATT_CHAR_UUID_CENTRAL_ADDRESS_RESOLUTION:
                    DEBUG_INFO(0, "pts gattc peer addr reso %d", p->value[0]);
                    if (p->conn)
                    {
                        p->conn->peer.central_addr_reso_support = p->value[0] ? true : false;
                    }
                    break;
                case GATT_CHAR_UUID_RPA_ONLY:
                    DEBUG_INFO(0, "pts gattc peer rpa only %d", p->value[0]);
                    if (p->conn)
                    {
                        p->conn->peer.only_use_rpa_after_bonding = p->value[0] ? true : false;
                    }
                    break;
                case GATT_CHAR_UUID_SERVER_SUPP_FEATURES:
                    DEBUG_INFO(0, "pts gattc peer server supp feat %02x", p->value[0]);
                    if (p->conn)
                    {
                        p->conn->peer.gatt_server_supp_eatt_bearer =
                            (p->value[0] & GATT_SERVER_FEAT_EATT_BEARER) ? true : false;
                    }
                    break;
                case GATT_CHAR_UUID_DATABASE_HASH:
                    DEBUG_INFO(0, "pts gattc peer db hash connhdl %04x", prf->connhdl);
                    gattc_recv_peer_database_hash(prf->connhdl, p->value,
                                                  p->conn ? p->conn->peer.gatt_server_has_service_changed_char : false);
                    break;
                default:
                    DEBUG_INFO(0, "pts gattc read rsp uuid %04x len %d", uuid, p->value_len);
                    break;
            }
            break;
        }

        case GATT_PROF_EVENT_NOTIFY:
        {
            gatt_profile_recv_notify_t *n = param.notify;
            uint16_t uuid = gatt_char_16_uuid_le(n->character);
            if (n->service->service_uuid == GATT_UUID_GATT_SERVICE &&
                    uuid == GATT_CHAR_UUID_SERVICE_CHANGED)
            {
                if (n->value_len == 4)
                {
                    uint16_t start_hdl = CO_COMBINE_UINT16_LE(n->value);
                    uint16_t end_hdl   = CO_COMBINE_UINT16_LE(n->value + 2);
                    DEBUG_INFO(0, "pts gattc svc changed %04x-%04x", start_hdl, end_hdl);
                    if (n->conn && n->conn->peer.gatt_server_has_database_hash_char)
                    {
                        gattc_read_character_by_uuid_of_service(prf, 0x0001, 0xFFFF,
                                                                GATT_CHAR_UUID_DATABASE_HASH, NULL);
                    }
                    else
                    {
                        gattc_recv_peer_service_changed(prf->connhdl, start_hdl, end_hdl);
                    }
                }
            }
            break;
        }

        case GATT_PROF_EVENT_CHAR_WRITE_RSP:
        case GATT_PROF_EVENT_DESC_WRITE_RSP:
        case GATT_PROF_EVENT_DESC_READ_RSP:
        case GATT_PROF_EVENT_INCLUDE:
        case GATT_PROF_EVENT_DESCRIPTOR:
        case GATT_PROF_EVENT_WRITE_EXEC_RSP:
        case GATT_PROF_EVENT_EATT_CREATED:
        case GATT_PROF_EVENT_CONN_UPDATED:
        default:
            break;
    }

    return true;
}
#endif /* BLE_GATT_CLIENT_SUPPORT */

static void pts_ble_gap_gatt_service_init(void)
{
    if (g_pts_gg.initialized)
    {
        DEBUG_INFO(0, "pts gap/gatt service already initialized");
        return;
    }

    g_pts_gg.gatt_user_lid = gatts_register_server_user(pts_gatt_server_callback);
    if (g_pts_gg.gatt_user_lid == GATT_SRV_USR_INVALID)
    {
        DEBUG_INFO(0, "pts gap/gatt: gatts_register_server_user failed");
        return;
    }

    /* Register GAP service */
    gatts_register_user_service(g_pts_gg.gatt_user_lid,
                                g_pts_gap_service_attr_list,
                                sizeof(g_pts_gap_service_attr_list) /
                                sizeof(g_pts_gap_service_attr_list[0]),
                                NULL);

    /* Register GATT service (with Database Hash) */
    gatts_register_user_service(g_pts_gg.gatt_user_lid,
                                g_pts_gatt_service_attr_list,
                                PTS_GATT_SVC_ATTR_COUNT,
                                NULL);

#if BLE_GATT_CLIENT_SUPPORT
    g_pts_gg.gattc_profile_id = gattc_register_profile(pts_gatt_client_callback, NULL);
    DEBUG_INFO(0, "pts gattc profile id %d", g_pts_gg.gattc_profile_id);
#endif

    g_pts_gg.initialized = true;
    DEBUG_INFO(0, "pts gap/gatt service init done user_lid %d", g_pts_gg.gatt_user_lid);
}

static void pts_ble_gap_gatt_service_deinit(void)
{
    if (!g_pts_gg.initialized)
    {
        return;
    }

#if BLE_GATT_CLIENT_SUPPORT
    gattc_unregister_profile(g_pts_gg.gattc_profile_id);
    g_pts_gg.gattc_profile_id = 0xFF;
#endif

    gatts_unregister_service(g_pts_gap_service_attr_list);
    gatts_unregister_service(g_pts_gatt_service_attr_list);
    gatts_unregister_server_user(g_pts_gg.gatt_user_lid);

    g_pts_gg.gatt_user_lid = GATT_SRV_USR_INVALID;
    g_pts_gg.initialized   = false;
    DEBUG_INFO(0, "pts gap/gatt service deinit done");
}

/* -------------------------------------------------------------------------
 * Stack global event handler
 * PTS-only replacement for app_ble_recv_stack_global_event().
 * Only uses interfaces under bthost/host/src/stack/.
 * ------------------------------------------------------------------------- */

static int pts_ble_recv_stack_global_event(uintptr_t priv, gap_global_event_t event,
                                           gap_global_event_param_t param)
{
    switch (event)
    {
        case GAP_EVENT_RECV_STACK_READY:
        {
            DEBUG_INFO(0, "pts ble stack ready");
            gap_set_send_sec_error_rsp_directly(true);
            gap_set_report_sec_error_directly(true);
            gap_set_local_irk(g_local_pts_irk);
            gap_set_local_csrk(g_local_pts_csrk);
            pts_ble_gap_gatt_service_init();
            pts_bap_service_init();
            pts_mcp_service_init();
            pts_ccp_service_init();
            pts_vcp_service_init();
            pts_micp_service_init();
            pts_vap_service_init();
            pts_csip_service_init();
            break;
        }

        case GAP_EVENT_REFRESH_ADVERTISING:
        {
            /* PTS dongle has no advertising manager — ignore */
            break;
        }

        case GAP_EVENT_RECV_TX_POWER_LEVEL:
        {
            gap_le_tx_power_param_t *tx_power = param.tx_power;
            if (tx_power->type == GAP_LE_ADV_TX_POWER_LEVEL)
            {
                DEBUG_INFO(0, "pts adv tx power handle %d power %d",
                           tx_power->u.adv.adv_handle,
                           tx_power->u.adv.curr_tx_power);
            }
            else
            {
                DEBUG_INFO(0, "pts tx power range min %d max %d",
                           tx_power->u.range.min_tx_power,
                           tx_power->u.range.max_tx_power);
            }
            break;
        }

        case GAP_EVENT_HOST_RPA_GENERATED:
        {
            gap_host_rpa_generated_t *p = param.rpa_generated;
            gap_set_le_random_address(p->p_host_rpa);
            break;
        }

        case GAP_EVENT_SMP_KEY_DISTRIBUTE_REQ:
        {
            /* Auto-respond with local IRK + CSRK and identity address */
            gap_smp_key_dist_req_t *p = param.smp_key_dist_req;
            ble_bdaddr_t ia = gap_local_identity_address(BT_ADDR_TYPE_PUBLIC);
            gap_reply_pairing_keys_request(p->connhdl, &ia,
                                           gap_get_local_irk(),
                                           gap_get_local_csrk());
            DEBUG_INFO(0, "pts smp keys distributed connhdl %04x", p->connhdl);
            break;
        }

        case GAP_EVENT_RECV_DERIVED_BLE_LTK:
        {
            gap_recv_derived_ltk_t *p = param.recv_derived_ltk;
            DEBUG_INFO(0, "pts derived ble ltk wait_peer_kdist %d",
                       p->ltk_generated_but_still_wait_peer_kdist);
            // Store ltk
            memcpy(g_local_pts_ltk, p->ltk, GAP_KEY_LEN);
            break;
        }

#ifndef BLE_ONLY_ENABLED
        case GAP_EVENT_GATT_OVER_BREDR_STATE:
        case GAP_EVENT_BREDR_SEC_INFO_REQ:
#endif
        case GAP_EVENT_LOC_CONTROLER_FEATURES:
        default:
            break;
    }

    return 0;
}

static void app_pts_ble_stack_init_impl(void)
{
#ifndef BTHOST_MIDDLEWARE

#if BLE_AUDIO_ENABLED
    app_gaf_earbuds_deinit();
#ifdef AOB_MOBILE_ENABLED
    app_gaf_mobile_deinit();
#endif
#endif
    app_ble_deinit();

#else /// BTHOST_MIDDLEWARE

#if BLE_AUDIO_ENABLED
    gaf_prf_deinit();
#endif
    gap_deinit();

#endif /// BTHOST_MIDDLEWARE

    gap_config_t gap_cfg =
    {
        .gatt_over_br_edr = true,
        .smp_over_br_edr = true,
        .address_reso_support = true,
        // * max adv interval should not exceed 0x1900 (6400*0.625ms=4000ms=4s)
        .max_adv_interval_limit = 0x1900,
        .gatt_ntf_cmd_q_size_max = 10,
    };

    gap_init(&gap_cfg, pts_ble_recv_stack_global_event);

#if BLE_AUDIO_ENABLED
    gaf_prf_cfg_t gaf_cfg =
    {
        .rx_ntf_ind_timeout_s = 10,
        .gaf_supp_conn_max = BLE_CONNECTION_MAX,
    };

    gaf_prf_init(&gaf_cfg);
#endif /* BLE_AUDIO_ENABLED */
}

void app_pts_ble_stack_init(void)
{
    bt_exec_async_0(false, app_pts_ble_stack_init_impl);
}

void app_pts_ble_stack_deinit(void)
{
#if BLE_AUDIO_ENABLED
    gaf_prf_deinit();
#endif /* BLE_AUDIO_ENABLED */

    pts_ble_gap_gatt_service_deinit();

    gap_deinit();
}

/* -------------------------------------------------------------------------
 * Service-changed indication helper
 * Sends Service Changed indication to all connected peers.
 * ------------------------------------------------------------------------- */

typedef struct
{
    uint16_t start_affected_handle;
    uint16_t end_affected_handle;
} pts_svc_changed_val_t;

void pts_ble_send_service_changed(void)
{
    pts_svc_changed_val_t val;
    gatt_char_notify_t ind = {NULL};

    val.start_affected_handle = 0x0001;
    val.end_affected_handle   = 0xFFFF;

    ind.character = g_pts_gatt_service_changed;
    gatts_send_value_indication(GAP_ALL_CONNS, &ind,
                                (uint8_t *)&val, sizeof(val));
}

/* -------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */
/*
 * Trigger an ATT MTU exchange on a connection.
 * preferred_mtu == 0 lets the stack choose its default.
 */
void pts_ble_gap_gatt_mtu_exchange(uint16_t connhdl, uint16_t preferred_mtu)
{
    gatt_start_att_mtu_exchange(connhdl, preferred_mtu);
}

/*
 * Trigger GAP + GATT service discovery on a connection.
 * Requires BLE_GATT_CLIENT_SUPPORT; no-op otherwise.
 */
void pts_ble_gap_gatt_discover(uint16_t connhdl)
{
#if BLE_GATT_CLIENT_SUPPORT
    gatt_prf_t *prf = gattc_get_profile(g_pts_gg.gattc_profile_id, connhdl);
    if (prf == NULL)
    {
        DEBUG_INFO(0, "pts gattc profile not found connhdl %04x", connhdl);
        return;
    }
    gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
    gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);
#endif
}

/* -------------------------------------------------------------------------
 * PTS command wrappers
 * All functions match void (*)(const char*, uint32_t).
 * ------------------------------------------------------------------------- */

static int pts_gg_scan_hex(const char **pp, const char *end, uint8_t *out, int n)
{
    int parsed = 0;
    while (parsed < n && *pp < end)
    {
        while (*pp < end && (**pp == ' ' || **pp == '\t' || **pp == ','))
        {
            (*pp)++;
        }
        if (*pp + 1 >= end)
        {
            break;
        }
        uint8_t hi = **pp, lo = *(*pp + 1);
        if (hi >= '0' && hi <= '9')
        {
            hi -= '0';
        }
        else if (hi >= 'a' && hi <= 'f')
        {
            hi -= 'a' - 10;
        }
        else if (hi >= 'A' && hi <= 'F')
        {
            hi -= 'A' - 10;
        }
        else
        {
            break;
        }
        if (lo >= '0' && lo <= '9')
        {
            lo -= '0';
        }
        else if (lo >= 'a' && lo <= 'f')
        {
            lo -= 'a' - 10;
        }
        else if (lo >= 'A' && lo <= 'F')
        {
            lo -= 'A' - 10;
        }
        else
        {
            break;
        }
        out[parsed++] = (hi << 4) | lo;
        *pp += 2;
    }
    return parsed;
}

/* cmd: gap_gatt_mtu_exchange  param: <conidx:1B> [<pref_mtu:2B>]
 * pref_mtu omitted or 0 → stack default */
static void pts_cmd_gap_gatt_mtu_exchange(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t conidx = 0;
    uint8_t mtu_be[2] = {0};
    if (pts_gg_scan_hex(&param, pend, &conidx, 1) != 1)
    {
        return;
    }
    uint16_t connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    uint16_t pref_mtu = 0;
    if (pts_gg_scan_hex(&param, pend, mtu_be, 2) == 2)
    {
        pref_mtu = CO_COMBINE_UINT16_BE(mtu_be);
    }
    pts_ble_gap_gatt_mtu_exchange(connhdl, pref_mtu);
}

/* cmd: gap_gatt_discover  param: <conidx:1B> */
static void pts_cmd_gap_gatt_discover(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t conidx = 0;
    if (pts_gg_scan_hex(&param, pend, &conidx, 1) != 1)
    {
        return;
    }
    uint16_t connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    pts_ble_gap_gatt_discover(connhdl);
}

/* cmd: gap_gatt_svc_changed  (no params — sends to all connections) */
static void pts_cmd_gap_gatt_svc_changed(const char *param, uint32_t param_len)
{
    pts_ble_send_service_changed();
}

/* cmd: gap_gatt_read_char  param: <conidx:1B> <char_uuid:2B>
 * Read a specific peer characteristic by UUID (within GAP/GATT service range). */
static void pts_cmd_gap_gatt_read_char(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t conidx = 0;
    uint8_t uuid_be[2] = {0};
    if (pts_gg_scan_hex(&param, pend, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_gg_scan_hex(&param, pend, uuid_be, 2) != 2)
    {
        return;
    }
    uint16_t connhdl  = gap_zero_based_ble_conidx_as_hdl(conidx);
    uint16_t char_uuid = CO_COMBINE_UINT16_BE(uuid_be);
#if BLE_GATT_CLIENT_SUPPORT
    gatt_prf_t *prf = gattc_get_profile(g_pts_gg.gattc_profile_id, connhdl);
    if (prf == NULL)
    {
        DEBUG_INFO(0, "pts gattc profile not found connhdl %04x", connhdl);
        return;
    }
    gattc_read_character_by_uuid_of_service(prf, 0x0001, 0xFFFF, char_uuid, NULL);
#endif
}

/* -------------------------------------------------------------------------
 * Command table + registration
 * ------------------------------------------------------------------------- */

static const app_bt_host_cmd_table_t g_pts_gg_cmd_table[] =
{
    { "gap_gatt_mtu_exchange",  pts_cmd_gap_gatt_mtu_exchange  },
    { "gap_gatt_discover",      pts_cmd_gap_gatt_discover      },
    { "gap_gatt_svc_changed",   pts_cmd_gap_gatt_svc_changed   },
    { "gap_gatt_read_char",     pts_cmd_gap_gatt_read_char     },
};
#endif /// BQB_PROFILE_TEST

void app_pts_ble_gap_gatt_svc_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_pts_gg_cmd_table) / sizeof(g_pts_gg_cmd_table[0]),
        g_pts_gg_cmd_table);
#endif
}
