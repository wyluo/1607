/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifdef BLE_HOST_SUPPORT

#include "bta_ble_api.h"

#include "app_ble_mgr.h"

#include "hal_trace.h"

#if defined(ANCC_ENABLED)
extern void app_ble_ancc_init(void);
extern void app_ble_ancc_deinit(void);
#endif /// ANCC_ENABLED

#if defined(BLE_BATT_ENABLE)
extern void app_ble_batt_init(void);
extern void app_ble_batt_deinit(void);
#endif /// BLE_BATT_ENABLE

#if defined(SWIFT_ENABLED)
extern void app_ble_swift_init(void);
extern void app_ble_swift_deinit(void);
#endif /// SWIFT_ENABLED

#if defined (BLE_HRPS_ENABLED)
extern void app_ble_hrps_init(void);
extern void app_ble_hrps_deinit(void);
#endif /// BLE_HRPS_ENABLED

static struct app_ble_mgr_environment
{
    app_ble_mgr_adv_report_cb adv_report_cb;

} app_ble_mgr_env = {0};

static void app_ble_mgr_global_handler_ind(bt_ble_conn_evt_t *event, void *p_ret_val)
{
    if (BT_BLE_LINK_CONNECTED_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_DISCONNECT_EVENT  == event->evt_type)
    {

    }
    else if (BT_BLE_CONNECT_ENCRYPT_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_CONN_PARAM_UPDATE_REQ_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_RPA_ADDR_PARSED_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_SMP_PAIRING_REQ_EVENT == event->evt_type)
    {
#if 0
        bool *p_need_auto_cfm = (bool *)(p_ret_val);
        /// Custom user reject or accept
        uint8_t user_err_code = 0;

        // Handle pairing request by upper
        *p_need_auto_cfm = app_custom_user_request_pairing(event->p.smp_pairing_request.connhdl, &user_err_code);

        if (*p_need_auto_cfm == false)
        {
            bta_ble_send_pairing_rsp(&(event->p.smp_pairing_request.peer_addr), NULL, user_err_code);
        }
#endif
    }
    else if (BT_BLE_CONNECT_NC_EXCH_EVENT == event->evt_type)
    {
#if 0
        ble_bdaddr_t *p_peer_addr = &(event->p.connect_nc_exch_handled.peer_addr);

        bool *p_need_auto_cfm = (bool *)(p_ret_val);
        // Handle pairing request by upper
        *p_need_auto_cfm = false;

        bt_ble_smp_input_t input =
        {
            .user_confirmed = true,
        };

        bta_ble_send_user_input_rsp(p_peer_addr, BT_BLE_SMP_NC_CMP_CONFIRM, &input);
#endif
    }
    else if (BT_BLE_PASSKEY_DISPLAY_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_SMP_PAIRING_CMP_EVENT == event->evt_type)
    {

    }
    else if (BT_BLE_SCAN_DATA_REPORT_EVENT == event->evt_type)
    {
        bt_scan_data_report_handled_t *adv_report = &(event->p.scan_data_report_handled);

        if (app_ble_mgr_env.adv_report_cb != NULL)
        {
            app_ble_mgr_env.adv_report_cb(&(adv_report->trans_addr), adv_report->rssi, adv_report->data,
                                          adv_report->length >= 0xFF ? adv_report->length : 0xFF);
        }
    }
    else if (BT_BLE_SMP_IA_IRK_INFO_REQ_EVENT == event->evt_type)
    {
#if 0
        ble_bdaddr_t *p_peer_addr = &(event->p.smp_ia_irk_request.peer_addr);

        bool *p_need_auto_cfm = (bool *)(p_ret_val);
        // Handle smp ia irk request by upper
        *p_need_auto_cfm = false;

        bt_ble_smp_input_t input =
        {
            .ia_irk_cfm =
            {
                .identity_addr = {{0x01}, 0x00},
                .irk =
                {
                    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                    0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10
                },
            }
        };

        bta_ble_send_user_input_rsp(p_peer_addr, BT_BLE_SMP_IA_IRK_INFO, &input);
#endif
    }
}

void app_ble_mgr_init(uint16_t appearance)
{
    bta_ble_register_event_callback(app_ble_mgr_global_handler_ind);

    bt_ble_dev_cfg_t cfg =
    {
        .dev_appearance_uuid_le = appearance,
    };

    bta_ble_set_device_config(&cfg);

#if (BLE_AUDIO_ENABLED)
    bt_lea_dev_cfg_t lea_cfg =
    {
        .init_capa_pref_context_bf = 0x0000,
    };

    bta_lea_set_device_config(&lea_cfg);
#endif

#if defined(ANCC_ENABLED)
    app_ble_ancc_init();
#endif

#if defined(SWIFT_ENABLED)
    app_ble_swift_init();
#endif

#if defined (BLE_BATT_ENABLE)
    app_ble_batt_init();
#endif

#if defined (BLE_HRPS_ENABLED)
    app_ble_hrps_init();
#endif

}

void app_ble_mgr_deinit(void)
{
    bta_ble_unregister_event_callback(app_ble_mgr_global_handler_ind);

#if defined(ANCC_ENABLED)
    app_ble_ancc_deinit();
#endif

#if defined(SWIFT_ENABLED)
    app_ble_swift_deinit();
#endif

#if defined (BLE_BATT_ENABLE)
    app_ble_batt_deinit();
#endif

#if defined (BLE_HRPS_ENABLED)
    app_ble_hrps_deinit();
#endif
}

void app_ble_mgr_scan_result_report_cb_register(app_ble_mgr_adv_report_cb adv_report_cb)
{
    app_ble_mgr_env.adv_report_cb = adv_report_cb;
}

#endif /* BLE_HOST_SUPPORT */