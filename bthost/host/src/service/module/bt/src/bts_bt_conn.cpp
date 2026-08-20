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
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "app_bt_func.h"
#include "bt_if.h"
#include "bth_ef.h"
#include "l2cap_api.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_tws_channel.h"
#include "besux_cfg.h"
#include "bt_service_thread.h"
#include "app_ibrt_configure.h"
#include "bts_ibrt_conn.h"
#include "app_bt_media_manager.h"
#include "audio_policy.h"
#include "bts_bt_callback_handler.h"
#include "bt_drv_interface.h"
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "app_tws_profile_sync.h"
#include "bts_ibrt_conn.h"
#include "bts_ibrt_tws_switch.h"
#endif
#include "bthost_logger.h"
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_conn_sm.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_conn.h"
#endif

#define APP_IBRT_PROFILE_DELAY_TIME_MS 500

bool bts_bt_conn_customer_prevent_sniff(bt_bdaddr_t *p_mobile_addr);

static bts_bt_conn_ctrl_t g_bt_conn_ctrl;

bts_bt_conn_ctrl_t* bts_bt_conn_get_ctrl()
{
    return &g_bt_conn_ctrl;
}

void bts_bt_conn_register_ui_cbs(const bts_bt_to_ui_cbs_t *cbs)
{
    g_bt_conn_ctrl.ui_cbs = cbs;
}

void bts_bt_conn_event_notify(ibrt_conn_evt_header* evt)
{
    const bts_bt_to_ui_cbs_t *p_cbs = bts_bt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->bt_event_notify)
    {
        p_cbs->bt_event_notify((void *)evt);
    }
}

void bts_bt_conn_notify_dev_connect_ind(const bt_bdaddr_t *addr)
{
     const bts_bt_to_ui_cbs_t *p_cbs = bts_bt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->dev_connect_ind)
    {
        p_cbs->dev_connect_ind(addr);
    }
}

uint8_t bts_bt_conn_notify_io_capbility_request(void *addr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    uint8_t ret = 0xff;
    const bts_bt_to_ui_cbs_t *p_cbs = bts_bt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->io_capbility_request)
    {
        return (uint8_t)p_cbs->io_capbility_request(addr, local_initiate, is_bt_acl, conn_req);
    }
    return ret;
}

bool bts_bt_conn_notify_check_ui_allow_profile_connect(void)
{
    const bts_bt_to_ui_cbs_t *p_cbs = bts_bt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->ui_allow_profile_connect)
    {
        return p_cbs->ui_allow_profile_connect();
    }
    return true;
}

void bts_bt_conn_register_gfps_cbs(const bts_bt_to_gfps_cbs_t *cb)
{
    bts_bt_conn_get_ctrl()->gfps_cbs = cb;
}

bool bts_bt_conn_io_capbility_request_notify_gfps(const bt_bdaddr_t *addr, uint8_t local_initiate)
{
    uint8_t ret = 0xff;
    const bts_bt_to_gfps_cbs_t *p_cbs = bts_bt_conn_get_ctrl()->gfps_cbs;
    if (p_cbs && p_cbs->io_capbility_request)
    {
        ret = p_cbs->io_capbility_request(addr, local_initiate);
    }
    LOG_I("gfps secure request=%d", ret);

    if (ret != 0xff && ret != 0)
    {
        return true;
    }
    return false;
}

void app_tws_ibrt_mobile_info_init(const bt_bdaddr_t *addr,ibrt_mobile_info_t *p_mobile_info)
{
    memcpy((char*)&p_mobile_info->mobile_addr,(char*)addr,sizeof(bt_bdaddr_t));
    p_mobile_info->mobile_constate = BTIF_APP_INVALID_ID;
    p_mobile_info->ibrt_conhandle = BT_INVALID_CONN_HANDLE;
    p_mobile_info->ibrt_constate = BTIF_APP_INVALID_ID;
    p_mobile_info->rx_profile_update = 0;
    p_mobile_info->tx_profile_update = 0;
    p_mobile_info->snoop_connected = false;
    p_mobile_info->basic_profiles = BT_EARPHONE_BASIC_APP_ID;
    p_mobile_info->mobile_mode = IBRT_ACTIVE_MODE;
    p_mobile_info->p_mobile_a2dp_profile = NULL;
    p_mobile_info->p_mobile_hfp_profile = NULL;
    p_mobile_info->p_mobile_avrcp_profile = NULL;
    p_mobile_info->p_mobile_hid_profile = NULL;
    p_mobile_info->current_role = BT_IBRT_UNKNOWN;
    p_mobile_info->ibrt_sco_activate = 0;
    p_mobile_info->is_waiting_for_hfp_status_from_master = false;
    p_mobile_info->ibrt_sco_codec = BT_HFP_SCO_CODEC_CVSD;
    p_mobile_info->mobile_pair_canceled = false;
    p_mobile_info->master_tws_switch_pending = false;
    p_mobile_info->p_mobile_remote_dev = NULL;
    p_mobile_info->mobile_conhandle = BT_INVALID_CONN_HANDLE;
    p_mobile_info->phone_connect_happened = false;
    p_mobile_info->role_switch_cmd_set = false;
    p_mobile_info->profile_exchanged = false;
    p_mobile_info->a2dp_profile_exchanged = false;
    p_mobile_info->hfp_profile_exchanged = false;
    p_mobile_info->avrcp_profile_exchanged = false;
    p_mobile_info->sync_a2dp_status = false;
    p_mobile_info->tss_state = TSS_IDLE_STATE;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_tws_profile_data_rx_buf_init(p_mobile_info);
#endif
    osTimerStop(p_mobile_info->wait_profile_ready_timer_id);
}

void app_ibrt_conn_mobile_sm_init(mobile_statemachine_t *p_mobile_sm)
{
    bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};

    memcpy((char*)&p_mobile_sm->current_addr,(char*)&zero_bdaddr,sizeof(bt_bdaddr_t));

    p_mobile_sm->already_startup = false;
    p_mobile_sm->disconnect_evt = IBRT_CONN_ACL_UNKNOWN;
    p_mobile_sm->disc_reason = 0;
    p_mobile_sm->dis_mobile_post_func = NULL;

    p_mobile_sm->is_connect_initiated_locally = false;
    p_mobile_sm->initiate_connect = false;
    p_mobile_sm->is_acl_auth_success = false;
    p_mobile_sm->disc_for_entription_fail = false;
    p_mobile_sm->disc_for_key_missing = false;
    p_mobile_sm->disconnect_reason = 0;
    p_mobile_sm->role_switch_fail_retry_rs_times = 0;
    p_mobile_sm->entry_connected = false;
    p_mobile_sm->roleSwitchPreparingTimeoutInMs = 1000;

    app_tws_ibrt_mobile_info_init(&zero_bdaddr,&p_mobile_sm->mobile_dev_info);
}
////////////////////////////////////////////////////////////////////////////////////
#ifdef BT_SVC_MODULE_IBRT_ENABLED
/*****************************************************************************
 Prototype    : app_ibrt_wait_profile_ready_timer_cb
 Description  : wait for profile ready timer callback
 Input        : void const *n
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static void app_ibrt_wait_profile_ready_timer_cb(void const *param)
{
    ibrt_mobile_info_t *p_mobile_info = (ibrt_mobile_info_t *)param;
    LOG_I("ibrt_core:wait profile ready timeout");
    p_mobile_info->profile_exchange_delay = 0;
    p_mobile_info->tx_profile_update = p_mobile_info->rx_profile_update;

    if (p_mobile_info->mobile_constate == BTIF_APP_INVALID_ID)
    {
        //disconnect_acl:in_state:"ibrt_sm_state_w4_exchange_profiles" wait "EVT_STOP_IBRT_COMPLETED"
        LOG_I("10s timer is reach,no basic profiles,directly disconnect acl");
        bts_bt_conn_dev_disconnect_acl_link(&p_mobile_info->mobile_addr,NULL);
        return;
    }

    if (bts_bt_if_is_dev_link_connected(&p_mobile_info->mobile_addr) && \
        bts_tws_conn_is_tws_link_connected())
    {
        app_ibrt_send_profile_data(p_mobile_info,p_mobile_info->mobile_constate,true);
        app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr,EVT_DATA_EXCHANGE_COMPLETED,IBRT_UI_NO_ERROR, 0);
        app_ibrt_conn_notify_peer_profile_complete(&p_mobile_info->mobile_addr);
    }
    else
    {
        app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr,EVT_DATA_EXCHANGE_COMPLETED, IBRT_UI_STATUS_ERROR, 0);
    }

}

/*****************************************************************************
 Prototype    : app_ibrt_exchange_profile_timer_init
 Description  : define timer to help complete exchange profiles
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
void app_ibrt_exchange_profile_timer_init(ibrt_mobile_info_t *p_mobile_info)
{
    LOG_I("ibrt_core: Init exchange profile timer");
    osTimerInit(p_mobile_info->wait_profile_ready_timer_def,app_ibrt_wait_profile_ready_timer_cb);
    p_mobile_info->wait_profile_ready_timer_id = osTimerCreate(&p_mobile_info->wait_profile_ready_timer_def.os_timer_def, \
            osTimerOnce, (void*)p_mobile_info);
    ASSERT(p_mobile_info->wait_profile_ready_timer_id,"create wait profile ready timer exp");
}

#endif

void app_tws_ibrt_delay_hci_tss_cmd_timer_cb(void const *para)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    ibrt_mobile_info_t *p_mobile_info = (ibrt_mobile_info_t *)para;
    tss_state_e  tss_state;

    LOG_I("delay_hci_tss_cmd_timer_id timeout");

    tss_state = app_tws_ibrt_get_tss_state(p_mobile_info);
    if (tss_state == TSS_CRITICAL_WAIT_STATE)
    {
        app_tws_ibrt_switch_role(&p_mobile_info->mobile_addr);
    }
    else if (tss_state == TSS_TIMER_WAIT_STATE)
    {
        if ((bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr) == BT_IBRT_MASTER)
            && bts_bt_conn_dev_acl_link_connected(&p_mobile_info->mobile_addr)
            && bts_tws_conn_is_tws_link_connected())
        {
            app_tws_ibrt_set_tss_state(p_mobile_info,TSS_CMD_STATE);
            btif_me_ibrt_role_switch(p_mobile_info->mobile_conhandle);
            return;
        }
    }
    LOG_I("delay_hci_tss_cmd_timer_id timeout,fail,st=%x",p_mobile_info->tss_state);
#endif
}

void app_tws_ibrt_mobile_info_timer_init(ibrt_mobile_info_t *p_mobile_info)
{
    osTimerInit(p_mobile_info->delay_tws_switch_timer_def,app_tws_ibrt_delay_hci_tss_cmd_timer_cb);
    p_mobile_info->delay_tws_switch_cmd_timer_id = \
        osTimerCreate(&p_mobile_info->delay_tws_switch_timer_def.os_timer_def, osTimerOnce, (void *)p_mobile_info);
    RUNTIME_ASSERT(p_mobile_info->delay_tws_switch_cmd_timer_id,"create tws switch timer exp");
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_exchange_profile_timer_init(p_mobile_info);
#endif
}

void app_ibrt_conn_mobile_sm_timer_init(mobile_statemachine_t *p_mobile_sm)
{
    osTimerInit(p_mobile_sm->exp_handler_timer_def,app_ibrt_mobile_conn_error_handle_timer_cb);
    p_mobile_sm->exp_handler_timer_id = \
        osTimerCreate(&p_mobile_sm->exp_handler_timer_def.os_timer_def,osTimerOnce, p_mobile_sm);
    RUNTIME_ASSERT(p_mobile_sm->exp_handler_timer_id,"create exp_handler_timer_id fail");
#ifdef BT_SVC_MODULE_TWS_ENABLED
    osTimerInit(p_mobile_sm->roleswitch_timeout_timer_def,app_ibrt_mobile_conn_roleswitch_timeout_timer_cb);
    p_mobile_sm->roleswitch_timeout_timer_id = \
        osTimerCreate(&p_mobile_sm->roleswitch_timeout_timer_def.os_timer_def,osTimerOnce,p_mobile_sm);
    RUNTIME_ASSERT(p_mobile_sm->roleswitch_timeout_timer_id,"create roleswitch_timeout_timer_id fail");
#endif
    app_tws_ibrt_mobile_info_timer_init(&p_mobile_sm->mobile_dev_info);
}

void app_ibrt_conn_mobile_sm_initialize(mobile_statemachine_t *p_mobile_sm)
{
    p_mobile_sm->used = 0;
    //because of dongle exception
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    p_mobile_sm->role_switch_prepare_needed = app_ibrt_internal_tws_switch_prepare_needed;
    p_mobile_sm->role_switch_prepare = app_ibrt_internal_tws_swtich_prepare;
#endif
    app_ibrt_conn_mobile_sm_timer_init(p_mobile_sm);
    app_ibrt_conn_mobile_sm_init(p_mobile_sm);
}

void app_ibrt_conn_ctx_init(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();

    for (uint8_t index = 0; index < BT_DEVICE_NUM; index++)
    {
        app_ibrt_conn_mobile_sm_initialize(&p_bt_conn_ctrl->mobile_sm_array[index]);
        p_bt_conn_ctrl->mobile_sm_array[index].device_id = index;
        p_bt_conn_ctrl->bt_prevent_sniff[index] = 0;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bts_ibrt_conn_init();
#endif
}

ibrt_conn_acl_state bts_bt_conn_get_dev_acl_state(const bt_bdaddr_t* addr)
{
    mobile_statemachine_t* p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);

    if(p_mobile_sm == NULL)
    {
        return IBRT_CONN_ACL_DISCONNECTED;
    }
    else
    {
        return app_ibrt_get_mobile_connection_state(p_mobile_sm);
    }
}

bool bts_bt_conn_is_dev_connecting(const bt_bdaddr_t* addr)
{
    return (IBRT_CONN_ACL_CONNECTING == bts_bt_conn_get_dev_acl_state(addr));
}

bool bts_bt_conn_any_dev_connecting()
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if ((p_iter->used) && (bts_bt_conn_is_dev_connecting(&p_iter->current_addr)))
        {
            return true;
        }
    }
    return false;
}

bool bts_bt_sink_conn_profile_connecting(ibrt_mobile_info_t *p_mobile_info)
{
    uint16_t left_context_psm = 0;
    uint64_t left_rfc_app_id = BT_ALL_RFC_APP_ID;
    uint64_t current_con_state = (p_mobile_info->current_role == BT_IBRT_MASTER) ? p_mobile_info->mobile_constate:p_mobile_info->ibrt_constate;

#ifdef BT_HFP_SUPPORT
    bool hfp_profile_connecting = bes_bt_hfp_is_connecting(&p_mobile_info->mobile_addr);
#else
    bool hfp_profile_connecting = false;
#endif

    //summary PSM contexts
    left_context_psm |= PSM_CONTEXT_SDP;

    if (p_mobile_info->basic_profiles & BTIF_APP_A2DP_PROFILE_ID)
    {
        left_context_psm |= PSM_CONTEXT_AVDTP;
    }

    if (p_mobile_info->basic_profiles & BTIF_APP_AVRCP_PROFILE_ID)
    {
        left_context_psm |= PSM_CONTEXT_AVCTP;
    }

    if (p_mobile_info->basic_profiles & BTIF_APP_HFP_PROFILE_ID)
    {
        left_context_psm |= PSM_CONTEXT_RFC;
    }

    //remove PSM contexts if connected
    if (current_con_state & BTIF_APP_A2DP_PROFILE_ID)
    {
        left_context_psm &= ~PSM_CONTEXT_AVDTP;
    }

    if (current_con_state & BTIF_APP_AVRCP_PROFILE_ID)
    {
        left_context_psm &= ~PSM_CONTEXT_AVCTP;
    }

    if (current_con_state & BTIF_APP_HFP_PROFILE_ID)
    {
        left_context_psm &= ~PSM_CONTEXT_RFC;
        left_rfc_app_id &= ~BTIF_APP_HFP_PROFILE_ID;
    }

    if (btif_is_gatt_over_br_edr_enabled() &&
        (p_mobile_info->mobile_constate & BTIF_APP_BTGATT_PROFILE_ID))
    {
        left_context_psm &= ~PSM_CONTEXT_BTGATT;
    }

    //all basic profiles connected,NOT care SDP channel
    if ((p_mobile_info->mobile_constate & p_mobile_info->basic_profiles) == p_mobile_info->basic_profiles)
    {
        left_context_psm &= ~PSM_CONTEXT_SDP;
    }

    /*spp also use RFC same as HFP, when HFP disc but spp conn, clear flag PSM_CONTEXT_RFC*/
    if (((left_context_psm & PSM_CONTEXT_RFC) == PSM_CONTEXT_RFC) && (p_mobile_info->mobile_constate & BTIF_APP_SPP_MASK) && (hfp_profile_connecting == false))
    {
        left_context_psm &= ~PSM_CONTEXT_RFC;
    }

    if ((left_context_psm != 0) && btif_l2cap_is_profile_channel_connected(&p_mobile_info->mobile_addr,left_context_psm) == true)
    {
        return true;
    }
    else if (btif_l2cap_is_dlci_channel_connected(btif_rfc_get_session_l2c_handle(&p_mobile_info->mobile_addr), left_rfc_app_id) == true)

    {
        return true;
    }
    else if (!(p_mobile_info->mobile_constate & BTIF_APP_HFP_PROFILE_ID) && hfp_profile_connecting)
    {
        LOG_I("ui_log: hfp connecting");
        return true;
    }
    else
    {
        return false;
    }
}

