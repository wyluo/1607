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
#include <string.h>
#include "pmu.h"
#include "hal_chipid.h"
#ifdef __RF_INIT_XTAL_CAP_FROM_NV__
#include "nvrecord_dev.h"
#endif
#include "bt_drv.h"
#include "bt_drv_interface.h"
#include "bt_drv_internal.h"
#include "bt_drv_reg_op.h"

//CHIP related
#include "bt_drv_1605_internal.h"
#include "bt_drv_1605_config.h"
#include "bt_1605_reg_map.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)
#define XTAL_FCAP_MAX_STEP                      (0x40)
#define XTAL_FCAP_NORMAL_SHIFT                  0
#define XTAL_FCAP_NORMAL_MASK                   (0x1FF << XTAL_FCAP_NORMAL_SHIFT)
#define XTAL_FCAP_NORMAL(n)                     BITFIELD_VAL(XTAL_FCAP_NORMAL, n)

static uint16_t xtal_fcap = DEFAULT_XTAL_FCAP;
static uint16_t init_xtal_fcap = DEFAULT_XTAL_FCAP;

struct RF_SYS_INIT_ITEM
{
    uint16_t reg;
    uint16_t set;
    uint16_t mask;
    uint16_t delay;
};

struct TX_RF_GIAN_TBL
{
    uint16_t tx_gain_gain0;
    uint16_t tx_gain_gain1;
    uint16_t tx_gain_gain2;
};

struct TX_DIG_GIAN_TBL
{
    uint16_t dig_gain_high;
    uint16_t dig_gain_mid;
    uint16_t dig_gain_low;
};

struct TX_PWR_SELECT_ITEM
{
    float pwr_dbm;
    struct TX_RF_GIAN_TBL tx_rf_gain;
    struct TX_DIG_GIAN_TBL tx_dig_gain;
    uint8_t pa_sel;
};


#if !defined (__HW_AGC__) && !defined(BT_RF_I2V_BYPASS)
//#error "sw agc dont support i2v mode."
#endif

#define TX_PWR_DPA_SEL_DISALBE          (1 << 0)
#define TX_PWR_DPA_SEL_ENABLE           (1 << 1)

