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
#include "bt_drv_interface.h"
#include "bluetooth_bt_api.h"
#include "bts_tws_callback_handler.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_conn_sm.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "app_media_player.h"
#include "bthost_logger.h"
#include "app_ibrt_configure.h"
#include "bts_ibrt_conn.h"
#include "bts_bt_conn.h"
#include "app_ai_if.h"
#include "bts_tws_channel.h"
#include "besux_cfg.h"

#ifdef __IAG_BLE_INCLUDE__
#include "bes_gap_api.h"
#endif

#if (BLE_AUDIO_ENABLED)
#include "bes_aob_api.h"
#endif

#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
#include "bts_tws_role_switch_ble.h"
#endif /* BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH */

void bts_ibrt_init_tws_env_info(void);

static void bts_tws_delay_slave_create_connection(void const *para);
osTimerId  nv_slave_delay_timer_id;
osTimerDef (DELAY_NV_SLAVE_CONN_TIMER, bts_tws_delay_slave_create_connection);

//sniff timing
//slot num (1 slot = 625 us)
#define TWS_LINK_SNIFF_DURATION                     (0xff)
#define TWS_LINK_SNIFF_POLL_INTERVAL                IBRT_UI_LONG_POLL_INTERVAL
#define TWS_LINK_SNIFF_POLL_INTERVAL_IN_SCO         (0xffff)

//ota timing
#define TWS_LINK_OTA_DURATION                       (12)
#define TWS_LINK_OTA_POLL_INTERVAL                  (IBRT_UI_SHORT_POLL_INTERVAL)
#define TWS_LINK_OTA_POLL_INTERVAL_IN_SCO           (IBRT_UI_SHORT_POLL_INTERVAL_IN_SCO)

//ai timing
#define TWS_LINK_AI_DURATION                        (8)
#define TWS_LINK_AI_POLL_INTERVAL                   (IBRT_UI_SHORT_POLL_INTERVAL)
#define TWS_LINK_AI_POLL_INTERVAL_IN_SCO            (IBRT_UI_SHORT_POLL_INTERVAL_IN_SCO)

//a2dp
#define TWS_LINK_A2DP_DURATION                      (6)

//start IBRT timing
#define TWS_LINK_START_IBRT_DURATION                         (12)
#define TWS_LINK_START_IBRT_INTERVAL                         (IBRT_UI_SHORT_POLL_INTERVAL)
#define TWS_LINK_START_IBRT_INTERVAL_IN_SCO                  (0xffff)

//IBRT switch
#define TWS_LINK_ROLE_SWITCH_DURATION                        (8)
#define TWS_LINK_ROLE_SWITCH_POLL_INTERVAL                   (IBRT_UI_SHORT_POLL_INTERVAL)
#define TWS_LINK_ROLE_SWITCH_POLL_INTERVAL_IN_SCO            (IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO)

//fast communication
#define TWS_LINK_FAST_COMMUNICATION_DURATION                 (8)
#define TWS_LINK_FAST_COMMUNICATION_POLL_INTERVAL            (IBRT_UI_SHORT_POLL_INTERVAL)
#define TWS_LINK_FAST_COMMUNICATION_POLL_INTERVAL_IN_SCO     (IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO)

//page timing optimize
#define TWS_LINK_PAGE_DURATION                               (8)
#define TWS_LINK_PAGE_POLL_INTERVAL                          (IBRT_UI_LONG_POLL_INTERVAL)
#define TWS_LINK_PAGE_POLL_INTERVAL_IN_SCO                   (IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO)

static TWS_TIMING_CONTROL_INFO_T tws_timing_info[TWS_TIMING_CONTROL_USER_NUM] =
{
    {false,     TWS_LINK_SNIFF_DURATION,        TWS_LINK_SNIFF_POLL_INTERVAL,       TWS_LINK_SNIFF_POLL_INTERVAL_IN_SCO,                            TWS_TIMING_CONTROL_PARAM_PRIORITY_NORMAL},  //SNIFF
    {false,     IBRT_TWS_LINK_DEFAULT_DURATION, IBRT_UI_DEFAULT_POLL_INTERVAL,      IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO,                           TWS_TIMING_CONTROL_PARAM_PRIORITY_NORMAL}, //DEFAULT
    {false,     TWS_LINK_A2DP_DURATION,         IBRT_UI_DEFAULT_POLL_INTERVAL,      IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO,                           TWS_TIMING_CONTROL_PARAM_PRIORITY_ABOVE_NORMAL2}, //A2DP,
    {false,     TWS_LINK_OTA_DURATION,          TWS_LINK_OTA_POLL_INTERVAL,         TWS_LINK_OTA_POLL_INTERVAL_IN_SCO,                              TWS_TIMING_CONTROL_PARAM_PARAM_PRIORITY_HIGH},    //OTA
    {false,     TWS_LINK_AI_DURATION,           TWS_LINK_AI_POLL_INTERVAL,          TWS_LINK_AI_POLL_INTERVAL_IN_SCO,                               TWS_TIMING_CONTROL_PARAM_PRIORITY_ABOVE_NORMAL0},     //AI_VOICE
    {false,     TWS_LINK_START_IBRT_DURATION,   TWS_LINK_START_IBRT_INTERVAL,       TWS_LINK_START_IBRT_INTERVAL_IN_SCO,                            TWS_TIMING_CONTROL_PARAM_PRIORITY_ABOVE_NORMAL2}, //START_IBRT
    {false,     TWS_LINK_ROLE_SWITCH_DURATION,  IBRT_UI_SHORT_POLL_INTERVAL,        IBRT_UI_SHORT_POLL_INTERVAL_IN_SCO,                           TWS_TIMING_CONTROL_PARAM_PRIORITY_ABOVE_NORMAL1}, //IBRT_SWITCH,
    {false,     TWS_LINK_FAST_COMMUNICATION_DURATION,  TWS_LINK_FAST_COMMUNICATION_POLL_INTERVAL, TWS_LINK_FAST_COMMUNICATION_POLL_INTERVAL_IN_SCO, TWS_TIMING_CONTROL_PARAM_PARAM_PRIORITY_HIGH}, //FAST_COMMUNICATION,
    {false,     TWS_LINK_PAGE_DURATION,         TWS_LINK_PAGE_POLL_INTERVAL,        TWS_LINK_PAGE_POLL_INTERVAL_IN_SCO,                             TWS_TIMING_CONTROL_PARAM_PRIORITY_NORMAL}, //PAGE,
};

