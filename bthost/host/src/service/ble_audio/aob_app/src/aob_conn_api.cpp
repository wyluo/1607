/**
 * @copyright Copyright (c) 2015-2021 BES Technic.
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
 */

/*****************************header include********************************/
#include "bthost_logger.h"
#include "nvrecord_ble.h"
#include "bt_drv_interface.h"
#include "bluetooth_ble_api.h"
#include "ble_audio_core_api.h"
#include "ble_audio_earphone_info.h"

#include "app_ble.h"

#include "aob_csip_api.h"
#include "aob_gatt_cache.h"
#include "aob_conn_api.h"
#include "aob_media_api.h"
#include "aob_bis_api.h"
#include "aob_volume_api.h"
#include "lea_adv_api.h"

#ifdef AOB_MOBILE_ENABLED
#include "ble_audio_mobile_info.h"
#endif

#include "app_acc_mcc_msg.h"
#include "app_arc_vcs_msg.h"
#include "app_acc_tbc_msg.h"
#include "app_gaf.h"

#include "gaf_media_stream.h"
#include "gaf_bis_media_stream.h"
#include "app_audio_focus_control.h"

#define SERVICE_DISCOVERY_PREFER_INTERVAL_1_25MS    (8)
/// Service data 16-bit UUID
#define AOB_AD_TYPE_SERVICE_16_BIT_DATA              0x16

/*********************external variable declaration*************************/
uint8_t ADV_FLAG_CUSTOM = 0;
/********************internal variable declaration**************************/
static struct aob_connection_info
{
    /// One bit represent one connection link
    uint8_t encrypted_bf;
    /// One bit represent one connection link
    uint8_t lea_connected_bf;
    /// One bit represent one connection link
    uint8_t new_paired_bf;
    /// GATT Cache restore bit
#if APP_GAF_ACC_ENABLE
    uint16_t gatt_c_restore_state[BLE_CONNECTION_MAX];
#endif
    BLE_AUD_CORE_EVT_CB_T ui_evt_cb;
    /// Extern registed event handlers
    BLE_AUDIO_CORE_GLOBAL_HANDLER_FUNC handlers[AOB_MAX_CORE_EVT_CB];
} aob_conn_info = {{0}};
/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/**********************private function declaration*************************/
static void aob_core_le_audio_connected_cb(uint8_t con_lid);

/************************private variable defination************************/

/****************************function defination****************************/
static void aob_conn_set_connected_state(uint8_t con_lid, bool is_connected)
{
    is_connected ? \
    set_bit(aob_conn_info.lea_connected_bf, con_lid) :
    clr_bit(aob_conn_info.lea_connected_bf, con_lid);
}

static bool aob_conn_get_connected_state(uint8_t con_lid)
{
    return get_bit(aob_conn_info.lea_connected_bf, con_lid);
}

static void aob_conn_set_conn_new_pair(uint8_t con_lid, bool is_new_paired)
{
    is_new_paired ? \
    set_bit(aob_conn_info.new_paired_bf, con_lid) :
    clr_bit(aob_conn_info.new_paired_bf, con_lid);
}

static bool aob_conn_get_is_new_paired(uint8_t con_lid)
{
    return get_bit(aob_conn_info.new_paired_bf, con_lid);
}

void aob_conn_create_mobile_link(ble_bdaddr_t *addr)
{
    LOG_D("%s", __func__);
    ble_audio_start_mobile_connecting(addr, 1);
}

void aob_conn_disconnect_mobile_link(ble_bdaddr_t *addr)
{
    LOG_D("%s", __func__);
    ble_audio_mobile_req_disconnect(addr);
}

uint8_t aob_conn_get_connected_mobile_lid(uint8_t con_lid[])
{
    return ble_audio_get_mobile_connected_dev_lids(con_lid);
}

BLE_AUDIO_TWS_ROLE_E aob_conn_get_cur_role(void)
{
    return (BLE_AUDIO_TWS_ROLE_E)ble_audio_request_tws_current_role();
}

ble_bdaddr_t *aob_conn_get_remote_address(uint8_t con_lid)
{
    return ble_audio_get_mobile_address_by_lid(con_lid);
}

uint8_t aob_conn_get_remote_con_lid(const ble_bdaddr_t *addr)
{
    return ble_audio_get_mobile_lid_by_pub_address((uint8_t *)addr->addr);
}

void aob_conn_check_svc_restore_and_cfg_cccd(uint8_t con_lid)
{
#if APP_GAF_ACC_ENABLE
    uint8_t mcs_load_result = get_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_MCS_POS);
    uint8_t tbs_load_result = get_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_TBS_POS);

#ifdef LEA_CAPTURE_SUPPORT
    if (tbs_load_result == 0)
    {
        tbs_load_result = app_acc_tbc_simplified_start(con_lid) == BT_STS_SUCCESS;
    }
#endif

    if (mcs_load_result == 0)
    {
        mcs_load_result = app_acc_mcc_simplified_start(con_lid) == BT_STS_SUCCESS;
    }

    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_MCS_POS * mcs_load_result);
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_TBS_POS * tbs_load_result);

    LOG_I("[%d] after check restore gatt service cache, state bf 0x%x", con_lid,
          aob_conn_info.gatt_c_restore_state[con_lid]);
#endif
}

void aob_conn_restore_gatt_cccd_cache_data(uint8_t con_lid)
{
#if APP_GAF_ACC_ENABLE
    ble_bdaddr_t remote_addr = {{0}};
    uint8_t pacs_load_result = 0;
    uint8_t vcs_load_result = 0;
    uint8_t ascs_load_result = 0;
    uint8_t bass_load_result = 0;
    /// check device public addr
    uint8_t ret = app_ble_get_peer_solved_addr(con_lid, &remote_addr);
    if (!ret)
    {
        LOG_D("[%d] has no solved addr yet, do not do service restore", con_lid);
        return;
    }
    /// restore all service data in gatt cahce
    vcs_load_result  = aob_gattc_cache_load(con_lid, remote_addr.addr, GATT_SVC_VOLUME_CONTROL);
    pacs_load_result = aob_gattc_cache_load(con_lid, remote_addr.addr, GATT_SVC_PUBLISHED_AUDIO_CAPA);
    ascs_load_result = aob_gattc_cache_load(con_lid, remote_addr.addr, GATT_SVC_AUDIO_STREAM_CTRL);
    bass_load_result = aob_gattc_cache_load(con_lid, remote_addr.addr, GATT_SVC_BCAST_AUDIO_SCAN);

    /// record cache restore state
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_VCS_POS * vcs_load_result);
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_PACS_POS * pacs_load_result);
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_ASCS_POS * ascs_load_result);
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_BASS_POS * bass_load_result);
#ifdef BLE_BATT_ENABLE
    uint8_t batt_load_result = 0;
    batt_load_result = aob_gattc_cache_load(con_lid, remote_addr.addr, GATT_SVC_BATTERY_SERVICE);
    set_bit(aob_conn_info.gatt_c_restore_state[con_lid], GATT_C_BATT_POS * batt_load_result);
