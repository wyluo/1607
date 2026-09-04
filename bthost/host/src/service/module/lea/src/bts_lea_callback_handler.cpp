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

#include "bluetooth_ble_api.h"
#include "ble_audio_core_api.h"
#include "bts_lea_callback_handler.h"
#include "bthost_logger.h"
#include "aob_conn_api.h"

#define BTS_GAF_MC_CHAR_TYPE_MEDIA_STATE (12)

typedef struct
{
    const bts_ble_audio_event_cb_t *le_aud_cbs;
    int (*lea_event_notify)(void *evt);
    void (*le_aud_evt_notify_gfps)(void *evt);
} bts_ble_audio_ctrl_t;

static bts_ble_audio_ctrl_t g_bts_ble_audio_ctrl = {0};

void bts_lea_register_audio_event_callback(const bts_ble_audio_event_cb_t* cbs)
{
    g_bts_ble_audio_ctrl.le_aud_cbs = cbs;
}

void bts_lea_register_gfps_audio_event_callback(void (*cb)(void *evt))
{
    g_bts_ble_audio_ctrl.le_aud_evt_notify_gfps = cb;
}

void bts_lea_register_ui_cb(int (*cb)(void *evt))
{
    g_bts_ble_audio_ctrl.lea_event_notify = cb;
}

const bts_ble_audio_event_cb_t *bts_lea_get_audio_event_cbs(void)
{
    return g_bts_ble_audio_ctrl.le_aud_cbs;
}

static void bts_lea_event_notify(AOB_EVENT_HEADER_T *ev)
{
    if (g_bts_ble_audio_ctrl.lea_event_notify)
    {
        g_bts_ble_audio_ctrl.lea_event_notify((void *)ev);
    }
}

static void bts_lea_audio_event_notify_gfps(AOB_EVENT_HEADER_T *ev)
{
    if (g_bts_ble_audio_ctrl.le_aud_evt_notify_gfps)
    {
        g_bts_ble_audio_ctrl.le_aud_evt_notify_gfps((void *)ev);
    }
}

static void bts_lea_evt_raw_connected_callback(uint8_t con_lid)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    if (p_cbs && p_cbs->ble_audio_raw_connected_cb)
    {
        p_cbs->ble_audio_raw_connected_cb(con_lid);
    }
}

static void bts_lea_evt_sirk_refreshed_callback()
{
    LOG_I("sirk_refreshed_callback");
    AOB_EVENT_HEADER_T evt;

    evt.type = AOB_EVENT_SIRK_REFRESHED;
    bts_lea_event_notify(&evt);
}

static void bts_lea_evt_audio_adv_state_changed_callback(AOB_ADV_STATE_T state, AOB_ADV_TYPE_T type, uint8_t err_code)
{
    AOB_EVENT_ADV_STATE_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    evt.header.type = AOB_EVENT_ADV_STATE;
    evt.adv_state = state;
    evt.adv_type = type;
    evt.err_code = err_code;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->ble_audio_adv_state_changed)
    {
        p_cbs->ble_audio_adv_state_changed(state, type, err_code);
    }
}

static void bts_lea_evt_tws_acl_state_changed_callback(uint32_t evt_type, ble_event_handled_t *p)
{
    RUNTIME_ASSERT(p != NULL, "%s null pointer %p", __func__, p);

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
            LOG_D("ERROR, UNDEFINE TWS EVENT, PLEASE CHECK!!!");
            goto exit;
            break;
    }

    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
exit:
        return;
}