static bts_tws_cb_t bts_tws_cbs = {
    .global_callback            = bts_tws_global_callback,
};

static bts_tws_ctrl_t g_tws_ctrl;

bts_tws_ctrl_t* bts_tws_get_ctrl(void)
{
    return &g_tws_ctrl;
}

void bts_tws_conn_register_ui_cbs(const bts_tws_to_ui_cbs_t *cbs)
{
    g_tws_ctrl.ui_cbs = cbs;
}

void bts_tws_conn_event_notify(ibrt_conn_evt_header* evt)
{
    const bts_tws_to_ui_cbs_t *p_cbs = bts_tws_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->tws_event_notify)
    {
        p_cbs->tws_event_notify((void *)evt);
    }
}

bool bts_tws_conn_get_tws_disconnect_update_ui_master_cfg(void)
{
    const bts_tws_to_ui_cbs_t *p_cbs = bts_tws_get_ctrl()->ui_cbs;
    if (p_cbs && p_cbs->tws_disconnect_update_ui_master_cfg)
    {
        return p_cbs->tws_disconnect_update_ui_master_cfg();
    }
    return false;
}

void bts_tws_conn_register_apps_cbs(const bts_tws_to_apps_cbs_t *cb)
{
    g_tws_ctrl.apps_cbs = cb;
}

static void bts_tws_txrx_handler(void)
{
    app_ibrt_data_send_handler();
    app_ibrt_data_receive_handler();
}

static void bts_tws_bandwidth_table_register(TWS_TIMING_CONTROL_INFO_T *tws_timing_table)
{
    LOG_D("%s %p", __func__, tws_timing_table);
    bts_tws_get_ctrl()->tws_timing_table = tws_timing_table;
}

void bts_tws_reg_tws_share_info_cb(void (*cb)(void))
{
    bts_tws_register_share_info_cb(cb);
}

