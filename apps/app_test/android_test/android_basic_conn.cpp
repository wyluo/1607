/**
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */
/*****************************header include********************************/
#include <stdio.h>
#include <string.h>

#include "nvrecord_bt.h"
#include "gap_service.h"
#include "bes_me_api.h"
#include "adapter_service.h"

#include "android_test.h"

/****************************Macro defination*******************************/

/****************************Type defination********************************/
typedef struct
{
    uint8_t bt_addr[6];
    uint8_t adv_hdl;
    uint16_t ble_conn_hdl;
} android_basic_conn_env_t;
/****************************Function declaration***************************/

/****************************Variable defination****************************/
android_basic_conn_env_t basic_conn_env = {0};

/****************************Private function implementation****************/
static void basic_conn_enable_pairing(int argc, char *argv[])
{
    int ret;
    int err = RESULT_BUSY_ERR;
    static const btif_access_mode_info_t info = {0x800, 0x12, 0x800, 0x12};

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    ret = bes_bt_me_set_accessible_mode(BTIF_BAM_GENERAL_ACCESSIBLE,&info);
    if (ret && (ret != BT_STS_PENDING))
    {
        LOG_E("enable pairing fail err=%d", ret);
        err = RESULT_BT_STACK_ERR;
    }
    else
    {
        err = RESULT_NO_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "enable_pairing", "none", basic_conn_enable_pairing);

static void basic_conn_disable_pairing(int argc, char *argv[])
{
    int ret;
    int err = RESULT_BUSY_ERR;
    static const btif_access_mode_info_t info = {0x800, 0x12, 0x800, 0x12};

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    ret = bes_bt_me_set_accessible_mode(BTIF_BAM_NOT_ACCESSIBLE, &info);
    if (ret && (ret != BT_STS_PENDING))
    {
        LOG_E("enable pairing fail err=%d", ret);
        err = RESULT_BT_STACK_ERR;
    }
    else
    {
        err = RESULT_NO_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "disable_pairing", "none", basic_conn_disable_pairing);

static void basic_conn_connect(int argc, char *argv[]);
static void bt_acl_state_change_callback(const bt_bdaddr_t *bd_addr, bt_adapter_event_t event, bt_adapter_callback_param_t param)
{
    switch(event)
    {
        case BT_EVENT_ACL_CONNECT_REQ:
            break;
        case BT_EVENT_ACL_OPENED:
            if (!memcmp(bd_addr->address, basic_conn_env.bt_addr, 6))
            {
                int err;
                if (para)
                {
                    err = RESULT_BT_STACK_ERR;
                }
                else
                {
                    err = RESULT_NO_ERR;
                }
                memset(basic_conn_env.bt_addr, 0, 6);
                cmd_run_unlock(CMD_GET_FUNC_USER(basic_conn_connect));
                RESULT_PRINTF(err);
            }
            break;
        case BT_EVENT_ACL_CLOSED:
            if (!memcmp(bd_addr->address, basic_conn_env.bt_addr, 6))
            {
                int err;
                if ((para) && (para != 0x16))
                {
                    err = RESULT_BT_STACK_ERR;
                }
                else
                {
                    err = RESULT_NO_ERR;
                }
                memset(basic_conn_env.bt_addr, 0, 6);
                cmd_run_unlock(CMD_GET_FUNC_USER(basic_conn_connect));
                RESULT_PRINTF(err);
            }
            break;
        default:
            TRACE(2, "unknown type %d, err %d", type, para);
            break;
    }
}

static void basic_conn_connect(int argc, char *argv[])
{
    int ret;
    int err = RESULT_BUSY_ERR;
    bt_bdaddr_t bt_addr = {0};

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    cmd_char_to_hex(argv[1], bt_addr.address);
    bt_adapter_init(bt_acl_state_change_callback);
    ret = bt_adapter_create_bond(&bt_addr);
    if (ret)
    {
        err = RESULT_BT_STACK_ERR;
        RESULT_PRINTF(err);
        cmd_run_unlock(CMD_GET_USER());
    }
    else
    {
        memcpy(basic_conn_env.bt_addr, bt_addr.address, 6);
        err = RESULT_NO_ERR;
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "connect", "none", basic_conn_connect);

static void basic_conn_disconnect(int argc, char *argv[])
{
    int ret;
    int err = RESULT_BUSY_ERR;
    bt_bdaddr_t bt_addr = {0};

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    cmd_char_to_hex(argv[1], bt_addr.address);
    bt_adapter_init(bt_acl_state_change_callback);
    ret = bt_adapter_disconnect_acl(&bt_addr);
    if (ret)
    {
        err = RESULT_BT_STACK_ERR;
        RESULT_PRINTF(err);
        cmd_run_unlock(CMD_GET_USER());
    }
    else
    {
        memcpy(basic_conn_env.bt_addr, bt_addr.address, 6);
        err = RESULT_NO_ERR;
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "disconnect", "none", basic_conn_disconnect);

static void basic_conn_get_paired_device(int argc, char *argv[])
{
    bool ret;
    int err = RESULT_BUSY_ERR;
    uint8_t addr[6] = {0};
    char addr_string[13] = {0};
    nvrec_btdevicerecord *nv_dev = NULL;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    for (int i=0; i< BT_DEVICE_NUM; ++i)
    {
        ret = bes_bt_get_remote_dev_addr_by_device_id(i, addr);
        if (ret)
        {
            cmd_hex_to_char(addr, 6, addr_string);
            nv_record_btdevicerecord_find((bt_bdaddr_t *)addr, &nv_dev);
            RESULT_PRINTF_INFO("/***************DEV %d info***************/", i);
            RESULT_PRINTF_INFO("addr: %s", addr_string);
            RESULT_PRINTF_INFO("name: %s", nv_dev->record.remote_dev_name);
            RESULT_PRINTF_INFO("/*****************************************/");
        }
    }

    err = RESULT_NO_ERR;
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "get_paired_device", "none", basic_conn_get_paired_device);

static void basic_conn_clear_paired_device(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    err = RESULT_NOT_SUPPORT_ERR;
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "clear_paired_device", "none", basic_conn_clear_paired_device);

int basic_conn_gap_adv_callback(uintptr_t adv, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    LOG_I("ble adv report, event=%d", event);
    switch (event)
    {
        case GAP_ADV_EVENT_STARTED:
            LOG_I("ble adv start, adv=%p, error_code=%d", (void *)adv, param.adv_started->error_code);
            break;
        case GAP_ADV_EVENT_STOPPED:
            LOG_I("ble adv stop, adv=%p, error_code=%d", (void *)adv, param.adv_stopped->error_code);
            break;
        case GAP_ADV_EVENT_SET_DATA:
            LOG_I("ble adv set data, adv=%p, error_code=%d", (void *)adv, param.adv_set_data->error_code);
            break;
        case GAP_ADV_EVENT_CONN_OPENED:
            LOG_I("ble adv connection, adv=%p, error_code=%d, conn_hdl=0x%x", (void *)adv, param.conn_opened->error_code,
                param.conn_opened->connhdl);
            DUMP8("%02x ", &param.conn_opened->peer_addr, sizeof(param.conn_opened->peer_addr));
            break;
        case GAP_ADV_EVENT_CONN_CLOSED:
            LOG_I("ble adv disconnection, adv=%p, error_code=%d, conn_hdl=0x%x", (void *)adv, param.conn_closed->error_code,
                param.conn_closed->connhdl);
            DUMP8("%02x ", &param.conn_closed->peer_addr, sizeof(param.conn_closed->peer_addr));
            break;
        default:
            break;
    }

    return 0;
}

static void basic_conn_ble_adv_start(int argc, char *argv[])
{
    uint8_t adv_hdl;
    uint8_t adv_data[] = {0x02, 0x01, 0x06};
    int err = RESULT_BUSY_ERR;
    gap_adv_param_t param = {0};

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    param.connectable = 1;
    param.scannable = 1;
    param.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    adv_hdl = gap_set_adv_parameters(&param, basic_conn_gap_adv_callback);
    if (adv_hdl != GAP_INVALID_ADV_HANDLE)
    {
        gap_set_ext_adv_data(adv_hdl, GAP_ADV_DATA_COMPLETE, adv_data, sizeof(adv_data));
        gap_enable_advertising(adv_hdl, 0, 0);
        basic_conn_env.adv_hdl = adv_hdl;
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("start adv fail adv_hdl=%x", adv_hdl);
        err = RESULT_BT_STACK_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_adv_start", "none", basic_conn_ble_adv_start);


static void basic_conn_ble_adv_stop(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;
    bt_status_t state;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    state = gap_disable_advertising(basic_conn_env.adv_hdl, 0, GAP_ADV_DISABLE_BY_NONE);
    if (BT_STS_SUCCESS == state)
    {
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("stop adv fail state=%x", state);
        err = RESULT_BT_STACK_ERR;
    }

    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_adv_stop", "none", basic_conn_ble_adv_stop);

static int basic_conn_gap_scan_callback(uintptr_t scan, gap_scan_event_t event, gap_scan_callback_param_t param)
{
    LOG_I("ble scan report, event=%d", event);
    switch (event)
    {
        case GAP_SCAN_EVENT_STARTED:
            LOG_I("ble scan start, scan=%p, error_code=%d", (void *)scan, param.scan_started->error_code);
            break;
        case GAP_SCAN_EVENT_STOPPED:
            LOG_I("ble scan stop, scan=%p, error_code=%d", (void *)scan, param.scan_stopped->error_code);
            break;
        case GAP_SCAN_EVENT_ADV_REPORT:
            LOG_I("ble scan report, scan=%p", (void *)scan);
            DUMP8("%02x ", &param.adv_report->peer_addr, sizeof(param.adv_report->peer_addr));
            DUMP8("%02x ", param.adv_report->data, param.adv_report->data_length);
            break;
        case GAP_SCAN_EVENT_PA_SYNC_ESTABLISHED:
            break;
        case GAP_SCAN_EVENT_PA_SYNC_TERMINATED:
            break;
        case GAP_SCAN_EVENT_PA_REPORT:
            break;
        case GAP_SCAN_EVENT_BIG_INFO_REPORT:
            break;
        default:
            LOG_I("ble scan report, unkonw event=%d", event);
    }

    return 0;
}

static void basic_conn_ble_scan_start(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;
    bt_status_t state;
    gap_scan_param_t scan_param;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    memset(&scan_param, 0, sizeof(scan_param));
    scan_param.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    state = gap_start_scanning(&scan_param, basic_conn_gap_scan_callback);
    if (BT_STS_SUCCESS == state)
    {
        gap_set_ext_scan_enable(GAP_DUP_FILTER_DISABLE, 0, 0);
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("start scan fail state=%x", state);
        err = RESULT_BT_STACK_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());
    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_scan_start", "none", basic_conn_ble_scan_start);


static void basic_conn_ble_scan_stop(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;
    bt_status_t state;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    state = gap_disable_scanning();
    if (BT_STS_SUCCESS == state)
    {
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("stop scan fail state=%x", state);
        err = RESULT_BT_STACK_ERR;
    }

    err = RESULT_NOT_SUPPORT_ERR;
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_scan_stop", "none", basic_conn_ble_scan_stop);

static int basic_conn_gap_init_callback(uintptr_t init, gap_init_event_t event, gap_init_callback_param_t param)
{
    LOG_I("ble ble_establish report, event=%d", event);
    switch (event)
    {
        case GAP_INIT_EVENT_INIT_STARTED:
            LOG_I("ble ble_establish start, init=%p, error_code=%d", (void *)init, param.init_started->error_code);
            break;
        case GAP_INIT_EVENT_INIT_STOPPED:
            LOG_I("ble ble_establish stop, init=%p, error_code=%d", (void *)init, param.init_started->error_code);
            break;
        case GAP_INIT_EVENT_CONN_OPENED:
            LOG_I("ble ble_establish, adv=%p, error_code=%d, conn_hdl=0x%x", (void *)init, param.conn_opened->error_code,
                param.conn_opened->connhdl);
            DUMP8("%02x ", &param.conn_opened->peer_addr, sizeof(param.conn_opened->peer_addr));
            basic_conn_env.ble_conn_hdl = param.conn_opened->connhdl;
            break;
        case GAP_INIT_EVENT_CONN_CLOSED:
            LOG_I("ble ble_establish disconnection, adv=%p, error_code=%d, conn_hdl=0x%x", (void *)init, param.conn_closed->error_code,
                param.conn_closed->connhdl);
            DUMP8("%02x ", &param.conn_closed->peer_addr, sizeof(param.conn_closed->peer_addr));
            break;
        default:
            break;
    }

    return 0;
}

static void basic_conn_ble_establishing(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;
    int param[6] = {0};
    bt_status_t state;
    gap_init_param_t init_param;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    memset(&init_param, 0, sizeof(init_param));
    sscanf(argv[1], "%x:%x:%x:%x:%x:%x", &param[0],
        &param[1] , &param[2], &param[3], &param[4], &param[5]);
    init_param.peer_addr.address[0]= param[0];
    init_param.peer_addr.address[1] = param[1];
    init_param.peer_addr.address[2] = param[2];
    init_param.peer_addr.address[3] = param[3];
    init_param.peer_addr.address[4] = param[4];
    init_param.peer_addr.address[5] = param[5];
    LOG_I("set_address, addr=%x:%x:%x:%x:%x:%x\r\n",
        init_param.peer_addr.address[0], init_param.peer_addr.address[1],
        init_param.peer_addr.address[2], init_param.peer_addr.address[3],
        init_param.peer_addr.address[4], init_param.peer_addr.address[5]);

    init_param.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    init_param.peer_type     = BT_ADDR_TYPE_PUBLIC;
    state = gap_start_initiating(&init_param, basic_conn_gap_init_callback);
    if (BT_STS_SUCCESS == state)
    {
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("stop scan fail state=%x", state);
        err = RESULT_BT_STACK_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_establish", "none", basic_conn_ble_establishing);

static void basic_conn_ble_disconn(int argc, char *argv[])
{
    int err = RESULT_BUSY_ERR;
    bt_status_t state;

    if (!cmd_run_lock(CMD_GET_USER()))
    {
        RESULT_PRINTF(err);
        return;
    }

    state = gap_terminate_connection(basic_conn_env.ble_conn_hdl, 0);
    if (BT_STS_SUCCESS == state)
    {
        err = RESULT_NO_ERR;
    }
    else
    {
        LOG_E("stop scan fail state=%x", state);
        err = RESULT_BT_STACK_ERR;
    }
    cmd_run_unlock(CMD_GET_USER());

    RESULT_PRINTF(err);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_disconn", "none", basic_conn_ble_disconn);

