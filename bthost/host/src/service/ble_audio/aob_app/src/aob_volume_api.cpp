/**
 * @file aob_volume_api.cpp
 * @author BES AI team
 * @version 0.1
 * @date 2021-06-30
 *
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
/**
 ****************************************************************************************
 * @addtogroup AOB_APP
 * @{
 ****************************************************************************************
 */

/*****************************header include********************************/
#include "bthost_logger.h"

#include "bluetooth_bt_api.h"
#include "app_bt_stream.h"
#include "audioflinger.h"
#include "os_porting.h"
#include "nvrecord_ble.h"
#include "audio_player_adapter.h"
#include "app_gaf_custom_api.h"
#include "app_gaf_define.h"
#include "ble_audio_core_api.h"
#include "app_audio_active_device_manager.h"
#include "ble_audio_earphone_info.h"

#include "ble_tws.h"
#include "app_ble.h"
#include "app_arc_vcs_msg.h"

#include "aob_conn_api.h"
#include "aob_volume_api.h"

#include "bts_bt_api.h"

#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_bt_common_define.h"
#include "bts_tws_types.h"
#include "bts_tws_api.h"
#include "bts_core_if.h"
#endif /* BT_SVC_MODULE_TWS_ENABLED */

/************************private macro defination***************************/

/************************private type defination****************************/

/**********************private function declaration*************************/

/************************private variable defination************************/
static const BLE_AUD_CORE_EVT_CB_T *p_volume_cb = NULL;
static app_gaf_arc_vcs_volume_ind_t g_volume_ind;
static app_gaf_arc_vocs_offset_ind_t g_volume_offset_ind;

/****************************function defination****************************/
app_gaf_arc_vcs_volume_ind_t *aob_volume_info_get(void)
{
    return &g_volume_ind;
}

static void aob_vol_control_loop_all(uint8_t opcode, uint8_t val)
{
    uint8_t con_lid = 0;

    for (con_lid = 0; con_lid < AOB_COMMON_MOBILE_CONNECTION_MAX; con_lid++)
    {
        if (app_ble_is_connection_on(con_lid))
        {
            app_arc_vcs_control_by_con_lid(con_lid, opcode, val, false, false);
        }
    }
}

void aob_vol_recv_sync_vol_info(const uint8_t *p_buffer)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    const TWS_VOLUME_SYNC_INFO_T_V2 *volume_info = NULL;
    ble_bdaddr_t ble_addr = {{0}};
    uint8_t con_lid = INVALID_BLE_CONIDX;

    volume_info = (TWS_VOLUME_SYNC_INFO_T_V2 *)p_buffer;

    memcpy(ble_addr.addr, volume_info->remote.address, sizeof(ble_addr.addr));

    con_lid = app_ble_get_conidx_from_addr(&ble_addr);

    LOG_I("%s d(%d): le_vol %d mute %d", __func__, con_lid,
          volume_info->lea_vol_level, volume_info->lea_mute_status);

    if (con_lid != INVALID_BLE_CONIDX)
    {
        // Received should not ntf to mobile, just wait mobile set volume
        app_arc_vcs_control_by_con_lid(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS,
                                       volume_info->lea_vol_level, false, true);
    }
#endif
}

#ifdef BT_SVC_MODULE_TWS_ENABLED
static void aob_vol_sync_lea_volume_info(uint8_t con_lid, uint8_t le_vol, bool mute)
{
    ble_bdaddr_t ble_addr = {{0}};

    if (app_ble_is_connection_on(con_lid) == false)
    {
        return;
    }

    if (bts_tws_if_is_tws_link_connected())
    {
        TWS_VOLUME_SYNC_INFO_T_V2 volume_info = {0};

        volume_info.is_lea_vol = true;

        app_ble_get_peer_solved_addr(con_lid, &ble_addr);

        memcpy(volume_info.remote.address, ble_addr.addr, sizeof(ble_addr.addr));

        volume_info.lea_vol_level = le_vol;
        volume_info.lea_mute_status = mute;

        tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_VOLUME_INFO, (uint8_t*)&volume_info, sizeof(volume_info));
    }
}
#endif /* BT_SVC_MODULE_TWS_ENABLED */

void aob_vol_mute(void)
{
    aob_vol_control_loop_all(GAF_ARC_VC_OPCODE_VOL_MUTE, 0);
}

