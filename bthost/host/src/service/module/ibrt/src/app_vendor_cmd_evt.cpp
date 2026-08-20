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
#include <string.h>
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "hci_api.h"
#include "me_api.h"
#include "btm_i.h"
#include "btm_sco.h"
#include "app_tws_ibrt.h"
#include "app_vendor_cmd_evt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_core_if.h"
#include "hfp_api.h"
#include "hfp_i.h"
#include "app_bt_func.h"
#include "hal_timer.h"
#include "bt_drv_interface.h"
#include "app_bt.h"
#include "audio_policy.h"
#include "bts_tws_conn_sm.h"
#include "app_tws_ibrt_mobile_conn_sm.h"
#include "bts_ibrt_conn.h"
#include "bts_core_conn.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "app_tws_profile_sync.h"
#include "bts_ibrt_callback_handler.h"
#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#endif
#include "besux_cfg.h"
#ifdef IS_TWS_IBRT_DEBUG_SYSTEM_ENABLED
#include "app_tws_ibrt_analysis_system.h"
#endif
#include "bthost_logger.h"
#include "bt_service_hci.h"

#define L_LETOHOST16(ptr)  (uint16_t)( ((uint16_t) *((uint8_t*)(ptr)+1) << 8) | \
                                ((uint16_t) *((uint8_t*)(ptr))) )

bt_ibrt_role_t app_hci_interpreter_controller_role(uint8_t controller_role)
{
    switch (controller_role)
    {
        case IBRT_FORWARD_ROLE:
            return BT_IBRT_MASTER;
        case IBRT_SNIFFER_ROLE:
            return BT_IBRT_SLAVE;
        default:
            LOG_D("controller role error");
            return BT_IBRT_UNKNOWN;
    }
}

