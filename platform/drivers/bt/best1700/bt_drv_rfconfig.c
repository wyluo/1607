/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "bt_drv_1700_internal.h"
#include "bt_drv_1700_config.h"
#ifdef WIFI_BT_COEX_SUPPORT
#include "wifi_drv_cali_freq_offset.h"
#endif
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

struct TX_GIAN_TBL_ADDR
{
    uint16_t tx_gain_gain0_addr;
    uint16_t tx_gain_gain1_addr;
    uint16_t tx_gain_gain2_addr;
    uint16_t tx_gain_gain3_addr;
    uint16_t tx_gain_gain4_addr;
    uint16_t tx_gain_gain5_addr;
};

struct TX_GIAN_TBL
{
    uint16_t tx_gain_gain0;
    uint16_t tx_gain_gain1;
    uint16_t tx_gain_gain2;
    uint16_t tx_gain_gain3;
    uint16_t tx_gain_gain4;
    uint16_t tx_gain_gain5;
};

struct TX_PWR_SELECT_ITEM
{
    float pwr_dbm;
    struct TX_GIAN_TBL tx_gain_tbl;
    uint8_t pa_sel;
};

#define TX_PWR_0P8_PA           (1 << 0)
#define TX_PWR_1P2_PA           (1 << 1)
#define TX_PWR_1P8_PA           (1 << 2)
#define TX_PWR_1P2_PA_COEX      (1 << 3)
#define TX_PWR_1P8_PA_COEX      (1 << 4)

#if (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE) || (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE)
#define TX_HIGH_POWER_PA_BIAS_CONFIG        0x4818
#elif (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE) || (BT_VPA_CFG_TYPE == BT_VPA_HIGH_PWEF_MODE)
#define TX_HIGH_POWER_PA_BIAS_CONFIG        0x681A
#else
// disable pa bias ft calib
#define TX_HIGH_POWER_PA_BIAS_CONFIG        0xFFFF
#endif


static const struct TX_GIAN_TBL_ADDR bt_tx_gain_addr[] =
{
    {0x03D8, 0x03F7, 0x1009, 0x1028, 0x1038, 0x1068},
    {0x03D9, 0x03F8, 0x100A, 0x1029, 0x1039, 0x1069},
    {0x03DA, 0x03F9, 0x100B, 0x102A, 0x103A, 0x106A},
    {0x03DB, 0x03FA, 0x100C, 0x102B, 0x103B, 0x106B},
    {0x03DC, 0x03FB, 0x100D, 0x102C, 0x103C, 0x106C},
    {0x03DD, 0x03FC, 0x100E, 0x102D, 0x103D, 0x106D},
    {0x03DE, 0x03FD, 0x100F, 0x102E, 0x103E, 0x106E},
    {0x03DF, 0x03FE, 0x1010, 0x102F, 0x103F, 0x106F},
};

static const struct TX_GIAN_TBL_ADDR ble_tx_gain_addr[] =
{
    {0x03E0, 0x0328, 0x1011, 0x1040, 0x1048, 0x1070},
    {0x03E1, 0x0329, 0x1012, 0x1041, 0x1049, 0x1071},
    {0x03E2, 0x032A, 0x1013, 0x1042, 0x104A, 0x1072},
    {0x03E3, 0x032B, 0x1014, 0x1043, 0x104B, 0x1073},
    {0x03E4, 0x032C, 0x1015, 0x1044, 0x104C, 0x1074},
    {0x03E5, 0x032D, 0x1016, 0x1045, 0x104D, 0x1075},
    {0x03E6, 0x032E, 0x1017, 0x1046, 0x104E, 0x1076},
    {0x03E7, 0x032F, 0x1018, 0x1047, 0x104F, 0x1077},
};