void aob_vol_unmute(void)
{
    aob_vol_control_loop_all(GAF_ARC_VC_OPCODE_VOL_UNMUTE, 0);
}

void aob_vol_up(uint8_t con_lid)
{
    uint8_t le_vol = aob_vol_get_real_time_volume(con_lid);
    uint8_t bt_vol = aob_convert_le_vol_to_local_vol(le_vol);
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    uint8_t max_vol = bts_bt_get_max_dac_volume_level();

    if (min_vol == bt_vol)
    {
        app_arc_vcs_control_by_con_lid(con_lid, GAF_ARC_VC_OPCODE_VOL_UNMUTE, le_vol, false, false);
    }

    bt_vol = bt_vol >= max_vol ? max_vol : bt_vol + 1;
    le_vol = aob_convert_local_vol_to_le_vol(bt_vol);

    aob_vol_set_abs(con_lid, le_vol);
}

void aob_vol_down(uint8_t con_lid)
{
    uint8_t le_vol = aob_vol_get_real_time_volume(con_lid);
    uint8_t bt_vol = aob_convert_le_vol_to_local_vol(le_vol);
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();

    bt_vol = bt_vol <= min_vol ? min_vol : bt_vol - 1;

    le_vol = aob_convert_local_vol_to_le_vol(bt_vol);

    aob_vol_set_abs(con_lid, le_vol);
}

void aob_vol_set_abs(uint8_t con_lid, uint8_t le_vol)
{
#ifdef BT_SVC_MODULE_TWS_ENABLED
    aob_vol_sync_lea_volume_info(con_lid, le_vol, false);
#endif /* BT_SVC_MODULE_TWS_ENABLED */

    app_arc_vcs_control_by_con_lid(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS, le_vol, false, false);
}

void aob_vol_set_and_notify_abs_volume(uint8_t con_lid, uint8_t le_vol)
{
    app_arc_vcs_update_info_req_by_con_lid(con_lid, APP_ARC_VC_UPDATE_VOL_BIT, 0, false);
    app_arc_vcs_control_by_con_lid(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS, le_vol, true, false);
}

void aob_vol_set_volume_offset(uint8_t output_lid, uint32_t value)
{
#if (APP_GAF_VOCS_ENABLE)
    app_arc_vocs_set(output_lid, GAF_ARC_VOC_SET_TYPE_OFFSET, value);
#endif
}

void aob_vol_set_audio_location(uint8_t output_lid, uint32_t value)
{
#if (APP_GAF_VOCS_ENABLE)
    app_arc_vocs_set(output_lid, GAF_ARC_VOC_SET_TYPE_LOCATION, value);
#endif
}

void aob_vol_set_output_description(uint8_t output_lid, uint8_t *p_val, uint8_t val_len)
{
#if (APP_GAF_VOCS_ENABLE)
    app_arc_vocs_set_desc(output_lid, p_val, val_len);
#endif
}

uint8_t aob_convert_local_vol_to_le_vol(uint8_t bt_vol)
{
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    uint8_t max_vol = bts_bt_get_max_dac_volume_level();
    return co_range_value_map(bt_vol, min_vol, max_vol, 0, MAX_AOB_VOL);
}

uint8_t aob_convert_le_vol_to_local_vol(uint8_t le_vol)
{
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    uint8_t max_vol = bts_bt_get_max_dac_volume_level();
    return co_range_value_map(le_vol, 0, MAX_AOB_VOL, min_vol, max_vol);
}

void aob_vol_update_volume_info(uint8_t con_lid, uint8_t vol, bool muted)
{
    ble_bdaddr_t remote_addr = {{0}};

    /// TODO: If set vol caller is tws sync, con_lid is invalid,
    /// so we need active device but this is not the best way,
    /// tws sync with addr is the most suitable method
    if (BT_DEVICE_INVALID_ID == con_lid)
    {
        con_lid = app_audio_adm_get_le_audio_active_device();

        if (BT_DEVICE_INVALID_ID == con_lid)
        {
            LOG_D("%s no active device to set vol, use default!", __func__);
            con_lid = 0;
        }
    }

    /// Check if vol set into global value success
    bool status = ble_audio_earphone_info_set_vol_info(con_lid, vol, muted);

    if (!status)
    {
        LOG_D("%s connection is not configued before vol is changed", __func__);
        return;
    }

    app_ble_get_peer_solved_addr(con_lid, &remote_addr);
    if (!nv_record_ble_write_volume_via_bdaddr(remote_addr.addr, vol))
    {
        LOG_D("%s peer solved addr null, nv vol invalid!", __func__);
        AOB_MOBILE_INFO_T *p_info = ble_audio_earphone_info_get_mobile_info(con_lid);
        if (p_info)
        {
            /// Before this turn to false, get vol from @see ble_audio_earphone_info_get_vol_info
            p_info->nv_vol_invalid = true;
        }
        else
        {
            LOG_D("%s cann not get mobile %d info!", __func__, con_lid);
        }
    }
}

