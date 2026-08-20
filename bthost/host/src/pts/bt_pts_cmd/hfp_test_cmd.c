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

#include "bthost_logger.h"
#include "app_pts_bthost.h"

#if defined(BQB_PROFILE_TEST) && defined(BT_HFP_SUPPORT)
#include "hfp_i.h"
#include "hfp_api.h"
#include "me_api.h"
//#include "bt_drv_reg_op.h"

typedef struct
{
    btif_hf_channel_t *chan;
    bool place_flag;
    bool set_ind_status;
    bool hold_status;
    bool memory_clear;
    bool two_calls;
    bool two_calls_ecc_error;
    uint8_t ind_all_zero;
} pts_hfp_test_flag;

static pts_hfp_test_flag hfp_test_flag = {0};
POSSIBLY_UNUSED static char at_ok_str[] = "\r\nOK\r\n";
POSSIBLY_UNUSED static char at_error_str[] = "\r\nERROR\r\n";

static btif_hf_channel_t *app_pts_hf_get_channel_test(void)
{
    uint8_t device_id = btif_me_get_device_id_from_addr((const bt_bdaddr_t*)app_bt_get_pts_address());

    return btif_hfp_get_channel(device_id);
}

static void app_pts_hfp_set_ind_status(const char* param, uint32_t param_len)
{
    hfp_test_flag.set_ind_status = true;
    if (param != NULL && param_len != 0)
    {
        hfp_test_flag.hold_status = param[0] - '0' == 0 ? false : true;
    }
}

static void app_pts_hfp_set_memory_status(const char* param, uint32_t param_len)
{
    if (!param || param_len == 0)
    {
        return ;
    }
    hfp_test_flag.memory_clear = param[0] - '0' == 0 ? false : true;
}

static void app_pts_hfp_set_2calls(const char* param, uint32_t param_len)
{
    hfp_test_flag.two_calls = true;
    hfp_test_flag.two_calls_ecc_error = true;
}

static void app_pts_hfp_set_ind_zero(const char* param, uint32_t param_len)
{
    hfp_test_flag.ind_all_zero = 3;
}

static void app_pts_hf_create_channel_test(const char* param, uint32_t param_len)
{
    LOG_E("aphcct: start");
    btif_hf_create_service_link((bt_bdaddr_t*)app_bt_get_pts_address());
}

static void app_pts_hf_disc_service_link_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_disconnect_service_link(hf_channel);
}

static void app_pts_hf_create_audio_link_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_create_audio_link(hf_channel);
}

static void app_pts_hf_disc_audio_link_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_disc_audio_link(hf_channel);
}

static void app_pts_hf_send_key_pressed_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_send_key_pressed(hf_channel);
}

static void app_pts_hf_answer_call_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        bt_bdaddr_t *addr = app_bt_get_pts_address();
        LOG_I("aphact: %02x:%02x:%02x:%02x:%02x:%02x", addr->address[0], addr->address[1], addr->address[2], 
            addr->address[3], addr->address[4], addr->address[5]);
        return;
    }

    btif_hf_answer_call(hf_channel);
}

static void app_pts_hf_hangup_call_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_hang_up_call(hf_channel);
}

static void app_pts_hf_dial_number_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    char num_str[8];
    uint8_t number[8];
    sprintf(num_str, "7654321");
    memcpy(number,num_str,sizeof(num_str));
    btif_hf_dial_number(hf_channel, number, sizeof(number));
}

static void app_pts_hf_dial_number_memory_index_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    char num_str[8];
    uint8_t number[8];
    sprintf(num_str, ">1");
    memcpy(number,num_str,sizeof(num_str));
    btif_hf_dial_number(hf_channel, number, sizeof(number));
}

static void app_pts_hf_dial_number_invalid_memory_index_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    char num_str[8];
    uint8_t number[8];
    sprintf(num_str, ">9999");
    memcpy(number,num_str,sizeof(num_str));
    btif_hf_dial_number(hf_channel, number, sizeof(number));
}

static void app_pts_hf_redial_call_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_redial_call(hf_channel);
}

static void app_pts_hf_release_active_call_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_call_hold(hf_channel,BTIF_HF_HOLD_RELEASE_ACTIVE_CALLS,0);
}

static void app_pts_hf_release_active_call_2_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_call_hold(hf_channel,BTIF_HF_HOLD_RELEASE_ACTIVE_CALLS,2);
}

