/***************************************************************************
 *
 * Copyright 2015-2023BES.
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
#if defined(BT_SVC_MODULE_BT_ENABLED)
#include <stdio.h>
#include <stdlib.h>
#include "string.h"
#include "cmsis_os.h"
#include "besux_cfg.h"
#include "app_bt.h"

#ifdef BT_MAP_SUPPORT
#include "app_map.h"
#include "map_service.h"
#endif

#if defined(BT_HID_DEVICE)
#include "app_hid_device.h"
#include "hid_api.h"
#endif

#ifdef BES_OTA
#include "ota_control.h"
#include "ota_spp.h"
#endif

#ifdef __AI_VOICE__
#include "app_ai_if.h"
#include "app_ai_tws.h"
#include "app_ai_manager_api.h"
#include "ai_thread.h"

#ifdef BISTO_ENABLED
#include "gsound_custom.h"
#include "gsound_custom_tws.h"
#endif

#ifdef __GMA_VOICE__
#include "gma_crypto.h"
#endif

#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif
#endif

#ifdef __BT_SYNC__
#include "app_bt_sync.h"
#endif

#ifndef BTH_SUBSYS_ONLY
#include "a2dp_decoder.h"
#include "audio_trigger_a2dp.h"
#include "audio_trigger_checker.h"
#include "audio_process_sync.h"
#include "app_tws_ibrt_audio_sync.h"
#include "app_bt_media_manager.h"
#include "audio_prompt_sbc.h"
#endif

#ifdef MULTI_DMA_TC
#include "audioflinger.h"
#endif

#ifdef IOS_IAP2_BLUETOOTH
#include "adapter_common_type.h"
#include "iap2_link_adapter.h"
#include "accessory_authen.h"
#include "accessory_ident.h"
#include "ext_accessory.h"
#endif

#ifndef __INTERACTION__
uint8_t g_findme_fadein_vol = 0;
#endif

const struct btservice_cfg_t btservice_cfg = {
#ifdef BT_HFP_SUPPORT
    .ux_hfp_support = true,
#else
    .ux_hfp_support = false,
#endif

#ifdef BT_MAP_SUPPORT
    .ux_map_support = true,
#else
    .ux_map_support = false,
#endif

#if defined(BT_HID_HOST) || defined(BT_HID_DEVICE)
    .ux_hid_support = true,
#else
    .ux_hid_support = false,
#endif

#ifdef BT_DIP_SUPPORT
    .ux_dip_support = true,
#else
    .ux_dip_support = false,
#endif

#ifdef IBRT_UI_MASTER_ON_TWS_DISCONNECTED
    .ux_set_master_on_tws_disconnected = true,
#else
    .ux_set_master_on_tws_disconnected = false,
#endif

#ifdef TWS_RS_BY_BTC
    .ux_tws_rs_by_btc_support = true,
#else
    .ux_tws_rs_by_btc_support = false,
#endif

#ifdef TWS_RS_WITHOUT_MOBILE
    .ux_tws_rs_without_mobile = true,
#else
    .ux_tws_rs_without_mobile = false,
#endif

#ifdef IBRT_RIGHT_MASTER
    .ux_set_right_is_master = true,
#else
    .ux_set_right_is_master = false,
#endif

#ifdef USE_SAFE_DISCONNECT
    .ux_use_safe_disconnect = true,
#else
    .ux_use_safe_disconnect = false,
#endif

#ifdef CODEC_ERROR_HANDLING
    .ux_codec_error_handling = true,
#else
    .ux_codec_error_handling = false,
#endif

#ifdef BES_OTA
    .ux_bes_ota_support = true,
#else
    .ux_bes_ota_support = false,
#endif

#ifdef __GMA_VOICE__
    .ux_gam_voice_support = true,
#else
    .ux_gam_voice_support = false,
#endif

#ifdef __INTERACTION__
    .ux_interaction_support = true,
#else
    .ux_interaction_support = false,
#endif

#ifdef PROMPT_SELF_MANAGEMENT
    .ux_prompt_self_mgr_support = true,
#else
    .ux_prompt_self_mgr_support = false,
#endif

#ifdef MEDIA_PLAYER_SUPPORT
    .ux_media_player_support = true,
#else
    .ux_media_player_support = false,
#endif

#ifdef __BT_SYNC__
    .ux_bt_sync_support = true,
#else
    .ux_bt_sync_support = false,
#endif

#ifdef CTKD_ENABLE
    .ux_ble_ctkd_support = true,
#else
    .ux_ble_ctkd_support = false,
#endif

#ifdef SUPPORT_GLASSES_PROJECT
    .ux_glasses_project_support = true,
#else
    .ux_glasses_project_support = false,
#endif

#ifdef BISTO_ENABLED
    .ux_bisto_support = true,
#else
    .ux_bisto_support = false,
#endif

#ifdef __AI_VOICE__
    .ux_ai_voice_support = true,
#else
    .ux_ai_voice_support = false,
#endif

#ifdef BT_A2DP_SUPPORT
    .ux_a2dp_support = true,
#else
    .ux_a2dp_support = false,
#endif

#ifdef MULTI_DMA_TC
    .ux_muti_dma_tc_support = true,
#else
    .ux_muti_dma_tc_support = false,
#endif

#ifdef BTH_SUBSYS_ONLY
    .ux_bth_subsys_only_support = true,
#else
    .ux_bth_subsys_only_support = false,
#endif

#ifdef SUPPORT_SIRI
    .ux_hf_siri_support = true,
#else
    .ux_hf_siri_support = false,
#endif
#ifdef IBRT_SEARCH_UI
    .is_search_ui = true,
#else
    .is_search_ui = false,
#endif
};

#ifndef BTH_SUBSYS_ONLY
extern void app_bt_stream_ibrt_set_trigger_time(uint8_t device_id, APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *sync_trigger);
extern int bt_sco_chain_set_master_role(bool is_master);
#endif

/**
 * bt hfp to ux
 */

