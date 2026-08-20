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
#if defined(BT_SVC_MODULE_BT_ENABLED)
#include "app_bt.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_channel.h"
#include "besux_cfg.h"
#include "factory_section.h"
#include "a2dp_decoder.h"
#include "nvrecord_env.h"
#include "hal_bootmode.h"
#include "app_ibrt_configure.h"
#include "bt_drv_interface.h"
#include "bthost_logger.h"
#include "app_utils.h"
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_tws_conn_sm.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_callback_handler.h"
#include "bts_tws_role_switch_ble.h"
#endif

#if defined(BLE_AUDIO_ENABLED)
#include "bes_aob_api.h"
#endif

// #ifdef SASS_ENABLED
// #include "gfps_sass.h"
// #endif

static app_ibrt_conn_t ibrt_conn_ctx;

const char * const g_log_error_type_str[] =
{
    "PEER_SM_RUNNING_TIMEOUT",
    "TWS_NO_03",
    "MOBILE_NO_03",
    "TWS_NO_05",
    "MOBILE_NO_05",
    "CONTROLLER_DEAD",
    "RX_SEQ_ERROR",
    "MOBILE_ENCRYP_ERROR",
    "BESAUD_CONNECT_ERROR",
};

static btif_access_mode_info_t ibrt_access_mode_info =
{
    BTIF_BT_DEFAULT_INQ_SCAN_INTERVAL,
    BTIF_BT_DEFAULT_INQ_SCAN_WINDOW,
    BTIF_BT_DEFAULT_PAGE_SCAN_INTERVAL,
    BTIF_BT_DEFAULT_PAGE_SCAN_WINDOW
};

app_ibrt_conn_t* app_ibrt_get_conn_ctx()
{
    return &ibrt_conn_ctx;
}

ibrt_conn_config_t* app_ibrt_conn_get_config()
{
    return &ibrt_conn_ctx.config;
}

uint8_t app_ibrt_conn_support_max_mobile_dev()
{
    return app_tws_ibrt_support_max_remote_link();
}

uint8_t app_ibrt_conn_get_custom_support_max_dev()
{
    return app_tws_ibrt_get_custom_support_max_dev();
}

ibrt_core_param_t* app_tws_ibrt_get_custom_config()
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    return &p_ibrt_ctrl->custom_config;
}

void app_ibrt_conn_set_freeman_enable(void)
{
    app_tws_ibrt_get_custom_config()->freeman_enable = true;
}

void app_ibrt_conn_clear_freeman_enable(void)
{
    app_tws_ibrt_get_custom_config()->freeman_enable = false;
}

void app_ibrt_conn_reg_cmd_handler_cbs(const app_ibrt_cmd_ui_handler_cb *cbs)
{
    app_ibrt_get_conn_ctx()->ibrt_cmd_handler_cbs = cbs;
}

WEAK bool bts_core_is_freeman_mode(void)
{
    return app_tws_ibrt_get_custom_config()->freeman_enable;
}

const app_ibrt_cmd_ui_handler_cb* app_ibrt_conn_get_cmd_handler_cbs()
{
    app_ibrt_conn_t* p_ibrt_conn_ctx = app_ibrt_get_conn_ctx();

    return p_ibrt_conn_ctx->ibrt_cmd_handler_cbs;
}

void app_ibrt_conn_ble_switch_done_cb(void)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_conn_role_changed(NULL, IBRT_CONN_ROLE_SWAP_LE_DONE, BT_IBRT_UNKNOWN);
#endif
}


