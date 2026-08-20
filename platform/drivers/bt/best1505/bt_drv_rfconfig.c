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
#include "bt_drv_1505_internal.h"
#include "bt_drv_1505_config.h"
#include "bt_1505_reg_map.h"
#define XTAL_FCAP_MAX_STEP                         (0x40)
#define XTAL_FCAP_NORMAL_IN_SHIFT                  0
#define XTAL_FCAP_NORMAL_IN_MASK                   (0xFF << XTAL_FCAP_NORMAL_IN_SHIFT)
#define XTAL_FCAP_NORMAL_IN(n)                     BITFIELD_VAL(XTAL_FCAP_NORMAL_IN, n)
#define XTAL_FCAP_NORMAL_OUT_SHIFT                 0
#define XTAL_FCAP_NORMAL_OUT_MASK                  (0xFF << XTAL_FCAP_NORMAL_OUT_SHIFT)
#define XTAL_FCAP_NORMAL_OUT(n)                    BITFIELD_VAL(XTAL_FCAP_NORMAL_OUT, n)

static uint16_t xtal_fcap = DEFAULT_XTAL_FCAP;
static uint16_t init_xtal_fcap = DEFAULT_XTAL_FCAP;

struct RF_SYS_INIT_ITEM
{
    uint16_t reg;
    uint16_t set;
    uint16_t mask;
    uint16_t delay;
};

struct TX_PWR_SELECT_ITEM
{
    float pwr_dbm;
    uint16_t tx_gain_tbl0;
    uint16_t tx_gain_tbl1;
    uint16_t tx_gain_tbl2;
    uint8_t pa_sel;
};

struct TX_5G_GAIN_TBL_ADDR
{
    uint16_t tx_gain_gain0_addr;
    uint16_t tx_gain_gain1_addr;
};

struct TX_5G_PWR_SELECT_ITEM
{
    int8_t pwr_dbm;
    uint16_t tx_gain_tbl0;
    uint16_t tx_gain_tbl1;
};

#if !defined (__HW_AGC__) && !defined(BT_RF_I2V_BYPASS)
#error "sw agc dont support i2v mode."
#endif

#define TX_PWR_1P2_PA           (1 << 0)
#define TX_PWR_1P8_PA           (1 << 1)

static const struct TX_PWR_SELECT_ITEM tx_pwr_select[] =
{
    {15,  0x42A8, 0x427F, 0x3AC8, TX_PWR_1P8_PA},   //15dbm
    {14,  0x4248, 0x4279, 0x3AC8, TX_PWR_1P8_PA},   //14dbm
    {13,  0x4148, 0x4279, 0x3AC8, TX_PWR_1P8_PA},   //13dbm
    {12,  0x4208, 0x427F, 0x3CC8, TX_PWR_1P2_PA},   //12dbm
    {11,  0x4208, 0x4278, 0x3CC8, TX_PWR_1P2_PA},   //11dbm
    {10,  0x4108, 0x4278, 0x3CC8, TX_PWR_1P2_PA},   //10dbm
    {9,   0x4088, 0x4278, 0x3CC8, TX_PWR_1P2_PA},   //9dbm
    {8,   0x40A9, 0x4277, 0x3CC8, TX_PWR_1P2_PA},   //8dbm
    {7,   0x40AC, 0x4277, 0x3CC8, TX_PWR_1P2_PA},   //7dbm
    {6,   0x408D, 0x4276, 0x3CC8, TX_PWR_1P2_PA},   //6dbm
    {5,   0x408E, 0x4276, 0x3CC8, TX_PWR_1P2_PA},   //5dbm
    {4,   0x408E, 0x4275, 0x3CC8, TX_PWR_1P2_PA},   //4dbm
    {3,   0x4091, 0x4275, 0x3CC8, TX_PWR_1P2_PA},   //3dbm
    {2,   0x4051, 0x4275, 0x3CC8, TX_PWR_1P2_PA},   //2dbm
    {1,   0x4050, 0x4274, 0x3CC8, TX_PWR_1P2_PA},   //1dbm
    {0,   0x4053, 0x4274, 0x3CC8, TX_PWR_1P2_PA},   //0dbm
    {-1,  0x4052, 0x4273, 0x3CC8, TX_PWR_1P2_PA},   //-1dbm
    {-2,  0x4055, 0x4273, 0x3CC8, TX_PWR_1P2_PA},   //-2dbm
    {-3,  0x4059, 0x4273, 0x3CC8, TX_PWR_1P2_PA},   //-3dbm
    {-4,  0x405D, 0x4273, 0x3CC8, TX_PWR_1P2_PA},   //-4dbm
    {-5,  0x403D, 0x4273, 0x3CC8, TX_PWR_1P2_PA},   //-5dbm
};

