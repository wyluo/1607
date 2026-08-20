/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "factory_user_api.h"
#include "wifi_drv.h"

extern uint32_t __factory_start[];
extern uint32_t __factory_end[];

#ifndef FACTORY_SECTION_SIZE
#define FACTORY_SECTION_SIZE 0
#endif

#ifndef FACTORY_SECTOR_OFFSET
#define FACTORY_SECTOR_OFFSET 0
#endif

#define FACTORY_SECTOR_ADDR     ((uint32_t)(__factory_start) + FACTORY_SECTOR_OFFSET)

void factory_save_data_into_section(int id , uint8_t * data)
{
    enum NORFLASH_API_RET_T ret;
    uint32_t lock;
    if (NORFLASH_API_MODULE_ID_FACTORY == id) {
        lock = int_lock_global();
        ret = norflash_api_erase(NORFLASH_API_MODULE_ID_FACTORY,(uint32_t)FACTORY_SECTOR_ADDR, FACTORY_SECTOR_SIZE,false);
        int_unlock_global(lock);
        ASSERT(ret == NORFLASH_API_OK,"%s: erase failed! ret = %d.",__FUNCTION__,ret);
        lock = int_lock_global();
        ret = norflash_api_write(NORFLASH_API_MODULE_ID_FACTORY,(uint32_t)FACTORY_SECTOR_ADDR, (uint8_t *)data,FACTORY_SECTOR_SIZE,false);
        int_unlock_global(lock);
        ASSERT(ret == NORFLASH_API_OK,"%s: write failed! ret = %d.",__FUNCTION__,ret);
    } else {
        TRACE(0, "flash id is error ,must be MODULE_ID_FACTORY");
    }
}

int factory_section_save_data_to_flash(enum FLASH_DATA_TYPE data_type, struct wifi_factory_data *data)
{
    uint8_t *mempool = NULL;
    factory_section_t *factory_section_p = factory_section_get_base_addr();
    factory_section_wifi_t *factory_section_wifi_p = factory_section_get_wifi_data();
    int rf_band_select = factory_section_get_wifi_band();
    if (factory_section_p && factory_section_wifi_p) {
        TRACE(0, "factory_section_save_date_to_flash");
        mempool = (uint8_t *)malloc(FACTORY_SECTOR_SIZE);
        if (mempool == NULL) {
            TRACE(0, "malloc mem fail");
            return -1;
        }
        memcpy(mempool, factory_section_p, FACTORY_SECTOR_SIZE);
        factory_section_wifi_t *wifi_factory = (factory_section_wifi_t *)(mempool+FACTORY_SECTION_WIFI_OFFSET);
        if (data_type == FLASH_WIFI_ADDRESS) {
            memcpy(wifi_factory->data.mac_addr, data->wifi_addr, 6);
        } else if (data_type == FLASH_WIFI_TX_POWER_CH) {
            if (rf_band_select == BAND_5G) {
                wifi_factory->data.tx_power_ch_5G[data->index] = data->power;
                TRACE(0, "tx_power_ch_5G = 0x%04x",wifi_factory->data.tx_power_ch_5G[data->index]);
            } else if (rf_band_select == BAND_2G4) {
                wifi_factory->data.tx_power_ch[data->index] = data->power;
                TRACE(0, "tx_power_ch = 0x%04x",wifi_factory->data.tx_power_ch[data->index]);
#ifdef WIFI_6G
            } else if (rf_band_select == BAND_6G) {
                wifi_factory->data.tx_power_ch_6G[data->index] = data->power;
                TRACE(0, "tx_power_ch_6G = 0x%04x", wifi_factory->data.tx_power_ch_6G[data->index]);
#endif
            } else {
                TRACE(0, "%s The band set error",__func__);
            }
        } else if (data_type == FLASH_WIFI_TEMP) {
            if (rf_band_select == BAND_5G) {
                wifi_factory->data.temperature_5G = data->temp;
            } else if (rf_band_select == BAND_2G4) {
                wifi_factory->data.temperature = data->temp;
#ifdef WIFI_6G
            } else if (rf_band_select == BAND_6G) {
                wifi_factory->data.temperature_6G = data->temp;
#endif
            } else {
                TRACE(0, "%s The band set error",__func__);
            }
        } else if (data_type == FLASH_WIFI_XTAL) {
            wifi_factory->data.freq_cal = data->xtal;
            wifi_factory->data.freq_cal_flags = 1;
        } else if (data_type == FLASH_WIFI_POWER_TYPE) {
            if (rf_band_select == BAND_5G) {
                wifi_factory->data.tx_power_flags_5G = data->power_type;
                TRACE(0, "wifi_factory->data.tx_power_type_5G = %d" ,wifi_factory->data.tx_power_flags_5G);
            } else if(rf_band_select == BAND_2G4) {
                wifi_factory->data.tx_power_type = data->power_type;
                TRACE(0, "wifi_factory->data.tx_power_type = %d" ,wifi_factory->data.tx_power_type);
#ifdef WIFI_6G
            } else if (rf_band_select == BAND_6G) {
                wifi_factory->data.tx_power_flags_6G = data->power_type;
                TRACE(0, "wifi_factory->data.tx_power_flags_6G = %d" ,wifi_factory->data.tx_power_flags_6G);
#endif
            } else {
                TRACE(0, "%s The band set error",__func__);
            }
        } else if (data_type == FLASH_COUNTORY_CODE) {
            strcpy((char *)wifi_factory->data.country , data->counryCode);
        } else if (data_type == FLASH_BT_TX_POWER) {
            wifi_factory->data.bt_tx_power[data->index1] = data->div_value;
            wifi_factory->data.bt_tx_power[data->index1 + 1] = data->txPower;
        } else if (data_type == FLASH_BLE_POWER_CONTROL) {
            wifi_factory->data.ble_power_control = data->ble_power_control;
        } else if (data_type == FLASH_POWER_TABLE) {
            wifi_factory->data.wifi_table_select = data->table_index;
        }

        wifi_factory->head.crc =
            crc32_c(0, (unsigned char *)(&(wifi_factory->data)), sizeof(factory_section_wifi_data_t));
        factory_save_data_into_section(NORFLASH_API_MODULE_ID_FACTORY , mempool);
        free(mempool);
        mempool = NULL;
        return 0;
    } else {
        return -1;
    }
}