static void bts_lea_evt_mobile_acl_state_changed_callback(uint32_t evt_type, ble_bdaddr_t *peer_addr, uint8_t con_idx,uint8_t err_code)
{
    AOB_EVENT_MOB_STATE_T evt;
    AOB_ACL_STATE_T state = AOB_ACL_DISCONNECTED;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    evt.header.type = AOB_EVENT_MOB_CONNECTION_STATE;
    evt.evt_type = evt_type;
    evt.conidx = con_idx;
    if ((evt_type != BLE_MOB_BOND_SUCCESS)  && (evt_type != BLE_MOB_BOND_FAIL))
    {
        memcpy((uint8_t*)&evt.peer_bdaddr,(uint8_t*)peer_addr,sizeof(ble_bdaddr_t));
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
            state = AOB_ACL_BOND_SUCCESS;
            break;
        case BLE_MOB_BOND_FAIL:
            state = AOB_ACL_BOND_FAILURE;
            break;
        case BLE_MOB_ENCRYPT:
            state = AOB_ACL_ENCRYPT;
            break;
        case BLE_MOB_CONNECTED:
            state = AOB_ACL_CONNECTED;
            break;
        case BLE_MOB_DISCONNECTING:
            break;
        case BLE_MOB_DISCONNECTED:
            state  = AOB_ACL_DISCONNECTED;
            break;
        default:
            LOG_D("ERROR, UNDEFINE MOB EVENT, PLEASE CHECK!!!");
            goto exit;
            break;
    }
    evt.state.acl_state = state;
    evt.state.err_code = err_code;
    bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->mob_acl_state_changed)
    {
        p_cbs->mob_acl_state_changed(con_idx, peer_addr, (AOB_ACL_STATE_T)evt.state.acl_state, err_code);
    }
exit:
    return;
}

static void bts_lea_evt_vol_changed_callback(uint8_t con_lid, uint8_t volume,
                                            uint8_t mute, uint8_t change_counter, bool is_local)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->vol_changed_cb)
    {
        p_cbs->vol_changed_cb(con_lid, volume, mute);
    }
}

static void bts_lea_evt_vocs_offset_changed_callback(int16_t offset, uint8_t output_lid)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->vocs_offset_changed_cb)
    {
        p_cbs->vocs_offset_changed_cb(offset, output_lid);
    }
}

static void bts_lea_evt_vocs_bond_data_changed_callback(uint8_t output_lid, uint8_t cli_cfg_bf)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->vocs_bond_data_changed_cb)
    {
        p_cbs->vocs_bond_data_changed_cb(output_lid, cli_cfg_bf);
    }
}

static void bts_lea_evt_media_track_change_cb(uint8_t con_lid, uint8_t media_lid)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->media_track_change_cb)
    {
        p_cbs->media_track_change_cb(con_lid);
    }
}

static void bts_lea_evt_media_stream_status_change_cb(uint8_t con_lid, uint8_t ase_lid,
                                                      AOB_MGR_STREAM_STATE_E prev_state, AOB_MGR_STREAM_STATE_E curr_state)
{
    AOB_EVENT_STREAM_STATUS_CHANGED_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    evt.header.type = AOB_EVENT_STREAM_STATUS_CHANGED;

    evt.con_lid = con_lid;
    evt.ase_lid = ase_lid;
    evt.curr_state = curr_state;
    evt.prev_state = prev_state;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->media_stream_status_change_cb)
    {
        p_cbs->media_stream_status_change_cb(con_lid, ase_lid, curr_state);
    }
}

static void bts_lea_evt_mcp_mcc_vhar_value_cb(uint8_t con_lid, uint8_t media_lid,
                                              uint8_t char_type, uint16_t val_len, const uint8_t *val)
{
    if (char_type != BTS_GAF_MC_CHAR_TYPE_MEDIA_STATE)
    {
        return;
    }

    AOB_EVENT_MCP_MCC_CHAR_VALUE_IND_T evt;

    evt.header.type = AOB_EVENT_MCP_MCC_CHAR_VALUE;
    evt.con_lid = con_lid;
    evt.char_type = char_type;
    evt.media_lid = media_lid;
    evt.val = val;
    evt.val_len = val_len;

    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);

    if (char_type != BTS_GAF_MC_CHAR_TYPE_MEDIA_STATE)
    {
        return;
    }

    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    AOB_MGR_PLAYBACK_STATE_E state = (AOB_MGR_PLAYBACK_STATE_E)(val_len ? *val : 0);

    if (p_cbs && p_cbs->media_playback_status_change_cb)
    {
        p_cbs->media_playback_status_change_cb(con_lid, state);
    }
}

static void bts_lea_evt_media_mic_state_cb(uint8_t mute)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->media_mic_state_cb)
    {
        p_cbs->media_mic_state_cb(mute);
    }
}

