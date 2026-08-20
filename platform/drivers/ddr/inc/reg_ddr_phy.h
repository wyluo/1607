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

#ifndef __REG_DDR_PHY_H__
#define __REG_DDR_PHY_H__

#include "plat_types.h"

struct DDR_PHY_T {
    __IO uint32_t REG_000;
    __IO uint32_t REG_004;
    __IO uint32_t REG_008;
    __IO uint32_t REG_00C;
    __IO uint32_t REG_010;
    __IO uint32_t REG_014;
    __IO uint32_t REG_018;
    __IO uint32_t REG_01C;
    __IO uint32_t REG_020;
    __IO uint32_t REG_024;
    __IO uint32_t REG_028;
    __IO uint32_t REG_02C;
    __IO uint32_t REG_030;
    __IO uint32_t REG_034;
    __IO uint32_t REG_038;
    __IO uint32_t REG_03C;
    __IO uint32_t REG_040;
    __IO uint32_t REG_044;
    __IO uint32_t REG_048;
    __IO uint32_t REG_04C;
    __IO uint32_t REG_050;
    __IO uint32_t REG_054;
    __IO uint32_t REG_058;
    __IO uint32_t REG_05C;
    __IO uint32_t REG_060;
    __IO uint32_t REG_064;
    __IO uint32_t REG_068;
    __IO uint32_t REG_06C;
    __IO uint32_t REG_070;
    __IO uint32_t REG_074;
    __IO uint32_t REG_078;
    __IO uint32_t REG_07C;
    __IO uint32_t REG_080;
    __IO uint32_t REG_084;
    __IO uint32_t REG_088;
    __IO uint32_t REG_08C;
    __IO uint32_t REG_090;
    __IO uint32_t REG_094;
    __IO uint32_t REG_098;
    __IO uint32_t REG_09C;
    __IO uint32_t REG_0A0;
    __IO uint32_t REG_0A4;
    __IO uint32_t REG_0A8;
    __IO uint32_t REG_0AC;
    __IO uint32_t REG_0B0;
    __IO uint32_t REG_0B4;
    __IO uint32_t REG_0B8;
    __IO uint32_t REG_0BC;
    __IO uint32_t REG_0C0;
    __IO uint32_t REG_0C4;
    __IO uint32_t REG_0C8;
    __IO uint32_t REG_0CC;
    __IO uint32_t REG_RESERVED_D0[12];
    __IO uint32_t REG_100;
    __IO uint32_t REG_104;
    __IO uint32_t REG_108;
    __IO uint32_t REG_10C;
    __IO uint32_t REG_110;
    __IO uint32_t REG_114;
    __IO uint32_t REG_118;
    __IO uint32_t REG_11C;
    __IO uint32_t REG_120;
    __IO uint32_t REG_124;
    __IO uint32_t REG_128;
    __IO uint32_t REG_12C;
    __IO uint32_t REG_RESERVED_130[52];
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_210;
    __IO uint32_t REG_214;
    __IO uint32_t REG_218;
    __IO uint32_t REG_21C;
    __IO uint32_t REG_RESERVED_220[56];
    __IO uint32_t REG_300;
    __IO uint32_t REG_304;
    __IO uint32_t REG_308;
    __IO uint32_t REG_30C;
    __IO uint32_t REG_310;
    __IO uint32_t REG_314;
    __IO uint32_t REG_318;
    __IO uint32_t REG_31C;
    __IO uint32_t REG_320;
    __IO uint32_t REG_324;
    __IO uint32_t REG_328;
    __IO uint32_t REG_32C;
    __IO uint32_t REG_330;
    __IO uint32_t REG_RESERVED_334[51];
    __IO uint32_t REG_400;
    __IO uint32_t REG_404;
    __IO uint32_t REG_408;
    __IO uint32_t REG_40C;
    __IO uint32_t REG_410;
    __IO uint32_t REG_414;
    __IO uint32_t REG_418;
    __IO uint32_t REG_41C;
    __IO uint32_t REG_420;
    __IO uint32_t REG_424;
    __IO uint32_t REG_428;
    __IO uint32_t REG_42C;
    __IO uint32_t REG_430;
    __IO uint32_t REG_434;
    __IO uint32_t REG_438;
    __IO uint32_t REG_43C;
    __IO uint32_t REG_440;
    __IO uint32_t REG_444;
    __IO uint32_t REG_448;
    __IO uint32_t REG_44C;
    __IO uint32_t REG_450;
    __IO uint32_t REG_454;
    __IO uint32_t REG_458;
    __IO uint32_t REG_45C;
    __IO uint32_t REG_460;
    __IO uint32_t REG_464;
    __IO uint32_t REG_468;
    __IO uint32_t REG_46C;
    __IO uint32_t REG_RESERVED_470[228];
    __IO uint32_t REG_800;
    __IO uint32_t REG_804;
    __IO uint32_t REG_808;
    __IO uint32_t REG_80C;
    __IO uint32_t REG_810;
    __IO uint32_t REG_814;
    __IO uint32_t REG_818;
    __IO uint32_t REG_81C;
    __IO uint32_t REG_820;
    __IO uint32_t REG_824;
    __IO uint32_t REG_828;
    __IO uint32_t REG_82C;
    __IO uint32_t REG_830;
    __IO uint32_t REG_834;
    __IO uint32_t REG_838;
    __IO uint32_t REG_83C;
    __IO uint32_t REG_840;
    __IO uint32_t REG_844;
    __IO uint32_t REG_848;
    __IO uint32_t REG_84C;
    __IO uint32_t REG_850;
    __IO uint32_t REG_854;
    __IO uint32_t REG_858;
    __IO uint32_t REG_85C;
    __IO uint32_t REG_860;
    __IO uint32_t REG_864;
    __IO uint32_t REG_868;
    __IO uint32_t REG_86C;
    __IO uint32_t REG_870;
    __IO uint32_t REG_874;
}; // length verify OK

// reg_00
#define DDR_PHY_CTRL_DLY_CH0(n)                             (((n) & 0x3) << 0)
#define DDR_PHY_CTRL_DLY_CH0_MASK                           (0x3 << 0)
#define DDR_PHY_CTRL_DLY_CH0_SHIFT                          (0)
#define DDR_PHY_WPRE_STATIC_CH0                             (1 << 2)
#define DDR_PHY_T_WPRE_CH0(n)                               (((n) & 0x7) << 3)
#define DDR_PHY_T_WPRE_CH0_MASK                             (0x7 << 3)
#define DDR_PHY_T_WPRE_CH0_SHIFT                            (3)
#define DDR_PHY_T_WPST_CH0(n)                               (((n) & 0x7) << 6)
#define DDR_PHY_T_WPST_CH0_MASK                             (0x7 << 6)
#define DDR_PHY_T_WPST_CH0_SHIFT                            (6)
#define DDR_PHY_T_DQSCK0_CH0(n)                             (((n) & 0x1F) << 9)
#define DDR_PHY_T_DQSCK0_CH0_MASK                           (0x1F << 9)
#define DDR_PHY_T_DQSCK0_CH0_SHIFT                          (9)
#define DDR_PHY_T_RDGT_EXT0_CH0(n)                          (((n) & 0xF) << 14)
#define DDR_PHY_T_RDGT_EXT0_CH0_MASK                        (0xF << 14)
#define DDR_PHY_T_RDGT_EXT0_CH0_SHIFT                       (14)
#define DDR_PHY_T_DQSCK1_CH0(n)                             (((n) & 0x1F) << 18)
#define DDR_PHY_T_DQSCK1_CH0_MASK                           (0x1F << 18)
#define DDR_PHY_T_DQSCK1_CH0_SHIFT                          (18)
#define DDR_PHY_T_RDGT_EXT1_CH0(n)                          (((n) & 0xF) << 23)
#define DDR_PHY_T_RDGT_EXT1_CH0_MASK                        (0xF << 23)
#define DDR_PHY_T_RDGT_EXT1_CH0_SHIFT                       (23)
#define DDR_PHY_T_PSRAM_LZ_CH0(n)                           (((n) & 0x7) << 27)
#define DDR_PHY_T_PSRAM_LZ_CH0_MASK                         (0x7 << 27)
#define DDR_PHY_T_PSRAM_LZ_CH0_SHIFT                        (27)
#define DDR_PHY_CTRL_DLY_CAL_CH0(n)                         (((n) & 0x3) << 30)
#define DDR_PHY_CTRL_DLY_CAL_CH0_MASK                       (0x3 << 30)
#define DDR_PHY_CTRL_DLY_CAL_CH0_SHIFT                      (30)

// reg_04
#define DDR_PHY_DDR_RESETN_CH0                              (1 << 0)
#define DDR_PHY_DDR_RESETN_DR_CH0                           (1 << 1)

// reg_08
#define DDR_PHY_REG_IDLE_PSRAM_DQ_OEN                       (1 << 0)
#define DDR_PHY_REG_IDLE_PSRAM_DQS_OEN                      (1 << 1)
#define DDR_PHY_REG_PSRAM_CS_POLARITY                       (1 << 2)
#define DDR_PHY_REG_MAN_PUSH_EN(n)                          (((n) & 0x3) << 3)
#define DDR_PHY_REG_MAN_PUSH_EN_MASK                        (0x3 << 3)
#define DDR_PHY_REG_MAN_PUSH_EN_SHIFT                       (3)
#define DDR_PHY_T_PSRAM_CS_EXT(n)                           (((n) & 0x3) << 5)
#define DDR_PHY_T_PSRAM_CS_EXT_MASK                         (0x3 << 5)
#define DDR_PHY_T_PSRAM_CS_EXT_SHIFT                        (5)
#define DDR_PHY_T_PSRAM_CLKEN_EXT(n)                        (((n) & 0x3) << 7)
#define DDR_PHY_T_PSRAM_CLKEN_EXT_MASK                      (0x3 << 7)
#define DDR_PHY_T_PSRAM_CLKEN_EXT_SHIFT                     (7)
#define DDR_PHY_T_PSRAM_CA_LAT(n)                           (((n) & 0x3) << 9)
#define DDR_PHY_T_PSRAM_CA_LAT_MASK                         (0x3 << 9)
#define DDR_PHY_T_PSRAM_CA_LAT_SHIFT                        (9)
#define DDR_PHY_T_DDR_CA_LAT(n)                             (((n) & 0x3) << 11)
#define DDR_PHY_T_DDR_CA_LAT_MASK                           (0x3 << 11)
#define DDR_PHY_T_DDR_CA_LAT_SHIFT                          (11)
#define DDR_PHY_T_PSRAM_DQ_LAT(n)                           (((n) & 0x3) << 13)
#define DDR_PHY_T_PSRAM_DQ_LAT_MASK                         (0x3 << 13)
#define DDR_PHY_T_PSRAM_DQ_LAT_SHIFT                        (13)
#define DDR_PHY_REG_PUSH_EN                                 (1 << 15)
#define DDR_PHY_T_PSRAM_CS_LAT                              (1 << 16)
#define DDR_PHY_T_PSRAM_CA_FLAG_EXT(n)                      (((n) & 0x7) << 17)
#define DDR_PHY_T_PSRAM_CA_FLAG_EXT_MASK                    (0x7 << 17)
#define DDR_PHY_T_PSRAM_CA_FLAG_EXT_SHIFT                   (17)
#define DDR_PHY_REG_DDR_DM_POL                              (1 << 20)
#define DDR_PHY_T_DDR_DQ_LAT(n)                             (((n) & 0x7) << 21)
#define DDR_PHY_T_DDR_DQ_LAT_MASK                           (0x7 << 21)
#define DDR_PHY_T_DDR_DQ_LAT_SHIFT                          (21)

