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
#include "app_bt.h"
#include "bluetooth_bt_api.h"
#include "bts_ibrt_conn.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_ibrt_callback_handler.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_api.h"
#include "bts_tws_channel.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_ibrt_tws_switch.h"
#include "bts_tws_ctrl_thread.h"
#include "app_bt_stream.h"
#include "besux_cfg.h"
#include "bthost_logger.h"
#include "nvrecord_ble.h"
#include "app_ai_if.h"
#include "audio_policy.h"
#include "app_vendor_cmd_evt.h"
#if defined(GFPS_ENABLED)
#include "gfps.h"
#endif
#ifdef __IAG_BLE_INCLUDE__
#include "bluetooth_ble_api.h"
#endif

void app_ibrt_conn_sync_ble_info(void);

static bts_ibrt_ctrl_t g_ibrt_conn_ctrl;

static bts_ibrt_cb_t bts_ibrt_cbs = {
    .global_callback                     = bts_ibrt_global_callback,
    .rs_profile_protect                  = bts_ibrt_rs_profile_protect,
    .a2dp_command_accept_event           = app_ibrt_pack_a2dp_command_accept_event,
};

bts_ibrt_ctrl_t* bts_ibrt_conn_get_ctrl()
{
    return &g_ibrt_conn_ctrl;
}

void bts_ibrt_conn_register_ui_cbs(const bts_ibrt_to_ui_cbs_t *cbs)
{
    g_ibrt_conn_ctrl.ui_cbs = cbs;
}

void bts_ibrt_conn_event_notify(ibrt_conn_evt_header* evt)
{
    const bts_ibrt_to_ui_cbs_t *p_cbs = bts_ibrt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->ibrt_event_notify)
    {
        p_cbs->ibrt_event_notify((void *)evt);
    }
}

void bts_ibrt_conn_vendor_event_notify(uint8_t evt_type, uint8_t * buffer, uint32_t length)
{
    const bts_ibrt_to_ui_cbs_t *p_cbs = bts_ibrt_conn_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->vendor_event_notify)
    {
        p_cbs->vendor_event_notify(evt_type, buffer, length);
    }
}

void bts_ibrt_restart_ibrt_handle_timer_cb(void const *ctx)
{
    ibrt_state_machine_t* p_ibrt_link_sm = (ibrt_state_machine_t*)ctx;

    if (p_ibrt_link_sm->used)
    {
        app_ibrt_conn_send_ibrt_msg(&p_ibrt_link_sm->current_mobile_addr, SIG_RETRY_START_IBRT, 0, 0);
    }
}
osMutexDef(ibrt_core_mutex_def);
void bts_ibrt_conn_init(void)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    ibrt_state_machine_t *p_ibrt_sm = NULL;
    for (uint8_t index = 0; index < BT_DEVICE_NUM; index++)
    {
        p_ibrt_sm = &p_ibrt_conn_ctrl->ibrt_sm[index];
        p_ibrt_sm->used = 0;
        p_ibrt_sm->device_id = index;

        osTimerInit(p_ibrt_sm->restart_ibrt_timer_def, bts_ibrt_restart_ibrt_handle_timer_cb);
        p_ibrt_sm->restart_ibrt_timer_id =
            osTimerCreate(&p_ibrt_sm->restart_ibrt_timer_def.os_timer_def, osTimerOnce, p_ibrt_sm);
    }

    hci_register_cmd_filter_handler_callback(app_tws_ibrt_slave_cmd_filter);
    // osMutexInit(p_ibrt_conn_ctrl->ibrt_core_mutex_def);
    p_ibrt_conn_ctrl->ibrt_core_mutex = osMutexCreate(osMutex(ibrt_core_mutex_def));
    bts_ibrt_conn_rs_mgr_init();
    app_bt_register_ibrt_callback(&bts_ibrt_cbs);
    bta_register_tws_ibrt_callback((void *)&bts_ibrt_cbs);
#ifdef __IAG_BLE_INCLUDE__
    bes_ble_gap_reg_sync_info(app_ibrt_conn_sync_ble_info);
#endif

#ifdef CODEC_ERROR_HANDLING
    af_register_enter_abnormal_state_callback(bts_ibrt_conn_codec_error_handler);
#endif

    bts_ibrt_hci_init();
}