static const struct TX_PWR_SELECT_ITEM tx_pwr_2point_select_t1[] =
{
    {14,  {0x0CDC, 0x1607, 0x0328}, {0x1ee0, 0x1ee0, 0x1ee0}, TX_PWR_DPA_SEL_DISALBE},   //14dbm
    {13,  {0x0CDC, 0x1607, 0x0328}, {0x1B00, 0x1B00, 0x1B00}, TX_PWR_DPA_SEL_DISALBE},   //13dbm
    {12,  {0x0CDC, 0x1607, 0x0328}, {0x1780, 0x1780, 0x1780}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x0CDC, 0x1607, 0x0328}, {0x1500, 0x1500, 0x1500}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x0CDC, 0x1607, 0x0328}, {0x1280, 0x1280, 0x1280}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x0CDC, 0x1607, 0x0328}, {0x1030, 0x1030, 0x1030}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x0CDC, 0x1607, 0x0328}, {0x0E60, 0x0E60, 0x0E60}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x0CDC, 0x1607, 0x0328}, {0x0CC0, 0x0CC0, 0x0CC0}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x0CDC, 0x1607, 0x0328}, {0x0b60, 0x0b60, 0x0b60}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x0CDC, 0x1607, 0x0328}, {0x0A10, 0x0A10, 0x0A10}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x0CDC, 0x1607, 0x0328}, {0x0900, 0x0900, 0x0900}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x0CDC, 0x1607, 0x0328}, {0x1e9f, 0x1e9f, 0x1e9f}, TX_PWR_DPA_SEL_ENABLE},    //3dbm
    {2,   {0x0CDC, 0x1607, 0x0328}, {0x1B1F, 0x1B1F, 0x1B1F}, TX_PWR_DPA_SEL_ENABLE},    //2dbm
    {1,   {0x0CDC, 0x1607, 0x0328}, {0x1840, 0x1840, 0x1840}, TX_PWR_DPA_SEL_ENABLE},    //1dbm
    {0,   {0x0CDC, 0x1607, 0x0328}, {0x1580, 0x1580, 0x1580}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x0CDC, 0x1607, 0x0328}, {0x1320, 0x1320, 0x1320}, TX_PWR_DPA_SEL_ENABLE},    //-1dbm
    {-2,  {0x0CDC, 0x1607, 0x0328}, {0x1100, 0x1100, 0x1100}, TX_PWR_DPA_SEL_ENABLE},    //-2dbm
    {-3,  {0x0CDC, 0x1607, 0x0328}, {0x0F20, 0x0F20, 0x0F20}, TX_PWR_DPA_SEL_ENABLE},    //-3dbm
    {-4,  {0x0CDC, 0x1607, 0x0328}, {0x0D70, 0x0D70, 0x0D70}, TX_PWR_DPA_SEL_ENABLE},    //-4dbm
    {-5,  {0x0CDC, 0x1607, 0x0328}, {0x0BF8, 0x0BF8, 0x0BF8}, TX_PWR_DPA_SEL_ENABLE},    //-5dbm
    {-6,  {0x0CDC, 0x1607, 0x0328}, {0x0AA0, 0x0AA0, 0x0AA0}, TX_PWR_DPA_SEL_ENABLE},    //-6dbm
    {-7,  {0x0CDC, 0x1607, 0x0328}, {0x0978, 0x0978, 0x0978}, TX_PWR_DPA_SEL_ENABLE},    //-7dbm
    {-8,  {0x0CDC, 0x1607, 0x0328}, {0x0870, 0x0870, 0x0870}, TX_PWR_DPA_SEL_ENABLE},    //-8dbm
    {-9,  {0x0CDC, 0x1607, 0x0328}, {0x0790, 0x0790, 0x0790}, TX_PWR_DPA_SEL_ENABLE},    //-9dbm
    {-10, {0x0CDC, 0x1607, 0x0328}, {0x06BC, 0x06BC, 0x06BC}, TX_PWR_DPA_SEL_ENABLE},    //-10dbm
    {-11, {0x0CDC, 0x1607, 0x0328}, {0x05FE, 0x05FE, 0x05FE}, TX_PWR_DPA_SEL_ENABLE},    //-11dbm
    {-12, {0x0CDC, 0x1607, 0x0328}, {0x0544, 0x0544, 0x0544}, TX_PWR_DPA_SEL_ENABLE},    //-12dbm
    {-13, {0x0CDC, 0x1607, 0x0328}, {0x04B0, 0x04B0, 0x04B0}, TX_PWR_DPA_SEL_ENABLE},    //-13dbm
    {-14, {0x0CDC, 0x1607, 0x0328}, {0x042F, 0x042F, 0x042F}, TX_PWR_DPA_SEL_ENABLE},    //-14dbm
    {-15, {0x0CDC, 0x1607, 0x0328}, {0x03C0, 0x03C0, 0x03C0}, TX_PWR_DPA_SEL_ENABLE},    //-15dbm
    {-16, {0x0CDC, 0x1607, 0x0328}, {0x0358, 0x0358, 0x0358}, TX_PWR_DPA_SEL_ENABLE},    //-16dbm
    {-17, {0x0CDC, 0x1607, 0x0328}, {0x02FC, 0x02FC, 0x02FC}, TX_PWR_DPA_SEL_ENABLE},    //-17dbm
    {-18, {0x0CDC, 0x1607, 0x0328}, {0x02AA, 0x02AA, 0x02AA}, TX_PWR_DPA_SEL_ENABLE},    //-18dbm
    {-19, {0x0CDC, 0x1607, 0x0328}, {0x0260, 0x0260, 0x0260}, TX_PWR_DPA_SEL_ENABLE},    //-19dbm
    {-20, {0x0CDC, 0x1607, 0x0328}, {0x021F, 0x021F, 0x021F}, TX_PWR_DPA_SEL_ENABLE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_br_polar_select_t1[] =
{
    {15,  {0x3FFF, 0x1607, 0x0328}, {0x01C6, 0x01C6, 0x01C6}, TX_PWR_DPA_SEL_DISALBE},   //15dbm
    {14,  {0x3FFF, 0x1607, 0x0328}, {0x0193, 0x0193, 0x0193}, TX_PWR_DPA_SEL_DISALBE},   //14dbm
    {13,  {0x3FFF, 0x1607, 0x0328}, {0x0166, 0x0166, 0x0166}, TX_PWR_DPA_SEL_DISALBE},   //13dbm
    {12,  {0x3FFF, 0x1607, 0x0328}, {0x013E, 0x013E, 0x013E}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x3FFF, 0x1607, 0x0328}, {0x011A, 0x011A, 0x011A}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x1607, 0x0328}, {0x00FA, 0x00FA, 0x00FA}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x1607, 0x0328}, {0x00DE, 0x00DE, 0x00DE}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x1607, 0x0328}, {0x00C5, 0x00C5, 0x00C5}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x1607, 0x0328}, {0x00AF, 0x00AF, 0x00AF}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x1607, 0x0328}, {0x009B, 0x009B, 0x009B}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x1607, 0x0328}, {0x008A, 0x008A, 0x008A}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x1607, 0x0328}, {0x007A, 0x007A, 0x007A}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x1607, 0x0328}, {0x01A0, 0x01A0, 0x01A0}, TX_PWR_DPA_SEL_ENABLE},    //3dbm
    {2,   {0x3FFF, 0x1607, 0x0328}, {0x0171, 0x0171, 0x0171}, TX_PWR_DPA_SEL_ENABLE},    //2dbm
    {1,   {0x3FFF, 0x1607, 0x0328}, {0x0147, 0x0147, 0x0147}, TX_PWR_DPA_SEL_ENABLE},    //1dbm
    {0,   {0x3FFF, 0x1607, 0x0328}, {0x0122, 0x0122, 0x0122}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x3FFF, 0x1607, 0x0328}, {0x0101, 0x0101, 0x0101}, TX_PWR_DPA_SEL_ENABLE},    //-1dbm
    {-2,  {0x3FFF, 0x1607, 0x0328}, {0x00E4, 0x00E4, 0x00E4}, TX_PWR_DPA_SEL_ENABLE},    //-2dbm
    {-3,  {0x3FFF, 0x1607, 0x0328}, {0x00CA, 0x00CA, 0x00CA}, TX_PWR_DPA_SEL_ENABLE},    //-3dbm
    {-4,  {0x3FFF, 0x1607, 0x0328}, {0x00B3, 0x00B3, 0x00B3}, TX_PWR_DPA_SEL_ENABLE},    //-4dbm
    {-5,  {0x3FFF, 0x1607, 0x0328}, {0x009F, 0x009F, 0x009F}, TX_PWR_DPA_SEL_ENABLE},    //-5dbm
    {-6,  {0x3FFF, 0x1607, 0x0328}, {0x008D, 0x008D, 0x008D}, TX_PWR_DPA_SEL_ENABLE},    //-6dbm
    {-7,  {0x3FFF, 0x1607, 0x0328}, {0x007D, 0x007D, 0x007D}, TX_PWR_DPA_SEL_ENABLE},    //-7dbm
    {-8,  {0x3FFF, 0x1607, 0x0328}, {0x006F, 0x006F, 0x006F}, TX_PWR_DPA_SEL_ENABLE},    //-8dbm
    {-9,  {0x3FFF, 0x1607, 0x0328}, {0x0062, 0x0062, 0x0062}, TX_PWR_DPA_SEL_ENABLE},    //-9dbm
    {-10, {0x3FFF, 0x1607, 0x0328}, {0x0057, 0x0057, 0x0057}, TX_PWR_DPA_SEL_ENABLE},    //-10dbm
    {-11, {0x3FFF, 0x1607, 0x0328}, {0x004D, 0x004D, 0x004D}, TX_PWR_DPA_SEL_ENABLE},    //-11dbm
    {-12, {0x3FFF, 0x1607, 0x0328}, {0x0044, 0x0044, 0x0044}, TX_PWR_DPA_SEL_ENABLE},    //-12dbm
    {-13, {0x3FFF, 0x1607, 0x0328}, {0x003C, 0x003C, 0x003C}, TX_PWR_DPA_SEL_ENABLE},    //-13dbm
    {-14, {0x3FFF, 0x1607, 0x0328}, {0x0035, 0x0035, 0x0035}, TX_PWR_DPA_SEL_ENABLE},    //-14dbm
    {-15, {0x3FFF, 0x1607, 0x0328}, {0x002F, 0x002F, 0x002F}, TX_PWR_DPA_SEL_ENABLE},    //-15dbm
    {-16, {0x3FFF, 0x1607, 0x0328}, {0x002A, 0x002A, 0x002A}, TX_PWR_DPA_SEL_ENABLE},    //-16dbm
    {-17, {0x3FFF, 0x1607, 0x0328}, {0x0025, 0x0025, 0x0025}, TX_PWR_DPA_SEL_ENABLE},    //-17dbm
    {-18, {0x3FFF, 0x1607, 0x0328}, {0x0021, 0x0021, 0x0021}, TX_PWR_DPA_SEL_ENABLE},    //-18dbm
    {-19, {0x3FFF, 0x1607, 0x0328}, {0x001D, 0x001D, 0x001D}, TX_PWR_DPA_SEL_ENABLE},    //-19dbm
    {-20, {0x3FFF, 0x1607, 0x0328}, {0x001A, 0x001A, 0x001A}, TX_PWR_DPA_SEL_ENABLE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_polar_select_t1[] =
{
    {12,  {0x3FFF, 0x1607, 0x0328}, {0x01C6, 0x01C6, 0x01C6}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x3FFF, 0x1607, 0x0328}, {0x0193, 0x0193, 0x0193}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x1607, 0x0328}, {0x0166, 0x0166, 0x0166}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x1607, 0x0328}, {0x013E, 0x013E, 0x013E}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x1607, 0x0328}, {0x011A, 0x011A, 0x011A}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x1607, 0x0328}, {0x00FA, 0x00FA, 0x00FA}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x1607, 0x0328}, {0x00DE, 0x00DE, 0x00DE}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x1607, 0x0328}, {0x00C5, 0x00C5, 0x00C5}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x1607, 0x0328}, {0x00AF, 0x00AF, 0x00AF}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x1607, 0x0328}, {0x009B, 0x009B, 0x009B}, TX_PWR_DPA_SEL_DISALBE},   //3dbm
    {2,   {0x3FFF, 0x1607, 0x0328}, {0x008A, 0x008A, 0x008A}, TX_PWR_DPA_SEL_DISALBE},   //2dbm
    {1,   {0x3FFF, 0x1607, 0x0328}, {0x007A, 0x007A, 0x007A}, TX_PWR_DPA_SEL_DISALBE},   //1dbm
    {0,   {0x3FFF, 0x1607, 0x0328}, {0x01A0, 0x01A0, 0x01A0}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x3FFF, 0x1607, 0x0328}, {0x0171, 0x0171, 0x0171}, TX_PWR_DPA_SEL_ENABLE},   //-1dbm
    {-2,  {0x3FFF, 0x1607, 0x0328}, {0x0147, 0x0147, 0x0147}, TX_PWR_DPA_SEL_ENABLE},   //-2dbm
    {-3,  {0x3FFF, 0x1607, 0x0328}, {0x0122, 0x0122, 0x0122}, TX_PWR_DPA_SEL_ENABLE},   //-3dbm
    {-4,  {0x3FFF, 0x1607, 0x0328}, {0x0101, 0x0101, 0x0101}, TX_PWR_DPA_SEL_ENABLE},   //-4dbm
    {-5,  {0x3FFF, 0x1607, 0x0328}, {0x00E4, 0x00E4, 0x00E4}, TX_PWR_DPA_SEL_ENABLE},   //-5dbm
    {-6,  {0x3FFF, 0x1607, 0x0328}, {0x00CA, 0x00CA, 0x00CA}, TX_PWR_DPA_SEL_ENABLE},   //-6dbm
    {-7,  {0x3FFF, 0x1607, 0x0328}, {0x00B3, 0x00B3, 0x00B3}, TX_PWR_DPA_SEL_ENABLE},   //-7dbm
    {-8,  {0x3FFF, 0x1607, 0x0328}, {0x009F, 0x009F, 0x009F}, TX_PWR_DPA_SEL_ENABLE},   //-8dbm
    {-9,  {0x3FFF, 0x1607, 0x0328}, {0x008D, 0x008D, 0x008D}, TX_PWR_DPA_SEL_ENABLE},   //-9dbm
    {-10, {0x3FFF, 0x1607, 0x0328}, {0x007D, 0x007D, 0x007D}, TX_PWR_DPA_SEL_ENABLE},   //-10dbm
    {-11, {0x3FFF, 0x1607, 0x0328}, {0x006F, 0x006F, 0x006F}, TX_PWR_DPA_SEL_ENABLE},   //-11dbm
    {-12, {0x3FFF, 0x1607, 0x0328}, {0x0062, 0x0062, 0x0062}, TX_PWR_DPA_SEL_ENABLE},   //-12dbm
    {-13, {0x3FFF, 0x1607, 0x0328}, {0x0057, 0x0057, 0x0057}, TX_PWR_DPA_SEL_ENABLE},   //-13dbm
    {-14, {0x3FFF, 0x1607, 0x0328}, {0x004D, 0x004D, 0x004D}, TX_PWR_DPA_SEL_ENABLE},   //-14dbm
    {-15, {0x3FFF, 0x1607, 0x0328}, {0x0044, 0x0044, 0x0044}, TX_PWR_DPA_SEL_ENABLE},   //-15dbm
    {-16, {0x3FFF, 0x1607, 0x0328}, {0x003C, 0x003C, 0x003C}, TX_PWR_DPA_SEL_ENABLE},   //-16dbm
    {-17, {0x3FFF, 0x1607, 0x0328}, {0x0035, 0x0035, 0x0035}, TX_PWR_DPA_SEL_ENABLE},   //-17dbm
    {-18, {0x3FFF, 0x1607, 0x0328}, {0x002F, 0x002F, 0x002F}, TX_PWR_DPA_SEL_ENABLE},   //-18dbm
    {-19, {0x3FFF, 0x1607, 0x0328}, {0x002A, 0x002A, 0x002A}, TX_PWR_DPA_SEL_ENABLE},   //-19dbm
    {-20, {0x3FFF, 0x1607, 0x0328}, {0x0025, 0x0025, 0x0025}, TX_PWR_DPA_SEL_ENABLE},   //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_2point_select_t2[] =
{
    {14,  {0x0CDC, 0x1607, 0x0328}, {0x1EE0, 0x1EE0, 0x1EE0}, TX_PWR_DPA_SEL_DISALBE},   //14dbm
    {13,  {0x0CDC, 0x1607, 0x0328}, {0x1B00, 0x1B00, 0x1B00}, TX_PWR_DPA_SEL_DISALBE},   //13dbm
    {12,  {0x0CDC, 0x1607, 0x0328}, {0x1780, 0x1780, 0x1780}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x0CDC, 0x1607, 0x0328}, {0x1500, 0x1500, 0x1500}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x0CDC, 0x1607, 0x0328}, {0x1280, 0x1280, 0x1280}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x0CDC, 0x1607, 0x0328}, {0x1280, 0x1280, 0x1280}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x0CDC, 0x1607, 0x0328}, {0x0E60, 0x0E60, 0x0E60}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x0CDC, 0x1607, 0x0328}, {0x0CC0, 0x0CC0, 0x0CC0}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x0CDC, 0x1607, 0x0328}, {0x0B60, 0x0B60, 0x0B60}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x0CDC, 0x1607, 0x0328}, {0x0A10, 0x0A10, 0x0A10}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x0CDC, 0x1607, 0x0328}, {0x0900, 0x0900, 0x0900}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x0CDC, 0x1607, 0x0328}, {0x1E9F, 0x1E9F, 0x1E9F}, TX_PWR_DPA_SEL_ENABLE},    //3dbm
    {2,   {0x0CDC, 0x1607, 0x0328}, {0x1B1F, 0x1B1F, 0x1B1F}, TX_PWR_DPA_SEL_ENABLE},    //2dbm
    {1,   {0x0CDC, 0x1607, 0x0328}, {0x1840, 0x1840, 0x1840}, TX_PWR_DPA_SEL_ENABLE},    //1dbm
    {0,   {0x0CDC, 0x1607, 0x0328}, {0x1580, 0x1580, 0x1580}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x0CDC, 0x1607, 0x0328}, {0x1320, 0x1320, 0x1320}, TX_PWR_DPA_SEL_ENABLE},    //-1dbm
    {-2,  {0x0CDC, 0x1607, 0x0328}, {0x1100, 0x1100, 0x1100}, TX_PWR_DPA_SEL_ENABLE},    //-2dbm
    {-3,  {0x0CDC, 0x1607, 0x0328}, {0x0F20, 0x0F20, 0x0F20}, TX_PWR_DPA_SEL_ENABLE},    //-3dbm
    {-4,  {0x0CDC, 0x1607, 0x0328}, {0x0D70, 0x0D70, 0x0D70}, TX_PWR_DPA_SEL_ENABLE},    //-4dbm
    {-5,  {0x0CDC, 0x1607, 0x0328}, {0x0BF8, 0x0BF8, 0x0BF8}, TX_PWR_DPA_SEL_ENABLE},    //-5dbm
    {-6,  {0x0CDC, 0x1607, 0x0328}, {0x0AA0, 0x0AA0, 0x0AA0}, TX_PWR_DPA_SEL_ENABLE},    //-6dbm
    {-7,  {0x0CDC, 0x1607, 0x0328}, {0x0978, 0x0978, 0x0978}, TX_PWR_DPA_SEL_ENABLE},    //-7dbm
    {-8,  {0x0CDC, 0x1607, 0x0328}, {0x0870, 0x0870, 0x0870}, TX_PWR_DPA_SEL_ENABLE},    //-8dbm
    {-9,  {0x0CDC, 0x1607, 0x0328}, {0x0790, 0x0790, 0x0790}, TX_PWR_DPA_SEL_ENABLE},    //-9dbm
    {-10, {0x0CDC, 0x1607, 0x0328}, {0x06BC, 0x06BC, 0x06BC}, TX_PWR_DPA_SEL_ENABLE},    //-10dbm
    {-11, {0x0CDC, 0x1607, 0x0328}, {0x05FE, 0x05FE, 0x05FE}, TX_PWR_DPA_SEL_ENABLE},    //-11dbm
    {-12, {0x0CDC, 0x1607, 0x0328}, {0x0544, 0x0544, 0x0544}, TX_PWR_DPA_SEL_ENABLE},    //-12dbm
    {-13, {0x0CDC, 0x1607, 0x0328}, {0x04B0, 0x04B0, 0x04B0}, TX_PWR_DPA_SEL_ENABLE},    //-13dbm
    {-14, {0x0CDC, 0x1607, 0x0328}, {0x042F, 0x042F, 0x042F}, TX_PWR_DPA_SEL_ENABLE},    //-14dbm
    {-15, {0x0CDC, 0x1607, 0x0328}, {0x03C0, 0x03C0, 0x03C0}, TX_PWR_DPA_SEL_ENABLE},    //-15dbm
    {-16, {0x0CDC, 0x1607, 0x0328}, {0x0358, 0x0358, 0x0358}, TX_PWR_DPA_SEL_ENABLE},    //-16dbm
    {-17, {0x0CDC, 0x1607, 0x0328}, {0x02FC, 0x02FC, 0x02FC}, TX_PWR_DPA_SEL_ENABLE},    //-17dbm
    {-18, {0x0CDC, 0x1607, 0x0328}, {0x02AA, 0x02AA, 0x02AA}, TX_PWR_DPA_SEL_ENABLE},    //-18dbm
    {-19, {0x0CDC, 0x1607, 0x0328}, {0x0260, 0x0260, 0x0260}, TX_PWR_DPA_SEL_ENABLE},    //-19dbm
    {-20, {0x0CDC, 0x1607, 0x0328}, {0x021F, 0x021F, 0x021F}, TX_PWR_DPA_SEL_ENABLE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_br_polar_select_t2[] =
{
    {16,  {0x3FFF, 0x1607, 0x0328}, {0x0200, 0x0200, 0x0200}, TX_PWR_DPA_SEL_DISALBE},   //16dbm
    {15,  {0x3FFF, 0x1607, 0x0328}, {0x01C6, 0x01C6, 0x01C6}, TX_PWR_DPA_SEL_DISALBE},   //15dbm
    {14,  {0x3FFF, 0x1607, 0x0328}, {0x0193, 0x0193, 0x0193}, TX_PWR_DPA_SEL_DISALBE},   //14dbm
    {13,  {0x3FFF, 0x1607, 0x0328}, {0x0166, 0x0166, 0x0166}, TX_PWR_DPA_SEL_DISALBE},   //13dbm
    {12,  {0x3FFF, 0x1607, 0x0328}, {0x013E, 0x013E, 0x013E}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x3FFF, 0x1607, 0x0328}, {0x011A, 0x011A, 0x011A}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x1607, 0x0328}, {0x00FA, 0x00FA, 0x00FA}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x1607, 0x0328}, {0x00DE, 0x00DE, 0x00DE}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x1607, 0x0328}, {0x00C5, 0x00C5, 0x00C5}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x1607, 0x0328}, {0x00AF, 0x00AF, 0x00AF}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x1607, 0x0328}, {0x009B, 0x009B, 0x009B}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x1607, 0x0328}, {0x008A, 0x008A, 0x008A}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x1607, 0x0328}, {0x007A, 0x007A, 0x007A}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x1607, 0x0328}, {0x01A0, 0x01A0, 0x01A0}, TX_PWR_DPA_SEL_ENABLE},    //3dbm
    {2,   {0x3FFF, 0x1607, 0x0328}, {0x0171, 0x0171, 0x0171}, TX_PWR_DPA_SEL_ENABLE},    //2dbm
    {1,   {0x3FFF, 0x1607, 0x0328}, {0x0147, 0x0147, 0x0147}, TX_PWR_DPA_SEL_ENABLE},    //1dbm
    {0,   {0x3FFF, 0x1607, 0x0328}, {0x0122, 0x0122, 0x0122}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x3FFF, 0x1607, 0x0328}, {0x0101, 0x0101, 0x0101}, TX_PWR_DPA_SEL_ENABLE},    //-1dbm
    {-2,  {0x3FFF, 0x1607, 0x0328}, {0x00E4, 0x00E4, 0x00E4}, TX_PWR_DPA_SEL_ENABLE},    //-2dbm
    {-3,  {0x3FFF, 0x1607, 0x0328}, {0x00CA, 0x00CA, 0x00CA}, TX_PWR_DPA_SEL_ENABLE},    //-3dbm
    {-4,  {0x3FFF, 0x1607, 0x0328}, {0x00B3, 0x00B3, 0x00B3}, TX_PWR_DPA_SEL_ENABLE},    //-4dbm
    {-5,  {0x3FFF, 0x1607, 0x0328}, {0x009F, 0x009F, 0x009F}, TX_PWR_DPA_SEL_ENABLE},    //-5dbm
    {-6,  {0x3FFF, 0x1607, 0x0328}, {0x008D, 0x008D, 0x008D}, TX_PWR_DPA_SEL_ENABLE},    //-6dbm
    {-7,  {0x3FFF, 0x1607, 0x0328}, {0x007D, 0x007D, 0x007D}, TX_PWR_DPA_SEL_ENABLE},    //-7dbm
    {-8,  {0x3FFF, 0x1607, 0x0328}, {0x006F, 0x006F, 0x006F}, TX_PWR_DPA_SEL_ENABLE},    //-8dbm
    {-9,  {0x3FFF, 0x1607, 0x0328}, {0x0062, 0x0062, 0x0062}, TX_PWR_DPA_SEL_ENABLE},    //-9dbm
    {-10, {0x3FFF, 0x1607, 0x0328}, {0x0057, 0x0057, 0x0057}, TX_PWR_DPA_SEL_ENABLE},    //-10dbm
    {-11, {0x3FFF, 0x1607, 0x0328}, {0x004D, 0x004D, 0x004D}, TX_PWR_DPA_SEL_ENABLE},    //-11dbm
    {-12, {0x3FFF, 0x1607, 0x0328}, {0x0044, 0x0044, 0x0044}, TX_PWR_DPA_SEL_ENABLE},    //-12dbm
    {-13, {0x3FFF, 0x1607, 0x0328}, {0x003C, 0x003C, 0x003C}, TX_PWR_DPA_SEL_ENABLE},    //-13dbm
    {-14, {0x3FFF, 0x1607, 0x0328}, {0x0035, 0x0035, 0x0035}, TX_PWR_DPA_SEL_ENABLE},    //-14dbm
    {-15, {0x3FFF, 0x1607, 0x0328}, {0x002F, 0x002F, 0x002F}, TX_PWR_DPA_SEL_ENABLE},    //-15dbm
    {-16, {0x3FFF, 0x1607, 0x0328}, {0x002A, 0x002A, 0x002A}, TX_PWR_DPA_SEL_ENABLE},    //-16dbm
    {-17, {0x3FFF, 0x1607, 0x0328}, {0x0025, 0x0025, 0x0025}, TX_PWR_DPA_SEL_ENABLE},    //-17dbm
    {-18, {0x3FFF, 0x1607, 0x0328}, {0x0021, 0x0021, 0x0021}, TX_PWR_DPA_SEL_ENABLE},    //-18dbm
    {-19, {0x3FFF, 0x1607, 0x0328}, {0x001D, 0x001D, 0x001D}, TX_PWR_DPA_SEL_ENABLE},    //-19dbm
    {-20, {0x3FFF, 0x1607, 0x0328}, {0x001A, 0x001A, 0x001A}, TX_PWR_DPA_SEL_ENABLE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_polar_select_t2[] =
{
    {12,  {0x3FFF, 0x1607, 0x0328}, {0x01C6, 0x01C6, 0x01C6}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x3FFF, 0x1607, 0x0328}, {0x0193, 0x0193, 0x0193}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x1607, 0x0328}, {0x0166, 0x0166, 0x0166}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x1607, 0x0328}, {0x013E, 0x013E, 0x013E}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x1607, 0x0328}, {0x011A, 0x011A, 0x011A}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x1607, 0x0328}, {0x00FA, 0x00FA, 0x00FA}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x1607, 0x0328}, {0x00DE, 0x00DE, 0x00DE}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x1607, 0x0328}, {0x00C5, 0x00C5, 0x00C5}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x1607, 0x0328}, {0x00AF, 0x00AF, 0x00AF}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x1607, 0x0328}, {0x009B, 0x009B, 0x009B}, TX_PWR_DPA_SEL_DISALBE},   //3dbm
    {2,   {0x3FFF, 0x1607, 0x0328}, {0x008A, 0x008A, 0x008A}, TX_PWR_DPA_SEL_DISALBE},   //2dbm
    {1,   {0x3FFF, 0x1607, 0x0328}, {0x007A, 0x007A, 0x007A}, TX_PWR_DPA_SEL_DISALBE},   //1dbm
    {0,   {0x3FFF, 0x1607, 0x0328}, {0x01A0, 0x01A0, 0x01A0}, TX_PWR_DPA_SEL_ENABLE},    //0dbm
    {-1,  {0x3FFF, 0x1607, 0x0328}, {0x0171, 0x0171, 0x0171}, TX_PWR_DPA_SEL_ENABLE},   //-1dbm
    {-2,  {0x3FFF, 0x1607, 0x0328}, {0x0147, 0x0147, 0x0147}, TX_PWR_DPA_SEL_ENABLE},   //-2dbm
    {-3,  {0x3FFF, 0x1607, 0x0328}, {0x0122, 0x0122, 0x0122}, TX_PWR_DPA_SEL_ENABLE},   //-3dbm
    {-4,  {0x3FFF, 0x1607, 0x0328}, {0x0101, 0x0101, 0x0101}, TX_PWR_DPA_SEL_ENABLE},   //-4dbm
    {-5,  {0x3FFF, 0x1607, 0x0328}, {0x00E4, 0x00E4, 0x00E4}, TX_PWR_DPA_SEL_ENABLE},   //-5dbm
    {-6,  {0x3FFF, 0x1607, 0x0328}, {0x00CA, 0x00CA, 0x00CA}, TX_PWR_DPA_SEL_ENABLE},   //-6dbm
    {-7,  {0x3FFF, 0x1607, 0x0328}, {0x00B3, 0x00B3, 0x00B3}, TX_PWR_DPA_SEL_ENABLE},   //-7dbm
    {-8,  {0x3FFF, 0x1607, 0x0328}, {0x009F, 0x009F, 0x009F}, TX_PWR_DPA_SEL_ENABLE},   //-8dbm
    {-9,  {0x3FFF, 0x1607, 0x0328}, {0x008D, 0x008D, 0x008D}, TX_PWR_DPA_SEL_ENABLE},   //-9dbm
    {-10, {0x3FFF, 0x1607, 0x0328}, {0x007D, 0x007D, 0x007D}, TX_PWR_DPA_SEL_ENABLE},   //-10dbm
    {-11, {0x3FFF, 0x1607, 0x0328}, {0x006F, 0x006F, 0x006F}, TX_PWR_DPA_SEL_ENABLE},   //-11dbm
    {-12, {0x3FFF, 0x1607, 0x0328}, {0x0062, 0x0062, 0x0062}, TX_PWR_DPA_SEL_ENABLE},   //-12dbm
    {-13, {0x3FFF, 0x1607, 0x0328}, {0x0057, 0x0057, 0x0057}, TX_PWR_DPA_SEL_ENABLE},   //-13dbm
    {-14, {0x3FFF, 0x1607, 0x0328}, {0x004D, 0x004D, 0x004D}, TX_PWR_DPA_SEL_ENABLE},   //-14dbm
    {-15, {0x3FFF, 0x1607, 0x0328}, {0x0044, 0x0044, 0x0044}, TX_PWR_DPA_SEL_ENABLE},   //-15dbm
    {-16, {0x3FFF, 0x1607, 0x0328}, {0x003C, 0x003C, 0x003C}, TX_PWR_DPA_SEL_ENABLE},   //-16dbm
    {-17, {0x3FFF, 0x1607, 0x0328}, {0x0035, 0x0035, 0x0035}, TX_PWR_DPA_SEL_ENABLE},   //-17dbm
    {-18, {0x3FFF, 0x1607, 0x0328}, {0x002F, 0x002F, 0x002F}, TX_PWR_DPA_SEL_ENABLE},   //-18dbm
    {-19, {0x3FFF, 0x1607, 0x0328}, {0x002A, 0x002A, 0x002A}, TX_PWR_DPA_SEL_ENABLE},   //-19dbm
    {-20, {0x3FFF, 0x1607, 0x0328}, {0x0025, 0x0025, 0x0025}, TX_PWR_DPA_SEL_ENABLE},   //-20dbm
};

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x0003, 0x0D0D, 0},
    {0x0004, 0x0F20, 0},
    {0x0016, 0x0151, 0},
    {0x0019, 0x0050, 0},
    {0x001B, 0x4000, 0},
    {0x0023, 0x00B0, 0},
    {0x002A, 0x3818, 0},
    {0x002B, 0xA180, 0},
    {0x0049, 0x0380, 0},
    {0x008C, 0x761B, 0},
    {0x0091, 0xB2C4, 0},
    {0x0097, 0x0061, 0},
    {0x0099, 0x1260, 0},
    {0x009C, 0x24C9, 0},
    {0x009D, 0x2403, 0},
    {0x009E, 0x9691, 0},
    {0x009F, 0xC901, 0},
    {0x00A3, 0x0388, 0},
    {0x00A5, 0x0008, 0},
    {0x00A6, 0x0388, 0},
    {0x00C1, 0x390C, 0},
    {0x00C2, 0x0012, 0},
    {0x00C3, 0x0049, 0},
    {0x00CE, 0x4050, 0},
    {0x00CF, 0x0000, 0},
    {0x0120, 0x0432, 0},
    {0x0121, 0x0CE8, 0},
    {0x015C, 0x001E, 0},
    {0x0189, 0x0C01, 0},
    {0x018A, 0x000F, 0},
    {0x018B, 0x0000, 0},
    {0x01B6, 0x03F0, 0},
    {0x01B7, 0x000F, 0},
    {0x01B8, 0x0D52, 0},
    {0x01B9, 0xC800, 0},
    {0x01CB, 0x00C5, 0},
    {0x02DF, 0x0001, 0},
    {0x1008, 0x0061, 0},
    {0x100A, 0x4020, 0},
    {0x100B, 0x0A0A, 0},
    {0x100C, 0x0411, 0},
    {0x103B, 0x4020, 0},
    {0x103C, 0xA020, 0},
    {0x104D, 0x5212, 0},
    {0x1060, 0x3DEF, 0},
    {0x1061, 0x01EF, 0},
    {0x1064, 0x3DEF, 0},
    {0x1065, 0x01EF, 0},
    {0x1069, 0x0220, 0},
    {0x106C, 0xC001, 0},
    {0x106D, 0x9E10, 0},
    {0x106E, 0xE36B, 0},
    {0x106F, 0x0201, 0},
    {0x1070, 0x9F1B, 0},
    {0x1071, 0x0488, 0},
    {0x1072, 0x0c04, 0},
    {0x1075, 0x40CF, 0},
    {0x1078, 0x1110, 0},
    {0x1079, 0x0A0A, 0},

    {0x118A, 0x4000, 0},
    {0x118E, 0x4924, 0},