static void app_pts_hf_hold_active_call_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_call_hold(hf_channel, BTIF_HF_HOLD_HOLD_ACTIVE_CALLS, 0);
}

static void app_pts_hf_hold_active_call_2_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_call_hold(hf_channel, BTIF_HF_HOLD_HOLD_ACTIVE_CALLS,2);
}

static void app_pts_hf_hold_call_transfer_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_call_hold(hf_channel, BTIF_HF_HOLD_CALL_TRANSFER,0);
}

static void app_pts_hf_vr_enable_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_enable_voice_recognition(hf_channel, true);
}

static void app_pts_hf_vr_disable_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_enable_voice_recognition(hf_channel, false);
}

static void app_pts_hf_list_current_calls_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_list_current_calls(hf_channel);
}

static void app_pts_hf_report_mic_volume_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_report_mic_volume(hf_channel, 0);
}

static void app_pts_hf_attach_voice_tag_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_attach_voice_tag(hf_channel);
}

static void app_pts_hf_update_ind_value_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_update_indicators_batt_level(hf_channel, 50);
}

static void app_pts_hf_ind_activation_test(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }

    btif_hf_ind_activation(hf_channel);
}

static void app_pts_hf_siri_voice_enable_test(const char* param, uint32_t param_len)
{
// #ifdef SUPPORT_SIRI
//     app_hfp_siri_voice(true);
// #endif
}

static void app_pts_hf_siri_voice_disable_test(const char* param, uint32_t param_len)
{
// #ifdef SUPPORT_SIRI
//     app_hfp_siri_voice(false);
// #endif
}

static void app_pts_hf_query_cclk_time(const char* param, uint32_t param_len)
{
    // bt_status_t status = bt_hf_query_cclk_time(app_bt_get_pts_address());
    // if (status != BT_STS_SUCCESS)
    // {
    //     TRACE(0, "%s error %d", __func__, status);
    // }
}

static void app_pts_hf_disable_nrec(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_hf_disable_nrec(hf_channel);
}

#if defined(BT_HFP_AG_ROLE)
static void app_pts_ag_set_connectable_state(const char* param, uint32_t param_len)
{
    btif_me_set_accepting_source_link(true);
}

static void app_pts_ag_create_channel(const char* param, uint32_t param_len)
{
    btif_me_set_creating_source_link(app_bt_get_pts_address(), true);
    btif_ag_create_service_link(app_bt_get_pts_address());
}

static void app_pts_ag_create_audio_link(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_create_audio_link(hf_channel);
}

static void app_pts_ag_create_audio_direct(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_hf_create_sco_directly(hf_channel);
}

static void app_pts_ag_disc_audio_link(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_disc_audio_link(hf_channel);
}

static void app_pts_ag_send_mobile_signal_level(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_signal_level(hf_channel, 3);
}

static void app_pts_ag_send_mobile_signal_level_0(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_signal_level(hf_channel, 0);
}

static void app_pts_ag_send_service_status(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_service_status(hf_channel, true);
}

static void app_pts_ag_send_service_status_0(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_service_status(hf_channel, false);
}

static void app_pts_ag_send_call_active_status(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_call_active_status(hf_channel, true);
}

static void app_pts_ag_hangup_call(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_call_active_status(hf_channel, false);
}

static void app_pts_ag_send_callsetup_status(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callsetup_status(hf_channel, 1);
}

static void app_pts_ag_send_callsetup_status_0(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callsetup_status(hf_channel, 0);
}

static void app_pts_ag_send_callsetup_status_2(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callsetup_status(hf_channel, 2);
}

static void app_pts_ag_send_callsetup_status_3(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callsetup_status(hf_channel, 3);
}

static void app_pts_ag_enable_roam(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_roam_status(hf_channel, true);
}

static void app_pts_ag_disable_roam(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_roam_status(hf_channel, false);
}

static void app_pts_ag_send_mobile_battery_level(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_battery_level(hf_channel, 3);
}

static void app_pts_ag_send_full_battery_level(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_battery_level(hf_channel, 5);
}

static void app_pts_ag_send_battery_level_0(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_mobile_battery_level(hf_channel, 0);
}

static void app_pts_ag_send_calling_ring(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    //const char* number = NULL;
    char number[] = "1234567";
    btif_ag_send_calling_ring(hf_channel, number);
}

static void app_pts_ag_enable_inband_ring_tone(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    bool status = false;
    if (!hf_channel)
    {
        return;
    }
    if (param != NULL || param_len != 0)
    {
        status = param[0] - '0' == 0 ? false : true;
    }
    btif_ag_set_inband_ring_tone(hf_channel, status);
}