#endif

    LOG_I("[%d] after restore gatt cccd cache, state bf 0x%x", con_lid, aob_conn_info.gatt_c_restore_state[con_lid]);
    /// custom callback
    const BLE_AUD_CORE_EVT_CB_T *p_con_cb = aob_conn_get_core_evt_cb();
    if (p_con_cb && p_con_cb->ble_con_pacs_cccd_gatt_load_cb != NULL)
    {
        //notify customer the result of GATT_SVC_PUBLISHED_AUDIO_CAPA load
        p_con_cb->ble_con_pacs_cccd_gatt_load_cb(con_lid, pacs_load_result);
    }
#endif
}

void aob_conn_clr_gatt_cache_restore_state(uint8_t con_lid, gatt_c_restore_svc_pos_e svc_pos)
{
#if APP_GAF_ACC_ENABLE
    clr_bit(aob_conn_info.gatt_c_restore_state[con_lid], svc_pos);
    LOG_I("[%d] now clr state bf 0x%x", con_lid, aob_conn_info.gatt_c_restore_state[con_lid]);
#endif
}

void aob_conn_clr_all_gatt_cache_restore_state(uint8_t con_lid)
{
#if APP_GAF_ACC_ENABLE
    aob_conn_info.gatt_c_restore_state[con_lid] = 0;
#endif
}

void aob_conn_get_tx_power(uint8_t conidx, ble_tx_object_e object, ble_phy_pwr_value_e phy)
{
    bes_ble_gap_get_tx_pwr_value(conidx, (bes_ble_tx_object_e)object, (bes_ble_phy_pwr_value_e)phy);
}

void aob_conn_tx_power_report_enable(uint8_t conidx, bool local_enable, bool remote_enable)
{
    bes_ble_gap_tx_power_report_enable(conidx, local_enable, remote_enable);
}

void aob_conn_set_path_loss_param(uint8_t conidx, uint8_t enable, uint8_t high_threshold,
                                  uint8_t high_hysteresis, uint8_t low_threshold,
                                  uint8_t low_hysteresis, uint8_t min_time)
{
#ifdef CFG_LE_PWR_CTRL
    //appm_set_path_loss_rep_param_cmd(conidx, enable, high_threshold, high_hysteresis, low_threshold, low_hysteresis, min_time);
#endif
}

void aob_conn_set_default_subrate(uint16_t subrate_min, uint16_t subrate_max, uint16_t latency_max,
                                  uint16_t continuation_num, uint16_t timeout)
{
    bes_ble_gap_subrate_request(INVALID_BLE_CONIDX, subrate_min, subrate_max, latency_max, continuation_num, timeout);
}

void aob_conn_subrate_request(uint8_t conidx, uint16_t subrate_min, uint16_t subrate_max, uint16_t latency_max,
                              uint16_t continuation_num, uint16_t timeout)
{
    bes_ble_gap_subrate_request(conidx, subrate_min, subrate_max, latency_max, continuation_num, timeout);
}

static void aob_conn_handle_encrypted_event(uint8_t con_lid, uint8_t *addr)
{
    aob_conn_set_encrypt_state(con_lid, true);
    // Only restore csis after ltk is used in link encrypt, ensure that ltk is valid to avoid re pair
    aob_gattc_cache_load(con_lid, addr, GATT_SVC_COORD_SET_IDENTIFICATION);
    // Send abs volume and notify out
    aob_vol_set_and_notify_abs_volume(con_lid, aob_vol_get_real_time_volume(con_lid));
#ifdef SASS_ENABLED
    AUDIO_USAGE_TYPE_E curr_focus_type = app_audio_get_curr_audio_focus_type();
    // Send available context notify to all zero
    if (curr_focus_type == USAGE_CALL || curr_focus_type == USAGE_RINGTONE)
    {
        app_bap_capa_srv_set_ava_context_bf(con_lid, 0, 0);
    }
    else
    {
        app_bap_capa_srv_set_ava_context_bf(con_lid, AOB_COMMON_CAPA_ALL_CONTEXT_BF, AOB_COMMON_CAPA_ALL_CONTEXT_BF);
    }
#endif
    // Report device conncted to lea adv mgr
    lea_adv_api_on_bonded_dev_connected((bt_bdaddr_t *)addr);
}

static void aob_conn_handle_lea_connected_event(uint8_t con_lid)
{
    aob_conn_set_connected_state(con_lid, true);

    aob_conn_check_svc_restore_and_cfg_cccd(con_lid);

    if (aob_conn_get_is_new_paired(con_lid) &&
            app_ble_get_peer_lmp_version(con_lid) == LMP_VERSION_5_3 &&
            app_ble_get_peer_company_id(con_lid) == LMP_COMPANY_ID_SAMSUNG)
    {
        LOG_I("SS BT 5.3 New Paired LEA is connected %d", con_lid);
        // 30MS, 30MS, 0, 5100 MS to differ with normal interval
        gap_update_params_t params = {0x18, 0x18, 0x00, 0x1FE};
        gap_update_le_conn_parameters(gap_zero_based_ble_conidx_as_hdl(con_lid), &params);
    }
}

static void aob_conn_handle_lea_disconnected_event(uint8_t con_lid)
{
    aob_conn_set_encrypt_state(con_lid, false);
    aob_conn_set_connected_state(con_lid, false);
    aob_conn_set_conn_new_pair(con_lid, false);
}

static void aob_conn_handle_new_paired_event(uint8_t con_lid)
{
    aob_conn_set_conn_new_pair(con_lid, true);
    // Set default volume after bonded
    aob_vol_set_abs(con_lid, aob_vol_get_default_le_volume());
}

static void aob_conn_handle_lmp_version_event(uint8_t con_lid, le_remote_version_t *version)
{
    bool is_mobile_role = ble_audio_is_ux_mobile();

    if (version->company_id == LMP_COMPANY_ID_BESTECH &&
            version->lmp_version >= LMP_VERSION_6_0)
    {
        LOG_I("d(%d) Best LEA Device is connected", con_lid);

        if (is_mobile_role == true)
        {
            app_gaf_mobile_restore_vendor_bond_data(con_lid);
        }
    }
    else if (is_mobile_role == true)
    {
        /// TODO: May call this at le connected not here not this api
        /// Just discover all service attr handle before real discover
        //app_gaf_pre_discover_service(con_lid);
    }
}

static void aob_conn_handle_connected_event(uint8_t con_lid)
{
    const BLE_AUD_CORE_EVT_CB_T *p_cb = aob_conn_get_core_evt_cb();

    if (ble_audio_is_ux_mobile() == false)
    {
        // Exit pairing mode to avoid discoverable
        lea_adv_api_enter_pairing(false);
        // Mark all bond state invalid
        aob_conn_clr_all_gatt_cache_restore_state(con_lid);
        aob_conn_restore_gatt_cccd_cache_data(con_lid);

        if (p_cb && p_cb->ble_audio_raw_connected_cb)
        {
            p_cb->ble_audio_raw_connected_cb(con_lid);
        }
    }
}