bool bts_bt_conn_is_profile_connecting(const bt_bdaddr_t *addr)
{
    ibrt_mobile_info_t *mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);

    if (!mobile_info || mobile_info->mobile_conhandle == BT_INVALID_CONN_HANDLE)
    {
        LOG_I("ibrt_core:invalid mobile_info");
        return false;
    }

    if (bts_bt_sink_conn_profile_connecting(mobile_info))
    {
        LOG_I("ibrt_core: Active profile connection blocks role switch");
        return true;
    }
    return false;
}

bool bts_bt_conn_is_any_profile_connecting(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    // Get the maximum number of supported remote links
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    // Iterate over all possible mobile device state machine instances
    for (uint8_t index = 0; index < support_max_remote_link; index++)
    {
        mobile_statemachine_t *p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        // Check if the current device is in use and whether it meets the specified conditions:
        // 1. Role switch operation should be successful.
        // 2. There should be no active profile connecting.
        if ((p_iter->used) && (bts_bt_conn_is_profile_connecting(&p_iter->current_addr)))
        {
            // If any condition is not met, return false immediately
            return true;
        }
    }
    // If all devices meet the criteria, return true
    return false;
}

/*****************************************************************************
 Prototype    :
 Description  : check if mobile link is connected
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool bts_bt_conn_dev_acl_link_connected(const bt_bdaddr_t *p_mobile_addr)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;
    if (!p_mobile_addr)
    {
        //LOG_I("%s:nullptr calll:ca=%p","is mobile connected", __builtin_return_address(0));
        //just for test, null addr should assert later
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();
    }
    else
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
    }

    if (p_mobile_info && \
        p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE &&
        p_mobile_info->mobile_conhandle != 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool bts_bt_conn_has_any_dev_acl_link_connected(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_mobile_sm = NULL;

    for (uint8_t i = 0; i < support_max_remote_link; i++)
    {
        p_mobile_sm = &p_bt_conn_ctrl->mobile_sm_array[i];
        if (p_mobile_sm->used
            && bts_bt_conn_dev_acl_link_connected(&p_mobile_sm->current_addr))
        {
            return true;
        }
    }

    return false;
}

void app_ibrt_conn_free_mobile_sm(const bt_bdaddr_t *addr)
{
    mobile_statemachine_t *p_mobile_sm = NULL;
    bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};

    p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
    if (p_mobile_sm != NULL)
    {
        p_mobile_sm->used = 0;
        p_mobile_sm->already_startup = 0;
        osTimerStop(p_mobile_sm->roleswitch_timeout_timer_id);
        osTimerStop(p_mobile_sm->exp_handler_timer_id);
        app_tws_ibrt_mobile_info_init(&zero_bdaddr,&p_mobile_sm->mobile_dev_info);
        LOG_I("ibrt_core:mobile(addr: %02x:%02x:*:*:*:%02x) quit sm success",
            addr->address[0], addr->address[1], addr->address[5]);
    }
    else
    {
        LOG_I("ibrt_core:Exp,can't find corresponding sm");
    }
}

static mobile_statemachine_t* app_ibrt_conn_get_used_mobile_sm()
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if (p_iter->used)
        {
            return p_iter;
        }
    }
    return NULL;
}

uint16_t app_ibrt_conn_get_dev_acl_handle(const bt_bdaddr_t* addr)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;

    if (!addr)
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();
    }
    else
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);
    }

    if (!p_mobile_info)
    {
        return BT_INVALID_CONN_HANDLE;
    }
    else
    {
        return p_mobile_info->mobile_conhandle;
    }
}

bool bts_bt_sink_conn_is_mobile_connhandle(uint16_t connhandle)
{
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *mobile_addr = NULL;
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (int i = 0; i < support_max_remote_link; ++i)
    {
        curr_device = app_bt_get_device(i);

        if (curr_device->acl_is_connected)
        {
            mobile_addr = &curr_device->remote;
            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
            if (p_mobile_info)
            {
                if ((p_mobile_info->mobile_conhandle == connhandle)
                    || (p_mobile_info->ibrt_conhandle == connhandle))
                {
                    return true;
                }
                else
                {
                    return false;
                }
            }
        }
    }

    return false;
}

ibrt_mobile_info_t *bts_bt_sink_conn_get_mobile_info_by_addr(const bt_bdaddr_t* addr)
{
    mobile_statemachine_t* p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);

    if(p_mobile_sm == NULL)
    {
        return NULL;
    }
    else
    {
        return &p_mobile_sm->mobile_dev_info;
    }
}

ibrt_mobile_info_t* bts_bt_sink_conn_get_mobile_info_ext(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if (p_iter->used)
        {
            return &p_iter->mobile_dev_info;
        }
    }

    return NULL;
}

uint8_t bts_bt_conn_get_dev_list(bt_bdaddr_t *addr_list)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t device_count = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if (p_iter->used)
        {
            memcpy(addr_list++, &p_iter->current_addr, BD_ADDR_LEN);
            device_count++;
        }
    }

    return device_count;
}

uint8_t bts_bt_conn_get_dev_connected_list(bt_bdaddr_t *addr_list)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t mobile_link_count = 0;
    bool dev_is_connected = false;
    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if ((p_iter->used) && bts_bt_conn_dev_acl_link_connected(&p_iter->current_addr)
            && (bts_bt_conn_get_dev_acl_state(&p_iter->current_addr) == IBRT_CONN_ACL_CONNECTED))
        {
            dev_is_connected = true;
        }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        else if ((p_iter->used) && bts_ibrt_conn_is_ibrt_link_connected(&p_iter->current_addr))
        {
            dev_is_connected = true;
        }
#endif
        if (dev_is_connected)
        {
            if (NULL != addr_list)
            {
                memcpy(addr_list++, &p_iter->current_addr, BD_ADDR_LEN);
            }
            mobile_link_count++;
            dev_is_connected = false;
        }
    }
    return mobile_link_count;
}

uint8_t bts_bt_sink_conn_get_all_valid_mobile_info(ibrt_mobile_info_t *p_mobile_info_array[],uint8_t max_size)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t count = 0;

    for(index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if ((p_iter->used) && ((BT_INVALID_CONN_HANDLE != p_iter->mobile_dev_info.ibrt_conhandle) || (BT_INVALID_CONN_HANDLE != p_iter->mobile_dev_info.mobile_conhandle)))
        {
            //save valid mobile info
             if (count < max_size)
             {
                 p_mobile_info_array[count++] = &p_iter->mobile_dev_info;
             }
             else
             {
                 RUNTIME_ASSERT(0,"ibrt_core:mobile_info_array size too small!!");
                 break;
             }
        }
    }

    return count;
}

uint8_t bts_bt_conn_get_dev_acl_connected_count()
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t mobile_link_count = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if ((p_iter->used) && (p_iter->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE))
        {
            ++mobile_link_count;
        }
    }

    return mobile_link_count;
}

uint8_t bts_bt_conn_get_dev_acl_connecting_count()
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t connecting_count = 0;
    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if ((p_iter->used) && (bts_bt_conn_is_dev_connecting(&p_iter->current_addr)))
        {
            connecting_count++;
        }
    }
    return connecting_count;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_get_mobile_num_connected
 Description  : the num of mobile device connected
 Input        : void

 Output       : the num of mobile device connected
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
uint8_t app_tws_ibrt_get_mobile_num_connected(void)
{
    uint8_t cnt = 0;
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *mobile_addr = NULL;
    int max_link = app_tws_ibrt_support_max_remote_link();
    for (int i = 0; i < max_link; i++)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            continue;
        }
        mobile_addr = &curr_device->remote;
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
        if (p_mobile_info)
        {
            if (((p_mobile_info->current_role == BT_IBRT_MASTER)&&
                 (p_mobile_info->mobile_conhandle != 0 && p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE)) ||
                ((p_mobile_info->current_role == BT_IBRT_SLAVE) &&
                 (p_mobile_info->ibrt_conhandle != 0 && p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)))
            {
                cnt ++;
            }
        }
    }
    return cnt;
}

ibrt_mobile_info_t* app_ibrt_conn_get_mobile_info_by_hci_handle(uint16_t hci_handle)
{
     bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
     uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
     mobile_statemachine_t *p_iter = NULL;
     uint8_t index = 0;

     for (index = 0; index < support_max_remote_link; index++)
     {
         p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

         if ((p_iter->used) &&((hci_handle == p_iter->mobile_dev_info.ibrt_conhandle) ||
             (hci_handle == p_iter->mobile_dev_info.mobile_conhandle)))
         {
             return &p_iter->mobile_dev_info;
         }
     }

     return NULL;
}

static mobile_statemachine_t* app_ibrt_conn_alloc_mobile_sm(const bt_bdaddr_t *addr)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    mobile_statemachine_t *p_iter = NULL;
    mobile_statemachine_t *p_mobile_sm = NULL;
    uint8_t index = 0;
    uint8_t max_support_link = app_ibrt_conn_get_custom_support_max_dev();

    p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
    if (p_mobile_sm != NULL)
    {
        LOG_I("ibrt_core:mobile sm alloc exist,id = %d",p_mobile_sm->device_id);
        return p_mobile_sm;
    }

    for (index = 0; index < max_support_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        //alloc new
        if (!p_iter->used)
        {
            p_mobile_sm = p_iter;
            app_ibrt_conn_mobile_sm_init(p_mobile_sm);
            p_mobile_sm->used = 1;
            memcpy((char*)&p_mobile_sm->current_addr,(char*)addr,sizeof(bt_bdaddr_t));
            app_tws_ibrt_set_mobile_addr(&p_mobile_sm->mobile_dev_info,(bt_bdaddr_t *)addr);
            break;
        }
    }

    if (p_mobile_sm != NULL)
    {
        LOG_I("ibrt_core:mobile sm alloc new,id = %d",p_mobile_sm->device_id);
    }
    else
    {
        LOG_I("ibrt_core:mobile sm alloc fail,pls check!");

         for (index = 0; index < max_support_link; index++)
         {
            p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

            LOG_I("ibrt_core:dump mobile sm(%d) alloc infor,use=%d addr: %02x:%02x:*:*:*:%02x", p_iter->device_id,
                p_iter->used, p_iter->current_addr.address[0], p_iter->current_addr.address[1], p_iter->current_addr.address[5]);
        }
    }

    return p_mobile_sm;
}

mobile_statemachine_t* bts_bt_sink_conn_get_mobile_sm_by_addr(const bt_bdaddr_t* addr)
{
    uint8_t index = 0;
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    mobile_statemachine_t *p_mobile_sm = NULL;

    if(NULL == addr)
    {
        LOG_I("ibrt_core:get_mobile_sm_by_addr,addr is null");
        return NULL;
    }

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if ((p_iter->used) && (memcmp(addr, &p_iter->current_addr, sizeof(bt_bdaddr_t)) == 0))
        {
            p_mobile_sm = p_iter;
            break;
        }
    }

    return p_mobile_sm;
}

mobile_statemachine_t* app_ibrt_conn_slave_mock_mobile_link(const bt_bdaddr_t *addr,uint32_t param0)
{
    if(NULL == addr)
    {
        LOG_I("ibrt_core:slave_mock_mobile_link,Addr is nullptr");
        return NULL;
    }
    LOG_I("ibrt_core:slave_mock_mobile_link addr:");
    DUMP8_I(addr->address, BT_ADDR_OUTPUT_PRINT_NUM);
    mobile_statemachine_t* p_mobile_sm = app_ibrt_conn_alloc_mobile_sm(addr);
    if(p_mobile_sm != NULL)
    {
        if(p_mobile_sm->already_startup)
        {
            LOG_I("ibrt_core:already slave_mock_mobile_link addr:");
            return p_mobile_sm;
        }
        p_mobile_sm->entry_connected = true;
        app_tws_ibrt_mobile_start(p_mobile_sm);
        return p_mobile_sm;
    }
    else
    {
        LOG_I("ibrt_core:slave_mock_mobile_link Exp");
        return NULL;
    }
}


void app_ibrt_conn_startup_mobile_sm(uint8_t *param, int param_len)
{
    mobile_statemachine_t** p_mobile_sm = NULL;

    if (param_len != sizeof(mobile_statemachine_t*))
    {
        LOG_I("ibrt_core:error!!!!");
        return;
    }

    p_mobile_sm = (mobile_statemachine_t**)param;
    app_tws_ibrt_mobile_start(*p_mobile_sm);
}

ibrt_status_t app_ibrt_conn_remote_dev_connect_request(const bt_bdaddr_t *addr,
                                        connection_direction_t direction, bool request_connect, uint32_t timeout, uint32_t time_to_next_page)
{
    ibrt_status_t result;
    mobile_statemachine_t* p_mobile_sm = NULL;
    if(NULL == addr)
    {
        LOG_I("ibrt_core:host connect addr is nullptr");
        return IBRT_STATUS_ERROR_INVALID_PARAMETERS;
    }

    p_mobile_sm = app_ibrt_conn_alloc_mobile_sm(addr);
    LOG_I("ibrt_core: mobile_sm: %p, already_startup: %d",
        p_mobile_sm, p_mobile_sm != NULL ? p_mobile_sm->already_startup : 0);
    if(p_mobile_sm != NULL && !p_mobile_sm->already_startup)
    {
        p_mobile_sm->page_to = (timeout==0 ? IBRT_MOBILE_PAGE_TIMEOUT: timeout);
        p_mobile_sm->time_to_next_page = time_to_next_page;
        p_mobile_sm->entry_connected = false;
        if(INCOMMING_CONNECTION_REQ == direction)
        {
            p_mobile_sm->is_connect_initiated_locally = false;
            p_mobile_sm->initiate_connect = false;
        }
        else
        {
            p_mobile_sm->is_connect_initiated_locally = true;
            p_mobile_sm->initiate_connect = request_connect;
        }

        bt_svc_base_thread_run_func(app_ibrt_conn_startup_mobile_sm, (uint8_t *)&p_mobile_sm, sizeof(p_mobile_sm));
        result = IBRT_STATUS_SUCCESS;
    }
    else
    {
        LOG_I("ibrt_core:recv connect req while already connecting/connected.");
        result = IBRT_STATUS_ERROR_CONNECTION_EXISTS;
    }

    return result;
}

btif_remote_device_t* app_ibrt_conn_get_remote_device(const bt_bdaddr_t* addr)
{
    mobile_statemachine_t* p_mobile_sm = NULL;

    if(addr == NULL)
    {
        p_mobile_sm = app_ibrt_conn_get_used_mobile_sm();
    }
    else
    {
        p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
    }

    if(p_mobile_sm == NULL)
    {
        return NULL;
    }
    else
    {
        return p_mobile_sm->mobile_dev_info.p_mobile_remote_dev;
    }
}

ibrt_status_t app_ibrt_conn_send_mobile_msg(const bt_bdaddr_t *addr, ibrt_mobile_message_e evt,uint32_t param0,uint32_t param1)
{
    ibrt_status_t status = IBRT_STATUS_SUCCESS;
    mobile_statemachine_t* p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);

    if ((addr == NULL) || (p_mobile_sm == NULL))
    {
        LOG_I("ibrt_core:mobile_sm_send_msg exp: 0x%x %p %p",evt, addr, p_mobile_sm);
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }

    LOG_I("ibrt_core: mobile_sm_send_msg to(%d) addr: %02x:%02x:*:*:*:%02x", p_mobile_sm->device_id,
        addr->address[0], addr->address[1], addr->address[5]);
    app_tws_ibrt_mobile_sm_send_msg((uint32_t)p_mobile_sm,evt,param0,param1);
    return status;
}

void app_ibrt_conn_reg_super_handle_connect_req_cb(bool (*cb)(bt_bdaddr_t *addr, uint8_t *cod))
{
    app_ibrt_get_conn_ctx()->reject_conn_req = cb;
}

void app_ibrt_conn_set_mobile_ssp_fail_cb(void (*cb)(bt_bdaddr_t *addr))
{
    app_ibrt_get_conn_ctx()->mobile_ssp_failed_cb = cb;
}

bool app_ibrt_conn_super_handle_connect_request(bt_bdaddr_t *addr, uint8_t *cod)
{
    if (app_ibrt_get_conn_ctx()->reject_conn_req == NULL)
    {
        return false;
    }
    return app_ibrt_get_conn_ctx()->reject_conn_req(addr, cod);
}

void app_ibrt_conn_mobile_ssp_failed_handler(bt_bdaddr_t *addr)
{
    if (app_ibrt_get_conn_ctx()->mobile_ssp_failed_cb)
    {
        app_ibrt_get_conn_ctx()->mobile_ssp_failed_cb(addr);
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_get_mobile_num_in_sniff_mode
 Description  : the num of mobile device in sniff mode
 Input        : void

 Output       : the num of mobile device in sniff mode
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
uint8_t app_tws_ibrt_get_mobile_num_in_sniff_mode(void)
{
    uint8_t cnt = 0;
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *mobile_addr = NULL;
    int max_link = app_tws_ibrt_support_max_remote_link();
    for (int i = 0; i < max_link; i++)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            continue;
        }
        mobile_addr = &curr_device->remote;
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
        if (p_mobile_info)
        {
            if (((p_mobile_info->current_role == BT_IBRT_MASTER)&&
                 (p_mobile_info->mobile_conhandle != 0 && p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE)) ||
                ((p_mobile_info->current_role == BT_IBRT_SLAVE) &&
                 (p_mobile_info->ibrt_conhandle != 0 && p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)))
            {
                if(p_mobile_info->mobile_mode == BTIF_BLM_SNIFF_MODE)
                {
                    cnt ++;
                }
            }
        }
    }
    return cnt;
}

bt_status_t bts_bt_sink_conn_set_role(const bt_bdaddr_t *p_bd_addr, bt_ibrt_role_t new_role)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_bd_addr);
    if (p_mobile_info)
    {
        p_mobile_info->current_role = new_role;
        return BT_STS_SUCCESS;
    }
    else
    {
        return BT_STS_FAILED;
    }
}

bt_ibrt_role_t bts_bt_sink_conn_get_ibrt_role(const bt_bdaddr_t *p_bd_addr)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;
    if (!p_bd_addr)
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();
        if (p_mobile_info)
        {
            return p_mobile_info->current_role;
        }
        else
        {
            return BT_IBRT_UNKNOWN;
        }
    }
    else
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_bd_addr);
        if (p_mobile_info)
        {
            if (p_mobile_info->snoop_connected)
            {
                return p_mobile_info->current_role;
            }
            else
            {
                /* ibrt not connect, so ibrt_role is invalid */
                return BT_IBRT_UNKNOWN;
            }
        }
        else
        {
            LOG_I("ibrt_core:warning, addr is invalid: %02x:%02x:*:*:*:%02x", p_bd_addr->address[0],
                p_bd_addr->address[1], p_bd_addr->address[5]);
            return BT_IBRT_UNKNOWN;
        }
    }
}

