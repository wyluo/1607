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
#ifdef BLE_HOST_SUPPORT

#include "bta_lea_api.h"

#include "bts_ble_api.h"
#include "bts_lea_api.h"

#ifdef BT_SVC_MODULE_LEA_ENABLED
#include "bt_svc_lea_uc_server_api.h"
#endif

#include "bthost_logger.h"

/*
 * ENVIRONMENT
*/
static struct
{
    bt_ble_bis_sink_evt_cbs_t p_cbs;
} bta_ble_api_env = {0};

/*
 * FUNCTIONS
*/
int bta_lea_gattc_delete_cache(const ble_bdaddr_t *addr, uint32_t svc_uuid)
{
    bts_lea_gattc_delete_cache(addr, svc_uuid);
    return 0;
}

int bta_lea_gattc_delete_all_cache(void)
{
    bts_lea_gattc_delete_all_cache();
    return 0;
}

void bta_lea_register_event_callback(bt_lea_evt_callback cb)
{
    bts_lea_event_callback_register(cb);
}

bool bta_lea_is_any_lea_device_connected(void)
{
#ifdef BT_SVC_MODULE_LEA_ENABLED
    return bt_svc_lea_uc_server_is_any_mobile_connnected();
#else
    return false;
#endif
}

bool bta_lea_is_lea_connected(const ble_bdaddr_t *addr)
{
#ifdef BT_SVC_MODULE_LEA_ENABLED
    return bt_svc_lea_uc_server_is_mobile_link_connected((ble_bdaddr_t *)addr);
#else
    return false;
#endif
}

uint8_t bta_lea_get_connected_dev_num(void)
{
#ifdef BT_SVC_MODULE_LEA_ENABLED
    uint8_t con_lids[BLE_AUDIO_CONNECTION_CNT];
    return bt_svc_lea_uc_server_get_mobile_connected_dev_lids(con_lids);
#else
    return 0;
#endif
}

int bta_lea_mcp_media_play(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_play(addr);
    return 0;
}

int bta_lea_mcp_media_pause(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_pause(addr);
    return 0;
}

int bta_lea_mcp_media_next_track(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_next(addr);
    return 0;
}

int bta_lea_mcp_media_prev_track(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_prev(addr);
    return 0;
}

int bta_lea_mcp_media_fast_fw(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_fast_fw(addr);
    return 0;
}

int bta_lea_mcp_media_fast_rw(const ble_bdaddr_t *addr)
{
    bts_lea_mcp_media_fast_rw(addr);
    return 0;
}

uint8_t bta_lea_mcp_get_media_state(const ble_bdaddr_t *addr)
{
    return bts_lea_mcp_get_media_state(addr);
}

int bta_lea_ccp_call_answer(const ble_bdaddr_t *addr, uint8_t call_id)
{
    bts_lea_ccp_accept_call(addr, call_id);
    return 0;
}

int bta_lea_ccp_call_terminate(const ble_bdaddr_t *addr, uint8_t call_id)
{
    bts_lea_ccp_terminate_call(addr, call_id);
    return 0;
}

int bta_lea_ccp_call_hold(const ble_bdaddr_t *addr, uint8_t call_id)
{
    bts_lea_ccp_hold_call(addr, call_id);
    return 0;
}

int bta_lea_ccp_call_retrieve(const ble_bdaddr_t *addr, uint8_t call_id)
{
    bts_lea_ccp_retrieve_call(addr, call_id);
    return 0;
}

int bta_lea_ccp_call_originate(const ble_bdaddr_t *addr, uint8_t *uri, uint8_t uri_len)
{
    bts_lea_ccp_originate_call(addr, uri, uri_len);
    return 0;
}

int bta_lea_ccp_call_join(const ble_bdaddr_t *addr, uint8_t *call_ids, uint8_t call_num)
{
    bts_lea_ccp_join_call(addr, call_ids, call_num);
    return 0;
}

uint8_t bta_lea_ccp_get_call_state(const ble_bdaddr_t *addr, bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX])
{
    return bts_lea_ccp_get_call_state(addr, calls);
}

int bta_lea_vcp_volume_mute(void)
{
    bts_lea_vcp_volume_mute();
    return 0;
}

int bta_lea_vcp_volume_unmute(void)
{
    bts_lea_vcp_volume_unmute();
    return 0;
}

int bta_lea_vcp_volume_up(const ble_bdaddr_t *addr)
{
    bts_lea_vcp_volume_up(addr);
    return 0;
}

int bta_lea_vcp_volume_down(const ble_bdaddr_t *addr)
{
    bts_lea_vcp_volume_down(addr);
    return 0;
}

int bta_lea_vcp_volume_set_abs(const ble_bdaddr_t *addr, uint8_t le_vol)
{
    bts_lea_vcp_volume_set_abs(addr, le_vol);
    return 0;
}

uint8_t bta_lea_vcp_convert_le_vol_to_local_vol(uint8_t le_vol)
{
    return bts_lea_vcp_convert_le_vol_to_local_vol(le_vol);
}

