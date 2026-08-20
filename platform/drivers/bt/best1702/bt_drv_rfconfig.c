/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "hal_location.h"

//CHIP related
#include "bt_drv_1702_internal.h"
#include "bt_drv_1702_config.h"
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

#define TX_PWR_DPA_SEL_DISALBE          (1 << 0)
#define TX_PWR_DPA_SEL_ENABLE           (1 << 1)

// metal id 0, version A vana1.1V
static const struct TX_PWR_SELECT_ITEM tx_pwr_2point_select_t0[] =
{
    {14,  {0x3FFF, 0x0247, 0x03A8}, {0x11FC, 0x11FC, 0x11FC}, TX_PWR_DPA_SEL_DISALBE},    //14dbm
    {13,  {0x3FFF, 0x0247, 0x03A8}, {0x0FF5, 0x0FF5, 0x0FF5}, TX_PWR_DPA_SEL_DISALBE},    //13dbm
    {12,  {0x3FFF, 0x0247, 0x03A8}, {0x0E29, 0x0E29, 0x0E29}, TX_PWR_DPA_SEL_DISALBE},    //12dbm
    {11,  {0x3FFF, 0x0247, 0x03A8}, {0x0C91, 0x0C91, 0x0C91}, TX_PWR_DPA_SEL_DISALBE},    //11dbm
    {10,  {0x3FFF, 0x0247, 0x03A8}, {0x0B26, 0x0B26, 0x0B26}, TX_PWR_DPA_SEL_DISALBE},    //10dbm
    {9,   {0x3FFF, 0x0247, 0x03A8}, {0x09E4, 0x09E4, 0x09E4}, TX_PWR_DPA_SEL_DISALBE},    //9dbm
    {8,   {0x3FFF, 0x0247, 0x03A8}, {0x08C7, 0x08C7, 0x08C7}, TX_PWR_DPA_SEL_DISALBE},    //8dbm
    {7,   {0x3FFF, 0x0247, 0x03A8}, {0x07CA, 0x07CA, 0x07CA}, TX_PWR_DPA_SEL_DISALBE},    //7dbm
    {6,   {0x3FFF, 0x0247, 0x03A8}, {0x06E9, 0x06E9, 0x06E9}, TX_PWR_DPA_SEL_DISALBE},    //6dbm
    {5,   {0x3FFF, 0x0247, 0x03A8}, {0x0622, 0x0622, 0x0622}, TX_PWR_DPA_SEL_DISALBE},    //5dbm
    {4,   {0x3FFF, 0x0247, 0x03A8}, {0x0571, 0x0571, 0x0571}, TX_PWR_DPA_SEL_DISALBE},    //4dbm
    {3,   {0x3FFF, 0x0247, 0x03A8}, {0x04D4, 0x04D4, 0x04D4}, TX_PWR_DPA_SEL_DISALBE},    //3dbm
    {2,   {0x3FFF, 0x0247, 0x03A8}, {0x0449, 0x0449, 0x0449}, TX_PWR_DPA_SEL_DISALBE},    //2dbm
    {1,   {0x3FFF, 0x0247, 0x03A8}, {0x03CD, 0x03CD, 0x03CD}, TX_PWR_DPA_SEL_DISALBE},    //1dbm
    {0,   {0x3FFF, 0x0247, 0x03A8}, {0x035F, 0x035F, 0x035F}, TX_PWR_DPA_SEL_DISALBE},    //0dbm
    {-1,  {0x3FFF, 0x0247, 0x03A8}, {0x02FE, 0x02FE, 0x02FE}, TX_PWR_DPA_SEL_DISALBE},    //-1dbm
    {-2,  {0x3FFF, 0x0247, 0x03A8}, {0x02A8, 0x02A8, 0x02A8}, TX_PWR_DPA_SEL_DISALBE},    //-2dbm
    {-3,  {0x3FFF, 0x0247, 0x03A8}, {0x025B, 0x025B, 0x025B}, TX_PWR_DPA_SEL_DISALBE},    //-3dbm
    {-4,  {0x3FFF, 0x0247, 0x03A8}, {0x0217, 0x0217, 0x0217}, TX_PWR_DPA_SEL_DISALBE},    //-4dbm
    {-5,  {0x3FFF, 0x0247, 0x03A8}, {0x01DB, 0x01DB, 0x01DB}, TX_PWR_DPA_SEL_DISALBE},    //-5dbm
    {-6,  {0x3FFF, 0x0247, 0x03A8}, {0x01A5, 0x01A5, 0x01A5}, TX_PWR_DPA_SEL_DISALBE},    //-6dbm
    {-7,  {0x3FFF, 0x0247, 0x03A8}, {0x0176, 0x0176, 0x0176}, TX_PWR_DPA_SEL_DISALBE},    //-7dbm
    {-8,  {0x3FFF, 0x0247, 0x03A8}, {0x014C, 0x014C, 0x014C}, TX_PWR_DPA_SEL_DISALBE},    //-8dbm
    {-9,  {0x3FFF, 0x0247, 0x03A8}, {0x0127, 0x0127, 0x0127}, TX_PWR_DPA_SEL_DISALBE},    //-9dbm
    {-10, {0x3FFF, 0x0247, 0x03A8}, {0x0106, 0x0106, 0x0106}, TX_PWR_DPA_SEL_DISALBE},    //-10dbm
    {-11, {0x3FFF, 0x0247, 0x03A8}, {0x00E8, 0x00E8, 0x00E8}, TX_PWR_DPA_SEL_DISALBE},    //-11dbm
    {-12, {0x3FFF, 0x0247, 0x03A8}, {0x00CE, 0x00CE, 0x00CE}, TX_PWR_DPA_SEL_DISALBE},    //-12dbm
    {-13, {0x3FFF, 0x0247, 0x03A8}, {0x00B7, 0x00B7, 0x00B7}, TX_PWR_DPA_SEL_DISALBE},    //-13dbm
    {-14, {0x3FFF, 0x0247, 0x03A8}, {0x00A2, 0x00A2, 0x00A2}, TX_PWR_DPA_SEL_DISALBE},    //-14dbm
    {-15, {0x3FFF, 0x0247, 0x03A8}, {0x0090, 0x0090, 0x0090}, TX_PWR_DPA_SEL_DISALBE},    //-15dbm
    {-16, {0x3FFF, 0x0247, 0x03A8}, {0x0080, 0x0080, 0x0080}, TX_PWR_DPA_SEL_DISALBE},    //-16dbm
    {-17, {0x3FFF, 0x0247, 0x03A8}, {0x0072, 0x0072, 0x0072}, TX_PWR_DPA_SEL_DISALBE},    //-17dbm
    {-18, {0x3FFF, 0x0247, 0x03A8}, {0x0065, 0x0065, 0x0065}, TX_PWR_DPA_SEL_DISALBE},    //-18dbm
    {-19, {0x3FFF, 0x0247, 0x03A8}, {0x005A, 0x005A, 0x005A}, TX_PWR_DPA_SEL_DISALBE},    //-19dbm
    {-20, {0x3FFF, 0x0247, 0x03A8}, {0x0050, 0x0050, 0x0050}, TX_PWR_DPA_SEL_DISALBE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_polar_select_t0[] =
{
    {12,  {0x3FFF, 0x0247, 0x03A8}, {0x015A, 0x015A, 0x015A}, TX_PWR_DPA_SEL_DISALBE},   //12dbm
    {11,  {0x3FFF, 0x0247, 0x03A8}, {0x0133, 0x0133, 0x0133}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x0247, 0x03A8}, {0x0110, 0x0110, 0x0110}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x0247, 0x03A8}, {0x00F1, 0x00F1, 0x00F1}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x0247, 0x03A8}, {0x00D6, 0x00D6, 0x00D6}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x0247, 0x03A8}, {0x00BE, 0x00BE, 0x00BE}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x0247, 0x03A8}, {0x00A9, 0x00A9, 0x00A9}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x0247, 0x03A8}, {0x0096, 0x0096, 0x0096}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x0247, 0x03A8}, {0x0085, 0x0085, 0x0085}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x0247, 0x03A8}, {0x0076, 0x0076, 0x0076}, TX_PWR_DPA_SEL_DISALBE},   //3dbm
    {2,   {0x3FFF, 0x0247, 0x03A8}, {0x0069, 0x0069, 0x0069}, TX_PWR_DPA_SEL_DISALBE},   //2dbm
    {1,   {0x3FFF, 0x0247, 0x03A8}, {0x005D, 0x005D, 0x005D}, TX_PWR_DPA_SEL_DISALBE},   //1dbm
    {0,   {0x3FFF, 0x0247, 0x03A8}, {0x0053, 0x0053, 0x0053}, TX_PWR_DPA_SEL_DISALBE},   //0dbm
    {-1,  {0x3FFF, 0x0247, 0x03A8}, {0x004A, 0x004A, 0x004A}, TX_PWR_DPA_SEL_DISALBE},   //-1dbm
    {-2,  {0x3FFF, 0x0247, 0x03A8}, {0x0042, 0x0042, 0x0042}, TX_PWR_DPA_SEL_DISALBE},   //-2dbm
    {-3,  {0x3FFF, 0x0247, 0x03A8}, {0x003B, 0x003B, 0x003B}, TX_PWR_DPA_SEL_DISALBE},   //-3dbm
    {-4,  {0x3FFF, 0x0247, 0x03A8}, {0x0034, 0x0034, 0x0034}, TX_PWR_DPA_SEL_DISALBE},   //-4dbm
    {-5,  {0x3FFF, 0x0247, 0x03A8}, {0x002E, 0x002E, 0x002E}, TX_PWR_DPA_SEL_DISALBE},   //-5dbm
    {-6,  {0x3FFF, 0x0247, 0x03A8}, {0x0029, 0x0029, 0x0029}, TX_PWR_DPA_SEL_DISALBE},   //-6dbm
    {-7,  {0x3FFF, 0x0247, 0x03A8}, {0x0024, 0x0024, 0x0024}, TX_PWR_DPA_SEL_DISALBE},   //-7dbm
    {-8,  {0x3FFF, 0x0247, 0x03A8}, {0x0020, 0x0020, 0x0020}, TX_PWR_DPA_SEL_DISALBE},   //-8dbm
    {-9,  {0x3FFF, 0x0247, 0x03A8}, {0x001C, 0x001C, 0x001C}, TX_PWR_DPA_SEL_DISALBE},   //-9dbm
    {-10, {0x3FFF, 0x0247, 0x03A8}, {0x0019, 0x0019, 0x0019}, TX_PWR_DPA_SEL_DISALBE},   //-10dbm
    {-11, {0x3FFF, 0x0247, 0x03A8}, {0x0016, 0x0016, 0x0016}, TX_PWR_DPA_SEL_DISALBE},   //-11dbm
    {-12, {0x3FFF, 0x0247, 0x03A8}, {0x0014, 0x0014, 0x0014}, TX_PWR_DPA_SEL_DISALBE},   //-12dbm
    {-13, {0x3FFF, 0x0247, 0x03A8}, {0x0012, 0x0012, 0x0012}, TX_PWR_DPA_SEL_DISALBE},   //-13dbm
    {-14, {0x3FFF, 0x0247, 0x03A8}, {0x0010, 0x0010, 0x0010}, TX_PWR_DPA_SEL_DISALBE},   //-14dbm
    {-15, {0x3FFF, 0x0247, 0x03A8}, {0x000E, 0x000E, 0x000E}, TX_PWR_DPA_SEL_DISALBE},   //-15dbm
    {-16, {0x3FFF, 0x0247, 0x03A8}, {0x000C, 0x000C, 0x000C}, TX_PWR_DPA_SEL_DISALBE},   //-16dbm
    {-17, {0x3FFF, 0x0247, 0x03A8}, {0x000B, 0x000B, 0x000B}, TX_PWR_DPA_SEL_DISALBE},   //-17dbm
    {-18, {0x3FFF, 0x0247, 0x03A8}, {0x000A, 0x000A, 0x000A}, TX_PWR_DPA_SEL_DISALBE},   //-18dbm
    {-19, {0x3FFF, 0x0247, 0x03A8}, {0x0009, 0x0009, 0x0009}, TX_PWR_DPA_SEL_DISALBE},   //-19dbm
    {-20, {0x3FFF, 0x0247, 0x03A8}, {0x0008, 0x0008, 0x0008}, TX_PWR_DPA_SEL_DISALBE},   //-20dbm
};