ibrt_status_t bts_bt_conn_dev_connect_all_profiles(const bt_bdaddr_t *addr)
{
    ibrt_status_t  result;

    if(addr == NULL)
    {
        result = IBRT_STATUS_ERROR_INVALID_PARAMETERS;
    }
    if(bts_bt_conn_dev_acl_link_connected(addr))
    {
        ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);

        if (p_mobile_info)
        {
            if(p_mobile_info->mobile_constate & BTIF_APP_A2DP_PROFILE_ID)
            {
                app_bt_ibrt_connect_mobile_a2dp_profile(addr);
            }
            else if(p_mobile_info->mobile_constate & BTIF_APP_HFP_PROFILE_ID)
            {
                app_bt_ibrt_connect_mobile_hfp_profile(addr);
            }
        }
        else
        {
            LOG_I("ibrt_core:p_mobile info is null");
        }

        result = IBRT_STATUS_SUCCESS;
    }
    else
    {
        app_ibrt_conn_remote_dev_connect_request(NULL, OUTGOING_CONNECTION_REQ, true, 0, 0);
        result = IBRT_STATUS_SUCCESS;
    }

    return result;
}

bool app_ibrt_basic_profiles_established(ibrt_mobile_info_t *p_mobile_info)
{
    if ((p_mobile_info->mobile_constate & p_mobile_info->basic_profiles) != p_mobile_info->basic_profiles) {
        // require basic profiles connected
        return false;
    }
    return true;
}

bool app_ibrt_any_basic_profiles_established(ibrt_mobile_info_t *p_mobile_info)
{
    if ((p_mobile_info->mobile_constate&BTIF_APP_HFP_PROFILE_ID) == BTIF_APP_HFP_PROFILE_ID
        || (p_mobile_info->mobile_constate&BTIF_APP_A2DP_PROFILE_ID) == BTIF_APP_A2DP_PROFILE_ID
        || (p_mobile_info->mobile_constate&BTIF_APP_AVRCP_PROFILE_ID) == BTIF_APP_AVRCP_PROFILE_ID)
    {
        LOG_I("ibrt_core:mob basic profile.");
        return true;
    }
    else if((p_mobile_info->ibrt_constate&BTIF_APP_HFP_PROFILE_ID) == BTIF_APP_HFP_PROFILE_ID
            || (p_mobile_info->ibrt_constate&BTIF_APP_A2DP_PROFILE_ID) == BTIF_APP_A2DP_PROFILE_ID
            || (p_mobile_info->ibrt_constate&BTIF_APP_AVRCP_PROFILE_ID) == BTIF_APP_AVRCP_PROFILE_ID)
    {
        LOG_I("ibrt_core:ibrt basic profile.");
        return true;
    }
    else
    {
        LOG_I("ibrt_core:no basic profile.");
        return false;
    }
}

bool bts_bt_conn_dev_any_basic_profiles_exits(const bt_bdaddr_t *addr)
{
    ibrt_mobile_info_t *mobile_info = NULL;
    mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)addr);

    RUNTIME_ASSERT(mobile_info, "get mobile info failed");

    return app_ibrt_any_basic_profiles_established(mobile_info);
}

ibrt_link_mode_e bts_bt_conn_get_dev_link_mode(void* addr)
{
    ibrt_mobile_info_t *mobile_info = NULL;
    mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)addr);
    if (mobile_info == NULL) {
        return IBRT_ACTIVE_MODE;
    }
    return mobile_info->mobile_mode;
}

