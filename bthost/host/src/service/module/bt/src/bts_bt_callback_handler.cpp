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
#include "app_bt_stream.h"
#include "audio_policy.h"
#include "besux_cfg.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "bts_bt_conn.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_bt_if.h"
#include "bthost_logger.h"
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "bts_ibrt_tws_switch.h"
#include "bts_ibrt_conn.h"
#include "bts_ibrt_callback_handler.h"
#include "bts_ibrt_link_cmd_handler.h"
#endif

#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_conn_sm.h"
#include "app_tws_ibrt_cmd_handler.h"
#endif

void bts_bt_conn_a2dp_callback(uint8_t device_id, void *param1,void *param2,void* param3);
void bts_bt_conn_hfp_callback(uint8_t device_id, void *param1,void *param2,void* param3);
void bts_bt_conn_avrcp_callback(uint8_t device_id, void *param1,void *param2,void* param3);
void bts_bt_conn_sco_state_changed(const bt_bdaddr_t *addr,ibrt_conn_sco_state state,uint8_t reason_code);
void bts_bt_conn_access_mode_changed(btif_accessible_mode_t access_mode);

POSSIBLY_UNUSED static spp_is_connected_t custom_spp_judge = NULL;
/*get remote device name callback*/
static void (*g_report_remote_name_cb)(const bt_bdaddr_t *current_addr, const uint8_t *devName) = NULL;

void (*report_to_ui_connect_result)(const bt_bdaddr_t *remote, uint8_t error_code) = NULL;

void bts_bt_sink_register_connection_complate_callback(void (*cb)(const bt_bdaddr_t *remote, uint8_t error_code))
{
    report_to_ui_connect_result = cb;
}

void bts_bt_sink_register_remote_name_callback(void (*cb)(const bt_bdaddr_t *current_addr, const uint8_t *devName))
{
    g_report_remote_name_cb = cb;
}

const char * const g_log_link_type_str[] =
{
    "NO_LINK_TYPE",
    "SNOOP_LINK",
    "MOBILE_LINK",
    "TWS_LINK",
};

/*****************************************************************************
 Prototype    : bts_bt_sink_conn_global_handler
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
void bts_bt_sink_conn_global_handler(btif_remote_device_t *remote_dev,ibrt_link_type_e link_type, uint8_t evt_type, uint8_t status)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    bt_bdaddr_t *p_mobile_addr = NULL;
    ibrt_mobile_info_t* p_mobile_info = NULL;
    char evt_type_str[30] = "unhandled evt";

    if(evt_type != BTIF_BTEVENT_ACL_DATA_ACTIVE)
    {
        LOG_I("ibrt_conn_global_handler link =0x%x,evt=0x%x error code 0x%x",link_type,evt_type, status);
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
            if (MOBILE_LINK == link_type)
            {
                p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
                if (BTIF_BEC_NO_ERROR == status)
                {
                    LOG_I("twsif_mobile_connected");
                    if(p_ibrt_ctrl->custom_config.lowlayer_monitor_enable)
                    {
                        btif_me_set_link_lowlayer_monitor(remote_dev,
                            FLAG_START_DATA, p_ibrt_ctrl->custom_config.llmonitor_report_format, \
                            p_ibrt_ctrl->custom_config.llmonitor_report_count, \
                            0);
                    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
                    if (BT_IBRT_MASTER == bts_bt_sink_conn_get_ibrt_role(NULL))
                    {
                        // inform peer to update the common info
                        bts_tws_if_prepare_user_sync_tws_info();
                        bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_GFPS_INFO);
                        bts_tws_if_flush_user_sync_tws_info();
                    }
#endif
                    if (btservice_cfg.ux_ai_voice_support || btservice_cfg.ux_bisto_support)
                    {
                        btservice_ai_if_mobile_connect_handle((void *)p_mobile_addr->address);
                    }
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_RAW_CONNECTED, status, 0);
                }
                else if (IBRT_UI_ACL_ALREADY_EXIST == status)
                {
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_CONNECT_FAILED,IBRT_UI_ACL_ALREADY_EXIST, 0);
                }
                else
                {
                    /* also send failed reason code to upper layer */
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_CONNECT_FAILED, status, 0);
                }
            }
            break;

        case BTIF_BTEVENT_LINK_DISCONNECT:
        {
            p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
            if (MOBILE_LINK == link_type)
            {
                LOG_D("twsif_mobile_disconnected");
                btservice_gsound_on_bt_link_disconnected(p_mobile_addr->address);
            }

            memcpy(evt_type_str, "DISCONNECT_COMPLETE", sizeof("DISCONNECT_COMPLETE"));
            if (MOBILE_LINK == link_type)
            {
#ifdef ENHANCED_TWS_UI_ENABLED
                app_ibrt_conn_send_mobile_msg(p_mobile_addr, EVT_MOBILE_DISCONNECTED, status, 0);
                app_ibrt_conn_send_ibrt_msg(p_mobile_addr, EVT_IBRT_MOBILE_DISCONNECTED, status, 0);
#else
                app_ibrt_conn_send_ibrt_msg(p_mobile_addr, EVT_IBRT_MOBILE_DISCONNECTED, status, 0);
                app_ibrt_conn_send_mobile_msg(p_mobile_addr, EVT_MOBILE_DISCONNECTED, status, 0);
#endif
            }
        }
        break;

        case BTIF_BTEVENT_ROLE_CHANGE:
        {
            memcpy(evt_type_str, "ROLE_CHANGE", sizeof("ROLE_CHANGE"));

            if (MOBILE_LINK == link_type)
            {
                app_ibrt_conn_send_ibrt_msg(\
                    btif_me_get_remote_device_bdaddr(remote_dev),EVT_MOBILE_MSS_COMPLETEED,(ibrt_conn_error_e)status, 0);
            }
        }
        break;

        case BTIF_BTEVENT_AUTHENTICATED:
            if ((MOBILE_LINK == link_type)
                && ((status == BTIF_BEC_AUTHENTICATE_FAILURE) || (status == BTIF_BEC_MISSING_KEY)))
            {
                p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
                app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_ACL_AUTH_COMPLETE,status, 0);
            }
            break;

        case BTIF_BTEVENT_ENCRYPTION_CHANGE:
        {
            LOG_D("ibrt_core:encryption link = %d",link_type);
            memcpy(evt_type_str, "ENCRYPTION_CHANGE", sizeof("ENCRYPTION_CHANGE"));
            if (MOBILE_LINK == link_type)
            {
                p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
                p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
                app_bt_ibrt_reconnect_mobile_profile_flag_clear(p_mobile_addr);
                if (BTIF_BEC_NO_ERROR == status)
                {
                    LOG_D("ibrt_core:encryption done");
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_CONNECTED, 0, 0);
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr,EVT_MOBILE_ACL_AUTH_COMPLETE,BTIF_BEC_NO_ERROR, 0);
                    LOG_D("ibrt_core: is phone connect = %d",app_tws_ibrt_get_phone_connect_happened(p_mobile_info));
                    if (!app_tws_ibrt_get_phone_connect_happened(p_mobile_info)) //connection request from mobile
                    {
                        app_bt_ibrt_reconnect_mobile_profile(p_mobile_addr);
                    }
                    if (remote_dev)
                    {
                        btif_sniff_timer_t timer_mgr = {0,};
                        timer_mgr.updata_sniff_timer = true;
                        uint8_t  device_id = btif_me_get_device_id_from_rdev(remote_dev);
                        btif_sniff_info_t sniffInfo;
                        sniffInfo.maxInterval = BTIF_CMGR_SNIFF_MAX_INTERVAL - 10*device_id;
                        sniffInfo.minInterval = BTIF_CMGR_SNIFF_MIN_INTERVAL - 10*device_id;
                        sniffInfo.attempt = BTIF_CMGR_SNIFF_ATTEMPT;
                        sniffInfo.timeout = BTIF_CMGR_MOBILE_SNIFF_TIMEOUT;
                        timer_mgr.timeout = BTIF_CMGR_MOBILE_SNIFF_TIMER;
                        uint16_t conn_handle = btif_me_get_acl_conn_handle(p_mobile_addr);
                        btif_cmgr_set_sniff_info_by_handle(conn_handle, &sniffInfo);
                        btif_cmgr_handler_t * cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                        if (cmgrHandler != NULL && MOBILE_LINK == link_type)
                        {
                            btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                        }
                    }
                    else
                    {
                        LOG_I("ibrt_sniff_mgr:p_remote_info is NULL, error at line=%d!", __LINE__);
                    }
                }
                else
                {
                    app_ibrt_conn_send_mobile_msg(p_mobile_addr, EVT_MOBILE_CONNECTED,IBRT_UI_CONNECT_FAILED, 0);
                }
                if (p_mobile_info && p_mobile_info->mobile_encryp_done)
                {
                    app_tws_ibrt_clear_phone_connect_happened(p_mobile_info);
                }
            }
        }
        break;
        case BTIF_BTEVENT_MODE_CHANGE:
        {
            memcpy(evt_type_str, "MODE_CHANGE", sizeof("MODE_CHANGE"));
            p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
            if (MOBILE_LINK == link_type && p_mobile_info)
            {
                if ((BTIF_BEC_NO_ERROR == status) && (p_mobile_info->mobile_mode == IBRT_ACTIVE_MODE))
                {
                    app_ibrt_conn_send_ibrt_msg(p_mobile_addr,EVT_ENTER_ACTIVE_MODE_COMPLETED,IBRT_UI_NO_ERROR, 0);
                }
                else if (BTIF_BEC_NO_ERROR != status)
                {
                    app_ibrt_conn_send_ibrt_msg(p_mobile_addr,EVT_ENTER_ACTIVE_MODE_COMPLETED,IBRT_UI_STATUS_ERROR, 0);
                }
            }
        }
        break;

        case BTIF_BTEVENT_SCO_DISCONNECT:
        {
            p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
            bts_bt_conn_sco_state_changed(p_mobile_addr, IBRT_CONN_SCO_DISCONNECTED, status);
        }
        break;
        case BTIF_BTEVENT_SIMPLE_PAIRING_COMPLETE:
        {
            if (MOBILE_LINK == link_type)
            {
                p_mobile_addr = btif_me_get_remote_device_bdaddr(remote_dev);
                app_ibrt_conn_send_mobile_msg(p_mobile_addr, EVT_MOBILE_SIMPLE_PAIRING_COMPLETED, status, 0);
            }
        }
        break;
        case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
            bts_bt_conn_access_mode_changed(status);
        break;
        default:
            break;
    }

    if(link_type != NO_LINK_TYPE)
    {
        LOG_D("ibrt_core:link_type=%s, evt_type=%s, evtcode=%d, status=0x%x",g_log_link_type_str[link_type],evt_type_str, evt_type, status);
    }
    else
    {
        LOG_D("ibrt_core:link_type=%d, evtcode=%d, status=0x%x",link_type,evt_type,status);
    }
}

