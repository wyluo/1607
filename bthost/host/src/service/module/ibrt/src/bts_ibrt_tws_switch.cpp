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
#include "apps.h"
#include "bluetooth_bt_api.h"
#include "bts_ibrt_conn.h"
#include "bthost_logger.h"
#include "bts_ibrt_callback_handler.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_tws_channel.h"
#include "bts_ibrt_tws_switch.h"
#include "besux_cfg.h"
#include "app_tws_ibrt_mobile_conn_sm.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_tws_ctrl_thread.h"
#include "bt_drv_interface.h"
#include "app_bt_stream.h"
#include "bts_tws_callback_handler.h"

static void bts_ibrt_conn_rs_mgr_timeout_cb(void const *arg);
static void bts_ibrt_conn_rs_delay_timeout_cb(void const *arg);
void app_ibrt_master_send_tws_switch_data(ibrt_tws_switch_data_sync_t *switch_data);

osTimerDef(RS_MGR, bts_ibrt_conn_rs_mgr_timeout_cb);
osTimerDef(RS_DELAY, bts_ibrt_conn_rs_delay_timeout_cb);

typedef struct {
    uint16_t task_cycle[RS_TASK_NUM];
    uint32_t rs_mgr_start_tick;
    uint32_t rs_delay_ms;
    uint32_t rs_delay_start_tick;
    osTimerId rs_mgr_timer;
    osTimerId rs_delay_timer;
} rs_mgr_t;

static rs_mgr_t rs_mgr;
/* all roleswitch to ibrt-slave implementation */
static uint8_t wait_ibrt_roleswitch_mask = 0x00;

static void bts_ibrt_conn_rs_mgr_reset(void)
{
    LOG_I("ibrt_core:reset rs mgr");
    rs_mgr.rs_mgr_start_tick = 0;
    rs_mgr.rs_delay_ms = 0;
    rs_mgr.rs_delay_start_tick = 0;
    for (uint8_t i = 0; i < RS_TASK_NUM; i += 1) {
        rs_mgr.task_cycle[i] = 0;
    }
}

void bts_ibrt_conn_rs_mgr_init(void)
{
    bts_ibrt_conn_rs_mgr_reset();

    if (rs_mgr.rs_mgr_timer == NULL) {
        rs_mgr.rs_mgr_timer = osTimerCreate(osTimer(RS_MGR), osTimerOnce, NULL);
    }
    if (rs_mgr.rs_mgr_timer == NULL) {
        RUNTIME_ASSERT(0, "create rs mgr timer failed");
    }
    if (rs_mgr.rs_delay_timer == NULL) {
        rs_mgr.rs_delay_timer = osTimerCreate(osTimer(RS_DELAY), osTimerOnce, NULL);
    }
    if (rs_mgr.rs_delay_timer == NULL) {
        RUNTIME_ASSERT(0, "create rs delay timer failed");
    }
}

void bts_ibrt_conn_rs_mgr_timeout_cb(void const *arg)
{
    uint32_t run_ms = 0;
    uint32_t timeout_value = 0;
    uint32_t curr_tick = hal_sys_timer_get();
    run_ms = TICKS_TO_MS(curr_tick - rs_mgr.rs_mgr_start_tick);

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (rs_mgr.task_cycle[i] > run_ms) {
            rs_mgr.task_cycle[i] -= run_ms;
        } else {
            rs_mgr.task_cycle[i] = 0;
        }
    }

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (timeout_value < rs_mgr.task_cycle[i]) {
            timeout_value = rs_mgr.task_cycle[i];
        }
    }

    if (timeout_value <= RS_MIN_THRESHOLD) {
        timeout_value = 0;
        for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
            rs_mgr.task_cycle[i] = 0;
        }
    }

    if (timeout_value != 0) {
        rs_mgr.rs_mgr_start_tick = hal_sys_timer_get();
        LOG_I("ibrt_core:continue rs_mgr_timer timeout=%d", timeout_value);
        osTimerStart(rs_mgr.rs_mgr_timer, timeout_value);
    }
}

static bool bts_ibrt_conn_rs_task_ctl(RS_CTL_TYPE cmd, RS_TASK_ID task_id, uint16_t life_cycle)
{
    uint32_t run_ms = 0;
    uint32_t timeout_value = 0;
    uint32_t curr_tick = hal_sys_timer_get();
    bool update_rs_delay_timer = false;

    if (osTimerIsRunning(rs_mgr.rs_delay_timer))
    {
        run_ms = TICKS_TO_MS(curr_tick - rs_mgr.rs_delay_start_tick);
        LOG_I("ibrt_core:rs_delay_timer already run %d ms", run_ms);
        update_rs_delay_timer = true;
    }
    else if (osTimerIsRunning(rs_mgr.rs_mgr_timer))
    {
        run_ms = TICKS_TO_MS(curr_tick - rs_mgr.rs_mgr_start_tick);
        osTimerStop(rs_mgr.rs_mgr_timer);
    }

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (rs_mgr.task_cycle[i] > run_ms) {
            rs_mgr.task_cycle[i] -= run_ms;
        } else {
            rs_mgr.task_cycle[i] = 0;
        }
    }

    if (task_id < RS_TASK_NUM) {
        rs_mgr.task_cycle[task_id] = life_cycle;
    }

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (timeout_value < rs_mgr.task_cycle[i]) {
            timeout_value = rs_mgr.task_cycle[i];
        }
    }

    if (timeout_value <= RS_MIN_THRESHOLD) {
        timeout_value = 0;
        for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
            rs_mgr.task_cycle[i] = 0;
        }
    }

    if (update_rs_delay_timer) {
        osTimerStop(rs_mgr.rs_delay_timer);
        //LOG_I("ibrt_core:run_ms=%d, op=%d, update rs_delay_timer %d ms", run_ms, cmd, timeout_value);
        if (timeout_value) {
            rs_mgr.rs_delay_ms = timeout_value;
            rs_mgr.rs_delay_start_tick = hal_sys_timer_get();
            osTimerStart(rs_mgr.rs_delay_timer, timeout_value);
        } else {
            rs_mgr.rs_delay_ms = 0;
            bts_ibrt_conn_rs_mgr_reset();
            app_ibrt_conn_notify_prepare_complete();
        }
        return true;
    }

    //LOG_I("ibrt_core:run_ms=%d, rs mgr op=%d, timeout=%d", run_ms, cmd, timeout_value);

    if (cmd == RS_CTL_CLR) {
        if (timeout_value == 0 && osTimerIsRunning(rs_mgr.rs_delay_timer)) {
            osTimerStop(rs_mgr.rs_delay_timer);
            bts_ibrt_conn_rs_mgr_reset();
            app_ibrt_conn_notify_prepare_complete();
        }
    } else if (cmd == RS_CTL_SET) {
        if (timeout_value != 0) {
            rs_mgr.rs_mgr_start_tick = hal_sys_timer_get();
            LOG_I("ibrt_core:start rs_mgr_timer timeout=%d", timeout_value);
            osTimerStart(rs_mgr.rs_mgr_timer, timeout_value);
        }
    }

    return true;
}

