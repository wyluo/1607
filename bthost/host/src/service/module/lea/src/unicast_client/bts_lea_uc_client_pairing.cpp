/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "list.h"
#include "hsm.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_client.h"
#include "bt_svc_lea_uc_client_api.h"
#include "app_bt_func.h"
#include "bt_service.h"
#include "bthost_logger.h"
#include "bes_aob_api.h"
#include "bes_gap_api.h"
#include "bt_drv_interface.h"
#include "nvrecord_ble.h"
#include "aob_csip_api.h"
#include "aob_conn_api.h"
#include "app_ble.h"
#if defined(BLE_USB_AUDIO_SUPPORT) && defined(BLE_USB_AUDIO_IS_DONGLE_ROLE)
#include "usb_audio_app.h"
#endif

#ifdef AOB_MOBILE_ENABLED
#define BTS_LEA_UC_NAME_LEN_MAX 50

typedef struct
{
    uint8_t first_conn : 1;
    uint8_t usb_onoff : 1;
    uint8_t rfu : 6;
} lea_central_pairing_cfg_t;

static uint8_t test_ble_addr[2][6];
static lea_central_pairing_cfg_t central_pairing_cfg = {0};
static ble_audio_mobile_core_config *p_core_cfg;
static char dev_name[BTS_LEA_UC_NAME_LEN_MAX+1];

POSSIBLY_UNUSED void app_lea_central_config_peer_ble_addr(uint8_t index, uint8_t *pAddr)
{
    if (index < 2)
    {
        memcpy(test_ble_addr[index], pAddr, 6);
        LOG_I("Config peer ble addr as:");
        DUMP8_I(pAddr, 6);
    }
}

POSSIBLY_UNUSED bool app_lea_central_match_peer_ble_addr(uint8_t *pAddr)
{
    for (uint8_t index = 0; index < 2; index++)
    {
        if (!memcmp(pAddr, test_ble_addr[index], 6))
        {
            LOG_I("Find the matched device!");
            return true;
        }
    }

    return false;
}

int bts_lea_uc_cli_conn(uint8_t *addr, uint8_t addr_type, uint32_t timeout_ms)
{
    ble_bdaddr_t ble_connect_addr = {0};

    bes_ble_bap_set_activity_type(GAF_BAP_ACT_TYPE_CIS_AUDIO);
    ble_connect_addr.addr_type = addr_type;
    memcpy(ble_connect_addr.addr, addr, BTIF_BD_ADDR_SIZE);

    return bt_svc_lea_uc_client_start_connecting(&ble_connect_addr, timeout_ms);
}

int bts_lea_uc_cli_conn_cancel(void)
{
    return bt_svc_lea_uc_client_cancel_connecting();
}

