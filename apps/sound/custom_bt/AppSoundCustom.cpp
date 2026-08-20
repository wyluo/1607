/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.22         v1.0
 *
 ****************************************************************************/
#include "AppSoundCustom.h"

#include "SoundApi.h"
#include "app_sound_debug.h"
#include "app_ui_api.h"
#include "app_vendor_cmd_evt.h"
#include "app_a2dp.h"
#include "bt_service.h"

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "bt_svc_lea_api.h"
#endif

#ifdef APP_SPEAKER_UI_ENABLE
#include "app_speaker_api.h"
#include "app_speaker_ui.h"
#include "speaker_prompt.h"
#endif
#include "bt_svc_lea_bc_source_api.h"
#include "app_bt_media_manager.h"
#include "factory_section.h"

void soundModeChanged(SoundMode mode)
{
    LOG_D("Custom:Mode[%s] Ready!!!", soundMode2str(mode));
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    struct app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    if (mode == MODE_TWS) {
        p_bt_device->ready_mode_type = SPEAKER_BT_TWS_MODE;
        if ((app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION) &&
            (p_tws_info->connect_status == SPEAKER_ACL_CONNECTED)) {
            app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
        } else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_ENTER_TWS_MODE) {
            app_speaker_ui_event_handler(SPEAKER_ACTION_W4_ENTER_TWS_MODE, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
        }
    }
    else if (mode == MODE_FREEMAN) {
        p_bt_device->ready_mode_type = SPEAKER_BT_FREEMAN_MODE;
        if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_ENTER_FREEMAN)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_ENTER_FREEMAN, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
        }
    }
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
    else if (mode == MODE_BIS)
    {
        p_bt_device->ready_mode_type = SPEAKER_BT_BIS_MODE;
        if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_ENTER_BIS)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_ENTER_BIS, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
        }
    }
#endif
#endif
}

void soundEvtRunComplete(SoundEvtPkt *evtPkt)
{
    LOG_D("Custom:Evt[%s] Complete", soundEvt2str(evtPkt->evt));
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    SPEAKER_ACTION_E action = SPEAKER_ACTION_END;

    switch (evtPkt->evt) {
        case SoundEvBtEnable:
            if (app_speaker_ctrl->business_device_type == BT_AND_WIFI_DEVICE_TYPE)
            {
                action = SPEAKER_ACTION_W4_ALL_DEVICE_READY;
            }
            else
            {
                action = SPEAKER_ACTION_BT_ENABLE_EVENT;
            }
            break;
        case SoundEvBtDisable:
            action = SPEAKER_ACTION_BT_DISABLE_EVENT;
            break;
        case SoundEvBtPairing:
            action = SPEAKER_ACTION_BT_ENTERPAIRING_EVENT;
            break;

        default:
            break;
    }
    app_speaker_ui_event_handler(action, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
#endif
}

static uint8_t custom_broadcast_id[3] = {1,2,3};

void soundBisSetParam(SoundBisParam *param)
{
    uint8_t bis_tran_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    uint8_t sync_policy = SOUND_BIS_SYNC_POLICY_BCAST_ID | SOUND_BIS_SYNC_POLICY_COMPANY_ID | SOUND_BIS_SYNC_POLICY_BCAST_NAME;
    uint16_t company_id       = 0x02B0;
    const char *broadcast_name = "BES_BCAST";
    static uint8_t adv_mfrs_data[5] = {0x11, 0x22, 0x33, 0x44, 0x55};

    memcpy(param->broadcast_id, custom_broadcast_id, 3);
    memcpy(param->encrypt_key, bis_tran_broadcast_key, 16);
    param->encrypt_enable    = true;
    param->adv_mfrs_data     = adv_mfrs_data;
    param->adv_mfrs_data_len = sizeof(adv_mfrs_data);
    param->bcast_name        = broadcast_name;
    param->company_id        = company_id;
    param->sync_policy       = sync_policy;
    LOG_I("Custom:Bis Param Set Complete,broadcast_id:");
    DUMP8("%02x",param->broadcast_id,3);
}

void soundBisSetParamBroadcastId(uint32_t broadcast_id)
{
    LOG_I("Custom:BisSetParamBroadcastId:%x",broadcast_id);

    uint8_t* bc_id = (uint8_t*)&broadcast_id;

    custom_broadcast_id[0] = bc_id[0];
    custom_broadcast_id[1] = bc_id[1];
    custom_broadcast_id[2] = bc_id[2];

    DUMP8("%02x",custom_broadcast_id,3);
}


void soundBisStreamStateChangeFunc(bool state, uint8_t role)
{
    LOG_I("[%s][%d]: stream state=%d role=%d", __FUNCTION__, __LINE__, state, role);
#ifdef APP_SPEAKER_UI_ENABLE
    app_speaker_ui_bis_stream_change(state, role);
#endif
}

void soundBisSinkReceiveManufacturerDataFunc(uint8_t *data, uint8_t len)
{
    LOG_I("[%s][%d]: receive User adv data:", __FUNCTION__, __LINE__);
    DUMP8("%02x ", data, len);
}

uint8_t soundBisMediaTypeConvert(uint8_t input_type)
{
    uint8_t out_type = BT_SVC_AUD_PATH_UNKONW;
#ifdef APP_SPEAKER_UI_ENABLE
    switch (input_type)
    {
        case SPEAKER_AUDIO_PCM_INPUT_LINEIN:
            out_type = BT_SVC_AUD_PATH_LINEIN;
            break;
        case SPEAKER_AUDIO_PCM_INPUT_WIFI:
            out_type = BT_SVC_AUD_PATH_WIFI;
            break;
        case SPEAKER_AUDIO_PCM_INPUT_USB:
            out_type = BT_SVC_AUD_PATH_USB;
            break;
        case SPEAKER_AUDIO_PCM_INPUT_BT:
            out_type = BT_SVC_AUD_PATH_A2DP;
            break;
        case SPEAKER_AUDIO_PCM_INPUT_SMF:
            out_type = BT_SVC_AUD_PATH_SMF;
            break;
        default:
            break;
    }

    LOG_I("[%s]: Sound Bis input media type:%d, out type:%d", __FUNCTION__, input_type, out_type);
#endif
    return out_type;
}

uint8_t soundBisGetInputMediaTypeFunc(void)
{
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    return app_speaker_ctrl->audio_input_info.use_audio_type;
#else
    return 0xff;
#endif
}

void soundBisSinkReceivePerManufacturerDataFunc(uint8_t *data, uint8_t len)
{
    LOG_I("[%s][%d]: receive User adv data:", __FUNCTION__, __LINE__);
    DUMP8("%02x ", data, len);
}

void soundBtGlobalStateCallback(ibrt_global_state_change_event *state)
{
    LOG_D("Custom:global_status changed = %d", state->state);


    switch (state->state) {
        case IBRT_BLUETOOTH_ENABLED:
#ifdef APP_SPEAKER_UI_ENABLE
            {
                app_speaker_init();
#ifndef WIFI_SPEAKER_UI_ENABLE
                app_speaker_ui_test_key_init();
#endif
                struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
                app_speaker_ctrl->bt_business_mode = SPEAKER_NORMAL_MODE;
                if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
                {
                    app_speaker_ui_event_entry(SPEAKER_UI_OPEN_EVENT);
                }
            }
#endif
            break;
        case IBRT_BLUETOOTH_DISABLED:
            break;
        default:
            break;
    }
}

void soundBtA2dpCallback(const bt_bdaddr_t *addr, ibrt_conn_a2dp_state_change *state)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x]A2dpStatus changed = %d",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->a2dp_state);
    } else {
        LOG_D("Custom:[d%x]A2dp_status changed = %d addr is NULL",
              state->device_id, state->a2dp_state);
    }

    switch (state->a2dp_state) {
        case IBRT_CONN_A2DP_IDLE:
            break;
        case IBRT_CONN_A2DP_OPEN:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_a2dp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_A2DP_CONNECTED);
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_A2DP_CONNECTE, 0);
#endif
            break;
        case IBRT_CONN_A2DP_CODEC_CONFIGURED:
            LOG_D("Custom:delay report support %d", state->delay_report_support);
            break;
        case IBRT_CONN_A2DP_STREAMING:
            LOG_D("Custom:A2dp Streaming");
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_a2dp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_A2DP_STREAM_STARTED);
#endif
            break;
        case IBRT_CONN_A2DP_SUSPENED:
            LOG_D("Custom:A2dp Suspened");
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_a2dp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_A2DP_STREAM_CLOSE);
#endif
            break;
        case IBRT_CONN_A2DP_CLOSED:
            LOG_D("Custom:A2dp Closed");
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_a2dp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_A2DP_DISCONNECTED);
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_A2DP_DISCONNECTE, 0);
#endif
            break;
        default:
            break;
    }
}