int btservice_hfp_siri_voice(bool en)
{
#ifdef SUPPORT_SIRI
    return bta_hfp_enable_siri_voice(en);
#else
    return 0;
#endif
}

bool btservice_hfp_is_sco_active(void)
{
#ifdef BT_HFP_SUPPORT
    return btapp_hfp_is_sco_active();
#else
    return false;
#endif
}

bt_hfp_chan_state_t btservice_get_hf_chan_state(btif_hf_channel_t* chan_h)
{
#ifdef BT_HFP_SUPPORT
    return btif_get_hf_chan_state(chan_h);
#else
    return BT_HFP_CHAN_STATE_CLOSED;
#endif
}

void btservice_register_sco_link(uint8_t device_id, bt_bdaddr_t *remote)
{
#ifdef BT_HFP_SUPPORT
    app_ibrt_register_sco_link(device_id, remote);
#endif
}

uint32_t btservice_restore_hfp_app_ctx(const bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_restore_hfp_app_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_save_hfp_app_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_save_hfp_app_ctx(remote, buf, buf_len);
#else
    return 0;
#endif
}

bool btservice_is_sco_connected(uint8_t device_id)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_is_sco_connected(device_id);
#else
    return false;
#endif
}

void btservice_send_call_hold_request(uint8_t device_id, btif_hf_hold_call_t action)
{
#ifdef BT_HFP_SUPPORT
    app_hfp_send_call_hold_request(device_id, action);
#endif
}

uint8_t btservice_get_call_setup(void)
{
#ifdef BT_HFP_SUPPORT
    return btapp_hfp_get_call_setup();
#else
    return 0;
#endif
}

bt_status_t btservice_force_disconnect_hfp_profile(uint8_t device_id,uint8_t reason)
{
#ifdef BT_HFP_SUPPORT
    return app_hfp_force_disconnect(device_id, reason);
#else
    return BT_STS_FAILED;
#endif
}

