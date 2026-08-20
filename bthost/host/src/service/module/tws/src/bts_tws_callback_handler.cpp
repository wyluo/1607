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
#include "bluetooth_ble_api.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_callback_handler.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "bts_tws_conn_sm.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "l2cap_api.h"
#include "bts_tws_channel.h"
#include "bthost_logger.h"
#include "bt_drv_interface.h"
#include "bts_tws_role_switch_ble.h"
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "bts_ibrt_conn.h"
#include "bts_ibrt_tws_switch.h"
#endif

#if (BLE_AUDIO_ENABLED)
#include "ble_audio_core_api.h"
#endif

#include "besux_cfg.h"

struct besaud_extra_t {
    bt_bdaddr_t remote;
    uint32 l2cap_handle;
};

static struct besaud_extra_t g_besaud_extra_channel;

extern void app_ibrt_ext_cmd_tx_done(uint16_t cmdcode);
extern void app_ibrt_receive_ext_cmd(void* data, uint32_t length);
void app_ibrt_data_received(uint8_t* data, uint16_t len);

void tws_besaud_init(void)
{
    bts_tws_channel_init();
    bts_tws_channel_data_received_register(app_ibrt_data_received);
}

void tws_besaud_extra_channel_send_data(const void* data, uint32_t len, void* context)
{
    struct besaud_extra_t *extra_channel = &g_besaud_extra_channel;

    if (!extra_channel->l2cap_handle)
    {
        return;
    }

    btif_besaud_extra_channel_send_data(extra_channel->l2cap_handle, (uint8_t *)data, (uint16_t)len, context);
}

static int besaud_extra_l2cap_callback(uintptr_t connhdl, bt_l2cap_event_t event, bt_l2cap_callback_param_t param)
{
    struct besaud_extra_t *extra_channel = NULL;
    bt_l2cap_param_t *l2cap = (bt_l2cap_param_t *)param.param_ptr;
    struct pp_buff *ppb = NULL;

    extra_channel = &g_besaud_extra_channel;

    switch (event)
    {
    case BT_L2CAP_EVENT_OPENED:
        LOG_I("%s L2CAP_CHANNEL_OPENED handle %04x", __func__, l2cap->l2cap_handle);
        extra_channel->remote = l2cap->peer_addr;
        extra_channel->l2cap_handle = l2cap->l2cap_handle;
        break;
    case BT_L2CAP_EVENT_CLOSED:
        extra_channel->l2cap_handle = 0;
        break;
    case BT_L2CAP_EVENT_TX_DONE:
        app_ibrt_ext_cmd_tx_done((uint16_t)(uintptr_t)l2cap->tx_priv_rx_ppb);
        break;
    case BT_L2CAP_EVENT_RX_DATA:
        ppb = (struct pp_buff *)l2cap->tx_priv_rx_ppb;
        app_ibrt_receive_ext_cmd(ppb_get_data(ppb), ppb->len);
        break;
    default:
        break;
    }

    return 0;
}

static void app_ibrt_conn_ble_switch_open(bool open)
{
#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
    if (open)
    {
        bt_svc_tws_ble_switch_start_t ble_switch_param;
        ble_switch_param.tws_conhdl_get_cb = bts_tws_conn_get_tws_acl_handle;
        ble_switch_param.tws_role_get_cb   = bts_tws_conn_get_ui_role;
        ble_switch_param.ble_switch_done_cb = app_ibrt_conn_ble_switch_done_cb;
        bt_svc_tws_ble_switch_open(&ble_switch_param);
    }
    else
    {
        bt_svc_tws_ble_switch_close();
    }
#endif
}