/*****************************************************************************
 Prototype    : bts_bt_sink_global_callback
 Description  : golbal handler callback for bt sink module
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
void bts_bt_sink_global_callback(const btif_event_t *event)
{
    uint8_t evt_type   = btif_me_get_callback_event_type(event);
    uint8_t error_code = btif_me_get_callback_event_err_code(event);
    btif_remote_device_t *p_remote_dev = btif_me_get_callback_event_rem_dev(event);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    uint8_t *bt_peer_addr = bts_tws_get_ctrl()->peer_addr.address;
#endif
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    uint16_t mobile_conhandle = BT_INVALID_CONN_HANDLE;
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
            ibrt_mobile_info_t *p_mobile_info = NULL;
            bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};

            if (p_cmd_status.status == IBRT_UI_NO_ERROR)
            {
                return;
            }
            else if (btif_me_get_cmd_status_pkt(event,(void *)&p_cmd_status))
            {
                LOG_I("ibrt_core:cmd status,opcode=%04x,error=%02x",p_cmd_status.cmd_opcode,p_cmd_status.status);

                if (memcmp(&p_cmd_status.bdaddr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
                {
                    return;
                }

                switch (p_cmd_status.cmd_opcode)
                {
                    case IBRT_HCI_CREATE_CON_CMD_OPCODE:
                        //not tws link
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                        if (memcmp(&p_cmd_status.bdaddr, bt_peer_addr, sizeof(bt_bdaddr_t)) != 0)
#endif
                        {
                            //mobile link
                            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&p_cmd_status.bdaddr);
                            if (p_mobile_info != NULL)
                            {
                                app_ibrt_conn_send_mobile_msg(&p_cmd_status.bdaddr,EVT_MOBILE_CONNECT_FAILED,IBRT_UI_EVT_STATUS_ERROR, 0);
                            }
                        }
                        break;

                    case IBRT_HCI_DSIC_CON_CMD_OPCODE:
                        //not tws link
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                        if (memcmp(&p_cmd_status.bdaddr, bt_peer_addr, sizeof(bt_bdaddr_t)) != 0)
#endif
                        {
                            //mobile link
                            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&p_cmd_status.bdaddr);
                            if (p_mobile_info != NULL)
                            {
                                if (p_cmd_status.status == IBRT_UI_CMD_DISALLOWED)
                                {
                                    /// Just waiting disconnect event
                                    LOG_D("ibrt_core:already recv peer disc request");
                                }
                                else
                                {
                                    app_ibrt_conn_send_mobile_msg(&p_cmd_status.bdaddr,EVT_MOBILE_CONNECT_FAILED,IBRT_UI_EVT_STATUS_ERROR, 0);
                                }
                            }
                        }
                        break;

                    case IBRT_HCI_EXIT_SNIFF_MODE_CMD_OPCODE:
                        //mobile link
                        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&p_cmd_status.bdaddr);
                        if (p_mobile_info != NULL)
                        {
                            if (IBRT_UI_CMD_DISALLOWED != p_cmd_status.status)
                            {
                                app_ibrt_conn_send_ibrt_msg(\
                                    &p_mobile_info->mobile_addr, EVT_ENTER_ACTIVE_MODE_COMPLETED,IBRT_UI_EVT_STATUS_ERROR, 0);
                            }
                        }
                        break;

                    case IBRT_HCI_SWITCH_ROLE_CMD_OPCODE:
                        //mobile link
                        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&p_cmd_status.bdaddr);
                        if (p_mobile_info != NULL)
                        {
                            app_ibrt_conn_send_ibrt_msg(\
                                    &p_mobile_info->mobile_addr, EVT_MOBILE_MSS_COMPLETEED,IBRT_UI_EVT_STATUS_ERROR, 0);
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
        }
            break;
        case BTIF_BTEVENT_COMMAND_CMP_EVENT:
        {
            ibrt_cmd_comp_t p_cmd_status;
            bt_bdaddr_t zero_bdaddr = {{0,0,0,0,0,0}};
            ibrt_mobile_info_t *p_mobile_info;
            if (btif_me_get_cmd_complete_pkt(event, (void *)&p_cmd_status))
            {
                switch (p_cmd_status.opcode)
                {
                    case IBRT_HCI_CREATE_CON_CANCEL_CMD_OPCODE:
                    {
                        ibrt_create_conn_cancel_complete_t *sub_cmd_param = (ibrt_create_conn_cancel_complete_t *)(p_cmd_status.param);
                        if (memcmp(&sub_cmd_param->bdaddr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
                        {
                            return;
                        }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                        if (memcmp(&sub_cmd_param->bdaddr, bt_peer_addr, sizeof(bt_bdaddr_t)) != 0)
#endif
                        {
                            //mobile link
                            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&sub_cmd_param->bdaddr);
                            if (p_mobile_info != NULL)
                            {
                                app_ibrt_conn_send_mobile_msg(&sub_cmd_param->bdaddr,EVT_MOBILE_CONNECTING_CANCELED,(ibrt_conn_error_e)sub_cmd_param->status, 0);
                            }
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }
            break;
        case BTIF_BTEVENT_SCO_DISCONNECT:
            break;
        case BTIF_BTEVENT_SCO_CONNECT_CNF:
        //fall through
        case BTIF_BTEVENT_SCO_CONNECT_IND:
            break;

        case BTIF_BTEVENT_LINK_CONNECT_REQ://connection request callback
            app_tws_ibrt_start_boost_freq();
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

            if (link_type == MOBILE_LINK)
            {
                uint8_t cod[3];
                btif_me_get_remote_device_cod(p_remote_dev, cod);
                bool rsp = app_ibrt_conn_super_handle_connect_request(p_remote_bd_addr, cod);
                if (!rsp) {
                    btif_me_accept_incoming_link(p_remote_bd_addr, BTIF_BCR_SLAVE);
                    LOG_I("ibrt_core:accept incoming link addr: %02x:%02x:*:*:*:%02x", p_remote_bd_addr->address[0],
                          p_remote_bd_addr->address[1], p_remote_bd_addr->address[5]);
                }
            }
            else
            {
                btif_me_accept_incoming_link(p_remote_bd_addr, BTIF_BCR_SLAVE);
                LOG_I("ibrt_core:accept incoming link addr: %02x:%02x:*:*:*:%02x", p_remote_bd_addr->address[0],
                        p_remote_bd_addr->address[1], p_remote_bd_addr->address[5]);
            }
            break;

        case BTIF_BTEVENT_LINK_CONNECT_CNF:// An outgoing ACL connection is up
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
            if (MOBILE_LINK == link_type)
            {
                //nv slave should reset bdaddr
                app_tws_ibrt_reset_bdaddr_to_nv_original();
            }
#endif
        //fall through

        case BTIF_BTEVENT_LINK_CONNECT_IND://An incoming ACL connection is up
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

            if (link_type == MOBILE_LINK && report_to_ui_connect_result != NULL) {
                report_to_ui_connect_result(p_remote_bd_addr, error_code);
            }

            if (BTIF_BEC_NO_ERROR == error_code)
            {
                if (MOBILE_LINK == link_type)
                {
                    //That event only generated in MASTER device for IBRT platform
                    bt_bdaddr_t *p_mobile_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
                    ibrt_mobile_info_t *p_mobile_info = NULL;

                    if((BTIF_BTEVENT_LINK_CONNECT_IND == evt_type)
                       && (bts_bt_conn_is_dev_connecting(p_mobile_addr) != IBRT_CONN_ACL_CONNECTING))
                    {
                        app_ibrt_conn_remote_dev_connect_request(p_mobile_addr, INCOMMING_CONNECTION_REQ, true, 0, 0);
                    }

                    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
                    /*
                     * app layer will allocate mobile info when receive incomming connection(ACL) request
                     * and start up outgoing connection(ACL). but stack is also need to create ACL connection
                     * before estanblish profile. therefore below condition is for handle this case.
                    */
                    if((BTIF_BTEVENT_LINK_CONNECT_CNF == evt_type) && (p_mobile_info == NULL))
                    {
                        app_ibrt_conn_remote_dev_connect_request(p_mobile_addr, OUTGOING_CONNECTION_REQ, false, 0, 0);
                        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_mobile_addr);
                    }
                    p_mobile_info->p_mobile_remote_dev = p_remote_dev;
                    p_mobile_info->mobile_encryp_done  = false;
                    p_mobile_info->mobile_conhandle = btif_me_get_acl_conn_handle(p_remote_bd_addr);
                    if (BTIF_BTEVENT_LINK_CONNECT_IND == evt_type)
                    {
                        app_tws_ibrt_set_phone_connect_happened(p_mobile_info);
                    }

                    btif_connection_role_t local_role = bes_bt_get_link_bt_role(p_mobile_addr);
                    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
                    if (BTIF_BTEVENT_LINK_CONNECT_CNF == evt_type) {
                        if (BTIF_BCR_SLAVE == local_role) {
                            // when connection complete, and no need do mss, set encryption on
                            LOG_D("ibrt_core:already as slave,start authentication");
                            btif_me_auth_req(p_mobile_info->mobile_conhandle);
                        } else if (bt_host_cfg->pts_test_dont_bt_role_switch) {
                            LOG_D("ibrt_core:PTS test as master, start authentication");
                            btif_me_auth_req(p_mobile_info->mobile_conhandle);
                        }
                    }

                    app_tws_ibrt_write_link_policy(p_mobile_addr,
                                                   BTIF_BLP_MASTER_SLAVE_SWITCH|BTIF_BLP_SNIFF_MODE);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                    if (bts_tws_conn_is_tws_link_connected())
                    {
                        app_tws_ibrt_write_link_policy((const bt_bdaddr_t*)bt_peer_addr, BTIF_BLP_DISABLE_ALL);
                    }
