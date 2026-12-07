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
#include "co_math.h"
#include "rm_ctrl_acl.h"
#include "rm_ctrl.h"

#define RM_CTRL_ACL_SERVICE_UUID    (0xFF87)


static uint8_t adv_handle = GAP_INVALID_ADV_HANDLE;
static uint16_t acl_conn_handle = GAP_INVALID_CONN_HANDLE;

static int rm_ctrl_acl_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param);

/***************************** function implementation ************************/
static void rm_ctrl_hci_cmp_handler(uint16_t cmd_opcode, struct hci_cmd_evt_param_t *param)
{
    TRACE(0, "%s op %x status %x", __func__, cmd_opcode, param->event_status);
}

static void rm_ctrl_acl_start_connect(bt_bdaddr_t addr)
{
    gap_init_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS;
    params.peer_type = BT_ADDR_TYPE_PUBLIC;
    params.initiating_phys = GAP_PHY_BIT_LE_2M;
    params.peer_addr = addr;

    gap_start_initiating(&params, rm_ctrl_acl_source_callback);
}

static int rm_ctrl_acl_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
    TRACE(0, "hdl %04x event: %d", connhdl, event);

    if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT)
    {
        const gap_adv_report_t *adv_report = param.init_adv_report;
        if (adv_report->data_length)
        {
            TRACE(1, "adv_report->data_length: %d", adv_report->data_length);
            DUMP8("%02x ", adv_report->data, adv_report->data_length);

            BLE_ADV_DATA_T *particle;
            for (uint32_t offset = 0; offset < adv_report->data_length;)
            {
                particle = (BLE_ADV_DATA_T *)(adv_report->data + offset);

                uint16_t servicesUuid = RM_CTRL_ACL_SERVICE_UUID;
                if ((BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type) &&
                        (!memcmp(particle->value, (void *)&servicesUuid, sizeof(servicesUuid))))
                {
                    TRACE(0, "found tareget device!");
                    gap_disable_scanning();
                    rm_ctrl_acl_start_connect(adv_report->peer_addr);
                    break;
                }
                offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
            }
        }
    }
    else if (event == GAP_CONN_EVENT_OPENED)
    {
        acl_conn_handle = connhdl;
        struct hci_le_set_phy set_phy = {0};

        set_phy.conn_handle = connhdl;
        set_phy.all_phys = 0; // bit-0 host has no tx phy prefer, bit-1 host has no rx phy prefer
        set_phy.tx_phys = GAP_PHY_BIT_LE_2M;
        set_phy.rx_phys = GAP_PHY_BIT_LE_2M;
        set_phy.phy_options = GAP_CODED_PHY_NO_PREFER_CODING;

        gap_send_raw_hci_cmd(HCI_LE_SET_PHY, sizeof(struct hci_le_set_phy),
                                    (uint8_t *)&set_phy, rm_ctrl_hci_cmp_handler, NULL);

    }
    else if (event == GAP_CONN_EVENT_CLOSED)
    {
        acl_conn_handle = GAP_INVALID_CONN_HANDLE;
    }
    else if (event == GAP_CONN_EVENT_PHY_UPDATE)
    {
        gap_le_remote_features_t *feats = param.le_remote_features;

        TRACE(0, "remote features connhdl %04x le_feat_page_0 %04x %04x le_feat_page_1 %04x",
                                feats->connhdl,
                                feats->conn->peer.le_feat_page_0[0],
                                feats->conn->peer.le_feat_page_0[1],
                                feats->conn->peer.le_feat_page_1[0]);

        uint16_t conn_interval_min_125us = 100;
        uint16_t conn_interval_max_125us = 100;
        uint16_t subrate_factor_min = 10;
        uint16_t subrate_factor_max = 10;
        uint16_t max_peripheral_latency = 0;
        uint16_t conn_continuation_number = 0;
        uint16_t superv_timeout_10ms = 1000;
        uint16_t min_ce_length_125us = 10;
        uint16_t max_ce_length_125us = 10;

        struct hci_le_connection_rate_request cmd = {0};
        uint8_t min_intv_reso = 0x0A;

        cmd.conn_handle = co_host_to_uint16_le(acl_conn_handle);
        cmd.conn_intv_125us_min = CO_DIVIDE_CEIL(co_host_to_uint16_le(conn_interval_min_125us), min_intv_reso) * min_intv_reso;
        cmd.conn_intv_125us_max = CO_DIVIDE_CEIL(co_host_to_uint16_le(conn_interval_max_125us), min_intv_reso) * min_intv_reso;
        cmd.subrate_min = co_host_to_uint16_le(subrate_factor_min);
        cmd.subrate_max = co_host_to_uint16_le(subrate_factor_max);
        cmd.max_latency = co_host_to_uint16_le(max_peripheral_latency);
        cmd.continuation_number = co_host_to_uint16_le(conn_continuation_number);
        cmd.superv_timeout = co_host_to_uint16_le(superv_timeout_10ms);
        cmd.ce_len_125us_min = co_host_to_uint16_le(min_ce_length_125us);
        cmd.ce_len_125us_max = co_host_to_uint16_le(max_ce_length_125us);

        gap_send_raw_hci_cmd(HCI_LE_CONNECTION_RATE_REQUEST, sizeof(cmd),
                                (uint8_t *)&cmd, rm_ctrl_hci_cmp_handler, NULL);
    }
    else if (event == GAP_CONN_EVENT_CONN_RATE_CHANGE)
    {
        uint16_t frame_space_min_us = 80;
        uint16_t frame_space_max_us = 80;
        uint8_t phy_bits = GAP_PHY_BIT_LE_1M | GAP_PHY_BIT_LE_2M | GAP_PHY_BIT_LE_CODED;
        uint16_t spacing_types_bits = GAP_SPACING_TYPE_BIT_T_IFS_ACL_CP | GAP_SPACING_TYPE_BIT_T_IFS_ACL_PC;

        struct hci_le_frame_space_update cmd;

        cmd.conn_handle = co_host_to_uint16_le(acl_conn_handle);
        cmd.frame_space_min_us = co_host_to_uint16_le(frame_space_min_us);
        cmd.frame_space_max_us = co_host_to_uint16_le(frame_space_max_us);
        cmd.phy_bits = phy_bits;
        cmd.spacing_types_bits = spacing_types_bits;

        gap_send_raw_hci_cmd(HCI_LE_FRAME_SPACE_UPDATE, sizeof(cmd),
                                        (uint8_t *)&cmd, rm_ctrl_hci_cmp_handler, NULL);
    }

    return 0;
}