static void bts_lea_evt_media_iso_link_quality_cb(void *event)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->media_iso_link_quality_cb)
    {
        p_cbs->media_iso_link_quality_cb((AOB_ISO_LINK_QUALITY_INFO_T *)event);
    }
}

static void bts_lea_evt_media_pacs_cccd_written_cb(uint8_t con_lid)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->media_pacs_cccd_written_cb)
    {
        p_cbs->media_pacs_cccd_written_cb(con_lid);
    }
}

static void bts_lea_evt_ase_update_metadata_req_cb(uint8_t con_lid, uint8_t ase_lid, void *context, uint8_t ase_state)
{
    AOB_EVENT_ASE_METADATA_UPDATE_IND_T evt;
    evt.header.type = AOB_EVENT_ASE_METADATA_UPDATE_IND;

    evt.con_lid = con_lid;
    evt.ase_lid = ase_lid;
    evt.param = context;
    evt.state = ase_state;

    bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);
}

static void bts_lea_evt_call_state_change_cb(uint8_t con_lid, const AOB_SINGLE_CALL_INFO_T *param)
{
    AOB_EVENT_CALL_STATE_CHANGE_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    evt.header.type = AOB_EVENT_CALL_STATE_CHANGE;

    evt.con_lid = con_lid;
    evt.param = param;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->call_state_change_cb)
    {
        p_cbs->call_state_change_cb(con_lid, (void *)param);
    }
}

static void bts_lea_evt_call_srv_signal_strength_value_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t value)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_srv_signal_strength_value_ind_cb)
    {
        p_cbs->call_srv_signal_strength_value_ind_cb(con_lid, value);
    }
}

static void bts_lea_evt_call_status_flags_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, bool inband_ring, bool silent_mode)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_status_flags_ind_cb)
    {
        p_cbs->call_status_flags_ind_cb(con_lid, inband_ring, silent_mode);
    }
}

static void bts_lea_evt_call_ccp_opt_supported_opcode_ind_cb(uint8_t con_lid, uint8_t bearer_lid, bool local_hold_op_supported, bool join_op_supported)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_ccp_opt_supported_opcode_ind_cb)
    {
        p_cbs->call_ccp_opt_supported_opcode_ind_cb(con_lid, local_hold_op_supported, join_op_supported);
    }
}

static void bts_lea_evt_call_terminate_reason_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t reason)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_terminate_reason_ind_cb)
    {
        p_cbs->call_terminate_reason_ind_cb(con_lid, call_id, reason);
    }
}

static void bts_lea_evt_call_incoming_number_inf_ind_cb(uint8_t con_lid, uint8_t bearer_lid, uint8_t call_id, uint8_t url_len, uint8_t *url)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_incoming_number_inf_ind_cb)
    {
        p_cbs->call_incoming_number_inf_ind_cb(con_lid, url_len, url);
    }
}

static void bts_lea_evt_call_svc_changed_ind_cb(uint8_t con_lid)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_svc_changed_ind_cb)
    {
        p_cbs->call_svc_changed_ind_cb(con_lid);
    }
}

static void bts_lea_evt_call_action_result_ind_cb(uint8_t con_lid, const AOB_CALL_ACTION_RESULT_IND_T *param)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->call_action_result_ind_cb)
    {
        p_cbs->call_action_result_ind_cb(con_lid, (void *)param);
    }
}

static void bts_lea_evt_cis_established(AOB_UC_SRV_CIS_INFO_T *ascs_cis_established)
{

}

static void bts_lea_evt_cis_rejected(uint16_t con_hdl, uint8_t error)
{

}

static void bts_lea_evt_cig_terminated(uint8_t cig_id, uint8_t group_lid, uint8_t stream_lid, uint8_t reason)
{

}

static void bts_lea_evt_ase_ntf_value_cb(uint8_t opcode, uint8_t nb_ases, uint8_t ase_lid, uint8_t rsp_code, uint8_t reason)
{

}

static void bts_lea_evt_ase_codec_cfg_cb(uint8_t ase_lid, const AOB_CODEC_ID_T *codec_id, uint8_t tgt_latency,
                                        AOB_BAP_CFG_T *codec_cfg_req, AOB_BAP_QOS_REQ_T *ntf_qos_req)
{

}