void bts_bt_sink_conn_set_local_volume_info(uint8_t * p_buffer)
{
    TWS_VOLUME_SYNC_INFO_T_V2 *volume_info = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    volume_info=(TWS_VOLUME_SYNC_INFO_T_V2 *)p_buffer;

    device_id = app_bt_get_connected_device_id_byaddr(&volume_info->remote);

    LOG_I("%s receive d%x: a2dp %d hfp %d", __func__, device_id, volume_info->a2dp_local_volume, volume_info->hfp_local_volume);

    if (device_id != BT_DEVICE_INVALID_ID)
    {
        btservice_a2dp_volume_set_local_vol(device_id, volume_info->a2dp_local_volume);
        btservice_hfp_update_local_volume(device_id, volume_info->hfp_local_volume);
    }
}

ibrt_status_t app_ibrt_conn_send_ibrt_msg(
    const bt_bdaddr_t *addr, ibrt_sm_message_e evt,uint32_t param0,uint32_t param1)
{
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    return bts_ibrt_conn_send_ibrt_msg(addr, evt, param0, param1);
#else
    return IBRT_STATUS_ERROR_NO_CONNECTION;
#endif
}

/*****************************************************************************
 Prototype    : bts_bt_sink_conn_sniff_allowed
 Description  : check the remote device if allowed to enter sniff
 Input        : remote device and link type

 Output       :
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool bts_bt_sink_conn_sniff_allowed(bt_bdaddr_t *remote_addr, ibrt_link_type_e link_type, uint8_t direction)
{
    bool ret = true;
    uint8_t device_id = app_bt_get_device_id_byaddr(remote_addr);
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
    uint8_t current_active_cons = bes_bt_get_active_cons();

    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    uint8_t ibrt_link_count = bts_ibrt_conn_get_link_count();
#else
    uint8_t ibrt_link_count = 0;
#endif
    uint8_t call_setup = btservice_get_call_setup();
    bool sco_connected = btservice_is_sco_connected(device_id);

    do{
        if(ibrt_link_count > 1 && link_type == TWS_LINK)
        {
            LOG_I("ibrt_sniff_mgr:mobile have ibrt connected, tws sniff not allowed\n");
            ret = false;
            break;
        }
        else  if(current_active_cons == 1 && link_type == TWS_LINK)
        {
            ret = true;
            break;
        }

        if (link_type == TWS_LINK || device_id == BT_DEVICE_TWS_ID)
        {
            // tws link no need enter sniff
            ret = false;
            break;
        }

        if (curr_device == NULL || !curr_device->acl_is_connected)
        {
            LOG_I("ibrt_sniff_mgr:error mobile addr,disallow\n");
            ret = false;
            break;
        }

        if (curr_device->a2dp_streamming && !curr_device->quick_switch_enable)
        {
            LOG_I("ibrt_sniff_mgr:[dev%d]a2dp streaming,disallow\n",device_id);
            ret = false;
            break;
        }
#if 0 //BLE_AUDIO_ENABLED
        if (app_audio_adm_is_this_device_cis_setup(remote_addr))
        {
            LOG_I("ibrt_sniff_mgr:[dev%d]cis streaming,disallow\n",device_id);
            ret = false;
            break;
        }
#endif
        if (bt_media_is_media_active_by_device(BT_STREAM_MEDIA, device_id))
        {
            LOG_I("ibrt_core:[dev%d]active media stream,disallow\n", device_id);
            ret = false;
            break;
        }

        if (p_ibrt_ctrl->custom_config.allow_sniff_in_sco == false)
        {
            if(btservice_hfp_is_sco_active())
            {
                LOG_I("ibrt_sniff_mgr:active calls,disallow\n");
                ret = false;
                break;
            }
            if ((call_setup != BT_HF_CALLSETUP_NONE) && btservice_cfg.ux_hfp_support)
            {
                LOG_I("ibrt_sniff_mgr:call setup active,disallow\n");
                ret = false;
                break;
            }
        }

        if (btservice_hfp_is_sco_active())
        {
            if (p_ibrt_ctrl->custom_config.allow_sniff_in_sco && direction == SNIFF_REMOTE_REQ)
            {
                if ((sco_connected == false) && btservice_cfg.ux_hfp_support)
                {
                    LOG_I("ibrt_sniff_mgr:[dev %d]sco is streaming but not current device,disallow\n", device_id);
                    ret = false;
                    break;
                }
            }
            else
            {
                LOG_I("ibrt_sniff_mgr:sco is streaming,disallow\n");
                ret = false;
                break;
            }
        }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (bts_ibrt_conn_is_ibrt_idle(remote_addr) == false)
        {
            LOG_I("ibrt_sniff_mgr:[dev %d]IBRT switch is processing,disallow\n", device_id);
            ret = false;
            break;
        }
#endif
        if(bts_bt_conn_customer_prevent_sniff(remote_addr))
        {
            LOG_I("ibrt_sniff_mgr:[dev %d]customer prevent sniff,disallow\n", device_id);
            ret = false;
            break;
        }

        if(bts_bt_sink_conn_get_ibrt_role(remote_addr) == BT_IBRT_SLAVE)
        {
            LOG_I("ibrt_sniff_mgr:[dev %d] slave sniff disallow\n", device_id);
            ret = false;
            break;
        }

        LOG_I("ibrt_sniff_mgr:[dev %d]sniff allowed\n", device_id);
    }while(0);

    return ret;
}
/*****************************************************************************
 Prototype    : bts_bt_sink_conn_exit_sniff_for_all_mobile_device
 Description  :
 Input        : void

 Output       :
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_sink_conn_exit_sniff_for_all_mobile_device(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *mobile_addr = NULL;
    int max_link = app_tws_ibrt_support_max_remote_link();
    for (int i = 0; i < max_link; i++)
    {
        curr_device = app_bt_get_device(i);
        if (!curr_device->acl_is_connected)
        {
            continue;
        }
        mobile_addr = &curr_device->remote;
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
        if (p_mobile_info)
        {
            if ((p_mobile_info->mobile_conhandle != 0 && p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE))
            {
                if(p_mobile_info->mobile_mode == BTIF_BLM_SNIFF_MODE)
                {
                    bes_bt_me_acl_stop_sniff(p_mobile_info->mobile_conhandle);
                }
            }
        }
    }
}

/*****************************************************************************
 Prototype    : bts_bt_sink_conn_sniff_timeout_handler
 Description  : config tws info
 Input        : evm_timer_t *timer
                  bool *skipInternalHandler

 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_sink_conn_sniff_timeout_handler(evm_timer_t *timer, unsigned int *skipInternalHandler)
{
    bool sniff_allowed = false;
    bt_bdaddr_t *p_remote_addr = NULL;
    ibrt_link_type_e link_type = NO_LINK_TYPE;

    do{
        if(timer == NULL)
        {
            LOG_I("ibrt_sniff_mgr:timer ptr is NULL");
            break;
        }
        btif_cmgr_handler_t *handler = ( btif_cmgr_handler_t * )timer->context;

        if(handler == NULL)
        {
            LOG_I("ibrt_sniff_mgr:handler ptr is NULL");
            break;
        }

        btif_remote_device_t * remDev = btif_cmgr_get_cmgrhandler_remdev(handler);
        if(remDev == NULL)
        {
            LOG_I("ibrt_sniff_mgr:remDev ptr is NULL");
            break;
        }

        p_remote_addr = btif_me_get_remote_device_bdaddr(remDev);
        if(p_remote_addr != NULL)
        {
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_addr);
            sniff_allowed = bts_bt_sink_conn_sniff_allowed(p_remote_addr, link_type, SNIFF_LOCAL_REQ);
        }
        else
        {
            *skipInternalHandler = true;
            break;
        }

        if (sniff_allowed)
        {
            *skipInternalHandler = false;
        }
        else
        {
            *skipInternalHandler = true;
            //TWS link and IBRT slave no need to reset evm sniff timer
            if(link_type == TWS_LINK)
            {
                break;
            }
            else if(link_type == MOBILE_LINK)
            {
                ibrt_mobile_info_t * p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);
                if(p_mobile_info != NULL && p_mobile_info->current_role == BT_IBRT_SLAVE)
                {
                    break;
                }
            }
        }
        btif_evm_start_timer(timer, BTIF_CMGR_MOBILE_SNIFF_TIMER);
    }while(0);
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_restart_ibrt_master_sniff_timer
 Description  : reset sniff timer after IBRT switch
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/11/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_restart_ibrt_master_sniff_timer(uint16_t conn_handle)
{
    btif_cmgr_handler_t *cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
    btif_sniff_timer_t timer_mgr = {0,};
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    curr_device = bt_adapter_get_connected_device_by_connhdl(conn_handle);
    if (curr_device == NULL)
    {
        LOG_W("%s: device already disconnected, conn_handle=0x%x", __func__, conn_handle);
        return;
    }
    btif_sniff_info_t sniffInfo;
    sniffInfo.minInterval = curr_device->sniff_interval;
    sniffInfo.minInterval = curr_device->sniff_interval;
    sniffInfo.timeout = BTIF_CMGR_SNIFF_TIMER;
    timer_mgr.updata_sniff_timer = true;
    timer_mgr.timeout = BTIF_CMGR_MOBILE_SNIFF_TIMER;
    LOG_I("%s, sniffInfo interval:%d",__func__, sniffInfo.minInterval);
    if (cmgrHandler != NULL)
    {
        btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
    }
}

/*****************************************************************************
 Prototype    : app_tws_set_ibrt_slave_sniff_timer_info
 Description  : set the sniff timer info after exchanged profile done
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/11/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_set_ibrt_slave_sniff_timer_info(ibrt_mobile_info_t *p_mobile_info)
{
    if(p_mobile_info && p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)
    {
        btif_remote_device_t* remote_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->ibrt_conhandle);
        uint8_t device_id = btif_me_get_device_id_from_rdev(remote_dev);
        if(device_id >= app_tws_ibrt_support_max_remote_link())
        {
            //sanity check
            LOG_I("ibrt_sniff_mgr:snoop device id=%x, error!!", device_id);
            return;
        }

        btif_sniff_info_t sniffInfo;

        sniffInfo.maxInterval = BTIF_CMGR_SNIFF_MAX_INTERVAL - 10*device_id;
        sniffInfo.minInterval = BTIF_CMGR_SNIFF_MIN_INTERVAL - 10*device_id;
        sniffInfo.attempt = BTIF_CMGR_SNIFF_ATTEMPT;
        sniffInfo.timeout = BTIF_CMGR_MOBILE_SNIFF_TIMEOUT;

        btif_cmgr_set_sniff_info_by_handle(p_mobile_info->ibrt_conhandle, &sniffInfo);
    }
}

uint32_t bts_bt_conn_get_dev_constate(const bt_bdaddr_t *addr)
{
    ibrt_mobile_info_t *mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);

    return mobile_info ? mobile_info->mobile_constate : 0;
}

void bts_bt_conn_dev_disconnect_all_links()
{
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t mobile_count = bts_bt_conn_get_dev_connected_list(mobile_addr_list);

    for (uint8_t i = 0; i < mobile_count; i ++)
    {
        bts_bt_conn_dev_disconnect_acl_link(&mobile_addr_list[i], NULL);
    }
}

ibrt_status_t bts_bt_conn_dev_cancel_create_connection(const bt_bdaddr_t *addr)
{
    return app_ibrt_conn_send_mobile_msg(addr,SIG_CANCEL_MOBILE_CONNECT_REQUEST, 0, 0);
}

ibrt_status_t bts_bt_conn_dev_disconnect_acl_link(const bt_bdaddr_t *addr, void (*post_func)(void))
{
    return app_ibrt_conn_send_mobile_msg(addr,SIG_DISCONNECT_MOBILE,0,(unsigned int)post_func);
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_disconnect_connection
 Description  : disconnect connection,such as tws connection,mobile connection
 Input        : remote device
 Output       : status
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/30
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bt_status_t  bts_bt_sink_conn_disconnect_connection(btif_remote_device_t *remdev)
{
    const bt_bdaddr_t *addr = btif_me_get_remote_device_bdaddr(remdev);
    uint16_t connhdl = btif_me_get_acl_conn_handle(addr);
    return btif_me_force_disconnect_link_with_reason(connhdl, BTIF_BEC_USER_TERMINATED, TRUE);
}

void app_tws_ibrt_disconnect_mobile(bt_bdaddr_t *p_mobile_addr)
{
    uint16_t connhdl = app_ibrt_conn_get_dev_acl_handle(p_mobile_addr);
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
    if(p_mobile_info && bts_bt_conn_dev_acl_link_connected(p_mobile_addr))
    {
        btif_me_force_disconnect_link_with_reason(connhdl, BTIF_BEC_USER_TERMINATED, TRUE);
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_set_a2dp_codec
 Description  : save the a2dp codec to ibrt structure
 Input        : const a2dp_callback_parms_t *info
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/16
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_sink_conn_set_a2dp_codec_v2(const bt_bdaddr_t *p_addr, const a2dp_callback_parms_t *info)
{
    btif_a2dp_callback_parms_t *p_info = (btif_a2dp_callback_parms_t *)info;
    uint8_t a2dp_event = p_info->event;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_addr);

    if ((p_mobile_info == NULL) ||(btservice_cfg.ux_a2dp_support == false))
    {
        LOG_D("%s,NULL mobile info or not support a2dp!",__func__);
        return;
    }

    if ((a2dp_event == BTIF_A2DP_EVENT_STREAM_OPEN) ||
        (a2dp_event == BTIF_A2DP_EVENT_STREAM_OPEN_MOCK) ||
        (a2dp_event == BTIF_A2DP_EVENT_STREAM_RECONFIG_IND))
    {
        bes_bt_a2dp_get_device_codec_info(btif_me_get_device_id_from_addr(p_addr),
                                        (uint8_t*)&p_mobile_info->a2dp_codec);

    LOG_I("ibrt_core:set a2dp codec %02x, sample_rate %02x, sample bit %02x, vendor para %02x",
            p_mobile_info->a2dp_codec.codec_type,
            p_mobile_info->a2dp_codec.sample_rate,
            p_mobile_info->a2dp_codec.sample_bit,
            p_mobile_info->a2dp_codec.vendor_para);
    }
}

/*
 * below function has meaningful only when profile connected
 */
