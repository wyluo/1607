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

#ifdef CFG_APP_OTAC
#include "app_ble_mota.h"
#include "app_ble_otac.h"
#endif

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

#if defined (FINDMY_ENABLED)
extern "C" void app_ble_findmy_init(void);
extern "C" void app_ble_findmy_deinit(void);
extern "C" void ble_findmy_notify_pair_complete_handler(uint8_t conidx, uint8_t *addr);
extern "C" void ble_findmy_notify_encrypt_complete_handler(uint8_t conidx, uint8_t *addr, uint8_t *ltk);
#endif /// FINDMY_ENABLED

static struct app_ble_mgr_environment
{
    app_ble_mgr_adv_report_cb adv_report_cb;

#if (BLE_AUDIO_ENABLED)
    uint32_t cis_connected_total_bf;
    uint32_t cis_bigger_than_5ms_bf;
#endif /* BLE_AUDIO_ENABLED */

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
#if (FINDMY_ENABLED)
        bt_connect_encrypt_handled_t *connect_encrypt = &(event->p.connect_encrypt_handled);
        ble_findmy_notify_encrypt_complete_handler(connect_encrypt->conidx, connect_encrypt->addr, connect_encrypt->enc_key);
#endif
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
#if (FINDMY_ENABLED)
        bt_pair_complete_handled_t *pair_cmp = &(event->p.pairing_cmp_handled);
        ble_findmy_notify_pair_complete_handler(pair_cmp->conidx, pair_cmp->initiator.identity_address.addr);
#endif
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

#if (BLE_AUDIO_ENABLED)
static void app_ble_mgr_lea_evt_handler_ind(const bt_lea_evt_packet_t *evt_pkt)
{
    const bt_lea_evt_header_t *header = (bt_lea_evt_header_t *)evt_pkt;

    switch (header->type)
    {
        case BT_LEA_EVT_CIS_ESTABLISHED_IND:
        {
            const bt_lea_cis_info_t *p = evt_pkt->lea_cis_established_ind.p_cis_estb;
            uint32_t cis_mask = (1 << (p->cis_id  + (p->con_lid * 8)));

            if (app_ble_mgr_env.cis_connected_total_bf == 0)
            {
                TRACE(0, "Any cis is established");
            }

            app_ble_mgr_env.cis_connected_total_bf |= cis_mask;

            if (p->cig_config.iso_intv_frames > 4)
            {
                app_ble_mgr_env.cis_bigger_than_5ms_bf |= cis_mask;
            }
        }
        break;
        case BT_LEA_EVT_CIS_DISCONNECTED_IND:
        {
            const bt_lea_evt_cis_disconnected_ind_t *p = &(evt_pkt->lea_cis_disconnected_ind);
            uint32_t cis_mask = (1 << (p->cis_id  + (p->con_lid * 8)));

            if (app_ble_mgr_env.cis_connected_total_bf != 0)
            {
                app_ble_mgr_env.cis_connected_total_bf &= ~cis_mask;
                app_ble_mgr_env.cis_bigger_than_5ms_bf &= ~cis_mask;
            }
        }
        break;
        default:
        break;
    }
}
#endif /* BLE_AUDIO_ENABLED */

void app_ble_mgr_init(uint16_t appearance)
{
    bta_ble_register_event_callback(app_ble_mgr_global_handler_ind);

    bt_ble_dev_cfg_t cfg =
    {
        .dev_appearance_uuid_le = appearance,
    };

    bta_ble_set_device_config(&cfg);

#if (BLE_AUDIO_ENABLED)
    bta_lea_register_event_callback(app_ble_mgr_lea_evt_handler_ind);

    bt_lea_dev_cfg_t lea_cfg =
    {
        // Unspecified Audio context preferred
        .init_capa_pref_context_bf = BT_LEA_CONTEXT_TYPE_UNSPECIFIED_BIT,
        // Default using encrypted SIRK
        .disable_sirk_in_encrypted = false,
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

#if defined (FINDMY_ENABLED)
    app_ble_findmy_init();
#endif

#ifdef CFG_APP_OTAC
    app_ble_mota_init();
    app_ble_otac_init();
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

#if defined (FINDMY_ENABLED)
    app_ble_findmy_deinit();
#endif

#ifdef CFG_APP_OTAC
    app_ble_otac_deinit();
    app_ble_mota_deinit();
#endif
}

void app_ble_mgr_scan_result_report_cb_register(app_ble_mgr_adv_report_cb adv_report_cb)
{
    app_ble_mgr_env.adv_report_cb = adv_report_cb;
}

#endif /* BLE_HOST_SUPPORT */