static void bts_lea_evt_audio_connected_cb(uint8_t con_lid, uint8_t *remote_addr)
{
    if (ble_audio_make_new_le_core_sm(con_lid, remote_addr))
    {
        LOG_D("%s report ble_audio_connected to ui",__func__);
        AOB_EVENT_MOB_STATE_T evt;
        memset(&evt, 0, sizeof(evt));
        const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
        evt.header.type = AOB_EVENT_MOB_CONNECTION_STATE;
        evt.evt_type = BLE_MOB_AUD_ATTR_BOND;
        evt.conidx = con_lid;
        evt.state.acl_state = AOB_ACL_ATTR_BOND;
        memcpy(evt.peer_bdaddr.addr, (uint8_t *)remote_addr, sizeof(ble_bdaddr_t));
        bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
        bts_lea_audio_event_notify_gfps((AOB_EVENT_HEADER_T *)&evt);
        if (p_cbs && p_cbs->mob_acl_state_changed)
        {
            p_cbs->mob_acl_state_changed(con_lid, (const ble_bdaddr_t *)remote_addr, AOB_ACL_ATTR_BOND, 0);
        }
    }
}

static void bts_lea_evt_bis_sink_status_cb(uint8_t grp_lid, uint8_t state, uint32_t stream_pos_bf)
{
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();

    if (p_cbs && p_cbs->ble_bis_sink_status_cb)
    {
        p_cbs->ble_bis_sink_status_cb(grp_lid, state, stream_pos_bf);
    }
}

static void bts_lea_evt_bis_sink_enabled_cb(uint8_t grp_lid)
{

}

static void bts_lea_evt_bis_sink_disabled_cb(uint8_t grp_lid)
{

}

static void bts_lea_evt_bis_sink_stream_start_cb(uint8_t grp_lid)
{
    AOB_EVENT_BIS_SINK_STREAM_START_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    evt.header.type = AOB_EVENT_BIS_SINK_STREAM_START_IND;
    evt.grp_lid = grp_lid;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->ble_bis_sink_stream_status_cb)
    {
        p_cbs->ble_bis_sink_stream_status_cb(grp_lid, true);
    }
}

static void bts_lea_evt_bis_sink_stream_stopped_cb(uint8_t grp_lid)
{
    AOB_EVENT_BIS_SINK_STREAM_STOP_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    evt.header.type = AOB_EVENT_BIS_SINK_STREAM_STOP_IND;
    evt.grp_lid = grp_lid;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->ble_bis_sink_stream_status_cb)
    {
        p_cbs->ble_bis_sink_stream_status_cb(grp_lid, false);
    }
}

static void bts_lea_evt_bis_deleg_solicite_start_cb(void)
{

}

static void bts_lea_evt_bis_deleg_solicite_stopped_cb(void)
{

}

static void bts_lea_evt_bis_deleg_source_add_ri_cb(uint8_t src_lid, uint8_t con_lid,
                                                   uint8_t pa_sync_req, bool *p_auto_cfm)
{
    AOB_EVENT_BIS_DELEG_SOURCE_ADD_T evt;
    const bts_ble_audio_event_cb_t *p_cbs = bts_lea_get_audio_event_cbs();
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_ADD_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    evt.pa_syn_req = pa_sync_req;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
    if (p_cbs && p_cbs->ble_bis_deleg_source_add_ri_cb)
    {
        p_cbs->ble_bis_deleg_source_add_ri_cb(src_lid, con_lid, pa_sync_req);
    }
}

static void bts_lea_evt_bis_deleg_source_rm_ri_cb(uint8_t src_lid, uint8_t con_lid)
{
    AOB_EVENT_BIS_DELEG_SOURCE_RM_T evt;
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_RM_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
}

static void bts_lea_evt_bis_deleg_source_upd_ri_cb(uint8_t src_lid, uint8_t con_lid, uint8_t pa_sync_req)
{
    AOB_EVENT_BIS_DELEG_SOURCE_UPD_T evt;
    evt.header.type = AOB_EVENT_BIS_DELEGE_SOURCE_UPD_IND;
    evt.src_lid = src_lid;
    evt.con_lid = con_lid;
    evt.pa_syn_req = pa_sync_req;
    bts_lea_event_notify((AOB_EVENT_HEADER_T *)&evt);
}