/*****************************************************************************
 * BELOW CODE IS FOR RAW UI 2020/2/3
*****************************************************************************/
void app_tws_ibrt_reconfig_role(uint32_t role, const uint8_t *pMasterAddr,
                        const uint8_t *pSlaveAddr, bool isRightMasterSidePolicy)
{
    // update ibrt control data structure
    bt_bdaddr_t peer_addr;
    bt_bdaddr_t local_addr;
    struct nvrecord_env_t *nvrecord_env;
    //bool isConfigurationAllow = false;

    factory_section_original_btaddr_get(local_addr.address);
    if ((role == BT_IBRT_MASTER)
            && (!memcmp(local_addr.address, pMasterAddr, BD_ADDR_LEN)))
    {
        memcpy(peer_addr.address, pMasterAddr, BD_ADDR_LEN);
        //isConfigurationAllow = true;
    }
    else if ((role == BT_IBRT_SLAVE)
            && (!memcmp(local_addr.address, pSlaveAddr, BD_ADDR_LEN)))
    {
        memcpy(peer_addr.address, pMasterAddr, BD_ADDR_LEN);
        //isConfigurationAllow = true;
    }
    else
    {
        //isConfigurationAllow = false;
        LOG_D("Configured bt addr mis-matches local addr!");
        return;
    }

    //bool isNeedUpdateNv = true;
    nv_record_env_get(&nvrecord_env);
    if ((role == nv_record_get_ibrt_mode()) &&
        (!memcmp(peer_addr.address,
        nv_record_get_ibrt_peer_addr(), BD_ADDR_LEN)))
    {
        //isNeedUpdateNv = false;
        LOG_D("Nv ibrt info doesn't need to be updated.");
    }
    else
    {
        //isNeedUpdateNv = true;
        nv_record_update_ibrt_info(role, &peer_addr);
    }
    uint32_t audio_chnl_sel = BT_AUDIO_CHANNEL_SELECT_LRMERGE;
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (isRightMasterSidePolicy)
    {
        if (BT_IBRT_MASTER == role)
        {
            audio_chnl_sel = BT_AUDIO_CHANNEL_SELECT_RCHNL;
            bts_ibrt_conn_set_side(BT_LOCATION_RIGHT);
        }
        else if (BT_IBRT_SLAVE == role)
        {
            audio_chnl_sel = BT_AUDIO_CHANNEL_SELECT_LCHNL;
            bts_ibrt_conn_set_side(BT_LOCATION_LEFT);
        }
    }
    else
    {
        if (BT_IBRT_SLAVE == role)
        {
            audio_chnl_sel = BT_AUDIO_CHANNEL_SELECT_RCHNL;
            bts_ibrt_conn_set_side(BT_LOCATION_RIGHT);
        }
        else if (BT_IBRT_MASTER == role)
        {
            audio_chnl_sel = BT_AUDIO_CHANNEL_SELECT_LCHNL;
            bts_ibrt_conn_set_side(BT_LOCATION_LEFT);
        }
    }

    LOG_I("reconfig role %d, peer addr:", role);
    DUMP8_D(peer_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
    // udpate nv role and peer_addr
    p_tws_ctrl->nv_role = role;
    memcpy(p_tws_ctrl->peer_addr.address, peer_addr.address, BD_ADDR_LEN);
#endif
    bts_bt_if_update_audio_chnl_sel(audio_chnl_sel);
    bts_core_set_ui_role(role);
}

void app_tws_ibrt_reconfig_audio_chnl(bt_audio_channel_select_t ch)
{
    if (ch == BT_AUDIO_CHANNEL_SELECT_LCHNL) {
        bts_bt_if_update_audio_chnl_sel(BT_AUDIO_CHANNEL_SELECT_LCHNL);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        bts_ibrt_conn_set_side(BT_LOCATION_LEFT);
#endif
        btservice_to_audio_stream_set_channel_select(BT_AUDIO_CHANNEL_SELECT_LCHNL);
    }
    if (ch == BT_AUDIO_CHANNEL_SELECT_RCHNL) {
        bts_bt_if_update_audio_chnl_sel(BT_AUDIO_CHANNEL_SELECT_RCHNL);
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
        bts_ibrt_conn_set_side(BT_LOCATION_RIGHT);
#endif
        btservice_to_audio_stream_set_channel_select(BT_AUDIO_CHANNEL_SELECT_RCHNL);
    }
}

ibrt_status_t app_ibrt_conn_set_discoverable_connectable(bool disc_enable, bool conn_enable)
{
    btif_accessible_mode_t mode = BTIF_BAM_NOT_ACCESSIBLE;

    if (disc_enable)
    {
        mode |= BTIF_BAM_DISCOVERABLE_ONLY;
    }
    else
    {
        mode &= ~BTIF_BAM_DISCOVERABLE_ONLY;
    }

    if (conn_enable)
    {
        mode |= BTIF_BAM_CONNECTABLE_ONLY;
    }
    else
    {
        mode &= ~BTIF_BAM_CONNECTABLE_ONLY;
    }

    /*
     * security function to handle write scan enable
     *   queue sequencely to send 0x0C1A hci command
     */
    if (app_bt_set_access_mode(mode) == BT_STS_SUCCESS)
    {
        return IBRT_STATUS_SUCCESS;
    }
    else
    {
        return IBRT_STATUS_ERROR_UNEXPECTED_VALUE;
    }
}

void app_ibrt_conn_dump_ibrt_info()
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    POSSIBLY_UNUSED bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
#endif
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t* p_mobile_sm = NULL;
    uint8_t idx = 0;

    LOG_I("******* IBRT INFOMATION START*******");
    LOG_I("freeman mode = %d",bts_core_is_freeman_mode());
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    LOG_I("NV ROLE=%d,current role=%s",p_tws_ctrl->nv_role, app_bt_get_device_current_roles());
    LOG_I("LOCAL ADDR:");
    DUMP8_I(p_tws_ctrl->local_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
    LOG_I("PEER ADDR:");
    DUMP8_I(p_tws_ctrl->peer_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
#endif
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    LOG_I("tws connected = %d",bts_tws_if_is_tws_link_connected());
    LOG_I("tws conn hanlde = 0x%x",p_tws_ctrl->tws_conhandle);
    LOG_I("bes audio connected = %d",bts_tws_channel_is_connected());
#endif
    LOG_I("Mobile connection count = %d",bts_bt_conn_get_dev_acl_connected_count());

    for (idx = 0; idx < support_max_remote_link; idx++)
    {
        p_mobile_sm = &p_bt_conn_ctrl->mobile_sm_array[idx];
        if (p_mobile_sm->used)
        {
            LOG_I("mobile Addr:");
            DUMP8_I(p_mobile_sm->current_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
            LOG_I("mobile handle = 0x%x",p_mobile_sm->mobile_dev_info.mobile_conhandle);
            LOG_I("mobile constate = 0x%08x_%08x", (uint32_t)(p_mobile_sm->mobile_dev_info.mobile_constate>>32),
                    (uint32_t)(p_mobile_sm->mobile_dev_info.mobile_constate&0xFFFFFFFF));
            LOG_I("ibrt handle = 0x%x",p_mobile_sm->mobile_dev_info.ibrt_conhandle);
            LOG_I("ibrt constate = 0x%08x_%08x", (uint32_t)(p_mobile_sm->mobile_dev_info.ibrt_constate>>32),
                    (uint32_t)(p_mobile_sm->mobile_dev_info.ibrt_constate&0xFFFFFFFF));
        }
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bts_ibrt_conn_dump_info();
#endif
    LOG_I("******* IBRT INFOMATION END*******");
}

extern "C" void hal_sw_bootmode_set(uint32_t bm);
extern "C" void hal_cmu_sys_reboot(void);
void app_ibrt_ui_reboot_sdk(void)
{
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT|HAL_SW_BOOTMODE_REBOOT_FROM_CRASH);
    hal_cmu_sys_reboot();
}

/*****************************************************************************
 Prototype    : app_ibrt_conn_host_error_handler
 Description  :
 Input        : ibrt_controller_error_type error_type
 Output       : none
 Return Value : none
 Calls        :
 Called By    :

 History        :
 Date         : 2019/10/06
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static void app_ibrt_conn_host_error_handler(ibrt_controller_error_type error_type,const bt_bdaddr_t* mobile_addr = NULL)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
#endif
    //app_ibrt_conn_t* p_ibrt_raw_ui = app_ibrt_get_conn_ctx();

    switch (error_type)
    {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
        case IBRT_CONTROLLER_TWS_NO_03:
            btif_me_fake_tws_connect(BTIF_BEC_PAGE_TIMEOUT, &(p_tws_ctrl->peer_addr));
            break;

        case IBRT_TWS_BESAUD_CONNECT_ERROR:
            if (bts_tws_if_is_tws_link_connected())
            {
                bts_bt_sink_conn_disconnect_connection(bes_bt_get_remote_dev_by_handle(p_tws_ctrl->tws_conhandle));
            }
            break;
#endif
        case IBRT_MOBILE_ENCRYP_ERROR:
        {
            bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
            if (bt_host_cfg->mark_some_code_for_fuzz_test)
            {
                break; // fuzz test device may dont set enc for the mobile link
            }
            if (bts_bt_conn_dev_acl_link_connected(mobile_addr))
            {
                btif_me_force_disconnect_link_with_reason(app_ibrt_conn_get_dev_acl_handle(mobile_addr),\
                        BTIF_BEC_LOW_RESOURCES, TRUE);
            }
        } break;

        default:
            break;
    }
}

void app_ibrt_conn_controller_error_handler(
    ibrt_controller_error_type error_type,
    bool reset_controler,
    const bt_bdaddr_t* mobile_addr)
{
    LOG_I("ibrt_core:!!!ATTENTION!!! error handling function, error=%s", \
          g_log_error_type_str[error_type]);
    if (reset_controler)
    {
        //app_ibrt_ui_reboot_sdk();
        RUNTIME_ASSERT(0, "sm timeout! error handling can not help!!");
        //btif_me_reset_bt_controller();
    }
    else
    {
        app_ibrt_conn_host_error_handler(error_type,mobile_addr);
    }
}

ibrt_status_t app_ibrt_conn_iscan_setting(uint16_t scan_window_slots, uint16_t scan_interval_slots)
{
    ibrt_access_mode_info.inqWindow = scan_window_slots;
    ibrt_access_mode_info.inqInterval = scan_interval_slots;
    btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_INQ_SCAN_ACTIVITY, scan_interval_slots, scan_window_slots);
    return IBRT_STATUS_SUCCESS;
}

ibrt_status_t app_ibrt_conn_pscan_setting(uint16_t scan_window_slots, uint16_t scan_interval_slots)
{
    ibrt_access_mode_info.pageWindow = scan_window_slots;
    ibrt_access_mode_info.pageInterval = scan_interval_slots;
    btif_me_write_scan_activity_specific(BTIF_HCC_WRITE_PAGE_SCAN_ACTIVITY, scan_interval_slots, scan_window_slots);
    return IBRT_STATUS_SUCCESS;
}

uint8_t app_ibrt_load_conn_default_config(void)
{
    ibrt_conn_config_t* raw_ui_config  = &app_ibrt_get_conn_ctx()->config;

    raw_ui_config->connect_no_03_timeout              = (IBRT_MOBILE_PAGE_TIMEOUT * BT_DEVICE_NUM + IBRT_TWS_PAGE_TIMEOUT)
                                                        * 5 / 8 // i.e. 0.625 ms
                                                        + 3000; // 3000: no more sense
    raw_ui_config->disconnect_no_05_timeout           = DISCONNECT_NO_05_TIMEOUT;

    return 0;
}

void app_ibrt_conn_init(void)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    uint8_t nv_role = bts_tws_get_ctrl()->nv_role;
#else
    uint8_t nv_role = 0;
#endif
    app_ibrt_load_conn_default_config();

    bts_core_set_ui_role((uint32_t)nv_role);
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_check_if_mobiles_use_same_interval
 Description  :check mobile devices if use the same sniff interval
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

bool app_tws_ibrt_check_if_mobiles_use_same_interval(ibrt_mobile_info_t * p_mobile_info)
{
    uint8_t ret = false;
    struct BT_DEVICE_T *curr_device = NULL;
    ibrt_mobile_info_t * tem_p_mobile_info = NULL;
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
        tem_p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(mobile_addr);
        if (tem_p_mobile_info != NULL && tem_p_mobile_info != p_mobile_info)
        {
            if(tem_p_mobile_info->mobile_mode == BTIF_BLM_SNIFF_MODE &&
               tem_p_mobile_info->sniff_interval == p_mobile_info->sniff_interval)
            {
                ret = true;
                break;
            }
        }
    }

    return ret;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_sniff_manager_callback
 Description  : sniffer handler callback for ibrt
 Input        : const btif_event_t *event
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/10/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_sniff_manager_callback(const btif_event_t *event)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
#endif
    uint8_t evt_type   = btif_me_get_callback_event_type(event);
    uint8_t error_code = btif_me_get_callback_event_err_code(event);
    btif_remote_device_t *p_remote_dev = NULL;
    bt_bdaddr_t* p_remote_addr = NULL;
    ibrt_mobile_info_t *p_mobile_info = NULL;
    ibrt_link_type_e link_type = NO_LINK_TYPE;
    btif_cmgr_handler_t    *cmgrHandler = NULL;
    ibrt_link_mode_e cur_mode;
    POSSIBLY_UNUSED uint8_t current_active_cons = bes_bt_get_active_cons();
    uint8_t device_id  = 0;
    uint16_t conn_handle = BT_INVALID_CONN_HANDLE;
    btif_sniff_timer_t timer_mgr = {0,};
    timer_mgr.updata_sniff_timer = true;
    timer_mgr.timeout = BTIF_CMGR_SNIFF_TIMER;

    switch (evt_type)
    {
        case BTIF_BTEVENT_LINK_CONNECT_CNF:// An outgoing ACL connection is up
        case BTIF_BTEVENT_LINK_CONNECT_IND://An incoming ACL connection is up
        case BTIF_BTEVENT_MODE_CHANGE:
        case BTIF_BTEVENT_ROLE_DISCOVERED:
        case BTIF_BTEVENT_LINK_DISCONNECT:
        case BTIF_BTEVENT_ACL_DATA_ACTIVE:
        case BTIF_BTEVENT_ACL_DATA_NOT_ACTIVE:
            break;
        default:
            //no need hook, set invalid evt_type
            return;
            break;
    }

    p_remote_dev = btif_me_get_callback_event_rem_dev(event);
    p_remote_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
    link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_addr);
    conn_handle = btif_me_get_acl_conn_handle(p_remote_addr);

    if (MOBILE_LINK == link_type)
    {
        p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_remote_addr);
        device_id = btif_me_get_device_id_from_rdev(p_remote_dev);
        if(device_id >= app_tws_ibrt_support_max_remote_link())
        {
            //sanity check
            LOG_D("ibrt_sniff_mgr:mobile device id=%x, error, please check", device_id);
            device_id = BT_DEVICE_NUM;
        }
    }

    switch (evt_type)
    {
        case BTIF_BTEVENT_LINK_CONNECT_CNF://An outgoing ACL connection is up
        case BTIF_BTEVENT_LINK_CONNECT_IND://An incoming ACL connection is up
            if (BTIF_BEC_NO_ERROR == error_code)
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                if (p_remote_dev && (TWS_LINK == link_type))
                {
                    btif_sniff_info_t sniffInfo;
                    sniffInfo.maxInterval = IBRT_TWS_SNIFF_MAX_INTERVAL;
                    sniffInfo.minInterval = IBRT_TWS_SNIFF_MIN_INTERVAL;
                    sniffInfo.attempt = BTIF_CMGR_SNIFF_ATTEMPT;
                    sniffInfo.timeout = IBRT_TWS_SNIFF_TIMEOUT;
                    p_tws_ctrl->tws_mode = IBRT_ACTIVE_MODE;

                    //Mobile link set sniff timer right now, buy TWS link set it after role discovery
                    btif_cmgr_set_sniff_info_by_handle(conn_handle, &sniffInfo);
                    cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                    if (cmgrHandler != NULL && MOBILE_LINK == link_type)
                    {
                        btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                    }
                }
                else
                {
                    LOG_D("ibrt_sniff_mgr:p_remote_dev is NULL, error at line=%d!", __LINE__);
                }
#endif
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                //exit sniff between tws, if necessary
                if ((MOBILE_LINK == link_type) && bts_bt_conn_dev_acl_link_connected(p_remote_addr) &&
                    bts_tws_if_is_tws_link_connected() &&
                    p_tws_ctrl->tws_mode == IBRT_SNIFF_MODE)
                {
                    bes_bt_me_acl_stop_sniff(p_tws_ctrl->tws_conhandle);
                }
#endif
            }
            break;
        case BTIF_BTEVENT_ROLE_DISCOVERED:
            if (bt_drv_is_support_hci_set_tws_link())
            {
                break;
            }
            if(p_remote_dev != NULL)
            {
                if(TWS_LINK == link_type &&  bts_tws_if_get_tws_link_bt_role() == BTIF_BCR_MASTER)
                {
                    //don not set sniff timer when mobile connected
                    if (current_active_cons > 1)
                    {
                        LOG_D("ibrt_sniff_mgr:mobile connected, do not set tws sniff timer!");
                        break;
                    }

                    cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                    if(cmgrHandler)
                    {
                        LOG_D("ibrt_sniff_mgr:BT master set tws sniff timer!");
                        timer_mgr.timeout = BTIF_CMGR_BT_MASTER_SNIFF_TIMER;
                        btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                    }
                }
            }
            else
            {
                LOG_D("ibrt_sniff_mgr:p_remote_dev is NULL, error at line=%d!", __LINE__);
            }
            break;
        case BTIF_BTEVENT_LINK_DISCONNECT:
            if (bt_drv_is_support_hci_set_tws_link())
            {
                break;
            }
            if(MOBILE_LINK == link_type && current_active_cons == 1)
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                bts_tws_restart_tws_sniff_timer();
#endif
            }
            break;
        case BTIF_BTEVENT_MODE_CHANGE:
        {
            cur_mode = btif_me_get_callback_event_mode_change_curMode(event);
            uint16_t interval_report = btif_me_get_callback_event_mode_change_interval(event);

            LOG_I("ibrt_sniff_mgr:mode change event, errCode=0x%0x curMode=0x%0x, interval=%d ", \
                  error_code,
                  cur_mode,
                  interval_report);

            if (MOBILE_LINK == link_type)
            {
                if(p_mobile_info == NULL)
                {
                    LOG_D("ibrt_sniff_mgr:unkown device mode changed,ignore!");
                    break;
                }
                LOG_D("ibrt_sniff_mgr:mobile mode change event link type=%d, mobile_mode=%d", \
                      link_type, p_mobile_info->mobile_mode);
            }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
            else
            {
                LOG_D("ibrt_sniff_mgr:tws previous mode=%d", p_tws_ctrl->tws_mode);
            }
#endif
            if (BTIF_BEC_NO_ERROR == error_code)
            {
                if (MOBILE_LINK == link_type)
                {
                    if(p_mobile_info != NULL)
                    {
                        p_mobile_info->mobile_mode = cur_mode;
                        p_mobile_info->sniff_interval  = interval_report;
                    }
                    else
                    {
                        RUNTIME_ASSERT(0,"ibrt_sniff_mgr:mobile info null ptr");
                    }
                }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                else if (TWS_LINK == link_type)
                {
                    p_tws_ctrl->tws_mode = cur_mode;
                }
#endif
                if (cur_mode == IBRT_SNIFF_MODE && p_remote_addr != NULL)
                {
                    uint16_t conhdl = btif_me_get_acl_conn_handle(p_remote_addr);
                    bt_drv_reg_op_force_set_sniff_att(conhdl);
                }

                if ((MOBILE_LINK == link_type) && bts_bt_conn_dev_acl_link_connected(p_remote_addr))
                {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                    bool tws_connected = bts_tws_if_is_tws_link_connected();
#endif
                    if (!bts_bt_sink_conn_sniff_allowed(p_remote_addr, link_type, SNIFF_REMOTE_REQ))
                    {
                        if (p_mobile_info->mobile_mode == IBRT_SNIFF_MODE)
                        {
                            LOG_I("ibrt_sniff_mgr:stop_sniff mobile");
                            bts_bt_conn_dev_link_exit_sniff_mode(p_remote_addr);
                        }
                        else
                        {
                            cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                            timer_mgr.timeout = BTIF_CMGR_SNIFF_TIMER;
                            LOG_I("ibrt_sniff_mgr:active start sniff timer %02x", p_mobile_info->mobile_addr.address[0]);
                            btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                        }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                        if (tws_connected && p_tws_ctrl->tws_mode == IBRT_SNIFF_MODE)
                        {
                            LOG_I("ibrt_sniff_mgr:stop_sniff tws");
                            bts_tws_if_tws_link_exit_sniff_mode();
                        }
#endif
                    }
                    else
                    {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                        if (p_mobile_info->mobile_mode == IBRT_ACTIVE_MODE &&
                            tws_connected &&
                            p_tws_ctrl->tws_mode == IBRT_SNIFF_MODE)
                        {
                            LOG_I("ibrt_sniff_mgr:stop_sniff tws");
                            bts_tws_if_tws_link_exit_sniff_mode();
                        }
#endif
                        if (p_mobile_info->mobile_mode == IBRT_SNIFF_MODE)
                        {
                            if (app_tws_ibrt_check_if_mobiles_use_same_interval(p_mobile_info))
                            {
                                LOG_I("ibrt_sniff_mgr:sniff interval %d is same as another device", interval_report);
                                interval_report = MAX(interval_report, BTIF_CMGR_SNIFF_MIN_INTERVAL);
                                bts_bt_conn_dev_link_exit_sniff_mode(p_remote_addr);
                                /* Start the sniff timer to set up a new interval sniff mode*/
                                if (p_remote_dev != NULL)
                                {
                                    cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                                    btif_sniff_info_t* sniffInfo = btif_cmgr_get_cmgrhandler_sniff_info(cmgrHandler);
                                    sniffInfo->maxInterval = interval_report + 10*(device_id+1);
                                    sniffInfo->minInterval = interval_report + 10*(device_id+1);
                                    timer_mgr.timeout = BTIF_CMGR_SNIFF_TIMER_AFTER_CONFLICT;

                                    btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                                }
                            }
                        }
                        else
                        {
                            if (p_remote_dev != NULL)
                            {
                                cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                                if (((struct conn_handler *)cmgrHandler)->sniff_timeout == BTIF_CMGR_SNIFF_TIMER_AFTER_CONFLICT)
                                {
                                    LOG_I("ibrt_sniff_mgr:conflict sniff timer is running %02x", p_mobile_info->mobile_addr.address[0]);
                                }
                                else
                                {
                                    timer_mgr.timeout = BTIF_CMGR_SNIFF_TIMER;
                                    LOG_I("ibrt_sniff_mgr:start sniff timer %02x", p_mobile_info->mobile_addr.address[0]);
                                    btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                                }
                            }
                        }
                    }
                }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                bts_tws_bandwidth_sniff_manager();
