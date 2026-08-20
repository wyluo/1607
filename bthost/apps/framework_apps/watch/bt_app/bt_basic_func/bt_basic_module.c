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

#define LOG_TAG "bt_basic_func"
#include <stdlib.h>
#include <bt.h>
#include <advertiser_data.h>
#include "bt_module.h"
#include "bt_utils/bt_logger.h"
#include "bt_adapter.h"
#include "bt_le_scan.h"
#include "bt_le_advertiser.h"
#include "string.h"
#include "factory_section.h"

bt_instance_t* g_bt_basic_func_inst = NULL;

static bt_advertiser_t* g_adv_handle = NULL;
static bt_scanner_t* g_scanner = NULL;

/************************************ble adv****************************************/
#define ADV_LEN_MAX                         (33)
#define MTU_FOR_LEGACY                      (23)     // Default MTU for legacy BLE connections  
#define MTU_FOR_DATAPATH                    (251)
#define BLE_ADV_CLASS_UUID_16_BIT           ("\x3C\xFE")
#define BLE_ADV_CUST                        (BLE_ADV_WITH_FLAG  | BLE_ADV_WITH_CLASS_UUID_16BIT | BLE_ADV_WITH_MANU_DATA)
#define BLE_SCAN_RSP_DEFAULT                (BLE_ADV_WITH_COM_NAME)
#define BLE_ADV_DEFAULT_INTERVAL            100
#define BLE_ADV_DEFAULT_TXPWR               0
#define GET_MIN_VALUE(a, b)                 ((a) < (b)) ? (a) : (b)

#define BLE_ADV_LEGACY_MAX_LEN                    (31)
#define BLE_ADV_TYPE_FLAG                         (0x01)
#define BLE_ADV_TYPE_FLAG_LEN                     (1)
#define BLE_ADV_TYPE_CLASS_UUID_16_BIT            (0x03)
#define BLE_ADV_TYPE_CLASS_UUID_16_BIT_LEN        (2)
#define BLE_ADV_TYPE_CLASS_UUID_32_BIT            (0x05)
#define BLE_ADV_TYPE_CLASS_UUID_32_BIT_LEN        (4)
#define BLE_ADV_TYPE_CLASS_UUID_128_BIT           (0x07)
#define BLE_ADV_TYPE_CLASS_UUID_128_BIT_LEN       (16)
#define BLE_ADV_TYPE_SHORT_NAME                   (0x08)
#define BLE_ADV_TYPE_COM_NAME                     (0x09)
#define BLE_ADV_TYPE_TX_PWR                       (0x0A)
#define BLE_ADV_TYPE_TX_PWR_LEN                   (1)
#define BLE_ADV_TYPE_SOLICITE_UUID_16_BIT         (0x14)
#define BLE_ADV_TYPE_SOLICITE_UUID_16_BIT_LEN     (2)
#define BLE_ADV_TYPE_SOLICITE_UUID_128_BIT        (0x15)
#define BLE_ADV_TYPE_SOLICITE_UUID_128_BIT_LEN    (16)
#define BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT         (0x16)
#define BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT_LEN     (2)
#define BLE_ADV_TYPE_PUB_TGT_ADDR                 (0x17)
#define BLE_ADV_TYPE_PUB_TGT_ADDR_LEN             (6)
#define BLE_ADV_TYPE_RANDOM_TGT_ADDR              (0x18)
#define BLE_ADV_TYPE_RANDOM_TGT_ADDR_LEN          (6)
#define BLE_ADV_TYPE_APPREANCE                    (0x19)
#define BLE_ADV_TYPE_APPREANCE_LEN                (2)
#define BLE_ADV_TYPE_MANU_DATA                    (0xFF)
#define BLE_ADV_DEFAULT_APPEARANCE                ("\xc1\x00")
#define BLE_ADV_DEFAULT_UUID_128                  ("\x6e\x40\x00\x01\xb5\xa3\xf3\x93\xe0\xa9\xe5\x0e\x24\xdc\xca\x9e")
#define BLE_ADV_DEFAULT_CLASS_UUID_16_BIT         ("\x3C\xFE")

