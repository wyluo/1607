/***************************************************************************
 *
 * @brief Bluetooth Service Low Energy Audio Broadcast Scan
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"
#include "cmsis_os2.h"

#include "bluetooth.h"
#include "bluetooth_ble_api.h"
#include "adapter_service.h"
#if 0
#ifdef IBRT
#include "bts_core_if.h"
#endif

#include "bthost_logger.h"
#include "bt_service_buf.h"

#include "bt_svc_lea_bc_scan.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_SCAN_SET_SCAN_STATE(state, _start)  do {state &= ~BT_SVC_SCAN_STATE_SCANNING_BIT;\
                                                       state |= (_start & BT_SVC_SCAN_STATE_SCANNING_BIT); } while (0);
#define BT_SVC_SCAN_SET_SYNC_STATE(state, _state)  do {state &= ~BT_SVC_SCAN_STATE_SYN_MASK;\
                                                       state |= (_state & BT_SVC_SCAN_STATE_SYN_MASK); } while (0);
#define BT_SVC_SCAN_GET_SCAN_STATE(state)          ((state & BT_SVC_SCAN_STATE_SCANNING_BIT) != 0)
#define BT_SVC_SCAN_GET_SYNC_STATE(state)          (state & BT_SVC_SCAN_STATE_SYN_MASK)

/************************private type defination****************************/
enum bt_svc_lea_bc_scan_state
{
    /// Indicate scan state
    BT_SVC_SCAN_STATE_SCANNING_BIT = 0x01,
    /// Indicate sync state idle
    BT_SVC_SCAN_STATE_SYNC_IDLE    = 0b000,
    /// Indicate sync state ing
    BT_SVC_SCAN_STATE_SYNCING      = 0b010,
    /// Indicate sync state ing
    BT_SVC_SCAN_STATE_SYNCED       = 0b100,
    /// Indicate sync state
    BT_SVC_SCAN_STATE_SYN_MASK     = 0b110,
};

enum bt_svc_lea_bc_scan_tws_op
{
    /// TWS start scan
    BT_SVC_SCAN_TWS_OP_START_SCAN = 0x70,
    /// TWS stop scan
    BT_SVC_SCAN_TWS_OP_STOP_SCAN  = 0x71,
    /// TWS start sync
    BT_SVC_SCAN_TWS_OP_START_SYNC = 0x80,
    /// TWS stop sync
    BT_SVC_SCAN_TWS_OP_STOP_SYNC  = 0x81,
};

enum bt_svc_lea_bc_scan_scan_user
{
    /// Scan is started by app
    BT_SVC_SCAN_SCAN_USER_APP = 0x01,
    /// Scan is started by sync cmd
    BT_SVC_SCAN_SCAN_USER_SYNC = 0x02,
};

struct bt_svc_lea_bc_scan_src
{
    struct co_list_node node_head;
    // Scan result
    struct app_bis_src_scan_result scan_result;
};

typedef struct
{
    /// Module callbacks
    const bt_svc_lea_bc_scan_evt_cb_t *p_evt_cb;
    /// Maximum scan result list size
    uint8_t max_result_present;
    /// Scan sync state
    uint8_t state;
    /// Scan user bitfield
    uint8_t scan_user_bf;
    /// Scan timer ID
    osTimerId scan_timer_id;
    /// Scan result list current size
    uint8_t scan_result_size;
    /// Scan timeout in second, 0 means forever
    uint16_t scan_timeout_s;
    /// Sync PA/BIS timeout in second, 0 means forever
    uint16_t sync_timeout_s;
    /// Scan result for bis src
    struct co_list_node scan_result_list;
    /// Sync select
    struct
    {
        /// Address info
        ble_bdaddr_t src_addr;
        /// Adv sid
        uint8_t adv_sid;
        /// Is encrypted
        bool encrypted;
        /// Sync err
        uint16_t err_code;
        /// Broadcast code
        uint8_t bcast_code[GAP_KEY_LEN];
    } select_src;
}bt_svc_lea_bc_scan_env_t;

/************************private variable defination************************/
uint8_t empty_bcast_id[3] = {0};
uint8_t empty_bcast_code[16] = {0};
static void bt_svc_lea_bc_scan_scan_timer_handler(void const *param);
osTimerDef(BT_SVC_SCAN_SCAN_TIMER, bt_svc_lea_bc_scan_scan_timer_handler);