uint32_t btservice_hfp_profile_restore_ctx(const bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_HFP_SUPPORT
    return btif_hfp_profile_restore_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

bt_status_t btservice_hf_sync_conn_audio_connected(hfp_sco_codec_t codec,uint16_t sco_conhdl)
{
#ifdef BT_HFP_SUPPORT
   return btif_hf_sync_conn_audio_connected(codec, sco_conhdl);
#else
    return BT_STS_FAILED;
#endif
}

bt_status_t btservice_hf_sync_conn_audio_disconnected(uint16_t sco_conhdl)
{
#ifdef BT_HFP_SUPPORT
    return btif_hf_sync_conn_audio_disconnected(sco_conhdl);
#else
    return BT_STS_FAILED;
#endif
}

bool btservice_hfp_is_profile_initiator(const bt_bdaddr_t* remote)
{
#ifdef BT_HFP_SUPPORT
    return btif_hfp_is_profile_initiator(remote);
#else
    return false;
#endif
}

uint8_t btservice_hf_get_negotiated_codec(btif_hf_channel_t* chan_h)
{
#ifdef BT_HFP_SUPPORT
    return (uint8_t)btif_hf_get_negotiated_codec(chan_h);
#else
    return 0;
#endif
}

void btservice_receive_peer_sco_codec_info(const void* remote, uint8_t codec)
{
#ifdef BT_HFP_SUPPORT
    btif_hf_receive_peer_sco_codec_info(remote, codec);
#endif
}

int btservice_hfp_ibrt_service_connected_mock(uint8_t device_id)
{
#ifdef BT_HFP_SUPPORT
    return hfp_ibrt_service_connected_mock(device_id);
#else
    return 0;
#endif
}

void btservice_hfp_update_local_volume(int id, uint8_t localVol)
{
#ifdef BT_HFP_SUPPORT
    hfp_update_local_volume(id, localVol);
#endif
}

int btservice_sync_get_hfp_status(uint8_t device_id,ibrt_hfp_status_t *hfp_status)
{
#ifdef BT_HFP_SUPPORT
    return hfp_ibrt_sync_get_status(device_id, hfp_status);
#else
    return 0;
#endif
}

int btservice_sync_set_hfp_status(uint8_t device_id,ibrt_hfp_status_t *hfp_status)
{
#ifdef BT_HFP_SUPPORT
    return hfp_ibrt_sync_set_status(device_id, hfp_status);
#else
    return 0;
#endif
}

uint32_t btservice_hfp_profile_save_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_HFP_SUPPORT
    return btif_hfp_profile_save_ctx(remote, buf, buf_len);
#else
    return 0;
#endif
}

/**
 * bt map to ux
 */