/*****************************************************************************
 Prototype    : bts_tws_conn_global_handler
 Description  : raw_ui global handler
 Input        : ibrt_link_type_e link_type
                uint8_t link_event
                bt_status_t status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/29
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_tws_conn_global_handler(btif_remote_device_t *remote_dev,ibrt_link_type_e link_type, uint8_t evt_type, uint8_t status)
{
    bt_bdaddr_t *p_tws_addr = NULL;
    uint16_t hci_handle = 0xFFFF;
    char evt_type_str[30] = "unhandled evt";

    if(evt_type != BTIF_BTEVENT_ACL_DATA_ACTIVE)
    {
        LOG_I("bts_tws_conn_global_handler link =0x%x,evt=0x%x error code 0x%x",link_type,evt_type, status);
    }

    switch (evt_type)
    {
        case BTIF_BTEVENT_NAME_RESULT:
            memcpy(evt_type_str, "NAME_RESULT", sizeof("NAME_RESULT"));
            break;
        case BTIF_BTEVENT_LINK_CONNECT_CNF:// An outgoing ACL connection is up
            memcpy(evt_type_str, "LINK_CONNECT_CNF", sizeof("LINK_CONNECT_CNF"));
        //fall through

        case BTIF_BTEVENT_LINK_CONNECT_IND://An incoming ACL connection is up
            if (evt_type == BTIF_BTEVENT_LINK_CONNECT_IND)
            {
                memcpy(evt_type_str, "LINK_CONNECT_IND", sizeof("LINK_CONNECT_IND"));
            }

            if ((status == IBRT_UI_ACL_ALREADY_EXIST) || (status == IBRT_UI_HOST_ACCEPT_TIMEOUT))
            {
                /*
                    * IBRT_UI_ACL_ALREADY_EXIST should not callback to SM, because real no error will come later
                    */
                return;
            }

            p_tws_addr = btif_me_get_remote_device_bdaddr(remote_dev);

            if (bts_core_is_freeman_mode() && (evt_type == BTIF_BTEVENT_LINK_CONNECT_IND) && bts_tws_conn_is_tws_link_connected())
            {
                LOG_I("ibrt_core:reject tws due to freeman mode");
                hci_handle = btif_me_get_acl_conn_handle(p_tws_addr);
                btif_hci_disconnect_connection_direct(hci_handle, BTIF_BEC_UNSUPPORTED_REMOTE);
                return;
            }

            if (IBRT_UI_NO_ERROR != status)
            {
                app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECT_FAILED,status);
            }
            else
            {
                const struct rssi_txpower_link_thd* tws_txpwr_thd_ptr = btdrv_get_tws_link_txpwr_thd_ptr();
                bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
                //connection complete callback will be handled when besaud connection complete
                app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECTED,IBRT_UI_NO_ERROR);
                hci_handle = btif_me_get_acl_conn_handle(p_tws_addr);
                if (btdrv_conhdl_to_linkid(hci_handle) != HCI_LINK_INDEX_INVALID)
                {
                    btif_me_bt_dbg_set_txpwr_link_thd(0,1,btdrv_conhdl_to_linkid(hci_handle),
                        tws_txpwr_thd_ptr->rssi_avg_nb_pkt, tws_txpwr_thd_ptr->rssi_high_thr,
                        tws_txpwr_thd_ptr->rssi_low_thr,tws_txpwr_thd_ptr->rssi_below_low_thr,
                        tws_txpwr_thd_ptr->rssi_interf_thr);
                }
                p_tws_ctrl->peer_tws_info.conn_hdl = hci_handle;
                app_ibrt_conn_ble_switch_open(true);
            }
            break;

        case BTIF_BTEVENT_LINK_DISCONNECT:
        {
            bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
            p_tws_ctrl->tws_conhandle = BT_INVALID_CONN_HANDLE;
            p_tws_ctrl->tws_mode = IBRT_ACTIVE_MODE;
            bts_tws_bandwidth_table_clean();
            btif_me_bt_dbg_set_txpwr_link_thd(0,0,0,0,0,0,0,0);
            memcpy(evt_type_str, "DISCONNECT_COMPLETE", sizeof("DISCONNECT_COMPLETE"));
            bts_tws_notify_btc_tws_link(0xff);
            bts_tws_reset_peer_tws_info();
            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_DISCONNECTED,status);
#ifdef BT_SVC_MODULE_IBRT_ENABLED
            bts_ibrt_conn_send_msg_to_links(EVT_IBRT_TWS_DISCONNECTED, status, 0);