/*****************************************************************************
 Prototype    : bts_tws_delay_slave_create_connection
 Description  : bts_tws_delay_slave_create_connection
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
void bts_tws_delay_slave_create_connection(void const *para)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (p_tws_ctrl->tws_conhandle == BT_INVALID_CONN_HANDLE)
    {
        bt_adapter_connect_acl(&p_tws_ctrl->peer_addr);
    }
}

void bts_tws_notify_btc_tws_link(uint8_t link_id)
{
    if (bt_drv_is_support_hci_set_tws_link())
    {
        btif_me_write_tws_link(link_id);
    }
    else
    {
        bt_drv_reg_op_set_tws_link_id(link_id);
    }
}

/*****************************************************************************
 Prototype    : bts_tws_conn_get_tws_acl_bt_role
 Description  : app tws ibrt get local tws role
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
btif_connection_role_t bts_tws_conn_get_tws_acl_bt_role(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return bes_bt_get_link_bt_role(&p_tws_ctrl->peer_addr);
}

static bool app_ibrt_conn_get_tws_connected_dev_addr(bt_bdaddr_t* pAddr)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    btif_remote_device_t* remDev =
        bes_bt_get_remote_dev_by_handle(p_tws_ctrl->tws_conhandle);
    if (remDev)
    {
        memcpy((uint8_t *)pAddr, (uint8_t *)btif_me_get_remote_device_bdaddr(remDev),
            sizeof(bt_bdaddr_t));
        return true;
    }
    else
    {
        return false;
    }
}

bool bts_tws_is_connected_with_wrong_peer(void)
{
    if (!bts_tws_conn_is_tws_link_connected())
    {
        return false;
    }
    else
    {
        bt_bdaddr_t twsAddr;
        bool ret = app_ibrt_conn_get_tws_connected_dev_addr(&twsAddr);
        if (ret)
        {
            bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
            if (memcmp(twsAddr.address, p_tws_ctrl->peer_addr.address, BD_ADDR_LEN))
            {
                return true;
            }
            else
            {
                return false;
            }
        }
        else
        {
            return false;
        }
    }
}

void bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_E user, bool enable)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    TWS_TIMING_CONTROL_USER_E current_user = TWS_TIMING_CONTROL_USER_NUM;
    uint16_t tws_acl_slot_num = p_tws_ctrl->default_acl_slot_num;
    uint16_t tws_acl_interval = p_tws_ctrl->default_acl_interval;
    uint16_t tws_acl_interval_in_sco = p_tws_ctrl->default_acl_interval_in_sco;
    uint8_t prioity = TWS_TIMING_CONTROL_PARAM_PRIORITY_NORMAL;
    uint32_t lock;
    static uint8_t start_ibrt_cnt = 0;
    TWS_TIMING_CONTROL_INFO_T *tws_timing_table = p_tws_ctrl->tws_timing_table;
    RUNTIME_ASSERT(user < TWS_TIMING_CONTROL_USER_NUM, "%s user %d", __func__, user);

    if (tws_timing_table)
    {
        lock = int_lock();
        LOG_I("ibrt_tws_mgr:user %d enable old %d /new %d, ibrt cnt=%d",
            user, tws_timing_table[user].timing_enable, enable,start_ibrt_cnt);

        if(user == TWS_TIMING_CONTROL_USER_START_IBRT)
        {
            if(enable)
            {
                start_ibrt_cnt++;
            }
            else if(start_ibrt_cnt > 0)
            {
                start_ibrt_cnt--;
            }
        }

        if (tws_timing_table[user].timing_enable != enable)
        {
            if(user == TWS_TIMING_CONTROL_USER_START_IBRT)
            {
                if((enable && start_ibrt_cnt == 1) ||
                    (!enable && start_ibrt_cnt == 0))
                {
                    tws_timing_table[user].timing_enable = enable;
                }
            }
            else
            {
                tws_timing_table[user].timing_enable = enable;
            }

            for (uint8_t index = 0; index < TWS_TIMING_CONTROL_USER_NUM; index++)
            {
                if ((true == tws_timing_table[index].timing_enable) &&
                    (prioity <= tws_timing_table[index].priority)) {
                    current_user = (TWS_TIMING_CONTROL_USER_E)index;
                    prioity = tws_timing_table[index].priority;
                }
            }

            if(current_user != TWS_TIMING_CONTROL_USER_NUM)
            {
                tws_acl_slot_num = tws_timing_table[current_user].acl_slot_num;
                tws_acl_interval = tws_timing_table[current_user].acl_interval;
                tws_acl_interval_in_sco = tws_timing_table[current_user].acl_interval_in_sco;
                if((current_user == TWS_TIMING_CONTROL_USER_START_IBRT)&&(app_ibrt_conn_get_snoop_connected_link_num() == 0))
                {
                    tws_acl_interval = IBRT_UI_SHORT_POLL_INTERVAL;
                }
            }
            LOG_I("acl_slot_num %d -> %d, interval 0x%x -> 0x%x, interval_in_sco 0x%x -> 0x%x,ibrt cnt=%d",
                        p_tws_ctrl->acl_slot_num, tws_acl_slot_num,
                        p_tws_ctrl->acl_interval, tws_acl_interval,
                        p_tws_ctrl->acl_interval_in_sco,tws_acl_interval_in_sco,
                        start_ibrt_cnt);
            bool update = false;
            //set duration for TWS link to send profile
            if ((p_tws_ctrl->acl_slot_num != tws_acl_slot_num) && (tws_acl_slot_num != 0xff))
            {
                p_tws_ctrl->acl_slot_num = tws_acl_slot_num;
                update = true;
            }
            //set interval for TWS link to send profile
            if ((p_tws_ctrl->acl_interval != tws_acl_interval) && (tws_acl_interval != 0xffff))
            {
                p_tws_ctrl->acl_interval = tws_acl_interval;
                update = true;
            }

            if ((p_tws_ctrl->acl_interval_in_sco != tws_acl_interval_in_sco) && (tws_acl_interval_in_sco != 0xffff))
            {
                p_tws_ctrl->acl_interval_in_sco = tws_acl_interval_in_sco;
                update = true;
            }

            if(update)
            {
                bes_bt_set_fix_tws_interval_param(tws_acl_slot_num,tws_acl_interval,tws_acl_interval_in_sco);
            }
        }
        int_unlock(lock);
    }
}

void bts_tws_init_default_tws_bandwidth_config(uint8_t defaultAclSlotNum,
    uint16_t defaultAclInterval, uint16_t defaultAclIntervalInSco)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    p_tws_ctrl->default_acl_slot_num = defaultAclSlotNum;
    p_tws_ctrl->default_acl_interval = defaultAclInterval;
    p_tws_ctrl->default_acl_interval_in_sco = defaultAclIntervalInSco;
}

void bts_tws_bandwidth_table_clean(void)
{
    TWS_TIMING_CONTROL_INFO_T *tws_timing_table = bts_tws_get_ctrl()->tws_timing_table;
    if (tws_timing_table)
    {
        for(int i = TWS_TIMING_CONTROL_USER_SNIFF; i<TWS_TIMING_CONTROL_USER_NUM; i++)
        {
            if(tws_timing_table[i].timing_enable == true)
            {
                bts_tws_conn_request_modify_tws_bandwidth((TWS_TIMING_CONTROL_USER_E)i, false);
            }
        }
    }
}

void bts_tws_bandwidth_set_reconfig(void)
{
    bts_tws_bandwidth_sniff_manager();
    if(app_tws_ibrt_if_any_a2dp_streaming())
    {
        bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_A2DP, true);
    }
}

bool bts_tws_peer_earbuds_addr_null()
{
    uint8_t null_addr[BTIF_BD_ADDR_SIZE] = {0x0,};
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if(memcmp((uint8_t*)&p_tws_ctrl->peer_addr.address[0],(uint8_t*)&null_addr[0],BD_ADDR_LEN) == 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void bts_tws_fpga_start_tws_pairing(bt_ibrt_role_t role)
{
    if (BT_IBRT_SLAVE == role)
    {
        app_bt_set_access_mode(BTIF_BAM_CONNECTABLE_ONLY);
    }
    else
    {
        app_bt_set_access_mode(BTIF_BAM_GENERAL_ACCESSIBLE);
        app_tws_ibrt_tws_sm_send_msg(SIG_TWS_CONNECT,IBRT_TWS_INITIATE_BY_PAIRING);
    }
}

app_tws_info_t* bts_tws_get_peer_tws_info()
{
    return &bts_tws_get_ctrl()->peer_tws_info;
}

void bts_tws_reset_peer_tws_info(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    p_tws_ctrl->peer_tws_info.mobile_connected = false;
    p_tws_ctrl->peer_tws_info.ibrt_connected   = false;
    p_tws_ctrl->peer_tws_info.constate         = BTIF_APP_INVALID_ID;
    p_tws_ctrl->peer_tws_info.conn_hdl         = 0xFF;
    memset(&(p_tws_ctrl->peer_tws_info.nv_mobile_addr.address[0]), 0, BTIF_BD_ADDR_SIZE);
}

/*****************************************************************************
 Prototype    : app_ibrt_tws_fix_interval_manager()
 Description  : tws fix interval  manager for ibrt
 Input        : const btif_event_t *event
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/16
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_tws_bandwidth_sniff_manager(void)
{
    uint8_t mobile_connected_num = app_tws_ibrt_get_mobile_num_connected();
    uint8_t mobile_insniff_num = app_tws_ibrt_get_mobile_num_in_sniff_mode();

    LOG_I("ibrt_sniff_mgr:mobile connected num =%d,mobile in sniff num =%d",mobile_connected_num,mobile_insniff_num);
    if(mobile_connected_num < mobile_insniff_num)
    {
        LOG_D("ibrt_sniff_mgr:fatal error please check!");
    }

    if(mobile_insniff_num > 0)
    {
        bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_SNIFF, true);
    }
    else if((mobile_connected_num > 0) && (mobile_insniff_num == 0))
    {
        bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_SNIFF, false);
    }
    if(mobile_insniff_num == mobile_connected_num)
    {
        bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_DEFAULT, false);
    }
    else
    {
        bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_DEFAULT, true);
    }
}

void bts_tws_restart_tws_sniff_timer(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if(bts_tws_conn_is_tws_link_connected())
    {
        btif_connection_role_t bt_role = bts_tws_conn_get_tws_acl_bt_role();
        btif_cmgr_handler_t    *cmgrHandler;
        btif_sniff_timer_t timer_mgr = {0,};
        timer_mgr.updata_sniff_timer = true;
        timer_mgr.timeout = BTIF_CMGR_BT_SLAVE_SNIFF_TIMER;
        /* Start the sniff timer */
        if(bt_role == BTIF_BCR_SLAVE)
        {
            timer_mgr.timeout = BTIF_CMGR_BT_SLAVE_SNIFF_TIMER;
        }
        LOG_D("ibrt_sniff_mgr:now reset TWS sniff timer!");
        cmgrHandler = btif_cmgr_get_acl_handler(p_tws_ctrl->tws_conhandle);
        btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
    }
}

