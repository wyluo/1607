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
 * BLE PTS GAP test commands
 * Migrated from bthost/host/src/adapter/test/app_ble_test.cpp
 * Only calls stack interfaces under bthost/host/src/stack/
 */

#include "app_pts_bthost.h"
#include "gap_service.h"
#include "gatt_service.h"
#include "gap_i.h"
#include "bt_common_define.h"
#include "co_ppbuff.h"
#include "bthost_logger.h"
#include "csis.h"

#if defined(BQB_PROFILE_TEST)

extern uint8_t g_local_pts_irk[GAP_KEY_LEN];
extern uint8_t g_local_pts_ltk[GAP_KEY_LEN];

/* PTS peer address: [0]=addr_type [1..6]=addr lsb-to-msb */
static uint8_t g_peer_pts_le_addr[7] = {0x00, 0xDA, 0xBE, 0x38, 0xe8, 0x07, 0xc0};

/* PA adv handle state, shared across PA commands */
static uint8_t g_pa_adv_handle = GAP_INVALID_ADV_HANDLE;

/* TAK key for LTK-request reply test */
static uint8_t g_test_tak[16] = {0};

/*---------------------------------------------------------------------------
 * Hex parsing helpers
 *---------------------------------------------------------------------------*/
static uint8_t pts_is_hex(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static const char *pts_next_hex_digit(const char *p, const char *end, char *out)
{
    for (; p < end; p++)
    {
        if (pts_is_hex(*p))
        {
            *out = *p;
            return p + 1;
        }
    }
    return NULL;
}

static uint8_t pts_hex_val(char c)
{
    if (c >= '0' && c <= '9')
    {
        return (uint8_t)(c - '0');
    }
    if (c >= 'a' && c <= 'f')
    {
        return (uint8_t)(10 + c - 'a');
    }
    if (c >= 'A' && c <= 'F')
    {
        return (uint8_t)(10 + c - 'A');
    }
    return 0;
}

static uint16_t pts_scan_hex(const char **p, const char *end, uint8_t *out, int max_len)
{
    const char *param = *p;
    uint8_t *data = out;
    const uint8_t *data_end = out + max_len;
    char hi, lo;

    for (; data < data_end; data++)
    {
        param = pts_next_hex_digit(param, end, &hi);
        if (!param)
        {
            break;
        }
        param = pts_next_hex_digit(param, end, &lo);
        if (!param)
        {
            break;
        }
        *data = (uint8_t)((pts_hex_val(hi) << 4) | pts_hex_val(lo));
    }

    *p = param ? param : end;
    return (uint16_t)(data - out);
}

static void pts_ble_add_new_resolving_list(bt_addr_type_t addr_type, bt_bdaddr_t *addr, const uint8_t *irk)
{
    gap_resolving_list_clear(false);
    // Local addr as peer addr to fake a resolving list item
    gap_resolving_list_add(0, gap_hci_le_address(), gap_get_local_irk(), false, false);

    if (addr != NULL && irk != NULL)
    {
        // Peer addr this turn add into list
        gap_resolving_list_add(addr_type, addr, irk, false, false);
        gap_set_device_privacy_mode(addr_type, addr, false, false);
    }
}

/* -------------------------------------------------------------------------
 * Connection event handler
 * Handles connection-related events: MTU, encryption, pairing, etc.
 * Called from pts_ble_server_callback when event >= GAP_CONN_EVENT_OPENED.
 * Only uses stack interfaces; no app-layer callbacks.
 * ------------------------------------------------------------------------- */

static int pts_ble_conn_event_handle(uintptr_t connhdl, gap_conn_event_t event,
                                     gap_conn_callback_param_t param)
{
    switch (event)
    {
        case GAP_CONN_EVENT_OPENED:
        {
            gap_conn_param_t *opened = param.conn_opened;
            DEBUG_INFO(0, "pts conn opened connhdl %04x con_idx %d peer_type %d",
                       opened->connhdl, opened->con_idx, opened->peer_type);

            /* Trigger MTU exchange */
            gatt_start_att_mtu_exchange(opened->connhdl, 0);

            /* Request remote version info */
            gap_read_remote_version_info(opened->connhdl);

            break;
        }

        case GAP_CONN_EVENT_FAILED:
        {
            gap_conn_failed_t *failed = param.conn_failed;
            DEBUG_INFO(0, "pts conn failed role %d error_code %02x",
                       failed->role, failed->error_code);
            break;
        }

        case GAP_CONN_EVENT_CLOSED:
        {
            gap_conn_param_t *closed = param.conn_opened;
            DEBUG_INFO(0, "pts conn closed connhdl %04x con_idx %d error %02x",
                       closed->connhdl, closed->con_idx, closed->error_code);
            break;
        }

        case GAP_CONN_EVENT_CACHE:
        {
            gap_conn_cache_ind_t *cache = param.conn_cache;
            DEBUG_INFO(0, "pts conn cache connhdl %04x cli %p srv %p",
                       cache->connhdl, (void *)cache->cli_cache, (void *)cache->srv_cache);
            break;
        }

        case GAP_CONN_EVENT_MTU_EXCHANGED:
        {
            gap_conn_mtu_exchanged_t *mtu = param.mtu_exchanged;
            DEBUG_INFO(0, "pts mtu exchanged connhdl %04x mtu %d",
                       mtu->connhdl, mtu->mtu);
            break;
        }

        case GAP_CONN_EVENT_RECV_MTU_EXC_REQ:
        {
            gap_conn_mtu_exc_req_t *req = param.mtu_exchange_req;
            DEBUG_INFO(0, "pts recv mtu exc req connhdl %04x peer_mtu %d",
                       req->connhdl, req->mtu);
            /* Auto-respond with stack default MTU */
            gap_send_mtu_exchange_rsp(req->connhdl, 0);
            break;
        }

        case GAP_CONN_EVENT_USER_CONFIRM:
        {
            bool negative_reply = true;
            gap_user_confirm_t *confirm = param.user_confirm;
            DEBUG_INFO(0, "pts user confirm connhdl %04x type %d",
                       confirm->connhdl, confirm->type);

            if (confirm->type == GAP_USER_LTK_REQUEST_CONFIRM)
            {
                /* LTK request from peer: try NV lookup, auto-reply if not found */
                DEBUG_INFO(0, "pts ltk request ediv present");
                /* For PTS, we can auto-reply with missing key (negative reply) */
                if (g_local_pts_ltk[0] == 0x00 && g_local_pts_ltk[1] == 0x00 &&
                        g_local_pts_ltk[2] == 0x00 && g_local_pts_ltk[3] == 0x00)
                {
                    negative_reply = true;
                }

                gap_reply_peer_ltk_request(confirm->connhdl, negative_reply, g_local_pts_ltk, 0);
            }
            else if (confirm->type == GAP_USER_NUMERIC_CONFIRM)
            {
                DEBUG_INFO(0, "pts numeric compare present");
                gap_input_numeric_confirm(confirm->connhdl, NULL, true);
            }
            break;
        }

        case GAP_CONN_EVENT_ENCRYPTED:
        {
            gap_conn_encrypted_t *enc = param.encrypted;
            DEBUG_INFO(0, "pts conn encrypted connhdl %04x error_code %02x",
                       enc->connhdl, enc->error_code);

            if (enc->error_code == 0)
            {
                if (enc->conn && enc->conn->sec.device_bonded)
                {
                    DEBUG_INFO(0, "pts bonded connection encrypted");
                }
            }
            else if (enc->error_code == 0x3d || enc->error_code == 0x06)
            {
                DEBUG_INFO(0, "pts connection encrypted failed");
                memset(g_local_pts_ltk, 0, GAP_KEY_LEN);
            }
            break;
        }

        case GAP_CONN_EVENT_RECV_KEY_DIST:
        {
            gap_recv_key_dist_t *key_dist = param.recv_key_dist;
            DEBUG_INFO(0, "pts recv key dist connhdl %04x key_type %d",
                       key_dist->connhdl, key_dist->key_type);
            // Add resolving list
            if (key_dist->key_type == GAP_RECV_PEER_IRK_IDENTITY)
            {
                g_peer_pts_le_addr[0] = key_dist->recv_ia_type;
                memcpy(&g_peer_pts_le_addr[1], &key_dist->recv_ia_addr, 6);
                pts_ble_add_new_resolving_list(key_dist->recv_ia_type,
                                               &key_dist->recv_ia_addr, key_dist->recv_key);
            }
            break;
        }

        case GAP_CONN_EVENT_UPDATE_REQ:
        {
            gap_conn_update_req_t *update_req = param.update_req;
            DEBUG_INFO(0, "pts conn update req connhdl %04x interval %d-%d latency %d timeout %d",
                       update_req->connhdl,
                       update_req->params_req.conn_interval_min_1_25ms,
                       update_req->params_req.conn_interval_max_1_25ms,
                       update_req->params_req.max_peripheral_latency,
                       update_req->params_req.superv_timeout_10ms);
            /* Auto-accept connection parameter update */
            gap_accept_le_conn_parameters(update_req->connhdl, &update_req->params_req, true);
            break;
        }

        case GAP_CONN_EVENT_PARAMS_UPDATE:
        {
            gap_conn_param_t *update = param.params_update;
            DEBUG_INFO(0, "pts conn params updated connhdl %04x interval %d latency %d timeout %d",
                       update->connhdl,
                       update->conn->timing.conn_interval_1_25ms,
                       update->conn->timing.peripheral_latency,
                       update->conn->timing.superv_timeout_10ms);
            break;
        }

        case GAP_CONN_EVENT_SUBRATE_CHANGE:
        {
            gap_conn_param_t *change = param.subrate_change;
            DEBUG_INFO(0, "pts subrate change connhdl %04x factor %d",
                       change->connhdl, change->conn->timing.subrate_factor);
            break;
        }

        case GAP_CONN_EVENT_PHY_UPDATE:
        {
            gap_conn_phy_update_t *phy = param.phy_update;
            DEBUG_INFO(0, "pts phy update connhdl %04x tx_phy %d rx_phy %d",
                       phy->connhdl, phy->tx_phy, phy->rx_phy);
            break;
        }

        case GAP_CONN_EVENT_TX_POWER_REPORT:
        {
            gap_le_tx_power_report_t *tx_pwr = param.tx_power;
            DEBUG_INFO(0, "pts tx power report connhdl %04x power %d",
                       tx_pwr->connhdl, tx_pwr->param.u.remote.curr_tx_power);
            break;
        }

        case GAP_CONN_EVENT_RECV_SEC_REQUEST:
        {
            gap_recv_sec_request_t *sec_req = param.recv_security_req;
            DEBUG_INFO(0, "pts recv sec request connhdl %04x auth_req %02x",
                       sec_req->connhdl, sec_req->auth_req);
            break;
        }

        case GAP_CONN_EVENT_RECV_SMP_REQUIRE:
        {
            gap_recv_smp_requirements_t *smp_req = param.smp_requirements;
            DEBUG_INFO(0, "pts recv smp require connhdl %04x pdu_type %d io_cap %d auth_req %02x",
                       smp_req->connhdl, smp_req->pdu_type,
                       smp_req->requirements.io_cap,
                       smp_req->requirements.auth_req);

            if (smp_req->pdu_type == GAP_PAIRING_PDU_REQUEST)
            {
                smp_requirements_t requirements = gap_get_local_smp_requirements(smp_req->conn, NULL);
                gap_reply_peer_pairing_request(smp_req->connhdl, &requirements, 0);
            }
            break;
        }

        case GAP_CONN_EVENT_PAIRING_COMPLETE:
        {
            gap_smp_pairing_cmp_t *pair_cmp = param.smp_pairing_cmp;
            DEBUG_INFO(0, "pts pairing complete connhdl %04x err_code %02x",
                       pair_cmp->connhdl, pair_cmp->err_code);
            break;
        }

        case GAP_CONN_EVENT_RECV_BOND_DATA:
        {
            gap_conn_le_bond_data_t *bond_data = param.recv_bond_data;
            DEBUG_INFO(0, "pts recv bond data connhdl %04x con_idx %d",
                       bond_data->connhdl, bond_data->con_idx);
            break;
        }

        case GAP_CONN_EVENT_REMOTE_VERSION:
        {
            gap_le_remote_version_t *version = param.le_remote_version;

            if (version->version_info == NULL)
            {
                break;
            }

            DEBUG_INFO(0, "pts remote version connhdl %04x version %d company %04x subversion %04x",
                       version->connhdl,
                       version->version_info->lmp_version,
                       version->version_info->company_id,
                       version->version_info->lmp_subversion);
            break;
        }

        case GAP_CONN_EVENT_REMOTE_FEATURES:
        {
            gap_le_remote_features_t *feats = param.le_remote_features;
            DEBUG_INFO(0, "pts remote features connhdl %04x feat0 %02x feat1 %02x",
                       feats->connhdl,
                       feats->feat_page_0 ? feats->feat_page_0->le_features[0] : 0,
                       feats->feat_page_0 ? feats->feat_page_0->le_features[1] : 0);

            /* If coded PHY is supported, set maximum data length */
            if (feats->error_code == 0 && feats->feat_page_0 &&
                    (feats->feat_page_0->le_features[0] & GAP_FEAT_LE_CODED_PHY))
            {
                gap_set_le_data_length(feats->connhdl, HCI_LE_LL_DATA_PDU_TX_MAX_OCTETS_MAX,
                                       HCI_LE_LL_DATA_PDU_TX_MAX_TIME_US_MAX, 0);
            }
            break;
        }

        case GAP_CONN_EVENT_DATA_LEN_UPDATE:
        {
            const gap_le_data_length_t *info = param.le_data_len_update->info;
            DEBUG_INFO(0, "pts data len update connhdl %04x tx_octets %d tx_time %d rx_octets %d rx_time %d",
                       param.le_data_len_update->connhdl,
                       info->max_tx_octets, info->max_tx_time,
                       info->max_rx_octets, info->max_rx_time);
            break;
        }

        case GAP_CONN_EVENT_FRAME_SPACE_UPDATE:
        default:
            break;
    }

    return 0;
}

/* -------------------------------------------------------------------------
 * Public server callback for advertising
 * Handles both ADV events (event < GAP_CONN_EVENT_OPENED) and CONN events.
 * Can be passed to pts_create_adv_set() as the gap_adv_callback_t parameter.
 * ------------------------------------------------------------------------- */

int pts_ble_server_callback(uintptr_t connhdl, gap_adv_event_t event,
                            gap_adv_callback_param_t param)
{
    if (event < GAP_CONN_EVENT_OPENED)
    {
        /* ADV event — just log for now */
        DEBUG_INFO(0, "pts adv event %d", event);
    }
    else
    {
        /* CONN event — delegate to conn event handler */
        pts_ble_conn_event_handle(connhdl, (gap_conn_event_t)event,
                                  (gap_conn_callback_param_t)
        {
            param.param_ptr
        });
    }
    return 0;
}

/*---------------------------------------------------------------------------
 * Stop all advertising helper (replaces app_ble_stop_adv_generic)
 *---------------------------------------------------------------------------*/
static void pts_stop_all_adv(void)
{
    gap_disable_advertising(GAP_INVALID_ADV_HANDLE, false, GAP_ADV_DISABLE_ALL_BY_BLE_TEST);
}

/*---------------------------------------------------------------------------
 * Advertising set creation helpers
 * (inline replacements for app_ble_impl_start_advertising and friends)
 *---------------------------------------------------------------------------*/

/* flags: bit0=scannable bit1=connectable bit2=legacy bit3=filter bit4=continue */
static uint8_t pts_create_adv_set(bt_addr_type_t own_addr_type, uint32_t flags,
                                  gap_adv_callback_t cb, const bt_bdaddr_t *custom_addr)
{
    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = true;
    adv.connectable           = (flags & 0x02) ? true : false;
    adv.scannable             = (flags & 0x01) ? true : false;
    adv.use_legacy_pdu        = (flags & 0x04) ? true : false;
    adv.include_tx_power_data = true;
    adv.policy = (flags & 0x08) ? GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS_IN_LIST
                 : GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising  = (flags & 0x10) ? true : false;
    adv.own_addr_type = own_addr_type;
    if (BT_ADDR_TYPE_RND_IA == own_addr_type)
    {
        adv.peer_type = BT_ADDR_TYPE_PUBLIC;
        memcpy(&adv.peer_addr, g_peer_pts_le_addr + 1, 6);
    }
    if (custom_addr)
    {
        adv.use_custom_local_addr = true;
        adv.custom_local_addr = *custom_addr;
    }
    if (cb == NULL)
    {
        cb = pts_ble_server_callback;
    }

    return gap_create_advertising_set(&adv, cb);
}

static uint8_t pts_create_directed_adv(bt_addr_type_t own_addr_type, bool legacy,
                                       bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr,
                                       gap_adv_callback_t cb)
{
    gap_adv_param_t adv = {0};
    adv.force_start           = true;
    adv.connectable           = true;
    adv.directed_adv          = true;
    adv.use_legacy_pdu        = legacy;
    adv.include_tx_power_data = true;
    adv.peer_type = peer_type;
    adv.peer_addr = *peer_addr;
    adv.own_addr_type = own_addr_type;
    return gap_create_advertising_set(&adv, cb);
}

/*---------------------------------------------------------------------------
 * Server callback for connectable advertising (handles TAK LTK reply)
 *---------------------------------------------------------------------------*/
static int pts_gap_server_callback(uintptr_t connhdl, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    static const uint8_t zero16[16] = {0};

    if (event == GAP_CONN_EVENT_USER_CONFIRM && memcmp(g_test_tak, zero16, 16) != 0)
    {
        gap_user_confirm_t *confirm = param.user_confirm;
        if (confirm->type == GAP_USER_LTK_REQUEST_CONFIRM)
        {
            gap_reply_peer_ltk_request(connhdl, false, g_test_tak, GAP_KEY_TYPE_TAK);
        }
    }

    return pts_ble_server_callback(connhdl, event, param);
}

/*---------------------------------------------------------------------------
 * Address commands
 *---------------------------------------------------------------------------*/
static void pts_gap_set_local_addr(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t is_le = 0;
    uint8_t bd_addr[6] = {0};

    if (pts_scan_hex(&param, end, &is_le, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bd_addr, 6) != 6)
    {
        return;
    }
    if (is_le)
    {
        gap_set_le_public_address((bt_bdaddr_t *)bd_addr);
    }
    else
    {
        gap_set_bt_public_address((bt_bdaddr_t *)bd_addr);
    }
}

static void pts_gap_set_peer_le_addr(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t buf[7];
    if (pts_scan_hex(&param, end, buf, 7) != 7)
    {
        return;
    }
    memcpy(g_peer_pts_le_addr, buf, 7);
}

/*---------------------------------------------------------------------------
 * Advertising data commands
 *---------------------------------------------------------------------------*/
static void pts_gap_set_adv_data(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t adv_handle = 0;
    uint8_t is_scan_rsp = 0;
    uint8_t data_len = 0;
    uint8_t data[32] = {0};

    if (pts_scan_hex(&param, end, &adv_handle, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &is_scan_rsp, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &data_len, 1) != 1)
    {
        return;
    }
    if (data_len)
    {
        if (pts_scan_hex(&param, end, data, data_len) != data_len)
        {
            return;
        }
    }
    if (is_scan_rsp)
    {
        gap_set_scan_rsp_data(adv_handle, data, data_len);
    }
    else
    {
        gap_set_adv_data(adv_handle, data, data_len);
    }
}

static void pts_gap_set_decision_data(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t adv_handle = 0;
    uint8_t rtag_present = 0;
    uint8_t arb_len = 0;
    uint8_t arb_data[8] = {0};

    if (pts_scan_hex(&param, end, &adv_handle, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &rtag_present, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &arb_len, 1) != 1)
    {
        return;
    }
    if (arb_len)
    {
        if (pts_scan_hex(&param, end, arb_data, arb_len) != arb_len)
        {
            return;
        }
    }
    gap_set_ext_adv_decision_data(adv_handle, rtag_present, arb_data, arb_len);
}

/*---------------------------------------------------------------------------
 * Advertising start commands
 * [BLE,ble_start_advertising|Extended_OwnAddrType_Conn_Scan_Direct_HasPeerAddr_PeerType_PeerAddr_Filter_AdvLen_AdvData]
 *---------------------------------------------------------------------------*/
static void pts_gap_start_advertising(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t extended = 0, own_addr_type = 0, connectable = 0, scannable = 0;
    uint8_t directed = 0, has_peer_addr = 0;
    uint8_t peer_addr_type = BT_ADDR_TYPE_PUBLIC;
    uint8_t peer_addr[6] = {0};
    uint8_t *peer_ble_addr = g_peer_pts_le_addr + 1;
    uint8_t use_filter = 0, adv_len = 0, has_custom = 0;
    uint8_t adv_data[32] = {0};
    uint8_t local_addr[6] = {0};
    uint8_t adv_handle = GAP_INVALID_ADV_HANDLE;

    if (pts_scan_hex(&param, end, &extended, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &own_addr_type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &connectable, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &scannable, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &directed, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &has_peer_addr, 1) != 1)
    {
        return;
    }
    if (directed && has_peer_addr)
    {
        if (pts_scan_hex(&param, end, &peer_addr_type, 1) != 1)
        {
            return;
        }
        if (pts_scan_hex(&param, end, peer_addr, 6) != 6)
        {
            return;
        }
        peer_ble_addr = peer_addr;
    }
    if (pts_scan_hex(&param, end, &use_filter, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &adv_len, 1) != 1)
    {
        return;
    }
    if (adv_len)
    {
        if (pts_scan_hex(&param, end, adv_data, adv_len) != adv_len)
        {
            return;
        }
    }
    pts_scan_hex(&param, end, &has_custom, 1);
    if (has_custom)
    {
        pts_scan_hex(&param, end, local_addr, 6);
    }

    pts_stop_all_adv();

    if (directed)
    {
        adv_handle = pts_create_directed_adv(
                         (bt_addr_type_t)own_addr_type, !extended,
                         (bt_addr_type_t)peer_addr_type, (bt_bdaddr_t *)peer_ble_addr, NULL);
    }
    else
    {
        uint32_t flags = 0;
        flags |= scannable   ? 0x01 : 0;
        flags |= connectable ? 0x02 : 0;
        flags |= extended    ? 0    : 0x04;
        flags |= use_filter  ? 0x08 : 0;
        flags |= 0x10; /* continue advertising */
        adv_handle = pts_create_adv_set(
                         (bt_addr_type_t)own_addr_type, flags, NULL,
                         has_custom ? (bt_bdaddr_t *)local_addr : NULL);
    }

    if (adv_len)
    {
        gap_set_adv_data(adv_handle, adv_data, adv_len);
    }
    if (scannable)
    {
        gap_set_scan_rsp_data(adv_handle, adv_data, adv_len);
    }
    gap_enable_advertising(adv_handle, 0, 0);
}

static void pts_gap_close_all_adv(const char *param, uint32_t param_len)
{
    pts_stop_all_adv();
}

/* legacy non-discoverable */
static void pts_gap_legacy_none_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_NON_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy non-discoverable connectable */
static void pts_gap_legacy_none_conn_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_NON_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy connectable (limited discoverable) */
static void pts_gap_legacy_conn_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x04 | 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy scannable (general discoverable) */
static void pts_gap_legacy_scan_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x01, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy with specific AD type [BLE,ble_set_ad_type_adv|<ad_type>] */
static void pts_gap_legacy_ad_type_adv(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t ad_type = 0;
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    uint16_t service_uuid[] = {0x1800, 0x1801};
    uint16_t company_id = 0xFCCF;
    uint16_t min_interval = 20, max_interval = 100;
    uint8_t uuid[2] = {0xCF, 0xFC};
    uint8_t addr[6] = {0xda, 0xbe, 0x38, 0xe8, 0x07, 0xc0};
    uint8_t adv_interval = 20;

    if (pts_scan_hex(&param, end, &ad_type, 1) != 1)
    {
        return;
    }

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x04 | 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE, false);

    switch (ad_type)
    {
        case GAP_DT_SRVC_UUID_16_CMPL_LIST:
            gap_set_le_service_16_uuid(&buf, service_uuid, 2);
            break;
        case GAP_DT_MANUFACTURER_DATA:
            gap_dt_add_manufacturer_data(&buf, company_id, NULL, 0);
            break;
        case GAP_DT_PERIPERAL_CONN_INTERVAL:
            gap_dt_add_peripheral_conn_interval(&buf, min_interval, max_interval);
            break;
        case GAP_DT_SRVC_SOLI_16_UUID_LIST:
            gap_dt_add_data_type(&buf, GAP_DT_SRVC_SOLI_16_UUID_LIST, uuid, 2);
            break;
        case GAP_DT_APPEARANCE:
            gap_dt_add_data_type(&buf, GAP_DT_APPEARANCE, uuid, 2);
            break;
        case GAP_DT_PUBLIC_TARGET_ADDRESS:
            gap_dt_add_data_type(&buf, GAP_DT_PUBLIC_TARGET_ADDRESS, addr, 6);
            break;
        case GAP_DT_RANDOM_TARGET_ADDRESS:
            gap_dt_add_data_type(&buf, GAP_DT_RANDOM_TARGET_ADDRESS, addr, 6);
            break;
        case GAP_DT_ADV_INTERVAL:
            gap_dt_add_data_type(&buf, GAP_DT_ADV_INTERVAL, &adv_interval, 2);
            break;
        case GAP_DT_URI:
            gap_dt_add_data_type(&buf, GAP_DT_URI, &adv_interval, 2);
            break;
        default:
            break;
    }
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy limited discoverable (scannable, flags-only) */
static void pts_gap_legacy_only_limited(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    uint8_t flags = GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE;

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x01, NULL, NULL);
    gap_dt_add_data_type(&buf, GAP_DT_FLAGS, &flags, sizeof(uint8_t));
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy general discoverable connectable */
static void pts_gap_legacy_only_gendiscov(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    uint8_t flags = GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE;

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x02, NULL, NULL);
    gap_dt_add_data_type(&buf, GAP_DT_FLAGS, &flags, sizeof(uint8_t));
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy connectable general discoverable */
static void pts_gap_legacy_gedis_conn(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    uint8_t flags = GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE;

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x02, NULL, NULL);
    gap_dt_add_data_type(&buf, GAP_DT_FLAGS, &flags, sizeof(uint8_t));
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* legacy non-discoverable (flags-only) */
static void pts_gap_legacy_non_disc(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    uint8_t flags = GAP_FLAGS_LE_NON_DISCOVERABLE_MODE;

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x04 | 0x01, NULL, NULL);
    gap_dt_add_data_type(&buf, GAP_DT_FLAGS, &flags, sizeof(uint8_t));
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* extended non-discoverable */
static void pts_gap_none_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_NON_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* extended non-discoverable connectable */
static void pts_gap_none_conn_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_NON_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* extended connectable (limited discoverable, with local name) */
static void pts_gap_conn_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    const char *local_name = NULL;
    uint8_t name_len = 0;
    local_name = gap_local_le_name(&name_len);

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x02, pts_gap_server_callback, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE, false);
    gap_dt_add_local_le_name(&buf, false, local_name);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