bool bts_ibrt_conn_rs_task_set(uint8_t task_id, uint16_t life_cycle)
{
    return bts_ibrt_conn_rs_task_ctl(RS_CTL_SET, (RS_TASK_ID)task_id, life_cycle);
}

static void bts_ibrt_conn_rs_task_clr(uint8_t task_id)
{
    bts_ibrt_conn_rs_task_ctl(RS_CTL_CLR, (RS_TASK_ID)task_id, 0);
}

bool bts_ibrt_conn_user_rs_task_set(uint16_t life_cycle)
{
    return bts_ibrt_conn_rs_task_set((uint8_t)RS_TASK_USER_PROC, life_cycle);
}

void bts_ibrt_conn_user_rs_task_clr(void)
{
    bts_ibrt_conn_rs_task_clr((uint8_t)RS_TASK_USER_PROC);
}

static uint16_t bts_ibrt_conn_rs_task_get_timeout_value(void)
{
    uint32_t run_ms = 0;
    uint32_t timeout_value = 0;
    uint32_t curr_tick;

    if (osTimerIsRunning(rs_mgr.rs_delay_timer)) {
        LOG_I("ibrt_core:rs_delay_timer already running");
        return 0;
    }
    curr_tick = hal_sys_timer_get();
    run_ms = TICKS_TO_MS(curr_tick - rs_mgr.rs_mgr_start_tick);
    osTimerStop(rs_mgr.rs_delay_timer);

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (rs_mgr.task_cycle[i] > run_ms) {
            rs_mgr.task_cycle[i] -= run_ms;
        }
    }

    for (uint8_t i = 0; i < RS_TASK_NUM; i++) {
        if (timeout_value < rs_mgr.task_cycle[i]) {
            timeout_value = rs_mgr.task_cycle[i];
        }
    }

    rs_mgr.rs_delay_ms = timeout_value;

    LOG_I("ibrt_core:rs_delay_ms timeout value=%d", timeout_value);

    return timeout_value;
}

void bts_ibrt_conn_rs_delay_timeout_cb(void const *arg)
{
    bts_ibrt_conn_rs_mgr_reset();

    LOG_I("ibrt_core:rs delay timeout continue role-switch");
    app_ibrt_conn_notify_prepare_complete();
}

bool bts_ibrt_conn_is_enable_rs_delay(void)
{
    return (rs_mgr.rs_delay_ms != 0);
}

static void bts_ibrt_conn_check_need_start_rs_delay(void)
{
    uint16_t rs_delay_time = 0;

    if (osTimerIsRunning(rs_mgr.rs_delay_timer)) {
        return;
    }

    rs_delay_time = bts_ibrt_conn_rs_task_get_timeout_value();

    if (rs_delay_time == 0) {
        return;
    }

    LOG_I("ibrt_core:start rs_delay_timer timeout=%d", rs_delay_time);
    rs_mgr.rs_delay_start_tick = hal_sys_timer_get();
    osTimerStart(rs_mgr.rs_delay_timer, rs_delay_time);
}

static uint8_t bts_ibrt_profile_connect_get_rs_task_id(uint8_t device_id, int profile_id)
{
    uint8_t task_id[BT_DEVICE_NUM][APP_IBRT_MAX_PROFILE_ID] = {
            {RS_TASK_INVALID_ID, RS_TASK_HFP_CONN_D0, RS_TASK_A2DP_CONN_D0, RS_TASK_AVRCP_CONN_D0},
#if BT_DEVICE_NUM > 1
            {RS_TASK_INVALID_ID, RS_TASK_HFP_CONN_D1, RS_TASK_A2DP_CONN_D1, RS_TASK_AVRCP_CONN_D1},
#endif
#if BT_DEVICE_NUM > 2
            {RS_TASK_INVALID_ID, RS_TASK_HFP_CONN_D2, RS_TASK_A2DP_CONN_D2, RS_TASK_AVRCP_CONN_D2},
#endif
    };

    if (device_id < BT_DEVICE_NUM && profile_id < APP_IBRT_MAX_PROFILE_ID)
    {
        return task_id[device_id][profile_id];
    }
    else
    {
        return RS_TASK_INVALID_ID;
    }
}