ibrt_status_t bts_tws_cancel_page(void)
{
    app_tws_ibrt_tws_sm_send_msg(SIG_CANCEL_TWS_CONNECT_PAGE);
    return IBRT_STATUS_SUCCESS;
}

/*****************************************************************************
 Prototype    : bts_tws_is_besaud_connnected
 Description  : check if tws besaud l2cap channel is connected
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
bool bts_tws_conn_is_besaud_connnected(void)
{
    if (bts_tws_conn_is_tws_link_connected() && bts_tws_channel_is_connected())
    {
        return true;
    }
    return false;
}

/*****************************************************************************
 Prototype    : bts_tws_is_link_connected
 Description  : check if tws link is connected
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
bool bts_tws_conn_is_tws_link_connected(void)
{
    uint16_t tws_conhandle = bts_tws_conn_get_tws_acl_handle();
    if (tws_conhandle != BT_INVALID_CONN_HANDLE && tws_conhandle != 0)
    {
        return true;
    }
    else
    {
        return false;
    }
}

uint16_t bts_tws_conn_get_tws_acl_handle(void)
{
    return bts_tws_get_ctrl()->tws_conhandle;
}

void bts_tws_init(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    p_tws_ctrl->current_ui_role = BT_IBRT_UNKNOWN;
    p_tws_ctrl->tws_mode = IBRT_ACTIVE_MODE;
    p_tws_ctrl->config.is_changed_to_ui_master_on_tws_disconnected = false;
    tws_besaud_init();

    bts_tws_channel_server_create(bts_tws_besaud_callback);

    bts_tws_reset_peer_tws_info();

    bts_tws_sm_start();

    app_ibrt_cmd_handler_init();

    bts_tws_ctrl_thread_init();

    app_bt_register_tws_txrx_handler(bts_tws_txrx_handler);

    bts_tws_init_default_tws_bandwidth_config(
        IBRT_TWS_LINK_DEFAULT_DURATION,
        IBRT_UI_DEFAULT_POLL_INTERVAL,
        IBRT_UI_DEFAULT_POLL_INTERVAL_IN_SCO);
    bts_tws_conn_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_DEFAULT, true);

    app_bt_register_tws_callback(&bts_tws_cbs);

    app_bt_register_is_peer_addr_handle(bts_tws_if_is_tws_addr);

    nv_slave_delay_timer_id = osTimerCreate(osTimer(DELAY_NV_SLAVE_CONN_TIMER), osTimerOnce, NULL);

    bts_tws_bandwidth_table_register(tws_timing_info);

    // reset the environment
    bts_ibrt_init_tws_env_info();

#if defined(__IAG_BLE_INCLUDE__) && (BLE_AUDIO_ENABLED)
    // init ble tws interface
    bes_ble_gap_mode_tws_sync_init();
#endif

#ifdef AI_OTA
    ota_common_tws_sync_init();
#endif

    btservice_ai_tws_sync_init();

    btservice_dip_sync_init();

#ifdef MEDIA_PLAYER_SUPPORT
    bts_tws_ctrl_register_send_status_callback(audio_prompt_req_send_failed_cb);
#endif
}

static bt_location_t app_tws_side = BT_LOCATION_UNKNOWN;

void bts_ibrt_conn_set_side(bt_location_t side)
{
    RUNTIME_ASSERT((BT_LOCATION_LEFT == side) || (BT_LOCATION_RIGHT == side), "Error: setting invalid side");
    app_tws_side = side;

#if (BLE_AUDIO_ENABLED)
    bes_ble_aob_update_tws_role_info(BT_LOCATION_LEFT == side ?
                                     BES_BLE_AUDIO_TWS_SLAVE : BES_BLE_AUDIO_TWS_MASTER);
#endif

}

bt_location_t bts_ibrt_conn_get_side(void)
{
    return app_tws_side;
}

/*
 *tws switch stable timer, beacuse tws switch complete event is async
 *so need wait a stable time to let both device syncable
*/
static osTimerId  ibrt_ui_tws_switch_prepare_timer_id = NULL;
static void app_ibrt_ui_tws_switch_prepare_timer_cb(void const *n)
{
    app_ibrt_conn_notify_prepare_complete();
}