static bt_svc_lea_bc_scan_env_t *p_bt_svc_lea_bc_scan_env = NULL;
/**********************private function declaration*************************/
int bt_svc_lea_bc_scan_open(const bt_svc_lea_bc_scan_init_cfg_t *p_init_cfg)
{
    uint16_t size = 0;

    if (p_bt_svc_lea_bc_scan_env != NULL)
    {
        return BT_STS_SUCCESS;
    }

    if (p_init_cfg == NULL ||
            p_init_cfg->max_result_present == 0)
    {
        return BT_STS_INVALID_PARM;
    }

    if (p_init_cfg->callback != NULL &&
            (p_init_cfg->callback ->cb_bcast_code_req == NULL ||
             p_init_cfg->callback ->cb_scan_result == NULL ||
             p_init_cfg->callback ->cb_scan_state == NULL ||
             p_init_cfg->callback ->cb_sync_state == NULL))
    {
        return BT_STS_INVALID_PARM;
    }

    size = sizeof(bt_svc_lea_bc_scan_env_t);

    p_bt_svc_lea_bc_scan_env = (bt_svc_lea_bc_scan_env_t *)bt_svc_base_buf_malloc(size);

    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    memset(p_bt_svc_lea_bc_scan_env, 0, size);
    // Scan result list
    INIT_LIST_HEAD(&p_bt_svc_lea_bc_scan_env->scan_result_list);
    // Scan result list capacity
    p_bt_svc_lea_bc_scan_env->max_result_present = p_init_cfg->max_result_present;
    // Store custom callbacks
    p_bt_svc_lea_bc_scan_env->p_evt_cb = p_init_cfg->callback;
    // Parameter for scan and sync
    p_bt_svc_lea_bc_scan_env->scan_timeout_s = p_init_cfg->scan_timeout_s;
    p_bt_svc_lea_bc_scan_env->sync_timeout_s = p_init_cfg->sync_timeout_s;
    // Scan timer
    p_bt_svc_lea_bc_scan_env->scan_timer_id =
        osTimerCreate(osTimer(BT_SVC_SCAN_SCAN_TIMER), osTimerOnce, NULL);

    if (p_bt_svc_lea_bc_scan_env->scan_timer_id == NULL)
    {
        bt_svc_base_buf_free((uint8_t *)p_bt_svc_lea_bc_scan_env);
        p_bt_svc_lea_bc_scan_env = NULL;
        return BT_STS_NO_RESOURCES;
    }

    if (p_init_cfg->callback == NULL)
    {
        bes_ble_datapath_server_register_event_cb(bt_svc_lea_bc_scan_dp_event_cb);
    }

    return BT_STS_SUCCESS;
}

int bt_svc_lea_bc_scan_close(void)
{
    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_SUCCESS;
    }

    if (BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state) != 0
            || BT_SVC_SCAN_GET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state) != 0)
    {
        return BT_STS_NOT_ALLOW;
    }

    // Scan result list clear
    bt_svc_lea_bc_scan_cleanup_scan_result_list();
    // Stop timer and delete it
    osTimerStop(p_bt_svc_lea_bc_scan_env->scan_timer_id);
    osTimerDelete(p_bt_svc_lea_bc_scan_env->scan_timer_id);

    bt_svc_base_buf_free((uint8_t *)p_bt_svc_lea_bc_scan_env);
    p_bt_svc_lea_bc_scan_env = NULL;

    return BT_STS_SUCCESS;
}

static uint8_t bt_svc_lea_bc_scan_get_scan_state(void)
{
    return BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state);
}

static void bt_svc_lea_bc_scan_send_scan_state(void)
{
    uint8_t scan_state = bt_svc_lea_bc_scan_get_scan_state();

    bes_ble_datapath_server_send_data_via_notification(&scan_state, sizeof(scan_state));
}

static void bt_svc_lea_bc_scan_send_scan_result(uint8_t src_lid, struct app_bis_src_scan_result *p_result)
{
    uint16_t size = sizeof(ble_bdaddr_t) + 7 * sizeof(uint8_t) + p_result->broadcast_name_len;

    uint8_t *value = bt_svc_base_buf_malloc(size);

    if (value)
    {
        value[0] = BT_SVC_SCAN_OP_SCAN_RESULT_NTF;
        value += sizeof(uint8_t);
        value[0] = src_lid;
        value += sizeof(uint8_t);
        memcpy(value, &p_result->src_addr, sizeof(ble_bdaddr_t));
        value += sizeof(ble_bdaddr_t);
        value[0] = p_result->adv_sid;
        value += sizeof(uint8_t);
        value[0] = BT_SVC_SCAN_ASCLL;
        value += sizeof(uint8_t);
        value[0] = p_result->broadcast_name_len;
        value += sizeof(uint8_t);
        memcpy(value, p_result->broadcast_name, p_result->broadcast_name_len);
        value += p_result->broadcast_name_len;
        value[0] = BT_SVC_SCAN_ASCLL;
        value += sizeof(uint8_t);
        /// TODO:extended descrptor
        value[0] = 0;
        value += sizeof(uint8_t);
        bes_ble_datapath_server_send_data_via_notification(value - size, size);
        bt_svc_base_buf_free(value - size);
    }
}

static uint8_t bt_svc_lea_bc_scan_get_auracast_state(void)
{
    uint8_t state = BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state);

    if (state == BT_SVC_SCAN_STATE_SYNC_IDLE)
    {
        state = BT_SVC_SCAN_STATE_IDLE;
    }
    else if (state == BT_SVC_SCAN_STATE_SYNCING)
    {
        state = BT_SVC_SCAN_STATE_BUSY;
    }
    else
    {
        state = BT_SVC_SCAN_STATE_RECV;
    }

    return state;
}

static void bt_svc_lea_bc_scan_send_src_select_state(bool need_op_present)
{
    uint16_t size = sizeof(ble_bdaddr_t) + (3 + need_op_present) * sizeof(uint8_t) + 0;

    uint8_t *value = bt_svc_base_buf_malloc(size);

    if (value)
    {
        if (need_op_present)
        {
            value[0] = BT_SVC_SCAN_OP_SCAN_RESULT_NTF;
            value += sizeof(uint8_t);
        }
        value[0] = bt_svc_lea_bc_scan_get_auracast_state();
        value += sizeof(uint8_t);
        value[0] = p_bt_svc_lea_bc_scan_env->select_src.err_code;
        value += sizeof(uint8_t);
        memcpy(value, &p_bt_svc_lea_bc_scan_env->select_src.src_addr, sizeof(ble_bdaddr_t));
        value += sizeof(ble_bdaddr_t);
        value[0] = p_bt_svc_lea_bc_scan_env->select_src.adv_sid;
        value += sizeof(uint8_t);
        /*memcpy(value, p_result->broadcast_name, p_result->broadcast_name_len);
        value += p_result->broadcast_name_len;*/
        bes_ble_datapath_server_send_data_via_notification(value - size, size);
        bt_svc_base_buf_free(value - size);
    }
}