static uint8_t bts_ibrt_profile_disconnect_get_rs_task_id(uint8_t device_id, int profile_id)
{
    uint8_t task_id[BT_DEVICE_NUM][APP_IBRT_MAX_PROFILE_ID] = {
            {RS_TASK_INVALID_ID, RS_TASK_HFP_DISC_D0, RS_TASK_A2DP_DISC_D0, RS_TASK_AVRCP_DISC_D0},
#if BT_DEVICE_NUM > 1
            {RS_TASK_INVALID_ID, RS_TASK_HFP_DISC_D1, RS_TASK_A2DP_DISC_D1, RS_TASK_AVRCP_DISC_D1},
#endif
#if BT_DEVICE_NUM > 2
            {RS_TASK_INVALID_ID, RS_TASK_HFP_DISC_D2, RS_TASK_A2DP_DISC_D2, RS_TASK_AVRCP_DISC_D2},
#endif
    };

    if (device_id < BT_DEVICE_NUM && profile_id < APP_IBRT_MAX_PROFILE_ID)
    {
        return task_id[device_id][profile_id];
    }
    else
    {
        return RS_TASK_INVALID_ID;
    }
}

void bts_ibrt_set_profile_connect_protect(uint8_t device_id, int profile_id)
{
    uint8_t task_id = bts_ibrt_profile_connect_get_rs_task_id(device_id, profile_id);
    if (task_id != RS_TASK_INVALID_ID)
    {
        LOG_I("set_profile_connect_protect: %d time %d", task_id, APP_IBRT_PROFILE_CONN_PROTECT_TIME);
        bts_ibrt_conn_rs_task_set(task_id, APP_IBRT_PROFILE_CONN_PROTECT_TIME);
    }
}

void bts_ibrt_clear_profile_connect_protect(uint8_t device_id, int profile_id)
{
    uint8_t task_id = bts_ibrt_profile_connect_get_rs_task_id(device_id, profile_id);
    if (task_id != RS_TASK_INVALID_ID) {
        LOG_I("clear_profile_connect_protect: %d", task_id);
        bts_ibrt_conn_rs_task_clr(task_id);
    }
}

void bts_ibrt_set_profile_disconnect_protect(uint8_t device_id, int profile_id)
{
    uint8_t task_id = bts_ibrt_profile_disconnect_get_rs_task_id(device_id, profile_id);
    if (task_id != RS_TASK_INVALID_ID) {
        LOG_I("set_profile_disconnect_protect: %d time %d", task_id, APP_IBRT_PROFILE_DISC_PROTECT_TIME);
        bts_ibrt_conn_rs_task_set(task_id, APP_IBRT_PROFILE_DISC_PROTECT_TIME);
    }
}

void bts_ibrt_clear_profile_disconnect_protect(uint8_t device_id, int profile_id)
{
    uint8_t task_id = bts_ibrt_profile_disconnect_get_rs_task_id(device_id, profile_id);
    if (task_id != RS_TASK_INVALID_ID) {
        LOG_I("clear_profile_disconnect_protect: %d", task_id);
        bts_ibrt_conn_rs_task_clr(task_id);
    }
}

void bts_ibrt_rs_profile_protect(uint8_t device_id, int profile_id, bool enable, bool is_connect_profile)
{
    if (is_connect_profile)
    {
        if (enable)
        {
            bts_ibrt_set_profile_connect_protect(device_id, profile_id);
        }
        else
        {
            bts_ibrt_clear_profile_connect_protect(device_id, profile_id);
        }
    }
    else
    {
        if (enable)
        {
            bts_ibrt_set_profile_disconnect_protect(device_id, profile_id);
        }
        else
        {
            bts_ibrt_clear_profile_disconnect_protect(device_id, profile_id);
        }
    }
}

void bts_ibrt_set_audio_trigger_protect(void)
{
    LOG_I("%s", __func__);
    bts_ibrt_conn_rs_task_set(RS_TASK_A2DP_TRIGGER, APP_IBRT_AUDIO_TRIGGER_PROTECT_TIME);
}

void bts_ibrt_clear_audio_trigger_protect(void)
{
    LOG_I("%s", __func__);
    bts_ibrt_conn_rs_task_clr(RS_TASK_A2DP_TRIGGER);
}

static bool bts_ibrt_conn_tws_is_role_switch_allowed(const bt_bdaddr_t *addr)
{
    if(addr == NULL)
    {
        return false;
    }
    if (btservice_cfg.ux_glasses_project_support)
    {
        LOG_D("ibrt_core:Glasses disallow this role switch action");
        return false;
    }

    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    if(p_tws_ctrl && p_tws_ctrl->role_switch_disallow && p_tws_ctrl->role_switch_disallow())
    {
        LOG_I("ibrt_core:role switch allowed by custom callbck");
        return false;
    }

    if(!bts_ibrt_conn_is_ibrt_connected(addr))
    {
        LOG_I("ibrt_core:no ibrt link is connected");
        return false;
    }

    if (bts_ibrt_conn_is_tws_role_switching(addr))
    {
        LOG_I("ibrt_core: role_switch is already in progress");
        return false;
    }

    return true;
}

static bool bts_bt_sink_is_tws_role_switching(mobile_statemachine_t *p_mobile_sm)
{
    if (p_mobile_sm == NULL)
    {
        LOG_D("%s,p_mobile_sm is invaild", __func__);
        return false;
    }
    bool status = false;
    State *curr_state = p_mobile_sm->mobile_sm.curr;

    if((curr_state == &p_mobile_sm->prepare_roleswitch)
        || (curr_state == &p_mobile_sm->execute_roleswitch)
        || (p_mobile_sm->wait_role_switch_complete)
        )
    {
        status = true;
    }

    return status;
}