#if defined(BT_RF_VCO_WORKROUND_AHB)
    {0x0019, 0x0040, 0},
    {0x001B, 0x0000, 0},
    {0x1070, 0x951B, 0},
    {0x01B7, 0x680F, 0},
    {0x118A, 0x4040, 0},
    {0x015C, 0x019E, 0},
#endif

    //gain0
    {0x0041, 0x81B7, 0},
    {0x0039, 0x0A9F, 0},
    {0x012C, 0x6569, 0},
    {0x019E, 0x00C3, 0},
    {0x10D0, 0x284C, 0},
    {0x11D0, 0xB210, 0},

    //gain1
    {0x0042, 0x81B7, 0},
    {0x003A, 0x0A9D, 0},
    {0x012D, 0x6579, 0},
    {0x019F, 0x00C3, 0},
    {0x10D1, 0x2832, 0},
    {0x11D1, 0xB250, 0},

    //gain2
    {0x0043, 0x8097, 0},
    {0x003B, 0x0A9D, 0},
    {0x012E, 0x6479, 0},
    {0x01A0, 0x00C3, 0},
    {0x10D2, 0x2832, 0},
    {0x11D2, 0xB250, 0},

    //gain3
    {0x0044, 0x8697, 0},
    {0x003C, 0x0A9D, 0},
    {0x012F, 0x6489, 0},
    {0x01A1, 0x00C3, 0},
    {0x10D3, 0x2826, 0},
    {0x11D3, 0xB250, 0},

    //gain4
    {0x0045, 0x80D7, 0},
    {0x003D, 0x0A9C, 0},
    {0x0130, 0x6489, 0},
    {0x01A2, 0x00C3, 0},
    {0x10D4, 0x2826, 0},
    {0x11D4, 0xB210, 0},

    //gain5
    {0x0046, 0x80D7, 0},
    {0x003E, 0x0A9C, 0},
    {0x0131, 0x6469, 0},
    {0x01A3, 0x00C3, 0},
    {0x10D5, 0x284C, 0},
    {0x11D5, 0xB210, 0},

    //gain6
    {0x0047, 0x84D7, 0},
    {0x003F, 0x0A9C, 0},
    {0x0132, 0x6469, 0},
    {0x01A4, 0x00C3, 0},
    {0x10D6, 0x284C, 0},
    {0x11D6, 0xB210, 0},

    //gain7
    {0x0048, 0x84D7, 0},
    {0x0040, 0x0A9C, 0},
    {0x0133, 0x6439, 0},
    {0x01A5, 0x00C3, 0},
    {0x10D7, 0x287F, 0},
    {0x11D7, 0xB210, 0},

    //rxgain_2m_tb0
    {0x0124, 0x0015, 0},
    {0x0125, 0x0015, 0},
    {0x0126, 0x0015, 0},
    {0x0127, 0x0015, 0},
    {0x0148, 0x0015, 0},
    {0x0149, 0x0015, 0},
    {0x014A, 0x0015, 0},
    {0x014B, 0x0015, 0},

    //rxgain_2m_tb1
    {0x10C8, 0x284C, 0},
    {0x10C9, 0x2832, 0},
    {0x10CA, 0x2832, 0},
    {0x10CB, 0x2826, 0},
    {0x10CC, 0x2826, 0},
    {0x10CD, 0x284C, 0},
    {0x10CE, 0x284C, 0},
    {0x10CF, 0x287F, 0},
};

