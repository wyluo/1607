/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include <stdint.h>
#include <stdio.h>
#include "cqueue.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_intersys.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sleep.h"
#include "string.h"
#include "bthci.h"
#include "bthci_io.h"
#include "bthci_debug.h"
#include "bthci_factory.h"
#include "bthci_ble_test.h"
#include "hal_phyif.h"
#include "hal_analogif.h"
#include "pmu.h"
#include "bt_drv_interface.h"
#include "factory_section.h"

#ifdef USE_CALIB_DATA
#include "bt_drv.h"
#define btdrv_set_freq_read_rf_reg(reg,val)      hal_analogif_reg_read((((reg) & 0xFFF) | 0x3000),val)
#define btdrv_set_freq_write_rf_reg(reg,val)     hal_analogif_reg_write((((reg) & 0xFFF) | 0x3000),val)

#ifdef USE_CALIB_DATA_FROM_EFUSE
#include "factory_efuse.h"
#elif defined(USE_CALIB_DATA_FROM_FLASH)
#include "factory_section.h"
#elif defined (USE_CALIB_DATA_FROM_LINUX)
#include "crc_c.h"
#endif
#endif /* USE_CALIB_DATA */

#define HCI_VENDOR_PKT  (0xFF)
#define HCI_EVENT_PKT  (0x04)
#define HCI_FACTORY_SUBCODE (0x06)

#define FACTORY_BT_HCI_RESET            0x0c03
#define FACTORY_BT_ENTER_SIGNAL_MODE    0x0c05
#define FACTORY_BT_SCAN                 0x0c1a
#define FACTORY_BT_ENTER_DUT_MODE       0x1803
#define FACTORY_BT_RXTX_SIGNAL          0xfc87
#define FACTORY_BT_LE_TRANSMITTER_TEST  0x2034
#define FACTORY_BT_LE_RECEIVER_TEST     0x2033
#define FACTORY_BT_LE_TEST_END          0x201f

static bool ble_nosignal_start_flag = false;

bool bthci_ble_nosig_is_start(void)
{
    return ble_nosignal_start_flag;
}

void bthci_read_reg(uint8_t *buff)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint16_t reg_val;
    uint32_t reg_addr = *(uint32_t *)(buff);
    uint32_t val;

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_read_reg;
    pkt_len += 5;

    if (reg_addr < 0x4000) {
        hal_analogif_reg_read((uint16_t)reg_addr, &reg_val);
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%04x=0x%04x", reg_addr, reg_val);
        TRACE(0, "read analog 0x%04x = 0x%04x", reg_addr, reg_val);
    } else if (reg_addr < 0x8000) {
        reg_addr -= 0x4000;
        hal_phyif_reg_read((uint16_t)reg_addr, &reg_val);
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%04x=0x%04x", reg_addr+=0x4000, reg_val);
        TRACE(0, "read phy 0x%04x = 0x%04x", reg_addr, reg_val);
    } else if(reg_addr < 0x8010) {
        reg_addr -= 0x8000;
        pmu_get_efuse((enum PMU_EFUSE_PAGE_T)reg_addr, &reg_val);
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%04x=0x%04x", reg_addr+0x8000, reg_val);
        TRACE(0, "read efuse 0x%04x = 0x%04x", reg_addr, reg_val);
    } else {
        val = *(uint32_t *)reg_addr;
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%08x=0x%08x", reg_addr, val);
        TRACE(0, "read 0x%08x = 0x%08x", reg_addr, val);
    }

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_write_reg(uint8_t *buff)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint16_t reg_val;
    uint32_t reg_addr = *(uint32_t *)(buff);
    uint32_t val = *(uint32_t *)(buff+4);

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_write_reg;
    pkt_len += 5;

    if (reg_addr < 0x4000) {
        reg_val = val;
        hal_analogif_reg_write((uint16_t)reg_addr, reg_val);
        hal_analogif_reg_read((uint16_t)reg_addr, &reg_val);
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%04x=0x%04x", reg_addr, reg_val);
        TRACE(0, "write analog 0x%04x=0x%04x done .(check 0x%04x)", reg_addr, (uint16_t)val, reg_val);
    } else if (reg_addr < 0x8000) {
        reg_addr -= 0x4000;
        reg_val = val;
        hal_phyif_reg_write((uint16_t)reg_addr, reg_val);
        hal_phyif_reg_read((uint16_t)reg_addr, &reg_val);
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%04x=0x%04x", reg_addr+=0x4000, reg_val);
        TRACE(0, "write phy 0x%04x=0x%04x done .(check 0x%04x)", reg_addr, (uint16_t)val, reg_val);
    } else {
        *(uint32_t *)reg_addr = val;
        uint32_t check_val = *(uint32_t *)reg_addr;
        pkt_len += snprintf((char*)tx_buff+7, sizeof(tx_buff)-7, "0x%08x=0x%08x", reg_addr, check_val);
        TRACE(0, "write 0x%08x=0x%08x done .(check 0x%08x) ", reg_addr, (uint32_t)val, (uint32_t)check_val);
    }

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_save_bt_power_cali(uint8_t *buff, enum bt_power_sel power_type)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    POSSIBLY_UNUSED int8_t ret;
    uint32_t *data_fill;
    char bdr_edr[4] = {'b', 'd', 'r'};

    if (power_type == EDR_POWER)
        bdr_edr[0] = 'e';

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = (power_type == BDR_POWER) ? bt_save_bdr_power : bt_save_edr_power;
    pkt_len += 5;
    POSSIBLY_UNUSED uint32_t div = buff[0];
    POSSIBLY_UNUSED uint32_t power_cali = buff[1];

    data_fill = (uint32_t *)(tx_buff + 7);