typedef enum {
    BLE_ADV_WITH_FLAG                  = 1 << 0,
    BLE_ADV_WITH_CLASS_UUID_16BIT      = 1 << 1,
    BLE_ADV_WITH_CLASS_UUID_32BIT      = 1 << 2,
    BLE_ADV_WITH_CLASS_UUID_128BIT     = 1 << 3,
    BLE_ADV_WITH_SHORT_NAME            = 1 << 4,
    BLE_ADV_WITH_COM_NAME              = 1 << 5,
    BLE_ADV_WITH_TX_PWR                = 1 << 6,
    BLE_ADV_WITH_SOLI_UUID_16BIT       = 1 << 7,
    BLE_ADV_WITH_SOLI_UUID_128BIT      = 1 << 8,
    BLE_ADV_WITH_SRV_DATA_UUID_16BIT   = 1 << 9,
    BLE_ADV_WITH_PUB_TGT_ADDR          = 1 << 10,
    BLE_ADV_WITH_RANDOM_TGT_ADDR       = 1 << 11,
    BLE_ADV_WITH_APPEARANCE            = 1 << 12,
    BLE_ADV_WITH_MANU_DATA             = 1 << 13,
} ble_mgr_adv_mem_t;

typedef struct {
    //ble_mgr_adv_param_t   param;
    uint8_t               adv[BLE_ADV_LEGACY_MAX_LEN];
    uint8_t               scanRsp[BLE_ADV_LEGACY_MAX_LEN];
}  __attribute__((packed)) ble_mgr_add_adv_t;

static bool bt_basic_allocator(void** data, uint32_t size)
{
    *data = malloc(size);
    if (!(*data))
        return false;

    return true;
}

/************************************ble adv****************************************/

static void on_advertising_start_cb(bt_advertiser_t* adv, uint8_t adv_id, uint8_t status)
{
    LOG_D("%s, ---ble--- adv start handle:%p, adv_id:%d, status:%d", __func__, adv, adv_id, status);
}

static void on_advertising_stopped_cb(bt_advertiser_t* adv, uint8_t adv_id)
{
    LOG_D("%s, ---ble--- adv stop handle:%p, adv_id:%d", __func__, adv, adv_id);
}

static advertiser_callback_t adv_callback = {
    sizeof(adv_callback),
    on_advertising_start_cb,
    on_advertising_stopped_cb
};