static void app_pts_ag_place_a_call(const char* param, uint32_t param_len)
{
    app_pts_ag_send_callsetup_status(param, param_len);
    app_pts_ag_send_calling_ring(param, param_len);
    if (param != NULL && param_len != 0 && param[0] == '0')
    {
        app_pts_ag_send_call_active_status(NULL, 0);
        app_pts_ag_send_callsetup_status_0(NULL, 0);
        app_pts_ag_create_audio_link(NULL, 0);
    }
    else
    {
        hfp_test_flag.place_flag = true;
    }
}

static void app_pts_ag_ongoing_call(const char* param, uint32_t param_len)
{
    app_pts_ag_send_callsetup_status_2(param, param_len);
    app_pts_ag_send_callsetup_status_3(param, param_len);
}

static void app_pts_ag_ongoing_call_setup(const char* param, uint32_t param_len)
{
    app_pts_ag_send_callsetup_status_2(param, param_len);
    app_pts_ag_create_audio_link(param, param_len);
    osDelay(100);
    app_pts_ag_send_callsetup_status_3(param, param_len);
    app_pts_ag_send_call_active_status(param, param_len);
    app_pts_ag_send_callsetup_status_0(param, param_len);
}

static void app_pts_ag_answer_incoming_call(const char* param, uint32_t param_len)
{
    app_pts_ag_send_callsetup_status(param, param_len);
    app_pts_ag_send_call_active_status(param, param_len);
    app_pts_ag_send_callsetup_status_0(param, param_len);
    app_pts_ag_create_audio_link(param, param_len);
}

static void app_pts_ag_clear_last_dial_number(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_set_last_dial_number(hf_channel, false);
}

static void app_pts_ag_send_call_waiting_notification(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    char number[] = "7654321";
    btif_ag_send_call_waiting_notification(hf_channel, number);
}

static void app_pts_ag_send_callheld_status(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callheld_status(hf_channel, 1);
}

static void app_pts_ag_send_callheld_status_0(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callheld_status(hf_channel, 0);
}

static void app_pts_ag_send_callheld_status_2(const char* param, uint32_t param_len)
{
    btif_hf_channel_t *hf_channel = app_pts_hf_get_channel_test();
    if (!hf_channel)
    {
        return;
    }
    btif_ag_send_callheld_status(hf_channel, 2);
}

static void app_pts_ag_send_status_3_0_4_1(const char* param, uint32_t param_len)
{
    app_pts_ag_send_callsetup_status_0(param, param_len);
    app_pts_ag_send_callheld_status(param, param_len);
}

int pts_hfp_ag_answer_call_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s %d", __func__, hfp_test_flag.place_flag);
    if (hfp_test_flag.place_flag)
    {
        hfp_test_flag.place_flag = false;
        btif_ag_send_result_code(chan, at_ok_str, strlen(at_ok_str));
        app_pts_ag_send_call_active_status(NULL, 0);
        app_pts_ag_send_callsetup_status_0(NULL, 0);
        app_pts_ag_create_audio_link(NULL, 0);
        return AG_AT_CMD_UPPER_HANDLE;
    }
    return 0;
}

int pts_hfp_ag_hungup_call_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_dialing_last_number_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_release_held_calls_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_release_active_and_accept_calls_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_hold_active_and_accept_call_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_add_held_call_to_conversation_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_connect_remote_two_calls_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_disable_mobile_nrec_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 0;
}

int pts_hfp_ag_cind_req_callback(btif_hf_channel_t *chan)
{
    char cind_values_tmp[] = "\r\n+CIND: 1,1,0,0,4,0,4\r\n";
    LOG_I("agpts:%s %d %d", __func__, hfp_test_flag.set_ind_status, hfp_test_flag.ind_all_zero);
    if (hfp_test_flag.set_ind_status)
    {
        hfp_test_flag.set_ind_status = false;
        if (hfp_test_flag.hold_status)
        {
            hfp_test_flag.hold_status = false;
            cind_values_tmp[15] = '1';
        }
        btif_ag_send_result_code(chan, cind_values_tmp, strlen(cind_values_tmp));
        btif_ag_send_result_code(chan, at_ok_str, strlen(at_ok_str));
        return AG_AT_CMD_UPPER_HANDLE;
    }
    if (hfp_test_flag.ind_all_zero > 0)
    {
        hfp_test_flag.ind_all_zero--;
    }
    if (hfp_test_flag.ind_all_zero == 1)
    {
        hfp_test_flag.ind_all_zero = 0;
        sprintf(cind_values_tmp, "\r\n+CIND: 0,0,0,0,0,0,0\r\n");
        btif_ag_send_result_code(chan, cind_values_tmp, strlen(cind_values_tmp));
        btif_ag_send_result_code(chan, at_ok_str, strlen(at_ok_str));
        return AG_AT_CMD_UPPER_HANDLE; 
    }
    return 0;
}