static const struct TX_5G_GAIN_TBL_ADDR bt_tx_5g_gain_addr[16][8] =
{
    // chl 0-24  5151M-5199M
    {
        {0x1073, 0x10F3},
        {0x1074, 0x10F4},
        {0x1075, 0x10F5},
        {0x1076, 0x10F6},
        {0x1077, 0x10F7},
        {0x1078, 0x10F8},
        {0x1079, 0x10F9},
        {0x107A, 0x10FA},
    },
    // chl 25-49  5726M-5774M
    {
        {0x107B, 0x10FB},
        {0x107C, 0x10FC},
        {0x107D, 0x10FD},
        {0x107E, 0x10FE},
        {0x107F, 0x10FF},
        {0x1080, 0x1100},
        {0x1081, 0x1101},
        {0x1082, 0x1102},
    },
    // chl 50-74  5726M-5774M
    {
        {0x1083, 0x1103},
        {0x1084, 0x1104},
        {0x1085, 0x1105},
        {0x1086, 0x1106},
        {0x1087, 0x1107},
        {0x1088, 0x1108},
        {0x1089, 0x1109},
        {0x108A, 0x110A},
    },
    // chl 75-99  5776M-5824M
    {
        {0x108B, 0x110B},
        {0x108C, 0x110C},
        {0x108D, 0x110D},
        {0x108E, 0x110E},
        {0x108F, 0x110F},
        {0x1090, 0x1110},
        {0x1091, 0x1111},
        {0x1092, 0x1112},
    },
    // chl 100-124  5826M-5874M
    {
        {0x1093, 0x1113},
        {0x1094, 0x1114},
        {0x1095, 0x1115},
        {0x1096, 0x1116},
        {0x1097, 0x1117},
        {0x1098, 0x1118},
        {0x1099, 0x1119},
        {0x109A, 0x111A},
    },
    // chl 125-149  5926M-5974M
    {
        {0x109B, 0x111B},
        {0x109C, 0x111C},
        {0x109D, 0x111D},
        {0x109E, 0x111E},
        {0x109F, 0x111F},
        {0x10A0, 0x1120},
        {0x10A1, 0x1121},
        {0x10A2, 0x1122},
    },
    // chl 150-174  5976M-6024M
    {
        {0x10A3, 0x1123},
        {0x10A4, 0x1124},
        {0x10A5, 0x1125},
        {0x10A6, 0x1126},
        {0x1173, 0x1127},
        {0x10A8, 0x1128},
        {0x10A9, 0x1129},
        {0x10AA, 0x112A},
    },
    // chl 175-199  6026M-6074M
    {
        {0x10AB, 0x112B},
        {0x10AC, 0x112C},
        {0x10AD, 0x112D},
        {0x10AE, 0x112E},
        {0x10AF, 0x112F},
        {0x10B0, 0x1130},
        {0x10B1, 0x1131},
        {0x10B2, 0x1132},
    },
    // chl 200-224  6076M-6124M
    {
        {0x10B3, 0x1133},
        {0x10B4, 0x1134},
        {0x10B5, 0x1135},
        {0x10B6, 0x1136},
        {0x10B7, 0x1137},
        {0x10B8, 0x1138},
        {0x10B9, 0x1139},
        {0x10BA, 0x113A},
    },
    // chl 225-249  6126M-6174M
    {
        {0x10BB, 0x113B},
        {0x10BC, 0x113C},
        {0x10BD, 0x113D},
        {0x10BE, 0x113E},
        {0x10BF, 0x113F},
        {0x10C0, 0x1140},
        {0x10C1, 0x1141},
        {0x10C2, 0x1142},
    },
    // chl 250-274  6176M-6224M
    {
        {0x10C3, 0x1143},
        {0x10C4, 0x1144},
        {0x10C5, 0x1145},
        {0x10C6, 0x1146},
        {0x10C7, 0x1147},
        {0x10C8, 0x1148},
        {0x10C9, 0x1149},
        {0x10CA, 0x114A},
    },
    // chl 275-299  6226M-6274M
    {
        {0x10CB, 0x114B},
        {0x10CC, 0x114C},
        {0x10CD, 0x114D},
        {0x10CE, 0x114E},
        {0x10CF, 0x114F},
        {0x10D0, 0x1150},
        {0x10D1, 0x1151},
        {0x10D2, 0x1152},
    },
    // chl 300-324  6276M-6324M
    {
        {0x10D3, 0x1153},
        {0x10D4, 0x1154},
        {0x10D5, 0x1155},
        {0x10D6, 0x1156},
        {0x10D7, 0x1157},
        {0x10D8, 0x1158},
        {0x10D9, 0x1159},
        {0x10DA, 0x115A},
    },
    // chl 325-349  6326M-6374M
    {
        {0x10DB, 0x115B},
        {0x10DC, 0x115C},
        {0x10DD, 0x115D},
        {0x10DE, 0x115E},
        {0x10DF, 0x115F},
        {0x10E0, 0x1160},
        {0x10E1, 0x1161},
        {0x10E2, 0x1162},
    },
    // chl 350-374  6376-6424
    {
        {0x10E3, 0x1163},
        {0x10E4, 0x1164},
        {0x10E5, 0x1165},
        {0x10E6, 0x1166},
        {0x10E7, 0x1167},
        {0x10E8, 0x1168},
        {0x10E9, 0x1169},
        {0x10EA, 0x116A},
    },
    // chl 375-399  6426-6474
    {
        {0x10EB, 0x116B},
        {0x10EC, 0x116C},
        {0x10ED, 0x116D},
        {0x10EE, 0x116E},
        {0x10EF, 0x116F},
        {0x10F0, 0x1170},
        {0x10F1, 0x1171},
        {0x10F2, 0x1172},
    },
};