#endif
            app_ibrt_reset_tws_trx_cmd_queue();
            bts_tws_channel_clear_sending();
            app_ibrt_conn_ble_switch_open(false);
        }
        break;

        case BTIF_BTEVENT_ENCRYPTION_CHANGE:
        {
            LOG_D("ibrt_core:encryption link = %d",link_type);

            bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
            bts_tws_notify_btc_tws_link(p_tws_ctrl->tws_conhandle - 0x80);

            memcpy(evt_type_str, "ENCRYPTION_CHANGE", sizeof("ENCRYPTION_CHANGE"));
            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_ENCRYPT, IBRT_UI_NO_ERROR);
        }
        break;
        case BTIF_BTEVENT_MODE_CHANGE:
            break;

        case BTIF_BTEVENT_SIMPLE_PAIRING_COMPLETE:
        {
            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_SIMPLE_PAIRING_COMPLETED, IBRT_UI_NO_ERROR);
        }
        break;
        default:
            break;
    }

    if(link_type != NO_LINK_TYPE)
    {
        LOG_I("ibrt_core:link_type=TWS_LINK, evt_type=%s, evtcode=%d, status=0x%x", evt_type_str, evt_type, status);
    }
    else
    {
        LOG_I("ibrt_core:link_type=%d, evtcode=%d, status=0x%x",link_type,evt_type,status);
    }
}