bool bts_ibrt_conn_all_ibrt_role_complete(bt_ibrt_role_t role)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint32_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint32_t id = 0;
    bool ret = false;

    if (!p_bt_conn_ctrl)
    {
        LOG_D("%s ibrt ctx null", __func__);
        return false;
    }

    for (id = 0; id < support_max_remote_link; id++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[id];

        if (!p_iter)
        {
            LOG_D("(d%d)%s stm is null", id, __func__);
            continue;
        }

        // ibrt disconn
        if (!p_iter->mobile_dev_info.snoop_connected)
        {
            LOG_D("(d%d)%s snoop disconn", id, __func__);
            continue;
        }

        if ((bts_ibrt_conn_tws_is_role_switch_allowed(&p_iter->current_addr))
            && (!bts_bt_sink_is_tws_role_switching(p_iter))
            && (p_iter->mobile_dev_info.current_role == role))
        {
            ret = true;
            continue;
        }
        else
        {
            LOG_I("(d%d)%s doing RS failed", id, __func__);
            return false;
        }
    }

    return ret;
}

ibrt_status_t bts_ibrt_conn_tws_role_switch(const bt_bdaddr_t *addr)
{
    if(!bts_ibrt_conn_tws_is_role_switch_allowed(addr))
    {
        LOG_D("ibrt_core:role switch disallow");
        return IBRT_STATUS_ERROR_OP_NOT_ALLOWED;
    }

    bts_ibrt_conn_check_need_start_rs_delay();

    app_ibrt_conn_send_mobile_msg(addr, SIG_START_ROLE_SWITCH, 0, 0);

    return IBRT_STATUS_SUCCESS;
}

/* codec error handle: reboot after RS */
static void app_ibrt_conn_codec_error_post_handler(void)
{
    LOG_I("%s", __func__);
    app_reset();
}

void app_ibrt_conn_switch_to_ibrt_slave_process(uint8_t deviceId)
{
    if (btservice_cfg.ux_codec_error_handling == false)
    {
        return;
    }
    if (wait_ibrt_roleswitch_mask) {
        if(BT_DEVICE_INVALID_ID != deviceId)
        {
            wait_ibrt_roleswitch_mask &= ~(1 << deviceId);
        }

        LOG_I("%s RS(%d) done, mask:%d", __func__,
            deviceId, wait_ibrt_roleswitch_mask);

        if (wait_ibrt_roleswitch_mask == 0) {
            app_ibrt_conn_codec_error_post_handler();
        }
    }
}

void bts_ibrt_conn_codec_error_handler(uint32_t streamId, uint32_t streamType)
{
    if (btservice_cfg.ux_codec_error_handling == false)
    {
        return;
    }
    bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
    uint8_t ibrtCount = app_ibrt_conn_get_ibrt_connected_list(mobile_addr_list);
    LOG_I("codec error happened streamID:%d, streamTpye:%d", streamId, streamType);

    if (ibrtCount == 0) {
        app_ibrt_conn_codec_error_post_handler();
        return ;
    }

    wait_ibrt_roleswitch_mask = 0;

    for (uint8_t i = 0; i < ibrtCount; i ++) {
        if (bts_bt_if_is_dev_link_connected(&mobile_addr_list[i])) {
            if (bts_ibrt_conn_tws_role_switch(&mobile_addr_list[i]) == IBRT_STATUS_SUCCESS) {
                uint8_t deviceId = app_bt_get_connected_device_id_byaddr(&mobile_addr_list[i]);
                if(BT_DEVICE_INVALID_ID != deviceId)
                {
                    wait_ibrt_roleswitch_mask |= (1 << deviceId);
                }
                LOG_D("%s device_id=%d, mask=0x%x", __func__,
                    deviceId, wait_ibrt_roleswitch_mask);
            } else {
                LOG_D("%s start RS failed", __func__);
            }
        }
    }

    if (!wait_ibrt_roleswitch_mask) {
        LOG_I("%s no need to roleswitch", __func__);
        app_ibrt_conn_codec_error_post_handler();
    }
}

bool bts_ibrt_conn_any_role_switch_running(void)
{
    bts_bt_conn_ctrl_t* p_bt_conn_ctrl = bts_bt_conn_get_ctrl();
    uint8_t support_max_remote_link = app_ibrt_conn_support_max_mobile_dev();
    mobile_statemachine_t *p_iter = NULL;
    uint8_t index = 0;

    for (index = 0; index < support_max_remote_link; index++)
    {
        p_iter = &p_bt_conn_ctrl->mobile_sm_array[index];

        if ((p_iter->used) && (bts_bt_sink_is_tws_role_switching(p_iter)))
        {
            LOG_D("Device %d current running role switch", index);
            return true;
        }
    }

    return false;
}

bool bts_ibrt_conn_is_tws_role_switching(const bt_bdaddr_t *mobile_addr)
{
    mobile_statemachine_t *p_mobile_sm = NULL;
    p_mobile_sm = bts_bt_sink_conn_get_mobile_sm_by_addr(mobile_addr);

    if ((p_mobile_sm != NULL) && (bts_bt_sink_is_tws_role_switching(p_mobile_sm)))
    {
        return true;
    }
    else
    {
        return false;
    }
}


