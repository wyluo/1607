/***************************************************************************
 *
 * @brief Bluetooth Service  Intelligent Bluetooth retransmission technology Low Energy Audio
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
#include <string.h>
#include "cmsis_os.h"
#include "hsm.h"

#include "hci_service.h"
#include "gatt_service.h"

#include "bt_service.h"
#include "bt_service_hci.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "bt_service_thread.h"

#include "bts_tws_role_switch_ble.h"

#include "bt_common_define.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_ctrl_thread.h"

#include "nvrecord_ble.h"
#include "bes_gap_api.h"
#include "ble_device_info.h"
#include "bluetooth_nv_mgr.h"

#include "app_vendor_cmd_evt.h"
#include "bts_tws_types.h"

#if !defined(ENHANCED_TWS_UI_ENABLED)
#include "app_ui_api.h"
#endif

#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define TWS_BLE_SHARE_INFO_CTX_MAX_LEN    (600)
#define TWS_BLE_SHARE_INFO_DUMMY          "BESBLE"

#define TWS_BLE_RS_CONN_HDL_INBALID        0xFFFF

#define HCI_BLE_LINK_BLOCK_RX_CMD_OPCODE   0xFD02
#define HCI_BLE_LINK_SWITCH_CMD_OPCODE     0xFD03

#define HCI_DBG_BLE_LINK_BLOCK_RX_DONE_EVT_SUBCODE    0x35
#define HCI_DBG_BLE_LINK_SWITCH_EVT_SUBCODE           0x36
#define HCI_DBG_BLE_LINK_SETUP_EVT_SUBCODE            0x37

/************************private type defination****************************/
typedef enum
{
    TWS_BLE_ROLE_RS_CMD_SHARE_INFO = APP_TWS_CMD_BLE_ROLE_SWITCH_SHARE_INFO,
} TWS_BLE_RS_CMD_E;

typedef enum
{
    TWS_BLE_ROLE_RS_START,

    TWS_BLE_ROLE_RS_REQ,
    TWS_BLE_ROLE_RS_BLOCK_RX,
    TWS_BLE_ROLE_RS_SHARE_INFO_RESP,
    TWS_BLE_ROLE_RS_SWITCH,
    TWS_BLE_ROLE_RS_LINK_DISCONNECT,

    TWS_BLE_ROLE_RS_RESP,
    TWS_BLE_ROLE_RS_SHARE_INFO,
    TWS_BLE_ROLE_RS_SETUP,
} TWS_BLE_STM_EVENT_E;

typedef struct
{
    uint16_t conhdl;
} __attribute__((packed)) hci_ble_link_block_rx_t;

typedef struct
{
    uint16_t conhdl;
    uint8_t status;
} __attribute__((packed)) hci_ble_link_block_rx_done_t;

typedef struct
{
    uint16_t conhdl_tws;
    uint16_t conhdl_ble;
} __attribute__((packed)) hci_ble_link_switch_t;

typedef struct
{
    uint16_t conhdl;
    uint8_t status;
} __attribute__((packed)) hci_ble_link_switch_cmp_t;

typedef struct
{
    uint8_t  status;
    uint16_t conhdl;
    uint8_t  role;
    uint8_t  peer_address_type;
    uint8_t  peer_address[6];
    uint8_t  local_rpa[6];
    uint8_t  peer_rpa[6];
    uint16_t conn_interval;
    uint16_t peri_latency;
    uint16_t super_timeout;
    uint8_t  central_clock_accuracy;
} __attribute__((packed)) hci_ble_link_setup_t;

typedef struct
{
    uint16_t conn_hdl;
} tws_ble_stm_event_start_t;

typedef struct
{
    uint16_t conn_hdl;
} tws_ble_stm_event_req_t;

typedef struct
{
    uint16_t conn_hdl;
    // 0: status, 1: cmp
    uint8_t event_type;
    uint8_t error_code;
} tws_ble_stm_event_block_rx_t;

typedef struct
{
    uint16_t conn_hdl;
    uint8_t  error_code;
} tws_ble_stm_event_share_info_resp_t;

typedef struct
{
    uint16_t conn_hdl;
    // 0: status, 1: cmp
    uint8_t  event_type;
    uint8_t  error_code;
} tws_ble_stm_event_switch_t;

typedef struct
{
    uint16_t conn_hdl;
} tws_ble_stm_event_disconnect_t;

typedef struct
{
    uint16_t conn_hdl;
    uint8_t  error_code;
} tws_ble_stm_event_resp_t;

typedef struct
{
    uint16_t conn_hdl;
} tws_ble_stm_event_share_info_t;

typedef struct
{
    Hsm     super;
    State   idle;

    // primary stm
    State   pri_block_rx;
    State   pri_share_info;
    State   pri_role_switch;

    // secondary stm
    State   sec_request;
    State   sec_share_info;
    State   sec_setup;
} bt_svc_tws_switch_ble_stm_t;