/*****************************************************************************
 Prototype    : bts_tws_global_callback
 Description  : golbal handler callback for tws module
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
void bts_tws_global_callback(const btif_event_t *event)
{
    uint8_t evt_type   = btif_me_get_callback_event_type(event);
    uint8_t error_code = btif_me_get_callback_event_err_code(event);
    btif_remote_device_t *p_remote_dev = btif_me_get_callback_event_rem_dev(event);
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    bt_bdaddr_t *p_remote_bd_addr = NULL;
    uint8_t encty_mode;

    if(evt_type != BTIF_BTEVENT_ACL_DATA_ACTIVE)
    {
        LOG_I("%s evt=0x%x error code 0x%x",__func__,evt_type, error_code);
    }
    switch (evt_type)
    {
        case BTIF_BTEVENT_COMMAND_STATUS_EVENT:
        {
            ibrt_cmd_status_t p_cmd_status;
            p_cmd_status.bdaddr = *btif_me_get_callback_event_address(event);
            p_cmd_status.status = btif_me_get_callback_event_err_code(event);
            bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};

            if (p_cmd_status.status == IBRT_UI_NO_ERROR)
            {
                return;
            }
            else if (btif_me_get_cmd_status_pkt(event, (void *)&p_cmd_status))
            {
                LOG_I("ibrt_core:cmd status,opcode=%04x,error=%02x",p_cmd_status.cmd_opcode,p_cmd_status.status);
                if (memcmp(&p_cmd_status.bdaddr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
                {
                    return;
                }

                switch (p_cmd_status.cmd_opcode)
                {
                    case IBRT_HCI_CREATE_CON_CMD_OPCODE:
                        //tws link
                        if (memcmp(&p_cmd_status.bdaddr, &p_tws_ctrl->peer_addr, sizeof(bt_bdaddr_t)) == 0)
                        {
                            if (IBRT_UI_ACL_ALREADY_EXIST == (ibrt_conn_error_e)p_cmd_status.status)
                            {
                                // Notify SM unconditionally; SM starts a 200ms window to wait for
                                // Connection Complete (04 03 0b). If it arrives -> connected; if not -> failed.
                                app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECTED,IBRT_UI_ACL_ALREADY_EXIST);
                            }
                            else
                            {
                                app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECT_FAILED,IBRT_UI_EVT_STATUS_ERROR);
                            }
                        }
                        break;

                    case IBRT_HCI_DSIC_CON_CMD_OPCODE:
                        //tws link
                        if (memcmp(&p_cmd_status.bdaddr, &p_tws_ctrl->peer_addr, sizeof(bt_bdaddr_t)) == 0)
                        {
                            //Unknown Connection Identifier,controller has disconnected link
                            if (2 == p_cmd_status.status)
                            {
                                LOG_I("ibrt_core:twd disconnect fail");
                                app_tws_ibrt_tws_sm_send_msg(EVT_TWS_DISCONNECTED,IBRT_UI_NO_ERROR);
                            }
                        }
                        break;

                    default:
                        break;
                }
            }
            else
            {
                LOG_I("erro please check");
            }
            break;
        }
        case BTIF_BTEVENT_COMMAND_CMP_EVENT:
        {
            ibrt_cmd_comp_t cmd_evt;
            bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};
            if (btif_me_get_cmd_complete_pkt(event, (void *)&cmd_evt))
            {
                switch (cmd_evt.opcode)
                {
                    case IBRT_HCI_CREATE_CON_CANCEL_CMD_OPCODE:
                    {
                        ibrt_create_conn_cancel_complete_t *sub_cmd_param = (ibrt_create_conn_cancel_complete_t *)(cmd_evt.param);
                        if (memcmp(&sub_cmd_param->bdaddr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
                        {
                            return;
                        }
                        if (memcmp(&sub_cmd_param->bdaddr, &p_tws_ctrl->peer_addr, sizeof(bt_bdaddr_t)) == 0)
                        {
                            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECTING_CANCELED,(ibrt_conn_error_e)sub_cmd_param->status);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
            break;
        }
        case BTIF_BTEVENT_LINK_CONNECT_REQ://connection request callback
            app_tws_ibrt_start_boost_freq();
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

            if (link_type == TWS_LINK)
            {
                if (bts_tws_conn_is_tws_link_connected())
                {
                    LOG_D("ibrt_core:reject tws link due to already connected");
                    btif_me_reject_incoming_link(p_remote_bd_addr, BTIF_BEC_LIMITED_RESOURCE);
                }
                else if (bts_core_is_freeman_mode())
                {
                    LOG_I("ibrt_core:reject tws in freeman mode");
                    btif_me_reject_incoming_link(p_remote_bd_addr, BTIF_BEC_PERSONAL_DEVICE);
                }
                else
                {
                    LOG_I("ibrt_core:accept incoming tws link");
                    btif_me_accept_incoming_link(p_remote_bd_addr, BTIF_BCR_SLAVE);
                }
            }
            break;

        case BTIF_BTEVENT_LINK_CONNECT_CNF:// An outgoing ACL connection is up
        case BTIF_BTEVENT_LINK_CONNECT_IND://An incoming ACL connection is up
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

            if (BTIF_BEC_NO_ERROR == error_code)
            {
                if (TWS_LINK == link_type)
                {
                    btif_me_set_conn_tws_link(btif_me_get_acl_conn_handle(p_remote_bd_addr), true);

                    p_tws_ctrl->tws_conhandle = btif_me_get_acl_conn_handle(p_remote_bd_addr);

                    //set lsto
                    btif_me_write_link_superv_timeout(p_tws_ctrl->tws_conhandle,
                                            p_ibrt_ctrl->config.tws_connection_timeout);

                    LOG_I("ibrt_core:tws link connected,handle=%x",p_tws_ctrl->tws_conhandle);
                }
            }
            break;

        case BTIF_BTEVENT_ROLE_DISCOVERED:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            if (TWS_LINK == link_type)
            {
                if (bts_tws_conn_get_tws_acl_bt_role() == BTIF_BCR_MASTER)
                {
                    btif_me_auth_req(p_tws_ctrl->tws_conhandle);
                    LOG_D("ibrt_core:tws link connected,start encryotion");
                }
            }
            break;

        case BTIF_BTEVENT_LINK_DISCONNECT:
            /*
            * ATTENTION:
            * this event handler has been moved to app_tws_ibrt_disconnect_callback
            */
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            /* reason code 0xFF for link loss */
            break;

        case BTIF_BTEVENT_MODE_CHANGE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            break;

        case BTIF_BTEVENT_ROLE_CHANGE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            break;

        case BTIF_BTEVENT_AUTHENTICATED:
        case BTIF_BTEVENT_SIMPLE_PAIRING_COMPLETE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            break;

        case BTIF_BTEVENT_ENCRYPTION_CHANGE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

            encty_mode = btif_me_get_callback_event_encrypt_mode(event);
            if (encty_mode != IBRT_ENCRYPT_ENABLE)
            {
                LOG_D("ibrt_core:encryption closed or refresh");
                return;
            }

            else if((TWS_LINK == link_type)&&
                     (encty_mode == IBRT_ENCRYPT_ENABLE))
            {
                bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_DEFAULT, true);
            }
            break;
        case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
            error_code = btif_me_get_callback_event_a_mode(event);
            break;
        case BTIF_BTEVENT_NAME_RESULT:
            break;
        default:
            break;
    }

    switch (evt_type)
    {
        case BTIF_BTEVENT_ACL_DATA_ACTIVE:
        case BTIF_BTEVENT_ACL_DATA_NOT_ACTIVE:
            //filter some event
            break;
        default:
            if (link_type == TWS_LINK)
            {
                bts_tws_conn_global_handler(p_remote_dev,link_type, evt_type, error_code);
            }
            break;
    }
}