static const struct TX_5G_PWR_SELECT_ITEM bt_5g_tx_pwr_select[20] =
{
    {14,  0x4FEC, 0x8F7A},   //14dbm
    {13,  0x4D25, 0x8F7F},   //13dbm
    {12,  0x4D24, 0x8F7E},   //12dbm
    {11,  0x4D24, 0x8F79},   //11dbm
    {10,  0x4D27, 0x8F7A},   //10dbm
    {9,   0x4D27, 0x8F77},   //9dbm
    {8,   0x4D27, 0x8F75},   //8dbm
    {7,   0x4D28, 0x8F74},   //7dbm
    {6,   0x4D28, 0x8F73},   //6dbm
    {5,   0x4D26, 0x8F72},   //5dbm
    {4,   0x4D21, 0x8F71},   //4dbm
    {3,   0x4D23, 0x8F71},   //3dbm
    {2,   0x4D26, 0x8F71},   //2dbm
    {1,   0x4D08, 0x8F71},   //1dbm
    {0,   0x4D0B, 0x8F71},   //0dbm
    {-1,  0x4D0E, 0x8F71},   //-1dbm
    {-2,  0x4D11, 0x8F71},   //-2dbm
    {-3,  0x4D16, 0x8F71},   //-3dbm
    {-4,  0x4D1A, 0x8F71},   //-4dbm
    {-5,  0x4D1F, 0x8F71},   //-5dbm
};

