/**
 * @brief Bluetooth Service Low Energy Audio Unicast Client
 *
 * @copyright Copyright (c) 2015-20223 BES Technic.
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
#ifndef __BT_SVC_LEA_UC_CLIENT_H__
#define __BT_SVC_LEA_UC_CLIENT_H__

#ifdef AOB_MOBILE_ENABLED
/*****************************header include********************************/
#include "bt_svc_lea_uc_client_conn_stm.h"

/******************************macro defination*****************************/
#define BTS_BT_UC_CLI_SET_BIT(data, value, bit) data = (value?(data|(1<<bit)):(data&(~(1<<bit))))
#define BTS_BT_UC_CLI_GET_BIT(data, bit)        ((data)&(1<<bit))

/******************************type defination******************************/
typedef enum
{
    BTS_LEA_UC_DIRECTION_TX = 0,
    BTS_LEA_UC_DIRECTION_RX,
    BTS_LEA_UC_DIRECTION_MAX,
} BTS_LEA_UC_STREAM_DIRECTION_E;

typedef enum
{
    BTS_LEA_UC_INPUT_MODE_NORMAL = 0,
    BTS_LEA_UC_INPUT_MODE_TXRX_INTE,
    BTS_LEA_UC_INPUT_MODE_MAX,
} BTS_LEA_UC_MODEL_E;

typedef struct
{
    bt_svc_lea_uc_cli_audio_param_t* playback;
    bt_svc_lea_uc_cli_audio_param_t* capture;
} bt_svc_lea_uc_cli_stream_start_t;

typedef struct
{
    int (*open)(uint8_t input_type, uint8_t mode);
    int (*close)(void);
    int (*conn_change)(bool conn);
    int (*stream_set)(uint8_t operate_bf, bool source, bool sink);
    int (*stream_output_change)(bool started);
    int (*stream_ctrl)(uint8_t cmd_type);
    int (*stream_param_get)(bt_svc_lea_uc_cli_audio_param_t** playback, bt_svc_lea_uc_cli_audio_param_t** capture);
} bt_svc_lea_uc_cli_input_func_t;

/****************************function declearation**************************/

void bt_svc_lea_uc_client_init();

void bt_svc_lea_uc_cli_event_report(bt_svc_lea_uc_cli_event_t* event);

void bts_lea_uc_client_pairing_init(uint8_t *param, int param_len);

int bt_svc_lea_uc_cli_stream_start(uint8_t direction, bt_svc_lea_uc_cli_stream_start_t*param);

int bt_svc_lea_uc_cli_stream_stop(uint8_t direction);

void bt_svc_lea_uc_cli_stream_vol_set(uint8_t direction, uint32_t vol);

void bt_svc_lea_uc_cli_conn_send_event(ble_bdaddr_t* bdaddr, BLE_MOBILE_CONNECT_EVENT event,uint32_t param0,uint32_t param1);

int bts_lea_uc_cli_input_usb_func_get(bt_svc_lea_uc_cli_input_func_t * func);

int bts_lea_uc_cli_input_af_func_get(bt_svc_lea_uc_cli_input_func_t * func);

int bts_lea_uc_cli_input_custom_func_get(bt_svc_lea_uc_cli_input_func_t * func);

void bt_svc_lea_uc_cli_conn_report(uint8_t conn_idx, uint8_t direction);

void bt_svc_lea_uc_cli_input_conn_change(bool conn);

bt_svc_lea_uc_cli_input_param_t* bts_lea_uc_cli_get_input_param(void);

void bt_svc_lea_uc_client_start_ble_audio(uint8_t con_lid);

#endif

#endif