void bts_ibrt_conn_dump_info(void)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_state_machine_t* p_ibrt_iter = NULL;
    LOG_I("ibrt connected count = %d", bts_ibrt_conn_get_link_count());

    for (uint8_t idx = 0; idx < support_max_remote_link; idx++)
    {
        p_ibrt_iter = &p_ibrt_conn_ctrl->ibrt_sm[idx];
        if (p_ibrt_iter->used)
        {
            LOG_I("ibrt mobile Addr:");
            DUMP8_I(p_ibrt_iter->current_mobile_addr.address, sizeof(bt_bdaddr_t));
            LOG_I("ibrt role(%d) =%d", idx, p_ibrt_iter->ibrt_extra_mobile_info->current_role);
        }
    }
}

#if BLE_AUDIO_ENABLED
ibrt_status_t app_ibrt_conn_notify_bt_nv_changed(bt_bdaddr_t* mobile_addr)
{
    if (bts_tws_channel_is_connected())
    {
        int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_NOTIFY_BT_NV_RECORED_CHANGED,mobile_addr->address,6);
        if(status == 0)
        {
            return IBRT_STATUS_PENDING;
        }
        else
        {
            return IBRT_STATUS_ERROR_NO_CONNECTION;
        }
    }

    return IBRT_STATUS_ERROR_NO_CONNECTION;
}

ibrt_status_t app_ibrt_conn_sync_smp_remote_device(uint8_t* buf,uint16_t len )
{
    if (bts_tws_channel_is_connected())
    {
        int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_REMOTE_SMP_DEV,buf,len);
        if(status == 0)
        {
            return IBRT_STATUS_PENDING;
        }
        else
        {
            return IBRT_STATUS_ERROR_NO_CONNECTION;
        }
    }

    return IBRT_STATUS_ERROR_NO_CONNECTION;
}
#endif

static bool stop_ibrt_is_ongoing = false;
void app_ibrt_conn_set_stop_ibrt_ongoing(bool stop_ibrt)
{
    stop_ibrt_is_ongoing = stop_ibrt;
}

bool app_ibrt_conn_stop_ibrt_ongoing(void)
{
    return stop_ibrt_is_ongoing;
}

void app_ibrt_conn_profile_data_exchange(ibrt_mobile_info_t* mobile_info)
{
    if (bts_bt_if_is_dev_link_connected(&mobile_info->mobile_addr))
    {
        LOG_I("ibrt_core:start wait timer 10s");
        osTimerStart(mobile_info->wait_profile_ready_timer_id, 10000);
        app_ibrt_send_profile_data(mobile_info, mobile_info->mobile_constate, true);
    }
    else
    {
        LOG_D("send profile data error, no mobile link");
    }
}

ibrt_status_t app_ibrt_conn_notify_ui_info(uint8_t *buf, uint16_t len)
{
    int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_NOTIFY_UI_INFO, buf, len);
    if(status == 0)
    {
        return IBRT_STATUS_PENDING;
    }
    else
    {
        LOG_D("ibrt_core:send sync ui mode fail = %d",status);
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}

bool app_ibrt_common_chnl_send_data(uint8_t *buf, uint16_t len)
{
    int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_COMMON_CHNL, buf, len);
    if (status == 0) {
        return true;
    } else {
        LOG_D("ibrt_core:common chnl send data fail = %d", status);
        return false;
    }
}

void app_ibrt_conn_notify_prepare_complete(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;

    for (uint8_t index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if (p_iter->used)
        {
            app_ibrt_conn_send_mobile_msg(&p_iter->current_addr,EVT_ROLE_SWITCH_PREPARATION_COMPLETED, 0, 0);
        }
    }
}

void app_ibrt_internal_gfps_role_switch_prepare()
{
#if defined(GFPS_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gfps_role_switch_prepare();
#endif
}


/* definition of the bes ibrt core layer ibrt API */
void app_ibrt_middleware_master_prepare_rs(uint8_t *p_buff, uint16_t length)
{
#ifdef __IAG_BLE_INCLUDE__
    bes_ble_roleswitch_start(bts_core_get_ui_role());
#endif

    if ((*p_buff == AI_SPEC_GSOUND) && btservice_cfg.ux_bisto_support)
    {
        btservice_tws_update_roleswitch_initiator(BT_IBRT_SLAVE);
        btservice_tws_request_roleswitch();
    }
    if ((*p_buff != AI_SPEC_GSOUND) && btservice_cfg.ux_ai_voice_support)
    {
        btservice_ai_tws_master_role_switch_prepare();
    }

#if defined(GFPS_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    gfps_role_switch_prepare();
#endif

}