/*****************************************************************************
 Prototype    : bts_tws_besaud_callback
 Description  : ibrt besaud callback
 Input        : event
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void bts_tws_besaud_callback(uint16_t event)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (event == BTS_TWS_CHANNEL_EVENT_CONNECTED)
    {
        if (bts_tws_conn_is_tws_link_connected() == false)
        {
            LOG_D("ibrt_core:besaud_callback dump local_addr");
            DUMP8_D(p_tws_ctrl->local_addr.address, BD_ADDR_LEN);
            LOG_D("ibrt_core:besaud_callback dump peer_addr");
            DUMP8_D(p_tws_ctrl->peer_addr.address, BD_ADDR_LEN);
            LOG_D("ibrt_core:besaud_callback dump mobile_addr");
        }

        app_ibrt_clear_cmd_mailbox();
        btif_link_policy_t policy = BTIF_BLP_SNIFF_MODE;
        if(bes_bt_get_active_cons()>1)
        {
            policy = BTIF_BLP_DISABLE_ALL;
        }
        if(bts_tws_conn_get_tws_acl_bt_role() == BTIF_BCR_MASTER)
        {
            app_tws_ibrt_write_link_policy(&p_tws_ctrl->peer_addr, policy);
        }

        //tws link callback when besaud connection complete
        bes_bt_l2cap_create_besaud_extra_channel(&app_bt_manager.tws_conn.remote, besaud_extra_l2cap_callback);
        app_tws_ibrt_sync_sco_codec_info_when_needed();
        app_tws_ibrt_tws_sm_send_msg(EVT_BESAUD_CONNECTED,IBRT_UI_NO_ERROR);
        LOG_I("ibrt_core:besaud_connected nv_role:%d",p_tws_ctrl->nv_role);
#ifdef __IAG_BLE_INCLUDE__
        bes_ble_tws_state_changed(true);
#endif
    }
    else if (event == BTS_TWS_CHANNEL_EVENT_DISCONNECTED)
    {
        app_ibrt_clear_cmd_mailbox();
        app_ibrt_sync_a2dp_status_set(NULL,false);
        app_tws_ibrt_tws_sm_send_msg(EVT_BESAUD_DISCONNECTED, BTIF_BEC_NO_ERROR);
#ifdef __IAG_BLE_INCLUDE__
        bes_ble_tws_state_changed(true);
#endif
    }
}

/* wait to finish */
void bts_ibrt_conn_cmd_send_fail_error_handler(uint16_t cmd_code,uint8_t *p_buff)
{
    LOG_I("ibrt_core:send command fail cmd_code:0x%x!",cmd_code);
    const app_ibrt_cmd_ui_handler_cb *cb = app_ibrt_conn_get_cmd_handler_cbs();

    switch (cmd_code)
    {
        case APP_TWS_CMD_SEND_IBRT_MGR_INFO:
            if (cb != NULL)
                cb->send_mgr_info_fail_cb(p_buff);
            break;
        default:
            break;
    }
}

void bts_tws_conn_paring_state_changed(ibrt_conn_pairing_state state,uint8_t reason_code)
{
    ibrt_conn_tws_pairing_state_evt  POSSIBLY_UNUSED evt;

    evt.header.type   = IBRT_CONN_EVENT_TW_PAIRING_STATE;
    LOG_I("[Notify]TWS pairing state changed: %d",state);
    evt.pairing_state = state;
    evt.connection_state.bluetooth_reason_code = reason_code;

    bts_tws_conn_event_notify((ibrt_conn_evt_header *)&evt);
}