#endif
            }
        }
        break;

        case BTIF_BTEVENT_ACL_DATA_ACTIVE:
            if ((MOBILE_LINK == link_type) && bts_bt_conn_dev_acl_link_connected(p_remote_addr))
            {
                /* Start the sniff timer */
                if (p_remote_dev != NULL)
                {
                    cmgrHandler = bes_bt_me_cmgr_get_handler(conn_handle);
                    timer_mgr.timeout = BTIF_CMGR_SNIFF_TIMER;
                    btif_cmgr_set_sniff_timer(cmgrHandler, NULL, (void *)&timer_mgr);
                }
                else
                {
                    LOG_D("ibrt_sniff_mgr:p_remote_dev is NULL, error at line=%d!", __LINE__);
                }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                if (bts_tws_if_is_tws_link_connected())
                {
                    btif_remote_device_t *tws_remote_dev = bes_bt_get_remote_dev_by_handle(p_tws_ctrl->tws_conhandle);
                    if (tws_remote_dev != NULL)
                    {
                        if (p_tws_ctrl->tws_mode == BTIF_BLM_SNIFF_MODE)
                        {
                            LOG_I("ibrt_sniff_mgr:ACL_DATA_ACTIVE MOBILE_LINK but tws in sniff!");
                            bts_tws_if_tws_link_exit_sniff_mode();
                        }
                    }
                }
#endif
            }
            break;

        case BTIF_BTEVENT_ACL_DATA_NOT_ACTIVE:
            if (bts_bt_conn_dev_acl_link_connected(p_remote_addr))
            {
                if (!bts_bt_sink_conn_sniff_allowed(p_remote_addr, link_type, SNIFF_LOCAL_REQ))
                {
                    bts_bt_conn_dev_link_exit_sniff_mode(p_remote_addr);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                    if (bts_tws_if_is_tws_link_connected() &&
                        p_tws_ctrl->tws_mode == BTIF_BLM_SNIFF_MODE)
                    {
                        LOG_I("ibrt_sniff_mgr:mobile connected tws can not enter sniff, error");
                        btif_remote_device_t *tws_remote_dev = bes_bt_get_remote_dev_by_handle(p_tws_ctrl->tws_conhandle);
                        if (tws_remote_dev != NULL)
                        {
                            bts_tws_if_tws_link_exit_sniff_mode();
                        }
                    }
#endif
                }
            }
            break;
        default:
            break;
    }
}

