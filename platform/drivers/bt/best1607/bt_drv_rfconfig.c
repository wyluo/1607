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
#include "bt_drv_1607_internal.h"
#include "bt_drv_1607_config.h"
#ifdef WIFI_BT_COEX_SUPPORT
#include "wifi_drv_cali_freq_offset.h"
#endif
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)
#define XTAL_FCAP_MAX_STEP                      (0x40)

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
};

struct TX_GIAN_TBL
{
    uint16_t tx_gain_gain0;
    uint16_t tx_gain_gain1;
    uint16_t tx_gain_gain2;
    uint16_t tx_gain_gain3;
};

struct TX_DIG_GIAN_TBL
{
    uint16_t tx_dig_gain_idx0;
    uint16_t tx_dig_gain_idx1;
    uint16_t tx_dig_gain_idx2;
    uint16_t tx_dig_gain_idx3;
    uint16_t tx_dig_gain_idx4;
    uint16_t tx_dig_gain_idx5;
    uint16_t tx_dig_gain_idx6;
    uint16_t tx_dig_gain_idx7;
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

#define TX_PWR_DPD_ENABLE               (1 << 3)
#define TX_PWR_DPD_DISABLE              (0 << 3)

static const struct TX_GIAN_TBL_ADDR bt_tx_gain_addr[] =
{
    {0x11B8, 0x11C0, 0x11C8, 0x11D0},
    {0x11B9, 0x11C1, 0x11C9, 0x11D1},
    {0x11BA, 0x11C2, 0x11CA, 0x11D2},
    {0x11BB, 0x11C3, 0x11CB, 0x11D3},
    {0x11BC, 0x11C4, 0x11CC, 0x11D4},
    {0x11BD, 0x11C5, 0x11CD, 0x11D5},
    {0x11BE, 0x11C6, 0x11CE, 0x11D6},
    {0x11BF, 0x11C7, 0x11CF, 0x11D7},
};

static const struct TX_GIAN_TBL_ADDR ble_tx_gain_addr[] =
{
    {0x1190, 0x1198, 0x11A0, 0x11A8},
    {0x1191, 0x1199, 0x11A1, 0x11A9},
    {0x1192, 0x119A, 0x11A2, 0x11AA},
    {0x1193, 0x119B, 0x11A3, 0x11AB},
    {0x1194, 0x119C, 0x11A4, 0x11AC},
    {0x1195, 0x119D, 0x11A5, 0x11AD},
    {0x1196, 0x119E, 0x11A6, 0x11AE},
    {0x1197, 0x119F, 0x11A7, 0x11AF},
};

#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {6,   {0x51A5, 0x2CBC, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 6dbm
    {5,   {0x5205, 0x2CBC, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 5dbm
    {4,   {0x5205, 0x2CB3, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 4dbm
    {3,   {0x5205, 0x2CAB, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 3dbm
    {2,   {0x3105, 0x2CBB, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 2dbm
    {1,   {0x3105, 0x2CB4, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA))},    // 1dbm
    {0,   {0x3105, 0x4CBB, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // 0 dbm
    {-1 , {0x3105, 0x4CB3, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -1 dbm
    {-2 , {0x3105, 0x4CAC, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -2 dbm
    {-3 , {0x3105, 0x4CA7, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -3 dbm
    {-4 , {0x3105, 0x4CA2, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -4 dbm
    {-5 , {0x3105, 0x4C9F, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -5 dbm
    {-6 , {0x3105, 0x4C9B, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -6 dbm
    {-7 , {0x3105, 0x4C98, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -7 dbm
    {-8 , {0x3105, 0x4C95, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -8 dbm
    {-9 , {0x3105, 0x4C92, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -9 dbm
    {-10, {0x3105, 0x4C90, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -10dbm
    {-11, {0x3105, 0x4C8E, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -11dbm
    {-12, {0x30A5, 0x4C8A, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -12dbm
    {-13, {0x30A5, 0x4C89, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -13dbm
    {-14, {0x30A5, 0x4C88, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -14dbm
    {-15, {0x30A5, 0x4C87, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -15dbm
    {-16, {0x30E5, 0x4C87, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -16dbm
    {-17, {0x30E5, 0x4C86, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -17dbm
    {-18, {0x30C5, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -18dbm
    {-19, {0x3115, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -19dbm
    {-20, {0x317D, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -20dbm
    {-21, {0x3145, 0x4C84, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -21dbm
    {-22, {0x30E5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -22dbm
    {-23, {0x3145, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -23dbm
    {-24, {0x31A5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -24dbm
    {-25, {0x3225, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -25dbm
    {-26, {0x32A5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -26dbm
    {-27, {0x3335, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -27dbm
    {-28, {0x3445, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -28dbm
    {-29, {0x34C5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -29dbm
    {-30, {0x3585, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -30dbm
    {-31, {0x3675, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},    // -31dbm
};
#else
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {15,  {0x30A5, 0x4C87, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //15dbm
    {15,  {0x30E5, 0x4C87, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //15dbm
    {14,  {0x30E5, 0x4C86, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //14dbm
    {13,  {0x30C5, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //13dbm
    {12,  {0x3115, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //12dbm
    {11,  {0x317D, 0x4C85, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //11dbm
    {10,  {0x3145, 0x4C84, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //10dbm
    {9,   {0x30E5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //9dbm
    {8,   {0x3145, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //8dbm
    {7,   {0x31A5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //7dbm
    {6,   {0x3225, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //6dbm
    {5,   {0x32A5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //5dbm
    {4,   {0x3335, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //4dbm
    {3,   {0x3445, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //3dbm
    {2,   {0x34C5, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //2dbm
    {1,   {0x3585, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //1dbm
    {0,   {0x3675, 0x4C83, 0x3ED0, 0x5410}, ((TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA))},   //0dbm
};
#endif /*EXT_FEM_CTRL*/

static const struct TX_DIG_GIAN_TBL tx_dig_gain[] =
{
    //idx0,  idx1,  idx2,  idx3,  idx4,  idx5,  idx6,  idx7
    {0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200},   // chl 0-10
    {0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA},   // chl 11-23
    {0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8},   // chl 24-36
    {0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3},   // chl 37-49
    {0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD},   // chl 50-62
    {0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3},   // chl 63-78
};

static const struct TX_GIAN_TBL_ADDR bt_tx_5g_gain_addr[15][8] =
{
    // chl 0-24  5151M-5199M
    {
        {0x11DA, 0x1252, 0x12CA, 0x1342},
        {0x11DB, 0x1253, 0x12CB, 0x1343},
        {0x11DC, 0x1254, 0x12CC, 0x1344},
        {0x11DD, 0x1255, 0x12CD, 0x1345},
        {0x11DE, 0x1256, 0x12CE, 0x1346},
        {0x11DF, 0x1257, 0x12CF, 0x1347},
        {0x11E0, 0x1258, 0x12D0, 0x1348},
        {0x11E1, 0x1259, 0x12D1, 0x1349},
    },
    // chl 25-49  5021M-5249M
    {
        {0x120A, 0x1282, 0x12FA, 0x1372},
        {0x120B, 0x1283, 0x12FB, 0x1373},
        {0x120C, 0x1284, 0x12FC, 0x1374},
        {0x120D, 0x1285, 0x12FD, 0x1375},
        {0x120E, 0x1286, 0x12FE, 0x1376},
        {0x120F, 0x1287, 0x12FF, 0x1377},
        {0x1210, 0x1288, 0x1300, 0x1378},
        {0x1211, 0x1289, 0x1301, 0x1379},
    },
    // chl 50-74  5726M-5774M
    {
        {0x1212, 0x128A, 0x1302, 0x137A},
        {0x1213, 0x128B, 0x1303, 0x137B},
        {0x1214, 0x128C, 0x1304, 0x137C},
        {0x1215, 0x128D, 0x1305, 0x137D},
        {0x1216, 0x128E, 0x1306, 0x137E},
        {0x1217, 0x128F, 0x1307, 0x137F},
        {0x1218, 0x1290, 0x1308, 0x1380},
        {0x1219, 0x1291, 0x1309, 0x1381},
    },
    // chl 75-99  5776M-5824M
    {
        {0x121A, 0x1292, 0x130A, 0x1382},
        {0x121B, 0x1293, 0x130B, 0x1383},
        {0x121C, 0x1294, 0x130C, 0x1384},
        {0x121D, 0x1295, 0x130D, 0x1385},
        {0x121E, 0x1296, 0x130E, 0x1386},
        {0x121F, 0x1297, 0x130F, 0x1387},
        {0x1220, 0x1298, 0x1310, 0x1388},
        {0x1221, 0x1299, 0x1311, 0x1389},
    },
    // chl 100-124  5826M-5874M
    {
        {0x1222, 0x129A, 0x1312, 0x138A},
        {0x1223, 0x129B, 0x1313, 0x138B},
        {0x1224, 0x129C, 0x1314, 0x138C},
        {0x1225, 0x129D, 0x1315, 0x138D},
        {0x1226, 0x129E, 0x1316, 0x138E},
        {0x1227, 0x129F, 0x1317, 0x138F},
        {0x1228, 0x12A0, 0x1318, 0x1390},
        {0x1229, 0x12A1, 0x1319, 0x1391},
    },
    // chl 125-149  5926M-5974M
    {
        {0x122A, 0x12A2, 0x131A, 0x1392},
        {0x122B, 0x12A3, 0x131B, 0x1393},
        {0x122C, 0x12A4, 0x131C, 0x1394},
        {0x122D, 0x12A5, 0x131D, 0x1395},
        {0x122E, 0x12A6, 0x131E, 0x1396},
        {0x122F, 0x12A7, 0x131F, 0x1397},
        {0x1230, 0x12A8, 0x1320, 0x1398},
        {0x1231, 0x12A9, 0x1321, 0x1399},
    },
    // chl 150-174  5976M-6024M
    {
        {0x1232, 0x12AA, 0x1322, 0x139A},
        {0x1233, 0x12AB, 0x1323, 0x139B},
        {0x1234, 0x12AC, 0x1324, 0x139C},
        {0x1235, 0x12AD, 0x1325, 0x139D},
        {0x1236, 0x12AE, 0x1326, 0x139E},
        {0x1237, 0x12AF, 0x1327, 0x139F},
        {0x1238, 0x12B0, 0x1328, 0x13A0},
        {0x1239, 0x12B1, 0x1329, 0x13A1},
    },
    // chl 175-199  6026M-6074M
    {
        {0x123A, 0x12B2, 0x132A, 0x13A2},
        {0x123B, 0x12B3, 0x132B, 0x13A3},
        {0x123C, 0x12B4, 0x132C, 0x13A4},
        {0x123D, 0x12B5, 0x132D, 0x13A5},
        {0x123E, 0x12B6, 0x132E, 0x13A6},
        {0x123F, 0x12B7, 0x132F, 0x13A7},
        {0x1240, 0x12B8, 0x1330, 0x13A8},
        {0x1241, 0x12B9, 0x1331, 0x13A9},
    },
    // chl 200-224  6076M-6124M
    {
        {0x1242, 0x12BA, 0x1332, 0x13AA},
        {0x1243, 0x12BB, 0x1333, 0x13AB},
        {0x1244, 0x12BC, 0x1334, 0x13AC},
        {0x1245, 0x12BD, 0x1335, 0x13AD},
        {0x1246, 0x12BE, 0x1336, 0x13AE},
        {0x1247, 0x12BF, 0x1337, 0x13AF},
        {0x1248, 0x12B0, 0x1338, 0x13A0},
        {0x1249, 0x12B1, 0x1339, 0x13A1},
    },
    // chl 225-249  6126M-6174M
    {
        {0x124A, 0x12C2, 0x133A, 0x13B2},
        {0x124B, 0x12C3, 0x133B, 0x13B3},
        {0x124C, 0x12C4, 0x133C, 0x13B4},
        {0x124D, 0x12C5, 0x133D, 0x13B5},
        {0x124E, 0x12C6, 0x133E, 0x13B6},
        {0x124F, 0x12C7, 0x133F, 0x13B7},
        {0x1240, 0x12C8, 0x1330, 0x13B8},
        {0x1241, 0x12C9, 0x1331, 0x13B9},
    },
    // chl 250-274  6176M-6224M
    {
        {0x11E2, 0x125A, 0x12D2, 0x134A},
        {0x11E3, 0x125B, 0x12D3, 0x134B},
        {0x11E4, 0x125C, 0x12D4, 0x134C},
        {0x11E5, 0x125D, 0x12D5, 0x134D},
        {0x11E6, 0x125E, 0x12D6, 0x134E},
        {0x11E7, 0x125F, 0x12D7, 0x134F},
        {0x11E8, 0x1250, 0x12D8, 0x1340},
        {0x11E9, 0x1251, 0x12D9, 0x1341},
    },
    // chl 275-299  6226M-6274M
    {
        {0x11EA, 0x1262, 0x12DA, 0x1352},
        {0x11EB, 0x1263, 0x12DB, 0x1353},
        {0x11EC, 0x1264, 0x12DC, 0x1354},
        {0x11ED, 0x1265, 0x12DD, 0x1355},
        {0x11EE, 0x1266, 0x12DE, 0x1356},
        {0x11EF, 0x1267, 0x12DF, 0x1357},
        {0x11E0, 0x1268, 0x12D0, 0x1358},
        {0x11E1, 0x1269, 0x12D1, 0x1359},
    },
    // chl 300-324  6276M-6324M
    {
        {0x11F2, 0x126A, 0x12E2, 0x135A},
        {0x11F3, 0x126B, 0x12E3, 0x135B},
        {0x11F4, 0x126C, 0x12E4, 0x135C},
        {0x11F5, 0x126D, 0x12E5, 0x135D},
        {0x11F6, 0x126E, 0x12E6, 0x135E},
        {0x11F7, 0x126F, 0x12E7, 0x135F},
        {0x11F8, 0x1260, 0x12E8, 0x1350},
        {0x11F9, 0x1261, 0x12E9, 0x1351},
    },
    // chl 325-349  6326M-6374M
    {
        {0x11FA, 0x1272, 0x12EA, 0x1362},
        {0x11FB, 0x1273, 0x12EB, 0x1363},
        {0x11FC, 0x1274, 0x12EC, 0x1364},
        {0x11FD, 0x1275, 0x12ED, 0x1365},
        {0x11FE, 0x1276, 0x12EE, 0x1366},
        {0x11FF, 0x1277, 0x12EF, 0x1367},
        {0x11F0, 0x1278, 0x12E0, 0x1368},
        {0x11F1, 0x1279, 0x12E1, 0x1369},
    },
    // chl 350-374  6376-6424
    {
        {0x1202, 0x127A, 0x12F2, 0x136A},
        {0x1203, 0x127B, 0x12F3, 0x136B},
        {0x1204, 0x127C, 0x12F4, 0x136C},
        {0x1205, 0x127D, 0x12F5, 0x136D},
        {0x1206, 0x127E, 0x12F6, 0x136E},
        {0x1207, 0x127F, 0x12F7, 0x136F},
        {0x1208, 0x1270, 0x12F8, 0x1360},
        {0x1209, 0x1271, 0x12F9, 0x1361},
    },
};

static const struct TX_PWR_SELECT_ITEM bt_5g_tx_pwr_select[15][16] =
{
    // chl 0-24  5151M-5199M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 25-49  5021M-5249M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 50-74  5726M-5774M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 75-99  5776M-5824M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 100-124  5826M-5874M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 125-149  5926M-5974M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 150-174  5976M-6024M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 175-199  6026M-6074M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 200-224  6076M-6124M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 225-249  6126M-6174M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 250-274  6176M-6224M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 275-299  6226M-6274M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 300-324  6276M-6324M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 325-349  6326M-6374M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    },
    // chl 350-374  6376-6424
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_0P8_PA)},   //-4dbm
    }
};

static const uint16_t bt_tx_5g_chl_config[][17] =
{
    // reg   reg_addr band0   band1   band2   band3   band4   band5   band6   band7   band8   band9   band10  band11  band12  band13  band14
    {0x1110, 0x2043, 0x394D, 0x394D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x014D, 0x014D, 0x014D, 0x014D, 0x014D},
    {0x1111, 0x2044, 0x1F17, 0x1F17, 0x1E0B, 0x1E0B, 0x1E0B, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87},
    {0x1112, 0x204F, 0x1EAE, 0x1EAE, 0x1EA8, 0x1EA8, 0x1EA8, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2},
    {0x1113, 0x205A, 0x001F, 0x001F, 0x0013, 0x0013, 0x0013, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B},
};
#elif (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE)
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {14,  {0x7195, 0x2CBF, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},    //14dbm
    {13,  {0x7245, 0x2CBF, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},    //13dbm
    {12,  {0x7285, 0x2CB8, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},    //12dbm
    {11,  {0x7205, 0x2CAC, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},    //11dbm
    {10,  {0x7205, 0x2CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
    {9,   {0x72A5, 0x2CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
    {8,   {0x7345, 0x2CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
    {7,   {0x52C5, 0x2CB0, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
    {6,   {0x5345, 0x2CB0, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
    {5,   {0x5505, 0x4CBF, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //5dbm
    {4,   {0x5605, 0x4CBF, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //4dbm
    {3,   {0x5835, 0x4CBF, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //3dbm
    {2,   {0x5935, 0x4CBF, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //2dbm
    {1,   {0x5B05, 0x4CBF, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //1dbm
    {0,   {0x5B05, 0x4CB8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //0dbm
    {-1,  {0x5B05, 0x4CB3, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-1dbm
    {-2,  {0x5B05, 0x4CAE, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-2dbm
    {-3,  {0x5B05, 0x4CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-3dbm
    {-4,  {0x5B05, 0x4CA4, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-4dbm
    {-5,  {0x5B05, 0x4CA0, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-5dbm
    {-6,  {0x5B05, 0x4C9D, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-6dbm
    {-7,  {0x5B05, 0x4C9A, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-7dbm
    {-8,  {0x5B05, 0x4C97, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-8dbm
    {-9,  {0x5B05, 0x4C94, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-9dbm
    {-10, {0x5B05, 0x4C92, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P2_PA)},   //-10dbm
};

static const struct TX_DIG_GIAN_TBL tx_dig_gain[] =
{
    //idx0,  idx1,  idx2,  idx3,  idx4,  idx5,  idx6,  idx7
    {0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200},   // chl 0-10
    {0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA, 0x1FA},   // chl 11-23
    {0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8},   // chl 24-36
    {0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3},   // chl 37-49
    {0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD, 0x1DD},   // chl 50-62
    {0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3, 0x1E3},   // chl 63-78
};

static const struct TX_GIAN_TBL_ADDR bt_tx_5g_gain_addr[15][8] =
{
    // chl 0-24  5151M-5199M
    {
        {0x11DA, 0x1252, 0x12CA, 0x1342},
        {0x11DB, 0x1253, 0x12CB, 0x1343},
        {0x11DC, 0x1254, 0x12CC, 0x1344},
        {0x11DD, 0x1255, 0x12CD, 0x1345},
        {0x11DE, 0x1256, 0x12CE, 0x1346},
        {0x11DF, 0x1257, 0x12CF, 0x1347},
        {0x11E0, 0x1258, 0x12D0, 0x1348},
        {0x11E1, 0x1259, 0x12D1, 0x1349},
    },
    // chl 25-49  5021M-5249M
    {
        {0x120A, 0x1282, 0x12FA, 0x1372},
        {0x120B, 0x1283, 0x12FB, 0x1373},
        {0x120C, 0x1284, 0x12FC, 0x1374},
        {0x120D, 0x1285, 0x12FD, 0x1375},
        {0x120E, 0x1286, 0x12FE, 0x1376},
        {0x120F, 0x1287, 0x12FF, 0x1377},
        {0x1210, 0x1288, 0x1300, 0x1378},
        {0x1211, 0x1289, 0x1301, 0x1379},
    },
    // chl 50-74  5726M-5774M
    {
        {0x1212, 0x128A, 0x1302, 0x137A},
        {0x1213, 0x128B, 0x1303, 0x137B},
        {0x1214, 0x128C, 0x1304, 0x137C},
        {0x1215, 0x128D, 0x1305, 0x137D},
        {0x1216, 0x128E, 0x1306, 0x137E},
        {0x1217, 0x128F, 0x1307, 0x137F},
        {0x1218, 0x1290, 0x1308, 0x1380},
        {0x1219, 0x1291, 0x1309, 0x1381},
    },
    // chl 75-99  5776M-5824M
    {
        {0x121A, 0x1292, 0x130A, 0x1382},
        {0x121B, 0x1293, 0x130B, 0x1383},
        {0x121C, 0x1294, 0x130C, 0x1384},
        {0x121D, 0x1295, 0x130D, 0x1385},
        {0x121E, 0x1296, 0x130E, 0x1386},
        {0x121F, 0x1297, 0x130F, 0x1387},
        {0x1220, 0x1298, 0x1310, 0x1388},
        {0x1221, 0x1299, 0x1311, 0x1389},
    },
    // chl 100-124  5826M-5874M
    {
        {0x1222, 0x129A, 0x1312, 0x138A},
        {0x1223, 0x129B, 0x1313, 0x138B},
        {0x1224, 0x129C, 0x1314, 0x138C},
        {0x1225, 0x129D, 0x1315, 0x138D},
        {0x1226, 0x129E, 0x1316, 0x138E},
        {0x1227, 0x129F, 0x1317, 0x138F},
        {0x1228, 0x12A0, 0x1318, 0x1390},
        {0x1229, 0x12A1, 0x1319, 0x1391},
    },
    // chl 125-149  5926M-5974M
    {
        {0x122A, 0x12A2, 0x131A, 0x1392},
        {0x122B, 0x12A3, 0x131B, 0x1393},
        {0x122C, 0x12A4, 0x131C, 0x1394},
        {0x122D, 0x12A5, 0x131D, 0x1395},
        {0x122E, 0x12A6, 0x131E, 0x1396},
        {0x122F, 0x12A7, 0x131F, 0x1397},
        {0x1230, 0x12A8, 0x1320, 0x1398},
        {0x1231, 0x12A9, 0x1321, 0x1399},
    },
    // chl 150-174  5976M-6024M
    {
        {0x1232, 0x12AA, 0x1322, 0x139A},
        {0x1233, 0x12AB, 0x1323, 0x139B},
        {0x1234, 0x12AC, 0x1324, 0x139C},
        {0x1235, 0x12AD, 0x1325, 0x139D},
        {0x1236, 0x12AE, 0x1326, 0x139E},
        {0x1237, 0x12AF, 0x1327, 0x139F},
        {0x1238, 0x12B0, 0x1328, 0x13A0},
        {0x1239, 0x12B1, 0x1329, 0x13A1},
    },
    // chl 175-199  6026M-6074M
    {
        {0x123A, 0x12B2, 0x132A, 0x13A2},
        {0x123B, 0x12B3, 0x132B, 0x13A3},
        {0x123C, 0x12B4, 0x132C, 0x13A4},
        {0x123D, 0x12B5, 0x132D, 0x13A5},
        {0x123E, 0x12B6, 0x132E, 0x13A6},
        {0x123F, 0x12B7, 0x132F, 0x13A7},
        {0x1240, 0x12B8, 0x1330, 0x13A8},
        {0x1241, 0x12B9, 0x1331, 0x13A9},
    },
    // chl 200-224  6076M-6124M
    {
        {0x1242, 0x12BA, 0x1332, 0x13AA},
        {0x1243, 0x12BB, 0x1333, 0x13AB},
        {0x1244, 0x12BC, 0x1334, 0x13AC},
        {0x1245, 0x12BD, 0x1335, 0x13AD},
        {0x1246, 0x12BE, 0x1336, 0x13AE},
        {0x1247, 0x12BF, 0x1337, 0x13AF},
        {0x1248, 0x12B0, 0x1338, 0x13A0},
        {0x1249, 0x12B1, 0x1339, 0x13A1},
    },
    // chl 225-249  6126M-6174M
    {
        {0x124A, 0x12C2, 0x133A, 0x13B2},
        {0x124B, 0x12C3, 0x133B, 0x13B3},
        {0x124C, 0x12C4, 0x133C, 0x13B4},
        {0x124D, 0x12C5, 0x133D, 0x13B5},
        {0x124E, 0x12C6, 0x133E, 0x13B6},
        {0x124F, 0x12C7, 0x133F, 0x13B7},
        {0x1240, 0x12C8, 0x1330, 0x13B8},
        {0x1241, 0x12C9, 0x1331, 0x13B9},
    },
    // chl 250-274  6176M-6224M
    {
        {0x11E2, 0x125A, 0x12D2, 0x134A},
        {0x11E3, 0x125B, 0x12D3, 0x134B},
        {0x11E4, 0x125C, 0x12D4, 0x134C},
        {0x11E5, 0x125D, 0x12D5, 0x134D},
        {0x11E6, 0x125E, 0x12D6, 0x134E},
        {0x11E7, 0x125F, 0x12D7, 0x134F},
        {0x11E8, 0x1250, 0x12D8, 0x1340},
        {0x11E9, 0x1251, 0x12D9, 0x1341},
    },
    // chl 275-299  6226M-6274M
    {
        {0x11EA, 0x1262, 0x12DA, 0x1352},
        {0x11EB, 0x1263, 0x12DB, 0x1353},
        {0x11EC, 0x1264, 0x12DC, 0x1354},
        {0x11ED, 0x1265, 0x12DD, 0x1355},
        {0x11EE, 0x1266, 0x12DE, 0x1356},
        {0x11EF, 0x1267, 0x12DF, 0x1357},
        {0x11E0, 0x1268, 0x12D0, 0x1358},
        {0x11E1, 0x1269, 0x12D1, 0x1359},
    },
    // chl 300-324  6276M-6324M
    {
        {0x11F2, 0x126A, 0x12E2, 0x135A},
        {0x11F3, 0x126B, 0x12E3, 0x135B},
        {0x11F4, 0x126C, 0x12E4, 0x135C},
        {0x11F5, 0x126D, 0x12E5, 0x135D},
        {0x11F6, 0x126E, 0x12E6, 0x135E},
        {0x11F7, 0x126F, 0x12E7, 0x135F},
        {0x11F8, 0x1260, 0x12E8, 0x1350},
        {0x11F9, 0x1261, 0x12E9, 0x1351},
    },
    // chl 325-349  6326M-6374M
    {
        {0x11FA, 0x1272, 0x12EA, 0x1362},
        {0x11FB, 0x1273, 0x12EB, 0x1363},
        {0x11FC, 0x1274, 0x12EC, 0x1364},
        {0x11FD, 0x1275, 0x12ED, 0x1365},
        {0x11FE, 0x1276, 0x12EE, 0x1366},
        {0x11FF, 0x1277, 0x12EF, 0x1367},
        {0x11F0, 0x1278, 0x12E0, 0x1368},
        {0x11F1, 0x1279, 0x12E1, 0x1369},
    },
    // chl 350-374  6376-6424
    {
        {0x1202, 0x127A, 0x12F2, 0x136A},
        {0x1203, 0x127B, 0x12F3, 0x136B},
        {0x1204, 0x127C, 0x12F4, 0x136C},
        {0x1205, 0x127D, 0x12F5, 0x136D},
        {0x1206, 0x127E, 0x12F6, 0x136E},
        {0x1207, 0x127F, 0x12F7, 0x136F},
        {0x1208, 0x1270, 0x12F8, 0x1360},
        {0x1209, 0x1271, 0x12F9, 0x1361},
    },
};

static const struct TX_PWR_SELECT_ITEM bt_5g_tx_pwr_select[15][16] =
{
    // chl 0-24  5151M-5199M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 25-49  5021M-5249M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 50-74  5726M-5774M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 75-99  5776M-5824M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 100-124  5826M-5874M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 125-149  5926M-5974M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 150-174  5976M-6024M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 175-199  6026M-6074M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 200-224  6076M-6124M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 225-249  6126M-6174M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 250-274  6176M-6224M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 275-299  6226M-6274M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 300-324  6276M-6324M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 325-349  6326M-6374M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 350-374  6376-6424
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    }
};

static const uint16_t bt_tx_5g_chl_config[][17] =
{
    // reg   reg_addr band0   band1   band2   band3   band4   band5   band6   band7   band8   band9   band10  band11  band12  band13  band14
    {0x1110, 0x2043, 0x394D, 0x394D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x014D, 0x014D, 0x014D, 0x014D, 0x014D},
    {0x1111, 0x2044, 0x1F17, 0x1F17, 0x1E0B, 0x1E0B, 0x1E0B, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87},
    {0x1112, 0x204F, 0x1EAE, 0x1EAE, 0x1EA8, 0x1EA8, 0x1EA8, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2},
    {0x1113, 0x205A, 0x001F, 0x001F, 0x0013, 0x0013, 0x0013, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B},
};
#elif (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE)
static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {14,  {0x7195, 0x4CBF, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},   //14dbm
    {13,  {0x7245, 0x4CBF, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},   //13dbm
    {12,  {0x7285, 0x4CB8, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},   //12dbm
    {11,  {0x7205, 0x4CAC, 0x3ED0, 0x7410}, (TX_PWR_DPD_ENABLE | TX_PWR_1P8_PA)},   //11dbm
    {10,  {0x7205, 0x4CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
    {9,   {0x72A5, 0x4CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
    {8,   {0x7345, 0x4CA8, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
    {7,   {0x52C5, 0x4CB0, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
    {6,   {0x5345, 0x4CB0, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
    {5,   {0x5345, 0x4CAA, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
    {4,   {0x53C5, 0x4CAA, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
    {3,   {0x54B5, 0x4CAA, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
    {2,   {0x5605, 0x4CAA, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
    {1,   {0x56C5, 0x4CAA, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
    {0,   {0x57C5, 0x4CA6, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
    {-1,  {0x57C5, 0x4CA1, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
    {-2,  {0x57C5, 0x4C9E, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
    {-3,  {0x57C5, 0x4C9A, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
    {-4,  {0x57C5, 0x4C97, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-4dbm
    {-5,  {0x57C5, 0x4C95, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-5dbm
    {-6,  {0x57C5, 0x4C93, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-6dbm
    {-7,  {0x57C5, 0x4C90, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-7dbm
    {-8,  {0x57C5, 0x4C8E, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-8dbm
    {-9,  {0x57C5, 0x4C8D, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-9dbm
    {-10, {0x57C5, 0x4C8D, 0x3ED0, 0x5410}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},    //-10dbm
};

static const struct TX_DIG_GIAN_TBL tx_dig_gain[] =
{
    //idx0,  idx1,  idx2,  idx3,  idx4,  idx5,  idx6,  idx7
    {0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200, 0x200},   // chl 0-10
    {0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8, 0x1E8},   // chl 11-23
    {0x1D2, 0x1D2, 0x1D2, 0x1D2, 0x1D2, 0x1D2, 0x1D2, 0x1D2},   // chl 24-36
    {0x1BD, 0x1BD, 0x1BD, 0x1BD, 0x1BD, 0x1BD, 0x1BD, 0x1BD},   // chl 37-49
    {0x1B3, 0x1B3, 0x1B3, 0x1B3, 0x1B3, 0x1B3, 0x1B3, 0x1B3},   // chl 50-62
    {0x1A9, 0x1A9, 0x1A9, 0x1A9, 0x1A9, 0x1A9, 0x1A9, 0x1A9},   // chl 63-78
};

static const struct TX_GIAN_TBL_ADDR bt_tx_5g_gain_addr[15][8] =
{
    // chl 0-24  5151M-5199M
    {
        {0x11DA, 0x1252, 0x12CA, 0x1342},
        {0x11DB, 0x1253, 0x12CB, 0x1343},
        {0x11DC, 0x1254, 0x12CC, 0x1344},
        {0x11DD, 0x1255, 0x12CD, 0x1345},
        {0x11DE, 0x1256, 0x12CE, 0x1346},
        {0x11DF, 0x1257, 0x12CF, 0x1347},
        {0x11E0, 0x1258, 0x12D0, 0x1348},
        {0x11E1, 0x1259, 0x12D1, 0x1349},
    },
    // chl 25-49  5021M-5249M
    {
        {0x120A, 0x1282, 0x12FA, 0x1372},
        {0x120B, 0x1283, 0x12FB, 0x1373},
        {0x120C, 0x1284, 0x12FC, 0x1374},
        {0x120D, 0x1285, 0x12FD, 0x1375},
        {0x120E, 0x1286, 0x12FE, 0x1376},
        {0x120F, 0x1287, 0x12FF, 0x1377},
        {0x1210, 0x1288, 0x1300, 0x1378},
        {0x1211, 0x1289, 0x1301, 0x1379},
    },
    // chl 50-74  5726M-5774M
    {
        {0x1212, 0x128A, 0x1302, 0x137A},
        {0x1213, 0x128B, 0x1303, 0x137B},
        {0x1214, 0x128C, 0x1304, 0x137C},
        {0x1215, 0x128D, 0x1305, 0x137D},
        {0x1216, 0x128E, 0x1306, 0x137E},
        {0x1217, 0x128F, 0x1307, 0x137F},
        {0x1218, 0x1290, 0x1308, 0x1380},
        {0x1219, 0x1291, 0x1309, 0x1381},
    },
    // chl 75-99  5776M-5824M
    {
        {0x121A, 0x1292, 0x130A, 0x1382},
        {0x121B, 0x1293, 0x130B, 0x1383},
        {0x121C, 0x1294, 0x130C, 0x1384},
        {0x121D, 0x1295, 0x130D, 0x1385},
        {0x121E, 0x1296, 0x130E, 0x1386},
        {0x121F, 0x1297, 0x130F, 0x1387},
        {0x1220, 0x1298, 0x1310, 0x1388},
        {0x1221, 0x1299, 0x1311, 0x1389},
    },
    // chl 100-124  5826M-5874M
    {
        {0x1222, 0x129A, 0x1312, 0x138A},
        {0x1223, 0x129B, 0x1313, 0x138B},
        {0x1224, 0x129C, 0x1314, 0x138C},
        {0x1225, 0x129D, 0x1315, 0x138D},
        {0x1226, 0x129E, 0x1316, 0x138E},
        {0x1227, 0x129F, 0x1317, 0x138F},
        {0x1228, 0x12A0, 0x1318, 0x1390},
        {0x1229, 0x12A1, 0x1319, 0x1391},
    },
    // chl 125-149  5926M-5974M
    {
        {0x122A, 0x12A2, 0x131A, 0x1392},
        {0x122B, 0x12A3, 0x131B, 0x1393},
        {0x122C, 0x12A4, 0x131C, 0x1394},
        {0x122D, 0x12A5, 0x131D, 0x1395},
        {0x122E, 0x12A6, 0x131E, 0x1396},
        {0x122F, 0x12A7, 0x131F, 0x1397},
        {0x1230, 0x12A8, 0x1320, 0x1398},
        {0x1231, 0x12A9, 0x1321, 0x1399},
    },
    // chl 150-174  5976M-6024M
    {
        {0x1232, 0x12AA, 0x1322, 0x139A},
        {0x1233, 0x12AB, 0x1323, 0x139B},
        {0x1234, 0x12AC, 0x1324, 0x139C},
        {0x1235, 0x12AD, 0x1325, 0x139D},
        {0x1236, 0x12AE, 0x1326, 0x139E},
        {0x1237, 0x12AF, 0x1327, 0x139F},
        {0x1238, 0x12B0, 0x1328, 0x13A0},
        {0x1239, 0x12B1, 0x1329, 0x13A1},
    },
    // chl 175-199  6026M-6074M
    {
        {0x123A, 0x12B2, 0x132A, 0x13A2},
        {0x123B, 0x12B3, 0x132B, 0x13A3},
        {0x123C, 0x12B4, 0x132C, 0x13A4},
        {0x123D, 0x12B5, 0x132D, 0x13A5},
        {0x123E, 0x12B6, 0x132E, 0x13A6},
        {0x123F, 0x12B7, 0x132F, 0x13A7},
        {0x1240, 0x12B8, 0x1330, 0x13A8},
        {0x1241, 0x12B9, 0x1331, 0x13A9},
    },
    // chl 200-224  6076M-6124M
    {
        {0x1242, 0x12BA, 0x1332, 0x13AA},
        {0x1243, 0x12BB, 0x1333, 0x13AB},
        {0x1244, 0x12BC, 0x1334, 0x13AC},
        {0x1245, 0x12BD, 0x1335, 0x13AD},
        {0x1246, 0x12BE, 0x1336, 0x13AE},
        {0x1247, 0x12BF, 0x1337, 0x13AF},
        {0x1248, 0x12B0, 0x1338, 0x13A0},
        {0x1249, 0x12B1, 0x1339, 0x13A1},
    },
    // chl 225-249  6126M-6174M
    {
        {0x124A, 0x12C2, 0x133A, 0x13B2},
        {0x124B, 0x12C3, 0x133B, 0x13B3},
        {0x124C, 0x12C4, 0x133C, 0x13B4},
        {0x124D, 0x12C5, 0x133D, 0x13B5},
        {0x124E, 0x12C6, 0x133E, 0x13B6},
        {0x124F, 0x12C7, 0x133F, 0x13B7},
        {0x1240, 0x12C8, 0x1330, 0x13B8},
        {0x1241, 0x12C9, 0x1331, 0x13B9},
    },
    // chl 250-274  6176M-6224M
    {
        {0x11E2, 0x125A, 0x12D2, 0x134A},
        {0x11E3, 0x125B, 0x12D3, 0x134B},
        {0x11E4, 0x125C, 0x12D4, 0x134C},
        {0x11E5, 0x125D, 0x12D5, 0x134D},
        {0x11E6, 0x125E, 0x12D6, 0x134E},
        {0x11E7, 0x125F, 0x12D7, 0x134F},
        {0x11E8, 0x1250, 0x12D8, 0x1340},
        {0x11E9, 0x1251, 0x12D9, 0x1341},
    },
    // chl 275-299  6226M-6274M
    {
        {0x11EA, 0x1262, 0x12DA, 0x1352},
        {0x11EB, 0x1263, 0x12DB, 0x1353},
        {0x11EC, 0x1264, 0x12DC, 0x1354},
        {0x11ED, 0x1265, 0x12DD, 0x1355},
        {0x11EE, 0x1266, 0x12DE, 0x1356},
        {0x11EF, 0x1267, 0x12DF, 0x1357},
        {0x11E0, 0x1268, 0x12D0, 0x1358},
        {0x11E1, 0x1269, 0x12D1, 0x1359},
    },
    // chl 300-324  6276M-6324M
    {
        {0x11F2, 0x126A, 0x12E2, 0x135A},
        {0x11F3, 0x126B, 0x12E3, 0x135B},
        {0x11F4, 0x126C, 0x12E4, 0x135C},
        {0x11F5, 0x126D, 0x12E5, 0x135D},
        {0x11F6, 0x126E, 0x12E6, 0x135E},
        {0x11F7, 0x126F, 0x12E7, 0x135F},
        {0x11F8, 0x1260, 0x12E8, 0x1350},
        {0x11F9, 0x1261, 0x12E9, 0x1351},
    },
    // chl 325-349  6326M-6374M
    {
        {0x11FA, 0x1272, 0x12EA, 0x1362},
        {0x11FB, 0x1273, 0x12EB, 0x1363},
        {0x11FC, 0x1274, 0x12EC, 0x1364},
        {0x11FD, 0x1275, 0x12ED, 0x1365},
        {0x11FE, 0x1276, 0x12EE, 0x1366},
        {0x11FF, 0x1277, 0x12EF, 0x1367},
        {0x11F0, 0x1278, 0x12E0, 0x1368},
        {0x11F1, 0x1279, 0x12E1, 0x1369},
    },
    // chl 350-374  6376-6424
    {
        {0x1202, 0x127A, 0x12F2, 0x136A},
        {0x1203, 0x127B, 0x12F3, 0x136B},
        {0x1204, 0x127C, 0x12F4, 0x136C},
        {0x1205, 0x127D, 0x12F5, 0x136D},
        {0x1206, 0x127E, 0x12F6, 0x136E},
        {0x1207, 0x127F, 0x12F7, 0x136F},
        {0x1208, 0x1270, 0x12F8, 0x1360},
        {0x1209, 0x1271, 0x12F9, 0x1361},
    },
};

static const struct TX_PWR_SELECT_ITEM bt_5g_tx_pwr_select[15][16] =
{
    // chl 0-24  5151M-5199M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 25-49  5021M-5249M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 50-74  5726M-5774M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 75-99  5776M-5824M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 100-124  5826M-5874M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 125-149  5926M-5974M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 150-174  5976M-6024M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 175-199  6026M-6074M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 200-224  6076M-6124M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 225-249  6126M-6174M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 250-274  6176M-6224M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 275-299  6226M-6274M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 300-324  6276M-6324M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 325-349  6326M-6374M
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
    // chl 350-374  6376-6424
    {
        {11,  {0xD104, 0x0B20, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //11dbm
        {10,  {0xD104, 0x0B1B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //10dbm
        {9,   {0xD104, 0x0B17, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //9dbm
        {8,   {0xD104, 0x0B14, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //8dbm
        {7,   {0xD104, 0x0B12, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //7dbm
        {6,   {0xD104, 0x0B10, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //6dbm
        {5,   {0xD104, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //5dbm
        {4,   {0xD154, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //4dbm
        {3,   {0xD1C4, 0x0B0D, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //3dbm
        {2,   {0xD1C4, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //2dbm
        {1,   {0xD234, 0x0B0B, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //1dbm
        {0,   {0xD244, 0x0B0A, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //0dbm
        {-1,  {0xD244, 0x0B09, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-1dbm
        {-2,  {0xD244, 0x0B08, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-2dbm
        {-3,  {0xD244, 0x0B07, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-3dbm
        {-4,  {0xD244, 0x0B06, 0x083F, 0x1E10}, (TX_PWR_DPD_DISABLE | TX_PWR_1P8_PA)},   //-4dbm
    },
};

static const uint16_t bt_tx_5g_chl_config[][17] =
{
    // reg   reg_addr band0   band1   band2   band3   band4   band5   band6   band7   band8   band9   band10  band11  band12  band13  band14
    {0x1110, 0x2043, 0x394D, 0x394D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x114D, 0x014D, 0x014D, 0x014D, 0x014D, 0x014D},
    {0x1111, 0x2044, 0x1F17, 0x1F17, 0x1E0B, 0x1E0B, 0x1E0B, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87, 0x1D87},
    {0x1112, 0x204F, 0x1EAE, 0x1EAE, 0x1EA8, 0x1EA8, 0x1EA8, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA4, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2, 0x1EA2},
    {0x1113, 0x205A, 0x001F, 0x001F, 0x0013, 0x0013, 0x0013, 0x000F, 0x000F, 0x000F, 0x000F, 0x000F, 0x000B, 0x000B, 0x000B, 0x000B, 0x000B},
};
#endif

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
    {0x103F, 0x3D00, 0xFF00, 0},
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x0003, 0xFF01, 0},
    {0x0013, 0x0900, 0},
    {0x0014, 0x0C09, 0},
    {0x0015, 0x220C, 0},
    {0x0016, 0x2404, 0},
    {0x0017, 0x0433, 0},
    {0x0019, 0x00C6, 0},
    {0x001A, 0x0B0C, 0},
    {0x001B, 0x0C0B, 0},
    {0x001C, 0x020C, 0},
    {0x001D, 0x020A, 0},
    {0x001E, 0x0A0A, 0},
    {0x001F, 0x220A, 0},
    {0x0020, 0x0A0A, 0},
    {0x0021, 0x0A0A, 0},
    {0x0022, 0x0062, 0},
    {0x0024, 0x0208, 0},
    {0x0025, 0x0104, 0},
    {0x0026, 0x0106, 0},
    {0x0027, 0x0107, 0},
    {0x0028, 0x0107, 0},
    {0x0029, 0x0207, 0},
    {0x0032, 0x0205, 0},
    {0x0033, 0x0205, 0},
    {0x0036, 0x3204, 0},
    {0x0044, 0x2204, 0},
    {0x004F, 0x4000, 0},
    {0x0050, 0x1009, 0},
    {0x0051, 0x4546, 0},
    {0x0052, 0xFA04, 0},
    {0x0053, 0x0EE1, 0},
    {0x0057, 0x318C, 0},
    {0x0058, 0x318C, 0},
    {0x005A, 0x318F, 0},
    {0x005B, 0x018F, 0},
    {0x005F, 0x3000, 0},
    {0x0062, 0x4000, 0},
    {0x007B, 0x8084, 0},
    {0x007C, 0x0620, 0},
    {0x007D, 0x0618, 0},
    {0x007E, 0x0410, 0},
    {0x007F, 0x0410, 0},
    {0x0080, 0x0C08, 0},
    {0x0081, 0x21D4, 0},
    {0x008B, 0x0040, 0},
    {0x008F, 0x2816, 0},
    {0x0091, 0x0005, 0},
    {0x0095, 0x0002, 0},
    {0x009A, 0x0800, 0},
    {0x009B, 0x020F, 0},
    {0x009D, 0x251F, 0},
    {0x009F, 0x0208, 0},
    {0x00A0, 0x0630, 0},
    {0x00A2, 0x0007, 0},
    {0x00EE, 0x1C63, 0},
    {0x00F6, 0x07C0, 0},
    {0x00FE, 0x0B39, 0},
    {0x0179, 0x0889, 0},
    {0x017A, 0x0061, 0},
    {0x017B, 0xE0C3, 0},
    {0x017C, 0x18ce, 0},
    {0x017D, 0x1206, 0},
    {0x017F, 0x0048, 0},
    {0x0182, 0x40ca, 0},
    {0x0183, 0x0e05, 0},
    {0x0184, 0x6060, 0},
    {0x0185, 0x1460, 0},
    {0x0196, 0x0220, 0},
    {0x01A0, 0x0010, 0},
    {0x01A1, 0x0020, 0},
    {0x01A3, 0x1F20, 0},
    {0x01B3, 0x0FFF, 0},
    {0x01B5, 0x069A, 0},
    {0x01B6, 0x069A, 0},
    {0x01B7, 0x03CF, 0},
    {0x01B8, 0x03CF, 0},
    {0x01BA, 0x07FC, 0},
    {0x01B9, 0x8003, 0},
    {0x01BD, 0x2222, 0},
    {0x01BF, 0x2ADB, 0},
    {0x01C2, 0x249F, 0},
    {0x01C3, 0x9249, 0},
    {0x01C5, 0x9D24, 0},
    {0x01C7, 0x23A4, 0},
    {0x01C9, 0xF444, 0},
    {0x01CA, 0x7FB5, 0},
    {0x01CC, 0x2F5B, 0},
    {0x01CD, 0xAAAA, 0},
    {0x01CE, 0xAAAA, 0},
    {0x01CF, 0x00C8, 0},
    {0x01DD, 0x0200, 0},
    {0x01DE, 0x0000, 0},
    {0x01DF, 0x0FC0, 0},
    {0x01E0, 0x0FFF, 0},
    {0x01E1, 0x0FFF, 0},
    {0x01E2, 0x0FFF, 0},
    {0x01E3, 0x003F, 0},
    {0x01E5, 0x0580, 0},
    {0x01E6, 0x0018, 0},
    {0x01E7, 0x0FFF, 0},
    {0x01E8, 0x0FFF, 0},
    {0x01E9, 0x0FFF, 0},
    {0x01EA, 0x0FFF, 0},
    {0x01EC, 0x0008, 0},
    {0x01ED, 0x0FFF, 0},
    {0x01EE, 0x0FFF, 0},
    {0x01EF, 0x0FFF, 0},
    {0x01F0, 0x0FFF, 0},
    {0x1001, 0x382B, 0},
    {0x1010, 0x0A02, 0},
    {0x1011, 0x220A, 0},
    {0x1012, 0x0A0A, 0},
    {0x1013, 0x0A0A, 0},
    {0x1014, 0x0F0F, 0},
    {0x1052, 0x0820, 0},
    {0x105A, 0x0280, 0},
    {0x1082, 0x0820, 0},
    {0x108A, 0x2040, 0},
    {0x1092, 0x0820, 0},
    {0x109A, 0x1000, 0},
    {0x10A3, 0xDDDD, 0},
    {0x10A4, 0x1002, 0},
    {0x10A6, 0x1810, 0},
    {0x10A7, 0x382B, 0},
    {0x10A8, 0x594C, 0},
    {0x10A9, 0x756A, 0},
    {0x10B4, 0x0010, 0},
    {0x10B5, 0x0020, 0},
    {0x10B7, 0x1F10, 0},
    {0x10F0, 0x60C9, 0},
    {0x10F4, 0x3242, 0},
    {0x10F5 ,0x25D0, 0},
    {0x10F9, 0x2435, 0},
    {0x10FA, 0x40D6, 0},
    {0x10FD, 0x1E10, 0},
    {0x10FE, 0x5065, 0},
    {0x1100, 0x29EA, 0},
    {0x1105, 0x3D1C, 0},
    {0x1106, 0x0003, 0},
    {0x1116, 0x87F4, 0},
    {0x1119, 0x0008, 0},
    {0x1120, 0x4000, 0},
    {0x1121, 0xC040, 0},
    {0x1122, 0xE0C0, 0},
    {0x1123, 0xE0E0, 0},
    {0x1124, 0x00E0, 0},
    {0x1125, 0x028A, 0},
    {0x1126, 0x028A, 0},
    {0x1127, 0x028A, 0},
    {0x1128, 0x028A, 0},
    {0x1129, 0x3DE0, 0},
    {0x112A, 0x3DEF, 0},
    {0x112B, 0x3DEF, 0},
    {0x1170, 0x0000, 0},
    {0x11D9, 0x2D00, 0},
    {0x13B9, 0x1E10, 0},
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    {0x0003, 0xFF01, 0},
    {0x10FC, 0xBC4C, 0},
    {0x00EB, 0x0020, 0},
    {0x1101 ,0x0061, 0},
#elif (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE)
    {0x0003, 0xFF00, 0},
    {0x10FC, 0xA44C, 0},
    {0x00EB, 0x0000, 0},
    {0x1101 ,0x1E61, 0},
#elif (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE)
    {0x0003, 0xFF00, 0},
    {0x10FC, 0xBC4C, 0},
    {0x00EB, 0x0000, 0},
    {0x1101 ,0x1E61, 0},
#endif

#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    // [com tab]
    //gain0
    {0x1092, 0x0820, 0},
    {0x1052, 0x0400, 0},
    {0x105A, 0x0280, 0},
    {0x1082, 0x0820, 0},
    {0x108A, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain1
    {0x1093, 0x0820, 0},
    {0x1053, 0x0400, 0},
    {0x105B, 0x0280, 0},
    {0x1083, 0x0820, 0},
    {0x108B, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain 2
    {0x1094, 0x0820, 0},
    {0x1054, 0x0400, 0},
    {0x105C, 0x0280, 0},
    {0x1084, 0x0820, 0},
    {0x108C, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain 3
    {0x1095, 0x0B80, 0},
    {0x1055, 0x05C0, 0},
    {0x105D, 0x0380, 0},
    {0x1085, 0x0B80, 0},
    {0x108D, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain 4
    {0x1096, 0x1700, 0},
    {0x1056, 0x0B80, 0},
    {0x105E, 0x0700, 0},
    {0x1086, 0x1700, 0},
    {0x108E, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain 5
    {0x1097, 0x1FE0, 0},
    {0x1057, 0x1000, 0},
    {0x105F, 0x0A00, 0},
    {0x1087, 0x1FE0, 0},
    {0x108F, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain6
    {0x1098, 0x1FE0, 0},
    {0x1058, 0x1000, 0},
    {0x1060, 0x0A00, 0},
    {0x1088, 0x1FE0, 0},
    {0x1090, 0x2040, 0},
    {0x0105, 0x0830, 0},

    //gain 7
    {0x1099, 0x1FE0, 0},
    {0x1059, 0x1000, 0},
    {0x1061, 0x0A00, 0},
    {0x1089, 0x1FE0, 0},
    {0x1091, 0x2040, 0},
    {0x0105, 0x0830, 0},

    // [SW AGC]
    //gain 0
    {0x00EE, 0x1C21, 0},
    {0x00F6, 0x03B0, 0},
    {0x00FE, 0x0B39, 0},
    {0x0105, 0x0830, 0},

    //gain1
    {0x00EF, 0x1C20, 0},
    {0x00F7, 0x03B0, 0},
    {0x00FF, 0x0839, 0},
    {0x0105, 0x0830, 0},

    //gain 2
    {0x00F0, 0x1C00, 0},
    {0x00F8, 0xBBB0, 0},
    {0x0100, 0x0839, 0},
    {0x0105, 0x0830, 0},

    //gain 3
    {0x00F1, 0x1C00, 0},
    {0x00F9, 0xFBB0, 0},
    {0x0101, 0x0838, 0},
    {0x0105, 0x0830, 0},

    //gain 4
    {0x00F2, 0x1C00, 0},
    {0x00FA, 0xFBB0, 0},
    {0x0102, 0x0836, 0},
    {0x0105, 0x0830, 0},

    //gain 5
    {0x00F3, 0x1C00, 0},
    {0x00FB, 0xFBB0, 0},
    {0x0103, 0x0834, 0},
    {0x0105, 0x0830, 0},

    //gain6
    {0x00F4, 0x1C00, 0},
    {0x00FC, 0xFBB0, 0},
    {0x0104, 0x0832, 0},
    {0x0105, 0x0830, 0},

    //gain 7
    {0x00F5, 0x1C00, 0},
    {0x00FD, 0xFBB0, 0},
    {0x0105, 0x0830, 0},
    {0x0105, 0x0830, 0},
#elif ((BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE) || (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE))
    // [com tab 1017]
    //gain0
    {0x1092, 0x0820, 0},
    {0x1052, 0x0400, 0},
    {0x105A, 0x0280, 0},
    {0x1082, 0x0820, 0},
    {0x108A, 0x2040, 0},

    //gain1
    {0x1093, 0x0820, 0},
    {0x1053, 0x0400, 0},
    {0x105B, 0x0280, 0},
    {0x1083, 0x0820, 0},
    {0x108B, 0x2040, 0},

    //gain 2
    {0x1094, 0x0820, 0},
    {0x1054, 0x0400, 0},
    {0x105C, 0x0280, 0},
    {0x1084, 0x0820, 0},
    {0x108C, 0x2040, 0},

    //gain 3
    {0x1095, 0x0820, 0},
    {0x1055, 0x0400, 0},
    {0x105D, 0x0280, 0},
    {0x1085, 0x0820, 0},
    {0x108D, 0x2040, 0},

    //gain 4
    {0x1096, 0x0820, 0},
    {0x1056, 0x0400, 0},
    {0x105E, 0x0280, 0},
    {0x1086, 0x0820, 0},
    {0x108E, 0x2040, 0},

    //gain 5
    {0x1097, 0x0820, 0},
    {0x1057, 0x0400, 0},
    {0x105F, 0x0280, 0},
    {0x1087, 0x0820, 0},
    {0x108F, 0x2040, 0},

    //gain6
    {0x1098, 0x1040, 0},
    {0x1058, 0x0800, 0},
    {0x1060, 0x0500, 0},
    {0x1088, 0x1040, 0},
    {0x1090, 0x2040, 0},

    //gain 7
    {0x1099, 0x1800, 0},
    {0x1059, 0x0C00, 0},
    {0x1061, 0x0780, 0},
    {0x1089, 0x1800, 0},
    {0x1091, 0x2040, 0},

    // [SW AGC 1017]
    //SW AGC
    //gain 0
    {0x00EE, 0x1C63, 0},
    {0x00F6, 0x03A4, 0},
    {0x00FE, 0x0B39, 0},

    //gain1
    {0x00EF, 0x1C23, 0},
    {0x00F7, 0x03B0, 0},
    {0x00FF, 0x0839, 0},

    //gain 2
    {0x00F0, 0x1C21, 0},
    {0x00F8, 0x03B0, 0},
    {0x0100, 0x0839, 0},

    //gain 3
    {0x00F1, 0x1C20, 0},
    {0x00F9, 0x03A0, 0},
    {0x0101, 0x0839, 0},

    //gain 4
    {0x00F2, 0x1C00, 0},
    {0x00FA, 0x9FA0, 0},
    {0x0102, 0x0839, 0},

    //gain 5
    {0x00F3, 0x1C00, 0},
    {0x00FB, 0xFFA0, 0},
    {0x0103, 0x0839, 0},

    //gain6
    {0x00F4, 0x1C00, 0},
    {0x00FC, 0xFFA0, 0},
    {0x0104, 0x0837, 0},

    //gain 7
    {0x00F5, 0x1C00, 0},
    {0x00FD, 0xFFA0, 0},
    {0x0105, 0x0835, 0},
#endif

    // [SW AGC 5g]
    //gain 0
    {0x0137, 0xFC63, 0},
    {0x013F, 0x03C0, 0},
    {0x0147, 0x0B39, 0},

    //gain1
    {0x0138, 0xFC23, 0},
    {0x0140, 0x03C0, 0},
    {0x0148, 0x0839, 0},

    //gain 2
    {0x0139, 0xFC21, 0},
    {0x0141, 0x0390, 0},
    {0x0149, 0x0839, 0},

    //gain 3
    {0x013A, 0xFC20, 0},
    {0x0142, 0x0386, 0},
    {0x014A, 0x0839, 0},

    //gain 4
    {0x013B, 0xFC00, 0},
    {0x0143, 0x8386, 0},
    {0x014B, 0x0839, 0},

    //gain 5
    {0x013C, 0xFC00, 0},
    {0x0144, 0xCB86, 0},
    {0x014C, 0x0839, 0},

    //gain6
    {0x013D, 0xFC00, 0},
    {0x0145, 0xCB86, 0},
    {0x014D, 0x0837, 0},

    //gain 7
    {0x013E, 0xFC00, 0},
    {0x0146, 0xCB86, 0},
    {0x014E, 0x0835, 0},

    // [com tab 5g]
    //gain0
    {0x107A, 0x0820, 0},
    {0x1062, 0x0400, 0},
    {0x106A, 0x0280, 0},
    {0x1072, 0x0820, 0},

    //gain1
    {0x107B, 0x0820, 0},
    {0x1063, 0x0400, 0},
    {0x106B, 0x0280, 0},
    {0x1073, 0x0820, 0},

    //gain 2
    {0x107C, 0x0820, 0},
    {0x1064, 0x0400, 0},
    {0x106C, 0x0280, 0},
    {0x1074, 0x0820, 0},

    //gain 3
    {0x107D, 0x0820, 0},
    {0x1065, 0x0400, 0},
    {0x106D, 0x0280, 0},
    {0x1075, 0x0820, 0},

    //gain 4
    {0x107E, 0x0820, 0},
    {0x1066, 0x0400, 0},
    {0x106E, 0x0280, 0},
    {0x1076, 0x0820, 0},

    //gain 5
    {0x107F, 0x0820, 0},
    {0x1067, 0x0400, 0},
    {0x106F, 0x0280, 0},
    {0x1077, 0x0820, 0},

    //gain6
    {0x1080, 0x1040, 0},
    {0x1068, 0x0800, 0},
    {0x1070, 0x0500, 0},
    {0x1078, 0x1040, 0},

    //gain 7
    {0x1081, 0x1800, 0},
    {0x1069, 0x0C00, 0},
    {0x1071, 0x0780, 0},
    {0x1079, 0x1800, 0},
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    //gain 0
    {0x021D, 0x1C21, 0},
    {0x021E, 0x03B0, 0},
    {0x021F, 0x0B39, 0},

    //gain 1
    {0x0220, 0x1C20, 0},
    {0x0221, 0x03B0, 0},
    {0x0222, 0x0839, 0},

    //gain 2
    {0x0223, 0x1C00, 0},
    {0x0224, 0xBBB0, 0},
    {0x0225, 0x0839, 0},

    //gain 3
    {0x0226, 0x1C00, 0},
    {0x0227, 0xFBB0, 0},
    {0x0228, 0x0838, 0},

    //gain 4
    {0x0229, 0x1C00, 0},
    {0x022A, 0xFBB0, 0},
    {0x022B, 0x0836, 0},

    //gain 5
    {0x022C, 0x1C00, 0},
    {0x022D, 0xFBB0, 0},
    {0x022E, 0x0834, 0},

    //gain6
    {0x022F, 0x1C00, 0},
    {0x0230, 0xFBB0, 0},
    {0x0231, 0x0832, 0},

    //gain 7
    {0x0232, 0x1C00, 0},
    {0x0233, 0xFBB0, 0},
    {0x0234, 0x0830, 0},


    //jump point
    {0x0239, 0xACA4, 0},
    {0x023A, 0xB4B0, 0},
    {0x023B, 0xBCB8, 0},
    {0x023C, 0x00C0, 0},

    //gain offset
    {0x0235, 0x2D34, 0},
    {0x0236, 0x2026, 0},
    {0x0237, 0x151A, 0},
    {0x0238, 0x0C10, 0},

    //jp ofst edr3m
    {0x021A, 0x0009, 0},
#elif ((BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE) || (BT_VPA_CFG_TYPE == BT_VPA_NORMAL_MODE))
    //gain 0
    {0X021D, 0x1C63, 0},
    {0X021E, 0x03A4, 0},
    {0X021F, 0x0B39, 0},

    //gain 1
    {0X0220, 0x1C23, 0},
    {0X0221, 0x03B0, 0},
    {0X0222, 0x0839, 0},

    //gain 2
    {0X0223, 0x1C21, 0},
    {0X0224, 0x03B0, 0},
    {0X0225, 0x0839, 0},

    //gain 3
    {0X0226, 0x1C20, 0},
    {0X0227, 0x03A0, 0},
    {0X0228, 0x0839, 0},

    //gain 4
    {0X0229, 0x1C00, 0},
    {0X022A, 0x9FA0, 0},
    {0X022B, 0x0839, 0},

    //gain 5
    {0X022C, 0x1C00, 0},
    {0X022D, 0xFFA0, 0},
    {0X022E, 0x0839, 0},

    //gain6
    {0X022F, 0x1C00, 0},
    {0X0230, 0xFFA0, 0},
    {0X0231, 0x0837, 0},

    //gain 7
    {0X0232, 0x1C00, 0},
    {0X0233, 0xFFA0, 0},
    {0X0234, 0x0835, 0},

    //jump point
    {0x0239, 0xA9A4, 0},
    {0x023A, 0xB5AF, 0},
    {0x023B, 0xC0BD, 0},
    {0x023C, 0x00C3, 0},

    //gain offset
    {0x0235, 0x2E37, 0},
    {0x0236, 0x2229, 0},
    {0x0237, 0x141B, 0},
    {0x0238, 0x090E, 0},

    //jp ofst edr3m
    {0x021A, 0x0009, 0},
#endif

    // [5g hwagc]
    //jump point
    {0x0339, 0xB2AE, 0},
    {0x033A, 0xBDB7, 0},
    {0x033B, 0xC7C4, 0},
    {0x033C, 0x00CA, 0},

    //gain offset
    {0x0335, 0x2A37, 0},
    {0x0336, 0x1F24, 0},
    {0x0337, 0x1118, 0},
    {0x0338, 0x050B, 0},

    //jp ofst edr3m
    {0x031A, 0x0009, 0},

    //jp offset mhdt
    {0x038F, 0x0408, 0}, //jp ofst br1m bw2m/4m
    {0x0390, 0x0408, 0}, //jp ofst edr2m bw2m/4m
    {0x0391, 0x0e12, 0}, //jp ofst edr3m bw2m/4m
    {0x0392, 0x7f08, 0}, //jp ofst ble4m

    //5g hwagc gain table
    //gain 0
    {0x031D, 0xFC63, 0},
    {0x031E, 0x03C0, 0},
    {0x031F, 0x0B39, 0},

    //gain 1
    {0x0320, 0xFC23, 0},
    {0x0321, 0x03C0, 0},
    {0x0322, 0x0839, 0},

    //gain 2
    {0x0323, 0xFC21, 0},
    {0x0324, 0x0390, 0},
    {0x0325, 0x0839, 0},

    //gain 3
    {0x0326, 0xFC20, 0},
    {0x0327, 0x0386, 0},
    {0x0328, 0x0839, 0},

    //gain 4
    {0x0329, 0xFC00, 0},
    {0x032A, 0x8386, 0},
    {0x032B, 0x0839, 0},

    //gain 5
    {0x032C, 0xFC00, 0},
    {0x032D, 0xCB86, 0},
    {0x032E, 0x0839, 0},

    //gain6
    {0x032F, 0xFC00, 0},
    {0x0330, 0xCB86, 0},
    {0x0331, 0x0837, 0},

    //gain 7
    {0x0332, 0xFC00, 0},
    {0x0333, 0xCB86, 0},
    {0x0334, 0x0835, 0},

    //[2g hwagc]
    //jp offset mhdt
    {0x028F, 0x0408, 0}, //jp ofst br1m bw2m/4m
    {0x0290, 0x0408, 0}, //jp ofst edr2m bw2m/4m
    {0x0291, 0x0E12, 0}, //jp ofst edr3m bw2m/4m
    {0x0292, 0x7F08, 0}, //jp ofst ble4m

    //[1607 hwagc ctrl rf_sync lock]
    //hwagc_ctrl 2.4G
    {0x0209, 0x8122, 0},
    {0x020B, 0x00A8, 0},
    {0x020C, 0x00A8, 0},
    {0x020D, 0x0060, 0},
    {0x020E, 0x00F0, 0},
    {0x020F, 0x0004, 0},
    {0x0210, 0x0258, 0},
    {0x0211, 0x00A8, 0},
    {0x0212, 0x00A8, 0},
    {0x0213, 0x0060, 0},
    {0x0214, 0x00F0, 0},
    {0x0215, 0x7F7F, 0},
    {0x0216, 0x7F7F, 0},
    {0x0217, 0x4C01, 0},
    {0x021C, 0x3B00, 0},
    {0x027D, 0x0078, 0},
    {0x027E, 0x11D4, 0},
    {0x027F, 0x11D4, 0},
    {0x0280, 0x11D4, 0},
    {0x0281, 0xA7C0, 0},
    {0x0282, 0x003C, 0},
    {0x0283, 0x0060, 0},
    {0x0284, 0x003C, 0},
    {0x0285, 0x0004, 0},
    {0x0286, 0x0004, 0},
    {0x0287, 0x013B, 0},
    {0x0288, 0x00AD, 0},
    {0x028C, 0x003C, 0},
    {0x028D, 0x003C, 0},
    {0x028E, 0x0060, 0},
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
    {0x02DD, 0x7001, 0},

    // hwagc 5g ctrl
    {0x0309, 0x8122, 0},
    {0x030B, 0x00A8, 0},
    {0x030C, 0x00A8, 0},
    {0x030D, 0x0060, 0},
    {0x030E, 0x00F0, 0},
    {0x030F, 0x0004, 0},
    {0x0310, 0x0258, 0},
    {0x0311, 0x00A8, 0},
    {0x0312, 0x00A8, 0},
    {0x0313, 0x0060, 0},
    {0x0314, 0x00F0, 0},
    {0x0315, 0x7F7F, 0},
    {0x0316, 0x7F7F, 0},
    {0x0317, 0x4C01, 0},
    {0x031C, 0x3B00, 0},
    {0x037D, 0x0001, 0},
    {0x037E, 0x11D4, 0},
    {0x037F, 0x11D4, 0},
    {0x0380, 0x11D4, 0},
    {0x0381, 0xA0C0, 0},
    {0x0382, 0x003C, 0},
    {0x0383, 0x0060, 0},
    {0x0384, 0x003C, 0},
    {0x0385, 0x0004, 0},
    {0x0386, 0x0004, 0},
    {0x0387, 0x013B, 0},
    {0x0388, 0x00AD, 0},
    {0x038C, 0x003C, 0},
    {0x038D, 0x003C, 0},
    {0x038E, 0x0060, 0},
    {0x0392, 0x7F04, 0},
    {0x0393, 0x7F7F, 0},
    {0x0394, 0x0000, 0},
    {0x0395, 0x11D4, 0},
    {0x0396, 0x11D4, 0},
    {0x0397, 0x11D4, 0},
    {0x0398, 0x11D4, 0},
    {0x0399, 0x11D4, 0},
    {0x039A, 0x11D4, 0},
    {0x039B, 0x11D4, 0},
    {0x039C, 0x11D4, 0},
    {0x03DD, 0x7001, 0},
    {0x104E, 0x0203, 0},
    {0x1170, 0x0002, 0},
    {0x1171, 0xBD04, 0},
    {0x1173, 0x0510, 0},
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

#define wifidrv_read_rf_reg(reg,val)  hal_analogif_reg_read(WFRF_REG(reg),val)
#define wifidrv_write_rf_reg(reg,val) hal_analogif_reg_write(WFRF_REG(reg),val)

static void  bt_drv_rf_set_xtal_fcap_real(int current_val)
{
    uint16_t val;

    wifidrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val = (val & ~REG_BT_XTAL_CMOM_MASK) |
          ((current_val << REG_BT_XTAL_CMOM_SHIFT) & REG_BT_XTAL_CMOM_MASK);
    wifidrv_write_rf_reg(RF_REG_XTAL_FCAP, val);
}

void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    uint16_t val = 0;

    wifidrv_read_rf_reg(RF_REG_XTAL_FCAP, &val);
    val &= REG_BT_XTAL_CMOM_MASK;
    bt_drv_rf_set_xtal_fcap(val, fcap, XTAL_FCAP_MAX_STEP, bt_drv_rf_set_xtal_fcap_real);
}

uint32_t btdrv_rf_get_xtal_fcap(void)
{
    uint16_t xtal_fcap = 0;

    wifidrv_read_rf_reg(RF_REG_XTAL_FCAP, &xtal_fcap);
    return GET_BITFIELD(xtal_fcap, REG_BT_XTAL_CMOM);
}

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_6DBM;//in dbm
#else
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_9DBM;//in dbm
#endif /*EXT_FEM_CTRL*/

#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
    btdrv_rf_customer_config.bt_tx_idx5_pwr = TX_PWR_N12DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx4_pwr = TX_PWR_N16DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_N20DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_N2DBM;//in dbm
#else
    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_1DBM;//in dbm
#endif /*EXT_FEM_CTRL*/

#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
    btdrv_rf_customer_config.le_tx_idx5_pwr = TX_PWR_N12DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx4_pwr = TX_PWR_N16DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_N20DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_2DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_N2DBM;//in dbm
#else
    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_9DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_5DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_1DBM;//in dbm
#endif /*EXT_FEM_CTRL*/

#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
    btdrv_rf_customer_config.bt_tx_5g_idx3_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx2_pwr = TX_PWR_2DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx1_pwr = TX_PWR_1DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx0_pwr = TX_PWR_N4DBM;//in dbm
#else
    btdrv_rf_customer_config.bt_tx_5g_idx3_pwr = TX_PWR_11DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx2_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx1_pwr = TX_PWR_1DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx0_pwr = TX_PWR_N4DBM;//in dbm
#endif /*EXT_FEM_CTRL*/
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

    //init HDT convert table
    btdrv_hdt_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_max_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_max_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_max_pwr - TX_PWR_3DBM;
    btdrv_hdt_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_max_pwr - TX_PWR_3DBM;

    //init HB HDT convert table
    btdrv_hdt_hb_txpwr_conv_tbl[0] = btdrv_rf_customer_config.bt_tx_5g_idx0_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[1] = btdrv_rf_customer_config.bt_tx_5g_idx1_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[2] = btdrv_rf_customer_config.bt_tx_5g_idx2_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[3] = btdrv_rf_customer_config.bt_tx_5g_idx3_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[4] = btdrv_rf_customer_config.bt_tx_5g_idx3_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[5] = btdrv_rf_customer_config.bt_tx_5g_idx3_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[6] = btdrv_rf_customer_config.bt_tx_5g_idx3_pwr;
    btdrv_hdt_hb_txpwr_conv_tbl[7] = btdrv_rf_customer_config.bt_tx_5g_idx3_pwr;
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

static void bt_5g_rf_txpwr_reg_get(uint8_t chl, uint8_t idx, struct TX_GIAN_TBL_ADDR *txgain_tbl_reg)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][0];
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][1];
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][2];
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][3];
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][4];
            break;
        case TX_PWR_IDX_5:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][5];
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][6];
            break;
        case TX_PWR_IDX_7:
            *txgain_tbl_reg = bt_tx_5g_gain_addr[chl][7];
            break;

        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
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

int bt_5g_rf_reg_txpwr_val_get(uint8_t chl, int8_t txpwr_dbm, struct TX_GIAN_TBL *txgain_tbl, uint8_t *pa_sel)
{
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    tbl_size = sizeof(bt_5g_tx_pwr_select[chl])/sizeof(bt_5g_tx_pwr_select[chl][0]);
    for(i=0; i< tbl_size; i++){
        if(bt_5g_tx_pwr_select[chl][i].pwr_dbm == txpwr_dbm){
            *txgain_tbl = bt_5g_tx_pwr_select[chl][i].tx_gain_tbl;
            *pa_sel = bt_5g_tx_pwr_select[chl][i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

static void br_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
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

    BT_DRV_TRACE(2, "BLE:TX pwr in:%d dbm", val_in_dbm);
}

void bt_drv_set_dig_gain_by_channel(void)
{
    const uint32_t bt_dig_gain_addr_base_1 = BESMDM_REG_DIG_GAIN_1_ADDR;
    const uint32_t bt_dig_gain_addr_base_2 = BESMDM_REG_DIG_GAIN_2_ADDR;
    const uint32_t bt_dig_gain_addr_base_3 = BESMDM_REG_DIG_GAIN_3_ADDR;

    for (uint8_t chl = 0; chl < 6; chl++) {
        if (chl == 5) {
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN0_ADDR, 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx0);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN0_ADDR, 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx1);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN0_ADDR, 0x3FF, 20, tx_dig_gain[chl].tx_dig_gain_idx2);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN1_ADDR, 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx3);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN1_ADDR, 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx4);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN1_ADDR, 0x3FF, 20, tx_dig_gain[chl].tx_dig_gain_idx5);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN2_ADDR, 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx6);
            BTDIGITAL_REG_SET_FIELD(BESMDM_INT_DIG_GAIN2_ADDR, 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx7);
        } else {
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_1 + (chl*12)), 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx0);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_1 + (chl*12)), 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx1);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_1 + (chl*12)), 0x3FF, 20, tx_dig_gain[chl].tx_dig_gain_idx2);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_2 + (chl*12)), 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx3);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_2 + (chl*12)), 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx4);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_2 + (chl*12)), 0x3FF, 20, tx_dig_gain[chl].tx_dig_gain_idx5);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_3 + (chl*12)), 0x3FF, 0, tx_dig_gain[chl].tx_dig_gain_idx6);
            BTDIGITAL_REG_SET_FIELD((bt_dig_gain_addr_base_3 + (chl*12)), 0x3FF, 10, tx_dig_gain[chl].tx_dig_gain_idx7);
        }
    }
}

static void bt_drv_rf_bt_5g_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    struct TX_GIAN_TBL txgain_tbl_val;
    struct TX_GIAN_TBL_ADDR txgain_tbl_addr;
    int nRet = 0;

    for (uint8_t chl = 0; chl < 15; chl++) {
        bt_5g_rf_txpwr_reg_get(chl, idx, &txgain_tbl_addr);
        nRet = bt_5g_rf_reg_txpwr_val_get(chl, val_in_dbm, &txgain_tbl_val, &pa_sel);
        ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain0_addr, txgain_tbl_val.tx_gain_gain0);
        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain1_addr, txgain_tbl_val.tx_gain_gain1);
        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain2_addr, txgain_tbl_val.tx_gain_gain2);
        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain3_addr, txgain_tbl_val.tx_gain_gain3);
    }

    BT_DRV_TRACE(2, "BLE:TX pwr in:%d dbm", val_in_dbm);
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
#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_4, cfg.bt_tx_idx4_pwr);
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_5, cfg.bt_tx_idx5_pwr);
#endif /*EXT_FEM_CTRL*/
        br_drv_rf_bt_txpwr_set(TX_PWR_IDX_PAGE, cfg.bt_tx_page_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
#if (EXT_FEM_CTRL != FEM_CTRL_MODE_OFF)
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_4, cfg.le_tx_idx4_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_5, cfg.le_tx_idx5_pwr);
#endif /*EXT_FEM_CTRL*/
        //BT 5G
        bt_drv_rf_bt_5g_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_5g_idx0_pwr);
        bt_drv_rf_bt_5g_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_5g_idx1_pwr);
        bt_drv_rf_bt_5g_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_5g_idx2_pwr);
        bt_drv_rf_bt_5g_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_5g_idx3_pwr);
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

void bt_drv_rf_init_xtal_fcap(void)
{
    uint16_t xtal_fcap = 0;

    if (btdrv_rf_customer_config.config_xtal_en){
        xtal_fcap = btdrv_rf_customer_config.xtal_cap_val;
        BT_DRV_TRACE(1, "%s,Customer fcap=0x%x",__func__, xtal_fcap);
    }
    else
    {
#if __RF_INIT_XTAL_CAP_FROM_NV__
        unsigned int nv_xtal;
        if (!nvrec_dev_get_xtal_fcap(&nv_xtal)){
            xtal_fcap = nv_xtal;
            btdrv_delay(1);
            BT_DRV_TRACE(2, "%s NV val=0x%x", __func__, nv_xtal);
        }
        else
#endif
        {
#ifdef WIFI_BT_COEX_SUPPORT
            uint16_t freq_offset = 0xFFFF;
            int nRet= wifi_drv_rf_get_xtal_fcap(&freq_offset);

            if (nRet) {
                wifi_drv_rf_get_default_xtal_fcap(&freq_offset);
            }
            xtal_fcap = freq_offset;
#else
            xtal_fcap = DEFAULT_XTAL_FCAP;
            BT_DRV_TRACE(1,"%s failed", __func__);
#endif
        }
    }

    BT_DRV_TRACE(1, "%s final val: 0x%x", __func__, xtal_fcap);

    btdrv_rf_init_xtal_fcap(xtal_fcap);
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

static void btdrv_rf_bbpll_init(void)
{
    // dac clk enable for bt
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();

    if (metal_id == HAL_CHIP_METAL_ID_0) {
        uint16_t val = 0;
        uint32_t val_32 = 0;

        // wifi rf dac clk enable for bt
        wifidrv_read_rf_reg(0x79, &val);
        val &= ~(0x3 << 10);
        val |= (0x3 << 10);
        wifidrv_write_rf_reg(0x79, val);
        wifidrv_read_rf_reg(0x39F, &val);
        val &= ~(0x3 << 6);
        val |= (0x3 << 6);
        wifidrv_write_rf_reg(0x39F, val);
        wifidrv_read_rf_reg(0x2F6, &val);
        val &= ~(0x3 << 2);
        val |= (0x3 << 2);
        wifidrv_write_rf_reg(0x2F6, val);

        // rf bbpll pu
        val_32 = BTDIGITAL_REG(AON_CMU_BASE + 0x1C);
        val_32 |= (1 << 21);
        BTDIGITAL_REG_WR((AON_CMU_BASE + 0x1C), val_32);
    }
}

static void btdrv_5g_program_write_reg_by_chl(void)
{
    uint16_t reg_num = 0;
    const uint16_t reg_val_base_addr = 0x3200;
    uint16_t reg_addr = 0;

    reg_num = sizeof(bt_tx_5g_chl_config) / sizeof(bt_tx_5g_chl_config[0]);

    // program write en
    btdrv_write_rf_reg(0x2040, 0x120);
    btdrv_write_rf_reg(0x2064, 0x2);
    // reg num
    btdrv_write_rf_reg(0x2063, (reg_num - 1));

    // pgm write reg config
    for (uint16_t i = 0; i < reg_num; i++) {
        reg_addr = (bt_tx_5g_chl_config[i][0] & 0x3FF) | ((bt_tx_5g_chl_config[i][0] & 0x3000) >> 2);
        btdrv_write_rf_reg(bt_tx_5g_chl_config[i][1], reg_addr);
    }

    // pgm write val config
    for (uint16_t i = 0; i < reg_num; i++) {
        for (uint16_t j = 2; j < 16; j++) {
            btdrv_write_rf_reg((reg_val_base_addr + (0x20 * (j - 2)) + i), bt_tx_5g_chl_config[i][j]);
        }
    }

    btdrv_write_rf_reg(0x2064, 0x0);//write disable
}

#ifdef __RECONN_CONFIG_FOR_TDD_NOISE__
static void bt_drv_decrease_page_pa_current(bool enable)
{
    uint16_t page_idx_reg_addr = 0x11C6;
    static uint16_t pa_current = 0;
    static bool initial = false;

    if (!initial) {
        BTRF_REG_GET_FIELD(page_idx_reg_addr, 0x7F, 6, pa_current);
        initial = true;
    }

    if (enable) {
        BTRF_REG_SET_FIELD(page_idx_reg_addr, 0x7F, 6, 0xA);
    } else {
        BTRF_REG_SET_FIELD(page_idx_reg_addr, 0x7F, 6, pa_current);
    }
}
#endif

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

#ifdef __HW_AGC__
    rf_init_tbl_p = &rf_init_hw_agc_config[0];
    tbl_size = sizeof(rf_init_hw_agc_config)/sizeof(rf_init_hw_agc_config[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
    bt_drv_rf_high_efficency_rx_gain_ctrl(RX_GAIN_IDX_1);
    bt_drv_rf_set_bt_hw_agc_enable(true);
#else
    bt_drv_rf_set_bt_hw_agc_enable(false);
#endif
#ifdef __HDT_HW_AGC__
    bt_drv_rf_set_hdt_hw_agc_enable(true);
#else
    bt_drv_rf_set_hdt_hw_agc_enable(false);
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
    // wifi bbpll init for bt dac clk
    btdrv_rf_bbpll_init();
    // bt program write
    btdrv_5g_program_write_reg_by_chl();
#ifdef __RECONN_CONFIG_FOR_TDD_NOISE__
    bt_drv_decrease_page_pa_current(true);
#endif

    return 0;
}

void bt_drv_bt_dac_res_set(uint8_t idx, uint16_t dac_res)
{
    uint16_t bt_tx_gain_addr_0 = 0x11B8;

    BTRF_REG_SET_FIELD((bt_tx_gain_addr_0 + idx), 0x1FF, 3, dac_res);
}

void bt_drv_ble_dac_res_set(uint8_t idx, uint16_t dac_res)
{
    uint16_t ble_tx_gain_addr_0 = 0x1190;

    BTRF_REG_SET_FIELD((ble_tx_gain_addr_0 + idx), 0x1FF, 3, dac_res);
}

#ifdef __NEW_SWAGC_MODE__
void bt_drv_rf_set_bt_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(RF_REG_SYNC_AGC, &val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<11);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<11);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC, val);
}
#endif

void bt_drv_rf_set_bt_hw_agc_enable(bool enable)
{
    uint16_t val_27D = 0;
    uint16_t val_281 = 0;
    uint16_t val_280 = 0;

    btdrv_read_rf_reg(0x27D, &val_27D);
    btdrv_read_rf_reg(0x281, &val_281);
    btdrv_read_rf_reg(0x280, &val_280);

    if (enable) {
        val_27D |= (1<<3);      // bt
        val_27D |= (1<<4);      // ble 1M
        val_27D |= (1<<5);      // ble 2M
        val_27D |= (1<<6);      // ble long range

        val_281 |= (1<<8);      // ble 4M
        val_281 |= (1<<9);      // mhdt bw2M
        val_281 |= (1<<10);     // mhdt bw4M

        val_280 |= (1<<15);     // chsd
    } else {
        val_27D &= ~(1<<3);      // bt
        val_27D &= ~(1<<4);      // ble 1M
        val_27D &= ~(1<<5);      // ble 2M
        val_27D &= ~(1<<6);      // ble long range

        val_281 &= ~(1<<8);      // ble 4M
        val_281 &= ~(1<<9);      // mhdt bw2M
        val_281 &= ~(1<<10);     // mhdt bw4M

        val_280 &= ~(1<<15);     // chsd
    }

    btdrv_write_rf_reg(0x27D, val_27D);
    btdrv_write_rf_reg(0x281, val_281);
    btdrv_write_rf_reg(0x280, val_280);
}

void bt_drv_rf_set_hdt_hw_agc_enable(bool enable)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(0x1170, &val);
    if(enable)
    {
        val |= (1<<1);
    }
    else
    {
        val &= ~(1<<1);
    }
    btdrv_write_rf_reg(0x1170, val);
}

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val = 0;
    btdrv_read_rf_reg(RF_REG_SYNC_AGC,&val);
    if(enable)
    {
        //open rf new sync agc mode
        val |= (1<<10);
    }
    else
    {
        //close rf new sync agc mode
        val &= ~(1<<10);
    }
    btdrv_write_rf_reg(RF_REG_SYNC_AGC,val);
}

struct TX_PWR_CALIB_ITEM
{
    uint16_t predrv;
    float pwr_dbm;
};

const struct TX_PWR_CALIB_ITEM tx_pwr_calib[] =
{
    {0x0,   -0.0},
    {0x1,   -0.18},
    {0x2,   -0.35},
    {0x4,   -0.66},
    {0x5,   -0.83},
    {0x6,   -0.98},
    {0x7,   -1.15},
    {0x8,   -1.34},
    {0xA,   -1.63},
    {0xB,   -1.78},
    {0xD,   -2.05},
    {0xE,   -2.18},
    {0xF,   -2.33},
    {0x11,  -2.62},
    {0x12,  -2.74},
    {0x14,  -2.98},
    {0x16,  -3.21},
    {0x17,  -3.37},
    {0x19,  -3.61},
    {0x1B,  -3.83},
    {0x1D,  -4.06},
    {0x1F,  -4.26},
    {0x21,  -4.45},
    {0x23,  -4.65},
    {0x25,  -4.85},
    {0x27,  -5.05},
    {0x28,  -5.18},
    {0x2A,  -5.38},
    {0x2C,  -5.56},
    {0x2F,  -5.82},
    {0x31,  -6.01},
    {0x33,  -6.19},
    {0x36,  -6.42},
    {0x38,  -6.62},
    {0x3A,  -6.77},
    {0x3D,  -7.02},
    {0x3F,  -7.16},
    {0x45,  -7.38},
    {0x48,  -7.61},
    {0x4B,  -7.82},
    {0x4E,  -8.04},
    {0x51,  -8.24},
    {0x53,  -8.38},
    {0x56,  -8.57},
    {0x59,  -8.80},
    {0x5D,  -9.05},
    {0x60,  -9.20},
    {0x63,  -9.40},
    {0x66,  -9.57},
    {0x6A,  -9.81},
    {0x6E,  -10.03},
    {0x71,  -10.20},
    {0x75,  -10.43},
    {0x78,  -10.58},
    {0x7C,  -10.80},
    {0x7F,  -10.94},
    {0x90,  -11.20},
    {0x94,  -11.40},
    {0x98,  -11.59},
    {0x9C,  -11.78},
    {0xA1,  -11.97},
    {0xA6,  -12.19},
    {0xAA,  -12.37},
    {0xAF,  -12.59},
    {0xB4,  -12.82},
    {0xB9,  -13.02},
    {0xBE,  -13.19},
    {0xC6,  -13.39},
    {0xCB,  -13.60},
    {0xD0,  -13.78},
    {0xD6,  -13.99},
    {0xDB,  -14.19},
    {0xE2,  -14.41},
    {0xE7,  -14.58},
    {0xEE,  -14.82},
    {0xF4,  -15.00},
    {0xFA,  -15.19},
    {0xFF,  -15.35},
    {0x131, -15.59},
    {0x138, -15.80},
    {0x13F, -16.01},
    {0x149, -16.19},
    {0x150, -16.40},
    {0x158, -16.62},
    {0x15F, -16.80},
    {0x168, -17.01},
    {0x170, -17.22},
    {0x178, -17.41},
    {0x17F, -17.57},
    {0x194, -17.80},
    {0x19D, -18.01},
    {0x1A7, -18.21},
    {0x1AF, -18.39},
    {0x1B9, -18.60},
    {0x1C6, -18.81},
    {0x1D0, -19.02},
    {0x1D9, -19.20},
    {0x1E4, -19.40},
    {0x1EF, -19.60},
    {0x1F9, -19.80},
    {0x1FF, -19.90},
};

void btdrv_compensate_txpower(uint16_t txgain_tbl_predrv, uint8_t idx, float diff_pwr, uint16_t addr_base)
{
    float current_pwr = 0;
    POSSIBLY_UNUSED uint16_t current_predrv = 0;
    float target_tx_pwr = 0;
    uint16_t tbl_size;
    float current_diff_power = 100;
    uint16_t min_diff_power_num = 0;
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
            } else if (tx_pwr_calib[i].predrv > txgain_tbl_predrv) {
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
                min_diff_power_num = j - 1;
                break;
            }
        }
    }

    BT_DRV_TRACE(0,"idx:%d predrv:%x", idx, tx_pwr_calib[min_diff_power_num].predrv);
    BTRF_REG_SET_FIELD((addr_base + idx), 0x1FF, 3, tx_pwr_calib[min_diff_power_num].predrv);
    min_diff_power_num = 100;

exit:
    return;
}