typedef struct
{
    bool         switching;
    uint16_t     ble_conn_hdl;
    osTimerId    timer_id;
    osTimerDef_t timer_def;
    osMutexId     mutex_id;
    osMutexAttr_t mutex_attr;
    uint8_t      *share_info;
    uint16_t      share_info_len;

    bt_svc_tws_switch_ble_stm_t stm;
    bt_svc_tws_ble_switch_start_t open_param;
    bt_svc_base_event_callback_t hci_event_cb;
} bt_svc_tws_switch_ble_env_t;

/************************private variable defination************************/
static bt_svc_tws_switch_ble_env_t *rs_ble_env = NULL;

/**********************private function declaration*************************/
static uint16_t bt_svc_tws_ble_switch_get_ble_link(void);
static uint8_t bt_svc_tws_ble_switch_prepare(uint16_t conn_hdl);
static uint8_t bt_svc_tws_ble_switch_start(uint16_t conn_hdl);

#ifdef BT_SERVICE_TEST_ENABLE

static uint16_t bt_svc_base_tws_ble_switch_tws_conhdl_get_cb(void)
{
    app_tws_info_t *tws_info = NULL;
    tws_info = bts_tws_get_peer_tws_info();

    return tws_info->conn_hdl;
}

static uint8_t bt_svc_base_tws_ble_switch_tws_role_get_cb(void)
{
    return bts_tws_conn_get_ui_role();
}

static void bt_svc_base_tws_ble_switch_open_handler(const char *BufPtr, uint32_t BufLen)
{
    bt_svc_tws_ble_switch_start_t param = {0};

    param.tws_conhdl_get_cb = bt_svc_base_tws_ble_switch_tws_conhdl_get_cb;
    param.tws_role_get_cb   = bt_svc_base_tws_ble_switch_tws_role_get_cb;
    bt_svc_tws_ble_switch_open(&param);
}

static void bt_svc_base_tws_ble_switch_close_handler(const char *BufPtr, uint32_t BufLen)
{
    bt_svc_tws_ble_switch_close();
}

static void bt_svc_base_tws_ble_switch_start_handler(const char *BufPtr, uint32_t BufLen)
{
    uint16_t conn_hdl = bt_svc_tws_ble_switch_get_ble_link();

    LOG_I("[%s][%d]: conn_hdl = 0x%x", __FUNCTION__, __LINE__, conn_hdl);
    if (!bt_svc_tws_ble_switch_prepare(conn_hdl))
    {
        bt_svc_tws_ble_switch_start(conn_hdl);
    }
    else
    {
        LOG_D("[%s][%d]para: start fail", __FUNCTION__, __LINE__);
    }
}

static const bt_svc_base_dbg_cmd_table_t test_cmd_tab[] =
{
    {"bt_svc_base_tws_ble_switch_open",         bt_svc_base_tws_ble_switch_open_handler},
    {"bt_svc_base_tws_ble_switch_close",         bt_svc_base_tws_ble_switch_close_handler},
    {"bt_svc_base_tws_ble_switch_start",         bt_svc_base_tws_ble_switch_start_handler},
};

void bt_svc_tws_ble_switch_cmd_init(void)
{
    bt_svc_base_dbg_cmd_table_add(
        sizeof(test_cmd_tab) / sizeof(test_cmd_tab[0]), test_cmd_tab);
}

void bt_svc_tws_ble_switch_cmd_cmd_deinit(void)
{
    bt_svc_base_dbg_cmd_table_delete(test_cmd_tab);
}
#endif /* BT_SERVICE_TEST_ENABLE */

static uint16_t bt_svc_tws_ble_switch_get_ble_link(void)
{
    uint8_t conn_hdl;

    for (int i = 0; i < BLE_CONNECTION_MAX; ++i)
    {
         conn_hdl = bes_ble_gap_get_conhdl_from_conidx(i);
         if (conn_hdl == TWS_BLE_RS_CONN_HDL_INBALID)
         {
            continue;
         }

         if (bes_ble_is_connection_support_role_switch(conn_hdl) == false)
         {
            continue;
         }

         return conn_hdl;
    }

    return TWS_BLE_RS_CONN_HDL_INBALID;
}

static uint8_t bt_svc_tws_ble_switch_send_stm_event(uint32_t event, const void *param)
{
    Msg msg = {0};

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return 0;
    }

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, event);
    msg.evt = event;
    msg.param0 = (uint32_t)param;
    HsmOnEvent((Hsm *)&rs_ble_env->stm, &msg);

    return 0;
}

void bt_svc_tws_ble_switch_done(uint8_t *param, int param_len)
{
    rs_ble_env->open_param.ble_switch_done_cb();
}

static void bt_svc_tws_ble_switch_timeout_handler(const void *stm)
{
    uint16_t switch_link_hdl = bt_svc_tws_ble_switch_get_ble_link();

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return;
    }

    if (switch_link_hdl == TWS_BLE_RS_CONN_HDL_INBALID)
    {
        LOG_D("[%s][%d]: conn_hdl=0x%x", __FUNCTION__, __LINE__, switch_link_hdl);
        rs_ble_env->switching = false;

        if (rs_ble_env->open_param.ble_switch_done_cb)
        {
            bt_svc_base_thread_run_func(bt_svc_tws_ble_switch_done, NULL, 0);
        }

        return;
    }

    if (bt_svc_tws_ble_switch_prepare(switch_link_hdl))
    {
        osTimerStart(rs_ble_env->timer_id, 100);
    }
    else
    {
        bt_svc_tws_ble_switch_start(switch_link_hdl);
    }
}