#endif
                    if ((p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE)
                        && (BTIF_BTEVENT_LINK_CONNECT_CNF == evt_type)
                        && (BTIF_BCR_SLAVE != local_role))
                    {
                        if (bt_host_cfg->pts_test_dont_bt_role_switch) {
                            LOG_D("ibrt_core:DONT mss with mobile due to PTS test");
                        } else {
                            //do mss with mobile
                            LOG_D("ibrt_core:do mss with mobile");
                            app_tws_ibrt_do_mss_with_mobile(p_mobile_addr);
                        }
                    }
                    LOG_D("ibrt_core:mobile link connected,handle=%x",p_mobile_info->mobile_conhandle);
                }

            }
            else if ((BTIF_BEC_LIMITED_RESOURCE == error_code) &&
                     (MOBILE_LINK == link_type) &&
                     (evt_type == BTIF_BTEVENT_LINK_CONNECT_IND))
            {
                LOG_D("ibrt_core:0x0D error callback to UI level");
            }
            break;

        case BTIF_BTEVENT_ROLE_DISCOVERED:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            break;

        case BTIF_BTEVENT_LINK_DISCONNECT:
            /*
            * ATTENTION:
            * this event handler has been moved to app_tws_ibrt_disconnect_callback
            */
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            /* reason code 0xFF for link loss */
            if (link_type == MOBILE_LINK && report_to_ui_connect_result != NULL) {
                report_to_ui_connect_result(p_remote_bd_addr, error_code);
            }
            if (MOBILE_LINK == link_type)
            {
                p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
                ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_bd_addr);
                uint16_t conn_handle = btif_me_get_acl_conn_handle(p_remote_bd_addr);
                if(p_mobile_info)
                {
                    app_tws_ibrt_clear_phone_connect_happened(p_mobile_info);
#ifdef BT_SVC_MODULE_IBRT_ENABLED
                    app_tws_ibrt_reset_tss_state(p_mobile_info);
                    if(app_tws_ibrt_get_mobile_num_connected() <= 1) /*For curr dev is in conn state, so 1*/
                    {
                        bts_tws_bandwidth_table_clean();
                    }
                    else
                    {
                        bts_tws_bandwidth_set_reconfig();
                    }
#endif
                }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                if (bts_tws_conn_is_tws_link_connected()
                    && (bes_bt_get_active_cons() == 1)
                    && (bts_tws_conn_get_tws_acl_bt_role() == BTIF_BCR_MASTER))
                {
                    app_tws_ibrt_write_link_policy((const bt_bdaddr_t*)bt_peer_addr, BTIF_BLP_SNIFF_MODE);
                }
#endif
                app_bt_ibrt_reconnect_mobile_profile_flag_clear(p_remote_bd_addr);
                if (error_code == BTIF_EVT_ERROR_SCO_UNKNOWN)
                {
                    LOG_I("ibrt_core:ibrt disconnect find not handle sco!!!");
                    btservice_hf_sync_conn_audio_disconnected(bt_drv_reg_op_get_ibrt_sco_hdl(conn_handle));
                }
            }
            break;

        case BTIF_BTEVENT_MODE_CHANGE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            break;

        case BTIF_BTEVENT_ROLE_CHANGE:
            p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
            link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);
            mobile_conhandle = btif_me_get_acl_conn_handle(p_remote_bd_addr);
            if (MOBILE_LINK == link_type)
            {
                ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_bd_addr);
                btif_connection_role_t local_role = bes_bt_get_link_bt_role(p_remote_bd_addr);
                if((BTIF_BCR_UNKNOWN != local_role)
                   && !p_mobile_info->mobile_encryp_done
                   && bts_bt_conn_is_dev_connecting(p_remote_bd_addr)
                   && !app_tws_ibrt_get_phone_connect_happened(p_mobile_info))
                {
                    static uint8_t role_retry_counter = 0;
                    if ((BTIF_BCR_SLAVE == local_role) ||
                        (role_retry_counter >= MSS_RETRY_COUNTER_MAX))
                    {
                        LOG_I("start auth=%d", role_retry_counter);

                        if (BTIF_BCR_MASTER == local_role)
                        {
                            LOG_I("mobile mss fail to slave!!!");
                        }

                        role_retry_counter = 0;
                        btif_me_auth_req(mobile_conhandle);
                    }
                    else if (role_retry_counter < MSS_RETRY_COUNTER_MAX)
                    {
                        bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
                        if (bt_host_cfg->pts_test_dont_bt_role_switch) {
                            LOG_D("ibrt_core:PTS test start authentication as master");
                            btif_me_auth_req(mobile_conhandle);
                        } else {
                            role_retry_counter++;
                            app_tws_ibrt_do_mss_with_mobile(p_remote_bd_addr);
                        }
                    }
                }
            }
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
            else if ((MOBILE_LINK == link_type)&&
                     (encty_mode == IBRT_ENCRYPT_ENABLE))
            {
                ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_bd_addr);
                if (NULL == p_mobile_info)
                {
                    LOG_D("Receive encryption change event on a non-registered mobile address!");
                    return;
                }
                p_mobile_info->mobile_encryp_done = true;
                bt_remver_t * rem_ver = (bt_remver_t *)btif_me_get_remote_device_version(p_remote_dev);
                LOG_I("ibrt_core:enc on compid %d",rem_ver->compid);
                //for Intel chip IOP issue. Qual comm 602 chip
                if((rem_ver->compid == 0x0002) || ((rem_ver->compid == 0x001d)&&(rem_ver->subvers == 0x025a)))
                {
                    btdrv_regop_force_preferred_rate_send(btif_me_get_acl_conn_handle(p_remote_bd_addr));
                }
            }
            break;
        case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
            error_code = btif_me_get_callback_event_a_mode(event);
            break;
        case BTIF_BTEVENT_NAME_RESULT:
        {
            if(g_report_remote_name_cb != NULL)
            {
                event_t *evt = (event_t *)event;
                g_report_remote_name_cb(&evt->bdAddr, evt->edata.name_rsp.name);
                LOG_I("%s remote device name is: %s",__func__,evt->edata.name_rsp.name);
            }
        }
            break;
        default:
            break;
    }

    app_tws_ibrt_sniff_manager_callback(event);

    switch (evt_type)
    {
        case BTIF_BTEVENT_ACL_DATA_ACTIVE:
        case BTIF_BTEVENT_ACL_DATA_NOT_ACTIVE:
            //filter some event
            break;
        default:
            if (link_type != TWS_LINK)
            {
                bts_bt_sink_conn_global_handler(p_remote_dev,link_type, evt_type, error_code);
            }
            break;
    }
}

void app_ibrt_conn_profile_state_change_ind(ibrt_mobile_info_t *p_mobile_info, uint64_t profile, uint8_t connected)
{
    if (connected == 0)
    {
        if ((p_mobile_info->tx_profile_update & profile) && (p_mobile_info->rx_profile_update & profile))
        {
            LOG_I("PROF: profile 0x%llx disc and already sync", profile);
        }
        else
        {
            LOG_I("PROF: profile 0x%llx disc and not sync", profile);
            p_mobile_info->tx_profile_update &= (~profile);
        }
    }
    else if (connected == 1 && (p_mobile_info->tx_profile_update & profile))
    {
        LOG_I("PROF: profile 0x%llx connect again", profile);
        if (profile == BTIF_APP_A2DP_PROFILE_ID)
        {
            if (bes_bt_a2dp_is_initiator(&p_mobile_info->mobile_addr))
            {
                p_mobile_info->tx_profile_update &= (~profile);
            }
            else
            {
                p_mobile_info->a2dp_profile_exchanged = true;
            }
        }
        else if (profile == BTIF_APP_AVRCP_PROFILE_ID)
        {
            if (bes_bt_avrcp_is_initiator(&p_mobile_info->mobile_addr))
            {
                p_mobile_info->tx_profile_update &= (~profile);
            }
            else
            {
                p_mobile_info->avrcp_profile_exchanged = true;
            }
        }
        else if (profile == BTIF_APP_HFP_PROFILE_ID)
        {
            if (bes_bt_hfp_is_initiator(&p_mobile_info->mobile_addr))
            {
                p_mobile_info->tx_profile_update &= (~profile);
            }
            else
            {
                p_mobile_info->hfp_profile_exchanged = true;
            }
        }
        else
        {
            p_mobile_info->tx_profile_update &= (~profile);
        }
    }
}