void app_ibrt_middleware_slave_continue_rs(uint8_t *p_buff, uint16_t length)
{
    LOG_I("%s len %d", __func__, length);
    DUMP8_I(p_buff, length);

    if ((*p_buff != AI_SPEC_GSOUND) && btservice_cfg.ux_ai_voice_support)
    {
        btservice_ai_tws_role_switch_prepare_done();
    }
    else
    {
        bts_tws_if_switch_prepare_done(IBRT_ROLE_SWITCH_USER_AI, (uint32_t)*p_buff);
    }
}

void app_ibrt_middleware_role_switch_complete_handler(uint8_t newRole)
{
    LOG_D("middleware_role_switch_complete role:%d", newRole);
    btservice_gsound_on_system_role_switch_done(newRole);

    btservice_ai_tws_role_switch_complete();

#ifdef __IAG_BLE_INCLUDE__
    bes_ble_roleswitch_complete(newRole);
#endif

    btservice_ota_send_role_switch_complete();
}

static void app_ibrt_internal_ai_role_switch_prepare(uint32_t *wait_ms)
{
    if (btservice_cfg.ux_ai_voice_support || btservice_cfg.ux_bisto_support)
    {
        ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
        p_ibrt_ctrl->ibrt_ai_role_switch_handle = btservice_ai_tws_role_switch_prepare(wait_ms);
        if (p_ibrt_ctrl->ibrt_ai_role_switch_handle)
        {
            p_ibrt_ctrl->ibrt_role_switch_handle_user |= IBRT_ROLE_SWITCH_USER_AI;
        }
    }
}

static void app_ibrt_internal_ble_role_switch_start(void)
{
#ifdef __IAG_BLE_INCLUDE__
        bes_ble_roleswitch_start(bts_core_get_ui_role());
#endif
}

/*
* tws preparation before tws switch if needed
*/
bool app_ibrt_internal_tws_switch_prepare_needed(uint32_t *wait_ms)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    if (p_ibrt_ctrl->ibrt_role_switch_handle_user)
    {
        // this means another mobile link sm had reached here and
        // the tws role switch preparation is already on-going.
        // so we can just let the very mobile link wait for role switch
        // preparation complete event to be informed to both mobile links
        *wait_ms = 800;
        return true;
    }

    bool ret = false;

#ifndef ENHANCED_TWS_UI_ENABLED
    // If local device is slave and launch role switch, open uplink firstly.
    // After role switch finished, local device will be master. So open uplink firstly.
    if (bts_core_get_ui_role() == BT_IBRT_SLAVE)
    {
        btservice_to_audio_sco_chain_set_master_role(true);
    }
#endif

    app_ibrt_internal_ble_role_switch_start();
    app_ibrt_internal_ai_role_switch_prepare(wait_ms);
#if defined(GFPS_ENABLED) && !defined(FREEMAN_ENABLED_STERO)
    app_ibrt_internal_gfps_role_switch_prepare();
#endif

    if (btservice_get_bes_ota_state())
    {
        p_ibrt_ctrl->ibrt_role_switch_handle_user |= IBRT_ROLE_SWITCH_USER_OTA;
        *wait_ms = 800;
    }

    if (p_ibrt_ctrl->ibrt_role_switch_handle_user)
    {
        ret = true;
    }

    LOG_I("tws_switch_prepare_needed %d wait_ms %d handle 0x%x 0x%x", ret, *wait_ms,
                                                p_ibrt_ctrl->ibrt_ai_role_switch_handle,
                                                p_ibrt_ctrl->ibrt_role_switch_handle_user);
    return ret;
}

static void app_tws_ibrt_directly_sync_sco_codec_info(const void* remote, uint8_t codec)
{
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    if (bts_tws_if_is_tws_link_connected())
    {
        const uint8_t *bdaddr = (uint8_t *)remote;
        uint8_t action[] = {IBRT_TWS_PERFORM_SCO_CODEC_INFO_SYNC, codec,
                            bdaddr[0], bdaddr[1], bdaddr[2], bdaddr[3], bdaddr[4], bdaddr[5]};
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, action, sizeof(action));
    }
}