bool bts_bt_sink_conn_is_profile_initiator(ibrt_mobile_info_t *p_mobile_info,uint64_t profile)
{
    bool is_initiator = true;
    if (p_mobile_info != NULL)
    {
        if (!(p_mobile_info->mobile_constate & profile))
        {
           LOG_D("ibrt_core:error!!profile not connected.");
        }

        switch (profile)
        {
#ifdef BT_A2DP_SUPPORT
            case BTIF_APP_A2DP_PROFILE_ID:
                is_initiator = bes_bt_a2dp_is_initiator(&p_mobile_info->mobile_addr);
            break;
#endif

#ifdef BT_AVRCP_SUPPORT
            case BTIF_APP_AVRCP_PROFILE_ID:
                is_initiator = bes_bt_avrcp_is_initiator(&p_mobile_info->mobile_addr);
            break;
#endif

#ifdef BT_HFP_SUPPORT
            case BTIF_APP_HFP_PROFILE_ID:
            {
                is_initiator = btservice_hfp_is_profile_initiator(&p_mobile_info->mobile_addr);
            }
#endif
            break;

            default:
                LOG_D("ibrt_core:profile not handle.");
            break;
        }
    }

    return is_initiator;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_do_mss_with_mobile
 Description  : do mss with mobile
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/1
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bt_status_t app_tws_ibrt_do_mss_with_mobile(bt_bdaddr_t *p_mobile_addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);

    if(p_mobile_info == NULL)
    {
        return BT_STS_FAILED;
    }

    if (p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE)
    {
        btif_me_switch_role(p_mobile_info->mobile_conhandle);
        return BT_STS_SUCCESS;
    }
    else
    {

        return BT_STS_FAILED;
    }
}

BTIF_BT_ACTIVITY_STOP_E app_tws_ibrt_stop_pending_page_activity(const bt_bdaddr_t* addr)
{
    return btif_me_stop_pending_page_activity(addr);
}

void app_tws_ibrt_write_link_policy_in_tws_switch(bt_bdaddr_t *mobile_addr, bool sniff_allowed)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;
    if (mobile_addr == NULL)
    {
        return;
    }
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
    LOG_D("app_tws_ibrt_write_link_policy_in_tws_switch, mobile_addr:");
    DUMP8_D(&mobile_addr->address[0], BD_ADDR_LEN);
    if(p_mobile_info
        && p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE
        && p_mobile_info->mobile_conhandle != 0)
    {
        if(sniff_allowed)//role switch done, set allow enter sniff
        {
            app_tws_ibrt_write_link_policy(mobile_addr, BTIF_BLP_MASTER_SLAVE_SWITCH|BTIF_BLP_SNIFF_MODE);
        }
        else//role switch start, disallow enter sniff
        {
            if(p_mobile_info->mobile_mode == IBRT_SNIFF_MODE)
            {
                bts_bt_sink_conn_exit_sniff_for_all_mobile_device();
            }
            app_tws_ibrt_write_link_policy(mobile_addr, BTIF_BLP_MASTER_SLAVE_SWITCH);
        }
    }
}

bool app_tws_ibrt_mobile_pair_canceled(const bt_bdaddr_t *p_bd_addr)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;

    if (!p_bd_addr)
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();
    }
    else
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_bd_addr);
    }

    if (!p_mobile_info)
    {
        return false;
    }
    else
    {
        return p_mobile_info->mobile_pair_canceled;
    }
}

void app_tws_ibrt_set_mobile_addr(ibrt_mobile_info_t *p_mobile_info, bt_bdaddr_t *p_bd_addr)
{
    if (!p_mobile_info || !p_bd_addr)
    {
        //here should be removed when multi_ibrt porting done
        LOG_D("%s p_mobile_info null error", __func__);
    }
    else
    {
        if (p_mobile_info)
        {
            memcpy(p_mobile_info->mobile_addr.address, p_bd_addr, BTIF_BD_ADDR_SIZE);
        }
        else
        {
            LOG_D("%s p_mobile_info null error", __func__);
        }
    }
}

bool app_tws_ibrt_switch_role(bt_bdaddr_t *p_bd_addr)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_bd_addr);
    uint8_t device_id;

    if (bts_bt_sink_conn_get_ibrt_role(p_bd_addr) == BT_IBRT_MASTER)
    {
        if (bts_bt_conn_dev_acl_link_connected(p_bd_addr) && bts_tws_conn_is_tws_link_connected())
        {
            app_tws_ibrt_audio_analysis_suspend();
            device_id = app_bt_get_device_id_byaddr(p_bd_addr);
            if (p_ibrt_ctrl->config.tws_switch_tx_data_protect && !app_tws_ibrt_get_audio_voice_active_state(device_id))
            {
                app_tws_ibrt_set_tss_state(p_mobile_info,TSS_TX_WAIT_STATE);
                app_tws_ibrt_set_controller_rx_flow_stop(p_mobile_info);
                /* Prevent host can't recv rxtx callback */
                bes_bt_osapi_notify_evm();
            }
            else
            {
                p_mobile_info->role_switch_cmd_set = true;
                btif_me_ibrt_role_switch(p_mobile_info->mobile_conhandle);
                return true;
            }
        }
        else
        {
            LOG_D("ibrt_core:ibrt master handle tws switch fail");
            return false;
        }
    }