// reg_0c
#define DDR_PHY_DQS_DM_MERGE_EN                             (1 << 0)
#define DDR_PHY_PSRAM_RX_VALID_SEL                          (1 << 1)
#define DDR_PHY_PSRAM_WPST_STATIC                           (1 << 2)
#define DDR_PHY_PSRAM_RX_RDY_SEL                            (1 << 3)
#define DDR_PHY_PSRAM_FINE_CLK_EN                           (1 << 4)
#define DDR_PHY_PSRAM_CA_DLY_HALF                           (1 << 5)
#define DDR_PHY_PSRAM_RX_RDY_POL                            (1 << 6)

// reg_10
#define DDR_PHY_T_RD_ODT0_CH0(n)                            (((n) & 0xF) << 0)
#define DDR_PHY_T_RD_ODT0_CH0_MASK                          (0xF << 0)
#define DDR_PHY_T_RD_ODT0_CH0_SHIFT                         (0)
#define DDR_PHY_T_RD_ODT1_CH0(n)                            (((n) & 0xF) << 4)
#define DDR_PHY_T_RD_ODT1_CH0_MASK                          (0xF << 4)
#define DDR_PHY_T_RD_ODT1_CH0_SHIFT                         (4)

// reg_14
#define DDR_PHY_DDR_CA_ODT_CH0                              (1 << 0)

// reg_18
#define DDR_PHY_T_WTURN(n)                                  (((n) & 0x7) << 0)
#define DDR_PHY_T_WTURN_MASK                                (0x7 << 0)
#define DDR_PHY_T_WTURN_SHIFT                               (0)
#define DDR_PHY_T_WTURN1(n)                                 (((n) & 0x7) << 3)
#define DDR_PHY_T_WTURN1_MASK                               (0x7 << 3)
#define DDR_PHY_T_WTURN1_SHIFT                              (3)
#define DDR_PHY_AUTO_PUSH_EXT_COUNT(n)                      (((n) & 0xF) << 6)
#define DDR_PHY_AUTO_PUSH_EXT_COUNT_MASK                    (0xF << 6)
#define DDR_PHY_AUTO_PUSH_EXT_COUNT_SHIFT                   (6)

// reg_1c
#define DDR_PHY_DDRC_MODE                                   (1 << 0)
#define DDR_PHY_DDRC_CLK_SEL                                (1 << 1)
#define DDR_PHY_AXCACHE_DR                                  (1 << 2)

// reg_20
#define DDR_PHY_T_PHY_RXLAT_CH0(n)                          (((n) & 0xF) << 0)
#define DDR_PHY_T_PHY_RXLAT_CH0_MASK                        (0xF << 0)
#define DDR_PHY_T_PHY_RXLAT_CH0_SHIFT                       (0)

// reg_24
#define DDR_PHY_DDRM0BYPCLK_FORCE                           (1 << 0)
#define DDR_PHY_DDRM1BYPCLK_FORCE                           (1 << 1)
#define DDR_PHY_DDRM2BYPCLK_FORCE                           (1 << 2)
#define DDR_PHY_DDRM3BYPCLK_FORCE                           (1 << 3)
#define DDR_PHY_DDRM0CLK_FORCE                              (1 << 4)
#define DDR_PHY_DDRM0CLK_HI_FORCE                           (1 << 5)
#define DDR_PHY_DDRM1CLK_FORCE                              (1 << 6)
#define DDR_PHY_DDR_ALL_CLK_FORCE                           (1 << 7)
#define DDR_PHY_DDRS0CLK_FORCE                              (1 << 8)
#define DDR_PHY_DDRS1CLK_FORCE                              (1 << 9)
#define DDR_PHY_DDRS2CLK_FORCE                              (1 << 10)
#define DDR_PHY_DDRS3CLK_FORCE                              (1 << 11)
#define DDR_PHY_GPVCLK_FORCE                                (1 << 12)
#define DDR_PHY_PCK_ENTRY_DELAY(n)                          (((n) & 0xFF) << 13)
#define DDR_PHY_PCK_ENTRY_DELAY_MASK                        (0xFF << 13)
#define DDR_PHY_PCK_ENTRY_DELAY_SHIFT                       (13)

// reg_28
#define DDR_PHY_PWRUP_INIT_START_CH0                        (1 << 0)
#define DDR_PHY_PWRUP_INIT_RESTART_CH0                      (1 << 1)
#define DDR_PHY_PWRUP_INIT_CLR_CH0                          (1 << 2)
#define DDR_PHY_PWRUP_SW_INIT_INT_CH0                       (1 << 3)
#define DDR_PHY_PWRUP_INIT_DR_CH0                           (1 << 4)
#define DDR_PHY_PWRUP_INIT_COMPLETE_CH0                     (1 << 5)
#define DDR_PHY_PWRUP_INIT_CHIP_CH0(n)                      (((n) & 0x3) << 6)
#define DDR_PHY_PWRUP_INIT_CHIP_CH0_MASK                    (0x3 << 6)
#define DDR_PHY_PWRUP_INIT_CHIP_CH0_SHIFT                   (6)
#define DDR_PHY_PWRUP_INIT_COMPLETE_STS_CH0                 (1 << 8)

// reg_30
#define DDR_PHY_PHY0_CA_VREF_TR_REQ                         (1 << 0)
#define DDR_PHY_PHY0_CA_VREF_TR_CS                          (1 << 1)
#define DDR_PHY_PHY0_RDLVL_EYE_TR_REQ                       (1 << 2)
#define DDR_PHY_PHY0_RDLVL_EYE_TR_CS                        (1 << 3)
#define DDR_PHY_PHY0_RDLVL_GT_TR_REQ                        (1 << 4)
#define DDR_PHY_PHY0_RDLVL_GT_TR_CS                         (1 << 5)
#define DDR_PHY_PHY0_WRLVL_TR_REQ                           (1 << 6)
#define DDR_PHY_PHY0_WRLVL_TR_CS                            (1 << 7)
#define DDR_PHY_PHY0_WRLVL_EYE_TR_REQ                       (1 << 8)
#define DDR_PHY_PHY0_WRLVL_EYE_TR_CS                        (1 << 9)
#define DDR_PHY_PHY0_UPD_REQ                                (1 << 10)
#define DDR_PHY_PHY0_UPD_TYPE(n)                            (((n) & 0x3) << 11)
#define DDR_PHY_PHY0_UPD_TYPE_MASK                          (0x3 << 11)
#define DDR_PHY_PHY0_UPD_TYPE_SHIFT                         (11)
#define DDR_PHY_PHY0_RD_PREAMPLE_TR_EN                      (1 << 13)
#define DDR_PHY_PHY0_UPD_ACK                                (1 << 14)
#define DDR_PHY_PHY0_TR_FSM(n)                              (((n) & 0xF) << 15)
#define DDR_PHY_PHY0_TR_FSM_MASK                            (0xF << 15)
#define DDR_PHY_PHY0_TR_FSM_SHIFT                           (15)