static void aob_conn_handle_bond_data_event(uint8_t con_lid)
{
    if (ble_audio_is_ux_mobile() == false)
    {
        // Mark all bond state invalid
        aob_conn_clr_all_gatt_cache_restore_state(con_lid);
        // clear bond data
        app_bap_uc_srv_restore_bond_data_req(con_lid, 0, 0);
        app_arc_vcs_restore_bond_data_req(con_lid, 0);
        app_bap_capa_srv_restore_bond_data_req(con_lid, 0, 0);
    }
}

static void aob_conn_handle_svc_changed_event(uint8_t con_lid)
{
    if (ble_audio_is_ux_mobile() == false &&
            aob_conn_get_encrypt_state(con_lid))
    {
        // Start service info restore after all things done
        aob_conn_check_svc_restore_and_cfg_cccd(con_lid);
    }
}

void ble_audio_event_callback(ble_event_t *event)
{
    ble_event_handled_t *ble_event = &event->p;
    uint8_t con_lid = ble_event->connect_handled.conidx;
    uint32_t evt_type = event->evt_type;
    bthost_cfg_t *bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg->le_audio_enabled == false)
    {
        // Hide all lea services
        if (evt_type == BLE_LINK_CONNECTED_EVENT)
        {
            app_gaf_control_service(con_lid, false);
        }

        LOG_I("%s ignore evt = %d", __func__, evt_type);
        // Skip all event handle in aob conn
        evt_type = BLE_EVENT_NUM_MAX;
    }

    switch (evt_type)
    {
        case BLE_LINK_CONNECTED_EVENT:
            aob_conn_handle_connected_event(con_lid);
            break;
        case BLE_CONNECT_BOND_EVENT:
            aob_conn_handle_bond_data_event(con_lid);
        // FALL THROUGH
        case BLE_CONNECT_ENCRYPT_EVENT:
            aob_conn_handle_encrypted_event(con_lid, ble_event->connect_encrypt_handled.addr);
            break;
        case BLE_SMP_PAIRING_CMP_EVENT:
            aob_conn_handle_new_paired_event(con_lid);
            break;
        case BLE_CONNECT_BOND_FAIL_EVENT:
            break;
        case BLE_CONNECTING_STOPPED_EVENT:
            break;
        case BLE_CONNECTING_FAILED_EVENT:
            break;
        case BLE_DISCONNECT_EVENT:
            aob_conn_handle_lea_disconnected_event(con_lid);
            break;
        case BLE_CONN_PARAM_UPDATE_REQ_EVENT:
            break;
        case BLE_CONN_PARAM_UPDATE_FAILED_EVENT:
            break;
        case BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT:
            break;
        case BLE_SET_RANDOM_BD_ADDR_EVENT:
            break;
        case BLE_ADV_STARTED_EVENT:
            break;
        case BLE_ADV_STARTING_FAILED_EVENT:
            break;
        case BLE_ADV_STOPPED_EVENT:
            break;
        case BLE_SCAN_STARTED_EVENT:
            break;
        case BLE_SCAN_DATA_REPORT_EVENT:
            break;
        case BLE_SCAN_STARTING_FAILED_EVENT:
            break;
        case BLE_SCAN_STOPPED_EVENT:
            break;
        case BLE_CREDIT_BASED_CONN_REQ_EVENT:
            break;
        case BLE_RPA_ADDR_PARSED_EVENT:
            break;
        case BLE_GET_TX_PWR_LEVEL:
            break;
        case BLE_TX_PWR_REPORT_EVENT:
            break;
        case BLE_PATH_LOSS_REPORT_EVENT:
            break;
        case BLE_SUBRATE_CHANGE_EVENT:
            break;
        case BLE_MTU_EXECHANGE_EVENT:
            break;
        case BLE_GATT_SVC_CHANGED_EVENT:
            aob_conn_handle_svc_changed_event(con_lid);
            break;
        case BLE_CONN_REMOTE_VERSION_EVENT:
            aob_conn_handle_lmp_version_event(con_lid, &ble_event->remote_version.version);
            break;
        default:
            break;
    }

    ble_audio_core_evt_handle(event);
}

static const conn_event_handler_t conn_event_cb =
{
    .conn_report_lea_connected_cb = aob_core_le_audio_connected_cb,
};

void aob_conn_api_init(void)
{
    aob_mgr_conn_evt_handler_register(&conn_event_cb);
    app_ble_core_evt_cb_register(ble_audio_event_callback);
#ifdef IS_BLE_AUDIO_DEBUG_INFO_COLLECTOR_ENABLED
    aob_enable_le_channel_map_report(true);
#endif
    lea_adv_api_init();
}

void aob_conn_dump_state_info(void)
{
    uint8_t mob_lid[AOB_COMMON_MOBILE_CONNECTION_MAX] = {0};

    memset(mob_lid, INVALID_BLE_CONIDX, sizeof(mob_lid));

    uint8_t dev_count = aob_conn_get_connected_mobile_lid(mob_lid);

    LOG_I("%s", __func__);
    LOG_I("role %d mob1_lid %d mob2_lid %d", aob_conn_get_cur_role(), mob_lid[0], mob_lid[1]);

#ifdef AOB_MOBILE_ENABLED
    AOB_MOBILE_PHONE_INFO_T mobile_info = {0};
    uint8_t ADDR_EMPTY[GAP_BD_ADDR_LEN] = {0};

    uint8_t pa_lid = ble_audio_earphone_info_get_bis_pa_lid();
    const app_gaf_bap_adv_id_t *pa_addr = aob_bis_sink_get_pa_addr_info(pa_lid);

    if (pa_addr != NULL && memcmp(pa_addr->addr, ADDR_EMPTY, sizeof(ADDR_EMPTY)))
    {
        LOG_I("PA sync[%d] address: %02x:%02x:%02x:%02x:%02x:%02x", pa_lid,
              pa_addr->addr[0], pa_addr->addr[1], pa_addr->addr[2],
              pa_addr->addr[3], pa_addr->addr[4], pa_addr->addr[5]);
    }
    else
    {
        LOG_I("PA sync[255] address: 00:00:00:00:00:00");
    }

    gaf_bis_stream_dump_dma_trigger_status();
    //dump mobile ble cis connection state
    for (uint8_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        if (ble_audio_mobile_info_get(index, &mobile_info))
        {
            LOG_I("cis_peer_addr[%d]: %02x:%02x:%02x:%02x:%02x:%02x", index,
                  mobile_info.peer_ble_addr.addr[0], mobile_info.peer_ble_addr.addr[1], mobile_info.peer_ble_addr.addr[2],
                  mobile_info.peer_ble_addr.addr[3], mobile_info.peer_ble_addr.addr[4], mobile_info.peer_ble_addr.addr[5]);
        }
    }
#endif

    for (uint8_t index = 0; index < dev_count; index++)
    {
        ble_bdaddr_t *p_addr = aob_conn_get_remote_address(mob_lid[index]);
        if (NULL != p_addr)
        {
            LOG_I("Mob[%d] address: %02x:%02x:%02x:%02x:%02x:%02x", index,
                  p_addr->addr[0], p_addr->addr[1], p_addr->addr[2],
                  p_addr->addr[3], p_addr->addr[4], p_addr->addr[5]);
        }
        uint8_t ase_lid = 0;
        uint8_t nb_ase = 0;
        uint8_t ase_lid_list[APP_BAP_DFT_ASCS_NB_ASE_CHAR] = {0};
        nb_ase = aob_media_get_curr_streaming_ase_lid_list(mob_lid[index], ase_lid_list);
        if (nb_ase == 0)
        {
            LOG_I("Mob[%d]: direction 0 ase state idle", index);
            LOG_I("Mob[%d]: direction 1 ase state idle", index);
        }
        else
        {
            gaf_stream_dump_dma_trigger_status();
        }
        for (int idx = 0; idx < nb_ase; idx++)
        {
            ase_lid = ase_lid_list[idx];
            LOG_I("Mob[%d]: dir %d context %d ase state %d media state %d mic %d sample_rate %d codec_type %d",
                  index, aob_media_get_ase_direction(ase_lid),
                  aob_media_get_cur_context_type(ase_lid), aob_media_get_cur_ase_state(ase_lid), aob_media_get_state(index),
                  aob_media_get_mic_state(index), aob_media_get_sample_rate(ase_lid), aob_media_get_codec_type(ase_lid));
        }
    }
}