/*****************************************************************************
 Prototype    : app_tws_ibrt_slave_cmd_filter
 Description  : ibrt slave block
 Input        : void
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/25
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
static const app_ibrt_cmd_filter_t g_ibrt_filter_cmdr_table[]=
{
    {
        0x0803, HANDLE_BASED, 4, "HCI_SNIFF_MODE",
    },
    {
        0x0804, HANDLE_BASED, 4, "HCI_EXIT_SNIFF_MODE",
    },
    {
        0x0419, ADDR_BASED,   4, "HCI_NAME_REQ",
    },
    {
        0x0406, HANDLE_BASED, 4, "HCI_DISCONNECT_REQ",
    },
    {
        0x0428, HANDLE_BASED, 4, "HCI_SETUP_SYNC_CONNECTION",
    },
    {
        0xfc89, HANDLE_BASED, 4, "HCI_SCO_SWITCH_REQ",
    },
};

bool app_tws_ibrt_slave_cmd_filter(uint8_t *pbuf, uint32_t length)
{
    if (pbuf != NULL)
    {
        for (uint16_t i = 0; i < ARRAY_SIZE(g_ibrt_filter_cmdr_table); i++)
        {
            uint16_t cmd_opcode = pbuf[2]<<8|pbuf[1];
            if (g_ibrt_filter_cmdr_table[i].opcode == cmd_opcode)
            {
                ibrt_mobile_info_t *p_mobile_info = NULL;
                uint8_t type_pos = g_ibrt_filter_cmdr_table[i].type_pos;

                //get mobile info according to handle or bd_addr
                if (g_ibrt_filter_cmdr_table[i].cmd_type == HANDLE_BASED)
                {
                    if(g_ibrt_filter_cmdr_table[i].opcode == 0xfc89)
                    {
                        uint16_t mobile_handle = pbuf[type_pos];
                        p_mobile_info = app_ibrt_conn_get_mobile_info_by_hci_handle(mobile_handle);
                        LOG_I("%s,mobile_handle:%x%x", __func__, mobile_handle,pbuf[type_pos]);
                        if ((p_mobile_info != NULL)
                        && ((p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)
                        || bts_ibrt_conn_is_tws_role_switching(&p_mobile_info->mobile_addr)))
                        {
                            app_bt_start_custom_function_in_bt_thread((uint32_t)pbuf[1],(uint32_t)pbuf[2], (uint32_t)btif_me_ibrt_simu_hci_event_disallow);
                            return true;
                        }
                    }
                    else
                    {
                        p_mobile_info = app_ibrt_conn_get_mobile_info_by_hci_handle(pbuf[type_pos]);
                    }
                }
                else if (g_ibrt_filter_cmdr_table[i].cmd_type == ADDR_BASED)
                {
                    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr((const bt_bdaddr_t *)&pbuf[type_pos]);
                }

                if ((p_mobile_info != NULL)
                    && ((p_mobile_info->ibrt_conhandle != BT_INVALID_CONN_HANDLE)
                    || bts_ibrt_conn_is_tws_role_switching(&p_mobile_info->mobile_addr)))
                {
                    if (cmd_opcode == 0x0804 &&
                        !p_mobile_info->role_switch_cmd_set &&
                        p_mobile_info->mobile_conhandle != BT_INVALID_CONN_HANDLE) {
                        LOG_D("ibrt master do not filter exit sniff hci before role-switch hci set");
                        return false;
                    }
                    //cmd is slave based, filter the cmd
                    LOG_I("%s, find filter cmd %s",__func__,g_ibrt_filter_cmdr_table[i].log_cmd_code_str);
                    LOG_I("filter reason = 0x%x,role switch = %d",p_mobile_info->ibrt_conhandle,
                        bts_ibrt_conn_is_tws_role_switching(&p_mobile_info->mobile_addr));

                    app_bt_start_custom_function_in_bt_thread((uint32_t)pbuf[1],
                            (uint32_t)pbuf[2], (uint32_t)btif_me_ibrt_simu_hci_event_disallow);
                    return true;
                }
            }
        }
    }
    return false;
}

static bool app_ibrt_slave_receive_switch_request(ibrt_tws_switch_data_sync_t *p_switch_data)
{
    uint8_t device_id = btif_me_get_device_id_from_addr(&p_switch_data->mobile_addr);
        uint8_t last_paused_device = btif_me_get_device_id_from_addr(&p_switch_data->a2dp_last_paused_device);

        if (device_id != BT_DEVICE_INVALID_ID)
        {
            app_bt_avrcp_set_volume_change_trans_id(device_id, p_switch_data->master_volume_change_trans_id);
            app_bt_avrcp_set_ctl_trans_id(device_id, p_switch_data->master_avctp_ctl_trans_id);
        }

        if (last_paused_device != BT_DEVICE_INVALID_ID)
        {
            app_bt_manager.a2dp_last_paused_device = last_paused_device;
        }

        LOG_I("(d%x) ibrt slave receive tws_switch: avrcp trans %d %d, last paused d%xd%x",
                  device_id, p_switch_data->master_volume_change_trans_id,
                  p_switch_data->master_avctp_ctl_trans_id, last_paused_device, app_bt_manager.a2dp_last_paused_device);

        ibrt_tws_switch_data_sync_t switch_data = {0};
        switch_data.mobile_addr = p_switch_data->mobile_addr;
        return app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SWITCH_ROLE, (uint8_t *)&switch_data, sizeof(switch_data));

}

void app_ibrt_slave_start_doing_tws_switch(bt_bdaddr_t *mobile_addr)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)(uintptr_t)mobile_addr, 0, (uint32_t)(uintptr_t)bes_bt_tws_ibrt_slave_set_switch_start);
}

void app_ibrt_master_start_doing_tws_switch(bt_bdaddr_t *mobile_addr)
{
    app_ibrt_a2dp_stream_packet_start_switch_check(mobile_addr);
}

void app_ibrt_tws_switch_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    ibrt_tws_switch_data_sync_t *switch_data = (ibrt_tws_switch_data_sync_t *)p_buff;
    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&switch_data->mobile_addr);
    bt_ibrt_role_t current_role = bts_bt_sink_conn_get_ibrt_role(&switch_data->mobile_addr);

    /* only ibrt disconnected cause p_mobile_info is null.peer side will stop timer
     * when receive ibrt disconnected event.
    */
    if (p_mobile_info == NULL)
    {
        LOG_D("ibrt_core:Exp,mobile info is nullptr");
        return;
    }

    if (switch_data->rs_disallow)
    {
        app_ibrt_conn_send_mobile_msg(&switch_data->mobile_addr, EVT_TWS_ROLE_SIWTCH_FAILED, 0, 0);
        return;
    }

    if (current_role == BT_IBRT_MASTER)
    {
        if (bts_bt_conn_dev_acl_link_connected(&switch_data->mobile_addr) && \
            bts_tws_if_is_tws_link_connected())
        {
            LOG_I("ibrt_core:ibrt master handle tws switch %d", p_mobile_info->master_tws_switch_pending);
            if (p_mobile_info->master_tws_switch_pending)
            {
                bes_bt_sco_response(app_bt_get_device_id_byaddr(&p_mobile_info->mobile_addr), 0);

                if (!bts_ibrt_conn_is_tws_role_switching(&p_mobile_info->mobile_addr))
                {
                    app_ibrt_conn_send_mobile_msg(&switch_data->mobile_addr,SIG_PASSIVE_ROLE_SWITCH, 0, 0);
                }

                app_tws_ibrt_switch_role(&switch_data->mobile_addr);
            }
            else
            {
                p_mobile_info->master_tws_switch_pending = true;
                app_ibrt_master_start_doing_tws_switch(&p_mobile_info->mobile_addr);
                app_ibrt_master_send_tws_switch_data(switch_data);
                bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_IBRT_SWITCH, true);
            }
        }
    }
    else if(current_role == BT_IBRT_SLAVE)
    {
        if (app_ibrt_conn_stop_ibrt_ongoing())
        {
            switch_data->rs_disallow = true;
            app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SWITCH_ROLE,(uint8_t *)switch_data,sizeof(ibrt_tws_switch_data_sync_t));
            return;
        }

        app_ibrt_conn_send_mobile_msg(&switch_data->mobile_addr,SIG_PASSIVE_ROLE_SWITCH, 0, 0);
        bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_IBRT_SWITCH, true);

        // slave recv tws switch role req, so start save_give_rx_credits
        app_ibrt_slave_start_doing_tws_switch(&p_mobile_info->mobile_addr);

        app_ibrt_slave_receive_switch_request(switch_data);
        app_tws_ibrt_set_tss_state(p_mobile_info,TSS_SLAVE_WAIT_STATE);
    }
    else
    {
        LOG_I("%s warning role is not correct %d", __func__,current_role);
    }
}