void soundBtHfpCallback(const bt_bdaddr_t *addr, ibrt_conn_hfp_state_change *state)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x]HfpStatus changed = %d",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->hfp_state);
    } else {
        LOG_D("Custom:[d%x]Hfp_status changed = %d addr is NULL",
              state->device_id, state->hfp_state);
    }

    switch (state->hfp_state) {
        case IBRT_CONN_HFP_SLC_DISCONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_DISCONNECTED);
#endif
            break;
        case IBRT_CONN_HFP_SLC_OPEN:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_CONNECTED);
#endif
            break;
        case IBRT_CONN_HFP_SCO_OPEN:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_sco_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_SCO_CONNECTED);
#endif
            break;
        case IBRT_CONN_HFP_SCO_CLOSED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_sco_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_SCO_DISCONNECTED);
#endif
            break;
        case IBRT_CONN_HFP_RING_IND:
            break;
        case IBRT_CONN_HFP_CALL_IND:
#ifdef APP_SPEAKER_UI_ENABLE
            if (state->ciev_status == 1) {
                app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_CALLNG);
            } else {
                app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_CONNECTED);
            }
#endif
            break;
        case IBRT_CONN_HFP_CALLSETUP_IND:
#ifdef APP_SPEAKER_UI_ENABLE
            if (state->ciev_status == 1) {
                app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_INCOMING_CALL);
            } else if (state->ciev_status == 2) {
                app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_OUTGOING_CALL);
            } else if (state->ciev_status == 0) {
                app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
                app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[state->device_id];
                if (p_remote_info->hfp_state != SPEAKER_BT_HFP_CALLNG) {
                    app_speaker_hfp_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_BT_HFP_CONNECTED);
                }
            }
#endif
            break;
        case IBRT_CONN_HFP_CALLHELD_IND:
            break;
        case IBRT_CONN_HFP_CIEV_SERVICE_IND:
            break;
        case IBRT_CONN_HFP_CIEV_SIGNAL_IND:
            break;
        case IBRT_CONN_HFP_CIEV_ROAM_IND:
            break;
        case IBRT_CONN_HFP_CIEV_BATTCHG_IND:
            break;
        case IBRT_CONN_HFP_SPK_VOLUME_IND:
            break;
        case IBRT_CONN_HFP_MIC_VOLUME_IND:
            break;
        case IBRT_CONN_HFP_IN_BAND_RING_IND:
            LOG_D("Custom:is in-band ring %d", state->in_band_ring_enable);
            // bta_tws_BSIR_command_event(state->in_band_ring_enable);
            break;
        case IBRT_CONN_HFP_VR_STATE_IND:
            break;
        case IBRT_CONN_HFP_AT_CMD_COMPLETE:
            break;
        default:
            break;
    }
}