const uint16_t rf_init_tbl_1[][3] =
{
    {0x0003, 0x0111, 0},
    {0x0004, 0x0100, 0},
    {0x0006, 0x0201, 0},
    {0x0008, 0x0003, 0},
    {0x0009, 0x0003, 0},
    {0x000A, 0x0300, 0},
    {0x000C, 0x0106, 0},
    {0x001B, 0x4866, 0},
    {0x001E, 0x0000, 0},
    {0x0023, 0x00B0, 0},
    {0x0024, 0x1000, 0},
    {0x0025, 0x8047, 0},
    {0x0082, 0x1880, 0},
    {0x0083, 0x1FE0, 0},
    {0x0087, 0x0F34, 0},
    {0x0088, 0x1010, 0},
    {0x0089, 0x1022, 0},
    {0x008A, 0x1112, 0},
    {0x008B, 0x1110, 0},
    {0x0092, 0x200F, 0},
    {0x0093, 0x0093, 0},
    {0x0094, 0x0444, 0},
    {0x0097, 0x6286, 0},
    {0x0098, 0x0002, 0},
    {0x009B, 0x578D, 0},
    {0x009C, 0x0000, 0},
    {0x009E, 0xA060, 0},
    {0x009F, 0xF601, 0},
    {0x00A1, 0x7874, 0},
    {0x00A4, 0x8044, 0},
    {0x00A5, 0x0048, 0},
    {0x00A6, 0x0000, 0},
    {0x00C1, 0x2D00, 0},
    {0x00C2, 0x8050, 0},
    {0x00C4, 0x0001, 0},
    {0x00CB, 0x0204, 0},
    {0x00D1, 0x1006, 0},
    {0x00DE, 0x0600, 0},
    {0x00DD, 0x0E66, 0},
    {0x00E0, 0x0100, 0},
    {0x0101, 0x0780, 0},
    {0x0103, 0x0700, 0},
    {0x01E5, 0x0208, 0},
    {0x01EC, 0x0300, 0},
    {0x1001, 0x0007, 0},
    {0x100A, 0x004A, 0},
    {0x1023, 0x0295, 0},
    {0x1051, 0x0201, 0},
    {0x1052, 0x0010, 0},
    {0x1053, 0x0101, 0},
    {0x1054, 0x0311, 0},
    {0x1055, 0x0110, 0},
    {0x1056, 0x0111, 0},
    {0x1057, 0x0011, 0},
    {0x1058, 0x0212, 0},
    {0x1059, 0x0210, 0},
    {0x105A, 0x0010, 0},
    {0x105D, 0x0000, 0},
    {0x105E, 0x3203, 0},
    {0x1060, 0x0002, 0},
    {0x1061, 0x0002, 0},
    {0x1062, 0x0003, 0},
    {0x1063, 0x0003, 0},
    {0x1064, 0x0000, 0},
    {0x1066, 0x0106, 0},
    {0x1067, 0x0060, 0},
    {0x106B, 0x3884, 0},
    {0x106C, 0x0606, 0},
    {0x106F, 0x0037, 0},
    {0x1070, 0x61C0, 0},
    {0x1071, 0x0011, 0},
    {0x118C, 0x9CF8, 0},
    {0x118D, 0x0927, 0},
    {0x118E, 0x6009, 0},
    {0x1190, 0x3000, 0},
    {0x1191, 0x060C, 0},
    {0x1193, 0x4660, 0},
    {0x1194, 0x0CC8, 0},
    {0x1197, 0x0510, 0},
    {0x1198, 0x2014, 0},
    {0x1199, 0x1040, 0},
    {0x119A, 0x8088, 0},
    {0x119B, 0x0888, 0},
    {0x119D, 0x3BC1, 0},
    {0x119E, 0xFCF0, 0},
    {0x119F, 0x0FFF, 0},
    {0x11A0, 0x0FBF, 0},
    {0x11A1, 0x555F, 0},
    {0x11A2, 0x16E5, 0},
    {0x12BD, 0x1FE0, 0},
    {0x1342, 0xD6CE, 0},
    {0x1343, 0xE6DE, 0},
    {0x134C, 0x36E4, 0},
    {0x1350, 0x83BD, 0},
    {0x1389, 0x0020, 0},
    {0x1370, 0x0000, 0},
    {0x200E, 0x2800, 0},
    {0x207F, 0x1000, 0},
    {0x20B0, 0x04E0, 0},

    // [i2v bypass 2g 0427-1]
    // ===== gain0 (i2v bypass) =====
    {0x0041, 0x00A7, 0},
    {0x005F, 0x00A7, 0},
    {0x0039, 0xD92E, 0},
    {0x0067, 0xD92E, 0},
    {0x124A, 0xFF00, 0},
    {0x0133, 0xFF00, 0},
    {0x013B, 0x6000, 0},

    // ===== gain1 (i2v bypass) =====
    {0x0042, 0x0087, 0},
    {0x0060, 0x0087, 0},
    {0x003A, 0xC1EE, 0},
    {0x0068, 0xC1EE, 0},
    {0x124B, 0xFF00, 0},
    {0x0134, 0xFF00, 0},
    {0x013C, 0x6000, 0},

    // ===== gain2 (i2v bypass) =====
    {0x0043, 0x0083, 0},
    {0x0061, 0x0083, 0},
    {0x003B, 0x41EE, 0},
    {0x0069, 0x41EE, 0},
    {0x124C, 0xFF00, 0},
    {0x0135, 0xFF00, 0},
    {0x013D, 0x6000, 0},

    // ===== gain3 (i2v bypass) =====
    {0x0044, 0x0281, 0},
    {0x0062, 0x0281, 0},
    {0x003C, 0x41EE, 0},
    {0x006A, 0x41EE, 0},
    {0x124D, 0xFF00, 0},
    {0x0136, 0xFF00, 0},
    {0x013E, 0x6000, 0},

    // ===== gain4 (i2v bypass) =====
    {0x0045, 0x0080, 0},
    {0x0063, 0x0080, 0},
    {0x003D, 0x01EF, 0},
    {0x006B, 0x01EF, 0},
    {0x124E, 0xFF00, 0},
    {0x0137, 0xFF00, 0},
    {0x013F, 0x6000, 0},

    // ===== gain5 (i2v bypass) =====
    {0x0046, 0x0480, 0},
    {0x0064, 0x0480, 0},
    {0x003E, 0x01EF, 0},
    {0x006C, 0x01EF, 0},
    {0x124F, 0xFF00, 0},
    {0x0138, 0xFF00, 0},
    {0x0140, 0x6000, 0},

    // ===== gain6 (i2v bypass) =====
    {0x0047, 0x0480, 0},
    {0x0065, 0x0480, 0},
    {0x003F, 0x05EF, 0},
    {0x006D, 0x05EF, 0},
    {0x1250, 0xFF00, 0},
    {0x0139, 0xFF00, 0},
    {0x0141, 0x6000, 0},

    // ===== gain7 (i2v bypass) =====
    {0x0048, 0x0480, 0},
    {0x0066, 0x0480, 0},
    {0x0040, 0x03EF, 0},
    {0x006E, 0x03EF, 0},
    {0x1251, 0xFF00, 0},
    {0x013A, 0xFF00, 0},
    {0x0142, 0x6000, 0},

    // [5g rxgain table nonbypass]
    // ===== gain0 =====
    {0x117C, 0x601F, 0},
    {0x1174, 0x601F, 0},
    {0x12AC, 0x19C6, 0},
    {0x1252, 0x19C6, 0},
    {0x12A4, 0x5082, 0},
    {0x1294, 0x5041, 0},
    {0x1284, 0x5082, 0},
    {0x129C, 0x5021, 0},

    // ===== gain1 =====
    {0x117D, 0x601B, 0},
    {0x1175, 0x601B, 0},
    {0x12AD, 0x1946, 0},
    {0x1253, 0x1946, 0},
    {0x12A5, 0x5082, 0},
    {0x1295, 0x5041, 0},
    {0x1285, 0x5082, 0},
    {0x129D, 0x5021, 0},

    // ===== gain2 =====
    {0x117E, 0x600B, 0},
    {0x1176, 0x600B, 0},
    {0x12AE, 0x1946, 0},
    {0x1254, 0x1946, 0},
    {0x12A6, 0x5082, 0},
    {0x1296, 0x5041, 0},
    {0x1286, 0x5082, 0},
    {0x129E, 0x5021, 0},

    // ===== gain3 =====
    {0x117F, 0x6009, 0},
    {0x1177, 0x6009, 0},
    {0x12AF, 0x1846, 0},
    {0x1255, 0x1846, 0},
    {0x12A7, 0x50B8, 0},
    {0x1297, 0x505C, 0},
    {0x1287, 0x50B8, 0},
    {0x129F, 0x502E, 0},

    // ===== gain4 =====
    {0x1180, 0x6020, 0},
    {0x1178, 0x6020, 0},
    {0x12B0, 0x1847, 0},
    {0x1256, 0x1847, 0},
    {0x12A8, 0x50B8, 0},
    {0x1298, 0x505C, 0},
    {0x1288, 0x50B8, 0},
    {0x12A0, 0x502E, 0},

    // ===== gain5 =====
    {0x1181, 0x6060, 0},
    {0x1179, 0x6060, 0},
    {0x12B1, 0x1747, 0},
    {0x1257, 0x1747, 0},
    {0x12A9, 0x50FF, 0},
    {0x1299, 0x5082, 0},
    {0x1289, 0x50FF, 0},
    {0x12A1, 0x5041, 0},

    // ===== gain6 =====
    {0x1182, 0x6060, 0},
    {0x117A, 0x6060, 0},
    {0x12B2, 0x1647, 0},
    {0x1258, 0x1647, 0},
    {0x12AA, 0x50FF, 0},
    {0x129A, 0x50B8, 0},
    {0x128A, 0x50FF, 0},
    {0x12A2, 0x505C, 0},

    // ===== gain7 =====
    {0x1183, 0x6060, 0},
    {0x117B, 0x6060, 0},
    {0x12B3, 0x1647, 0},
    {0x1259, 0x1647, 0},
    {0x12AB, 0x50FF, 0},
    {0x129B, 0x50B8, 0},
    {0x128B, 0x50FF, 0},
    {0x12A3, 0x505C, 0},

    // [i2v bypass 2g 0521]
    // ===== gain0 =====
    {0x117C, 0x501F, 0},
    {0x1174, 0x501F, 0},
    {0x12AC, 0x19C6, 0},
    {0x1252, 0x19C6, 0},
    {0x12A4, 0x5040, 0},
    {0x1294, 0x5020, 0},
    {0x1284, 0x5040, 0},
    {0x129C, 0x5010, 0},

    // ===== gain1 =====
    {0x117D, 0x501B, 0},
    {0x1175, 0x501B, 0},
    {0x12AD, 0x1946, 0},
    {0x1253, 0x1946, 0},
    {0x12A5, 0x5040, 0},
    {0x1295, 0x5020, 0},
    {0x1285, 0x5040, 0},
    {0x129D, 0x5010, 0},

    // ===== gain2 =====
    {0x117E, 0x380B, 0},
    {0x1176, 0x380B, 0},
    {0x12AE, 0x1946, 0},
    {0x1254, 0x1946, 0},
    {0x12A6, 0x5040, 0},
    {0x1296, 0x5020, 0},
    {0x1286, 0x5040, 0},
    {0x129E, 0x5010, 0},

    // ===== gain3 =====
    {0x117F, 0x2809, 0},
    {0x1177, 0x2809, 0},
    {0x12AF, 0x1846, 0},
    {0x1255, 0x1846, 0},
    {0x12A7, 0x505A, 0},
    {0x1297, 0x502D, 0},
    {0x1287, 0x505A, 0},
    {0x129F, 0x5017, 0},

    // ===== gain4 =====
    {0x1180, 0x2800, 0},
    {0x1178, 0x2800, 0},
    {0x12B0, 0x1947, 0},
    {0x1256, 0x1947, 0},
    {0x12A8, 0x5040, 0},
    {0x1298, 0x5020, 0},
    {0x1288, 0x5040, 0},
    {0x12A0, 0x5010, 0},

    // ===== gain5 =====
    {0x1181, 0x2860, 0},
    {0x1179, 0x2860, 0},
    {0x12B1, 0x1847, 0},
    {0x1257, 0x1847, 0},
    {0x12A9, 0x505A, 0},
    {0x1299, 0x502D, 0},
    {0x1289, 0x505A, 0},
    {0x12A1, 0x5017, 0},

    // ===== gain6 =====
    {0x1182, 0x28A0, 0},
    {0x117A, 0x28A0, 0},
    {0x12B2, 0x1747, 0},
    {0x1258, 0x1747, 0},
    {0x12AA, 0x5080, 0},
    {0x129A, 0x5040, 0},
    {0x128A, 0x5080, 0},
    {0x12A2, 0x5020, 0},

    // ===== gain7 =====
    {0x1183, 0x28E0, 0},
    {0x117B, 0x28E0, 0},
    {0x12B3, 0x1547, 0},
    {0x1259, 0x1547, 0},
    {0x12AB, 0x50FF, 0},
    {0x129B, 0x5080, 0},
    {0x128B, 0x50FF, 0},
    {0x12A3, 0x5040, 0},
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
    //[1505 hwagc ctrl rf_sync lock]
    //hwagc_ctrl 2.4G
    {0x0209, 0x8155, 0},
    {0x020B, 0x00A8, 0},
    {0x020C, 0x00A8, 0},
    {0x020D, 0x0060, 0},
    {0x020E, 0x00F0, 0},
    {0x020F, 0x0006, 0},
    {0x0210, 0x0258, 0},
    {0x0211, 0x00A8, 0},
    {0x0212, 0x00A8, 0},
    {0x0213, 0x0060, 0},
    {0x0214, 0x00F0, 0},
    {0x0215, 0x0505, 0},
    {0x0216, 0x057F, 0},
    {0x0217, 0x4C01, 0},
    {0x021C, 0x3B00, 0},
    {0x027D, 0x0078, 0},
    {0x027E, 0x10B4, 0},
    {0x027F, 0x10B4, 0},
    {0x0280, 0x10B4, 0},
    {0x0281, 0xEFC0, 0},
    {0x0282, 0x003C, 0},
    {0x0283, 0x0060, 0},
    {0x0284, 0x003C, 0},
    {0x0287, 0x013B, 0},
    {0x0288, 0x00AD, 0},
    {0x028C, 0x003C, 0},
    {0x028D, 0x003C, 0},
    {0x028E, 0x0060, 0},
    {0x0292, 0x7F04, 0},
    {0x0293, 0x7F7F, 0},
    {0x0294, 0x0000, 0},
    {0x0295, 0x10B4, 0},
    {0x0296, 0x10B4, 0},
    {0x0297, 0x10B4, 0},
    {0x0298, 0x10B4, 0},
    {0x0299, 0x10B4, 0},
    {0x029A, 0x10B4, 0},
    {0x029B, 0x10B4, 0},
    {0x029C, 0x10B4, 0},
    {0x02DD, 0x7000, 0},

    //hwagc_ctrl 5G
    {0x0309, 0x8133, 0},
    {0x030B, 0x00A8, 0},
    {0x030C, 0x00A8, 0},
    {0x030D, 0x0060, 0},
    {0x030E, 0x00F0, 0},
    {0x030F, 0x0006, 0},
    {0x0310, 0x0258, 0},
    {0x0311, 0x00A8, 0},
    {0x0312, 0x00A8, 0},
    {0x0313, 0x0060, 0},
    {0x0314, 0x00F0, 0},
    {0x0315, 0x0505, 0},
    {0x0316, 0x057F, 0},
    {0x0317, 0x4C01, 0},
    {0x031C, 0x3B00, 0},
    {0x037D, 0x0078, 0},
    {0x037E, 0x10B4, 0},
    {0x037F, 0x10B4, 0},
    {0x0380, 0x10B4, 0},
    {0x0381, 0xEFC0, 0},
    {0x0382, 0x003C, 0},
    {0x0383, 0x0060, 0},
    {0x0384, 0x003C, 0},
    {0x0387, 0x013B, 0},
    {0x0388, 0x00AD, 0},
    {0x038C, 0x003C, 0},
    {0x038D, 0x003C, 0},
    {0x038E, 0x0060, 0},
    {0x0392, 0x7F04, 0},
    {0x0393, 0x7F7F, 0},
    {0x0394, 0x0000, 0},
    {0x0395, 0x10B4, 0},
    {0x0396, 0x10B4, 0},
    {0x0397, 0x10B4, 0},
    {0x0398, 0x10B4, 0},
    {0x0399, 0x10B4, 0},
    {0x039A, 0x10B4, 0},
    {0x039B, 0x10B4, 0},
    {0x039C, 0x10B4, 0},
    {0x03DD, 0x7000, 0},


    //[hwagc gain table 0506]
    // ===== gain0 (i2v bypass) =====
    {0x021D, 0x00A7, 0},
    {0x021E, 0xD92E, 0},
    // ===== gain1 (i2v bypass) =====
    {0x0220, 0x0087, 0},
    {0x0221, 0xC1EE, 0},
    // ===== gain2 (i2v bypass) =====
    {0x0223, 0x0083, 0},
    {0x0224, 0x41EE, 0},

    // ===== gain3 (i2v bypass) =====
    {0x0226, 0x0281, 0},
    {0x0227, 0x41EE, 0},
    // ===== gain4 (i2v bypass) =====
    {0x0229, 0x0080, 0},
    {0x022A, 0x01EF, 0},
    // ===== gain5 (i2v bypass) =====
    {0x022C, 0x0480, 0},
    {0x022D, 0x01EF, 0},
    // ===== gain6 (i2v bypass) =====
    {0x022F, 0x0480, 0},
    {0x0230, 0x05EF, 0},

    // ===== gain7 (i2v bypass) =====
    {0x0232, 0x0480, 0},
    {0x0233, 0x03EF, 0},

    //gain offset
    {0x0235, 0x3237, 0},
    {0x0236, 0x2027, 0},
    {0x0237, 0x1418, 0},
    {0x0238, 0x0A10, 0},

    //jump
    {0x0239, 0xACA4, 0},
    {0x023A, 0xBBB3, 0},
    {0x023B, 0xC2BE, 0},
    {0x023C, 0x00C8, 0},

    //jp offset edr3m
    {0x021A, 0x0009, 0},

    //hdt swagc timing 0527
    {0x00AB, 0x2020, 0},
    {0x1399, 0x0023, 0},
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

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP_IN, &val);
    val = (val & ~XTAL_FCAP_NORMAL_IN_MASK) |
          ((current_val << XTAL_FCAP_NORMAL_IN_SHIFT) & XTAL_FCAP_NORMAL_IN_MASK);
    btdrv_write_rf_reg(RF_REG_XTAL_FCAP_IN, val);
    btdrv_read_rf_reg(RF_REG_XTAL_FCAP_OUT, &val);
    val = (val & ~XTAL_FCAP_NORMAL_OUT_MASK) |
          ((current_val << XTAL_FCAP_NORMAL_OUT_SHIFT) & XTAL_FCAP_NORMAL_OUT_MASK);
    btdrv_write_rf_reg(RF_REG_XTAL_FCAP_OUT, val);
}