static ibrt_link_type_e app_tws_ibrt_get_remote_link_type_by_addr(const bt_bdaddr_t *p_addr)
{
    RUNTIME_ASSERT(p_addr, "%s null pointer", __func__);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if (p_tws_ctrl->is_ibrt_search_ui && p_tws_ctrl->nv_role == BT_IBRT_UNKNOWN)
    {
        bt_bdaddr_t bdaddr = {{0}};
        bt_bdaddr_t *local_addr = NULL;

        local_addr = &p_tws_ctrl->local_addr;
        if (memcmp(local_addr, &bdaddr, sizeof(bt_bdaddr_t)) == 0) // local address is not set yet (all zeros)
        {
            factory_section_original_btaddr_get((uint8_t *)bdaddr.address);
            local_addr = &bdaddr;
        }

        LOG_I("ibrt_search_ui local %02x:%02x:%02x:%02x:%02x:%02x remote %02x:%02x:%02x:%02x:%02x:%02x",
                local_addr->address[5], local_addr->address[4], local_addr->address[3],
                local_addr->address[2], local_addr->address[1], local_addr->address[0],
                p_addr->address[5], p_addr->address[4], p_addr->address[3],
                p_addr->address[2], p_addr->address[1], p_addr->address[0]);

        if((local_addr->address[3] == p_addr->address[3]) &&
           (local_addr->address[4] == p_addr->address[4]) &&
           (local_addr->address[5] == p_addr->address[5]))
        {
            return TWS_LINK;
        }
        else
        {
            return MOBILE_LINK;
        }
    }
    else
    {
        if (!memcmp(p_tws_ctrl->peer_addr.address, p_addr->address, BD_ADDR_LEN))
        {
            return TWS_LINK;
        }
        else
        {
            return MOBILE_LINK;
        }
    }
#else
    return MOBILE_LINK;
#endif
}