#endif
    return false;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_get_phone_connect_happened
 Description  :
 Input        : none
 Output       : bool
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/05
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool app_tws_ibrt_get_phone_connect_happened(ibrt_mobile_info_t *p_mobile_info)
{
    return p_mobile_info->phone_connect_happened;
}
/*****************************************************************************
 Prototype    : app_tws_ibrt_set_phone_connect_happened
 Description  :
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/05
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_set_phone_connect_happened(ibrt_mobile_info_t *p_mobile_info)
{
    p_mobile_info->phone_connect_happened = true;
}
/*****************************************************************************
 Prototype    : app_tws_ibrt_clear_phone_connect_happened
 Description  :
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/05
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_clear_phone_connect_happened(ibrt_mobile_info_t *p_mobile_info)
{
    p_mobile_info->phone_connect_happened = false;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_local_initiate_pairing_is_not_allowed
 Description  : io capbility callback
 Input        : struct bdaddr_t *bdaddr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/09/03
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool bts_bt_conn_io_capbility_request(void *bdaddr, uint8_t local_initiate, bool is_bt_acl)
{
    btif_device_record_t record;
    bt_status_t status = bth_ef_nv_find_record((const bt_bdaddr_t *)bdaddr, &record);
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)bdaddr);

    POSSIBLY_UNUSED uint8_t ui_ret = true;

    LOG_D("app_tws_ibrt_io_capbility_request");

    if (app_tws_ibrt_get_link_type_by_addr((const bt_bdaddr_t *)bdaddr) == TWS_LINK)
    {
        LOG_I("tws accept io capbility request");
        return true;
    }

    if (local_initiate == 0)
    {
        ui_ret = bts_bt_conn_notify_io_capbility_request(bdaddr, local_initiate, is_bt_acl, false);
        LOG_I("%s ui secure capability ui=%d!", __func__, ui_ret);
        if (ui_ret != 0)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    if (!p_mobile_info)
    {
        LOG_D("%s p mobile info is NULL", __func__);
        return true;
    }

    if ((status == BT_STS_SUCCESS) &&\
        (MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr((bt_bdaddr_t *)bdaddr)) && \
        (app_tws_ibrt_get_phone_connect_happened(p_mobile_info) == false))
    {
        LOG_E("reject io capbility request");
        p_mobile_info->mobile_pair_canceled = true;
        return false;
    }
    return true;
}

bool app_tws_ibrt_if_any_a2dp_streaming(void)
{
    bool a2dp_streaming = false;
    for(uint8_t i = 0; i<BT_DEVICE_NUM; i++)
    {
        ibrt_a2dp_status_t a2dp_status;
        bta_tws_ibrt_a2dp_sync_get_status(i, &a2dp_status);
        if (a2dp_status.state == BT_A2DP_STREAM_STATE_STREAMING)
        {
            a2dp_streaming = true;
            break;
        }
    }
    return a2dp_streaming;
}

uint8_t app_tws_ibrt_get_audio_voice_active_state(uint8_t device_id)
{
    ibrt_a2dp_status_t a2dp_status;
    bool sco_active = false;
    memset((uint8_t *)&a2dp_status, 0, sizeof(ibrt_a2dp_status_t));
    sco_active = btservice_hfp_is_sco_active();

    if (device_id == BT_DEVICE_INVALID_ID)
    {
        return 0;
    }

    bta_tws_ibrt_a2dp_sync_get_status(device_id, &a2dp_status);

    if (a2dp_status.state == BT_A2DP_STREAM_STATE_STREAMING || sco_active)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

bool app_tws_ibrt_rx_data_filter_callback(const bt_bdaddr_t *bd_addr,uint8_t rx_filter_type,void*para)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;

    RUNTIME_ASSERT(bd_addr != NULL,"%s bd_addr NULL",__func__);

    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((bt_bdaddr_t *)bd_addr);

    if ((p_mobile_info != NULL) && (p_mobile_info->snoop_connected == true) && (p_mobile_info->current_role == BT_IBRT_SLAVE) && (p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE))
    {
        //LOG_I("ui_log:mobile=%x,IBRT SLAVE",p_mobile_info->mobile_conhandle);

        if (rx_filter_type == BTIF_BTM_RX_FILTER_HCI_TYPE)
        {
            //No profile restored,ignore HCI rx data
            if (!p_mobile_info->ibrt_constate && !p_mobile_info->profile_exchanged)
            {
                return true;
            }
        }
        //else if (rx_filter_type == BTIF_BTM_RX_FILTER_L2C_TYPE)
        //{
            //iBRT SLAVE ignore L2CAP connection request to create new channel since wait IBRT MASTER exchange profile
            //return true;
        //}
    }

    return false;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_hci_tx_buf_tss_process
 Description  : process hci tx buf FOR tws switch
 Input        : None
 Output       :
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_hci_tx_buf_tss_process(void)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    uint8_t *hci_tx_buf = NULL;
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *mobile_addr = NULL;
    tss_state_e  tss_state;

    int max_link = app_tws_ibrt_support_max_remote_link();
    for (int i = 0; i < max_link; i++)
    {
        curr_device = app_bt_get_device(i);
        mobile_addr = &curr_device->remote;
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
        if (p_mobile_info == NULL)
        {
            continue;
        }
        tss_state = app_tws_ibrt_get_tss_state(p_mobile_info);
        if (tss_state & (TSS_TX_WAIT_STATE | TSS_TIMER_WAIT_STATE))
        {
            if ((bts_bt_sink_conn_get_ibrt_role(mobile_addr) == BT_IBRT_MASTER)
                && bts_bt_conn_dev_acl_link_connected(mobile_addr)
                && bts_tws_conn_is_tws_link_connected())
            {
                hci_tx_buf = btif_hci_peek_hci_tx_buf(IBRT_HBT_TX_ACL,app_ibrt_conn_get_dev_acl_handle(mobile_addr));
                if (hci_tx_buf != NULL)
                {
                    btif_hci_ahead_hci_tx_buf(hci_tx_buf);
                    if (tss_state == TSS_TIMER_WAIT_STATE)
                    {
                        LOG_D("delay_hci_tss_cmd_timer_id cancel");
                        osTimerStop(p_mobile_info->delay_tws_switch_cmd_timer_id);
                        app_tws_ibrt_set_tss_state(p_mobile_info,TSS_TX_WAIT_STATE);
                    }
                    else
                    {
                        LOG_D("delay_hci_tss_cmd_timer_id:tx_buf not empty, wait");
                    }
                }
                else
                {
                    //start tss cmd wait timer if has not started
                    if (tss_state == TSS_TX_WAIT_STATE)
                    {
                        LOG_D("delay_hci_tss_cmd_timer_id start");
                        osTimerStart(p_mobile_info->delay_tws_switch_cmd_timer_id,TSS_DELAY_HCI_CMD_TIMEOUT_MS);
                        app_tws_ibrt_set_tss_state(p_mobile_info,TSS_TIMER_WAIT_STATE);
                    }
                }
            }
        }
    }
#endif
}

void app_tws_ibrt_set_tss_state(ibrt_mobile_info_t *p_mobile_info,tss_state_e state)
{
    if(p_mobile_info != NULL)
    {
        p_mobile_info->tss_state = state;
    }
}

tss_state_e app_tws_ibrt_get_tss_state(ibrt_mobile_info_t *p_mobile_info)
{
    if (p_mobile_info != NULL)
    {
        return p_mobile_info->tss_state;
    }

    return TSS_IDLE_STATE;
}

void app_tws_ibrt_reset_tss_state(ibrt_mobile_info_t *p_mobile_info)
{
    if (p_mobile_info != NULL)
    {
        app_tws_ibrt_set_tss_state(p_mobile_info,TSS_IDLE_STATE);
        osTimerStop(p_mobile_info->delay_tws_switch_cmd_timer_id);
    }
}

void app_tws_ibrt_set_controller_rx_flow_stop(ibrt_mobile_info_t *p_mobile_info)
{
    if ((bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr) == BT_IBRT_MASTER)
        && (app_tws_ibrt_get_tss_state(p_mobile_info) > TSS_IDLE_STATE))
    {
        LOG_D("%s",__func__);
    }
}

void app_tws_ibrt_clear_controller_rx_flow_stop(ibrt_mobile_info_t *p_mobile_info)
{
    if ((bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr) == BT_IBRT_SLAVE)
        && (app_tws_ibrt_get_tss_state(p_mobile_info) > TSS_IDLE_STATE))
    {
        LOG_D("%s",__func__);
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_store_mobile_link_key
 Description  : store mobile link key
 Input        : uint8_t *p_link_key
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/2
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_store_mobile_link_key(const bt_bdaddr_t *addr,uint8_t *p_link_key)
{
    ibrt_mobile_info_t *mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);

    if(mobile_info != NULL)
    {
        memcpy(&mobile_info->mobile_linkKey[0], p_link_key, BTIF_LINK_KEY_SIZE);
    }
}

/*****************************************************************************
 Prototype    : bts_bt_conn_dev_link_exit_sniff_mode
 Description  : exit sniff with mobile
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/1
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bt_status_t bts_bt_conn_dev_link_exit_sniff_mode(const bt_bdaddr_t *p_dev_addr)
{
    ibrt_mobile_info_t *p_dev_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_dev_addr);
    if (bts_bt_conn_dev_acl_link_connected(p_dev_addr))
    {
        bes_bt_me_acl_stop_sniff(p_dev_info->mobile_conhandle);
    }
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    else if (bts_ibrt_conn_is_ibrt_link_connected(p_dev_addr))
    {
        exit_sniff_info_t exit_sniff;
        exit_sniff.mobile_addr = *p_dev_addr;
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_EXIT_MOBILE_SNIFF_MODE, \
                          (uint8_t *)&exit_sniff, \
                          sizeof(exit_sniff_info_t));
    }
#endif
    else
    {
        return BT_STS_FAILED;
    }
    return BT_STS_SUCCESS;
}

static void (*_vender_ll_monitor_callback)(uint16_t handle, uint8_t ser) = NULL;
void app_hci_vender_register_ll_monitor_handle(void (*fn)(uint16_t handle, uint8_t ser))
{
    _vender_ll_monitor_callback = fn;
}

/*****************************************************************************
 Prototype    : app_hci_vender_ibrt_ll_monitor_handle
 Description  : ll monitor
 Input        : uint32_t *ptr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_hci_vender_ibrt_ll_monitor_handle(uint16_t handle, uint8_t *ptr)
{
    uint16_t Total_rx_tx = 0;
    uint16_t Total_err = 0;
    uint16_t ser = 0;

    bt_drv_reg_op_hci_vender_ibrt_ll_monitor(ptr, &Total_err, &Total_rx_tx);

    if (Total_rx_tx)
    {
        ser = Total_err*100/Total_rx_tx;
    }

    LOG_D("update packet lost ser:%d err %d total %d ",ser,Total_err,Total_rx_tx);

    if (_vender_ll_monitor_callback) {
        _vender_ll_monitor_callback(handle, ser);
    }
}

void bts_bt_sink_profile_hook_callbcak_handle(uint64_t profile, const bt_bdaddr_t *addr, void *param)
{
    const app_ibrt_profiles_hook_cb* profiles_hook_cb = bts_bt_conn_get_ctrl()->profiles_hook_cb;

    if (!profiles_hook_cb)
    {
        return;
    }

    switch(profile)
    {
        case BTIF_APP_A2DP_PROFILE_ID:
            if(profiles_hook_cb->ibrt_a2dp_state_changed_hook != NULL)
            {
                profiles_hook_cb->ibrt_a2dp_state_changed_hook(addr, (ibrt_conn_a2dp_state_change *)param);
            }
            break;
        case BTIF_APP_HFP_PROFILE_ID:
            if(profiles_hook_cb->ibrt_hfp_state_changed_hook != NULL)
            {
                profiles_hook_cb->ibrt_hfp_state_changed_hook(addr, (ibrt_conn_hfp_state_change *)param);
            }
            break;
        case BTIF_APP_AVRCP_PROFILE_ID:
            if(profiles_hook_cb->ibrt_avrcp_state_changed_hook != NULL)
            {
                profiles_hook_cb->ibrt_avrcp_state_changed_hook(addr, (ibrt_conn_avrcp_state_change *)param);
            }
            break;
        default:
            LOG_D("ibrt_core:app ibrt unhandled callback");
            break;
    }
}

void bts_bt_sink_register_ui_profile_hook_callbcak(const app_ibrt_profiles_hook_cb *cb)
{
    bts_bt_conn_get_ctrl()->profiles_hook_cb = cb;
}

static bts_bt_sink_cb_t bts_bt_sink_cbs =
{
    .profile_callback                    = app_tws_ibrt_profile_callback,
    .global_callback                     = bts_bt_sink_global_callback,
    .l2cap_sdp_disconnect_callback       = app_tws_ibrt_sdp_disconnect_callback,
    .create_acl_failed_callback          = app_ibrt_conn_stack_report_create_acl_failed,
    .avrcp_notify_send_callback          = app_tws_ibrt_avrcp_register_notify_send_callback,
    .avrcp_notify_resp_callback          = app_tws_ibrt_avrcp_register_notify_resp_callback,
    .get_ibrt_handle_callback            = app_tws_ibrt_get_ibrt_handle_callback,
};

int bts_stack_event_cb(const bt_bdaddr_t *bd_addr, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    switch (event)
    {
        case BT_EVENT_SPP_OPENED:
        {
            app_tws_ibrt_spp_callback(bd_addr, event, param.param_ptr);
        } break;
        case BT_EVENT_SPP_CLOSED:
        {
            app_tws_ibrt_spp_callback(bd_addr, event, param.param_ptr);
#ifdef BT_SVC_MODULE_IBRT_ENABLED
            app_tws_ibrt_report_spp_close_to_slave(bd_addr, param.param_ptr);
#endif
        } break;
        default:
            break;
    }

    return 0;
}

void bts_bt_sink_init(void)
{
    uint32_t event_group_masks = 0;

    event_group_masks = BT_EVENT_MASK_SPP_GROUP;
    btif_add_bt_event_callback(bts_stack_event_cb, event_group_masks);

    app_bt_register_bt_sink_callback(&bts_bt_sink_cbs);

    bta_register_bt_sink_callback((void *)&bts_bt_sink_cbs);

    app_ibrt_conn_ctx_init();

    btif_hci_register_acl_tx_buff_tss_process(app_tws_ibrt_hci_tx_buf_tss_process);

    app_ibrt_profile_protect_timer_init();
}

void bts_bt_conn_notify_bluetooth_enabled(void)
{
    ibrt_global_state_change_event evt;
    evt.header.type = IBRT_CONN_EVENT_GLOBAL_STATE;
    evt.state = IBRT_BLUETOOTH_ENABLED;
    bts_bt_conn_event_notify(&evt.header);
}

void bts_bt_conn_notify_bluetooth_disabled(void)
{
    ibrt_global_state_change_event evt;
    evt.header.type = IBRT_CONN_EVENT_GLOBAL_STATE;
    evt.state = IBRT_BLUETOOTH_DISABLED;
    bts_bt_conn_event_notify(&evt.header);
}

/* tws safe disconenct implement */
#define IBRT_DISCONNECT_MAX_TRY_TIME (3)
#define WAIT_FOR_IBRT_DISCONNECT_TIMEOUT     (500)
POSSIBLY_UNUSED static uint8_t stop_ibrt_try_count = 0;
POSSIBLY_UNUSED static uint8_t wait_ibrt_disconnect_mask = 0x00;
typedef ibrt_status_t (*ibrt_disconn_post_func)(void);
POSSIBLY_UNUSED static ibrt_disconn_post_func ibrt_post = NULL;
static void wait_for_ibrt_disconnect_timer_cb(void const *arg);
osTimerDef(wait_tws_diconnect, wait_for_ibrt_disconnect_timer_cb);  // when the timer expires, the function start_machine is called
osTimerId wait_ibrt_diconnect_id = NULL;

bool stop_ibrt_ongoing(void)
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return false;
    }
    return (wait_ibrt_disconnect_mask!=0);
}

POSSIBLY_UNUSED static void wait_ibrt_disconnect_timer_start()
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    if (wait_ibrt_diconnect_id == NULL) {
        wait_ibrt_diconnect_id = osTimerCreate(osTimer(wait_tws_diconnect), osTimerOnce, (void *)0);
        RUNTIME_ASSERT(wait_ibrt_diconnect_id, "wait_tws_disconnect_timer create failed");
    }

    osTimerStart(wait_ibrt_diconnect_id, WAIT_FOR_IBRT_DISCONNECT_TIMEOUT);
}

void wait_for_ibrt_disconnect_timer_cb(void const *arg)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t ibrt_count = app_ibrt_conn_get_ibrt_connected_list(mobile_addr_list);
    LOG_I("custom_api:: wait for ibrt disconnect timer timeout, %d %d", ibrt_count, stop_ibrt_try_count);
    wait_ibrt_disconnect_mask = 0;
    app_ibrt_conn_set_stop_ibrt_ongoing(false);
    if (ibrt_count == 0 || (stop_ibrt_try_count++ == IBRT_DISCONNECT_MAX_TRY_TIME)) {
        if (ibrt_post) {
            ibrt_post();
        }
        return ;
    }
    wait_ibrt_disconnect_timer_start();
    for (uint8_t i = 0; i < ibrt_count; i ++) {
        uint8_t device_id = bt_adapter_get_device_id_byaddr(&mobile_addr_list[i]);
        if(BT_DEVICE_INVALID_ID != device_id)
        {
            wait_ibrt_disconnect_mask |= (1 << device_id);
        }
        app_ibrt_conn_set_stop_ibrt_ongoing(true);
        LOG_I("custom_api:: %s device_id=%d, mask=0x%x", __func__, device_id, wait_ibrt_disconnect_mask);
        bts_ibrt_conn_disconnect_ibrt(&mobile_addr_list[i]);
    }
#endif
}

void app_custom_ui_safe_disconnect_process(uint8_t device_id)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    if (wait_ibrt_disconnect_mask) {
        if(BT_DEVICE_INVALID_ID != device_id)
        {
            wait_ibrt_disconnect_mask &= ~(1 << device_id);
        }
        if (wait_ibrt_disconnect_mask == 0) {
            app_ibrt_conn_set_stop_ibrt_ongoing(false);
            LOG_D("custom_api:: all ibrt disconnected, trigger post func!!!");
            osTimerStop(wait_ibrt_diconnect_id);
            if (ibrt_post) {
                ibrt_post();
            }
        }
    }
#endif
}

void app_custom_ui_safe_disconnect(ibrt_disconn_post_func post_func)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t ibrt_count = app_ibrt_conn_get_ibrt_connected_list(mobile_addr_list);
    ibrt_post = post_func;
    if (ibrt_count == 0) {
        LOG_D("custom_api:: no ibrt links, trigger post func");
        if (ibrt_post) {
            ibrt_post();
        }
        return ;
    }
    LOG_D("custom_api:: start ibrt disconnect timer");
    stop_ibrt_try_count = 0;
    wait_ibrt_disconnect_timer_start();
    for (uint8_t i = 0; i < ibrt_count; i ++) {
        uint8_t device_id = bt_adapter_get_device_id_byaddr(&mobile_addr_list[i]);
        if(BT_DEVICE_INVALID_ID != device_id)
        {
            wait_ibrt_disconnect_mask |= (1 << device_id);
        }
        LOG_D("custom_api:: %s device_id=%d, mask=0x%x", __func__, device_id, wait_ibrt_disconnect_mask);
        app_ibrt_conn_set_stop_ibrt_ongoing(true);
        bts_ibrt_conn_disconnect_ibrt(&mobile_addr_list[i]);
    }
#endif
}

/* safe disconnect all links implement */
static ibrt_status_t app_custom_ui_disconnect_all_mobile_links(void)
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return IBRT_STATUS_ERROR_INVALID_STATE;
    }
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t mobile_count = bts_bt_conn_get_dev_connected_list(mobile_addr_list);
    LOG_D("custom_api:: disconnect all mobile!!!");
    for (uint8_t i = 0; i < mobile_count; i ++) {
        POSSIBLY_UNUSED uint8_t device_id = bt_adapter_get_device_id_byaddr(&mobile_addr_list[i]);
        LOG_D("custom_api:: %s connected device_id=%d", __func__, device_id);
        bts_bt_conn_dev_disconnect_acl_link(&mobile_addr_list[i], NULL);
    }

    return IBRT_STATUS_SUCCESS;
}

/* safe disconnect all links */
static ibrt_status_t app_custom_ui_disconnect_all_links(void)
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return IBRT_STATUS_ERROR_OP_NOT_ALLOWED;
    }
    LOG_D("custom_api:: disconnect all mobiles and tws!!!");
    app_custom_ui_disconnect_all_mobile_links();
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_conn_disconnect_acl_link();
#endif
    return IBRT_STATUS_SUCCESS;
}

void app_custom_ui_all_safe_disconnect(void)
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    app_custom_ui_safe_disconnect(app_custom_ui_disconnect_all_links);
}

