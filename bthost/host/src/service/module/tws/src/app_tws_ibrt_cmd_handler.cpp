/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include <stdio.h>
#include <string.h>
#include "hal_timer.h"
#include "bluetooth_bt_api.h"
#include "besbt.h"
#include "btapp.h"
#include "bt_if.h"
#include "app_utils.h"
#include "bts_tws_queue.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "app_bt_func.h"
#include "l2cap_api.h"
#include "bts_tws_channel.h"
#include "app_tws_profile_sync.h"
#include "cmsis_os.h"
#include "a2dp_api.h"
#include "me_api.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "app_bt_media_manager.h"
#include "audio_prompt_sbc.h"
#include "app_media_player.h"
#include "app_ibrt_conn_evt.h"
#include "bts_tws_conn_sm.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_conn.h"
#include "app_tws_ibrt_mobile_conn_sm.h"
#include "app_ibrt_voice_report.h"
#include "app_ai_if.h"
#include "app_tws_ibrt_audio_sync.h"
#include "app_tota_conn.h"
#include "a2dp_decoder.h"
#include "app_bt.h"
#include "besux_cfg.h"
#include "bthost_logger.h"
#if defined(__BT_SYNC__)
#include "app_bt_sync.h"
#endif
#include "app_ibrt_tws_ext_cmd.h"

#include "bes_gap_api.h"
#include "audio_trigger_common.h"
#include "nvrecord_ble.h"
#include "gaf_media_common.h"
#include "app_dip.h"

#ifdef __GMA_VOICE__
#include "gma_crypto.h"
#endif

#ifdef DUAL_MIC_RECORDING
#include "ai_control.h"
#include "ai_thread.h"
#include "app_recording_handle.h"
#endif

#ifdef __BIXBY_VOICE__
#include "app_bixby_thirdparty_if.h"
#endif

#include "audio_policy.h"
#include "bts_tws_role_switch_ble.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "bts_ibrt_profile_cmd_handler.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_callback_handler.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_ibrt_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"

#ifdef IOS_IAP2_BLUETOOTH
#include "iap2_link_adapter.h"
#endif

#if defined(BLE_AUDIO_ENABLED)
#include "bes_aob_api.h"
#endif

extern "C" {
uint8_t is_sco_mode (void);
bool app_bt_stream_trigger_onprocess(void);
int app_switch_mode(int mode, bool reboot);
}
static app_tws_exchange_profile_immediate app_tws_ibrt_allow_send_profile_immediate = NULL;
osMutexDef(app_ibrt_receive_queue_mutex);
osMutexDef(app_ibrt_transmit_queue_mutex);

static ibrt_queue app_ibrt_receive_queue;
static ibrt_queue app_ibrt_transmit_queue;
static uint8_t g_ibrt_besaud_rx_buff[IBRT_BESAUD_RX_BUFF_SIZE];
static uint8_t g_ibrt_besaud_tx_buff[IBRT_BESAUD_TX_BUFF_SIZE];
static uint16_t g_ibrt_cmdseq = 0;
POSSIBLY_UNUSED static app_tws_cmd_send_via_ble_t tws_send_cmd_via_ble = NULL;

void app_ibrt_send_ibrt_mgr_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_ibrt_mgr_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_notify_running_idle_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_running_idle_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_running_idle_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_running_idle_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_notify_run_complete_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_run_complete_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_run_complete_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_run_complete_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_dev_mgr_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_dev_mgr_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_ibrt_mgr_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_send_ibrt_mgr_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_keyboard_request(uint8_t *p_buff, uint16_t length);
void app_ibrt_keyboard_request_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_let_master_send_AT_CHLD(uint8_t *p_buff, uint16_t length);
void app_ibrt_let_master_send_AT_CHLD_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_sync_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_destroy_device(uint8_t * p_buff, uint16_t length);
void app_ibrt_destroy_device_handler(uint16_t rsp_seq, uint8_t * p_buff, uint16_t length);
void app_ibrt_destroy_device_rsp_handler(uint16_t rsp_seq, uint8_t * p_buff, uint16_t length);
void app_ibrt_destroy_device_rsp_timeout_handler(uint16_t rsp_seq, uint8_t * p_buff, uint16_t length);
void app_ibrt_notify_ui_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_ui_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_common_chnl_send(uint8_t *p_buff, uint16_t length);
void app_ibrt_common_chnl_recv_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#if BLE_AUDIO_ENABLED
void app_ibrt_notify_peer_bt_nv_recored_changed(uint8_t *p_buff, uint16_t length);
void app_ibrt_notify_peer_bt_nv_recored_changed_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_remote_smp_device(uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_remote_smp_device_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#endif

void app_ibrt_sync_txrx_credit(uint8_t *p_buff, uint16_t length);
void app_ibrt_sync_txrx_credit_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_app_demo_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_app_demo_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_bis_selfscan_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_bis_selfscan_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#if BLE_AUDIO_ENABLED
void app_ibrt_aob_tws_sync_csip_sirk_key(uint8_t *p_buff, uint16_t length);
void app_ibrt_aob_tws_sync_csip_sirk_key_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_aob_tws_exch_ble_audio_info(uint8_t *p_buff, uint16_t length);
void app_ble_audio_share_gattc_service_info(uint8_t *p_buff, uint16_t length);
void app_ble_audio_share_gattc_service_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_aob_tws_exch_ble_audio_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_aob_tws_send_sync_us_since_latest_anchor_point_cmd(uint8_t *p_buff, uint16_t length);
void app_ibrt_aob_tws_send_sync_capture_trigger_cmd(uint8_t *p_buff, uint16_t length);
#endif

void app_ibrt_refill_frames(uint8_t *p_buff, uint16_t length);
void app_ibrt_refill_frames_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_ctkd_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_ctkd_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_nv_app_mode_cmd(uint8_t *p_buff, uint16_t length);
void app_ibrt_send_nv_app_mode_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

void app_ibrt_send_switch_background_req(uint8_t *p_buff, uint16_t length);
void app_ibrt_switch_background_handler(uint16_t req_seq, uint8_t *p_buff, uint16_t length);
void app_ibrt_switch_background_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);

#ifdef IOS_IAP2_BLUETOOTH
void app_ibrt_iap2_sync_info(uint8_t *p_buff, uint16_t length);
void app_ibrt_iap2_sync_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length);
#endif

#ifdef ENHANCED_TWS_UI_ENABLED
static void app_ibrt_preview_ui_consensus(uint8_t *p_buff, uint16_t length)
{
    if (!bts_tws_channel_is_connected() || !app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PREVIEW_UI_CONSENSUS, p_buff, length))
    {
        LOG_W("preview_ui: send tws msg fail");
    }
}

static void app_ibrt_preview_ui_consensus_jumbo(uint8_t *p_buff, uint16_t length)
{
    if (!bts_tws_channel_is_connected() || !app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PREVIEW_UI_CONSENSUS_JUMBO, p_buff, length))
    {
        LOG_W("preview_ui: send tws msg fail");
    }
}

static preview_ui_handler_t preview_ui_consensus_handler;
static void app_ibrt_preview_ui_consensus_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (preview_ui_consensus_handler)
    {
        preview_ui_consensus_handler(p_buff, length);
    }
    else
    {
        LOG_W("preview_ui: !preview_ui_consensus_handler");
    }
}

static preview_ui_handler_t preview_ui_consensus_jumbo_handler;
static void app_ibrt_preview_ui_consensus_jumbo_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (preview_ui_consensus_jumbo_handler)
    {
        preview_ui_consensus_jumbo_handler(p_buff, length);
    }
    else
    {
        LOG_W("preview_ui: !preview_ui_consensus_jumbo_handler");
    }
}

void set_preview_ui_consensus_tws_msg_handler(preview_ui_handler_t handler, preview_ui_handler_t jumbo_handler)
{
    preview_ui_consensus_handler = handler;
    preview_ui_consensus_jumbo_handler = jumbo_handler;
}
#endif

/*
 * ibrt ui to debug controller timer
 */