static void aob_vol_update_volume_status_local(uint8_t con_lid, uint8_t volume, bool mute)
{
    aob_vol_update_volume_info(con_lid, volume, mute);

    app_arc_vcs_update_info_req_by_con_lid(con_lid, APP_ARC_VC_UPDATE_VOL_MUTE_MASK,
                                           volume, mute);
}

static void aob_volume_offset_status_handler(void)
{
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();
    int16_t leVol = g_volume_ind.mute ? min_vol : (g_volume_ind.volume + g_volume_offset_ind.offset);

    if (leVol > MAX_AOB_VOL)
    {
        leVol = MAX_AOB_VOL;
    }

    if (leVol < MIN_AOB_VOL)
    {
        leVol = MIN_AOB_VOL;
    }

    aob_vol_update_volume_info(INVALID_BLE_CONIDX, leVol, g_volume_ind.mute);
}

static void aob_vocs_offset_changed_cb(int16_t offset, uint8_t output_lid)
{
    g_volume_offset_ind.offset = offset;

    aob_volume_offset_status_handler();

    if (NULL != p_volume_cb)
    {
        p_volume_cb->ble_vocs_offset_changed_cb(offset, output_lid);
    }
}

static void aob_vocs_bond_data_changed_cb(uint8_t output_lid, uint8_t cli_cfg_bf)
{
    DEBUG_VERBOSE(2, " %s app_arc vocs bond_data_ind output_lid= %d, cli_cfg_bf = %02x",
          __func__, output_lid, cli_cfg_bf);

    if (NULL != p_volume_cb)
    {
        p_volume_cb->ble_vocs_bond_data_changed_cb(output_lid, cli_cfg_bf);
    }
}

uint8_t aob_vol_get_default_le_volume(void)
{
#ifdef CODEC_DAC_A2DP_VOLUME_128_LEVEL
    uint8_t default_vol = aob_convert_local_vol_to_le_vol(AUDIO_A2DP_OUTPUT_VOLUME_DEFAULT);
#else
    uint8_t default_vol = aob_convert_local_vol_to_le_vol(hal_codec_get_default_dac_volume_index());
#endif

    return default_vol;
}

uint8_t aob_vol_get_real_time_volume(uint8_t con_lid)
{
    ble_bdaddr_t remote_addr = {{0}};
    bool muted = false;

    uint8_t default_vol = aob_vol_get_default_le_volume();
    uint8_t leVol = default_vol;

    ble_audio_earphone_info_get_vol_info(con_lid, &leVol, &muted);
    uint8_t min_vol = bts_bt_get_min_dac_volume_level();

    if (muted)
    {
        LOG_W("%s,muted:%d", __func__, muted);
        return min_vol;
    }

    bool nv_invalid = false;
    AOB_MOBILE_INFO_T *mobile_info = ble_audio_earphone_info_get_mobile_info(con_lid);
    if (mobile_info)
    {
        nv_invalid = mobile_info->nv_vol_invalid;
    }
    if (!nv_invalid)
    {
        if (true == app_ble_get_peer_solved_addr(con_lid, &remote_addr))
        {
            nv_record_ble_read_volume_via_bdaddr((uint8_t *)remote_addr.addr, &leVol);
        }
        else
        {
            LOG_D("%s: null address", __func__);
            return default_vol;
        }
    }

    app_arc_vcs_update_info_req_by_con_lid(con_lid, APP_ARC_VC_UPDATE_VOL_BIT, leVol, false);

    LOG_I("%s vol:%d, dft vol:%d", __func__, leVol, default_vol);

    return leVol;
}