#if BLE_AUDIO_ENABLED
/*****************************************************************************
 Prototype    : app_hci_vender_iso_quality_report_handle
 Description  : handle iso quality report and notify gaf core layer
 Input        : uint8_t* p_buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2021/11/30
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static void app_hci_vender_iso_quality_report_handle(uint8_t *pbuf)
{
    uint16_t cisHandle = L_LETOHOST16(pbuf);
    bes_ble_iso_quality(cisHandle, &pbuf[2]);
}

/*****************************************************************************
 Prototype    : app_hci_vender_big_iso_buf_ptr_handle
 Description  : Handle HCI vendor Big ISO buffer pointer event
 Input        : uint8_t* pbuf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2026/05/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static void app_hci_vender_big_iso_buf_ptr_handle(uint8_t *pbuf)
{
    struct hci_dbg_le_big_iso_buf_ptr_evt *evt = (struct hci_dbg_le_big_iso_buf_ptr_evt *)pbuf;
    uint16_t bis_handle = evt->bis_handle;
    uint8_t buf_num = evt->buf_num;

    ASSERT(buf_num <= 7, "buf_num %d error", buf_num);

    uint32_t iso_buf_ptr[7];
    memcpy(iso_buf_ptr, evt->iso_buf_ptr, buf_num * sizeof(uint32_t));

    bes_ble_bis_set_iso_buf_ptr(bis_handle, buf_num, iso_buf_ptr);
}
#endif

/*****************************************************************************
 Prototype    : app_hci_vender_env_init_complete
 Description  : handle set env complete vender event
 Input        : uint8_t* p_buf
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_hci_vender_env_init_comp_handle(uint8_t *pbuf)
{
    set_env_evt_t set_env_evt = *(set_env_evt_t *)pbuf;
    app_ibrt_conn_send_ibrt_msg(&set_env_evt.mobile_addr,EVT_SET_ENV_COMPLETEED,set_env_evt.status, 0);
}

void app_hci_vender_ibrt_connected_handle(uint8_t *pbuf)
{
    snoop_connect_evt_t snoop_connect_evt = *(snoop_connect_evt_t *)pbuf;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    struct btm_conn_item_t *btm_conn = NULL;

    snoop_connect_evt.role = app_hci_interpreter_controller_role(snoop_connect_evt.role);

    if ((BT_IBRT_SLAVE == snoop_connect_evt.role) && \
        (IBRT_UI_NO_ERROR == snoop_connect_evt.status))
    {
        //create the snoop link before profile data exchange
        btm_conn = bes_bt_ibrt_create_new_snoop_link((struct bdaddr_t *)&snoop_connect_evt.mobile_addr, snoop_connect_evt.conn_handle);
        if (btm_conn)
        {
            btservice_register_sco_link(btm_conn->device_id, (struct bdaddr_t *)&snoop_connect_evt.mobile_addr);
        }
        else
        {
            LOG_D("%s create snoop acl link failed", __func__);
        }

        //allocate mobile info for slave link firstly
        app_ibrt_conn_slave_mock_mobile_link(&snoop_connect_evt.mobile_addr,EVT_MOBILE_CONNECTED);
    }

    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&snoop_connect_evt.mobile_addr);

    if (IBRT_UI_NO_ERROR == snoop_connect_evt.status)
    {
        if(p_mobile_info == NULL)
        {
            return;
        }
        p_mobile_info->snoop_connected = true;
        p_mobile_info->current_role = snoop_connect_evt.role;
        p_mobile_info->rx_profile_update = 0;
        p_mobile_info->tx_profile_update = 0;
        if (BT_IBRT_SLAVE == p_mobile_info->current_role)
        {
            if (p_mobile_info)
            {
                p_mobile_info->ibrt_conhandle = snoop_connect_evt.conn_handle;
                p_mobile_info->ibrt_constate = BTIF_APP_INVALID_ID;
                p_mobile_info->is_waiting_for_hfp_status_from_master = true;
                app_ibrt_conn_send_mobile_msg(&p_mobile_info->mobile_addr,EVT_IBRT_LINK_CONNECTED, 0, 0);
                // project.feishu.cn/aos-earbuds/issue/detail/3102305
                // release stack lock before call bts_ibrt_conn_slave_startup_ibrt() due to:
                // 1. bt thread may IBRT_CORE_LOCK() in bts_ibrt_conn_slave_startup_ibrt() -> app_ibrt_conn_get_ibrt_sm() -> bts_ibrt_sm_start()
                // 2. and this core mutex may already be locked by app thread to execute event in bts_ibrt_sm_on_event()
                // 3. and the app thread also try to lock bt stack by call btif_me_set_link_policy()
                // 4. but stack lock never be released by bt thread because it is wating for IBRT_CORE_LOCK()
                bes_bt_osapi_unlock_stack();
                bts_ibrt_conn_slave_startup_ibrt(&p_mobile_info->mobile_addr, EVT_START_IBRT_COMPLETED);
                bes_bt_osapi_lock_stack();
            }
            else
            {
                RUNTIME_ASSERT(0, "allocate slave mobile info error");
            }
        }
        else if (BT_IBRT_MASTER == p_mobile_info->current_role)
        {
            app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr,EVT_START_IBRT_COMPLETED,IBRT_UI_NO_ERROR, 0);
        }

        app_bt_audio_event_handler(app_bt_get_connected_device_id_byaddr(&snoop_connect_evt.mobile_addr), APP_BT_AUDIO_EVENT_IBRT_STARTED, 0);
    }
    else
    {
        LOG_D("ibrt_core:start ibrt failed, error status=0x%x", snoop_connect_evt.status);

        bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);

        if(p_mobile_info) //if current device is slave and start ibrt fail, p_mobile_info is null
        {
            app_ibrt_conn_send_ibrt_msg(&p_mobile_info->mobile_addr,EVT_START_IBRT_COMPLETED,snoop_connect_evt.status, 0);
        }
    }
}

void app_hci_vender_ibrt_disconnected_handle(uint8_t *pbuf)
{
    snoop_disconnect_evt_t snoop_disconnect_evt = *(snoop_disconnect_evt_t *)pbuf;
    bool ibrt_slave_snoop_is_disconnected = false;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&snoop_disconnect_evt.mobile_addr);
    uint8_t device_id = btif_me_get_device_id_from_addr(&snoop_disconnect_evt.mobile_addr);
    struct btm_conn_item_t *btm_conn = (struct btm_conn_item_t *)bes_bt_get_remote_dev_by_device_id(device_id);

    if (btm_conn)
    {
        LOG_D("%s clear ibrt status", __func__);
        bes_bt_conn_ibrt_disconnected_handle(btm_conn);
    }

    snoop_disconnect_evt.role = app_hci_interpreter_controller_role(snoop_disconnect_evt.role);

    if(p_mobile_info == NULL)
    {
        LOG_D("ibrt_core:can't find mobile info,hanle=0x%x", snoop_disconnect_evt.conn_handle);
        return;
    }

    p_mobile_info->snoop_connected = false;
    p_mobile_info->is_waiting_for_hfp_status_from_master = false;
    if (BT_IBRT_SLAVE == snoop_disconnect_evt.role)
    {
        p_mobile_info->ibrt_conhandle = BT_INVALID_CONN_HANDLE;
        p_mobile_info->ibrt_constate = BTIF_APP_INVALID_ID;
        p_mobile_info->ibrt_sco_activate = 0;
        p_mobile_info->master_tws_switch_pending = false;
        ibrt_slave_snoop_is_disconnected = true;

        //free exchange rx profile data
        app_tws_profile_data_rx_buf_free(p_mobile_info);
        app_tws_profile_data_rx_buf_init(p_mobile_info);
    }

    //need confirm
    app_tws_ibrt_reset_tss_state(p_mobile_info);

#ifdef ENHANCED_TWS_UI_ENABLED
    app_ibrt_conn_send_ibrt_msg(&snoop_disconnect_evt.mobile_addr, EVT_STOP_IBRT_COMPLETED, (ibrt_conn_error_e)snoop_disconnect_evt.reason, 0);
    app_ibrt_conn_send_mobile_msg(&snoop_disconnect_evt.mobile_addr,EVT_IBRT_LINK_DISCONNECTED,snoop_disconnect_evt.reason,snoop_disconnect_evt.role);
#else
    /*
     * Controller sometimes don't report ibrt disconnected event on tws
     * disocnnected,therefore ibrt statemachine have to quit on receive
     * tws disconnect event. once tws disconnected event come before than
     * ibrt disconnect event, mobile state can't receive ibrt disconnected
     * event again.if send ibrt msg fail, try to send msg to mobile state
     * machine for avoid controller bug. 2021/03/25
    */
    if(app_ibrt_conn_send_ibrt_msg(&snoop_disconnect_evt.mobile_addr,
        EVT_STOP_IBRT_COMPLETED, (ibrt_conn_error_e)snoop_disconnect_evt.reason, 0) != IBRT_STATUS_SUCCESS)
    {
        app_ibrt_conn_send_mobile_msg(&snoop_disconnect_evt.mobile_addr,EVT_IBRT_LINK_DISCONNECTED,snoop_disconnect_evt.reason,snoop_disconnect_evt.role);
    }