osTimerDef (IBRT_UI_TWS_SWITCH_PREPARE_TIMER, app_ibrt_ui_tws_switch_prepare_timer_cb);

static void app_ibrt_ui_start_tws_switch_prepare_supervising(uint32_t timeoutMs)
{
    if (NULL == ibrt_ui_tws_switch_prepare_timer_id)
    {
        ibrt_ui_tws_switch_prepare_timer_id =
            osTimerCreate(osTimer(IBRT_UI_TWS_SWITCH_PREPARE_TIMER), \
                          osTimerOnce, NULL);
    }

    osTimerStart(ibrt_ui_tws_switch_prepare_timer_id, timeoutMs);
}

/*
* notify UI SM tws preparation done
*/
void bts_tws_conn_switch_prepare_done(IBRT_ROLE_SWITCH_USER_E user, uint32_t role)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    LOG_D("tws_switch_prepare_done switch_handle 0x%x", \
            p_ibrt_ctrl->ibrt_role_switch_handle_user);

    if (p_ibrt_ctrl->ibrt_role_switch_handle_user)
    {
        if ((user == IBRT_ROLE_SWITCH_USER_AI) && (btservice_cfg.ux_ai_voice_support || btservice_cfg.ux_bisto_support))
        {
            if (role >= AI_SPEC_COUNT)
            {
                LOG_I("%s role error", __func__);
                return;
            }
            if (!p_ibrt_ctrl->ibrt_ai_role_switch_handle)
            {
                LOG_I("%s ai_handle is 0", __func__);
                return;
            }

            p_ibrt_ctrl->ibrt_ai_role_switch_handle &= ~(1 << role);
            if (!p_ibrt_ctrl->ibrt_ai_role_switch_handle)
            {
                p_ibrt_ctrl->ibrt_role_switch_handle_user &= ~IBRT_ROLE_SWITCH_USER_AI;
            }
        }
        else
        {
            p_ibrt_ctrl->ibrt_role_switch_handle_user &= ~user;
        }

        if (!p_ibrt_ctrl->ibrt_role_switch_handle_user)
        {
            osTimerStop(ibrt_ui_tws_switch_prepare_timer_id);
            app_ibrt_conn_notify_prepare_complete();
        }
    }
}

static void app_ibrt_if_ai_role_switch_handle(void)
{
    if (btservice_cfg.ux_bisto_support == false)
    {
        return;
    }
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    if (p_ibrt_ctrl->ibrt_ai_role_switch_handle & (1 << AI_SPEC_GSOUND))
    {
        btservice_ai_tws_role_switch();
    }
}

static void app_ibrt_if_ota_role_switch_handle(void)
{
    ibrt_ctrl_t *ota_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    if ((btservice_get_bes_ota_state()) &&\
        (ota_ibrt_ctrl->ibrt_role_switch_handle_user & IBRT_ROLE_SWITCH_USER_OTA))
    {
        btservice_set_ota_role_switch_initiator(true);
        btservice_ota_send_role_switch_req();
    }
}

/*
* tws preparation before tws switch
*/
void app_ibrt_internal_tws_swtich_prepare(uint32_t timeoutMs)
{
    app_ibrt_ui_start_tws_switch_prepare_supervising(timeoutMs);
    app_ibrt_if_ai_role_switch_handle();
    app_ibrt_if_ota_role_switch_handle();
}

static TWS_ENV_T twsEnv;
osMutexId twsSyncBufMutexId = NULL;
osMutexDef(twsSyncBufMutex);

POSSIBLY_UNUSED static const char *tws_sync_user2str(TWS_SYNC_USER_E user)
{
    const char *str = NULL;
#define CASES(user)          \
    case user:               \
        str = "[" #user "]"; \
        break

    switch (user)
    {
        CASES(TWS_SYNC_USER_BLE_INFO);
        CASES(TWS_SYNC_USER_OTA);
        CASES(TWS_SYNC_USER_AI_CONNECTION);
        CASES(TWS_SYNC_USER_GFPS_INFO);
        CASES(TWS_SYNC_USER_AI_INFO);
        CASES(TWS_SYNC_USER_AI_MANAGER);
        CASES(TWS_SYNC_USER_DIP);
        CASES(TWS_SYNC_USER_LE_AUDIO);

    default:
        str = "[INVALID]";
        break;
    }

    return str;
}

void bts_tws_conn_prepare_user_sync_tws_info(void)
{
    osMutexWait(twsSyncBufMutexId, osWaitForever);
    memset((uint8_t *)&(twsEnv.sync_data), 0, sizeof(twsEnv.sync_data));
    twsEnv.sync_data.totalLen = 0;
    osMutexRelease(twsSyncBufMutexId);
}

/* definition of the bes ibrt sync info handlers */
static void app_ibrt_middleware_send_sync_info(bool isResponse, uint16_t rspSeq)
{
    LOG_I("send sync info, len:%d, isRsp:%d", twsEnv.sync_data.totalLen, isResponse);

    osMutexWait(twsSyncBufMutexId, osWaitForever);

    if (!isResponse)
    {
        if (twsEnv.sync_data.totalLen > 0) {
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_SHARE_COMMON_INFO, (uint8_t * )&(twsEnv.sync_data),
                twsEnv.sync_data.totalLen + OFFSETOF(TWS_SYNC_DATA_T, content));
        }
    }
    else
    {
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_SHARE_COMMON_INFO,
                          rspSeq, ( uint8_t * )&(twsEnv.sync_data),
                          twsEnv.sync_data.totalLen + OFFSETOF(TWS_SYNC_DATA_T, content));
    }

    osMutexRelease(twsSyncBufMutexId);
}