void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_XTAL_FCAP_IN, &val);
    val = (val & XTAL_FCAP_NORMAL_IN_MASK) >> XTAL_FCAP_NORMAL_IN_SHIFT;
    bt_drv_rf_set_xtal_fcap(val, fcap, XTAL_FCAP_MAX_STEP, bt_drv_rf_set_xtal_fcap_real);
    btdrv_read_rf_reg(RF_REG_XTAL_FCAP_OUT, &val);
    val = (val & XTAL_FCAP_NORMAL_OUT_MASK) >> XTAL_FCAP_NORMAL_OUT_SHIFT;
    bt_drv_rf_set_xtal_fcap(val, fcap, XTAL_FCAP_MAX_STEP, bt_drv_rf_set_xtal_fcap_real);
    xtal_fcap = fcap;
    init_xtal_fcap = xtal_fcap;
}

uint32_t btdrv_rf_get_xtal_fcap(void)
{
    return xtal_fcap;
}

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    // Config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_8DBM;//in dbm

    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_10DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_2DBM;//in dbm

    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_14DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_10DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_2DBM;//in dbm

    btdrv_rf_customer_config.bt_tx_5g_idx3_pwr = TX_PWR_8DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx2_pwr = TX_PWR_6DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx1_pwr = TX_PWR_3DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_5g_idx0_pwr = TX_PWR_0DBM;//in dbm

    // Init BT and BLE tx max power
    btdrv_rf_customer_config.bt_tx_max_pwr = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_rf_customer_config.le_tx_max_pwr = btdrv_rf_customer_config.le_tx_idx3_pwr;

    // Init BT convert table for BTC
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.bt_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.bt_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.bt_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.bt_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.bt_tx_max_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.bt_tx_max_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.bt_tx_max_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.bt_tx_max_pwr;

    // Init BLE convert table for BTC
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
    // btdrv_hdt_hb_txpwr_conv_tbl[0] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[1] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[2] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[3] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[4] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[5] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[6] = 0;
    // btdrv_hdt_hb_txpwr_conv_tbl[7] = 0;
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