bool app_ibrt_remote_is_tws_device(const bt_bdaddr_t *remote)
{
    return (app_tws_ibrt_get_remote_link_type_by_addr(remote) == TWS_LINK);
}

bool app_tws_ibrt_remote_is_mobile(const bt_bdaddr_t *remote)
{
    return (app_tws_ibrt_get_remote_link_type_by_addr((const bt_bdaddr_t *)remote) == MOBILE_LINK);
}

void app_ibrt_conn_dispatch_event(uint8_t *param, int param_len)
{
    app_ibrt_conn_msg_t* msg = (app_ibrt_conn_msg_t*)param;

    if (0)
    {

    }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    else if(msg->event & TWS_EVENT_BASE)
    {
        app_tws_ibrt_tws_sm_on_event(msg->event, msg->param0, msg->param1, msg->param2);
    }
#endif
    else if(msg->event & MOIBLE_EVENT_BASE)
    {
        app_tws_ibrt_mobile_sm_on_event(msg->event, msg->param0, msg->param1, msg->param2);
    }
    else if(msg->event & IBRT_SM_EVENT_BASE)
    {
#ifdef BT_SVC_MODULE_IBRT_ENABLED
        bts_ibrt_sm_on_event(msg->event, msg->param0, msg->param1, msg->param2);
#endif
    }
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_write_link_policy
 Description  : write tws/mobile link policy
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/5/12
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bt_status_t app_tws_ibrt_write_link_policy(const bt_bdaddr_t *p_addr, btif_link_policy_t policy)
{
    ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(p_addr);
    if (p_addr)
    {
        if (MOBILE_LINK == link_type)
        {
            ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(p_addr);
            if (bts_bt_conn_dev_acl_link_connected(p_addr) && p_mobile_info != NULL)
            {
                btif_remote_device_t *p_remote_dev = bes_bt_get_remote_dev_by_handle(p_mobile_info->mobile_conhandle);
                btif_me_set_link_policy(p_remote_dev, policy);
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                //notify ibrt slave
                if(p_mobile_info->snoop_connected)
                {
                    link_policy_info_t link_policy_info;
                    link_policy_info.addr = *p_addr;
                    link_policy_info.link_type = MOBILE_LINK;
                    link_policy_info.link_policy = policy;
                    bts_tws_ctrl_send_cmd(APP_TWS_CMD_SET_LINK_POLICY, \
                                      (uint8_t *)&link_policy_info, \
                                      sizeof(link_policy_info_t));
                }
#endif
            }
            else
            {
                return BT_STS_FAILED;
            }
        }
#if defined(BT_SVC_MODULE_TWS_ENABLED)
        else if (TWS_LINK == link_type)
        {
            if (bts_tws_if_is_tws_link_connected() && \
                bts_tws_channel_is_connected())
            {
                bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
                link_policy_info_t link_policy_info;
                btif_remote_device_t *p_remote_dev = bes_bt_get_remote_dev_by_handle(p_tws_ctrl->tws_conhandle);
                btif_me_set_link_policy(p_remote_dev, policy);

                link_policy_info.addr = *p_addr;
                link_policy_info.link_type = TWS_LINK;
                link_policy_info.link_policy = policy;
                bts_tws_ctrl_send_cmd(APP_TWS_CMD_SET_LINK_POLICY, \
                                  (uint8_t *)&link_policy_info, \
                                  sizeof(link_policy_info_t));
            }
            else
            {
                return BT_STS_FAILED;
            }
        }
#endif
        return BT_STS_SUCCESS;
    }
    else
    {
        return BT_STS_FAILED;
    }
}


bool app_tws_ibrt_compare_btaddr(void)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    if(!memcmp((void *)p_tws_ctrl->local_addr.address, (void *)bt_global_addr, 6))
    {
        return true;
    }
    else
#endif
    {
        return false;
    }
}