void app_ibrt_master_tws_switch_set_start(bt_bdaddr_t *mobile_addr)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)(uintptr_t)mobile_addr, 0, (uint32_t)(uintptr_t)bes_bt_tws_ibrt_master_set_switch_start);
}

void app_ibrt_master_send_tws_switch_data(ibrt_tws_switch_data_sync_t *switch_data)
{
    uint8_t device_id = btif_me_get_device_id_from_addr(&switch_data->mobile_addr);

    if (device_id != BT_DEVICE_INVALID_ID)
    {
        memcpy(&switch_data->a2dp_last_paused_device, &(app_bt_get_device(app_bt_manager.a2dp_last_paused_device)->remote), sizeof(bt_bdaddr_t));
        switch_data->master_volume_change_trans_id = app_bt_avrcp_get_volume_change_trans_id(device_id);
        switch_data->master_avctp_ctl_trans_id = app_bt_avrcp_get_ctl_trans_id(device_id);
    }

    LOG_I("ibrt_core:ibrt master start tws_switch, avrcp trans %d %d last_paused_device:%d",
              switch_data->master_volume_change_trans_id,
              switch_data->master_avctp_ctl_trans_id,
              app_bt_manager.a2dp_last_paused_device);

    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SWITCH_ROLE, (uint8_t *)switch_data, sizeof(ibrt_tws_switch_data_sync_t));
}

void app_ibrt_send_tws_switch_cmd(uint8_t *p_buff, uint16_t length)
{
    ibrt_tws_switch_data_sync_t switch_data = {0};
    ibrt_mobile_info_t *p_mobile_info;

    switch_data.mobile_addr = *(bt_bdaddr_t *)p_buff;
    p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&switch_data.mobile_addr);

    if(p_mobile_info == NULL)
    {
        LOG_D("tws switch fail,p_mobile_info NULL");
        return;
    }

    if (bts_bt_sink_conn_get_ibrt_role(&switch_data.mobile_addr) == BT_IBRT_MASTER)
    {
        if (bts_bt_conn_dev_acl_link_connected(&switch_data.mobile_addr)
            && bts_tws_if_is_tws_link_connected())
        {
            p_mobile_info->master_tws_switch_pending = true;
            app_ibrt_master_tws_switch_set_start(&p_mobile_info->mobile_addr);
            app_ibrt_master_send_tws_switch_data(&switch_data);
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_IBRT_SWITCH, true);
        }
        else
        {
            LOG_D("send tws switch cmd failed!");
        }
    }
    else
    {
        // ibrt slave send cmd to ibrt master to do ibrt switch
        if (!app_ibrt_conn_stop_ibrt_ongoing())
        {
            app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SWITCH_ROLE, (uint8_t *)&switch_data, sizeof(switch_data));
            app_tws_ibrt_set_tss_state(p_mobile_info,TSS_SLAVE_WAIT_STATE);
        } else {
            app_ibrt_conn_send_mobile_msg(&switch_data.mobile_addr, EVT_TWS_ROLE_SIWTCH_FAILED, 0, 0);
        }
    }
}