// version B
const uint16_t rf_init_tbl_1_t1[][3] =
{
    {0x01BB, 0x00D4, 0},
    {0x01C9, 0xC393, 0},
    {0x01CA, 0x531A, 0},
    {0x1070, 0x951B, 0},
};

// version E
const uint16_t rf_init_tbl_1_t2[][3] =
{
    {0x01BB, 0x0114, 0},
    {0x01C9, 0xE393, 0},
    {0x01CA, 0x525A, 0},
};

// version E 2point
const uint16_t rf_init_tbl_1_t2_two_point[][3] =
{
    {0x1070, 0x951B, 0},
};

// version E polar
const uint16_t rf_init_tbl_1_t2_polar[][3] =
{
    {0x1070, 0x9F1B, 0},
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
    //gain0
    {0x021D, 0x81B7, 0},
    {0x021E, 0x0A9F, 0},
    {0x021F, 0x6569, 0},
    {0x02A9, 0x00C3, 0},
    {0x02AA, 0x284C, 0},
    {0x02E0, 0xB210, 0},

    //gain1
    {0x0220, 0x81B7, 0},
    {0x0221, 0x0A9D, 0},
    {0x0222, 0x6579, 0},
    {0x02AB, 0x00C3, 0},
    {0x02AC, 0x2832, 0},
    {0x02E1, 0xB250, 0},

    //gain2
    {0x0223, 0x8097, 0},
    {0x0224, 0x0A9D, 0},
    {0x0225, 0x6479, 0},
    {0x02AD, 0x00C3, 0},
    {0x02AE, 0x2832, 0},
    {0x02E2, 0xB250, 0},

    //gain3
    {0x0226, 0x8697, 0},
    {0x0227, 0x0A9D, 0},
    {0x0228, 0x6489, 0},
    {0x02AF, 0x00C3, 0},
    {0x02B0, 0x2826, 0},
    {0x02E3, 0xB250, 0},

    //gain4
    {0x0229, 0x80D7, 0},
    {0x022A, 0x0A9C, 0},
    {0x022B, 0x6489, 0},
    {0x02B1, 0x00C3, 0},
    {0x02B2, 0x2826, 0},
    {0x02E4, 0xB210, 0},

    //gain5
    {0x022C, 0x80D7, 0},
    {0x022D, 0x0A9C, 0},
    {0x022E, 0x6469, 0},
    {0x02B3, 0x00C3, 0},
    {0x02B4, 0x284C, 0},
    {0x02E5, 0xB210, 0},

    //gain6
    {0x022F, 0x84D7, 0},
    {0x0230, 0x0A9C, 0},
    {0x0231, 0x6469, 0},
    {0x02B5, 0x00C3, 0},
    {0x02B6, 0x284C, 0},
    {0x02E6, 0xB210, 0},

    //gain7
    {0x0232, 0x84D7, 0},
    {0x0233, 0x0A9C, 0},
    {0x0234, 0x6439, 0},
    {0x02B7, 0x00C3, 0},
    {0x02B8, 0x287F, 0},
    {0x02E7, 0xB210, 0},

    //gain offset
    {0x0235, 0x2C32, 0},
    {0x0236, 0x2427, 0},
    {0x0237, 0x161C, 0},
    {0x0238, 0x0D14, 0},

    //jp
    {0x0239, 0xAAA4, 0},
    {0x023A, 0xB6AF, 0},
    {0x023B, 0xBBB9, 0},
    {0x023C, 0x00C1, 0},

    // [1605 hwagc ctrl rf_sync lock]
    //hwagc_ctrl
    {0x0209, 0x8133, 0},
    {0x020B, 0x02A0, 0},
    {0x020F, 0x0004, 0},
    {0x0210, 0x0258, 0},
    {0x0211, 0x0108, 0},
    {0x0215, 0x7F7F, 0},
    {0x0216, 0x7F7F, 0},
    {0x0217, 0x4C02, 0},
    {0x021C, 0x3B00, 0},
    {0x027D, 0x0001, 0},
    {0x027E, 0x11D4, 0},
    {0x027F, 0x11D4, 0},
    {0x0280, 0x11D4, 0},
    {0x0281, 0x00C0, 0},
    {0x0283, 0x0084, 0},
    {0x0284, 0x0042, 0},
    {0x0287, 0x013B, 0},
    {0x0288, 0x00AD, 0},
    {0x028D, 0x0042, 0},
    {0x028E, 0x0084, 0},
    {0x0292, 0x7F04, 0},
    {0x0293, 0x7F7F, 0},
    {0x0294, 0x0000, 0},
    {0x0295, 0x11D4, 0},
    {0x0296, 0x11D4, 0},
    {0x0297, 0x11D4, 0},
    {0x0298, 0x11D4, 0},
    {0x0299, 0x11D4, 0},
    {0x029A, 0x11D4, 0},
    {0x029B, 0x11D4, 0},
    {0x029C, 0x11D4, 0},
    {0x02DD, 0x5009, 0},

#ifdef mHDT_SUPPORT
    //gain0
    {0x023D, 0x81B7, 0},
    {0x023E, 0x0A9F, 0},
    {0x023F, 0x6588, 0},
    {0x02B9, 0x00C3, 0},
    {0x02BA, 0x280F, 0},
    {0x02E8, 0xB210, 0},
    //gain1
    {0x0240, 0x81B7, 0},
    {0x0241, 0x0A9D, 0},
    {0x0242, 0x6579, 0},
    {0x02BB, 0x00C3, 0},
    {0x02BC, 0x2814, 0},
    {0x02E9, 0xB250, 0},
    //gain2
    {0x0243, 0x8097, 0},
    {0x0244, 0x0A9D, 0},
    {0x0245, 0x6479, 0},
    {0x02BD, 0x00C3, 0},
    {0x02BE, 0x2814, 0},
    {0x02EA, 0xB250, 0},
    //gain3
    {0x0246, 0x8697, 0},
    {0x0247, 0x0A9D, 0},
    {0x0248, 0x6489, 0},
    {0x02BF, 0x00C3, 0},
    {0x02C0, 0x280F, 0},
    {0x02EB, 0xB250, 0},
    //gain4
    {0x0249, 0x80D7, 0},
    {0x024A, 0x0A9C, 0},
    {0x024B, 0x6489, 0},
    {0x02C1, 0x00C3, 0},
    {0x02C2, 0x280F, 0},
    {0x02EC, 0xB210, 0},
    //gain5
    {0x024C, 0x80D7, 0},
    {0x024D, 0x0A9C, 0},
    {0x024E, 0x6469, 0},
    {0x02C3, 0x00C3, 0},
    {0x02C4, 0x281E, 0},
    {0x02ED, 0xB210, 0},
    //gain6
    {0x024F, 0x84D7, 0},
    {0x0250, 0x0A9C, 0},
    {0x0251, 0x6469, 0},
    {0x02C5, 0x00C3, 0},
    {0x02C6, 0x281E, 0},
    {0x02EE, 0xB210, 0},
    //gain7
    {0x0252, 0x84D7, 0},
    {0x0253, 0x0A9C, 0},
    {0x0254, 0x6439, 0},
    {0x02C7, 0x00C3, 0},
    {0x02C8, 0x2833, 0},
    {0x02EF, 0xB210, 0},
    //gain offset
    {0x0255, 0x2C38, 0},
    {0x0256, 0x2427, 0},
    {0x0257, 0x161C, 0},
    {0x0258, 0x0D14, 0},
    //jp
    {0x0259, 0xB4B0, 0},
    {0x025A, 0xC0B9, 0},
    {0x025B, 0xC5C3, 0},
    {0x025C, 0x00CB, 0},
    //other
    {0x02DC, 0x1555, 0},
    {0x200E, 0x2801, 0},
#endif
};
#endif


