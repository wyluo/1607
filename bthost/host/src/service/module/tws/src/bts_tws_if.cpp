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
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "app_media_player.h"
#include "bthost_logger.h"
#include "app_ibrt_configure.h"
#include "bts_ibrt_conn.h"
#include "bts_bt_conn.h"
#include "app_ai_if.h"
#include "besux_cfg.h"
#include "hal_bootmode.h"
#include "factory_section.h"
#include "nvrecord_env.h"

typedef bool (*bts_sniff_params_callback_t)(btif_sniff_info_t *sniff_info);

void bts_tws_if_reg_disallow_role_switch_callback(bool (*cb)(void))
{
    bts_tws_get_ctrl()->role_switch_disallow = cb;
}

bool bts_tws_if_is_tws_addr(const uint8_t* pBdAddr)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if (!memcmp(pBdAddr, p_tws_ctrl->local_addr.address, BTIF_BD_ADDR_SIZE) ||
        !memcmp(pBdAddr, p_tws_ctrl->peer_addr.address, BTIF_BD_ADDR_SIZE))
    {
        return true;
    }
    else
    {
        return false;
    }
}

btif_connection_role_t bts_tws_if_get_tws_link_bt_role(void)
{
    return bts_tws_conn_get_tws_acl_bt_role();
}

bool bts_tws_if_is_nv_master(void)
{
    return (bts_tws_get_ctrl()->nv_role== BT_IBRT_MASTER);
}

static bts_sniff_params_callback_t g_tws_config_callback = NULL;

void bts_tws_register_sniff_params_callback(bts_sniff_params_callback_t callback)
{
    g_tws_config_callback = callback;
}

bt_status_t bts_tws_if_bt_link_enter_sniff_mode(btif_sniff_info_t *info)
{
    if (bts_tws_if_is_tws_link_connected())
    {
        if (g_tws_config_callback)
        {
            g_tws_config_callback(info);
        }
        bes_bt_me_acl_start_sniff(bts_tws_if_get_tws_acl_handle(),info);
        return BT_STS_SUCCESS;
    }
    else
    {
        return BT_STS_FAILED;
    }
}
/*****************************************************************************
 Prototype    : bts_tws_exit_sniff_mode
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
bt_status_t bts_tws_if_tws_link_exit_sniff_mode(void)
{
    if (bts_tws_conn_is_tws_link_connected())
    {
        bes_bt_me_acl_stop_sniff(bts_tws_conn_get_tws_acl_handle());
        return BT_STS_SUCCESS;
    }
    else
    {
        return BT_STS_FAILED;
    }
}

void bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_E user, bool enable)
{
    bts_tws_conn_request_modify_tws_bandwidth(user, enable);
}

uint32_t bts_tws_if_get_mtu_size(void)
{
    return bts_tws_ctrl_get_mtu_size();
}

ibrt_status_t bts_tws_if_connect_acl_link(uint32_t timeout, uint32_t time_to_next_page)
{
    app_tws_ibrt_tws_sm_send_msg(SIG_TWS_CONNECT,IBRT_TWS_INITIATE_BY_CONNECT, timeout, time_to_next_page);
    return IBRT_STATUS_SUCCESS;
}

ibrt_status_t bts_tws_if_disconnect_acl_link()
{
    return bts_tws_conn_disconnect_acl_link();
}

bool bts_tws_if_is_tws_link_connecting(void)
{
    return bts_tws_sm_is_connecting();
}

bool bts_tws_if_is_besaud_connnected(void)
{
    return bts_tws_conn_is_besaud_connnected();
}

bool bts_tws_if_is_tws_link_connected(void)
{
    return bts_tws_conn_is_tws_link_connected();
}

uint16_t bts_tws_if_get_tws_acl_handle(void)
{
    return bts_tws_get_ctrl()->tws_conhandle;
}

void bts_tws_if_set_local_side(bt_location_t side)
{
    bts_ibrt_conn_set_side(side);
}

bool bts_tws_if_is_local_left_side(void)
{
    return (bts_ibrt_conn_get_side() == BT_LOCATION_LEFT);
}

bool bts_tws_if_is_local_right_side(void)
{
    return (bts_ibrt_conn_get_side() == BT_LOCATION_RIGHT);
}

void bts_tws_if_switch_prepare_done(IBRT_ROLE_SWITCH_USER_E user, uint32_t role)
{
    app_bt_start_custom_function_in_bt_thread(user,
            role,
            (uint32_t)bts_tws_conn_switch_prepare_done);
}

void bts_tws_if_flush_user_sync_tws_info(void)
{
    bts_tws_conn_flush_user_sync_tws_info();
}

void bts_tws_if_prepare_user_sync_tws_info(void)
{
    bts_tws_conn_prepare_user_sync_tws_info();
}

void bts_tws_if_user_sync_tws_info(TWS_SYNC_USER_E id)
{
    bts_tws_conn_user_sync_tws_info(id);
}

/* definition of the application layer ibrt API */
void bts_tws_if_register_tws_sync_user(TWS_SYNC_USER_E id, TWS_SYNC_USER_T *user)
{
    bts_tws_conn_register_tws_sync_user(id, user);
}