int factory_section_get_data_from_flash(enum FLASH_DATA_TYPE data_type)
{
    factory_section_wifi_t* wifi_data = NULL;
#ifndef WIFI_RAMRUN
    wifi_data = factory_section_get_wifi_data();
#endif
    if (wifi_data == NULL) {
        return -1;
    }
    int i = 0;
    int rf_band_select = factory_section_get_wifi_band();
    if (data_type == FLASH_WIFI_TX_POWER_CH) {
        if (rf_band_select == BAND_5G)
            for (i = 0; i < 26; i++)
                TRACE(0, "OK_BES_RF power_table_5G[%d]= 0x%04x", i, wifi_data->data.tx_power_ch_5G[i]);
        else if (rf_band_select == BAND_2G4)
            for (i = 0; i < 9; i++)
                TRACE(0, "OK_BES_RF power_table[%d]= 0x%04x", i, wifi_data->data.tx_power_ch[i]);
#ifdef WIFI_6G
        else if (rf_band_select == BAND_6G)
            for (i = 0; i < 13; i++)
                TRACE(0, "OK_BES_RF power_table_6G[%d]= 0x%04x", i, wifi_data->data.tx_power_ch_6G[i]);
#endif
    } else if (data_type == FLASH_WIFI_XTAL) {
        TRACE(0, "OK_BES_RF WIFI_CLOCK= 0x%04x flags =%d", wifi_data->data.freq_cal, wifi_data->data.freq_cal_flags);
    } else if (data_type == FLASH_WIFI_TEMP) {
        if (rf_band_select == BAND_5G)
            TRACE(0, "OK_BES_RF WIFI_TEMP_5G= %d", wifi_data->data.temperature_5G);
        else if (rf_band_select == BAND_2G4)
            TRACE(0, "OK_BES_RF WIFI_TEMP= %d", wifi_data->data.temperature);
#ifdef WIFI_6G
        else if (rf_band_select == BAND_6G)
            TRACE(0, "OK_BES_RF WIFI_TEMP_6G= %d", wifi_data->data.temperature_6G);
#endif
    } else if (data_type == FLASH_WIFI_ADDRESS) {
        TRACE(0, "OK_BES_RF WIFI_ADDR= %02x:%02x:%02x:%02x:%02x:%02x", wifi_data->data.mac_addr[0],wifi_data->data.mac_addr[1],wifi_data->data.mac_addr[2],
                                                                                        wifi_data->data.mac_addr[3],wifi_data->data.mac_addr[4],wifi_data->data.mac_addr[5]);
    } else if (data_type == FLASH_WIFI_POWER_TYPE) {
        if (rf_band_select == BAND_5G)
            TRACE(0, "OK_BES_RF WIFI_POWER_TYPE_5G= %d", wifi_data->data.tx_power_flags_5G);
        else if (rf_band_select == BAND_2G4)
            TRACE(0, "OK_BES_RF WIFI_POWER_TYPE= %d", wifi_data->data.tx_power_type);
#ifdef WIFI_6G
        else if (rf_band_select == BAND_6G)
            TRACE(0, "OK_BES_RF WIFI_POWER_TYPE_6G= %d", wifi_data->data.tx_power_flags_6G);
#endif
    } else if (data_type == FLASH_COUNTORY_CODE) {
        TRACE(0, "OK_BES_RF COUNTORY CODE= %s", wifi_data->data.country);
    } else if (data_type == FLASH_BT_TX_POWER) {
        for (i = 0; i < 3;i++) {
            TRACE(0, "OK_BES_RF BT TX POWER DIV_VALUE= 0x%04x\n", wifi_data->data.bt_tx_power[i]);
            TRACE(0, "OK_BES_RF BT TX POWER= 0x%04x", wifi_data->data.bt_tx_power[i+1]);
        }
    } else if (data_type == FLASH_BLE_POWER_CONTROL) {
        TRACE(0, "OK_BES_RF BLE POWER CONTROL= %x", wifi_data->data.ble_power_control);
    } else if (data_type == FLASH_POWER_TABLE) {
        TRACE(0, "OK_BES_RF SELECT POWER TABLE= %d", wifi_data->data.wifi_table_select);
        return wifi_data->data.wifi_table_select;
    } else {
        TRACE(0, "FAIL_BES_RF:get error");
        return -1;
    }
    return 0;
}