#if (defined(__RF_APB_RESTORE_SUPPORT__) && defined(BT_LOG_POWEROFF))
void bt_drv_rf_inf_enable_auto_power_down(bool enable)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_PU_RF_INF,&val);
    if(enable)
    {
        val &= ~(REG_PU_RF_INF_SW_DR|REG_ISO_EN_RF_INF_DR|REG_ISO_EN_TO_DIG_DR);
    }
    else
    {
        val |= REG_PU_RF_INF_SW_DR|REG_ISO_EN_RF_INF_DR|REG_ISO_EN_TO_DIG_DR;
    }

    btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
}
#endif //__RF_APB_RESTORE_SUPPORT__

void bt_drv_rf_set_bt_hw_agc_enable(bool enable)
{
#if 0
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0xb6,&val_e2);
    if(enable)
    {
        //open rf bt hw agc mode
        val_e2 |= (1<<1);
    }
    else
    {
        //close rf bt hw agc mode
        val_e2 &= ~(1<<1);
    }
    btdrv_write_rf_reg(0xb6,val_e2);
#endif
}

void bt_drv_rf_set_ble_hw_agc_enable(bool enable)
{
#if 0
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0xb7,&val_e2);
    if(enable)
    {
        //open rf ble hw agc mode
        val_e2 |= (1<<11);
    }
    else
    {
        //close rf ble hw agc mode
        val_e2 &= ~(1<<11);
    }
    btdrv_write_rf_reg(0xb7,val_e2);