static void bt_svc_lea_bc_scan_inform_upper_scan_state(bool started)
{
    if (p_bt_svc_lea_bc_scan_env->p_evt_cb != NULL && p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_scan_state != NULL)
    {
        p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_scan_state(started);
    }
}

static void bt_svc_lea_bc_scan_inform_upper_scan_result(bool src_lid, const struct app_bis_src_scan_result *p_result)
{
    if (p_bt_svc_lea_bc_scan_env->p_evt_cb != NULL && p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_scan_result != NULL)
    {
        p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_scan_result(src_lid, p_result);
    }
}

static void bt_svc_lea_bc_scan_inform_upper_sync_state(enum selfscan_sync_state sync_state, uint16_t err_code)
{
    if (p_bt_svc_lea_bc_scan_env->p_evt_cb != NULL && p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_sync_state != NULL)
    {
        p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_sync_state(&p_bt_svc_lea_bc_scan_env->select_src.src_addr,
                                                        p_bt_svc_lea_bc_scan_env->select_src.adv_sid,
                                                        sync_state, err_code);
    }
}

static void bt_svc_lea_bc_scan_inform_upper_bcast_code_req(bool src_lid)
{
    if (p_bt_svc_lea_bc_scan_env->p_evt_cb != NULL && p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_bcast_code_req != NULL)
    {
        p_bt_svc_lea_bc_scan_env->p_evt_cb->cb_bcast_code_req(src_lid);
    }
}

static int bt_svc_lea_bc_scan_tws_sync_start_scan_cmd(bool start)
{
    uint8_t scan_start_op = start ? BT_SVC_SCAN_TWS_OP_START_SCAN : BT_SVC_SCAN_TWS_OP_STOP_SCAN;

    return tws_ctrl_send_cmd(APP_TWS_CMD_SEND_BIS_SELFSCAN_INFO, &scan_start_op, sizeof(scan_start_op));
}

static int bt_svc_lea_bc_scan_tws_sync_start_sync_cmd(ble_bdaddr_t *p_addr, uint8_t adv_sid, const uint8_t *p_bcast_code)
{
    uint8_t buf[sizeof(ble_bdaddr_t) + 2 * sizeof(uint8_t) + GAP_KEY_LEN] = {0};

    uint8_t *ptr = buf;
    *ptr = BT_SVC_SCAN_TWS_OP_START_SYNC;
    ptr++;
    memcpy(ptr, p_addr, sizeof(ble_bdaddr_t));
    ptr += sizeof(ble_bdaddr_t);
    *ptr = adv_sid;
    ptr++;
    if (p_bcast_code)
    {
        memcpy(ptr, p_bcast_code, GAP_KEY_LEN);
    }

    return tws_ctrl_send_cmd(APP_TWS_CMD_SEND_BIS_SELFSCAN_INFO, buf, sizeof(buf));
}

static int bt_svc_lea_bc_scan_tws_sync_stop_sync_cmd(void)
{
    uint8_t buf[sizeof(uint8_t)] = {BT_SVC_SCAN_TWS_OP_STOP_SYNC};
    return tws_ctrl_send_cmd(APP_TWS_CMD_SEND_BIS_SELFSCAN_INFO, buf, sizeof(buf));
}

static bool bt_svc_lea_bc_scan_dp_rx_validation(const uint8_t *rx_data, uint16_t data_len)
{
    LOG_I("%p %d", rx_data, data_len);
    if (rx_data == NULL || data_len == 0)
    {
        return false;
    }

    switch (rx_data[0])
    {
        case BT_SVC_SCAN_OP_GET_SCAN_STATE:
        case BT_SVC_SCAN_OP_GET_SELECT_SRC:
        case BT_SVC_SCAN_OP_STOP_SYNC:
        {
            if (data_len != sizeof(uint8_t))
            {
                return false;
            }
        }
        break;
        // Stop scan
        case BT_SVC_SCAN_OP_SCAN_COMMAND:
        {
            if (data_len != 2 * sizeof(uint8_t) ||
                    rx_data[1] > BT_SVC_SCAN_SCAN_STOP)
            {
                return false;
            }
        }
        break;
        // Start sync
        case BT_SVC_SCAN_OP_SRC_SELECT_CMD:
        {
            /// TODO:
        }
        break;
        // Set broadcast code
        case BT_SVC_SCAN_OP_BCAST_CODE:
        {
            if (data_len != sizeof(uint8_t) + GAP_KEY_LEN)
            {
                return false;
            }
        }
        break;
        default:
            return false;
    }

    return true;
}

void bt_svc_lea_bc_scan_dp_rx_data_handler(const uint8_t *rx_data, uint16_t data_len)
{
    uint8_t opcode = rx_data[0];

    switch (opcode)
    {
        // Scan state
        case BT_SVC_SCAN_OP_GET_SCAN_STATE:
        {
            bt_svc_lea_bc_scan_send_scan_state();
        }
        break;
        // Src select state
        case BT_SVC_SCAN_OP_GET_SELECT_SRC:
        {
            bt_svc_lea_bc_scan_send_src_select_state(false);
        }
        break;
        // Stop scan
        case BT_SVC_SCAN_OP_SCAN_COMMAND:
        {
            if (rx_data[1] == BT_SVC_SCAN_SCAN_START)
            {
                bt_svc_lea_bc_scan_tws_sync_start_scan_cmd(true);
                bt_svc_lea_bc_scan_start_scan(BT_SVC_SCAN_SCAN_USER_APP, 0);
            }
            else if (rx_data[1] == BT_SVC_SCAN_SCAN_STOP)
            {
                bt_svc_lea_bc_scan_tws_sync_start_scan_cmd(false);
                bt_svc_lea_bc_scan_stop_scan(BT_SVC_SCAN_SCAN_USER_APP);
            }
        }
        break;
        // Start sync
        case BT_SVC_SCAN_OP_SRC_SELECT_CMD:
        {
            bt_svc_lea_bc_scan_start_sync(rx_data[1], data_len == GAP_KEY_LEN + 2 ? &rx_data[2] : NULL);
        }
        break;
        // Stop sync
        case BT_SVC_SCAN_OP_STOP_SYNC:
            bt_svc_lea_bc_scan_stop_sync();
            break;
        // Set broadcast code
        case BT_SVC_SCAN_OP_BCAST_CODE:
            bt_svc_lea_bc_scan_set_bcast_code(&rx_data[1]);
            break;
        default:
            break;
    }
}

