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

#include "bts_iap2_api.h"
#include "bta_iap2_api.h"
#include "bthost_logger.h"

void bta_iap2_service_enable_default_accessory_name(bool enable)
{
    bts_iap2_service_enable_default_accessory_name(enable);
}

void bta_iap2_service_enable_default_reconnect(bool enable)
{
    bts_iap2_service_enable_default_reconnect(enable);
}

void bta_iap2_service_enable_recv_flow_control(bool enable)
{
    bts_iap2_service_enable_recv_flow_control(enable);
}

void bta_iap2_service_enable_send_flow_control(bool enable)
{
    bts_iap2_service_enable_send_flow_control(enable);
}

void bta_iap2_service_enable_delay_detect(bool enable)
{
    bts_iap2_service_enable_delay_detect(enable);
}

void bta_iap2_service_set_delay_detect_time(uint16_t delay_time)
{
    bts_iap2_service_set_delay_detect_time(delay_time);
}

void bta_iap2_service_enable_print_info_when_initialed(bool enable)
{
    bts_iap2_service_enable_print_info_when_initialed(enable);
}

void bta_iap2_service_enable_check_mfi_when_initialed(bool enable)
{
    bts_iap2_service_enable_check_mfi_when_initialed(enable);
}

void bta_iap2_service_register(bt_iap2_information_t* info, bt_iap2_accessory_cb_t* cb)
{
    bts_iap2_service_register(info, cb);
}

void bta_iap2_service_update_ident_info(bt_iap2_information_t* info, bt_iap2_ident_update_type_t type)
{
    bts_iap2_service_update_ident_info(info, type);
}

bool bta_iap2_service_send_ea_data_is_allowed(bt_bdaddr_t* addr)
{
    return bts_iap2_service_send_ea_data_is_allowed(addr);
}

bool bta_iap2_service_send_ea_data(bt_bdaddr_t* addr, uint8_t protocol_id, uint16_t session_id, uint16_t len, uint8_t* buf)
{
    return bts_iap2_service_send_ea_data(addr, protocol_id, session_id, len, buf);
}

bool bta_iap2_service_app_launch(bt_bdaddr_t* addr, uint8_t* app_bundle_id, uint8_t app_bundle_id_len, uint8_t AppLaunchMethod)
{
    return bts_iap2_service_app_launch(addr, app_bundle_id, app_bundle_id_len, AppLaunchMethod);
}

bool bta_iap2_service_is_connected(bt_bdaddr_t* addr)
{
    return bts_iap2_service_is_connected(addr);
}

bool bta_iap2_service_reconnect(bt_bdaddr_t* addr)
{
    return bts_iap2_service_reconnect(addr);
}

bool bta_iap2_service_connect(bt_bdaddr_t* addr)
{
    return bts_iap2_service_connect(addr);
}

bool bta_iap2_service_disconnect(bt_bdaddr_t* addr)
{
    return bts_iap2_service_disconnect(addr);
}

uint8_t bta_iap2_service_spp_local_channel()
{
    return bts_iap2_service_spp_local_channel();
}

void bta_iap2_service_set_mfi_i2c_gpio_config(bt_iap2_i2c_gpio_config_t* iap2_mfi_i2c_io_config)
{
    bts_iap2_service_set_mfi_i2c_gpio_config(iap2_mfi_i2c_io_config);
}

void bta_iap2_service_register_mfi_i2c_callback(bt_mfi_i2c_read_reg_data_cb read_cb, bt_mfi_i2c_write_reg_data_cb write_cb)
{
    bts_iap2_service_register_mfi_i2c_callback(read_cb, write_cb);
}

bool bta_iap2_service_check_mfi_i2c_is_idle()
{
    return bts_iap2_service_check_mfi_i2c_is_idle();
}

void bta_iap2_service_read_mfi_version()
{
    bts_iap2_service_read_mfi_version();
}

int bta_iap2_service_read_mfi_certificate(uint8_t* buf, uint16_t buf_len)
{
    return bts_iap2_service_read_mfi_certificate(buf, buf_len);
}

void bta_iap2_service_set_tws_sync_min_interval(uint16_t interval_ms)
{
    bts_iap2_service_set_tws_sync_min_interval(interval_ms);
}

bool bta_iap2_service_start_app_discovery(bt_bdaddr_t* addr, uint8_t* categories_data, uint8_t categories_data_len, uint16_t list_max)
{
    return bts_iap2_service_start_app_discovery(addr, categories_data, categories_data_len, list_max);
}

bool bta_iap2_service_stop_app_discovery(bt_bdaddr_t* addr)
{
    return bts_iap2_service_stop_app_discovery(addr);
}