void aob_vol_send_volume_state_notification(void)
{
    LOG_I("%s",__func__);
    uint8_t con_lid = 0;

    for (con_lid = 0; con_lid < AOB_COMMON_MOBILE_CONNECTION_MAX; con_lid++)
    {
        if (app_ble_is_connection_on(con_lid))
        {
            /// TODO:Get upper value and use upper provided info first
#if 0
            if (aob_vcs_get_notify_info_upper_cb)
            {
                aob_vcs_get_notify_info_upper_cb(con_lid, &volume, &mute, &change_cnt);
                app_arc_vcs_notify_local_info(con_lid, APP_ARC_VC_UPDATE_VOL_MUTE_CHG_CNT_MASK, volume, mute);
            }
            else
#endif
            {
                app_arc_vcs_notify_current_info(con_lid);
            }
        }
    }
}

static void aob_vol_changed_cb(uint8_t con_lid, uint8_t volume, uint8_t mute,
                               uint8_t change_counter, bool is_local)
{
    LOG_I("%s con_lid %d, volume %d, mute %d, is_local %d", __func__, con_lid, volume, mute, is_local);

    g_volume_ind.volume = volume;
    g_volume_ind.mute = mute;

    aob_vol_update_volume_status_local(con_lid, volume, mute);

    if ((NULL != p_volume_cb) && (NULL != p_volume_cb->ble_vol_changed))
    {
        p_volume_cb->ble_vol_changed(con_lid, volume, mute, change_counter, is_local);
    }
}

static void aob_vol_vcs_bond_data_changed_cb(uint8_t con_lid, uint8_t char_type, uint8_t cfg_bf)
{
    if ((NULL != p_volume_cb) &&
            (NULL != p_volume_cb->ble_vcp_vcs_cccd_changed_cb))
    {
        p_volume_cb->ble_vcp_vcs_cccd_changed_cb(con_lid, char_type, (bool)cfg_bf);
    }
}

static void aob_vol_vcs_read_volume_state_cb(uint8_t con_lid, uint32_t token,
                                             uint8_t volume, uint8_t mute, uint8_t change_cnt)
{
    /// TODO:Get upper value and use upper provided info first to update before send rsp to peer
#if 0
    if (aob_vcs_get_info_upper_cb)
    {
        aob_vcs_get_info_upper_cb(con_lid, &volume, &mute, &change_cnt);
        app_arc_vcs_update_local_info(con_lid, APP_ARC_VC_UPDATE_VOL_MUTE_MASK, volume, mute);
    }
#endif

    LOG_I("%s d(%d) vol:%d mute:%d chg_cnt:%d", __func__, con_lid, volume, mute, change_cnt);

    app_arc_vcs_vol_state_read_upper_cfm(con_lid, token);
}

static const vol_event_handler_t vol_event_cb =
{
    .vol_changed_cb = aob_vol_changed_cb,
    .vcs_bond_data_changed_cb = aob_vol_vcs_bond_data_changed_cb,
    .vcs_read_volume_state_cb = aob_vol_vcs_read_volume_state_cb,
    .vocs_offset_changed_cb = aob_vocs_offset_changed_cb,
    .vocs_bond_data_changed_cb = aob_vocs_bond_data_changed_cb,
};

void aob_vol_api_init(void)
{
    p_volume_cb = aob_conn_get_core_evt_cb();
    aob_mgr_gaf_vol_evt_handler_register(&vol_event_cb);
}

#ifdef AOB_MOBILE_ENABLED

/****************************for client(mobile)*****************************/
/*********************external function declaration*************************/

/************************private macro defination***************************/

/************************private type defination****************************/

/**********************private function declaration*************************/

/************************private variable defination************************/

/****************************function defination****************************/
static void aob_mobile_vol_stream_volumeset_handler(int8_t vol)
{
    uint32_t ret;
    uint8_t old_vol;
    uint8_t target_vol = (uint8_t)vol;

    ret = af_stream_get_vol(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &old_vol, true);
    if (ret != 0)
    {
        LOG_I("[%s] get_capture_vol error", __FUNCTION__);
        return;
    }

    if (old_vol != target_vol)
    {
        af_stream_set_vol(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, target_vol);
    }
}

void aob_mobile_vol_mute(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_MUTE, 0);
}

void aob_mobile_vol_unmute(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_UNMUTE, 0);
}

void aob_mobile_vol_up(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_UP, 0);
}

void aob_mobile_vol_down(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_DOWN, 0);
}