osTimerId  ibrt_ui_debug_controller_timer_id;
osTimerDef (IBRT_UI_DEBUG_CONTROLLER_TIMER, app_ibrt_ui_debug_controller_timer_cb);
/*
*cmd table for tws exchange
*/
static const bt_tws_cmd_instance_t g_ibrt_cmd_handler_table[]=
{
    {
        APP_TWS_CMD_A2DP_STATUS_SYNC,                   "SYNC_A2DP_STATUS",
        app_ibrt_sync_a2dp_send_status,
        app_ibrt_sync_a2dp_send_status_handler,         RSP_TIMEOUT_DEFAULT,
        app_ibrt_sync_a2dp_send_status_rsp_timeout_handler,  app_ibrt_sync_a2dp_send_status_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_AVRCP_STATUS_SYNC,                   "SYNC_AVRCP_STATUS",
        app_ibrt_sync_avrcp_send_status,
        app_ibrt_sync_avrcp_send_status_handler,                RSP_TIMEOUT_DEFAULT,
        app_ibrt_sync_avrcp_send_status_rsp_timeout_handler,  app_ibrt_sync_avrcp_send_status_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#ifdef BT_HFP_SUPPORT
    {
        APP_TWS_CMD_HFP_STATUS_SYNC,                     "SYNC_HFP_STATUS",
        app_ibrt_sync_hfp_send_status,
        app_ibrt_sync_hfp_send_status_handler,           RSP_TIMEOUT_DEFAULT,
        app_ibrt_sync_hfp_send_status_rsp_timeout_handler,app_ibrt_sync_hfp_send_status_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif
    {
        APP_TWS_CMD_SWITCH_ROLE,                        "TWS_SWITCH_ROLE",
        app_ibrt_send_tws_switch_cmd,
        app_ibrt_tws_switch_handler,                    0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_RSP,                                "TWS_CMD_RSP",
        app_ibrt_send_cmd_rsp,
        app_ibrt_cmd_rsp_handler,                       0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_PROFILE_DATA_EXCHANGE,              "PROFILE_DATA_EXCHANGE",
        app_tws_profile_data_sync,
        app_ibrt_profile_data_exchange_handler,         0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_PROFILE_DATA_EXCHANGE_DONE,         "PROFILE_DATA_EXCHANGE_DONE",
        app_ibrt_data_exchange_done,
        app_ibrt_data_exchange_done_handler,            0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SET_TRIGGER_TIME,                   "SET_TRIGGER_TIME",
        app_ibrt_cmd_set_trigger,
        app_ibrt_cmd_set_trigger_handler,               0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_NEED_RETRIGGER,                     "NEED_RETRIGGER",
        app_ibrt_cmd_need_retrigger,
        app_ibrt_cmd_need_retrigger_handler,            0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SYNC_TUNE,                          "SYNC_TUNE",
        app_ibrt_cmd_audio_sync_tune,
        app_ibrt_cmd_audio_sync_tune_handler,           0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SEND_PLAYBACK_INFO,                 "SEND_PLAYBACK_INFO",
        app_ibrt_cmd_send_playback_info,
        app_ibrt_cmd_send_playback_info_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_tws_ibrt_audio_analysis_send_info_done,
        0
    },
    {
        APP_TWS_CMD_SET_LATENCYFACTOR,                 "SET_LATENCYFACTOR",
        app_ibrt_cmd_audio_sync_set_latencyfactor,
        app_ibrt_cmd_audio_sync_set_latencyfactor_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_STOP_IBRT,                          "STOP_IBRT",
        app_ibrt_inform_stop_ibrt_mode,
        app_ibrt_stop_ibrt_mode_handler,                RSP_TIMEOUT_DEFAULT,
        app_ibrt_stop_ibrt_rsp_timeout_handler,         app_ibrt_stop_ibrt_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SET_ENV,                            "SET_ENV",
        app_ibrt_set_env_cmd,
        app_ibrt_set_env_cmd_handler,                   RSP_TIMEOUT_DEFAULT,
        app_ibrt_set_env_cmd_rsp_timeout_handler,       app_ibrt_set_env_cmd_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_PROFILE_DATA_REQ,                   "PROFILE_DATA_REQ",
        app_ibrt_send_profile_data_req,
        app_ibrt_profile_data_req_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_FAST_ACK_REQ,                       "FAST_ACK_REQ",
        app_ibrt_send_fast_ack_req,
        app_ibrt_fast_ack_req_handler,                  RSP_TIMEOUT_FAST_ACK,
        app_ibrt_ibrt_fast_ack_rsp_timeout_handler,     app_ibrt_fast_ack_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_VOICE_REPORT_REQUEST,               "VOICE_REPORT_REQUEST",
        app_ibrt_send_voice_report_request_req,
        app_ibrt_voice_report_request_req_handler,      0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_VOICE_REPORT_START,                 "VOICE_REPORT_START",
        app_ibrt_send_voice_report_start_req,
        app_ibrt_voice_report_request_start_handler,    0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_KEYBOARD_REQUEST,                   "KEYBOARD_REQUEST",
        app_ibrt_send_keyboard_request,
        app_ibrt_keyboard_request_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SET_LINK_POLICY,                    "NOTIFY_POLICY",
        app_ibrt_notify_link_policy,
        app_ibrt_notify_link_policy_handler,            0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SYNC_VOLUME_INFO,                   "SYNC_VOLUME_INFO",
        app_ibrt_sync_volume_info_send,
        app_ibrt_get_volume_info_handler,               0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        APP_TWS_CMD_REFRESH_MASK
    },
    {
        APP_TWS_CMD_PERFORM_ACTION,                     "PERFORM_ACTION",
        app_ibrt_perform_action,
        app_ibrt_perform_action_handler_v2,             0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_EXIT_MOBILE_SNIFF_MODE,             "EXIT_MOBILE_SNIFF",
        app_ibrt_exit_mobile_sniff,
        app_ibrt_exit_mobile_sniff_handler,             0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_STOP_IBRT_FAILED,                   "STOP_IBRT_FAILED",
        app_ibrt_stop_ibrt_failed,
        app_ibrt_stop_ibrt_failed_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SHARE_COMMON_INFO,                  "SHARE_COMMON_INFO",
        app_ibrt_share_common_info,
        app_ibrt_share_common_info_hanlder,             RSP_TIMEOUT_DEFAULT,
        app_ibrt_share_common_info_rsp_timeout_handler, app_ibrt_share_common_info_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_LET_MASTER_PREPARE_RS,              "LET_MASTER_PREPARE_RS",
        app_ibrt_let_master_prepare_rs,
        app_ibrt_master_prepare_rs,                     0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_LET_SLAVE_CONTINUE_RS,              "LET_SLAVE_CONTINUE_RS",
        app_ibrt_let_slave_continue_rs,
        app_ibrt_slave_continue_rs,                     0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_MOBILE_LINK_PLAYBACK_INFO,          "APP_TWS_CMD_MOBILE_PLAYBACK_INFO",
        app_ibrt_send_mobile_link_playback_info,
        app_ibrt_send_mobile_link_playback_info_handler,0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SEND_IBRT_MGR_INFO,                  "SEND_IBRT_MGR_INFO",
        app_ibrt_send_ibrt_mgr_info,
        app_ibrt_send_ibrt_mgr_info_hanlder,             RSP_TIMEOUT_DEFAULT,
        app_ibrt_send_ibrt_mgr_rsp_timeout_handler,      app_ibrt_send_ibrt_mgr_info_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_NOTIFY_RUNNING_IDLE_INFO,               "NOTIFY_RUNNING_INFO",
        app_ibrt_notify_running_idle_info,
        app_ibrt_notify_running_idle_info_hanlder,            RSP_TIMEOUT_DEFAULT,
        app_ibrt_notify_running_idle_info_rsp_timeout_handler,app_ibrt_notify_running_idle_info_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_NOTIFY_RUN_COMPLETE_INFO,                "NOTIFY_RUN_COMPLETE_INFO",
        app_ibrt_notify_run_complete_info,
        app_ibrt_notify_run_complete_info_hanlder,            RSP_TIMEOUT_DEFAULT,
        app_ibrt_notify_run_complete_info_rsp_timeout_handler,app_ibrt_notify_run_complete_info_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_CONN_PROFILE_REQ,                   "CONN_PROFILE_REQ",
        app_ibrt_send_conn_profile_req,
        app_ibrt_conn_profile_req_handler,              RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_conn_profile_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_DISC_PROFILE_REQ,                   "DISC_PROFILE_REQ",
        app_ibrt_send_disc_profile_req,
        app_ibrt_disc_profile_req_handler,              RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_disc_profile_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_DISC_RFCOMM_REQ,                   "DISC_RFCOMM_REQ",
        app_ibrt_send_disc_rfcomm_req,
        app_ibrt_disc_rfcomm_req_handler,              RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_disc_rfcomm_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    // add
    {
        APP_TWS_CMD_SYNC_TOTA_ENCODE_STATUS,            "SYNC_TOTA_ENCODE_STATUS",
        app_ibrt_sync_tota_encode_status,
        app_ibrt_sync_tota_encode_status_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_START_IBRT_FAILED,                  "START_IBRT_FAILED",
        app_ibrt_start_ibrt_failed,
        app_ibrt_start_ibrt_failed_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#ifdef BT_HFP_SUPPORT
    {
        APP_TWS_CMD_SWITCH_BACKGROUND,                  "SWITCH_BACKGROUND",
        app_ibrt_send_switch_background_req,
        app_ibrt_switch_background_handler,             RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_switch_background_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif
    {
        APP_TWS_CMD_LET_MASTER_SEND_AT_CHLD,            "SEND_AT_CHLD",
        app_ibrt_let_master_send_AT_CHLD,
        app_ibrt_let_master_send_AT_CHLD_handler,       0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_ENHANCED_ROLESWITCH,                "TWS_ENHANCED_ROLE_SWITCH",
        app_ibrt_enhanced_rs_send,
        app_ibrt_enhanced_rs_cmd_handler,               RSP_TIMEOUT_DEFAULT,
        app_ibrt_enhanced_rs_rsp_timeout_handler,       app_ibrt_enhanced_rs_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    //sync tx_credit, rx_credit after exchange info
    {
        APP_TWS_CMD_SYNC_TXRX_CREDIT,                   "SYNC_TXRX_CREDIT",
        app_ibrt_sync_txrx_credit,
        app_ibrt_sync_txrx_credit_handler,   0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SYNC_INFO,                          "SYNC_INFO",
        app_ibrt_sync_info,
        app_ibrt_sync_info_handler,                     RSP_TIMEOUT_FAST_ACK,
        app_ibrt_sync_info_rsp_timeout_handler,         app_ibrt_sync_info_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_DESTROY_DEVICE,                     "DESTROY_DEVICE",
        app_ibrt_destroy_device,
        app_ibrt_destroy_device_handler,                RSP_TIMEOUT_DEFAULT,
        app_ibrt_destroy_device_rsp_timeout_handler,    app_ibrt_destroy_device_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_NOTIFY_UI_INFO,                     "NOTIFY_UI_INFO",
        app_ibrt_notify_ui_info,
        app_ibrt_notify_ui_info_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_COMMON_CHNL,                        "COMMON_CHNL",
        app_ibrt_common_chnl_send,
        app_ibrt_common_chnl_recv_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#if BLE_AUDIO_ENABLED
    {
        APP_TWS_CMD_NOTIFY_BT_NV_RECORED_CHANGED,       "BT_NV_RECORED_CHANGED",
        app_ibrt_notify_peer_bt_nv_recored_changed,
        app_ibrt_notify_peer_bt_nv_recored_changed_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SYNC_REMOTE_SMP_DEV,                "SYNC_SMP_DEVICE",
        app_ibrt_sync_remote_smp_device,
        app_ibrt_sync_remote_smp_device_handler,        0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif
    {
        APP_TWS_CMD_REFILL_FRAMES,                       "REFILL_FRAMES",
        app_ibrt_refill_frames,
        app_ibrt_refill_frames_handler,                  0,
        app_ibrt_cmd_rsp_timeout_handler_null,           app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SHARE_BLE_CTKD_INFO,                "BLE_CTKD_INFO",
        app_ibrt_send_ctkd_info,
        app_ibrt_send_ctkd_info_handler,                0,
        app_ibrt_cmd_rsp_timeout_handler_null,           app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SEND_DEV_MGR_INFO,                    "SEND_DEV_MGR_INFO",
        app_ibrt_send_dev_mgr_info,
        app_ibrt_send_dev_mgr_info_hanlder,               0,
        app_ibrt_cmd_rsp_timeout_handler_null,   app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SEND_BIS_SELFSCAN_INFO,               "SEND_SELFSCAN_INFO",
        app_ibrt_send_bis_selfscan_info,
        app_ibrt_send_bis_selfscan_info_handler,          0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SEND_DEMO_APP_INFO,                   "SEND_DEMO_APP_INFO",
        app_ibrt_send_app_demo_info,
        app_ibrt_send_app_demo_info_handler,              0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#if BLE_AUDIO_ENABLED
    {
        APP_TWS_CMD_EXCH_BLE_AUDIO_INFO,                  "_AOB_CMD_EXCH_BLE_AUDIO_INFO",
        app_ibrt_aob_tws_exch_ble_audio_info,
        app_ibrt_aob_tws_exch_ble_audio_info_handler,     RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_REQ_TRIGGER_SYNC_CAPTURE,             "_AOB_CMD_REQ_TRIGGER_SYNC_CAPTURE",
        app_ibrt_aob_tws_send_sync_capture_trigger_cmd,
        gaf_stream_common_tws_sync_capture_trigger_handler,    3000,
        gaf_stream_common_tws_sync_capture_trigger_rsp_timeout_handler,
                                                          gaf_stream_common_tws_sync_capture_trigger_rsp_handler,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_CAPTURE_US_SINCE_LATEST_ANCHOR,       "_AOB_CMD_SYNC_US_SINCE_LATEST_ANCHOR_POINT",
        app_ibrt_aob_tws_send_sync_us_since_latest_anchor_point_cmd,
        gaf_stream_common_tws_sync_us_since_latest_anchor_point_handler,
                                                          0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SYNC_DEV_INFO,                        "_AOB_CMD_SYNC_DEV_INFO",
        app_ibrt_aob_tws_sync_csip_sirk_key,
        app_ibrt_aob_tws_sync_csip_sirk_key_handler,      0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_SHARE_SERVICE_INFO,                   "_APP_TWS_CMD_SHARE_SERVICE_INFO",
        app_ble_audio_share_gattc_service_info,
        app_ble_audio_share_gattc_service_info_handler,   RSP_TIMEOUT_DEFAULT,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif /* BLE_AUDIO_ENABLED */

#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
    {
        APP_TWS_CMD_BLE_ROLE_SWITCH_SHARE_INFO,           "BLE_ROLE_SWITCH_SHARE_INFO",
        bt_svc_tws_ble_switch_share_info,
        bt_svc_tws_ble_switch_share_info_handler,             RSP_TIMEOUT_DEFAULT,
        bt_svc_tws_ble_switch_share_info_rsp_timeout_handler, bt_svc_tws_ble_switch_share_info_rsp_handler,
        bt_svc_tws_ble_switch_share_info_send_done,
        0
    },
#endif
#ifdef IOS_IAP2_BLUETOOTH
    {
        APP_TWS_CMD_SYNC_IAP2_INFO,                        "APP_TWS_CMD_SYNC_IAP2_INFO",
        app_ibrt_iap2_sync_info,
        app_ibrt_iap2_sync_info_handler,                    0,
        app_ibrt_cmd_rsp_timeout_handler_null,              app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif
#ifdef ENHANCED_TWS_UI_ENABLED
    {
        APP_TWS_CMD_PREVIEW_UI_CONSENSUS,               "PREVIEW_UI_CONSENSUS",
        app_ibrt_preview_ui_consensus,
        app_ibrt_preview_ui_consensus_handler,          0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
    {
        APP_TWS_CMD_PREVIEW_UI_CONSENSUS_JUMBO,         "PREVIEW_UI_CONSENSUS_JUMBO",
        app_ibrt_preview_ui_consensus_jumbo,
        app_ibrt_preview_ui_consensus_jumbo_handler,    0,
        app_ibrt_cmd_rsp_timeout_handler_null,          app_ibrt_cmd_rsp_handler_null,
        app_ibrt_cmd_tx_done_handler_null,
        0
    },
#endif
    {
        APP_TWS_CMD_SEND_NV_APP_MODE,                     "SEND_NV_APP_MODE",
        app_ibrt_send_nv_app_mode_cmd,
        app_ibrt_send_nv_app_mode_cmd_handler,            0,
        app_ibrt_cmd_rsp_timeout_handler_null,            app_ibrt_cmd_rsp_handler_null
    },
//new command pair add here
};

typedef struct
{
    uint8_t                             user;
    uint8_t                             cmd_number;
    const bt_tws_cmd_instance_t*       table_list;
} bts_tws_cmd_table_t;

typedef struct
{
    bts_tws_cmd_table_t cmd_table[APP_TWS_CMD_MAX_USER_NUM];
} bts_tws_cmd_env_t;

typedef struct
{
    struct co_list_node    node;
    void                            *msg_p;
    int32_t                         timeout_ms;
    uint8_t wait_rsp_number;
    uint8_t wait_time;
    const bt_tws_cmd_instance_t *cmd_instance;
} bts_tws_wait_rsp_table_t;

static bts_tws_cmd_env_t bts_tws_cmd_env = {0};
struct co_list_node bts_tws_cmd_rsp_list;
struct co_list_node bts_tws_cmd_without_rsp_list;

void bts_tws_add_cmd_table(app_tws_cmd_user_e user, uint8_t cmd_number, const bt_tws_cmd_instance_t *cmd_table)
{
    for (uint8_t i = 0; i < APP_TWS_CMD_MAX_USER_NUM; i++)
    {
        if (bts_tws_cmd_env.cmd_table[i].user == user &&
                    user != APP_TWS_CMD_DEFAULT_USER &&
                    bts_tws_cmd_env.cmd_table[i].table_list != cmd_table)
        {
            LOG_I("bts_tws_add_cmd_table: table=%p num=%d user=%d", cmd_table, cmd_number, user);
            bts_tws_cmd_env.cmd_table[i].cmd_number = cmd_number;
            bts_tws_cmd_env.cmd_table[i].table_list = cmd_table;
            return;
        }
    }

    for (uint8_t i = 0; i < APP_TWS_CMD_MAX_USER_NUM; i++)
    {
        if (bts_tws_cmd_env.cmd_table[i].table_list && bts_tws_cmd_env.cmd_table[i].table_list == cmd_table)
        {
            return;
        }
        if (!bts_tws_cmd_env.cmd_table[i].table_list)
        {
            LOG_I("bts_tws_add_cmd_table: table=%p num=%d user=%d", cmd_table, cmd_number, user);
            bts_tws_cmd_env.cmd_table[i].cmd_number = cmd_number;
            bts_tws_cmd_env.cmd_table[i].table_list = cmd_table;
            bts_tws_cmd_env.cmd_table[i].user = (uint8_t)user;
            return;
        }
    }
}

static const bts_tws_cmd_table_t *bts_tws_find_cmd_table_info(uint8_t user)
{
    for (uint8_t i = 0; i < APP_TWS_CMD_MAX_USER_NUM; i++)
    {
        const bts_tws_cmd_table_t *p_list = &bts_tws_cmd_env.cmd_table[i];
        if (p_list && p_list->user == user)
        {
            return p_list;
        }
    }
    return NULL;
}

static const bt_tws_cmd_instance_t *bts_tws_find_specified_cmd_handler(uint16_t cmdcode, const bts_tws_cmd_table_t *cmd_tbl_info)
{
    const bt_tws_cmd_instance_t *p_instance = NULL;

    if (!cmd_tbl_info)
    {
        return NULL;
    }

    for (uint8_t i = 0; i < cmd_tbl_info->cmd_number; i++)
    {
        p_instance = cmd_tbl_info->table_list + i;
        if (p_instance && (p_instance->cmdcode == cmdcode))
        {
            return p_instance;
        }
    }

    return NULL;
}

const bt_tws_cmd_instance_t *bts_tws_find_cmd_instance(uint16_t cmdcode)
{
    uint8_t user = (cmdcode & APP_IBRT_CMD_MASK) >> 8;
    const bts_tws_cmd_table_t *cmd_tbl_info = bts_tws_find_cmd_table_info(user);

    if (cmd_tbl_info)
    {
        return bts_tws_find_specified_cmd_handler(cmdcode, cmd_tbl_info);
    }
    return NULL;
}

static void bts_tws_received_data_handle(uint8_t* p_data_buff, uint16_t length)
{
    app_tws_ibrt_cmd_t* p_ibrt_cmd = (app_tws_ibrt_cmd_t *)p_data_buff;
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(p_ibrt_cmd->cmdcode);

    if (!cmd_handler)
    {
        LOG_I("ibrt_core:%s cmd not handled",__func__);
        return;
    }
    //debug log only
    if ((p_ibrt_cmd->cmdcode & APP_IBRT_CMD_MASK) == APP_IBRT_CUSTOM_CMD_PREFIX)
    {
        LOG_I("ibrt_core:<-----------RCV:%04x customer cmdcode=%s-------", \
              p_ibrt_cmd->cmdseq, cmd_handler->log_cmd_code_str);
    }
    else
    {
        if ((p_ibrt_cmd->cmdcode != APP_TWS_CMD_SEND_PLAYBACK_INFO) &&
            (p_ibrt_cmd->cmdcode != APP_TWS_CMD_RSP))
        {
            LOG_I("ibrt_core:<-----------RCV:%04x cmdcode=%s len=%d-------", \
                  p_ibrt_cmd->cmdseq, cmd_handler->log_cmd_code_str, length);
        }
    }
    cmd_handler->cmdhandler(p_ibrt_cmd->cmdseq, p_ibrt_cmd->content, length - APP_TWS_IBRT_CMDHEAD_SIZE);
}

void bts_tws_reset_tx_done_handle(void)
{
    bts_tws_cmd_table_t *p_cmd_table = NULL;
    bt_tws_cmd_instance_t *cmd_handler = NULL;
    for (uint8_t cmd = 0; cmd < APP_TWS_CMD_MAX_USER_NUM; cmd++)
    {
        p_cmd_table = &bts_tws_cmd_env.cmd_table[cmd];
        if (p_cmd_table && p_cmd_table->cmd_number)
        {
            for (uint16_t index = 0; index < p_cmd_table->cmd_number; index++)
            {
                cmd_handler = (bt_tws_cmd_instance_t *)p_cmd_table->table_list + index;

                if (cmd_handler && cmd_handler->cmd_tx_done_handler)
                {
                    cmd_handler->cmd_tx_done_handler(APP_TWS_CMD_SPECIAL_ALL_CANCEL, 0, NULL, 0);
                }
            }
        }
    }
}

void bts_tws_add_cmd_timer_instance(app_tws_cmd_timer_instance_t *instance)
{
    if (instance)
    {
        colist_addto_tail(&instance->node, &bts_tws_cmd_rsp_list);
    }
}

app_tws_cmd_timer_instance_t *bts_tws_get_cmd_timer_instance(uint16_t cmdcode)
{
    app_tws_cmd_timer_instance_t *p_timer_instance_i = NULL;
    app_tws_cmd_timer_instance_t *p_timer_instance = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    bts_tws_ctrl_lock();
    colist_iterate_safe(p, n, &bts_tws_cmd_rsp_list)
    {
        p_timer_instance_i = colist_structure(p, app_tws_cmd_timer_instance_t, node);
        if (p_timer_instance_i != NULL && p_timer_instance_i->cmdcode == cmdcode)
        {
            p_timer_instance = p_timer_instance_i;
            break;
        }
    }
    bts_tws_ctrl_unlock();
    return p_timer_instance;
}

void bts_tws_add_without_cmd_timer_instance(app_tws_cmd_timer_instance_t *instance)
{
    if (instance)
    {
        colist_addto_tail(&instance->node, &bts_tws_cmd_without_rsp_list);
    }
}

app_tws_cmd_timer_instance_t *bts_tws_get_without_cmd_timer_instance(uint16_t cmdcode)
{
    app_tws_cmd_timer_instance_t *p_timer_instance_i = NULL;
    app_tws_cmd_timer_instance_t *p_timer_instance = NULL;
    struct co_list_node *p = NULL;
    struct co_list_node *n = NULL;
    bts_tws_ctrl_lock();
    colist_iterate_safe(p, n, &bts_tws_cmd_without_rsp_list)
    {
        p_timer_instance_i = colist_structure(p, app_tws_cmd_timer_instance_t, node);
        if (p_timer_instance_i != NULL && p_timer_instance_i->cmdcode == cmdcode)
        {
            p_timer_instance = p_timer_instance_i;
            break;
        }
    }
    bts_tws_ctrl_unlock();
    return p_timer_instance;
}

/*****************************************************************************
 Prototype    : app_ibrt_clear_cmd_mailbox
 Description  : clear the cmdcode var table and tws mailbox
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_clear_cmd_mailbox(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    bts_tws_ctrl_mailbox_clear(p_tws_ctrl->tws_mailbox);

    bts_tws_cmd_table_t *p_cmd_table = NULL;
    bt_tws_cmd_instance_t *cmd_handler = NULL;
    app_tws_cmd_timer_instance_t *p_timer = NULL;
    for (uint8_t cmd = 0; cmd < APP_TWS_CMD_MAX_USER_NUM; cmd++)
    {
        p_cmd_table = &bts_tws_cmd_env.cmd_table[cmd];
        if (p_cmd_table && p_cmd_table->cmd_number)
        {
            for (uint16_t index = 0; index < p_cmd_table->cmd_number; index++)
            {
                cmd_handler = (bt_tws_cmd_instance_t *)p_cmd_table->table_list + index;
                if (cmd_handler)
                {
                    if (cmd_handler->timeout_ms)
                    {
                        LOG_I("tws_cmd: clr tws cmd 0x%x", cmd_handler->cmdcode);
                        p_timer = bts_tws_get_cmd_timer_instance(cmd_handler->cmdcode);
                        if (p_timer && cmd_handler->rsp_timeout_handler)
                        {
                            cmd_handler->rsp_timeout_handler(p_timer->curr_msg.last_cmdseq, \
                                                                p_timer->curr_msg.cmd_buffer, \
                                                                p_timer->curr_msg.cmd_len);
                        }
                        bts_tws_ctrl_callback_pending_msg_timeout(p_timer, cmd_handler);
                        bts_tws_remove_cmd_timer_instance(p_timer);
                    }
                    else
                    {
                        LOG_I("tws_cmd: clr tws cmd 0x%x", cmd_handler->cmdcode);
                        p_timer = bts_tws_get_without_cmd_timer_instance(cmd_handler->cmdcode);
                        bts_tws_remove_cmd_timer_instance(p_timer);
                    }
                }
            }
        }
    }
    bts_tws_ctrl_rsp_timer_stop();
}

/*****************************************************************************
 Prototype    : app_ibrt_send_cmd_via_ble_register
 Description  : register tws_send_cmd_via_ble function
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_send_cmd_via_ble_register(app_tws_cmd_send_via_ble_t func)
{
    tws_send_cmd_via_ble = func;
}

/*****************************************************************************
 Prototype    : app_ibrt_send_all_profile_data
 Description  : send all profile data
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
uint8_t app_ibrt_send_profile_data(ibrt_mobile_info_t *p_mobile_info,uint64_t profile_mask,bool tx_silence)
{
    uint8_t i = 0;
    uint8_t array_size = 0;
    uint8_t data_array[12][IBRT_DESC_SIZE];

    if (!bts_tws_conn_is_tws_link_connected() || p_mobile_info->current_role != BT_IBRT_MASTER || p_mobile_info->snoop_connected == false)
    {
        LOG_I("TWS disc or slave, send profile fail");
        osTimerStop(p_mobile_info->wait_profile_ready_timer_id);
        return 0;
    }

    LOG_I("Send_profile_data addr: %02x:%02x:...:%02x", \
                p_mobile_info->mobile_addr.address[0], p_mobile_info->mobile_addr.address[1], p_mobile_info->mobile_addr.address[5]);
    LOG_I("PROF: tx 0x%08x_%08x tx_profile_update 0x%08x_%08x",
                (uint32_t)(profile_mask >> 32), (uint32_t)(profile_mask & 0xFFFFFFFF),
                (uint32_t)(p_mobile_info->tx_profile_update >> 32), (uint32_t)(p_mobile_info->tx_profile_update & 0xFFFFFFFF));

    array_size = app_tws_profile_data_tx_filter(p_mobile_info,profile_mask,data_array);

    if (array_size == 0)
    {
        //if normal keep wait profile connect
        //if abnormal disconnect_acl in 10s timer,if still no profile
        LOG_I("ibrt_core:No profile data send to IBRT SLAVE");
        return 0;
    }
    else
    {
        LOG_I("ibrt_core:tx profile num=%d",array_size);
    }

    if (tx_silence == true)
    {
        //when profile data exchange, mobile link tx silence
        //bt_drv_acl_tx_silence(p_ibrt_ctrl->mobile_conhandle, TX_SILENCE_ON);
        //bt_drv_acl_tx_silence(p_mobile_info->mobile_conhandle, TX_SILENCE_ON);
    }

    for (i = 0; i < array_size; i++)
    {
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_PROFILE_DATA_EXCHANGE, &(data_array[i][0]),IBRT_DESC_SIZE);
    }

    return array_size;
}

/*****************************************************************************
 Prototype    : app_ibrt_cmd_received
 Description  : besaud recevice data callback
 Input        : uint8_t* data
                uint16_t len
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_data_received(uint8_t* data, uint16_t len)
{
    bts_tws_queue_push(&app_ibrt_receive_queue, data, len);
}

/*****************************************************************************
 Prototype    : app_ibrt_cmd_data_handler
 Description  : ibrt data received handle in thread
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_data_receive_handler(void)
{
    if (bts_tws_conn_is_besaud_connnected() &&//check if ibrt link is connected
        (bts_tws_length_queue(&app_ibrt_receive_queue) > 0))
    {
        uint8_t  rcv_tmp_buffer[679];
        do
        {
            uint16_t rcv_length = bts_tws_queue_get_next_entry_length(&app_ibrt_receive_queue);
            if (rcv_length > 0)
            {
                bts_tws_queue_pop(&app_ibrt_receive_queue, rcv_tmp_buffer, rcv_length);
                bts_tws_received_data_handle(rcv_tmp_buffer, rcv_length);
            }
            else
            {
                bts_tws_dequeue(&app_ibrt_receive_queue, 0, 1);
            }
        }
        while (0);

        if (bts_tws_length_queue(&app_ibrt_receive_queue) > 0)
        {
            bes_bt_osapi_notify_evm();
        }
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_data_send
 Description  : app ibrt data send interface
 Input        : uint8_t *p_buffer
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
int app_ibrt_data_send(uint8_t *p_buffer, uint16_t length)
{
    return bts_tws_queue_push(&app_ibrt_transmit_queue, p_buffer, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_cmd_tx_done
 Description  : app_ibrt_cmd_tx_done cb
 Input        : uint8_t *p_buffer
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_cmd_tx_done(uint8_t* p_data_buff, uint16_t length)
{
    app_tws_ibrt_cmd_t* p_ibrt_cmd = (app_tws_ibrt_cmd_t *)p_data_buff;
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(p_ibrt_cmd->cmdcode);
    app_tws_cmd_timer_instance_t *p_timer = NULL;

    //debug log only
    LOG_I("ibrt_core:TXDONE:%04x cmdcode=%s", \
            p_ibrt_cmd->cmdseq, cmd_handler->log_cmd_code_str);

    if (cmd_handler->cmd_tx_done_handler)
    {
        cmd_handler->cmd_tx_done_handler(p_ibrt_cmd->cmdcode, \
                p_ibrt_cmd->cmdseq, \
                p_ibrt_cmd->content, \
                length - APP_TWS_IBRT_CMDHEAD_SIZE);
    }
    if (cmd_handler->timeout_ms == 0)
    {
        p_timer = bts_tws_get_without_cmd_timer_instance(p_ibrt_cmd->cmdcode);
        if (p_timer)
            bts_tws_remove_cmd_timer_instance(p_timer);

        p_timer = bts_tws_get_without_cmd_timer_instance(p_ibrt_cmd->cmdcode);
        if (p_timer)
        {
            cmd_handler->tws_cmd_send(p_timer->curr_msg.cmd_buffer, p_timer->curr_msg.cmd_len);
        }
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_data_send_handler
 Description  : handle the  data send in thread level
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_data_send_handler(void)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    static uint32_t send_handler_cnt = 0;

    if (bts_tws_conn_is_besaud_connnected() &&//check if ibrt link is connected
        (bts_tws_length_queue(&app_ibrt_transmit_queue) > 0))
    {
        bool besaud_busy = bts_tws_channel_sending();

        uint8_t trans_tmp_buffer[679];
        do
        {
            if(besaud_busy)
            {
                if (send_handler_cnt == 0)
                {
                    p_ibrt_ctrl->tws_cmd_send_time = TICKS_TO_MS(hal_sys_timer_get());
                }
                if (((send_handler_cnt++) % 10000) == 0)
                {
                    uint32_t used_ms = TICKS_TO_MS(hal_sys_timer_get()) - p_ibrt_ctrl->tws_cmd_send_time;
                    if ((send_handler_cnt >= p_ibrt_ctrl->config.tws_cmd_send_counter_threshold) && \
                        (used_ms >= p_ibrt_ctrl->config.tws_cmd_send_timeout))
                    {
                        //RUNTIME_ASSERT(0, "tws cmd send failed");
                        LOG_I("tws cmd send failed");
                    }
                    LOG_I("ibrt_core:besaud_busy count=%d, used_ms=%d", send_handler_cnt, used_ms);
                }
                break;
            }

            if (send_handler_cnt)
            {
                LOG_I("ibrt_core:tws cmd send use retry count=%d", send_handler_cnt);
                send_handler_cnt = 0;
            }
            uint16_t send_length = bts_tws_queue_get_next_entry_length(&app_ibrt_transmit_queue);
            if (send_length > 0)
            {
                bts_tws_queue_pop(&app_ibrt_transmit_queue, trans_tmp_buffer, send_length);
                if (bts_tws_conn_is_tws_link_connected())
                {
                    bts_tws_channel_send_cmd_no_wait(trans_tmp_buffer, send_length);
                }
                else if (tws_send_cmd_via_ble)
                {
                    tws_send_cmd_via_ble(trans_tmp_buffer, send_length);
                }
                app_ibrt_cmd_tx_done(trans_tmp_buffer, send_length);
            }
            else
            {
                bts_tws_dequeue(&app_ibrt_transmit_queue, 0, 1);
            }
        }
        while (0);

        if (bts_tws_length_queue(&app_ibrt_transmit_queue) > 0 && !besaud_busy)
        {
            bes_bt_osapi_notify_evm();
        }
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_exchange_profile_timer_deinit
 Description  : free timer safely
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_exchange_profile_timer_deinit(ibrt_mobile_info_t *p_mobile_info)
{
    LOG_I("ibrt_core: delete exchange profile timer");
    osTimerDelete(p_mobile_info->wait_profile_ready_timer_id);
}

/*****************************************************************************
 Prototype    : app_ibrt_cmd_handler_init
 Description  : ibrt cmd handler init
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_cmd_handler_init(void)
{
    INIT_LIST_HEAD(&bts_tws_cmd_rsp_list);
    INIT_LIST_HEAD(&bts_tws_cmd_without_rsp_list);
    bts_tws_add_cmd_table(APP_TWS_CMD_DEFAULT_USER, ARRAY_SIZE(g_ibrt_cmd_handler_table), (const bt_tws_cmd_instance_t *)&g_ibrt_cmd_handler_table);
    app_ibrt_init_tws_trx_cmd_queue();
    ibrt_ui_debug_controller_timer_id = osTimerCreate(osTimer(IBRT_UI_DEBUG_CONTROLLER_TIMER), \
                                        osTimerOnce, NULL);
    g_ibrt_cmdseq = 0;
}
/*****************************************************************************
 Prototype    : app_ibrt_print_cmdcode
 Description  : app_ibrt_print_cmdcode
 Input        : uint16_t input_cmdcode
                uint8_t *p_buff
                uint16_t cmdseq
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/8/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_print_cmdcode(uint16_t input_cmdcode, uint8_t *p_buff, uint16_t cmdseq)
{
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(input_cmdcode);
    if (!cmd_handler)
    {
        LOG_I("ibrt_core:warning unkown cmdcode!");
    }

    //debug log only
    if ((input_cmdcode & APP_IBRT_CMD_MASK) == APP_IBRT_CUSTOM_CMD_PREFIX)
    {
        if (input_cmdcode != APP_TWS_CMD_RSP)
        {
            LOG_I("ibrt_core:-------TRS:%04x customer cmdcode=%s------->", \
                  cmdseq, cmd_handler->log_cmd_code_str);
        }
        else
        {
            POSSIBLY_UNUSED uint16_t cmdcode = ((p_buff[1] << 8) | p_buff[0]);
            LOG_I("ibrt_core:transmit RSP with customer cmdcode=0x%x", cmdcode);
        }
    }
    else
    {
        if (input_cmdcode != APP_TWS_CMD_SEND_PLAYBACK_INFO)
        {
            LOG_I("ibrt_core:-------TRS:%04x cmdcode=%s------->", \
                  cmdseq, cmd_handler->log_cmd_code_str);
        }
    }

}
/*****************************************************************************
 Prototype    : app_ibrt_send_cmd
 Description  : app_ibrt_send_cmd
 Input        : uint16_t cmdcode
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
int app_ibrt_send_cmd(uint16_t cmdcode, uint8_t *p_buff, uint16_t length, uint16_t *cmdseq)
{
    int nRet = 0;

    if (bts_tws_conn_is_besaud_connnected())//check if ibrt link is connected
    {
        app_tws_ibrt_cmd_t *p_cmddata = (app_tws_ibrt_cmd_t *)bes_bt_buf_malloc(sizeof(app_tws_ibrt_cmd_t));
        memset(p_cmddata, 0, sizeof(app_tws_ibrt_cmd_t));
        *cmdseq = g_ibrt_cmdseq++;
        p_cmddata->cmdcode = cmdcode;
        p_cmddata->cmdseq = *cmdseq;
        memcpy(p_cmddata->content, p_buff, length);
        nRet = app_ibrt_data_send((uint8_t *)p_cmddata, length + APP_TWS_IBRT_CMDHEAD_SIZE);
        app_ibrt_print_cmdcode(cmdcode, p_buff, *cmdseq);
        bes_bt_buf_free((uint8_t *)p_cmddata);
    }
    else
    {
        nRet = -1;
        LOG_D("ibrt_core:ibrt cmd send failed due to link loss");
    }

    return nRet;
}
/*****************************************************************************
 Prototype    : app_ibrt_cmd_without_rsp
 Description  : send ibrt cmd without rsp
 Input        : uint16_t cmdcode
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value : true if successfully sent out, false if not
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool app_ibrt_send_cmd_without_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(cmdcode);
    app_tws_cmd_timer_instance_t *p_timer = NULL;
    uint16_t cmdseq = 0;

    RUNTIME_ASSERT(cmd_handler->timeout_ms == 0, \
           "%s timeout:%d cmdcode:%x", \
           __func__, cmd_handler->timeout_ms, \
           cmdcode);

    if (app_ibrt_send_cmd(cmdcode, p_buff, length, &cmdseq) < 0)
    {
        //add err process
        bts_ibrt_conn_cmd_send_fail_error_handler(cmdcode,p_buff);
        p_timer = bts_tws_get_without_cmd_timer_instance(cmdcode);
        if (p_timer)
        {
            bts_tws_remove_cmd_timer_instance(p_timer);
        }
        return false;
    }
    else
    {
        return true;
    }
}
/*****************************************************************************
 Prototype    : app_tws_send_cmd_with_rsp
 Description  : send cmd without response
 Input        : uint16_t cmdcode
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

bool app_ibrt_send_cmd_process_timeout(uint16 ms)
{
    int restart_check = 0;
    bts_tws_cmd_table_t *p_cmd_table = NULL;
    bt_tws_cmd_instance_t *cmd_handler = NULL;
    app_tws_cmd_timer_instance_t *p_timer = NULL;
    for (uint8_t cmd = 0; cmd < APP_TWS_CMD_MAX_USER_NUM; cmd++)
    {
        p_cmd_table = &bts_tws_cmd_env.cmd_table[cmd];
        if (p_cmd_table && p_cmd_table->cmd_number)
        {
            for (uint16_t index = 0; index < p_cmd_table->cmd_number; index++)
            {
                cmd_handler = (bt_tws_cmd_instance_t *)p_cmd_table->table_list + index;
                if (cmd_handler && cmd_handler->timeout_ms)
                {
                    p_timer = bts_tws_get_cmd_timer_instance(cmd_handler->cmdcode);
                    if (p_timer)
                    {
                        restart_check++;
                        if (p_timer->timeout_ms > 0)
                            p_timer->timeout_ms -= ms;
                        if (p_timer->timeout_ms <= 0)
                        {
                            restart_check-- ;
                            p_timer->timeout_ms = 0;
                            if (cmd_handler->rsp_timeout_handler)
                                cmd_handler->rsp_timeout_handler(p_timer->curr_msg.last_cmdseq,
                                    p_timer->curr_msg.cmd_buffer,
                                    p_timer->curr_msg.cmd_len);
                            if (p_timer->cache_msg[0].used)
                            {
                                bts_tws_ctrl_send_cmd(p_timer->cmdcode|APP_IBRT_CMD_RSP_MASK,
                                        p_timer->curr_msg.cmd_buffer,
                                        p_timer->curr_msg.cmd_len);
                            }
                            else
                            {
                                bts_tws_remove_cmd_timer_instance(p_timer);
                            }
                        }
                    }
                }
            }
        }
    }
    if(restart_check > 0)
        return true;
    else
        return false;
}

void app_ibrt_send_cmd_with_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(cmdcode);
    app_tws_cmd_timer_instance_t *p_timer = bts_tws_get_cmd_timer_instance(cmdcode);
    uint16_t cmdseq = 0;

    RUNTIME_ASSERT(cmd_handler->timeout_ms > 0, \
           "%s timeout:%d cmdcode:%x", __func__, \
           cmd_handler->timeout_ms, \
           cmdcode);

    if (!bts_tws_curr_thread_is_tws_ctrl())
    {
        POSSIBLY_UNUSED const char* thread_name = osThreadGetName(osThreadGetId());
        LOG_D("app_ibrt_send_cmd_with_rsp: send %04x NOT in tws ctrl thread %s",
            cmdcode, thread_name ? thread_name : "UNKNOWN");
    }

    if (app_ibrt_send_cmd(cmdcode, p_buff, length, &cmdseq) < 0)
    {
        //add err process
        LOG_I("app_ibrt_send_cmd_with_rsp: send %04x fail", cmdcode);
        bts_ibrt_conn_cmd_send_fail_error_handler((app_tws_cmd_code_e)cmdcode,p_buff);
        if(cmd_handler->timeout_ms > 0)
        {
            if (p_timer && p_timer->cache_msg[0].used)
            {
                bts_tws_ctrl_send_cmd(cmdcode|APP_IBRT_CMD_RSP_MASK,p_buff,length);
            }
            else
            {
                bts_tws_remove_cmd_timer_instance(p_timer);
            }
        }
    }
    else
    {
        if (p_timer)
        {
            p_timer->curr_msg.last_cmdseq = cmdseq;
            if(cmd_handler->timeout_ms > 0)
            {
                p_timer->timeout_ms = cmd_handler->timeout_ms;
            }
        }
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_send_cmd_rsp
 Description  : send ibrt cmd response to peer device
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_send_cmd_rsp(uint8_t *p_buff, uint16_t length)
{
    if (bts_tws_conn_is_besaud_connnected())//check if ibrt link is connected
    {
        app_tws_ibrt_cmd_t cmddata = {APP_TWS_CMD_RSP};
        cmddata.cmdseq = g_ibrt_cmdseq++;
        memcpy(cmddata.content, p_buff, length);
        //LOG_I("ibrt cmdrsp cmdseq:%04x", cmddata.cmdseq);
        app_ibrt_data_send((uint8_t *)&cmddata, length + APP_TWS_IBRT_CMDHEAD_SIZE);
    }
    else
    {
        LOG_D("ibrt_core:send rsp error, tws link is missing");
    }
}
/*****************************************************************************
 Prototype    : app_ibrt_send_cmd_rsp
 Description  : handle cmd rsp cmd
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_cmd_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    //real cmd code responsed
    uint16_t rspcode = ((p_buff[1] << 8) | p_buff[0]);
    uint16_t rspseq = ((p_buff[3] << 8) | p_buff[2]);
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(rspcode);
    app_tws_cmd_timer_instance_t *p_timer = bts_tws_get_cmd_timer_instance(rspcode);
    if (!cmd_handler)
    {
        return;
    }

    uint32_t timeout_ms = 0;

    //debug log only
    if ((rspcode & APP_IBRT_CMD_MASK) == APP_IBRT_CUSTOM_CMD_PREFIX)
    {
        LOG_I("ibrt_core:<-----------RCV_CUSTOMER_RSP:%04x cmdcode=%s-------", \
              rspseq, cmd_handler->log_cmd_code_str);
    }
    else
    {
        LOG_I("ibrt_core:<-----------RCV_RSP:%04x cmdcode=%s-------", \
              rspseq, cmd_handler->log_cmd_code_str);
    }

    if (!p_timer)
    {
        LOG_I("ibrt_core: %04x timer instance already free!", rspcode);
        return;
    }

    if (p_timer->curr_msg.last_cmdseq /* be set in app_ibrt_send_cmd_with_rsp */ != rspseq)
    {
        LOG_I("ibrt_core: expect %04x but %04x received, so skip", p_timer->curr_msg.last_cmdseq, rspseq);
        // Probably because there is a timeout
        return;
    }

    timeout_ms = cmd_handler->timeout_ms;

    if (cmd_handler->rsp_handler)
    {
        cmd_handler->rsp_handler(rspseq, &p_buff[APP_TWS_IBRT_CMDHEAD_SIZE], length - APP_TWS_IBRT_CMDHEAD_SIZE);
        if (timeout_ms)
        {
            bts_tws_ctrl_send_cmd(rspcode|APP_IBRT_CMD_RSP_MASK,p_buff,length);
        }
    }
    else
    {
        LOG_D("ibrt_core:rsp no handler");
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_volume_info_send
 Description  : send volume info to remote
 Input        : uint8_t *p_buff
                uint32_t length
 Output       : None
 Return Value : None
 Calls        :
 Called By    :

 History        :
 Date         : 2019/9/30
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_ibrt_sync_volume_info_send(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_VOLUME_INFO,p_buff,length);
}

/*****************************************************************************
 Prototype    : app_ibrt_get_volume_info_handler
 Description  : get remote volume info handler
 Input        : uint8_t *p_buff
                uint32_t length
 Output       : None
 Return Value : None
 Calls        :
 Called By    :

 History        :
 Date         : 2019/9/30
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_get_volume_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
#if BLE_AUDIO_ENABLED
    TWS_VOLUME_SYNC_INFO_T_V2 *vol_info = (TWS_VOLUME_SYNC_INFO_T_V2 *)p_buff;

    if (vol_info->is_lea_vol)
    {
        bes_ble_aob_recv_sync_vol_info(p_buff);
    }
    else
#endif
    {
        bts_bt_sink_conn_set_local_volume_info(p_buff);
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_profile_init_status
 Description  : sync profile status from IBRT MASTER TO IBRT SLAVE when profile connected/restored
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/3/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_profile_init_status(ibrt_mobile_info_t *p_mobile_info, uint64_t profile_mask)
{
    if (profile_mask & BTIF_APP_A2DP_PROFILE_ID)
    {
        LOG_D("ibrt_core:%s","sync_a2dp_status");
        app_ibrt_sync_a2dp_status(p_mobile_info);
    }

    if (profile_mask & BTIF_APP_HFP_PROFILE_ID)
    {
        LOG_D("ibrt_core:%s","sync_hfp_status");
        app_ibrt_sync_hfp_status_v2(p_mobile_info, HFP_SYNC_CTX_PROFILE_TXDONE);
    }
    if(profile_mask & BTIF_APP_AVRCP_PROFILE_ID)
    {
        LOG_I("ibrt_core:%s","sync_avrcp_status");
        app_ibrt_sync_avrcp_status(p_mobile_info);
    }
}

void app_ibrt_send_ibrt_mgr_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SEND_IBRT_MGR_INFO, p_buff, length);
}

void app_ibrt_send_ibrt_mgr_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->send_mgr_info_hanlder_cb(rsp_seq,p_buff, length);
    }
}

void app_ibrt_send_ibrt_mgr_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->send_mgr_info_rsp_handler_cb(p_buff, length);
    }
}

void app_ibrt_send_ibrt_mgr_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", "send_ibrt_mgr_rsp_timeout");
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->send_mgr_info_rsp_timeout_hanlder_cb(p_buff, length);
    }
}

void app_ibrt_notify_running_idle_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_NOTIFY_RUNNING_IDLE_INFO, p_buff, length);
}

void app_ibrt_notify_running_idle_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->link_run_complete_info_handler(rsp_seq,p_buff, length);
    }
}

void app_ibrt_notify_running_idle_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
        cb->link_run_complete_info_rsp_handler(p_buff, length);
}

void app_ibrt_notify_running_idle_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", "notify ibrt info rsp timeout");
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->link_run_complete_info_rsp_timeout_handler(p_buff, length);
    }
}

void app_ibrt_notify_run_complete_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_NOTIFY_RUN_COMPLETE_INFO, p_buff, length);
}

void app_ibrt_notify_run_complete_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->peer_run_complete_info_handler(rsp_seq,p_buff, length);
    }
}

void app_ibrt_notify_run_complete_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->peer_run_complete_info_rsp_handler(p_buff, length);
    }
}

void app_ibrt_notify_run_complete_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", "notify ibrt run complete info rsp timeout");
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->peer_run_complete_info_rsp_timeout_handler(p_buff, length);
    }
}

void app_ibrt_send_dev_mgr_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SEND_DEV_MGR_INFO, p_buff, length);
}

void app_ibrt_send_dev_mgr_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();
    if (cb != NULL)
    {
        cb->send_dev_mgr_hanlder_cb(rsp_seq,p_buff, length);
    }
}

void app_ibrt_sync_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SYNC_INFO, p_buff, length);
}

void app_ibrt_sync_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->sync_info_handler(rsp_seq,p_buff, length);
    }
}

void app_ibrt_sync_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("sync_info_rsp_timeout");
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->sync_info_rsp_timeout_handler(p_buff, length);
    }
}

void app_ibrt_sync_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->sync_info_rsp_handler(p_buff, length);
    }
}

void app_ibrt_destroy_device(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_DESTROY_DEVICE, p_buff, length);
}

void app_ibrt_destroy_device_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL) {
        cbs->destroy_device_handler(rsp_seq, p_buff, length);
    }
}

void app_ibrt_destroy_device_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL) {
        cbs->destroy_device_rsp_handler(p_buff, length);
    }
}

void app_ibrt_destroy_device_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("destroy_hsm_rsp_timeout");
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL) {
        cbs->destroy_device_rsp_timeout_handler(p_buff, length);
    }
}

void app_ibrt_notify_ui_info(uint8_t *p_buff, uint16_t length)
{
    if (bts_tws_channel_is_connected()) {
        if (!app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_NOTIFY_UI_INFO, p_buff, length)) {
            LOG_I("ibrt_tws_cmd:notify ui info fail");
        }
    }
}

void app_ibrt_notify_ui_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->notify_ui_info_handler(p_buff, length);
    }
}

void app_ibrt_common_chnl_send(uint8_t *p_buff, uint16_t length)
{
    if (bts_tws_channel_is_connected()) {
        if (!app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_COMMON_CHNL, p_buff, length)) {
            LOG_I("ibrt_tws_cmd:common chnl send failed");
        }
    }
}

void app_ibrt_common_chnl_recv_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL) {
        cbs->common_chnl_recv_handler(p_buff, length);
    }
}

void app_ibrt_let_master_send_AT_CHLD(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_LET_MASTER_SEND_AT_CHLD, p_buff, length);
}

void app_ibrt_let_master_send_AT_CHLD_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_hfp_hold_call_t *hfp_hold_call = (app_hfp_hold_call_t *)p_buff;
    btservice_send_call_hold_request(hfp_hold_call->device_id, hfp_hold_call->action);
}

void app_ibrt_sync_txrx_credit(uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    uint8_t data[sizeof(btif_sync_txrx_credit_t)];
    struct btif_sync_txrx_credit_t *sync_data = (btif_sync_txrx_credit_t *)(data);
    sync_data->remote_bdaddr = *((bt_bdaddr_t*)p_buff);
    btif_ibrt_sync_txrx_credit(sync_data, (const bt_bdaddr_t *)p_buff);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TXRX_CREDIT, (uint8_t *)sync_data, sizeof(btif_sync_txrx_credit_t));
}

void app_ibrt_sync_txrx_credit_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    btif_ibrt_sync_txrx_credit_handler((btif_sync_txrx_credit_t *)p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_send_fast_ack_req
 Description  : slave send fast ack req
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/8
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_send_fast_ack_req(uint8_t *p_buff, uint16_t length)
{

}
/*****************************************************************************
 Prototype    : app_ibrt_fast_ack_req_handler
 Description  : IBRT master process
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/8
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_fast_ack_req_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{

}
/*****************************************************************************
 Prototype    : app_ibrt_ibrt_fast_ack_rsp_timeout_handler
 Description  : set env cmd rsp timeout handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_ibrt_fast_ack_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
}
/*****************************************************************************
 Prototype    : app_ibrt_fast_ack_rsp_handler
 Description  : fast ack
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_fast_ack_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
}

/*****************************************************************************
 Prototype    : app_ibrt_sync_tota_encode_status
 Description  : fast ack
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/24
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_tota_encode_status(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TOTA_ENCODE_STATUS, p_buff, length);
}

__attribute__((weak)) void app_tota_sync_encode_status_handle(uint8_t *key, uint16_t length)
{

}

/*****************************************************************************
 Prototype    : app_ibrt_sync_tota_encode_status_handler
 Description  : fast ack
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/24
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_sync_tota_encode_status_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_tota_sync_encode_status_handle(p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_notify_link_policy
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_notify_link_policy(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SET_LINK_POLICY, p_buff, length);
}
/*****************************************************************************
 Prototype    : app_ibrt_notify_link_policy_handler
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_notify_link_policy_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    link_policy_info_t *p_policy_info = (link_policy_info_t *)p_buff;
    btif_remote_device_t *p_remote_dev = NULL;
    if (MOBILE_LINK == p_policy_info->link_type)
    {
        ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&p_policy_info->addr);
        if (p_mobile_info)
        {
            p_remote_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->ibrt_conhandle);
            if (p_remote_dev)
            {
                btif_me_set_link_policy(p_remote_dev, p_policy_info->link_policy);
            }
        }
    }
    else if (TWS_LINK == p_policy_info->link_type)
    {
        p_remote_dev = bes_bt_get_remote_dev_by_handle(bts_tws_conn_get_tws_acl_handle());

        if (p_remote_dev)
        {
            btif_me_set_link_policy(p_remote_dev, p_policy_info->link_policy);
        }
    }
}

void app_ibrt_send_conn_profile_req(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_CONN_PROFILE_REQ, p_buff, length);
}

void app_ibrt_conn_profile_req_handler(uint16_t req_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s:call conn_profile_handler req\n",__func__);
    app_ibrt_internal_connect_profile_handler(true, p_buff, length);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_CONN_PROFILE_REQ, req_seq, p_buff, length);
}

void app_ibrt_conn_profile_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s:call conn_profile_handler rsp\n",__func__);
    app_ibrt_internal_connect_profile_handler(false, p_buff, length);
}

void app_ibrt_send_disc_profile_req(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_DISC_PROFILE_REQ, p_buff, length);
}

void app_ibrt_disc_profile_req_handler(uint16_t req_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_internal_disconnect_profile_handler(p_buff, length);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_DISC_PROFILE_REQ, req_seq, p_buff, length);
}

void app_ibrt_disc_profile_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_internal_disconnect_profile_handler(p_buff, length);
}

void app_ibrt_send_disc_rfcomm_req(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_DISC_RFCOMM_REQ, p_buff, length);
}

void app_ibrt_disc_rfcomm_req_handler(uint16_t req_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_internal_disconnect_rfcomm_handler(p_buff);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_DISC_RFCOMM_REQ, req_seq, p_buff, length);
}

void app_ibrt_disc_rfcomm_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_internal_disconnect_rfcomm_handler(p_buff);
}

void app_ibrt_perform_action(uint8_t *p_buff, uint16_t length)
{
    LOG_I("ibrt_core:send action code=%#02x %#02x", p_buff[0], p_buff[1]);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_PERFORM_ACTION, p_buff, length);
}


void app_ibrt_conn_send_user_action_v2(uint8_t *p_buff, uint16_t length)
{
    uint8_t user_action[255] = {IBRT_TWS_PERFORM_USER_ACITON};
    RUNTIME_ASSERT(length <= 250, "user action command is too long");
    memcpy(user_action+1, p_buff, length);
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, user_action, length+1);
}

void app_ibrt_conn_notify_peer_profile_complete(const bt_bdaddr_t *addr)
{
    uint8_t data[BD_ADDR_LEN + 1] = {IBRT_TWS_PERFORM_PROFILE_COMPLETE,};
    memcpy((uint8_t *)&data[1], (uint8_t *)&addr->address[0], BD_ADDR_LEN);
    tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, data, BD_ADDR_LEN + 1);
}

/*****************************************************************************
 Prototype    : app_ibrt_init_tws_trx_cmd_queue
 Description  :
 Input        : void
 Output       : void
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_init_tws_trx_cmd_queue(void)
{
    memset(&app_ibrt_receive_queue, 0, sizeof(app_ibrt_receive_queue));
    if (app_ibrt_receive_queue.mutex == NULL)
    {
        app_ibrt_receive_queue.mutex = osMutexCreate((osMutex(app_ibrt_receive_queue_mutex)));
    }

    bts_tws_queue_init(&app_ibrt_receive_queue, \
                            g_ibrt_besaud_rx_buff, \
                            IBRT_BESAUD_RX_BUFF_SIZE);


    memset(&app_ibrt_transmit_queue, 0, sizeof(app_ibrt_transmit_queue));
    if (app_ibrt_transmit_queue.mutex == NULL)
    {
        app_ibrt_transmit_queue.mutex = osMutexCreate((osMutex(app_ibrt_transmit_queue_mutex)));
    }

    bts_tws_queue_init(&app_ibrt_transmit_queue, \
                            g_ibrt_besaud_tx_buff, \
                            IBRT_BESAUD_TX_BUFF_SIZE);
}
/*****************************************************************************
 Prototype    : app_ibrt_reset_tws_trx_cmd_queue
 Description  :
 Input        : void
 Output       : void
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/31
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_reset_tws_trx_cmd_queue(void)
{
    bts_tws_queue_init(&app_ibrt_receive_queue, \
                            g_ibrt_besaud_rx_buff, \
                            IBRT_BESAUD_RX_BUFF_SIZE);

    bts_tws_queue_init(&app_ibrt_transmit_queue, \
                            g_ibrt_besaud_tx_buff, \
                            IBRT_BESAUD_TX_BUFF_SIZE);
    bts_tws_reset_tx_done_handle();
}
/*****************************************************************************
 Prototype    : app_ibrt_ui_debug_controller_timer_cb
 Description  : debug controller timer
 Input        : current_evt
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
extern "C" void btdrv_trigger_coredump(void);
void app_ibrt_ui_debug_controller_timer_cb(void const *current_evt)
{
}

/*****************************************************************************
 Prototype    : app_ibrt_share_common_info
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History      :
 Date         : 2019/11/12
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_share_common_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SHARE_COMMON_INFO, p_buff, length);
}
/*****************************************************************************
 Prototype    : app_ibrt_share_common_info_hanlder
 Description  : app ibrt share common info handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History      :
 Date         : 2019/11/12
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_share_common_info_hanlder(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_middleware_sync_info_received_handler(rsp_seq, p_buff, length);
}
/*****************************************************************************
 Prototype    : app_ibrt_share_common_info_rsp_timeout_handler
 Description  : share common info rsp timeout handler
 Input        : uint16_t rsp_seq
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_share_common_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("[%s]", __func__);
    app_ibrt_middleware_sync_info_rsp_timeout_handler(rsp_seq, p_buff, length);
}
/*****************************************************************************
 Prototype    : app_ibrt_share_common_info_rsp_handler
 Description  : share common info rsp handler
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_share_common_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_middleware_sync_info_rsp_received_handler(rsp_seq, p_buff, length);
}


void app_ibrt_let_master_prepare_rs(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_LET_MASTER_PREPARE_RS, p_buff, length);
}

void app_ibrt_master_prepare_rs(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_middleware_master_prepare_rs(p_buff, length);
}

void app_ibrt_let_slave_continue_rs(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_LET_SLAVE_CONTINUE_RS, p_buff, length);
}

void app_ibrt_slave_continue_rs(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_middleware_slave_continue_rs(p_buff, length);
}

void app_ibrt_send_mobile_link_playback_info(uint8_t *p_buff, uint16_t length)
{
    POSSIBLY_UNUSED uint8_t device_id = app_bt_get_connected_device_id_byaddr(&((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->mobile_addr);
    LOG_I("(d%x) send playback_info trigger:%d", device_id, ((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->trigger_time);
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = app_tws_ibrt_audio_sync_config_default_get();

    app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);
    if (app_tws_ibrt_audio_sync_tune_onprocess())
    {
        app_tws_ibrt_audio_sync_tune_cancel();
    }
    a2dp_audio_sync_reset_data();
    sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
    a2dp_audio_sync_init(sync_config_default->factor_reference);
    app_tws_ibrt_audio_sync_reconfig(sync_config_default);
    ((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->factor_reference = sync_config_default->factor_reference;
    //app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_MOBILE_LINK_PLAYBACK_INFO, p_buff, length);
    app_ibrt_send_ext_cmd_mobile_playback_info(p_buff, length);
}

void app_ibrt_send_mobile_link_playback_info_handler(uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *pReq = (APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *)ptrParam;
    APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T sync_trigger;
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(&pReq->mobile_addr);

    if (bts_ibrt_conn_is_ibrt_link_connected(&pReq->mobile_addr))
    {
        memcpy((void *)&sync_trigger, (void *)pReq, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T));
        LOG_I("(d%x) cmd_set_trigger trigger:%d skip:%d type:%d seq:%d ref:%d cnt:%d jb:%d", device_id,
              sync_trigger.trigger_time,
              sync_trigger.trigger_skip_frame,
              sync_trigger.trigger_type,
              sync_trigger.audio_info.sequenceNumber,
              (int32_t)(sync_trigger.factor_reference * 10000000),
              sync_trigger.handler_cnt,
              sync_trigger.custom_delay_ms);
        btservice_to_audio_ibrt_mobile_link_playback_info_receive(device_id, &sync_trigger);
    }
    else
    {
        LOG_I("(d%x) [app_tws_cmd_set_trigger_result] Not Connected", device_id);
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_send_keyboard_request
 Description  :
 Input        : uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/4
 Author       : bestechnic
 Modification : Created function
*****************************************************************************/
void app_ibrt_send_keyboard_request(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_KEYBOARD_REQUEST, p_buff, length);
}

/*****************************************************************************
 Prototype    : app_ibrt_keyboard_request_handler
 Description  :
 Input        : uint16_t rsp_seq
                uint8_t  *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/4
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_ibrt_keyboard_request_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const bts_tws_to_apps_cbs_t *p_cbs = bts_tws_get_ctrl()->apps_cbs;
    if (p_cbs && p_cbs->keyboard_request_handler)
        p_cbs->keyboard_request_handler(rsp_seq,p_buff,length);
}

#ifdef BT_HFP_SUPPORT
void app_ibrt_send_switch_background_req(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SWITCH_BACKGROUND, p_buff, length);
}

void app_ibrt_switch_background_handler(uint16_t req_seq, uint8_t *p_buff, uint16_t length)
{
    bts_bt_conn_switch_background_handler(p_buff, length);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SWITCH_BACKGROUND, req_seq, p_buff, length);
}

void app_ibrt_switch_background_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    bts_bt_conn_switch_background_handler(p_buff, length);
}
#endif

#define APP_TWS_EXT_CMD_CORE_START_ID 0xe000

#define APP_TWS_EXT_CMD_TABLE_MAX_SIZE (3)

static app_tws_ext_cmd_table g_app_tws_ext_cmd_tables[APP_TWS_EXT_CMD_TABLE_MAX_SIZE];

bool app_ibrt_register_ext_cmd_table(const app_tws_ext_cmd_handler_t* first_cmd, uint16_t cmd_count)
{
    app_tws_ext_cmd_table *curr_table = NULL;

    for (int i = 0; i < APP_TWS_EXT_CMD_TABLE_MAX_SIZE; i += 1)
    {
        curr_table = g_app_tws_ext_cmd_tables + i;
        if (curr_table->ext_cmdtype == 0)
        {
            curr_table->ext_cmdtype = (first_cmd->ext_cmdcode & APP_TWS_EXT_CMDTYPE_MASK);
            curr_table->ext_cmd_count = cmd_count;
            curr_table->first_ext_cmd_handler = first_cmd;
            return true;
        }
    }

    return false;
}

static const app_tws_ext_cmd_handler_t *app_ibrt_find_ext_cmd_handler(uint16_t cmdcode)
{
    app_tws_ext_cmd_table *curr_table = NULL;
    const app_tws_ext_cmd_handler_t *cmd_handler = NULL;

    cmdcode = (cmdcode & APP_TWS_EXT_CMDCODE_MASK);

    for (int i = 0; i < APP_TWS_EXT_CMD_TABLE_MAX_SIZE; i += 1)
    {
        curr_table = g_app_tws_ext_cmd_tables + i;
        if (curr_table->ext_cmdtype && curr_table->ext_cmdtype == (cmdcode & APP_TWS_EXT_CMDTYPE_MASK))
        {
            for (int j = 0; j < curr_table->ext_cmd_count; j += 1)
            {
                cmd_handler = curr_table->first_ext_cmd_handler + j;
                if (cmd_handler->ext_cmdcode == cmdcode)
                {
                    return cmd_handler;
                }
            }
        }
    }

    return NULL;
}

void app_ibrt_tws_impl_send_ext_cmd(uint16_t cmdcode, app_tws_ext_cmd_head_t *cmd, uint32_t length)
{
    const app_tws_ext_cmd_handler_t *extcmd = app_ibrt_find_ext_cmd_handler(cmdcode);

    if (!extcmd)
    {
        LOG_D("%s cannot find ext cmdcode %04x", __func__, cmdcode);
        return;
    }

    if (!bts_tws_channel_is_connected())
    {
        return;
    }

    cmd->ext_cmdcode = cmdcode;

    cmd->ext_cmdseq = g_ibrt_cmdseq++;

    if (cmdcode & APP_TWS_EXT_CMD_RSP_BIT)
    {
        LOG_I("ibrt_core:-------TRS_RSP:%04x ext cmdcode=%s------->", cmd->ext_cmdseq, extcmd->ext_cmdcode_str);
    }
    else
    {
        LOG_I("ibrt_core:-------TRS:%04x ext cmdcode=%s------->", cmd->ext_cmdseq, extcmd->ext_cmdcode_str);
    }

    tws_besaud_extra_channel_send_data(cmd, length, (void *)(uintptr_t)(cmd->ext_cmdcode));
}

void app_ibrt_tws_send_ext_cmd(uint16_t cmdcode, app_tws_ext_cmd_head_t *cmd, uint32_t length)
{
    cmdcode = (cmdcode & APP_TWS_EXT_CMDCODE_MASK);
    app_ibrt_tws_impl_send_ext_cmd(cmdcode, cmd, length);
}

void app_ibrt_tws_send_ext_cmd_rsp(uint16_t cmdcode, app_tws_ext_cmd_head_t *cmd, uint32_t length)
{
    cmdcode = (cmdcode | APP_TWS_EXT_CMD_RSP_BIT);
    app_ibrt_tws_impl_send_ext_cmd(cmdcode, cmd, length);
}

void app_ibrt_ext_cmd_tx_done(uint16_t cmdcode)
{
    const app_tws_ext_cmd_handler_t *extcmd = NULL;

    extcmd = app_ibrt_find_ext_cmd_handler(cmdcode);

    if (extcmd)
    {
        LOG_I("ibrt_core:TXDONE:%04x ext cmdcode=%s", cmdcode, extcmd->ext_cmdcode_str);
    }
}

void app_ibrt_receive_ext_cmd(void* data, uint32_t length)
{
    app_tws_ext_cmd_head_t *extcmd = (app_tws_ext_cmd_head_t *)data;
    const app_tws_ext_cmd_handler_t *extcmd_handler = NULL;
    bool is_response = (extcmd->ext_cmdcode & APP_TWS_EXT_CMD_RSP_BIT) != 0;

    extcmd_handler = app_ibrt_find_ext_cmd_handler(extcmd->ext_cmdcode);

    if (!extcmd_handler)
    {
        LOG_D("%s cannot find ext cmdcode %04x handler", __func__, extcmd->ext_cmdcode);
        return;
    }

    extcmd->ext_cmdcode = (extcmd->ext_cmdcode & APP_TWS_EXT_CMDCODE_MASK);

    if (is_response)
    {
        LOG_I("ibrt_core:<-------RCV_RSP:%04x ext cmdcode=%s-------", extcmd->ext_cmdseq, extcmd_handler->ext_cmdcode_str);
    }
    else
    {
        LOG_I("ibrt_core:<-------RCV:%04x ext cmdcode=%s-------", extcmd->ext_cmdseq, extcmd_handler->ext_cmdcode_str);
    }

    if (extcmd_handler->ext_cmd_rx_handler)
    {
        extcmd_handler->ext_cmd_rx_handler(is_response, extcmd, length);
    }
    else
    {
        LOG_D("%s ext cmd %04x handler NULL", __func__, extcmd->ext_cmdcode);
    }
}

void app_tws_ibrt_allow_send_profile_init(app_tws_exchange_profile_immediate allow_send_profile_immediatelly)
{
    app_tws_ibrt_allow_send_profile_immediate = allow_send_profile_immediatelly;
}

#if BLE_AUDIO_ENABLED
void app_ibrt_notify_peer_bt_nv_recored_changed(uint8_t *p_buff, uint16_t length)
{
    if (bts_tws_channel_is_connected()) {
        if (!app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_NOTIFY_BT_NV_RECORED_CHANGED, p_buff, length)) {
            LOG_I("ibrt_tws_cmd:notify nv changed fail");
        }
    }
}

void app_ibrt_notify_peer_bt_nv_recored_changed_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->notify_peer_bt_nv_recored_changed_handler(p_buff, length);
    }
}

void app_ibrt_sync_remote_smp_device(uint8_t *p_buff, uint16_t length)
{
    if (bts_tws_channel_is_connected()) {
        if (!app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_REMOTE_SMP_DEV, p_buff, length)) {
            LOG_I("ibrt_tws_cmd:sync irk fail");
        }
    }
}

void app_ibrt_sync_remote_smp_device_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    const app_ibrt_cmd_ui_handler_cb *cbs = app_ibrt_conn_get_cmd_handler_cbs();
    if (cbs != NULL)
    {
        cbs->sync_deivce_irk_handler(p_buff, length);
    }
}

#endif

void app_ibrt_send_ctkd_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SHARE_BLE_CTKD_INFO, p_buff, length);
}

void app_ibrt_send_ctkd_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
#if (BLE_APP_SEC)
	if (btservice_cfg.ux_ble_ctkd_support)
    {
        if (*p_buff) {
            app_sec_store_and_sync_bt_info(p_buff + 1);
        } else {
            app_sec_store_and_sync_ble_info(p_buff + 1);
        }
    }
#endif
}

void app_ibrt_send_app_demo_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SEND_DEMO_APP_INFO, p_buff, length);
}

void app_ibrt_send_app_demo_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
#ifdef BLE_HOST_SUPPORT
    bes_ble_demo_app_tws_sync_info_recv_handler(p_buff, length);
#endif
}

extern void app_bis_selfscan_tws_sync_info_recv_handler(uint8_t *p_info, uint16_t len);

__attribute__((weak)) void app_bis_selfscan_tws_sync_info_recv_handler(uint8_t *p_info, uint16_t len)
{
    LOG_W("BIS selfscan sync info handler not implemented");
}

void app_ibrt_send_bis_selfscan_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SEND_BIS_SELFSCAN_INFO, p_buff, length);
}

void app_ibrt_send_bis_selfscan_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_bis_selfscan_tws_sync_info_recv_handler(p_buff, length);
}

#if BLE_AUDIO_ENABLED
void app_ibrt_aob_tws_sync_csip_sirk_key(uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_DEV_INFO, p_buff, length);
}

void app_ibrt_aob_tws_sync_csip_sirk_key_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    NV_RECORD_BLE_AUDIO_DEV_INFO_T *pInfo = (NV_RECORD_BLE_AUDIO_DEV_INFO_T *)p_buff;
    NV_RECORD_BLE_AUDIO_DEV_INFO_T *pInfoLocal = nv_record_bleaudio_get_ptr();
    if ((pInfoLocal) && (memcmp(pInfoLocal->sirk, pInfo->sirk, 16)))
    {
        pInfo->set_member = 1;
        nv_record_bleaudio_update_devinfo((uint8_t *)pInfo);
        bes_ble_aob_csip_if_update_sirk(pInfo->sirk, 16);
    }
}

void app_ibrt_aob_tws_exch_ble_audio_info(uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_EXCH_BLE_AUDIO_INFO, p_buff, length);
}

void app_ble_audio_share_gattc_service_info(uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_SHARE_SERVICE_INFO, p_buff, length);
}

void app_ble_audio_share_gattc_service_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    bes_ble_aob_service_recv_handler(p_buff, length);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SHARE_SERVICE_INFO, rsp_seq, p_buff, length);
}

void app_ibrt_aob_tws_exch_ble_audio_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_D("%s", __func__);
    bes_ble_aob_bis_tws_sync_state_req_handler(p_buff);
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_EXCH_BLE_AUDIO_INFO, rsp_seq, p_buff, length);
}

void app_ibrt_aob_tws_send_sync_us_since_latest_anchor_point_cmd(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_CAPTURE_US_SINCE_LATEST_ANCHOR, p_buff, length);
}

void app_ibrt_aob_tws_send_sync_capture_trigger_cmd(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(APP_TWS_CMD_REQ_TRIGGER_SYNC_CAPTURE, p_buff, length);
}
#endif

void app_ibrt_refill_frames(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_REFILL_FRAMES, p_buff, length);
}

void app_ibrt_refill_frames_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    uint8_t refill_frame =  *p_buff;
    LOG_I("receive slave refill frame -(%d)", refill_frame);
    app_tws_ibrt_audio_analysis_set_refill_frames(-refill_frame);

}

#ifdef IOS_IAP2_BLUETOOTH
void app_ibrt_iap2_sync_info(uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    uint8_t info_len = 0;
    uint8_t data[200] = {0};
    iap2_link_info_t link_info;

    memset(&link_info, 0, sizeof(iap2_link_info_t));

    link_info.type = IAP2_LINK_TYPE_BT;
    memcpy(&link_info.addr, p_buff, sizeof(bt_bdaddr_t));

    memcpy(data, (uint8_t*)&link_info, sizeof(iap2_link_info_t));

    info_len = btservice_iap2_save_ctxs((const bt_bdaddr_t *)p_buff, data+sizeof(iap2_link_info_t), sizeof(data)-sizeof(iap2_link_info_t));

    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_IAP2_INFO, data, info_len + sizeof(iap2_link_info_t));

    LOG_I("%s len %d", __func__, info_len + sizeof(iap2_link_info_t));
}

void app_ibrt_iap2_sync_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s len %d", __func__, length);
    btservice_iap2_restore_ctxs((const bt_bdaddr_t *)&(((iap2_link_info_t*)p_buff)->addr), p_buff+sizeof(iap2_link_info_t), length-sizeof(iap2_link_info_t));
}

#endif /* IOS_IAP2_BLUETOOTH  */

void app_ibrt_send_nv_app_mode_cmd(uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s", __func__);
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SEND_NV_APP_MODE, p_buff, length);
}

void app_ibrt_send_nv_app_mode_cmd_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s app_mode = %d", __func__, *p_buff);
    app_switch_mode(*p_buff, true);
}

#endif /* BT_SVC_MODULE_IBRT_ENABLED */