uint8_t bta_lea_vcp_get_real_time_volume(const ble_bdaddr_t *addr)
{
    return bts_lea_vcp_get_real_time_volume(addr);
}

uint8_t bta_lea_micp_get_mic_state(const ble_bdaddr_t *addr)
{
    return bts_lea_micp_get_mic_state(addr);
}

int bta_lea_micp_set_mute(uint8_t mute)
{
    bts_lea_micp_set_mute(mute);
    return 0;
}

int bta_lea_csip_get_rsi(bt_lea_rsi_t *rsi)
{
    bts_lea_csip_get_rsi(rsi);
    return 0;
}

int bta_lea_csip_set_sirk_encrypted(bool encrypted)
{
    bts_lea_csip_set_sirk_encrypted(encrypted);
    return 0;
}

int bta_lea_bap_set_codec_config(uint8_t ase_lid,
                                 const bt_lea_codec_id_t *codec_id,
                                 const bt_lea_qos_req_t *ntf_qos_req,
                                 const bt_lea_codec_cfg_t *ntf_codec_cfg)
{
    bts_lea_bap_ascs_set_codec_config(ase_lid, codec_id, ntf_qos_req, ntf_codec_cfg);
    return 0;
}

int bta_lea_bap_get_ase_info(uint8_t ase_lid, bt_lea_ascs_ase_t *ase_info)
{
    const bt_lea_ascs_ase_t *p_ase_info = bts_lea_get_ascs_ase_info(ase_lid);

    if (p_ase_info && ase_info)
    {
        *ase_info = *p_ase_info;
        return 0;
    }
    else
    {
        return -1;
    }
}

bt_lea_context_type_t bta_lea_get_curr_context_bf_by_ase_lid(uint8_t ase_lid)
{
    return bts_lea_get_curr_context_bf_by_ase_lid(ase_lid);
}

int bta_lea_enable_le_audio_feature(bool enable)
{
    bts_lea_enable_le_audio_feature(enable);
    return 0;
}

int bta_lea_allow_access_to_lea_services(const ble_bdaddr_t *addr)
{
    return bts_lea_allow_access_to_lea_services(addr);
}

int bta_lea_bis_set_sink_param(uint32_t select_loc_bf, const uint8_t *p_bcast_code,
                               bool enable_scan, bt_ble_bis_sink_evt_cbs_t *p_cbs)
{
    bts_lea_bis_sink_set_aud_location_bf(select_loc_bf);
    bts_lea_bis_sink_set_src_id_key(NULL, (uint8_t *)p_bcast_code);

    if (p_cbs == NULL)
    {
        return 0;
    }

    bta_ble_api_env.p_cbs = *p_cbs;

    if (enable_scan == false)
    {
        return 0;
    }

    bts_lea_bis_sink_start_param_t param =
    {
        .add_deleg_src = true,
        .evt_cbs = bta_ble_api_env.p_cbs,
    };

    bts_lea_bis_sink_start(&param);
    return 0;
}

int bta_lea_bis_enable_sink_scan(bool enable)
{
    if (enable == true)
    {
        if (bta_ble_api_env.p_cbs.bis_sink_scan_state_cb == NULL)
        {
            return -1;
        }

        bts_lea_bis_sink_start_param_t param =
        {
            .add_deleg_src = true,
            .evt_cbs = bta_ble_api_env.p_cbs,
        };

        bts_lea_bis_sink_start(&param);
    }
    else
    {
        bts_lea_bis_stop_scan();
    }

    return 0;
}

int bta_lea_bis_enable_bis_sync(bool enable, bool cancel, ble_bdaddr_t *p_src_addr,
                                uint8_t src_adv_sid, uint16_t sync_timeout_s)
{
    if (bta_ble_api_env.p_cbs.bis_sink_scan_state_cb == NULL)
    {
        return -1;
    }

    if (enable == true)
    {
        bts_lea_bis_scan_pa_sync_with_to(p_src_addr, src_adv_sid, sync_timeout_s);
    }
    else
    {
        if (cancel == true)
        {
            bts_lea_bis_scan_pa_sync_cancel();
        }

        bts_lea_bis_sink_stop();
        bts_lea_bis_scan_pa_sync_stop();
    }

    return 0;
}

int bta_lea_bis_scan_past_info_send(uint16_t sync_hdl)
{
    bts_lea_bis_scan_past_info_send(sync_hdl);

    return 0;
}

void bta_lea_adv_customer_data_prepare_cb_register(uint8_t (*cb)(uint8_t *data, uint8_t max_len))
{
    bts_lea_adv_customer_data_prepare_cb_register(cb);
}

int bta_lea_send_user_cfm(const ble_bdaddr_t *addr,
                          bt_lea_user_cfm_type_e type, const bt_lea_user_cfm_t *p_cfm)
{
    uint8_t conidx = bts_ble_get_conidx_by_addr(addr);
    return bts_lea_send_user_confirm(conidx, type, p_cfm);
}

int bta_lea_set_device_config(const bt_lea_dev_cfg_t *p_cfg)
{
    return bts_lea_set_device_config(p_cfg);
}
#endif