extern uint8_t pts_rsi[CSIS_RSI_LEN];

static uint8_t pts_lea_adv_data_prepare(uint8_t *adv_data, bool br_edr_supp, bool discoverable, bool targeted)
{
    uint8_t adv_data_len = (discoverable == false && br_edr_supp == true) ? 0 : 3;

    adv_data[0] = 2; // BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH
    adv_data[1] = 0x01; // BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = 0;

    if (br_edr_supp == true)
    {
        adv_data[2] |= 0x08; // BES_GAP_SIMUL_BR_EDR_LE_CONTROLLER_BIT
    }
    else
    {
        adv_data[2] |= 0x04; // BES_GAP_BR_EDR_NOT_SUPPORTED_BIT
    }

    if (discoverable == true)
    {
        adv_data[2] |= 0x02; // BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT
    }

    // CSIP adv data
    struct ltv_rsi_advdata
    {
        uint8_t len;
        uint8_t type;
        uint8_t value[CSIS_RSI_LEN];
    } rsi_advdata;

    memcpy(rsi_advdata.value, pts_rsi, CSIS_RSI_LEN);

    //AD type == 0x2E (CSIS--RSI)
    rsi_advdata.len = 1 + CSIS_RSI_LEN;
    rsi_advdata.type = 0x2E; // BES_GAP_AD_TYPE_RSI
    memcpy(&adv_data[adv_data_len], &rsi_advdata, sizeof(rsi_advdata));
    adv_data_len += sizeof(rsi_advdata);

    const uint16_t ble_audio_uuid_list[] =
    {
        0x184E, // GATT_SVC_AUDIO_STREAM_CTRL,
        0x184F, // GATT_SVC_BCAST_AUDIO_SCAN,
        0x1850, // GATT_SVC_PUBLISHED_AUDIO_CAPA,
        0x1848, // GATT_SVC_MEDIA_CONTROL,
        0x1849, // GATT_SVC_GENERIC_MEDIA_CONTROL,
        0x184B, // GATT_SVC_TELEPHONE_BEARER,
        0x184C, // GATT_SVC_GENERIC_TELEPHONE_BEARER,
    };
    struct ltv
    {
        uint8_t len;
        uint8_t type;
        uint8_t value[sizeof(ble_audio_uuid_list)];
    } advData;
    advData.type = 0x03; // BES_GAP_AD_TYPE_COMPLETE_LIST_16_BIT_UUID
    memcpy(advData.value, ble_audio_uuid_list, sizeof(ble_audio_uuid_list));
    advData.len = 1 + sizeof(ble_audio_uuid_list);
    memcpy(&adv_data[adv_data_len], &advData, sizeof(advData));
    adv_data_len += sizeof(advData);

    // ASCS adv datad
    struct ltv_ascs_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        struct value
        {
            // Audio Stream Control Service UUID
            uint16_t ascs_uuid;
            // Announcement Type(0x00 = General Announcement, 0x01 = Targeted Announcement)
            uint8_t anno_type;
            // Available Audio Contexts
            uint16_t ava_snk_audio_context;
            uint16_t ava_src_audio_context;
            // Metadata_Length(0x00 means metadata does not exist)
            uint8_t metadata_length;
        } __attribute__((packed)) value_t;
    } ascs_advData;

    ascs_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA
    ascs_advData.value_t.ascs_uuid = 0x184E; // GATT_SVC_AUDIO_STREAM_CTRL;
    ascs_advData.value_t.anno_type = targeted;
    ascs_advData.value_t.ava_snk_audio_context = 0x0FFF;
    ascs_advData.value_t.ava_src_audio_context = 0x0FFF;
    ascs_advData.value_t.metadata_length = 0x00;
    ascs_advData.len = sizeof(ascs_advData) - sizeof(ascs_advData.len);
    memcpy(&adv_data[adv_data_len], &ascs_advData, sizeof(ascs_advData));
    adv_data_len += sizeof(ascs_advData);

    // CAP adv datad
    struct ltv_cap_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Value
        struct service_data
        {
            /// CAS uuid
            uint16_t cas_uuid;
            // Announcement
            uint8_t anno_type;
        } __attribute__((packed))value;
    } cap_advData;

    cap_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA
    cap_advData.value.cas_uuid = 0x1853; // GATT_SVC_COMMON_AUDIO;
    cap_advData.value.anno_type = targeted;
    cap_advData.len = sizeof(cap_advData) - sizeof(cap_advData.len);
    memcpy(&adv_data[adv_data_len], &cap_advData, sizeof(cap_advData));
    adv_data_len += sizeof(cap_advData);

    // Local Name
    uint8_t local_name_len = 0;
    const char *local_name = gap_local_le_name(&local_name_len);
    adv_data[adv_data_len] = local_name_len + sizeof(uint8_t);
    adv_data_len++;
    adv_data[adv_data_len] = 0x09; // BES_GAP_AD_TYPE_COMPLETE_NAME
    adv_data_len++;
    memcpy(&adv_data[adv_data_len], local_name, local_name_len);
    adv_data_len += local_name_len;

    // TMAP adv data
    struct ltv_tmas_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        struct val
        {
            // Telephony and Media Audio Service UUID
            uint16_t tmas_uuid;
            // TMAP Role Characteristic Value
            uint16_t tmas_role;
        } __attribute__((packed)) value_t;
    } tmas_advData;

    tmas_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA
    tmas_advData.value_t.tmas_uuid = 0x1855; // GATT_SVC_TELEPHONY_MEDIA_AUDIO;
    tmas_advData.value_t.tmas_role = 0x002A;
    tmas_advData.len = sizeof(tmas_advData) - sizeof(tmas_advData.len);
    memcpy(&adv_data[adv_data_len], &tmas_advData, sizeof(tmas_advData));
    adv_data_len += sizeof(tmas_advData);

    // VCS adv data
    struct ltv_vcs_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Volume Control Service
        uint16_t vcs_uuid;
    } vcs_advData;

    vcs_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    vcs_advData.vcs_uuid = 0x1844; // GATT_SVC_VOLUME_CONTROL;
    vcs_advData.len = sizeof(vcs_advData) - sizeof(vcs_advData.len);
    memcpy(&adv_data[adv_data_len], &vcs_advData, sizeof(vcs_advData));
    adv_data_len += sizeof(vcs_advData);

    // MICS adv data
    struct ltv_mics_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Microphone Control Service
        uint16_t mics_uuid;
    } mics_advData;

    mics_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA
    mics_advData.mics_uuid = 0x184D; // GATT_SVC_MICROPHONE_CONTROL;
    mics_advData.len = sizeof(mics_advData) - sizeof(mics_advData.len);
    memcpy(&adv_data[adv_data_len], &mics_advData, sizeof(mics_advData));
    adv_data_len += sizeof(mics_advData);

    // BASS adv data
    struct ltv_bass_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t bass_uuid;
    } bass_advData;

    bass_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    bass_advData.bass_uuid = 0x184F; // GATT_SVC_BCAST_AUDIO_SCAN;
    bass_advData.len = sizeof(bass_advData) - sizeof(bass_advData.len);
    memcpy(&adv_data[adv_data_len], &bass_advData, sizeof(bass_advData));
    adv_data_len += sizeof(bass_advData);

    // PACS adv data
    struct ltv_pacs_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t pacs_uuid;
    } pacs_advData;

    pacs_advData.type = 0x16; // BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA
    pacs_advData.pacs_uuid = 0x1850; // GATT_SVC_PUBLISHED_AUDIO_CAPA;
    pacs_advData.len = sizeof(pacs_advData) - sizeof(pacs_advData.len);
    memcpy(&adv_data[adv_data_len], &pacs_advData, sizeof(pacs_advData));
    adv_data_len += sizeof(pacs_advData);

    return adv_data_len;
}