#ifdef USE_CALIB_DATA_FROM_EFUSE
    data_fill[0] = BT_POWER_SAVE_TO_EFUSE;
    pkt_len += sizeof(uint32_t);
    ret = factory_set_calib_data_to_efuse((power_type == BDR_POWER) ? RF_EFUSE_BDR_POWER : RF_EFUSE_EDR_POWER, power_cali);
    if (ret)
        TRACE(0, "save bt %s power cali data to efuse failed", bdr_edr);
    else
        TRACE(0, "bt %s power calib saved to efuse", bdr_edr);

    ret = (ret < 0) ? -ret : ret;
    data_fill[1] = ret;
    pkt_len += sizeof(uint32_t);

#elif defined(USE_CALIB_DATA_FROM_FLASH)
    data_fill[0] = BT_POWER_SAVE_TO_FLASH;
    pkt_len += sizeof(uint32_t);
#ifdef FLASH_NV_FACTORY
    ret = factory_section_set_bt_tx_power((power_type == BDR_POWER) ? 0 : 2, div, power_cali);
#else
    ret = -1;
#endif
    if (ret)
        TRACE(0, "save bt %s power cali data to flash failed", bdr_edr);
    else
        TRACE(0, "bt %s power calib saved to flash", bdr_edr);

    ret = ret ? FACTORY_SAVE_POWER_ERR : 0;
    data_fill[1] = ret;
    pkt_len += sizeof(uint32_t);

#elif defined(USE_CALIB_DATA_FROM_LINUX)
    data_fill[0] = BT_POWER_SAVE_TO_LINUX;
    pkt_len += sizeof(uint32_t);
    TRACE(0, "bt %s power calib save to linux file", bdr_edr);
#else
    data_fill[0] = 0xFF;
    pkt_len += sizeof(uint32_t);
    TRACE(0, "bt %s power calib save, mode error", bdr_edr);
#endif

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_save_bdr_power_cali(uint8_t *buff)
{
    bthci_save_bt_power_cali(buff, BDR_POWER);
}

void bthci_save_edr_power_cali(uint8_t *buff)
{
    bthci_save_bt_power_cali(buff, EDR_POWER);
}