int pts_hfp_ag_clcc_req_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s %d", __func__, hfp_test_flag.two_calls);
    char clcc[256] = {0};
    struct hfp_ag_call_info call_1 = {0};
    struct hfp_ag_call_info call_2 = {0};
    int index_1 = 0;
    int index_2 = 0;
    char number1[] = {"1234567"};
    char number2[] = {"7654321"};
    int number1_format = 129;
    int number2_format = 129;
    if (hfp_test_flag.two_calls)
    {
        hfp_test_flag.two_calls = false;
        index_1 = 1;
        call_1.direction = 1;
        call_1.state = 1;
        call_1.mode = 0;
        call_1.multiparty = 1;
        call_1.number = number1;
        index_2 = 2;
        call_2.direction = 1;
        call_2.state = 0;
        call_2.mode = 0;
        call_2.multiparty = 1;
        call_2.number = number2;
        sprintf(clcc, "\r\n+CLCC: %d,%d,%d,%d,%d,\"%s\",%d\r\n",
                index_1, call_1.direction, call_1.state, call_1.mode, call_1.multiparty, call_1.number, number1_format);
        btif_ag_send_result_code(chan, clcc, co_strlen(clcc));

        sprintf(clcc, "\r\n+CLCC: %d,%d,%d,%d,%d,\"%s\",%d\r\n",
                index_2, call_2.direction, call_2.state, call_2.mode, call_2.multiparty, call_2.number, number2_format);
        btif_ag_send_result_code(chan, clcc, co_strlen(clcc));

        btif_ag_send_result_code(chan, at_ok_str, strlen(at_ok_str));
        return AG_AT_CMD_UPPER_HANDLE;
    }
    return 0;
}

int pts_hfp_ag_cops_req_callback(btif_hf_channel_t *chan)
{
    LOG_I("agpts:%s ", __func__);
    return 1;
}

int pts_hfp_ag_release_specified_active_call_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    if (hfp_test_flag.two_calls_ecc_error)
    {
        hfp_test_flag.two_calls_ecc_error = false;
        btif_ag_send_result_code(chan, at_error_str, strlen(at_error_str));
        return AG_AT_CMD_UPPER_HANDLE;
    }
    return 0;
}

int pts_hfp_ag_hold_all_calls_except_specified_one_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    if (hfp_test_flag.two_calls_ecc_error)
    {
        hfp_test_flag.two_calls_ecc_error = false;
        btif_ag_send_result_code(chan, at_error_str, strlen(at_error_str));
        return AG_AT_CMD_UPPER_HANDLE;
    }
    return 0;
}

int pts_hfp_ag_hf_battery_change_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    return 0;
}

int pts_hfp_ag_hf_enhance_safety_change_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    return 0;
}

int pts_hfp_ag_hf_spk_gain_change_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    return 0;
}

int pts_hfp_ag_hf_mic_gain_change_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    return 0;
}

int pts_hfp_ag_transmit_dtmf_code_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    return 0;
}

int pts_hfp_ag_memory_dialing_call_callback(btif_hf_channel_t *chan, int n)
{
    LOG_I("agpts:%s %d", __func__, n);
    if (hfp_test_flag.memory_clear == true)
    {
        btif_ag_send_result_code(chan, at_error_str, strlen(at_error_str));
        return AG_AT_CMD_UPPER_HANDLE;
    }
    return 0;
}

int pts_hfp_ag_dialing_call_callback(btif_hf_channel_t *chan, const char* s)
{
    LOG_I("agpts:%s %s", __func__, s ? s : "NULL");
    return 0;
}

int pts_hfp_ag_handle_at_command_callback(btif_hf_channel_t *chan, const char* s)
{
    LOG_I("agpts:%s %s", __func__, s ? s : "NULL");
    return 0;
}