bool bts_ibrt_conn_checker_allow_role_switch_handler(void)
{
    bool ret = true;
    rx_agc_t link_agc_info = {0};
    if (btservice_bixby_hotword_detect_value_get() == true)
    {
        LOG_I("[ibrt_middleware]:hotword alread detected");
        ret = false;
    }

    if (bt_drv_reg_op_read_rssi_in_dbm(bts_tws_if_get_tws_acl_handle(), &link_agc_info))
    {
        LOG_I("[ibrt_middleware]: tws-rssi %d", link_agc_info.rssi);
        if (link_agc_info.rssi < -85)
        {
            LOG_I("custom_api: rssi too low");
            ret = false;
        }
    }

    if (!bts_bt_conn_has_any_dev_acl_link_connected())
    {
        LOG_I("[ibrt_middleware]: no any mobiles connected");
        ret = false;
    }

    if (stop_ibrt_ongoing())
    {
        LOG_I("[ibrt_middleware]: stop ibrt ongoing");
        ret = false;
    }
    return ret;
}

void bts_ibrt_conn_all_dev_start_tws_role_switch()
{
    bool ret = false;

    if (!bts_tws_channel_is_connected() || !bts_tws_if_is_tws_link_connected()) {
        LOG_D("%s TWS not connected", __func__);
        goto exit;
    }

    if (bts_ibrt_conn_checker_allow_role_switch_handler() == false)
    {
        LOG_I("Disallow role-switch by upper application layer currently.");
        goto exit;
    }

    if (bts_bt_conn_is_any_profile_connecting())
    {
        goto exit;
    }

    if (!bts_bt_conn_has_any_dev_acl_link_connected())
    {
        goto exit;
    }

    if (bts_ibrt_conn_any_role_switch_running())
    {
        goto exit;
    }

    ret = true;

exit:
    if (true != ret)
    {
        bts_tws_conn_role_changed(NULL, IBRT_CONN_ROLE_SWAP_DISALLOW, BT_IBRT_UNKNOWN);
    }
}
static void (*rs_prepare_handler)(void)  = NULL;
static void app_ibrt_conn_rs_delay_timer_handler(void const *param);
osTimerDef (ROLESWITCH_DELAY, app_ibrt_conn_rs_delay_timer_handler);
osTimerId roleswitch_delay_timer_id = NULL;

static void app_ibrt_conn_rs_delay_timer_handler(void const *param)
{
    bts_ibrt_conn_all_dev_start_tws_role_switch();
}

static void app_ibrt_conn_start_delay_rs_timer(uint16_t msDelay)
{
    if (!roleswitch_delay_timer_id) {
        roleswitch_delay_timer_id = osTimerCreate(osTimer(ROLESWITCH_DELAY), osTimerOnce, (void *)0);
    }
    RUNTIME_ASSERT(roleswitch_delay_timer_id, "create delay RS timer failed");
    osTimerStart(roleswitch_delay_timer_id, msDelay);

}
void app_ibrt_conn_delay_rs_register_cb(void (*cb)(void))
{
    if (btservice_cfg.ux_tws_rs_without_mobile == false)
    {
        return;
    }
    rs_prepare_handler = cb;
}

static void app_ibrt_conn_enhanced_rs_send(uint8_t *buf, uint16_t len)
{
    bts_tws_ctrl_send_cmd(APP_TWS_CMD_ENHANCED_ROLESWITCH, buf, len);
}

static void app_ibrt_conn_enhanced_rs_send_rsp(uint16_t rsp_seq, uint8_t *buf, uint16_t len)
{
    bts_tws_ctrl_send_rsp(APP_TWS_CMD_ENHANCED_ROLESWITCH, rsp_seq, buf, len);
}

static bool app_ibrt_conn_enhanced_rs_allow(void)
{
    if (!bts_tws_channel_is_connected() || !bts_tws_if_is_tws_link_connected()) {
        LOG_D("%s TWS not connected", __func__);
        return false;
    }

    if (bts_ibrt_conn_any_ibrt_connected() || bts_bt_conn_has_any_dev_acl_link_connected()) {
        LOG_I("%s iBRT/mobile connected", __func__);
        return false;
    }

    if (btservice_to_audio_stream_trigger_onprocess() && (bt_is_playback_triggered() == false))
    {
        LOG_I("%s A2DP triggering is on-going", __func__);
        return false;
    }

    return true;
}

void app_ibrt_conn_enhanced_rs(uint16_t msDelay)
{
    if (btservice_cfg.ux_tws_rs_without_mobile == false)
    {
        return;
    }
    ERS_PKT_T eRSPkt = {0};

    if (app_ibrt_conn_enhanced_rs_allow()) {
        LOG_D("%s start enhanced_RS", __func__);
        eRSPkt.initiator_role = bts_core_get_ui_role();
        eRSPkt.req = 1;
        app_ibrt_conn_enhanced_rs_send((uint8_t *)&eRSPkt, sizeof(eRSPkt));
    } else {
        bt_ui_role_t ui_role = bts_core_get_ui_role();
        if ((msDelay != 0) && (ui_role == BT_IBRT_MASTER)) {
            eRSPkt.initiator_role = ui_role;
            eRSPkt.master_initiate_rs = 1;
            eRSPkt.master_rs_delay = msDelay;
            app_ibrt_conn_enhanced_rs_send((uint8_t *)&eRSPkt, sizeof(eRSPkt));
        } else if ((msDelay != 0) && (ui_role == BT_IBRT_SLAVE)) {
            LOG_I("custom_api:: slave will start role-switch later");
            if (rs_prepare_handler) {
                rs_prepare_handler();
            }

            app_ibrt_conn_start_delay_rs_timer(msDelay);
        } else {
            bts_ibrt_conn_all_dev_start_tws_role_switch();
        }
    }
}