void soundBtAvrcpCallback(const bt_bdaddr_t *addr, ibrt_conn_avrcp_state_change *state)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x]AvrcpStatus changed = %d",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->avrcp_state);
    } else {
        LOG_D("Custom:[d%x]Avrcp_status changed = %d addr is NULL",
              state->device_id, state->avrcp_state);
    }

    switch (state->avrcp_state) {
        case IBRT_CONN_AVRCP_DISCONNECTED:
            break;
        case IBRT_CONN_AVRCP_CONNECTED:
            break;
        case IBRT_CONN_AVRCP_VOLUME_UPDATED:
            LOG_D("Custom:volume %d %d%%", state->volume, state->volume * 100 / 128);
            break;
        case IBRT_CONN_AVRCP_REMOTE_CT_0104:
            LOG_D("Custom:remote ct 1.4 support %d volume %d", state->support, state->volume);
            break;
        case IBRT_CONN_AVRCP_REMOTE_SUPPORT_PLAYBACK_STATUS_CHANGED_EVENT:
            LOG_D("Custom:playback status support %d", state->support);
            break;
        case IBRT_CONN_AVRCP_PLAYBACK_STATUS_CHANGED:
            LOG_D("Custom:playback status %d", state->playback_status);
            break;
        case IBRT_CONN_AVRCP_PLAY_STATUS_CHANGED:
            LOG_D("Custom:playStatus=%d, pos/totle=[%d/%d]", state->playback_status, state->play_position, state->play_length);
            break;
        case IBRT_CONN_AVRCP_PLAY_POS_CHANGED:
            LOG_D("Custom:playPos=%d", state->play_position);
        default:
            break;
    }
}

void soundBtAvrcpMediaInfoCallback(const bt_bdaddr_t *addr, const avrcp_adv_rsp_parms_t *mediainforsp)
{
    LOG_D("Custom:[%02x:%02x:*:*:*:%02x] Media info update.",
          addr->address[0], addr->address[1], addr->address[5]);

    uint8_t num_of_elements = mediainforsp->element.numIds;
    for (int i = 0; i < num_of_elements && i < BTIF_AVRCP_NUM_MEDIA_ATTRIBUTES; i++) {
        if (mediainforsp->element.txt[i].length > 0) {
            LOG_D("Custom:MediaInfo:[%d] %s %d: %s", i,
                  avrcp_get_track_element_name(mediainforsp->element.txt[i].attrId),
                  mediainforsp->element.txt[i].length, mediainforsp->element.txt[i].string);
        }
    }
}

void soundBtNewlyPairedTwsCallback(const bt_bdaddr_t *addr)
{
    uint8_t *p = (uint8_t *)addr;
    LOG_D("Custom:newly tws paired.");
    LOG_D("tws_addr:  %02x:%02x:%02x:%02x:%02x:%02x",
          p[0], p[1], p[2], p[3], p[4], p[5]);
}

void soundBtNewlyPairedMobileCallback(const bt_bdaddr_t *addr)
{
    uint8_t *p = (uint8_t *)addr;
    LOG_D("Custom:newly mobile paired.");
    LOG_D("mob_addr:  %02x:%02x:%02x:%02x:%02x:%02x",
          p[0], p[1], p[2], p[3], p[4], p[5]);
}

void soundBtTwsParingStateChanged(ibrt_conn_pairing_state state, uint8_t reason_code)
{
    LOG_D("Custom:tws_pairing_state changed = %d with reason 0x%x", state, reason_code);

    switch (state) {
        case IBRT_CONN_PAIRING_IDLE:
            break;
        case IBRT_CONN_PAIRING_IN_PROGRESS:
            break;
        case IBRT_CONN_PAIRING_COMPLETE:
            break;
        default:
            break;
    }
}

void soundBtTwsAclStateChanged(ibrt_conn_tws_conn_state_event *state, uint8_t reason_code)
{
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    struct app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
#endif
    LOG_D("Custom:tws_acl_state changed = %d with reason 0x%x role %d", state->state.acl_state, reason_code, state->current_role);

    switch (state->state.acl_state) {
        case IBRT_CONN_ACL_CONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            p_tws_info->connect_status = SPEAKER_ACL_CONNECTED;
            if (speaker_adv_handle_get_tws_config_role() == SPEAKER_ROLE_SLAVE)
            {
                if ((reason_code > 0x47) || (reason_code == 0)) {
                } else  {
                    p_tws_info->connect_status = SPEAKER_ACL_DISCONNECTED;
                    LOG_D("Custom:tws_acl_state changed CONNECTE fail connect_status=%d; with reason 0x%x role %d",
                            app_speaker_ctrl->bt_device_info.tws_info.connect_status, reason_code, state->current_role);
                    app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG, SPEAKER_UI_CONNECT_FAILED, BT_DEVICE_TYPE);
                }
            }
#endif
            break;
        case IBRT_CONN_ACL_DISCONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            p_tws_info->connect_status = SPEAKER_ACL_DISCONNECTED;
            app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_DISCONNECTED, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
#endif
            break;
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
            break;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
#ifdef APP_SPEAKER_UI_ENABLE
            p_tws_info->connect_status = SPEAKER_ACL_DISCONNECTED;
            if (reason_code == BTIF_BEC_PERSONAL_DEVICE)
            {
                /* currently entering freeman mode */
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG, SPEAKER_UI_NOT_ACCEPT, BT_DEVICE_TYPE);
            }
            else {
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG, SPEAKER_UI_CONNECT_FAILED_PAGE_TIMEOUT, BT_DEVICE_TYPE);
            }