uint8_t bt_app_mgr_get_adv_data_data_lenth(uint8_t *advData, uint32_t advDataLen, uint32_t type,
                                                                uint8_t *name, uint8_t nameLen, uint8_t *data, uint8_t dataLen)
{
    uint8_t advLen = 0;
    uint8_t avail_space = advDataLen;
    if (advData == NULL || advDataLen == 0 || advDataLen >= ADV_LEN_MAX)
    {
        LOG_D("Error: Invalid advData or advDataLen in app_datapath_mgr_get_adv_data");
        return 0;
    }
    if (type & BLE_ADV_WITH_FLAG)
    {
        advData[advLen] = BLE_ADV_TYPE_FLAG_LEN + 1;
        advData[advLen + 1] = BLE_ADV_TYPE_FLAG;
        uint8_t flag = 0x06; 
        memcpy(advData + advLen + 2, &flag, BLE_ADV_TYPE_FLAG_LEN);
        advLen += BLE_ADV_TYPE_FLAG_LEN + 2;
        avail_space -= BLE_ADV_TYPE_FLAG_LEN + 2;
    }
    if (type & BLE_ADV_WITH_APPEARANCE)
    {
        advData[advLen] = BLE_ADV_TYPE_APPREANCE_LEN + 1;
        advData[advLen + 1] = BLE_ADV_TYPE_APPREANCE;
        memcpy(advData + advLen + 2, BLE_ADV_DEFAULT_APPEARANCE, BLE_ADV_TYPE_APPREANCE_LEN);
        advLen += BLE_ADV_TYPE_APPREANCE_LEN + 2;
        avail_space -= BLE_ADV_TYPE_APPREANCE_LEN + 2;
    }
    if (type & BLE_ADV_WITH_SOLI_UUID_128BIT)
    {
        advData[advLen] = BLE_ADV_TYPE_SOLICITE_UUID_128_BIT_LEN + 1;
        advData[advLen + 1] = BLE_ADV_TYPE_SOLICITE_UUID_128_BIT;
        memcpy(advData + advLen + 2, BLE_ADV_DEFAULT_UUID_128, BLE_ADV_TYPE_SOLICITE_UUID_128_BIT_LEN);
        advLen += BLE_ADV_TYPE_SOLICITE_UUID_128_BIT_LEN + 2;
        avail_space -= BLE_ADV_TYPE_SOLICITE_UUID_128_BIT_LEN + 2;
    }
    if (type & BLE_ADV_WITH_CLASS_UUID_16BIT)
    {
        advData[advLen] = BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT_LEN + 1;
        advData[advLen + 1] = BLE_ADV_TYPE_CLASS_UUID_16_BIT;
        memcpy(advData + advLen + 2, BLE_ADV_CLASS_UUID_16_BIT, BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT_LEN);
        advLen += BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT_LEN + 2;
        avail_space -= BLE_ADV_TYPE_SRV_DATA_UUID_16_BIT_LEN + 2;
    }
    if (type & BLE_ADV_WITH_MANU_DATA)
    {
        if(data != NULL)
        {
            avail_space = avail_space - 2;
            if (avail_space) {
                advData[advLen] = dataLen + 1;
                advData[advLen + 1] = BLE_ADV_TYPE_MANU_DATA;
                memcpy(advData + advLen + 2, data, dataLen);
                advLen += dataLen + 2;
                avail_space -= dataLen;
            }
        }
    }
    if (type & BLE_ADV_WITH_COM_NAME)
    {
        avail_space = avail_space - 2;
        if (avail_space) {
            uint8_t actual_name_len = GET_MIN_VALUE(nameLen, avail_space);
            advData[advLen] = actual_name_len + 1;
            advData[advLen + 1] = (actual_name_len < nameLen) ? BLE_ADV_TYPE_SHORT_NAME : BLE_ADV_TYPE_COM_NAME;
            memcpy(advData + advLen + 2, name, actual_name_len);
            advLen += actual_name_len + 2;
            avail_space -= actual_name_len;
        }
    }
    return advLen;
}

bt_advertiser_t* bt_app_start_adv(void* handle, uint8_t *data, uint8_t len)
{
    ble_adv_params_t params = { 0 };
    bt_advertiser_t* adv_handle = NULL;
    ble_mgr_add_adv_t advInfo;//= {0};
    uint8_t advDataMaxLen = sizeof(advInfo.adv);
    uint8_t *p_adv_data = NULL, *p_scan_rsp_data = NULL;
    uint16_t adv_len, scan_rsp_len;
    if (handle == NULL || data == NULL || len == 0 || len > advDataMaxLen) {
        LOG_D("Error: Invalid handle, data or length in bt_app_start_adv");
        return NULL; // Return NULL for failure if parameters are invalid
    }
    uint8_t * ble_name = factory_section_get_ble_name();
    int ble_name_length = strlen((char* )ble_name);
    params.adv_type = BT_LE_LEGACY_ADV_IND;
    bt_addr_set_empty(&params.peer_addr);
    params.peer_addr_type = BT_LE_ADDR_TYPE_PUBLIC;
    bt_addr_set_empty(&params.own_addr);
    params.own_addr_type = BT_LE_ADDR_TYPE_PUBLIC;
    params.interval = 100;
    params.tx_power = 0;
    params.channel_map = BT_LE_ADV_CHANNEL_DEFAULT;
    params.filter_policy = BT_LE_ADV_FILTER_WHITE_LIST_FOR_NONE;
    params.duration = 0;
    //apped adv user_data
    adv_len = bt_app_mgr_get_adv_data_data_lenth(advInfo.adv, advDataMaxLen, BLE_ADV_CUST,
                                                        ble_name, ble_name_length, data, len);
    scan_rsp_len = bt_app_mgr_get_adv_data_data_lenth(advInfo.scanRsp, advDataMaxLen,
                                                            BLE_SCAN_RSP_DEFAULT , ble_name, ble_name_length,NULL,len);
    p_adv_data = advInfo.adv;
    p_scan_rsp_data = advInfo.scanRsp;
    
    adv_handle = bt_le_start_advertising(handle, &params,
        p_adv_data, adv_len,
        p_scan_rsp_data, scan_rsp_len,
        &adv_callback);
    
    LOG_D("Advertising handle:%p", adv_handle);

    if (adv_handle == NULL) {
        LOG_D("Failed to start advertising");
        return NULL;
    }

    return adv_handle;
}