#ifdef BT_A2DP_SUPPORT
/*****************************************************************************
 Prototype    : app_tws_ibrt_a2dp_callback
 Description  : ibrt a2dp callback function
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_a2dp_callback(uint8_t device_id, void *param1,void *param2)
{
    btif_a2dp_callback_parms_t *info = (btif_a2dp_callback_parms_t *)param2;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *bd_addr = NULL;
    bt_ibrt_role_t role = BT_IBRT_UNKNOWN;
    char evt_type_str[30] = "A2DP";

    if (BTIF_A2DP_EVENT_STREAM_DATA_IND == info->event)
    {
        return;
    }

    bd_addr = btif_a2dp_stream_conn_remDev_bdAddr((a2dp_stream_t *)param1);
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(bd_addr);
    if(NULL == p_mobile_info)
    {
        LOG_D("ibrt_core:a2dp cb,mobile info is null");
        return;
    }

    if(info->event == BTIF_A2DP_EVENT_STREAM_CLOSED && app_bt_is_a2dp_connected(device_id) && p_mobile_info->a2dp_profile_exchanged)
    {
        LOG_I("ibrt_core:a2dp disconnected media channel only");
        return;
    }
    if(info->event == BTIF_A2DP_EVENT_STREAM_STARTED || info->event == BTIF_A2DP_EVENT_STREAM_SUSPENDED)
    {
        p_mobile_info->waiting_sync_mask &= ~BT_WAITING_SYNC_A2DP_STATE;
        LOG_I("d%x,ibrt_core:sync_mask:%x", device_id, p_mobile_info->waiting_sync_mask);
    }
    role = bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr);
    switch(info->event)
    {
        case BTIF_A2DP_EVENT_AVDTP_DISCONNECT:
            break;

        case BTIF_A2DP_EVENT_AVDTP_CONNECT:
            break;

        case BTIF_A2DP_EVENT_STREAM_OPEN:
        case BTIF_A2DP_EVENT_STREAM_OPEN_MOCK:
            DUMP8_D(bd_addr->address, BD_ADDR_LEN);
            RUNTIME_ASSERT(p_mobile_info, "%s mobile_info null,event=%d", __func__,info->event);
            bts_bt_sink_conn_set_a2dp_codec_v2(bd_addr, (a2dp_callback_parms_t*)param2);
            p_mobile_info->p_mobile_a2dp_profile = param1;

            if(BTIF_A2DP_EVENT_STREAM_OPEN_MOCK == info->event)
            {
                memcpy(evt_type_str, "A2DP MOCK", sizeof("A2DP MOCK"));
            }

            LOG_I("(d%x)ibrt_core:%s profile connected",device_id,evt_type_str);
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_A2DP_PROFILE_ID,1);
            if(role == BT_IBRT_MASTER)
            {
                if(p_mobile_info->mobile_constate & BTIF_APP_A2DP_PROFILE_ID)
                {
                    LOG_I("ibrt_core:master a2dp already connected!");
                    return;
                }
                p_mobile_info->mobile_constate |= BTIF_APP_A2DP_PROFILE_ID;
            }
            else if(role == BT_IBRT_SLAVE)
            {
                if(p_mobile_info->ibrt_constate & BTIF_APP_A2DP_PROFILE_ID)
                {
                    LOG_I("ibrt_core:slave a2dp already connected!");
                    return;
                }
                p_mobile_info->a2dp_profile_exchanged = true;
                p_mobile_info->ibrt_constate |= BTIF_APP_A2DP_PROFILE_ID;
            }
            else
            {
                p_mobile_info->mobile_constate |= BTIF_APP_A2DP_PROFILE_ID;
            }
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_A2DP_PROFILE_ID, false);
#endif
            if (app_ibrt_basic_profiles_established(p_mobile_info)) {
                app_ibrt_conn_send_mobile_msg(&p_mobile_info->mobile_addr, EVT_MOBILE_PROFILE_CHANGED, BTIF_BEC_NO_ERROR, 0);
            }
            break;

        case BTIF_A2DP_EVENT_STREAM_CLOSED:

            if(p_mobile_info != NULL) //maybe only a2dp profile disconnected
            {
                p_mobile_info->mobile_constate &= (~BTIF_APP_A2DP_PROFILE_ID);
                p_mobile_info->p_mobile_a2dp_profile = NULL;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
                app_ibrt_sync_a2dp_status_set(&p_mobile_info->mobile_addr,false);
                if (role == BT_IBRT_SLAVE)
                {
                    p_mobile_info->ibrt_constate &= (~BTIF_APP_A2DP_PROFILE_ID);
                }
                LOG_I("(d%x)ibrt_core:A2DP profile disconnected",device_id);
                p_mobile_info->a2dp_profile_exchanged = false;
                app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_A2DP_PROFILE_ID,0);
#endif
            }
            break;
        case BTIF_A2DP_EVENT_STREAM_IDLE:
        case BTIF_A2DP_EVENT_STREAM_SUSPENDED:
#ifdef BT_SVC_MODULE_TWS_ENABLED
            if(!app_tws_ibrt_if_any_a2dp_streaming())
            {
                bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_FAST_COMMUNICATION, false);
                bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, false);
            }
#endif
            break;
        case BTIF_A2DP_EVENT_STREAM_RECONFIG_IND:
            LOG_D("(d%x)ibrt_core:A2DP stream reconfig ind",device_id);
            bts_bt_sink_conn_set_a2dp_codec_v2(bd_addr, (a2dp_callback_parms_t*)param2);
            break;
        case BTIF_A2DP_EVENT_GET_CONFIG_IND:
        case BTIF_A2DP_EVENT_STREAM_RECONFIG_CNF:
            break;
        case BTIF_A2DP_EVENT_STREAM_STARTED:
            LOG_D("(d%x)ibrt_core:A2DP stream start",device_id);
            break;

        default:
            break;
    }
}
#endif

#ifdef BT_HFP_SUPPORT
/*****************************************************************************
 Prototype    : app_tws_ibrt_hfp_callback
 Description  : app tws ibrt hfp callback
 Input        : void *param1
                void *param2
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_hfp_callback(uint8_t device_id, void *param1,void *param2)
{
    btif_remote_device_t *p_remote_dev = btif_hf_cmgr_get_remote_device((btif_hf_channel_t*)param1);
    bt_bdaddr_t *remote_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
    struct hfp_context *hfp_ctx = (hfp_context *)param2;
    uint8_t hfp_event = hfp_ctx->event;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(remote_addr);

    /* The device receive ibrt disconnected msg firstly and then receive profile
     * disconnect msg if current role is slave. therefore retrun directly
     * here,after all,slave device is not necessary to send profile state changed
     * cb to application.
     */
    if(p_mobile_info == NULL)
    {
        LOG_D("ibrt_core:hfp cb mobile info null");
        return;
    }
    switch(hfp_event)
    {
        case BTIF_HF_EVENT_SERVICE_CONNECTED:
            RUNTIME_ASSERT(p_mobile_info, "%s p_mobile_info NULL", __func__);
            p_mobile_info->p_mobile_hfp_profile = (void *)param1;
            p_mobile_info->mobile_constate |= BTIF_APP_HFP_PROFILE_ID;
            p_mobile_info->p_mobile_hfp_profile = (void *)param1;
            if (bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr) == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate |= BTIF_APP_HFP_PROFILE_ID;
            }
            LOG_I("(d%x)ibrt_core:HFP profile connected",device_id);
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_HFP_PROFILE_ID,1);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_HFP_PROFILE_ID, false);
#endif
            if (app_ibrt_basic_profiles_established(p_mobile_info)) {
                app_ibrt_conn_send_mobile_msg(&p_mobile_info->mobile_addr, EVT_MOBILE_PROFILE_CHANGED, BTIF_BEC_NO_ERROR, 0);
            }
            break;

        case BTIF_HF_EVENT_AUDIO_CONNECTED:
            if(app_bt_is_hfp_disconnected(device_id))
            {
                p_mobile_info->ibrt_sco_activate = 1;
            }
            bts_bt_sink_conn_exit_sniff_for_all_mobile_device();
            break;
        case BTIF_HF_EVENT_AUDIO_DISCONNECTED:
                p_mobile_info->ibrt_sco_activate = 0;
            break;
        case BTIF_HF_EVENT_SPEAKER_VOLUME:
            p_mobile_info->waiting_sync_mask &= ~BT_WAITING_SYNC_HFP_VOLUME;
            LOG_I("d%x,ibrt_core:sync_mask:%x", device_id, p_mobile_info->waiting_sync_mask);
            LOG_D("(d%x)ibrt_core:HFP speaker volume",device_id);
            break;

        case BTIF_HF_EVENT_SERVICE_DISCONNECTED:
            if(p_mobile_info != NULL) //maybe only hfp profile disconnected
            {
                p_mobile_info->mobile_constate &= (~BTIF_APP_HFP_PROFILE_ID);
                p_mobile_info->p_mobile_hfp_profile = NULL;

                if (bts_bt_sink_conn_get_ibrt_role(&p_mobile_info->mobile_addr) == BT_IBRT_SLAVE)
                {
                    p_mobile_info->ibrt_constate &= (~BTIF_APP_HFP_PROFILE_ID);
                }
                LOG_I("(d%x)ibrt_core:HFP profile disconnected",device_id);
                app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_HFP_PROFILE_ID,0);
            }
            break;
        case BTIF_HF_EVENT_CALL_IND:
            if (BT_HFP_CALL_ACTIVE == hfp_ctx->call)
            {
                bts_bt_sink_conn_exit_sniff_for_all_mobile_device();
            }
        default:
            break;
    }
}
#endif