/* cancel all links implementation*/
void app_custom_ui_cancel_all_connection(void)
{
    if (btservice_cfg.ux_use_safe_disconnect == false)
    {
        return;
    }
    LOG_D("custom_api:: cancel paging device");
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    uint8_t *bt_peer_addr = bts_tws_get_ctrl()->peer_addr.address;
    if (!bts_tws_conn_is_tws_link_connected())
    {
        btif_hci_cancel_create_connection((bt_bdaddr_t *)bt_peer_addr);
    }
#endif
    uint8_t mobile_count = bts_bt_if_get_dev_list(mobile_addr_list);

    for (uint8_t i = 0; i < mobile_count; i ++)
    {
        if (bts_bt_if_is_dev_link_connecting(&mobile_addr_list[i]))
        {
            btif_hci_cancel_create_connection(&mobile_addr_list[i]);
        }
    }
}

void bts_bt_conn_prevent_sniff_set(uint8_t *p_mobile_addr, uint16_t prv_sniff_bit)
{
    uint16_t conhdl = BT_INVALID_CONN_HANDLE;
    uint8_t device_id  = BT_DEVICE_NUM;
    uint32_t lock;
    do{
        if(p_mobile_addr == NULL)
        {
            break;
        }

        bt_bdaddr_t macAddr;
        memcpy(macAddr.address, p_mobile_addr, sizeof(macAddr.address));

        device_id = btif_me_get_device_id_from_addr(&macAddr);

        conhdl = btif_me_get_acl_conn_handle(&macAddr);
        if(conhdl == BT_INVALID_CONN_HANDLE || device_id >= BT_DEVICE_NUM)
        {
            break;
        }

        lock = int_lock();
        bts_bt_conn_get_ctrl()->bt_prevent_sniff[device_id] |= prv_sniff_bit;
        int_unlock(lock);

        app_tws_ibrt_write_link_policy(&macAddr, BTIF_BLP_DISABLE_ALL);

        btif_remote_device_t* remDev = bes_bt_get_remote_dev_by_address(&macAddr);
        if (remDev && btif_me_get_current_mode(remDev) == BTIF_BLM_SNIFF_MODE)
        {
            app_bt_ME_StopSniff(conhdl);
        }
    }while(0);

    LOG_I("ibrt_sniff_mgr:set sniff prevent,bit=0x%x, dev_id=%d, conhdl=0x%x",prv_sniff_bit,
            device_id, conhdl);
}

void bts_bt_conn_prevent_sniff_clear(uint8_t *p_mobile_addr, uint16_t prv_sniff_bit)
{
    uint16_t conhdl = BT_INVALID_CONN_HANDLE;
    uint8_t device_id  = BT_DEVICE_NUM;
    uint32_t lock;

    bt_bdaddr_t macAddr;
    memcpy(macAddr.address, p_mobile_addr, sizeof(macAddr.address));

    do{
        conhdl = btif_me_get_acl_conn_handle(&macAddr);

        device_id = btif_me_get_device_id_from_addr(&macAddr);
        if(conhdl == BT_INVALID_CONN_HANDLE || device_id >= BT_DEVICE_NUM)
        {
            break;
        }

        lock = int_lock();
        bts_bt_conn_get_ctrl()->bt_prevent_sniff[device_id] &= ~prv_sniff_bit;
        int_unlock(lock);
        app_tws_ibrt_write_link_policy(&macAddr, BTIF_BLP_MASTER_SLAVE_SWITCH|BTIF_BLP_SNIFF_MODE);
    }while(0);

    LOG_I("ibrt_sniff_mgr:clear sniff prevent,bit=0x%x, conhdl=0x%x",prv_sniff_bit, conhdl);
}

bool bts_bt_conn_customer_prevent_sniff(bt_bdaddr_t *p_mobile_addr)
{
    bool prevented = false;
    uint16_t conhdl = BT_INVALID_CONN_HANDLE;
    uint8_t device_id  = BT_DEVICE_NUM;

    do{
        conhdl = btif_me_get_acl_conn_handle(p_mobile_addr);
        device_id = btif_me_get_device_id_from_addr(p_mobile_addr);
        if(conhdl == BT_INVALID_CONN_HANDLE || device_id >= BT_DEVICE_NUM)
        {
            break;
        }

        if(bts_bt_conn_get_ctrl()->bt_prevent_sniff[device_id] > 0)
        {
            prevented = true;
            break;
        }
    }while(0);

    return prevented;
}

void bts_bt_conn_remove_from_basic_profiles(bt_bdaddr_t *p_mobile_addr,uint64_t profile_id)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);

    if (p_mobile_info != NULL)
    {
        p_mobile_info->basic_profiles &= ~profile_id;
    }
    else
    {
        LOG_D("%s,fail",__func__);
    }
}

bt_status_t app_tws_update_local_bt_addr(uint8_t* pBtAddr)
{
    bt_status_t status = btif_me_set_bt_address(pBtAddr);
    memcpy(bt_global_addr, pBtAddr, BTIF_BD_ADDR_SIZE);
    return status;
}

bt_status_t app_tws_update_local_ble_addr(uint8_t* pBleAddr)
{
    bt_status_t status = btif_me_set_bt_address(pBleAddr);
    memcpy(ble_global_addr, pBleAddr, BTIF_BD_ADDR_SIZE);
    return status;
}

struct app_ibrt_profile_req
{
    bool error_status;
    bt_bdaddr_t remote;
    app_ibrt_profile_id_enum profile_id;
    uint32_t extra_data;
};

void app_ibrt_internal_connect_profile_handler(bool is_ibrt_slave_receive_request, uint8_t *p_buff, uint16_t length)
{
    struct app_ibrt_profile_req *profile_req = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T *curr_device = NULL;

    profile_req = (struct app_ibrt_profile_req *)p_buff;
    device_id = app_bt_get_connected_device_id_byaddr(&profile_req->remote);

    LOG_I("%s d%x profile %x status %d", __func__, device_id,
            profile_req->profile_id, profile_req->error_status);

    curr_device = app_bt_get_device(device_id);

    if (curr_device == NULL || !curr_device->acl_is_connected)
    {
        profile_req->error_status = true;
        return;
    }

#ifdef BT_A2DP_SUPPORT
    if (app_bt_manager.config.keep_only_one_stream_close_connected_a2dp &&
            profile_req->profile_id == APP_IBRT_A2DP_PROFILE_ID)
    {
        if (is_ibrt_slave_receive_request)
        {
            uint8_t another_streaming_device = app_bt_audio_select_another_streaming_a2dp(device_id);
            if (another_streaming_device != BT_DEVICE_INVALID_ID)
            {
                struct BT_DEVICE_T *another_device = app_bt_get_device(another_streaming_device);
                if (BTIF_AVRCP_MEDIA_PLAYING == another_device->avrcp_playback_status &&
                        bts_ibrt_conn_is_profile_exchanged(&another_device->remote))
                {
                    LOG_I("%s d%x skip due to another device d%x streaming", __func__,
                            device_id, another_streaming_device);
                    profile_req->error_status = true;
                    curr_device->bt_policy.this_is_closed_bg_a2dp = true;
                    return;
                }
            }
        }
        else
        {
            if (profile_req->error_status)
            {
                LOG_I("%s d%x skip a2dp connect", __func__, device_id);
                curr_device->bt_policy.this_is_closed_bg_a2dp = true;
                return;
            }
        }
    }
#endif

    if (profile_req->error_status)
    {
        LOG_D("%s d%x skip due to remote error_status", __func__, device_id);
        return;
    }

    bes_bt_l2cap_reset_sigid(&curr_device->remote);

    switch (profile_req->profile_id)
    {
        case APP_IBRT_HFP_PROFILE_ID:
            app_bt_reconnect_hfp_profile(&curr_device->remote);
            break;
        case APP_IBRT_A2DP_PROFILE_ID:
            app_bt_reconnect_a2dp_profile(&curr_device->remote, A2DP_ROLE_SNK);
            curr_device->bt_policy.this_is_closed_bg_a2dp = false;
            break;
        case APP_IBRT_AVRCP_PROFILE_ID:
            app_bt_reconnect_avrcp_profile(&curr_device->remote);
            break;
        case APP_IBRT_HID_PROFILE_ID:
            btservice_hid_device_profile_connect(&curr_device->remote, profile_req->extra_data ? true : false);
            break;
        default:
            break;
    }
}

void app_ibrt_internal_disconnect_profile_handler(uint8_t *p_buff, uint16_t length)
{
    struct app_ibrt_profile_req *profile_req = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T *curr_device = NULL;
    profile_req = (struct app_ibrt_profile_req *)p_buff;
    device_id = app_bt_get_device_id_byaddr(&profile_req->remote);
    LOG_I("%s d%x profile %x", __func__, device_id, profile_req->profile_id);
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        return;
    }
    curr_device = app_bt_get_device(device_id);
    switch (profile_req->profile_id)
    {
        case APP_IBRT_HFP_PROFILE_ID:
            app_bt_disconnect_hfp_profile(curr_device->hf_channel);
            break;
        case APP_IBRT_A2DP_PROFILE_ID:
            app_bt_disconnect_a2dp_profile(curr_device->a2dp_connected_stream);
            curr_device->ibrt_disc_a2dp_profile_only = true;
            if (!curr_device->bt_policy.this_is_closed_bg_a2dp)
            {
                curr_device->bt_policy.this_is_closed_bg_a2dp = true;
            }
            break;
        case APP_IBRT_AVRCP_PROFILE_ID:
            app_bt_disconnect_avrcp_profile(curr_device->avrcp_channel);
            break;
        case APP_IBRT_HID_PROFILE_ID:
            btservice_hid_device_profile_disconnect(&profile_req->remote);
            break;
        default:
            break;
    }
}

void app_ibrt_internal_profile_connect(uint8_t device_id, int profile_id, uint32_t extra_data)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    struct app_ibrt_profile_req profile_req = {false, {0}};
    uint8_t ibrt_role = bts_bt_sink_conn_get_ibrt_role(&curr_device->remote);

    if (!bts_bt_conn_notify_check_ui_allow_profile_connect())
    {
        return;
    }

    if (curr_device == NULL || !curr_device->acl_is_connected)
    {
        LOG_D("%s d%x profile %d curr_device NULL", __func__, device_id, profile_id);
        return;
    }

    LOG_I("%s d%x profile %d role %d", __func__, device_id, profile_id, ibrt_role);
    if (profile_id == APP_IBRT_A2DP_PROFILE_ID)
    {
        curr_device->ibrt_disc_a2dp_profile_only = false;
        curr_device->bt_policy.this_is_closed_bg_a2dp = false;
    }

    profile_req.remote = curr_device->remote;
    profile_req.profile_id = (app_ibrt_profile_id_enum)profile_id;
    profile_req.extra_data = extra_data;

#if defined(BT_SVC_MODULE_TWS_ENABLED)
    if (!bts_tws_channel_is_connected())
    {
        app_ibrt_internal_connect_profile_handler(false, (uint8_t*)&profile_req,
                sizeof(struct app_ibrt_profile_req));
        return;
    }
#endif

    if (BT_IBRT_MASTER == ibrt_role)
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (bts_ibrt_conn_is_profile_exchanged(&curr_device->remote))
        {
            if (bts_ibrt_conn_any_role_switch_running()) {
                bts_ibrt_clear_profile_connect_protect(device_id, profile_id);
                app_ibrt_start_profile_connect_delay_timer(device_id, profile_id);
                return;
            } else {
                bts_ibrt_set_profile_connect_protect(device_id, profile_id);
            }
            tws_ctrl_send_cmd(APP_TWS_CMD_CONN_PROFILE_REQ, (uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
        }
        else
#endif
        {
            app_ibrt_internal_connect_profile_handler(false, (uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
        }
    }
    else if (BT_IBRT_SLAVE == ibrt_role)
    {

    }
    else
    {
        LOG_D("snoop link has not successfully connected.");
        if (bts_bt_conn_dev_acl_link_connected(&curr_device->remote))
        {
            LOG_D("mobile link exist, mobile link connect profile...");
            app_ibrt_internal_connect_profile_handler(false, (uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
        }
    }
}

void app_ibrt_internal_profile_disconnect(uint8_t device_id, int profile_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    struct app_ibrt_profile_req profile_req = {false, {0}};
    uint8_t ibrt_role = bts_bt_sink_conn_get_ibrt_role(&curr_device->remote);

    if ((curr_device == NULL) || (!curr_device->acl_is_connected))
    {
        LOG_D("(d%x)%s profile %d curr_device:%p", device_id, __func__, profile_id, curr_device);
        return;
    }

    LOG_I("%s d%x profile %d role %d", __func__, device_id, profile_id, ibrt_role);
    profile_req.remote = curr_device->remote;
    profile_req.profile_id = (app_ibrt_profile_id_enum)profile_id;

    if (profile_id == APP_IBRT_A2DP_PROFILE_ID)
    {
        curr_device->ibrt_disc_a2dp_profile_only = true;
    }

#if defined(BT_SVC_MODULE_TWS_ENABLED)
    if (!bts_tws_channel_is_connected())
    {
        app_ibrt_internal_disconnect_profile_handler((uint8_t*)&profile_req,
                sizeof(struct app_ibrt_profile_req));
        return;
    }
#endif

    if (BT_IBRT_MASTER == ibrt_role)
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        if (bts_ibrt_conn_is_profile_exchanged(&curr_device->remote))
        {
            if (bts_ibrt_conn_any_role_switch_running())
            {
                bts_ibrt_clear_profile_disconnect_protect(device_id, profile_id);
                app_ibrt_start_profile_disconnect_delay_timer(device_id, profile_id);
                return;
            }
            else
            {
                bts_ibrt_set_profile_disconnect_protect(device_id, profile_id);
            }
            tws_ctrl_send_cmd(APP_TWS_CMD_DISC_PROFILE_REQ, (uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
        }
        else
#endif
        {
            app_ibrt_internal_disconnect_profile_handler((uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
        }
    }
    else if (BT_IBRT_SLAVE == ibrt_role)
    {

    }
    else
    {
        app_ibrt_internal_disconnect_profile_handler((uint8_t*)&profile_req,
                    sizeof(struct app_ibrt_profile_req));
    }
}

static void app_ibrt_hfp_delay_conn_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && !curr_device->hf_conn_flag) {
        app_ibrt_internal_profile_connect(curr_device->device_id, APP_IBRT_HFP_PROFILE_ID, 0);
    }
}

static void app_ibrt_a2dp_delay_conn_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && !curr_device->a2dp_conn_flag) {
        app_ibrt_internal_profile_connect(curr_device->device_id, APP_IBRT_A2DP_PROFILE_ID, 0);
    }
}

static void app_ibrt_avrcp_delay_conn_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && !curr_device->avrcp_conn_flag) {
        app_ibrt_internal_profile_connect(curr_device->device_id, APP_IBRT_AVRCP_PROFILE_ID, 0);
    }
}

static void app_ibrt_hfp_delay_disc_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && curr_device->hf_conn_flag) {
        app_ibrt_internal_profile_disconnect(curr_device->device_id, APP_IBRT_HFP_PROFILE_ID);
    }
}