void app_tws_ibrt_sync_sco_codec_info_v2(const bt_bdaddr_t* remote, uint8_t codec)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(remote);
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    if(p_mobile_info)
    {
        p_mobile_info->waiting_sync_mask &= ~(BT_WAITING_SYNC_HFP_CODEC);
        LOG_I("%s mask:%x", __func__, p_mobile_info->waiting_sync_mask);
    }
    if (bts_bt_sink_conn_get_ibrt_role((bt_bdaddr_t *)remote) == BT_IBRT_MASTER)
    {
        app_tws_ibrt_directly_sync_sco_codec_info(remote, codec);
    }
}

void app_tws_ibrt_sync_sco_codec_info_when_needed(void)
{
    if (btservice_cfg.ux_hfp_support == false)
    {
        return;
    }
    struct BT_DEVICE_T *curr_device = NULL;
    uint8_t curr_sco_codec = 0;

    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
    if (bt_host_cfg->vendor_codec_en)
    {
        for(int i = 0; i < BT_DEVICE_NUM; i++)
        {
            curr_device = app_bt_get_device(i);
            if(btservice_is_sco_connected(i))
            {
                curr_sco_codec = btservice_hf_get_negotiated_codec(curr_device->hf_channel);
                app_tws_ibrt_directly_sync_sco_codec_info(&curr_device->remote, curr_sco_codec);
            }
        }
    }
}

void app_tws_ibrt_report_spp_close_to_slave(const bt_bdaddr_t *remote, void* param_ptr)
{
    uint8_t dlci;
    bt_spp_callback_param_t *spp_param = (bt_spp_callback_param_t *)param_ptr;

    dlci = spp_param->spp_chan->rfcomm_dlci;
    if (bts_tws_channel_is_connected() && bts_bt_sink_conn_get_ibrt_role(remote) == BT_IBRT_MASTER)
    {
        uint8_t action[sizeof(struct bt_spp_dlc_info_t)+1] = {IBRT_TWS_PERFORM_RELEASE_SPP_DLC_CONNECTION};
        struct bt_spp_dlc_info_t *dest_info = (struct bt_spp_dlc_info_t *)(action + 1);
        dest_info->remote = *((bt_bdaddr_t *)remote);
        dest_info->dlci = dlci;
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, action, sizeof(action));
    }
}

ibrt_status_t app_ibrt_conn_exchange_earbuds_info(uint8_t *ibrt_mgr_info, uint16_t len)
{
    if (bts_tws_channel_is_connected())
    {
        int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_SEND_IBRT_MGR_INFO, (uint8_t*)ibrt_mgr_info,len);
        if(status == 0)
        {
            return IBRT_STATUS_PENDING;
        }
        else
        {
            LOG_D("ibrt_core:Ex info fail reason = %d",status);
            return IBRT_STATUS_ERROR_NO_CONNECTION;
        }
    }

    return IBRT_STATUS_ERROR_NO_CONNECTION;
}

ibrt_status_t app_ibrt_conn_exchange_ibrt_mgr_info_rsp(uint16_t rsp_seq,uint8_t *ibrt_mgr_info, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SEND_IBRT_MGR_INFO, rsp_seq,ibrt_mgr_info, len);

    return IBRT_STATUS_PENDING;
}

ibrt_status_t app_ibrt_conn_notify_running_info(uint8_t *running_info, uint16_t len)
{
    ibrt_status_t result = IBRT_STATUS_ERROR_NO_CONNECTION;

    if (bts_tws_channel_is_connected())
    {
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_NOTIFY_RUNNING_IDLE_INFO, (uint8_t*)running_info,len);
        result = IBRT_STATUS_PENDING;
    }

    return result;
}

ibrt_status_t app_ibrt_conn_notify_running_info_rsp(uint16_t rsp_seq,uint8_t *running_info, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_NOTIFY_RUNNING_IDLE_INFO, rsp_seq, running_info, len);

    return IBRT_STATUS_PENDING;
}

ibrt_status_t app_ibrt_conn_notify_run_complete_info(uint8_t *running_info, uint16_t len)
{
    ibrt_status_t result = IBRT_STATUS_ERROR_NO_CONNECTION;

    if (bts_tws_channel_is_connected())
    {
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_NOTIFY_RUN_COMPLETE_INFO, (uint8_t*)running_info,len);
        result = IBRT_STATUS_PENDING;
    }

    return result;
}