#ifdef BT_AVRCP_SUPPORT
/*****************************************************************************
 Prototype    : app_tws_ibrt_avrcp_callback
 Description  : app ibrt avrcp callback
 Input        : void *param1
                void *param2
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_avrcp_callback(uint8_t device_id, void *param1,void *param2)
{
    btif_avctp_event_t avrcp_event = btif_avrcp_get_callback_event((avrcp_callback_parms_t *)param2);
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *p_remote_addr = btif_avrcp_get_remote_device_addr((btif_avrcp_channel_t*)param1);

    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);
    if(p_mobile_info == NULL)
    {
        LOG_D("ibrt_core:avrcp cb mobile info is null");
        return;
    }
    LOG_I("ibrt_core:avrcp_callback event=%d,addr: %02x:%02x:*:*:*:%02x",
        avrcp_event, p_remote_addr->address[0], p_remote_addr->address[1], p_remote_addr->address[5]);
    switch (avrcp_event)
    {
        case BTIF_AVCTP_CONNECT_EVENT:
            RUNTIME_ASSERT(p_mobile_info, "%s p_mobile_info NULL,event = %d", __func__,avrcp_event);
            p_mobile_info->p_mobile_avrcp_profile = param1;
            p_mobile_info->mobile_constate |= BTIF_APP_AVRCP_PROFILE_ID;
            if (bts_bt_sink_conn_get_ibrt_role(p_remote_addr) == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate |= BTIF_APP_AVRCP_PROFILE_ID;
                p_mobile_info->avrcp_profile_exchanged = true;
            }
            LOG_I("(d%x)ibrt_core:AVRCP profile connected, addr: %02x%02x***%02x",device_id,
                p_remote_addr->address[0],p_remote_addr->address[1], p_remote_addr->address[5]);
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_AVRCP_PROFILE_ID,1);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_AVRCP_PROFILE_ID, false);
#endif
            if (app_ibrt_basic_profiles_established(p_mobile_info)) {
                app_ibrt_conn_send_mobile_msg(&p_mobile_info->mobile_addr, EVT_MOBILE_PROFILE_CHANGED, BTIF_BEC_NO_ERROR, 0);
            }
            break;

        case BTIF_AVCTP_DISCONNECT_EVENT:
            if(p_mobile_info != NULL) //maybe only avrcp profile disconnected
            {
                p_mobile_info->mobile_constate &= (~BTIF_APP_AVRCP_PROFILE_ID);
                p_mobile_info->p_mobile_avrcp_profile = NULL;

                if (bts_bt_sink_conn_get_ibrt_role(p_remote_addr) == BT_IBRT_SLAVE)
                {
                    p_mobile_info->ibrt_constate &= (~BTIF_APP_AVRCP_PROFILE_ID);
                }
                LOG_I("(d%x)ibrt_core:AVRCP profile disconnected",device_id);
                p_mobile_info->avrcp_profile_exchanged = false;
                app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_AVRCP_PROFILE_ID,0);
            }
            break;
        case BTIF_AVRCP_EVENT_CT_SDP_INFO:
#ifdef BT_SVC_MODULE_IBRT_ENABLED
            if (bts_bt_sink_conn_get_ibrt_role(p_remote_addr) == BT_IBRT_MASTER)
            {
                uint8_t action[sizeof(btif_avrcp_sdp_info_t)+1] = {IBRT_TWS_PERFORM_ACRCP_CT_SDP_INFO};
                btif_avrcp_channel_t *btif_avrcp = (btif_avrcp_channel_t *)param1;
                btif_avrcp_sdp_info_t *dest_info = (btif_avrcp_sdp_info_t *)(action + 1);

                dest_info->remote = *((bt_bdaddr_t *)p_remote_addr);
                dest_info->avrcp_sdp_info = btif_avrcp_get_remote_sdp_info(btif_avrcp, false);

                tws_ctrl_send_cmd(APP_TWS_CMD_PERFORM_ACTION, action, sizeof(action));
            }
#endif
            break;
        case BTIF_AVCTP_COMMAND_EVENT:
        //fall through
        default:
            LOG_D("(d%x)ibrt_core:AVRCP callback event=0x%x", device_id,avrcp_event);
            break;
    }
}
#endif

void app_tws_ibrt_map_callback(uint8_t device_id, void *param1, void *param2, void *param3)
{
    if (btservice_cfg.ux_map_support == false)
    {
        return;
    }
    BT_EVENT_T event = (BT_EVENT_T)(uintptr_t)param1;
    bt_bdaddr_t *p_bd_addr = (bt_bdaddr_t *)param3;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_bd_addr);

    if (!p_mobile_info)
    {
        LOG_D("app_tws_ibrt_map_callback: p_mobile_info is null");
        return;
    }

    switch (event)
    {
        case BT_EVENT_MAP_OPENED:
            p_mobile_info->mobile_constate |= BTIF_APP_MAP_PROFILE_ID;
            if (bts_bt_sink_conn_get_ibrt_role(p_bd_addr) == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate |= BTIF_APP_MAP_PROFILE_ID;;
            }
            LOG_I("ibrt_core:MAP profile connected");
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_MAP_PROFILE_ID,1);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_MAP_PROFILE_ID, false);
#endif
            break;

        case BT_EVENT_MAP_CLOSED:
            if (p_mobile_info == NULL)
            {
                break;
            }
            p_mobile_info->mobile_constate &= (~BTIF_APP_MAP_PROFILE_ID);
            if (bts_bt_sink_conn_get_ibrt_role(p_bd_addr) == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate &= (~BTIF_APP_MAP_PROFILE_ID);
            }
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_MAP_PROFILE_ID,0);
            LOG_I("ibrt_core:MAP profile disconnected");
            break;

        default:
            break;
    }
}

/*****************************************************************************
  Prototype    : app_tws_ibrt_btgatt_callback
  Description  : app_tws_ibrt_btgatt
  Input        : void *param1
                 void *param2
  Output       : None
  Return Value :
  Calls        :
  Called By    :

  History      :
  Date         : 2020/9/6
  Author       : bestechnic
  Modification : Created function

 *****************************************************************************/
 #if defined(__GATT_OVER_BR_EDR__)
 void app_tws_ibrt_btgatt_callback(uint8_t device_id, void *param1,void *param2)
 {
     uint16_t state = *((uint16_t *)param2);
     ibrt_mobile_info_t *p_mobile_info = NULL;
     bt_bdaddr_t *p_remote_addr = NULL;
     LOG_I("%s,state %d", __func__, state);

    p_remote_addr = (bt_bdaddr_t *)param1;
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);

    if (!p_mobile_info)
    {
        LOG_D("app_tws_ibrt_btgatt_callback: p_mobile_info is null");
        return;
    }

     switch (state)
     {
        case GATT_OVER_BREDR_EVENT_CONTROL_CONNECTED:
            p_mobile_info->mobile_constate |= BTIF_APP_BTGATT_PROFILE_ID;
            if (p_mobile_info->current_role == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate |= BTIF_APP_BTGATT_PROFILE_ID;
            }
            LOG_I("ibrt_core:BTGATT profile connected");
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_BTGATT_PROFILE_ID,1);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_BTGATT_PROFILE_ID, false);
#endif
            break;

        case GATT_OVER_BREDR_EVENT_CONTROL_DISCONNECTED:
            p_mobile_info->mobile_constate &= (~BTIF_APP_BTGATT_PROFILE_ID);
            if (p_mobile_info->current_role == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate &= (~BTIF_APP_BTGATT_PROFILE_ID);
            }
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_BTGATT_PROFILE_ID,0);
            LOG_I("ibrt_core:BTGATT profile disconnected");
            break;

        default:
            LOG_D("ibrt_core:BTGATT callback event=0x%x", state);
            break;
    }
}
#endif