static uint8_t bt_svc_tws_ble_switch_check_prepare(uint16_t conn_hdl)
{
    bool busy = gap_is_any_procedure_pending(conn_hdl) ||
                (gatt_prepare_tws_switch(conn_hdl) != BT_STS_SUCCESS);

    return busy ? BT_SVC_ERROR_OPER_PRO : BT_SVC_ERROR_NO;
}

void bt_svc_tws_ble_switch_share_info(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_with_rsp(TWS_BLE_ROLE_RS_CMD_SHARE_INFO, p_buff, length);
}

void bt_svc_tws_ble_switch_share_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    if (length <= TWS_BLE_SHARE_INFO_CTX_MAX_LEN)
    {
        uint32_t context_param[] = {(uint32_t)p_buff, rsp_seq, length};
        bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_SHARE_INFO, context_param);
    }
    else
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
    }
    osMutexRelease(rs_ble_env->mutex_id);
}

void bt_svc_tws_ble_switch_share_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{

}

void bt_svc_tws_ble_switch_share_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    if (length == sizeof(tws_ble_stm_event_share_info_resp_t))
    {
        bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_SHARE_INFO_RESP, p_buff);
    }
    else
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
    }
    osMutexRelease(rs_ble_env->mutex_id);
}

void bt_svc_tws_ble_switch_share_info_send_done(uint16_t cmdcode, uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{

}

static uint8_t bt_svc_tws_ble_switch_tws_send_cmd(TWS_BLE_RS_CMD_E tws_cmd, uint8_t *param, uint32_t param_len)
{
    uint8_t ret = 0;

    ret = bts_tws_ctrl_send_cmd(tws_cmd, param, param_len);
    if (ret)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    return BT_SVC_ERROR_NO;
}

static uint8_t bt_svc_tws_ble_switch_tws_send_resp(TWS_BLE_RS_CMD_E tws_cmd, uint16_t rsp_seq, uint8_t *param, uint32_t param_len)
{
    int ret = 0;

    ret = bts_tws_ctrl_send_rsp(tws_cmd, rsp_seq, param, param_len);

    if (ret)
    {
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    return BT_SVC_ERROR_NO;
}

static void bt_svc_tws_ble_switch_tws_init()
{

}

static void bt_svc_tws_ble_switch_tws_deinit()
{

}

void bt_svc_tws_ble_switch_hci_event_status(uint16_t opcode, uint8_t state, uint8_t *param, uint16_t param_len)
{
    tws_ble_stm_event_block_rx_t block_rx_event = {0};
    tws_ble_stm_event_switch_t switch_event = {0};

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    switch (opcode)
    {
        case HCI_BLE_LINK_BLOCK_RX_CMD_OPCODE:
        {
            osDelay(2);
            block_rx_event.event_type = 0;
            block_rx_event.error_code = state;
            bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_BLOCK_RX, &block_rx_event);
        }
        break;
        case HCI_BLE_LINK_SWITCH_CMD_OPCODE:
        {
            osDelay(2);
            switch_event.event_type = 0;
            switch_event.error_code = state;
            bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_SWITCH, &switch_event);
        }
        break;
        default:
            break;
    }
    osMutexRelease(rs_ble_env->mutex_id);
}

void bt_svc_tws_ble_switch_hci_event_vender(uint8_t *param, uint8_t param_len)
{
    tws_ble_stm_event_block_rx_t block_rx_event = {0};
    tws_ble_stm_event_switch_t switch_event = {0};

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    switch (param[0])
    {
        case HCI_DBG_BLE_LINK_BLOCK_RX_DONE_EVT_SUBCODE:
        {
           hci_ble_link_block_rx_done_t *block_rx_hci_event =
                (hci_ble_link_block_rx_done_t *)&param[1];
            block_rx_event.event_type = 1;
            block_rx_event.error_code = block_rx_hci_event->status;
            block_rx_event.conn_hdl = block_rx_hci_event->conhdl;
            bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_BLOCK_RX, &block_rx_event);
        }
        break;
        case HCI_DBG_BLE_LINK_SWITCH_EVT_SUBCODE:
        {
            hci_ble_link_switch_cmp_t *block_rx_hci_event =
                (hci_ble_link_switch_cmp_t *)&param[1];
            switch_event.event_type = 1;
            switch_event.error_code = block_rx_hci_event->status;
            switch_event.conn_hdl = block_rx_hci_event->conhdl;
            bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_SWITCH, &switch_event);
        }
        break;
        case HCI_DBG_BLE_LINK_SETUP_EVT_SUBCODE:
            bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_SETUP, &param[1]);
            break;
        default:
            break;
    }
    osMutexRelease(rs_ble_env->mutex_id);
}