// metal id 1, version D vana1.0V
static const struct TX_PWR_SELECT_ITEM tx_pwr_2point_select_t1[] =
{
    {14,  {0x3FFF, 0x0247, 0x03A8}, {0x18E0, 0x17E0, 0x17E0}, TX_PWR_DPA_SEL_DISALBE},    //14dbm
    {13,  {0x3FFF, 0x0247, 0x03A8}, {0x162C, 0x1547, 0x1547}, TX_PWR_DPA_SEL_DISALBE},    //13dbm
    {12,  {0x3FFF, 0x0247, 0x03A8}, {0x13C3, 0x12F7, 0x12F7}, TX_PWR_DPA_SEL_DISALBE},    //12dbm
    {11,  {0x3FFF, 0x0247, 0x03A8}, {0x119D, 0x10E7, 0x10E7}, TX_PWR_DPA_SEL_DISALBE},    //11dbm
    {10,  {0x3FFF, 0x0247, 0x03A8}, {0x0FB3, 0x0F11, 0x0F11}, TX_PWR_DPA_SEL_DISALBE},    //10dbm
    {9,   {0x3FFF, 0x0247, 0x03A8}, {0x0DFE, 0x0D6E, 0x0D6E}, TX_PWR_DPA_SEL_DISALBE},    //9dbm
    {8,   {0x3FFF, 0x0247, 0x03A8}, {0x0C79, 0x0BF8, 0x0BF8}, TX_PWR_DPA_SEL_DISALBE},    //8dbm
    {7,   {0x3FFF, 0x0247, 0x03A8}, {0x0B1E, 0x0AAB, 0x0AAB}, TX_PWR_DPA_SEL_DISALBE},    //7dbm
    {6,   {0x3FFF, 0x0247, 0x03A8}, {0x09E9, 0x0982, 0x0982}, TX_PWR_DPA_SEL_DISALBE},    //6dbm
    {5,   {0x3FFF, 0x0247, 0x03A8}, {0x08D5, 0x0879, 0x0879}, TX_PWR_DPA_SEL_DISALBE},    //5dbm
    {4,   {0x3FFF, 0x0247, 0x03A8}, {0x07DF, 0x078D, 0x078D}, TX_PWR_DPA_SEL_DISALBE},    //4dbm
    {3,   {0x3FFF, 0x0247, 0x03A8}, {0x0704, 0x06BB, 0x06BB}, TX_PWR_DPA_SEL_DISALBE},    //3dbm
    {2,   {0x3FFF, 0x0247, 0x03A8}, {0x0641, 0x0600, 0x0600}, TX_PWR_DPA_SEL_DISALBE},    //2dbm
    {1,   {0x3FFF, 0x0247, 0x03A8}, {0x0593, 0x0559, 0x0559}, TX_PWR_DPA_SEL_DISALBE},    //1dbm
    {0,   {0x3FFF, 0x0247, 0x03A8}, {0x04F8, 0x04C4, 0x04C4}, TX_PWR_DPA_SEL_DISALBE},    //0dbm
    {-1,  {0x3FFF, 0x0247, 0x03A8}, {0x046E, 0x043F, 0x043F}, TX_PWR_DPA_SEL_DISALBE},    //-1dbm
    {-2,  {0x3FFF, 0x0247, 0x03A8}, {0x03F3, 0x03C9, 0x03C9}, TX_PWR_DPA_SEL_DISALBE},    //-2dbm
    {-3,  {0x3FFF, 0x0247, 0x03A8}, {0x0385, 0x0360, 0x0360}, TX_PWR_DPA_SEL_DISALBE},    //-3dbm
    {-4,  {0x3FFF, 0x0247, 0x03A8}, {0x0323, 0x0302, 0x0302}, TX_PWR_DPA_SEL_DISALBE},    //-4dbm
    {-5,  {0x3FFF, 0x0247, 0x03A8}, {0x02CC, 0x02AE, 0x02AE}, TX_PWR_DPA_SEL_DISALBE},    //-5dbm
    {-6,  {0x3FFF, 0x0247, 0x03A8}, {0x027E, 0x0263, 0x0263}, TX_PWR_DPA_SEL_DISALBE},    //-6dbm
    {-7,  {0x3FFF, 0x0247, 0x03A8}, {0x0239, 0x0221, 0x0221}, TX_PWR_DPA_SEL_DISALBE},    //-7dbm
    {-8,  {0x3FFF, 0x0247, 0x03A8}, {0x01FB, 0x01E6, 0x01E6}, TX_PWR_DPA_SEL_DISALBE},    //-8dbm
    {-9,  {0x3FFF, 0x0247, 0x03A8}, {0x01C4, 0x01B1, 0x01B1}, TX_PWR_DPA_SEL_DISALBE},    //-9dbm
    {-10, {0x3FFF, 0x0247, 0x03A8}, {0x0193, 0x0182, 0x0182}, TX_PWR_DPA_SEL_DISALBE},    //-10dbm
    {-11, {0x3FFF, 0x0247, 0x03A8}, {0x0167, 0x0158, 0x0158}, TX_PWR_DPA_SEL_DISALBE},    //-11dbm
    {-12, {0x3FFF, 0x0247, 0x03A8}, {0x0140, 0x0133, 0x0133}, TX_PWR_DPA_SEL_DISALBE},    //-12dbm
    {-13, {0x3FFF, 0x0247, 0x03A8}, {0x011D, 0x0112, 0x0112}, TX_PWR_DPA_SEL_DISALBE},    //-13dbm
    {-14, {0x3FFF, 0x0247, 0x03A8}, {0x00FE, 0x00F4, 0x00F4}, TX_PWR_DPA_SEL_DISALBE},    //-14dbm
    {-15, {0x3FFF, 0x0247, 0x03A8}, {0x00E2, 0x00D9, 0x00D9}, TX_PWR_DPA_SEL_DISALBE},    //-15dbm
    {-16, {0x3FFF, 0x0247, 0x03A8}, {0x00C9, 0x00C1, 0x00C1}, TX_PWR_DPA_SEL_DISALBE},    //-16dbm
    {-17, {0x3FFF, 0x0247, 0x03A8}, {0x00B3, 0x00AC, 0x00AC}, TX_PWR_DPA_SEL_DISALBE},    //-17dbm
    {-18, {0x3FFF, 0x0247, 0x03A8}, {0x00A0, 0x0099, 0x0099}, TX_PWR_DPA_SEL_DISALBE},    //-18dbm
    {-19, {0x3FFF, 0x0247, 0x03A8}, {0x008F, 0x0088, 0x0088}, TX_PWR_DPA_SEL_DISALBE},    //-19dbm
    {-20, {0x3FFF, 0x0247, 0x03A8}, {0x007F, 0x0079, 0x0079}, TX_PWR_DPA_SEL_DISALBE},    //-20dbm
};
static const struct TX_PWR_SELECT_ITEM tx_pwr_br_polar_select_t1[] =
{
    {14,  {0x3FFF, 0x0247, 0x03A8}, {0x019C, 0x019C, 0x0190}, TX_PWR_DPA_SEL_DISALBE},    //14dbm
    {13,  {0x3FFF, 0x0247, 0x03A8}, {0x016F, 0x016F, 0x0165}, TX_PWR_DPA_SEL_DISALBE},    //13dbm
    {12,  {0x3FFF, 0x0247, 0x03A8}, {0x0147, 0x0147, 0x013E}, TX_PWR_DPA_SEL_DISALBE},    //12dbm
    {11,  {0x3FFF, 0x0247, 0x03A8}, {0x0123, 0x0123, 0x011B}, TX_PWR_DPA_SEL_DISALBE},    //11dbm
    {10,  {0x3FFF, 0x0247, 0x03A8}, {0x0103, 0x0103, 0x00FC}, TX_PWR_DPA_SEL_DISALBE},    //10dbm
    {9,   {0x3FFF, 0x0247, 0x03A8}, {0x00E7, 0x00E7, 0x00E1}, TX_PWR_DPA_SEL_DISALBE},    //9dbm
    {8,   {0x3FFF, 0x0247, 0x03A8}, {0x00CE, 0x00CE, 0x00C9}, TX_PWR_DPA_SEL_DISALBE},    //8dbm
    {7,   {0x3FFF, 0x0247, 0x03A8}, {0x00B8, 0x00B8, 0x00B3}, TX_PWR_DPA_SEL_DISALBE},    //7dbm
    {6,   {0x3FFF, 0x0247, 0x03A8}, {0x00A4, 0x00A4, 0x00A0}, TX_PWR_DPA_SEL_DISALBE},    //6dbm
    {5,   {0x3FFF, 0x0247, 0x03A8}, {0x0092, 0x0092, 0x008F}, TX_PWR_DPA_SEL_DISALBE},    //5dbm
    {4,   {0x3FFF, 0x0247, 0x03A8}, {0x0082, 0x0082, 0x007F}, TX_PWR_DPA_SEL_DISALBE},    //4dbm
    {3,   {0x3FFF, 0x0247, 0x03A8}, {0x0074, 0x0074, 0x0071}, TX_PWR_DPA_SEL_DISALBE},    //3dbm
    {2,   {0x3FFF, 0x0247, 0x03A8}, {0x0067, 0x0067, 0x0065}, TX_PWR_DPA_SEL_DISALBE},    //2dbm
    {1,   {0x3FFF, 0x0247, 0x03A8}, {0x005C, 0x005C, 0x005A}, TX_PWR_DPA_SEL_DISALBE},    //1dbm
    {0,   {0x3FFF, 0x0247, 0x03A8}, {0x0052, 0x0052, 0x0050}, TX_PWR_DPA_SEL_DISALBE},    //0dbm
    {-1,  {0x3FFF, 0x0247, 0x03A8}, {0x0049, 0x0049, 0x0047}, TX_PWR_DPA_SEL_DISALBE},    //-1dbm
    {-2,  {0x3FFF, 0x0247, 0x03A8}, {0x0041, 0x0041, 0x003F}, TX_PWR_DPA_SEL_DISALBE},    //-2dbm
    {-3,  {0x3FFF, 0x0247, 0x03A8}, {0x003A, 0x003A, 0x0038}, TX_PWR_DPA_SEL_DISALBE},    //-3dbm
    {-4,  {0x3FFF, 0x0247, 0x03A8}, {0x0034, 0x0034, 0x0032}, TX_PWR_DPA_SEL_DISALBE},    //-4dbm
    {-5,  {0x3FFF, 0x0247, 0x03A8}, {0x002E, 0x002E, 0x002D}, TX_PWR_DPA_SEL_DISALBE},    //-5dbm
    {-6,  {0x3FFF, 0x0247, 0x03A8}, {0x0029, 0x0029, 0x0028}, TX_PWR_DPA_SEL_DISALBE},    //-6dbm
    {-7,  {0x3FFF, 0x0247, 0x03A8}, {0x0025, 0x0025, 0x0024}, TX_PWR_DPA_SEL_DISALBE},    //-7dbm
    {-8,  {0x3FFF, 0x0247, 0x03A8}, {0x0021, 0x0021, 0x0020}, TX_PWR_DPA_SEL_DISALBE},    //-8dbm
    {-9,  {0x3FFF, 0x0247, 0x03A8}, {0x001D, 0x001D, 0x001D}, TX_PWR_DPA_SEL_DISALBE},    //-9dbm
    {-10, {0x3FFF, 0x0247, 0x03A8}, {0x001A, 0x001A, 0x001A}, TX_PWR_DPA_SEL_DISALBE},    //-10dbm
    {-11, {0x3FFF, 0x0247, 0x03A8}, {0x0017, 0x0017, 0x0017}, TX_PWR_DPA_SEL_DISALBE},    //-11dbm
    {-12, {0x3FFF, 0x0247, 0x03A8}, {0x0014, 0x0014, 0x0014}, TX_PWR_DPA_SEL_DISALBE},    //-12dbm
    {-13, {0x3FFF, 0x0247, 0x03A8}, {0x0012, 0x0012, 0x0012}, TX_PWR_DPA_SEL_DISALBE},    //-13dbm
    {-14, {0x3FFF, 0x0247, 0x03A8}, {0x0010, 0x0010, 0x0010}, TX_PWR_DPA_SEL_DISALBE},    //-14dbm
    {-15, {0x3FFF, 0x0247, 0x03A8}, {0x000E, 0x000E, 0x000E}, TX_PWR_DPA_SEL_DISALBE},    //-15dbm
    {-16, {0x3FFF, 0x0247, 0x03A8}, {0x000C, 0x000C, 0x000C}, TX_PWR_DPA_SEL_DISALBE},    //-16dbm
    {-17, {0x3FFF, 0x0247, 0x03A8}, {0x000B, 0x000B, 0x000B}, TX_PWR_DPA_SEL_DISALBE},    //-17dbm
    {-18, {0x3FFF, 0x0247, 0x03A8}, {0x000A, 0x000A, 0x000A}, TX_PWR_DPA_SEL_DISALBE},    //-18dbm
    {-19, {0x3FFF, 0x0247, 0x03A8}, {0x0009, 0x0009, 0x0009}, TX_PWR_DPA_SEL_DISALBE},    //-19dbm
    {-20, {0x3FFF, 0x0247, 0x03A8}, {0x0008, 0x0008, 0x0008}, TX_PWR_DPA_SEL_DISALBE},    //-20dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_polar_select_t1[] =
{
    {11,  {0x3FFF, 0x0247, 0x03A8}, {0x019C, 0x019C, 0x0190}, TX_PWR_DPA_SEL_DISALBE},   //11dbm
    {10,  {0x3FFF, 0x0247, 0x03A8}, {0x016F, 0x016F, 0x0165}, TX_PWR_DPA_SEL_DISALBE},   //10dbm
    {9,   {0x3FFF, 0x0247, 0x03A8}, {0x0147, 0x0147, 0x013E}, TX_PWR_DPA_SEL_DISALBE},   //9dbm
    {8,   {0x3FFF, 0x0247, 0x03A8}, {0x0123, 0x0123, 0x011B}, TX_PWR_DPA_SEL_DISALBE},   //8dbm
    {7,   {0x3FFF, 0x0247, 0x03A8}, {0x0103, 0x0103, 0x00FC}, TX_PWR_DPA_SEL_DISALBE},   //7dbm
    {6,   {0x3FFF, 0x0247, 0x03A8}, {0x00E7, 0x00E7, 0x00E1}, TX_PWR_DPA_SEL_DISALBE},   //6dbm
    {5,   {0x3FFF, 0x0247, 0x03A8}, {0x00CE, 0x00CE, 0x00C9}, TX_PWR_DPA_SEL_DISALBE},   //5dbm
    {4,   {0x3FFF, 0x0247, 0x03A8}, {0x00B8, 0x00B8, 0x00B3}, TX_PWR_DPA_SEL_DISALBE},   //4dbm
    {3,   {0x3FFF, 0x0247, 0x03A8}, {0x00A4, 0x00A4, 0x00A0}, TX_PWR_DPA_SEL_DISALBE},   //3dbm
    {2,   {0x3FFF, 0x0247, 0x03A8}, {0x0092, 0x0092, 0x008F}, TX_PWR_DPA_SEL_DISALBE},   //2dbm
    {1,   {0x3FFF, 0x0247, 0x03A8}, {0x0082, 0x0082, 0x007F}, TX_PWR_DPA_SEL_DISALBE},   //1dbm
    {0,   {0x3FFF, 0x0247, 0x03A8}, {0x0074, 0x0074, 0x0071}, TX_PWR_DPA_SEL_DISALBE},   //0dbm
    {-1,  {0x3FFF, 0x0247, 0x03A8}, {0x0067, 0x0067, 0x0065}, TX_PWR_DPA_SEL_DISALBE},   //-1dbm
    {-2,  {0x3FFF, 0x0247, 0x03A8}, {0x005C, 0x005C, 0x005A}, TX_PWR_DPA_SEL_DISALBE},   //-2dbm
    {-3,  {0x3FFF, 0x0247, 0x03A8}, {0x0052, 0x0052, 0x0050}, TX_PWR_DPA_SEL_DISALBE},   //-3dbm
    {-4,  {0x3FFF, 0x0247, 0x03A8}, {0x0049, 0x0049, 0x0047}, TX_PWR_DPA_SEL_DISALBE},   //-4dbm
    {-5,  {0x3FFF, 0x0247, 0x03A8}, {0x0041, 0x0041, 0x003F}, TX_PWR_DPA_SEL_DISALBE},   //-5dbm
    {-6,  {0x3FFF, 0x0247, 0x03A8}, {0x003A, 0x003A, 0x0038}, TX_PWR_DPA_SEL_DISALBE},   //-6dbm
    {-7,  {0x3FFF, 0x0247, 0x03A8}, {0x0034, 0x0034, 0x0032}, TX_PWR_DPA_SEL_DISALBE},   //-7dbm
    {-8,  {0x3FFF, 0x0247, 0x03A8}, {0x002E, 0x002E, 0x002D}, TX_PWR_DPA_SEL_DISALBE},   //-8dbm
    {-9,  {0x3FFF, 0x0247, 0x03A8}, {0x0029, 0x0029, 0x0028}, TX_PWR_DPA_SEL_DISALBE},   //-9dbm
    {-10, {0x3FFF, 0x0247, 0x03A8}, {0x0025, 0x0025, 0x0024}, TX_PWR_DPA_SEL_DISALBE},   //-10dbm
    {-11, {0x3FFF, 0x0247, 0x03A8}, {0x0021, 0x0021, 0x0020}, TX_PWR_DPA_SEL_DISALBE},   //-11dbm
    {-12, {0x3FFF, 0x0247, 0x03A8}, {0x001D, 0x001D, 0x001D}, TX_PWR_DPA_SEL_DISALBE},   //-12dbm
    {-13, {0x3FFF, 0x0247, 0x03A8}, {0x001A, 0x001A, 0x001A}, TX_PWR_DPA_SEL_DISALBE},   //-13dbm
    {-14, {0x3FFF, 0x0247, 0x03A8}, {0x0017, 0x0017, 0x0017}, TX_PWR_DPA_SEL_DISALBE},   //-14dbm
    {-15, {0x3FFF, 0x0247, 0x03A8}, {0x0014, 0x0014, 0x0014}, TX_PWR_DPA_SEL_DISALBE},   //-15dbm
    {-16, {0x3FFF, 0x0247, 0x03A8}, {0x0012, 0x0012, 0x0012}, TX_PWR_DPA_SEL_DISALBE},   //-16dbm
    {-17, {0x3FFF, 0x0247, 0x03A8}, {0x0010, 0x0010, 0x0010}, TX_PWR_DPA_SEL_DISALBE},   //-17dbm
    {-18, {0x3FFF, 0x0247, 0x03A8}, {0x000E, 0x000E, 0x000E}, TX_PWR_DPA_SEL_DISALBE},   //-18dbm
    {-19, {0x3FFF, 0x0247, 0x03A8}, {0x000C, 0x000C, 0x000C}, TX_PWR_DPA_SEL_DISALBE},   //-19dbm
    {-20, {0x3FFF, 0x0247, 0x03A8}, {0x000B, 0x000B, 0x000B}, TX_PWR_DPA_SEL_DISALBE},   //-20dbm
};

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x000F, 0x1000, 0},
    {0x0015, 0x0C00, 0},
    {0x0016, 0x0151, 0},
    {0x0019, 0x00FC, 0},
    {0x001B, 0x4000, 0},
    {0x0023, 0x00B0, 0},
    {0x0027, 0x8A08, 0},
    {0x0028, 0x0044, 0},
    {0x002B, 0x2200, 0},
    {0x008D, 0x2435, 0},
    {0x0091, 0x0038, 0},
    {0x0095, 0x4000, 0},
    {0x0097, 0x0069, 0},
    {0x0099, 0x0030, 0},
    {0x009A, 0x048C, 0},
    {0x009C, 0x0039, 0},
    {0x009D, 0x0004, 0},
    {0x009E, 0x7405, 0},
    {0x009F, 0xC701, 0},
    {0x00A1, 0x7F74, 0},
    {0x00A3, 0x0B22, 0},
    {0x00A4, 0x800F, 0},
    {0x00A5, 0xE000, 0},
    {0x00A6, 0x0300, 0},
    {0x00BD, 0x1102, 0},
    {0x00C0, 0x2000, 0},
    {0x00C2, 0x0036, 0},
    {0x00CF, 0x0000, 0},
    {0x00D2, 0x01B0, 0},
    {0x00D3, 0x8126, 0},
    {0x00D4, 0x8000, 0},
    {0x0104, 0x0115, 0},
    {0x0105, 0x0000, 0},
    {0x011E, 0x0100, 0},
    {0x0120, 0x0010, 0},
    {0x0121, 0x0403, 0},
    {0x0123, 0x0000, 0},
