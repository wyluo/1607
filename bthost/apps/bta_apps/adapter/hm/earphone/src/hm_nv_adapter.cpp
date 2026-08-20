/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifdef CUSTOMER_ADAPTER_HM_SUPPORT

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "bta_bt_api.h"
#include "bta_ble_api.h"

#include "nvrecord_bt.h"
#include "nvrecord_ble.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_NV"


#if (HM_MAX_PAIRED_DEVICES != MAX_BT_PAIRED_DEVICE_COUNT)
#error "HM_MAX_PAIRED_DEVICES and MAX_BT_PAIRED_DEVICE_COUNT are mismatched."
#endif

#if (HM_DEVICE_NAME_MAX_LEN < BTM_SHORT_NAME_MAX_LEN)
#error "HM_DEVICE_NAME_MAX_LEN is smaller than BTM_SHORT_NAME_MAX_LEN, it will cause boarder crossing in memory visiting."
#endif


#if (HM_MAX_PAIRED_DEVICES != BLE_RECORD_NUM)
#pragma message("HM_MAX_PAIRED_DEVICES and BLE_RECORD_NUM are mismatched.")
#endif

#if (HM_DEVICE_NAME_MAX_LEN < BLE_NAME_MAX_LEN)
#pragma message("HM_DEVICE_NAME_MAX_LEN is smaller than BLE_NAME_MAX_LEN, it will cause boarder crossing in memory visiting.")
#endif



extern "C" int app_reset(void);


uint8_t hm_adapt_bt_pair_load_list(hm_bt_paired_list_t* list)
{
    if (NULL == list) return 0xFF;

    nvrec_btdevicerecord *p_bt_records = NULL;
    list->count = nv_record_get_paired_dev_list(&p_bt_records);

    for (int i = 0; i < list->count; i++)
    {
        memcpy(list->devices[i].addr, p_bt_records[i].record.bdAddr.address, HM_BLUETOOTH_ADDR_LEN);
        memcpy(list->devices[i].name, p_bt_records[i].record.remote_dev_name, BTM_SHORT_NAME_MAX_LEN);
        memcpy(list->devices[i].link_key, p_bt_records[i].record.linkKey, HM_BT_LINK_KEY_SIZE);
        list->devices[i].a2dp_vol = p_bt_records[i].device_vol.a2dp_vol;
        list->devices[i].hfp_vol = p_bt_records[i].device_vol.hfp_vol;
    }

    return 0;
}

uint8_t hm_adapt_ble_pair_load_list(hm_ble_paired_list_t* list)
{
    if (NULL == list) return 0xFF;

    NV_RECORD_PAIRED_BLE_DEV_INFO_T *p_dev_info = nv_record_blerec_get_ptr();

    list->count = p_dev_info->saved_list_num;

    for (uint32_t i = 0; i < p_dev_info->saved_list_num; i++)
    {
        memcpy(list->devices[i].addr, p_dev_info->ble_nv[i].pairingInfo.peer_addr.addr, HM_BLUETOOTH_ADDR_LEN);
        list->devices[i].addr_type = p_dev_info->ble_nv[i].pairingInfo.peer_addr.addr_type;
        memcpy(list->devices[i].name, p_dev_info->ble_nv[i].pairingInfo.name, BLE_NAME_MAX_LEN);
        memcpy(list->devices[i].ltk, p_dev_info->ble_nv[i].pairingInfo.LTK, BLE_LTK_SIZE);
        list->devices[i].bonded = true;
    }

    return 0;
}

uint8_t hm_adapt_bluetooth_set_dongle(uint16_t conhdl)
{
    ble_bdaddr_t bleAddr = { 0 };
    bool is_le_link = bta_ble_get_addr_by_conhdl(conhdl, &bleAddr);
    bool success = false;

    if (is_le_link)
    {
        BleDevicePairingInfo ble_record = { 0 };
        if (nv_record_blerec_get_paired_dev_from_addr(&ble_record, (BLE_ADDR_INFO_T *)&bleAddr))
        {
            ble_record.is_dongle = true;
            nv_record_blerec_add(&ble_record);
            success = true;
        }
    }

    HM_LOG_I("set dongle {conhdl:0x%04x,is_le:%d,success:%d}", conhdl, is_le_link, success);

    return 0;
}

bool hm_adapt_is_ble_dongle(const ble_bdaddr_t *p_addr)
{
    BleDevicePairingInfo ble_record = { 0 };
    ble_bdaddr_t bleAddr = { 0 };
    memcpy(&bleAddr, p_addr, sizeof(ble_bdaddr_t));
    if (!nv_record_blerec_get_paired_dev_from_addr(&ble_record, (BLE_ADDR_INFO_T *)p_addr)) return false;
    return ble_record.is_dongle;
}

uint8_t hm_adapt_bluetooth_factory_reset(void)
{
    nv_record_rebuild(NV_REBUILD_ALL);
    return app_reset();
}

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