void bt_svc_tws_ble_switch_hci_event_disconn(uint16_t conn_hdl, uint8_t reason)
{
    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    do {
        if ((rs_ble_env->stm.super.curr != &rs_ble_env->stm.pri_role_switch) ||
                (rs_ble_env->ble_conn_hdl != conn_hdl))
        {
            break;
        }

        bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_LINK_DISCONNECT, NULL);
    } while(0);
    osMutexRelease(rs_ble_env->mutex_id);
}

static void bt_svc_tws_ble_switch_hci_init()
{
    rs_ble_env->hci_event_cb.cmd_cmp = NULL;
    rs_ble_env->hci_event_cb.cmd_status = bt_svc_tws_ble_switch_hci_event_status;
    rs_ble_env->hci_event_cb.vender = bt_svc_tws_ble_switch_hci_event_vender;
    rs_ble_env->hci_event_cb.disconn = bt_svc_tws_ble_switch_hci_event_disconn;

    bt_svc_base_hci_reg_callback(&rs_ble_env->hci_event_cb);
}

static void bt_svc_tws_ble_switch_hci_deinit()
{
    bt_svc_base_hci_unreg_callback(&rs_ble_env->hci_event_cb);
}

static uint8_t bt_svc_tws_ble_switch_save_nv_ctx(uint8_t conidx, uint8_t *buf, uint16_t buf_len)
{
    // NV paired info less than 256
    uint8_t offset = 0;
    ble_bdaddr_t addr;
    BleDevicePairingInfo *p_record = NULL;
    bool *p_nv_exist = NULL;

    p_nv_exist = (bool *)(buf + offset);
    offset += sizeof(*p_nv_exist);
    p_record = (BleDevicePairingInfo *)(buf + offset);
    offset += sizeof(*p_record);
    // Check NV section pairin g info existance
    if (bes_ble_gap_get_peer_solved_addr(conidx, &addr) == true &&
            nv_record_blerec_get_paired_dev_from_addr(p_record, (BLE_ADDR_INFO_T *)&addr) == true)
    {
        *p_nv_exist = true;
    }
    else
    {
        offset -= sizeof(*p_record);
    }

    DUMP8_I(addr.addr, 6);
    LOG_I("Nv record exist:%d", *p_nv_exist);

    return offset;
}

static void bt_svc_tws_ble_switch_tws_send_share_info(uint16_t conn_hdl)
{
    uint32_t ctx_buf_len = 0;
    uint8_t *p_ctx_start = NULL;
    uint8_t conidx = bes_ble_gap_get_conidx_from_conhdl(conn_hdl);

    tws_ble_stm_event_share_info_t *param = (tws_ble_stm_event_share_info_t *)bt_svc_base_buf_malloc(
                                                sizeof(tws_ble_stm_event_share_info_t) + TWS_BLE_SHARE_INFO_CTX_MAX_LEN);

    if (param == NULL)
    {
        LOG_D("%s %d no resources", __func__, __LINE__);
        return;
    }

    param->conn_hdl = conn_hdl;

    p_ctx_start = (uint8_t *)(param + 1);

    ctx_buf_len += bt_svc_tws_ble_switch_save_nv_ctx(conidx, p_ctx_start + ctx_buf_len, TWS_BLE_SHARE_INFO_CTX_MAX_LEN - ctx_buf_len);
    ctx_buf_len += gap_save_ctx(conn_hdl, p_ctx_start + ctx_buf_len, TWS_BLE_SHARE_INFO_CTX_MAX_LEN - ctx_buf_len);
    ctx_buf_len += gatt_save_ctx(conn_hdl, p_ctx_start + ctx_buf_len, TWS_BLE_SHARE_INFO_CTX_MAX_LEN - ctx_buf_len);
    ctx_buf_len += bes_ble_app_save_ctx(conidx, p_ctx_start + ctx_buf_len, TWS_BLE_SHARE_INFO_CTX_MAX_LEN - ctx_buf_len);

    memcpy(p_ctx_start + ctx_buf_len, TWS_BLE_SHARE_INFO_DUMMY, sizeof(TWS_BLE_SHARE_INFO_DUMMY));
    ctx_buf_len += sizeof(TWS_BLE_SHARE_INFO_DUMMY);

    bt_svc_tws_ble_switch_tws_send_cmd(TWS_BLE_ROLE_RS_CMD_SHARE_INFO, (uint8_t *)param, sizeof(tws_ble_stm_event_share_info_t) + ctx_buf_len);

    bt_svc_base_buf_free(param);
}

static void bt_svc_tws_ble_switch_tws_send_share_info_resp(uint16_t rsp_seq, uint16_t conn_hdl, uint8_t error_code)
{
    tws_ble_stm_event_share_info_resp_t param = {0};

    param.conn_hdl = conn_hdl;
    param.error_code = error_code;

    bt_svc_tws_ble_switch_tws_send_resp(TWS_BLE_ROLE_RS_CMD_SHARE_INFO, rsp_seq, (uint8_t *)&param, sizeof(param));
}