#endif
}

void bt_drv_rf_set_afh_monitor_gain(void)
{
#if 0
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x1e4,&val_e2);//reg_bt_i2v_rin_afh[6:4]
    //i2v_rin_afh = 2 i2v_stb_afh=1
    val_e2 &= ~(7<<4);
    val_e2 |= (2<<4);
    val_e2 &= ~(7<<12); //reg_bt_i2v_stb_afh[14:12]
    val_e2 |= (1<<12); //reg_bt_i2v_stb_afh[14:12]
    btdrv_write_rf_reg(0x1e4,val_e2);


    btdrv_read_rf_reg(0x3cb,&val_e2); //lna_ic = 0 , i2v_gain = 7  lna_ldo_ic = 0xb
    val_e2 &= ~(0xf<<0);//reg_bt_i2v_gain_afh[3:0]
    val_e2 |= (7<<0);

    val_e2 &= ~(3<<4);//reg_bt_adc_vin_sel_afh[5:4]
    val_e2 |= (1<<4);

    val_e2 &= ~(0xF<<8);//reg_bt_lna_ldo_ic_afh[11:8]
    val_e2 |= (0x5<<8);

    val_e2 &= ~(7<<12);// reg_bt_lna_ic_afh[14:12]

    val_e2 &= ~(3<<6);//reg_bt_adc_vin_sel_normal[7:6]
    val_e2 |= (1<<6);

    btdrv_write_rf_reg(0x3cb,val_e2);


    btdrv_read_rf_reg(0x3cc,&val_e2); //flt = 7, hg_en=0, hg=0, rpass=11, rin=00,rfflt=0

    val_e2 = 0x1E0C;

    btdrv_write_rf_reg(0x3cc,val_e2);
#endif
}

static void  bt_drv_rf_set_xtal_fcap_real(int current_val)
{
    uint16_t val;

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val = (val & ~XTAL_FCAP_NORMAL_MASK) |
          ((current_val << XTAL_FCAP_NORMAL_SHIFT) & XTAL_FCAP_NORMAL_MASK);
    btdrv_write_rf_reg(RF_REG_XTAL_FCAP, val);
}

void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val &= XTAL_FCAP_NORMAL_MASK;
    bt_drv_rf_set_xtal_fcap(val, fcap, XTAL_FCAP_MAX_STEP, bt_drv_rf_set_xtal_fcap_real);
    xtal_fcap = fcap;
    init_xtal_fcap = xtal_fcap;
}

uint32_t btdrv_rf_get_xtal_fcap(void)
{
    return GET_BITFIELD(xtal_fcap, XTAL_FCAP_NORMAL);
}

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    bool two_point_mode_flag = true;

    two_point_mode_flag = btdrv_get_two_point_mode_flag();

    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_9DBM;//in dbm

    if (two_point_mode_flag) {
        btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_N4DBM;//in dbm
    } else {
        btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_15DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
        btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_N4DBM;//in dbm
    }

    if (two_point_mode_flag) {
        btdrv_rf_customer_config.edr_tx_idx3_pwr = TX_PWR_9DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx2_pwr = TX_PWR_3DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx1_pwr = TX_PWR_N3DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx0_pwr = TX_PWR_N9DBM;//in dbm
    } else {
        btdrv_rf_customer_config.edr_tx_idx3_pwr = TX_PWR_11DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx2_pwr = TX_PWR_5DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx1_pwr = TX_PWR_N1DBM;//in dbm
        btdrv_rf_customer_config.edr_tx_idx0_pwr = TX_PWR_N7DBM;//in dbm
    }

    if (two_point_mode_flag) {
        btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_N4DBM;//in dbm
    } else  {
        btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_15DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_8DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
        btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_N4DBM;//in dbm
    }

    //init BT convert table
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.bt_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.bt_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.bt_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.bt_tx_page_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    //init BLE convert table
    btdrv_ble_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr;
    btdrv_ble_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_ble_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_ble_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_idx3_pwr;
}

void bt_drv_rf_set_customer_config(struct btdrv_customer_rf_config_t* config)
{
    memset(&btdrv_rf_customer_config, 0, sizeof(struct btdrv_customer_rf_config_t));
    if(config !=NULL)
    {
        btdrv_rf_customer_config = *config;
    }
    else
    {
        bt_drv_rf_sdk_init();
    }
}