static void pts_gap_lea_conn_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    adv_data_len = pts_lea_adv_data_prepare(adv_data, false, true, true);

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x02, pts_gap_server_callback, NULL);
    gap_set_adv_data(adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* connectable RPA adv */
static void pts_gap_conn_rpa_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    const char *local_name = NULL;
    uint8_t name_len = 0;
    local_name = gap_local_le_name(&name_len);

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_RND_IA, 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE, false);
    gap_dt_add_local_le_name(&buf, false, local_name);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* connectable random (static random) adv */
static void pts_gap_conn_random_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t buf = {0};
    const char *local_name = NULL;
    uint8_t name_len = 0;
    local_name = gap_local_le_name(&name_len);

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_RANDOM, 0x02, NULL, NULL);
    gap_dt_add_flags(&buf, GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE, false);
    gap_dt_add_local_le_name(&buf, false, local_name);
    gap_set_adv_data(adv_handle, ppb_get_data(buf.ppb), buf.ppb->len);
    gap_dt_buf_clear(&buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* extended scannable */
static void pts_gap_scan_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_dt_buf_t adv_buf = {0}, rsp_buf = {0};
    uint16_t service_uuid[] = {0x1800, 0x1801};

    pts_stop_all_adv();
    adv_handle = pts_create_adv_set(BT_ADDR_TYPE_PUBLIC, 0x10 | 0x01, NULL, NULL);
    gap_dt_add_flags(&adv_buf, GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE, false);
    gap_set_adv_data(adv_handle, ppb_get_data(adv_buf.ppb), adv_buf.ppb->len);
    gap_dt_buf_clear(&adv_buf);
    gap_set_le_service_16_uuid(&rsp_buf, service_uuid, 2);
    gap_set_scan_rsp_data(adv_handle, ppb_get_data(rsp_buf.ppb), rsp_buf.ppb->len);
    gap_dt_buf_clear(&rsp_buf);
    gap_enable_advertising(adv_handle, 0, 0);
}

