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
#include "plat_types.h"
#include "hal_i2c.h"
#include "hal_uart.h"
#include "bt_drv.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "tgt_hardware.h"
#include "bt_drv_internal.h"
#include "bt_drv_2007_internal.h"
#include "hal_chipid.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "pmu.h"
#include "iqcorrect.h"
#include "hal_btdump.h"
#include "bt_drv_iq_common.h"
#include "bt_drv_2007_config.h"
#include <string.h>
#include "nvrecord_dev.h"

#define XTAL_FCAP_NORMAL_SHIFT                  3
#define XTAL_FCAP_NORMAL_MASK                   (0x1FF << XTAL_FCAP_NORMAL_SHIFT)
#define XTAL_FCAP_NORMAL(n)                     BITFIELD_VAL(XTAL_FCAP_NORMAL, n)

static uint16_t xtal_fcap = DEFAULT_XTAL_FCAP;
static uint16_t init_xtal_fcap = DEFAULT_XTAL_FCAP;

enum BIT_OFFSET_CMD_TYPE_T
{
    BIT_OFFSET_CMD_STOP = 0,
    BIT_OFFSET_CMD_START,
    BIT_OFFSET_CMD_ACK,
};

struct TX_PWR_SELECT_ITEM
{
    float pwr_dbm;
    uint16_t tx_gain_tbl0;
    uint16_t tx_gain_tbl1;
    uint8_t pa_sel;
};

#define TX_PWR_0P7_PA           (1 << 0)
#define TX_PWR_1P2_PA           (1 << 1)

static const struct TX_PWR_SELECT_ITEM tx_pwr_select_2007A[] =
{
    {12,  0X5207, 0x109C, TX_PWR_1P2_PA},   //12dbm
    {11,  0X5207, 0x104C, TX_PWR_1P2_PA},   //11dbm
    {10,  0X5207, 0x1048, TX_PWR_1P2_PA},   //10dbm
    {9,   0X5207, 0x1028, TX_PWR_1P2_PA},   //9dbm
    {8,   0X5207, 0x1035, TX_PWR_1P2_PA},   //8dbm
    {7,   0X5207, 0x1034, TX_PWR_1P2_PA},   //7dbm
    {6,   0X5207, 0x1033, TX_PWR_1P2_PA},   //6dbm
    {5,   0x4207, 0x1056, TX_PWR_1P2_PA},   //5dbm
    {4,   0x4207, 0x1045, TX_PWR_1P2_PA},   //4dbm
    {3,   0x4207, 0x1044, TX_PWR_1P2_PA},   //3dbm
    {2,   0x4207, 0x1043, TX_PWR_1P2_PA},   //2dbm
    {1,   0x4207, 0X1052, TX_PWR_1P2_PA},   //1dbm
    {0,   0x4207, 0x1042, TX_PWR_1P2_PA},   //0dbm
};

static const struct TX_PWR_SELECT_ITEM tx_pwr_select_2007F[] =
{
    {15,  0x01EA, 0x0200},   //15dbm
    {14,  0x0184, 0x01C8},   //14dbm
    {13,  0X5207, 0x0196},   //13dbm
    {12,  0X5207, 0x016A},   //12dbm
    {11,  0X5207, 0x0142},   //11dbm
    {10,  0X5207, 0x011F},   //10dbm
    {9,   0X5207, 0x00FF},   //9dbm
    {8,   0X5207, 0x00E4},   //8dbm
    {7,   0X5207, 0x00CB},   //7dbm
    {6,   0x4207, 0x00B5},   //6dbm
    {5,   0x4207, 0x00A1},   //5dbm
    {4,   0x4207, 0x008F},   //4dbm
    {3,   0x4207, 0x007F},   //3dbm
    {2,   0x4207, 0X0072},   //2dbm
    {1,   0x4207, 0x0065},   //1dbm
    {0,   0x01EA, 0x005A},   //0dbm
    {-1,  0x0184, 0x0050},   //N1dbm
    {-2,  0X5207, 0x0047},   //N2dbm
    {-3,  0X5207, 0x003F},   //N3dbm
    {-4,  0X5207, 0x0039},   //N4dbm
    {-5,  0X5207, 0x0032},   //N5dbm
    {-6,  0X5207, 0x002D},   //N6dbm
    {-7,  0X5207, 0x0028},   //N7dbm
    {-8,  0X5207, 0x0023},   //N8dbm
    {-9,  0x4207, 0x001F},   //N9dbm
    {-10, 0x4207, 0x001C},   //N10bm
};

struct RF_SYS_INIT_ITEM
{
    uint16_t reg;
    uint16_t set;
    uint16_t mask;
    uint16_t delay;
};

static const struct RF_SYS_INIT_ITEM rf_sys_init_tbl[] =
{
};