static void bt_svc_lea_bc_scan_dp_event_cb(DP_EVENT_TYPE_E event_type, ble_if_app_dp_param_u *para_p)
{
    switch (event_type)
    {
        case DP_DATA_RECEIVED:
        {
            if (bt_svc_lea_bc_scan_dp_rx_validation(para_p->dp_recv_data.data, para_p->dp_recv_data.data_len) == false)
            {
                LOG_I("Invalid RX data");
                break;
            }

            bt_exec_async_2(true, bt_svc_lea_bc_scan_dp_rx_data_handler,
                                  bt_alloc_param_size(para_p->dp_recv_data.data, para_p->dp_recv_data.data_len),
                                  bt_fixed_param(para_p->dp_recv_data.data_len));
        }
        break;
        default:
            break;
    }
}

static void bt_svc_lea_bc_scan_scan_state_callback(bool scan_or_pa_sync, bool started, uint32_t param)
{
    if (scan_or_pa_sync == true && started == false)
    {
        osTimerStop(p_bt_svc_lea_bc_scan_env->scan_timer_id);
        p_bt_svc_lea_bc_scan_env->scan_user_bf = 0;
        BT_SVC_SCAN_SET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state, false);
        bt_svc_lea_bc_scan_inform_upper_scan_state(false);
    }

    uint8_t pa_lid = (param & 0xFF0000) >> 16;
    uint16_t err_code = (param & 0xFFFF) >> 16;

    // PA sync failed
    if (scan_or_pa_sync == false && started == false &&
            pa_lid == BT_SVC_SCAN_INVALID_SRC_LID)
    {
        BT_SVC_SCAN_SET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state ,BT_SVC_SCAN_STATE_SYNC_IDLE);

        bt_svc_lea_bc_scan_send_src_select_state(true);
        bt_svc_lea_bc_scan_inform_upper_sync_state(BT_SVC_SCAN_SYNC_FAILED, err_code);
    }
}

static bool bt_svc_lea_bc_scan_get_ad_ltv(const uint8_t *p_data_ltv, uint8_t total_len, uint8_t ad_type, const uint8_t **pp_ltv_get)
{
    const uint8_t *p_end = p_data_ltv + total_len;

    while (p_end > p_data_ltv)
    {
        if (p_data_ltv[1] == ad_type)
        {
            if (pp_ltv_get != NULL)
            {
                *pp_ltv_get = p_data_ltv;
                return true;
            }
        }

        p_data_ltv += p_data_ltv[0] + 1;
    }

    return false;
}

static bool bt_svc_lea_bc_scan_source_report_callback(ble_bdaddr_t *addr, uint8_t adv_sid, uint8_t *bcast_id,
                                                            uint8_t *adv_data, uint8_t adv_data_len, int8_t rssi)
{
    if (BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state) == 0)
    {
        return false;
    }

    uint8_t broadcast_name_len = 0;
    const uint8_t *p_bcast_name = NULL;

    if (bt_svc_lea_bc_scan_get_ad_ltv(adv_data, adv_data_len, BES_GAP_AD_TYPE_ADV_BCAST_NAME, &p_bcast_name))
    {
        broadcast_name_len = (p_bcast_name[0] - 1);
        p_bcast_name = p_bcast_name + 2;
    }
    else
    {
        LOG_D("no broadcast name");
    }

    uint16_t status = BT_STS_SUCCESS;

    uint16_t size = (sizeof(struct app_bis_src_scan_result) + broadcast_name_len);

    struct app_bis_src_scan_result *p_result = (struct app_bis_src_scan_result *)bt_svc_base_buf_malloc(size);

    if (p_result != NULL)
    {
        memset(p_result, 0, size);
        p_result->adv_sid = adv_sid;
        p_result->src_addr = *addr;
        memcpy(p_result->broadcast_id, bcast_id, sizeof(p_result->broadcast_id));
        p_result->broadcast_name_len = broadcast_name_len;

        if (p_bcast_name != NULL)
        {
            memcpy(p_result->broadcast_name, p_bcast_name, broadcast_name_len);
        }

        status = bt_svc_lea_bc_scan_store_scan_result_into_list(p_result);

        if (status == BT_STS_SUCCESS)
        {
            bt_svc_lea_bc_scan_send_scan_result(p_bt_svc_lea_bc_scan_env->scan_result_size - 1, p_result);
            bt_svc_lea_bc_scan_inform_upper_scan_result(p_bt_svc_lea_bc_scan_env->scan_result_size - 1, p_result);
        }

        bt_svc_base_buf_free((uint8_t *)p_result);

        LOG_I("store result: %d", status);
    }

    return false;
}

static void bt_svc_lea_bc_scan_sink_receive_md_callback(uint8_t subgrp_lid, uint8_t *buf, uint8_t buf_len)
{
    LOG_I("subgrp_lid %d", subgrp_lid);
}