uint32_t btservice_map_profile_save_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_MAP_SUPPORT
    return btif_map_profile_save_ctx(remote, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_save_map_app_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_MAP_SUPPORT
    return app_bt_save_map_app_ctx(remote, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_map_profile_restore_ctx(const bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_MAP_SUPPORT
    return btif_map_profile_restore_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_restore_map_app_ctx(bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_MAP_SUPPORT
    return app_bt_restore_map_app_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

/**
 * bt hid to ux
 */

uint32_t btservice_hid_profile_save_ctx(btif_remote_device_t *rem_dev, uint8_t *buf, uint32_t buf_len)
{
#if defined(BT_HID_DEVICE)
    return btif_hid_profile_save_ctx(rem_dev, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_save_hid_app_ctx(btif_remote_device_t *rem_dev, uint8_t *buf, uint32_t buf_len)
{
#if defined(BT_HID_DEVICE)
    return app_bt_save_hid_app_ctx(rem_dev, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_hid_profile_restore_ctx(bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#if defined(BT_HID_DEVICE)
    return btif_hid_profile_restore_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_restore_hid_app_ctx(bt_bdaddr_t *bdaddr_p, uint8_t *buf, uint32_t buf_len)
{
#if defined(BT_HID_DEVICE)
    return app_bt_restore_hid_app_ctx(bdaddr_p, buf, buf_len);
#else
    return 0;
#endif
}

bt_status_t btservice_hid_device_profile_connect(const bt_bdaddr_t *remote, int capture)
{
#if defined(BT_HID_DEVICE)
    return app_hid_device_profile_connect(remote, capture);
#else
    return BT_STS_FAILED;
#endif
}

bt_status_t btservice_hid_device_profile_disconnect(const bt_bdaddr_t *remote)
{
#if defined(BT_HID_DEVICE)
    return app_hid_device_profile_disconnect(remote);
#else
    return BT_STS_FAILED;
#endif
}


/**
 * bt dip to ux
 */

btservice_dip_pnp_info_t* btservice_dip_get_device_info(bt_bdaddr_t *remote)
{
#ifdef BT_DIP_SUPPORT
    return (btservice_dip_pnp_info_t*)btif_dip_get_device_info(remote);
#else
    return NULL;
#endif
}

void btservice_dip_sync_init(void)
{
#if defined(BT_DIP_SUPPORT) && defined(BT_SVC_MODULE_IBRT_ENABLED)
    app_dip_sync_init();
#endif
}

/**
 * ota to ux
 */

void btservice_set_ota_role_switch_initiator(bool is_initiate)
{
#ifdef BES_OTA
    app_set_ota_role_switch_initiator(is_initiate);
#endif
}

void btservice_ota_send_role_switch_req(void)
{
#ifdef BES_OTA
    bes_ota_send_role_switch_req();
#endif
}

uint8_t btservice_get_bes_ota_state(void)
{
#ifdef BES_OTA
    return app_get_bes_ota_state();
#else
    return 0;
#endif
}

bool btservice_ota_is_in_progress(void)
{
#ifdef BES_OTA
    return ota_is_in_progress();
#else
    return false;
#endif
}

void btservice_ota_send_role_switch_complete(void)
{
#ifdef BES_OTA
    ota_control_send_role_switch_complete();
#endif
}

/**
 * other app to ux
 */

void btservice_gma_secret_key_send(void)
{
#ifdef __GMA_VOICE__
    gma_secret_key_send();
#endif
}

bool btservice_bixby_hotword_detect_value_get(void)
{
#ifdef __BIXBY
    return app_bixby_hotword_detect_value_get();
#else
    return false;
#endif
}

void btservice_trigger_media_play(AUD_ID_ENUM id, uint8_t device_id, uint16_t aud_pram)
{
#ifdef MEDIA_PLAYER_SUPPORT
    trigger_media_play(id, device_id, aud_pram);
#endif
}

void btservice_media_PlayAudio_standalone(AUD_ID_ENUM id, uint8_t device_id)
{
#ifdef MEDIA_PLAYER_SUPPORT
    media_PlayAudio_standalone(id, device_id);
#endif
}

/**
 * apps ai to ux
 */

uint32_t btservice_ai_tws_role_switch_prepare(uint32_t *wait_ms)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    return app_ai_tws_role_switch_prepare(wait_ms);
#else
    return 0;
#endif
}

void btservice_ai_tws_role_switch(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    app_ai_tws_role_switch();
#endif
}

void btservice_ai_tws_master_role_switch_prepare(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    app_ai_tws_master_role_switch_prepare();
#endif
}

void btservice_ai_tws_role_switch_prepare_done(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    app_ai_tws_role_switch_prepare_done();
#endif
}

void btservice_ai_if_mobile_connect_handle(void *addr)
{
#ifdef __AI_VOICE__
    app_ai_if_mobile_connect_handle(addr);
#endif
}

void btservice_ai_tws_role_switch_complete(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    app_ai_tws_role_switch_complete();
#endif
}

void btservice_ai_tws_sync_init(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    app_ai_tws_sync_init();
#endif
}

uint8_t btservice_ai_tws_get_local_role(void)
{
#if defined(__AI_VOICE__) && !defined(FREEMAN_ENABLED_STERO)
    return app_ai_tws_get_local_role();
#else
    return 0;
#endif
}

void btservice_tws_update_roleswitch_initiator(uint8_t role)
{
#if defined(BISTO_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gsound_tws_update_roleswitch_initiator(role);
#endif
}

bool btservice_tws_request_roleswitch(void)
{
#if defined(BISTO_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    return gsound_tws_request_roleswitch();
#else
    return false;
#endif
}

void btservice_gsound_on_bt_link_disconnected(uint8_t *addr)
{
#if defined(BISTO_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gsound_on_bt_link_disconnected(addr);
#endif
}

void btservice_gsound_on_system_role_switch_done(uint8_t newRole)
{
#if defined(BISTO_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gsound_on_system_role_switch_done(newRole);
#endif
}

void btservice_gsound_tws_role_update(uint8_t newRole)
{
#if defined(BISTO_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gsound_tws_role_update(newRole);
#endif
}

/**
 * btsync to ux
 */

bool btservice_bt_sync_enable(uint32_t opCode, uint8_t length, uint8_t *p_buff, uint8_t prama)
{
#if  defined(__BT_SYNC__) && defined(MEDIA_PLAYER_SUPPORT)
    return app_bt_sync_enable(opCode, length, p_buff, prama);
#else
    return false;
#endif
}

void btservice_bt_sync_send_tws_cmd_done(uint8_t *ptrParam, uint16_t paramLen)
{
#if  defined(__BT_SYNC__) && defined(MEDIA_PLAYER_SUPPORT)
    app_bt_sync_send_tws_cmd_done(ptrParam, paramLen);
#endif
}

/**
 * bt to ux
 */
uint32_t btservice_bt_save_bd_addr_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
    return app_bt_save_bd_addr_ctx(remote, buf, buf_len);
}

uint32_t btservice_save_avrcp_app_ctx(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_AVRCP_SUPPORT
    return app_bt_save_avrcp_app_ctx(remote, buf, buf_len);
#else
    return 0;
#endif
}


uint32_t btservice_avrcp_profile_save_ctxs(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef BT_AVRCP_SUPPORT
    return btif_avrcp_profile_save_ctxs(remote, buf, buf_len);
#else
    return 0;
#endif
}

uint32_t btservice_iap2_save_ctxs(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef IOS_IAP2_BLUETOOTH
    uint32_t ret = 0;
    uint32_t offset = 0;
    iap2_link_info_t link_info;

    memset(&link_info, 0, sizeof(iap2_link_info_t));

    link_info.type = IAP2_LINK_TYPE_BT;
    memcpy(&link_info.addr, remote, sizeof(bt_bdaddr_t));

    ret = iap2_link_adapter_save_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_accessory_authen_devcie_save_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_accessory_ident_devcie_save_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_ext_accessory_devcie_save_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    return offset;
#else
    return 0;
#endif
}

uint32_t btservice_iap2_restore_ctxs(const bt_bdaddr_t *remote, uint8_t *buf, uint32_t buf_len)
{
#ifdef IOS_IAP2_BLUETOOTH
    uint32_t ret = 0;
    uint32_t offset = 0;
    iap2_link_info_t link_info;

    memset(&link_info, 0, sizeof(iap2_link_info_t));

    link_info.type = IAP2_LINK_TYPE_BT;
    memcpy(&link_info.addr, remote, sizeof(bt_bdaddr_t));

    ret = iap2_link_adapter_restore_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_accessory_authen_devcie_restore_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_accessory_ident_devcie_restore_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    ret = mfi_fea_ext_accessory_devcie_restore_ctx(&link_info, buf+offset, buf_len);
    offset += ret;

    return offset;
#else
    return 0;
#endif
}

/**
 * ux to Audioplayers
 */

void btservice_a2dp_volume_set_local_vol(int id, uint8_t localVol)
{
#ifdef BT_A2DP_SUPPORT
    a2dp_volume_set_local_vol(id, localVol);
#endif
}

int btservice_to_audio_a2dp_sync_init(float ratio)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sync_init(ratio);
#endif
}

int btservice_to_audio_a2dp_reset_data(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sync_reset_data();
#endif
}

int btservice_to_audio_a2dp_sysfreq_boost_running(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sysfreq_boost_running();
#endif
}

int btservice_to_audio_a2dp_sysfreq_boost_start(uint32_t boost_cnt,bool is_init_boost)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sysfreq_boost_start(boost_cnt);
#endif
}

int btservice_to_audio_a2dp_latency_factor_set(float factor)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_latency_factor_set(factor);
#endif
}

int btservice_to_audio_a2dp_sync_tune_cancel(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sync_tune_cancel();
#endif
}

int btservice_to_audio_a2dp_sync_tune_sample_rate(float ratio)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sync_tune_sample_rate(ratio);
#endif
}

void btservice_to_audio_local_scalable_sbm_feature_handler(uint8_t device_id, bool isEnable)
{
#if !defined(BTH_SUBSYS_ONLY) && defined(BT_A2DP_SUPPORT)
    sbm_control_local_scalable_sbm_feature_handler(device_id, isEnable);
#endif
}

void btservice_to_audio_local_scalable_sbm_feature_updated_callback(uint8_t device_id, bool isEnable, bool isSuccessful)
{
#if !defined(BTH_SUBSYS_ONLY) && defined(BT_A2DP_SUPPORT)
    sbm_local_scalable_sbm_feature_updated_callback(device_id, isEnable, isSuccessful);
#endif
}

bool btservice_to_audio_a2dp_retrigger_is_on_process(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return false;
#else
    return a2dp_audio_retrigger_is_on_process();
#endif
}

void btservice_to_audio_a2dp_retrigger_set_on_process(bool flag)
{
#if !defined(BTH_SUBSYS_ONLY) && defined(BT_A2DP_SUPPORT)
    a2dp_audio_retrigger_set_on_process(flag);
#endif
}

int btservice_to_audio_a2dp_stream_trigger_checker_stop(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return app_bt_stream_trigger_checker_stop();
#endif
}

int btservice_to_audio_a2dp_detect_next_packet_callback_register(btservice_audio_detect_next_packet_callback callback)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_detect_next_packet_callback_register(callback);
#endif
}

int btservice_to_audio_a2dp_detect_store_packet_callback_register(btservice_audio_detect_next_packet_callback callback)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_detect_store_packet_callback_register(callback);
#endif
}

int btservice_to_audio_a2dp_sync_direct_tune_sample_rate(float ratio)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_sync_direct_tune_sample_rate(ratio);
#endif
}