static struct btif_ag_module_handler ag_handlers =
{
    .answer_call                            = pts_hfp_ag_answer_call_callback,
    .hungup_call                            = pts_hfp_ag_hungup_call_callback,
    .dialing_last_number                    = pts_hfp_ag_dialing_last_number_callback,
    .release_held_calls                     = pts_hfp_ag_release_held_calls_callback,
    .release_active_and_accept_calls        = pts_hfp_ag_release_active_and_accept_calls_callback,
    .hold_active_and_accept_calls           = pts_hfp_ag_hold_active_and_accept_call_callback,
    .add_held_call_to_conversation          = pts_hfp_ag_add_held_call_to_conversation_callback,
    .connect_remote_two_calls               = pts_hfp_ag_connect_remote_two_calls_callback,
    .disable_mobile_nrec                    = pts_hfp_ag_disable_mobile_nrec_callback,
    .release_specified_active_call          = pts_hfp_ag_release_specified_active_call_callback,
    .hold_all_calls_except_specified_one    = pts_hfp_ag_hold_all_calls_except_specified_one_callback,
    .hf_battery_change                      = pts_hfp_ag_hf_battery_change_callback,/* battery level 0 ~ 100 */
    .hf_spk_gain_change                     = pts_hfp_ag_hf_spk_gain_change_callback, /* speaker gain 0 ~ 15 */
    .hf_mic_gain_change                     = pts_hfp_ag_hf_mic_gain_change_callback, /* mic gain 0 ~ 15 */
    .transmit_dtmf_code                     = pts_hfp_ag_transmit_dtmf_code_callback,
    .memory_dialing_call                    = pts_hfp_ag_memory_dialing_call_callback,
    .dialing_call                           = pts_hfp_ag_dialing_call_callback,
    .handle_at_command                      = pts_hfp_ag_handle_at_command_callback,
    .query_current_operator                 = NULL,
    .iterate_current_call                   = NULL,
    .cind_req                               = pts_hfp_ag_cind_req_callback,
    .clcc_req                               = pts_hfp_ag_clcc_req_callback,
    .cops_req                               = pts_hfp_ag_cops_req_callback,
    .hf_enhance_safety_change               = pts_hfp_ag_hf_enhance_safety_change_callback,
};

void app_pts_hfp_ag_event_callback(uint8_t device_id, btif_hf_channel_t* chan, struct hfp_context* ctx)
{
    LOG_I("agpts: evt %d", ctx->event);
    switch (ctx->event)
    {
    case BTIF_HF_EVENT_SERVICE_CONNECTED:
        hfp_test_flag.chan = chan;
        break;
    case BTIF_HF_EVENT_SERVICE_DISCONNECTED:
        hfp_test_flag.chan = NULL;
        break;
    default:
        break;
    }
}

#endif

void app_pts_hfp_hf_event_callback(uint8_t device_id, btif_hf_channel_t* chan, struct hfp_context* ctx)
{
    LOG_I("hfpts: evt %d", ctx->event);
}