#ifdef PA_BIAS_USE_BUCK3
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {13,   {0x46A4, 0xC86A, 0x1B7F, 0x6638, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},   //13dbm
    // {13,   0X5203, 0x1187, TX_PWR_1P7_PA},   //13dbm
    // {12,   0X5203, 0x1185, TX_PWR_1P7_PA},   //12dbm
    // {11,   0x9206, 0x1148, TX_PWR_1P2_PA},   //11dbm
    {9,    {0x46A4, 0xC6EA, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},   //9dbm
    // {9,    0x9206, 0x1143, TX_PWR_1P2_PA},   //9dbm
    // {8,    0x9206, 0x1142, TX_PWR_1P2_PA},   //8dbm
    // {7,    0x8206, 0x108B, TX_PWR_1P2_PA},   //7dbm
    {5,    {0x46A4, 0xC62A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},   //5dbm
    // {5,    0x8206, 0x1088, TX_PWR_1P2_PA},   //5dbm
    // {4,    0x8206, 0x1086, TX_PWR_1P2_PA},   //4dbm
    // {3,    0x8207, 0x1055, TX_PWR_1P2_PA},   //3dbm
    {1,    {0x4730, 0xC54A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},   //1dbm
    // {1,    0x8207, 0X1053, TX_PWR_1P2_PA},   //1dbm
    // {0,    0x8207, 0x1052, TX_PWR_1P2_PA},   //0dbm
    // {-1,   0x8207, 0X1057, TX_PWR_1P2_PA},   //-1dbm
    {-3,   {0x4730, 0xC30A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},   //-3dbm
    // {-3,   0x8206, 0x1086, TX_PWR_1P2_PA},   //-3dbm
    // {-4,   0x8207, 0x1055, TX_PWR_1P2_PA},   //-4dbm
    // {-5,   0x8207, 0x1054, TX_PWR_1P2_PA},   //-5dbm
    {-7,   {0x4730, 0xC3AA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},   //-7dbm
    // {-7,   0x8207, 0x1052, TX_PWR_1P2_PA},   //-7dbm
    // {-8,   0x8207, 0X1057, TX_PWR_1P2_PA},   //-8dbm
    // {-9,   0x8207, 0x1056, TX_PWR_1P2_PA},   //-9dbm
    {-11,  {0x4730, 0xC24A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},   //-11dbm
};
#else
#if (BT_VPA_CFG_TYPE == BT_VPA_HIGH_PWEF_MODE)
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
// vpa 1.8v + 0.8v
{
    {16,  {0X46A4, 0XC62A, 0X1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {15,  {0X46A4, 0XC56A, 0X1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {14,  {0X46A4, 0XC4CA, 0X1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {13,  {0X46A4, 0XC44A, 0X1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {12,  {0X46A4, 0XC66A, 0X1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {11,  {0X46A4, 0XC5CA, 0X1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {10,  {0X46A4, 0XC52A, 0X1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {9,   {0X46A4, 0XC4AA, 0X1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {8,   {0X46A4, 0XC5CA, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {7,   {0X46A4, 0XC52A, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {6,   {0X46A4, 0XC4AA, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {5,   {0X46A4, 0XC42A, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {4,   {0X46A4, 0XC3AA, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {3,   {0X46A4, 0XC34A, 0X1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0XFC6, 0x0000}, TX_PWR_1P8_PA},
    {2,   {0X4730, 0XC54A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {1,   {0X4730, 0XC48A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {0,   {0X4730, 0XC3CA, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-1,  {0X4730, 0XC34A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-2,  {0X4730, 0XC2EA, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-3,  {0X4730, 0XC28A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-4,  {0X4730, 0XC24A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-5,  {0X4730, 0XC20A, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-6,  {0X4730, 0XC1EA, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-7,  {0X4730, 0XC1AA, 0X1B43, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-8,  {0X4730, 0XC2CA, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-9,  {0X4730, 0XC26A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-10, {0X4730, 0XC22A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-11, {0X4730, 0XC20A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-12, {0X4730, 0XC1CA, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-13, {0X4730, 0XC18A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-14, {0X4730, 0XC16A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-15, {0X4730, 0XC14A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-16, {0X4730, 0XC12A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-17, {0X4730, 0XC10A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-18, {0X4730, 0XC0EA, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-19, {0X4730, 0XC0CA, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-20, {0X4730, 0XC0AA, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
    {-21, {0X4730, 0XC08A, 0X1B41, 0X6618, 0XFC6, 0x0000}, TX_PWR_0P8_PA},
};
#endif
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE)
// vpa 1.2v
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {13,    {0x46B0, 0xC6EA, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {12,    {0x46B0, 0xC60A, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {11,    {0x46B0, 0xC50A, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {10,    {0x46B0, 0xC48A, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {9,     {0x46B0, 0xC5CA, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {8,     {0x46B0, 0xC50A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {7,     {0x46B0, 0xC4AA, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {6,     {0x46B0, 0xC44A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {5,     {0x46B0, 0xC4EA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {4,     {0x46B0, 0xC48A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {3,     {0x46B0, 0xC42A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {2,     {0x46B0, 0xC3AA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {1,     {0x46B0, 0xC36A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {0,     {0x46B0, 0xC2CA, 0x1B43, 0x6798, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-1,    {0x46B0, 0xC28A, 0x1B43, 0x6798, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-2,    {0x46B0, 0xC24A, 0x1B43, 0x6798, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-3,    {0x46B0, 0xC20A, 0x1B43, 0x6798, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-4,    {0x46B0, 0xC20A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-5,    {0x46B0, 0xC1CA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-6,    {0x46B0, 0xC1AA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-7,    {0x46B0, 0xC18A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-8,    {0x46B0, 0xC26A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-9,    {0x46B0, 0xC22A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-10,   {0x46B0, 0xC1EA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-11,   {0x46B0, 0xC1CA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-12,   {0x46B0, 0xC16A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-13,   {0x46B0, 0xC14A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-14,   {0x46B0, 0xC12A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-15,   {0x46B0, 0xC10A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-16,   {0x46B0, 0xC0EA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-17,   {0x46B0, 0xC0CA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-18,   {0x46B0, 0xC0AA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-19,   {0x46B0, 0xC08A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
    {-20,   {0x46B0, 0xC06A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA_COEX},
};
#endif
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
// vpa 1.8v
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {16,  {0x46B0, 0xC56A, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {15,  {0x46B0, 0xC4CA, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {14,  {0x46B0, 0xC44A, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {13,  {0x46B0, 0xC3CA, 0x1B7F, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {12,  {0x46B0, 0xC5EA, 0x1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {11,  {0x46B0, 0xC54A, 0x1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {10,  {0x46B0, 0xC4CA, 0x1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {9,   {0x46B0, 0xC44A, 0x1B47, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {8,   {0x46B0, 0xC56A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {7,   {0x46B0, 0xC4CA, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {6,   {0x46B0, 0xC44A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {5,   {0x46B0, 0xC3CA, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {4,   {0x46B0, 0xC36A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {3,   {0x46B0, 0xC30A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {2,   {0x46B0, 0xC2AA, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {1,   {0x46B0, 0xC26A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {0,   {0x46B0, 0xC22A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-1,  {0x46B0, 0xC1EA, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-2,  {0x46B0, 0xC1AA, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-3,  {0x46B0, 0xC18A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-4,  {0x46B0, 0xC16A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-5,  {0x46B0, 0xC14A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-6,  {0x46B0, 0xC12A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-7,  {0x46B0, 0xC10A, 0x1B43, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-8,  {0x46B0, 0xC1AA, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-9,  {0x46B0, 0xC16A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-10, {0x46B0, 0xC14A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-11, {0x46B0, 0xC12A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-12, {0x46B0, 0xC10A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-13, {0x46B0, 0xC0EA, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-14, {0x46B0, 0xC0CA, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-15, {0x46B0, 0xC0AA, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-16, {0x46B0, 0xC08A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-17, {0x46B0, 0xC06A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-18, {0x46B0, 0xC06A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-19, {0x46B0, 0xC04A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-20, {0x46B0, 0xC04A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
    {-21, {0x46B0, 0xC02A, 0x1B41, TX_HIGH_POWER_PA_BIAS_CONFIG, 0x0FC6, 0x0000}, TX_PWR_1P8_PA_COEX},
};
#endif
#if (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE)
// vpa 1.2V + 0.8V
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {13,    {0x46A4, 0xC72A, 0x1B7F, 0x481B, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {12,    {0x46A4, 0xC64A, 0x1B7F, 0x481B, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {11,    {0x46A4, 0xC58A, 0x1B7F, 0x481B, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {10,    {0x46A4, 0xC68A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {9,     {0x46A4, 0xC5CA, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {8,     {0x46A4, 0xC50A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {7,     {0x46A4, 0xC46A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {6,     {0x46A4, 0xC40A, 0x1B47, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {5,     {0x46A4, 0xC4EA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {4,     {0x46A4, 0xC46A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {3,     {0x46A4, 0xC3CA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {2,     {0x46A4, 0xC36A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_1P2_PA},
    {1,     {0x4730, 0xC36A, 0x1B47, 0x6798, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {0,     {0x4730, 0xC2EA, 0x1B47, 0x6798, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-1,    {0x4730, 0xC26A, 0x1B47, 0x6798, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-2,    {0x4730, 0xC20A, 0x1B47, 0x6798, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-3,    {0x4730, 0xC36A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-4,    {0x4730, 0xC2CA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-5,    {0x4730, 0xC26A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-6,    {0x4730, 0xC20A, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-7,    {0x4730, 0xC1CA, 0x1B43, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-8,    {0x4730, 0xC38A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-9,    {0x4730, 0xC30A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-10,   {0x4730, 0xC2AA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-11,   {0x4730, 0xC24A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-12,   {0x4730, 0xC1EA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-13,   {0x4730, 0xC1CA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-14,   {0x4730, 0xC18A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-15,   {0x4730, 0xC16A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-16,   {0x4730, 0xC12A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-17,   {0x4730, 0xC10A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-18,   {0x4730, 0xC0EA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-19,   {0x4730, 0xC0CA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-20,   {0x4730, 0xC0AA, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
    {-21,   {0x4730, 0xC08A, 0x1B41, 0x6618, 0x0FC6, 0x0000}, TX_PWR_0P8_PA},
};
#endif
#endif

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
    {0x0073, 0x0000, 0x8000, 0},
    {0x10A3, 0x0006, 0x0007, 0},
    {0x3043, 0x0002, 0x0F00, 0},
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x0001, 0xC80F, 0}, //bt_dlna_ibias
    {0x0002, 0x28F0, 0},
#ifdef WIFI_BT_COEX_SUPPORT
    {0x0003, 0x3840, 0}, //mixer buf swrc
    {0x0006, 0x0071, 0}, //lna_ibias_precharge_pu
#else
    {0x0003, 0x3840, 0}, //mixer buf swrc
    {0x0006, 0x0070, 0}, //lna_ibias_precharge_pu
#endif
    {0x0008, 0x049c, 0}, //adc_vldo
    {0x0009, 0x8024, 0},
#ifdef WIFI_BT_COEX_SUPPORT
    {0x0044, 0x044a, 0},
    {0x004B, 0x0424, 0}, //lower vctrl
#else
    {0x0044, 0x0446, 0},
    {0x004B, 0x2444, 0}, //lower vctrl
#endif
    {0x004D, 0x6400, 0},
    {0x0050, 0x0000, 0},
#ifdef WIFI_BT_COEX_SUPPORT
    {0x006D, 0x1F04, 0}, //dbl_dly
#else
    {0x006D, 0x0F04, 0}, //dbl_dly
#endif
    {0x0070, 0x1412, 0},
    {0x0074, 0x8118, 0},
    {0x0077, 0x0001, 0}, //rfpll_adcclk_off
    {0x0078, 0x8080, 0}, //en_pres5g=1
    {0x0079, 0x3E20, 0}, //reg_bt_vco_buf_mux3_vres_tx
    {0x007A, 0x3E20, 0}, //reg_bt_vco_buf_mux3_vres_rx
    {0x007B, 0x26C7, 0}, //en_pmos_tx=1 cmos mode
    {0x007C, 0x06C7, 0}, //en_pmos_rx=1 cmos mode
    {0x007D, 0x4348, 0},
    {0x007F, 0x003C, 0}, //lowpwr low freq
    {0x0086, 0x0100, 0},
    {0x008A, 0x000C, 0},
    {0x008B, 0x3A00, 0}, //dlna hg
    {0x008C, 0x1070, 0},
    {0x0091, 0x1AB6, 0}, //i2v max gain flt adc 0dB gain
    {0x0092, 0x6440, 0}, // i2v cap
    {0x0094, 0x254C, 0}, //adc gain dr
    {0x00B6, 0x3E52, 0},
    {0x00F4, 0x610B, 0}, //aac dr
    {0x0106, 0x7804, 0}, //aac_cal byp
    {0x0107, 0x2000, 0}, //typ freq cnt mode
    {0x0133, 0x0119, 0},
    {0x0135, 0x549E, 0}, //bt_timing_t6 bit[15:8]=0x91;
    {0x0138, 0x0119, 0},
    {0x0221, 0x0448, 0}, //decrease i2v filter current
    {0x0223, 0x0008, 0}, //flt bw 1M
    {0x0224, 0x02BC, 0}, //flt cap 1M
    {0x0225, 0x0041, 0},
#ifdef WIFI_BT_COEX_SUPPORT
    {0x0226, 0x8022, 0}, //bt idn
#else
    {0x0226, 0x8024, 0}, //bt idn
#endif
    {0x0229, 0x3E00, 0},
    {0x02A9, 0x0808, 0},
    {0x02DC, 0x4071, 0}, //adc sel clkin 1m
    {0x02D5, 0x013C, 0}, // afh filter1_op_stb, afh filter cap
    {0x02D6, 0x0001, 0}, // afh filter2_op_stb set 1
    {0x02E0, 0x0099, 0}, //dvdd_sar_rc
    {0x02E4, 0x9042, 0}, //adc dac i 4m	bit[15:10]=100100
    {0x02EA, 0x0EEF, 0}, // tmx_cap bit[13:9]=0x07; tmx_ip_bias bit[8:5]=0x7; reg_bt_tmx_vres[1:0]=0x3
    {0x02EB, 0x7008, 0}, // predrv_cap bit[11:7]=0x0; reg_dig_wifi_tmx_div_vctrl[5:3]=0x1
    {0x1051, 0x0001, 0},
    {0x1052, 0x180C, 0}, //rfpll_cnt_time0
    {0x1053, 0x0808, 0}, //rfpll_cnt_time1
    {0x1054, 0x0808, 0}, //rfpll_cnt_time2
    {0x1055, 0x1818, 0}, //rfpll_cnt_time3
    {0x1056, 0x1818, 0}, //rfpll_cnt_time4
    {0x1057, 0x1818, 0}, //rfpll_cnt_time5
    {0x10A4, 0x1FC0, 0},
    {0x10A5, 0x00FF, 0},
    {0x1112, 0x4091, 0}, //adc sel clkin 2m	bit[1:0]=0x1
    {0x1113, 0x40D1, 0}, //adc sel clkin 4m	bit[1:0]=0x1
    {0x1115, 0x0099, 0}, //dvdd_dac_rc_2m
    {0x1117, 0x0033, 0}, //adc dvdd dac 4m	bit[7:0]=0x33
    {0x1118, 0x2828, 0}, //adc cap 2m	full page
    {0x1119, 0x2828, 0}, //adc cap 4m	full page
    {0x111B, 0x0002, 0}, //reg_dig_bt_adc_dac_ield_2m
    {0x10A1, 0x05DF, 0}, //bt_pa_mode_sel=0
    {0x303A, 0x0000, 0}, //rf_bg_case_down
#ifdef BT_RF_I2V_BYPASS
    // i2v_bypass mode sync agc
    {0x0004, 0xC880, 0}, // i2v_bypass
    {0x000C, 0x0462, 0}, //lna_insel_2g4
    {0x1120, 0x8282, 0}, //adc_sel_vin
    //rxgain 0
    {0x11e0, 0x078F, 0},
    {0x11e1, 0x0403, 0},
    {0x11e2, 0x0401, 0},
    {0x11e3, 0x0401, 0},
    {0x11e4, 0x0800, 0},
    {0x11e5, 0x0800, 0},
    {0x11e6, 0x0800, 0},
    {0x11e7, 0x0800, 0},
    //rxgain 1
    {0x11e8, 0x2000, 0},
    {0x11e9, 0x2000, 0},
    {0x11ea, 0x2000, 0},
    {0x11eb, 0x2000, 0},
    {0x11ec, 0x2000, 0},
    {0x11ed, 0x2000, 0},
    {0x11ee, 0x2000, 0},
    {0x11ef, 0x2000, 0},
    //rxgain 2
    {0x11f0, 0xC004, 0},
    {0x11f1, 0x0005, 0},
    {0x11f2, 0x0005, 0},
    {0x11f3, 0x0105, 0},
    {0x11f4, 0x8005, 0},
    {0x11f5, 0x0005, 0},
    {0x11f6, 0x0205, 0},
    {0x11f7, 0x0385, 0},
    //rxgain 3
    {0x11f8, 0x0000, 0},
    {0x11f9, 0x0000, 0},
    {0x11fa, 0x0000, 0},
    {0x11fb, 0x0000, 0},
    {0x11fc, 0x0000, 0},
    {0x11fd, 0x0000, 0},
    {0x11fe, 0x0000, 0},
    {0x11ff, 0x0000, 0},
    //rxgain 4
    {0x12c0, 0x00B4, 0},
    {0x12c1, 0x00FF, 0},
    {0x12c2, 0x00FF, 0},
    {0x12c3, 0x00FF, 0},
    {0x12c4, 0x00FF, 0},
    {0x12c5, 0x00FF, 0},
    {0x12c6, 0x00FF, 0},
    {0x12c7, 0x00FF, 0},
    //rxgain_2m_cap
    {0x1078, 0xB400, 0},
    {0x1079, 0xFF00, 0},
    {0x107a, 0xFF00, 0},
    {0x107b, 0xFF00, 0},
    {0x107c, 0xFF00, 0},
    {0x107d, 0xFF00, 0},
    {0x107e, 0xFF00, 0},
    {0x107f, 0xFF00, 0},
    //rxgain_2m_dac_i
    {0x108c, 0x0004, 0},
    {0x108d, 0x0005, 0},
    {0x108e, 0x0005, 0},
    {0x108f, 0x0005, 0},
    {0x1090, 0x0005, 0},
    {0x1091, 0x0005, 0},
    {0x1092, 0x0005, 0},
    {0x1093, 0x0005, 0},
#else
    {0x03b8, 0x178f, 0}, //lna_ibias_ptat=1111
    //rxgain0
    {0x03b8, 0x178F, 0},
    {0x03b9, 0x1401, 0},
    {0x03ba, 0x1401, 0},
    {0x03bb, 0x1C00, 0},
    {0x03bc, 0x1C10, 0},
    {0x03bd, 0x1C20, 0},
    {0x03be, 0x1C30, 0},
    {0x03bf, 0x1C30, 0},
    //rxgain1
    {0x03b0, 0x2000, 0},
    {0x03b1, 0x2000, 0},
    {0x03b2, 0x2000, 0},
    {0x03b3, 0x2000, 0},
    {0x03b4, 0x2000, 0},
    {0x03b5, 0x2000, 0},
    {0x03b6, 0x2000, 0},
    {0x03b7,0x2000, 0},
    //rxgain3
    {0x10b8, 0xD9FF, 0},
    {0x10b9, 0xB9FF, 0},
    {0x10ba, 0xB9FF, 0},
    {0x10bb, 0xB9C0, 0},
    {0x10bc, 0xB9FF, 0},
    {0x10bd, 0xB9FF, 0},
    {0x10be, 0xB9FF, 0},
    {0x10bf, 0xB9FF, 0},
    //rxgain4
    {0x10c0, 0x1145, 0},
    {0x10c1, 0x1145, 0},
    {0x10c2, 0x0945, 0},
    {0x10c3, 0x1D44, 0},
    {0x10c4, 0x1D44, 0},
    {0x10c5, 0x1944, 0},
    {0x10c6, 0x1144, 0},
    {0x10c7, 0x0D43, 0},
    //adc_gain_2m
    {0x12d8, 0x0001, 0},
    {0x12d9, 0x0001, 0},
    {0x12da, 0x0001, 0},
    {0x12db, 0x0001, 0},
    {0x12dc, 0x0001, 0},
    {0x12dd, 0x0001, 0},
    {0x12de, 0x0001, 0},
    {0x12df, 0x0001, 0},
    //adc_gain_4m
    {0x12e0, 0x0001, 0},
    {0x12e1, 0x0001, 0},
    {0x12e2, 0x0001, 0},
    {0x12e3, 0x0001, 0},
    {0x12e4, 0x0001, 0},
    {0x12e5, 0x0001, 0},
    {0x12e6, 0x0001, 0},
    {0x12e7, 0x0001, 0},
    //i2v_cap_2m
    {0x1078, 0x0014, 0},
    {0x1079, 0x00FF, 0},
    {0x107a, 0x00FF, 0},
    {0x107b, 0x00C0, 0},
    {0x107c, 0x00FF, 0},
    {0x107d, 0x00FF, 0},
    {0x107e, 0x00FF, 0},
    {0x107f, 0x00FF, 0},
    //i2v_cap_4m
    {0x1080, 0x0014, 0},
    {0x1081, 0x00FF, 0},
    {0x1082, 0x00FF, 0},
    {0x1083, 0x00C0, 0},
    {0x1084, 0x00FF, 0},
    {0x1085, 0x00FF, 0},
    {0x1086, 0x00FF, 0},
    {0x1087, 0x00FF, 0},
    //8psk
    {0x1088, 0x80FF, 0},
    {0x1089, 0x8080, 0},
    {0x108a, 0x8080, 0},
    {0x108b, 0x8080, 0},
#endif
};

const uint16_t rf_init_vpa_1P8_cfg[][3] =
{
    {0x00F4, 0x610B, 0},
    {0x007B, 0x4491, 0}, // vco high performance
    {0x007F, 0x003C, 0}, // vco high performance
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
#ifdef BT_RF_I2V_BYPASS
    //hwagc_i2v_bypass
    {0x000F, 0x0004, 0},
    {0x0150, 0x0B00, 0},
    {0x02E4, 0x9242, 0},
    {0x02E6, 0x2B42, 0},
    {0x1120, 0x9E82, 0},

    {0x207D, 0x0781, 0},
    {0x2209, 0x0102, 0},
    {0x220F, 0x0006, 0},
    {0x2210, 0x0258, 0},
    {0x2215, 0x0505, 0},
    {0x2216, 0x0505, 0},
    {0x2217, 0x4C01, 0},
    {0x2018, 0x8000, 0},
    {0x227D, 0x0780, 0},
    {0x227E, 0x11D4, 0},
    {0x227F, 0x11D4, 0},
    {0x2280, 0x11D4, 0},
    {0x2281, 0x00C0, 0},
    {0x2287, 0x013B, 0},
    {0x2288, 0x00AD, 0},
    {0x2292, 0x7F04, 0},
    {0x2293, 0x7F7F, 0},
    {0x2294, 0x0000, 0},
    {0x2295, 0x11D4, 0},
    {0x2296, 0x11D4, 0},
    {0x2297, 0x11D4, 0},
    {0x2298, 0x11D4, 0},
    {0x2299, 0x11D4, 0},
    {0x229A, 0x11D4, 0},
    {0x229B, 0x11D4, 0},
    {0x229C, 0x11D4, 0},
    {0x22DD, 0x000B, 0},
    {0x1120, 0x9E82, 0},

    //rxgain 0
    {0x221D, 0x040F, 0},
    {0x2220, 0x0403, 0},
    {0x2223, 0x0301, 0},
    {0x2226, 0x0800, 0},
    {0x2229, 0x0800, 0},
    {0x222C, 0x0800, 0},
    {0x222F, 0x0800, 0},
    {0x2232, 0x0800, 0},
    //rxgain 1
    {0x221E, 0x2000, 0},
    {0x2221, 0x2000, 0},
    {0x2224, 0x2000, 0},
    {0x2227, 0x2000, 0},
    {0x222A, 0x2000, 0},
    {0x222D, 0x2000, 0},
    {0x2230, 0x2000, 0},
    {0x2233, 0x2000, 0},
    //rxgain 2
    {0x221F, 0xC004, 0},
    {0x2222, 0x0004, 0},
    {0x2225, 0x0004, 0},
    {0x2228, 0x8004, 0},
    {0x222B, 0x0004, 0},
    {0x222E, 0x0104, 0},
    {0x2231, 0x0284, 0},
    {0x2234, 0x0384, 0},
    //rxgain 3
    {0x22A9, 0x0000, 0},
    {0x22AB, 0x0000, 0},
    {0x22AD, 0x0000, 0},
    {0x22AF, 0x0000, 0},
    {0x22B1, 0x0000, 0},
    {0x22B3, 0x0000, 0},
    {0x22B5, 0x0000, 0},
    {0x22B7, 0x0000, 0},
    //rxgain 4
    {0x22AA, 0x0014, 0},
    {0x22AC, 0x0014, 0},
    {0x22AE, 0x0014, 0},
    {0x22B0, 0x0014, 0},
    {0x22B2, 0x0014, 0},
    {0x22B4, 0x0014, 0},
    {0x22B6, 0x0014, 0},
    {0x22B8, 0x0014, 0},
    //offset
    {0x2235, 0x2C35, 0},
    {0x2236, 0x2027, 0},
    {0x2237, 0x171C, 0},
    {0x2238, 0x1214, 0},
    //jp
    {0x2239, 0xB0AB, 0},
    {0x223a, 0xB9B6, 0},
    {0x223b, 0xC3BE, 0},
    {0x223c, 0x00C6, 0},
#else
    // [hwagc]
    //rxgain0
    {0x201d, 0x178F, 0},
    {0x2020, 0x1401, 0},
    {0x2023, 0x1401, 0},
    {0x2026, 0x1C00, 0},
    {0x2029, 0x1C10, 0},
    {0x202c, 0x1C20, 0},
    {0x202f, 0x1C30, 0},
    {0x2032, 0x1C30, 0},
    //rxgain1
    {0x201e, 0x2000, 0},
    {0x2021, 0x2000, 0},
    {0x2024, 0x2000, 0},
    {0x2027, 0x2000, 0},
    {0x202a, 0x2000, 0},
    {0x202d, 0x2000, 0},
    {0x2030, 0x2000, 0},
    {0x2033, 0x2000, 0},
    //rxgain3
    {0x20a9, 0xD9FF, 0},
    {0x20AB, 0xB9FF, 0},
    {0x20AD, 0xB9FF, 0},
    {0x20AF, 0xB9C0, 0},
    {0x20B1, 0xB9FF, 0},
    {0x20B3, 0xB9FF, 0},
    {0x20B5, 0xB9FF, 0},
    {0x20B7, 0xB9FF, 0},
    //rxgain4
    {0x20aa, 0x1145, 0},
    {0x20AC, 0x1145, 0},
    {0x20AE, 0x0945, 0},
    {0x20B0, 0x1D44, 0},
    {0x20B2, 0x1D44, 0},
    {0x20B4, 0x1944, 0},
    {0x20B6, 0x1144, 0},
    {0x20B8, 0x0D43, 0},
    //ip
    {0x2039, 0xADAA, 0},
    {0x203a, 0xB8B3, 0}, // gain switching threshold -77
    {0x203b, 0xC1BC, 0},
    {0x203c, 0x00C5, 0},
    //offset
    {0x2035,0x2a35, 0},
    {0x2036,0x1f25, 0},
    {0x2037,0x161b, 0},
    {0x2038,0x0a0f, 0},

    // [1700 hwagc rf-ctrl-r1]
    //ctrl
    {0x207D, 0x0701, 0},
    //s-hwagc
    {0x2209, 0x0102, 0},
    {0x220F, 0x0006, 0},
    {0x2210, 0x0258, 0},
    {0x2215, 0x0505, 0},
    {0x2216, 0x0505, 0},
    {0x2217, 0x4C01, 0},
    {0x227D, 0x0700, 0},
    {0x227E, 0x11D4, 0},
    {0x227F, 0x11D4, 0},
    {0x2280, 0x11D4, 0},
    {0x2281, 0x00C0, 0},
    {0x2287, 0x013B, 0},
    {0x2288, 0x00AD, 0},
    {0x2292, 0x7F04, 0},
    {0x2293, 0x7F7F, 0},
    {0x2294, 0x0000, 0},
    {0x2295, 0x11D4, 0},
    {0x2296, 0x11D4, 0},
    {0x2297, 0x11D4, 0},
    {0x2298, 0x11D4, 0},
    {0x2299, 0x11D4, 0},
    {0x229A, 0x11D4, 0},
    {0x229B, 0x11D4, 0},
    {0x229C, 0x11D4, 0},
    {0x232E, 0x0001, 0},
    //hwagc
    {0x2009, 0x8106, 0},
    {0x200F, 0x0006, 0},
    {0x2010, 0x0258, 0},
    {0x2015, 0x0505, 0},
    {0x2016, 0x0505, 0},
    {0x2017, 0x4C01, 0},
    {0x2018, 0x8000, 0},
    {0x207E, 0x11D4, 0},
    {0x207F, 0x11D4, 0},
    {0x2080, 0x11D4, 0},
    {0x2081, 0x00C0, 0},
    {0x2087, 0x013B, 0},
    {0x2088, 0x00AD, 0},
    {0x2092, 0x7F04, 0},
    {0x2093, 0x7F7F, 0},
    {0x2094, 0x0000, 0},
    {0x2095, 0x11D4, 0},
    {0x2096, 0x11D4, 0},
    {0x2097, 0x11D4, 0},
    {0x2098, 0x11D4, 0},
    {0x2099, 0x11D4, 0},
    {0x209A, 0x11D4, 0},
    {0x209B, 0x11D4, 0},
    {0x209C, 0x11D4, 0},
    {0x212E, 0x0001, 0},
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
    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;

#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    btdrv_rf_customer_config.bt_tx_idx7_pwr = TX_PWR_16DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx6_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx5_pwr = TX_PWR_8DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx4_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_0DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_N4DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_N8DBM;//in dbm
#else
    btdrv_rf_customer_config.bt_tx_idx7_pwr = TX_PWR_13DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx6_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx5_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx4_pwr = TX_PWR_0DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_N4DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_N8DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_N12DBM;//in dbm
#endif

#if defined(BLE_WIRELESS_TRANS_SRV_ENABLED) || defined(BLE_WIRELESS_TRANS_CLI_ENABLED)
    btdrv_rf_customer_config.le_tx_idx7_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx6_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx5_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx4_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_4DBM;//in dbm
#elif (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    btdrv_rf_customer_config.le_tx_idx7_pwr = TX_PWR_16DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx6_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx5_pwr = TX_PWR_8DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx4_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_0DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_N4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_N8DBM;//in dbm
#else
    btdrv_rf_customer_config.le_tx_idx7_pwr = TX_PWR_13DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx6_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx5_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx4_pwr = TX_PWR_0DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_N4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_N8DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_N12DBM;//in dbm
#endif
    //init BT convert table
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.bt_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.bt_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.bt_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.bt_tx_idx4_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.bt_tx_idx5_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.bt_tx_idx6_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.bt_tx_idx7_pwr;
    //init BLE convert table
    btdrv_ble_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_ble_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_ble_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_ble_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_idx4_pwr;
    btdrv_ble_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_idx5_pwr;
    btdrv_ble_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_idx6_pwr;
    btdrv_ble_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_idx7_pwr;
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

static void bt_rf_txpwr_reg_get(uint8_t idx, struct TX_GIAN_TBL_ADDR *txgain_tbl_reg)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl_reg = bt_tx_gain_addr[0];
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl_reg = bt_tx_gain_addr[1];
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl_reg = bt_tx_gain_addr[2];
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl_reg = bt_tx_gain_addr[3];
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl_reg = bt_tx_gain_addr[4];
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl_reg = bt_tx_gain_addr[5];
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl_reg = bt_tx_gain_addr[6];
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl_reg = bt_tx_gain_addr[7];
            break;

        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void ble_rf_txpwr_reg_get(uint8_t idx, struct TX_GIAN_TBL_ADDR *txgain_tbl_reg)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl_reg = ble_tx_gain_addr[0];
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl_reg = ble_tx_gain_addr[1];
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl_reg = ble_tx_gain_addr[2];
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl_reg = ble_tx_gain_addr[3];
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl_reg = ble_tx_gain_addr[4];
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl_reg = ble_tx_gain_addr[5];
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl_reg = ble_tx_gain_addr[6];
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl_reg = ble_tx_gain_addr[7];
            break;

        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_drv_rf_pa_sel(uint8_t pa_sel, uint16_t txgain_tbl_gain0)
{
    switch(pa_sel)
    {
        case TX_PWR_0P8_PA:
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 2, 0x0);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 7, 0x0);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 4, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 8, 0x1);
            break;
        case TX_PWR_1P2_PA:
        case TX_PWR_1P8_PA:
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 2, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 7, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 4, 0x0);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 8, 0x0);
            break;
        case TX_PWR_1P2_PA_COEX:
        case TX_PWR_1P8_PA_COEX:
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 2, 0x0);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 7, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 4, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl_gain0, 0x1, 8, 0x0);
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr pa sel");
            break;
    }
}

int rf_reg_txpwr_val_get(int8_t txpwr_dbm, struct TX_GIAN_TBL *txgain_tbl, uint8_t *pa_sel)
{
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    tbl_size = sizeof(tx_pwr_select)/sizeof(tx_pwr_select[0]);
    for(i=0; i< tbl_size; i++){
        if(tx_pwr_select[i].pwr_dbm == txpwr_dbm){
            *txgain_tbl = tx_pwr_select[i].tx_gain_tbl;
            *pa_sel = tx_pwr_select[i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

static void bt_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_GIAN_TBL txgain_tbl_val;
    struct TX_GIAN_TBL_ADDR txgain_tbl_addr;
    int nRet = 0;

    bt_rf_txpwr_reg_get(idx, &txgain_tbl_addr);
    nRet = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl_val, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain0_addr, txgain_tbl_val.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain1_addr, txgain_tbl_val.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain2_addr, txgain_tbl_val.tx_gain_gain2);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain3_addr, txgain_tbl_val.tx_gain_gain3);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain4_addr, txgain_tbl_val.tx_gain_gain4);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain5_addr, txgain_tbl_val.tx_gain_gain5);

    bt_drv_rf_pa_sel(pa_sel, txgain_tbl_addr.tx_gain_gain0_addr);

    BT_DRV_TRACE(2, "BT:TX pwr in:%d dbm", val_in_dbm);
}

static void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_GIAN_TBL txgain_tbl_val;
    struct TX_GIAN_TBL_ADDR txgain_tbl_addr;
    int nRet = 0;

    ble_rf_txpwr_reg_get(idx, &txgain_tbl_addr);
    nRet = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl_val, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain0_addr, txgain_tbl_val.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain1_addr, txgain_tbl_val.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain2_addr, txgain_tbl_val.tx_gain_gain2);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain3_addr, txgain_tbl_val.tx_gain_gain3);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain4_addr, txgain_tbl_val.tx_gain_gain4);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain5_addr, txgain_tbl_val.tx_gain_gain5);

    bt_drv_rf_pa_sel(pa_sel, txgain_tbl_addr.tx_gain_gain0_addr);

    BT_DRV_TRACE(2, "BLE:TX pwr in:%d dbm", val_in_dbm);
}
#ifdef REDUCE_EDGE_CHL_TXPWR
static const struct TX_GIAN_TBL_ADDR bt_tx_gain_addr_edge_chl[] =
{
    {0x0230, 0x0238, 0x0240, 0x0248, 0x0250, 0x0258},
    {0x0231, 0x0239, 0x0241, 0x0249, 0x0251, 0x0259},
    {0x0232, 0x023A, 0x0242, 0x024A, 0x0252, 0x025A},
    {0x0233, 0x023B, 0x0243, 0x024B, 0x0253, 0x025B},
    {0x0234, 0x023C, 0x0244, 0x024C, 0x0254, 0x025C},
    {0x0235, 0x023D, 0x0245, 0x024D, 0x0255, 0x025D},
    {0x0236, 0x023E, 0x0246, 0x024E, 0x0256, 0x025E},
    {0x0237, 0x023F, 0x0247, 0x024F, 0x0257, 0x025F},
};

static void bt_drv_enable_edge_chl_txpwr_tbl(bool enable, uint16_t high_chl, uint16_t low_chl)
{
    if (enable) {
        BTRF_REG_SET_FIELD(0x260, 0x1, 2, 0x1);             // enable edge chl txpwr tbl
        BTRF_REG_SET_FIELD(0x267, 0x7F, 0, low_chl);     // low chl
        BTRF_REG_SET_FIELD(0x267, 0x7F, 7, high_chl);    // high chl
    } else {
        BTRF_REG_SET_FIELD(0x260, 0x1, 2, 0x0);     // disable edge chl txpwr tbl
    }
}

static void bt_rf_edge_chl_txpwr_reg_get(uint8_t idx, struct TX_GIAN_TBL_ADDR *txgain_tbl_reg)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[0];
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[1];
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[2];
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[3];
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[4];
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[5];
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[6];
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl_reg = bt_tx_gain_addr_edge_chl[7];
            break;

        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_drv_rf_bt_edge_chl_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_GIAN_TBL txgain_tbl_val;
    struct TX_GIAN_TBL_ADDR txgain_tbl_addr;
    int nRet = 0;

    bt_rf_edge_chl_txpwr_reg_get(idx, &txgain_tbl_addr);
    nRet = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl_val, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain0_addr, txgain_tbl_val.tx_gain_gain0);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain1_addr, txgain_tbl_val.tx_gain_gain1);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain2_addr, txgain_tbl_val.tx_gain_gain2);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain3_addr, txgain_tbl_val.tx_gain_gain3);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain4_addr, txgain_tbl_val.tx_gain_gain4);
    btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain5_addr, txgain_tbl_val.tx_gain_gain5);

    bt_drv_rf_pa_sel(pa_sel, txgain_tbl_addr.tx_gain_gain0_addr);

    BT_DRV_TRACE(2, "BT:TX pwr in:%d dbm", val_in_dbm);
}
#endif

void bt_drv_tx_pwr_init(void)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_4, cfg.bt_tx_idx4_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_5, cfg.bt_tx_idx5_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_6, cfg.bt_tx_idx6_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_7, cfg.bt_tx_idx7_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_4, cfg.le_tx_idx4_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_5, cfg.le_tx_idx5_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_6, cfg.le_tx_idx6_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_7, cfg.le_tx_idx7_pwr);

#ifdef REDUCE_EDGE_CHL_TXPWR
#define EDGE_CHL_REDUCE_PWR     2
#define EDGE_CHL_REDUCE_TXPWR_HIGH_CHL  78
#define EDGE_CHL_REDUCE_TXPWR_LOW_CHL  0

        bt_drv_enable_edge_chl_txpwr_tbl(true, EDGE_CHL_REDUCE_TXPWR_HIGH_CHL, EDGE_CHL_REDUCE_TXPWR_LOW_CHL);

        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_4, cfg.bt_tx_idx4_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_5, cfg.bt_tx_idx5_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_6, cfg.bt_tx_idx6_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_7, cfg.bt_tx_idx7_pwr - EDGE_CHL_REDUCE_PWR);
#endif
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

void bt_drv_rf_init_xtal_fcap(void)
{
    unsigned int xtal_fcap_temp = DEFAULT_XTAL_FCAP;
    POSSIBLY_UNUSED uint16_t freq_offset;

    if(btdrv_rf_customer_config.config_xtal_en == true)
    {
        xtal_fcap_temp = btdrv_rf_customer_config.xtal_cap_val;
        BT_DRV_TRACE(1,"btdrv customer set xtal fcap=0x%x", xtal_fcap_temp);
    }
#ifdef WIFI_BT_COEX_SUPPORT
    else if(!wifi_drv_rf_get_xtal_fcap(&freq_offset))

    {
        xtal_fcap_temp = freq_offset;
    }
#endif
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
#ifdef WIFI_BT_COEX_SUPPORT
            wifi_drv_rf_get_default_xtal_fcap(&freq_offset);
            xtal_fcap_temp = freq_offset;
#else
            xtal_fcap_temp = DEFAULT_XTAL_FCAP;
            BT_DRV_TRACE(1,"%s failed", __func__);
#endif
        }
    }

    BT_DRV_TRACE(1,"%s val: 0x%x", __func__, xtal_fcap_temp);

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

static void btdrv_rf_register_init(const uint16_t rf_init_tbl_p[][3], uint16_t tbl_size)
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

uint8_t btdrv_rf_init(void)
{
    uint16_t value = 0;
    const uint16_t (*rf_init_tbl_p)[3] = NULL;
    uint32_t tbl_size = 0;
    uint8_t i;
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
#if (BT_VPA_CFG_TYPE == BT_VPA_HIGH_PWEF_MODE) || (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    rf_init_tbl_p = &rf_init_vpa_1P8_cfg[0];
    tbl_size = sizeof(rf_init_vpa_1P8_cfg)/sizeof(rf_init_vpa_1P8_cfg[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
#endif

#ifdef __HW_AGC__
    rf_init_tbl_p = &rf_init_hw_agc_config[0];
    tbl_size = sizeof(rf_init_hw_agc_config)/sizeof(rf_init_hw_agc_config[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
    bt_drv_rf_high_efficency_rx_gain_ctrl(RX_GAIN_IDX_1);
#endif
#ifdef __NEW_SWAGC_MODE__
    //open rf BT sync agc mode
    bt_drv_rf_set_bt_sync_agc_enable(true);
#endif // __NEW_SWAGC_MODE__
    // customer option
    bt_drv_rf_set_customer_config(NULL);
    // TX power init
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
        val |= (1<<0);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<0);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC, val);
}
#endif

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(RF_REG_SYNC_AGC,&val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<1);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<1);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC,val);
}

#ifdef __HW_AGC__
void bt_drv_rf_high_efficency_rx_gain_ctrl(bool rx_idx)
{
#ifdef HIGH_EFFICIENCY_RX_IDX_CTRL
    if(rx_idx)
    {
        BTRF_REG_SET_FIELD(0x212F, 0x7, 0, 0x1);    // bw1M rx gain
        BTRF_REG_SET_FIELD(0x212F, 0x7, 3, 0x1);    // bw2M rx gain
        BTRF_REG_SET_FIELD(0x212F, 0x7, 6, 0x1);    // bw4M rx gain
    }
    else
    {
        BTRF_REG_SET_FIELD(0x212F, 0x7, 0, 0x0);    // bw1M rx gain
        BTRF_REG_SET_FIELD(0x212F, 0x7, 3, 0x0);    // bw2M rx gain
        BTRF_REG_SET_FIELD(0x212F, 0x7, 6, 0x0);    // bw4M rx gain
    }
#endif
}
#endif

void btdrv_pa_bias_current_calib_by_efuse(void)
{
    uint16_t read_val = 0;
    uint16_t pa_bias_current = 0;
    const uint16_t bt_txgain_addr = 0x1028;
    const uint16_t ble_txgain_addr = 0x1040;

    pmu_get_efuse(PMU_EFUSE_PAGE_RESERVED_50, &read_val);

#if BT_VPA_CFG_TYPE == BT_VPA_HIGH_PWEF_MODE
    if (getbit(read_val, 13)) {
        pa_bias_current = (read_val >> 8) & 0x1F;
    } else {
        return;
    }
#else
    if (getbit(read_val, 5)) {
        pa_bias_current = read_val & 0x1F;
    } else {
        return;
    }
#endif

    // check bt gain table
    for (uint8_t idx = 0; idx < 8; idx++) {
        btdrv_read_rf_reg((bt_txgain_addr + idx), &read_val);
        if (read_val == TX_HIGH_POWER_PA_BIAS_CONFIG) {
            BTRF_REG_SET_FIELD((bt_txgain_addr + idx), 0x1F, 7, pa_bias_current);
        }
    }

    // check ble gain table
    for (uint8_t idx = 0; idx < 8; idx++) {
        btdrv_read_rf_reg((ble_txgain_addr + idx), &read_val);
        if (read_val == TX_HIGH_POWER_PA_BIAS_CONFIG) {
            BTRF_REG_SET_FIELD((ble_txgain_addr + idx), 0x1F, 7, pa_bias_current);
        }
    }
}

void btdrv_xtal_mankick_en_compensate(int temperature)
{
    static bool xtal_mankick_en = false;
    static bool initial = false;
    static uint16_t initial_val = 0;
    uint16_t reg_val = 0;

    if (!initial) {
        btdrv_read_rf_reg(0x3011, &initial_val);
        initial = true;
    }

    if ((temperature < 5) && !xtal_mankick_en) {
        // xtal mankick en
        reg_val = initial_val | (0x3 << 6);
        btdrv_write_rf_reg(0x3011, reg_val);
        xtal_mankick_en = true;
        BT_DRV_TRACE(0,"temperature:%d < 5, xtal mankick enable", temperature);
    } else if ((temperature >= 10) && xtal_mankick_en){
        // xtal mankick close
        reg_val = initial_val & ~(0x3 << 6);
        btdrv_write_rf_reg(0x3011, reg_val);
        xtal_mankick_en = false;
        BT_DRV_TRACE(0,"temperature:%d >= 10, xtal mankick disable", temperature);
    }
}

struct TX_PWR_CALIB_ITEM
{
    uint16_t predrv;
    float pwr_dbm;
};

const struct TX_PWR_CALIB_ITEM tx_pwr_calib[] =
{
    {0x7F, 0.00},
    {0x7C, -0.19},
    {0x79, -0.38},
    {0x77, -0.60},
    {0x74, -0.80},
    {0x71, -1.00},
    {0x6F, -1.22},
    {0x6D, -1.40},
    {0x6A, -1.61},
    {0x68, -1.78},
    {0x66, -2.02},
    {0x64, -2.19},
    {0x62, -2.38},
    {0x5F, -2.62},
    {0x5D, -2.79},
    {0x5B, -2.97},
    {0x59, -3.18},
    {0x57, -3.38},
    {0x54, -3.61},
    {0x52, -3.85},
    {0x50, -4.08},
    {0x4E, -4.33},
    {0x4B, -4.62},
    {0x48, -4.97},
    {0x46, -5.26},
    {0x44, -5.53},
    {0x41, -5.89},
    {0x3F, -6.22},
    {0x3C, -6.61},
    {0x39, -6.98},
    {0x38, -7.38},
    {0x35, -7.83},
    {0x32, -8.30},
    {0x30, -8.49},
    {0x2F, -8.78},
    {0x2E, -9.11},
    {0x2C, -9.43},
    {0x2B, -9.68},
    {0x29, -10.03},
    {0x28, -10.30},
    {0x26, -10.77},
    {0x25, -11.02},
    {0x23, -11.51},
    {0x22, -11.83},
    {0x20, -12.35},
    {0x1E, -12.80},
    {0x1C, -13.34},
    {0x1B, -13.73},
    {0x19, -14.32},
    {0x18, -14.75},
    {0x16, -15.50},
    {0x14, -16.27},
    {0x12, -17.20},
    {0x10, -18.20},
    {0x0F, -18.75},
    {0x0D, -19.80},
    {0x0C, -20.65},
    {0x0B, -21.45},
    {0x0A, -22.32},
    {0x09, -23.02},
    {0x08, -24.12},
    {0x07, -25.19},
    {0x06, -26.63},
    {0x05, -27.70},
    {0x04, -29.58},
    {0x03, -31.85},
    {0x02, -34.93},
    {0x01, -37.78},
    {0x00, -41.53},
};

const struct TX_PWR_CALIB_ITEM dac_gain_calib[] =
{
    {0x3F, 0.00},
    {0x3C, -0.20},
    {0x38, -0.43},
    {0x36, -0.60},
    {0x33, -0.81},
    {0x31, -0.98},
    {0x2F, -1.19},
    {0x2D, -1.39},
    {0x2B, -1.56},
    {0x29, -1.77},
    {0x27, -2.03},
    {0x25, -2.26},
    {0x24, -2.41},
    {0x23, -2.56},
    {0x21, -2.83},
    {0x20, -3.03},
    {0x1F, -3.49},
};

static void btdrv_dac_gain_comp(uint16_t txgain_tbl_dac_gain, float diff_pwr, uint16_t addr_base)
{
    uint16_t tbl_size;
    uint16_t i = 0;
    uint16_t j = 0;
    float current_pwr = 0;
    POSSIBLY_UNUSED uint16_t current_predrv = 0;
    float target_tx_pwr = 0;
    float current_diff_power = 100;
    float min_diff_power = 100;
    uint16_t min_diff_power_num = 0;

    tbl_size = sizeof(dac_gain_calib)/sizeof(dac_gain_calib[0]);
    BTRF_REG_GET_FIELD(addr_base, 0x3F, 6, txgain_tbl_dac_gain);

    if(tbl_size) {
        for (i = 0; i < tbl_size; i++) {
            if (dac_gain_calib[i].predrv == txgain_tbl_dac_gain) {
                current_pwr = dac_gain_calib[i].pwr_dbm;
                current_predrv = dac_gain_calib[i].predrv;
                // BT_DRV_TRACE(0,"idx:%d predrv:%x  power:%f", idx, current_predrv, (double)current_pwr);
                break;
            } else if (dac_gain_calib[i].predrv < txgain_tbl_dac_gain) {
                if (i == 0) {
                    // BT_DRV_TRACE(0,"%s, cant find appropriate calibration values", __func__);
                    return;
                }
                current_pwr = (dac_gain_calib[i].pwr_dbm + dac_gain_calib[i - 1].pwr_dbm)/2;
                current_predrv = (dac_gain_calib[i].predrv + dac_gain_calib[i - 1].predrv)/2;
                // BT_DRV_TRACE(0,"cant find same predrv, use avg val");
                // BT_DRV_TRACE(0,"idx:%d predrv:%x  power:%f", idx, current_predrv, (double)current_pwr);
                break;
            }
        }
    }

    target_tx_pwr = current_pwr - diff_pwr;
    if(tbl_size) {
        for (j = 0; j < tbl_size; j++) {
            current_diff_power = ABS(dac_gain_calib[j].pwr_dbm - target_tx_pwr);
            if (current_diff_power < min_diff_power) {
                min_diff_power = current_diff_power;
                min_diff_power_num = j;
            }
        }
    }

    BT_DRV_TRACE(0,"dac gain 0x%x", dac_gain_calib[min_diff_power_num].predrv);
    BTRF_REG_SET_FIELD(addr_base, 0x3F, 6, dac_gain_calib[min_diff_power_num].predrv);
}

void btdrv_compensate_txpower(uint16_t txgain_tbl_predrv, uint8_t idx, float diff_pwr, uint16_t addr_base)
{
    float current_pwr = 0;
    POSSIBLY_UNUSED uint16_t current_predrv = 0;
    float target_tx_pwr = 0;
    uint16_t tbl_size;
    float current_diff_power = 100;
    float min_diff_power = 100;
    uint16_t min_diff_power_num = 0;
    uint16_t tx_dac_gain_addr = 0;
    uint16_t i = 0;
    uint16_t j = 0;

    if ((diff_pwr == 0) || (txgain_tbl_predrv == 0))
        goto exit;

    tbl_size = sizeof(tx_pwr_calib)/sizeof(tx_pwr_calib[0]);

    if (tbl_size) {
        for (i = 0; i < tbl_size; i++) {
            if (tx_pwr_calib[i].predrv == txgain_tbl_predrv) {
                current_pwr = tx_pwr_calib[i].pwr_dbm;
                current_predrv = tx_pwr_calib[i].predrv;
                // BT_DRV_TRACE(0,"idx:%d predrv:%x  power:%f", idx, current_predrv, (double)current_pwr);
                break;
            } else if (tx_pwr_calib[i].predrv < txgain_tbl_predrv) {
                if (i == 0) {
                    // BT_DRV_TRACE(0,"%s, cant find appropriate calibration values", __func__);
                    return;
                }
                current_pwr = (tx_pwr_calib[i].pwr_dbm + tx_pwr_calib[i - 1].pwr_dbm)/2;
                current_predrv = (tx_pwr_calib[i].predrv + tx_pwr_calib[i - 1].predrv)/2;
                // BT_DRV_TRACE(0,"cant find same predrv, use avg val");
                // BT_DRV_TRACE(0,"idx:%d predrv:%x  power:%f", idx, current_predrv, (double)current_pwr);
                break;
            }
        }
    }

    target_tx_pwr = current_pwr - diff_pwr;
    if (tbl_size) {
        for (j = 0; j < tbl_size; j++) {
            current_diff_power = tx_pwr_calib[j].pwr_dbm - target_tx_pwr;
            if (current_diff_power < 0) {
                min_diff_power = ABS(tx_pwr_calib[j - 1].pwr_dbm - target_tx_pwr);
                min_diff_power_num = j - 1;
                break;
            }
        }
    }

    if(min_diff_power > 0.2) {
        if (addr_base == 0x3F7) {
            tx_dac_gain_addr = 0x1038 + idx;
        } else if (addr_base == 0x328) {
            tx_dac_gain_addr = 0x1048 + idx;
        }
        btdrv_dac_gain_comp(tx_pwr_calib[min_diff_power_num].predrv, min_diff_power, tx_dac_gain_addr);
    }

    BT_DRV_TRACE(0,"idx:%d predrv:%x", idx, tx_pwr_calib[min_diff_power_num].predrv);
    BTRF_REG_SET_FIELD((addr_base + idx), 0x7F, 5, tx_pwr_calib[min_diff_power_num].predrv);
    min_diff_power_num = 100;
    min_diff_power = 100;

exit:
    return;
}

void btdrv_txpower_calib(void)
{
    uint16_t read_val;
    int16_t bt_pwr_freql, bt_pwr_freqm, bt_pwr_freqh;
    float bt_pwr_avg = 0.0f;
    uint16_t bt_addr_base = 0x3f7;
    uint16_t ble_addr_base = 0x328;
    uint16_t predrv = 0;
    uint16_t bt_txgain_tbl_predrv[8];
    uint16_t ble_txgain_tbl_predrv[8];
    uint16_t efuse_addr =
#if BT_VPA_CFG_TYPE == BT_VPA_HIGH_PWEF_MODE
    PMU_EFUSE_PAGE_RESERVED_70;
#else
    PMU_EFUSE_PAGE_RESERVED_13;
#endif

    pmu_get_efuse(efuse_addr, &read_val);
    bt_pwr_freql = read_val & 0x7;
    bt_pwr_freqm = (read_val >> 4) & 0x7;
    bt_pwr_freqh = (read_val >> 8) & 0x7;

    bt_pwr_freql = getbit(read_val, 3)  ? bt_pwr_freql : (-bt_pwr_freql);
    bt_pwr_freqm = getbit(read_val, 7)  ? bt_pwr_freqm : (-bt_pwr_freqm);
    bt_pwr_freqh = getbit(read_val, 11) ? bt_pwr_freqh : (-bt_pwr_freqh);

    bt_pwr_avg = ((float)(bt_pwr_freql + bt_pwr_freqm + bt_pwr_freqh) / 3.0f);

    TRACE(3, "%s efuse D val=0x%x",__func__, read_val);

    for (uint16_t idx = 0; idx <= 7; idx++) {
        BTRF_REG_GET_FIELD((bt_addr_base + idx), 0x7F, 5, predrv);
        bt_txgain_tbl_predrv[idx] = predrv;
        BTRF_REG_GET_FIELD((ble_addr_base + idx), 0x7F, 5, predrv);
        ble_txgain_tbl_predrv[idx] = predrv;
        // BT_DRV_TRACE(0,"%s, idx:%d, predrv:0x%x", __func__, idx, bt_txgain_tbl_predrv[idx]);
        // BT_DRV_TRACE(0,"%s, idx:%d, predrv:0x%x", __func__, idx, ble_txgain_tbl_predrv[idx]);

        btdrv_compensate_txpower(bt_txgain_tbl_predrv[idx], idx, bt_pwr_avg/2, bt_addr_base);
        btdrv_compensate_txpower(ble_txgain_tbl_predrv[idx], idx, bt_pwr_avg/2, ble_addr_base);
    }

}