void app_ibrt_conn_delay_role_switch(uint16_t msDelay)
{
    app_ibrt_conn_enhanced_rs(msDelay);
}

void app_ibrt_conn_enhanced_rs_cmd_cb(uint16_t rsp_seq, uint8_t *buf, uint16_t len)
{
    if (btservice_cfg.ux_tws_rs_without_mobile == false)
    {
        return;
    }
    ERS_PKT_T *eRSPkt = (ERS_PKT_T *)buf;

    if (eRSPkt->master_initiate_rs) {
        LOG_I("%s Master will trigger RS after %d(ms)",
            __func__, eRSPkt->master_rs_delay);

        if (rs_prepare_handler != NULL) {
            rs_prepare_handler();
        }
        goto exit;
    }

    eRSPkt->responsor_role = bts_core_get_ui_role();

    LOG_I("%s role:%d/%d req:%d", __func__,
        eRSPkt->initiator_role, eRSPkt->responsor_role, eRSPkt->req);

    if ((eRSPkt->initiator_role != eRSPkt->responsor_role) &&
        app_ibrt_conn_enhanced_rs_allow()) {
        eRSPkt->rsp = 1;
        bts_core_set_ui_role(eRSPkt->initiator_role);
        bts_ibrt_conn_report_enhanced_rs_evt(true, bts_core_get_ui_role());
    } else {
        eRSPkt->rsp = 0;
    }

exit:
    app_ibrt_conn_enhanced_rs_send_rsp(rsp_seq, (uint8_t *)eRSPkt, sizeof(*eRSPkt));
}

void app_ibrt_conn_enhanced_rs_rsp_cb(uint16_t rsp_seq, uint8_t *buf, uint16_t len)
{
    if (btservice_cfg.ux_tws_rs_without_mobile == false)
    {
        return;
    }
    ERS_PKT_T *eRSPkt = (ERS_PKT_T *)buf;

    LOG_I("%s role:%d/%d rsp:%d delay:%d", __func__, eRSPkt->initiator_role,
        eRSPkt->responsor_role, eRSPkt->rsp, eRSPkt->master_rs_delay);

    if (eRSPkt->master_initiate_rs) {
        app_ibrt_conn_start_delay_rs_timer(eRSPkt->master_rs_delay);
        return ;
    }

    if (eRSPkt->rsp) {
        bts_core_set_ui_role(eRSPkt->responsor_role);
        bts_ibrt_conn_report_enhanced_rs_evt(true, bts_core_get_ui_role());
    }
    else {
        bts_ibrt_conn_report_enhanced_rs_evt(false, bts_core_get_ui_role());
    }
}


// for role-switch by btc
static void bts_ibrt_conn_btc_roleswitch_delay_timer_handler(void const *param);
osTimerDef (BTC_DELAY_ROLESWITCH, bts_ibrt_conn_btc_roleswitch_delay_timer_handler);
osTimerId btc_roleswitch_delay_timer_id = NULL;

/* role-switch by btc implementation */
static void bts_ibrt_conn_start_delay_btc_rs_timer(uint16_t msDelay)
{
    if (!btc_roleswitch_delay_timer_id) {
        btc_roleswitch_delay_timer_id = osTimerCreate(osTimer(BTC_DELAY_ROLESWITCH), osTimerOnce, (void *)0);
    }
    RUNTIME_ASSERT(btc_roleswitch_delay_timer_id, "create delay RS timer failed");
    osTimerStart(btc_roleswitch_delay_timer_id, msDelay);

}

static void bts_ibrt_conn_btc_roleswitch_delay_timer_handler(void const *param)
{
    bts_ibrt_conn_all_dev_start_tws_role_switch();
}

static bool bts_ibrt_conn_req_role_switch_by_lowlayer(void)
{
    if (btservice_cfg.ux_tws_rs_by_btc_support == false)
    {
        return false;
    }

    return false;
}

void bts_ibrt_conn_btc_role_switch(const bt_bdaddr_t *addr)
{
    if (btservice_cfg.ux_tws_rs_by_btc_support == false)
    {
        return;
    }
    if (bts_bt_conn_dev_acl_link_connected(addr)) {
        LOG_D("%s, check wether need to behave role switch", __func__);
        bt_bdaddr_t mobile_addr_list[BT_DEVICE_NUM];
        uint8_t ibrt_count = app_ibrt_conn_get_ibrt_connected_list(mobile_addr_list);
        bool need_rs = false;
        for (uint8_t i = 0; i < ibrt_count; i ++) {
            if (memcmp(&mobile_addr_list[i], addr, BD_ADDR_LEN)) {
                if (bts_bt_sink_conn_get_ibrt_role(&mobile_addr_list[i]) == BT_IBRT_SLAVE) {
                    need_rs = true;
                }
            }
        }
        if (need_rs) {
            LOG_I("%s, need unify role", __func__);
            app_ibrt_conn_send_mobile_msg(addr, SIG_START_ROLE_SWITCH, 0, 0);
        }
        else if (bts_ibrt_conn_req_role_switch_by_lowlayer()) {
            LOG_I("%s, BTC need role-switch", __func__);
            if (!bts_ibrt_conn_any_role_switch_running()) {
                // set a timer to avoid music issue
                osTimerStop(btc_roleswitch_delay_timer_id);
                bts_ibrt_conn_start_delay_btc_rs_timer(2000);
            }
    }
}
}

