void rm_ctrl_acl_start_scan(void)
{
    gap_scan_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    params.active_scan = false;
    params.filter_duplicated = true;
    params.slow_scan = false;
    params.continue_scanning = false;
    params.has_custom_scan_timing = false;
    params.dont_auto_start = false;
    params.duration_10ms = 10000;

    gap_start_scanning(&params, (gap_scan_callback_t)rm_ctrl_acl_source_callback);
}


void rm_ctrl_acl_send_data(void)
{
    uint8_t data[RM_CTRL_DATA_LEN] = {0};
    memcpy(data, ACL_CTRL_DATA, sizeof(data));
    uint8_t payload_len = sizeof(data);

    if (payload_len > RM_CTRL_DATA_LEN)
    {
        payload_len = RM_CTRL_DATA_LEN;
    }

    struct acl_packet_t
    {
        struct hci_acl_header_t acl_header;
        struct l2cap_header_t l2cap_header;
        uint8_t payload_data[RM_CTRL_DATA_LEN];
    } acl_packet;

    uint16_t acl_data_length = sizeof(struct l2cap_header_t) + payload_len;  // length 0~13 rfu 14~15

    if (acl_conn_handle == HCI_INVALID_CONN_HANDLE)
    {
        TRACE(0, "%s invalid conhdl", __func__);
        return;
    }

    if (payload_len == 0)
    {
        TRACE(0, "%s invalid payloadlen %d", __func__, payload_len);
        return;
    }

    acl_packet.acl_header.acl_hci_type = HCI_DATA_TYPE_ACL;
    acl_packet.acl_header.acl_conn_handle = co_host_to_uint16_le(acl_conn_handle);
    acl_packet.acl_header.acl_data_length = co_host_to_uint16_le(acl_data_length);
    acl_packet.l2cap_header.pdu_len = co_host_to_uint16_le(payload_len);
    acl_packet.l2cap_header.dcid = co_host_to_uint16_le(0x0004);
    memcpy(acl_packet.payload_data, data, payload_len);

    rm_ctrl_send_data((uint8_t*)&acl_packet, sizeof(struct hci_acl_header_t) + sizeof(struct l2cap_header_t) + payload_len);
}