static void app_ibrt_middleware_flush_rsp_info(uint16_t rsp_seq)
{
    app_ibrt_middleware_send_sync_info(true, rsp_seq);
    bts_tws_conn_prepare_user_sync_tws_info();
}

void bts_tws_conn_flush_user_sync_tws_info(void)
{
    app_ibrt_middleware_send_sync_info(false, 0);
    bts_tws_conn_prepare_user_sync_tws_info();
}

static bool app_ibrt_middleware_sync_info_check_data_validity(TWS_SYNC_DATA_T* pInfo, uint16_t length, uint16_t rsp_seq)
{
    LOG_I("sync_info_check_data_validity, total len:%d, rec len:%d",
        pInfo->totalLen+OFFSETOF(TWS_SYNC_DATA_T, content), length);

    if (((pInfo->totalLen+OFFSETOF(TWS_SYNC_DATA_T, content)) > length) ||
            (pInfo->totalLen > TWS_SYNC_MAX_XFER_SIZE))
    {
        LOG_I("Wrong sync info length %d received !! Max len %d",
            pInfo->totalLen, TWS_SYNC_MAX_XFER_SIZE);
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_SHARE_COMMON_INFO,
                      rsp_seq,
                      NULL,
                      0);
        return false;
    }
    else
    {
        return true;
    }
}

static bool app_ibrt_middleware_sync_info_check_entry_validity(TWS_SYNC_ENTRY_T* pEntry, uint16_t rsp_seq)
{
    LOG_I("entry info len %d", pEntry->infoLen);

    if (pEntry->infoLen > TWS_SYNC_BUF_SIZE)
    {
        LOG_I("Wrong sync entry length %d received !! Max len %d",
                    pEntry->infoLen, TWS_SYNC_BUF_SIZE);
        bts_tws_ctrl_send_rsp(APP_TWS_CMD_SHARE_COMMON_INFO,
                      rsp_seq, NULL, 0);
        return false;
    }
    else
    {
        return true;
    }
}

void app_ibrt_middleware_sync_info_rsp_received_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s]+++", __func__);

    TWS_SYNC_DATA_T *pInfo = ( TWS_SYNC_DATA_T * )p_buff;

    if (!app_ibrt_middleware_sync_info_check_data_validity(pInfo, length, rsp_seq))
    {
        return;
    }

    uint16_t contentOffset = 0;
    while (contentOffset < pInfo->totalLen)
    {
        TWS_SYNC_ENTRY_T* pEntry = (TWS_SYNC_ENTRY_T *)&(pInfo->content[contentOffset]);
        if (!(app_ibrt_middleware_sync_info_check_entry_validity(pEntry, rsp_seq)))
        {
            return;
        }
        else
        {
            LOG_I("user:%s", tws_sync_user2str(pEntry->userId));
            if (twsEnv.syncUser[pEntry->userId].sync_info_rsp_received_handler)
            {
                twsEnv.syncUser[pEntry->userId].sync_info_rsp_received_handler(
                    pEntry->info, pEntry->infoLen, pEntry->continueInfo);
            }

            contentOffset += (pEntry->infoLen+OFFSETOF(TWS_SYNC_ENTRY_T, info));
        }
    }

    LOG_D("[%s]---", __func__);
}

void app_ibrt_middleware_sync_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s]+++", __func__);

    TWS_SYNC_DATA_T *pInfo = ( TWS_SYNC_DATA_T * )p_buff;

    if (!app_ibrt_middleware_sync_info_check_data_validity(pInfo, length, rsp_seq))
    {
        return;
    }

    uint16_t contentOffset = 0;
    while (contentOffset < pInfo->totalLen)
    {
        TWS_SYNC_ENTRY_T* pEntry = (TWS_SYNC_ENTRY_T *)&(pInfo->content[contentOffset]);
        if (!(app_ibrt_middleware_sync_info_check_entry_validity(pEntry, rsp_seq)))
        {
            return;
        }
        else
        {
            LOG_I("user:%s", tws_sync_user2str(pEntry->userId));
            if (twsEnv.syncUser[pEntry->userId].sync_info_rsp_timeout_handler)
            {
                twsEnv.syncUser[pEntry->userId].sync_info_rsp_timeout_handler(
                    pEntry->info, pEntry->infoLen,  pEntry->continueInfo);
            }

            contentOffset += (pEntry->infoLen+OFFSETOF(TWS_SYNC_ENTRY_T, info));
        }
    }

    LOG_D("[%s]---", __func__);
}

/* definition of the application layer ibrt API */
void bts_tws_conn_register_tws_sync_user(TWS_SYNC_USER_E id, TWS_SYNC_USER_T *user)
{
    memcpy(&twsEnv.syncUser[id], user, sizeof(TWS_SYNC_USER_T));
}

void app_ibrt_middleware_deregister_sync_user(TWS_SYNC_USER_E id)
{
    memset(&twsEnv.syncUser[id], 0, sizeof(TWS_SYNC_USER_T));
}

void bts_ibrt_init_tws_env_info(void)
{
    // reset the environment
    memset(&twsEnv, 0, sizeof(twsEnv));
    // init the tws sync buffer mutex
    if (NULL == twsSyncBufMutexId)
    {
        twsSyncBufMutexId = osMutexCreate(osMutex(twsSyncBufMutex));
    }
}


