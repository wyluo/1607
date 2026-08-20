/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdlib.h>

#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"

#include "bthost_logger.h"
#include "bt_service_buf.h"

#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_client_ase_stm.h"
#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_uc_server_evt.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/************************private variable defination************************/

/**********************private function declaration*************************/
#ifdef __cplusplus
extern "C" {
#endif

void ble_audio_core_init(uint8_t aud_cfg)
{
        /// trans app_mode to bes aob aud cfg
    aob_audio_cfg_e bes_aob_aud_cfg = AOB_AUD_CFG_MIN;

    switch (aud_cfg)
    {
        case NV_APP_EARBUDS_MONO:
            bes_aob_aud_cfg = AOB_AUD_CFG_TWS_MONO;
            break;
        case NV_APP_EARBUDS_STEREO_ONE_CIS:
            bes_aob_aud_cfg = AOB_AUD_CFG_TWS_STEREO_ONE_CIS;
            break;
        case NV_APP_EARBUDS_STEREO_TWO_CIS:
            bes_aob_aud_cfg = AOB_AUD_CFG_TWS_STEREO_TWO_CIS;
            break;
        case NV_APP_HEADSET_STEREO_ONE_CIS:
        case NV_APP_SPEAKER:
            bes_aob_aud_cfg = AOB_AUD_CFG_FREEMAN_STEREO_ONE_CIS;
            break;
        case NV_APP_HEADSET_STEREO_TWO_CIS:
            bes_aob_aud_cfg = AOB_AUD_CFG_FREEMAN_STEREO_TWO_CIS;
            break;
        case NV_APP_LEA_DISABLE_MODE:
            bt_export_disable_le_audio_feature_support();
        default:
            break;
    }

    bt_svc_lea_uc_server_core_init(bes_aob_aud_cfg);
}

void ble_audio_set_tws_nv_role(uint8_t role)
{
    bt_svc_lea_uc_server_set_tws_nv_role(role);
}

void ble_audio_update_tws_current_role(uint8_t role)
{
    bt_svc_lea_uc_server_update_tws_current_role(role);
}

void ble_audio_set_tws_local_ble_addr(uint8_t *addr)
{
    bt_svc_lea_uc_server_set_tws_local_ble_addr(addr);
}

void ble_audio_set_tws_peer_ble_addr(const uint8_t *addr)
{
    bt_svc_lea_uc_server_set_tws_peer_ble_addr(addr);
}

void ble_audio_set_bis_src_ble_addr(const uint8_t *addr)
{
    bt_svc_lea_uc_server_set_bis_src_ble_addr(addr);
}

uint8_t ble_audio_get_tws_nv_role(void)
{
    return bt_svc_lea_uc_server_get_tws_nv_role();
}

bool ble_audio_is_ux_mobile(void)
{
    return bt_svc_lea_uc_server_is_ux_mobile();
}

bool ble_audio_is_ux_master(void)
{
    return bt_svc_lea_uc_server_is_ux_master();
}

bool ble_audio_is_ux_slave(void)
{
    return bt_svc_lea_uc_server_is_ux_slave();
}

uint8_t ble_audio_earphone_info_get_bis_pa_lid(void)
{
    return bt_svc_lea_uc_server_info_get_bis_pa_lid();
}

AOB_BIS_GROUP_INFO_T *ble_audio_earphone_info_get_bis_group_info(void)
{
    return bt_svc_lea_uc_server_info_get_bis_group_info();
}

uint8_t ble_audio_get_mobile_connected_dev_lids(uint8_t con_lid[])
{
    return bt_svc_lea_uc_server_get_mobile_connected_dev_lids(con_lid);
}

uint8_t ble_audio_request_tws_current_role(void)
{
    return bt_svc_lea_uc_server_request_tws_current_role();
}

ble_bdaddr_t *ble_audio_get_mobile_address_by_lid(uint8_t con_lid)
{
    return bt_svc_lea_uc_server_get_mobile_address_by_lid(con_lid);
}

void ble_audio_core_evt_handle(ble_event_t *event)
{
    bt_svc_lea_uc_server_core_evt_handle(event);
}

void ble_audio_earphone_info_set_acc_bond_status(uint8_t conidx, uint8_t type, bool status)
{
    bt_svc_lea_uc_server_info_set_acc_bond_status(conidx, type, status);
}

AOB_SINGLE_CALL_INFO_T *ble_audio_earphone_info_find_call_info(uint8_t conidx, uint8_t call_id)
{
    return bt_svc_lea_uc_server_info_find_call_info(conidx, call_id);
}

AOB_CALL_ENV_INFO_T *ble_audio_earphone_info_get_call_env_info(uint8_t con_lid)
{
    return bt_svc_lea_uc_server_info_get_call_env_info(con_lid);
}

bool ble_audio_earphone_info_set_bearer_lid(uint8_t conidx, uint8_t call_id, uint8_t bearer_lid)
{
    return bt_svc_lea_uc_server_info_set_bearer_lid(conidx, call_id, bearer_lid);
}

void ble_audio_earphone_info_set_bis_stream_sink_pos_bf(uint32_t stream_pos_bf)
{
    bt_svc_lea_uc_server_info_set_bis_stream_sink_pos_bf(stream_pos_bf);
}

uint8_t ble_audio_earphone_info_bis_stream_pos_2_stream_lid(uint8_t stream_pos)
{
    return bt_svc_lea_uc_server_info_bis_stream_pos_2_stream_lid(stream_pos);
}

uint8_t ble_audio_get_mobile_sm_index_by_addr(ble_bdaddr_t *addr)
{
    return bt_svc_lea_uc_server_get_mobile_sm_index_by_addr(addr);
}

bool ble_audio_make_new_le_core_sm(uint8_t conidx, uint8_t *peer_bdaddr)
{
    return bt_svc_lea_uc_server_make_new_le_core_sm(conidx, peer_bdaddr);
}

AOB_SINGLE_CALL_INFO_T *ble_audio_earphone_info_find_call_info_by_uri(uint8_t conidx, uint8_t uri_len, const uint8_t *p_uri)
{
    return bt_svc_lea_uc_server_info_find_call_info_by_uri(conidx, uri_len, p_uri);
}

uint8_t ble_audio_earphoe_info_get_call_id_by_conidx_and_type(uint8_t conidx, AOB_CALL_STATE_E call_state)
{
    return bt_svc_lea_uc_server_info_get_call_id_by_conidx_and_type(conidx, call_state);
}

AOB_SINGLE_CALL_INFO_T *ble_audio_earphone_info_make_call_info(uint8_t conidx, uint8_t call_id, uint8_t uriLen)
{
    return bt_svc_lea_uc_server_info_make_call_info(conidx, call_id, uriLen);
}

uint8_t ble_audio_earphone_info_get_incoming_call_id_by_conidx(uint8_t conidx)
{
    return bt_svc_lea_uc_server_info_get_incoming_call_id_by_conidx(conidx);
}

uint8_t ble_audio_earphone_info_get_calling_call_id_by_conidx(uint8_t conidx)
{
    return bt_svc_lea_uc_server_info_get_calling_call_id_by_conidx(conidx);
}

aob_audio_cfg_e ble_audio_earphone_info_get_audido_cfg_select(void)
{
    return bt_svc_lea_uc_server_info_get_audido_cfg_select();
}

AOB_MOBILE_INFO_T *ble_audio_earphone_info_get_mobile_info(uint8_t conidx)
{
    return bt_svc_lea_uc_server_info_get_mobile_info(conidx);
}

void ble_audio_earphone_info_clear_call_info(uint8_t conidx, uint8_t call_id)
{
    bt_svc_lea_uc_server_info_clear_call_info(conidx, call_id);
}

uint8_t ble_audio_earphone_info_get_another_valid_call_id(uint8_t call_id, AOB_CALL_ENV_INFO_T *call_info)
{
    return bt_svc_lea_uc_server_info_get_another_valid_call_id(call_id, call_info);
}

uint8_t ble_audio_earphone_info_get_bis_grp_lid(void)
{
    return bt_svc_lea_uc_server_info_get_bis_grp_lid();
}

AOB_MEDIA_INFO_T * ble_audio_earphone_info_get_media_info(uint8_t con_lid)
{
    return bt_svc_lea_uc_server_info_get_media_info(con_lid);
}

void ble_audio_earphone_info_set_bis_src_lid(uint8_t src_lid)
{
    bt_svc_lea_uc_server_info_set_bis_src_lid(src_lid);
}

void ble_audio_earphone_info_set_bis_grp_lid(uint8_t grp_lid)
{
    bt_svc_lea_uc_server_info_set_bis_grp_lid(grp_lid);
}

void ble_audio_earphone_info_set_bis_stream_pos_bf(uint32_t stream_pos_bf)
{
    bt_svc_lea_uc_server_info_set_bis_stream_pos_bf(stream_pos_bf);
}

void ble_audio_earphone_info_set_bis_pa_lid(uint8_t pa_lid)
{
    bt_svc_lea_uc_server_info_set_bis_pa_lid(pa_lid);
}

void ble_audio_earphone_info_clear_bis_group_info(void)
{
    bt_svc_lea_uc_server_info_clear_bis_group_info();
}

bool ble_audio_earphone_info_get_vol_info(uint8_t con_lid, uint8_t *vol, bool *muted)
{
    return bt_svc_lea_uc_server_info_get_vol_info(con_lid, vol, muted);
}

bool ble_audio_earphone_info_set_vol_info(uint8_t con_lid, uint8_t vol, bool muted)
{
    return bt_svc_lea_uc_server_info_set_vol_info(con_lid, vol, muted);
}

void ble_audio_earphone_dump_conn_state(void)
{
    bt_svc_lea_uc_server_dump_core_status();
}

bool ble_audio_earphone_info_get_acc_bond_status(uint8_t conidx, uint8_t type)
{
    return bt_svc_lea_uc_server_info_get_acc_bond_status(conidx, type);
}

void ble_audio_mobile_req_disconnect(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_server_mobile_req_disconnect(addr);
}

uint8_t ble_audio_get_mobile_lid_by_pub_address(uint8_t *pub_addr)
{
    return bt_svc_lea_uc_server_get_mobile_lid_by_pub_address(pub_addr);
}

void ble_audio_mobile_disconnect_device(uint8_t conidx)
{
    bt_svc_lea_uc_server_mobile_disconnect_device(conidx);
}

void ble_audio_disconnect_all_connection(void)
{
    bt_svc_lea_uc_server_disconnect_all_connection();
}

uint8_t ble_audio_query_ble_mobile_by_address(ble_bdaddr_t *addr)
{
    return bt_svc_lea_uc_server_query_ble_mobile_by_address(addr);
}

#ifdef AOB_MOBILE_ENABLED
uint8_t ble_audio_get_active_conidx(void)
{
    return bt_svc_lea_uc_client_get_active_conidx();
}

bool ble_audio_mobile_conn_next_paired_dev(ble_bdaddr_t* bdaddr)
{
    return bt_svc_lea_uc_client_conn_next_paired_dev(bdaddr);
}

uint8_t* ble_audio_mobile_conn_get_connecting_dev(void)
{
    return bt_svc_lea_uc_client_connecting_dev();
}

bool ble_mobile_is_connect_failed(void)
{
    return bt_svc_lea_uc_client_is_connect_failed();
}

void ble_mobile_connect_failed(bool is_failed)
{
    return bt_svc_lea_uc_client_connect_failed(is_failed);
}

void ble_audio_mobile_start_connecting(ble_bdaddr_t *addr)
{
    bt_svc_lea_uc_client_start_connecting(addr, 0);
}

bool ble_audio_mobile_info_get(uint8_t conidx, AOB_MOBILE_PHONE_INFO_T *info)
{
    return bt_svc_lea_uc_client_info_get(conidx, info);
}

bool ble_audio_mobile_both_is_connected(void)
{
    return bt_svc_lea_uc_client_both_is_connected();
}

bool ble_audio_mobile_check_device_connected(uint8_t *p_addr)
{
    return bt_svc_lea_uc_client_check_device_connected(p_addr);
}

bool ble_audio_mobile_is_any_device_connected(void)
{
    return bt_svc_lea_uc_client_is_any_device_connected();
}

AOB_SINGLE_CALL_INFO_T *ble_audio_mobile_info_get_call_info_by_id(uint8_t bearer_lid, uint8_t call_id)
{
    return bt_svc_lea_uc_client_info_get_call_info_by_id(bearer_lid, call_id);
}

AOB_SINGLE_CALL_INFO_T *ble_audio_mobile_get_call_info_by_state(uint8_t media_lid, AOB_CALL_STATE_E state)
{
    return bt_svc_lea_uc_client_get_call_info_by_state(media_lid, state);
}

AOB_SINGLE_CALL_INFO_T *ble_audio_mobile_get_call_info_by_bearer_lid(uint8_t bearer_lid, uint8_t call_id)
{
    return bt_svc_lea_uc_client_get_call_info_by_bearer_lid(bearer_lid, call_id);
}

void ble_audio_mobile_info_clear_call_info(uint8_t bearer_lid, uint8_t call_id)
{
    bt_svc_lea_uc_client_info_clear_call_info(bearer_lid, call_id);
}

#endif

#ifdef __cplusplus
}
#endif