void bts_tws_conn_acl_state_changed(ibrt_conn_acl_state state,uint8_t reason_code)
{
    ibrt_conn_tws_conn_state_event  POSSIBLY_UNUSED evt;

    evt.header.type     = IBRT_CONN_EVENT_TW_CONNECTION_STATE;
    evt.state.acl_state  = state;

    if((state == IBRT_CONN_ACL_DISCONNECTED)
        || (state == IBRT_CONN_ACL_CONNECTING_CANCELED)
        || (state == IBRT_CONN_ACL_CONNECTING_FAILURE))
    {
        evt.state.bluetooth_reason_code = reason_code;
        if (bts_tws_conn_get_tws_disconnect_update_ui_master_cfg())
        {
            bts_tws_conn_set_ui_role(BT_IBRT_MASTER);
        }
        else
        {
            bts_tws_conn_set_ui_role(BT_IBRT_UNKNOWN);
        }

#ifdef __IAG_BLE_INCLUDE__
        bes_ble_tws_state_changed(false);
#endif
    }

#if BLE_AUDIO_ENABLED
    if (state == IBRT_CONN_ACL_PROFILES_CONNECTED)
    {
        bes_ble_aob_bis_tws_sync_state_req();
    }
#endif

    evt.current_role = bts_tws_conn_get_ui_role();

    if ((state == IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE) ||
        (state == IBRT_CONN_ACL_AUTH_COMPLETE)) {
        return ;
    }

    LOG_I("notify tws acl state changed =0x%x, reason code:%d role %d", state, reason_code, evt.current_role);
    bts_tws_conn_event_notify((ibrt_conn_evt_header *)&evt);
}

void bts_tws_conn_role_changed(const bt_bdaddr_t *addr,ibrt_conn_role_change_state state,bt_ibrt_role_t role)
{
    ibrt_conn_tw_role_change_state_event  POSSIBLY_UNUSED twsRoleChangeEvt;
    twsRoleChangeEvt.header.type     = IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE;
    twsRoleChangeEvt.role_state = state;

    LOG_I("notify role switch changed = %d,role = %d",state,role);
    //Address will be set to NULL if ibrt core disallow the role swap
    //memset the address to zero for the function app_ui_handle_role_change_evt can handle this case
    if (NULL != addr)
    {
        memcpy((uint8_t*)&twsRoleChangeEvt.addr,addr,sizeof(bt_bdaddr_t));
        DUMP8_I(addr->address, BT_ADDR_OUTPUT_PRINT_NUM);
    }
    else
    {
        memset((uint8_t*)&twsRoleChangeEvt.addr, 0x00,sizeof(bt_bdaddr_t));
    }

    switch(state)
    {
        case IBRT_CONN_ROLE_SWAP_INITIATED:
            twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_SUCCESS;
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
            break;
        case IBRT_CONN_ROLE_SWAP_COMPLETE:
            {
            twsRoleChangeEvt.role = role;
            twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_SUCCESS;
            if (btservice_cfg.ux_codec_error_handling)
            {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
                uint8_t device_id = bt_adapter_get_device_id_byaddr(&twsRoleChangeEvt.addr);
                app_ibrt_conn_switch_to_ibrt_slave_process(device_id);
#endif
            }
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
            }
            break;
        case IBRT_CONN_ROLE_CHANGE_COMPLETE: //update role
            twsRoleChangeEvt.role = role;
            twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_SUCCESS;
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
            break;
        case IBRT_CONN_ROLE_SWAP_DISALLOW:
            twsRoleChangeEvt.role = role;
            twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_ERROR_OP_NOT_ALLOWED;
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
        break;
        case IBRT_CONN_ROLE_SWAP_FAILED:
            twsRoleChangeEvt.role = role;
            twsRoleChangeEvt.role_change_status = IBRT_CONN_STATUS_ERROR_ROLE_SWITCH_FAILED;
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
        break;
        case IBRT_CONN_ROLE_SWAP_LE_DONE:
            bts_tws_conn_event_notify((ibrt_conn_evt_header *)&twsRoleChangeEvt);
        break;
        default:
            break;
    }
}