#endif
            break;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            if (state->current_role < SPEAKER_ROLE_UNKNOW) {
                p_tws_info->role = (SPEAKER_ROLE_E)state->current_role;
            } else {
                p_tws_info->role = SPEAKER_ROLE_UNKNOW;
            }

            if ((reason_code > 0x47) || (reason_code == 0)) {
                p_tws_info->connect_status = SPEAKER_ACL_PROFILES_CONNECTED;
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG, SPEAKER_UI_NO_ERROR, BT_DEVICE_TYPE);
                LOG_D("Custom:tws_acl_state changed CONNECTED connect_status=%d reason 0x%x role %d",app_speaker_ctrl->bt_device_info.tws_info.connect_status, reason_code, state->current_role);
            } else  {
                p_tws_info->connect_status = SPEAKER_ACL_DISCONNECTED;
                LOG_D("Custom:tws_acl_state changed CONNECTE fail connect_status=%d; with reason 0x%x role %d",app_speaker_ctrl->bt_device_info.tws_info.connect_status, reason_code, state->current_role);
                app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG, SPEAKER_UI_CONNECT_FAILED, BT_DEVICE_TYPE);
            }
#endif
            break;
        default:
            break;
    }
}

void soundBtMobileAclStateChanged(const bt_bdaddr_t *addr, ibrt_mobile_conn_state_event *state, uint8_t reason_code)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x]AclStatus changed = %d reason 0x%x",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->state.acl_state, reason_code);
    } else {
        LOG_D("Custom:[d%x]Acl state changed = %d reason 0x%x, addr is NULL",
              state->device_id, state->state.acl_state, reason_code);
    }

    switch (state->state.acl_state) {
        case IBRT_CONN_ACL_DISCONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_ACL_DISCONNECTED, reason_code);
#endif
            break;
        case IBRT_CONN_ACL_CONNECTING:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_ACL_CONNECTING, reason_code);
#endif
            break;
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_ACL_DISCONNECTED, reason_code);
#endif
            break;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_ACL_CONNECTED, reason_code);
#endif
            break;
        case IBRT_CONN_ACL_CONNECTED:
            break;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
            break;
        case IBRT_CONN_ACL_AUTH_COMPLETE:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_ACL_CONNECTED, reason_code);
#endif
            break;
        case IBRT_CONN_ACL_DISCONNECTING:
            break;
        case IBRT_CONN_ACL_UNKNOWN:
            break;
        default:
            break;
    }
}

void soundBtScoStateChanged(const bt_bdaddr_t *addr, ibrt_sco_conn_state_event *state, uint8_t reason_code)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x]ScoStatus changed = %d with reason 0x%x",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->state.sco_state, reason_code);
    } else {
        LOG_D("Custom:ScoState changed = %d with reason 0x%x", state->state.sco_state, reason_code);
    }

    switch (state->state.sco_state) {
        case IBRT_CONN_SCO_CONNECTED:
            break;
        case IBRT_CONN_SCO_DISCONNECTED:
            break;
        default:
            break;
    }
}

void soundBtIbrtRoleSwitchStatusChanged(const bt_bdaddr_t *addr, ibrt_conn_role_change_state state, bt_ibrt_role_t role)
{

    if (addr != NULL) {
        LOG_D("Custom:[%02x:%02x:*:*:*:%02x]ibrt role switch changed = %d with role 0x%x",
              addr->address[0], addr->address[1], addr->address[5], state, role);
    } else {
        LOG_D("Custom:ibrt role switch changed = %d with role 0x%x addr is NULL", state, role);
    }

    switch (state) {
        // this msg will be notified if initiate role switch
        case IBRT_CONN_ROLE_SWAP_INITIATED:
            break;
        // role switch complete,both sides will receice this msg
        case IBRT_CONN_ROLE_SWAP_COMPLETE:
            break;
        // nv role changed
        case IBRT_CONN_ROLE_CHANGE_COMPLETE:
            break;
        default:
            break;
    }
}

void soundBtIbrtStateChanged(const bt_bdaddr_t *addr, ibrt_connection_state_event *state, bt_ibrt_role_t role, uint8_t reason_code)
{
    if (addr != NULL) {
        LOG_D("Custom:[d%x][%02x:%02x:*:*:*:%02x] ibrt_state_changed = %d with reason 0x%x role=%d",
              state->device_id, addr->address[0], addr->address[1], addr->address[5], state->state.ibrt_state, reason_code, role);
    } else {
        LOG_D("Custom:[d%x] ibrt_state_changed = %d with reason 0x%x role=%d addr is NULL",
              state->device_id, state->state.ibrt_state, reason_code, role);
    }

    switch (state->state.ibrt_state) {
        case IBRT_CONN_IBRT_DISCONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_IBRT_ACL_DISCONNECTED, reason_code);
#endif
            break;
        case IBRT_CONN_IBRT_CONNECTED:
            break;
        case IBRT_CONN_IBRT_START_FAIL:
            break;
        case IBRT_CONN_IBRT_ACL_CONNECTED:
#ifdef APP_SPEAKER_UI_ENABLE
            app_speaker_bt_acl_state_handle(state->device_id, (device_addr_t *)addr, SPEAKER_IBRT_ACL_CONNECTED, reason_code);
#endif
            break;
        default:
            break;
    }
}

void soundBtAccessModeChanged(btif_accessible_mode_t accessMode)
{
    LOG_D("Custom:AccessMode changed=%d", accessMode);
#ifdef APP_SPEAKER_UI_ENABLE
    app_speaker_bt_access_mode_callback((uint8_t)accessMode);
#endif
    switch (accessMode) {
        case BTIF_BAM_NOT_ACCESSIBLE:
            break;
        case BTIF_BAM_GENERAL_ACCESSIBLE:
            break;
        case BTIF_BAM_LIMITED_ACCESSIBLE:
            break;
        case BTIF_BAM_CONNECTABLE_ONLY:
            break;
        case BTIF_BAM_DISCOVERABLE_ONLY:
            break;
        default:
            break;
    }
}