static app_bt_host_cmd_table_t app_hfp_test_cmd_table[] =
{
    {"hfp_set_ind_status",      app_pts_hfp_set_ind_status},
    {"hfp_set_memory_status",   app_pts_hfp_set_memory_status},
    {"hfp_set_2calls",          app_pts_hfp_set_2calls},
    {"hfp_set_ind_zero",        app_pts_hfp_set_ind_zero},
    {"hf_create_service_link",  app_pts_hf_create_channel_test},
    {"hf_disc_service_link",    app_pts_hf_disc_service_link_test},
    {"hf_create_audio_link",    app_pts_hf_create_audio_link_test},
    {"hf_disc_audio_link",      app_pts_hf_disc_audio_link_test},
    {"hf_send_key_pressed",     app_pts_hf_send_key_pressed_test},
    {"hf_answer_call",          app_pts_hf_answer_call_test},
    {"hf_hangup_call",          app_pts_hf_hangup_call_test},
    {"hf_dial_number",          app_pts_hf_dial_number_test},
    {"hf_dial_number_memory_index",app_pts_hf_dial_number_memory_index_test},
    {"hf_dial_number_invalid_index",app_pts_hf_dial_number_invalid_memory_index_test},
    {"hf_redial_call",          app_pts_hf_redial_call_test},
    {"hf_release_call",         app_pts_hf_release_active_call_test},
    {"hf_release_active_call_2",app_pts_hf_release_active_call_2_test},
    {"hf_hold_call",            app_pts_hf_hold_active_call_test},
    {"hf_hold_active_call_2",   app_pts_hf_hold_active_call_2_test},
    {"hf_hold_transfer",        app_pts_hf_hold_call_transfer_test},
    {"hf_vr_enable",            app_pts_hf_vr_enable_test},
    {"hf_vr_disable",           app_pts_hf_vr_disable_test},
    {"hf_list_current_calls",   app_pts_hf_list_current_calls_test},
    {"hf_report_mic_volume",    app_pts_hf_report_mic_volume_test},
    {"hf_attach_voice_tag",     app_pts_hf_attach_voice_tag_test},
    {"hf_update_ind_value",     app_pts_hf_update_ind_value_test},
    {"hf_ind_activation",       app_pts_hf_ind_activation_test},
    {"hf_siri_voice_enable",    app_pts_hf_siri_voice_enable_test},
    {"hf_siri_voice_disable",   app_pts_hf_siri_voice_disable_test},
    {"hf_query_cclk_time",      app_pts_hf_query_cclk_time},
    {"hf_disable_nrec",         app_pts_hf_disable_nrec},
#if defined(BT_HFP_AG_ROLE)
    {"ag_set_connect_state",    app_pts_ag_set_connectable_state},
    {"ag_create_service_link",  app_pts_ag_create_channel},
    {"ag_create_audio_link",    app_pts_ag_create_audio_link},
    {"ag_create_audio_direct",  app_pts_ag_create_audio_direct},
    {"ag_disc_audio_link",      app_pts_ag_disc_audio_link},
    {"ag_send_mobile_signal",   app_pts_ag_send_mobile_signal_level},
    {"ag_send_mobile_signal_0", app_pts_ag_send_mobile_signal_level_0},
    {"ag_send_service_status",  app_pts_ag_send_service_status},
    {"ag_send_service_status_0",app_pts_ag_send_service_status_0},
    {"ag_send_callsetup_status",app_pts_ag_send_callsetup_status},
    {"ag_send_callsetup_status_0",app_pts_ag_send_callsetup_status_0},
    {"ag_send_callactive_status",app_pts_ag_send_call_active_status},
    {"ag_send_hangup_call",     app_pts_ag_hangup_call},
    {"ag_send_enable_roam",     app_pts_ag_enable_roam},
    {"ag_send_disable_roam",    app_pts_ag_disable_roam},
    {"ag_send_batt_level",      app_pts_ag_send_mobile_battery_level},
    {"ag_send_full_batt_level", app_pts_ag_send_full_battery_level},
    {"ag_send_batt_level_0",    app_pts_ag_send_battery_level_0},
    {"ag_send_calling_ring",    app_pts_ag_send_calling_ring},
    {"ag_enable_inband_ring",   app_pts_ag_enable_inband_ring_tone},
    {"ag_place_a_call",         app_pts_ag_place_a_call},
    {"ag_ongoing_call",         app_pts_ag_ongoing_call},
    {"ag_ongoing_call_setup",   app_pts_ag_ongoing_call_setup},
    {"ag_clear_dial_num",       app_pts_ag_clear_last_dial_number},
    {"ag_send_ccwa",            app_pts_ag_send_call_waiting_notification},
    {"ag_send_callheld_status", app_pts_ag_send_callheld_status},
    {"ag_send_callheld_status_0",app_pts_ag_send_callheld_status_0},
    {"ag_send_callheld_status_2",app_pts_ag_send_callheld_status_2},
    {"ag_send_status_3_0_4_1",  app_pts_ag_send_status_3_0_4_1},
    {"ag_answer_incoming_call", app_pts_ag_answer_incoming_call},
#endif /* BT_HFP_AG_ROLE */
};

void app_pts_hfp_stack_init(void)
{
    btif_hf_register_callback(app_pts_hfp_hf_event_callback);
#if defined(BT_HFP_AG_ROLE)
    btif_hf_channel_t* channel = NULL;
    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        channel = btif_hfp_get_channel(i);
        btif_ag_register_module_handler(channel, &ag_handlers);
    }
    btif_ag_register_callback(app_pts_hfp_ag_event_callback);
#endif
}

#endif /* BQB_PROFILE_TEST && BT_HFP_SUPPORT */

void app_pts_hfp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST) && defined(BT_HFP_SUPPORT)
    app_bt_host_add_cmd_table(sizeof(app_hfp_test_cmd_table)/sizeof(app_hfp_test_cmd_table[0]),
        app_hfp_test_cmd_table);
#endif /* BT_HFP_SUPPORT */
}
