/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
/**
 ****************************************************************************************
 * @addtogroup AI_VOICE
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifdef __AI_VOICE_BLE_ENABLE__
#include "bluetooth_ble_api.h"
#include "ai_thread.h"
#include "ai_control.h"
#include "ai_manager.h"
#include "app_ai_ble.h"
#include "app_btgatt.h"

bool app_sv_send_cmd_via_notification(uint8_t* ptrData, uint32_t length, uint8_t ai_index, uint8_t device_id)
{
    bes_ble_ai_data_send_param_t param;

    TRACE(2,"%s len= %d", __func__, length);
    param.ai_type         = BES_BLE_AI_SPEC_SMART;
    param.conidx          = app_ai_env[0].connectionIndex;
    param.connhdl         = app_ai_env[0].connhdl;
    param.gatt_event_type = BES_BLE_AI_GATT_NOTIFY;
    param.data_type       = BES_BLE_AI_CMD;
    param.data_len        = length;
    param.data            = ptrData;
    bes_ble_ai_gatt_data_send(&param);

    return true;
}

bool app_sv_send_data_via_notification(uint8_t* ptrData, uint32_t length, uint8_t ai_index, uint8_t device_id)
{
    bes_ble_ai_data_send_param_t param;

    TRACE(2,"%s len= %d", __func__, length);
    param.ai_type         = BES_BLE_AI_SPEC_SMART;
    param.conidx          = app_ai_env[0].connectionIndex;
    param.connhdl         = app_ai_env[0].connhdl;
    param.gatt_event_type = BES_BLE_AI_GATT_NOTIFY;
    param.data_type       = BES_BLE_AI_DATA;
    param.data_len        = length;
    param.data            = ptrData;
    bes_ble_ai_gatt_data_send(&param);

    return true;
}

void app_sv_send_cmd_via_indication(uint8_t* ptrData, uint32_t length, uint8_t ai_index, uint8_t device_id)
{
    bes_ble_ai_data_send_param_t param;

    TRACE(2,"%s len= %d", __func__, length);
    param.ai_type         = BES_BLE_AI_SPEC_SMART;
    param.conidx          = app_ai_env[0].connectionIndex;
    param.connhdl         = app_ai_env[0].connhdl;
    param.gatt_event_type = BES_BLE_AI_GATT_INDICATE;
    param.data_type       = BES_BLE_AI_CMD;
    param.data_len        = length;
    param.data            = ptrData;
    bes_ble_ai_gatt_data_send(&param);
}

void app_sv_send_data_via_indication(uint8_t* ptrData, uint32_t length, uint8_t ai_index, uint8_t device_id)
{
    bes_ble_ai_data_send_param_t param;

    TRACE(2,"%s len= %d", __func__, length);
    param.ai_type         = BES_BLE_AI_SPEC_SMART;
    param.conidx          = app_ai_env[0].connectionIndex;
    param.connhdl         = app_ai_env[0].connhdl;
    param.gatt_event_type = BES_BLE_AI_GATT_INDICATE;
    param.data_type       = BES_BLE_AI_DATA;
    param.data_len        = length;
    param.data            = ptrData;
    bes_ble_ai_gatt_data_send(&param);
}

void app_smart_gatt_svc_event_report(bes_ble_ai_event_param_t *param)
{
    switch(param->event_type)
    {
        case BES_BLE_AI_SVC_ADD_DONE:
        {
        } break;
        case BES_BLE_AI_CONN:
        {
            if(app_ai_get_connected_num() == AI_CONNECT_NUM_MAX)
            {
                TRACE(1,"%s, Already connected max num ai !!!", __func__);
            }
            else
            {
                uint8_t connect_index = app_ai_set_ble_connect_info(AI_TRANSPORT_BLE, AI_SPEC_BES, param->conidx);
                if (!app_ai_ble_is_connected(connect_index) || (param->conidx == app_ai_env[connect_index].connectionIndex))
                {
                    if (BLE_INVALID_CONNECTION_INDEX == app_ai_env[connect_index].connectionIndex)
                    {
                        app_ai_connected_evt_handler(param->conidx, connect_index);
                        if (app_ai_env[connect_index].mtu > 0)
                        {
                            ai_function_handle(CALLBACK_UPDATE_MTU, NULL, app_ai_env[connect_index].mtu,
                                                AI_SPEC_BES, SET_BLE_FLAG(param->conidx));
                        }
                    }
                    ai_function_handle(CALLBACK_AI_CONNECT, NULL, AI_TRANSPORT_BLE, AI_SPEC_BES, SET_BLE_FLAG(param->conidx));
                }
            }
        }break;
        case BES_BLE_AI_TX_DONE_EVENT:
        {
            ai_function_handle(CALLBACK_DATA_SEND_DONE, NULL, 0, AI_SPEC_BES, SET_BLE_FLAG(param->conidx));
        }break;
        case BES_BLE_AI_RECEIVED_EVENT:
        {
            if(param->data.received.data_type == BES_BLE_AI_CMD)
            {
                ai_function_handle(CALLBACK_CMD_RECEIVE, param->data.received.data,
                                   param->data.received.data_len, AI_SPEC_BES, SET_BLE_FLAG(param->conidx));
            }
            else if(param->data.received.data_type == BES_BLE_AI_DATA)
            {
                ai_function_handle(CALLBACK_DATA_RECEIVE, param->data.received.data,
                                    param->data.received.data_len, AI_SPEC_BES, SET_BLE_FLAG(param->conidx));
            }
        }break;
        default:
            break;
    };
}

#endif