ibrt_status_t app_ibrt_conn_notify_run_complete_info_rsp(uint16_t rsp_seq,uint8_t *running_info, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_NOTIFY_RUN_COMPLETE_INFO, rsp_seq, running_info, len);

    return IBRT_STATUS_PENDING;
}

ibrt_status_t app_ibrt_conn_send_dev_mgr(uint8_t *devices_info, uint16_t len)
{
    ibrt_status_t result = IBRT_STATUS_ERROR_NO_CONNECTION;

    if (bts_tws_channel_is_connected())
    {
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_SEND_DEV_MGR_INFO, (uint8_t*)devices_info,len);
        result = IBRT_STATUS_PENDING;
    }

    return result;
}

ibrt_status_t app_ibrt_conn_send_dev_mgr_rsp(uint16_t rsp_seq,uint8_t *devices_info, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SEND_DEV_MGR_INFO, rsp_seq, devices_info, len);

    return IBRT_STATUS_PENDING;
}

ibrt_status_t app_ibrt_conn_sync_info(uint8_t *buff, uint16_t len)
{
    int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_INFO, buff, len);
    if (status == 0)
    {
        return IBRT_STATUS_PENDING;
    }
    else
    {
        LOG_D("ibrt_core:sync info fail reason = %d", status);
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}

ibrt_status_t app_ibrt_conn_sync_info_rsp(uint16_t rsp_seq,uint8_t *buff, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_SYNC_INFO, rsp_seq,buff, len);
    return IBRT_STATUS_PENDING;
}

ibrt_status_t app_ibrt_conn_destroy_device(uint8_t *buf, uint16_t len)
{
    int status = bts_tws_ctrl_send_cmd(APP_TWS_CMD_DESTROY_DEVICE, buf, len);
    if(status == 0)
    {
        return IBRT_STATUS_PENDING;
    }
    else
    {
        LOG_D("ibrt_core:send destroy req fail = %d",status);
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}

ibrt_status_t app_ibrt_conn_destroy_device_rsp(uint16_t rsp_seq, uint8_t *address, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_DESTROY_DEVICE, rsp_seq, (uint8_t*)address, len);
    return IBRT_STATUS_PENDING;
}

int app_tws_ibrt_start_role_switch(const bt_bdaddr_t *mobile_addr)
{
    return bts_tws_ctrl_send_cmd(APP_TWS_CMD_SWITCH_ROLE, (uint8_t *)mobile_addr, sizeof(bt_bdaddr_t));
}

static ibrt_state_machine_t* bts_ibrt_conn_find_ibrt_link_sm(const bt_bdaddr_t* addr)
{
    uint8_t index = 0;
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    ibrt_state_machine_t *p_iter = NULL;
    ibrt_state_machine_t *p_ibrt_sm = NULL;

    if (NULL == addr)
    {
        LOG_D("ibrt_core:get_ibrt_sm_by_addr,addr is null");
        return NULL;
    }

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_ibrt_conn_ctrl->ibrt_sm[index];
        if ((p_iter->used) && (memcmp(addr, &p_iter->current_mobile_addr, sizeof(bt_bdaddr_t)) == 0))
        {
            p_ibrt_sm = p_iter;
            break;
        }
    }

    return p_ibrt_sm;
}

bool bts_ibrt_conn_is_ibrt_idle(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t* p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_sm != NULL)
    {
        return bts_ibrt_sm_is_idle_state(p_ibrt_sm);
    }
    else
    {
        return true;
    }
}

bool bts_ibrt_conn_is_w4_ibrt(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t *p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_sm != NULL)
    {
        return bts_ibrt_sm_is_w4_ibrt(p_ibrt_sm);
    }
    else
    {
        return false;
    }

}

bool bts_ibrt_conn_is_w4_data_exchange(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t *p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_sm != NULL)
    {
        return bts_ibrt_sm_is_w4_data_exchange(p_ibrt_sm);
    }
    else
    {
        return false;
    }
}

void bts_ibrt_conn_set_exchange_profile_complete(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t* p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_sm)
    {
       bts_ibrt_set_exchange_profiles_status(p_ibrt_sm, true);
    }
}

bool bts_ibrt_conn_is_profile_exchanged(const bt_bdaddr_t *addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);

    if (p_mobile_info != NULL)
    {
        return p_mobile_info->profile_exchanged;
    }
    else
    {
        return false;
    }
}