static uint8_t bt_svc_tws_ble_switch_restore_nv_ctx(uint8_t *buf, uint16_t buf_len)
{
    uint8_t offset = 0;
    bool *p_nv_exist = NULL;
    BleDevicePairingInfo *p_record = NULL;

    // Parse nv paired info
    p_nv_exist = (bool *)(buf + offset);
    offset += sizeof(*p_nv_exist);

    if (*p_nv_exist == true)
    {
        p_record = (BleDevicePairingInfo *)(buf + offset);
        offset += sizeof(*p_record);
        // Update nv
        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_LE_SWITCH_SYNC, (bluetooth_nv_le_record_t *)p_record);
    }

    return offset;
}

static uint8_t bt_svc_tws_ble_switch_tws_share_info_save(uint16_t conn_hdl, tws_ble_stm_event_share_info_t *param, uint16_t share_info_len)
{
    uint32_t offset = 0;
    uint8_t *p_ctx_start = NULL;

    LOG_I("Share info len received:%d", share_info_len);

    // Parse tws param
    share_info_len -= sizeof(tws_ble_stm_event_share_info_t);
    p_ctx_start = (uint8_t *)(param + 1);

    offset += bt_svc_tws_ble_switch_restore_nv_ctx(p_ctx_start, share_info_len - offset);

    // TODO:offset store
    if (rs_ble_env->share_info == NULL)
    {
        rs_ble_env->share_info = bt_svc_base_buf_malloc(share_info_len - offset);
    }

    if (rs_ble_env->share_info == NULL)
    {
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    memcpy(rs_ble_env->share_info, p_ctx_start + offset, share_info_len - offset);
    rs_ble_env->share_info_len = share_info_len - offset;

    return BT_SVC_ERROR_NO;
}

static uint8_t bt_svc_tws_ble_switch_hci_send_block_tx_rx(uint16_t conn_hdl)
{
    struct pp_buff *ppb = NULL;
    hci_ble_link_block_rx_t *param = (hci_ble_link_block_rx_t *)gap_create_hci_cmd_packet(&ppb, HCI_BLE_LINK_BLOCK_RX_CMD_OPCODE, sizeof(hci_ble_link_block_rx_t), NULL, NULL);
    if (param == NULL)
    {
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    param->conhdl = conn_hdl;

    return gap_send_hci_cmd_packet(ppb);
}

static void bt_svc_tws_ble_switch_hci_send_unblock_tx_rx(uint16_t conn_hdl, uint8_t tx, uint8_t rx)
{

}

static uint8_t bt_svc_tws_ble_switch_hci_send_role_switch(uint16_t conn_hdl)
{
    struct pp_buff *ppb = NULL;
    hci_ble_link_switch_t *param = (hci_ble_link_switch_t *)gap_create_hci_cmd_packet(&ppb, HCI_BLE_LINK_SWITCH_CMD_OPCODE,
                                                                                      sizeof(hci_ble_link_switch_t), NULL, NULL);
    if (param == NULL)
    {
        return BT_SVC_ERROR_INS_RESOURCES;
    }

    param->conhdl_tws = rs_ble_env->open_param.tws_conhdl_get_cb();
    param->conhdl_ble = conn_hdl;

    return gap_send_hci_cmd_packet(ppb);
}

static void bt_svc_tws_ble_switch_link_restore(uint16_t conn_hdl, hci_ble_link_setup_t *param)
{
    uint32_t buf_len = 0;
    // Create hci and gap connection and report connection established after restore
    uint16_t status = gap_le_switch_link_setup_complete((gap_le_switch_link_setup_t *)param, BT_ADDR_TYPE_PUBLIC, NULL,
                                                        bes_ble_gap_app_server_callback);
    uint8_t conidx = bes_ble_gap_get_conidx_from_conhdl(param->conhdl);

    if (status != BT_STS_SUCCESS)
    {
        LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, status);
        bt_svc_base_buf_free(rs_ble_env->share_info);
        rs_ble_env->share_info = NULL;
        rs_ble_env->share_info_len = 0;
        return;
    }

    RUNTIME_ASSERT(rs_ble_env->share_info, "INVALID Share info");

    buf_len += gap_restore_ctx(param->conhdl, rs_ble_env->share_info + buf_len, rs_ble_env->share_info_len - buf_len);
    buf_len += gatt_restore_ctx(param->conhdl, rs_ble_env->share_info + buf_len, rs_ble_env->share_info_len - buf_len);
    buf_len += bes_ble_app_restore_ctx(conidx, rs_ble_env->share_info + buf_len, rs_ble_env->share_info_len - buf_len);

    if (memcmp(rs_ble_env->share_info + buf_len, TWS_BLE_SHARE_INFO_DUMMY, sizeof(TWS_BLE_SHARE_INFO_DUMMY)))
    {
        LOG_W("Invlaid Dummy tail for rs share info");
        LOG_W("%.*s", sizeof(TWS_BLE_SHARE_INFO_DUMMY), rs_ble_env->share_info + buf_len);
    }

    bt_svc_base_buf_free(rs_ble_env->share_info);
    rs_ble_env->share_info = NULL;
    rs_ble_env->share_info_len = 0;
}

static Msg const *bt_svc_tws_ble_switch_state_super(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case ENTRY_EVT:
            return 0;
        case START_EVT:
            STATE_START(me, &me->idle);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return 0;
}

static Msg const *bt_svc_tws_ble_switch_state_idle(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    uint8_t error_code;
    tws_ble_stm_event_start_t *start_param = NULL;
    tws_ble_stm_event_share_info_t *share_info_event = NULL;
    uint16_t share_info_len = 0;

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case EXIT_EVT:
            return 0;
        case ENTRY_EVT:
            rs_ble_env->ble_conn_hdl  = TWS_BLE_RS_CONN_HDL_INBALID;
            return 0;
        case START_EVT:
            if (rs_ble_env->switching)
            {
                osTimerStart(rs_ble_env->timer_id, 1);
            }
            return 0;
        case TWS_BLE_ROLE_RS_START:
            start_param = (tws_ble_stm_event_start_t *)msg->param0;
            bt_svc_tws_ble_switch_hci_send_block_tx_rx(start_param->conn_hdl);
            rs_ble_env->ble_conn_hdl = start_param->conn_hdl;
            STATE_TRAN(me, &me->pri_block_rx);
            return 0;
        case TWS_BLE_ROLE_RS_SHARE_INFO:
            share_info_event = (tws_ble_stm_event_share_info_t *)(*(uint32_t *)msg->param0);
            uint16_t rsp_seq = (uint16_t)*((uint32_t *)msg->param0 + 1);
            share_info_len = (uint16_t)*((uint32_t *)msg->param0 + 2);
            error_code = bt_svc_tws_ble_switch_tws_share_info_save(share_info_event->conn_hdl,
                                                               share_info_event, share_info_len);

            bt_svc_tws_ble_switch_tws_send_share_info_resp(rsp_seq, share_info_event->conn_hdl, error_code);

            if (error_code == BT_SVC_ERROR_NO)
            {
                rs_ble_env->ble_conn_hdl = share_info_event->conn_hdl;
                STATE_TRAN(me, &me->sec_setup);
            }
            return 0;
    }

    return 0;
}