int bt_app_stop_adv(void* handle, bt_advertiser_t* adv_handle)
{
    if (adv_handle == NULL) {
        LOG_D("Error: adv_handle is NULL in bt_app_stop_adv");
        return -1;
    }
    LOG_D("Stopped advertising handle:%p ...", adv_handle);
    bt_le_stop_advertising(handle, adv_handle);
    LOG_D("Stopped advertising handle:%p Done", adv_handle);
    return 0;
}

static void on_scan_result_cb(bt_scanner_t* scanner, ble_scan_result_t* result)
{
    LOG_D("ScanResult ------" STRMAC "------", MAC2STR(result->addr.addr));
    LOG_D("AddrType:%d", result->addr_type);
    LOG_D("Rssi:%d", result->rssi);
    LOG_D("Type:%d", result->adv_type);
    advertiser_data_dump((uint8_t*)result->adv_data, result->length, NULL);
    LOG_D("\n");
}

static void on_scan_start_status_cb(bt_scanner_t* scanner, uint8_t status)
{
    LOG_D("%s, scanner:%p, status:%d", __func__, scanner, status);
}

static void on_scan_stopped_cb(bt_scanner_t* scanner)
{
    LOG_D("%s, scanner:%p", __func__, scanner);
}

static const scanner_callbacks_t scanner_callbacks = {
    sizeof(scanner_callbacks_t),
    on_scan_result_cb,
    on_scan_start_status_cb,
    on_scan_stopped_cb
};

bool bt_app_cmd_set_scan_mode(int argc, char** argv)
{
    uint8_t scanmode;

    if (argc < 1)
    {
        LOG_E("Invalid params");
        return false;
    }

    scanmode = atoi(argv[0]);
    LOG_D("%s scanmode:%x", __func__, scanmode);
    bt_adapter_set_scan_mode(g_bt_basic_func_inst, scanmode, 1);
    bt_adapter_set_page_scan_parameters(g_bt_basic_func_inst, BT_BR_SCAN_TYPE_INTERLACED, 0x400, 0x24);
    return true;
}

bool bt_app_cmd_start_adv(int argc, char** argv)
{
    LOG_D("%s", __func__);
    g_adv_handle = bt_app_start_adv(g_bt_basic_func_inst,(uint8_t*)"bt_basic_func",strlen("bt_basic_func"));
    return true;
}

bool bt_app_cmd_stop_adv(int argc, char** argv)
{
    LOG_D("%s", __func__);
    bt_app_stop_adv(g_bt_basic_func_inst, g_adv_handle);
    g_adv_handle = NULL;
    return true;
}

bool bt_app_cmd_start_scan(int argc, char** argv)
{
    LOG_D("%s", __func__);
    //ble_scan_filter_t filter = {};
    ble_scan_settings_t settings = { BT_SCAN_MODE_LOW_POWER, 0, BT_LE_SCAN_TYPE_PASSIVE, BT_LE_1M_PHY, { 0 } };
    g_scanner = bt_le_start_scan_settings(g_bt_basic_func_inst, &settings, &scanner_callbacks);
    return true;
}