void bts_tws_if_send_user_action(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_conn_send_user_action_v2(p_buff, length);
}

const char* bts_core_uirole2str(bt_ui_role_t uiRole)
{
    return  bts_tws_conn_uirole2str(uiRole);
}

void bts_core_set_ui_role(bt_ui_role_t ui_role)
{
    bts_tws_conn_set_ui_role(ui_role);
}

bt_ui_role_t bts_core_get_ui_role(void)
{
    return bts_tws_conn_get_ui_role();
}

void bts_tws_if_register_apps_cbs(const bts_tws_to_apps_cbs_t *cb)
{
    bts_tws_conn_register_apps_cbs(cb);
}

bool bts_tws_if_ui_master()
{
    return (BT_IBRT_MASTER == bts_tws_conn_get_ui_role());
}

bool bts_tws_if_ui_slave(void)
{
    return (BT_IBRT_SLAVE == bts_tws_conn_get_ui_role());
}

uint8_t bts_get_ui_role(void)
{
    return bts_tws_conn_get_ui_role();
}

bool bts_ui_role_is_slave(void)
{
    return (BT_IBRT_SLAVE == bts_tws_conn_get_ui_role());
}

uint8_t bts_tws_if_get_tws_link_mode(void)
{
    return bts_tws_get_ctrl()->tws_mode;
}

uint8_t *bts_tws_if_get_local_addr(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return (uint8_t *)&p_tws_ctrl->local_addr.address;
}

uint8_t *bts_tws_if_get_peer_addr(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return (uint8_t *)&p_tws_ctrl->peer_addr.address;
}

uint8_t bts_tws_if_get_nv_role(void)
{
    return bts_tws_get_ctrl()->nv_role;
}

void bts_tws_if_update_nv_role(uint8_t role)
{
     bts_tws_get_ctrl()->nv_role = role;
}

bool bts_tws_if_is_search_ui(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return p_tws_ctrl->is_ibrt_search_ui;
}

bool bts_tws_if_get_init_done_state(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return p_tws_ctrl->init_done;
}

uint16_t bts_tws_if_get_acl_interval(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    return p_tws_ctrl->acl_interval;
}

static void  bts_tws_if_big_little_switch(uint8_t *in, uint8_t *out, uint8_t len)
{
    for (int i = 0; i < len; i++)
    {
        out[i] = in[len - i - 1];
    }
}

void bts_tws_if_update_tws_pairing_info(bt_ibrt_role_t role, uint8_t* peerAddr)
{
    bt_bdaddr_t tmpBtAddr;
    bts_tws_if_big_little_switch(peerAddr, tmpBtAddr.address, 6);
    peerAddr = tmpBtAddr.address;

    struct nvrecord_env_t *nvrecord_env;
    nv_record_env_get(&nvrecord_env);
    memset((uint8_t *)&(nvrecord_env->ibrt_mode), 0xFF, sizeof(nvrecord_env->ibrt_mode));
    nv_record_env_set(nvrecord_env);

    bt_bdaddr_t local_addr;
    factory_section_original_btaddr_get(local_addr.address);
    bool isRightMasterSidePolicy = true;
    if (btservice_cfg.ux_set_right_is_master)
    {
        isRightMasterSidePolicy = true;
    }
    else
    {
        isRightMasterSidePolicy = false;
    }

    if (BT_IBRT_MASTER == role)
    {
        app_tws_ibrt_reconfig_role(role, local_addr.address,
            peerAddr, isRightMasterSidePolicy);
    }
    else if (BT_IBRT_SLAVE == role)
    {
        app_tws_ibrt_reconfig_role(role, peerAddr,
            local_addr.address, isRightMasterSidePolicy);
    }
    else
    {
        LOG_D("API %s doesn't accept unknown tws role", __FUNCTION__);
    }

    nv_record_flash_flush();

    hal_sw_bootmode_set(HAL_SW_BOOTMODE_CUSTOM_OP2_AFTER_REBOOT);
}

void bts_tws_if_add_cmd_table(app_tws_cmd_user_e user, uint8_t cmd_number, const bt_tws_cmd_instance_t *cmd_table)
{
    bts_tws_add_cmd_table(user, cmd_number, cmd_table);
}

bool bts_tws_if_send_cmd_without_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    return app_ibrt_send_cmd_without_rsp(cmdcode, p_buff, length);
}

void bts_tws_if_send_cmd_with_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(cmdcode, p_buff, length);
}