static void bt_svc_lea_bc_scan_sink_started_handler(uint8_t grp_lid)
{
    LOG_I("grp_lid %d sink started", grp_lid);
    BT_SVC_SCAN_SET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state,BT_SVC_SCAN_STATE_SYNCED);

    bt_svc_lea_bc_scan_send_src_select_state(true);
    bt_svc_lea_bc_scan_inform_upper_sync_state(BT_SVC_SCAN_SYNC_SUCCESS, 0);
}

static void bt_svc_lea_bc_scan_sink_stopped_handler(uint8_t grp_lid, uint16_t err_code)
{
    struct bt_svc_lea_bc_scan_src *p_scan_result = NULL;
    LOG_I("grp_lid %d sink stopped %d", grp_lid, err_code);
    p_bt_svc_lea_bc_scan_env->select_src.err_code = err_code;

    if (err_code == BT_LL_ERR_TERMINATED_MIC_FAILURE)
    {
        p_bt_svc_lea_bc_scan_env->select_src.encrypted = true;

        p_scan_result = bt_svc_lea_bc_scan_get_scan_result_by_addr_info(&p_bt_svc_lea_bc_scan_env->select_src.src_addr,
                                                                      p_bt_svc_lea_bc_scan_env->select_src.adv_sid);

        if (p_scan_result != NULL)
        {
            p_scan_result->scan_result.encrypted = true;
        }
    }

    BT_SVC_SCAN_SET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state, BT_SVC_SCAN_STATE_SYNC_IDLE);

    bt_svc_lea_bc_scan_send_src_select_state(true);
    bt_svc_lea_bc_scan_inform_upper_sync_state(BT_SVC_SCAN_SYNC_FAILED, err_code);
}

static int bt_svc_lea_bc_scan_start_scan(uint8_t user_bf, uint16_t scan_timeout_10ms)
{
    if (bt_defer_curr_func_2(bt_svc_lea_bc_scan_start_scan,
                             bt_fixed_param(user_bf),
                             bt_fixed_param(scan_timeout_10ms)))
    {
        return BT_STS_PENDING;
    }

    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_NOT_READY;
    }

    p_bt_svc_lea_bc_scan_env->scan_user_bf |= user_bf;

    if (osTimerIsRunning(p_bt_svc_lea_bc_scan_env->scan_timer_id))
    {
        osTimerStop(p_bt_svc_lea_bc_scan_env->scan_timer_id);
    }

    if (scan_timeout_10ms != 0)
    {
        osTimerStart(p_bt_svc_lea_bc_scan_env->scan_timer_id, scan_timeout_10ms * 10);
    }

    if (BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state) != 0)
    {
        return BT_STS_SUCCESS;
    }

    // Clear cache
    bt_svc_lea_bc_scan_cleanup_scan_result_list();

    bes_ble_bis_sink_start_param_t param =
    {
        .ch_bf = 0,
        .bc_id = empty_bcast_id,
        .bc_code = empty_bcast_id,
        .event_callback =
        {
            .bis_sink_scan_state_cb    = bt_svc_lea_bc_scan_scan_state_callback,
            .bis_sink_select_source    = bt_svc_lea_bc_scan_source_report_callback,
            .bis_sink_started_callback = bt_svc_lea_bc_scan_sink_started_handler,
            .bis_sink_stoped_callback  = bt_svc_lea_bc_scan_sink_stopped_handler,
            .bis_sink_metadata_cb      = bt_svc_lea_bc_scan_sink_receive_md_callback,
        },
    };

    bes_ble_bis_sink_start(&param);

    BT_SVC_SCAN_SET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state, true);
    bt_svc_lea_bc_scan_inform_upper_scan_state(true);

    return BT_STS_SUCCESS;
}

static int bt_svc_lea_bc_scan_stop_scan(uint8_t user_bf)
{
    if (bt_defer_curr_func_1(bt_svc_lea_bc_scan_stop_scan, bt_fixed_param(user_bf)))
    {
        return BT_STS_PENDING;
    }

    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_NOT_READY;
    }

    p_bt_svc_lea_bc_scan_env->scan_user_bf &= ~user_bf;

    if (p_bt_svc_lea_bc_scan_env->scan_user_bf != 0)
    {
        LOG_I("scan user bf %x", p_bt_svc_lea_bc_scan_env->scan_user_bf);
        return BT_STS_BUSY;
    }

    if (BT_SVC_SCAN_GET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state) == 0)
    {
        return BT_STS_SUCCESS;
    }

    osTimerStop(p_bt_svc_lea_bc_scan_env->scan_timer_id);

    bes_ble_bis_stop_scan();

    BT_SVC_SCAN_SET_SCAN_STATE(p_bt_svc_lea_bc_scan_env->state, false);
    bt_svc_lea_bc_scan_inform_upper_scan_state(false);

    return BT_STS_SUCCESS;
}

static int bt_svc_lea_bc_scan_start_sync_impl(ble_bdaddr_t *p_addr, uint8_t adv_sid, bool is_enc, const uint8_t *p_bcast_code)
{
    p_bt_svc_lea_bc_scan_env->select_src.src_addr = *p_addr;
    p_bt_svc_lea_bc_scan_env->select_src.adv_sid = adv_sid;
    p_bt_svc_lea_bc_scan_env->select_src.encrypted = is_enc;

    if (p_bcast_code != NULL)
    {
        memcpy(p_bt_svc_lea_bc_scan_env->select_src.bcast_code, p_bcast_code, GAP_KEY_LEN);
        bes_ble_bis_sink_set_src_id_key(NULL, p_bt_svc_lea_bc_scan_env->select_src.bcast_code);
    }

    bt_svc_lea_bc_scan_start_scan(BT_SVC_SCAN_SCAN_USER_SYNC,
                                p_bt_svc_lea_bc_scan_env->sync_timeout_s * 100);

    bes_ble_bis_scan_pa_sync_with_to((ble_bdaddr_t *)p_addr, adv_sid, p_bt_svc_lea_bc_scan_env->sync_timeout_s);

    BT_SVC_SCAN_SET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state, BT_SVC_SCAN_STATE_SYNCING);

    bt_svc_lea_bc_scan_inform_upper_sync_state(BT_SVC_SCAN_SYNC_RUNNING, 0);

    return BT_STS_SUCCESS;
}