bool bt_app_cmd_stop_scan(int argc, char** argv)
{
    LOG_D("%s", __func__);
    if (!g_scanner)
    {
        return false;
    }

    bt_le_stop_scan(g_bt_basic_func_inst, g_scanner);
    g_scanner = NULL;

    return true;
}

bool bt_app_cmd_auto_req_le_bond(int argc, char** argv)
{
    LOG_D("%s", __func__);

    bt_address_t* addrs = NULL;
    int num = 0;
    int transport = BT_TRANSPORT_BLE;

    if(!g_bt_basic_func_inst)
    {
        return false;
    }

    bt_adapter_get_connected_devices(g_bt_basic_func_inst, transport, &addrs, &num, bt_basic_allocator);
    for (int i = 0; i < num; i++)
    {
        bt_device_create_bond(g_bt_basic_func_inst,addrs + i, transport);
    }

    return true;
}

bool bt_app_cmd_auto_rm_le_bond(int argc, char** argv)
{
    LOG_D("%s", __func__);

    bt_address_t* addrs = NULL;
    int num = 0;
    int transport = BT_TRANSPORT_BLE;

    if(!g_bt_basic_func_inst)
    {
        return false;
    }

    bt_adapter_get_connected_devices(g_bt_basic_func_inst, transport, &addrs, &num, bt_basic_allocator);
    for (int i = 0; i < num; i++)
    {
        bt_device_remove_bond(g_bt_basic_func_inst,addrs + i, transport);
    }

    return true;
}

static bt_app_cmd_t g_bt_basic_func_cmds[] =
{
    {"set_scanmode", bt_app_cmd_set_scan_mode, "scan mode"},
    {"start_adv", bt_app_cmd_start_adv, "start adv"},
    {"stop_adv", bt_app_cmd_stop_adv, "stop adv"},
    {"start_scan", bt_app_cmd_start_scan, "start scan"},
    {"stop_scan", bt_app_cmd_stop_scan, "stop scan"},
    {"auto_req_le_bond", bt_app_cmd_auto_req_le_bond, "req le bond"},
    {"auto_rm_le_bond", bt_app_cmd_auto_rm_le_bond, "rm le bond record"},
};

static bool bt_basic_func_process_cmd(int argc, char** argv)
{
    if (argc < 1)
    {
        LOG_E("Invalid Params");
        return false;
    }
    for (int i = 0; i < sizeof(g_bt_basic_func_cmds)/sizeof(g_bt_basic_func_cmds[0]); i++)
    {
        if (strlen(g_bt_basic_func_cmds[i].name) == strlen(argv[0]) && strncmp(g_bt_basic_func_cmds[i].name, argv[0], strlen(argv[0])) == 0)
        {
            if (g_bt_basic_func_cmds[i].cmd)
            {
                g_bt_basic_func_cmds[i].cmd(argc - 1, &argv[1]);
                return true;
            }
        }
    }

    return true;
}

bool bt_basic_func_module_init(bt_instance_t* inst)
{


    LOG_D("%s enter! inst %p", __func__, inst);

    if(!bt_adapter_is_le_enabled(inst))
    {
        bt_adapter_enable(inst);
    }
    else
    {
        LOG_D("bt_adapter already enabled");
    }

    g_bt_basic_func_inst = inst;

    //ble_datapath_gattc_init(inst,loop);
    //ble_datapath_gatts_init(inst,loop);

    return true;
}

void bt_basic_func_module_cleanup(void)
{
    LOG_D("%s", __func__);
    g_bt_basic_func_inst = NULL;
    return;
}

bt_module_t bt_basic_func_module =
{
    .name = "bt_basic_func",
    .init = bt_basic_func_module_init,
    .cleanup = bt_basic_func_module_cleanup,
    .process_cmd = bt_basic_func_process_cmd,
};