bool bts_ibrt_conn_is_ibrt_connected(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t* p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);
    if (p_ibrt_sm && p_ibrt_sm->ibrt_extra_mobile_info)
    {
        return p_ibrt_sm->ibrt_extra_mobile_info->snoop_connected;
    }

    return false;
}

ibrt_status_t bts_ibrt_conn_send_ibrt_msg(const bt_bdaddr_t *addr,
        ibrt_sm_message_e evt,uint32_t param0,uint32_t param1)
{
    if (addr != NULL)
    {
        LOG_I("ibrt_core:ibrt_sm_send_msg evt 0x%x to addr: %02x:%02x:*:*:*:%02x",evt,
            addr->address[0], addr->address[1], addr->address[5]);
    }
    ibrt_state_machine_t* p_ibrt_sm = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_sm != NULL)
    {
        bts_ibrt_send_ibrt_msg((uint32_t)p_ibrt_sm, evt, param0, param1);
        return IBRT_STATUS_SUCCESS;
    }
    else
    {
        LOG_D("ibrt_core:ibrt_sm_send_msg evt = 0x%x exp",evt);
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}

ibrt_status_t bts_ibrt_conn_send_msg_to_links(ibrt_sm_message_e evt, uint32_t param0, uint32_t param1)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t index = 0; index < support_max_remote_link; index++)
    {
        if (p_ibrt_conn_ctrl->ibrt_sm[index].used)
        {
            bts_ibrt_send_ibrt_msg((uint32_t)&p_ibrt_conn_ctrl->ibrt_sm[index], evt, param0, param1);
        }
    }

    return IBRT_STATUS_SUCCESS;
}

void bts_ibrt_conn_ibrt_sm_quit(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t* p_ibrt_link = bts_ibrt_conn_find_ibrt_link_sm(addr);

    if (p_ibrt_link != NULL && p_ibrt_link->used)
    {
        p_ibrt_link->used = 0;
        osTimerStop(p_ibrt_link->restart_ibrt_timer_id);
        LOG_I("ibrt_core:ibrt sm %d quit success",p_ibrt_link->device_id);
    }
    else
    {
        LOG_D("ibrt_core:Exp,can't find corresponding ibrt sm");
    }
}

static ibrt_state_machine_t* bts_ibrt_conn_alloc_ibrt_sm(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        return NULL;
    }
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    ibrt_state_machine_t* p_ibrt_link = bts_ibrt_conn_find_ibrt_link_sm(addr);
    ibrt_mobile_info_t* p_mobile_info  = bts_bt_sink_conn_get_mobile_info_by_addr(addr);
    uint8_t ibrt_link_count = bts_ibrt_conn_get_link_count();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *mobile_sm_ptr = NULL;
    ibrt_state_machine_t *allocated_ibrt_sm = NULL;

    LOG_I("ibrt_core:ibrt sm size = %d", ibrt_link_count);
    DUMP8_I(addr->address, sizeof(bt_bdaddr_t));

    if(p_mobile_info == NULL)
    {
        LOG_D("ibrt_core:get_ibrt_sm fail");
        DUMP8_D(addr->address, sizeof(bt_bdaddr_t));
        return NULL;
    }

    if(p_ibrt_link != NULL)
    {
        return p_ibrt_link;
    }

    if(ibrt_link_count < support_max_remote_link)
    {
        mobile_sm_ptr = bts_bt_sink_conn_get_mobile_sm_by_addr(addr);
        if(mobile_sm_ptr == NULL)
        {
            LOG_D("warning!!! plz check why mobile sm is null");
            return NULL;
        }

        for (uint8_t index = 0; index < support_max_remote_link; index++)
        {
            p_ibrt_link = &p_ibrt_conn_ctrl->ibrt_sm[index];
            //alloc new
            if (!p_ibrt_link->used)
            {
                memcpy((char*)&p_ibrt_link->current_mobile_addr, (char*)addr, sizeof(bt_bdaddr_t));
                p_ibrt_link->used = 1;
                p_ibrt_link->device_id = mobile_sm_ptr->device_id;
                p_ibrt_link->ibrt_extra_mobile_info = p_mobile_info;
                allocated_ibrt_sm = p_ibrt_link;
                bts_ibrt_sm_start(p_ibrt_link);
                break;
            }
        }
    }
    else
    {
        LOG_D("ibrt_core:recv connect request while already startup.");
    }
    return allocated_ibrt_sm;
}