static void app_tws_ibrt_boost_timeout_handler(void const *n);
osTimerDef (APP_TWS_IBRT_FREQ_BOOST_TIMER, app_tws_ibrt_boost_timeout_handler);
osTimerId app_tws_ibrt_freq_boost_timerid = NULL;
#define APP_TWS_IBRT_MAXIMAL_FREQ_BOOST_TIMEOUT_VALUE  (5000)
//after event done, delay 3second resume boost frequency
#define APP_TWS_IBRT_FREQ_BOOST_RESUME_DELAY_VALUE     (3000)

static void app_tws_ibrt_boost_timeout_handler(void const *n)
{
    LOG_D("app_tws_ibrt_boost_timeout_handler");
    app_sysfreq_req(APP_SYSFREQ_USER_IBRT, APP_SYSFREQ_32K);
}

void app_tws_ibrt_start_boost_freq(void)
{
    if (NULL == app_tws_ibrt_freq_boost_timerid)
    {
        app_tws_ibrt_freq_boost_timerid = osTimerCreate(osTimer(APP_TWS_IBRT_FREQ_BOOST_TIMER), osTimerOnce, NULL);
    }

    app_sysfreq_req(APP_SYSFREQ_USER_IBRT, APP_SYSFREQ_208M);
    osTimerStop(app_tws_ibrt_freq_boost_timerid);
    osTimerStart(app_tws_ibrt_freq_boost_timerid, APP_TWS_IBRT_MAXIMAL_FREQ_BOOST_TIMEOUT_VALUE);
}