static void bt_rf_txpwr_reg_get(uint8_t idx, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX0_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX0_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX1_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX1_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX2_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX2_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX3_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX3_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX3_REG;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX4_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX4_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX4_REG;
            break;
        case TX_PWR_IDX_6:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX6_REG;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX6_REG;
            *txgain_tbl2 = RF_BT_TX_PWR_TBL2_IDX6_REG;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void ble_rf_txpwr_reg_get(uint8_t idx, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX0_REG;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX0_REG;
            *txgain_tbl2 = RF_LE_TX_PWR_TBL2_IDX0_REG;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX1_REG;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX1_REG;
            *txgain_tbl2 = RF_LE_TX_PWR_TBL2_IDX1_REG;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX2_REG;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX2_REG;
            *txgain_tbl2 = RF_LE_TX_PWR_TBL2_IDX2_REG;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX3_REG;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX3_REG;
            *txgain_tbl2 = RF_LE_TX_PWR_TBL2_IDX3_REG;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_5g_rf_txpwr_reg_get(uint8_t chl, uint8_t idx, struct TX_5G_GAIN_TBL_ADDR *txgain_tbl_reg)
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

static int rf_reg_txpwr_val_get(int8_t txpwr_dbm, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint16_t *txgain_tbl2, uint8_t *pa_sel)
{
    int ret = -1;
    uint16_t i = 0;
    uint16_t tbl_size;

    tbl_size = sizeof(tx_pwr_select) / sizeof(tx_pwr_select[0]);
    for (i = 0; i < tbl_size; i++) {
        if (tx_pwr_select[i].pwr_dbm == txpwr_dbm) {
            *txgain_tbl0 = tx_pwr_select[i].tx_gain_tbl0;
            *txgain_tbl1 = tx_pwr_select[i].tx_gain_tbl1;
            *txgain_tbl2 = tx_pwr_select[i].tx_gain_tbl2;
            *pa_sel = tx_pwr_select[i].pa_sel;
            ret = 0;
            break;
        }
    }
    return ret;
}

static int bt_5g_rf_reg_txpwr_val_get(int8_t txpwr_dbm, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1)
{
    uint16_t i;
    uint16_t tbl_size = sizeof(bt_5g_tx_pwr_select) / sizeof(bt_5g_tx_pwr_select[0]);

    for (i = 0; i < tbl_size; i++) {
        if (bt_5g_tx_pwr_select[i].pwr_dbm == txpwr_dbm) {
            *txgain_tbl0 = bt_5g_tx_pwr_select[i].tx_gain_tbl0;
            *txgain_tbl1 = bt_5g_tx_pwr_select[i].tx_gain_tbl1;
            return 0;
        }
    }

    ASSERT(0, "BT_DRV:pls write correct tx pwr, dont support %ddbm", txpwr_dbm);
    return -1;
}

static void bt_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    uint16_t txgain_tbl0_val = 0;
    uint16_t txgain_tbl1_val = 0;
    uint16_t txgain_tbl2_val = 0;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;
    int ret = 0;

    bt_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    ret = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl0_val, &txgain_tbl1_val, &txgain_tbl2_val, &pa_sel);
    ASSERT(!ret, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, txgain_tbl0_val);
    btdrv_write_rf_reg(txgain_tbl1_addr, txgain_tbl1_val);
    btdrv_write_rf_reg(txgain_tbl2_addr, txgain_tbl2_val);

    BT_DRV_TRACE(7, "BT:TX pwr in:%d dbm,[reg0=0x%x,out:0x%04x][reg1=0x%x,out:0x%04x][reg2=0x%x,out:0x%04x]",
        val_in_dbm, txgain_tbl0_addr, txgain_tbl0_val, txgain_tbl1_addr, txgain_tbl1_val, txgain_tbl2_addr, txgain_tbl2_val);
}