/* decision PDU adv */
static void pts_gap_decision_adv(const char *param, uint32_t param_len)
{
    uint8_t adv_handle;
    gap_adv_param_t adv = {0};

    pts_stop_all_adv();
    adv.force_start           = true;
    adv.connectable           = true;
    adv.include_tx_power_data = true;
    adv.use_decisions_pdu     = true;
    adv_handle = gap_create_advertising_set(&adv, NULL);
    gap_enable_advertising(adv_handle, 0, 0);
}

/*---------------------------------------------------------------------------
 * Periodic advertising
 * [BLE,ble_start_pa|Enable_OwnAddrType_PAWR_PaDataLen_PaData]
 *---------------------------------------------------------------------------*/
static int pts_pa_callback(uintptr_t connhdl, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    return 0;
}

static void pts_gap_start_pa(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t enable_pa = 0, own_addr_type = 0, is_pawr = 0;
    uint8_t data_len = 0;
    uint8_t pa_data[32] = {0};

    if (pts_scan_hex(&param, end, &enable_pa, 1) != 1)
    {
        return;
    }
    if (enable_pa)
    {
        if (pts_scan_hex(&param, end, &own_addr_type, 1) != 1)
        {
            return;
        }
        if (pts_scan_hex(&param, end, &is_pawr, 1) != 1)
        {
            return;
        }
        if (pts_scan_hex(&param, end, &data_len, 1) != 1)
        {
            return;
        }
        if (data_len && data_len <= sizeof(pa_data))
        {
            if (pts_scan_hex(&param, end, pa_data, data_len) != data_len)
            {
                return;
            }
        }
    }

    if (g_pa_adv_handle != GAP_INVALID_ADV_HANDLE)
    {
        gap_set_pa_enable(g_pa_adv_handle, false, false);
        g_pa_adv_handle = GAP_INVALID_ADV_HANDLE;
    }
    pts_stop_all_adv();

    if (enable_pa)
    {
        uint16_t pa_interval_1_25ms = 10;
        gap_pa_subevent_param_t subevent = {0};
        uint32_t flags = 0x10; /* continue, extended */

        g_pa_adv_handle = pts_create_adv_set((bt_addr_type_t)own_addr_type, flags, pts_pa_callback, NULL);

        subevent.num_subevents              = 1;
        subevent.subevent_interval_1_25ms   = 0x06;
        subevent.response_slot_delay_1_25ms = 0x01;
        subevent.response_slot_spacing_0_125ms = 10;
        subevent.num_response_slots         = 0x01;

        gap_set_pa_parameters(g_pa_adv_handle, pa_interval_1_25ms, true, is_pawr ? &subevent : NULL);
        if (data_len)
        {
            gap_set_pa_data(g_pa_adv_handle, GAP_ADV_DATA_COMPLETE, pa_data, data_len);
        }
        gap_set_pa_enable(g_pa_adv_handle, true, true);
        gap_enable_advertising(g_pa_adv_handle, 0, 0);
    }
}