void app_tws_ibrt_stop_boost_freq(uint8_t extraDelay)
{
    if (NULL == app_tws_ibrt_freq_boost_timerid) {
        LOG_D("app_tws_ibrt_stop_boost_freq: timer id is null");
        return;
    }
    osTimerStop(app_tws_ibrt_freq_boost_timerid);
    osTimerStart(app_tws_ibrt_freq_boost_timerid,
        (uint32_t)(APP_TWS_IBRT_FREQ_BOOST_RESUME_DELAY_VALUE + extraDelay * 1000));
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_get_link_type_by_addr
 Description  : get link type by addr
 Input        : bt_bdaddr_t *p_addr
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/3
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
ibrt_link_type_e app_tws_ibrt_get_link_type_by_addr(const bt_bdaddr_t *p_addr)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if (!memcmp(&p_tws_ctrl->peer_addr.address[0], &p_addr->address[0], BD_ADDR_LEN))
    {
        return TWS_LINK;
    }
    else
#endif
    {
        return MOBILE_LINK;
    }
}


typedef struct
{
    ibrt_ctrl_t ibrt_ctrl;
} ibrt_core_ctrl_t;

static ibrt_core_ctrl_t g_ibrt_core_ctrl = {0};

ibrt_core_ctrl_t *app_tws_ibrt_get_ibrt_core_ctx(void)
{
    return (ibrt_core_ctrl_t *)&g_ibrt_core_ctrl;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_load_default_config
 Description  : config ibrt necessary paramter with the default value.
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2020/2/7
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
inline void app_tws_ibrt_load_default_config()
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    p_ibrt_ctrl->config.tws_switch_tx_data_protect = true;
    p_ibrt_ctrl->config.tws_cmd_send_timeout = IBRT_UI_TWS_CMD_SEND_TIMEOUT;
    p_ibrt_ctrl->config.tws_cmd_send_counter_threshold = IBRT_UI_TWS_COUNTER_THRESHOLD;
    p_ibrt_ctrl->config.tws_connection_timeout = IBRT_UI_TWS_CONNECTION_TIMEOUT;
    p_ibrt_ctrl->config.audio_sync_mismatch_resume_version = 2;
    p_ibrt_ctrl->custom_config.lowlayer_monitor_enable = false;
    p_ibrt_ctrl->custom_config.llmonitor_report_format = 1;
    p_ibrt_ctrl->custom_config.llmonitor_report_count= 10000;

    p_ibrt_ctrl->custom_config.freeman_enable = false;
    p_ibrt_ctrl->custom_config.reconnect_ibrt_max_times = IBRT_UI_RECONNECT_IBRT_MAX_TIMES;
    p_ibrt_ctrl->custom_config.support_max_remote_link = BT_DEVICE_NUM;
    p_ibrt_ctrl->custom_config.profile_concurrency_supported = true;
}