static int bt_svc_lea_bc_scan_start_sync(uint8_t select_src_lid, const uint8_t *p_bcast_code)
{
    if (bt_defer_curr_func_2(bt_svc_lea_bc_scan_start_sync,
                             bt_fixed_param(select_src_lid),
                             bt_alloc_param_size(p_bcast_code, GAP_KEY_LEN)))
    {
        return BT_STS_PENDING;
    }

    struct bt_svc_lea_bc_scan_src *p_src_to_sync = NULL;

    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_NOT_READY;
    }

    if (BT_SVC_SCAN_GET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state) != 0)
    {
        LOG_I("sync state %x", BT_SVC_SCAN_GET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state));
        return BT_STS_BUSY;
    }

    LOG_I("select src_lid %d", select_src_lid);

    p_src_to_sync = bt_svc_lea_bc_scan_get_scan_result_by_src_lid(select_src_lid);

    if (p_src_to_sync == NULL)
    {
        return BT_STS_NOT_FOUND;
    }

    LOG_I("adv sid %d enc %d", p_src_to_sync->scan_result.adv_sid,
          p_src_to_sync->scan_result.encrypted);
    LOG_I("bcastid %d %d %d", p_src_to_sync->scan_result.broadcast_id[0],
          p_src_to_sync->scan_result.broadcast_id[1],
          p_src_to_sync->scan_result.broadcast_id[2]);

    p_bt_svc_lea_bc_scan_env->select_src.src_addr = p_src_to_sync->scan_result.src_addr;
    p_bt_svc_lea_bc_scan_env->select_src.adv_sid = p_src_to_sync->scan_result.adv_sid;
    p_bt_svc_lea_bc_scan_env->select_src.encrypted = p_src_to_sync->scan_result.encrypted;

    if (p_bcast_code == NULL && p_src_to_sync->scan_result.encrypted == true)
    {
        p_bt_svc_lea_bc_scan_env->select_src.err_code = BT_LL_ERR_TERMINATED_MIC_FAILURE;
        bt_svc_lea_bc_scan_send_src_select_state(true);
        bt_svc_lea_bc_scan_inform_upper_bcast_code_req(select_src_lid);
        return BT_STS_REQUEST_CENTRAL_ENCRYPT;
    }

    bt_svc_lea_bc_scan_tws_sync_start_sync_cmd(&p_src_to_sync->scan_result.src_addr,
                                             p_src_to_sync->scan_result.adv_sid,
                                             p_bcast_code);
    bt_svc_lea_bc_scan_start_sync_impl(&p_src_to_sync->scan_result.src_addr,
                                     p_src_to_sync->scan_result.adv_sid,
                                     p_src_to_sync->scan_result.encrypted,
                                     p_bcast_code);
    return BT_STS_SUCCESS;
}

static int bt_svc_lea_bc_scan_stop_sync_impl(void)
{
    if (BT_SVC_SCAN_GET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state) == 0)
    {
        return BT_STS_SUCCESS;
    }

    bes_ble_bis_sink_stop();

    return BT_STS_SUCCESS;
}

static int bt_svc_lea_bc_scan_stop_sync(void)
{
    if (bt_defer_curr_func_0(bt_svc_lea_bc_scan_stop_sync))
    {
        return BT_STS_PENDING;
    }

    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return BT_STS_NOT_READY;
    }

    bt_svc_lea_bc_scan_tws_sync_stop_sync_cmd();

    return bt_svc_lea_bc_scan_stop_sync_impl();
}

static int bt_svc_lea_bc_scan_set_bcast_code(const uint8_t *bcast_code)
{
    if (bt_defer_curr_func_1(bt_svc_lea_bc_scan_set_bcast_code,
                             bt_alloc_param_size(bcast_code, GAP_KEY_LEN)))
    {
        return BT_STS_PENDING;
    }

    if (bcast_code == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    // Restart sync
    if (p_bt_svc_lea_bc_scan_env->select_src.err_code != BT_LL_ERR_TERMINATED_MIC_FAILURE)
    {
        return BT_STS_NOT_ALLOW;
    }

    if (BT_SVC_SCAN_GET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state) == BT_SVC_SCAN_STATE_SYNC_IDLE)
    {
        memcpy(p_bt_svc_lea_bc_scan_env->select_src.bcast_code, bcast_code, GAP_KEY_LEN);
    }
    else
    {
        LOG_I("Invalid sync state to set bcast code");
        return BT_STS_NOT_ALLOW;
    }

    // Restart sync
    //if (p_bt_svc_lea_bc_scan_env->select_src.err_code == BT_LL_ERR_TERMINATED_MIC_FAILURE)
    {
        bes_ble_bis_sink_set_src_id_key(NULL, p_bt_svc_lea_bc_scan_env->select_src.bcast_code);

        bes_ble_bis_scan_pa_sync_with_to(&p_bt_svc_lea_bc_scan_env->select_src.src_addr,
                                         p_bt_svc_lea_bc_scan_env->select_src.adv_sid,
                                         p_bt_svc_lea_bc_scan_env->sync_timeout_s);

        BT_SVC_SCAN_SET_SYNC_STATE(p_bt_svc_lea_bc_scan_env->state, BT_SVC_SCAN_STATE_SYNCING);

        bt_svc_lea_bc_scan_inform_upper_sync_state(BT_SVC_SCAN_SYNC_RUNNING, 0);
    }

    return BT_STS_SUCCESS;
}