static void bts_ibrt_conn_sync_fill_info_handler(TWS_SYNC_USER_E id, bool isResponse, uint16_t rspSeq)
{
    TWS_SYNC_INFO_PREPARE_FUNC_T prepareHandler = NULL;
    TWS_SYNC_ENTRY_T entry;
    uint16_t leftLen = 0;
    uint16_t totalLen = 0;
    uint16_t expectLen = 0;
    uint16_t currentLen = 0;
    TWS_SYNC_FILL_RET_E ret = TWS_SYNC_NO_DATA_FILLED;

    LOG_I("[sync_fill_info_handler isRsp %d] user:%s", isResponse, tws_sync_user2str(id));

    osMutexWait(twsSyncBufMutexId, osWaitForever);
    if (!isResponse)
    {
        prepareHandler = twsEnv.syncUser[id].sync_info_prepare_handler;
    }
    else
    {
        prepareHandler = twsEnv.syncUser[id].sync_info_prepare_rsp_handler;
    }

    if (!prepareHandler)
    {
        LOG_D("prepare handler is null");
        osMutexRelease(twsSyncBufMutexId);
        goto exit;
    }

    do {
        prepareHandler(entry.info, &totalLen, &currentLen, expectLen);

        if (currentLen)
        {
            if (!expectLen)
            {
                entry.continueInfo = false;
                leftLen = totalLen - currentLen;
            }
            else
            {
                entry.continueInfo = true;
                leftLen = 0;
            }

            uint16_t validEntryLen = OFFSETOF(TWS_SYNC_ENTRY_T, info) + currentLen;
            // Send the previous stored data, If the length of the current sync data
            // plus the new data length exceeds the maximum value of a packet
            uint16_t totalSyncDataLen = validEntryLen + OFFSETOF(TWS_SYNC_DATA_T, content) + twsEnv.sync_data.totalLen;

            if ((totalSyncDataLen <= sizeof(TWS_SYNC_DATA_T)) || leftLen)
            {
                entry.userId = id;
                entry.infoLen = currentLen;
                memcpy(&twsEnv.sync_data.content[twsEnv.sync_data.totalLen],
                    (uint8_t *)&entry, validEntryLen);

                LOG_I("sync_fill_info_handler, total: %d + %d, leftLen:%d",
                        twsEnv.sync_data.totalLen, validEntryLen, leftLen);

                twsEnv.sync_data.totalLen += validEntryLen;
                if (leftLen)
                {
                    ret = TWS_SYNC_BUF_SEGMENTED;
                    expectLen = leftLen;
                }
                else
                {
                    ret = TWS_SYNC_CONTINUE_FILLING;
                }
            }
            else
            {
                ret = TWS_SYNC_BUF_FULL;
            }
        }

        if ((TWS_SYNC_BUF_FULL == ret) || (TWS_SYNC_BUF_SEGMENTED == ret))
        {
            if (!isResponse)
            {
                bts_tws_conn_flush_user_sync_tws_info();
            }
            else
            {
                app_ibrt_middleware_flush_rsp_info(rspSeq);
            }
        }
    } while(leftLen);

exit:
    osMutexRelease(twsSyncBufMutexId);
    LOG_D("[%s]---", __func__);
}

void bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_E id)
{
#if (BLE_AUDIO_ENABLED == 1)
    if(id == TWS_SYNC_USER_BLE_INFO)
    {
        return;
    }
#endif

    bts_ibrt_conn_sync_fill_info_handler(id, false, 0);
}

void app_ibrt_middleware_sync_info_received_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("[%s]+++", __func__);

    TWS_SYNC_DATA_T *pInfo = (TWS_SYNC_DATA_T *)p_buff;

    if (!app_ibrt_middleware_sync_info_check_data_validity(pInfo, length, rsp_seq))
    {
        return;
    }

    bts_tws_conn_prepare_user_sync_tws_info();

    uint16_t contentOffset = 0;
    while (contentOffset < pInfo->totalLen)
    {
        TWS_SYNC_ENTRY_T* pEntry = (TWS_SYNC_ENTRY_T *)&(pInfo->content[contentOffset]);
        if (!(app_ibrt_middleware_sync_info_check_entry_validity(pEntry, rsp_seq)))
        {
            return;
        }
        else
        {
            LOG_I("user:%s, isContinue:%d", tws_sync_user2str(pEntry->userId), pEntry->continueInfo);
            if (twsEnv.syncUser[pEntry->userId].sync_info_received_handler)
            {
                twsEnv.syncUser[pEntry->userId].sync_info_received_handler(
                    pEntry->info, pEntry->infoLen, pEntry->continueInfo);
            }
            if (!pEntry->continueInfo) {
                bts_ibrt_conn_sync_fill_info_handler(pEntry->userId, true, rsp_seq);
            }
            contentOffset += (pEntry->infoLen+OFFSETOF(TWS_SYNC_ENTRY_T, info));
        }
    }

    // flush pending response
    app_ibrt_middleware_flush_rsp_info(rsp_seq);

    LOG_D("[%s]---", __func__);
}

void bts_tws_conn_send_share_info_complete_evt(void)
{
    app_tws_ibrt_tws_sm_send_msg(EVT_SHARE_INFO_COMPLETED,IBRT_UI_NO_ERROR);
}

bool bts_tws_conn_get_ui_master_on_tws_disconnected_config(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return p_tws_ctrl->config.is_changed_to_ui_master_on_tws_disconnected;
}

void app_tws_conn_update_config(bts_tws_config_t *config)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    p_tws_ctrl->config.is_changed_to_ui_master_on_tws_disconnected = config->is_changed_to_ui_master_on_tws_disconnected;

}

const char* bts_tws_conn_uirole2str(bt_ui_role_t uiRole)
{
#define CASE_UI_ROLE(uiRole)  \
    case uiRole:        \
        return "[" #uiRole "]";
#define CASE_INVALID_UI_ROLE()  \
    default:      \
        return "[INVALID]";

    switch (uiRole)
    {
        CASE_UI_ROLE(BT_IBRT_MASTER)
        CASE_UI_ROLE(BT_IBRT_SLAVE)
        CASE_UI_ROLE(BT_IBRT_UNKNOWN)
        CASE_INVALID_UI_ROLE()
    }
}

