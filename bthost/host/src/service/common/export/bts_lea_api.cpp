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
#include "bt_common_define.h"
#include "bts_lea_api.h"
#include "bthost_logger.h"

#if BLE_AUDIO_ENABLED
#include "app_ble.h"

#include "aob_media_api.h"
#include "aob_conn_api.h"
#include "aob_csip_api.h"
#include "aob_volume_api.h"
#include "aob_call_api.h"
#include "aob_bis_api.h"
#include "aob_pacs_api.h"
#include "aob_stream_handler.h"
#include "aob_gatt_cache.h"
#include "aob_gaf_api.h"

#include "lea_adv_api.h"

#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
#include "ble_iso.h"
#endif

#include "bes_aob_api.h"
#include "bt_svc_lea_uc_server_api.h"

#endif

#define BTS_LEA_CHECK_SIZE_TYPE(dataType, nBytes) \
        typedef POSSIBLY_UNUSED char bts_##dataType[(sizeof(dataType) == (nBytes)) ? 1 : -1]

/**
 * FUNCTIONS
 */
void bts_lea_event_callback_register(const bt_lea_evt_callback cb)
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_mob_state_t, sizeof(AOB_EVENT_MOB_STATE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_adv_state_t, sizeof(AOB_EVENT_ADV_STATE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_vol_changed_t, sizeof(AOB_EVENT_VOL_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_vocs_offset_changed_t, sizeof(AOB_EVENT_VOCS_OFFSET_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_vocs_bond_data_changed_t, sizeof(AOB_EVENT_VOCS_BOND_DATA_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_media_track_changed_t, sizeof(AOB_EVENT_MEDIA_TRACK_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_stream_status_changed_t, sizeof(AOB_EVENT_STREAM_STATUS_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_mcp_mcc_char_value_ind_t, sizeof(AOB_EVENT_MCP_MCC_CHAR_VALUE_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_mic_state_t, sizeof(AOB_EVENT_MIC_STATE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_iso_link_quality_ind_t, sizeof(AOB_EVENT_ISO_LINK_QUALITY_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_pacs_cccd_written_ind_t, sizeof(AOB_EVENT_PACS_CCCD_WRITTEN_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_state_change_t, sizeof(AOB_EVENT_CALL_STATE_CHANGE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_call_info_t, sizeof(AOB_SINGLE_CALL_INFO_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_srv_sig_strength_value_ind_t, sizeof(AOB_EVENT_CALL_SRV_SIG_STRENGTH_VALUE_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_status_flags_ind_t, sizeof(AOB_EVENT_CALL_STATUS_FLAGS_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_ccp_opt_supported_opcode_ind_t, sizeof(AOB_EVENT_CALL_CCP_OPT_SUPPORTED_OPCODE_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_terminate_reason_ind_t, sizeof(AOB_EVENT_CALL_TERMINATE_REASON_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_incoming_num_inf_ind_t, sizeof(AOB_EVENT_CALL_INCOMING_NUM_INF_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_svc_changed_ind_t, sizeof(AOB_EVENT_CALL_SVC_CHANGED_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_call_action_result_ind_t, sizeof(AOB_EVENT_CALL_ACTION_RESULT_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_cis_info_t, sizeof(AOB_UC_SRV_CIS_INFO_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_cis_established_ind_t, sizeof(AOB_EVENT_CIS_ESTABLISHED_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_cis_disconnected_ind_t, sizeof(AOB_EVENT_CIS_DISCONNECTED_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_cis_rejected_ind_t, sizeof(AOB_EVENT_CIS_REJECTED_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_cig_terminated_ind_t, sizeof(AOB_EVENT_CIG_TERMINATED_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_ase_ntf_value_ind_t, sizeof(AOB_EVENT_ASE_NTF_VALUE_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_ase_codec_cfg_t, sizeof(AOB_EVENT_ASE_CODEC_CFG_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_ase_metadata_update_ind_t, sizeof(AOB_EVENT_ASE_METADATA_UPDATE_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_sink_status_t, sizeof(AOB_EVENT_BIS_SINK_STATUS_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_sink_enable_t, sizeof(AOB_EVENT_BIS_SINK_ENABLE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_sink_disable_t, sizeof(AOB_EVENT_BIS_SINK_DISABLE_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_sink_stream_start_t, sizeof(AOB_EVENT_BIS_SINK_STREAM_START_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_sink_stream_stop_t, sizeof(AOB_EVENT_BIS_SINK_STREAM_STOP_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_deleg_source_add_t, sizeof(AOB_EVENT_BIS_DELEG_SOURCE_ADD_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_deleg_source_rm_t, sizeof(AOB_EVENT_BIS_DELEG_SOURCE_RM_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_bis_deleg_source_upd_t, sizeof(AOB_EVENT_BIS_DELEG_SOURCE_UPD_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_mcp_set_cfg_cmp_ind_t, sizeof(AOB_EVENT_MCP_SET_CFG_CMP_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_vcp_vcs_cccd_written_t, sizeof(AOB_EVENT_VCP_VCS_CCCD_WRITTEN_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_tmap_read_role_cmp_ind_t, sizeof(AOB_EVENT_TMAP_READ_ROLE_CMP_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_ase_enable_req_ind_t, sizeof(AOB_EVENT_ASE_ENABLE_REQ_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_mcp_mcc_svc_changed_t, sizeof(AOB_EVENT_MCP_MCC_SVC_CHANGED_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_ccp_set_cfg_cmp_ind_t, sizeof(AOB_EVENT_MCP_SET_CFG_CMP_IND_T));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_evt_csip_rsi_value_ind_t, sizeof(AOB_EVENT_CSIP_RSI_VALUE_IND_T));

    aob_conn_register_global_handler_ind((BLE_AUDIO_CORE_GLOBAL_HANDLER_FUNC)cb);
#endif
}

void bts_lea_event_callback_unregister(const bt_lea_evt_callback cb)
{
#if BLE_AUDIO_ENABLED
    aob_conn_unregister_global_handler_ind((BLE_AUDIO_CORE_GLOBAL_HANDLER_FUNC)cb);
#endif
}

ble_bdaddr_t *bts_lea_conn_get_remote_address(uint8_t con_lid)
{
#if BLE_AUDIO_ENABLED
    return aob_conn_get_remote_address(con_lid);
#else
    return NULL;
#endif
}

uint8_t bts_lea_conn_get_remote_con_lid(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    return aob_conn_get_remote_con_lid(addr);
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

void bts_lea_gattc_delete_cache(const ble_bdaddr_t *addr, uint32_t svc_uuid)
{
#if BLE_AUDIO_ENABLED
    aob_gattc_delete_nv_cache(addr->addr, svc_uuid);
#endif
}

void bts_lea_gattc_delete_all_cache(void)
{
#if BLE_AUDIO_ENABLED
    aob_gattc_del_all_nv_cache();
#endif
}

void bts_lea_bap_capa_srv_get_ava_context_bf(const ble_bdaddr_t *addr, uint16_t *context_bf_ava_sink, uint16_t *context_bf_ava_src)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    app_bap_capa_srv_get_ava_context_bf(con_lid, context_bf_ava_sink, context_bf_ava_src);
#endif
}

void bts_lea_bap_capa_srv_set_ava_context_bf(const ble_bdaddr_t *addr, uint16_t context_bf_ava_sink, uint16_t context_bf_ava_src)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    app_bap_capa_srv_set_ava_context_bf(con_lid, context_bf_ava_sink, context_bf_ava_src);
#endif
}

void bts_lea_csip_set_member_rank(uint8_t rank)
{
#if BLE_AUDIO_ENABLED
    aob_csip_set_rank(rank);
#endif
}

bool bts_lea_csip_set_device_numbers(uint8_t dev_num)
{
#if BLE_AUDIO_ENABLED
    return aob_csip_if_set_device_numbers(dev_num);
#else
    return 0;
#endif
}

uint8_t bts_lea_csip_get_device_numbers(void)
{
#if BLE_AUDIO_ENABLED
    return aob_csip_if_get_device_numbers();
#else
    return 0;
#endif
}

bool bts_lea_csip_is_use_custom_sirk(void)
{
#if BLE_AUDIO_ENABLED
    return aob_csip_is_use_custom_sirk();
#else
    return false;
#endif
}

void bts_lea_csip_get_rsi(bt_lea_rsi_t *rsi)
{
#if BLE_AUDIO_ENABLED
    aob_csip_if_get_rsi_data(rsi->data);
#endif
}

void bts_lea_mcp_media_play(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_play(con_lid);
#endif
}

void bts_lea_mcp_media_pause(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_pause(con_lid);
#endif
}

void bts_lea_mcp_media_stop(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_stop(con_lid);
#endif
}

void bts_lea_mcp_media_next(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_next(con_lid);
#endif
}

void bts_lea_mcp_media_prev(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_prev(con_lid);
#endif
}

void bts_lea_mcp_media_fast_fw(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_fast_fw(con_lid);
#endif
}

void bts_lea_mcp_media_fast_rw(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_media_fast_rw(con_lid);
#endif
}

uint8_t bts_lea_mcp_get_media_state(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_media_get_state(con_lid);
#else
    return BT_LEA_MCP_PLAYBACK_STATE_MAX;
#endif
}

void bts_lea_vcp_volume_mute(void)
{
#if BLE_AUDIO_ENABLED
    aob_vol_mute();
#endif
}

void bts_lea_vcp_volume_unmute(void)
{
#if BLE_AUDIO_ENABLED
    aob_vol_unmute();
#endif
}

void bts_lea_vcp_volume_up(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_vol_up(con_lid);
#endif
}

void bts_lea_vcp_volume_down(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_vol_down(con_lid);
#endif
}

void bts_lea_vcp_volume_set_abs(const ble_bdaddr_t *addr, uint8_t volume)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_vol_set_abs(con_lid, volume);
#endif
}

uint8_t bts_lea_vcp_convert_le_vol_to_local_vol(uint8_t le_vol)
{
#if BLE_AUDIO_ENABLED
    return aob_convert_le_vol_to_local_vol(le_vol);
#else
    return 0;
#endif
}

uint8_t bts_lea_vcp_get_real_time_volume(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_vol_get_real_time_volume(con_lid);
#else
    return 0;
#endif
}

uint8_t bts_lea_micp_get_mic_state(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_media_get_mic_state(con_lid);
#else
    return false;
#endif
}

void bts_lea_micp_set_mute(uint8_t mute)
{
#if BLE_AUDIO_ENABLED
    aob_media_mics_set_mute(mute);
#endif
}

void bts_lea_ccp_originate_call(const ble_bdaddr_t *addr, uint8_t *uri, uint8_t uri_len)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_outgoing_dial(con_lid, uri, uri_len);
#endif
}

void bts_lea_ccp_retrieve_call(const ble_bdaddr_t *addr, uint8_t call_id)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_retrieve_call(con_lid, call_id);
#endif
}

void bts_lea_ccp_join_call(const ble_bdaddr_t *addr, uint8_t *call_ids, uint8_t call_num)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_join_call(con_lid, call_num, call_ids);
#endif
}

void bts_lea_ccp_hold_call(const ble_bdaddr_t *addr, uint8_t call_id)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_hold_call(con_lid, call_id);
#endif
}

void bts_lea_ccp_terminate_call(const ble_bdaddr_t *addr, uint8_t call_id)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_terminate_call(con_lid, call_id);
#endif
}

void bts_lea_ccp_accept_call(const ble_bdaddr_t *addr, uint8_t call_id)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    aob_call_if_accept_call(con_lid, call_id);
#endif
}

uint8_t bts_lea_ccp_get_any_call_id(const ble_bdaddr_t *addr, uint8_t *p_call_id)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_call_if_get_not_idle_call_by_conidx(con_lid, p_call_id);
#else
    return 0;
#endif
}

uint8_t bts_lea_ccp_get_call_state(const ble_bdaddr_t *addr, bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX])
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_call_info_t, sizeof(AOB_SINGLE_CALL_INFO_T));

    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    uint8_t call_idx = 0;
    AOB_SINGLE_CALL_INFO_T *p_calls[BT_LEA_CALL_LIST_SIZE_MAX] = {0};

    uint8_t com_call_state = aob_call_if_get_call_state_info(con_lid, p_calls);

    if (p_calls[0] == NULL)
    {
        return BT_LEA_COM_CALL_STATE_IDLE;
    }

    for (call_idx = 0; call_idx < BT_LEA_CALL_LIST_SIZE_MAX; call_idx++)
    {
        if (p_calls[call_idx] != NULL)
        {
            calls[call_idx] = *(bt_lea_call_info_t *)p_calls[call_idx];
        }
    }

    return com_call_state;
#else
    return BT_LEA_COM_CALL_STATE_IDLE;
#endif
}

bts_lea_audio_policy_cfg_t *bts_lea_get_audio_policy_config(void)
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bts_lea_audio_policy_cfg_t, sizeof(BLE_AUDIO_POLICY_CONFIG_T));

    return (bts_lea_audio_policy_cfg_t *)app_ble_audio_get_policy_config();
#else
    return NULL;
#endif
}

void bts_lea_audio_switch_focus(uint8_t local_tws_role)
{
#if BLE_AUDIO_ENABLED
    app_ble_audio_switch_focus(local_tws_role);
#endif
}

void bts_lea_audio_switch_uc_foucs_cmp_register(void (*uc_switch_cb)(uint8_t con_lid))
{
#if BLE_AUDIO_ENABLED
    app_ble_audio_switch_cis_cmp_register(uc_switch_cb);
#endif
}

void bts_lea_dump_conn_state(void)
{
#if BLE_AUDIO_ENABLED
    ble_adv_activity_t *p_actv_le_audio = app_ble_get_advertising_by_user(USER_BLE_AUDIO);

    if (p_actv_le_audio != NULL && app_ble_is_adv_advertising(p_actv_le_audio->adv_handle))
    {
        DEBUG_INFO(3, "BLE adv state: 5, adv type: %d, interval: %d, busy state: 0",
                   !p_actv_le_audio->adv_param.use_legacy_pdu && p_actv_le_audio->adv_param.connectable ? 5 : 0,
                   p_actv_le_audio->custom_adv_interval_ms);
    }
    else
    {
        DEBUG_INFO(1, "BLE adv state: 0, adv type: 0, interval: 0, busy state: 0");
    }
    // Judge ble whether have connect handle
    if (app_ble_is_any_connection_exist())
    {
        DEBUG_INFO(1, "BLE cnn state: %d", BLE_CONNECTED);
    }
    else
    {
        DEBUG_INFO(1, "BLE cnn state: %d", BLE_DISCONNECTED);
    }

    for (uint8_t index = 0; index < AOB_COMMON_MOBILE_CONNECTION_MAX; index++)
    {
        // dump mobile state
        AOB_MOBILE_INFO_T *p_mobileInfo = bt_svc_lea_uc_server_info_get_mobile_info(index);

        if (NULL != p_mobileInfo && true == p_mobileInfo->connected)
        {
            POSSIBLY_UNUSED BLE_ADDR_INFO_T bleAddr = p_mobileInfo->peer_ble_addr;
            DEBUG_INFO(9, "[BLE Audio]: mobile: %d mute: %d, volume: %d, address: %02x:%02x:%02x:%02x:%02x:%02x",
                       p_mobileInfo->conidx, p_mobileInfo->muted, p_mobileInfo->volume,
                       bleAddr.addr[0], bleAddr.addr[1], bleAddr.addr[2], bleAddr.addr[3], bleAddr.addr[4], bleAddr.addr[5]);
            //dump ble cis and ase state

            app_bap_ascs_ase_t *p_ase = app_bap_uc_srv_get_ase_info(p_mobileInfo->conidx);

            if (NULL != p_ase)
            {
                DEBUG_INFO(3, "[BLE Audio]: index: %d, cis state: %d, handle: %d", p_mobileInfo->conidx, p_ase->con_lid, p_ase->cis_hdl);
            }
        }
    }
#endif
}

uint16_t bts_lea_bis_src_get_bis_hdl_by_big_id(uint8_t big_id)
{
#if defined (APP_BLE_BIS_SRC_ENABLE) && (BLE_AUDIO_ENABLED)
    return aob_bis_src_get_bis_hdl_by_big_idx(big_id);
#else
    return 0;
#endif
}

const bt_lea_codec_id_t *bts_lea_bis_src_get_codec_id_by_big_id(uint8_t big_id, uint8_t subgrp_idx)
{
#if defined (APP_BLE_BIS_SRC_ENABLE) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_codec_id_t, sizeof(AOB_CODEC_ID_T));

    return (bt_lea_codec_id_t *)aob_bis_src_get_codec_id_by_big_idx(big_id, subgrp_idx);
#else
    return NULL;
#endif
}

const bt_lea_codec_cfg_t *bts_lea_bis_src_get_codec_cfg_by_big_id(uint8_t big_id)
{
#if defined (APP_BLE_BIS_SRC_ENABLE) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_codec_cfg_t, sizeof(AOB_BAP_CFG_T));

    return (bt_lea_codec_cfg_t *)aob_bis_src_get_codec_cfg_by_big_idx(big_id);
#else
    return NULL;
#endif
}

uint32_t bts_lea_bis_src_get_iso_intv_ms_by_big_id(uint8_t big_id)
{
#if defined (APP_BLE_BIS_SRC_ENABLE) && (BLE_AUDIO_ENABLED)
    return aob_bis_src_get_iso_interval_ms_by_big_idx(big_id);
#else
    return 0;
#endif
}

uint8_t bts_lea_bis_src_send_iso_data_to_all_chnl(uint8_t **payload, uint16_t payload_len, uint32_t ref_time)
{
#if defined (APP_BLE_BIS_SRC_ENABLE) && (BLE_AUDIO_ENABLED)
    return app_bap_bc_src_iso_send_data_to_all_channel(payload, payload_len, ref_time);
#else
    return 0;
#endif
}

void bts_lea_bis_sink_start(bts_lea_bis_sink_start_param_t *p_param)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bts_lea_bis_sink_start_param_t, sizeof(aob_bis_sink_start_param_t));

    aob_bis_sink_start((aob_bis_sink_start_param_t *)p_param);
#endif
}

void bts_lea_bis_stop_scan(void)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_stop_scan();
#endif
}

void bts_lea_bis_sink_set_src_id_key(uint8_t *bcast_id, uint8_t *bcast_code)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_sink_set_src_id_key(bcast_id, bcast_code);
#endif
}

uint16_t bts_lea_bis_sink_get_pa_hdl_by_pa_lid(uint8_t pa_lid)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    return aob_bis_sink_get_pa_sync_hdl_by_pa_lid(pa_lid);
#else
    return BT_INVALID_HANDLE;
#endif
}

void bts_lea_bis_sink_stop()
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_sink_stop();
#endif
}

void bts_lea_bis_sink_set_aud_location_bf(uint32_t aud_loc_bf)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_sink_set_player_channel(aud_loc_bf);
#endif
}

void bts_lea_bis_scan_pa_sync_with_to(const ble_bdaddr_t *p_addr, uint8_t adv_sid, uint16_t sync_to_s)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    if (p_addr == NULL)
    {
        return;
    }

    bt_exec_async_4(true, aob_bis_scan_pa_sync_with_to, bt_alloc_param_size(p_addr->addr, BT_ADDRESS_LEN),
                    bt_fixed_param(p_addr->addr_type), bt_fixed_param(adv_sid), bt_fixed_param(sync_to_s));
#endif
}

void bts_lea_bis_scan_pa_sync_cancel(void)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_scan_pa_sync_cancel();
#endif
}

void bts_lea_bis_scan_pa_sync_stop(void)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_scan_pa_sync_stop();
#endif
}

void bts_lea_bis_scan_past_info_send(uint16_t sync_hdl)
{
#if defined (APP_BLE_BIS_SINK_ENABLE) && (BLE_AUDIO_ENABLED)
    aob_bis_scan_past_info_send(sync_hdl);
#endif
}

const bt_lea_ascs_ase_t *bts_lea_get_ascs_ase_info(uint8_t ase_lid)
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_ascs_ase_t, sizeof(app_bap_ascs_ase_t));

    return (bt_lea_ascs_ase_t *)app_bap_uc_srv_get_ase_info(ase_lid);
#else
    return NULL;
#endif
}

bool bts_lea_is_device_ase_in_streaming_state(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_media_is_device_any_ase_in_streaming_state(con_lid);
#else
    return false;
#endif
}

uint8_t bts_lea_get_audio_play_curr_con_lid(void)
{
#if BLE_AUDIO_ENABLED
    return app_ble_get_curr_play_bleaudio_id();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_lea_get_curr_streaming_ase_lid(const ble_bdaddr_t *addr, bt_lea_direction_t direction)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_media_get_cur_streaming_ase_lid(con_lid, (AOB_MGR_DIRECTION_E)direction);
#else
    return 0;
#endif
}

bt_lea_context_type_t bts_lea_get_curr_context_bf_by_ase_lid(uint8_t ase_lid)
{
#if BLE_AUDIO_ENABLED
    return (bt_lea_context_type_t)aob_media_get_cur_context_type_by_ase_lid(ase_lid);
#else
    return BT_LEA_CONTEXT_TYPE_UNSPECIFIED_BIT;
#endif
}

void bts_lea_ascs_disable_ase(uint8_t ase_lid)
{
#if BLE_AUDIO_ENABLED
    return aob_media_disable_stream(ase_lid);
#endif
}

uint8_t bts_lea_get_stream_ready_ase_lid_list(const ble_bdaddr_t *addr, uint8_t *ase_lid_list)
{
#if BLE_AUDIO_ENABLED
    uint8_t con_lid = bts_lea_conn_get_remote_con_lid(addr);
    return aob_media_get_ready_for_stream_ase_lid_list(con_lid, ase_lid_list);
#else
    return 0;
#endif
}

void bts_lea_iso_dp_data_recv_callback_register(void (*iso_recv_cb)(uint16_t conhdl, uint8_t pkt_status))
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    app_bap_dp_itf_data_come_callback_register((void *)iso_recv_cb);
#endif
}

void bts_lea_iso_dp_data_recv_callback_deregister(void)
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    app_bap_dp_itf_data_come_callback_deregister();
#endif
}

void *bts_lea_iso_dp_get_rx_packet(uint16_t iso_hdl, bts_lea_iso_dp_pkt_buf_t *p_iso_buffer)
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bts_lea_iso_dp_pkt_buf_t, sizeof(dp_itf_iso_buffer_t));

    return app_bap_dp_itf_get_rx_data(iso_hdl, (dp_itf_iso_buffer_t *)p_iso_buffer);
#else
    return NULL;
#endif
}

void bts_lea_iso_dp_rx_iso_pkt_clean(uint16_t iso_hdl)
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    app_bap_dp_rx_iso_stop(iso_hdl);
#endif
}

void bts_lea_iso_dp_send_data(uint16_t conhdl, uint16_t seq_num, uint8_t *payload, uint16_t payload_len, uint32_t ref_time)
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    app_iso_dp_itf_send_data(conhdl, seq_num, payload, payload_len, ref_time);
#endif
}

void bts_lea_iso_dp_tx_iso_pkt_clean(uint16_t iso_hdl)
{
#if defined (BLE_ISO_ENABLED) && (BLE_AUDIO_ENABLED)
    app_bap_dp_tx_iso_stop(iso_hdl);
#endif
}

uint8_t bts_lea_get_aud_location_l_r_cnt(uint32_t audio_location_bf)
{
#if BLE_AUDIO_ENABLED
    return app_bap_get_audio_location_l_r_cnt(audio_location_bf);
#else
    return 0;
#endif
}

uint8_t *bts_lea_get_ltv_value_by_type(bt_lea_ltv_data_t *p_ltv_data, uint8_t ltv_type)
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_ltv_data_t, sizeof(app_gaf_ltv_t));

    return app_bap_get_ltv_value_by_type((app_gaf_ltv_t *)p_ltv_data, ltv_type);
#else
    return NULL;
#endif
}

void bts_lea_mobile_stream_start(uint8_t con_lid, bts_lea_ase_stream_param_t *p_cfg, bool bidirectional)
{
#if defined (AOB_MOBILE_ENABLED) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bts_lea_ase_stream_param_t, sizeof(AOB_MEDIA_ASE_CFG_INFO_T));

    aob_media_mobile_start_stream((AOB_MEDIA_ASE_CFG_INFO_T *)p_cfg, con_lid, bidirectional);
#endif
}

const bts_lea_ascc_ase_t *bts_lea_get_ascc_ase_info(uint8_t ase_lid)
{
#if defined (AOB_MOBILE_ENABLED) && (BLE_AUDIO_ENABLED)
    BTS_LEA_CHECK_SIZE_TYPE(bts_lea_ascc_ase_t, sizeof(app_bap_ascc_ase_t));

    return (bts_lea_ascc_ase_t *)app_bap_uc_cli_get_ase_info_by_ase_lid(ase_lid);
#else
    return NULL;
#endif
}

void bts_lea_bap_ascc_set_sdu_interval(uint32_t sdu_intv_c2p_us, uint32_t sdu_intv_p2c_us)
{
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED
    // aob_media_mobile_set_sdu_interval(sdu_intv_c2p_us, sdu_intv_p2c_us);
#endif
#endif
}

void bts_lea_bap_ascc_set_cis_count_in_cig(uint8_t cis_count)
{
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED
    // aob_media_mobile_set_cis_count_in_cig(cis_count);
#endif
#endif
}

void bts_lea_bap_ascc_prepare_cig_param(const bts_lea_cig_param_t *cig_param)
{
#if BLE_AUDIO_ENABLED
#ifdef AOB_MOBILE_ENABLED
    // BTS_LEA_CHECK_SIZE_TYPE(bts_lea_cig_param_t, sizeof(AOB_BAP_CIG_PARAM_T));

    // aob_media_mobile_prepare_cig_param((AOB_BAP_CIG_PARAM_T *)cig_param);
#endif
#endif
}

void bts_lea_bap_ascs_set_codec_config(uint8_t ase_lid, const bt_lea_codec_id_t *codec_id,
                                       const bt_lea_qos_req_t *ntf_qos_req,
                                       const bt_lea_codec_cfg_t *ntf_codec_cfg)
{
#if BLE_AUDIO_ENABLED
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_codec_id_t, sizeof(app_gaf_codec_id_t));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_qos_req_t, sizeof(app_gaf_bap_qos_req_t));
    BTS_LEA_CHECK_SIZE_TYPE(bt_lea_codec_cfg_t, sizeof(app_gaf_bap_cfg_t));

    aob_media_ascs_srv_set_codec(ase_lid, (app_gaf_codec_id_t *)codec_id,
                                 (app_gaf_bap_qos_req_t *)ntf_qos_req, (app_gaf_bap_cfg_t *)ntf_codec_cfg);
#endif
}

void bts_lea_enable_le_audio_feature(bool enable)
{
#if BLE_AUDIO_ENABLED
    bthost_cfg_t *p_bthost_cfg = bt_host_get_cfg();
#ifndef BLE_ONLY_ENABLED
    uint32_t class_of_device = btif_get_class_of_device();
#endif /// BLE_ONLY_ENABLED

    if (p_bthost_cfg->le_audio_enabled ^ enable)
    {
        LOG_I("[LEA-SWITCH]: switch to %d", enable);

        p_bthost_cfg->le_audio_enabled = enable;

        gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_CIS_HOST_SUPPORT, enable);

#ifndef BLE_ONLY_ENABLED
        class_of_device = enable ? (class_of_device | (CFG_COD_MAJOR_LE_AUDIO))
                          : (class_of_device & ~(CFG_COD_MAJOR_LE_AUDIO));

        // Update with LEA bit on / off
        btif_set_class_of_device((uint8 *)&class_of_device);
#endif /// BLE_ONLY_ENABLED

    }
    else
    {
        LOG_E("[LEA-SWITCH]: already %d", enable);
    }
#endif
}

int bts_lea_allow_access_to_lea_services(const ble_bdaddr_t *addr)
{
#if BLE_AUDIO_ENABLED
    uint8_t conidx = BT_INVALID_DEVICE_ID;
    bthost_cfg_t *p_bthost_cfg = bt_host_get_cfg();

    if (p_bthost_cfg->le_audio_enabled == true)
    {
        LOG_E("LEA was already enabled for all devices");
        return -1;
    }

    if (addr != NULL)
    {
        conidx = app_ble_get_conidx_from_addr(addr);
    }

    if (conidx == BT_INVALID_DEVICE_ID)
    {
        return -2;
    }

    LOG_E("LEA is disabled except d(%d) %d:xx:%d:xx:%d:xx", conidx,
          addr->addr[0], addr->addr[2], addr->addr[4]);
    aob_conn_control_lea_service(conidx, true);

    return 0;
#else
    return -3;
#endif
}

void bts_lea_adv_customer_data_prepare_cb_register(uint8_t (*cb)(uint8_t *p_data, uint8_t max_len))
{
#if BLE_AUDIO_ENABLED
    lea_adv_customer_data_prepare_cb_register(cb);
#endif
}

int bts_lea_send_user_confirm(uint8_t conidx,
                              bt_lea_user_cfm_type_e type, const bt_lea_user_cfm_t *p_cfm)
{
#if BLE_AUDIO_ENABLED

    if (p_cfm == NULL)
    {
        return -1;
    }

    switch (type)
    {
#ifdef APP_BLE_BIS_DELEG_ENABLE
        case BT_LEA_USER_CFM_DELEG_ADD_SRC:
        {
            return aob_bis_deleg_cfm_bis_add_src(p_cfm->deleg_add_src.src_lid,
                                                 p_cfm->deleg_add_src.accept);
        }
        break;
#endif /* APP_BLE_BIS_DELEG_ENABLE */
        default:
            return -2;
    }
#else
    return -2;
#endif
}

int bts_lea_set_device_config(const bt_lea_dev_cfg_t *p_cfg)
{
#if BLE_AUDIO_ENABLED

    if (p_cfg == NULL)
    {
        return -1;
    }

    if (p_cfg->init_capa_pref_context_bf != 0)
    {
        aob_gaf_api_set_capa_pref_context(p_cfg->init_capa_pref_context_bf);
    }

    if (p_cfg->audio_location_sink_bf != 0)
    {
        aob_pacs_set_supp_audio_location(BT_LEA_DIRECTION_SINK, p_cfg->audio_location_sink_bf);
    }

    if (p_cfg->audio_location_src_bf != 0)
    {
        aob_pacs_set_supp_audio_location(BT_LEA_DIRECTION_SRC, p_cfg->audio_location_src_bf);
    }

    if (p_cfg->disable_sirk_in_encrypted != false)
    {
        aob_csip_if_set_sirk_encrypted(false);
    }

    return 0;
#else
    return -2;
#endif
}