static Msg const *bt_svc_tws_ble_switch_state_pri_block_rx(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    tws_ble_stm_event_block_rx_t *event_param = NULL;

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        case TWS_BLE_ROLE_RS_BLOCK_RX:
            event_param = (tws_ble_stm_event_block_rx_t *)msg->param0;

            if (event_param->error_code)
            {
                bt_svc_tws_ble_switch_hci_send_unblock_tx_rx(event_param->conn_hdl, 1, 0);

                STATE_TRAN(me, &me->idle);
            }
            else
            {
                if (event_param->event_type == 1)
                {
                    bt_svc_tws_ble_switch_tws_send_share_info(event_param->conn_hdl);
                    STATE_TRAN(me, &me->pri_share_info);
                }
            }
            return 0;
    }

    return 0;
}

static Msg const *bt_svc_tws_ble_switch_state_pri_share_info(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    tws_ble_stm_event_share_info_resp_t *event_param = NULL;

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        case TWS_BLE_ROLE_RS_SHARE_INFO_RESP:
            event_param = (tws_ble_stm_event_share_info_resp_t *)msg->param0;
            if (event_param->error_code)
            {
                bt_svc_tws_ble_switch_hci_send_unblock_tx_rx(event_param->conn_hdl, 1, 1);
                STATE_TRAN(me, &me->idle);
            }
            else
            {
                bt_svc_tws_ble_switch_hci_send_role_switch(event_param->conn_hdl);
                STATE_TRAN(me, &me->pri_role_switch);
            }
            return 0;
    }

    return 0;
}

static Msg const *bt_svc_tws_ble_switch_state_pri_role_switch(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    tws_ble_stm_event_switch_t *cmp_param = NULL;

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        case TWS_BLE_ROLE_RS_SWITCH:
            cmp_param = (tws_ble_stm_event_switch_t *)msg->param0;
            if (cmp_param->error_code)
            {
                STATE_TRAN(me, &me->idle);
            }
            return 0;
        case TWS_BLE_ROLE_RS_LINK_DISCONNECT:
            STATE_TRAN(me, &me->idle);
            return 0;
    }

    return 0;
}

static Msg const *bt_svc_tws_ble_switch_state_sec_sec_setup(bt_svc_tws_switch_ble_stm_t *me, Msg *msg)
{
    hci_ble_link_setup_t *setup_event = NULL;

    LOG_D("[%s][%d]: %d", __FUNCTION__, __LINE__, msg->evt);
    switch (msg->evt)
    {
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        case TWS_BLE_ROLE_RS_SETUP:
            setup_event = (hci_ble_link_setup_t *)msg->param0;
            bt_svc_tws_ble_switch_link_restore(setup_event->conhdl, setup_event);
            STATE_TRAN(me, &me->idle);
            return 0;
    }

    return 0;
}