#ifdef __AFH_ASSESS__
    {0x0160, 0x0018, 0},
#endif
    {0x018A, 0x000F, 0},
    {0x018B, 0x0000, 0},
    {0x018C, 0x0840, 0},
    {0x01B6, 0x03F0, 0},
    {0x01B8, 0x0F00, 0},
    {0x01BA, 0x0001, 0},
    {0x01BB, 0x0078, 0},
    {0x01BC, 0x0500, 0},
    {0x01C1, 0xD138, 0},
    {0x01C2, 0x060A, 0},
    {0x01C5, 0x0620, 0},
    {0x01C6, 0x0410, 0},
    {0x01C7, 0x0410, 0},
    {0x01C8, 0x0108, 0},
    {0x01C9, 0xC197, 0},
    {0x01CA, 0x0222, 0},
    {0x01CC, 0x0060, 0},
    {0x1007, 0x0140, 0},
    {0x1009, 0x0008, 0},
    {0x100A, 0x0003, 0},
    {0x1038, 0xC000, 0},
    {0x103B, 0x4020, 0},
    {0x103D, 0x1000, 0},
    {0x1042, 0x6BFF, 0},
    {0x104D, 0x57FF, 0},
    {0x1050, 0x0F41, 0},
    {0x1064, 0x2D6B, 0},
    {0x1065, 0x816B, 0},
    {0x106B, 0x3AE7, 0},
    {0x106D, 0x9E10, 0},
    {0x106E, 0x8147, 0},
    {0x1072, 0x0C04, 0},
    {0x1074, 0x3200, 0},
    {0x1075, 0x400F, 0},
    {0x1078, 0x1110, 0},
    {0x118A, 0x4000, 0},
    {0x118D, 0x1008, 0},
    {0x1220, 0x00F0, 0},
    {0x1233, 0x5884, 0},
    {0x1234, 0x536A, 0},
    {0x1235, 0x0190, 0},
    {0x1238, 0x1006, 0},
    {0x123A, 0x0008, 0},
    {0x123B, 0x0008, 0},
    {0x123C, 0x0008, 0},
    {0x122F, 0x09E8, 0},
    {0x1240, 0x0007, 0},
    {0x1244, 0x4FF4, 0},
    {0x125E, 0x01FF, 0},
    {0x1250, 0x0888, 0},
    {0x1251, 0x1111, 0},
    {0x1252, 0x1111, 0},
    {0x1253, 0x0000, 0},
    {0x1254, 0x1CC4, 0},
    {0x1255, 0x0731, 0},
    {0x1256, 0x0731, 0},
    {0x1257, 0xC731, 0},
    {0x1258, 0x3620, 0},
    {0x1259, 0x1CE5, 0},
    {0x125A, 0x0020, 0},
    {0x125D, 0xFFFF, 0},
    {0x125E, 0x01FF, 0},
    {0x200A, 0x0D74, 0},
    {0x209C, 0x0034, 0},
    {0x20BA, 0x0818, 0},
    {0x20C2, 0x0029, 0},

    // SW AGC
    // gain 0
    {0x0041, 0x018D, 0},
    {0x0039, 0x9017, 0},
    {0x012C, 0x6644, 0},
    {0x019E, 0x9483, 0},
    {0x10D0, 0x3600, 0},
    {0x11D0, 0x602D, 0},

    // gain1
    {0x0042, 0x01E1, 0},
    {0x003A, 0x7017, 0},
    {0x012D, 0x6254, 0},
    {0x019F, 0x9483, 0},
    {0x10D1, 0x3600, 0},
    {0x11D1, 0x6040, 0},

    // gain 2
    {0x0043, 0x00A1, 0},
    {0x003B, 0x7017, 0},
    {0x012E, 0x6254, 0},
    {0x01A0, 0x9483, 0},
    {0x10D2, 0x3600, 0},
    {0x11D2, 0x6040, 0},

    // gain 3
    {0x0044, 0x0AA1, 0},
    {0x003C, 0x7017, 0},
    {0x012F, 0x6254, 0},
    {0x01A1, 0x9483, 0},
    {0x10D3, 0x3600, 0},
    {0x11D3, 0x6040, 0},

    // gain 4
    {0x0045, 0x00A1, 0},
    {0x003D, 0x7016, 0},
    {0x0130, 0x6254, 0},
    {0x01A2, 0x9483, 0},
    {0x10D4, 0x3640, 0},
    {0x11D4, 0x6040, 0},

    // gain 5
    {0x0046, 0x0AA1, 0},
    {0x003E, 0x7016, 0},
    {0x0131, 0x6254, 0},
    {0x01A3, 0x9483, 0},
    {0x10D5, 0x3640, 0},
    {0x11D5, 0x6040, 0},

    // gain6
    {0x0047, 0x1EA1, 0},
    {0x003F, 0x7016, 0},
    {0x0132, 0x6254, 0},
    {0x01A4, 0x9483, 0},
    {0x10D6, 0x3640, 0},
    {0x11D6, 0x6040, 0},

    // gain 7
    {0x0048, 0x1EA1, 0},
    {0x0040, 0x7016, 0},
    {0x0133, 0x61D4, 0},
    {0x01A5, 0x9483, 0},
    {0x10D7, 0x3640, 0},
    {0x11D7, 0x6080, 0},

    // 2m
    {0x10C8, 0x002D, 0},
    {0x10C9, 0x0040, 0},
    {0x10CA, 0x0040, 0},
    {0x10CB, 0x0040, 0},
    {0x10CC, 0x0040, 0},
    {0x10CD, 0x0040, 0},
    {0x10CE, 0x0040, 0},
    {0x10CF, 0x0080, 0},
    {0x0124, 0x0DA5, 0},
    {0x0125, 0x0DA5, 0},
    {0x0126, 0x0DA5, 0},
    {0x0127, 0x0DA5, 0},
    {0x0148, 0x0DA5, 0},
    {0x0149, 0x0DA5, 0},
    {0x014A, 0x0DA5, 0},
    {0x014B, 0x0DA5, 0},
};