int bts_lea_uc_cli_disconn(uint8_t *ble_addr)
{
    ble_bdaddr_t ble_connect_addr = {0};

    memcpy(ble_connect_addr.addr, ble_addr, BTIF_BD_ADDR_SIZE);
    bt_svc_lea_uc_client_disconnecting(&ble_connect_addr);

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_scan_start(void)
{
    bes_ble_scan_param_t scan_param = {0};
    bes_ble_bap_set_activity_type(GAF_BAP_ACT_TYPE_CIS_AUDIO);
    scan_param.scanType = 1;
    scan_param.scanFolicyType = BLE_DEFAULT_SCAN_POLICY;
    scan_param.scanWindowMs = 20;
    scan_param.scanIntervalMs = 50;
    bes_ble_gap_start_scan(&scan_param);

    return BT_SVC_ERROR_NO;
}

int bts_lea_uc_cli_scan_stop(void)
{
    app_ble_stop_scan();

    return BT_SVC_ERROR_NO;
}

static void bts_lea_uc_client_pairing_check(ble_bdaddr_t *bdaddr)
{
    LOG_I("%s", __func__);
    if (!central_pairing_cfg.first_conn) {
        uint8_t finished = bt_svc_lea_uc_client_conn_next_paired_dev(bdaddr);
        if (!finished) {
            bts_lea_uc_cli_scan_start();
        }
    } else {
        central_pairing_cfg.first_conn = false;
        uint8_t device_to_be_connected = bes_ble_bap_get_device_num_to_be_connected();
        device_to_be_connected = (device_to_be_connected == 0) ?
#if defined (BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT)
        1 : device_to_be_connected;
#else
        BLE_CONNECTION_MAX : device_to_be_connected;
#endif
        if (bes_ble_gap_connection_count() < device_to_be_connected) {
            bts_lea_uc_cli_scan_start();
        }
    }
}

static void bts_lea_uc_cli_pairing_acl_state_cb(uint32_t evt_type, ble_event_handled_t *p)
{
    RUNTIME_ASSERT(p != NULL, "%s null pointer %p", __func__, p);

    switch (evt_type)
    {
        case MOB_BLE_AUD_CONNECTION_FAILED:
        {
            LOG_I("%s, reconnnect failed %d", __func__, p->connecting_failed_handled.err_code);
            DUMP8_I(p->connecting_failed_handled.peer_bdaddr.addr, BT_ADDR_OUTPUT_PRINT_NUM);
        } break;
        case MOB_BLE_AUD_BOND_FAIL:
        {
            bts_lea_uc_cli_scan_start();
        } break;
        case MOB_BLE_AUD_CONNECTION_TIMEOUT:
        case MOB_BLE_AUD_CONNECTED:
        {
#if defined(BLE_USB_AUDIO_SUPPORT)&&defined(BLE_USB_AUDIO_IS_DONGLE_ROLE)
            if (p_core_cfg->audio_routing_on_link) {
                if (!central_pairing_cfg.usb_onoff) {
                    usb_audio_app(true);
                    central_pairing_cfg.usb_onoff = true;
                }
            }
#endif
            bts_lea_uc_client_pairing_check(&p->connect_handled.peer_bdaddr);
        } break;
        case MOB_BLE_AUD_DISCONNECTED:
        {
#if defined(BLE_USB_AUDIO_SUPPORT)&&defined(BLE_USB_AUDIO_IS_DONGLE_ROLE)
            if (p_core_cfg->audio_routing_on_link) {
                if(!bes_ble_gap_connection_count() && central_pairing_cfg.usb_onoff) {
                    usb_audio_app(false);
                    central_pairing_cfg.usb_onoff = false;
                }
            }
#endif
            LOG_I("%s err code %d", __func__, p->disconnect_handled.errCode);
            if (p->disconnect_handled.errCode == BES_ERROR_CON_TERM_BY_LOCAL_HOST) {
                goto exit;
            }
            bts_lea_uc_client_pairing_check(&p->connect_handled.peer_bdaddr);
        } break;
        default:
            break;
    }

exit:
    return;
}

static void bts_lea_uc_cli_pairing_scan_report_cb(ble_event_t *event)
{
    if (bt_svc_lea_uc_server_is_ux_mobile())
    {
        ble_event_handled_t *ble_event = &event->p;
        BLE_ADV_DATA_T *particle;

        for (uint32_t offset = 0; offset < ble_event->scan_data_report_handled.length;)
        {
            /// get the particle of adv data
            particle = (BLE_ADV_DATA_T *)(ble_event->scan_data_report_handled.data + offset);
            bool ble_start_connect = false;
            bool isConnecting = app_ble_is_connection_on_by_addr(ble_event->scan_data_report_handled.trans_addr.addr);
            bool isConnected = bt_svc_lea_uc_client_check_device_connected(ble_event->scan_data_report_handled.trans_addr.addr);

#if !defined(BLE_AUDIO_CSIP_SUPPORT)
            uint16_t servicesUuid = GATT_SVC_AUDIO_STREAM_CTRL;
            if ((BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type) &&
                    (!memcmp(particle->value, (void *)&servicesUuid, sizeof(servicesUuid))) &&
                    (!isConnecting) && (!isConnected))
            {
                ble_start_connect = true;
            }
#else
            if ((BLE_ADV_TYPE_COMPLETE_NAME == particle->type) && \
                    (!memcmp(particle->value, app_ble_get_local_name(), particle->length - 1)) &&
                    (!isConnecting) && (!isConnected))
            {
                ble_start_connect = true;
            }
#endif

            if (!ble_start_connect)
            {
                // TODO: can set unicast server's name here
                /*
                for (uint16_t index = 0;index < particle->length;index++)
                {
                    if (0 == memcmp(&(particle->value[index]), "test", 4))
                    {
                        ble_start_connect = true;
                    }
                }
                ble_start_connect = app_lea_central_match_peer_ble_addr(
                        ble_event->scan_data_report_handled.trans_addr.addr);
                */
            }


            if (ble_start_connect)
            {
                LOG_I("AOB-CONN: found the fox!");
                app_ble_stop_scan();
                bes_ble_gap_connect_ble_audio_device((bes_ble_bdaddr_t *)&ble_event->scan_data_report_handled.trans_addr,
                                                     BES_GAP_OWN_PUBLIC, 2);
                break;
            }
            else if ((!isConnected) && (AOB_CSIP_RSI_ADV_AD_TYPE == particle->type))
            {
                if (aob_csip_mobile_if_has_connected_device())
                {
                    aob_csip_mobile_if_resolve_rsi_data(particle->value, particle->length - 1, &(ble_event->scan_data_report_handled.trans_addr));
                }
            }
            offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
        }
    }
}

static void bts_lea_uc_cli_pairing_capa_report_cb(uint8_t con_lid, uint8_t pac_lid, uint8_t direction, uint8_t total_num,
                                                  const AOB_CODEC_ID_T *codec_id, const AOB_BAP_CAPA_PARAM_T *capa, uint16_t pref_context)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    CHECK_SIZE_TYPE(AOB_CODEC_ID_T, sizeof(report_event.param.capa_report.codec_id));
    CHECK_SIZE_TYPE(bts_lea_uc_cli_capa_t, sizeof(AOB_BAP_CAPA_PARAM_T));

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_CAPA_REPORT;
    report_event.param.capa_report.con_idx = con_lid;
    report_event.param.capa_report.direction = direction;
    report_event.param.capa_report.pac_lid = pac_lid;
    report_event.param.capa_report.total_num = total_num;
    memcpy(report_event.param.capa_report.codec_id, codec_id, sizeof(*codec_id));
    report_event.param.capa_report.basic = *(bts_lea_uc_cli_capa_t *)capa;
    report_event.param.capa_report.preferred_contexts = pref_context;

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static void bts_lea_uc_cli_pairing_ava_context_report_cb(uint8_t con_lid, uint16_t sink_context, uint16_t src_context)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_AVA_CONTEXT;
    report_event.param.ava_context.con_idx = con_lid;
    report_event.param.ava_context.sink_context = sink_context;
    report_event.param.ava_context.src_context = src_context;

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static void bts_lea_uc_cli_pairing_supp_context_report_cb(uint8_t con_lid, uint16_t sink_context, uint16_t src_context)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_SUPP_CONTEXT;
    report_event.param.supp_context.con_idx = con_lid;
    report_event.param.supp_context.sink_context = sink_context;
    report_event.param.supp_context.src_context = src_context;

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static void bts_lea_uc_cli_pairing_audio_location_report_cb(uint8_t con_lid, uint8_t direction, uint32_t audio_location_bf)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_AUD_LOCATION;
    report_event.param.aud_location.con_idx = con_lid;
    report_event.param.aud_location.direction = direction;
    report_event.param.aud_location.aud_location_bf = audio_location_bf;

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static void bts_lea_uc_cli_pairing_ase_state_report_cb(uint8_t con_lid, uint8_t direction, uint8_t ase_id, uint8_t ase_state)
{
    bt_svc_lea_uc_cli_event_t report_event = {0};

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_ASE_STATE;
    report_event.param.ase_state.con_idx = con_lid;
    report_event.param.ase_state.direction = direction;
    report_event.param.ase_state.ase_id = ase_id;
    report_event.param.ase_state.ase_state = ase_state;

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static void bts_lea_uc_cli_pairing_cis_quality_report_cb(uint8_t con_lid, uint16_t status, uint16_t cis_handle,
                                                         uint8_t ase_id_sink, uint8_t ase_id_src, const AOB_ISO_QUALITY_INFO_T *quality)
{
    CHECK_SIZE_TYPE(bts_lea_uc_cli_iso_quality_t, sizeof(AOB_ISO_QUALITY_INFO_T));

    bt_svc_lea_uc_cli_event_t report_event = {0};

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_CIS_QUALITY;
    report_event.param.cis_quality.con_idx = con_lid;
    report_event.param.cis_quality.status = status;
    report_event.param.cis_quality.cis_hdl = cis_handle;
    report_event.param.cis_quality.ase_id_sink = ase_id_sink;
    report_event.param.cis_quality.ase_id_src = ase_id_src;

    if (quality != NULL)
    {
        report_event.param.cis_quality.quality = *(bts_lea_uc_cli_iso_quality_t *)quality;
    }

    bt_svc_lea_uc_cli_event_report(&report_event);
}

static BLE_AUD_MOB_CORE_EVT_CB_T bts_lea_uc_cli_pairing_cb =
{
    .mob_ble_acl_state_changed = bts_lea_uc_cli_pairing_acl_state_cb,
    .scan_data_report          = bts_lea_uc_cli_pairing_scan_report_cb,
    .pacs_codec_capa_report    = bts_lea_uc_cli_pairing_capa_report_cb,
    .pacs_ava_context_report   = bts_lea_uc_cli_pairing_ava_context_report_cb,
    .pacs_supp_context_report  = bts_lea_uc_cli_pairing_supp_context_report_cb,
    .pacs_aud_location_report  = bts_lea_uc_cli_pairing_audio_location_report_cb,
    .ascs_ase_state_report     = bts_lea_uc_cli_pairing_ase_state_report_cb,
    .ascs_cis_quality_report   = bts_lea_uc_cli_pairing_cis_quality_report_cb,
};

static void bts_lea_uc_cli_ex_pairing_acl_report_cb(uint32_t evt_type, ble_event_handled_t *p)
{
    bt_svc_lea_uc_cli_event_t event = {0};

    RUNTIME_ASSERT(p != NULL, "%s null pointer %p", __func__, p);

    switch (evt_type)
    {
        case MOB_BLE_AUD_CONNECTION_FAILED:
        case MOB_BLE_AUD_CONNECTION_TIMEOUT:
        case MOB_BLE_AUD_BOND_FAIL:
        {
            event.event_type = BTS_LEA_UC_CLI_EVENT_ACL_CONN;
            event.param.conn.status = BT_SVC_ERROR_UNKNOW;
            memcpy(event.param.conn.addr, p->connect_handled.peer_bdaddr.addr, 6);
            bt_svc_lea_uc_cli_event_report(&event);
        } break;
        case MOB_BLE_AUD_CONNECTED:
        {
            event.event_type = BTS_LEA_UC_CLI_EVENT_ACL_CONN;
            event.param.conn.con_idx = p->connect_handled.conidx;
            event.param.conn.status = BT_SVC_ERROR_NO;
            memcpy(event.param.conn.addr, p->connect_handled.peer_bdaddr.addr, 6);
            bt_svc_lea_uc_cli_event_report(&event);
        } break;
        case MOB_BLE_AUD_DISCONNECTED:
        {
            event.event_type = BTS_LEA_UC_CLI_EVENT_ACL_DISCONN;
            event.param.disconn.con_idx = p->disconnect_handled.conidx;
            event.param.disconn.status = BT_SVC_ERROR_NO;
            memcpy(event.param.disconn.addr, p->disconnect_handled.peer_bdaddr.addr, 6);
            bt_svc_lea_uc_cli_event_report(&event);
        } break;
        default:
            break;
    }
}

static void  bts_lea_uc_cli_ex_pairing_scan_report_cb(ble_event_t *event)
{
    uint8_t name_len;
    bt_svc_lea_uc_cli_event_t report_event = {0};

    ble_event_handled_t *ble_event = &event->p;
    BLE_ADV_DATA_T *particle;
    bool isConnecting = app_ble_is_connection_on_by_addr(ble_event->scan_data_report_handled.trans_addr.addr);
    bool isConnected = bt_svc_lea_uc_client_check_device_connected(ble_event->scan_data_report_handled.trans_addr.addr);

    for (uint32_t offset = 0; offset < ble_event->scan_data_report_handled.length;)
    {
        /// get the particle of adv data
        particle = (BLE_ADV_DATA_T *)(ble_event->scan_data_report_handled.data + offset);

        if ((BLE_ADV_TYPE_COMPLETE_NAME == particle->type) && (particle->length))
        {
            name_len = (particle->length-1) > BTS_LEA_UC_NAME_LEN_MAX? BTS_LEA_UC_NAME_LEN_MAX : particle->length-1;
            memcpy(dev_name, particle->value, name_len);
            dev_name[name_len] = 0;
            report_event.param.scan_report.name = dev_name;
        }

        if ((!isConnected) && (AOB_CSIP_RSI_ADV_AD_TYPE == particle->type))
        {
            if (aob_csip_mobile_if_has_connected_device())
            {
                aob_csip_mobile_if_resolve_rsi_data(particle->value, particle->length - 1, &(ble_event->scan_data_report_handled.trans_addr));
            }
        }
        offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
    }

    report_event.event_type = BTS_LEA_UC_CLI_EVENT_SCAN_REPORT;
    report_event.param.scan_report.addr = ble_event->scan_data_report_handled.trans_addr.addr;
    report_event.param.scan_report.addr_type = ble_event->scan_data_report_handled.trans_addr.addr_type;
    report_event.param.scan_report.rssi = ble_event->scan_data_report_handled.rssi;
    report_event.param.scan_report.data_len = ble_event->scan_data_report_handled.length;
    report_event.param.scan_report.data     = ble_event->scan_data_report_handled.data;

    if ((!isConnecting) && (!isConnected))
    {
        bt_svc_lea_uc_cli_event_report(&report_event);
    }
}

static BLE_AUD_MOB_CORE_EVT_CB_T bts_lea_uc_cli_pairing_ex_cb =
{
    .mob_ble_acl_state_changed = bts_lea_uc_cli_ex_pairing_acl_report_cb,
    .scan_data_report          = bts_lea_uc_cli_ex_pairing_scan_report_cb,
    .pacs_codec_capa_report    = bts_lea_uc_cli_pairing_capa_report_cb,
    .pacs_ava_context_report   = bts_lea_uc_cli_pairing_ava_context_report_cb,
    .pacs_supp_context_report  = bts_lea_uc_cli_pairing_supp_context_report_cb,
    .pacs_aud_location_report  = bts_lea_uc_cli_pairing_audio_location_report_cb,
    .ascs_ase_state_report     = bts_lea_uc_cli_pairing_ase_state_report_cb,
    .ascs_cis_quality_report   = bts_lea_uc_cli_pairing_cis_quality_report_cb,
};

static void bts_lea_uc_cli_pairing_start(uint8_t auto_pair)
{
    uint8_t *ble_addr = NULL;

    LOG_I("%s auto pair %d", __func__, auto_pair);

    if (!auto_pair)
    {
        bt_svc_lea_uc_client_core_register_event_cb(&bts_lea_uc_cli_pairing_ex_cb);
        return;
    }
    else
    {
        bt_svc_lea_uc_client_core_register_event_cb(&bts_lea_uc_cli_pairing_cb);
    }

    ble_addr = nvrecord_find_arbitrary_peer_ble_device_address();
    if (ble_addr) {
        bts_lea_uc_cli_conn(ble_addr, 0, 0);
    } else {
        central_pairing_cfg.first_conn = true;
        bts_lea_uc_cli_scan_start();
    }
}

void bts_lea_uc_client_pairing_init(uint8_t *param, int param_len)
{
    LOG_I("%s", __func__);
    ble_audio_mobile_core_config *p_mobile_core_cfg = bt_svc_lea_uc_client_get_core_config();
    if (p_mobile_core_cfg) {
#ifdef BLE_AUDIO_CENTRAL_SELF_PAIRING_FEATURE_ENABLED
        p_mobile_core_cfg->lea_central_pairing_enable = true;
#endif
#if defined(BLE_USB_AUDIO_SUPPORT)&&defined(BLE_USB_AUDIO_IS_DONGLE_ROLE)
        p_mobile_core_cfg->audio_routing_on_link = false;
#endif
        p_core_cfg= p_mobile_core_cfg;
    }

    bts_lea_uc_cli_pairing_start(param[0]);
}

#endif //AOB_MOBILE_ENABLED