bool soundBtIncomingConnReqCallback(const bt_bdaddr_t *addr, const uint8_t *cod)
{
    if (addr == NULL) {
        LOG_D("Custom:Incoming_conn_req addr is NULL, reject");
        return false;
    }
    LOG_D("Custom:[%02x:%02x:*:*:*:%02x]Incoming_conn_req",
          addr->address[0], addr->address[1], addr->address[5]);
    return true;
}

bool soundBtExtraIncomingConnReqCallback(const bt_bdaddr_t *incoming_addr, const uint8_t *cod, bt_bdaddr_t *steal_addr)
{
    if (incoming_addr == NULL) {
        LOG_D("Custom:Extra_incoming_conn_req addr is NULL, reject");
        return false;
    }
    LOG_D("Custom:[%02x:%02x:*:*:*:%02x]Extra_incoming_conn_req",
          incoming_addr->address[0], incoming_addr->address[1], incoming_addr->address[5]);
    return true;
}

bool soundDisallowReconnectCallback(const bt_bdaddr_t* addr, const uint16_t active_event)
{
    LOG_D("Custom:Reconnect dev addr: %02x:%02x:*:*:*:%02x, event:0x%02x",
          addr->address[0], addr->address[1], addr->address[5], active_event);
    return false;
}

bool soundDisallowTwsRoleSwitchCallback()
{
    LOG_D("Custom:tws role switch ext-policy");
    return false;
}

static void soundEarbudEvtRunComplete(app_ui_evt_t evt)
{
    LOG_D("Earbud:evt=[%s] complete", app_ui_event_to_string(evt));
    switch (evt) {
        case APP_UI_EV_CASE_OPEN:
            break;
        case APP_UI_EV_CASE_CLOSE:
            break;
        case APP_UI_EV_TWS_PAIRING:
            break;
        case APP_UI_EV_ALL_DISCONNECT_SIG:
            break;
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
            break;
        case APP_UI_EV_TWS_CONNECT_SIG:
            break;

        default:
            break;
    }
}

void soundBtPairingModeEntry()
{
    LOG_D("Custom:Pairing Entry");
}

void soundBtPairingModeExit()
{
    LOG_D("Custom:Pairing Exit");
}

void soundBtTwsRoleSwitchCompleteCallback(bt_ui_role_t current_role, uint8_t errCode)
{
    LOG_D("Custom:TWS Role switch complete, role=%d, errorCode=%d", current_role, errCode);
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    if (current_role < SPEAKER_ROLE_UNKNOW) {
        p_tws_info->role = (SPEAKER_ROLE_E)current_role;
    } else {
        p_tws_info->role = SPEAKER_ROLE_UNKNOW;
    }
#endif
}

void soundBtPeerBoxStateUpdateCallback(bud_box_state box_state)
{
    LOG_D("Custom:peer box state update=%s", app_ui_box_state_to_string(box_state));
}

void soundBtVenderEventCallback(uint8_t evt_type, uint8_t *buffer, uint8_t length)
{
    uint8_t subcode = evt_type;

    LOG_D("Custom:Vender event, subcode=%d", subcode);

    switch (subcode) {
        case HCI_DBG_SNIFFER_INIT_CMP_EVT_SUBCODE:
            break;

        case HCI_DBG_IBRT_CONNECTED_EVT_SUBCODE:
            break;

        case HCI_DBG_IBRT_DISCONNECTED_EVT_SUBCODE:
            break;

        case HCI_DBG_IBRT_SWITCH_COMPLETE_EVT_SUBCODE:
            break;

        case HCI_NOTIFY_CURRENT_ADDR_EVT_CODE:
            break;

        case HCI_DBG_TRACE_WARNING_EVT_CODE:
            break;

        case HCI_SCO_SNIFFER_STATUS_EVT_CODE:
            break;

        case HCI_DBG_RX_SEQ_ERROR_EVT_SUBCODE:
            break;

        case HCI_LL_MONITOR_EVT_CODE:
            break;

        case HCI_GET_TWS_SLAVE_MOBILE_RSSI_CODE:
            break;

        default:
            break;
    }
}

static ibrt_link_status_changed_cb_t link_status_cbs = {
    .ibrt_global_state_changed                  = soundBtGlobalStateCallback,
    .ibrt_a2dp_state_changed                    = soundBtA2dpCallback,
    .ibrt_hfp_state_changed                     = soundBtHfpCallback,
    .ibrt_avrcp_state_changed                   = soundBtAvrcpCallback,
    .ibrt_tws_pairing_changed                   = soundBtTwsParingStateChanged,
    .ibrt_tws_acl_state_changed                 = soundBtTwsAclStateChanged,
    .ibrt_mobile_acl_state_changed              = soundBtMobileAclStateChanged,
    .ibrt_sco_state_changed                     = soundBtScoStateChanged,
    .ibrt_tws_role_switch_status_ind            = soundBtIbrtRoleSwitchStatusChanged,
    .ibrt_ibrt_state_changed                    = soundBtIbrtStateChanged,
    .ibrt_access_mode_changed                   = soundBtAccessModeChanged,
};

static ibrt_mgr_status_changed_cb_t mgr_status_cbs = {
    .ibrt_mgr_event_run_comp_hook               = soundEarbudEvtRunComplete,
    .ibrt_mgr_pairing_mode_entry_hook           = soundBtPairingModeEntry,
    .ibrt_mgr_pairing_mode_exit_hook            = soundBtPairingModeExit,
    .ibrt_mgr_tws_role_switch_comp_hook         = soundBtTwsRoleSwitchCompleteCallback,
    .peer_box_state_update_hook                 = soundBtPeerBoxStateUpdateCallback,
};

