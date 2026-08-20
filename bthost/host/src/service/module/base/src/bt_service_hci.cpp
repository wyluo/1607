/***************************************************************************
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
#include <stdlib.h>

#include "bluetooth_ble_api.h"
#include "app_bt.h"

#include "bt_service.h"
#include "bt_service_hci.h"
#include "bthost_logger.h"
#include "bt_service_buf.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_BASE_HCI_USER_MAX             5

#define BT_SVC_BASE_HCI_EVENT            0x04
#define BT_SVC_BASE_HCI_EVENT_DISCONN    0x05
#define BT_SVC_BASE_HCI_EVENT_CMD_CMP    0x0E
#define BT_SVC_BASE_HCI_EVENT_CMD_STATUS 0x0F
#define BT_SVC_BASE_HCI_EVENT_CMD_VENDER 0xFF

/************************private type defination****************************/
typedef struct {
    uint8_t evt_code;
    uint8_t length;
    uint8_t data[0];
} __attribute__ ((packed)) bt_svc_base_hci_evt_base_pkt_t;

typedef struct {
    uint8_t num_hci_cmd_pkt;
    uint16_t opcode;
    uint8_t return_param[0];
} __attribute__ ((packed)) bt_svc_base_hci_evt_cmp_pkt_t;

typedef struct {
    uint8_t  status;
    uint8_t  num_hci_cmd_pkt;
    uint16_t opcode;
    uint8_t  return_param[0];
} __attribute__ ((packed)) bt_svc_base_hci_evt_status_pkt_t;

typedef struct {
    uint8_t  status;
    uint16_t conn_hdl;
    uint8_t  reason;
} __attribute__ ((packed)) bt_svc_base_hci_evt_disconn_pkt_t;

typedef struct
{
    uint8_t inited;
    bt_svc_base_event_callback_t* user_event_cb[BT_SVC_BASE_HCI_USER_MAX];
} bt_svc_base_hci_env_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
bt_svc_base_hci_env_t bt_svc_base_hci_env = {0};

void bt_svc_base_hci_event_callback(const void *data)
{
    uint8_t *param = NULL;
    uint16_t param_len = 0;
    bt_svc_base_hci_evt_base_pkt_t* event_pkt = NULL;
    bt_svc_base_hci_evt_cmp_pkt_t*  cmp_param = NULL;
    bt_svc_base_hci_evt_status_pkt_t* status_param = NULL;
    bt_svc_base_hci_evt_disconn_pkt_t* disconn_param = NULL;

    event_pkt = (bt_svc_base_hci_evt_base_pkt_t*)data;
    for (int i=0; i < BT_SVC_BASE_HCI_USER_MAX; i++)
    {
        if (bt_svc_base_hci_env.user_event_cb[i] != NULL)
        {
            if (event_pkt->evt_code == BT_SVC_BASE_HCI_EVENT_CMD_CMP)
            {
                if (!bt_svc_base_hci_env.user_event_cb[i]->cmd_cmp)
                {
                    continue;
                }

                cmp_param = (bt_svc_base_hci_evt_cmp_pkt_t*)event_pkt->data;
                param_len = event_pkt->length - sizeof(bt_svc_base_hci_evt_cmp_pkt_t);
                param = (param_len)? (cmp_param->return_param) : NULL;
                bt_svc_base_hci_env.user_event_cb[i]->cmd_cmp(cmp_param->opcode, param, param_len);
            }
            else if (event_pkt->evt_code == BT_SVC_BASE_HCI_EVENT_CMD_STATUS)
            {
                if (!bt_svc_base_hci_env.user_event_cb[i]->cmd_status)
                {
                    continue;
                }

                status_param = (bt_svc_base_hci_evt_status_pkt_t*)event_pkt->data;
                param_len = event_pkt->length - sizeof(bt_svc_base_hci_evt_status_pkt_t);
                param = (param_len)? (status_param->return_param) : NULL;
                bt_svc_base_hci_env.user_event_cb[i]->cmd_status(status_param->opcode,
                    status_param->status, param, param_len);
            }
            else if (event_pkt->evt_code == BT_SVC_BASE_HCI_EVENT_CMD_VENDER)
            {
                if (!bt_svc_base_hci_env.user_event_cb[i]->vender)
                {
                    continue;
                }

                bt_svc_base_hci_env.user_event_cb[i]->vender(event_pkt->data, event_pkt->length);
            }
            else if (event_pkt->evt_code == BT_SVC_BASE_HCI_EVENT_DISCONN)
            {
                if (!bt_svc_base_hci_env.user_event_cb[i]->disconn)
                {
                    continue;
                }

                disconn_param = (bt_svc_base_hci_evt_disconn_pkt_t*)event_pkt->data;
                if (!disconn_param->status)
                {
                    bt_svc_base_hci_env.user_event_cb[i]->disconn(disconn_param->conn_hdl, disconn_param->reason);
                }
            }
        }
    }
}