static void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    uint16_t txgain_tbl0_val = 0;
    uint16_t txgain_tbl1_val = 0;
    uint16_t txgain_tbl2_val = 0;
    uint16_t txgain_tbl0_addr = 0;
    uint16_t txgain_tbl1_addr = 0;
    uint16_t txgain_tbl2_addr = 0;
    int ret = 0;

    ble_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr, &txgain_tbl2_addr);
    ret = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl0_val, &txgain_tbl1_val, &txgain_tbl2_val, &pa_sel);
    ASSERT(!ret, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, txgain_tbl0_val);
    btdrv_write_rf_reg(txgain_tbl1_addr, txgain_tbl1_val);
    btdrv_write_rf_reg(txgain_tbl2_addr, txgain_tbl2_val);

    BT_DRV_TRACE(7, "BLE:TX pwr in:%d dbm,[reg0=0x%x,out:0x%04x][reg1=0x%x,out:0x%04x][reg2=0x%x,out:0x%04x]",
        val_in_dbm, txgain_tbl0_addr, txgain_tbl0_val, txgain_tbl1_addr, txgain_tbl1_val, txgain_tbl2_addr, txgain_tbl2_val);
}

static void bt_drv_rf_bt_5g_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint16_t tx_gain_tbl0;
    uint16_t tx_gain_tbl1;
    struct TX_5G_GAIN_TBL_ADDR txgain_tbl_addr;
    int ret = 0;

    for (uint8_t chl = 0; chl < ARRAY_SIZE(bt_tx_5g_gain_addr); chl++) {
        bt_5g_rf_txpwr_reg_get(chl, idx, &txgain_tbl_addr);
        ret = bt_5g_rf_reg_txpwr_val_get(val_in_dbm, &tx_gain_tbl0, &tx_gain_tbl1);
        ASSERT(!ret, "BT_DRV:pls write correct tx pwr");

        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain0_addr, tx_gain_tbl0);
        btdrv_write_rf_reg(txgain_tbl_addr.tx_gain_gain1_addr, tx_gain_tbl1);
    }

    BT_DRV_TRACE(2, "BT 5G:TX pwr in:%d dbm", val_in_dbm);
}