uint32_t bts_ibrt_conn_get_ibrt_constate(void* addr)
{
    ibrt_mobile_info_t *mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)addr);

    return mobile_info ? mobile_info->ibrt_constate : 0;
}

uint8_t app_ibrt_conn_get_ibrt_connected_list(bt_bdaddr_t *addr_list)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t ibrt_link_count = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if ((p_iter->used) && bts_ibrt_conn_is_ibrt_connected(&p_iter->current_addr))
        {
            memcpy(addr_list++, &p_iter->current_addr, BD_ADDR_LEN);
            ibrt_link_count++;
        }
    }

    return ibrt_link_count;
}

uint8_t app_ibrt_conn_get_snoop_connected_link_num(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t count = 0;

    for (uint8_t index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];
        if ((p_iter->used) && (p_iter->mobile_dev_info.snoop_connected == true))
        {
            count++;
        }
    }

    return count;
}

uint8_t bts_ibrt_conn_get_link_count(void)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    uint8_t ibrt_link_count = 0;

    for (uint8_t i = 0; i < support_max_remote_link; i++)
    {
        if (p_ibrt_conn_ctrl->ibrt_sm[i].used
            && bts_ibrt_conn_is_ibrt_connected(&p_ibrt_conn_ctrl->ibrt_sm[i].current_mobile_addr))
        {
            ++ibrt_link_count;
        }
    }

    return ibrt_link_count;
}

bool bts_ibrt_conn_any_ibrt_connected(void)
{
    if (bts_ibrt_conn_get_link_count())
    {
        return true;
    }

    return false;
}

bool bts_ibrt_conn_any_snoop_link(void)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t i = 0; i < support_max_remote_link; i++)
    {
        if (p_ibrt_conn_ctrl->ibrt_sm[i].used &&
            bts_ibrt_conn_is_ibrt_connected(&p_ibrt_conn_ctrl->ibrt_sm[i].current_mobile_addr) &&
            bts_ibrt_conn_is_ibrt_link_connected(&p_ibrt_conn_ctrl->ibrt_sm[i].current_mobile_addr))
        {
            return true;
        }
    }

    return false;
}

uint8_t bts_ibrt_conn_get_snoop_mobile_count()
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;
    uint8_t snoop_link_count = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if ((p_iter->used) && (p_iter->mobile_dev_info.ibrt_conhandle != BT_INVALID_CONN_HANDLE))
        {
            ++snoop_link_count;
        }
    }

    return snoop_link_count;
}

uint16_t bts_ibrt_conn_get_ibrt_handle(const bt_bdaddr_t *p_bd_addr)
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
        return BT_INVALID_CONN_HANDLE;
    }
    else
    {
        return p_mobile_info->ibrt_conhandle;
    }
}

ibrt_status_t bts_ibrt_conn_slave_startup_ibrt(const bt_bdaddr_t *addr, ibrt_sm_message_e param)
{
    if(bts_ibrt_conn_find_ibrt_link_sm(addr))
    {
        LOG_D("slave_startup_ibrt,already exist");
        return IBRT_STATUS_ERROR_CONNECTION_EXISTS;
    }

    ibrt_state_machine_t* p_ibrt_sm = bts_ibrt_conn_alloc_ibrt_sm(addr);
    if(p_ibrt_sm != NULL)
    {
        bts_ibrt_send_ibrt_msg((uint32_t)p_ibrt_sm, param, 0, 0);
    }
    else
    {
        LOG_I("startup_ibrt error");
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }

    return IBRT_STATUS_SUCCESS;
}

bool app_tws_ibrt_start_needed(const bt_bdaddr_t* mobile_addr)
{
    bool status = true;
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();

    if ((bts_tws_if_is_tws_link_connected() == false)
        || (bts_tws_if_is_besaud_connnected() == false))
    {
        LOG_W("tws_ibrt_log:no need start ibrt due to no tws link");
        return false;
    }
    else if (!bts_bt_conn_dev_acl_link_connected(mobile_addr))
    {
        LOG_W("tws_ibrt_log:mobile already disconnect");
        return false;
    }
    else if (bts_ibrt_conn_is_ibrt_connected(mobile_addr))
    {
        LOG_W("tws_ibrt_log:ibrt already started");
        return false;
    }
    else if (bt_host_cfg->pts_test_dont_bt_role_switch)
    {
        LOG_W("tws_ibrt_log:dont start ibrt when PTS test");
        return false;
    }

    LOG_D("tws_ibrt_log:need to start ibrt");

    return status;
}