#ifdef BLE_HOST_SUPPORT
void bt_svc_base_ble_event_callback(ble_event_t *event, void *output)
{
    for (int i=0; i < BT_SVC_BASE_HCI_USER_MAX; i++)
    {
        if (bt_svc_base_hci_env.user_event_cb[i] != NULL)
        {
            if (event->evt_type == BLE_DISCONNECT_EVENT)
            {
                if (!bt_svc_base_hci_env.user_event_cb[i]->disconn)
                {
                    continue;
                }
                bt_svc_base_hci_env.user_event_cb[i]->disconn(event->p.disconnect_handled.connhdl,
                    event->p.disconnect_handled.errCode);
            }
        }
    }
}
#endif

uint8_t bt_svc_base_hci_init()
{
    if (bt_svc_base_hci_env.inited)
    {
        LOG_D("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    app_bt_register_user_event_report(bt_svc_base_hci_event_callback);
#ifdef BLE_HOST_SUPPORT
    bes_ble_gap_core_register_global_handler(bt_svc_base_ble_event_callback);
#endif
    bt_svc_base_hci_env.inited = 1;

    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_base_hci_deinit()
{
    if (!bt_svc_base_hci_env.inited)
    {
        LOG_D("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    app_bt_register_user_event_report(NULL);
#ifdef BLE_HOST_SUPPORT
    bes_ble_gap_core_unregister_global_handler(bt_svc_base_ble_event_callback);
#endif
    bt_svc_base_hci_env.inited = 0;

    return BT_SVC_ERROR_NO;
}

uint8_t bt_svc_base_hci_reg_callback(bt_svc_base_event_callback_t *callback)
{
    if (!bt_svc_base_hci_env.inited)
    {
        LOG_D("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    for (int i=0; i < BT_SVC_BASE_HCI_USER_MAX; i++)
    {
        if (bt_svc_base_hci_env.user_event_cb[i] == callback)
        {
            return BT_SVC_ERROR_OPER_PRO;
        }

        if (bt_svc_base_hci_env.user_event_cb[i] == NULL)
        {
            bt_svc_base_hci_env.user_event_cb[i] = callback;
            return BT_SVC_ERROR_NO;
        }
    }

    LOG_W("[%s][%d]: %p", __FUNCTION__, __LINE__, callback);
    return BT_SVC_ERROR_INS_RESOURCES;
}

uint8_t bt_svc_base_hci_unreg_callback(bt_svc_base_event_callback_t *callback)
{
    if (!bt_svc_base_hci_env.inited)
    {
        LOG_D("[%s][%d]:", __FUNCTION__, __LINE__);
        return BT_SVC_ERROR_STATE;
    }

    for (int i=0; i < BT_SVC_BASE_HCI_USER_MAX; i++)
    {
        if (bt_svc_base_hci_env.user_event_cb[i] == callback)
        {
            bt_svc_base_hci_env.user_event_cb[i] = NULL;
            return BT_SVC_ERROR_NO;
        }
    }

    LOG_W("[%s][%d]: %p", __FUNCTION__, __LINE__, callback);
    return BT_SVC_ERROR_INS_RESOURCES;
}