void btservice_to_audio_ibrt_mobile_link_playback_info_receive(uint8_t device_id,
        APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *sync_trigger)
{
#if !defined(BTH_SUBSYS_ONLY) && defined(BT_A2DP_SUPPORT)
    app_bt_stream_ibrt_mobile_link_playback_info_receive(device_id, sync_trigger);
#endif
}

bool btservice_to_audio_stream_trigger_onprocess(void)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return false;
#else
    return app_bt_stream_trigger_onprocess();
#endif
}

int btservice_to_audio_stream_set_channel_select(uint8_t chnl_sel)
{
#if defined(BTH_SUBSYS_ONLY) || !defined(BT_A2DP_SUPPORT)
    return 0;
#else
    return a2dp_audio_set_channel_select((A2DP_AUDIO_CHANNEL_SELECT_E)chnl_sel);
#endif
}

void btservice_to_audio_stream_ibrt_set_trigger_time(uint8_t device_id, APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *sync_trigger)
{
#if !defined(BTH_SUBSYS_ONLY) && defined(BT_A2DP_SUPPORT)
    app_bt_stream_ibrt_set_trigger_time(device_id, sync_trigger);
#endif
}

int btservice_to_audio_sco_chain_set_master_role(bool is_master)
{
#ifdef BTH_SUBSYS_ONLY
    return 0;
#else
    return bt_sco_chain_set_master_role(is_master);
#endif
}