/* PAST: initiate PAwR sub-event to peer */
static void pts_gap_adv_set_past(const char *param, uint32_t param_len)
{
    gap_advertiser_start_pawr_initiating(g_pa_adv_handle, 0x00,
                                         BT_ADDR_TYPE_PUBLIC, (bt_bdaddr_t *)(g_peer_pts_le_addr + 1));
}

/*---------------------------------------------------------------------------
 * Scanning commands
 * [BLE,ble_start_scanning|OwnAddrType_ActiveScan_Filter_ContinueScan]
 *---------------------------------------------------------------------------*/
static void pts_gap_start_scanning(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t own_addr_type = 0, active = 0, use_filter = 0, cont = 0;
    gap_scan_param_t scan = {(bt_addr_type_t)0};

    if (pts_scan_hex(&param, end, &own_addr_type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &active, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &use_filter, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &cont, 1) != 1)
    {
        return;
    }

    scan.own_addr_type   = (bt_addr_type_t)own_addr_type;
    scan.filter_policy   = use_filter ? GAP_SCAN_FILTER_POLICY_EXT_FILTERED
                           : GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    scan.active_scan     = active ? true : false;
    scan.continue_scanning = cont ? true : false;
    gap_start_scanning(&scan, NULL);
}

static void pts_gap_stop_scanning(const char *param, uint32_t param_len)
{
    gap_disable_scanning();
}

