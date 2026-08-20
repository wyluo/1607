
/***************************************************************************
 *
 * Copyright 2023-2030 BES.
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
#include "platform_bt_downlink_adapter.h"
#include "platform_bt_uplink_adapter.h"
#include "earbud_ux_api.h"
#include "bta_tws_audio_api.h"
#include "bta_bt_api.h"
#include "bta_tws_ux_api.h"

#define CUSTOM_ADAPTER_TEST(str, ...) TR_INFO(TR_MOD(BT_SVC), "[cat]: " str, ##__VA_ARGS__)

typedef struct {
    uint8_t avrcp_error_reason;
    uint8_t a2dp_error_reason;
    uint8_t hfp_error_reason;
    uint8_t rfcomm_error_reason;
} platform_profile_error_state_t;

static custom_a2dp_callback_fn_t       custom_a2dp_fn ={0};
static custom_hfp_callback_fn_t        custom_hfp_fn ={0};
static custom_avrcp_callback_fn_t      custom_avrcp_fn ={0};
static custom_mobile_acl_callback_fn_t custom_mobile_acl_fn ={0};
static custom_tws_callback_fn_t        custom_tws_fn ={0};
static platform_profile_error_state_t  platform_profile_error_state = {0};

call_state_tracker_t g_call_tracker;
POSSIBLY_UNUSED uint8_t curr_call_state = BT_HFP_CALL_NONE;
POSSIBLY_UNUSED uint8_t curr_call_setup_state = BT_HFP_CALL_SETUP_NONE;

custom_a2dp_callback_fn_t *custom_bt_get_a2dp_fn(void)
{
    return &custom_a2dp_fn;
}
custom_hfp_callback_fn_t *custom_bt_get_hfp_fn(void)
{
    return &custom_hfp_fn;
}
custom_avrcp_callback_fn_t *custom_bt_get_avrcp_fn(void)
{
    return &custom_avrcp_fn;
}
custom_mobile_acl_callback_fn_t *custom_bt_get_acl_fn(void)
{
    return &custom_mobile_acl_fn;
}
custom_tws_callback_fn_t *custom_bt_get_tws_fn(void)
{
    return &custom_tws_fn;
}

void custom_bt_register_callbacks(
    void* connected_callback,
    void* disconnected_callback,
    void* media_type_callback,
    custom_bt_protocol_t profile_id)
{
    switch(profile_id)
    {
        case CUSTOM_BT_PROTOCOL_A2DP:
                custom_a2dp_fn.report_a2dp_profile_connected = (custom_report_a2dp_profile_connected)connected_callback;
                custom_a2dp_fn.report_a2dp_profile_disconnected = (custom_report_a2dp_profile_disconnected)disconnected_callback;
                custom_a2dp_fn.update_avdtp_media_type = (custom_update_avdtp_media_type)media_type_callback;
            break;
        case CUSTOM_BT_PROTOCOL_HFP:
                custom_hfp_fn.report_hfp_profile_connected = (custom_report_hfp_profile_connected)connected_callback;
                custom_hfp_fn.report_hfp_profile_disconnected = (custom_report_hfp_profile_disconnected)disconnected_callback;
            break;
        case CUSTOM_BT_PROTOCOL_AVRCP:
                custom_avrcp_fn.report_avrcp_profile_connected = (custom_report_avrcp_profile_connected)connected_callback;
                custom_avrcp_fn.report_avrcp_profile_disconnected = (custom_report_avrcp_profile_disconnected)disconnected_callback;
            break;
        default:
            break;
    }
}

void custom_adapter_remote_name_state_changed(const bt_bdaddr_t *addr, const uint8_t* remote_name, uint8_t len)
{
    if (remote_name == NULL || addr == NULL || len == 0)
    {
        CUSTOM_ADAPTER_TEST("[%s] invalid address/name/len, check parameters!!!", __func__);
        return;
    }
    CUSTOM_ADAPTER_TEST("[%s]addr:%02x....%02x",__func__,addr->address[0],addr->address[5]);
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr(addr, &tmp_addr);
    //just report the mobile-name to custom
    if (custom_mobile_acl_fn.report_mobile_acl_remote_name && !bta_tws_is_tws_addr(addr))
    {
        CUSTOM_ADAPTER_TEST("[%s] %s",__func__,remote_name);
        custom_mobile_acl_fn.report_mobile_acl_remote_name(tmp_addr, (char*)remote_name, len);
    }
}

void custom_adapter_sco_connection_state_changed(const bt_bdaddr_t *address, bt_connection_state_t state, bt_sco_param_t *param)
{

}

uint8_t platform_get_bt_profile_connected_fail(custom_bt_protocol_t profile_id)
{
    uint8_t error_code = 0;

    switch (profile_id)
    {
        case CUSTOM_BT_PROTOCOL_A2DP:
            error_code = platform_profile_error_state.a2dp_error_reason;
            break;
        case CUSTOM_BT_PROTOCOL_HFP:
            error_code = platform_profile_error_state.hfp_error_reason;
            break;
        case CUSTOM_BT_PROTOCOL_AVRCP:
            error_code = platform_profile_error_state.avrcp_error_reason;
            break;
        case CUSTOM_BT_PROTOCOL_RFCOMM:
            error_code = platform_profile_error_state.rfcomm_error_reason;
            break;
        default:
            break;
    }
    return error_code;
}

void custom_adapter_a2dp_state_changed(const bt_bdaddr_t *addr, ibrt_conn_a2dp_state_change *state)
{
    if (state == NULL || addr == NULL)
    {
        return;
    }
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state->a2dp_state,addr->address[0],addr->address[5]);
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr(addr, &tmp_addr);
    switch (state->a2dp_state)
    {
        case IBRT_CONN_A2DP_OPEN:
            if (custom_a2dp_fn.report_a2dp_profile_connected != NULL)
            {
                custom_a2dp_fn.report_a2dp_profile_connected(tmp_addr);
            }
            break;
        case IBRT_CONN_A2DP_CLOSED:
            break;
        case IBRT_CONN_A2DP_STREAMING:
            if (custom_a2dp_fn.report_avrcp_avdtp_start != NULL)
            {
                custom_a2dp_fn.report_avrcp_avdtp_start(tmp_addr);
            }
            break;
        case IBRT_CONN_A2DP_SUSPENED:
            if (custom_a2dp_fn.report_avrcp_avdtp_suspend != NULL)
            {
                custom_a2dp_fn.report_avrcp_avdtp_suspend(tmp_addr);
            }
            break;
        case IBRT_CONN_A2DP_UNKOWN_CMD:
            {
                custom_base_bt_std_addr_t report_addr;
                convert_bt_little_addr_to_vivo_addr(addr, &report_addr);

                if ((state->cmd->cmd_id == 0x30) && state->cmd->data_len > 0)
                {
                    bta_a2dp_accept_unknown_cmd(addr, state->cmd, true);
                    if (custom_a2dp_fn.update_avdtp_media_type != NULL)
                    {
                        custom_a2dp_fn.update_avdtp_media_type(report_addr, state->cmd->cmd_data, state->cmd->data_len);

                    }
                }
                else if(state->cmd->cmd_id == 0x31)
                {
                    //todo
                }
            }
            break;
        case IBRT_CONN_A2DP_IDLE:
            platform_profile_error_state.a2dp_error_reason = state->disc_reason;
            if (custom_a2dp_fn.report_a2dp_profile_disconnected != NULL)
            {
                custom_a2dp_fn.report_a2dp_profile_disconnected(tmp_addr,
                    platform_profile_error_state.a2dp_error_reason);
            }
            break;
        default:
            break;
    }
}
void init_call_state_tracker(call_state_tracker_t *tracker)
{
    tracker->last_call_state = BT_HFP_CALL_NONE;
    tracker->last_call_setup_state = BT_HFP_CALL_SETUP_NONE;
}
bool is_current_call_valid(uint8_t call_state, uint8_t call_setup_state)
{
    CUSTOM_ADAPTER_TEST("call:%d call_set_up:%d",call_state,call_setup_state);
    if (call_state == BT_HFP_CALL_ACTIVE)
    {
        return true;
    }
    if (call_setup_state == BT_HFP_CALL_SETUP_IN ||
        call_setup_state == BT_HFP_CALL_SETUP_OUT ||
        call_setup_state == BT_HFP_CALL_SETUP_ALERT)
    {
        return true;
    }
    return false;
}
bool is_call_hung_up(
    call_state_tracker_t *tracker,
    uint8_t current_call_state,
    uint8_t current_call_setup_state)
{
    bool before_valid = is_current_call_valid(
        tracker->last_call_state,
        tracker->last_call_setup_state);
    bool now_valid = is_current_call_valid(
        current_call_state,
        current_call_setup_state);
    CUSTOM_ADAPTER_TEST("before:%d now:%d",before_valid,now_valid);
    // If it was valid before but not now, it indicates that the call has been hung up
    if (before_valid && !now_valid)
    {
        return true;
    }
    return false;
}
// Update the tracker status
void update_call_state_tracker(
    call_state_tracker_t *tracker,
    uint8_t current_call_state,
    uint8_t current_call_setup_state)
{
    tracker->last_call_state = current_call_state;
    tracker->last_call_setup_state = current_call_setup_state;
}
void custom_adapter_hfp_state_changed(const bt_bdaddr_t *addr, ibrt_conn_hfp_state_change *state)
{
    if (state == NULL || addr == NULL)
    {
        return;
    }
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state->hfp_state,addr->address[0],addr->address[5]);
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr(addr, &tmp_addr);
    switch (state->hfp_state)
    {
        case IBRT_CONN_HFP_SLC_DISCONNECTED:
        {
            if (custom_hfp_fn.report_hfp_profile_disconnected != NULL)
            {
                custom_hfp_fn.report_hfp_profile_disconnected(tmp_addr);
            }
            if (custom_hfp_fn.report_hfp_rfcomm_disconnectd != NULL)
            {
                if (bta_get_device_id_by_addr((bt_bdaddr_t *)addr) != 0xff)
                {
                    //custom_hfp_fn.report_hfp_rfcomm_disconnectd(tmp_addr, btif_hfp_get_rfcomm_dlci((const bt_bdaddr_t *)addr));
                }
            }
            if (custom_hfp_fn.report_hfp_slc_disconnected != NULL)
            {
                custom_hfp_fn.report_hfp_slc_disconnected(tmp_addr, state->error_code);
            }
            break;
        }
        case IBRT_CONN_HFP_SLC_OPEN:
        {
            if (custom_hfp_fn.report_hfp_profile_connected != NULL)
            {
                custom_hfp_fn.report_hfp_profile_connected(tmp_addr);
            }
            if (custom_hfp_fn.report_hfp_slc_connected != NULL)
            {
                custom_hfp_fn.report_hfp_slc_connected(tmp_addr);
            }
            break;
        }
        case IBRT_CONN_HFP_SCO_OPEN:
            if (custom_hfp_fn.report_hfp_audio_connected != NULL)
            {
                custom_hfp_fn.report_hfp_audio_connected(tmp_addr);
            }
            break;
        case IBRT_CONN_HFP_SCO_CLOSED:
            CUSTOM_ADAPTER_TEST("%s is_hung_up:%d",__func__,is_call_hung_up(&g_call_tracker, curr_call_state, curr_call_setup_state));
            if (custom_hfp_fn.report_hfp_audio_disconnected != NULL)
            {
                custom_hfp_fn.report_hfp_audio_disconnected(tmp_addr);
            }
            break;
        case IBRT_CONN_HFP_CALL_IND:
        {
            curr_call_state = state->ciev_status;
            CUSTOM_ADAPTER_TEST("%s is_hung_up:%d",__func__,is_call_hung_up(&g_call_tracker, curr_call_state, curr_call_setup_state));
            if (custom_hfp_fn.report_hfp_call_state_change != NULL)
            {
                if (state->ciev_status == BT_HFP_CALL_ACTIVE)
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_ACTIVE);
                }
                if (is_call_hung_up(&g_call_tracker, curr_call_state, curr_call_setup_state))
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_HANGUP);
                }
            }
        }
            break;
        case IBRT_CONN_HFP_CALLSETUP_IND:
            curr_call_setup_state = state->ciev_status;
            CUSTOM_ADAPTER_TEST("%s is_hung_up:%d",__func__,is_call_hung_up(&g_call_tracker, curr_call_state, curr_call_setup_state));
            if (custom_hfp_fn.report_hfp_call_state_change != NULL)
            {
                if (state->ciev_status == BT_HFP_CALL_SETUP_IN)
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_INCOMING);
                }
                else if (state->ciev_status == BT_HFP_CALL_SETUP_OUT)
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_OUTGOING);
                }
                if (is_call_hung_up(&g_call_tracker, curr_call_state, curr_call_setup_state))
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_HANGUP);
                }
            }
            break;
        case IBRT_CONN_HFP_CALLHELD_IND:
            if (custom_hfp_fn.report_hfp_call_state_change != NULL)
            {
                if (state->ciev_status == BT_HFP_CALL_HELD_NONE)
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_HELD);
                }
                custom_base_bt_hfp_call_state_e state = vivo_adp_bt_hfp_get_call_status(addr);
                if (state == CUSTOM_BT_HFP_STATE_CALL_MULTIPARTY)
                {
                    custom_hfp_fn.report_hfp_call_state_change(tmp_addr, CUSTOM_IBRT_CONN_CALL_MULTIPLE);
                }
            }
            break;
        case IBRT_CONN_HFP_CURRENT_CALL_STATE:
            if (custom_hfp_fn.report_hfp_call_num_get != NULL)
            {
                custom_hfp_fn.report_hfp_call_num_get(tmp_addr,state->curr_call.number,state->curr_call.num_len);
            }
            break;
        case IBRT_CONN_HFP_AT_CMD_COMPLETE:
        case IBRT_CONN_HFP_AT_RESULT_DATA:
            if(state->error_code == CUSTOM_HFP_ERROR_OPERATION_NOT_SUPPORTED)
            {
                char *at_cmd_data = state->at_cmd_data;
                size_t at_cmd_data_len = strnlen(at_cmd_data, 256); // Ensure length is within bounds
                if (at_cmd_data_len < 256) // Prevent buffer overflow
                {
                    if (custom_hfp_fn.report_hfp_not_support_at_cmd != NULL)
                    {
                        custom_hfp_fn.report_hfp_not_support_at_cmd(tmp_addr, (uint8_t *)at_cmd_data, at_cmd_data_len);
                    }
                }
            }
            break;
        case IBRT_CONN_RFCOMM_CONNECTED:
            if (custom_hfp_fn.report_hfp_rfcomm_connectd != NULL)
            {
                custom_hfp_fn.report_hfp_rfcomm_connectd(tmp_addr, btif_hfp_get_rfcomm_dlci((const bt_bdaddr_t *)addr));
            }
            break;
        case IBRT_CONN_HFP_SPK_VOLUME_IND:
            break;
        case IBRT_CONN_HFP_RING_IND:
            break;
        default:
            break;
    }
    update_call_state_tracker(&g_call_tracker, curr_call_state, curr_call_setup_state);
}
void custom_adapter_avrcp_state_changed(const bt_bdaddr_t *addr, ibrt_conn_avrcp_state_change *state)
{
    if (state == NULL || addr == NULL)
    {
        // LOG_I("%s state or addr is NULL",__func__);
        return;
    }
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr(addr, &tmp_addr);
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state->avrcp_state,addr->address[0],addr->address[5]);
    switch (state->avrcp_state)
    {
        case IBRT_CONN_AVRCP_CONNECTED:
            if(state->erro_reason != 0)
            {
                platform_profile_error_state.avrcp_error_reason = state->erro_reason;
            }
            else
            {
                if (custom_avrcp_fn.report_avrcp_profile_connected != NULL)
                {
                    custom_avrcp_fn.report_avrcp_profile_connected(tmp_addr);
                }
            }
            break;
        case IBRT_CONN_AVRCP_DISCONNECTED:
            if (state->erro_reason != 0)
            {
                platform_profile_error_state.avrcp_error_reason = state->erro_reason;
            }
            else
            {
                if (custom_avrcp_fn.report_avrcp_profile_disconnected != NULL)
                {
                    custom_avrcp_fn.report_avrcp_profile_disconnected(tmp_addr);
                }
            }
            break;
        case IBRT_CONN_AVRCP_PLAYBACK_STATUS_CHANGED:
        {
            if (custom_avrcp_fn.report_avrcp_playing_status != NULL)
            {
                if (state->playback_status == BTIF_AVRCP_MEDIA_PLAYING) {
                    custom_avrcp_fn.report_avrcp_playing_status(tmp_addr, CUSTOM_BASE_AVRCP_PLYING_STATUS_PLAY);
                } else if (state->playback_status == BTIF_AVRCP_MEDIA_PAUSED) {
                    custom_avrcp_fn.report_avrcp_playing_status(tmp_addr, CUSTOM_BASE_AVRCP_PLYING_STATUS_PAUSE);
                } else if (state->playback_status == BTIF_AVRCP_MEDIA_STOPPED) {
                    custom_avrcp_fn.report_avrcp_playing_status(tmp_addr, CUSTOM_BASE_AVRCP_PLYING_STATUS_STOP);
                }
            }
            break;
        }
        case IBRT_CONN_AVRCP_VOLUME_UPDATED:
            break;
        default:
            break;
    }
}
void custom_adapter_mobile_state_changed(const bt_bdaddr_t *addr, ibrt_mobile_conn_state_event *state, uint8_t reason_code)
{
    if (state == NULL || addr == NULL)
    {
        // LOG_I("%s state or addr is NULL",__func__);
        return;
    }
    uint8_t cod[3];
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_little_addr_to_vivo_addr(addr, &tmp_addr);
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state->state.acl_state,addr->address[0],addr->address[5]);
    switch (state->state.acl_state)
    {
        case IBRT_CONN_ACL_CONNECTED:
        {
            if (custom_mobile_acl_fn.report_mobile_acl_connected != NULL)
            {
                custom_mobile_acl_fn.report_mobile_acl_connected(tmp_addr);
            }
            if(bes_bt_me_get_remote_cod_by_addr(addr,cod) && custom_mobile_acl_fn.report_cod_value != NULL)
            {
                uint32_t cod_value = ((uint32_t)cod[2] << 16) | ((uint32_t)cod[1] << 8) | cod[0];
                CUSTOM_ADAPTER_TEST("[%s] cod:%d:%d:%d 32_cod:%d",__func__, cod[0],cod[1],cod[2],cod_value);
                custom_mobile_acl_fn.report_cod_value(tmp_addr,cod_value);
            }
        }
            break;
        case IBRT_CONN_ACL_DISCONNECTED:
            if (custom_mobile_acl_fn.report_mobile_acl_disconnected != NULL)
            {
                custom_mobile_acl_fn.report_mobile_acl_disconnected(tmp_addr, reason_code);
            }
            break;
        case IBRT_CONN_ACL_AUTH_COMPLETE:
            if (custom_mobile_acl_fn.report_mobile_acl_link_key_generate != NULL)
            {
                custom_mobile_acl_fn.report_mobile_acl_link_key_generate(tmp_addr);
            }
            if (reason_code == BTIF_BEC_NO_ERROR)
            {
                if (custom_mobile_acl_fn.report_auth_success_result != NULL)
                {
                    custom_mobile_acl_fn.report_auth_success_result(tmp_addr);
                }
            }
            else
            {
                if (custom_mobile_acl_fn.report_auth_fail_result != NULL)
                {
                    custom_mobile_acl_fn.report_auth_fail_result(tmp_addr);
                }
            }
            break;
        case IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE:
        {
            if (reason_code == BTIF_BEC_NO_ERROR)
            {
                if (custom_mobile_acl_fn.report_link_key_first_generate != NULL)
                {
                    custom_mobile_acl_fn.report_link_key_first_generate(tmp_addr);
                }
            }
            break;
        }
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
        {
            custom_acl_conn_fail_t acl_conn_fail = {0};
            acl_conn_fail.addr = tmp_addr;
            acl_conn_fail.acl_conn_reason = state->state.bluetooth_reason_code;
            break;
        }
        default:
            break;
    }
}

static void convert_bt_big_addr_to_vivo_addr(const bt_bdaddr_t *src, custom_base_bt_std_addr_t *dst)
{
    custom_base_big_endian_to_bdaddr(dst,src->address);
}

void custom_adapter_tws_acl_state_changed(ibrt_conn_tws_conn_state_event *state, uint8_t reason_code)
{
    if (state == NULL)
    {
        // LOG_I("%s state is NULL",__func__);
        return;
    }
    bt_bdaddr_t *peer_tws_addr = NULL;
    peer_tws_addr = (bt_bdaddr_t *)app_ibrt_if_get_bt_peer_address();
    if (peer_tws_addr == NULL)
    {
        // LOG_I("peer_tws_addr is NULL");
        return;
    }
    custom_base_bt_std_addr_t tmp_addr;
    convert_bt_big_addr_to_vivo_addr(peer_tws_addr, &tmp_addr);
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state->state.acl_state,peer_tws_addr->address[0],peer_tws_addr->address[5]);
    switch (state->state.acl_state)
    {
        case IBRT_CONN_ACL_CONNECTED:
        {
            if (custom_tws_fn.report_tws_acl_connected != NULL)
            {
                custom_tws_fn.report_tws_acl_connected(tmp_addr);
            }
            break;
        }
        case IBRT_CONN_ACL_DISCONNECTED:
        {
            if (custom_tws_fn.report_tws_acl_disconnected != NULL)
            {
                custom_tws_fn.report_tws_acl_disconnected(tmp_addr, reason_code);
            }
            break;
        }
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
        {
            custom_acl_conn_fail_t acl_conn_fail = {0};
            acl_conn_fail.addr = tmp_addr;
            acl_conn_fail.acl_conn_reason = state->state.bluetooth_reason_code;
            break;
        }
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
        {
            if(custom_tws_fn.report_tws_profile_connected != NULL)
            {
                custom_tws_fn.report_tws_profile_connected(tmp_addr);
            }
            break;
        }
        default :
            break;
    }
}
void custom_adapter_tws_role_switch_status_ind(const bt_bdaddr_t *addr, ibrt_conn_role_change_state state, ibrt_role_e role)
{
    if (addr == NULL)
    {
        // LOG_I("%s state or addr is NULL",__func__);
        return;
    }
    CUSTOM_ADAPTER_TEST("[%s] state:%d addr:%02x....%02x",__func__,state,addr->address[0],addr->address[5]);
    switch (state)
    {
        case IBRT_CONN_ROLE_SWAP_INITIATED:
        if (custom_tws_fn.report_tws_role_switch_start != NULL)
        {
            custom_tws_fn.report_tws_role_switch_start();
        }
            break;
        case IBRT_CONN_ROLE_SWAP_COMPLETE:
        if (custom_tws_fn.report_tws_role_switch_finish != NULL)
        {
            custom_tws_fn.report_tws_role_switch_finish();
        }
            break;
        default :
            break;
    }
}

void custom_adapter_pairing_mode_changed(bool enable)
{
    CUSTOM_ADAPTER_TEST("[%s] pairing mode state:%d",__func__, enable);
}

void custom_adapter_ibrt_state_changed(const bt_bdaddr_t *addr, ibrt_connection_state_event *state, ibrt_role_e role, uint8_t reason_code)
{

}

static ibrt_link_status_changed_cb_t ibrt_status_callbacks =
{
    .ibrt_a2dp_state_changed         = custom_adapter_a2dp_state_changed,
    .ibrt_hfp_state_changed          = custom_adapter_hfp_state_changed,
    .ibrt_avrcp_state_changed        = custom_adapter_avrcp_state_changed,
    .ibrt_tws_acl_state_changed      = custom_adapter_tws_acl_state_changed,
    .ibrt_mobile_acl_state_changed   = custom_adapter_mobile_state_changed,
#ifdef BT_SVC_FW_PRODUCT_EARBUDS
    .ibrt_tws_role_switch_status_ind = custom_adapter_tws_role_switch_status_ind,
    .ibrt_ibrt_state_changed         = custom_adapter_ibrt_state_changed,
#endif
};

static const bta_tws_bt_callbacks_t custom_bt_callbacks = {
    .remote_name_request_completed = custom_adapter_remote_name_state_changed,
    .sco_connection_state = custom_adapter_sco_connection_state_changed,
};

static const bta_tws_ui_state_changed_t custom_ui_state_callbacks = {
    .pairing_mode_changed = custom_adapter_pairing_mode_changed,
};

void custom_adapter_setup_bluetooth_callbacks(void)
{
    CUSTOM_ADAPTER_TEST("[%s] adapter_init!!!",__func__);
    init_call_state_tracker(&g_call_tracker);
    app_ibrt_if_register_link_status_changed_client_callback(&ibrt_status_callbacks);
    bta_tws_register_bt_callbacks(BTA_TWS_UX_USER_CUSTOMER, &custom_bt_callbacks);
    bta_tws_register_ui_state_changed_hook(BTA_TWS_UX_USER_CUSTOMER, &custom_ui_state_callbacks);
}

void custom_adapter_register_mhdt_mode_change_callback(void (*cb)(struct bdaddr_t remote, bool isIn_mhdt_mode))
{
    bta_register_mhdt_mode_change_callback(cb);
}