void bt_svc_lea_bc_scan_tws_sync_info_recv_handler(uint8_t *p_info, uint16_t len)
{
    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return;
    }

    LOG_I("op %x", p_info[0]);

    switch (p_info[0])
    {
        case BT_SVC_SCAN_TWS_OP_START_SCAN:
        {
            bt_svc_lea_bc_scan_start_scan(BT_SVC_SCAN_SCAN_USER_APP, 0);
        }
        break;
        case BT_SVC_SCAN_TWS_OP_STOP_SCAN:
        {
            bt_svc_lea_bc_scan_stop_scan(BT_SVC_SCAN_SCAN_USER_APP);
        }
        break;
        case BT_SVC_SCAN_TWS_OP_START_SYNC:
        {
            // Skip opcode
            p_info++;
            ble_bdaddr_t *p_addr = (ble_bdaddr_t *)p_info;
            p_info += sizeof(ble_bdaddr_t);
            uint8_t adv_sid = p_info[0];
            p_info += sizeof(uint8_t);
            bool is_enc = p_info[0];
            p_info += sizeof(uint8_t);
            uint8_t *bcast_code = p_info;
            bt_svc_lea_bc_scan_stop_sync_impl();
            bt_exec_async_4(true, bt_svc_lea_bc_scan_start_sync_impl,
                                  bt_alloc_param(p_addr),
                                  bt_fixed_param(adv_sid),
                                  bt_fixed_param(is_enc),
                                  bt_alloc_param_size(bcast_code, GAP_KEY_LEN));
        }
        break;
        case BT_SVC_SCAN_TWS_OP_STOP_SYNC:
        {
            bt_svc_lea_bc_scan_stop_sync_impl();
        }
        break;
    }
}

static void bt_svc_lea_bc_scan_scan_timer_handler(void const *param)
{
    if (p_bt_svc_lea_bc_scan_env == NULL)
    {
        return;
    }

    LOG_D("%s", __func__);

    bt_svc_lea_bc_scan_stop_scan(BT_SVC_SCAN_SCAN_USER_APP | BT_SVC_SCAN_SCAN_USER_SYNC);
}

static void bt_svc_lea_bc_scan_cleanup_scan_result_list(void)
{
    // Scan result list clear
    struct co_list_node *p, *n;
    struct co_list_node *p_result_list = &p_bt_svc_lea_bc_scan_env->scan_result_list;

    // Check all records in this list
    colist_iterate_safe(p, n, p_result_list)
    {
        colist_delete(p);
    }
}