WEAK void bts_tws_conn_set_ui_role(bt_ui_role_t ui_role)
{
    bool isUIRoleUpdated = false;
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if (bts_tws_conn_get_ui_master_on_tws_disconnected_config())
    {
        if (BT_IBRT_UNKNOWN == ui_role)
        {
            bt_ui_role_t chosenRole;
            chosenRole = (bt_ui_role_t)(p_tws_ctrl->nv_role);
            LOG_I("TWS UI Role: %s -> %s",
                        bts_tws_conn_uirole2str(p_tws_ctrl->current_ui_role),
                        bts_tws_conn_uirole2str(chosenRole));
            if (p_tws_ctrl->current_ui_role != chosenRole)
            {
                isUIRoleUpdated = true;
                p_tws_ctrl->current_ui_role = chosenRole;
            }
        }
        else if (p_tws_ctrl->current_ui_role != ui_role)
        {
            LOG_I("TWS UI Role: %s -> %s",
                bts_tws_conn_uirole2str(p_tws_ctrl->current_ui_role),
                bts_tws_conn_uirole2str(ui_role));
            isUIRoleUpdated = true;
            p_tws_ctrl->current_ui_role = ui_role;
        }
    }
    else
    {
        if (p_tws_ctrl->current_ui_role != ui_role)
        {
            LOG_I("TWS UI Role: %s -> %s",
                bts_tws_conn_uirole2str(p_tws_ctrl->current_ui_role),
                bts_tws_conn_uirole2str(ui_role));
            p_tws_ctrl->current_ui_role = ui_role;
            isUIRoleUpdated = true;
        }
    }

    if (isUIRoleUpdated)
    {
#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
        bt_svc_tws_ble_switch_role_change(p_tws_ctrl->current_ui_role);
#endif
        if (p_tws_ctrl->apps_cbs && p_tws_ctrl->apps_cbs->ui_role_updated)
        {
            p_tws_ctrl->apps_cbs->ui_role_updated(p_tws_ctrl->current_ui_role);
        }
        btservice_to_audio_sco_chain_set_master_role(p_tws_ctrl->current_ui_role != BT_IBRT_SLAVE);
#ifdef __IAG_BLE_INCLUDE__
        bes_ble_roleswitch_complete(p_tws_ctrl->current_ui_role);
#endif
    }
}

WEAK bt_ui_role_t bts_tws_conn_get_ui_role(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if (btservice_cfg.ux_glasses_project_support)
    {
        return p_tws_ctrl->nv_role;
    }

    if (bts_tws_conn_get_ui_master_on_tws_disconnected_config())
    {
        if (BT_IBRT_UNKNOWN == p_tws_ctrl->current_ui_role)
        {
            p_tws_ctrl->current_ui_role = (bt_ui_role_t)(p_tws_ctrl->nv_role);
        }
        else
        {
            // if tws is disconnected, the bud always acts as UI master
            if (!bts_tws_conn_is_tws_link_connected())
            {
                return BT_IBRT_MASTER;
            }
        }
    }
    return p_tws_ctrl->current_ui_role;
}

bool app_ibrt_conn_get_tws_use_same_addr_enable()
{
    return true;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_use_the_same_bd_addr
 Description  : set bd_addr with nv_master's addr
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/13
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_use_the_same_bd_addr(void)
{
    if (app_ibrt_conn_get_tws_use_same_addr_enable())
    {
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

        if (p_tws_ctrl->nv_role == BT_IBRT_MASTER)
        {
            memcpy(p_tws_ctrl->peer_addr.address, p_tws_ctrl->local_addr.address, BD_ADDR_LEN);
            btif_me_set_bt_address(p_tws_ctrl->local_addr.address);
        }
        else if (p_tws_ctrl->nv_role == BT_IBRT_SLAVE)
        {
            memcpy(p_tws_ctrl->local_addr.address, p_tws_ctrl->peer_addr.address, BD_ADDR_LEN);
            btif_me_set_bt_address(p_tws_ctrl->local_addr.address);
        }
        else
        {
            LOG_D("%s nv_role=%x", __func__, p_tws_ctrl->nv_role);
        }
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_reset_bdaddr_to_nv_original
 Description  : set bdaddr to local bdaddr
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_reset_bdaddr_to_nv_original(void)
{
    if (!app_ibrt_conn_get_tws_use_same_addr_enable())
    {
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

        if (p_tws_ctrl->nv_role == BT_IBRT_SLAVE)
        {
            btif_me_set_bt_address(p_tws_ctrl->local_addr.address);
        }
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_set_bdaddr_to_nv_master
 Description  : set bdaddr to nv master to connect to mobile
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_set_bdaddr_to_nv_master(void)
{
    if (!app_ibrt_conn_get_tws_use_same_addr_enable())
    {
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

        if (p_tws_ctrl->nv_role == BT_IBRT_SLAVE)
        {
            btif_me_set_bt_address(p_tws_ctrl->peer_addr.address);
        }
    }
}

ibrt_status_t bts_tws_conn_disconnect_acl_link(void)
{
    ibrt_status_t result = IBRT_STATUS_SUCCESS;

    if (BTIF_BCR_UNKNOWN == bts_tws_conn_get_tws_acl_bt_role())
    {
        result = IBRT_STATUS_ERROR_INVALID_PARAMETERS;
    }
    else
    {
        app_tws_ibrt_tws_sm_send_msg(SIG_TWS_DISCONNECT);
    }

    return result;
}

void bts_tws_conn_connected_sync_user_info(void)
{
    if ((BT_IBRT_MASTER == bts_tws_conn_get_ui_role()))
    {
        bts_tws_conn_prepare_user_sync_tws_info();
        // inform peer to update the common info
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_OTA);
        // bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_AI_CONNECTION);
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_GFPS_INFO);
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_AI_INFO);
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_AI_MANAGER);
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_DIP);
#if BLE_AUDIO_ENABLED
        bts_tws_conn_user_sync_tws_info(TWS_SYNC_USER_LE_AUDIO);
#endif
        bts_tws_conn_flush_user_sync_tws_info();
    }

    LOG_I("[%s]---", __func__);
}