/* only efuse need to set bt power calib flag */
void bthci_set_bt_power_cali_flag(void)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint32_t *data_fill;

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_set_power_cali_flag;
    pkt_len += 5;

    data_fill = (uint32_t *)(tx_buff + 7);

#ifdef USE_CALIB_DATA_FROM_EFUSE
    data_fill[0] = BT_POWER_SAVE_TO_EFUSE;
    pkt_len += sizeof(uint32_t);
    ret = factory_set_calib_data_to_efuse(RF_EFUSE_BT_CALIB_FLAGS, 1);
    if (ret)
        TRACE(0, "set bt power cali flag to efuse failed");
    else
        TRACE(0, "set bt power cali flag to efuse success");

    ret = (ret < 0) ? -ret : ret;
    data_fill[1] = ret;
    pkt_len += sizeof(uint32_t);

#elif defined(USE_CALIB_DATA_FROM_FLASH)
    data_fill[0] = BT_POWER_SAVE_TO_FLASH;
    pkt_len += sizeof(uint32_t);
#elif defined(USE_CALIB_DATA_FROM_LINUX)
    data_fill[0] = BT_POWER_SAVE_TO_LINUX;
    pkt_len += sizeof(uint32_t);
#else
    data_fill[0] = 0xFF;
    pkt_len += sizeof(uint32_t);
    TRACE(0, "set bt power cali flag, mode error");
#endif

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_get_power_cali(enum bt_power_sel power_type)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    POSSIBLY_UNUSED int8_t ret;
    uint32_t *data_fill;
    char bdr_edr[4] = {'b', 'd', 'r'};

    if (power_type == EDR_POWER)
        bdr_edr[0] = 'e';

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = (power_type == BDR_POWER) ? bt_get_bdr_power_cali : bt_get_edr_power_cali;
    pkt_len += 5;
    data_fill = (uint32_t *)(tx_buff + 7);

#ifdef USE_CALIB_DATA_FROM_EFUSE
    uint32_t div = 0x05;
    uint16_t power_cali = 0x0;
    data_fill[0] = BT_POWER_SAVE_TO_EFUSE;
    pkt_len += sizeof(uint32_t);
    ret = factory_get_calib_data_from_efuse((power_type == BDR_POWER) ? RF_EFUSE_BDR_POWER : RF_EFUSE_EDR_POWER, &power_cali);
    if (ret)
        TRACE(0, "get bt %s power cali data from efuse failed", bdr_edr);
    else
        TRACE(0, "get bt %s power cali data from efuse success", bdr_edr);

    ret = (ret < 0) ? -ret : ret;
    data_fill[1] = ret;
    data_fill[2] = div;
    data_fill[3] = power_cali;
    pkt_len += sizeof(uint32_t) * 3;

#elif defined(USE_CALIB_DATA_FROM_FLASH)
    uint32_t *bt_power_flash;
    data_fill[0] = BT_POWER_SAVE_TO_FLASH;
    pkt_len += sizeof(uint32_t);
    bt_power_flash = factory_section_get_bt_tx_power();
    if (!bt_power_flash) {
        TRACE(0, "get bt %s power cali data from flash failed", bdr_edr);
        ret = FACTORY_GET_POWER_FROM_FLASH_ERR;
        data_fill[1] = ret;
        pkt_len += sizeof(uint32_t);
    } else {
        TRACE(0, "get bt %s power cali data from flash success", bdr_edr);
        if (power_type == BDR_POWER) {
            data_fill[2] = bt_power_flash[0];
            data_fill[3] = bt_power_flash[1];
        } else {
            data_fill[2] = bt_power_flash[2];
            data_fill[3] = bt_power_flash[3];
        }
        data_fill[1] = 0;
        pkt_len += sizeof(uint32_t) * 3;
    }