// version A&B&C
const uint16_t rf_init_tbl_1_t0[][3] =
{
#ifdef BT_RF_VCO_WORKROUND_AHB
    {0x1070, 0x0018, 0},
    {0x01B7, 0xE88F, 0},
    {0x118A, 0x4040, 0},
    {0x015C, 0x0180, 0},
#endif
    {0x0106, 0x0014, 0},    // for vana 1.1V
    {0x106B, 0x3A83, 0},
};

// version D
const uint16_t rf_init_tbl_1_t1[][3] =
{
    {0x0106, 0x000C, 0},    // for vana 1.0V
    {0x01B7, 0x808F, 0},
    {0x0096, 0x0012, 0},
    {0x015C, 0x0000, 0},
    {0x106B, 0x3A87, 0},
    {0x1070, 0x0008, 0},
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
    // HW AGC
    // gain 0
    {0x021D, 0x018D, 0},
    {0x021E, 0x9017, 0},
    {0x021F, 0x6644, 0},
    {0x02A9, 0x9483, 0},
    {0x02AA, 0x3600, 0},
    {0x02E0, 0x602D, 0},

    // gain 1
    {0x0220, 0x01E1, 0},
    {0x0221, 0x7017, 0},
    {0x0222, 0x6254, 0},
    {0x02AB, 0x9483, 0},
    {0x02AC, 0x3600, 0},
    {0x02E1, 0x6040, 0},

    // gain 2
    {0x0223, 0x00A1, 0},
    {0x0224, 0x7017, 0},
    {0x0225, 0x6254, 0},
    {0x02AD, 0x9483, 0},
    {0x02AE, 0x3600, 0},
    {0x02E2, 0x6040, 0},

    // gain 3
    {0x0226, 0x0AA1, 0},
    {0x0227, 0x7017, 0},
    {0x0228, 0x6254, 0},
    {0x02AF, 0x9483, 0},
    {0x02B0, 0x3600, 0},
    {0x02E3, 0x6040, 0},

    // gain 4
    {0x0229, 0x00A1, 0},
    {0x022A, 0x7016, 0},
    {0x022B, 0x6254, 0},
    {0x02B1, 0x9483, 0},
    {0x02B2, 0x3640, 0},
    {0x02E4, 0x6040, 0},

    // gain 5
    {0x022C, 0x0AA1, 0},
    {0x022D, 0x7016, 0},
    {0x022E, 0x6254, 0},
    {0x02B3, 0x9483, 0},
    {0x02B4, 0x3640, 0},
    {0x02E5, 0x6040, 0},

    // gain6
    {0x022F, 0x1EA1, 0},
    {0x0230, 0x7016, 0},
    {0x0231, 0x6254, 0},
    {0x02B5, 0x9483, 0},
    {0x02B6, 0x3640, 0},
    {0x02E6, 0x6040, 0},

    // gain 7
    {0x0232, 0x1EA1, 0},
    {0x0233, 0x7016, 0},
    {0x0234, 0x61D4, 0},
    {0x02B7, 0x9483, 0},
    {0x02B8, 0x3640, 0},
    {0x02E7, 0x6080, 0},

    // jump point
    {0x0239, 0xABA4, 0},
    {0x023A, 0xB8B2, 0},
    {0x023B, 0xC3BE, 0},
    {0x023C, 0x00C6, 0},

    // gain offset
    {0x0235, 0x2D3B, 0},
    {0x0236, 0x2128, 0},
    {0x0237, 0x141B, 0},
    {0x0238, 0x090F, 0},

    // jump point offset
    {0x021A, 0x0009, 0},

    // gain table sel
    {0x0218, 0x0000, 0},

    // [1702 hwagc nhdt 2m4m]
    // HW AGC
    // gain 0
    {0x023D, 0x018D, 0},
    {0x023E, 0x9017, 0},
    {0x023F, 0x6644, 0},
    {0x02B9, 0x9483, 0},
    {0x02BA, 0x2300, 0},
    {0x02E8, 0x600C, 0},

    // gain 1
    {0x0240, 0x01E1, 0},
    {0x0241, 0x7017, 0},
    {0x0242, 0x6254, 0},
    {0x02BB, 0x9483, 0},
    {0x02BC, 0x2300, 0},
    {0x02E9, 0x6011, 0},

    // gain 2
    {0x0243, 0x00A1, 0},
    {0x0244, 0x7017, 0},
    {0x0245, 0x6254, 0},
    {0x02BD, 0x9483, 0},
    {0x02BE, 0x2300, 0},
    {0x02EA, 0x6011, 0},

    // gain 3
    {0x0246, 0x0AA1, 0},
    {0x0247, 0x7017, 0},
    {0x0248, 0x6254, 0},
    {0x02BF, 0x9483, 0},
    {0x02C0, 0x2300, 0},
    {0x02EB, 0x6011, 0},

    // gain 4
    {0x0249, 0x00A1, 0},
    {0x024A, 0x7016, 0},
    {0x024B, 0x6254, 0},
    {0x02C1, 0x9483, 0},
    {0x02C2, 0x2340, 0},
    {0x02EC, 0x6011, 0},

    // gain 5
    {0x024C, 0x0AA1, 0},
    {0x024D, 0x7016, 0},
    {0x024E, 0x6254, 0},
    {0x02C3, 0x9483, 0},
    {0x02C4, 0x2340, 0},
    {0x02ED, 0x6011, 0},

    // gain 6
    {0x024F, 0x1EA1, 0},
    {0x0250, 0x7016, 0},
    {0x0251, 0x6254, 0},
    {0x02C5, 0x9483, 0},
    {0x02C6, 0x2340, 0},
    {0x02EE, 0x6011, 0},

    // gain 7
    {0x0252, 0x1EA1, 0},
    {0x0253, 0x7016, 0},
    {0x0254, 0x61D4, 0},
    {0x02C7, 0x9483, 0},
    {0x02C8, 0x2340, 0},
    {0x02EF, 0x6022, 0},

    // jump point
    {0x0259, 0xABA4, 0},
    {0x025A, 0xB8B2, 0},
    {0x025B, 0xC3BE, 0},
    {0x025C, 0x00C6, 0},

    // gain offset
    {0x0255, 0x2D3B, 0},
    {0x0256, 0x2128, 0},
    {0x0257, 0x141B, 0},
    {0x0258, 0x090F, 0},

    // gain table sel
    {0x02DC, 0x1555, 0},

    // jp offset
    {0x028F, 0x0408, 0}, // jp ofst br1m bw2m/4m
    {0x0290, 0x0408, 0}, // jp ofst edr2m bw2m/4m
    {0x0291, 0x0E12, 0}, // jp ofst edr3m bw2m/4m

    // hwagc_ctrl
    {0x0209, 0x8155, 0},
    {0x020B, 0x02A0, 0},
    {0x020F, 0x0006, 0},
    {0x0210, 0x0258, 0},
    {0x0211, 0x0108, 0},
    {0x0215, 0x7F7F, 0},
    {0x0216, 0x7F7F, 0},
    {0x0217, 0x4C01, 0},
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
    {0x0292, 0x7F08, 0},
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
    {0x02DD, 0x5000, 0},
    {0x02DF, 0x0005, 0},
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

SRAM_TEXT_LOC
static void  bt_drv_rf_set_xtal_fcap_real(int current_val)
{
    uint16_t val;

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val = (val & ~XTAL_FCAP_NORMAL_MASK) |
          ((current_val << XTAL_FCAP_NORMAL_SHIFT) & XTAL_FCAP_NORMAL_MASK);
    btdrv_write_rf_reg(RF_REG_XTAL_FCAP, val);
}

SRAM_TEXT_LOC
void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    uint16_t val = 0;

    // MDLL open-loop
    // reg_xtal_dll_lpf_precharge_dr=1
    // reg_xtal_dll_lpf_precharge=1
    BTRF_REG_SET_FIELD(0x20BB, 0x3, 14, 0x3);
    // reg_xtal_dll_pfd_rstb_dr=1
    // reg_xtal_dll_pfd_rstb=0
    BTRF_REG_SET_FIELD(0x20BC, 0x3, 1, 0x2);

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val &= XTAL_FCAP_NORMAL_MASK;
    bt_drv_rf_set_xtal_fcap(val, fcap, XTAL_FCAP_MAX_STEP, bt_drv_rf_set_xtal_fcap_real);
    xtal_fcap = fcap;
    init_xtal_fcap = xtal_fcap;

    // Wait 2ms before MDLL close-loop
    btdrv_delay(2);

    // MDLL close-loop
    // reg_xtal_dll_pfd_rstb_dr=0
    // reg_xtal_dll_pfd_rstb=0
    BTRF_REG_SET_FIELD(0x20BC, 0x3, 1, 0x0);
    // reg_xtal_dll_lpf_precharge_dr=0
    // reg_xtal_dll_lpf_precharge=0
    BTRF_REG_SET_FIELD(0x20BB, 0x3, 14, 0x0);

    btdrv_delay(1);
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
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_0DBM;//in dbm

    if (two_point_mode_flag) {
        btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    } else {
        btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_11DBM;//in dbm
    }
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_N1DBM;//in dbm

    btdrv_rf_customer_config.edr_tx_idx3_pwr = TX_PWR_11DBM;//in dbm
    btdrv_rf_customer_config.edr_tx_idx2_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.edr_tx_idx1_pwr = TX_PWR_1DBM;//in dbm
    btdrv_rf_customer_config.edr_tx_idx0_pwr = TX_PWR_N4DBM;//in dbm

    if (two_point_mode_flag) {
        btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    } else {
        btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_11DBM;//in dbm
    }
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_N1DBM;//in dbm
    //init BT convert table
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.bt_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.bt_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.bt_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.bt_tx_idx4_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.bt_tx_idx5_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.bt_tx_idx6_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.bt_tx_idx7_pwr;
    //init BLE convert table
    btdrv_ble_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr;
    btdrv_ble_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_ble_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_ble_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_ble_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_ble_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_ble_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_ble_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_max_pwr;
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

    if (metal_id == HAL_CHIP_METAL_ID_0) {
        tx_pwr_2point_select = tx_pwr_2point_select_t0;
        tbl_size = sizeof(tx_pwr_2point_select_t0) / sizeof(tx_pwr_2point_select_t0[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_1) {
        tx_pwr_2point_select = tx_pwr_2point_select_t1;
        tbl_size = sizeof(tx_pwr_2point_select_t1) / sizeof(tx_pwr_2point_select_t1[0]);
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

    if (metal_id == HAL_CHIP_METAL_ID_0) {
        ASSERT(0, "metal id 0 cant use br polar mode");
    } else if (metal_id >= HAL_CHIP_METAL_ID_1) {
        tx_pwr_br_polar_select = tx_pwr_br_polar_select_t1;
        tbl_size = sizeof(tx_pwr_br_polar_select_t1) / sizeof(tx_pwr_br_polar_select_t1[0]);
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

    if (metal_id == HAL_CHIP_METAL_ID_0) {
        tx_pwr_polar_select = tx_pwr_polar_select_t0;
        tbl_size = sizeof(tx_pwr_polar_select_t0) / sizeof(tx_pwr_polar_select_t0[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_1) {
        tx_pwr_polar_select = tx_pwr_polar_select_t1;
        tbl_size = sizeof(tx_pwr_polar_select_t1) / sizeof(tx_pwr_polar_select_t1[0]);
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

void bt_drv_rf_edr_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    // polar only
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

#ifdef REDUCE_EDGE_CHL_TXPWR
static void bt_drv_enable_edge_chl_txpwr_tbl(bool enable, uint16_t high_chl, uint16_t low_chl)
{
    if (enable) {
#ifdef BT_TWO_POINT_MODE
        BTRF_REG_SET_FIELD(0x1109, 1, 14, 1);             // enable edge chl txpwr tbl
        BTRF_REG_SET_FIELD(0x1109, 0x7F, 0, low_chl);     // low chl
        BTRF_REG_SET_FIELD(0x1109, 0x7F, 7, high_chl);    // high chl
#endif
        besmdm_reg_sptst_flag_en_setf(0x1);
        besmdm_reg_sptst_chan_num_low_setf(low_chl);
        besmdm_reg_sptst_chan_num_high_setf(high_chl);
    } else {
#ifdef BT_TWO_POINT_MODE
        BTRF_REG_SET_FIELD(0x1109, 1, 14, 0);     // disable edge chl txpwr tbl
#endif
        besmdm_reg_sptst_flag_en_setf(0x0);
    }
}

#ifdef BT_TWO_POINT_MODE
// two point
static void bt_drv_rf_bt_edge_chl_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;

    int nRet = 0;

    nRet = rf_2point_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    BTRF_REG_SET_FIELD((REG_AM_RAMP_TARGET_GAIN0_EDGE_CHL + idx), 0x1FFF, 0, diggain_tbl.dig_gain_low);

    BT_DRV_TRACE(2, "BT:EDGE CHL TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}

static void bt_drv_rf_ble_edge_chl_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;

    int nRet = 0;

    nRet = rf_2point_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    BTRF_REG_SET_FIELD((REG_BLE_AM_RAMP_TARGET_GAIN0_EDGE_CHL + idx), 0x1FFF, 0, diggain_tbl.dig_gain_low);

    BT_DRV_TRACE(2, "BLE:EDGE CHL TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}
#endif
//polar
static void bt_drv_rf_edr_edge_chl_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_RF_GIAN_TBL rfgain_tbl;
    struct TX_DIG_GIAN_TBL diggain_tbl;

    uint32_t tx_dig_gain_addr = 0;
    uint32_t tx_dig_gain_offset = 0;

    int nRet = 0;

    nRet = rf_polar_reg_txpwr_val_get(val_in_dbm, &rfgain_tbl, &diggain_tbl, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    tx_dig_gain_addr = BESMDM_REG_DIG_GAIN_POLAR_EDGE_CHL_0_ADDR + idx/3*4;
    tx_dig_gain_offset = idx%3*10;

    BTDIGITAL_REG_SET_FIELD(tx_dig_gain_addr, 0x3FF, tx_dig_gain_offset, diggain_tbl.dig_gain_low);

    BT_DRV_TRACE(2, "EDR:EDGE CHL TX pwr idx:%d in:%d dbm]", idx, val_in_dbm);
}
#endif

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
#ifdef REDUCE_EDGE_CHL_TXPWR
#define EDGE_CHL_REDUCE_PWR     2
#define EDGE_CHL_REDUCE_TXPWR_HIGH_CHL  78 + 1
#define EDGE_CHL_REDUCE_TXPWR_LOW_CHL  0 + 3
        bt_drv_enable_edge_chl_txpwr_tbl(true, EDGE_CHL_REDUCE_TXPWR_HIGH_CHL, EDGE_CHL_REDUCE_TXPWR_LOW_CHL);

#ifdef BT_TWO_POINT_MODE
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_bt_edge_chl_txpwr_set(TX_PWR_IDX_PAGE, cfg.bt_tx_page_pwr - EDGE_CHL_REDUCE_PWR);

        bt_drv_rf_ble_edge_chl_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_ble_edge_chl_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_ble_edge_chl_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_ble_edge_chl_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr - EDGE_CHL_REDUCE_PWR);
#endif
        bt_drv_rf_edr_edge_chl_txpwr_set(TX_PWR_IDX_0, cfg.edr_tx_idx0_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_edr_edge_chl_txpwr_set(TX_PWR_IDX_1, cfg.edr_tx_idx1_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_edr_edge_chl_txpwr_set(TX_PWR_IDX_2, cfg.edr_tx_idx2_pwr - EDGE_CHL_REDUCE_PWR);
        bt_drv_rf_edr_edge_chl_txpwr_set(TX_PWR_IDX_3, cfg.edr_tx_idx3_pwr - EDGE_CHL_REDUCE_PWR);
#endif
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

SRAM_TEXT_LOC
void bt_drv_rf_init_xtal_fcap(void)
{
    unsigned int xtal_fcap_temp = DEFAULT_XTAL_FCAP;
    POSSIBLY_UNUSED uint16_t freq_offset;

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
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();
    bool two_point_mode_flag = true;

    two_point_mode_flag = btdrv_get_two_point_mode_flag();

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

    if (metal_id == HAL_CHIP_METAL_ID_0) {
        rf_init_tbl_p = &rf_init_tbl_1_t0[0];
        tbl_size = sizeof(rf_init_tbl_1_t0) / sizeof(rf_init_tbl_1_t0[0]);
    } else if (metal_id >= HAL_CHIP_METAL_ID_1) {
        rf_init_tbl_p = &rf_init_tbl_1_t1[0];
        tbl_size = sizeof(rf_init_tbl_1_t1) / sizeof(rf_init_tbl_1_t1[0]);
    }
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);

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
    // Two point pmu init
    if (two_point_mode_flag) {
        pmu_bt_tx2p_init();
    }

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

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(RF_REG_SYNC_AGC,&val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<2);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<2);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC,val);
}

#ifdef __HW_AGC__
void bt_drv_rf_high_efficency_rx_gain_ctrl(bool rx_idx)
{
#ifdef HIGH_EFFICIENCY_RX_IDX_CTRL
    if(rx_idx)
    {
    }
    else
    {
    }
#endif
}
#endif