static ibrt_ext_conn_policy_cb_t conn_policy_cbs = {
    .accept_incoming_conn_req_hook              = soundBtIncomingConnReqCallback,
    .accept_extra_incoming_conn_req_hook        = soundBtExtraIncomingConnReqCallback,
    .disallow_start_reconnect_mob_hook          = soundDisallowReconnectCallback,
    .disallow_tws_role_switch_hook              = soundDisallowTwsRoleSwitchCallback,
};

#if BLE_AUDIO_ENABLED
static void soundLeaAdvStateChanged(AOB_ADV_STATE_T state, AOB_ADV_TYPE_T type, uint8_t err_code)
{
    LOG_D("Custom:LEA:adv state changed=%d", state);
    switch (state) {
        case AOB_ADV_START:
            break;
        case AOB_ADV_STOP:
            break;
        case AOB_ADV_FAILED:
            break;
        default:
            break;
    }
}

static void soundLeaMobAclStateChanged(uint8_t conidx, const ble_bdaddr_t *addr, AOB_ACL_STATE_T state, uint8_t errCode)
{
    LOG_D("Custom:LEA:[%d][%02x:%02x:*:*:*:%02x]Acl state changed=%d, errcode=0x%x",
          conidx, addr->addr[0], addr->addr[1], addr->addr[5], state, errCode);

    switch (state) {
        case AOB_ACL_DISCONNECTED:
            break;
        case AOB_ACL_CONNECTING:
            break;
        case AOB_ACL_FAILED:
            break;
        case AOB_ACL_CONNECTED:
            break;
        /* report bond success after encrypt success, so will not report encrypt success later */
        case AOB_ACL_BOND_SUCCESS:
            break;
        case AOB_ACL_BOND_FAILURE:
            break;
        case AOB_ACL_ENCRYPT:
            break;
        case AOB_ACL_ATTR_BOND:
            break;
        case AOB_ACL_DISCONNECTING:
            break;
    }
}

static void soundLeaVolChanged(uint8_t con_lid, uint8_t volume, uint8_t mute)
{
    LOG_D("Custom:LEA:[%d] vol=%d, mute=%d", con_lid, volume, mute);
}

static void soundLeaVocsOffsetChanged(int16_t offset, uint8_t output_lid)
{
    LOG_D("Custom:LEA:vocs offset=%d, output_lid=%d", offset, output_lid);
}

static void soundLeaVocsBondDataChanged(uint8_t output_lid, uint8_t cli_cfg_bf)
{
    LOG_D("Custom:LEA:vocs bond data=%d, output_lid=%d", cli_cfg_bf, output_lid);
}

static void soundLeaMediaTrackChanged(uint8_t con_lid)
{
    LOG_D("Custom:LEA:mob[%d] media trace changed", con_lid);
}

static void soundLeaMediaStreamStatusChanged(uint8_t con_lid, uint8_t ase_lid, AOB_MGR_STREAM_STATE_E state)
{
    LOG_D("Custom:LEA:mob[%d] ase_id=%d, stream_state=%d", con_lid, ase_lid, state);
}

static void soundLeaMediaPlaybackStatusChanged(uint8_t con_lid, AOB_MGR_PLAYBACK_STATE_E state)
{
    LOG_D("Custom:LEA:mob[%d] media_pb_status_changed=%d", con_lid, state);

    switch (state) {
        case AOB_MGR_PLAYBACK_STATE_INACTIVE:
            break;
        case AOB_MGR_PLAYBACK_STATE_PLAYING:
            break;
        case AOB_MGR_PLAYBACK_STATE_PAUSED:
            break;
        case AOB_MGR_PLAYBACK_STATE_SEEKING:
            break;
        default:
            break;
    }
}

static void soundLeaMediaMicStateChanged(uint8_t mute)
{
    LOG_D("Custom:LEA:media mic mute=%d", mute);
}

static void soundLeaMediaIsoLinkQualityChanged(AOB_ISO_LINK_QUALITY_INFO_T *param)
{
    LOG_D("Custom:LEA:Iso link quality");
}

static void soundLeaMediaPacsCccdWrittenChanged(uint8_t con_lid)
{
    LOG_D("Custom:LEA:mob[%d] pacs cccd writen", con_lid);
}

static void soundLeaCallStateChanged(uint8_t con_lid, void *param)
{
    AOB_SINGLE_CALL_INFO_T *call_state_changed = (AOB_SINGLE_CALL_INFO_T *)param;

    LOG_D("Custom:LEA:mob[%d] call state changed=%d", con_lid, call_state_changed->state);

    switch (call_state_changed->state) {
        case AOB_CALL_STATE_INCOMING:
            break;
        case AOB_CALL_STATE_DIALING:
            break;
        case AOB_CALL_STATE_ALERTING:
            break;
        case AOB_CALL_STATE_ACTIVE:
            break;
        case AOB_CALL_STATE_LOCAL_HELD:
            break;
        case AOB_CALL_STATE_REMOTE_HELD:
            break;
        case AOB_CALL_STATE_LOCAL_AND_REMOTE_HELD:
            break;
        case AOB_CALL_STATE_IDLE:
            break;
        default:
            break;
    }
}

static void soundLeaCallSrvSignalStrengthValueChanged(uint8_t con_lid, uint8_t value)
{
    LOG_D("Custom:LEA:mob[%d] call srv signal strength value=%d", con_lid, value);
}

static void soundLeaCallStatusFlagsChanged(uint8_t con_lid, bool inband_ring, bool silent_mode)
{
    LOG_D("Custom:LEA:mob[%d] call status, inband_ring=%d, slient_mode=%d", con_lid, inband_ring, silent_mode);
}