#ifdef IS_BLE_AUDIO_DEBUG_INFO_COLLECTOR_ENABLED
void aob_enable_le_channel_map_report(bool isEnabled)
{
    btif_me_enable_ble_audio_dbg_trc_report(isEnabled);
}
#endif

uint16_t aob_ble_get_conhdl(uint8_t conidx)
{
    return bes_ble_gap_get_conhdl_from_conidx(conidx);
}

void aob_conn_set_encrypt_state(uint8_t con_lid, bool is_encrypt)
{
    is_encrypt ? \
    set_bit(aob_conn_info.encrypted_bf, con_lid) :
    clr_bit(aob_conn_info.encrypted_bf, con_lid);
}

bool aob_conn_get_encrypt_state(uint8_t con_lid)
{
    return get_bit(aob_conn_info.encrypted_bf, con_lid);
}

static void aob_core_evt_external_handler(const AOB_EVENT_PACKET *evt_pkt)
{
    for (int i = 0; i < AOB_MAX_CORE_EVT_CB; i++)
    {
        if (aob_conn_info.handlers[i] != NULL)
        {
            aob_conn_info.handlers[i](evt_pkt);
        }
    }
}

static void aob_core_sirk_refreshed_callback()
{
    if (aob_conn_info.ui_evt_cb.ble_tws_sirk_refreshed != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_tws_sirk_refreshed();
    }

    AOB_EVENT_HEADER_T evt;
    evt.type = AOB_EVENT_SIRK_REFRESHED;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_audio_adv_state_changed_callback(AOB_ADV_STATE_T state, AOB_ADV_TYPE_T type, uint8_t err_code)
{
    if (aob_conn_info.ui_evt_cb.ble_audio_adv_state_changed != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_audio_adv_state_changed(state, type, err_code);
    }

    AOB_EVENT_ADV_STATE_T evt;
    evt.header.type = AOB_EVENT_ADV_STATE;
    evt.adv_state = state;
    evt.adv_type = type;
    evt.err_code = err_code;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_tws_acl_state_changed_callback(uint32_t evt_type, ble_event_handled_t *p)
{
    if (aob_conn_info.ui_evt_cb.ble_tws_acl_state_changed != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_tws_acl_state_changed(evt_type, p);
    }

    ASSERT(p != NULL, "%s null pointer %p", __func__, p);

    AOB_EVENT_TWS_STATE_T evt;
    evt.header.type = AOB_EVENT_TW_CONNECTION_STATE;
    evt.evt_type = evt_type;
    evt.conidx = p->connect_handled.conidx;
    evt.peer_bdaddr.addr_type = p->connect_handled.peer_bdaddr.addr_type;
    memcpy(evt.peer_bdaddr.addr, p->connect_handled.peer_bdaddr.addr, BTIF_BD_ADDR_SIZE);

    switch (evt_type)
    {
        case BLE_TWS_CONNECTING:
        case BLE_TWS_CANCEL_CONNECTION:
        case BLE_TWS_CONNECTION_TIMEOUT:
            break;
        case BLE_TWS_CONNECTION_CANCELED:
            break;
        case BLE_TWS_CONNECTION_FAILED:
            evt.state.acl_state = AOB_ACL_FAILED;
            evt.state.err_code = p->connecting_failed_handled.err_code;
            break;
        case BLE_TWS_CONNECTED:
            evt.state.acl_state = AOB_ACL_CONNECTED;
            break;
        case BLE_TWS_DISCONNECTING:
            evt.state.acl_state = AOB_ACL_DISCONNECTING;
            break;
        case BLE_TWS_DISCONNECTED:
            evt.state.acl_state = AOB_ACL_DISCONNECTED;
            evt.state.err_code = p->connecting_failed_handled.err_code;
            break;
        default:
            LOG_E("ERROR, UNDEFINE TWS EVENT, PLEASE CHECK!!!");
            goto exit;
            break;
    }

    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
exit:
    return;
}

static void aob_core_mobile_acl_state_changed_callback(uint32_t evt_type, ble_bdaddr_t *peer_addr, uint8_t con_idx, uint8_t err_code)
{
    if (aob_conn_info.ui_evt_cb.ble_mob_acl_state_changed != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_mob_acl_state_changed(evt_type, peer_addr, con_idx, err_code);
    }

    AOB_EVENT_MOB_STATE_T evt;
    evt.header.type = AOB_EVENT_MOB_CONNECTION_STATE;
    evt.evt_type = evt_type;
    evt.conidx = con_idx;
    if ((evt_type != BLE_MOB_BOND_SUCCESS)  && (evt_type != BLE_MOB_BOND_FAIL))
    {
        memcpy((uint8_t *)&evt.peer_bdaddr, (uint8_t *)peer_addr, sizeof(ble_bdaddr_t));
    }

    switch (evt_type)
    {
        case BLE_MOB_CONNECTING:
        case BLE_MOB_CANCEL_CONNECTION:
            break;
        case BLE_MOB_CONNECTION_CANCELED:
            break;
        case BLE_MOB_CONNECTION_FAILED:
            break;
        case BLE_MOB_CONNECTION_TIMEOUT:
            break;
        case BLE_MOB_BOND_SUCCESS:
            evt.state.acl_state = AOB_ACL_BOND_SUCCESS;
            break;
        case BLE_MOB_BOND_FAIL:
            evt.state.acl_state = AOB_ACL_BOND_FAILURE;
            evt.state.err_code = err_code;
            break;
        case BLE_MOB_ENCRYPT:
            evt.state.acl_state = AOB_ACL_ENCRYPT;
            evt.state.err_code = err_code;
            break;
        case BLE_MOB_CONNECTED:
            evt.state.acl_state = AOB_ACL_CONNECTED;
            break;
        case BLE_MOB_DISCONNECTING:
            break;
        case BLE_MOB_DISCONNECTED:
            evt.state.acl_state = AOB_ACL_DISCONNECTED;
            evt.state.err_code = err_code;
            break;
        default:
            LOG_E("ERROR, UNDEFINE MOB EVENT, PLEASE CHECK!!!");
            goto exit;
            break;
    }

    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
exit:
    return;
}

static void aob_core_vol_changed_callback(uint8_t con_lid, uint8_t volume,
                                          uint8_t mute, uint8_t change_counter, bool is_local)
{
    if (aob_conn_info.ui_evt_cb.ble_vol_changed != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_vol_changed(con_lid, volume, mute, change_counter, is_local);
    }

    AOB_EVENT_VOL_CHANGED_T evt;
    evt.header.type = AOB_EVENT_VOL_CHANGED;
    evt.con_lid = con_lid;
    evt.volume = volume;
    evt.mute = mute;
    evt.is_local = is_local;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_vcs_cccd_changed_cb(uint8_t con_lid, uint8_t char_type, bool ntf_enable)
{
    if (aob_conn_info.ui_evt_cb.ble_vcp_vcs_cccd_changed_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_vcp_vcs_cccd_changed_cb(con_lid, char_type, ntf_enable);
    }

    AOB_EVENT_VCP_VCS_CCCD_WRITTEN_T evt;
    evt.header.type = AOB_EVENT_VCP_VCS_CCCD_WRITTEN_IND;
    evt.con_lid = con_lid;
    evt.char_type = char_type;
    evt.ntf_enable = ntf_enable;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_vocs_offset_changed_callback(int16_t offset, uint8_t output_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_vocs_offset_changed_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_vocs_offset_changed_cb(offset, output_lid);
    }

    AOB_EVENT_VOCS_OFFSET_CHANGED_T evt;
    evt.header.type = AOB_EVENT_VOCS_OFFSET_CHANGED;
    evt.offset = offset;
    evt.output_lid = output_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_vocs_bond_data_changed_callback(uint8_t output_lid, uint8_t cli_cfg_bf)
{
    if (aob_conn_info.ui_evt_cb.ble_vocs_bond_data_changed_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_vocs_bond_data_changed_cb(output_lid, cli_cfg_bf);
    }

    AOB_EVENT_VOCS_BOND_DATA_CHANGED_T evt;
    evt.header.type = AOB_EVENT_VOCS_BOND_DATA_CHANGED;
    evt.output_lid = output_lid;
    evt.cli_cfg_bf = cli_cfg_bf;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_track_change_cb(uint8_t con_lid, uint8_t media_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_media_track_change_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_media_track_change_cb(con_lid, media_lid);
    }

    AOB_EVENT_MEDIA_TRACK_CHANGED_T evt;
    evt.header.type = AOB_EVENT_MEDIA_TRACK_CHANGED;
    evt.con_lid = con_lid;
    evt.media_lid = media_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_stream_status_change_cb(uint8_t con_lid, uint8_t ase_lid,
                                                   AOB_MGR_STREAM_STATE_E prev_state, AOB_MGR_STREAM_STATE_E curr_state)
{
    if (aob_conn_info.ui_evt_cb.ble_media_stream_status_change_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_media_stream_status_change_cb(con_lid, ase_lid, prev_state, curr_state);
    }

    AOB_EVENT_STREAM_STATUS_CHANGED_T evt;
    evt.header.type = AOB_EVENT_STREAM_STATUS_CHANGED;
    evt.con_lid = con_lid;
    evt.ase_lid = ase_lid;
    evt.prev_state = prev_state;
    evt.curr_state = curr_state;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_svc_changed_cb(uint8_t con_lid)
{
    AOB_EVENT_STREAM_STATUS_CHANGED_T evt;
    evt.header.type = AOB_EVENT_MCP_MCC_SVC_CHANGED_IND;
    evt.con_lid = con_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_mcp_mcc_char_value_ind_cb(uint8_t con_lid, uint8_t media_lid,
                                               uint8_t char_type, uint16_t val_len, const uint8_t *val)
{
    if (aob_conn_info.ui_evt_cb.ble_mcp_mcc_char_value_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_mcp_mcc_char_value_cb(con_lid, media_lid, char_type, val_len, val);
    }

    AOB_EVENT_MCP_MCC_CHAR_VALUE_IND_T evt;
    evt.header.type = AOB_EVENT_MCP_MCC_CHAR_VALUE;
    evt.con_lid = con_lid;
    evt.media_lid = media_lid;
    evt.char_type = char_type;
    evt.val_len = val_len;
    evt.val = val;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_mcp_set_cccd_cmp_cb(uint8_t con_lid, uint8_t media_lid, uint8_t char_type, uint8_t err_code)
{
    if (aob_conn_info.ui_evt_cb.ble_mcp_set_cccd_cmp_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_mcp_set_cccd_cmp_cb(con_lid, media_lid, char_type, err_code);
    }

    AOB_EVENT_MCP_SET_CFG_CMP_IND_T evt;
    evt.header.type = AOB_EVENT_MCP_MCC_SET_CFG_CMP_IND;
    evt.con_lid = con_lid;
    evt.media_lid = media_lid;
    evt.char_type = char_type;
    evt.err_code = err_code;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_mic_state_cb(uint8_t mute)
{
    if (aob_conn_info.ui_evt_cb.ble_media_mic_state_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_media_mic_state_cb(mute);
    }

    AOB_EVENT_MIC_STATE_T evt;
    evt.header.type = AOB_EVENT_MIC_STATE;
    evt.mute = mute;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_iso_link_quality_cb(void *event)
{
    if (aob_conn_info.ui_evt_cb.ble_media_iso_link_quality_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_media_iso_link_quality_cb(event);
    }

    AOB_EVENT_ISO_LINK_QUALITY_IND_T evt;
    evt.header.type = AOB_EVENT_ISO_LINK_QUALITY_IND;
    memcpy(&evt.param, event, sizeof(evt.param));
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_tmap_role_read_cmp_cb(uint8_t con_lid, uint16_t status, uint16_t role_bf)
{
    if (aob_conn_info.ui_evt_cb.ble_tmap_role_read_cmp_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_tmap_role_read_cmp_cb(con_lid, status, role_bf);
    }

    AOB_EVENT_TMAP_READ_ROLE_CMP_IND_T evt;
    evt.header.type = AOB_EVENT_TMAP_READ_ROLE_CMP_IND;
    evt.con_lid = con_lid;
    evt.err_code = status;
    evt.role_bf = role_bf;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_media_pacs_cccd_written_cb(uint8_t con_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_media_pacs_cccd_written_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_media_pacs_cccd_written_cb(con_lid);
    }

    AOB_EVENT_PACS_CCCD_WRITTEN_IND_T evt;
    evt.header.type = AOB_EVENT_PACS_CCCD_WRITTEN_IND;
    evt.con_lid = con_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_ase_enable_req_cb(uint8_t con_lid, uint8_t ase_lid, void *context)
{
    if (aob_conn_info.ui_evt_cb.ble_ase_enable_req_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_ase_enable_req_cb(con_lid, ase_lid, context);
    }

    AOB_EVENT_ASE_ENABLE_REQ_IND_T evt;
    evt.header.type = AOB_EVENT_ASE_ENABLE_REQ_IND;
    evt.con_lid = con_lid;
    evt.ase_lid = ase_lid;
    evt.param = context;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_ase_update_metadata_req_cb(uint8_t con_lid, uint8_t ase_lid, void *context, uint8_t ase_state)
{
    if (aob_conn_info.ui_evt_cb.ble_ase_update_metadata_req_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_ase_update_metadata_req_cb(con_lid, ase_lid, context, ase_state);
    }

    AOB_EVENT_ASE_METADATA_UPDATE_IND_T evt;
    evt.header.type = AOB_EVENT_ASE_METADATA_UPDATE_IND;
    evt.con_lid = con_lid;
    evt.ase_lid = ase_lid;
    evt.param = context;
    evt.state = ase_state;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_state_change_cb(uint8_t con_lid, const AOB_SINGLE_CALL_INFO_T *param)
{
    if (aob_conn_info.ui_evt_cb.ble_call_state_change_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_state_change_cb(con_lid, param);
    }

    AOB_EVENT_CALL_STATE_CHANGE_T evt;
    evt.header.type = AOB_EVENT_CALL_STATE_CHANGE;
    evt.con_lid = con_lid;
    evt.param = param;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_srv_signal_strength_value_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t value)
{
    if (aob_conn_info.ui_evt_cb.ble_call_srv_signal_strength_value_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_srv_signal_strength_value_ind_cb(con_lid, bearer_lid, call_id, value);
    }

    AOB_EVENT_CALL_SRV_SIG_STRENGTH_VALUE_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_SRV_SIG_STRENGTH_VALUE_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.value = value;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_status_flags_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, bool inband_ring, bool silent_mode)
{
    if (aob_conn_info.ui_evt_cb.ble_call_status_flags_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_status_flags_ind_cb(con_lid, bearer_lid, call_id, inband_ring, silent_mode);
    }

    AOB_EVENT_CALL_STATUS_FLAGS_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_STATUS_FLAGS_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.inband_ring = inband_ring;
    evt.silent_mode = silent_mode;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_ccp_opt_supported_opcode_ind_cb(uint8_t con_lid, uint8_t bearer_lid, bool local_hold_op_supported, bool join_op_supported)
{
    if (aob_conn_info.ui_evt_cb.ble_call_ccp_opt_supported_opcode_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_ccp_opt_supported_opcode_ind_cb(con_lid, bearer_lid, local_hold_op_supported, join_op_supported);
    }

    AOB_EVENT_CALL_CCP_OPT_SUPPORTED_OPCODE_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_CCP_OPT_SUPPORTED_OPCODE_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.local_hold_op_supported = local_hold_op_supported;
    evt.join_op_supported = join_op_supported;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_terminate_reason_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t reason)
{
    if (aob_conn_info.ui_evt_cb.ble_call_terminate_reason_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_terminate_reason_ind_cb(con_lid, bearer_lid, call_id, reason);
    }

    AOB_EVENT_CALL_TERMINATE_REASON_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_TERMINATE_REASON_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.call_id = call_id;
    evt.reason = reason;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_incoming_number_inf_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t url_len, uint8_t *url)
{
    if (aob_conn_info.ui_evt_cb.ble_call_incoming_number_inf_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_incoming_number_inf_ind_cb(con_lid, bearer_lid, call_id, url_len, url);
    }

    AOB_EVENT_CALL_INCOMING_NUM_INF_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_INCOMING_NUM_INF_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.call_id = call_id;
    evt.url_len = url_len;
    evt.url = url;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_svc_changed_ind_cb(uint8_t con_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_call_svc_changed_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_svc_changed_ind_cb(con_lid);
    }

    AOB_EVENT_CALL_SVC_CHANGED_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_SVC_CHANGED_IND;
    evt.con_lid = con_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_call_action_result_ind_cb(uint8_t con_lid, const AOB_CALL_ACTION_RESULT_IND_T *param)
{
    if (aob_conn_info.ui_evt_cb.ble_call_action_result_ind_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_call_action_result_ind_cb(con_lid, param);
    }

    AOB_EVENT_CALL_ACTION_RESULT_IND_T evt;
    evt.header.type = AOB_EVENT_CALL_ACTION_RESULT_IND;
    evt.con_lid = con_lid;
    evt.param = param;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_tbc_set_cccd_cmp_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t char_type, uint8_t err_code)
{
    if (aob_conn_info.ui_evt_cb.ble_tbc_set_cccd_cmp_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_tbc_set_cccd_cmp_cb(con_lid, bearer_lid, char_type, err_code);
    }

    AOB_EVENT_CCP_SET_CFG_CMP_IND_T evt;
    evt.header.type = AOB_EVENT_CCP_TBC_SET_CFG_CMP_IND;
    evt.con_lid = con_lid;
    evt.bearer_lid = bearer_lid;
    evt.char_type = char_type;
    evt.err_code = err_code;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_csip_rsi_updated_cb(const uint8_t *p_rsi)
{
    if (aob_conn_info.ui_evt_cb.ble_csip_rsi_updated_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_csip_rsi_updated_cb(p_rsi);
    }

    AOB_EVENT_CSIP_RSI_VALUE_IND_T evt;
    evt.header.type = AOB_EVENT_CSIP_RSI_VALUE_IND;
    evt.p_rsi = p_rsi;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_cis_established(AOB_UC_SRV_CIS_INFO_T *ascs_cis_established)
{
    if (aob_conn_info.ui_evt_cb.ble_cis_established != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_cis_established(ascs_cis_established);
    }

    AOB_EVENT_CIS_ESTABLISHED_IND_T evt;
    evt.header.type = AOB_EVENT_CIS_ESTABLISHED_IND;
    evt.ascs_cis_established = ascs_cis_established;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_cis_disconnected(uint8_t con_lid, uint8_t cig_id, uint8_t cis_id, uint8_t reason)
{
    if (aob_conn_info.ui_evt_cb.ble_cis_disconnected != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_cis_disconnected(con_lid, cig_id, cis_id, reason);
    }

    AOB_EVENT_CIS_DISCONNECTED_IND_T evt;
    evt.header.type = AOB_EVENT_CIS_DISCONNECTED_IND;
    evt.con_lid = con_lid;
    evt.cig_id = cig_id;
    evt.cis_id = cis_id;
    evt.reason = reason;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_cis_rejected(uint16_t con_hdl, uint8_t error)
{
    if (aob_conn_info.ui_evt_cb.ble_cis_rejected != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_cis_rejected(con_hdl, error);
    }

    AOB_EVENT_CIS_REJECTED_IND_T evt;
    evt.header.type = AOB_EVENT_CIS_REJECTED_IND;
    evt.con_hdl = con_hdl;
    evt.error = error;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_cig_terminated(uint8_t cig_id, uint8_t group_lid, uint8_t stream_lid, uint8_t reason)
{
    if (aob_conn_info.ui_evt_cb.ble_cig_terminated != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_cig_terminated(cig_id, group_lid, stream_lid, reason);
    }

    AOB_EVENT_CIG_TERMINATED_IND_T evt;
    evt.header.type = AOB_EVENT_CIG_TERMINATED_IND;
    evt.cig_id = cig_id;
    evt.group_lid = group_lid;
    evt.stream_lid = stream_lid;
    evt.reason = reason;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_ase_ntf_value_cb(uint8_t opcode, uint8_t nb_ases, uint8_t ase_lid, uint8_t rsp_code, uint8_t reason)
{
    if (aob_conn_info.ui_evt_cb.ble_ase_ntf_value_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_ase_ntf_value_cb(opcode, nb_ases, ase_lid, rsp_code, reason);
    }

    AOB_EVENT_ASE_NTF_VALUE_IND_T evt;
    evt.header.type = AOB_EVENT_ASE_NTF_VALUE_IND;
    evt.opcode = opcode;
    evt.nb_ases = nb_ases;
    evt.ase_lid = ase_lid;
    evt.rsp_code = rsp_code;
    evt.reason = reason;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_ase_codec_cfg_cb(uint8_t ase_lid, const AOB_CODEC_ID_T *codec_id, uint8_t tgt_latency,
                                      AOB_BAP_CFG_T *codec_cfg_req, AOB_BAP_QOS_REQ_T *ntf_qos_req)
{
    if (aob_conn_info.ui_evt_cb.ble_ase_codec_cfg_req_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_ase_codec_cfg_req_cb(ase_lid, codec_id, tgt_latency, codec_cfg_req, ntf_qos_req);
    }

    AOB_EVENT_ASE_CODEC_CFG_T evt;
    evt.header.type = AOB_EVENT_ASE_CODEC_CFG_VALUE_IND;
    evt.ase_lid = ase_lid;
    evt.codec_id = *codec_id;
    evt.tgt_latency = tgt_latency;
    evt.codec_cfg_req = *codec_cfg_req;
    // No need additional value
    evt.codec_cfg_req.add_cfg.len = 0;
    evt.ntf_qos_req = *ntf_qos_req;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_le_audio_connected_cb(uint8_t con_lid)
{
    ble_bdaddr_t remote_addr = {{0}};

    if (aob_conn_get_connected_state(con_lid) == true ||
            app_ble_is_connection_on(con_lid) == false ||
            app_ble_get_peer_solved_addr(con_lid, &remote_addr) == false)
    {
        return;
    }

    aob_conn_handle_lea_connected_event(con_lid);

    if (aob_conn_info.ui_evt_cb.ble_audio_connected_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_audio_connected_cb(con_lid, remote_addr.addr);
    }

    AOB_EVENT_MOB_STATE_T evt;
    memset(&evt, 0, sizeof(evt));
    evt.header.type = AOB_EVENT_MOB_CONNECTION_STATE;
    evt.evt_type = BLE_MOB_AUD_ATTR_BOND;
    evt.conidx = con_lid;
    evt.state.acl_state = AOB_ACL_ATTR_BOND;
    evt.peer_bdaddr = remote_addr;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_sink_status_cb(uint8_t grp_lid, uint8_t state, uint32_t stream_pos_bf)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_sink_status_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_sink_status_cb(grp_lid, state, stream_pos_bf);
    }

    AOB_EVENT_BIS_SINK_STATUS_T evt;
    evt.header.type = AOB_EVENT_BIS_SINK_STATUS_IND;
    evt.grp_lid = grp_lid;
    evt.state = state;
    evt.stream_pos_bf = stream_pos_bf;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_sink_enabled_cb(uint8_t grp_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_sink_enabled_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_sink_enabled_cb(grp_lid);
    }

    AOB_EVENT_BIS_SINK_ENABLE_T evt;
    evt.header.type = AOB_EVENT_BIS_SINK_ENABLE_IND;
    evt.grp_lid = grp_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_sink_disabled_cb(uint8_t grp_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_sink_disabled_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_sink_disabled_cb(grp_lid);
    }

    AOB_EVENT_BIS_SINK_DISABLE_T evt;
    evt.header.type = AOB_EVENT_BIS_SINK_DISABLE_IND;
    evt.grp_lid = grp_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_sink_stream_start_cb(uint8_t grp_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_sink_stream_start_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_sink_stream_start_cb(grp_lid);
    }

    AOB_EVENT_BIS_SINK_STREAM_START_T evt;
    evt.header.type = AOB_EVENT_BIS_SINK_STREAM_START_IND;
    evt.grp_lid = grp_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_sink_stream_stopped_cb(uint8_t grp_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_sink_stream_stopped_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_sink_stream_stopped_cb(grp_lid);
    }

    AOB_EVENT_BIS_SINK_STREAM_STOP_T evt;
    evt.header.type = AOB_EVENT_BIS_SINK_STREAM_STOP_IND;
    evt.grp_lid = grp_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_deleg_solicite_start_cb(void)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_deleg_solicite_start_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_deleg_solicite_start_cb();
    }
}

static void aob_core_bis_deleg_solicite_stopped_cb(void)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_deleg_solicite_stopped_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_deleg_solicite_stopped_cb();
    }
}

static void aob_core_bis_deleg_source_add_ri_cb(uint8_t src_lid, uint8_t con_lid,
                                                uint8_t pa_sync_req, bool *p_auto_cfm)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_deleg_source_add_ri_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_deleg_source_add_ri_cb(src_lid, con_lid,
                                                               pa_sync_req, p_auto_cfm);
    }

    AOB_EVENT_BIS_DELEG_SOURCE_ADD_T evt;
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_ADD_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    evt.pa_syn_req = pa_sync_req;
    evt.p_auto_cfm = p_auto_cfm;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_deleg_source_rm_ri_cb(uint8_t src_lid, uint8_t con_lid)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_deleg_source_rm_ri_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_deleg_source_rm_ri_cb(src_lid, con_lid);
    }

    AOB_EVENT_BIS_DELEG_SOURCE_RM_T evt;
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_RM_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static void aob_core_bis_deleg_source_upd_ri_cb(uint8_t src_lid, uint8_t con_lid, uint8_t pa_sync_req)
{
    if (aob_conn_info.ui_evt_cb.ble_bis_deleg_source_upd_ri_cb != NULL)
    {
        aob_conn_info.ui_evt_cb.ble_bis_deleg_source_upd_ri_cb(src_lid, con_lid, pa_sync_req);
    }

    AOB_EVENT_BIS_DELEG_SOURCE_UPD_T evt;
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_UPD_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    evt.pa_syn_req = pa_sync_req;
    aob_core_evt_external_handler((AOB_EVENT_PACKET *)&evt);
}

static const BLE_AUD_CORE_EVT_CB_T aob_core_event_callback =
{
    .ble_tws_sirk_refreshed                     = aob_core_sirk_refreshed_callback,
    .ble_audio_adv_state_changed                = aob_core_audio_adv_state_changed_callback,
    .ble_tws_acl_state_changed                  = aob_core_tws_acl_state_changed_callback,
    .ble_mob_acl_state_changed                  = aob_core_mobile_acl_state_changed_callback,
    .ble_vol_changed                            = aob_core_vol_changed_callback,
    .ble_vcp_vcs_cccd_changed_cb                = aob_core_vcs_cccd_changed_cb,
    .ble_vocs_offset_changed_cb                 = aob_core_vocs_offset_changed_callback,
    .ble_vocs_bond_data_changed_cb              = aob_core_vocs_bond_data_changed_callback,
    .ble_media_track_change_cb                  = aob_core_media_track_change_cb,
    .ble_media_stream_status_change_cb          = aob_core_media_stream_status_change_cb,
    .ble_media_svc_changed_cb                   = aob_core_media_svc_changed_cb,
    .ble_mcp_mcc_char_value_cb                  = aob_core_mcp_mcc_char_value_ind_cb,
    .ble_media_mic_state_cb                     = aob_core_media_mic_state_cb,
    .ble_media_iso_link_quality_cb              = aob_core_media_iso_link_quality_cb,
    .ble_media_pacs_cccd_written_cb             = aob_core_media_pacs_cccd_written_cb,
    .ble_call_state_change_cb                   = aob_core_call_state_change_cb,
    .ble_call_srv_signal_strength_value_ind_cb  = aob_core_call_srv_signal_strength_value_ind_cb,
    .ble_call_status_flags_ind_cb               = aob_core_call_status_flags_ind_cb,
    .ble_call_ccp_opt_supported_opcode_ind_cb   = aob_core_call_ccp_opt_supported_opcode_ind_cb,
    .ble_call_terminate_reason_ind_cb           = aob_core_call_terminate_reason_ind_cb,
    .ble_call_incoming_number_inf_ind_cb        = aob_core_call_incoming_number_inf_ind_cb,
    .ble_call_svc_changed_ind_cb                = aob_core_call_svc_changed_ind_cb,
    .ble_call_action_result_ind_cb              = aob_core_call_action_result_ind_cb,
    .ble_csip_rsi_updated_cb                    = aob_core_csip_rsi_updated_cb,
    .ble_cis_established                        = aob_core_cis_established,
    .ble_cis_disconnected                       = aob_core_cis_disconnected,
    .ble_cis_rejected                           = aob_core_cis_rejected,
    .ble_cig_terminated                         = aob_core_cig_terminated,
    .ble_ase_ntf_value_cb                       = aob_core_ase_ntf_value_cb,
    .ble_ase_codec_cfg_req_cb                   = aob_core_ase_codec_cfg_cb,
    .ble_ase_enable_req_cb                      = aob_core_ase_enable_req_cb,
    .ble_ase_update_metadata_req_cb             = aob_core_ase_update_metadata_req_cb,
    .ble_bis_sink_status_cb                     = aob_core_bis_sink_status_cb,
    .ble_bis_sink_enabled_cb                    = aob_core_bis_sink_enabled_cb,
    .ble_bis_sink_disabled_cb                   = aob_core_bis_sink_disabled_cb,
    .ble_bis_sink_stream_start_cb               = aob_core_bis_sink_stream_start_cb,
    .ble_bis_sink_stream_stopped_cb             = aob_core_bis_sink_stream_stopped_cb,
    .ble_bis_deleg_solicite_start_cb            = aob_core_bis_deleg_solicite_start_cb,
    .ble_bis_deleg_solicite_stopped_cb          = aob_core_bis_deleg_solicite_stopped_cb,
    .ble_bis_deleg_source_add_ri_cb             = aob_core_bis_deleg_source_add_ri_cb,
    .ble_bis_deleg_source_rm_ri_cb              = aob_core_bis_deleg_source_rm_ri_cb,
    .ble_bis_deleg_source_upd_ri_cb             = aob_core_bis_deleg_source_upd_ri_cb,
    .ble_mcp_set_cccd_cmp_cb                    = aob_core_mcp_set_cccd_cmp_cb,
    .ble_tmap_role_read_cmp_cb                  = aob_core_tmap_role_read_cmp_cb,
    .ble_tbc_set_cccd_cmp_cb                    = aob_core_tbc_set_cccd_cmp_cb,
};

const BLE_AUD_CORE_EVT_CB_T *aob_conn_get_core_evt_cb(void)
{
    return &aob_core_event_callback;
}

void aob_conn_register_global_handler_ind(const BLE_AUDIO_CORE_GLOBAL_HANDLER_FUNC handler)
{
    for (int i = 0; i < AOB_MAX_CORE_EVT_CB; i++)
    {
        if (aob_conn_info.handlers[i] == handler || aob_conn_info.handlers[i] == NULL)
        {
            LOG_I("%s %p %p", __func__, aob_conn_info.handlers[i], handler);
            aob_conn_info.handlers[i] = handler;
            return;
        }
    }

    LOG_E("%s no ava slot", __func__);
}

void aob_conn_unregister_global_handler_ind(const BLE_AUDIO_CORE_GLOBAL_HANDLER_FUNC handler)
{
    for (int i = 0; i < AOB_MAX_CORE_EVT_CB; i++)
    {
        if (aob_conn_info.handlers[i] == handler)
        {
            LOG_I("%s %p", __func__, aob_conn_info.handlers[i]);
            aob_conn_info.handlers[i] = NULL;
            return;
        }
    }
}

void aob_conn_register_core_evt_callback(const BLE_AUD_CORE_EVT_CB_T *p_cbs)
{
    if (p_cbs == NULL)
    {
        return;
    }

    aob_conn_info.ui_evt_cb = *p_cbs;
}

void aob_conn_control_lea_service(uint8_t con_lid, bool visible)
{
    app_gaf_control_service(con_lid, visible);
}