// reg_34
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH0(n)                  (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH0_MASK                (0x3F << 0)
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH0_SHIFT               (0)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH0(n)                 (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH0_MASK               (0x3F << 6)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH0_SHIFT              (6)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH0(n)                  (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH0_MASK                (0x3F << 12)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH0_SHIFT               (12)

// reg_38
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH0(n)                  (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH0_MASK                (0x3F << 0)
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH0_SHIFT               (0)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH0(n)                 (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH0_MASK               (0x3F << 6)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH0_SHIFT              (6)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH0(n)                  (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH0_MASK                (0x3F << 12)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH0_SHIFT               (12)

// reg_3c
#define DDR_PHY_PHY0_TR_GT_DQS0_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_GT_DQS0_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_GT_DQS0_VAL_SHIFT                   (0)

// reg_40
#define DDR_PHY_PHY0_TR_GT_DQS1_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_GT_DQS1_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_GT_DQS1_VAL_SHIFT                   (0)

// reg_44
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH0(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH0_MASK                   (0x3F << 0)
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH0_SHIFT                  (0)
#define DDR_PHY_TR_WRLVL_WLO_CH0(n)                         (((n) & 0x7F) << 6)
#define DDR_PHY_TR_WRLVL_WLO_CH0_MASK                       (0x7F << 6)
#define DDR_PHY_TR_WRLVL_WLO_CH0_SHIFT                      (6)

// reg_48
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH0(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH0_MASK               (0x3F << 0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH0_SHIFT              (0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH0(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH0_MASK              (0x3F << 6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH0_SHIFT             (6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH0(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH0_MASK               (0x3F << 12)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH0_SHIFT              (12)

// reg_4c
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH0(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH0_MASK               (0x3F << 0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH0_SHIFT              (0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH0(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH0_MASK              (0x3F << 6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH0_SHIFT             (6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH0(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH0_MASK               (0x3F << 12)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH0_SHIFT              (12)

// reg_50
#define DDR_PHY_PHY0_TR_WRLVL_DQS0_VAL(n)                   (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_WRLVL_DQS0_VAL_MASK                 (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_WRLVL_DQS0_VAL_SHIFT                (0)

// reg_54
#define DDR_PHY_PHY0_TR_WRLVL_DQS1_VAL(n)                   (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_WRLVL_DQS1_VAL_MASK                 (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_WRLVL_DQS1_VAL_SHIFT                (0)

// reg_58
#define DDR_PHY_TR_VREFCA_CS_DLYMIN(n)                      (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CS_DLYMIN_MASK                    (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CS_DLYMIN_SHIFT                   (0)
#define DDR_PHY_TR_VREFCA_CS_DLYSTEP(n)                     (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CS_DLYSTEP_MASK                   (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CS_DLYSTEP_SHIFT                  (6)
#define DDR_PHY_TR_VREFCA_CS_DLYMAX(n)                      (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CS_DLYMAX_MASK                    (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CS_DLYMAX_SHIFT                   (12)

// reg_5c
#define DDR_PHY_TR_VREFCA_CA0_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA0_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA0_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA0_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA0_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA0_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA0_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA0_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA0_DLYMAX_SHIFT                  (12)

// reg_60
#define DDR_PHY_TR_VREFCA_CA1_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA1_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA1_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA1_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA1_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA1_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA1_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA1_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA1_DLYMAX_SHIFT                  (12)

// reg_64
#define DDR_PHY_TR_VREFCA_CA2_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA2_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA2_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA2_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA2_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA2_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA2_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA2_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA2_DLYMAX_SHIFT                  (12)

// reg_68
#define DDR_PHY_TR_VREFCA_CA3_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA3_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA3_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA3_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA3_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA3_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA3_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA3_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA3_DLYMAX_SHIFT                  (12)

// reg_6c
#define DDR_PHY_TR_VREFCA_CA4_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA4_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA4_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA4_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA4_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA4_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA4_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA4_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA4_DLYMAX_SHIFT                  (12)

// reg_70
#define DDR_PHY_TR_VREFCA_CA5_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA5_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA5_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA5_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA5_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA5_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA5_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA5_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA5_DLYMAX_SHIFT                  (12)

// reg_74
#define DDR_PHY_TR_VREFCA_CA6_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA6_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA6_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA6_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA6_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA6_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA6_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA6_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA6_DLYMAX_SHIFT                  (12)

// reg_78
#define DDR_PHY_TR_VREFCA_CA7_DLYMIN(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_VREFCA_CA7_DLYMIN_MASK                   (0x3F << 0)
#define DDR_PHY_TR_VREFCA_CA7_DLYMIN_SHIFT                  (0)
#define DDR_PHY_TR_VREFCA_CA7_DLYSTEP(n)                    (((n) & 0x3F) << 6)
#define DDR_PHY_TR_VREFCA_CA7_DLYSTEP_MASK                  (0x3F << 6)
#define DDR_PHY_TR_VREFCA_CA7_DLYSTEP_SHIFT                 (6)
#define DDR_PHY_TR_VREFCA_CA7_DLYMAX(n)                     (((n) & 0x3F) << 12)
#define DDR_PHY_TR_VREFCA_CA7_DLYMAX_MASK                   (0x3F << 12)
#define DDR_PHY_TR_VREFCA_CA7_DLYMAX_SHIFT                  (12)

// reg_80
#define DDR_PHY_PHY0_TR_VREFCA_CA0_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA0_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA0_CMP_VAL_SHIFT            (0)

// reg_84
#define DDR_PHY_PHY0_TR_VREFCA_CA1_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA1_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA1_CMP_VAL_SHIFT            (0)

// reg_88
#define DDR_PHY_PHY0_TR_VREFCA_CA2_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA2_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA2_CMP_VAL_SHIFT            (0)

// reg_8c
#define DDR_PHY_PHY0_TR_VREFCA_CA3_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA3_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA3_CMP_VAL_SHIFT            (0)

// reg_90
#define DDR_PHY_PHY0_TR_VREFCA_CA4_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA4_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA4_CMP_VAL_SHIFT            (0)

// reg_94
#define DDR_PHY_PHY0_TR_VREFCA_CA5_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA5_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_VREFCA_CA5_CMP_VAL_SHIFT            (0)

// reg_98
#define DDR_PHY_T_VREFCA_ADR(n)                             (((n) & 0x3F) << 0)
#define DDR_PHY_T_VREFCA_ADR_MASK                           (0x3F << 0)
#define DDR_PHY_T_VREFCA_ADR_SHIFT                          (0)

// reg_9c
#define DDR_PHY_REG_DIG_DQS_IN_EN_DR(n)                     (((n) & 0x3) << 0)
#define DDR_PHY_REG_DIG_DQS_IN_EN_DR_MASK                   (0x3 << 0)
#define DDR_PHY_REG_DIG_DQS_IN_EN_DR_SHIFT                  (0)
#define DDR_PHY_REG_DIG_DQS_IN_EN(n)                        (((n) & 0xF) << 2)
#define DDR_PHY_REG_DIG_DQS_IN_EN_MASK                      (0xF << 2)
#define DDR_PHY_REG_DIG_DQS_IN_EN_SHIFT                     (2)

// reg_a0
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH0(n)               (((n) & 0xFFFF) << 0)
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH0_MASK             (0xFFFF << 0)
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH0_SHIFT            (0)
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH1(n)               (((n) & 0xFFFF) << 16)
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH1_MASK             (0xFFFF << 16)
#define DDR_PHY_DIRECT_RECORD_OF_RX_DQ_CH1_SHIFT            (16)

// reg_a4
#define DDR_PHY_DDR_RX_ALERT                                (1 << 0)

// reg_a8
#define DDR_PHY_REG_DQS_INVALID_HIGH                        (1 << 0)

// reg_ac
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH0(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH0_MASK               (0x3F << 0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH0_SHIFT              (0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH0(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH0_MASK              (0x3F << 6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH0_SHIFT             (6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH0(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH0_MASK               (0x3F << 12)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH0_SHIFT              (12)

// reg_b0
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH0(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH0_MASK               (0x3F << 0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH0_SHIFT              (0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH0(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH0_MASK              (0x3F << 6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH0_SHIFT             (6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH0(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH0_MASK               (0x3F << 12)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH0_SHIFT              (12)

// reg_b4
#define DDR_PHY_PHY0_TR_RX_DQS0_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_RX_DQS0_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_RX_DQS0_VAL_SHIFT                   (0)

// reg_b8
#define DDR_PHY_PHY0_TR_RX_DQS1_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_TR_RX_DQS1_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_TR_RX_DQS1_VAL_SHIFT                   (0)

// reg_bc
#define DDR_PHY_TR_RDLVL_DQ_PATTERN00(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN00_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN00_SHIFT                 (0)

// reg_c0
#define DDR_PHY_TR_RDLVL_DQ_PATTERN01(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN01_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN01_SHIFT                 (0)

// reg_c4
#define DDR_PHY_TR_RDLVL_DQ_PATTERN10(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN10_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN10_SHIFT                 (0)

// reg_c8
#define DDR_PHY_TR_RDLVL_DQ_PATTERN11(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN11_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_TR_RDLVL_DQ_PATTERN11_SHIFT                 (0)

// reg_cc
#define DDR_PHY_PHY0_RX_CNT_CLR                             (1 << 0)
#define DDR_PHY_PHY1_RX_CNT_CLR                             (1 << 1)

// reg_100
#define DDR_PHY_T_INIT1(n)                                  (((n) & 0xFFFF) << 0)
#define DDR_PHY_T_INIT1_MASK                                (0xFFFF << 0)
#define DDR_PHY_T_INIT1_SHIFT                               (0)
#define DDR_PHY_T_INIT2(n)                                  (((n) & 0xF) << 16)
#define DDR_PHY_T_INIT2_MASK                                (0xF << 16)
#define DDR_PHY_T_INIT2_SHIFT                               (16)

// reg_104
#define DDR_PHY_T_INIT3(n)                                  (((n) & 0x1FFFFF) << 0)
#define DDR_PHY_T_INIT3_MASK                                (0x1FFFFF << 0)
#define DDR_PHY_T_INIT3_SHIFT                               (0)

// reg_108
#define DDR_PHY_T_INIT4(n)                                  (((n) & 0xF) << 0)
#define DDR_PHY_T_INIT4_MASK                                (0xF << 0)
#define DDR_PHY_T_INIT4_SHIFT                               (0)
#define DDR_PHY_T_INIT5(n)                                  (((n) & 0xFF) << 4)
#define DDR_PHY_T_INIT5_MASK                                (0xFF << 4)
#define DDR_PHY_T_INIT5_SHIFT                               (4)
#define DDR_PHY_T_INIT_MRS(n)                               (((n) & 0xFF) << 12)
#define DDR_PHY_T_INIT_MRS_MASK                             (0xFF << 12)
#define DDR_PHY_T_INIT_MRS_SHIFT                            (12)

// reg_10c
#define DDR_PHY_T_ZQCAL(n)                                  (((n) & 0xFFFF) << 0)
#define DDR_PHY_T_ZQCAL_MASK                                (0xFFFF << 0)
#define DDR_PHY_T_ZQCAL_SHIFT                               (0)
#define DDR_PHY_T_ZQLAT(n)                                  (((n) & 0xFFFF) << 16)
#define DDR_PHY_T_ZQLAT_MASK                                (0xFFFF << 16)
#define DDR_PHY_T_ZQLAT_SHIFT                               (16)

// reg_110
#define DDR_PHY_INIT_MR13(n)                                (((n) & 0xFF) << 0)
#define DDR_PHY_INIT_MR13_MASK                              (0xFF << 0)
#define DDR_PHY_INIT_MR13_SHIFT                             (0)
#define DDR_PHY_INIT_MR1(n)                                 (((n) & 0xFF) << 8)
#define DDR_PHY_INIT_MR1_MASK                               (0xFF << 8)
#define DDR_PHY_INIT_MR1_SHIFT                              (8)
#define DDR_PHY_INIT_MR2(n)                                 (((n) & 0xFF) << 16)
#define DDR_PHY_INIT_MR2_MASK                               (0xFF << 16)
#define DDR_PHY_INIT_MR2_SHIFT                              (16)
#define DDR_PHY_INIT_MR3(n)                                 (((n) & 0xFF) << 24)
#define DDR_PHY_INIT_MR3_MASK                               (0xFF << 24)
#define DDR_PHY_INIT_MR3_SHIFT                              (24)

// reg_114
#define DDR_PHY_T_CMD_DLY_SWITCH(n)                         (((n) & 0x7) << 0)
#define DDR_PHY_T_CMD_DLY_SWITCH_MASK                       (0x7 << 0)
#define DDR_PHY_T_CMD_DLY_SWITCH_SHIFT                      (0)
#define DDR_PHY_PSRAM_CA_DLY_SW_EN                          (1 << 3)

// reg_118
#define DDR_PHY_PHY0_PSRAM_CA_DQS_VAL(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY0_PSRAM_CA_DQS_VAL_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_PHY0_PSRAM_CA_DQS_VAL_SHIFT                 (0)

// reg_11c
#define DDR_PHY_REG0_PAD_MUX(n)                             (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_REG0_PAD_MUX_MASK                           (0xFFFFFFFF << 0)
#define DDR_PHY_REG0_PAD_MUX_SHIFT                          (0)

// reg_120
#define DDR_PHY_REG1_PAD_MUX(n)                             (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_REG1_PAD_MUX_MASK                           (0xFFFFFFFF << 0)
#define DDR_PHY_REG1_PAD_MUX_SHIFT                          (0)

// reg_124
#define DDR_PHY_PHY0_RX_POS_NEG_SEL                         (1 << 0)
#define DDR_PHY_PHY1_RX_POS_NEG_SEL                         (1 << 1)

// reg_128
#define DDR_PHY_CA_LOOPBACK_TEST                            (1 << 0)

// reg_12c
#define DDR_PHY_AUTO_CLK_GATE_MASK(n)                       (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_AUTO_CLK_GATE_MASK_MASK                     (0xFFFFFFFF << 0)
#define DDR_PHY_AUTO_CLK_GATE_MASK_SHIFT                    (0)

// reg_200
#define DDR_PHY_T_DDR_PW_RESET_L(n)                         (((n) & 0x3FFFFF) << 0)
#define DDR_PHY_T_DDR_PW_RESET_L_MASK                       (0x3FFFFF << 0)
#define DDR_PHY_T_DDR_PW_RESET_L_SHIFT                      (0)

// reg_204
#define DDR_PHY_T_DDR_PW_RESET_H_MIN(n)                     (((n) & 0xFFFFF) << 0)
#define DDR_PHY_T_DDR_PW_RESET_H_MIN_MASK                   (0xFFFFF << 0)
#define DDR_PHY_T_DDR_PW_RESET_H_MIN_SHIFT                  (0)

// reg_208
#define DDR_PHY_T_DDR_PW_CKSRX(n)                           (((n) & 0xF) << 0)
#define DDR_PHY_T_DDR_PW_CKSRX_MASK                         (0xF << 0)
#define DDR_PHY_T_DDR_PW_CKSRX_SHIFT                        (0)
#define DDR_PHY_T_DDR_PW_XPR(n)                             (((n) & 0xFF) << 4)
#define DDR_PHY_T_DDR_PW_XPR_MASK                           (0xFF << 4)
#define DDR_PHY_T_DDR_PW_XPR_SHIFT                          (4)
#define DDR_PHY_T_DDR_PW_MRD(n)                             (((n) & 0xF) << 12)
#define DDR_PHY_T_DDR_PW_MRD_MASK                           (0xF << 12)
#define DDR_PHY_T_DDR_PW_MRD_SHIFT                          (12)
#define DDR_PHY_T_DDR_PW_MOD(n)                             (((n) & 0x1F) << 16)
#define DDR_PHY_T_DDR_PW_MOD_MASK                           (0x1F << 16)
#define DDR_PHY_T_DDR_PW_MOD_SHIFT                          (16)
#define DDR_PHY_T_DDR_PW_DLLK(n)                            (((n) & 0x3FF) << 21)
#define DDR_PHY_T_DDR_PW_DLLK_MASK                          (0x3FF << 21)
#define DDR_PHY_T_DDR_PW_DLLK_SHIFT                         (21)

// reg_20c
#define DDR_PHY_T_DDR_PW_ZQINIT(n)                          (((n) & 0x3FF) << 0)
#define DDR_PHY_T_DDR_PW_ZQINIT_MASK                        (0x3FF << 0)
#define DDR_PHY_T_DDR_PW_ZQINIT_SHIFT                       (0)

// reg_210
#define DDR_PHY_INIT_DDR_MR0(n)                             (((n) & 0xFFFF) << 0)
#define DDR_PHY_INIT_DDR_MR0_MASK                           (0xFFFF << 0)
#define DDR_PHY_INIT_DDR_MR0_SHIFT                          (0)
#define DDR_PHY_INIT_DDR_MR1(n)                             (((n) & 0xFFFF) << 16)
#define DDR_PHY_INIT_DDR_MR1_MASK                           (0xFFFF << 16)
#define DDR_PHY_INIT_DDR_MR1_SHIFT                          (16)

// reg_214
#define DDR_PHY_INIT_DDR_MR2(n)                             (((n) & 0xFFFF) << 0)
#define DDR_PHY_INIT_DDR_MR2_MASK                           (0xFFFF << 0)
#define DDR_PHY_INIT_DDR_MR2_SHIFT                          (0)
#define DDR_PHY_INIT_DDR_MR3(n)                             (((n) & 0xFFFF) << 16)
#define DDR_PHY_INIT_DDR_MR3_MASK                           (0xFFFF << 16)
#define DDR_PHY_INIT_DDR_MR3_SHIFT                          (16)

// reg_218
#define DDR_PHY_INIT_DDR_MR4(n)                             (((n) & 0xFFFF) << 0)
#define DDR_PHY_INIT_DDR_MR4_MASK                           (0xFFFF << 0)
#define DDR_PHY_INIT_DDR_MR4_SHIFT                          (0)
#define DDR_PHY_INIT_DDR_MR5(n)                             (((n) & 0xFFFF) << 16)
#define DDR_PHY_INIT_DDR_MR5_MASK                           (0xFFFF << 16)
#define DDR_PHY_INIT_DDR_MR5_SHIFT                          (16)

// reg_21c
#define DDR_PHY_INIT_DDR_MR6(n)                             (((n) & 0xFFFF) << 0)
#define DDR_PHY_INIT_DDR_MR6_MASK                           (0xFFFF << 0)
#define DDR_PHY_INIT_DDR_MR6_SHIFT                          (0)

// reg_300
#define DDR_PHY_PIN_MUX_CS_IDX(n)                           (((n) & 0x1F) << 0)
#define DDR_PHY_PIN_MUX_CS_IDX_MASK                         (0x1F << 0)
#define DDR_PHY_PIN_MUX_CS_IDX_SHIFT                        (0)
#define DDR_PHY_PIN_MUX_CKE_IDX(n)                          (((n) & 0x1F) << 5)
#define DDR_PHY_PIN_MUX_CKE_IDX_MASK                        (0x1F << 5)
#define DDR_PHY_PIN_MUX_CKE_IDX_SHIFT                       (5)
#define DDR_PHY_PIN_MUX_CLK_IDX(n)                          (((n) & 0x1F) << 10)
#define DDR_PHY_PIN_MUX_CLK_IDX_MASK                        (0x1F << 10)
#define DDR_PHY_PIN_MUX_CLK_IDX_SHIFT                       (10)
#define DDR_PHY_PIN_MUX_ODT_IDX(n)                          (((n) & 0x1F) << 15)
#define DDR_PHY_PIN_MUX_ODT_IDX_MASK                        (0x1F << 15)
#define DDR_PHY_PIN_MUX_ODT_IDX_SHIFT                       (15)
#define DDR_PHY_PIN_MUX_CA0_IDX(n)                          (((n) & 0x1F) << 20)
#define DDR_PHY_PIN_MUX_CA0_IDX_MASK                        (0x1F << 20)
#define DDR_PHY_PIN_MUX_CA0_IDX_SHIFT                       (20)
#define DDR_PHY_PIN_MUX_CA1_IDX(n)                          (((n) & 0x1F) << 25)
#define DDR_PHY_PIN_MUX_CA1_IDX_MASK                        (0x1F << 25)
#define DDR_PHY_PIN_MUX_CA1_IDX_SHIFT                       (25)

// reg_304
#define DDR_PHY_PIN_MUX_CA2_IDX(n)                          (((n) & 0x1F) << 0)
#define DDR_PHY_PIN_MUX_CA2_IDX_MASK                        (0x1F << 0)
#define DDR_PHY_PIN_MUX_CA2_IDX_SHIFT                       (0)
#define DDR_PHY_PIN_MUX_CA3_IDX(n)                          (((n) & 0x1F) << 5)
#define DDR_PHY_PIN_MUX_CA3_IDX_MASK                        (0x1F << 5)
#define DDR_PHY_PIN_MUX_CA3_IDX_SHIFT                       (5)
#define DDR_PHY_PIN_MUX_CA4_IDX(n)                          (((n) & 0x1F) << 10)
#define DDR_PHY_PIN_MUX_CA4_IDX_MASK                        (0x1F << 10)
#define DDR_PHY_PIN_MUX_CA4_IDX_SHIFT                       (10)
#define DDR_PHY_PIN_MUX_CA5_IDX(n)                          (((n) & 0x1F) << 15)
#define DDR_PHY_PIN_MUX_CA5_IDX_MASK                        (0x1F << 15)
#define DDR_PHY_PIN_MUX_CA5_IDX_SHIFT                       (15)
#define DDR_PHY_PIN_MUX_CA6_IDX(n)                          (((n) & 0x1F) << 20)
#define DDR_PHY_PIN_MUX_CA6_IDX_MASK                        (0x1F << 20)
#define DDR_PHY_PIN_MUX_CA6_IDX_SHIFT                       (20)
#define DDR_PHY_PIN_MUX_CA7_IDX(n)                          (((n) & 0x1F) << 25)
#define DDR_PHY_PIN_MUX_CA7_IDX_MASK                        (0x1F << 25)
#define DDR_PHY_PIN_MUX_CA7_IDX_SHIFT                       (25)

// reg_308
#define DDR_PHY_PIN_MUX_CA8_IDX(n)                          (((n) & 0x1F) << 0)
#define DDR_PHY_PIN_MUX_CA8_IDX_MASK                        (0x1F << 0)
#define DDR_PHY_PIN_MUX_CA8_IDX_SHIFT                       (0)
#define DDR_PHY_PIN_MUX_CA9_IDX(n)                          (((n) & 0x1F) << 5)
#define DDR_PHY_PIN_MUX_CA9_IDX_MASK                        (0x1F << 5)
#define DDR_PHY_PIN_MUX_CA9_IDX_SHIFT                       (5)
#define DDR_PHY_PIN1_MUX_CS_IDX(n)                          (((n) & 0x1F) << 10)
#define DDR_PHY_PIN1_MUX_CS_IDX_MASK                        (0x1F << 10)
#define DDR_PHY_PIN1_MUX_CS_IDX_SHIFT                       (10)
#define DDR_PHY_PIN1_MUX_CKE_IDX(n)                         (((n) & 0x1F) << 15)
#define DDR_PHY_PIN1_MUX_CKE_IDX_MASK                       (0x1F << 15)
#define DDR_PHY_PIN1_MUX_CKE_IDX_SHIFT                      (15)
#define DDR_PHY_PIN1_MUX_CLK_IDX(n)                         (((n) & 0x1F) << 20)
#define DDR_PHY_PIN1_MUX_CLK_IDX_MASK                       (0x1F << 20)
#define DDR_PHY_PIN1_MUX_CLK_IDX_SHIFT                      (20)
#define DDR_PHY_PIN1_MUX_ODT_IDX(n)                         (((n) & 0x1F) << 25)
#define DDR_PHY_PIN1_MUX_ODT_IDX_MASK                       (0x1F << 25)
#define DDR_PHY_PIN1_MUX_ODT_IDX_SHIFT                      (25)

// reg_30c
#define DDR_PHY_PIN1_MUX_CA0_IDX(n)                         (((n) & 0x1F) << 0)
#define DDR_PHY_PIN1_MUX_CA0_IDX_MASK                       (0x1F << 0)
#define DDR_PHY_PIN1_MUX_CA0_IDX_SHIFT                      (0)
#define DDR_PHY_PIN1_MUX_CA1_IDX(n)                         (((n) & 0x1F) << 5)
#define DDR_PHY_PIN1_MUX_CA1_IDX_MASK                       (0x1F << 5)
#define DDR_PHY_PIN1_MUX_CA1_IDX_SHIFT                      (5)
#define DDR_PHY_PIN1_MUX_CA2_IDX(n)                         (((n) & 0x1F) << 10)
#define DDR_PHY_PIN1_MUX_CA2_IDX_MASK                       (0x1F << 10)
#define DDR_PHY_PIN1_MUX_CA2_IDX_SHIFT                      (10)
#define DDR_PHY_PIN1_MUX_CA3_IDX(n)                         (((n) & 0x1F) << 15)
#define DDR_PHY_PIN1_MUX_CA3_IDX_MASK                       (0x1F << 15)
#define DDR_PHY_PIN1_MUX_CA3_IDX_SHIFT                      (15)
#define DDR_PHY_PIN1_MUX_CA4_IDX(n)                         (((n) & 0x1F) << 20)
#define DDR_PHY_PIN1_MUX_CA4_IDX_MASK                       (0x1F << 20)
#define DDR_PHY_PIN1_MUX_CA4_IDX_SHIFT                      (20)
#define DDR_PHY_PIN1_MUX_CA5_IDX(n)                         (((n) & 0x1F) << 25)
#define DDR_PHY_PIN1_MUX_CA5_IDX_MASK                       (0x1F << 25)
#define DDR_PHY_PIN1_MUX_CA5_IDX_SHIFT                      (25)

// reg_310
#define DDR_PHY_PIN1_MUX_CA6_IDX(n)                         (((n) & 0x1F) << 0)
#define DDR_PHY_PIN1_MUX_CA6_IDX_MASK                       (0x1F << 0)
#define DDR_PHY_PIN1_MUX_CA6_IDX_SHIFT                      (0)
#define DDR_PHY_PIN1_MUX_CA7_IDX(n)                         (((n) & 0x1F) << 5)
#define DDR_PHY_PIN1_MUX_CA7_IDX_MASK                       (0x1F << 5)
#define DDR_PHY_PIN1_MUX_CA7_IDX_SHIFT                      (5)
#define DDR_PHY_PIN1_MUX_CA8_IDX(n)                         (((n) & 0x1F) << 10)
#define DDR_PHY_PIN1_MUX_CA8_IDX_MASK                       (0x1F << 10)
#define DDR_PHY_PIN1_MUX_CA8_IDX_SHIFT                      (10)
#define DDR_PHY_PIN1_MUX_CA9_IDX(n)                         (((n) & 0x1F) << 15)
#define DDR_PHY_PIN1_MUX_CA9_IDX_MASK                       (0x1F << 15)
#define DDR_PHY_PIN1_MUX_CA9_IDX_SHIFT                      (15)

// reg_314
#define DDR_PHY_PIN_MUX_DQ0_IDX(n)                          (((n) & 0xF) << 0)
#define DDR_PHY_PIN_MUX_DQ0_IDX_MASK                        (0xF << 0)
#define DDR_PHY_PIN_MUX_DQ0_IDX_SHIFT                       (0)
#define DDR_PHY_PIN_MUX_DQ1_IDX(n)                          (((n) & 0xF) << 4)
#define DDR_PHY_PIN_MUX_DQ1_IDX_MASK                        (0xF << 4)
#define DDR_PHY_PIN_MUX_DQ1_IDX_SHIFT                       (4)
#define DDR_PHY_PIN_MUX_DQ2_IDX(n)                          (((n) & 0xF) << 8)
#define DDR_PHY_PIN_MUX_DQ2_IDX_MASK                        (0xF << 8)
#define DDR_PHY_PIN_MUX_DQ2_IDX_SHIFT                       (8)
#define DDR_PHY_PIN_MUX_DQ3_IDX(n)                          (((n) & 0xF) << 12)
#define DDR_PHY_PIN_MUX_DQ3_IDX_MASK                        (0xF << 12)
#define DDR_PHY_PIN_MUX_DQ3_IDX_SHIFT                       (12)
#define DDR_PHY_PIN_MUX_DQ4_IDX(n)                          (((n) & 0xF) << 16)
#define DDR_PHY_PIN_MUX_DQ4_IDX_MASK                        (0xF << 16)
#define DDR_PHY_PIN_MUX_DQ4_IDX_SHIFT                       (16)
#define DDR_PHY_PIN_MUX_DQ5_IDX(n)                          (((n) & 0xF) << 20)
#define DDR_PHY_PIN_MUX_DQ5_IDX_MASK                        (0xF << 20)
#define DDR_PHY_PIN_MUX_DQ5_IDX_SHIFT                       (20)
#define DDR_PHY_PIN_MUX_DQ6_IDX(n)                          (((n) & 0xF) << 24)
#define DDR_PHY_PIN_MUX_DQ6_IDX_MASK                        (0xF << 24)
#define DDR_PHY_PIN_MUX_DQ6_IDX_SHIFT                       (24)
#define DDR_PHY_PIN_MUX_DQ7_IDX(n)                          (((n) & 0xF) << 28)
#define DDR_PHY_PIN_MUX_DQ7_IDX_MASK                        (0xF << 28)
#define DDR_PHY_PIN_MUX_DQ7_IDX_SHIFT                       (28)

// reg_318
#define DDR_PHY_PIN_MUX_DQ8_IDX(n)                          (((n) & 0xF) << 0)
#define DDR_PHY_PIN_MUX_DQ8_IDX_MASK                        (0xF << 0)
#define DDR_PHY_PIN_MUX_DQ8_IDX_SHIFT                       (0)
#define DDR_PHY_PIN_MUX_DQ9_IDX(n)                          (((n) & 0xF) << 4)
#define DDR_PHY_PIN_MUX_DQ9_IDX_MASK                        (0xF << 4)
#define DDR_PHY_PIN_MUX_DQ9_IDX_SHIFT                       (4)
#define DDR_PHY_PIN_MUX_DQ10_IDX(n)                         (((n) & 0xF) << 8)
#define DDR_PHY_PIN_MUX_DQ10_IDX_MASK                       (0xF << 8)
#define DDR_PHY_PIN_MUX_DQ10_IDX_SHIFT                      (8)
#define DDR_PHY_PIN_MUX_DQ11_IDX(n)                         (((n) & 0xF) << 12)
#define DDR_PHY_PIN_MUX_DQ11_IDX_MASK                       (0xF << 12)
#define DDR_PHY_PIN_MUX_DQ11_IDX_SHIFT                      (12)
#define DDR_PHY_PIN_MUX_DQ12_IDX(n)                         (((n) & 0xF) << 16)
#define DDR_PHY_PIN_MUX_DQ12_IDX_MASK                       (0xF << 16)
#define DDR_PHY_PIN_MUX_DQ12_IDX_SHIFT                      (16)
#define DDR_PHY_PIN_MUX_DQ13_IDX(n)                         (((n) & 0xF) << 20)
#define DDR_PHY_PIN_MUX_DQ13_IDX_MASK                       (0xF << 20)
#define DDR_PHY_PIN_MUX_DQ13_IDX_SHIFT                      (20)
#define DDR_PHY_PIN_MUX_DQ14_IDX(n)                         (((n) & 0xF) << 24)
#define DDR_PHY_PIN_MUX_DQ14_IDX_MASK                       (0xF << 24)
#define DDR_PHY_PIN_MUX_DQ14_IDX_SHIFT                      (24)
#define DDR_PHY_PIN_MUX_DQ15_IDX(n)                         (((n) & 0xF) << 28)
#define DDR_PHY_PIN_MUX_DQ15_IDX_MASK                       (0xF << 28)
#define DDR_PHY_PIN_MUX_DQ15_IDX_SHIFT                      (28)

// reg_31c
#define DDR_PHY_PIN_MUX_DM0_IDX                             (1 << 0)
#define DDR_PHY_PIN_MUX_DM1_IDX                             (1 << 1)
#define DDR_PHY_PIN_MUX_DQ_OENB0_IDX                        (1 << 2)
#define DDR_PHY_PIN_MUX_DQ_OENB1_IDX                        (1 << 3)
#define DDR_PHY_PIN_MUX_DQS_OUT0_IDX                        (1 << 4)
#define DDR_PHY_PIN_MUX_DQS_OUT1_IDX                        (1 << 5)

// reg_320
#define DDR_PHY_PIN1_MUX_DQ0_IDX(n)                         (((n) & 0xF) << 0)
#define DDR_PHY_PIN1_MUX_DQ0_IDX_MASK                       (0xF << 0)
#define DDR_PHY_PIN1_MUX_DQ0_IDX_SHIFT                      (0)
#define DDR_PHY_PIN1_MUX_DQ1_IDX(n)                         (((n) & 0xF) << 4)
#define DDR_PHY_PIN1_MUX_DQ1_IDX_MASK                       (0xF << 4)
#define DDR_PHY_PIN1_MUX_DQ1_IDX_SHIFT                      (4)
#define DDR_PHY_PIN1_MUX_DQ2_IDX(n)                         (((n) & 0xF) << 8)
#define DDR_PHY_PIN1_MUX_DQ2_IDX_MASK                       (0xF << 8)
#define DDR_PHY_PIN1_MUX_DQ2_IDX_SHIFT                      (8)
#define DDR_PHY_PIN1_MUX_DQ3_IDX(n)                         (((n) & 0xF) << 12)
#define DDR_PHY_PIN1_MUX_DQ3_IDX_MASK                       (0xF << 12)
#define DDR_PHY_PIN1_MUX_DQ3_IDX_SHIFT                      (12)
#define DDR_PHY_PIN1_MUX_DQ4_IDX(n)                         (((n) & 0xF) << 16)
#define DDR_PHY_PIN1_MUX_DQ4_IDX_MASK                       (0xF << 16)
#define DDR_PHY_PIN1_MUX_DQ4_IDX_SHIFT                      (16)
#define DDR_PHY_PIN1_MUX_DQ5_IDX(n)                         (((n) & 0xF) << 20)
#define DDR_PHY_PIN1_MUX_DQ5_IDX_MASK                       (0xF << 20)
#define DDR_PHY_PIN1_MUX_DQ5_IDX_SHIFT                      (20)
#define DDR_PHY_PIN1_MUX_DQ6_IDX(n)                         (((n) & 0xF) << 24)
#define DDR_PHY_PIN1_MUX_DQ6_IDX_MASK                       (0xF << 24)
#define DDR_PHY_PIN1_MUX_DQ6_IDX_SHIFT                      (24)
#define DDR_PHY_PIN1_MUX_DQ7_IDX(n)                         (((n) & 0xF) << 28)
#define DDR_PHY_PIN1_MUX_DQ7_IDX_MASK                       (0xF << 28)
#define DDR_PHY_PIN1_MUX_DQ7_IDX_SHIFT                      (28)

// reg_324
#define DDR_PHY_PIN1_MUX_DQ8_IDX(n)                         (((n) & 0xF) << 0)
#define DDR_PHY_PIN1_MUX_DQ8_IDX_MASK                       (0xF << 0)
#define DDR_PHY_PIN1_MUX_DQ8_IDX_SHIFT                      (0)
#define DDR_PHY_PIN1_MUX_DQ9_IDX(n)                         (((n) & 0xF) << 4)
#define DDR_PHY_PIN1_MUX_DQ9_IDX_MASK                       (0xF << 4)
#define DDR_PHY_PIN1_MUX_DQ9_IDX_SHIFT                      (4)
#define DDR_PHY_PIN1_MUX_DQ10_IDX(n)                        (((n) & 0xF) << 8)
#define DDR_PHY_PIN1_MUX_DQ10_IDX_MASK                      (0xF << 8)
#define DDR_PHY_PIN1_MUX_DQ10_IDX_SHIFT                     (8)
#define DDR_PHY_PIN1_MUX_DQ11_IDX(n)                        (((n) & 0xF) << 12)
#define DDR_PHY_PIN1_MUX_DQ11_IDX_MASK                      (0xF << 12)
#define DDR_PHY_PIN1_MUX_DQ11_IDX_SHIFT                     (12)
#define DDR_PHY_PIN1_MUX_DQ12_IDX(n)                        (((n) & 0xF) << 16)
#define DDR_PHY_PIN1_MUX_DQ12_IDX_MASK                      (0xF << 16)
#define DDR_PHY_PIN1_MUX_DQ12_IDX_SHIFT                     (16)
#define DDR_PHY_PIN1_MUX_DQ13_IDX(n)                        (((n) & 0xF) << 20)
#define DDR_PHY_PIN1_MUX_DQ13_IDX_MASK                      (0xF << 20)
#define DDR_PHY_PIN1_MUX_DQ13_IDX_SHIFT                     (20)
#define DDR_PHY_PIN1_MUX_DQ14_IDX(n)                        (((n) & 0xF) << 24)
#define DDR_PHY_PIN1_MUX_DQ14_IDX_MASK                      (0xF << 24)
#define DDR_PHY_PIN1_MUX_DQ14_IDX_SHIFT                     (24)
#define DDR_PHY_PIN1_MUX_DQ15_IDX(n)                        (((n) & 0xF) << 28)
#define DDR_PHY_PIN1_MUX_DQ15_IDX_MASK                      (0xF << 28)
#define DDR_PHY_PIN1_MUX_DQ15_IDX_SHIFT                     (28)

// reg_328
#define DDR_PHY_PIN1_MUX_DM0_IDX                            (1 << 0)
#define DDR_PHY_PIN1_MUX_DM1_IDX                            (1 << 1)
#define DDR_PHY_PIN1_MUX_DQ_OENB0_IDX                       (1 << 2)
#define DDR_PHY_PIN1_MUX_DQ_OENB1_IDX                       (1 << 3)
#define DDR_PHY_PIN1_MUX_DQS_OUT0_IDX                       (1 << 4)
#define DDR_PHY_PIN1_MUX_DQS_OUT1_IDX                       (1 << 5)

// reg_32c
#define DDR_PHY_DDR3_ODT_PIN_SEL                            (1 << 0)

// reg_330
#define DDR_PHY_REG_DDR4_TEN                                (1 << 0)

// reg_400
#define DDR_PHY_DLY_MUX_DQL_RDGT_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_DQL_RDGT_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY_MUX_DQL_RDGT_IDX_SHIFT                  (0)
#define DDR_PHY_DLY_MUX_DQU_RDGT_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_DQU_RDGT_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY_MUX_DQU_RDGT_IDX_SHIFT                  (7)
#define DDR_PHY_DLY_MUX_RX_DML_IDX(n)                       (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_RX_DML_IDX_MASK                     (0x7F << 14)
#define DDR_PHY_DLY_MUX_RX_DML_IDX_SHIFT                    (14)
#define DDR_PHY_DLY_MUX_RX_DMU_IDX(n)                       (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_RX_DMU_IDX_MASK                     (0x7F << 21)
#define DDR_PHY_DLY_MUX_RX_DMU_IDX_SHIFT                    (21)

// reg_404
#define DDR_PHY_DLY_MUX_RX_DQL0_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_RX_DQL0_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_RX_DQL0_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_RX_DQL1_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_RX_DQL1_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_RX_DQL1_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_RX_DQL2_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_RX_DQL2_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_RX_DQL2_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_RX_DQL3_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_RX_DQL3_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_RX_DQL3_IDX_SHIFT                   (21)

// reg_408
#define DDR_PHY_DLY_MUX_RX_DQL4_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_RX_DQL4_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_RX_DQL4_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_RX_DQL5_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_RX_DQL5_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_RX_DQL5_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_RX_DQL6_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_RX_DQL6_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_RX_DQL6_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_RX_DQL7_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_RX_DQL7_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_RX_DQL7_IDX_SHIFT                   (21)

// reg_40c
#define DDR_PHY_DLY_MUX_RX_DQU0_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_RX_DQU0_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_RX_DQU0_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_RX_DQU1_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_RX_DQU1_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_RX_DQU1_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_RX_DQU2_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_RX_DQU2_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_RX_DQU2_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_RX_DQU3_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_RX_DQU3_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_RX_DQU3_IDX_SHIFT                   (21)

// reg_410
#define DDR_PHY_DLY_MUX_RX_DQU4_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_RX_DQU4_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_RX_DQU4_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_RX_DQU5_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_RX_DQU5_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_RX_DQU5_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_RX_DQU6_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_RX_DQU6_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_RX_DQU6_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_RX_DQU7_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_RX_DQU7_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_RX_DQU7_IDX_SHIFT                   (21)

// reg_414
#define DDR_PHY_DLY_MUX_RX_DQSL_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_RX_DQSL_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_RX_DQSL_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_RX_DQSU_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_RX_DQSU_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_RX_DQSU_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_TX_CA0_IDX(n)                       (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_CA0_IDX_MASK                     (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_CA0_IDX_SHIFT                    (14)
#define DDR_PHY_DLY_MUX_TX_CA1_IDX(n)                       (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_CA1_IDX_MASK                     (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_CA1_IDX_SHIFT                    (21)

// reg_418
#define DDR_PHY_DLY_MUX_TX_CA2_IDX(n)                       (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_CA2_IDX_MASK                     (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_CA2_IDX_SHIFT                    (0)
#define DDR_PHY_DLY_MUX_TX_CA3_IDX(n)                       (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_CA3_IDX_MASK                     (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_CA3_IDX_SHIFT                    (7)
#define DDR_PHY_DLY_MUX_TX_CA4_IDX(n)                       (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_CA4_IDX_MASK                     (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_CA4_IDX_SHIFT                    (14)
#define DDR_PHY_DLY_MUX_TX_CA5_IDX(n)                       (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_CA5_IDX_MASK                     (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_CA5_IDX_SHIFT                    (21)

// reg_41c
#define DDR_PHY_DLY_MUX_TX_CA6_IDX(n)                       (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_CA6_IDX_MASK                     (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_CA6_IDX_SHIFT                    (0)
#define DDR_PHY_DLY_MUX_TX_CA7_IDX(n)                       (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_CA7_IDX_MASK                     (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_CA7_IDX_SHIFT                    (7)
#define DDR_PHY_DLY_MUX_TX_CA8_IDX(n)                       (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_CA8_IDX_MASK                     (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_CA8_IDX_SHIFT                    (14)
#define DDR_PHY_DLY_MUX_TX_CA9_IDX(n)                       (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_CA9_IDX_MASK                     (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_CA9_IDX_SHIFT                    (21)

// reg_420
#define DDR_PHY_DLY_MUX_TX_CKE_IDX(n)                       (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_CKE_IDX_MASK                     (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_CKE_IDX_SHIFT                    (0)
#define DDR_PHY_DLY_MUX_TX_CLK_IDX(n)                       (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_CLK_IDX_MASK                     (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_CLK_IDX_SHIFT                    (7)
#define DDR_PHY_DLY_MUX_TX_CS_IDX(n)                        (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_CS_IDX_MASK                      (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_CS_IDX_SHIFT                     (14)
#define DDR_PHY_DLY_MUX_TX_ODT_IDX(n)                       (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_ODT_IDX_MASK                     (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_ODT_IDX_SHIFT                    (21)

// reg_424
#define DDR_PHY_DLY_MUX_TX_DML_IDX(n)                       (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_DML_IDX_MASK                     (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_DML_IDX_SHIFT                    (0)
#define DDR_PHY_DLY_MUX_TX_DMU_IDX(n)                       (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_DMU_IDX_MASK                     (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_DMU_IDX_SHIFT                    (7)
#define DDR_PHY_DLY_MUX_TX_DQSL_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_DQSL_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_DQSL_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_TX_DQSU_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_DQSU_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_DQSU_IDX_SHIFT                   (21)

// reg_428
#define DDR_PHY_DLY_MUX_TX_DQL0_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_DQL0_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_DQL0_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_TX_DQL1_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_DQL1_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_DQL1_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_TX_DQL2_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_DQL2_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_DQL2_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_TX_DQL3_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_DQL3_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_DQL3_IDX_SHIFT                   (21)

// reg_42c
#define DDR_PHY_DLY_MUX_TX_DQL4_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_DQL4_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_DQL4_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_TX_DQL5_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_DQL5_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_DQL5_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_TX_DQL6_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_DQL6_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_DQL6_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_TX_DQL7_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_DQL7_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_DQL7_IDX_SHIFT                   (21)

// reg_430
#define DDR_PHY_DLY_MUX_TX_DQU0_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_DQU0_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_DQU0_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_TX_DQU1_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_DQU1_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_DQU1_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_TX_DQU2_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_DQU2_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_DQU2_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_TX_DQU3_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_DQU3_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_DQU3_IDX_SHIFT                   (21)

// reg_434
#define DDR_PHY_DLY_MUX_TX_DQU4_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY_MUX_TX_DQU4_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY_MUX_TX_DQU4_IDX_SHIFT                   (0)
#define DDR_PHY_DLY_MUX_TX_DQU5_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY_MUX_TX_DQU5_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY_MUX_TX_DQU5_IDX_SHIFT                   (7)
#define DDR_PHY_DLY_MUX_TX_DQU6_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY_MUX_TX_DQU6_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY_MUX_TX_DQU6_IDX_SHIFT                   (14)
#define DDR_PHY_DLY_MUX_TX_DQU7_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY_MUX_TX_DQU7_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY_MUX_TX_DQU7_IDX_SHIFT                   (21)

// reg_438
#define DDR_PHY_DLY1_MUX_DQL_RDGT_IDX(n)                    (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_DQL_RDGT_IDX_MASK                  (0x7F << 0)
#define DDR_PHY_DLY1_MUX_DQL_RDGT_IDX_SHIFT                 (0)
#define DDR_PHY_DLY1_MUX_DQU_RDGT_IDX(n)                    (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_DQU_RDGT_IDX_MASK                  (0x7F << 7)
#define DDR_PHY_DLY1_MUX_DQU_RDGT_IDX_SHIFT                 (7)
#define DDR_PHY_DLY1_MUX_RX_DML_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_RX_DML_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY1_MUX_RX_DML_IDX_SHIFT                   (14)
#define DDR_PHY_DLY1_MUX_RX_DMU_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_RX_DMU_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY1_MUX_RX_DMU_IDX_SHIFT                   (21)

// reg_43c
#define DDR_PHY_DLY1_MUX_RX_DQL0_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_RX_DQL0_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_RX_DQL0_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_RX_DQL1_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_RX_DQL1_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_RX_DQL1_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_RX_DQL2_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_RX_DQL2_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_RX_DQL2_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_RX_DQL3_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_RX_DQL3_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_RX_DQL3_IDX_SHIFT                  (21)

// reg_440
#define DDR_PHY_DLY1_MUX_RX_DQL4_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_RX_DQL4_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_RX_DQL4_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_RX_DQL5_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_RX_DQL5_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_RX_DQL5_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_RX_DQL6_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_RX_DQL6_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_RX_DQL6_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_RX_DQL7_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_RX_DQL7_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_RX_DQL7_IDX_SHIFT                  (21)

// reg_444
#define DDR_PHY_DLY1_MUX_RX_DQU0_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_RX_DQU0_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_RX_DQU0_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_RX_DQU1_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_RX_DQU1_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_RX_DQU1_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_RX_DQU2_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_RX_DQU2_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_RX_DQU2_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_RX_DQU3_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_RX_DQU3_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_RX_DQU3_IDX_SHIFT                  (21)

// reg_448
#define DDR_PHY_DLY1_MUX_RX_DQU4_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_RX_DQU4_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_RX_DQU4_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_RX_DQU5_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_RX_DQU5_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_RX_DQU5_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_RX_DQU6_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_RX_DQU6_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_RX_DQU6_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_RX_DQU7_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_RX_DQU7_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_RX_DQU7_IDX_SHIFT                  (21)

// reg_44c
#define DDR_PHY_DLY1_MUX_RX_DQSL_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_RX_DQSL_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_RX_DQSL_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_RX_DQSU_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_RX_DQSU_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_RX_DQSU_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_TX_CA0_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_CA0_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_CA0_IDX_SHIFT                   (14)
#define DDR_PHY_DLY1_MUX_TX_CA1_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_CA1_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_CA1_IDX_SHIFT                   (21)

// reg_450
#define DDR_PHY_DLY1_MUX_TX_CA2_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_CA2_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_CA2_IDX_SHIFT                   (0)
#define DDR_PHY_DLY1_MUX_TX_CA3_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_CA3_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_CA3_IDX_SHIFT                   (7)
#define DDR_PHY_DLY1_MUX_TX_CA4_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_CA4_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_CA4_IDX_SHIFT                   (14)
#define DDR_PHY_DLY1_MUX_TX_CA5_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_CA5_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_CA5_IDX_SHIFT                   (21)

// reg_454
#define DDR_PHY_DLY1_MUX_TX_CA6_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_CA6_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_CA6_IDX_SHIFT                   (0)
#define DDR_PHY_DLY1_MUX_TX_CA7_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_CA7_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_CA7_IDX_SHIFT                   (7)
#define DDR_PHY_DLY1_MUX_TX_CA8_IDX(n)                      (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_CA8_IDX_MASK                    (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_CA8_IDX_SHIFT                   (14)
#define DDR_PHY_DLY1_MUX_TX_CA9_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_CA9_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_CA9_IDX_SHIFT                   (21)

// reg_458
#define DDR_PHY_DLY1_MUX_TX_CKE_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_CKE_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_CKE_IDX_SHIFT                   (0)
#define DDR_PHY_DLY1_MUX_TX_CLK_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_CLK_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_CLK_IDX_SHIFT                   (7)
#define DDR_PHY_DLY1_MUX_TX_CS_IDX(n)                       (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_CS_IDX_MASK                     (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_CS_IDX_SHIFT                    (14)
#define DDR_PHY_DLY1_MUX_TX_ODT_IDX(n)                      (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_ODT_IDX_MASK                    (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_ODT_IDX_SHIFT                   (21)

// reg_45c
#define DDR_PHY_DLY1_MUX_TX_DML_IDX(n)                      (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_DML_IDX_MASK                    (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_DML_IDX_SHIFT                   (0)
#define DDR_PHY_DLY1_MUX_TX_DMU_IDX(n)                      (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_DMU_IDX_MASK                    (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_DMU_IDX_SHIFT                   (7)
#define DDR_PHY_DLY1_MUX_TX_DQSL_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_DQSL_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_DQSL_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_TX_DQSU_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_DQSU_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_DQSU_IDX_SHIFT                  (21)

// reg_460
#define DDR_PHY_DLY1_MUX_TX_DQL0_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_DQL0_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_DQL0_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_TX_DQL1_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_DQL1_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_DQL1_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_TX_DQL2_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_DQL2_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_DQL2_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_TX_DQL3_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_DQL3_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_DQL3_IDX_SHIFT                  (21)

// reg_464
#define DDR_PHY_DLY1_MUX_TX_DQL4_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_DQL4_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_DQL4_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_TX_DQL5_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_DQL5_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_DQL5_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_TX_DQL6_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_DQL6_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_DQL6_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_TX_DQL7_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_DQL7_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_DQL7_IDX_SHIFT                  (21)

// reg_468
#define DDR_PHY_DLY1_MUX_TX_DQU0_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_DQU0_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_DQU0_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_TX_DQU1_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_DQU1_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_DQU1_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_TX_DQU2_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_DQU2_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_DQU2_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_TX_DQU3_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_DQU3_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_DQU3_IDX_SHIFT                  (21)

// reg_46c
#define DDR_PHY_DLY1_MUX_TX_DQU4_IDX(n)                     (((n) & 0x7F) << 0)
#define DDR_PHY_DLY1_MUX_TX_DQU4_IDX_MASK                   (0x7F << 0)
#define DDR_PHY_DLY1_MUX_TX_DQU4_IDX_SHIFT                  (0)
#define DDR_PHY_DLY1_MUX_TX_DQU5_IDX(n)                     (((n) & 0x7F) << 7)
#define DDR_PHY_DLY1_MUX_TX_DQU5_IDX_MASK                   (0x7F << 7)
#define DDR_PHY_DLY1_MUX_TX_DQU5_IDX_SHIFT                  (7)
#define DDR_PHY_DLY1_MUX_TX_DQU6_IDX(n)                     (((n) & 0x7F) << 14)
#define DDR_PHY_DLY1_MUX_TX_DQU6_IDX_MASK                   (0x7F << 14)
#define DDR_PHY_DLY1_MUX_TX_DQU6_IDX_SHIFT                  (14)
#define DDR_PHY_DLY1_MUX_TX_DQU7_IDX(n)                     (((n) & 0x7F) << 21)
#define DDR_PHY_DLY1_MUX_TX_DQU7_IDX_MASK                   (0x7F << 21)
#define DDR_PHY_DLY1_MUX_TX_DQU7_IDX_SHIFT                  (21)

// reg_800
#define DDR_PHY_CTRL_DLY_CH1(n)                             (((n) & 0x3) << 0)
#define DDR_PHY_CTRL_DLY_CH1_MASK                           (0x3 << 0)
#define DDR_PHY_CTRL_DLY_CH1_SHIFT                          (0)
#define DDR_PHY_WPRE_STATIC_CH1                             (1 << 2)
#define DDR_PHY_T_WPRE_CH1(n)                               (((n) & 0x7) << 3)
#define DDR_PHY_T_WPRE_CH1_MASK                             (0x7 << 3)
#define DDR_PHY_T_WPRE_CH1_SHIFT                            (3)
#define DDR_PHY_T_WPST_CH1(n)                               (((n) & 0x7) << 6)
#define DDR_PHY_T_WPST_CH1_MASK                             (0x7 << 6)
#define DDR_PHY_T_WPST_CH1_SHIFT                            (6)
#define DDR_PHY_T_DQSCK0_CH1(n)                             (((n) & 0x1F) << 9)
#define DDR_PHY_T_DQSCK0_CH1_MASK                           (0x1F << 9)
#define DDR_PHY_T_DQSCK0_CH1_SHIFT                          (9)
#define DDR_PHY_T_RDGT_EXT0_CH1(n)                          (((n) & 0xF) << 14)
#define DDR_PHY_T_RDGT_EXT0_CH1_MASK                        (0xF << 14)
#define DDR_PHY_T_RDGT_EXT0_CH1_SHIFT                       (14)
#define DDR_PHY_T_DQSCK1_CH1(n)                             (((n) & 0x1F) << 18)
#define DDR_PHY_T_DQSCK1_CH1_MASK                           (0x1F << 18)
#define DDR_PHY_T_DQSCK1_CH1_SHIFT                          (18)
#define DDR_PHY_T_RDGT_EXT1_CH1(n)                          (((n) & 0xF) << 23)
#define DDR_PHY_T_RDGT_EXT1_CH1_MASK                        (0xF << 23)
#define DDR_PHY_T_RDGT_EXT1_CH1_SHIFT                       (23)
#define DDR_PHY_T_PSRAM_LZ_CH1(n)                           (((n) & 0x7) << 27)
#define DDR_PHY_T_PSRAM_LZ_CH1_MASK                         (0x7 << 27)
#define DDR_PHY_T_PSRAM_LZ_CH1_SHIFT                        (27)
#define DDR_PHY_CTRL_DLY_CAL_CH1(n)                         (((n) & 0x3) << 30)
#define DDR_PHY_CTRL_DLY_CAL_CH1_MASK                       (0x3 << 30)
#define DDR_PHY_CTRL_DLY_CAL_CH1_SHIFT                      (30)

// reg_804
#define DDR_PHY_DDR_RESETN_CH1                              (1 << 0)
#define DDR_PHY_DDR_RESETN_DR_CH1                           (1 << 1)

// reg_808
#define DDR_PHY_T_RD_ODT0_CH1(n)                            (((n) & 0xF) << 0)
#define DDR_PHY_T_RD_ODT0_CH1_MASK                          (0xF << 0)
#define DDR_PHY_T_RD_ODT0_CH1_SHIFT                         (0)
#define DDR_PHY_T_RD_ODT1_CH1(n)                            (((n) & 0xF) << 4)
#define DDR_PHY_T_RD_ODT1_CH1_MASK                          (0xF << 4)
#define DDR_PHY_T_RD_ODT1_CH1_SHIFT                         (4)

// reg_80c
#define DDR_PHY_DDR_CA_ODT_CH1                              (1 << 0)

// reg_810
#define DDR_PHY_T_PHY_RXLAT_CH1(n)                          (((n) & 0xF) << 0)
#define DDR_PHY_T_PHY_RXLAT_CH1_MASK                        (0xF << 0)
#define DDR_PHY_T_PHY_RXLAT_CH1_SHIFT                       (0)

// reg_814
#define DDR_PHY_PWRUP_INIT_START_CH1                        (1 << 0)
#define DDR_PHY_PWRUP_INIT_RESTART_CH1                      (1 << 1)
#define DDR_PHY_PWRUP_INIT_CLR_CH1                          (1 << 2)
#define DDR_PHY_PWRUP_SW_INIT_INT_CH1                       (1 << 3)
#define DDR_PHY_PWRUP_INIT_DR_CH1                           (1 << 4)
#define DDR_PHY_PWRUP_INIT_COMPLETE_CH1                     (1 << 5)
#define DDR_PHY_PWRUP_INIT_CHIP_CH1(n)                      (((n) & 0x3) << 6)
#define DDR_PHY_PWRUP_INIT_CHIP_CH1_MASK                    (0x3 << 6)
#define DDR_PHY_PWRUP_INIT_CHIP_CH1_SHIFT                   (6)
#define DDR_PHY_PWRUP_INIT_COMPLETE_STS_CH1                 (1 << 8)

// reg_818
#define DDR_PHY_PHY1_CA_VREF_TR_REQ                         (1 << 0)
#define DDR_PHY_PHY1_CA_VREF_TR_CS                          (1 << 1)
#define DDR_PHY_PHY1_RDLVL_EYE_TR_REQ                       (1 << 2)
#define DDR_PHY_PHY1_RDLVL_EYE_TR_CS                        (1 << 3)
#define DDR_PHY_PHY1_RDLVL_GT_TR_REQ                        (1 << 4)
#define DDR_PHY_PHY1_RDLVL_GT_TR_CS                         (1 << 5)
#define DDR_PHY_PHY1_WRLVL_TR_REQ                           (1 << 6)
#define DDR_PHY_PHY1_WRLVL_TR_CS                            (1 << 7)
#define DDR_PHY_PHY1_WRLVL_EYE_TR_REQ                       (1 << 8)
#define DDR_PHY_PHY1_WRLVL_EYE_TR_CS                        (1 << 9)
#define DDR_PHY_PHY1_UPD_REQ                                (1 << 10)
#define DDR_PHY_PHY1_UPD_TYPE(n)                            (((n) & 0x3) << 11)
#define DDR_PHY_PHY1_UPD_TYPE_MASK                          (0x3 << 11)
#define DDR_PHY_PHY1_UPD_TYPE_SHIFT                         (11)
#define DDR_PHY_PHY1_RD_PREAMPLE_TR_EN                      (1 << 13)
#define DDR_PHY_PHY1_UPD_ACK                                (1 << 14)
#define DDR_PHY_PHY1_TR_FSM(n)                              (((n) & 0xF) << 15)
#define DDR_PHY_PHY1_TR_FSM_MASK                            (0xF << 15)
#define DDR_PHY_PHY1_TR_FSM_SHIFT                           (15)

// reg_81c
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH1(n)                  (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH1_MASK                (0x3F << 0)
#define DDR_PHY_TR_RDLVL_GT0_DLYMIN_CH1_SHIFT               (0)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH1(n)                 (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH1_MASK               (0x3F << 6)
#define DDR_PHY_TR_RDLVL_GT0_DLYSTEP_CH1_SHIFT              (6)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH1(n)                  (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH1_MASK                (0x3F << 12)
#define DDR_PHY_TR_RDLVL_GT0_DLYMAX_CH1_SHIFT               (12)

// reg_820
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH1(n)                  (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH1_MASK                (0x3F << 0)
#define DDR_PHY_TR_RDLVL_GT1_DLYMIN_CH1_SHIFT               (0)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH1(n)                 (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH1_MASK               (0x3F << 6)
#define DDR_PHY_TR_RDLVL_GT1_DLYSTEP_CH1_SHIFT              (6)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH1(n)                  (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH1_MASK                (0x3F << 12)
#define DDR_PHY_TR_RDLVL_GT1_DLYMAX_CH1_SHIFT               (12)

// reg_824
#define DDR_PHY_PHY1_TR_GT_DQS0_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_GT_DQS0_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_GT_DQS0_VAL_SHIFT                   (0)

// reg_828
#define DDR_PHY_PHY1_TR_GT_DQS1_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_GT_DQS1_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_GT_DQS1_VAL_SHIFT                   (0)

// reg_82c
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH1(n)                     (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH1_MASK                   (0x3F << 0)
#define DDR_PHY_TR_WRLVL_WLDQSEN_CH1_SHIFT                  (0)
#define DDR_PHY_TR_WRLVL_WLO_CH1(n)                         (((n) & 0x7F) << 6)
#define DDR_PHY_TR_WRLVL_WLO_CH1_MASK                       (0x7F << 6)
#define DDR_PHY_TR_WRLVL_WLO_CH1_SHIFT                      (6)

// reg_830
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH1(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH1_MASK               (0x3F << 0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMIN_CH1_SHIFT              (0)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH1(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH1_MASK              (0x3F << 6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYSTEP_CH1_SHIFT             (6)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH1(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH1_MASK               (0x3F << 12)
#define DDR_PHY_TR_WRLVL_DQS0_DLYMAX_CH1_SHIFT              (12)

// reg_834
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH1(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH1_MASK               (0x3F << 0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMIN_CH1_SHIFT              (0)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH1(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH1_MASK              (0x3F << 6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYSTEP_CH1_SHIFT             (6)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH1(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH1_MASK               (0x3F << 12)
#define DDR_PHY_TR_WRLVL_DQS1_DLYMAX_CH1_SHIFT              (12)

// reg_838
#define DDR_PHY_PHY1_TR_WRLVL_DQS0_VAL(n)                   (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_WRLVL_DQS0_VAL_MASK                 (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_WRLVL_DQS0_VAL_SHIFT                (0)

// reg_83c
#define DDR_PHY_PHY1_TR_WRLVL_DQS1_VAL(n)                   (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_WRLVL_DQS1_VAL_MASK                 (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_WRLVL_DQS1_VAL_SHIFT                (0)

// reg_840
#define DDR_PHY_PHY1_TR_VREFCA_CA0_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA0_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA0_CMP_VAL_SHIFT            (0)

// reg_844
#define DDR_PHY_PHY1_TR_VREFCA_CA1_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA1_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA1_CMP_VAL_SHIFT            (0)

// reg_848
#define DDR_PHY_PHY1_TR_VREFCA_CA2_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA2_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA2_CMP_VAL_SHIFT            (0)

// reg_84c
#define DDR_PHY_PHY1_TR_VREFCA_CA3_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA3_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA3_CMP_VAL_SHIFT            (0)

// reg_850
#define DDR_PHY_PHY1_TR_VREFCA_CA4_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA4_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA4_CMP_VAL_SHIFT            (0)

// reg_854
#define DDR_PHY_PHY1_TR_VREFCA_CA5_CMP_VAL(n)               (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA5_CMP_VAL_MASK             (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_VREFCA_CA5_CMP_VAL_SHIFT            (0)

// reg_858
#define DDR_PHY_PHY1_PSRAM_CA_DQS_VAL(n)                    (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_PSRAM_CA_DQS_VAL_MASK                  (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_PSRAM_CA_DQS_VAL_SHIFT                 (0)

// reg_85c
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH1(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH1_MASK               (0x3F << 0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMIN_CH1_SHIFT              (0)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH1(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH1_MASK              (0x3F << 6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYSTEP_CH1_SHIFT             (6)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH1(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH1_MASK               (0x3F << 12)
#define DDR_PHY_TR_RDLVL_DQS0_DLYMAX_CH1_SHIFT              (12)

// reg_860
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH1(n)                 (((n) & 0x3F) << 0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH1_MASK               (0x3F << 0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMIN_CH1_SHIFT              (0)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH1(n)                (((n) & 0x3F) << 6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH1_MASK              (0x3F << 6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYSTEP_CH1_SHIFT             (6)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH1(n)                 (((n) & 0x3F) << 12)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH1_MASK               (0x3F << 12)
#define DDR_PHY_TR_RDLVL_DQS1_DLYMAX_CH1_SHIFT              (12)

// reg_864
#define DDR_PHY_PHY1_TR_RX_DQS0_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_RX_DQS0_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_RX_DQS0_VAL_SHIFT                   (0)

// reg_868
#define DDR_PHY_PHY1_TR_RX_DQS1_VAL(n)                      (((n) & 0xFFFFFFFF) << 0)
#define DDR_PHY_PHY1_TR_RX_DQS1_VAL_MASK                    (0xFFFFFFFF << 0)
#define DDR_PHY_PHY1_TR_RX_DQS1_VAL_SHIFT                   (0)

// reg_86c
#define DDR_PHY_PHY0_STS_BL_CNT_A(n)                        (((n) & 0xF) << 0)
#define DDR_PHY_PHY0_STS_BL_CNT_A_MASK                      (0xF << 0)
#define DDR_PHY_PHY0_STS_BL_CNT_A_SHIFT                     (0)
#define DDR_PHY_PHY0_STS_BL_CNT_B(n)                        (((n) & 0xF) << 4)
#define DDR_PHY_PHY0_STS_BL_CNT_B_MASK                      (0xF << 4)
#define DDR_PHY_PHY0_STS_BL_CNT_B_SHIFT                     (4)
#define DDR_PHY_PHY0_STS_RX_RDY                             (1 << 8)
#define DDR_PHY_PHY0_STS_RX_RD_PTR(n)                       (((n) & 0x3) << 9)
#define DDR_PHY_PHY0_STS_RX_RD_PTR_MASK                     (0x3 << 9)
#define DDR_PHY_PHY0_STS_RX_RD_PTR_SHIFT                    (9)

// reg_870
#define DDR_PHY_PHY1_STS_BL_CNT_A(n)                        (((n) & 0xF) << 0)
#define DDR_PHY_PHY1_STS_BL_CNT_A_MASK                      (0xF << 0)
#define DDR_PHY_PHY1_STS_BL_CNT_A_SHIFT                     (0)
#define DDR_PHY_PHY1_STS_BL_CNT_B(n)                        (((n) & 0xF) << 4)
#define DDR_PHY_PHY1_STS_BL_CNT_B_MASK                      (0xF << 4)
#define DDR_PHY_PHY1_STS_BL_CNT_B_SHIFT                     (4)
#define DDR_PHY_PHY1_STS_RX_RDY                             (1 << 8)
#define DDR_PHY_PHY1_STS_RX_RD_PTR(n)                       (((n) & 0x3) << 9)
#define DDR_PHY_PHY1_STS_RX_RD_PTR_MASK                     (0x3 << 9)
#define DDR_PHY_PHY1_STS_RX_RD_PTR_SHIFT                    (9)

// reg_874
#define DDR_PHY_RET1N                                       (1 << 0)
#define DDR_PHY_RET2N                                       (1 << 1)
#define DDR_PHY_PGEN                                        (1 << 2)

#endif