static uint16_t bt_svc_lea_bc_scan_store_scan_result_into_list(const struct app_bis_src_scan_result *scan_result)
{
    struct bt_svc_lea_bc_scan_src *src_node = NULL;
    struct co_list_node *p_result_list = &p_bt_svc_lea_bc_scan_env->scan_result_list;
    uint16_t size = (sizeof(*src_node) + scan_result->broadcast_name_len);

    if (bt_svc_lea_bc_scan_get_scan_result_by_addr_info(&scan_result->src_addr, scan_result->adv_sid))
    {
        return BT_STS_ALREADY_EXIST;
    }

    src_node = (struct bt_svc_lea_bc_scan_src *)bt_svc_base_buf_malloc(size);

    if (src_node == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    memcpy(&src_node->scan_result, scan_result, sizeof(*scan_result) + scan_result->broadcast_name_len);

    if (p_bt_svc_lea_bc_scan_env->scan_result_size >= p_bt_svc_lea_bc_scan_env->max_result_present)
    {
#if 0
        src_node_tail = colist_structure(p_result_list->prev, struct bt_svc_lea_bc_scan_src, node_head);
        colist_delete(p_result_list->prev);
        bt_svc_base_buf_free(src_node_tail);
        p_bt_svc_lea_bc_scan_env->scan_result_size--;
#else
        return BT_STS_QUEUE_FULL;
#endif
    }

    colist_addto_head(&(src_node->node_head), p_result_list);

    p_bt_svc_lea_bc_scan_env->scan_result_size++;

    LOG_I("now list size:%d max:%d", p_bt_svc_lea_bc_scan_env->scan_result_size, p_bt_svc_lea_bc_scan_env->max_result_present);

    return BT_STS_SUCCESS;
}

static struct bt_svc_lea_bc_scan_src *bt_svc_lea_bc_scan_get_scan_result_by_src_lid(uint8_t src_lid_input)
{
    uint8_t src_id = 0;
    struct co_list_node *p, *n;
    struct co_list_node *p_result_list = &p_bt_svc_lea_bc_scan_env->scan_result_list;
    struct bt_svc_lea_bc_scan_src *src_node = NULL;

    // Check all records in this list
    colist_iterate_safe(p, n, p_result_list)
    {
        if (src_id == src_lid_input)
        {
            src_node = colist_structure(p, struct bt_svc_lea_bc_scan_src, node_head);
            break;
        }

        src_id++;
    }

    return src_node;
}

static struct bt_svc_lea_bc_scan_src *bt_svc_lea_bc_scan_get_scan_result_by_addr_info(const ble_bdaddr_t *p_src_addr, uint8_t adv_sid)
{
    struct co_list_node *p, *n;
    struct co_list_node *p_result_list = &p_bt_svc_lea_bc_scan_env->scan_result_list;
    struct bt_svc_lea_bc_scan_src *src_node = NULL;
    struct app_bis_src_scan_result *p_result = NULL;

    if (p_src_addr == NULL)
    {
        return NULL;
    }

    // Check all records in this list
    colist_iterate_safe(p, n, p_result_list)
    {
        src_node = colist_structure(p, struct bt_svc_lea_bc_scan_src, node_head);
        p_result = &src_node->scan_result;

        if (p_result->adv_sid != adv_sid ||
                memcmp(p_src_addr, &p_result->src_addr, sizeof(p_result->src_addr)) != 0)
        {
            continue;
        }

        return src_node;
    }

    return NULL;
}


#ifdef BT_SERVICE_TEST_ENABLE
/************************private variable defination************************/
static void bt_svc_lea_bc_scan_init_handler(const char* param, uint32_t param_len)
{
    // Store max 10
    // 5s scan timeout
    // 5s sync timeout
    bt_svc_lea_bc_scan_init_cfg_t init_cfg = {10, 5, 5};
    bt_svc_lea_bc_scan_open(&init_cfg, NULL);
}

static void bt_svc_lea_bc_scan_dp_rx_from_uart_handler(uint8_t *p_data, uint16_t len)
{
    bt_exec_async_2(true, bt_svc_lea_bc_scan_dp_rx_data_handler,
                                  bt_alloc_param_size(p_data, len),
                                  bt_fixed_param(len));
}

static void bt_svc_lea_bc_scan_start_scan_cmd_handler(const char* param, uint32_t param_len)
{
    uint8_t start_scan[] = {BT_SVC_SCAN_OP_SCAN_COMMAND, BT_SVC_SCAN_SCAN_START};
    bt_svc_lea_bc_scan_dp_rx_from_uart_handler(start_scan, sizeof(start_scan));
}

static void bt_svc_lea_bc_scan_stop_scan_cmd_handler(const char* param, uint32_t param_len)
{
    uint8_t stop_scan[] = {BT_SVC_SCAN_OP_SCAN_COMMAND, BT_SVC_SCAN_SCAN_STOP};
    bt_svc_lea_bc_scan_dp_rx_from_uart_handler(stop_scan, sizeof(stop_scan));
}

static void bt_svc_lea_bc_scan_start_sync_cmd_handler(const char* param, uint32_t param_len)
{
    if (param == 0 || param_len == 0)
    {
        return;
    }

    uint8_t start_sync[2 + GAP_KEY_LEN] = {BT_SVC_SCAN_OP_SRC_SELECT_CMD};
    uint8_t sync_lid = *(uint8_t *)param - '0';
    uint8_t *bcast_code = param_len >= GAP_KEY_LEN + 1 ? (uint8_t *)param + 1 : NULL;

    start_sync[1] = sync_lid;
    if (bcast_code)
    {
        memcpy(start_sync + 2, bcast_code, GAP_KEY_LEN);
    }

    bt_svc_lea_bc_scan_dp_rx_from_uart_handler(start_sync, sizeof(start_sync));
}

static void bt_svc_lea_bc_scan_stop_sync_cmd_handler(const char* param, uint32_t param_len)
{
    uint8_t stop_sync[] = {BT_SVC_SCAN_OP_STOP_SYNC};
    bt_svc_lea_bc_scan_dp_rx_from_uart_handler(stop_sync, sizeof(stop_sync));
}

static void bt_svc_lea_bc_scan_set_bcast_code_cmd_handler(const char* param, uint32_t param_len)
{
    uint8_t set_bcast_code[1 + GAP_KEY_LEN] = {BT_SVC_SCAN_OP_BCAST_CODE};

    uint8_t *bcast_code = param_len >= GAP_KEY_LEN ? (uint8_t *)param : NULL;

    if (bcast_code)
    {
        memcpy(set_bcast_code + 1, bcast_code, GAP_KEY_LEN);
    }

    bt_svc_lea_bc_scan_dp_rx_from_uart_handler(set_bcast_code, sizeof(set_bcast_code));
}

static const bt_svc_base_dbg_cmd_table_t bt_svc_bc_scan_cmd_tab[] =
{
    {"init", bt_svc_lea_bc_scan_init_handler},
    {"scan_start", bt_svc_lea_bc_scan_start_scan_cmd_handler},
    {"scan_stop", bt_svc_lea_bc_scan_stop_scan_cmd_handler},
    {"sync_start", bt_svc_lea_bc_scan_start_sync_cmd_handler},
    {"sync_stop", bt_svc_lea_bc_scan_stop_sync_cmd_handler},
    {"bcast_code", bt_svc_lea_bc_scan_set_bcast_code_cmd_handler},
};

void bt_svc_lea_bc_scan_cmd_init(void)
{
    bt_svc_base_dbg_cmd_table_add(
        sizeof(bt_svc_bc_scan_cmd_tab)/sizeof(bt_svc_bc_scan_cmd_tab[0]),
        &bt_svc_bc_scan_cmd_tab);
}

void bt_svc_lea_bc_scan_cmd_deinit(void)
{
    bt_svc_base_dbg_cmd_table_delete(bt_svc_bc_scan_cmd_tab);
}
#endif /* BT_SERVICE_TEST_ENABLE */

void bt_svc_lea_bc_scan_open()
{
    bt_svc_lea_bc_scan_open();

#ifdef BT_SERVICE_TEST_ENABLE
    bt_svc_lea_bc_scan_cmd_init();
#endif
}

void bt_svc_lea_bc_scan_close()
{
    bt_svc_lea_bc_scan_close();

#ifdef BT_SERVICE_TEST_ENABLE
    bt_svc_lea_bc_scan_cmd_deinit();
#endif
}

#endif