static ibrt_status_t bts_ibrt_conn_send_connect_ibrt(const bt_bdaddr_t *addr)
{
    ibrt_state_machine_t* p_ibrt_sm = NULL;

    if(NULL == addr)
    {
        LOG_D("ibrt_core:ibrt addr is nullptr");
        return IBRT_STATUS_ERROR_INVALID_PARAMETERS;
    }

    p_ibrt_sm = bts_ibrt_conn_alloc_ibrt_sm(addr);
    if(p_ibrt_sm != NULL)
    {
        LOG_D("ibrt_core:start device %d ibrt",p_ibrt_sm->device_id);
        bts_ibrt_send_ibrt_msg((uint32_t)p_ibrt_sm, SIGNAL_START_IBRT, (uint32_t)bts_bt_sink_conn_get_mobile_info_by_addr(addr), 0);
        return IBRT_STATUS_SUCCESS;
    }
    else
    {
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}


ibrt_status_t bts_ibrt_conn_connect_ibrt(const bt_bdaddr_t *addr)
{
    if (bts_ibrt_conn_send_connect_ibrt(addr) == IBRT_STATUS_SUCCESS)
    {
        return IBRT_STATUS_SUCCESS;
    }
    else
    {
        return IBRT_STATUS_ERROR_OP_NOT_ALLOWED;
    }
}

ibrt_status_t bts_ibrt_conn_disconnect_ibrt(const bt_bdaddr_t *addr)
{
    if (bts_ibrt_conn_is_ibrt_connected(addr))
    {
        app_ibrt_conn_send_ibrt_msg(addr,SIGNAL_STOP_IBRT, 0, 0);
        return IBRT_STATUS_SUCCESS;
    }
    else
    {
        return IBRT_STATUS_ERROR_NO_CONNECTION;
    }
}

void bts_ibrt_conn_disconnect_all_ibrt(void)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();

    for (uint8_t i = 0; i < support_max_remote_link; i++)
    {
        if (p_ibrt_conn_ctrl->ibrt_sm[i].used
            && bts_ibrt_conn_is_ibrt_connected(&p_ibrt_conn_ctrl->ibrt_sm[i].current_mobile_addr))
        {
            bts_ibrt_conn_disconnect_ibrt(&p_ibrt_conn_ctrl->ibrt_sm[i].current_mobile_addr);
        }
    }
}

bool app_tws_ibrt_set_env_needed(const bt_bdaddr_t *mobile_addr)
{
    bool set_env_needed = app_tws_ibrt_start_needed(mobile_addr);
    return set_env_needed;
}

void app_tws_ibrt_set_env(const bt_bdaddr_t *mobile_addr)
{
    set_env_info_t set_env_info = {};

    if (bes_bt_me_acl_is_disconnecting(mobile_addr))
    {
        // stack have initiated disconnection
        LOG_I("ibrt_core: link disconnecting so skip set_env, and wait for disconnection");
        return;
    }

    LOG_I("set %02x env cmd", mobile_addr->address[0]);
    memcpy(&set_env_info.mobile_addr, mobile_addr, sizeof(bt_bdaddr_t));
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_SET_ENV, (uint8_t*)&set_env_info,sizeof(set_env_info_t));
}

void app_ibrt_conn_sync_ble_info(void)
{
    bts_tws_if_prepare_user_sync_tws_info();
    bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_BLE_INFO);
    bts_tws_if_flush_user_sync_tws_info();
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_slave_ibrt_link_connected
 Description  : check if ibrt link connected
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/4
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool bts_ibrt_conn_is_ibrt_link_connected(const bt_bdaddr_t *p_dev_addr)
{
    ibrt_mobile_info_t *p_dev_info = NULL;

    if (!p_dev_addr)
    {
        //just for test, null addr should assert later
        p_dev_info = bts_bt_sink_conn_get_mobile_info_ext();
    }
    else
    {
        p_dev_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_dev_addr);
    }

    if (p_dev_info && p_dev_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)
    {
        return true;
    }
    else
    {
        return false;
    }
}