BLE_AUD_CORE_EVT_CB_T ble_audio_core_event_callback =
{
    .ble_audio_raw_connected_cb                 = bts_lea_evt_raw_connected_callback,
    .ble_tws_sirk_refreshed                     = bts_lea_evt_sirk_refreshed_callback,
    .ble_audio_adv_state_changed                = bts_lea_evt_audio_adv_state_changed_callback,
    .ble_tws_acl_state_changed                  = bts_lea_evt_tws_acl_state_changed_callback,
    .ble_mob_acl_state_changed                  = bts_lea_evt_mobile_acl_state_changed_callback,
    .ble_vol_changed                            = bts_lea_evt_vol_changed_callback,
    .ble_vocs_offset_changed_cb                 = bts_lea_evt_vocs_offset_changed_callback,
    .ble_vocs_bond_data_changed_cb              = bts_lea_evt_vocs_bond_data_changed_callback,
    .ble_media_track_change_cb                  = bts_lea_evt_media_track_change_cb,
    .ble_media_stream_status_change_cb          = bts_lea_evt_media_stream_status_change_cb,
    .ble_mcp_mcc_char_value_cb                  = bts_lea_evt_mcp_mcc_vhar_value_cb,
    .ble_media_mic_state_cb                     = bts_lea_evt_media_mic_state_cb,
    .ble_media_iso_link_quality_cb              = bts_lea_evt_media_iso_link_quality_cb,
    .ble_media_pacs_cccd_written_cb             = bts_lea_evt_media_pacs_cccd_written_cb,
    .ble_call_state_change_cb                   = bts_lea_evt_call_state_change_cb,
    .ble_call_srv_signal_strength_value_ind_cb  = bts_lea_evt_call_srv_signal_strength_value_ind_cb,
    .ble_call_status_flags_ind_cb               = bts_lea_evt_call_status_flags_ind_cb,
    .ble_call_ccp_opt_supported_opcode_ind_cb   = bts_lea_evt_call_ccp_opt_supported_opcode_ind_cb,
    .ble_call_terminate_reason_ind_cb           = bts_lea_evt_call_terminate_reason_ind_cb,
    .ble_call_incoming_number_inf_ind_cb        = bts_lea_evt_call_incoming_number_inf_ind_cb,
    .ble_call_svc_changed_ind_cb                = bts_lea_evt_call_svc_changed_ind_cb,
    .ble_call_action_result_ind_cb              = bts_lea_evt_call_action_result_ind_cb,
    .ble_cis_established                        = bts_lea_evt_cis_established,
    .ble_cis_rejected                           = bts_lea_evt_cis_rejected,
    .ble_cig_terminated                         = bts_lea_evt_cig_terminated,
    .ble_ase_ntf_value_cb                       = bts_lea_evt_ase_ntf_value_cb,
    .ble_ase_codec_cfg_req_cb                   = bts_lea_evt_ase_codec_cfg_cb,
    .ble_ase_update_metadata_req_cb             = bts_lea_evt_ase_update_metadata_req_cb,
    .ble_bis_sink_status_cb                     = bts_lea_evt_bis_sink_status_cb,
    .ble_bis_sink_enabled_cb                    = bts_lea_evt_bis_sink_enabled_cb,
    .ble_bis_sink_disabled_cb                   = bts_lea_evt_bis_sink_disabled_cb,
    .ble_bis_sink_stream_start_cb               = bts_lea_evt_bis_sink_stream_start_cb,
    .ble_bis_sink_stream_stopped_cb             = bts_lea_evt_bis_sink_stream_stopped_cb,
    .ble_bis_deleg_solicite_start_cb            = bts_lea_evt_bis_deleg_solicite_start_cb,
    .ble_bis_deleg_solicite_stopped_cb          = bts_lea_evt_bis_deleg_solicite_stopped_cb,
    .ble_bis_deleg_source_add_ri_cb             = bts_lea_evt_bis_deleg_source_add_ri_cb,
    .ble_bis_deleg_source_rm_ri_cb              = bts_lea_evt_bis_deleg_source_rm_ri_cb,
    .ble_bis_deleg_source_upd_ri_cb             = bts_lea_evt_bis_deleg_source_upd_ri_cb,
    .ble_audio_connected_cb                     = bts_lea_evt_audio_connected_cb,
};