void bt_drv_tx_pwr_init(void)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_6, cfg.bt_tx_page_pwr);
        //BLE
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
        bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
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
    const uint16_t (*rf_init_tbl_p)[3] = NULL;
    uint32_t tbl_size = 0;

    //common RF register init
    rf_init_tbl_p = &rf_init_tbl_1[0];
    tbl_size = sizeof(rf_init_tbl_1)/sizeof(rf_init_tbl_1[0]);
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

static void btdrv_tx_power_rf_comp(const uint16_t rf_tx_gain)
{
    uint16_t read_val = 0;
    const uint16_t bt_gain_addr_base = RF_BT_TX_PWR_TBL1_IDX0_REG;
    const uint16_t ble_gain_addr_base = RF_LE_TX_PWR_TBL1_IDX0_REG;
    uint16_t tx_gain_val = 0;

    for (uint8_t i = 0; i <= BT_MAX_TX_PWR_IDX; i++) {
        //bt
        btdrv_read_rf_reg((bt_gain_addr_base + i), &read_val);
        tx_gain_val = (read_val >> 4) & 0x1F;
        read_val = (uint16_t)((float)rf_tx_gain * (float)tx_gain_val / 8.0);   // The power calibration is based on 14dbm, and the other idx are linearly mapped
        BTRF_REG_SET_FIELD((bt_gain_addr_base + i), 0x1F, 4, read_val);
        //ble
        btdrv_read_rf_reg((ble_gain_addr_base + i), &read_val);
        tx_gain_val = (read_val >> 4) & 0x1F;
        read_val = (uint16_t)((float)rf_tx_gain * (float)tx_gain_val / 8.0);
        BTRF_REG_SET_FIELD((ble_gain_addr_base + i), 0x1F, 4, read_val);
    }
}

void btdrv_txpower_calib(void)
{
    uint16_t read_val = 0;
    int32_t bt_pwr_freql, bt_pwr_freqm, bt_pwr_freqh, bt_pwr_sum;
    int bt_pwr_avg = 0;

    pmu_get_efuse(PMU_EFUSE_PAGE_RF_TX_PWR, &read_val);
    TRACE(2, "%s efuse: 0x%x",__func__, read_val);
    bt_pwr_freql = read_val & 0xF;
    bt_pwr_freqm = (read_val >> 5) & 0xF;
    bt_pwr_freqh = (read_val >> 10) & 0xF;

    bt_pwr_freql = getbit(read_val, 4)  ? bt_pwr_freql : (-bt_pwr_freql);
    bt_pwr_freqm = getbit(read_val, 9)  ? bt_pwr_freqm : (-bt_pwr_freqm);
    bt_pwr_freqh = getbit(read_val, 14) ? bt_pwr_freqh : (-bt_pwr_freqh);

    bt_pwr_sum = bt_pwr_freql + bt_pwr_freqm + bt_pwr_freqh;
    if (bt_pwr_sum >= 0) {
        bt_pwr_avg = (int32_t)((bt_pwr_sum / 3.0f) + 0.5f) ;
    } else {
        bt_pwr_avg = (int32_t)((bt_pwr_sum / 3.0f) - 0.5f) ;
    }

    BT_DRV_TRACE(1, "%s  bt_pwr_avg: %d", __func__, bt_pwr_avg);

    if (bt_pwr_avg < 0) {
        if (bt_pwr_avg == -1) {
            btdrv_tx_power_rf_comp(0xD);
        } else if (bt_pwr_avg == -2) {
            btdrv_tx_power_rf_comp(0x11);
        } else if (bt_pwr_avg <= -3) {
            btdrv_tx_power_rf_comp(0x14);
        }
    } else if (bt_pwr_avg > 0) {
        if (bt_pwr_avg == 1) {
            btdrv_regop_tx_power_dig_comp(0x1DE);
        } else if (bt_pwr_avg == 2){
            btdrv_regop_tx_power_dig_comp(0x1C7);
        } else if (bt_pwr_avg == 3){
            btdrv_regop_tx_power_dig_comp(0x1A3);
        } else if (bt_pwr_avg >= 4){
            btdrv_regop_tx_power_dig_comp(0x193);
        }
    }
}