/*---------------------------------------------------------------------------
 * Initiating (connect) command
 * [BLE,ble_start_initiating|OwnAddrType_Direct_HasPeerAddr_PeerType_PeerAddr]
 *---------------------------------------------------------------------------*/
static void pts_gap_start_initiating(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gap_init_param_t init = {(bt_addr_type_t)0};
    uint8_t own_addr_type = 0, direct = 0, has_peer = 0;
    uint8_t peer_type = 0, peer_addr[6] = {0};

    if (pts_scan_hex(&param, end, &own_addr_type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &direct, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &has_peer, 1) != 1)
    {
        return;
    }
    if (has_peer)
    {
        if (pts_scan_hex(&param, end, &peer_type, 1) != 1)
        {
            return;
        }
        if (pts_scan_hex(&param, end, peer_addr, 6) != 6)
        {
            return;
        }
    }
    init.own_addr_type  = (bt_addr_type_t)own_addr_type;
    init.filter_policy  = direct ? GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS
                          : GAP_INIT_FILTER_POLICY_USE_FILTER_NO_DECISIONS;
    if (direct)
    {
        if (has_peer)
        {
            init.peer_type = (bt_addr_type_t)peer_type;
            init.peer_addr = *((bt_bdaddr_t *)peer_addr);
        }
        else
        {
            init.peer_type = (bt_addr_type_t)g_peer_pts_le_addr[0];
            init.peer_addr = *((bt_bdaddr_t *)(g_peer_pts_le_addr + 1));
        }
    }
    gap_start_initiating(&init, pts_ble_conn_event_handle);
}

static void pts_gap_cancel_initiating(const char *param, uint32_t param_len)
{
    gap_cancel_initiating();
}

/*---------------------------------------------------------------------------
 * Connection management commands
 *---------------------------------------------------------------------------*/
static void pts_gap_disconnect(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    gap_terminate_connection(gap_zero_based_ble_conidx_as_hdl(conidx), 0x13);
}

static void pts_gap_disconnect_all(const char *param, uint32_t param_len)
{
    gap_terminate_all_ble_connection();
}

/* [BLE,ble_update_conn_param|Conidx_MinInterval_MaxInterval_MaxLatency_SupervTimeout] */
static void pts_gap_update_conn_param(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    gap_update_params_t p = {0};
    uint8_t conidx = 0;
    uint8_t tmp[2];

    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, tmp, 2) != 2)
    {
        return;
    }
    p.conn_interval_min_1_25ms = CO_COMBINE_UINT16_BE(tmp);
    if (pts_scan_hex(&param, end, tmp, 2) != 2)
    {
        return;
    }
    p.conn_interval_max_1_25ms = CO_COMBINE_UINT16_BE(tmp);
    if (pts_scan_hex(&param, end, tmp, 2) != 2)
    {
        return;
    }
    p.max_peripheral_latency   = CO_COMBINE_UINT16_BE(tmp);
    if (pts_scan_hex(&param, end, tmp, 2) != 2)
    {
        return;
    }
    p.superv_timeout_10ms      = CO_COMBINE_UINT16_BE(tmp);
    gap_update_le_conn_parameters(gap_zero_based_ble_conidx_as_hdl(conidx), &p);
}

/* [BLE,ble_set_phy|Conidx_Phy_Opt] */
static void pts_gap_set_phy(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0, phy = 0, opt = 0;

    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &phy, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &opt, 1) != 1)
    {
        return;
    }
    gap_set_le_conn_phy(gap_zero_based_ble_conidx_as_hdl(conidx),
                        phy, phy, (gap_phy_opt_prefer_t)opt);
}

/* [BLE,ble_set_frame_space|Conidx_SpaceMin(2B)_SpaceMax(2B)_PhyBits_SpacingTypes(2B)] */
static void pts_gap_set_frame_space(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    gap_frame_space_param_t p = {0};

    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&p.frame_space_min_us, 2) != 2)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&p.frame_space_max_us, 2) != 2)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&p.phy_bits, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&p.spacing_types_bits, 2) != 2)
    {
        return;
    }
    gap_update_frame_space_parameters(gap_zero_based_ble_conidx_as_hdl(conidx), &p);
}

/* [BLE,ble_set_data_len|Conidx_TxOctets(2B)_TxTimeus(2B)] */
static void pts_gap_set_data_len(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    uint16_t tx_octets = 0, tx_time_us = 0;

    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&tx_octets, 2) != 2)
    {
        return;
    }
    if (pts_scan_hex(&param, end, (uint8_t *)&tx_time_us, 2) != 2)
    {
        return;
    }
    gap_set_le_data_length(gap_zero_based_ble_conidx_as_hdl(conidx), tx_octets, tx_time_us, 0);
}

/* [BLE,ble_set_conn_rate|Conidx_IntMin(2B)_IntMax(2B)_SubMin(2B)_SubMax(2B)_Latency(2B)_ContNum(2B)_Timeout(2B)] */
static void pts_gap_set_conn_rate(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t buf[15] = {0};
    gap_conn_rate_params_t p = {0};

    if (pts_scan_hex(&param, end, buf, sizeof(buf)) < 1)
    {
        return;
    }

    uint16_t connhdl = gap_zero_based_ble_conidx_as_hdl(buf[0]);
    p.conn_interval_min_125us  = *(uint16_t *)&buf[1];
    p.conn_interval_max_125us  = *(uint16_t *)&buf[3];
    p.subrate_factor_min       = *(uint16_t *)&buf[5];
    p.subrate_factor_max       = *(uint16_t *)&buf[7];
    p.max_peripheral_latency   = *(uint16_t *)&buf[9];
    p.conn_continuation_number = *(uint16_t *)&buf[11];
    p.superv_timeout_10ms      = *(uint16_t *)&buf[13];
    gap_update_conn_rate_parameters(connhdl, &p);
}