static void polar_rf_txpwr_reg_get(uint8_t idx, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX0;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX0;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX0;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX1;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX1;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX1;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX2;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX2;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX2;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX3;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX3;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX3;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX4;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX4;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX4;
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX5;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX5;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX5;
            break;
        case TX_PWR_IDX_PAGE:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX6;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX6;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX6;
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl0 = REG_BT_TX_EDR_GAIN_0_IDX7;
            *txgain_tbl1 = REG_BT_TX_EDR_GAIN_1_IDX7;
            *txgain_tbl2 = REG_BT_TX_EDR_GAIN_2_IDX7;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void br_2point_rf_txpwr_reg_get(uint8_t idx, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX0;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX0;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX0;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX1;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX1;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX1;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX2;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX2;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX2;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX3;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX3;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX3;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX4;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX4;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX4;
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX5;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX5;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX5;
            break;
        case TX_PWR_IDX_PAGE:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX6;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX6;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX6;
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl0 = REG_BT_TX_2POINT_GAIN_0_IDX7;
            *txgain_tbl1 = REG_BT_TX_2POINT_GAIN_1_IDX7;
            *txgain_tbl2 = REG_BT_TX_2POINT_GAIN_2_IDX7;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void ble_2point_rf_txpwr_reg_get(uint8_t idx, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX0;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX0;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX0;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX1;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX1;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX1;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX2;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX2;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX2;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX3;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX3;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX3;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX4;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX4;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX4;
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX5;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX5;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX5;
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX6;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX6;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX6;
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl0 = REG_BLE_TX_2point_GAIN_0_IDX7;
            *txgain_tbl1 = REG_BLE_TX_2point_GAIN_1_IDX7;
            *txgain_tbl2 = REG_BLE_TX_2point_GAIN_2_IDX7;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_drv_rf_pa_sel(uint8_t pa_sel, uint32_t offset, uint8_t idx)
{
    switch(pa_sel)
    {
        case TX_PWR_DPA_SEL_DISALBE:
            BTDIGITAL_REG_SET_FIELD(BESMDM_REG_DPA_SEL_ADDR, 0x1, (offset + idx), 0x0);
            break;
        case TX_PWR_DPA_SEL_ENABLE:
            BTDIGITAL_REG_SET_FIELD(BESMDM_REG_DPA_SEL_ADDR, 0x1, (offset + idx), 0x1);
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr pa sel");
            break;
    }
}

int rf_2point_reg_txpwr_val_get(int8_t txpwr_dbm, struct TX_RF_GIAN_TBL *rfgain_tbl, struct TX_DIG_GIAN_TBL *diggain_tbl, uint8_t *pa_sel)
{
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    const struct TX_PWR_SELECT_ITEM *tx_pwr_2point_select;
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();

    if (metal_id <= HAL_CHIP_METAL_ID_3) {
        tx_pwr_2point_select = tx_pwr_2point_select_t1;
        tbl_size = sizeof(tx_pwr_2point_select_t1) / sizeof(tx_pwr_2point_select_t1[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_4) {
        tx_pwr_2point_select = tx_pwr_2point_select_t2;
        tbl_size = sizeof(tx_pwr_2point_select_t2) / sizeof(tx_pwr_2point_select_t2[0]);
    }

    for (i = 0; i < tbl_size; i++) {
        if(tx_pwr_2point_select[i].pwr_dbm == txpwr_dbm) {
            *rfgain_tbl = tx_pwr_2point_select[i].tx_rf_gain;
            *diggain_tbl = tx_pwr_2point_select[i].tx_dig_gain;
            *pa_sel = tx_pwr_2point_select[i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

int rf_br_polar_reg_txpwr_val_get(int8_t txpwr_dbm, struct TX_RF_GIAN_TBL *rfgain_tbl, struct TX_DIG_GIAN_TBL *diggain_tbl, uint8_t *pa_sel)
{
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    const struct TX_PWR_SELECT_ITEM *tx_pwr_br_polar_select;
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();

    if (metal_id <= HAL_CHIP_METAL_ID_3) {
        tx_pwr_br_polar_select = tx_pwr_br_polar_select_t1;
        tbl_size = sizeof(tx_pwr_br_polar_select_t1) / sizeof(tx_pwr_br_polar_select_t1[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_4) {
        tx_pwr_br_polar_select = tx_pwr_br_polar_select_t2;
        tbl_size = sizeof(tx_pwr_br_polar_select_t2) / sizeof(tx_pwr_br_polar_select_t2[0]);
    }

    for (i = 0; i < tbl_size; i++) {
        if(tx_pwr_br_polar_select[i].pwr_dbm == txpwr_dbm) {
            *rfgain_tbl = tx_pwr_br_polar_select[i].tx_rf_gain;
            *diggain_tbl = tx_pwr_br_polar_select[i].tx_dig_gain;
            *pa_sel = tx_pwr_br_polar_select[i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

int rf_polar_reg_txpwr_val_get(int8_t txpwr_dbm, struct TX_RF_GIAN_TBL *rfgain_tbl, struct TX_DIG_GIAN_TBL *diggain_tbl, uint8_t *pa_sel)
{
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    const struct TX_PWR_SELECT_ITEM *tx_pwr_polar_select;
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();

    if (metal_id <= HAL_CHIP_METAL_ID_3) {
        tx_pwr_polar_select = tx_pwr_polar_select_t1;
        tbl_size = sizeof(tx_pwr_polar_select_t1) / sizeof(tx_pwr_polar_select_t1[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_4) {
        tx_pwr_polar_select = tx_pwr_polar_select_t2;
        tbl_size = sizeof(tx_pwr_polar_select_t2) / sizeof(tx_pwr_polar_select_t2[0]);
    }

    for (i = 0; i < tbl_size; i++) {
        if(tx_pwr_polar_select[i].pwr_dbm == txpwr_dbm) {
            *rfgain_tbl = tx_pwr_polar_select[i].tx_rf_gain;
            *diggain_tbl = tx_pwr_polar_select[i].tx_dig_gain;
            *pa_sel = tx_pwr_polar_select[i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

// two point
static void br_drv_rf_bt_two_point_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    const uint32_t pa_sel_offset = 16;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;

    int nRet = 0;

    if (idx == TX_PWR_IDX_5) {
        ASSERT(0, "tx gain cant use idx5");
    }

    br_2point_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    nRet = rf_2point_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, rfgain_tbl.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl1_addr, rfgain_tbl.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl2_addr, rfgain_tbl.tx_gain_gain2);

    BTRF_REG_SET_FIELD((REG_AM_RAMP_TARGET_GAIN0_HIGH + idx), 0x1FFF, 0, diggain_tbl.dig_gain_high);
    BTRF_REG_SET_FIELD((REG_AM_RAMP_TARGET_GAIN0_MID + idx), 0x1FFF, 0, diggain_tbl.dig_gain_mid);
    BTRF_REG_SET_FIELD((REG_AM_RAMP_TARGET_GAIN0_LOW + idx), 0x1FFF, 0, diggain_tbl.dig_gain_low);

    bt_drv_rf_pa_sel(pa_sel, pa_sel_offset, idx);

    BT_DRV_TRACE(2, "BT:TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

static void br_drv_rf_bt_polar_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    const uint32_t pa_sel_offset = 16;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;

    uint32_t tx_dig_gain_h_addr = 0;
    uint32_t tx_dig_gain_m_addr = 0;
    uint32_t tx_dig_gain_l_addr = 0;
    uint32_t tx_dig_gain_offset = 0;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;

    int nRet = 0;

    if (idx == TX_PWR_IDX_5) {
        ASSERT(0, "tx gain cant use idx5");
    }

    polar_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    nRet = rf_br_polar_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, rfgain_tbl.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl1_addr, rfgain_tbl.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl2_addr, rfgain_tbl.tx_gain_gain2);

    tx_dig_gain_h_addr = BESMDM_REG_DIG_GAIN_GFSK_SCALE_H_0_ADDR + idx/3*4;
    tx_dig_gain_m_addr = BESMDM_REG_DIG_GAIN_GFSK_SCALE_M_0_ADDR + idx/3*4;
    tx_dig_gain_l_addr = BESMDM_REG_DIG_GAIN_GFSK_SCALE_L_0_ADDR + idx/3*4;
    tx_dig_gain_offset = idx%3*10;
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_h_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_high);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_m_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_mid);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_l_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_low);

    bt_drv_rf_pa_sel(pa_sel, pa_sel_offset, idx);

    BT_DRV_TRACE(2, "BT:TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

void br_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    bool two_point_mode_flag = true;

    two_point_mode_flag = btdrv_get_two_point_mode_flag();

    if (two_point_mode_flag) {
        br_drv_rf_bt_two_point_txpwr_set(idx, val_in_dbm);
    } else {
        br_drv_rf_bt_polar_txpwr_set(idx, val_in_dbm);
    }
}

// two point
void bt_drv_rf_ble_two_point_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    const uint32_t pa_sel_offset = 8;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;

    int nRet = 0;

    if (idx == TX_PWR_IDX_5) {
        ASSERT(0, "tx gain cant use idx5");
    }

    ble_2point_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    nRet = rf_2point_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, rfgain_tbl.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl1_addr, rfgain_tbl.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl2_addr, rfgain_tbl.tx_gain_gain2);

    BTRF_REG_SET_FIELD((REG_BLE_AM_RAMP_TARGET_GAIN0_HIGH + idx), 0x1FFF, 0, diggain_tbl.dig_gain_high);
    BTRF_REG_SET_FIELD((REG_BLE_AM_RAMP_TARGET_GAIN0_MID + idx), 0x1FFF, 0, diggain_tbl.dig_gain_mid);
    BTRF_REG_SET_FIELD((REG_BLE_AM_RAMP_TARGET_GAIN0_LOW + idx), 0x1FFF, 0, diggain_tbl.dig_gain_low);

    bt_drv_rf_pa_sel(pa_sel, pa_sel_offset, idx);

    BT_DRV_TRACE(2, "BT:TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

//polar
void bt_drv_rf_ble_polar_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    const uint32_t pa_sel_offset = 8;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;

    uint32_t tx_dig_gain_h_addr = 0;
    uint32_t tx_dig_gain_m_addr = 0;
    uint32_t tx_dig_gain_l_addr = 0;
    uint32_t tx_dig_gain_offset = 0;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;

    int nRet = 0;

    if (idx == TX_PWR_IDX_5) {
        ASSERT(0, "tx gain cant use idx5");
    }

    ble_2point_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    nRet = rf_br_polar_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, rfgain_tbl.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl1_addr, rfgain_tbl.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl2_addr, rfgain_tbl.tx_gain_gain2);

    tx_dig_gain_h_addr = BESMDM_REG_DIG_GAIN_BLE_SCALE_H_0_ADDR + idx/3*4;
    tx_dig_gain_m_addr = BESMDM_REG_DIG_GAIN_BLE_SCALE_M_0_ADDR + idx/3*4;
    tx_dig_gain_l_addr = BESMDM_REG_DIG_GAIN_BLE_SCALE_L_0_ADDR + idx/3*4;
    tx_dig_gain_offset = idx%3*10;
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_h_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_high);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_m_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_mid);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_l_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_low);

    bt_drv_rf_pa_sel(pa_sel, pa_sel_offset, idx);

    BT_DRV_TRACE(2, "BLE:TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    bool two_point_mode_flag = true;

    two_point_mode_flag = btdrv_get_two_point_mode_flag();

    if (two_point_mode_flag) {
        bt_drv_rf_ble_two_point_txpwr_set(idx, val_in_dbm);
    } else {
        bt_drv_rf_ble_polar_txpwr_set(idx, val_in_dbm);
    }
}

static void bt_drv_rf_edr_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    // polar only
    bool two_point_mode_flag = true;
    uint8_t pa_sel = 0;
    const uint32_t pa_sel_offset = 0;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;

    uint32_t tx_dig_gain_h_addr = 0;
    uint32_t tx_dig_gain_m_addr = 0;
    uint32_t tx_dig_gain_l_addr = 0;
    uint32_t tx_dig_gain_offset = 0;

    int nRet = 0;
    two_point_mode_flag = btdrv_get_two_point_mode_flag();

    if (idx == TX_PWR_IDX_5) {
        ASSERT(0, "tx gain cant use idx5");
    }

    if (two_point_mode_flag && (val_in_dbm > 9)) {
        ASSERT(0, "br use two point, edr polar max power cant > 9dbm");
    }

    polar_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    nRet = rf_polar_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, rfgain_tbl.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl1_addr, rfgain_tbl.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl2_addr, rfgain_tbl.tx_gain_gain2);

    tx_dig_gain_h_addr = BESMDM_REG_DIG_GAIN_EDR_SCALE_H_0_ADDR + idx/3*4;
    tx_dig_gain_m_addr = BESMDM_REG_DIG_GAIN_EDR_SCALE_M_0_ADDR + idx/3*4;
    tx_dig_gain_l_addr = BESMDM_REG_DIG_GAIN_EDR_SCALE_L_0_ADDR + idx/3*4;
    tx_dig_gain_offset = idx%3*10;
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_h_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_high);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_m_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_mid);
    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_l_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_low);

    bt_drv_rf_pa_sel(pa_sel, pa_sel_offset, idx);

    BT_DRV_TRACE(2, "EDR:TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

void bt_drv_tx_pwr_init(void)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr);
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_PAGE, cfg.bt_tx_page_pwr);
        //EDR
        bt_drv_rf_edr_txpwr_set(TX_PWR_IDX_0, cfg.edr_tx_idx0_pwr);
        bt_drv_rf_edr_txpwr_set(TX_PWR_IDX_1, cfg.edr_tx_idx1_pwr);
        bt_drv_rf_edr_txpwr_set(TX_PWR_IDX_2, cfg.edr_tx_idx2_pwr);
        bt_drv_rf_edr_txpwr_set(TX_PWR_IDX_3, cfg.edr_tx_idx3_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

void bt_drv_rf_init_xtal_fcap(void)
{
    unsigned int xtal_fcap_temp = DEFAULT_XTAL_FCAP;

    if(btdrv_rf_customer_config.config_xtal_en == true)
    {
        xtal_fcap_temp = btdrv_rf_customer_config.xtal_cap_val;
        BT_DRV_TRACE(1,"btdrv customer set xtal fcap=0x%x", xtal_fcap_temp);
    }
    else
    {
#ifdef __RF_INIT_XTAL_CAP_FROM_NV__
        if (!nvrec_dev_get_xtal_fcap(&xtal_fcap_temp))
        {
            BT_DRV_TRACE(2,"%s xtal cap=0x%x", __func__, xtal_fcap_temp);
        }
        else
#endif
        {
            xtal_fcap_temp = DEFAULT_XTAL_FCAP;
            BT_DRV_TRACE(1,"%s failed", __func__);
        }
    }

    btdrv_rf_init_xtal_fcap(xtal_fcap_temp);
}

void bt_drv_ble_adv_txpwr_via_advhdl(uint8_t adv_hdl, uint8_t idx, int8_t txpwr_dbm)
{

    BT_DRV_TRACE(2,"set adv_txpwr_via_advhdl hdl 0x%02x idx %d dbm %d", adv_hdl, idx, txpwr_dbm);

    if(idx > 5)
    {
        return;
    }

    if(txpwr_dbm <-3)
    {
        txpwr_dbm += 18;
        bt_drv_reg_op_low_txpwr(true, FACTOR_ATTENUATION_18DBM, BLE_ADV_LOW_TXPWR_MODE, adv_hdl);
    }
    else
    {
        bt_drv_reg_op_low_txpwr(false, FACTOR_ATTENUATION_18DBM, BLE_ADV_LOW_TXPWR_MODE, adv_hdl);
    }

    bt_drv_rf_ble_txpwr_set(idx, txpwr_dbm);
}

void btdrv_rf_pll_aac_default_val(void)
{
    uint16_t read_val = 0;
    uint16_t store_aoto_cali_cnt = 0;

    btdrv_read_rf_reg(0x18, &store_aoto_cali_cnt);
    // set auto cali cnt
    BTRF_REG_SET_FIELD(0x18, 0xf, 6, 0x5);

    // rx on 2442
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA00A8);
    hal_sys_timer_delay(US_TO_TICKS(100));
    BTRF_REG_GET_FIELD(0x54, 0x3F, 9, read_val);
    read_val += 5;
    BTRF_REG_SET_FIELD(0x29, 0x3F, 7, read_val);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0);

    btdrv_write_rf_reg(0x18, store_aoto_cali_cnt);
}

void btdrv_rf_register_init(const uint16_t rf_init_tbl_p[][3], uint16_t tbl_size)
{
    uint16_t i;
    uint16_t value = 0;

    for (i=0; i< tbl_size; i++) {
        btdrv_write_rf_reg(rf_init_tbl_p[i][0],rf_init_tbl_p[i][1]);
        if(rf_init_tbl_p[i][2] !=0)
            btdrv_delay(rf_init_tbl_p[i][2]);//delay
        btdrv_read_rf_reg(rf_init_tbl_p[i][0],&value);
        BT_DRV_TRACE(2,"reg=%x,v=%x",rf_init_tbl_p[i][0],value);
    }
}

void bt_drv_rf_high_efficency_tx_pwr_ctrl(bool limit_tx_idx, bool limit_pa_en)
{
#ifdef HIGH_EFFICIENCY_TX_PWR_CTRL
    bool limit_hwagc_init_gain = limit_tx_idx;
    if(limit_hwagc_init_gain)
    {
        BTRF_REG_SET_FIELD(0xFE, 0x1FF, 0, 0x49);
    }
    else
    {
        BTRF_REG_SET_FIELD(0xFE, 0x1FF, 0, 0x0);
    }
#endif
}

uint8_t btdrv_rf_init(void)
{
    uint16_t value = 0;
    const uint16_t (*rf_init_tbl_p)[3] = NULL;
    uint32_t tbl_size = 0;
    uint8_t i;
    enum HAL_CHIP_METAL_ID_T metal_id;
    metal_id = hal_get_chip_metal_id();
    bool two_point_mode_flag = true;

    //system RF register init
    for (i = 0; i < ARRAY_SIZE(rf_sys_init_tbl); i++){
        btdrv_read_rf_reg(rf_sys_init_tbl[i].reg, &value);
        value = (value & ~rf_sys_init_tbl[i].mask) | (rf_sys_init_tbl[i].set & rf_sys_init_tbl[i].mask);
        if (rf_sys_init_tbl[i].delay){
            btdrv_delay(rf_sys_init_tbl[i].delay);
        }
        btdrv_write_rf_reg(rf_sys_init_tbl[i].reg, value);
    }
    //common RF register init
    rf_init_tbl_p = &rf_init_tbl_1[0];
    tbl_size = sizeof(rf_init_tbl_1)/sizeof(rf_init_tbl_1[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);

    if (metal_id <= HAL_CHIP_METAL_ID_3) {
        rf_init_tbl_p = &rf_init_tbl_1_t1[0];
        tbl_size = sizeof(rf_init_tbl_1_t1) / sizeof(rf_init_tbl_1_t1[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_4) {
        rf_init_tbl_p = &rf_init_tbl_1_t2[0];
        tbl_size = sizeof(rf_init_tbl_1_t2) / sizeof(rf_init_tbl_1_t2[0]);
    }
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);

    two_point_mode_flag = btdrv_get_two_point_mode_flag();
    if (metal_id >= HAL_CHIP_METAL_ID_4) {
        if (two_point_mode_flag) {
            rf_init_tbl_p = &rf_init_tbl_1_t2_two_point[0];
            tbl_size = sizeof(rf_init_tbl_1_t2_two_point) / sizeof(rf_init_tbl_1_t2_two_point[0]);
        } else {
            rf_init_tbl_p = &rf_init_tbl_1_t2_polar[0];
            tbl_size = sizeof(rf_init_tbl_1_t2_polar) / sizeof(rf_init_tbl_1_t2_polar[0]);
        }
    }

    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);

#ifdef __HW_AGC__
    rf_init_tbl_p = &rf_init_hw_agc_config[0];
    tbl_size = sizeof(rf_init_hw_agc_config)/sizeof(rf_init_hw_agc_config[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
#endif
#ifdef __NEW_SWAGC_MODE__
    //open rf BT sync agc mode
    bt_drv_rf_set_bt_sync_agc_enable(true);
#endif
    //customer option
    bt_drv_rf_set_customer_config(NULL);
    //TX power init
    bt_drv_tx_pwr_init();
    //XTAL cap init
    bt_drv_rf_init_xtal_fcap();

    return 0;
}

#ifdef __NEW_SWAGC_MODE__
void bt_drv_rf_set_bt_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(RF_REG_SYNC_AGC, &val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<3);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<3);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC, val);
}
#endif

void btdrv_txpower_calib(void)
{
    //TODO
}

void bt_drv_rf_interface_pu(bool enable)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_PU_RF_INF,&val);
    if(enable)
    {
        val |= REG_PU_RF_INF_SW | REG_PU_RF_INF_SW_DR;
        btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
        val &= ~REG_ISO_EN_RF_INF;
        val |= REG_ISO_EN_RF_INF_DR;
        btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
    }
    else
    {
        val |= REG_ISO_EN_RF_INF|REG_ISO_EN_TO_DIG;
        btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
        val &= ~REG_PU_RF_INF_SW;
        btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
    }
}
