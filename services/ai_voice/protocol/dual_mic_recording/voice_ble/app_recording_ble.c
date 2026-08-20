/***************************************************************************
 *
 * Copyright 2015-2030 BES.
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

/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */
#ifdef DUAL_MIC_RECORDING
#include "bluetooth_ble_api.h"
#include "ai_transport.h"
#include "ai_manager.h"
#include "ai_thread.h"
#include "ai_control.h"
#include "app_ai_ble.h"
#include "app_recording_ble.h"
#include "app_ble_adv.h"

#define DEFAULT_IDX 0

#define APP_RECORDING_ADV_DATA         "\x05\xFF\x42\x45\x53"
#define APP_RECORDING_ADV_DATA_LEN     (5)

uint32_t app_recording_start_adv(void *advParam, uint32_t reserved)
{
    if (!advParam) {
        return 0;
    }

    ble_adv_activity_t *adv = (ble_adv_activity_t *)advParam;
    gap_adv_param_t *adv_param = &adv->adv_param;

    adv->user = USER_AI;
    adv_param->connectable = true;
    adv_param->scannable = true;
    adv_param->use_legacy_pdu = true;
    adv_param->include_tx_power_data = false;
    adv_param->fast_advertising = false;
    adv_param->own_addr_use_rpa = false;

    gap_dt_add_local_le_name(&adv_param->adv_data, adv_param->use_legacy_pdu, NULL);
    gap_dt_add_raw_data(&adv_param->adv_data, (const uint8_t *)APP_RECORDING_ADV_DATA, APP_RECORDING_ADV_DATA_LEN);
    return 1;
}

static bool app_recording_gatt_send(uint8_t* ptrData, uint32_t length, uint8_t conidx, bool isNtf, bool isCmd)
{
    bes_ble_ai_data_send_param_t param;

    param.ai_type         = BES_BLE_AI_SPEC_RECORDING;
    param.conidx          = conidx;
    param.gatt_event_type = isNtf ? BES_BLE_AI_GATT_NOTIFY : BES_BLE_AI_GATT_INDICATE;
    param.data_type       = isCmd ? BES_BLE_AI_CMD : BES_BLE_AI_DATA;
    param.data_len        = length;
    param.data            = ptrData;
    bes_ble_ai_gatt_data_send(&param);

    return true;
}

bool app_recording_gatt_send_cmd_via_notification(uint8_t* ptrData, uint32_t length, uint8_t conidx)
{
    return app_recording_gatt_send(ptrData, length, conidx, true, true);
}

void app_recording_gatt_send_cmd_via_indication(uint8_t* ptrData, uint32_t length, uint8_t conidx)
{
    app_recording_gatt_send(ptrData, length, conidx, false, true);
}

bool app_recording_gatt_send_data_via_notification(uint8_t* ptrData, uint32_t length, uint8_t conidx)
{
    return app_recording_gatt_send(ptrData, length, conidx, true, false);
}

void app_recording_gatt_send_data_via_indication(uint8_t* ptrData, uint32_t length, uint8_t conidx)
{
    app_recording_gatt_send(ptrData, length, conidx, false, false);
}

void app_recording_gatt_svc_event_report(bes_ble_ai_event_param_t *param)
{
    TRACE(0,"[%s] %d",__func__, param->event_type);

    switch(param->event_type)
    {
        case BES_BLE_AI_TX_DONE_EVENT:
        {
            ai_function_handle(CALLBACK_DATA_SEND_DONE, NULL, 0, AI_SPEC_RECORDING, 0);
        }
        break;
        case BES_BLE_AI_RECEIVED_EVENT:
        {
            if(param->data.received.data_type == BES_BLE_AI_DATA)
            {
                TRACE(2,"%s length is %d", __func__, param->data.received.data_len);
                ai_function_handle(CALLBACK_CMD_RECEIVE, param->data.received.data,
                                   param->data.received.data_len, AI_SPEC_RECORDING, 0);
            }
        }
        break;
        case BES_BLE_AI_CHANGE_CCC_EVENT:
        {
            uint8_t connect_index = app_ai_set_ble_connect_info(AI_TRANSPORT_BLE, AI_SPEC_RECORDING, param->conidx);
            if (!app_ai_ble_is_connected(connect_index) ||
                (param->conidx == app_ai_ble_get_connection_index(connect_index)))
            {
                if (param->data.chnage_ccc.ntf_ind_flag)
                {
                    app_ai_connected_evt_handler(param->conidx, connect_index);
                }
            }

            ai_function_handle(CALLBACK_AI_CONNECT, NULL, AI_TRANSPORT_BLE, AI_SPEC_RECORDING, 0);

        }
        break;
        default:
        break;
    };
}

#endif //__AI_VOICE_BLE_ENABLE__