#endif

    /*
     * Tws connected & mobile connected but ibrt disconnect
     * Disable tws_link's sniff_mode
     */
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (bts_tws_conn_is_tws_link_connected()
        && (bes_bt_get_active_cons() > 1)
        && (p_tws_ctrl->tws_conhandle != BT_INVALID_CONN_HANDLE))
    {
        app_tws_ibrt_write_link_policy(&(p_tws_ctrl->peer_addr), BTIF_BLP_DISABLE_ALL);
    }

    if (ibrt_slave_snoop_is_disconnected)
    {
        app_bt_device_snoop_acl_disconnected(device_id, &snoop_disconnect_evt.mobile_addr);
    }
}

void app_hci_vender_ibrt_switch_comp_handle(uint8_t *pbuf)
{
    tws_switch_evt_t tws_switch_evt = *(tws_switch_evt_t *)pbuf;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&tws_switch_evt.mobile_addr);
    if(!p_mobile_info)
    {
        LOG_D("%s, p_mobile_info is null", __func__);
        return;
    }

    bts_ibrt_conn_tws_switch_callback(p_mobile_info, tws_switch_evt.role);

    bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_IBRT_SWITCH, false);

    app_tws_ibrt_clear_controller_rx_flow_stop(p_mobile_info);
    app_tws_ibrt_reset_tss_state(p_mobile_info);

#ifdef BT_HFP_SUPPORT
    btif_hfp_ibrt_role_switch_handle(&p_mobile_info->mobile_addr);
#endif
}