void app_tws_ibrt_core_reconfig(ibrt_core_param_t *params,ibrt_core_config_t* configration)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    uint8_t max_link_count = 0;

    max_link_count = params->support_max_remote_link > BT_DEVICE_NUM ? BT_DEVICE_NUM : params->support_max_remote_link;
    p_ibrt_ctrl->custom_config.support_max_remote_link = max_link_count;
    p_ibrt_ctrl->custom_config.freeman_enable = params->freeman_enable;
    p_ibrt_ctrl->custom_config.reconnect_ibrt_max_times = params->reconnect_ibrt_max_times;
    p_ibrt_ctrl->custom_config.lowlayer_monitor_enable = params->lowlayer_monitor_enable;
    p_ibrt_ctrl->custom_config.llmonitor_report_format= params->llmonitor_report_format;
    p_ibrt_ctrl->custom_config.llmonitor_report_count= params->llmonitor_report_count;
    p_ibrt_ctrl->custom_config.allow_sniff_in_sco = params->allow_sniff_in_sco;
    p_ibrt_ctrl->custom_config.profile_concurrency_supported =
            params->profile_concurrency_supported;

    if(configration)
    {
        p_ibrt_ctrl->config.tws_switch_tx_data_protect = configration->tws_switch_tx_data_protect;
    }

    LOG_D("ibrt_core:%s,support max remote link count %d,%d",__func__,BT_DEVICE_NUM,p_ibrt_ctrl->custom_config.support_max_remote_link);
}

uint8_t app_tws_ibrt_support_max_remote_link()
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    return p_ibrt_ctrl->custom_config.support_max_remote_link;
}

uint8_t app_tws_ibrt_get_custom_support_max_dev()
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    return p_ibrt_ctrl->custom_config.support_max_remote_link;
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_init
 Description  : ibrt init function
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_init(void)
{
    // LOG_I("tws_ibrt %s", BTH_VERSION);

    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    p_tws_ctrl->tws_conhandle  = BT_INVALID_CONN_HANDLE;
#endif
    p_ibrt_ctrl->ibrt_in_poweroff = false;
    p_ibrt_ctrl->w4_stop_ibrt_for_rx_seq_error = false;
    p_ibrt_ctrl->ibrt_stopped_due_to_checker = false;

    for(uint8_t idx=0; idx< BT_DEVICE_NUM; idx++)
    {
        p_ibrt_ctrl->peer_mobile_dev_info[idx].constate = BTIF_APP_INVALID_ID;
        p_ibrt_ctrl->peer_mobile_dev_info[idx].ibrt_conn_handle = BT_INVALID_CONN_HANDLE;
        p_ibrt_ctrl->peer_mobile_dev_info[idx].mobile_conn_handle = BT_INVALID_CONN_HANDLE;
    }

    app_tws_ibrt_load_default_config();
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    memset(&p_tws_ctrl->local_addr.address[0], 0, BTIF_BD_ADDR_SIZE);
    memset(&p_tws_ctrl->peer_addr.address[0], 0, BTIF_BD_ADDR_SIZE);
#endif
    ram_record_ddbrec_init();
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    btif_me_ibrt_mode_init(IBRT_ENABLE);

    app_tws_ibrt_audio_analysis_init();

    app_tws_ibrt_audio_sync_init();

    app_ibrt_profile_protect_timer_init();

    p_tws_ctrl->init_done = true;
#else
    bts_bt_conn_get_ctrl()->init_done = true;
#endif
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_start
 Description  : ibrt start function
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/14
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_tws_ibrt_start(ibrt_config_t *config, bool is_ibrt_search_ui)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    uint8_t zero_addr[6] = {0};
    p_tws_ctrl->nv_role           = config->nv_role;
    p_tws_ctrl->local_addr        = config->local_addr;
    p_tws_ctrl->peer_addr         = config->peer_addr;

    bts_bt_if_update_audio_chnl_sel(config->audio_chnl_sel);
    p_tws_ctrl->is_ibrt_search_ui = is_ibrt_search_ui;

    LOG_I("local_addr: %02x:%02x:*:*:*:%02x", p_tws_ctrl->local_addr.address[0],
        p_tws_ctrl->local_addr.address[1], p_tws_ctrl->local_addr.address[5]);
    LOG_I("peer_addr: %02x:%02x:*:*:*:%02x", p_tws_ctrl->peer_addr.address[0],
        p_tws_ctrl->peer_addr.address[1], p_tws_ctrl->peer_addr.address[5]);

    LOG_I("audio_chnl_sel %d", config->audio_chnl_sel);

    if (memcmp(p_tws_ctrl->peer_addr.address, zero_addr, 6))
    {
        LOG_I("already get vaild peer_addr config as same");
        app_tws_ibrt_use_the_same_bd_addr();
    }
    else
    {
        LOG_I("peer_addr is zero, maybe custom use search_ui set zero addr,and get peer_addr on processing");
    }

    bts_core_set_ui_role(p_tws_ctrl->nv_role);
#else
    bts_bt_if_update_audio_chnl_sel(config->audio_chnl_sel);
    LOG_I("audio_chnl_sel %d", config->audio_chnl_sel);
    bts_core_set_ui_role(BT_IBRT_MASTER);
#endif
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_get_bt_ctrl_ctx
 Description  : return the global variable of ibrt ctrl
 Input        : void
 Output       : None
 Return Value : ibrt_ctrl_t
 Calls        :
 Called By    :

 History        :
 Date         : 2019/3/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
ibrt_ctrl_t *app_tws_ibrt_get_bt_ctrl_ctx(void)
{
    return (ibrt_ctrl_t *)&g_ibrt_core_ctrl.ibrt_ctrl;
}

void bts_core_common_init(void)
{
    // bta_register_core_common_callback(&bts_core_common_cbs);
}
#endif