/*---------------------------------------------------------------------------
 * TAK key commands (for LTK-request reply)
 *---------------------------------------------------------------------------*/
static void pts_gap_set_reply_tak(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    if (pts_scan_hex(&param, end, g_test_tak, 16) != 16)
    {
        memset(g_test_tak, 0, 16);
    }
}

/* [BLE,ble_set_encrypt_tak|Conidx_Tak(16B)] — store TAK and start encryption */
static void pts_gap_set_encrypt_tak(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    gap_ltk_enc_info_t enc_info = {0};

    if (pts_scan_hex(&param, end, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, g_test_tak, 16) != 16)
    {
        memset(g_test_tak, 0, 16);
        return;
    }
    enc_info.key_type = GAP_KEY_TYPE_TAK;
    gap_start_enable_encryption(gap_zero_based_ble_conidx_as_hdl(conidx), &enc_info, g_test_tak);
}

/*---------------------------------------------------------------------------
 * Resolving list commands
 *---------------------------------------------------------------------------*/
static void pts_gap_resl_clear(const char *param, uint32_t param_len)
{
    gap_resolving_list_clear(false);
}

static void pts_gap_resl_size(const char *param, uint32_t param_len)
{
    DEBUG_INFO(0, "resolving list: %d/%d enabled %d",
               gap_resolving_list_curr_size(),
               gap_resolving_list_max_size(),
               gap_address_reso_is_enabled());
}

static void pts_gap_resl_dump(const char *param, uint32_t param_len)
{
    uint8_t size = gap_resolving_list_curr_size();
    int i;
    for (i = 0; i < size; i++)
    {
        const gap_resolv_item_t *item = gap_resolving_list_get_item(i);
        if (item)
        {
            DEBUG_INFO(0, "resl[%d] type=%02x addr=%04x:%02x mode=%d",
                       i, item->peer_type,
                       CO_COMBINE_UINT32_LE(item->peer_addr.address + 2),
                       CO_COMBINE_UINT16_LE(item->peer_addr.address),
                       item->device_privacy_mode);
        }
    }
}

static void pts_gap_resl_network_mode(const char *param, uint32_t param_len)
{
    gap_set_all_network_privacy_mode();
}

static void pts_gap_resl_device_mode(const char *param, uint32_t param_len)
{
    gap_set_all_device_privacy_mode();
}

/* [BLE,ble_set_rpa_timeout|Timeout(2B)] */
static void pts_gap_set_rpa_timeout(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t tmp[2];
    if (pts_scan_hex(&param, end, tmp, 2) != 2)
    {
        return;
    }
    gap_set_rpa_timeout(CO_COMBINE_UINT16_BE(tmp));
}

/* [BLE,ble_resl_del_by_index|Index] */
static void pts_gap_resl_del_by_index(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t index = 0;
    if (pts_scan_hex(&param, end, &index, 1) != 1)
    {
        return;
    }
    gap_resolving_list_remove_by_index(index, false);
}

