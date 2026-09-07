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
 * @brief ULL ACL transport module.
 *
 ****************************************************************************/
#ifdef ULL_ACL_SUPPORT

#include "app_ull_acl.h"

#define ULL_ACL_SERVICE_UUID    (0xFF87)

typedef struct {
    bool opened;
    enum ULL_ACL_ROLE_T role;
    uint8_t  adv_handle;     // peripheral only: adv handle, GAP_INVALID_ADV_HANDLE if none
    uintptr_t conn_handle;   // active ACL connection handle, HCI_INVALID_CONN_HANDLE if none
    ull_trans_acl_cfg_t cfg; // cached configuration from ull_acl_open()
} ull_acl_env_t;

static ull_acl_env_t ull_acl_env;

static int ull_acl_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param);
static int ull_acl_sink_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param);

/***************************** function implementation ************************/
static void ull_acl_hci_cmp_handler(uint16_t cmd_opcode, struct hci_cmd_evt_param_t *param)
{
    TRACE(0, "%s op %x status %x", __func__, cmd_opcode, param->event_status);

}

static void ull_acl_start_connect(bt_bdaddr_t addr)
{
    gap_init_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS;
    params.peer_type = (ull_acl_env.cfg.addr_type != 0) ?
                       BT_ADDR_TYPE_RANDOM : BT_ADDR_TYPE_PUBLIC;
    params.initiating_phys = GAP_PHY_BIT_LE_2M;
    params.peer_addr = addr;

    gap_start_initiating(&params, ull_acl_source_callback);
}

static int ull_acl_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
    TRACE(0, "hdl %x event: %d", connhdl, event);

    if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT) {
        const gap_adv_report_t *adv_report = param.init_adv_report;
        if (adv_report->data_length) {
            TRACE(1, "adv_report->data_length: %d", adv_report->data_length);
            DUMP8("%02x ", adv_report->data, adv_report->data_length);

            BLE_ADV_DATA_T *particle;
            for (uint32_t offset = 0; offset + ADV_PARTICLE_HEADER_LEN <= adv_report->data_length;) {
                particle = (BLE_ADV_DATA_T *)(adv_report->data + offset);

                if (particle->length == 0)
                    break;

                uint16_t servicesUuid = ULL_ACL_SERVICE_UUID;
                if ((BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type) &&
                        (particle->length >= sizeof(servicesUuid)) &&
                        (!memcmp(particle->value, (void *)&servicesUuid, sizeof(servicesUuid)))) {
                    TRACE(0, "found target device!");
                    gap_disable_scanning();
                    ull_acl_start_connect(adv_report->peer_addr);
                    break;
                }
                offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
            }
        }
    } else if (event == GAP_CONN_EVENT_OPENED) {
        ull_acl_env.conn_handle = connhdl;

        struct hci_le_set_phy set_phy = {0};

        set_phy.conn_handle = connhdl;
        set_phy.all_phys = 0;
        set_phy.tx_phys = GAP_PHY_BIT_LE_HDT;
        set_phy.rx_phys = GAP_PHY_BIT_LE_HDT;
        set_phy.phy_options = GAP_PHY_RATES_BIT_LE_HDT_7_5;

        gap_send_raw_hci_cmd(HCI_LE_SET_PHY, sizeof(struct hci_le_set_phy),
                                    (uint8_t *)&set_phy, ull_acl_hci_cmp_handler, NULL);
    } else if (event == GAP_CONN_EVENT_CLOSED) {
        ull_acl_env.conn_handle = HCI_INVALID_CONN_HANDLE;
    }

    return 0;
}

static void ull_acl_start_scan(void)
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

    gap_start_scanning(&params, (gap_scan_callback_t)ull_acl_source_callback);
}

static int ull_acl_sink_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
    TRACE(0, "hdl %x event: %d", connhdl, event);

    if (event == GAP_CONN_EVENT_OPENED) {
        ull_acl_env.conn_handle = connhdl;
    } else if (event == GAP_CONN_EVENT_CLOSED) {
        ull_acl_env.conn_handle = HCI_INVALID_CONN_HANDLE;

        if (param.conn_closed->error_code == BT_LL_ERR_CON_TIMEOUT) {
            TRACE(0, "[%s] sink ACL timeout (0x08), reopen sink", __func__);
            // TODO: implement sink reopen logic
            return 0;
        }
    }
    return 0;
}

static void ull_acl_start_adv(void)
{
    uint8_t adv_data[64] = {0};
    uint8_t adv_data_len = ull_trans_build_adv_data(adv_data, sizeof(adv_data), ULL_ACL_SERVICE_UUID);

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

    ull_acl_env.adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)ull_acl_sink_callback);
    if (ull_acl_env.adv_handle == GAP_INVALID_ADV_HANDLE) {
        TRACE(1, "[%s] failed to create advertising set", __func__);
        return;
    }
    gap_set_adv_data(ull_acl_env.adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(ull_acl_env.adv_handle, 0, 0);
}


void ull_acl_open(enum ULL_ACL_ROLE_T role, const ull_trans_acl_cfg_t *cfg)
{
    if (ull_acl_env.opened) {
        TRACE(1, "[%s] already opened, close first", __func__);
        return;
    }

    ull_acl_env.opened = true;
    ull_acl_env.role = role;
    ull_acl_env.adv_handle = GAP_INVALID_ADV_HANDLE;
    ull_acl_env.conn_handle = HCI_INVALID_CONN_HANDLE;

    // Cache configuration for later use
    if (cfg) {
        memcpy(&ull_acl_env.cfg, cfg, sizeof(ull_trans_acl_cfg_t));
    } else {
        memset(&ull_acl_env.cfg, 0, sizeof(ull_trans_acl_cfg_t));
    }

    if (role == ULL_ACL_CENTRAL) {
        ull_acl_start_scan();
    } else if (role == ULL_ACL_PERIPHERAL) {
        ull_acl_start_adv();
    }
}

void ull_acl_close(void)
{
    if (!ull_acl_env.opened) {
        return;
    }

    if (ull_acl_env.conn_handle != HCI_INVALID_CONN_HANDLE) {
        gap_terminate_connection(ull_acl_env.conn_handle, HCI_ERR_CONN_TERM_USER_REQ);
        ull_acl_env.conn_handle = HCI_INVALID_CONN_HANDLE;
    }

    if (ull_acl_env.role == ULL_ACL_CENTRAL) {
        gap_disable_scanning();
    } else if (ull_acl_env.role == ULL_ACL_PERIPHERAL) {
        if (ull_acl_env.adv_handle != GAP_INVALID_ADV_HANDLE) {
            gap_disable_advertising(ull_acl_env.adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);
            ull_acl_env.adv_handle = GAP_INVALID_ADV_HANDLE;
        }
    }

    ull_acl_env.opened = false;
    TRACE(0, "[%s] closed", __func__);
}

#endif /* ULL_ACL_SUPPORT */