const uint16_t rf_init_tbl_common[][3] =
{
    {0x0009, 0x5556, 0},    //precharge time
    {0x000A, 0x0C01, 0},    //bt_timing_r1=3
    {0x000F, 0x0000, 0},    //pa pwd
    {0x0011, 0x4000, 0},    // lna mixer first en_s dr=0; bit2=0
    {0x0013, 0x0000, 0},    //capbank d
    {0x0024, 0x0000, 0},
    {0x0025, 0x8047, 0},
    {0x0026, 0x7010, 0},
    {0x0028, 0x4022, 0},    // i2v cap dr=0; bit 15=0
    {0x0029, 0x8810, 0},    //init1，rx vco current
    {0x002B, 0x1000, 0},    //adc rstb
    {0x002c, 0x240e, 0},    // adc i2v gain dr=0; bit 0 9=0
    {0x0030, 0x0000, 0},    // lna_mixer first en dr=0; bit12=0
    {0x004E, 0x1000, 0},    // adc gain_s,vco div2 dr=0; bit 4 9=0
    {0x004D, 0x2c80, 0},    // lna hg en_s, lg rin_s, ldo res_s dr=0; bit 9 5 0 dr=0
    {0x004C, 0x2D6E, 0},    // mixer bias_s, rc_s, lna ic res_s, ic_t_s, hg_s dr=0; bit 0 4 9 14 15=0
    {0x0051, 0x0200, 0},    // lna hg en dr=0; bit15=0
    {0x0052, 0xB776, 0},    // lna ic res, hg, ic_t dr=0;  bit0 7 11=0
    {0x0081, 0x8002, 0},    // i2v rin dr=0; bit 12=0
    {0x0095, 0x083C, 0},    // adc rstb dac tmp=0; bit 14=0
    {0x0097, 0x63E0, 0},    //adc gain
    {0x0099, 0x203B, 0},
    {0x009A, 0X8088, 0},    //rfvco_vres_txbuf
    {0x009D, 0x0F04, 0},    // vco div2 dr=0 bit12 =0
    {0x009F, 0xE911, 0},    //dac tst
    {0X00A0, 0x1908, 0},    //idn
    {0x00A1, 0x0D74, 0},
    {0x00A3, 0x0733, 0},
    {0x00A6, 0xC800, 0},
    {0x00BF, 0x0004, 0},
    {0x00C0, 0xC3FC, 0},    //DVDDRC
    {0x00C1, 0x3802, 0},    // adc cap dr=0; bit 9=0
    {0x00C2, 0xDF50, 0},    //adc corner
    {0x00CE, 0x40a2, 0},    // lna ldo res dr=0; bit 6=0
    {0x1001, 0x0099, 0},    // adc_att_sel_dr=0; bit5=0
    {0x1022, 0x0000, 0},    // lna lg rin dr=0; bit13=0
    {0x101D, 0x0000, 0},
    {0x1045, 0xC328, 0},    //adc inres
    {0x1047, 0x2065, 0},    // adc inres dr=0 bit15=0
    {0x1060, 0x0000, 0},    // adc_sel_dac_ic_dr=0; bit 7=0
    {0x30E0, 0x0C38, 0},    //adc corner
    {0x30E1, 0x0180, 0},    //adc inres
    {0x30DE, 0xCC86, 0},    //ADC DAC IC
    {0x30DF, 0x3838, 0},    //ADC CORNER
    {0x30E2, 0x8686, 0},    //ADC STB
    {0x4007, 0x0243, 0},    //adc vin sel
    {0x4008, 0x0000, 0},    //I2V_BYPASS
    {0x400E, 0x00E4, 0},    // i2v insel in rx=0

    //gain0
    {0x0083, 0x08B7, 0},
    {0x00DD, 0x1F09, 0},
    {0x00E6, 0xCDC0, 0},
    {0x00F0, 0x5A00, 0},
    {0x10CE, 0x2988, 0},
    {0x10B6, 0x0004, 0},    //rxgain4 nonbypass div2=4，dr=0，

    //gain1
    {0x0084, 0x0890, 0},
    {0x00DE, 0x1F09, 0},
    {0x00E7, 0xDDC0, 0},
    {0x00F1, 0x5A00, 0},
    {0x10CF, 0x2988, 0},
    {0x10B7, 0x0004, 0},    //rxgain4 nonbypass div2=4，dr=0，

    //gain2
    {0x0085, 0x0850, 0},
    {0x00DF, 0x1F09, 0},
    {0x00E8, 0xDDC0, 0},
    {0x00F2, 0x5A00, 0},
    {0x10D0, 0x2988, 0},
    {0x10B8, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0，

    //gain3
    {0x0086, 0x0808, 0},
    {0x00E0, 0x1F08, 0},
    {0x00EB, 0xDDC0, 0},
    {0x00F3, 0x5A00, 0},
    {0x10D1, 0x2988, 0},
    {0x10B9, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0，

    //gain4
    {0x0087, 0x3808, 0},
    {0x00E1, 0x1F08, 0},
    {0x00EC, 0xDDC0, 0},
    {0x00F4, 0x5A00, 0},
    {0x10D2, 0x2988, 0},
    {0x10BA, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0，

    //gain5
    {0x0089, 0xF808, 0},
    {0x00E2, 0x1F08, 0},
    {0x00ED, 0xDDC0, 0},
    {0x00F5, 0x5A00, 0},
    {0x10D3, 0x2988, 0},
    {0x10BB, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0，

    //gain6
    {0x008A, 0xF808, 0},
    {0x00E3, 0x1F08, 0},
    {0x00EE, 0xD1C0, 0},
    {0x00F6, 0x5A02, 0},
    {0x10D4, 0xE988, 0},
    {0x10BC, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //gain7
    {0x008B, 0xF808, 0},
    {0x00E4, 0x1F08, 0},
    {0x00EF, 0xD1C0, 0},
    {0x00F7, 0x5A08, 0},
    {0x10D5, 0xE988, 0},
    {0x10BD, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0，

    //BLE1M
    //rxgain0
    {0x1064, 0x0897, 0},    // rxgain0
    {0x106C, 0x0A4B, 0},    // rxgain1
    {0x1074, 0x4DC0, 0},    // rxgain2
    {0x107C, 0x3000, 0},    // rxgain3
    {0x10DE, 0x2904, 0},    // rxgain4
    {0x10C6, 0x0004, 0},    //rxgain4 nonbypass div2=4，dr=0

    //rxgain1
    {0x1065, 0x0873, 0},    //rxgain0
    {0x106D, 0x1EE9, 0},    //rxgain1
    {0x1075, 0x4DC0, 0},    // rxgain2
    {0x107D, 0x7000, 0},    // rxgain3
    {0x10DF, 0x0104, 0},    // rxgain4
    {0x10C7, 0x0004, 0},    //rxgain4 nonbypass div2=4，dr=0

    //rxgain2
    {0x1066, 0x2890, 0},    //rxgain0
    {0x106E, 0x1EE9, 0},    //rxgain1
    {0x1076, 0x4dc0, 0},    //rxgain2
    {0x107E, 0x7000, 0},    //rxgain3
    {0x10E0, 0x01FF, 0},    //rxgain4
    {0x10C8, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //rxgain3
    {0x1067, 0x2898, 0},    //rxgain0
    {0x106F, 0x1EE8, 0},    //rxgain1
    {0x1077, 0x4dc0, 0},    //rxgain2
    {0x107F, 0x7000, 0},    //rxgain3
    {0x10E1, 0x01FF, 0},    //rxgain4
    {0x10C9, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //rxgain4
    {0x1068, 0x2898, 0},    //rxgain0
    {0x1070, 0x1EE8, 0},    //rxgain1
    {0x1078, 0x49c0, 0},    //rxgain2
    {0x1080, 0x7003, 0},    //rxgain3
    {0x10E2, 0x01FF, 0},    //rxgain4
    {0x10CA, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //rxgain5
    {0x1069, 0x2898, 0},    //rxgain0
    {0x1071, 0x1EE8, 0},    //rxgain1
    {0x1079, 0x49c0, 0},    //rxgain2
    {0x1081, 0x700E, 0},    //rxgain3
    {0x10E3, 0x01FF, 0},    //rxgain4
    {0x10CB, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //rxgain6
    {0x106A, 0x2898, 0},    //rxgain0
    {0x1072, 0x0a48, 0},    //rxgain1
    {0x107A, 0x45c0, 0},    //rxgain2
    {0x1082, 0x707F, 0},    //rxgain3
    {0x10E4, 0x01FF, 0},    //rxgain4
    {0x10CC, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0

    //rxgain7
    {0x106B, 0xF898, 0},    //rxgain0
    {0x1073, 0x0a48, 0},    //rxgain1
    {0x107B, 0xC1c0, 0},    //rxgain2
    {0x1083, 0x707F, 0},    //rxgain3
    {0x10E5, 0x01FF, 0},    //rxgain4
    {0x10CD, 0x000F, 0},    //rxgain4 nonbypass div2=15，dr=0


    //2M
    //rxgain tb0
    {0x4020, 0x4738, 0},    //rxgain0
    {0x4021, 0x4738, 0},    //rxgain1
    {0x4022, 0x4738, 0},    //rxgain2
    {0x4023, 0x4738, 0},    //rxgain3
    {0x4024, 0x4738, 0},    //rxgain4
    {0x4025, 0x4738, 0},    //rxgain5
    {0x4026, 0x4738, 0},    //rxgain6
    {0x4027, 0xC738, 0},    //rxgain7

    //rxgain tb1
    {0x4030, 0x0086, 0},    //rxgain0
    {0x4031, 0x0086, 0},    //rxgain1
    {0x4032, 0x0086, 0},    //rxgain2
    {0x4033, 0x0086, 0},    //rxgain3
    {0x4034, 0x0086, 0},    //rxgain4
    {0x4035, 0x0086, 0},    //rxgain5
    {0x4036, 0x0086, 0},    //rxgain6
    {0x4037, 0x0086, 0},    //rxgain7

    //4M
    //rxgain tb0
    {0x4018, 0xC738, 0},    //rxgain0
    {0x4019, 0xC738, 0},    //rxgain1
    {0x401A, 0xC738, 0},    //rxgain2
    {0x401B, 0xC738, 0},    //rxgain3
    {0x401C, 0xC738, 0},    //rxgain4
    {0x401D, 0xC738, 0},    //rxgain5
    {0x401E, 0xC738, 0},    //rxgain6
    {0x401F, 0xC738, 0},    //rxgain7

    //rxgain tb1
    {0x4028, 0x0086, 0},    //rxgain0
    {0x4029, 0x0086, 0},    //rxgain1
    {0x402A, 0x0086, 0},    //rxgain2
    {0x402B, 0x0086, 0},    //rxgain3
    {0x402C, 0x0086, 0},    //rxgain4
    {0x402D, 0x0086, 0},    //rxgain5
    {0x402E, 0x0086, 0},    //rxgain6
    {0x402F, 0x0086, 0},    //rxgain7
};

#ifdef __HW_AGC__
const uint16_t rf_init_hw_agc_config[][3] =
{
    {0x0097, 0x63E1, 0},
    {0x207D, 0x0001, 0},
    {0x3009, 0x0102, 0},
    {0x300F, 0x0006, 0},
    {0x3010, 0x0258, 0},
    {0x3015, 0x7F7F, 0},
    {0x3016, 0x7F7F, 0},
    {0x3017, 0x4C01, 0},
    {0x307D, 0x0780, 0},
    {0x307E, 0x11D4, 0},
    {0x307F, 0x11D4, 0},
    {0x3080, 0x11D4, 0},
    {0x3081, 0x00C0, 0},
    {0x3087, 0x013B, 0},
    {0x3088, 0x00AD, 0},
    {0x3092, 0x7F04, 0},
    {0x3093, 0x7F7F, 0},
    {0x3094, 0x0000, 0},
    {0x3095, 0x11D4, 0},
    {0x3096, 0x11D4, 0},
    {0x3097, 0x11D4, 0},
    {0x3098, 0x11D4, 0},
    {0x3099, 0x11D4, 0},
    {0x309A, 0x11D4, 0},
    {0x309B, 0x11D4, 0},
    {0x309C, 0x11D4, 0},
    {0x30DD, 0x000B, 0},

    //[HW AGC gain table]
    //gain 0
    //HW AGC gain table
    //gain 0
    {0x301D, 0x08B7, 0},
    {0x301E, 0x1F09, 0},
    {0x301F, 0xDDC0, 0},
    {0x30A9, 0x5A00, 0},
    {0x30AA, 0x2988, 0},
    //gain 1
    {0x3020, 0x0890, 0},
    {0x3021, 0x1F09, 0},
    {0x3022, 0xDDC0, 0},
    {0x30AB, 0x5A00, 0},
    {0x30AC, 0x2988, 0},
    //gain 2
    {0x3023, 0x0850, 0},
    {0x3024, 0x1F09, 0},
    {0x3025, 0xDDC0, 0},
    {0x30AD, 0x5A00, 0},
    {0x30AE, 0x2988, 0},
    //gain 3
    {0x3026, 0x0808, 0},
    {0x3027, 0x1F08, 0},
    {0x3028, 0xDDC0, 0},
    {0x30AF, 0x5A00, 0},
    {0x30B0, 0x2988, 0},
    //gain 4
    {0x3029, 0x3808, 0},
    {0x302A, 0x1F08, 0},
    {0x302B, 0xDDC0, 0},
    {0x30B1, 0x5A00, 0},
    {0x30B2, 0x2988, 0},
    //gain 5
    {0x302C, 0xF808, 0},
    {0x302D, 0x1F08, 0},
    {0x302E, 0xDDC0, 0},
    {0x30B3, 0x5A00, 0},
    {0x30B4, 0x2988, 0},
    //gain6
    {0x302F, 0xF808, 0},
    {0x3030, 0x1F08, 0},
    {0x3031, 0xD1C0, 0},
    {0x30B5, 0x5A02, 0},
    {0x30B6, 0xE988, 0},
    //gain 7
    {0x3032, 0xF808, 0},
    {0x3033, 0x1F08, 0},
    {0x3034, 0xD1C0, 0},
    {0x30B7, 0x5A08, 0},
    {0x30B8, 0xE988, 0},
    //jump point
    {0x3039, 0xB0AD, 0},
    {0x303A, 0xB8B5, 0},
    {0x303B, 0xC3BC, 0},
    {0x303C, 0x00C9, 0},
    //gain offset
    {0x3035, 0x232E, 0},
    {0x3036, 0x1A1F, 0},
    {0x3037, 0x1317, 0},
    {0x3038, 0x070C, 0},
    //jp offset
    {0x301A, 0x0009, 0},
};
#endif

// 2007A_t0 A/B/C/D version
const uint16_t rf_init_tbl_t0[][3] =
{
    {0x0001, 0x0101, 0},    //timing_t1
    {0x0004, 0x131A, 0},    //timing_t6
    {0x0008, 0x3355, 0},
    {0x000A, 0x0C01, 0},    //bt_timing_r1=3
    {0x0012, 0x0340, 0},
    {0x0018, 0x5160, 0},
    {0x0019, 0x4140, 0},
    {0x001B, 0x0000, 0},
    {0x0022, 0x4C80, 0},
    {0x0082, 0x14A2, 0},
    {0x0091, 0x0A40, 0},    // adc_sel_op1_stb  adc rstb dac tmp0 dr=0; bit 14 15=0
    {0x0092, 0x5340, 0},    // mixer bias dr=0; bit 11=0
    {0x009B, 0x7705, 0},    // vcorxbuf dr=0 bit15=0
    {0x009D, 0x0F04, 0},
    {0x009E, 0x3F78, 0},
    {0X00A0, 0x1908, 0},    //idn
    {0x00A2, 0x15EE, 0},    //iup
    {0x00A4, 0x8044, 0},
    {0x00CF, 0x0800, 0},    // mixer rc dr=0; bit 9=0
    {0x108C, 0x0000, 0},    //tmx
    {0x105C, 0x0400, 0},
    {0x108A, 0x0D29, 0},    //tmx
    {0x10E6, 0x0041, 0},    //cnt_time0
    {0x10E7, 0x0c01, 0},    //cnt_time1
    {0x10E8, 0x0c02, 0},    //cnt_time2
    {0x10E9, 0x0220, 0},    //cnt_time3
    {0x10EA, 0x0208, 0},    //cnt_time4
    {0x10EB, 0x0208, 0},    //cnt_time5
};

const uint16_t rf_init_tbl_2007F[][3] =
{
    {0x0001, 0x0101, 0},    //timing_t1
    {0x0004, 0x1315, 0},    //timing_t6
    {0x0008, 0x335F, 0},    //timing_ta pll pu down
    {0x000A, 0x0C01, 0},    //timing_r1
    {0x0012, 0x0340, 0},    //cnt_time
    {0x0018, 0x2160, 0},    //cnt time mode
    {0x001B, 0x4000, 0},    //rx ictrl dr
    {0x0019, 0x5140, 0},    //rx ictrl
    {0x001F, 0x0240, 0},    //wait_time_constant
    {0x0022, 0x5180, 0},    //fw cal start
    {0x0082, 0x34AB, 0},    //ldo_vres_cp
    {0x0091, 0x0A44, 0},    //dac gain ctrl
    {0x0092, 0x5240, 0},    // mixer bias dr=0; bit 11=0
    {0x009B, 0x1705, 0},    //kvco
    {0x009E, 0x377E, 0},    //cap_ofst
    {0x009D, 0x0804, 0},
    {0x00A0, 0x1D08, 0},    //idn
    {0x00A2, 0x95EE, 0},    //lpf_vbit
    {0x00A4, 0x806F, 0},    //vres_cp
    {0x00bc, 0x0009, 0},    //value high=9
    {0x00bb, 0x0009, 0},    //value low=9
    {0x00CF, 0x0820, 0},    //sw_tx_sw
    {0x105C, 0x007F, 0},    //reg_bt_rfvco_rbit
    {0x108A, 0x0C0F, 0},    //tmx
    {0x108C, 0x0000, 0},    //tmx
    {0x10e6, 0x0410, 0},    //cnt_time0
    {0x10E7, 0x0820, 0},    //cnt_time1
    {0x10E8, 0x0C30, 0},    //cnt_time2
    {0x10E9, 0x0820, 0},    //cnt_time3
    {0x10EA, 0x0820, 0},    //cnt_time4
    {0x10EB, 0x0820, 0},    //cnt_time5
    {0x400A, 0x0003, 0},    //lna_precharge_bias
    {0x403C, 0x5020, 0},    //inf sel 200M
    {0x405C, 0x4029, 0},
    {0x405D, 0x9F66, 0},
    {0x4060, 0x0008, 0},    //bt delay
    {0x4061, 0x40C8, 0},    //bt delay
    {0x4064, 0x0C63, 0},    //am delay
    {0x4065, 0x0842, 0},    //am delay
    {0x4066, 0x0042, 0},    //am delay
    {0x4067, 0x0000, 0},    //negv lvl ble pu
    {0x4069, 0x0113, 0},    //timing t6 s
    {0x406C, 0x0003, 0},
    {0x406D, 0xA610, 0},    //lo_p_enp
    {0x406E, 0xF3B5, 0},    //lo_p_enp
    {0x4070, 0x8D08, 0},
    {0x4071, 0x03FF, 0},    //clk_sel 200M/400M/800M
    {0x4072, 0xF704, 0},    //txpolar_en,rstb_smp,div_sel,divn_en 200M
    {0x4078, 0x1210, 0},    //negv vdd bypasss
    {0x4079, 0x1520, 0},    //timing tx sw
    {0x4075, 0x70CF, 0},    //dpd en
    {0x4081, 0xD702, 0},    //k_factor
    {0x4082, 0xD702, 0},
    {0x4083, 0xD702, 0},
    {0x4084, 0xD702, 0},
    {0x4085, 0xD702, 0},
    {0x4086, 0xD702, 0},
    {0x4087, 0xD702, 0},
    {0x4088, 0xD702, 0},
#ifdef __HW_AGC__
    {0x30DD, 0x0008, 0},
#endif
};

// 2007A G1/G2/G3
const uint16_t rf_init_tbl_2007G[][3] =
{
    {0x0001, 0x0101, 0},    //timing_t1
    {0x0004, 0x131A, 0},    //timing_t6
    {0x0008, 0x3355, 0},
    {0x000A, 0x0C01, 0},    //bt_timing_r1=3
    {0x0012, 0x0340, 0},
    {0x0018, 0x5160, 0},
    {0x0019, 0x4140, 0},
    {0x001B, 0x0000, 0},
    {0x0022, 0x4C80, 0},
    {0x002E, 0x018F, 0},    //div2_ldo_vres_tx
    {0x0082, 0x14A2, 0},
    {0x0091, 0x0A40, 0},    // adc_sel_op1_stb  adc rstb dac tmp0 dr=0; bit 14 15=0
    {0x0092, 0x5340, 0},    // mixer bias dr=0; bit 11=0
    {0x009B, 0x7705, 0},    // vcorxbuf dr=0 bit15=0
    {0x009D, 0x0804, 0},
    {0x009E, 0x3F78, 0},
    {0X00A0, 0x1908, 0},    //idn
    {0x00A2, 0x15EE, 0},    //iup
    {0x00A4, 0x8044, 0},
    {0x00CF, 0x0800, 0},    // mixer rc dr=0; bit 9=0
    {0x108C, 0x0000, 0},    //tmx
    {0x105C, 0x0400, 0},
    {0x108A, 0x0D29, 0},    //tmx
    {0x10E6, 0x0041, 0},    //cnt_time0
    {0x10E7, 0x0c01, 0},    //cnt_time1
    {0x10E8, 0x0c02, 0},    //cnt_time2
    {0x10E9, 0x0220, 0},    //cnt_time3
    {0x10EA, 0x0208, 0},    //cnt_time4
    {0x10EB, 0x0208, 0},    //cnt_time5
#ifdef __HW_AGC__
    {0x30DD, 0x0008, 0},
#endif
};

void bt_drv_rf_inf_enable_auto_power_down(bool enable)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_PU_RF_INF,&val);
    if(enable)
    {
        val &= ~(REG_ISO_EN_RF_INF_DR|REG_PU_RF_INF_SW_DR|REG_ISO_EN_TO_DIG_DR);
    }
    else
    {
        val |= REG_ISO_EN_RF_INF_DR|REG_PU_RF_INF_SW_DR|REG_ISO_EN_TO_DIG_DR;
    }

    btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
}

void bt_drv_rf_interface_pu(bool enable)
{
    uint16_t val = 0;

    btdrv_read_rf_reg(RF_REG_PU_RF_INF,&val);
    if(enable)
    {
        val |= REG_PU_RF_INF_SW;
        val &= ~(REG_ISO_EN_RF_INF|REG_ISO_EN_TO_DIG);
    }
    else
    {
        val &= ~REG_PU_RF_INF_SW;
        val |= REG_ISO_EN_RF_INF|REG_ISO_EN_TO_DIG;
    }

    btdrv_write_rf_reg(RF_REG_PU_RF_INF,val);
}

struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
void bt_drv_rf_sdk_init(void)
{
    BT_DRV_TRACE(0,"SDK default rf config");
    btdrv_rf_customer_config.config_xtal_en = false;//get value from NV
    btdrv_rf_customer_config.xtal_cap_val = 0;//get value from NV

    //config TX power in dbm
    btdrv_rf_customer_config.config_tx_pwr_en = true;
    btdrv_rf_customer_config.bt_tx_page_pwr = TX_PWR_8DBM;//in dbm

    btdrv_rf_customer_config.bt_tx_idx3_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx2_pwr = TX_PWR_7DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx1_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.bt_tx_idx0_pwr = TX_PWR_0DBM;//in dbm

    btdrv_rf_customer_config.le_tx_idx3_pwr = TX_PWR_12DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx2_pwr = TX_PWR_7DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx1_pwr = TX_PWR_4DBM;//in dbm
    btdrv_rf_customer_config.le_tx_idx0_pwr = TX_PWR_0DBM;//in dbm
    //init BLE convert table
    btdrv_txpwr_conv_tbl[0] = btdrv_rf_customer_config.le_tx_idx0_pwr;
    btdrv_txpwr_conv_tbl[1] = btdrv_rf_customer_config.le_tx_idx1_pwr;
    btdrv_txpwr_conv_tbl[2] = btdrv_rf_customer_config.le_tx_idx2_pwr;
    btdrv_txpwr_conv_tbl[3] = btdrv_rf_customer_config.le_tx_idx3_pwr;
    btdrv_txpwr_conv_tbl[4] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[5] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[6] = btdrv_rf_customer_config.le_tx_max_pwr;
    btdrv_txpwr_conv_tbl[7] = btdrv_rf_customer_config.le_tx_max_pwr;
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

static void bt_rf_txpwr_reg_get_2007A(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX0_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX0_REG_2007A;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX1_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX1_REG_2007A;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX2_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX2_REG_2007A;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX3_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX3_REG_2007A;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX4_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX4_REG_2007A;
            break;
        case TX_PWR_IDX_PAGE:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX6_REG_2007A;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX6_REG_2007A;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_rf_txpwr_reg_get_2007F(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX0_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX0_REG_2007F;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX1_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX1_REG_2007F;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX2_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX2_REG_2007F;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX3_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX3_REG_2007F;
            break;
        case TX_PWR_IDX_4:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX4_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX4_REG_2007F;
            break;
        case TX_PWR_IDX_PAGE:
            *txgain_tbl0 = RF_BT_TX_PWR_TBL0_IDX6_REG_2007F;
            *txgain_tbl1 = RF_BT_TX_PWR_TBL1_IDX6_REG_2007F;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void bt_rf_txpwr_reg_get(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{

    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();

    if ((chip_version <= CHIP_VERSION_2007_A4) && ((chip_version >= CHIP_VERSION_2007_A5) && (chip_version <= CHIP_VERSION_2007_A7))) {
        bt_rf_txpwr_reg_get_2007A(idx, txgain_tbl0, txgain_tbl1);
    } else if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        bt_rf_txpwr_reg_get_2007F(idx, txgain_tbl0, txgain_tbl1);
    }
}

static void ble_rf_txpwr_reg_get_2007A(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{
    switch(idx)
    {
        case TX_PWR_IDX_0:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX0_REG_2007A;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX0_REG_2007A;
            break;
        case TX_PWR_IDX_1:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX1_REG_2007A;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX1_REG_2007A;
            break;
        case TX_PWR_IDX_2:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX2_REG_2007A;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX2_REG_2007A;
            break;
        case TX_PWR_IDX_3:
            *txgain_tbl0 = RF_LE_TX_PWR_TBL0_IDX3_REG_2007A;
            *txgain_tbl1 = RF_LE_TX_PWR_TBL1_IDX3_REG_2007A;
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr idx=%d", idx);
            break;
    }
}

static void ble_rf_txpwr_reg_get_2007F(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{
    return;
}

static void ble_rf_txpwr_reg_get(uint8_t idx, uint32_t *txgain_tbl0, uint32_t *txgain_tbl1)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();

    if ((chip_version <= CHIP_VERSION_2007_A4) && ((chip_version >= CHIP_VERSION_2007_A5) && (chip_version <= CHIP_VERSION_2007_A7))) {
        ble_rf_txpwr_reg_get_2007A(idx, txgain_tbl0, txgain_tbl1);
    } else if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        ble_rf_txpwr_reg_get_2007F(idx, txgain_tbl0, txgain_tbl1);
    }
}

static void bt_drv_rf_pa_sel(uint8_t pa_sel, uint16_t txgain_tbl0, uint16_t txgain_tbl1)
{
    switch(pa_sel)
    {
        case TX_PWR_0P7_PA:
            BTRF_REG_SET_FIELD(txgain_tbl0, 0x3, 14, 0x2);
            BTRF_REG_SET_FIELD(txgain_tbl1, 0x1, 14, 0x0);
            break;
        case TX_PWR_1P2_PA:
            BTRF_REG_SET_FIELD(txgain_tbl0, 0x3, 14, 0x1);
            BTRF_REG_SET_FIELD(txgain_tbl1, 0x1, 14, 0x0);
            break;
        default:
            ASSERT(0, "BT_DRV:ERROR tx pwr pa sel");
            break;
    }
}

int rf_reg_txpwr_val_get(int8_t txpwr_dbm, uint16_t *txgain_tbl0, uint16_t *txgain_tbl1, uint8_t *pa_sel)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();
    uint32_t nRet = -1;
    uint16_t i = 0;
    uint16_t tbl_size;
    const struct TX_PWR_SELECT_ITEM (*tx_pwr_select_p) = NULL;

    if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        tx_pwr_select_p = &tx_pwr_select_2007F[0];
        tbl_size = sizeof(tx_pwr_select_2007F)/sizeof(tx_pwr_select_2007F[0]);
    } else {
        tx_pwr_select_p = &tx_pwr_select_2007A[0];
        tbl_size = sizeof(tx_pwr_select_2007A)/sizeof(tx_pwr_select_2007A[0]);
    }

    for(i=0; i< tbl_size; i++){
        if(tx_pwr_select_p[i].pwr_dbm == txpwr_dbm){
            *txgain_tbl0 = tx_pwr_select_p[i].tx_gain_tbl0;
            *txgain_tbl1 = tx_pwr_select_p[i].tx_gain_tbl1;
            *pa_sel = tx_pwr_select_p[i].pa_sel;
            nRet = 0;
            break;
        }
    }
    return nRet;
}

static void bt_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();
    uint8_t pa_sel = 0;
    uint16_t txgain_tbl0_val = 0;
    uint16_t txgain_tbl1_val = 0;
    uint32_t txgain_tbl0_addr = 0;
    uint32_t txgain_tbl1_addr = 0;
    int nRet = 0;

    bt_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr);
    nRet = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl0_val, &txgain_tbl1_val, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        uint32_t txgain_tbl0_offset = 0;
        uint32_t txgain_tbl1_offset = 0;
        txgain_tbl0_offset = (idx % 2) * 8;
        txgain_tbl1_offset = (idx % 3) * 10;
        BTRF_REG_SET_FIELD(txgain_tbl0_addr, 0xFF, txgain_tbl0_offset, txgain_tbl0_val);
        BTDIGITAL_REG_SET_FIELD(txgain_tbl1_addr, 0x3FF, txgain_tbl1_offset, txgain_tbl1_val);
    } else {
        btdrv_write_rf_reg(txgain_tbl0_addr, txgain_tbl0_val);
        btdrv_write_rf_reg(txgain_tbl1_addr, txgain_tbl1_val);
        bt_drv_rf_pa_sel(pa_sel, txgain_tbl0_addr, txgain_tbl1_addr);
    }

    BT_DRV_TRACE(2, "BT:TX pwr in:%d dbm,[reg0=0x%x,out:0x%04x][reg1=0x%x,out:0x%04x]",
    val_in_dbm, txgain_tbl0_addr, txgain_tbl0_val, txgain_tbl1_addr, txgain_tbl1_val);
}

static void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm)
{
    uint8_t pa_sel = 0;
    uint16_t txgain_tbl0_val = 0;
    uint16_t txgain_tbl1_val = 0;
    uint32_t txgain_tbl0_addr = 0;
    uint32_t txgain_tbl1_addr = 0;
    int nRet = 0;

    ble_rf_txpwr_reg_get(idx, &txgain_tbl0_addr, &txgain_tbl1_addr);
    nRet = rf_reg_txpwr_val_get(val_in_dbm, &txgain_tbl0_val, &txgain_tbl1_val, &pa_sel);
    ASSERT(!nRet, "BT_DRV:pls write correct tx pwr");

    btdrv_write_rf_reg(txgain_tbl0_addr, txgain_tbl0_val);
    btdrv_write_rf_reg(txgain_tbl1_addr, txgain_tbl1_val);

    bt_drv_rf_pa_sel(pa_sel, txgain_tbl0_addr, txgain_tbl1_addr);

    BT_DRV_TRACE(2, "BT:TX pwr in:%d dbm,[reg0=0x%x,out:0x%04x][reg1=0x%x,out:0x%04x]",
    val_in_dbm, txgain_tbl0_addr, txgain_tbl0_val, txgain_tbl1_addr, txgain_tbl1_val);
}

void bt_drv_tx_pwr_init(void)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();

    if(cfg.config_tx_pwr_en == true)
    {
        //BT
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_0, cfg.bt_tx_idx0_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_1, cfg.bt_tx_idx1_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_2, cfg.bt_tx_idx2_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_3, cfg.bt_tx_idx3_pwr);
        bt_drv_rf_bt_txpwr_set(TX_PWR_IDX_PAGE, cfg.bt_tx_page_pwr);
        if ((chip_version != CHIP_VERSION_2007_B3) && (chip_version != CHIP_VERSION_2007_B4)) {
            //BLE
            bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_0, cfg.le_tx_idx0_pwr);
            bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_1, cfg.le_tx_idx1_pwr);
            bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_2, cfg.le_tx_idx2_pwr);
            bt_drv_rf_ble_txpwr_set(TX_PWR_IDX_3, cfg.le_tx_idx3_pwr);
        }
    }
    else
    {
        ASSERT(0, "BT_DRV:pls check TX pwr config");
    }
}

#define wifidrv_read_rf_reg(reg,val)  hal_analogif_reg_read(ISPI_WFRF_REG(reg),val)
#define wifidrv_write_rf_reg(reg,val) hal_analogif_reg_write(ISPI_WFRF_REG(reg),val)

void btdrv_rf_init_xtal_fcap(uint32_t fcap)
{
    wifidrv_read_rf_reg(RF_REG_XTAL_FCAP, &xtal_fcap);
    xtal_fcap = SET_BITFIELD(xtal_fcap, REG_BT_XTAL_CMOM, fcap);
    init_xtal_fcap = xtal_fcap;
    wifidrv_write_rf_reg(RF_REG_XTAL_FCAP, xtal_fcap);
}

void bt_drv_rf_init_xtal_fcap(void)
{
    uint16_t xtal_fcap_temp = DEFAULT_XTAL_FCAP;
    if(btdrv_rf_customer_config.config_xtal_en == true)
    {
        xtal_fcap_temp = btdrv_rf_customer_config.xtal_cap_val;
        BT_DRV_TRACE(1,"btdrv customer set xtal fcap=0x%x", xtal_fcap_temp);
        btdrv_rf_init_xtal_fcap(xtal_fcap_temp);
    }
    else
    {
#ifdef __RF_INIT_XTAL_CAP_FROM_NV__
        unsigned int temp_xtal_fcap;
        if (!nvrec_dev_get_xtal_fcap(&temp_xtal_fcap))
        {
            btdrv_rf_init_xtal_fcap(temp_xtal_fcap);
            btdrv_delay(1);
            BT_DRV_TRACE(2,"%s val=0x%x", __func__, temp_xtal_fcap);
        }
        else
#endif
        {
            btdrv_rf_init_xtal_fcap(DEFAULT_XTAL_FCAP);
            BT_DRV_TRACE(1,"%s failed", __func__);
        }
    }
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

uint8_t btdrv_rf_init(void)
{
    enum CHIP_VERSION_2007_T chip_version = hal_cmu_get_chip_version();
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
    rf_init_tbl_p = &rf_init_tbl_common[0];
    tbl_size = sizeof(rf_init_tbl_common)/sizeof(rf_init_tbl_common[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);

    // 2007A_t0 A/B/C/D version
    if (chip_version <= CHIP_VERSION_2007_A4) {
        rf_init_tbl_p = &rf_init_tbl_t0[0];
        tbl_size = sizeof(rf_init_tbl_t0)/sizeof(rf_init_tbl_t0[0]);
        btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
    } else if ((chip_version == CHIP_VERSION_2007_B3) || (chip_version == CHIP_VERSION_2007_B4)) {
        rf_init_tbl_p = &rf_init_tbl_2007F[0];
        tbl_size = sizeof(rf_init_tbl_2007F)/sizeof(rf_init_tbl_2007F[0]);
        btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
    } else if ((chip_version >= CHIP_VERSION_2007_A5) && (chip_version <= CHIP_VERSION_2007_A7)) { // 2007A G1/G2/G3
        rf_init_tbl_p = &rf_init_tbl_2007G[0];
        tbl_size = sizeof(rf_init_tbl_2007G)/sizeof(rf_init_tbl_2007G[0]);
        btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
    }

#ifdef __HW_AGC__
    rf_init_tbl_p = &rf_init_hw_agc_config[0];
    tbl_size = sizeof(rf_init_hw_agc_config)/sizeof(rf_init_hw_agc_config[0]);
    btdrv_rf_register_init(rf_init_tbl_p, tbl_size);
#endif
    //customer option
    bt_drv_rf_set_customer_config(NULL);
    //TX power init
    bt_drv_tx_pwr_init();
    bt_drv_rf_init_xtal_fcap();

    return 1;
}

void bt_drv_rf_set_bt_sync_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x22,&val_e2);
    if(enable)
    {
        //open rf new sync agc mode
        val_e2 |= (1<<3);
    }
    else
    {
        //close rf new sync agc mode
        val_e2 &= ~(1<<3);
    }
    btdrv_write_rf_reg(0x22,val_e2);
}

void bt_drv_rf_set_ble_sync_agc_enable(bool enable)
{
    uint16_t val_e2 = 0;
    btdrv_read_rf_reg(0x22,&val_e2);
    if(enable)
    {
        //open rf new sync agc mode
        val_e2 |= (1<<2);
    }
    else
    {
        //close rf new sync agc mode
        val_e2 &= ~(1<<2);
    }
    btdrv_write_rf_reg(0x22,val_e2);
}