static void app_ibrt_a2dp_delay_disc_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && curr_device->a2dp_conn_flag) {
        app_ibrt_internal_profile_disconnect(curr_device->device_id, APP_IBRT_A2DP_PROFILE_ID);
    }
}

static void app_ibrt_avrcp_delay_disc_handler(void* param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device && curr_device->acl_is_connected && curr_device->avrcp_conn_flag) {
        app_ibrt_internal_profile_disconnect(curr_device->device_id, APP_IBRT_AVRCP_PROFILE_ID);
    }
}

void app_ibrt_profile_protect_timer_init(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    osTimerAttr_t timerattr;
    memset(&timerattr, 0, sizeof(timerattr));
    for (int i = 0; i < BT_DEVICE_NUM; i += 1)
    {
        curr_device = app_bt_get_device(i);
        curr_device->bt_policy.hfp_delay_conn_timer =
            osTimerNew(app_ibrt_hfp_delay_conn_handler, osTimerOnce, curr_device, &timerattr);
        curr_device->bt_policy.a2dp_delay_conn_timer =
             osTimerNew(app_ibrt_a2dp_delay_conn_handler, osTimerOnce, curr_device, &timerattr);
        curr_device->bt_policy.a2dp_delay_conn_timer =
            osTimerNew(app_ibrt_avrcp_delay_conn_handler, osTimerOnce, curr_device, &timerattr);
        curr_device->bt_policy.hfp_delay_disc_timer =
            osTimerNew(app_ibrt_hfp_delay_disc_handler, osTimerOnce, curr_device, &timerattr);
        curr_device->bt_policy.a2dp_delay_disc_timer =
            osTimerNew(app_ibrt_a2dp_delay_disc_handler, osTimerOnce, curr_device, &timerattr);
        curr_device->bt_policy.a2dp_delay_disc_timer =
            osTimerNew(app_ibrt_avrcp_delay_disc_handler, osTimerOnce, curr_device, &timerattr);

        if (curr_device->bt_policy.hfp_delay_conn_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create hfp delay conn timer fail!", i);
        }
        if (curr_device->bt_policy.a2dp_delay_conn_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create a2dp delay conn timer fail!", i);
        }
        if (curr_device->bt_policy.a2dp_delay_conn_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create avrcp delay conn timer fail!", i);
        }
        if (curr_device->bt_policy.hfp_delay_disc_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create hfp delay disc timer fail!", i);
        }
        if (curr_device->bt_policy.a2dp_delay_disc_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create a2dp delay disc timer fail!", i);
        }
        if (curr_device->bt_policy.a2dp_delay_disc_timer == NULL) {
            LOG_D("app_ibrt_profile_protect_timer_init: (d%x) create avrcp delay disc timer fail!", i);
        }
    }
}

void app_ibrt_stop_profile_protect_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device == NULL) {
        return;
    }
    if (curr_device->bt_policy.hfp_delay_conn_timer) {
        osTimerStop(curr_device->bt_policy.hfp_delay_conn_timer);
    }
    if (curr_device->bt_policy.a2dp_delay_conn_timer) {
        osTimerStop(curr_device->bt_policy.a2dp_delay_conn_timer);
    }
    if (curr_device->bt_policy.a2dp_delay_conn_timer) {
        osTimerStop(curr_device->bt_policy.a2dp_delay_conn_timer);
    }
    if (curr_device->bt_policy.hfp_delay_disc_timer) {
        osTimerStop(curr_device->bt_policy.hfp_delay_disc_timer);
    }
    if (curr_device->bt_policy.a2dp_delay_disc_timer) {
        osTimerStop(curr_device->bt_policy.a2dp_delay_disc_timer);
    }
    if (curr_device->bt_policy.a2dp_delay_disc_timer) {
        osTimerStop(curr_device->bt_policy.a2dp_delay_disc_timer);
    }
}

void app_ibrt_start_profile_connect_delay_timer(uint8_t device_id, int profile_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    LOG_I("(d%x) start_profile_connect_delay: profile %d", device_id, profile_id);
    if (curr_device && curr_device->acl_is_connected) {
        switch (profile_id) {
            case APP_IBRT_HFP_PROFILE_ID:
                if (curr_device->bt_policy.hfp_delay_conn_timer) {
                    osTimerStop(curr_device->bt_policy.hfp_delay_conn_timer);
                    osTimerStart(curr_device->bt_policy.hfp_delay_conn_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
                }
                break;
            case APP_IBRT_A2DP_PROFILE_ID:
                if (curr_device->bt_policy.a2dp_delay_conn_timer) {
                    osTimerStop(curr_device->bt_policy.a2dp_delay_conn_timer);
                    osTimerStart(curr_device->bt_policy.a2dp_delay_conn_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
                }
                break;
            case APP_IBRT_AVRCP_PROFILE_ID:
                if (curr_device->bt_policy.a2dp_delay_conn_timer) {
                    osTimerStop(curr_device->bt_policy.a2dp_delay_conn_timer);
                    osTimerStart(curr_device->bt_policy.a2dp_delay_conn_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
                }
                break;
            default:
                break;
        }
    }
}


void app_ibrt_start_profile_disconnect_delay_timer(uint8_t device_id, int profile_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    LOG_I("(d%x) start_profile_connect_delay: profile %d", device_id, profile_id);
    if (!curr_device || !curr_device->acl_is_connected)
    {
        return;
    }

    switch (profile_id) {
        case APP_IBRT_HFP_PROFILE_ID:
            if (curr_device->bt_policy.hfp_delay_disc_timer) {
                osTimerStop(curr_device->bt_policy.hfp_delay_disc_timer);
                osTimerStart(curr_device->bt_policy.hfp_delay_disc_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
            }
            break;
        case APP_IBRT_A2DP_PROFILE_ID:
            if (curr_device->bt_policy.a2dp_delay_disc_timer) {
                osTimerStop(curr_device->bt_policy.a2dp_delay_disc_timer);
                osTimerStart(curr_device->bt_policy.a2dp_delay_disc_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
            }
            break;
        case APP_IBRT_AVRCP_PROFILE_ID:
            if (curr_device->bt_policy.a2dp_delay_disc_timer) {
                osTimerStop(curr_device->bt_policy.a2dp_delay_disc_timer);
                osTimerStart(curr_device->bt_policy.a2dp_delay_disc_timer, APP_IBRT_PROFILE_DELAY_TIME_MS);
            }
            break;
        default:
            break;
    }
}

struct app_ibrt_rfcomm_req
{
    uint8_t reason;
    uint32_t sppdev_ptr;
};

void app_ibrt_internal_disconnect_rfcomm_handler(uint8_t *p_buff)
{
    struct app_ibrt_rfcomm_req *rfcomm_req = NULL;
    bt_spp_channel_t *spp_chan = NULL;
    rfcomm_req = (struct app_ibrt_rfcomm_req *)p_buff;
    spp_chan = (bt_spp_channel_t *)rfcomm_req->sppdev_ptr;
    btif_spp_disconnect(spp_chan->rfcomm_handle, rfcomm_req->reason);
}

void app_ibrt_if_disonnect_rfcomm(bt_spp_channel_t *spp_chan, uint8_t reason)
{
    struct app_ibrt_rfcomm_req rfcomm_req = {0, 0};

    rfcomm_req.reason = reason;
    rfcomm_req.sppdev_ptr = (uint32_t)spp_chan;
    if (!bts_tws_channel_is_connected())
    {
        app_ibrt_internal_disconnect_rfcomm_handler((uint8_t*)&rfcomm_req);
        return;
    }

    uint8_t ibrt_role = bts_bt_sink_conn_get_ibrt_role(&spp_chan->remote);
    LOG_D("(d%x) %s role %d", spp_chan->device_id, __func__, ibrt_role);

    if (BT_IBRT_MASTER == ibrt_role)
    {
        if (bts_ibrt_conn_is_profile_exchanged(&spp_chan->remote))
        {
            tws_ctrl_send_cmd(APP_TWS_CMD_DISC_RFCOMM_REQ, (uint8_t*)&rfcomm_req,
                    sizeof(struct app_ibrt_rfcomm_req));
        }
        else
        {
            app_ibrt_internal_disconnect_rfcomm_handler((uint8_t*)&rfcomm_req);
        }
    }
    else if (BT_IBRT_SLAVE == ibrt_role)
    {
        app_ibrt_internal_disconnect_rfcomm_handler((uint8_t*)&rfcomm_req);
    }
}

#ifdef BT_HFP_SUPPORT

struct switch_background_req
{
    bt_bdaddr_t remote;
    uint8_t hold_state;
    uint32_t trigger_clk;
};

void bts_bt_conn_switch_background_handler(uint8_t *p_buff, uint16_t length)
{
    struct switch_background_req *switch_bg_rsp = (struct switch_background_req*)p_buff;
    if(!switch_bg_rsp)
    {
        LOG_D("%s error", __func__);
    }
    uint8_t device_id = app_bt_get_device_id_byaddr(&switch_bg_rsp->remote);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device && switch_bg_rsp->trigger_clk < app_bt_get_curr_ticks(&switch_bg_rsp->remote))
    {
        LOG_I("###switch failed time passed");
    }
    if(curr_device && curr_device->hf_callheld == switch_bg_rsp->hold_state
        && app_bt_audio_select_another_call_active_hfp(device_id) != BT_DEVICE_INVALID_ID){
        LOG_I("d%x start request switch background!!!", device_id);
        app_bt_audio_trigger_switch_mute_streaming_sco(switch_bg_rsp->trigger_clk);
    }
    LOG_D("%s",__func__);
}

void bts_bt_conn_hold_background_switch(void)
{
    uint8_t current_playing_sco = app_bt_audio_get_curr_playing_sco();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(current_playing_sco);
    struct switch_background_req switch_bg_req ={0};
    uint32_t trigger_btclk = app_bt_audio_trigger_switch_mute_streaming_sco(0);
    if ((curr_device == NULL) || (!curr_device->acl_is_connected))
    {
        LOG_D("%s curr_device is not valid", __func__);
        return;
    }
    if(!curr_device->hf_conn_flag)
    {
        LOG_I("(d%x)dont need switch background",current_playing_sco);
        return;
    }
    switch_bg_req.remote = curr_device->remote;
    switch_bg_req.hold_state = curr_device->hf_callheld;
    switch_bg_req.trigger_clk = trigger_btclk;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    if(bts_tws_channel_is_connected())
    {
        if(bts_ibrt_conn_any_role_switch_running())
        {
            LOG_I("disallow switch bg due to role mismatch");
            return;
        }
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_SWITCH_BACKGROUND, (uint8_t*)&switch_bg_req, sizeof(struct switch_background_req));
    }
    else
#endif
    {
        app_bt_audio_trigger_switch_mute_streaming_sco(app_bt_get_curr_ticks(&curr_device->remote));
    }
}

#endif


#include "apps.h"

static bool g_ibrt_if_bluetooth_is_enabling = false;

void app_ibrt_internal_stack_is_ready(void)
{
    LOG_I("%s", __func__);
    bts_bt_conn_notify_bluetooth_enabled();
    if (g_ibrt_if_bluetooth_is_enabling)
    {
        g_ibrt_if_bluetooth_is_enabling = false;
    }
}

static bool g_ibrt_if_bluetooth_is_disabling = false;

void app_ibrt_internal_link_disconnected(void)
{
    if (g_ibrt_if_bluetooth_is_disabling)
    {
        if (!app_bt_manager.tws_conn.acl_is_connected && !app_bt_count_connected_device())
        {
            bts_bt_conn_notify_bluetooth_disabled();
            g_ibrt_if_bluetooth_is_disabling = false;
        }
    }
}