void aob_mobile_vol_up_unmute(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_UP_UNMUTE, 0);
}

void aob_mobile_vol_down_unmute(uint8_t con_lid)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_DOWN_UNMUTE, 0);
}

void aob_mobile_vol_set_abs(uint8_t con_lid, uint8_t local_vol)
{
    uint8_t le_vol = aob_convert_local_vol_to_le_vol(local_vol);
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS, le_vol);
}

void aob_mobile_vol_set_abs_le_vol(uint8_t con_lid, uint8_t le_vol)
{
    app_arc_vcc_control(con_lid, GAF_ARC_VC_OPCODE_VOL_SET_ABS, le_vol);
}

// Volume offset control api
void aob_mobile_vol_set_volume_offset(uint8_t con_lid, uint8_t output_lid, int16_t value)
{
    app_arc_vocc_control(con_lid, output_lid, GAF_ARC_VOC_SET_TYPE_OFFSET, value);
}

void aob_mobile_vocc_read(uint8_t con_lid, uint8_t output_lid, uint8_t char_type)
{
    app_arc_vocc_read(con_lid, output_lid, char_type);
}

void aob_mobile_vol_set_audio_location(uint8_t con_lid, uint8_t output_lid, int16_t value)
{
    app_arc_vocc_control(con_lid, output_lid, GAF_ARC_VOC_SET_TYPE_LOCATION, value);
}

void aob_mobile_aic_set_input_gain(uint8_t con_lid, uint8_t input_lid, int16_t gain)
{
    app_arc_aicc_control(con_lid, input_lid, GAF_ARC_AIC_OPCODE_SET_GAIN, gain);
}

void aob_mobile_aic_set_input_mute(uint8_t con_lid, uint8_t input_lid, bool mute)
{
    app_arc_aicc_control(con_lid, input_lid, mute ?
                         GAF_ARC_AIC_OPCODE_MUTE : GAF_ARC_AIC_OPCODE_UNMUTE, 0);
}

void aob_mobile_aic_set_input_gain_mode(uint8_t con_lid, uint8_t input_lid, bool auto_mode)
{
    app_arc_aicc_control(con_lid, input_lid, auto_mode ?
                         GAF_ARC_AIC_OPCODE_SET_AUTO_MODE : GAF_ARC_AIC_OPCODE_SET_MANUAL_MODE, 0);
}

void aob_mobile_aic_read_input_char(uint8_t con_lid, uint8_t input_lid, uint8_t char_type)
{
    app_arc_aicc_read(con_lid, input_lid, char_type);
}

void aob_mobile_mic_read_char(uint8_t con_lid, uint8_t input_lid, uint8_t char_type)
{
    app_arc_aicc_read(con_lid, input_lid, char_type);
}

static void aob_mobile_vol_changed_cb(uint8_t con_lid, uint8_t volume, uint8_t mute, uint8_t change_counter, bool is_local)
{
    int8_t vol = 0;

    if (mute)
    {
        vol = bts_bt_get_min_dac_volume_level();
    }
    else
    {
        vol = aob_convert_le_vol_to_local_vol(volume);
    }
    LOG_I("%s con_lid %d,volume:%d vol %d", __func__, con_lid, volume, vol);
    aob_mobile_vol_stream_volumeset_handler(vol);
}

static void aob_mobile_vocc_offset_changed_cb(uint8_t con_lid, int16_t value, uint8_t output_lid)
{
    // TODO:handle it.
    LOG_I("%s con_lid %d, value %d", __func__, con_lid, value);
}

static void aob_mobile_vocc_bond_data_changed_cb(uint8_t con_lid, uint8_t output_lid)
{
    DEBUG_VERBOSE(2, " %s app_arc vocc bond_data_ind con_lid = %d, output_id = %04x",
          __func__, con_lid, output_lid);
}

static const vol_event_handler_t vol_mobile_event_cb =
{
    .vol_changed_cb = aob_mobile_vol_changed_cb,
    .vocc_offset_changed_cb = aob_mobile_vocc_offset_changed_cb,
    .vocc_bond_data_changed_cb = aob_mobile_vocc_bond_data_changed_cb,
};

void aob_vol_mobile_api_init(void)
{
    aob_mgr_gaf_mobile_vol_evt_handler_register(&vol_mobile_event_cb);
}
#endif

/// @} AOB_APP