void app_tws_ibrt_hid_callback(uint8_t device_id, void *param1, void *param2, void *param3)
{
    if (btservice_cfg.ux_hid_support == false)
    {
        return;
    }
    ibrt_mobile_info_t *p_mobile_info = NULL;
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
    BT_EVENT_T bt_event = (BT_EVENT_T)(uintptr_t)param1;
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&curr_device->remote);

    if(NULL == p_mobile_info)
    {
        LOG_D("app_tws_ibrt_hid_callback: hid cb, mobile info is null");
        return;
    }

    switch (bt_event)
    {
        case BT_EVENT_HID_OPENED:
            p_mobile_info->mobile_constate |= BTIF_APP_HID_PROFILE_ID;
            p_mobile_info->p_mobile_hid_profile = param2;
            if (p_mobile_info->current_role == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate |= BTIF_APP_HID_PROFILE_ID;
            }
            LOG_I("ibrt_core:HID profile connected");
            app_ibrt_conn_profile_state_change_ind(p_mobile_info, BTIF_APP_HID_PROFILE_ID,1);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
            app_ibrt_send_profile_data(p_mobile_info, BTIF_APP_HID_PROFILE_ID, false);
#endif
            break;

        case BT_EVENT_HID_CLOSED:
            p_mobile_info->mobile_constate &= (~BTIF_APP_HID_PROFILE_ID);
            p_mobile_info->p_mobile_hid_profile = NULL;
            if (p_mobile_info->current_role == BT_IBRT_SLAVE)
            {
                p_mobile_info->ibrt_constate &= (~BTIF_APP_HID_PROFILE_ID);
            }
            LOG_I("ibrt_core:HID profile disconnected");
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,BTIF_APP_HID_PROFILE_ID,0);
            break;

        default:
            LOG_D("ibrt_core:HID callback event=0x%x", bt_event);
            break;
    }
}

 /*****************************************************************************

 Prototype    : app_tws_ibrt_profile_callback
 Description  : app ibrt profile callback main function
 Input        : uint16_t profile
                void *param1
                void *param2
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_profile_callback(uint8_t device_id, uint64_t profile,void *param1,void *param2,void* param3)
{
    //check handle of which link,to do...
    //here,think is mobile link profile

    switch(profile)
    {
#ifdef BT_A2DP_SUPPORT
        case BTIF_APP_A2DP_PROFILE_ID:
            app_tws_ibrt_a2dp_callback(device_id, param1, param2);
            bts_bt_conn_a2dp_callback(device_id, param1,param2,param3);
            break;
#endif

#ifdef BT_HFP_SUPPORT
        case BTIF_APP_HFP_PROFILE_ID:
            app_tws_ibrt_hfp_callback(device_id, param1, param2);
            bts_bt_conn_hfp_callback(device_id, param1,param2,param3);
            break;
#endif

#ifdef BT_AVRCP_SUPPORT
        case BTIF_APP_AVRCP_PROFILE_ID:
            app_tws_ibrt_avrcp_callback(device_id, param1, param2);
            bts_bt_conn_avrcp_callback(device_id, param1,param2,param3);
            break;
#endif

        case BTIF_APP_MAP_PROFILE_ID:
            app_tws_ibrt_map_callback(device_id, param1, param2, param3);
            break;

#if defined(__GATT_OVER_BR_EDR__)
        case BTIF_APP_BTGATT_PROFILE_ID:
            app_tws_ibrt_btgatt_callback(device_id, param1,param2);
            break;
#endif

        case BTIF_APP_HID_PROFILE_ID:
            app_tws_ibrt_hid_callback(device_id, param1, param2, param3);
            break;

        default:
            LOG_D("ibrt_core:app ibrt unhandled callback");
            break;
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_sdp_disconnect_callback
 Description  : sdp disconnect callback
 Input        : const void *
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/13
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_sdp_disconnect_callback(const bt_bdaddr_t *bd_addr)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;

    if (bd_addr != NULL)
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((bt_bdaddr_t *)bd_addr);
        if(p_mobile_info != NULL)
        {
            LOG_I("ui_log:mobile=%x,sdp channel disconnected",p_mobile_info->mobile_conhandle);
        }
    }
}

void app_ibrt_conn_stack_report_create_acl_failed(const bt_bdaddr_t *addr)
{
    ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(addr);

    if (link_type == MOBILE_LINK)
    {
        app_ibrt_conn_send_mobile_msg(addr, EVT_MOBILE_CONNECT_FAILED, IBRT_UI_EVT_STATUS_ERROR, 0);
    }
#ifdef BT_SVC_MODULE_TWS_ENABLED
    else if(link_type == TWS_LINK)
    {
        app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECT_FAILED,IBRT_UI_EVT_STATUS_ERROR);
    }
#endif
}

static void restart_timer(osTimerId timer, uint32_t timeout)
{
    osStatus status;
    status = osTimerStop(timer);
    status = osTimerStart(timer, timeout);
    if (osOK != status) {
        RUNTIME_ASSERT(0, "restart_timer faild,status:%d timeout:%d",
            status, timeout);
    }
}

int app_tws_ibrt_spp_callback(const bt_bdaddr_t *remote, BT_EVENT_T event, void* param_ptr)
{
    bt_spp_callback_param_t *param = (bt_spp_callback_param_t *)param_ptr;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    bt_bdaddr_t *p_remote_addr = &param->spp_chan->remote;
    uint64_t app_id = param->spp_chan->spp_app_id;
    bt_spp_port_t *port = param->spp_chan->port;
    uint8_t service_id = port->local_server_channel;

    switch (event)
    {
        case BT_SPP_EVENT_OPENED:
            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);
            if(p_mobile_info == NULL){
                break;
            }
            if(app_id & BTIF_APP_SPP_MASK)
            {
                p_mobile_info->mobile_constate |= app_id;
                LOG_I("ibrt_core:spp profile connected,mobile constate=0x%08x_%08x",
                (uint32_t)(p_mobile_info->mobile_constate>>32), (uint32_t)(p_mobile_info->mobile_constate&0xFFFFFFFF));
                 if (bts_bt_sink_conn_get_ibrt_role(p_remote_addr) == BT_IBRT_SLAVE)
                {
                    p_mobile_info->ibrt_constate |= app_id;
                }
            }
            LOG_I("ibrt_core:spp profile connected,app_id=0x%08x_%08x",
                    (uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF));
            app_ibrt_conn_profile_state_change_ind(p_mobile_info,app_id,1);
            if(service_id != RFCOMM_CHANNEL_GS_CONTROL && service_id != RFCOMM_CHANNEL_GS_AUDIO)
            {
                if (!app_ibrt_any_basic_profiles_established(p_mobile_info))
                {
                    LOG_I("ibrt_core:no basic profiles connected");
                    if (custom_spp_judge != NULL)
                    {
                        bt_spp_uuid_t spp_uuid = {0};
                        btif_spp_get_record_uuid(param->spp_chan, &spp_uuid);
                        p_mobile_info->profile_exchange_delay = custom_spp_judge(spp_uuid.uuid, spp_uuid.uuid_len);
                        if (p_mobile_info->profile_exchange_delay != 0)
                        {
                            LOG_I("ibrt_core:reset wait timer %d ms", p_mobile_info->profile_exchange_delay);
                            restart_timer(p_mobile_info->wait_profile_ready_timer_id, p_mobile_info->profile_exchange_delay);
                        }
                        else
                        {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
                            app_ibrt_send_profile_data(p_mobile_info, app_id, false);
#endif
                        }
                    }
                }
                else
                {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
                    app_ibrt_send_profile_data(p_mobile_info, app_id, false);
#endif
                }
            }
            break;

        case BT_SPP_EVENT_CLOSED:
            p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);

            if(p_mobile_info != NULL)
            {

                if(app_id & BTIF_APP_SPP_MASK)
                {
                    p_mobile_info->mobile_constate &= (~app_id);
                    LOG_I("ibrt_core:spp profile disconnected,mobile constate=0x%08x_%08x",
                    (uint32_t)(p_mobile_info->mobile_constate>>32), (uint32_t)(p_mobile_info->mobile_constate&0xFFFFFFFF));
                     if (bts_bt_sink_conn_get_ibrt_role(p_remote_addr) == BT_IBRT_SLAVE)
                    {
                        p_mobile_info->ibrt_constate &= (~app_id);
                    }
                }
                app_ibrt_conn_profile_state_change_ind(p_mobile_info,app_id,0);
            }
            LOG_I("ibrt_core:spp profile disconnected,app_id=0x%08x_%08x",
                    (uint32_t)(app_id>>32), (uint32_t)(app_id&0xFFFFFFFF));
            break;

        default:

            break;
    }

    return 0;
}

void bts_bt_if_spp_bisto_save_ctx(bt_bdaddr_t *p_remote_addr, bt_spp_channel_t *spp_chan)
{
    ibrt_mobile_info_t *p_mobile_info = NULL;
    POSSIBLY_UNUSED uint64_t app_id = spp_chan->spp_app_id;

    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);

    if(!p_mobile_info)
    {
        LOG_D("ibrt_core:%s, p_mobile_info is null", __func__);
        return;
    }

    if (!app_ibrt_any_basic_profiles_established(p_mobile_info))
    {
        LOG_I("ibrt_core:no basic profiles connected");
        if (custom_spp_judge != NULL)
        {
            bt_spp_uuid_t spp_uuid = {0};
            btif_spp_get_record_uuid(spp_chan, &spp_uuid);
            p_mobile_info->profile_exchange_delay = custom_spp_judge(spp_uuid.uuid, spp_uuid.uuid_len);
            if (p_mobile_info->profile_exchange_delay != 0)
            {
                LOG_I("ibrt_core:reset wait timer %d ms", p_mobile_info->profile_exchange_delay);
                restart_timer(p_mobile_info->wait_profile_ready_timer_id, p_mobile_info->profile_exchange_delay);
            }
            else
            {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
                app_ibrt_send_profile_data(p_mobile_info, app_id, false);
#endif
            }
        }
    }
    else
    {
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        app_ibrt_send_profile_data(p_mobile_info, app_id, false);
#endif
    }
}

/*****************************************************************************
 Prototype    : app_spp_is_connected_register
 Description  : register app_spp_is_connected_register function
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
void app_spp_is_connected_register(spp_is_connected_t func)
{
    custom_spp_judge = func;
}

bool app_tws_ibrt_avrcp_register_notify_send_callback(uint8_t event)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    p_ibrt_ctrl->avrcp_register_notify_event = event;
    if (p_ibrt_ctrl->master_tws_switch_pending)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void app_tws_ibrt_avrcp_register_notify_resp_callback(uint8_t event)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    if (p_ibrt_ctrl->avrcp_register_notify_event == event)
    {
        p_ibrt_ctrl->avrcp_register_notify_event = 0;
    }
}

uint16_t app_tws_ibrt_get_ibrt_handle_callback(const bt_bdaddr_t *bd_addr)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((bt_bdaddr_t *)bd_addr);

    if (p_mobile_info != NULL)
    {
        //return p_mobile_info->ibrt_conhandle;
        return p_mobile_info->ibrt_conhandle;
    }
    else
    {
        LOG_D("ui_log:%s",__func__);
        return BT_INVALID_CONN_HANDLE;
    }
}

#ifdef BT_A2DP_SUPPORT
/*****************************************************************************
 Prototype    : bts_bt_conn_a2dp_callback
 Description  : ibrt a2dp callback function
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/12/16
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_conn_a2dp_callback(uint8_t device_id, void *param1,void *param2,void* param3)
{
    bool need_notify_hook = false;
    a2dp_stream_t *a2dp_stream = (a2dp_stream_t *)param1;
    btif_a2dp_callback_parms_t *info = (btif_a2dp_callback_parms_t *)param2;
    ibrt_conn_a2dp_state_change evt = {{(ibrt_conn_event_type)0}};
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    evt.header.type = IBRT_CONN_EVENT_A2DP_STATE;
    memcpy((uint8_t*)&evt.addr,(uint8_t*)param3,sizeof(bt_bdaddr_t));
    evt.device_id = device_id;

    if (info->event == BTIF_A2DP_EVENT_STREAM_DATA_IND)
    {
        return;
    }

    LOG_I("[Notify]A2dp callback event=%d", info->event);

    switch(info->event)
    {
        case BTIF_A2DP_REMOTE_NOT_SUPPORT:
            evt.a2dp_state = IBRT_CONN_A2DP_NOT_SUPPORT;
            need_notify_hook = true;
            break;
        case BTIF_A2DP_RECEVICE_UNKOWN_CMD:
            evt.a2dp_state = IBRT_CONN_A2DP_UNKOWN_CMD;
            evt.ibrt_a2dp_signal_id.signal_id = info->p.streamInfo->signal_id.signal_id;
            need_notify_hook = true;
            break;
        case BTIF_A2DP_EVENT_STREAM_OPEN:
        case BTIF_A2DP_EVENT_STREAM_OPEN_MOCK:
            if (curr_device->mock_a2dp_after_force_disc)
            {
                break;
            }
            evt.a2dp_state = IBRT_CONN_A2DP_OPEN;
            need_notify_hook = true;
            break;

        case BTIF_A2DP_EVENT_STREAM_CLOSED:
            if (curr_device->ibrt_slave_force_disc_a2dp)
            {
                break;
            }
            if (btif_a2dp_is_disconnected(a2dp_stream))
            {
                evt.a2dp_state = IBRT_CONN_A2DP_IDLE;
            }
            else
            {
                evt.a2dp_state = IBRT_CONN_A2DP_CLOSED;
            }
            need_notify_hook = true;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            break;

        case BTIF_A2DP_EVENT_STREAM_SUSPENDED:
            evt.a2dp_state = IBRT_CONN_A2DP_SUSPENED;
            need_notify_hook = true;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            break;

        case BTIF_A2DP_EVENT_CODEC_INFO:
        case BTIF_A2DP_EVENT_CODEC_INFO_MOCK:
        case BTIF_A2DP_EVENT_STREAM_RECONFIG_IND:
            evt.a2dp_state = IBRT_CONN_A2DP_CODEC_CONFIGURED;
            evt.audio_settings.codec = (ibrt_conn_codec_type)info->p.codec->codecType;
            evt.delay_report_support = btif_a2dp_is_stream_device_has_delay_reporting(a2dp_stream);
            need_notify_hook = true;
            break;

        case BTIF_A2DP_EVENT_STREAM_STARTED:
        case BTIF_A2DP_EVENT_STREAM_STARTED_MOCK:
            evt.a2dp_state = IBRT_CONN_A2DP_STREAMING;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;

        default:
            evt.a2dp_state = IBRT_CONN_A2DP_STREAMING;
            break;
    }

    if (need_notify_hook)
    {
        bts_bt_sink_profile_hook_callbcak_handle(BTIF_APP_A2DP_PROFILE_ID, &evt.addr, (void *)&evt);
    }
}
#endif
/*****************************************************************************
 Prototype    : bts_bt_conn_hfp_callback
 Description  : app tws ibrt hfp callback
 Input        : void *param1
                void *param2
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/12/16
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_conn_hfp_callback(uint8_t device_id, void *param1,void *param2,void* param3)
{
    bool need_notify_hook = false;
    struct hfp_context *hfp_ctx = (hfp_context *)param2;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    ibrt_conn_hfp_state_change evt = {{(ibrt_conn_event_type)0}};
    evt.header.type = IBRT_CONN_EVENT_HFP_STATE;
    memcpy((uint8_t*)&evt.addr,(uint8_t*)param3,sizeof(bt_bdaddr_t));
    evt.device_id = device_id;

    switch(hfp_ctx->event)
    {
        case BTIF_HF_EVENT_SERVICE_DISCONNECTED:
            if (curr_device->ibrt_slave_force_disc_hfp)
            {
                break;
            }
            evt.hfp_state = IBRT_CONN_HFP_SLC_DISCONNECTED;
            evt.error_code = hfp_ctx->disc_reason;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_SERVICE_CONNECTED:
        case BTIF_HF_EVENT_SERVICE_MOCK_CONNECTED:
            if (curr_device->mock_hfp_after_force_disc)
            {
                break;
            }
            evt.hfp_state = IBRT_CONN_HFP_SLC_OPEN;
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_AUDIO_CONNECTED:
            evt.hfp_state = IBRT_CONN_HFP_SCO_OPEN;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_AUDIO_DISCONNECTED:
            evt.hfp_state = IBRT_CONN_HFP_SCO_CLOSED;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_RING_IND:
            evt.hfp_state = IBRT_CONN_HFP_RING_IND;
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_CALL_IND:
            if (curr_device->hf_conn_flag || hfp_ctx->call)
            {
                evt.hfp_state = IBRT_CONN_HFP_CALL_IND;
                evt.ciev_status = hfp_ctx->call;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_CALLSETUP_IND:
            if (curr_device->hf_conn_flag || hfp_ctx->call_setup)
            {
                evt.hfp_state = IBRT_CONN_HFP_CALLSETUP_IND;
                evt.ciev_status = hfp_ctx->call_setup;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_CALLHELD_IND:
            if (curr_device->hf_conn_flag || hfp_ctx->call_held)
            {
                evt.hfp_state = IBRT_CONN_HFP_CALLHELD_IND;
                evt.ciev_status = hfp_ctx->call_held;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_SERVICE_IND:
            if (curr_device->hf_conn_flag)
            {
                evt.hfp_state = IBRT_CONN_HFP_CIEV_SERVICE_IND;
                evt.ciev_status = hfp_ctx->ciev_status;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_SIGNAL_IND:
            if (curr_device->hf_conn_flag)
            {
                evt.hfp_state = IBRT_CONN_HFP_CIEV_SIGNAL_IND;
                evt.ciev_status = hfp_ctx->ciev_status;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_ROAM_IND:
            if (curr_device->hf_conn_flag)
            {
                evt.hfp_state = IBRT_CONN_HFP_CIEV_ROAM_IND;
                evt.ciev_status = hfp_ctx->ciev_status;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_BATTERY_IND:
            if (curr_device->hf_conn_flag)
            {
                evt.hfp_state = IBRT_CONN_HFP_CIEV_BATTCHG_IND;
                evt.ciev_status = hfp_ctx->ciev_status;
                need_notify_hook = true;
            }
            break;

        case BTIF_HF_EVENT_SPEAKER_VOLUME:
            evt.hfp_state = IBRT_CONN_HFP_SPK_VOLUME_IND;
            evt.volume_ind = hfp_ctx->speaker_volume;
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_MIC_VOLUME:
            evt.hfp_state = IBRT_CONN_HFP_MIC_VOLUME_IND;
            evt.volume_ind = hfp_ctx->mic_volume;
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_IN_BAND_RING:
            evt.hfp_state = IBRT_CONN_HFP_IN_BAND_RING_IND;
            evt.in_band_ring_enable = hfp_ctx->bsir_enable;
            need_notify_hook = true;
            break;
        case BTIF_HF_EVENT_VOICE_REC_STATE:
            evt.hfp_state = IBRT_CONN_HFP_VR_STATE_IND;
            evt.voice_rec_state = hfp_ctx->voice_rec_state;
            need_notify_hook = true;
            break;

        case BTIF_HF_EVENT_COMMAND_COMPLETE:
            evt.hfp_state = IBRT_CONN_HFP_AT_CMD_COMPLETE;
            evt.error_code = hfp_ctx->error_code;
            evt.at_cmd_data = hfp_ctx->ptr;
            need_notify_hook = true;
            break;
        case BTIF_HF_EVENT_AT_RESULT_DATA:
            evt.hfp_state  = IBRT_CONN_HFP_AT_RESULT_DATA;
            evt.error_code = hfp_ctx->error_code;
            evt.at_cmd_data = hfp_ctx->ptr;
            need_notify_hook = true;
            break;
        case BTIF_HF_EVENT_CURRENT_CALL_STATE:
            evt.hfp_state = IBRT_CONN_HFP_CURRENT_CALL_STATE;
            evt.curr_call.num_len = strlen(hfp_ctx->call_number);
            memcpy(evt.curr_call.number, hfp_ctx->call_number, evt.curr_call.num_len);
            evt.curr_call.number[evt.curr_call.num_len] = '\0';
            if (hfp_ctx->call_name && hfp_ctx->call_name[0] != '\0')
            {
                evt.curr_call.name_len = strlen(hfp_ctx->call_name);
                memcpy(evt.curr_call.name, hfp_ctx->call_name, evt.curr_call.name_len);
                evt.curr_call.name[evt.curr_call.name_len] = '\0';
            }
            else
            {
                evt.curr_call.name_len = 0;
                evt.curr_call.name[0] = '\0';
            }
            need_notify_hook = true;
            break;
        case BTIF_HF_EVENT_RFCOMM_CONNECTED:
            evt.hfp_state = IBRT_CONN_RFCOMM_CONNECTED;
            need_notify_hook = true;
            break;
        default:
            evt.hfp_state = IBRT_CONN_HFP_SLC_DISCONNECTED;
            break;
    }

    if (need_notify_hook)
    {
        bts_bt_sink_profile_hook_callbcak_handle(BTIF_APP_HFP_PROFILE_ID, &evt.addr, (void *)&evt);
    }
}

#ifdef BT_AVRCP_SUPPORT
/*****************************************************************************
 Prototype    : bts_bt_conn_avrcp_callback
 Description  : app ibrt avrcp callback
 Input        : void *param1
                void *param2
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/12/16
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_bt_conn_avrcp_callback(uint8_t device_id, void *param1,void *param2,void* param3)
{
    bool need_notify_hook = false;
    btif_avrcp_channel_t *btif_avrcp = (btif_avrcp_channel_t *)param1;
    btif_avctp_event_t avrcp_event = btif_avrcp_get_callback_event((avrcp_callback_parms_t *)param2);
    avrcp_callback_parms_t *avrcp_param_ptr = (avrcp_callback_parms_t *)param2;
    ibrt_conn_avrcp_state_change evt = {{(ibrt_conn_event_type)0}};
    struct avrcp_remote_sdp_info remote_sdp_info = {0};
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    btif_avrcp_operation_t avrcp_op;
    avrcp_adv_notify_parms_t *avrcp_notify_params = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;

    evt.header.type = IBRT_CONN_EVENT_AVRCP_STATE;
    memcpy((uint8_t*)&evt.addr,(uint8_t*)param3,sizeof(bt_bdaddr_t));
    evt.device_id = device_id;

    LOG_I("[Notify]Avrcp callback event=%d", avrcp_event);
    switch (avrcp_event)
    {
        case BTIF_AVCTP_CONNECT_EVENT:
        case BTIF_AVCTP_CONNECT_EVENT_MOCK:
        {
            if (curr_device->mock_avrcp_after_force_disc)
            {
                break;
            }
            evt.erro_reason = 0;
            evt.avrcp_state = IBRT_CONN_AVRCP_CONNECTED;
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;
        }
        case BTIF_AVCTP_DISCONNECT_EVENT:
            if (curr_device->ibrt_slave_force_disc_avrcp)
            {
                break;
            }
            evt.avrcp_state = IBRT_CONN_AVRCP_DISCONNECTED;
            need_notify_hook = true;
            break;

        case BTIF_AVRCP_EVENT_CT_SDP_INFO:
            remote_sdp_info = btif_avrcp_get_remote_sdp_info(btif_avrcp, false);
            evt.avrcp_state = IBRT_CONN_AVRCP_REMOTE_CT_0104;
            evt.volume = app_bt_get_a2dp_current_abs_volume(evt.device_id);

            if ((remote_sdp_info.remote_avrcp_version >= 0x0103) && (remote_sdp_info.remote_support_features & 0x2))
            {
                evt.support = true;
            }
            else
            {
                evt.support = false;
            }
            bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
            need_notify_hook = true;
            break;

        case BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGE_EVENT_SUPPORT:
            evt.avrcp_state = IBRT_CONN_AVRCP_REMOTE_SUPPORT_PLAYBACK_STATUS_CHANGED_EVENT;
            evt.support = app_bt_get_device(evt.device_id)->avrcp_remote_support_playback_status_change_event;
            need_notify_hook = true;
            break;

        case BTIF_AVRCP_EVENT_PLAYBACK_STATUS_CHANGED:
            evt.avrcp_state = IBRT_CONN_AVRCP_PLAYBACK_STATUS_CHANGED;
            evt.playback_status = app_bt_get_device(evt.device_id)->avrcp_playback_status;
            need_notify_hook = true;
            break;

        case BTIF_AVRCP_EVENT_ADV_RESPONSE://18
            if (btif_get_avrcp_cb_channel_state(avrcp_param_ptr) != BT_STS_SUCCESS)
            {
                break;
            }
            avrcp_op = btif_get_avrcp_cb_channel_advOp(avrcp_param_ptr);
            if (avrcp_op == BTIF_AVRCP_OP_GET_CAPABILITIES)
            {
                evt.avrcp_state = IBRT_CONN_AVRCP_REMOTE_SUPPORT_PLAYBACK_STATUS_CHANGED_EVENT;
                evt.support = app_bt_get_device(evt.device_id)->avrcp_remote_support_playback_status_change_event;
                bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
                need_notify_hook = true;
            }
            else if(avrcp_op == BTIF_AVRCP_OP_REGISTER_NOTIFY)
            {
                avrcp_notify_params = btif_get_avrcp_adv_notify(avrcp_param_ptr);
                if (avrcp_notify_params->event == BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED)
                {
                    evt.avrcp_state = IBRT_CONN_AVRCP_PLAYBACK_STATUS_CHANGED;
                    evt.playback_status = avrcp_notify_params->p.mediaStatus;
                    need_notify_hook = true;
                }
                if(avrcp_notify_params->event == BTIF_AVRCP_EID_VOLUME_CHANGED)
                {
                    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&curr_device->remote);
                    p_mobile_info->waiting_sync_mask &= (~BT_WAITING_SYNC_AVRCP_REPORT);
                    LOG_I("d%x,ibrt_core:sync_mask:%x", device_id, p_mobile_info->waiting_sync_mask);
                }
            }
            else if (avrcp_op == BTIF_AVRCP_OP_GET_PLAY_STATUS) {
                adv_play_status_t * play_status;
                play_status = btif_get_avrcp_adv_rsp_play_status(avrcp_param_ptr);
                evt.avrcp_state = IBRT_CONN_AVRCP_PLAY_STATUS_CHANGED;
                evt.playback_status = play_status->mediaStatus;
                evt.play_position = play_status->position;
                evt.play_length = play_status->length;
                need_notify_hook = true;
            }

            break;
        case BTIF_AVRCP_EVENT_ADV_NOTIFY://17
            avrcp_notify_params = btif_get_avrcp_adv_notify(avrcp_param_ptr);
            if(avrcp_notify_params->event == BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED)
            {
                evt.avrcp_state = IBRT_CONN_AVRCP_PLAYBACK_STATUS_CHANGED;
                evt.playback_status = avrcp_notify_params->p.mediaStatus;
                need_notify_hook = false;
                p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&curr_device->remote);
                p_mobile_info->waiting_sync_mask &= (~BT_WAITING_SYNC_AVRCP_PLAY_STATUS);
                LOG_I("d%x,ibrt_core:sync_mask:%x", device_id, p_mobile_info->waiting_sync_mask);
            }
            else if (avrcp_notify_params->event == BTIF_AVRCP_EID_PLAY_POS_CHANGED)
            {
                evt.avrcp_state = IBRT_CONN_AVRCP_PLAY_POS_CHANGED;
                evt.play_position = avrcp_notify_params->p.position;
                need_notify_hook = true;
            }

            break;
        case BTIF_AVRCP_EVENT_COMMAND:
            {
                struct BT_DEVICE_T *bt_dev;
                avctp_cmd_frame_t * cmd_frame = btif_get_avrcp_cmd_frame(avrcp_param_ptr);

                RUNTIME_ASSERT(cmd_frame, "get frame wrong");
                if (cmd_frame->ctype == BTIF_AVCTP_CTYPE_CONTROL)
                {
                    if (cmd_frame->operands[3] == BTIF_AVRCP_OP_SET_ABSOLUTE_VOLUME)
                    {
                        evt.avrcp_state = IBRT_CONN_AVRCP_VOLUME_UPDATED;
                        bt_dev = app_bt_get_device(evt.device_id);
                        evt.volume = bt_dev->a2dp_current_abs_volume;
                        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&curr_device->remote);
                        p_mobile_info->waiting_sync_mask &= (~BT_WAITING_SYNC_AVRCP_VOLUME);
                        LOG_I("d%x,ibrt_core:sync_mask:%x", device_id, p_mobile_info->waiting_sync_mask);
                    }
                }
            }
            break;
        default:
            LOG_D("tws_ibrt_log:AVRCP callback event=0x%x", avrcp_event);
            evt.avrcp_state = IBRT_CONN_AVRCP_DISCONNECTED;
            break;
    }

    if (need_notify_hook)
    {
        bts_bt_sink_profile_hook_callbcak_handle(BTIF_APP_AVRCP_PROFILE_ID, &evt.addr, (void *)&evt);
    }
}
#endif

void bts_bt_conn_acl_state_changed(const bt_bdaddr_t *addr,ibrt_conn_acl_state state,uint8_t reason_code)
{
    ibrt_mobile_conn_state_event evt;
    evt.header.type     = IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE;
    evt.state.bluetooth_reason_code = 0;
    memcpy((void*)&evt.addr,addr,sizeof(bt_bdaddr_t));
    evt.state.acl_state = state;
    evt.device_id = bt_adapter_get_device_id_byaddr(&evt.addr);

    // bts_bt_sink_conn_get_ibrt_role: both side get BT_IBRT_UNKNOWN here
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);
    evt.current_role = p_mobile_info->current_role;

    if ((state == IBRT_CONN_ACL_DISCONNECTED) ||
        (state == IBRT_CONN_ACL_CONNECTING_FAILURE) ||
        (state == IBRT_CONN_ACL_AUTH_COMPLETE) ||
        (state == IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE)) {
        evt.state.bluetooth_reason_code = reason_code;
    }
    LOG_I("(d%x) [Notify]mobile ACL state changed %d reason_code %x", evt.device_id, state, reason_code);

    bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
}

void bts_bt_conn_access_mode_changed(btif_accessible_mode_t access_mode)
{
    ibrt_access_mode_change_event evt;
    evt.header.type = IBRT_CONN_EVENT_ACCESS_MODE;
    evt.access_mode = access_mode;
    bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
}

void bts_bt_conn_sco_state_changed(const bt_bdaddr_t *addr,ibrt_conn_sco_state state,uint8_t reason_code)
{
    ibrt_sco_conn_state_event evt;
    evt.header.type     = IBRT_CONN_EVENT_SCO_CONNECTION_STATE;
    evt.state.sco_reason_code = 0;
    memcpy((void*)&evt.addr,addr,sizeof(bt_bdaddr_t));
    evt.state.sco_state = state;
    evt.device_id = bt_adapter_get_device_id_byaddr(&evt.addr);
    evt.current_role = bts_bt_sink_conn_get_ibrt_role(&evt.addr);

    if((state == IBRT_CONN_SCO_DISCONNECTED)
        || (state == IBRT_CONN_SCO_CONNECTED))
    {
        evt.state.sco_reason_code = reason_code;
    }
    LOG_I("(d%x) [Notify]mobile sco state changed %d reason_code %x", evt.device_id, state, reason_code);
    bts_bt_conn_event_notify((ibrt_conn_evt_header *)&evt);
}

