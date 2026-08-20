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
#include "bts_ibrt_callback_handler.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_api.h"
#include "bts_tws_channel.h"
#include "bts_ibrt_tws_switch.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "besux_cfg.h"
#include "bt_if.h"
#include "app_vendor_cmd_evt.h"
#include "bthost_logger.h"
/*****************************************************************************
 Prototype    : bts_ibrt_global_callback
 Description  : golbal handler callback for ibrt module
 Input        : const btif_event_t *event
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_ibrt_global_callback(const btif_event_t *event)
{

}

void app_ibrt_conn_cmd_complete_callback(uint16_t opcode, uint8_t *param, uint8_t param_len)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;

    if (param && param[0])
    {
        switch (opcode)
        {
            case IBRT_HCI_STOP_IBRT_OPCODE:
                app_ibrt_conn_send_ibrt_msg((bt_bdaddr_t *)&param[1],EVT_STOP_IBRT_COMPLETED,IBRT_UI_STATUS_ERROR, 0);
                if (IBRT_UI_CMD_DISALLOWED == param[0])
                {
                    stop_ibrt_info_t stop_ibrt_info;
                    stop_ibrt_info.mobile_addr = *(bt_bdaddr_t *)&param[1];
                    bts_tws_ctrl_send_cmd(APP_TWS_CMD_STOP_IBRT_FAILED, (uint8_t *)&stop_ibrt_info, sizeof(stop_ibrt_info));
                }
                break;
            case IBRT_HCI_START_IBRT_OPCODE:
                if (IBRT_UI_NO_ERROR != param[0])
                {
                    LOG_D("ibrt_core:start ibrt failed, error status=0x%x, handle = 0x%02x",
                        param[0], param[1]);
                    p_mobile_info = app_ibrt_conn_get_mobile_info_by_hci_handle(param[1]);
                    if (p_mobile_info)
                    {
                        app_ibrt_conn_send_ibrt_msg((bt_bdaddr_t *)&p_mobile_info->mobile_addr,EVT_START_IBRT_COMPLETED, param[0], 0);
                    }
                    else
                    {
                        LOG_D("ibrt_core:start ibrt failed, mobile info is NULL");
                    }
                }
                break;
            default:
                break;
        }
    }
}

int app_ibrt_pack_a2dp_command_accept_event(void* p_remote, uint8_t transaction, uint8_t signal_id)
{
    bt_bdaddr_t *remote = (bt_bdaddr_t *)p_remote;

    if (!bts_ibrt_conn_a2dp_profile_is_exchanged(remote) || !bts_tws_channel_is_connected())
    {
        goto return_label;
    }

    if (bts_bt_sink_conn_get_ibrt_role(remote) == BT_IBRT_MASTER || bes_bt_tws_ibrt_master_wait_new_master_ready(remote))
    {
        ibrt_a2dp_stream_packet_t *packet = NULL;

        packet = app_ibrt_find_free_a2dp_stream_packet(remote);

        packet->cmd.transaction = transaction;
        packet->cmd.signal_id = signal_id;
        packet->is_inuse = true;
        packet->remote = *remote;
        packet->timestamp = hal_sys_timer_get();
        packet->sequence_n = app_ibrt_new_a2dp_stream_packet_seqn();
    }

return_label:

    return false;
}

void bts_ibrt_conn_tws_switch_callback(ibrt_mobile_info_t *mobile_info, uint8_t new_role)
{
    bt_ibrt_role_t host_ibrt_role = app_hci_interpreter_controller_role(new_role);

    mobile_info->current_role = host_ibrt_role;
    mobile_info->master_tws_switch_pending = false;
    mobile_info->is_waiting_for_hfp_status_from_master = false;

    if (host_ibrt_role == BT_IBRT_SLAVE)
    {
        mobile_info->ibrt_conhandle = mobile_info->mobile_conhandle;
        mobile_info->ibrt_constate = mobile_info->mobile_constate;
        mobile_info->mobile_conhandle = BT_INVALID_CONN_HANDLE;
        mobile_info->mobile_constate = BTIF_APP_INVALID_ID;
        btif_ibrt_master_become_slave(&mobile_info->mobile_addr);
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_TXRX_CREDIT, (uint8_t *)&mobile_info->mobile_addr, sizeof(bt_bdaddr_t));
#ifdef IOS_IAP2_BLUETOOTH
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_IAP2_INFO, (uint8_t *)&mobile_info->mobile_addr, sizeof(bt_bdaddr_t));
#endif
    }
    else if (host_ibrt_role == BT_IBRT_MASTER)
    {
        mobile_info->mobile_conhandle = mobile_info->ibrt_conhandle;
        mobile_info->mobile_constate = mobile_info->ibrt_constate;
        mobile_info->ibrt_conhandle = BT_INVALID_CONN_HANDLE;
        mobile_info->ibrt_constate = BTIF_APP_INVALID_ID;
        btif_ibrt_slave_become_master(&mobile_info->mobile_addr);
        btif_ibrt_stack_clean_slave_status(&mobile_info->mobile_addr);
        app_tws_ibrt_restart_ibrt_master_sniff_timer(mobile_info->mobile_conhandle);
        app_ibrt_new_master_is_ready(&mobile_info->mobile_addr);
    }

    if (app_tws_ibrt_audio_analysis_status_get() > AUDIO_ANALYSIS_STATUS_STOP)
    {
        app_tws_ibrt_audio_sync_restart();
        btservice_to_audio_a2dp_sync_tune_cancel();
        btservice_to_audio_a2dp_reset_data();
        app_tws_ibrt_audio_analysis_resume();
    }

    app_ibrt_conn_send_mobile_msg(&mobile_info->mobile_addr, EVT_ROLE_SWITCH_COMPLTED, 0, 0);
}

void bts_ibrt_conn_ibrt_state_changed(const bt_bdaddr_t *addr,
    ibrt_conn_ibrt_state state,bt_ibrt_role_t role,uint8_t reason_code)
{
    ibrt_connection_state_event ibrt_state_event;

    ibrt_state_event.header.type = IBRT_CONN_EVENT_IBRT_CONNECTION_STATE;
    memcpy((uint8_t*)&ibrt_state_event.addr,addr,sizeof(bt_bdaddr_t));
    ibrt_state_event.state.ibrt_state = state;
    ibrt_state_event.device_id = bt_adapter_get_device_id_byaddr(&ibrt_state_event.addr);
    ibrt_state_event.current_role = bts_bt_sink_conn_get_ibrt_role(&ibrt_state_event.addr);

    if(state == IBRT_CONN_IBRT_DISCONNECTED)
    {
        ibrt_state_event.state.ibrt_reason_code = reason_code;
        if (btservice_cfg.ux_use_safe_disconnect)
        {
            app_custom_ui_safe_disconnect_process(ibrt_state_event.device_id);
        }
    }
    else if ((state == IBRT_CONN_IBRT_CONNECTED) && btservice_cfg.ux_tws_rs_by_btc_support)
    {
        bts_ibrt_conn_btc_role_switch(addr);
    }

    LOG_I("(d%x) notify ibrt state changed %d role %x reason %x", ibrt_state_event.device_id, state, role, reason_code);
    bts_ibrt_conn_event_notify((ibrt_conn_evt_header *)&ibrt_state_event);
}

void bts_ibrt_conn_report_enhanced_rs_evt(bool allowed, bt_ibrt_role_t role)
{
    if (btservice_cfg.ux_tws_rs_without_mobile == false)
    {
        return;
    }
    ibrt_conn_tw_role_change_state_event twsRoleChangeEvt;
    twsRoleChangeEvt.header.type = IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE;
    memset((uint8_t*)&twsRoleChangeEvt.addr, 0x00, sizeof(bt_bdaddr_t));

    if (allowed) {
        twsRoleChangeEvt.role_state = IBRT_CONN_ROLE_SWAP_COMPLETE;
        twsRoleChangeEvt.role = role;
        twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_SUCCESS;
    }
    else {
        twsRoleChangeEvt.role_state = IBRT_CONN_ROLE_SWAP_DISALLOW;
        twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_ERROR_OP_NOT_ALLOWED;
    }
    bts_ibrt_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
}
