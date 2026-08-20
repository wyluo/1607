
/***************************************************************************
 *
 * Copyright 2023-2030 BES.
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
#include "platform_bt_downlink_adapter.h"
#include "platform_bt_uplink_adapter.h"
#include "earbud_ux_api.h"

#define CUSTOM_ADAPTER_TEST(str, ...) TR_INFO(TR_MOD(BT_SVC), "[cat]: " str, ##__VA_ARGS__)
/**
  @brief 将大端地址转为一般标准蓝牙地址
  @param[in]addr:custom_base_bt_std_addr_t*
  @param[in]btaddr:big endian addr
  @param[in]
  @return
*/
void custom_base_big_endian_to_bdaddr(custom_base_bt_std_addr_t* addr, const uint8_t* btaddr)
{
    addr->nap = btaddr[0]<<8 | btaddr[1];
    addr->uap = btaddr[2];
    addr->lap = btaddr[3]<<16 | btaddr[4]<<8 | btaddr[5];
}
/**
  @brief 将小端地址转为一般标准蓝牙地址
  @param[in]addr:custom_base_bt_std_addr_t*
  @param[in]btaddr:little endian addr
  @param[in]
  @return
*/
void custom_base_little_endian_to_bdaddr(custom_base_bt_std_addr_t* addr, const uint8_t* btaddr)
{
    addr->nap = btaddr[5]<<8 | btaddr[4];
    addr->uap = btaddr[3];
    addr->lap = btaddr[2]<<16 | btaddr[1]<<8 | btaddr[0];
}
/*!
  @brief 将一般标准蓝牙地址转化为大端对齐
  @param[in]*addr,目标蓝牙地址的指针 *btaddr大端对齐蓝牙地址
  @param[in]
  @param[in]
  @return
*/
void custom_base_bdaddr_to_big_endian(const custom_base_bt_std_addr_t* addr,uint8_t* btaddr)
{
    btaddr[0] = (addr->nap >> 8 ) & 0xFF;
    btaddr[1] =  addr->nap & 0xFF;
    btaddr[2] =  addr->uap;
    btaddr[3] = (addr->lap >> 16) & 0xFF;
    btaddr[4] = (addr->lap >> 8 ) & 0xFF;
    btaddr[5] =  addr->lap & 0xFF;
}
/*!
  @brief 将一般标准蓝牙地址转化为小端对齐
  @param[in]*addr,目标蓝牙地址的指针 *btaddr小端对齐蓝牙地址
  @param[in]
  @param[in]
  @return
*/
void custom_base_bdaddr_to_little_endian(const custom_base_bt_std_addr_t* addr,uint8_t* btaddr)
{
    btaddr[5] = (addr->nap >> 8 ) & 0xFF;
    btaddr[4] =  addr->nap & 0xFF;
    btaddr[3] =  addr->uap;
    btaddr[2] = (addr->lap >> 16) & 0xFF;
    btaddr[1] = (addr->lap >> 8 ) & 0xFF;
    btaddr[0] =  addr->lap & 0xFF;
}
/*!
  @brief 将bt_bdaddr_t格式的地址转换成vivo定义的le蓝牙地址的结构体
  @param[in]*src:bt_bdaddr_t格式地址指针,大端对齐 *dst:vivo定义的地址结构体
  @param[in]bt_bdaddr_t:小端对齐地址
  @param[in]
  @return
*/
void convert_bt_little_addr_to_vivo_addr(const bt_bdaddr_t *src, custom_base_bt_std_addr_t *dst)
{
    custom_base_little_endian_to_bdaddr(dst,src->address);
}