/*****************************************************************************
 Prototype    : app_hci_vender_ibrt_fastack_to_handle
 Description  : hci vender ibrt fast ack timeout handle
 Input        : disc_reason
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/5/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_hci_vender_ibrt_fastack_to_handle(uint16_t mobile_conhdl)
{
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_ext();

    if (bts_tws_if_is_tws_link_connected()
        && bts_bt_conn_dev_acl_link_connected(&p_mobile_info->mobile_addr)
        && p_mobile_info->mobile_conhandle == mobile_conhdl)
    {
        LOG_D("ibrt_core: fa to conhdle =0x%x",mobile_conhdl);
        btif_me_stop_ibrt(p_mobile_info->mobile_conhandle, IBRT_UI_NO_ERROR);
    }
}

/*****************************************************************************
 Prototype    : app_hci_reserved_vender_ibrt_handle
 Description  : Reserved vendor event for BT after chip tapeout
 Input        : uint8_t *ptr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2021/6/1
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_hci_reserved_vender_ibrt_handle(uint8_t *ptr)
{
    uint8_t len = ptr[0];
    uint8_t ext_opcode = 0xff;
    if(len > 0)
    {
        ext_opcode = ptr[1];
    }

    switch (ext_opcode)
    {
        case HCI_BLOCK_CHANNEL_REPORT_EXT_OPCODE:
            //Sanity check
            if(len > 7)
            {
                LOG_D("ibrt_core:conhdl=0x%x,channel classificaiton is blocked", ptr[2]);
                DUMP8_D(&ptr[3], 6);
            }
            break;
        default:
            break;
    }
}
/*****************************************************************************
 Prototype    : app_hci_vender_ecc_data_test_handle
 Description  : ecc data per
 Input        : uint32_t *ptr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/2/5
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_hci_vender_ecc_data_test_handle(uint8_t *ptr)
{
    POSSIBLY_UNUSED uint8_t *data = ptr;
    LOG_D("ecc data test %d byte mode,total packet:%d,rx ok packet:%d",data[0],(data[1]|data[2]<<8),(data[3]|data[4]<<8));
}

/*****************************************************************************
 Prototype    : app_hci_vender_sco_switch_complete_handle
 Description  : switch sco complete event handle
 Input        : uint8_t *ptr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2022/10/21
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static void app_hci_vender_sco_switch_complete_handle(uint8_t *pbuf)
{
    struct sco_switch_background_evt_t *sco_switch_evt = (struct sco_switch_background_evt_t*)pbuf;
    LOG_D("%s status:%d, handle:%x", __func__, sco_switch_evt->status, sco_switch_evt->fg_handle);
    if(sco_switch_evt->status == IBRT_UI_NO_ERROR && sco_switch_evt->fg_handle != BT_INVALID_CONN_HANDLE)
    {
        struct bdaddr_t *remote = &(btm_sco_find_acl_by_sco_handle(sco_switch_evt->fg_handle)->remote);
        if(remote)
        {
            uint8_t device_id = app_bt_get_device_id_byaddr((bt_bdaddr_t *)remote);
            app_bt_audio_event_handler(device_id, APP_BT_AUDIO_BG_TO_FG_COMPLETE, 0);
        }
        else
        {
            LOG_D("%s error",__func__);
        }
    }
}

/*****************************************************************************
 Prototype    : app_hci_vendor_event_handler
 Description  : hci vender cmd handler
 Input        : uint8_t *pbuf
                uint32_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/15
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_ibrt_hci_event_vender(uint8_t *pbuf, uint8_t length)
{
    uint8_t subcode = *pbuf;
    uint16_t handle;

    switch (subcode)
    {
        case HCI_DBG_SNIFFER_INIT_CMP_EVT_SUBCODE:
            LOG_D("ibrt_core:snoop env init completed");
            app_hci_vender_env_init_comp_handle(&pbuf[1]);
            break;

        case HCI_DBG_IBRT_CONNECTED_EVT_SUBCODE:
            LOG_D("ibrt_core:snoop connected,status=0x%x",pbuf[3]);
            app_hci_vender_ibrt_connected_handle(&pbuf[1]);
            break;

        case HCI_DBG_IBRT_DISCONNECTED_EVT_SUBCODE:
            handle = GET_HCI_HANDLE(&(pbuf[1]));
            LOG_D("ibrt_core:snoop disconnect,ibrt_handle=0x%x, error code=0x%x",handle,pbuf[3]);
            app_hci_vender_ibrt_disconnected_handle(&pbuf[1]);
            break;

        case HCI_DBG_IBRT_SWITCH_COMPLETE_EVT_SUBCODE:
            LOG_D("ibrt_core:snoop switch cfm");
            app_hci_vender_ibrt_switch_comp_handle(&pbuf[1]);
            break;

        case HCI_DBG_TRACE_WARNING_EVT_CODE:
            LOG_I("ibrt_core:controller log:");
            DUMP8_I(pbuf, length);
            if ((length > 10)&&\
                (pbuf[1]==0x43)&&(pbuf[2]==0x72)&&\
                (pbuf[3]==0x61)&&(pbuf[4]==0x73)&&\
                (pbuf[5]==0x68))
            {
                app_ibrt_conn_controller_error_handler(IBRT_CONTROLLER_DEAD, true, NULL);
            }
            break;

        case HCI_DBG_RX_SEQ_ERROR_EVT_SUBCODE:
            break;

        case HCI_LL_MONITOR_EVT_CODE:
            handle = GET_HCI_HANDLE(&(pbuf[1]));
            LOG_I("ibrt_core: LL MONITOR len=0x%x handle=0x%x,statues=0x%x", length, handle, pbuf[3]);
            app_hci_vender_ibrt_ll_monitor_handle(handle, (uint8_t *)&pbuf[4]);
            app_bt_print_buff_status();
            break;

        case HCI_DBG_LMP_RESERVED_EVT_SUBCODE:
            //sanity check
            if(length > 2)
            {
                app_hci_reserved_vender_ibrt_handle(&pbuf[1]);
            }
            break;

        case HCI_START_SWITCH_EVT_CODE:
            LOG_D("ibrt_core: ibrt slave create simu link to snoop mobile data");
            break;
        case  HCI_DBG_ECC_DATA_TEST_EVT_SUBCODE:
            app_hci_vender_ecc_data_test_handle(&pbuf[1]);
            break;
        case HCI_DBG_MULTI_IBRT_ACL_SCH_CHG_EVT_SUBCODE:
            break;
        case HCI_DBG_TX_PWR_CHG_EVT_SUBCODE:
            handle = GET_HCI_HANDLE(&(pbuf[1]));
            app_bt_update_tx_power_idx(handle, pbuf[3]);
            break;
#if BLE_AUDIO_ENABLED
        case HCI_DBG_ISO_QUALITY_REPORT_EVT_SUBCODE:
            app_hci_vender_iso_quality_report_handle(&pbuf[1]);
            break;
        case HCI_DBG_LE_BIG_ISO_BUF_PTR_EVT_SUBCODE:
            app_hci_vender_big_iso_buf_ptr_handle(&pbuf[1]);
            break;
#endif
#ifdef IS_TWS_IBRT_DEBUG_SYSTEM_ENABLED
        case HCI_DBG_LINK_LOSS_INFO_EVT_SUBCODE:
            app_tws_ibrt_update_wireless_signal_analysing_link_loss_universal_info(&pbuf[4], length - 4);
            break;
        case HCI_DBG_LINK_LOSS_CLOCK_INFO_EVT_SUBCODE:
            app_tws_ibrt_update_wireless_signal_analysing_link_loss_clock_info(&pbuf[4], length - 4);
            break;
        case HCI_DBG_A2DP_SINK_INFO_EVT_SUBCODE:
            app_tws_ibrt_update_wireless_signal_analysing_a2dp_sink_info(&pbuf[4], length - 4);
            break;
#endif   //IS_TWS_IBRT_DEBUG_SYSTEM_ENABLED
        case HCI_DBG_SCO_SWITCH_RESULT_EVT_SUBCODE:
            app_hci_vender_sco_switch_complete_handle(&pbuf[1]);
            break;
        default:
            LOG_I("ibrt_core:unknown vendor subcode=0x%x",subcode);
            break;
    }
    bts_ibrt_conn_vendor_event_notify(subcode, &pbuf[1], length-1);
}

void bts_ibrt_hci_event_cmd_cmp(uint16_t opcode, uint8_t *param, uint8_t param_len)
{
    app_ibrt_conn_cmd_complete_callback(opcode, param, param_len);
}

static bt_svc_base_event_callback_t bts_ibrt_hci_list =
{
    .cmd_cmp    = bts_ibrt_hci_event_cmd_cmp,
    .cmd_status = NULL,
    .vender     = bts_ibrt_hci_event_vender,
    .disconn    = NULL,
};

void bts_ibrt_hci_init()
{
    bt_svc_base_hci_reg_callback(&bts_ibrt_hci_list);
}

void bts_ibrt_hci_deinit()
{
    bt_svc_base_hci_unreg_callback(&bts_ibrt_hci_list);
}