#ifdef AOB_MOBILE_ENABLED
static void app_custom_ui_mobile_ble_acl_state_changed_callback(uint32_t evt_type, ble_event_handled_t *p)
{
    RUNTIME_ASSERT(p != NULL, "%s null pointer %p", __func__, p);

    switch (evt_type)
    {
        case MOB_BLE_AUD_CONNECTING:
        case MOB_BLE_AUD_CANCEL_CONNECTION:
            break;
        case MOB_BLE_AUD_CONNECTION_CANCELED:
            break;
        case MOB_BLE_AUD_CONNECTION_FAILED:
            LOG_I("%s, reconnnect failed %d", __func__, p->connecting_failed_handled.err_code);
            DUMP8_I(p->connecting_failed_handled.peer_bdaddr.addr, BT_ADDR_OUTPUT_PRINT_NUM);
            ble_mobile_connect_failed(true);
            break;
        case MOB_BLE_AUD_CONNECTION_TIMEOUT:
            LOG_I("%s, timeout", __func__);
            break;
        case MOB_BLE_AUD_BOND:
            break;
        case MOB_BLE_AUD_BOND_FAIL:
        {
            bes_ble_bap_set_activity_type(GAF_BAP_ACT_TYPE_CIS_AUDIO);
            bes_ble_scan_param_t scan_param = {0};

            scan_param.scanFolicyType = BLE_DEFAULT_SCAN_POLICY;
            scan_param.scanWindowMs = 20;
            scan_param.scanIntervalMs = 50;
            bes_ble_gap_start_scan(&scan_param);
        }
            break;
        case MOB_BLE_AUD_ENCRYPT:
            break;
        case MOB_BLE_AUD_CONNECTED:
            if (!ble_audio_mobile_conn_get_connecting_dev()) {
                ble_audio_mobile_conn_next_paired_dev(&p->connect_handled.peer_bdaddr);
            }
            break;
        case MOB_BLE_AUD_DISCONNECTING:
            break;
        case MOB_BLE_AUD_DISCONNECTED:
            {
                LOG_I("%s err code %d", __func__, p->disconnect_handled.errCode);
                if (ble_mobile_is_connect_failed() || p->disconnect_handled.errCode == BES_ERROR_TERMINATED_MIC_FAILURE) {
                    bes_ble_bap_set_activity_type(GAF_BAP_ACT_TYPE_CIS_AUDIO);
                    bes_ble_scan_param_t scan_param = {0};

                    scan_param.scanFolicyType = BLE_DEFAULT_SCAN_POLICY;
                    scan_param.scanWindowMs = 20;
                    scan_param.scanIntervalMs = 50;
                    bes_ble_gap_start_scan(&scan_param);
                    ble_mobile_connect_failed(false);
                } else if (p->disconnect_handled.errCode == BES_ERROR_CON_TERM_BY_LOCAL_HOST) {
                    LOG_D("Ble disconnected by local host");
                } else {
                    if (!ble_audio_mobile_conn_get_connecting_dev()) {
                        ble_audio_mobile_conn_next_paired_dev(&p->disconnect_handled.peer_bdaddr);
                    }
                }
            }
            break;
        default:
            LOG_D("ERROR, UNDEFINE MOBILE EVENT, PLEASE CHECK!!!");
            goto exit;
            break;
    }

exit:
    return;
}

static void app_custom_ui_mobile_ble_scan_data_report(ble_event_t *event)
{
    LOG_D("%s",__func__);
}

BLE_AUD_MOB_CORE_EVT_CB_T ble_audio_mobile_core_event_callback =
{
    .mob_ble_acl_state_changed                  = app_custom_ui_mobile_ble_acl_state_changed_callback,
    .scan_data_report                           = app_custom_ui_mobile_ble_scan_data_report,
};
#endif

void app_custom_ui_lea_ctx_init()
{
    LOG_I("%s", __func__);

    aob_conn_register_core_evt_callback(&ble_audio_core_event_callback);

#ifdef AOB_MOBILE_ENABLED
    bt_svc_lea_uc_client_core_register_event_cb(&ble_audio_mobile_core_event_callback);
#endif
}
