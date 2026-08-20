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

#include <stdio.h>
#include "cmsis.h"
#include "apps.h"
#include "app_bt.h"
#include "app_ble.h"
#include "bt_drv_interface.h"
#include "hal_bootmode.h"
#include "factory_section.h"
#include "bt_drv_reg_op.h"

void bt_enter_signalingtest_mode(void)
{
    TRACE(0, "APP: enter signaling test");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE|HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    app_reset();
}

void bt_enter_non_signalingtest_mode(void)
{
    TRACE(0, "APP: enter non-signaling test");
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_MODE|HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    app_reset();
}

void bt_vco_test_start(uint8_t chnl)
{
    btdrv_vco_test_start(chnl);
}

void bt_vco_test_stop(void)
{
    btdrv_vco_test_stop();
}

void bt_rf_set_xtal_fcap(uint32_t fcap, uint8_t is_direct)
{
    btdrv_rf_set_xtal_fcap(fcap, is_direct);
}

int bt_factory_section_xtal_fcap_set(unsigned int xtal_fcap)
{
    return factory_section_xtal_fcap_set(xtal_fcap);
}

int bt_factory_section_xtal_fcap_get(unsigned int *xtal_fcap)
{
    return factory_section_xtal_fcap_get(xtal_fcap);
}

bt_status_t bt_factory_nosignal_test_send_data(const uint8_t *data, uint8_t len)
{
    btdrv_SendData(data, len);
    return BT_STS_SUCCESS;
}

bt_status_t bts_device_disconnect_bt(void)
{
    app_is_disconnecting_all_bt_connections();
    return BT_STS_SUCCESS;
}

bt_status_t bt_disconnect_all_ble_links(void)
{
    app_ble_disconnect_all();
    return BT_STS_SUCCESS;
}

int8_t bt_device_get_rssi(void *ins, bt_bdaddr_t* addr)
{
    uint16_t conn_handle = app_bt_get_handle_byaddr((bt_bdaddr_t *)addr);
    rx_agc_t link_agc_info = {0};
    bt_drv_reg_op_read_rssi_in_dbm(conn_handle, &link_agc_info);
    return link_agc_info.rssi;
}

extern "C" int8_t bt_device_get_ble_rssi(const ble_bdaddr_t *p_addr)
{
    uint16_t conhdl = app_ble_get_conhdl_from_conidx(app_ble_get_conidx_from_addr(p_addr));
    rx_agc_t link_agc_info = {0};
    bt_drv_reg_op_read_ble_rssi_in_dbm(conhdl, &link_agc_info);
    return link_agc_info.rssi;
}

extern "C" bt_status_t bts_device_set_bt_addr(uint8_t *addr)
{
    bt_status_t status;
    status = btif_me_set_bt_address(addr);
    if(status == BT_STS_FAILED)
    {
        TRACE(0,"set hci bt addr fail");
        return status;
    }
    status = factory_section_set_bt_address(addr);
    if(status != BT_STS_SUCCESS)
    {
        TRACE(0,"set factory bt addr fail");
        return BT_STS_FAILED;
    }
    return BT_STS_SUCCESS;
}

extern "C" bt_status_t bt_device_set_ble_addr(uint8_t *addr)
{
    bt_status_t status;
    status = btif_me_set_ble_bd_address(addr);
    if(status == BT_STS_FAILED)
    {
        TRACE(0,"set hci ble addr fail");
        return status;
    }
    status = factory_section_set_ble_address(addr);
    if(status != BT_STS_SUCCESS)
    {
        TRACE(0,"set factory ble addr fail");
        return BT_STS_FAILED;
    }
    return BT_STS_SUCCESS;
}

extern "C" uint8_t *bt_device_get_local_addr(void)
{
    uint8_t* localBtAddr = factory_section_get_bt_address();
    ASSERT(localBtAddr, "%s: Bad bt address", __func__);
    return localBtAddr;
}