static int rm_ctrl_acl_sink_callback(uintptr_t adv, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    TRACE(0, "hdl %x event: %d", adv, event);

    if (event == GAP_CONN_EVENT_CLOSED)
    {
        if (param.conn_closed->error_code == BT_LL_ERR_CON_TIMEOUT)
        {
            TRACE(0, "[%s] sink ACL timeout (0x08), reopen sink", __func__);
            rm_ctrl_acl_start_adv();
            return 0;
        }

    }
    else if (event == GAP_CONN_EVENT_OPENED)
    {
        gap_disable_advertising(adv_handle, true, GAP_ADV_DISABLE_BY_NONE);
        adv_handle = GAP_INVALID_ADV_HANDLE;
    }
    return 0;
}

void rm_ctrl_acl_start_adv(void)
{
    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    adv_data[0] = BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH;
    adv_data[1] = BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT | BES_GAP_BR_EDR_NOT_SUPPORTED_BIT;
    adv_data_len = 3;

    struct rm_ctrl_acl_advData
    {
        uint8_t len;
        uint8_t type;
        uint16_t rm_ctrl_acl_uuid;
    } rm_ctrl_acl_advData;

    rm_ctrl_acl_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    rm_ctrl_acl_advData.rm_ctrl_acl_uuid = RM_CTRL_ACL_SERVICE_UUID;
    rm_ctrl_acl_advData.len = sizeof(rm_ctrl_acl_advData) - sizeof(rm_ctrl_acl_advData.len);
    memcpy(&adv_data[adv_data_len], &rm_ctrl_acl_advData, sizeof(rm_ctrl_acl_advData));
    adv_data_len += sizeof(rm_ctrl_acl_advData);

    // Local Name
    const char *local_name = bt_get_ble_local_name();
    if (local_name != NULL)
    {
        uint32_t name_len = strlen(local_name);
        uint32_t avail = (sizeof(adv_data) > (uint32_t)adv_data_len + 2) ?
                         (sizeof(adv_data) - (uint32_t)adv_data_len - 2) : 0;
        if (name_len > avail)
        {
            TRACE(3, "[%s] local name truncated %u -> %u", __func__, name_len, avail);
            name_len = avail;
        }
        if (name_len > 0)
        {
            adv_data[adv_data_len] = (uint8_t)(name_len + sizeof(uint8_t));
            adv_data_len++;
            adv_data[adv_data_len] = BES_GAP_AD_TYPE_COMPLETE_NAME;
            adv_data_len++;
            memcpy(&adv_data[adv_data_len], local_name, name_len);
            adv_data_len += name_len;
        }
    }

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = true;
    adv.scannable = true;
    adv.use_legacy_pdu = true;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;

    adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)rm_ctrl_acl_sink_callback);
    gap_set_adv_data(adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(adv_handle, 0, 0);
}
