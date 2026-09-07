/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "fcntl.h"
#include "strings.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include <time.h>
#include "hal_sleep.h"
#include "me_api.h"
static uint8_t adv_addr[6] = {0xb1,0x02,0xdb,0x50,0xec,0x50};
static uint16_t ble_adv_index = 0;

static int nuttx_bt_adv_handling(bool isEnabled)
{
    if (isEnabled)
    {
        U8 adv_data[31];
        U8 adv_data_len = 0;
        U8 scan_rsp_data[31];
        U8 scan_rsp_data_len = 0;
        ble_adv_index++;
        adv_data[adv_data_len++] = 2;
        adv_data[adv_data_len++] = 1;//BT_EIR_FLAGS;
        adv_data[adv_data_len++] = 6;//BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR;

        adv_data[adv_data_len++] = 3;
        adv_data[adv_data_len++] = 0xff;//BT_EIR_MANUFACTURER_DATA;

        adv_data[adv_data_len++] = ble_adv_index;
        adv_data[adv_data_len++] = ble_adv_index>>8;

        adv_data[adv_data_len++] = 5;
        adv_data[adv_data_len++] = 0x09;//BT_EIR_NAME_COMPLETE;
        adv_data[adv_data_len++] = 't';
        adv_data[adv_data_len++] = 'e';
        adv_data[adv_data_len++] = 's';
        adv_data[adv_data_len++] = 't';
        btif_me_ble_set_adv_data(adv_data_len, adv_data);
        btif_adv_para_struct_t adv_para;
        adv_para.interval_min = 32;
        adv_para.interval_max = 32;
        adv_para.adv_type = 3;//BT_LE_ADV_NONCONN_IND;
        adv_para.own_addr_type = 0;
        adv_para.peer_addr_type = 0;
        adv_para.adv_chanmap = 0x07;
        adv_para.adv_filter_policy = 0;
        btif_me_ble_set_adv_parameters(&adv_para);
        btif_me_set_ble_bd_address(adv_addr);
        btif_me_ble_set_adv_en(1);
    }
    else
        btif_me_ble_set_adv_en(0);
    return 0;
}
extern int app_bt_start_custom_function_in_bt_thread(
		    uint32_t param0, uint32_t param1, uint32_t funcPtr);

void nuttx_bt_adv_test()
{
    uint32_t loops = 0;
    ble_adv_index = 0;
    while (loops++ < 10000)
    {
        app_bt_start_custom_function_in_bt_thread(true, 0, (uint32_t)nuttx_bt_adv_handling);
        osDelay(20);
        app_bt_start_custom_function_in_bt_thread(false, 0, (uint32_t)nuttx_bt_adv_handling);
    }
}

static int nuttx_bt_scan_handling(bool isEnabled)
{
    if (isEnabled)
    {
        btif_scan_para_struct_t param;
        param.own_addr_type = 0;//GAPM_STATIC_ADDR;
        param.scan_filter_policy = 0;//SCAN_ALLOW_ADV_ALL;
        param.scan_interval = 0x0014;
        param.scan_window = 0x0010;
        param.scan_type = 0;//BT_LE_SCAN_PASSIVE;
        
        btif_me_ble_set_scan_parameter(&param);

        btif_me_ble_set_scan_en(true, 0/*SCAN_FILT_DUPLIC_EN*/);
    }
    else
    {
        btif_me_ble_set_scan_en(false, 0);
    }
}

void nuttx_bt_scan_test(bool onoff)
{
    app_bt_start_custom_function_in_bt_thread(onoff, 0, (uint32_t)nuttx_bt_scan_handling);
}