static void soundLea_call_ccp_opt_supported_opcode_ind_cb(uint8_t con_lid, bool local_hold_op_supported, bool join_op_supported)
{
    LOG_D("Custom:LEA:mob[%d] call ccp opt local_hold_op_supported=%d, join_op_supported=%d", con_lid, local_hold_op_supported, join_op_supported);
}

static void soundLeaCallTerminateReasonChanged(uint8_t con_lid, uint8_t call_id, uint8_t reason)
{
    LOG_D("Custom:LEA:mob[%d] call[%d] terminate reason=%d", con_lid, call_id, reason);
}

static void soundLeaCallIncomingNumberInfChanged(uint8_t con_lid, uint8_t url_len, uint8_t *url)
{
    LOG_D("Custom:LEA:mob[%d] call incoming number inf", con_lid);
}

static void soundLeaAobCallSvcChanged(uint8_t con_lid)
{
    LOG_D("Custom:LEA:mob[%d] AOB call svc changed", con_lid);
}

static void soundLeaCallActionResultChanged(uint8_t con_lid, void *param)
{
    LOG_D("Custom:LEA:mob[%d] call action result changed", con_lid);
}

static void soundLeaBisSinkStatusChanged(uint8_t grp_lid, uint8_t state, uint32_t stream_pos_bf)
{
    //states see app_gaf_bap_bc_sink_state.
    //APP_GAF_BAP_BC_SINK_LOST means sink lost bis sync
    LOG_I("Custom:LEA:bis grp_lid:[%d] state changed:%x ", grp_lid,state);
}

static void soundLeaBisSinkStreamStatusInd(uint8_t grp_lid, bool status)
{
    LOG_D("Custom:LEA:bis lid(%d) stream state change to %d", grp_lid, status);
#ifdef APP_SPEAKER_UI_ENABLE
    app_speaker_bis_stream_state_handle(status);
#endif
}

static void soundLeaBisDelegSrcAddInd(uint8_t src_lid, uint8_t con_lid, uint8_t pa_sync_req)
{
    LOG_D("Custom:LEA:deleg add bis src_lid=%d,con_lid=%d,pa_sync_req=%d", src_lid, con_lid, pa_sync_req);
}

static bts_ble_audio_event_cb_t custom_ui_le_audio_event_cb = {
    .ble_audio_adv_state_changed                = soundLeaAdvStateChanged,
    .mob_acl_state_changed                      = soundLeaMobAclStateChanged,
    .vol_changed_cb                             = soundLeaVolChanged,
    .vocs_offset_changed_cb                     = soundLeaVocsOffsetChanged,
    .vocs_bond_data_changed_cb                  = soundLeaVocsBondDataChanged,
    .media_track_change_cb                      = soundLeaMediaTrackChanged,
    .media_stream_status_change_cb              = soundLeaMediaStreamStatusChanged,
    .media_playback_status_change_cb            = soundLeaMediaPlaybackStatusChanged,
    .media_mic_state_cb                         = soundLeaMediaMicStateChanged,
    .media_iso_link_quality_cb                  = soundLeaMediaIsoLinkQualityChanged,
    .media_pacs_cccd_written_cb                 = soundLeaMediaPacsCccdWrittenChanged,
    .call_state_change_cb                       = soundLeaCallStateChanged,
    .call_srv_signal_strength_value_ind_cb      = soundLeaCallSrvSignalStrengthValueChanged,
    .call_status_flags_ind_cb                   = soundLeaCallStatusFlagsChanged,
    .call_ccp_opt_supported_opcode_ind_cb       = soundLea_call_ccp_opt_supported_opcode_ind_cb,
    .call_terminate_reason_ind_cb               = soundLeaCallTerminateReasonChanged,
    .call_incoming_number_inf_ind_cb            = soundLeaCallIncomingNumberInfChanged,
    .call_svc_changed_ind_cb                    = soundLeaAobCallSvcChanged,
    .call_action_result_ind_cb                  = soundLeaCallActionResultChanged,
    .ble_bis_sink_status_cb                     = soundLeaBisSinkStatusChanged,
    .ble_bis_sink_stream_status_cb              = soundLeaBisSinkStreamStatusInd,
    .ble_bis_deleg_source_add_ri_cb             = soundLeaBisDelegSrcAddInd,
};

#endif /* #if BLE_AUDIO_ENABLED  */

void soundBtNewlyPairedDeviceCallback(const uint8_t *addr)
{
    bt_bdaddr_t btAddr;
    memcpy(&btAddr, addr, sizeof(btAddr));

    if (soundIsTwsAddress(&btAddr)) {
        soundBtNewlyPairedTwsCallback(&btAddr);
    } else {
        soundBtNewlyPairedMobileCallback(&btAddr);
    }
}

static void soundRegisterEarbudCalbacks(void)
{
    app_avrcp_reg_media_info_report_callback(soundBtAvrcpMediaInfoCallback);

    app_ui_register_link_status_callback(&link_status_cbs);

    app_ui_register_mgr_status_callback(&mgr_status_cbs);

    app_ui_register_ext_conn_policy_callback(&conn_policy_cbs);

    nv_record_bt_device_register_newly_paired_device_callback(NEW_DEVICE_CB_USER1, soundBtNewlyPairedDeviceCallback);
}