#elif USE_CALIB_DATA_FROM_LINUX
    data_fill[0] = BT_POWER_SAVE_TO_LINUX;
    pkt_len += sizeof(uint32_t);
    TRACE(0, "get bt %s power calib from linux file", bdr_edr);
#else
    data_fill[0] = 0xFF;
    pkt_len += sizeof(uint32_t);
    TRACE(0, "get bt %s power calib, mode error", bdr_edr);
#endif

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_get_bdr_power_cali(void)
{
    bthci_get_power_cali(BDR_POWER);
}

void bthci_get_edr_power_cali(void)
{
    bthci_get_power_cali(EDR_POWER);
}

void bthci_set_bdr_power(uint8_t div, uint8_t power_level)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;

    btdrv_set_div_bdr_ble_txpower(div, power_level);
    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_set_bdr_power;
    tx_buff[7] = 0;

    pkt_len = 6;
    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_set_edr_power(uint8_t div, uint8_t power_level)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;

    btdrv_set_div_edr_txpower(div, power_level);
    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_set_edr_power;
    tx_buff[7] = 0;

    pkt_len = 6;
    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_set_factory_bt_addr(uint8_t* addr)
{
    int ret;
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint8_t *hci_data = &tx_buff[2];

#ifdef FLASH_NV_FACTORY
    ret = factory_section_set_bt_address(addr);
#else
    ret = -1;
#endif
    hci_data[0] = HCI_EVENT_PKT;
    hci_data[1] = HCI_VENDOR_PKT;
    hci_data[2] = 3;
    hci_data[3] = HCI_FACTORY_SUBCODE;
    hci_data[4] = bt_set_bt_addr;
    hci_data[5] = ret;

    pkt_len = 6;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_get_factory_bt_addr(void)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint8_t *hci_data = &tx_buff[2];

    hci_data[0] = HCI_EVENT_PKT;
    hci_data[1] = HCI_VENDOR_PKT;
    hci_data[2] = 8;
    hci_data[3] = HCI_FACTORY_SUBCODE;
    hci_data[4] = bt_get_bt_addr;

    uint8_t *bt_addr = factory_section_get_bt_address();
    if (bt_addr) {
        memcpy(&hci_data[5], bt_addr, 6);
    } else {
        TRACE(0, "bt_addr NULL");
        memset(&hci_data[5], 0, 6);
    }

    pkt_len = hci_data[2] + 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_set_factory_ble_addr(uint8_t* addr)
{
    int ret;
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint8_t *hci_data = &tx_buff[2];

#ifdef FLASH_NV_FACTORY
    ret = factory_section_set_ble_address(addr);
#else
    ret = -1;
#endif
    hci_data[0] = HCI_EVENT_PKT;
    hci_data[1] = HCI_VENDOR_PKT;
    hci_data[2] = 3;
    hci_data[3] = HCI_FACTORY_SUBCODE;
    hci_data[4] = bt_set_ble_addr;
    hci_data[5] = ret;

    pkt_len = hci_data[2] + 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_get_factory_ble_addr(void)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;
    uint8_t *hci_data = &tx_buff[2];

    hci_data[0] = HCI_EVENT_PKT;
    hci_data[1] = HCI_VENDOR_PKT;
    hci_data[2] = 8;
    hci_data[3] = HCI_FACTORY_SUBCODE;
    hci_data[4] = bt_get_ble_addr;

    uint8_t *ble_addr = factory_section_get_ble_address();
    if (ble_addr) {
        memcpy(&hci_data[5], ble_addr, 6);
    } else {
        TRACE(0, "ble_addr NULL");
        memset(&hci_data[5], 0, 6);
    }

    pkt_len = hci_data[2] + 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

void bthci_reboot_mcu(void)
{
    uint8_t tx_buff[32];
    uint16_t pkt_len = 0;

    tx_buff[2] = HCI_EVENT_PKT;
    tx_buff[3] = HCI_VENDOR_PKT;
    tx_buff[5] = HCI_FACTORY_SUBCODE;
    tx_buff[6] = bt_reboot_mcu;
    tx_buff[7] = 0; /* status code */
    pkt_len += 6;

    tx_buff[4] = pkt_len - 3;
    memcpy(&tx_buff[0], &pkt_len, sizeof(pkt_len));
    bthci_save_data_to_bth_queue(tx_buff, pkt_len + sizeof(pkt_len));
}

int bthci_print_factory_event(const uint8_t *buf, uint32_t len)
{
    uint16_t opcode;

    if (buf[2] == 0x04 && buf[3] == 0xff) {
        TRACE(0, "btrf reply data:");
        DUMP8("%02x ", buf, len);
        return 0;
    }

    if (buf[0] != 0x04) {
        return -1;
    }

    opcode = (buf[5] << 8) | buf[4];
    switch(opcode) {
        case FACTORY_BT_HCI_RESET:
        case FACTORY_BT_ENTER_SIGNAL_MODE:
        case FACTORY_BT_SCAN:
        case FACTORY_BT_ENTER_DUT_MODE:
        case FACTORY_BT_RXTX_SIGNAL:
        case FACTORY_BT_LE_TRANSMITTER_TEST:
        case FACTORY_BT_LE_RECEIVER_TEST:
        case FACTORY_BT_LE_TEST_END:
            TRACE(0, "btrf reply data:");
            DUMP8("%02x ", buf, len);
            break;
        default:
            break;
    }

    return 0;
}

int16_t hci_get_vendor_cmd_frame_len(uint8_t *buff, uint16_t len)
{
    uint16_t frame_len;
    uint8_t cmd;

    /* get command length according hci format by default*/
    frame_len = buff[5] + 4;
    cmd = buff[1];
    switch (cmd) {
    case bt_hci_reset:
        TRACE(0, "btrf cmd: bt_hci_reset");
        break;
    case bt_bdr_tx_signal:
        frame_len = 32;
        TRACE(0, "btrf cmd: bt_bdr_tx_signal");
        break;
    case bt_set_bdr_power:
        frame_len = 24;
        TRACE(0, "btrf cmd: bt_set_bdr_power");
        break;
    case bt_edr_tx_signal:
        frame_len = 32;
        TRACE(0, "btrf cmd: bt_edr_tx_signal");
        break;
    case bt_set_edr_power:
        frame_len = 24;
        TRACE(0, "btrf cmd: bt_set_edr_power");
        break;
    case bt_le_transmitter_test:
        TRACE(0, "btrf cmd: bt_le_transmitter_test");
        break;
    case bt_le_test_end:
        TRACE(0, "btrf cmd: bt_le_test_end");
        break;
    case bt_bdr_rx_signal:
        frame_len = 32;
        TRACE(0, "btrf cmd: bt_bdr_rx_signal");
        break;
    case bt_stop_rx_signal:
        frame_len = 32;
        TRACE(0, "btrf cmd: bt_stop_rx_signal");
        break;
    case bt_edr_rx_signal:
        frame_len = 32;
        TRACE(0, "btrf cmd: bt_edr_rx_signal");
        break;
    case bt_le_receiver_test:
        TRACE(0, "btrf cmd: bt_le_receiver_test");
        break;
    case bt_enter_signal_mode:
        TRACE(0, "btrf cmd: bt_enter_signal_mode");
        break;
    case bt_scan:
        TRACE(0, "btrf cmd: bt_scan");
        break;
    case bt_read_reg:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_read_reg");
        break;
    case bt_write_reg:
        frame_len = 8;
        TRACE(0, "btrf cmd: bt_write_reg");
        break;
    case bt_ble_nosignal_start:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_ble_nosignal_start");
        break;
    case bt_ble_nosignal_stop:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_ble_nosignal_stop");
        break;
    case bt_save_bdr_power:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_save_bdr_power");
        break;
    case bt_save_edr_power:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_save_edr_power");
        break;
    case bt_set_power_cali_flag:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_set_power_cali_flag");
        break;
    case bt_get_bdr_power_cali:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_get_bdr_power_cali");
        break;
    case bt_get_edr_power_cali:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_get_edr_power_cali");
        break;
    case bt_set_bt_addr:
        frame_len = 6;
        TRACE(0, "btrf cmd: bt_set_bt_addr");
        break;
    case bt_get_bt_addr:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_get_bt_addr");
        break;
    case bt_set_ble_addr:
        frame_len = 6;
        TRACE(0, "btrf cmd: bt_set_ble_addr");
        break;
    case bt_get_ble_addr:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_get_ble_addr");
        break;
    case bt_reboot_mcu:
        frame_len = 4;
        TRACE(0, "btrf cmd: bt_reboot_mcu");
        break;
    default:
        ASSERT(0, "unsupport cmd:%d", cmd);
        break;
    }
    return frame_len;
}

int bthci_vendor_frame_process(uint8_t vendor_cmd, uint8_t *tx_buf, uint16_t* hci_tx_len)
{
    uint16_t frame_len = *hci_tx_len;

    TRACE(0, "btrf raw data:");
    DUMP8("%02x ", tx_buf, frame_len);

    switch (vendor_cmd) {
    case bt_mp_start:
        /* code */
        break;
    case bt_hci_reset:
        /* code */
        break;
    case bt_bdr_tx_signal:
        btdrv_nosig_set_max_power_level();
        break;
    case bt_set_bdr_power:
        bthci_set_bdr_power(tx_buf[0], tx_buf[1]);
        frame_len = 0;
        break;
    case bt_edr_tx_signal:
        btdrv_nosig_set_max_power_level();
        break;
    case bt_set_edr_power:
        bthci_set_edr_power(tx_buf[0], tx_buf[1]);
        frame_len = 0;
        break;
    case bt_le_transmitter_test:
        btdrv_nosig_set_max_power_level();
        break;
    case bt_le_test_end:
        btdrv_nosig_clear_max_power_level();
        break;
    case bt_bdr_rx_signal:
        break;
    case bt_stop_rx_signal:
        break;
    case bt_edr_rx_signal:
        break;
    case bt_le_receiver_test:
        break;
    case bt_enter_signal_mode:
        break;
    case bt_scan:
        break;
    case bt_read_reg:
        bthci_read_reg(tx_buf);
        frame_len = 0;
        break;
    case bt_write_reg:
        bthci_write_reg(tx_buf);
        frame_len = 0;
        break;
    case bt_ble_nosignal_start:
        ble_nosignal_start_flag = true;
        ble_test_uart_open();
        frame_len = 0;
        break;
    case bt_ble_nosignal_stop:
        ble_nosignal_start_flag = false;
        ble_test_uart_close();
        frame_len = 0;
        break;
    case bt_save_bdr_power:
        bthci_save_bdr_power_cali(tx_buf);
        frame_len = 0;
        break;
    case bt_save_edr_power:
        bthci_save_edr_power_cali(tx_buf);
        frame_len = 0;
        break;
    case bt_set_power_cali_flag:
        bthci_set_bt_power_cali_flag();
        frame_len = 0;
        break;
    case bt_get_bdr_power_cali:
        bthci_get_bdr_power_cali();
        frame_len = 0;
        break;
    case bt_get_edr_power_cali:
        bthci_get_edr_power_cali();
        frame_len = 0;
        break;
    case bt_set_bt_addr:
        bthci_set_factory_bt_addr(tx_buf);
        frame_len = 0;
        break;
    case bt_get_bt_addr:
        bthci_get_factory_bt_addr();
        frame_len = 0;
        break;
    case bt_set_ble_addr:
        bthci_set_factory_ble_addr(tx_buf);
        frame_len = 0;
        break;
    case bt_get_ble_addr:
        bthci_get_factory_ble_addr();
        frame_len = 0;
        break;
    case bt_reboot_mcu:
        bthci_reboot_mcu();
        frame_len = 0;
        break;
    default:
        ASSERT(0, "unsupport cmd:%d", vendor_cmd);
        break;
    }

    *hci_tx_len = frame_len;
    return 0;
}

#ifdef USE_CALIB_DATA

void bthci_config_freq_cali(uint16_t freq_cali)
{
    uint16_t value;
    uint16_t freq_reg = 0x2e;

#if defined(CHIP_BEST2007)
    freq_reg = 0x07;
#endif

    btdrv_set_freq_read_rf_reg(freq_reg, &value);
    TRACE(0, "####freq_cali:%04x reg value= 0x%04x" , freq_cali, value);
    value &= ~( 0x1FF << 3 );

    freq_cali = (freq_cali & 0x1ff) << 3;

    value |= freq_cali;
    btdrv_set_freq_write_rf_reg(freq_reg, value);
    TRACE(0, "####bt write freq calib value =0x%04x" , value);
}

void bthci_tx_power_valid(uint32_t *power_calib)
{
    int i;
    for (i = 0; i < 3; i += 2) {
        if (power_calib[i] != 0x05) {
            TRACE(0, "bt div cali invalid, use default value");
            power_calib[i] = 0x05;
        }

        if (power_calib[i + 1] == 0x0 ||
            power_calib[i + 1] > 0x20) {
            TRACE(0, "bt powerlevel cali invalid, use default value");
            power_calib[i + 1] = ((i == 0) ? 0x10 : 0x15);
        }
    }
}

#ifdef USE_CALIB_DATA_FROM_EFUSE
void bthci_config_freq_calib_from_efuse(void)
{
    uint16_t cali_flag = 0, freq_cali = 0xa0; /* 0xa0:default value */

    factory_get_calib_data_from_efuse(RF_EFUSE_FREQ_CALIB_FLAGS, &cali_flag);

    if (cali_flag) {
        factory_get_calib_data_from_efuse(RF_EFUSE_FREQ_CALIB, &freq_cali);
        if (freq_cali == 0x0 || freq_cali > 0x1ff) {
            TRACE(0, "freq cali data invalid 0x%04x, use default value", freq_cali);
            freq_cali = 0xa0;
        }
    }

    bthci_config_freq_cali(freq_cali);
}

void bthci_config_power_cali_from_efuse(void)
{
    uint16_t bdr_cali, edr_cali, cali_flag = 0;
    uint32_t bt_calib[4] = {0x05, 0x0, 0x05, 0x0};

    factory_get_calib_data_from_efuse(RF_EFUSE_BT_CALIB_FLAGS, &cali_flag);

   if (cali_flag) {
        factory_get_calib_data_from_efuse(RF_EFUSE_BDR_POWER, &bdr_cali);
        factory_get_calib_data_from_efuse(RF_EFUSE_EDR_POWER, &edr_cali);
        bt_calib[1] = bdr_cali;
        bt_calib[3] = edr_cali;
        bthci_tx_power_valid(bt_calib);
        /* set power cali */
        btdrv_set_div_bdr_ble_txpower(bt_calib[0], bt_calib[1]);
        btdrv_set_div_edr_txpower(bt_calib[2], bt_calib[3]);
        TRACE(0, "config bt power cali data, 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                    bt_calib[0], bt_calib[1], bt_calib[2], bt_calib[3]);
    } else {
        //default value when not calib freq
        btdrv_set_div_bdr_ble_txpower(0x05, 0x10);
        btdrv_set_div_edr_txpower(0x05, 0x15);
        TRACE(0, "config bt power cali data, 0x05, 0x10, 0x05, 0x15");
    }
}
#endif /* USE_CALIB_DATA_FROM_EFUSE */

#ifdef USE_CALIB_DATA_FROM_FLASH
void bthci_config_freq_calib_from_flash(void)
{
    factory_section_wifi_t* bt_cali_data_p = NULL;
    uint16_t bt_freq_cali = 0x80; /* default value */
    bt_cali_data_p = factory_section_get_wifi_data();

    if (bt_cali_data_p) {
        if (bt_cali_data_p->data.freq_cal_flags != 1)
            TRACE(0, "bt freq cali flags set err, calibration not complete");
        else if (bt_cali_data_p->data.freq_cal == 0x0 || bt_cali_data_p->data.freq_cal > 0x1ff)
            TRACE(0, "freq cali data invalid 0x%04x, use default value", bt_cali_data_p->data.freq_cal);
        else
            bt_freq_cali = bt_cali_data_p->data.freq_cal;
    }

    bthci_config_freq_cali(bt_freq_cali);
}

void bthci_config_power_cali_from_flash()
{
    uint32_t bt_calib[4] = {0x05, 0x10, 0x05, 0x15};
    uint32_t *bt_power_flash = NULL;

    bt_power_flash = factory_section_get_bt_tx_power();
    if (bt_power_flash) {
        memcpy(&bt_calib[0], bt_power_flash, sizeof(bt_calib));
        bthci_tx_power_valid(bt_calib);

        btdrv_set_div_bdr_ble_txpower(bt_calib[0], bt_calib[1]);
        btdrv_set_div_edr_txpower(bt_calib[2], bt_calib[3]);
        TRACE(0, "config bt power cali data, 0x%02x, 0x%02x, 0x%02x, 0x%02x",
                    bt_calib[0], bt_calib[1], bt_calib[2], bt_calib[3]);
    } else {
        //default value when not calib freq
        btdrv_set_div_bdr_ble_txpower(0x05, 0x10);
        btdrv_set_div_edr_txpower(0x05, 0x15);
        TRACE(0, "config bt power cali data, 0x05, 0x10, 0x05, 0x15");
    }
}
#endif /* USE_CALIB_DATA_FROM_FLASH */

/* config from linux */
#ifdef USE_CALIB_DATA_FROM_LINUX
extern uint32_t bwifi_factory_cali_v[];

void bthci_config_factory_cali_from_linux(void)
{
    struct factory_calib_t *bt_cali_data_p = (struct factory_calib_t *)(bwifi_factory_cali_v);
    /* bt power cali default value */
    uint32_t bt_calib[4] = {0x05, 0x10, 0x05, 0x15};
    uint16_t bt_freq_cali = 0xa0;

    TRACE(0, "hci bt set power cali");

    if (bt_cali_data_p->head.crc !=
        crc32_c(0, (unsigned char *)(&(bt_cali_data_p->data)), sizeof(struct factory_data_t))) {
        TRACE(0, "bt factory crc error, use default value");
    } else {
        memcpy(bt_calib, bt_cali_data_p->data.bt_tx_power, sizeof(bt_calib));
        bthci_tx_power_valid(bt_calib);

        if (bt_cali_data_p->data.freq_cal_flags != 1)
            TRACE(0, "bt freq cali flags set err, calibration not complete");
        else if (bt_cali_data_p->data.freq_cal == 0x0 || bt_cali_data_p->data.freq_cal > 0x1ff)
            TRACE(0, "freq cali data invalid 0x%04x, use default value", bt_cali_data_p->data.freq_cal);
        else
            bt_freq_cali = bt_cali_data_p->data.freq_cal;
    }

    /* set power cali */
    btdrv_set_div_bdr_ble_txpower(bt_calib[0], bt_calib[1]);
    btdrv_set_div_edr_txpower(bt_calib[2], bt_calib[3]);

    /* set freq cali */
    bthci_config_freq_cali(bt_freq_cali);
}
#endif /* USE_CALIB_DATA_FROM_LINUX */

#endif /* USE_CALIB_DATA */

uint8_t* bthci_factory_get_bt_address(void)
{
    return factory_section_get_bt_address();
}

uint8_t* bthci_factory_get_ble_address(void)
{
    return factory_section_get_ble_address();
}