static uint8_t bt_svc_tws_ble_switch_start(uint16_t conn_hdl)
{
    tws_ble_stm_event_start_t event_param = {0};
    bt_svc_tws_switch_ble_stm_t *stm = NULL;

    if (conn_hdl == TWS_BLE_RS_CONN_HDL_INBALID)
    {
        LOG_W("[%s][%d]: conn_hdl=0x%x", __FUNCTION__, __LINE__, conn_hdl);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    stm = &rs_ble_env->stm;
    if (stm->super.curr != &stm->idle)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    event_param.conn_hdl = conn_hdl;
    bt_svc_tws_ble_switch_send_stm_event(TWS_BLE_ROLE_RS_START, &event_param);

    return BT_SVC_ERROR_NO;
}

static uint8_t bt_svc_tws_ble_switch_prepare(uint16_t conn_hdl)
{
    bt_svc_tws_switch_ble_stm_t *stm = NULL;

    if (conn_hdl == TWS_BLE_RS_CONN_HDL_INBALID)
    {
        LOG_W("[%s][%d]: conn_hdl=0x%x", __FUNCTION__, __LINE__, conn_hdl);
        return BT_SVC_ERROR_PARAM_INVALID;
    }

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    stm = &rs_ble_env->stm;
    if (stm->super.curr != &stm->idle)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    if (rs_ble_env->open_param.tws_role_get_cb() == TWS_ROLE_PRIMARY)
    {
        return BT_SVC_ERROR_OPER_PRO;
    }

    if (bes_ble_is_connection_support_role_switch(conn_hdl) == false)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_OPER_PRO;
    }

    if (bt_svc_tws_ble_switch_check_prepare(conn_hdl) != BT_SVC_ERROR_NO)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_OPER_PRO;
    }

    return BT_SVC_ERROR_NO;
}

static void bt_svc_tws_ble_switch_role_change_handle(uint8_t *param, int param_len)
{
    uint8_t new_role = *param;
    uint8_t ret = BT_SVC_ERROR_NO;
    uint16_t switch_link_hdl;

    if (new_role == TWS_ROLE_UNKONW)
    {
        LOG_W("[%s][%d]: new_role=0x%x", __FUNCTION__, __LINE__, new_role);
        return;
    }

    if (!rs_ble_env)
    {
        LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
        return;
    }

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    do {
        if (rs_ble_env->switching)
        {
            LOG_W("[%s][%d]", __FUNCTION__, __LINE__);
            ret = BT_SVC_ERROR_STATE;
            break;
        }
        if (new_role == TWS_ROLE_PRIMARY)
        {
            LOG_W("[%s][%d]: new_role=%d", __FUNCTION__, __LINE__, new_role);
            ret = BT_SVC_ERROR_NO;
            break;
        }

        switch_link_hdl = bt_svc_tws_ble_switch_get_ble_link();
        if (switch_link_hdl == TWS_BLE_RS_CONN_HDL_INBALID)
        {
            LOG_D("[%s][%d]: conn_hdl=0x%x", __FUNCTION__, __LINE__, switch_link_hdl);
            ret = BT_SVC_ERROR_NO;
            break;
        }

        rs_ble_env->switching = true;
        if (bt_svc_tws_ble_switch_prepare(switch_link_hdl))
        {
            osTimerStart(rs_ble_env->timer_id, 100);
        }
        else
        {
            bt_svc_tws_ble_switch_start(switch_link_hdl);
        }
    }while(0);

    osMutexRelease(rs_ble_env->mutex_id);

    if (ret)
    {
        LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
    }
}

static void bt_svc_tws_ble_switch_open_handle(uint8_t *param_p, int param_len)
{
    bt_svc_tws_switch_ble_stm_t *stm = NULL;
    bt_svc_tws_ble_switch_start_t *param = (bt_svc_tws_ble_switch_start_t *)param_p;

    if ((param->tws_conhdl_get_cb == NULL) || (param->tws_role_get_cb == NULL))
    {
        LOG_W("[%s][%d]: %d, %p", __FUNCTION__, __LINE__, param->tws_conhdl_get_cb == NULL,
            param->tws_conhdl_get_cb);
        return;
    }

    if (rs_ble_env)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }

    rs_ble_env = (bt_svc_tws_switch_ble_env_t *)bt_svc_base_buf_malloc(sizeof(bt_svc_tws_switch_ble_env_t));
    if (!rs_ble_env)
    {
        LOG_E("[%s][%d]: ", __FUNCTION__, __LINE__);
        return;
    }
    memset(rs_ble_env, 0, sizeof(bt_svc_tws_switch_ble_env_t));

    rs_ble_env->mutex_id = osMutexNew(&rs_ble_env->mutex_attr);
    if (!rs_ble_env->mutex_id)
    {
        RUNTIME_ASSERT(0, "[%s][%d] New mutex fail!", __FUNCTION__,  __LINE__);
    }
    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);

    stm = &rs_ble_env->stm;
    HsmCtor((Hsm *)stm, "ibrt_ble_sm", (EvtHndlr)bt_svc_tws_ble_switch_state_super);
    AddState(&stm->idle, "idle", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_tws_ble_switch_state_idle);
    AddState(&stm->pri_block_rx, "pri_block_rx", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_tws_ble_switch_state_pri_block_rx);
    AddState(&stm->pri_share_info, "pri_share_info", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_tws_ble_switch_state_pri_share_info);
    AddState(&stm->pri_role_switch, "pri_role_switch", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_tws_ble_switch_state_pri_role_switch);
    AddState(&stm->sec_setup, "sec_setup", &((Hsm *)stm)->top, (EvtHndlr)bt_svc_tws_ble_switch_state_sec_sec_setup);

    HsmOnStart((Hsm *)stm);

    memcpy(&rs_ble_env->open_param, param, sizeof(bt_svc_tws_ble_switch_start_t));

    bt_svc_tws_ble_switch_tws_init();
    bt_svc_tws_ble_switch_hci_init();

    osTimerInit(rs_ble_env->timer_def, bt_svc_tws_ble_switch_timeout_handler);
    rs_ble_env->timer_id = osTimerCreate(&rs_ble_env->timer_def, osTimerOnce, NULL);
    osMutexRelease(rs_ble_env->mutex_id);
}