/* [BLE,ble_resl_del_by_addr|Type_BdAddrLsb2Msb] */
static void pts_gap_resl_del_by_addr(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0;
    uint8_t bdaddr[6];
    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    gap_resolving_list_remove((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr, false);
}

/* [BLE,ble_resl_add|Type_BdAddrLsb2Msb_DeviceMode[_PeerIRK(16B)]] */
static void pts_gap_resl_add(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0, bdaddr[6], mode = 0, irk[16];
    uint8_t has_irk;

    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    if (pts_scan_hex(&param, end, &mode, 1) != 1)
    {
        return;
    }
    has_irk = (pts_scan_hex(&param, end, irk, 16) == 16);
    gap_resolving_list_add((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr,
                           has_irk ? irk : NULL, mode, false);
}

static void pts_gap_enable_addr_reso(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t enable = 0;
    if (pts_scan_hex(&param, end, &enable, 1) != 1)
    {
        return;
    }
    gap_address_resolution_enable(enable);
}

/* [BLE,ble_resolve_rpa|Rpa(6B)_PeerIrk(16B)] */
static void pts_gap_resl_resolve_cmpl(void *priv, const gap_resolving_item_t *resolved)
{
    if (!resolved)
    {
        DEBUG_INFO(0, "rpa resolve: not found");
    }
    else
    {
        DUMP8_I(resolved->peer_irk, sizeof(resolved->peer_irk));
    }
}

static void pts_gap_resolve_rpa(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    bt_bdaddr_t rpa = {0};
    gap_resolving_item_t item = {0};

    if (pts_scan_hex(&param, end, (uint8_t *)&rpa, sizeof(rpa)) != sizeof(rpa))
    {
        return;
    }
    if (pts_scan_hex(&param, end, item.peer_irk, sizeof(item.peer_irk)) != sizeof(item.peer_irk))
    {
        return;
    }
    gap_resolve_rpa(&rpa, 1, &item, pts_gap_resl_resolve_cmpl, NULL);
}

/*---------------------------------------------------------------------------
 * Filter list commands
 *---------------------------------------------------------------------------*/
static void pts_gap_filter_clear(const char *param, uint32_t param_len)
{
    gap_filter_list_clear();
}

static void pts_gap_filter_size(const char *param, uint32_t param_len)
{
    DEBUG_INFO(0, "filter list: %d/%d",
               gap_filter_list_curr_size(), gap_filter_list_max_size());
}

static void pts_gap_filter_dump(const char *param, uint32_t param_len)
{
    uint8_t size = gap_filter_list_curr_size();
    int i;
    for (i = 0; i < size; i++)
    {
        const gap_filter_item_t *item = gap_filter_list_get_item(i);
        if (item)
        {
            DEBUG_INFO(0, "filter[%d] type=%02x addr=%04x:%02x",
                       i, item->peer_type,
                       CO_COMBINE_UINT32_LE(item->peer_addr.address + 2),
                       CO_COMBINE_UINT16_LE(item->peer_addr.address));
        }
    }
}

static void pts_gap_filter_add_anon(const char *param, uint32_t param_len)
{
    gap_filter_list_add_anonymous();
}

static void pts_gap_filter_del_anon(const char *param, uint32_t param_len)
{
    gap_filter_list_remove_anonymous();
}

/* [BLE,ble_filter_del_by_index|Index] */
static void pts_gap_filter_del_by_index(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t index = 0;
    if (pts_scan_hex(&param, end, &index, 1) != 1)
    {
        return;
    }
    gap_filter_list_remove_by_index(index);
}

/* [BLE,ble_filter_del_by_addr|Type_BdAddrLsb2Msb] */
static void pts_gap_filter_del_by_addr(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0, bdaddr[6];
    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    gap_filter_list_remove((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr);
}

/* [BLE,ble_filter_add|Type_BdAddrLsb2Msb] */
static void pts_gap_filter_add(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0, bdaddr[6];
    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    gap_filter_list_add((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr);
}

/*---------------------------------------------------------------------------
 * Monitored advertisers list commands
 *---------------------------------------------------------------------------*/
static void pts_gap_monitored_clear(const char *param, uint32_t param_len)
{
    gap_adv_monitored_list_clear_all();
}

static void pts_gap_monitored_size(const char *param, uint32_t param_len)
{
    DEBUG_INFO(0, "monitored list: %d/%d",
               gap_adv_monitored_list_curr_size(), gap_adv_monitored_list_max_size());
}

/* [BLE,ble_monitored_del_by_addr|Type_BdAddrLsb2Msb] */
static void pts_gap_monitored_del_by_addr(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0, bdaddr[6];
    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    gap_adv_monitored_list_remove((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr);
}

/* [BLE,ble_monitored_add|Type_BdAddrLsb2Msb] */
static void pts_gap_monitored_add(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t type = 0, bdaddr[6];
    if (pts_scan_hex(&param, end, &type, 1) != 1)
    {
        return;
    }
    if (pts_scan_hex(&param, end, bdaddr, 6) != 6)
    {
        return;
    }
    gap_adv_monitored_list_add((bt_addr_type_t)type, (bt_bdaddr_t *)bdaddr, 1, 0, 10);
}

/* [BLE,ble_monitored_enable|Enable] */
static void pts_gap_monitored_enable(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t en = 0;
    if (pts_scan_hex(&param, end, &en, 1) != 1)
    {
        return;
    }
    gap_enable_monitoring_advertisers(en);
}

/*---------------------------------------------------------------------------
 * PTS mode and misc
 *---------------------------------------------------------------------------*/
static void pts_gap_set_pts_mode(const char *param, uint32_t param_len)
{
    gap_pts_set_dont_start_smp(true);
    gap_set_send_sec_error_rsp_directly(true);
}

static void pts_gap_local_irk(const char *param, uint32_t param_len)
{
    const uint8_t *irk = gap_get_local_irk();
    DEBUG_INFO(0, "local irk: %08x %08x %08x %08x",
               CO_COMBINE_UINT32_LE(irk + 12), CO_COMBINE_UINT32_LE(irk + 8),
               CO_COMBINE_UINT32_LE(irk + 4),  CO_COMBINE_UINT32_LE(irk));
}

/*---------------------------------------------------------------------------
 * Command table
 *---------------------------------------------------------------------------*/
static const app_bt_host_cmd_table_t g_gap_pts_cmd_table[] =
{
    /* address */
    {"set_local_addr",              pts_gap_set_local_addr},       /* BT00LE01_BdAddrLsb2Msb */
    {"set_peer_le_addr",            pts_gap_set_peer_le_addr},     /* Type_BdAddrLsb2Msb */
    {"ble_local_irk",               pts_gap_local_irk},

    /* advertising data */
    {"ble_set_adv_data",            pts_gap_set_adv_data},         /* Handle_IsRsp_Len_Data */
    {"ble_set_decision_data",       pts_gap_set_decision_data},    /* Handle_Rtag_Len_Data */
    {"ble_set_ad_type_adv",         pts_gap_legacy_ad_type_adv},   /* ad_type */

    /* advertising start/stop */
    {"ble_start_advertising",       pts_gap_start_advertising},
    {"ble_close_all_adv",           pts_gap_close_all_adv},
    {"ble_legacy_none_adv",         pts_gap_legacy_none_adv},
    {"ble_legacy_none_conn_adv",    pts_gap_legacy_none_conn_adv},
    {"ble_legacy_conn_adv",         pts_gap_legacy_conn_adv},
    {"ble_legacy_scan_adv",         pts_gap_legacy_scan_adv},
    {"ble_legacy_only_limit",       pts_gap_legacy_only_limited},
    {"ble_legacy_only_gedis",       pts_gap_legacy_only_gendiscov},
    {"ble_legacy_gedis_conn",       pts_gap_legacy_gedis_conn},
    {"ble_legacy_non_disc",         pts_gap_legacy_non_disc},
    {"ble_none_adv",                pts_gap_none_adv},
    {"ble_none_conn_adv",           pts_gap_none_conn_adv},
    {"ble_conn_adv",                pts_gap_conn_adv},
    {"ble_lea_adv",                 pts_gap_lea_conn_adv},
    {"ble_decision_adv",            pts_gap_decision_adv},
    {"ble_conn_rpa_adv",            pts_gap_conn_rpa_adv},
    {"ble_conn_random_adv",         pts_gap_conn_random_adv},
    {"ble_scan_adv",                pts_gap_scan_adv},

    /* periodic advertising */
    {"ble_start_pa",                pts_gap_start_pa},             /* Enable_OwnAddrType_PAWR_Len_Data */
    {"ble_adv_set_past",            pts_gap_adv_set_past},

    /* scanning */
    {"ble_start_scanning",          pts_gap_start_scanning},       /* OwnAddrType_Active_Filter_Cont */
    {"ble_open_scan",               pts_gap_start_scanning},
    {"ble_close_scan",              pts_gap_stop_scanning},

    /* initiating / connection */
    {"ble_start_initiating",        pts_gap_start_initiating},     /* OwnAddrType_Direct_HasPeer_PeerType_PeerAddr */
    {"ble_cancel_initiating",       pts_gap_cancel_initiating},
    {"ble_disc_conidx",             pts_gap_disconnect},           /* Conidx */
    {"ble_disconnect",              pts_gap_disconnect_all},

    /* connection parameters */
    {"ble_update_conn_param",       pts_gap_update_conn_param},    /* Conidx_Min_Max_Lat_Timeout */
    {"ble_set_phy",                 pts_gap_set_phy},              /* Conidx_Phy_Opt */
    {"ble_set_frame_space",         pts_gap_set_frame_space},
    {"ble_set_data_len",            pts_gap_set_data_len},         /* Conidx_TxOctets_TxTime */
    {"ble_set_conn_rate",           pts_gap_set_conn_rate},

    /* TAK */
    {"ble_set_reply_tak",           pts_gap_set_reply_tak},        /* Tak(16B) */
    {"ble_set_encrypt_tak",         pts_gap_set_encrypt_tak},      /* Conidx_Tak(16B) */

    /* resolving list */
    {"ble_resl_clear",              pts_gap_resl_clear},
    {"ble_resl_size",               pts_gap_resl_size},
    {"ble_resl_dump",               pts_gap_resl_dump},
    {"ble_resl_network_mode",       pts_gap_resl_network_mode},
    {"ble_resl_device_mode",        pts_gap_resl_device_mode},
    {"ble_set_rpa_timeout",         pts_gap_set_rpa_timeout},      /* Timeout(2B) */
    {"ble_resl_del_by_index",       pts_gap_resl_del_by_index},    /* Index */
    {"ble_resl_del_by_addr",        pts_gap_resl_del_by_addr},     /* Type_BdAddr */
    {"ble_resl_add",                pts_gap_resl_add},             /* Type_BdAddr_Mode[_IRK] */
    {"ble_enable_addr_reso",        pts_gap_enable_addr_reso},     /* Enable */
    {"ble_resolve_rpa",             pts_gap_resolve_rpa},          /* Rpa_Irk */

    /* filter list */
    {"ble_filter_clear",            pts_gap_filter_clear},
    {"ble_filter_size",             pts_gap_filter_size},
    {"ble_filter_dump",             pts_gap_filter_dump},
    {"ble_filter_add_anonymous",    pts_gap_filter_add_anon},
    {"ble_filter_del_anonymous",    pts_gap_filter_del_anon},
    {"ble_filter_del_by_index",     pts_gap_filter_del_by_index},  /* Index */
    {"ble_filter_del_by_addr",      pts_gap_filter_del_by_addr},   /* Type_BdAddr */
    {"ble_filter_add",              pts_gap_filter_add},           /* Type_BdAddr */

    /* monitored advertisers list */
    {"ble_monitored_clear",         pts_gap_monitored_clear},
    {"ble_monitored_size",          pts_gap_monitored_size},
    {"ble_monitored_del_by_addr",   pts_gap_monitored_del_by_addr},
    {"ble_monitored_add",           pts_gap_monitored_add},
    {"ble_monitored_enable",        pts_gap_monitored_enable},     /* Enable */

    /* PTS mode */
    {"ble_set_pts_mode",            pts_gap_set_pts_mode},
};

#endif /// BQB_PROFILE_TEST

void app_pts_ble_gap_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_gap_pts_cmd_table) / sizeof(g_gap_pts_cmd_table[0]),
        g_gap_pts_cmd_table);
#endif
}