void btservice_to_audio_tws_cmd_prompt_play_req_handler(uint8_t *ptrParam, uint32_t paramLen)
{
#ifdef MEDIA_PLAYER_SUPPORT
    app_tws_cmd_prompt_play_req_handler(ptrParam, paramLen);
#endif
}

int btservice_to_audio_manager_sendrequest_need_callback(uint8_t massage_id, uint16_t stream_type, uint8_t device_id,
                                                    uint32_t aud_id, uint32_t cb, uint32_t cb_param)
{
#ifdef BTH_SUBSYS_ONLY
    return 0;
#else
    return app_audio_manager_sendrequest_need_callback(massage_id, stream_type, device_id, aud_id, cb, cb_param);
#endif
}

int32_t btservice_to_audio_process_tws_sync_change(uint8_t *buf, uint32_t len)
{
#ifdef BTH_SUBSYS_ONLY
    return 0;
#else
    return audio_process_tws_sync_change(buf, len);
#endif
}

uint8_t btservice_to_audio_af_stream_get_dma_chan(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
#if defined(MULTI_DMA_TC) && !defined(BTH_SUBSYS_ONLY)
    return af_stream_get_dma_chan(id, stream);
#else
    return 0;
#endif
}

uint32_t btservice_to_audio_af_stream_get_dma_base_addr(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
#if defined(MULTI_DMA_TC) && !defined(BTH_SUBSYS_ONLY)
    return af_stream_get_dma_base_addr(id, stream);
#else
    return 0;
#endif
}
#endif