static void bt_svc_tws_ble_switch_close_handle(uint8_t *param, int param_len)
{
    uint8_t ret = BT_SVC_ERROR_NO;

    osMutexAcquire(rs_ble_env->mutex_id, osWaitForever);
    do {
        if (!rs_ble_env)
        {
            LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
            ret = BT_SVC_ERROR_STATE;
            break;
        }

        if (rs_ble_env->stm.super.curr != &rs_ble_env->stm.idle)
        {
            LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
            ret = BT_SVC_ERROR_STATE;
            break;
        }

        bt_svc_tws_ble_switch_hci_deinit();
        bt_svc_tws_ble_switch_tws_deinit();

        if (rs_ble_env->timer_id)
        {
            osTimerDelete(rs_ble_env->timer_id);
        }
    }while(0);
    osMutexRelease(rs_ble_env->mutex_id);

    if (ret == BT_SVC_ERROR_NO)
    {
        osMutexDelete(rs_ble_env->mutex_id);

        bt_svc_base_buf_free(rs_ble_env);
        rs_ble_env = NULL;
    }
    else
    {
        LOG_E("[%s][%d]: %d", __FUNCTION__, __LINE__, ret);
    }
}

uint8_t bt_svc_tws_ble_switch_link_check(void)
{
    return (bt_svc_tws_ble_switch_get_ble_link() == TWS_BLE_RS_CONN_HDL_INBALID)? 0:1;
}

uint8_t bt_svc_tws_ble_switch_role_change(uint8_t new_role)
{
#if !defined(ENHANCED_TWS_UI_ENABLED)
    bud_box_state local_state = app_ui_get_local_box_state();
    bud_box_state peer_state = app_ui_get_peer_box_state();

    if (local_state == IBRT_IN_BOX_CLOSED && peer_state < IBRT_OUT_BOX)
    {
        LOG_E("Not need ble role switch!");
        return BT_SVC_ERROR_OPER_PRO;
    }
#endif

    bt_svc_base_thread_run_func(bt_svc_tws_ble_switch_role_change_handle,
        &new_role, sizeof(new_role));

    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_tws_ble_switch_open(bt_svc_tws_ble_switch_start_t *param)
{
    bt_svc_base_thread_run_func(bt_svc_tws_ble_switch_open_handle,
    (uint8_t *)param, sizeof(bt_svc_tws_ble_switch_start_t));

    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_tws_ble_switch_close()
{
    bt_svc_base_thread_run_func(bt_svc_tws_ble_switch_close_handle,
        NULL, 0);

    return BT_SVC_ERROR_NO;
}

#else //BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH

void bt_svc_tws_ble_switch_cmd_init(void)
{
}

void bt_svc_tws_ble_switch_share_info(uint8_t *p_buff, uint16_t length)
{
}

void bt_svc_tws_ble_switch_share_info_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
}

void bt_svc_tws_ble_switch_share_info_rsp_timeout_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
}

void bt_svc_tws_ble_switch_share_info_rsp_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
}

void bt_svc_tws_ble_switch_share_info_send_done(uint16_t cmdcode, uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
}

uint8_t bt_svc_tws_ble_switch_open(bt_svc_tws_ble_switch_start_t *param)
{
    LOG_W("[%s][%d]: not open BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_STATE;
}

uint8_t bt_svc_tws_ble_switch_close()
{
    LOG_W("[%s][%d]: not open BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_STATE;
}

uint8_t bt_svc_tws_ble_switch_role_change(uint8_t new_role)
{
    LOG_W("[%s][%d]: not open BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH", __FUNCTION__, __LINE__);
    return BT_SVC_ERROR_STATE;
}

uint8_t bt_svc_tws_ble_switch_link_check(void)
{
    return 0;
}

#endif //BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