void soundCustomConfig(void)
{
    bta_tws_attributes_t config;
    SoundEventCallback event_callback = {0};

    // zero init the config
    memset(&config, 0, sizeof(bta_tws_attributes_t));

    // freeman mode config, default should be false
    config.freeman_enable                                   = true;

    // enable sdk lea adv strategy, default should be true
    config.sdk_lea_adv_enable                               = false;

    // pairing mode timeout value config
    config.pairing_timeout_value                            = IBRT_UI_DISABLE_BT_SCAN_TIMEOUT;

    // passive enter pairing when no mobile record, the default should be false
    config.enter_pairing_on_empty_record                    = false;

    // passive enter pairing when reconnect failed, the default should be false
    config.enter_pairing_on_reconnect_mobile_failed         = false;

    // passive enter pairing when mobile disconnect, the default should be false
    config.enter_pairing_on_mobile_disconnect               = false;

    // exit pairing when peer close, the default should be true
    config.exit_pairing_on_peer_close                       = true;

    // exit pairing when a2dp or hfp streaming, the default should be true
    config.exit_pairing_on_streaming                        = true;

    // disconnect remote devices when entering pairing mode actively
    config.paring_with_disc_mob_num                         = BTA_TWS_PAIRING_DISC_NONE;

    // disconnect SCO or not when accepting phone connection in pairing mode
    config.pairing_with_disc_hf_cfg                         = true;

    //set nv master to tws master for lea connection
    config.pairing_with_set_nv_master_as_master             = true;

    // disconnect tws immediately when single bud closed in box
    config.disc_tws_imm_on_single_bud_closed                = false;

    // close box delay disconnect tws timeout
    config.close_box_delay_tws_disc_timeout                 = IBRT_UI_CLOSE_BOX_DEFAULT_DELAY_DISCONNECT_TWS_TIME;

    // wait time before launch reconnect event
    config.reconnect_mobile_wait_response_timeout           = IBRT_UI_RECONNECT_MOBILE_WAIT_RESPONSE_TIMEOUT;

    // reconnect event internal config wait timer when tws disconnect
    config.reconnect_tws_wait_ready_timeout                 = IBRT_UI_TWS_RECONNECT_WAIT_READY_TIMEOUT;
    config.nv_master_reconnect_tws_wait_response_timeout    = IBRT_UI_NV_MASTER_RECONNECT_TWS_WAIT_RESPONSE_TIMEOUT;
    config.nv_slave_reconnect_tws_wait_response_timeout     = IBRT_UI_NV_SLAVE_RECONNECT_TWS_WAIT_RESPONSE_TIMEOUT;

    config.check_plugin_excute_closedbox_event              = true;

    // if tws&mobile disc, reconnect tws first until tws connected then reconn mobile
    config.delay_reconn_mob_until_tws_connected             = false;

    config.delay_reconn_mob_max_times                       = IBRT_UI_DELAY_RECONN_MOBILE_MAX_TIMES;

    // open box reconnect mobile times config
    config.open_reconnect_mobile_max_times                  = IBRT_UI_OPEN_RECONNECT_MOBILE_MAX_TIMES;

    // open box reconnect tws times config
    config.open_reconnect_tws_max_times                     = IBRT_UI_OPEN_RECONNECT_TWS_MAX_TIMES;

    // connection timeout reconnect mobile times config
    config.reconnect_mobile_max_times                       = IBRT_UI_RECONNECT_MOBILE_MAX_TIMES;

    // connection timeout reconnect tws times config
    config.reconnect_tws_max_times                          = IBRT_UI_RECONNECT_TWS_MAX_TIMES;

    // connection timeout reconnect ibrt times config
    config.reconnect_ibrt_max_times                         = IBRT_UI_RECONNECT_IBRT_MAX_TIMES;

    // controller basband monitor
    config.lowlayer_monitor_enable                          = true;
    config.llmonitor_report_format                          = REP_FORMAT_PACKET;
    config.llmonitor_report_count                           = 1000;
    //  config.llmonitor_report_format                      = REP_FORMAT_TIME;
    //  config.llmonitor_report_count                       = 1600;////625us uint

    // tws connection supervision timeout
    config.tws_connection_timeout                           = IBRT_UI_TWS_CONNECTION_TIMEOUT;

    config.connect_no_03_timeout                            = CONNECT_NO_03_TIMEOUT;
    config.disconnect_no_05_timeout                         = DISCONNECT_NO_05_TIMEOUT;

    config.tws_switch_tx_data_protect                       = true;

    config.profile_concurrency_supported                    = true;

    config.support_steal_connection                         = true;
    config.support_steal_connection_in_sco                  = false;
    config.support_steal_connection_in_a2dp_steaming        = true;

    config.allow_sniff_in_sco                               = false;

    config.always_interlaced_scan                           = true;

    config.disallow_reconnect_bt_device_in_streaming_state  = false;

    config.disallow_reconnect_tws_in_streaming_state        = false;

    config.open_without_auto_reconnect                      = false;

    config.without_reconnect_when_fetch_out_wear_up         = false;

    config.reject_same_cod_device_conn_req                  = true;

    config.is_changed_to_ui_master_on_tws_disconnected      = false;

    app_ui_register_vender_event_update_ind(soundBtVenderEventCallback);
    app_ui_reconfig_env(&config);

    event_callback.modeReadyFunc      = soundModeChanged;
    event_callback.evtRunCompleteFunc = soundEvtRunComplete;
    event_callback.bisSetParamFunc    = soundBisSetParam;
    event_callback.bisStreamStateChangeFunc   = soundBisStreamStateChangeFunc;
    event_callback.bisSinkReceiveMfrsDataFunc = soundBisSinkReceiveManufacturerDataFunc;
    event_callback.bisSinkReceivePerMfrsDataFunc = soundBisSinkReceivePerManufacturerDataFunc;
    event_callback.bisGetInputMediaTypeFunc = soundBisGetInputMediaTypeFunc;
    soundRegisterEvtCallback(event_callback);
    soundRegisterEarbudCalbacks();
#if BLE_AUDIO_ENABLED
    bts_lea_register_audio_event_callback(&custom_ui_le_audio_event_cb);
#endif
}

INIT_APP_SOUND_EXPORT(soundCustomConfig);
