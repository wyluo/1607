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

#ifndef __REG_DDRC_ADD_H__
#define __REG_DDRC_ADD_H__

#include "plat_types.h"

struct DDRC_ADD_T {
    __IO uint32_t REG_00;
    __IO uint32_t REG_04;
    __IO uint32_t REG_08;
    __IO uint32_t REG_RESERVED_0C;
    __IO uint32_t REG_10;
    __IO uint32_t REG_14;
    __IO uint32_t REG_18;
    __IO uint32_t REG_1C;
    __IO uint32_t REG_20;
    __IO uint32_t REG_24;
    __IO uint32_t REG_28;
    __IO uint32_t REG_2C;
    __IO uint32_t REG_30;
    __IO uint32_t REG_34;
    __IO uint32_t REG_38;
    __IO uint32_t REG_3C;
    __IO uint32_t REG_40;
    __IO uint32_t REG_44;
    __IO uint32_t REG_48;
    __IO uint32_t REG_4C;
    __IO uint32_t REG_50;
    __IO uint32_t REG_54;
    __IO uint32_t REG_58;
    __IO uint32_t REG_5C;
    __IO uint32_t REG_60;
    __IO uint32_t REG_64;
    __IO uint32_t REG_68;
    __IO uint32_t REG_6C;
    __IO uint32_t REG_70;
    __IO uint32_t REG_74;
    __IO uint32_t REG_78;
    __IO uint32_t REG_7C;
    __IO uint32_t REG_80;
    __IO uint32_t REG_84;
    __IO uint32_t REG_88;
    __IO uint32_t REG_8C;
    __IO uint32_t REG_90;
    __IO uint32_t REG_94;
    __IO uint32_t REG_98;
    __IO uint32_t REG_9C;
    __IO uint32_t REG_A0;
    __IO uint32_t REG_A4;
    __IO uint32_t REG_A8;
    __IO uint32_t REG_AC;
    __IO uint32_t REG_B0;
    __IO uint32_t REG_B4;
    __IO uint32_t REG_B8;
    __IO uint32_t REG_BC;
    __IO uint32_t REG_C0;
    __IO uint32_t REG_C4;
    __IO uint32_t REG_C8;
    __IO uint32_t REG_CC;
    __IO uint32_t REG_D0;
    __IO uint32_t REG_D4;
    __IO uint32_t REG_D8;
    __IO uint32_t REG_DC;
    __IO uint32_t REG_E0;
    __IO uint32_t REG_E4;
    __IO uint32_t REG_E8;
    __IO uint32_t REG_EC;
    __IO uint32_t REG_F0;
    __IO uint32_t REG_F4;
    __IO uint32_t REG_F8;
    __IO uint32_t REG_FC;
}; // length verify OK

// reg_00
#define DDRC_ADD_LPDDR4                                     (1 << 0)
#define DDRC_ADD_DDR3                                       (1 << 1)
#define DDRC_ADD_DDR4                                       (1 << 2)
#define DDRC_ADD_PSRAM                                      (1 << 3)
#define DDRC_ADD_BL_ON_THE_FLY                              (1 << 4)
#define DDRC_ADD_REG_PSRAM_CPH_WITH_CLK                     (1 << 5)
#define DDRC_ADD_PSRAM_WR_ALIGN_BOUNDARY                    (1 << 6)
#define DDRC_ADD_PSRAM_MRS_DQSDM_NOT_DRIVE                  (1 << 7)
#define DDRC_ADD_PSRAM_CMD_4BIT                             (1 << 8)

// reg_04
#define DDRC_ADD_PSRAM_HYPER_REG_ADDR_MAP(n)                (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ADD_PSRAM_HYPER_REG_ADDR_MAP_MASK              (0xFFFFFFFF << 0)
#define DDRC_ADD_PSRAM_HYPER_REG_ADDR_MAP_SHIFT             (0)

// reg_08
#define DDRC_ADD_PSRAM_WRITE_LATENCY_MR(n)                  (((n) & 0xFF) << 0)
#define DDRC_ADD_PSRAM_WRITE_LATENCY_MR_MASK                (0xFF << 0)
#define DDRC_ADD_PSRAM_WRITE_LATENCY_MR_SHIFT               (0)
#define DDRC_ADD_PSRAM_MRS_BL(n)                            (((n) & 0xF) << 8)
#define DDRC_ADD_PSRAM_MRS_BL_MASK                          (0xF << 8)
#define DDRC_ADD_PSRAM_MRS_BL_SHIFT                         (8)

// reg_10
#define DDRC_ADD_CA_MAP_BIT0(n)                             (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT0_MASK                           (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT0_SHIFT                          (0)
#define DDRC_ADD_CA_MAP_BIT1(n)                             (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT1_MASK                           (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT1_SHIFT                          (5)
#define DDRC_ADD_CA_MAP_BIT2(n)                             (((n) & 0x1F) << 10)
#define DDRC_ADD_CA_MAP_BIT2_MASK                           (0x1F << 10)
#define DDRC_ADD_CA_MAP_BIT2_SHIFT                          (10)
#define DDRC_ADD_CA_MAP_BIT3(n)                             (((n) & 0x1F) << 15)
#define DDRC_ADD_CA_MAP_BIT3_MASK                           (0x1F << 15)
#define DDRC_ADD_CA_MAP_BIT3_SHIFT                          (15)
#define DDRC_ADD_CA_MAP_BIT4(n)                             (((n) & 0x1F) << 20)
#define DDRC_ADD_CA_MAP_BIT4_MASK                           (0x1F << 20)
#define DDRC_ADD_CA_MAP_BIT4_SHIFT                          (20)
#define DDRC_ADD_CA_MAP_BIT5(n)                             (((n) & 0x1F) << 25)
#define DDRC_ADD_CA_MAP_BIT5_MASK                           (0x1F << 25)
#define DDRC_ADD_CA_MAP_BIT5_SHIFT                          (25)

// reg_14
#define DDRC_ADD_CA_MAP_BIT6(n)                             (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT6_MASK                           (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT6_SHIFT                          (0)
#define DDRC_ADD_CA_MAP_BIT7(n)                             (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT7_MASK                           (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT7_SHIFT                          (5)
#define DDRC_ADD_CA_MAP_BIT8(n)                             (((n) & 0x1F) << 10)
#define DDRC_ADD_CA_MAP_BIT8_MASK                           (0x1F << 10)
#define DDRC_ADD_CA_MAP_BIT8_SHIFT                          (10)
#define DDRC_ADD_CA_MAP_BIT9(n)                             (((n) & 0x1F) << 15)
#define DDRC_ADD_CA_MAP_BIT9_MASK                           (0x1F << 15)
#define DDRC_ADD_CA_MAP_BIT9_SHIFT                          (15)
#define DDRC_ADD_CA_MAP_BIT10(n)                            (((n) & 0x1F) << 20)
#define DDRC_ADD_CA_MAP_BIT10_MASK                          (0x1F << 20)
#define DDRC_ADD_CA_MAP_BIT10_SHIFT                         (20)
#define DDRC_ADD_CA_MAP_BIT11(n)                            (((n) & 0x1F) << 25)
#define DDRC_ADD_CA_MAP_BIT11_MASK                          (0x1F << 25)
#define DDRC_ADD_CA_MAP_BIT11_SHIFT                         (25)

// reg_18
#define DDRC_ADD_CA_MAP_BIT12(n)                            (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT12_MASK                          (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT12_SHIFT                         (0)
#define DDRC_ADD_CA_MAP_BIT13(n)                            (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT13_MASK                          (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT13_SHIFT                         (5)
#define DDRC_ADD_CA_MAP_BIT14(n)                            (((n) & 0x1F) << 10)
#define DDRC_ADD_CA_MAP_BIT14_MASK                          (0x1F << 10)
#define DDRC_ADD_CA_MAP_BIT14_SHIFT                         (10)
#define DDRC_ADD_CA_MAP_BIT15(n)                            (((n) & 0x1F) << 15)
#define DDRC_ADD_CA_MAP_BIT15_MASK                          (0x1F << 15)
#define DDRC_ADD_CA_MAP_BIT15_SHIFT                         (15)
#define DDRC_ADD_CA_MAP_BIT16(n)                            (((n) & 0x1F) << 20)
#define DDRC_ADD_CA_MAP_BIT16_MASK                          (0x1F << 20)
#define DDRC_ADD_CA_MAP_BIT16_SHIFT                         (20)
#define DDRC_ADD_CA_MAP_BIT17(n)                            (((n) & 0x1F) << 25)
#define DDRC_ADD_CA_MAP_BIT17_MASK                          (0x1F << 25)
#define DDRC_ADD_CA_MAP_BIT17_SHIFT                         (25)

// reg_1c
#define DDRC_ADD_CA_MAP_BIT18(n)                            (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT18_MASK                          (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT18_SHIFT                         (0)
#define DDRC_ADD_CA_MAP_BIT19(n)                            (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT19_MASK                          (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT19_SHIFT                         (5)
#define DDRC_ADD_CA_MAP_BIT20(n)                            (((n) & 0x1F) << 10)
#define DDRC_ADD_CA_MAP_BIT20_MASK                          (0x1F << 10)
#define DDRC_ADD_CA_MAP_BIT20_SHIFT                         (10)
#define DDRC_ADD_CA_MAP_BIT21(n)                            (((n) & 0x1F) << 15)
#define DDRC_ADD_CA_MAP_BIT21_MASK                          (0x1F << 15)
#define DDRC_ADD_CA_MAP_BIT21_SHIFT                         (15)
#define DDRC_ADD_CA_MAP_BIT22(n)                            (((n) & 0x1F) << 20)
#define DDRC_ADD_CA_MAP_BIT22_MASK                          (0x1F << 20)
#define DDRC_ADD_CA_MAP_BIT22_SHIFT                         (20)
#define DDRC_ADD_CA_MAP_BIT23(n)                            (((n) & 0x1F) << 25)
#define DDRC_ADD_CA_MAP_BIT23_MASK                          (0x1F << 25)
#define DDRC_ADD_CA_MAP_BIT23_SHIFT                         (25)

// reg_20
#define DDRC_ADD_CA_MAP_BIT24(n)                            (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT24_MASK                          (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT24_SHIFT                         (0)
#define DDRC_ADD_CA_MAP_BIT25(n)                            (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT25_MASK                          (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT25_SHIFT                         (5)
#define DDRC_ADD_CA_MAP_BIT26(n)                            (((n) & 0x1F) << 10)
#define DDRC_ADD_CA_MAP_BIT26_MASK                          (0x1F << 10)
#define DDRC_ADD_CA_MAP_BIT26_SHIFT                         (10)
#define DDRC_ADD_CA_MAP_BIT27(n)                            (((n) & 0x1F) << 15)
#define DDRC_ADD_CA_MAP_BIT27_MASK                          (0x1F << 15)
#define DDRC_ADD_CA_MAP_BIT27_SHIFT                         (15)
#define DDRC_ADD_CA_MAP_BIT28(n)                            (((n) & 0x1F) << 20)
#define DDRC_ADD_CA_MAP_BIT28_MASK                          (0x1F << 20)
#define DDRC_ADD_CA_MAP_BIT28_SHIFT                         (20)
#define DDRC_ADD_CA_MAP_BIT29(n)                            (((n) & 0x1F) << 25)
#define DDRC_ADD_CA_MAP_BIT29_MASK                          (0x1F << 25)
#define DDRC_ADD_CA_MAP_BIT29_SHIFT                         (25)

// reg_24
#define DDRC_ADD_CA_MAP_BIT30(n)                            (((n) & 0x1F) << 0)
#define DDRC_ADD_CA_MAP_BIT30_MASK                          (0x1F << 0)
#define DDRC_ADD_CA_MAP_BIT30_SHIFT                         (0)
#define DDRC_ADD_CA_MAP_BIT31(n)                            (((n) & 0x1F) << 5)
#define DDRC_ADD_CA_MAP_BIT31_MASK                          (0x1F << 5)
#define DDRC_ADD_CA_MAP_BIT31_SHIFT                         (5)

// reg_28
#define DDRC_ADD_T_P_RST(n)                                 (((n) & 0xFFFF) << 0)
#define DDRC_ADD_T_P_RST_MASK                               (0xFFFF << 0)
#define DDRC_ADD_T_P_RST_SHIFT                              (0)

// reg_2c
#define DDRC_ADD_T_P_CPH(n)                                 (((n) & 0xF) << 0)
#define DDRC_ADD_T_P_CPH_MASK                               (0xF << 0)
#define DDRC_ADD_T_P_CPH_SHIFT                              (0)

// reg_30
#define DDRC_ADD_T_DQSCK(n)                                 (((n) & 0xF) << 0)
#define DDRC_ADD_T_DQSCK_MASK                               (0xF << 0)
#define DDRC_ADD_T_DQSCK_SHIFT                              (0)

// reg_34
#define DDRC_ADD_T_P_RC(n)                                  (((n) & 0xFF) << 0)
#define DDRC_ADD_T_P_RC_MASK                                (0xFF << 0)
#define DDRC_ADD_T_P_RC_SHIFT                               (0)

// reg_38
#define DDRC_ADD_T_WR_DUMMYC(n)                             (((n) & 0xF) << 0)
#define DDRC_ADD_T_WR_DUMMYC_MASK                           (0xF << 0)
#define DDRC_ADD_T_WR_DUMMYC_SHIFT                          (0)

// reg_3c
#define DDRC_ADD_REG_MRS_WITH_POP_DATA                      (1 << 0)

// reg_40
#define DDRC_ADD_TXFIFO_CLR                                 (1 << 0)
#define DDRC_ADD_RXFIFO_CLR                                 (1 << 1)

// reg_44
#define DDRC_ADD_TXFIFO_DATA(n)                             (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ADD_TXFIFO_DATA_MASK                           (0xFFFFFFFF << 0)
#define DDRC_ADD_TXFIFO_DATA_SHIFT                          (0)

// reg_48
#define DDRC_ADD_MRS_DATA(n)                                (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ADD_MRS_DATA_MASK                              (0xFFFFFFFF << 0)
#define DDRC_ADD_MRS_DATA_SHIFT                             (0)

// reg_4c
#define DDRC_ADD_MRS_STRB(n)                                (((n) & 0xFFFF) << 0)
#define DDRC_ADD_MRS_STRB_MASK                              (0xFFFF << 0)
#define DDRC_ADD_MRS_STRB_SHIFT                             (0)

// reg_50
#define DDRC_ADD_REFRESH_EN                                 (1 << 0)
#define DDRC_ADD_SREFX_CMD_EN                               (1 << 1)
#define DDRC_ADD_ENTER_SREF_CLEAR_CNTR                      (1 << 2)

// reg_54
#define DDRC_ADD_T_ZQC(n)                                   (((n) & 0xFFF) << 0)
#define DDRC_ADD_T_ZQC_MASK                                 (0xFFF << 0)
#define DDRC_ADD_T_ZQC_SHIFT                                (0)
#define DDRC_ADD_T_ZQCL(n)                                  (((n) & 0xFFF) << 12)
#define DDRC_ADD_T_ZQCL_MASK                                (0xFFF << 12)
#define DDRC_ADD_T_ZQCL_SHIFT                               (12)
#define DDRC_ADD_T_ZQCS(n)                                  (((n) & 0xFF) << 24)
#define DDRC_ADD_T_ZQCS_MASK                                (0xFF << 24)
#define DDRC_ADD_T_ZQCS_SHIFT                               (24)

// reg_58
#define DDRC_ADD_T_ESCKE(n)                                 (((n) & 0xFF) << 0)
#define DDRC_ADD_T_ESCKE_MASK                               (0xFF << 0)
#define DDRC_ADD_T_ESCKE_SHIFT                              (0)
#define DDRC_ADD_T_CMDCKE(n)                                (((n) & 0xFF) << 8)
#define DDRC_ADD_T_CMDCKE_MASK                              (0xFF << 8)
#define DDRC_ADD_T_CMDCKE_SHIFT                             (8)

// reg_5c
#define DDRC_ADD_RXFIFO_DATA(n)                             (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ADD_RXFIFO_DATA_MASK                           (0xFFFFFFFF << 0)
#define DDRC_ADD_RXFIFO_DATA_SHIFT                          (0)

// reg_60
#define DDRC_ADD_MGR_TXFIFO_EMPTY                           (1 << 0)
#define DDRC_ADD_MGR_TXFIFO_EMPCNT(n)                       (((n) & 0xF) << 1)
#define DDRC_ADD_MGR_TXFIFO_EMPCNT_MASK                     (0xF << 1)
#define DDRC_ADD_MGR_TXFIFO_EMPCNT_SHIFT                    (1)
#define DDRC_ADD_MGR_RXFIFO_EMPTY                           (1 << 5)
#define DDRC_ADD_MGR_RXFIFO_VLDCNT(n)                       (((n) & 0xF) << 6)
#define DDRC_ADD_MGR_RXFIFO_VLDCNT_MASK                     (0xF << 6)
#define DDRC_ADD_MGR_RXFIFO_VLDCNT_SHIFT                    (6)
#define DDRC_ADD_MGR_LB_RESULT                              (1 << 10)

// reg_64
#define DDRC_ADD_PSRAM_MGR_RW_ADDR(n)                       (((n) & 0xFFFFFFFF) << 0)
#define DDRC_ADD_PSRAM_MGR_RW_ADDR_MASK                     (0xFFFFFFFF << 0)
#define DDRC_ADD_PSRAM_MGR_RW_ADDR_SHIFT                    (0)

// reg_68
#define DDRC_ADD_T_WDQS_ON(n)                               (((n) & 0xFF) << 0)
#define DDRC_ADD_T_WDQS_ON_MASK                             (0xFF << 0)
#define DDRC_ADD_T_WDQS_ON_SHIFT                            (0)
#define DDRC_ADD_T_WDQS_OFF(n)                              (((n) & 0xFF) << 8)
#define DDRC_ADD_T_WDQS_OFF_MASK                            (0xFF << 8)
#define DDRC_ADD_T_WDQS_OFF_SHIFT                           (8)
#define DDRC_ADD_WDQS_CTRL_EN                               (1 << 16)

// reg_6c
#define DDRC_ADD_PSRAM_MRS_AS_PD_MR(n)                      (((n) & 0xFF) << 0)
#define DDRC_ADD_PSRAM_MRS_AS_PD_MR_MASK                    (0xFF << 0)
#define DDRC_ADD_PSRAM_MRS_AS_PD_MR_SHIFT                   (0)
#define DDRC_ADD_PSRAM_MRS_AS_PD_MD(n)                      (((n) & 0xFFFFFF) << 8)
#define DDRC_ADD_PSRAM_MRS_AS_PD_MD_MASK                    (0xFFFFFF << 8)
#define DDRC_ADD_PSRAM_MRS_AS_PD_MD_SHIFT                   (8)

// reg_70
#define DDRC_ADD_PSRAM_NOP_CMD_EN                           (1 << 0)
#define DDRC_ADD_PSRAM_NOP_AS_CENB_LOW                      (1 << 1)
#define DDRC_ADD_T_P_XPHS(n)                                (((n) & 0xFF) << 2)
#define DDRC_ADD_T_P_XPHS_MASK                              (0xFF << 2)
#define DDRC_ADD_T_P_XPHS_SHIFT                             (2)
#define DDRC_ADD_PSRAM_PD_CMD_EN                            (1 << 10)
#define DDRC_ADD_PSRAM_MRS_AS_PD                            (1 << 11)
#define DDRC_ADD_PSRAM_PD_LP_MODE                           (1 << 12)

// reg_74
#define DDRC_ADD_PSRAM_VAR_RD_LAT_EN                        (1 << 0)

// reg_78
#define DDRC_ADD_VREFCA_REQ                                 (1 << 0)
#define DDRC_ADD_VREFCA_CHIP_ADDR                           (1 << 1)
#define DDRC_ADD_VREFCA_CHANNEL_ADDR                        (1 << 2)

// reg_7c
#define DDRC_ADD_VREFCA_MODE(n)                             (((n) & 0x3) << 0)
#define DDRC_ADD_VREFCA_MODE_MASK                           (0x3 << 0)
#define DDRC_ADD_VREFCA_MODE_SHIFT                          (0)
#define DDRC_ADD_VREFCA_REFRESH(n)                          (((n) & 0x3) << 2)
#define DDRC_ADD_VREFCA_REFRESH_MASK                        (0x3 << 2)
#define DDRC_ADD_VREFCA_REFRESH_SHIFT                       (2)
#define DDRC_ADD_VREFCA_SETUP                               (1 << 4)
#define DDRC_ADD_VREFCA_CKE                                 (1 << 5)
#define DDRC_ADD_VREFCA_CLK_CHANGE                          (1 << 6)
#define DDRC_ADD_VREFCA_VREF_EN                             (1 << 7)
#define DDRC_ADD_VREFCA_COMMAND                             (1 << 8)

// reg_80
#define DDRC_ADD_VREFCA_MRS(n)                              (((n) & 0xFF) << 0)
#define DDRC_ADD_VREFCA_MRS_MASK                            (0xFF << 0)
#define DDRC_ADD_VREFCA_MRS_SHIFT                           (0)
#define DDRC_ADD_VREFCA_DQ(n)                               (((n) & 0x7F) << 8)
#define DDRC_ADD_VREFCA_DQ_MASK                             (0x7F << 8)
#define DDRC_ADD_VREFCA_DQ_SHIFT                            (8)
#define DDRC_ADD_VREFCA_CA_PATTERN(n)                       (((n) & 0x3F) << 15)
#define DDRC_ADD_VREFCA_CA_PATTERN_MASK                     (0x3F << 15)
#define DDRC_ADD_VREFCA_CA_PATTERN_SHIFT                    (15)

// reg_84
#define DDRC_ADD_T_VREFCA_EN(n)                             (((n) & 0xFF) << 0)
#define DDRC_ADD_T_VREFCA_EN_MASK                           (0xFF << 0)
#define DDRC_ADD_T_VREFCA_EN_SHIFT                          (0)
#define DDRC_ADD_T_VREFCA_CC(n)                             (((n) & 0xFF) << 8)
#define DDRC_ADD_T_VREFCA_CC_MASK                           (0xFF << 8)
#define DDRC_ADD_T_VREFCA_CC_SHIFT                          (8)
#define DDRC_ADD_T_VREFCA_MRD(n)                            (((n) & 0xFF) << 16)
#define DDRC_ADD_T_VREFCA_MRD_MASK                          (0xFF << 16)
#define DDRC_ADD_T_VREFCA_MRD_SHIFT                         (16)
#define DDRC_ADD_T_VREFCA_CKELCK(n)                         (((n) & 0xFF) << 24)
#define DDRC_ADD_T_VREFCA_CKELCK_MASK                       (0xFF << 24)
#define DDRC_ADD_T_VREFCA_CKELCK_SHIFT                      (24)

// reg_88
#define DDRC_ADD_T_VREFCA_CAENT_TIME(n)                     (((n) & 0xFF) << 0)
#define DDRC_ADD_T_VREFCA_CAENT_TIME_MASK                   (0xFF << 0)
#define DDRC_ADD_T_VREFCA_CAENT_TIME_SHIFT                  (0)
#define DDRC_ADD_T_VREFCA_SET_TIME(n)                       (((n) & 0xFF) << 8)
#define DDRC_ADD_T_VREFCA_SET_TIME_MASK                     (0xFF << 8)
#define DDRC_ADD_T_VREFCA_SET_TIME_SHIFT                    (8)
#define DDRC_ADD_T_VREFCA_CKCKEH(n)                         (((n) & 0xFF) << 16)
#define DDRC_ADD_T_VREFCA_CKCKEH_MASK                       (0xFF << 16)
#define DDRC_ADD_T_VREFCA_CKCKEH_SHIFT                      (16)

// reg_8c
#define DDRC_ADD_T_VREFCA_XCBT(n)                           (((n) & 0x3FF) << 0)
#define DDRC_ADD_T_VREFCA_XCBT_MASK                         (0x3FF << 0)
#define DDRC_ADD_T_VREFCA_XCBT_SHIFT                        (0)

// reg_90
#define DDRC_ADD_TR_CK_CHANGE_RDY(n)                        (((n) & 0x3) << 0)
#define DDRC_ADD_TR_CK_CHANGE_RDY_MASK                      (0x3 << 0)
#define DDRC_ADD_TR_CK_CHANGE_RDY_SHIFT                     (0)
#define DDRC_ADD_TR_CK_CHANGE_DONE(n)                       (((n) & 0x3) << 2)
#define DDRC_ADD_TR_CK_CHANGE_DONE_MASK                     (0x3 << 2)
#define DDRC_ADD_TR_CK_CHANGE_DONE_SHIFT                    (2)
#define DDRC_ADD_TR_CK_CHANGE_REQ(n)                        (((n) & 0x3) << 4)
#define DDRC_ADD_TR_CK_CHANGE_REQ_MASK                      (0x3 << 4)
#define DDRC_ADD_TR_CK_CHANGE_REQ_SHIFT                     (4)
#define DDRC_ADD_TR_STATE_STS_0(n)                          (((n) & 0xF) << 6)
#define DDRC_ADD_TR_STATE_STS_0_MASK                        (0xF << 6)
#define DDRC_ADD_TR_STATE_STS_0_SHIFT                       (6)
#define DDRC_ADD_TR_STATE_STS_1(n)                          (((n) & 0xF) << 10)
#define DDRC_ADD_TR_STATE_STS_1_MASK                        (0xF << 10)
#define DDRC_ADD_TR_STATE_STS_1_SHIFT                       (10)

// reg_94
#define DDRC_ADD_GMS_VREFCA_RESP(n)                         (((n) & 0x3) << 0)
#define DDRC_ADD_GMS_VREFCA_RESP_MASK                       (0x3 << 0)
#define DDRC_ADD_GMS_VREFCA_RESP_SHIFT                      (0)
#define DDRC_ADD_GMS_WRLVL_RESP(n)                          (((n) & 0x3) << 2)
#define DDRC_ADD_GMS_WRLVL_RESP_MASK                        (0x3 << 2)
#define DDRC_ADD_GMS_WRLVL_RESP_SHIFT                       (2)
#define DDRC_ADD_GMS_RDLVL_RESP(n)                          (((n) & 0x3) << 4)
#define DDRC_ADD_GMS_RDLVL_RESP_MASK                        (0x3 << 4)
#define DDRC_ADD_GMS_RDLVL_RESP_SHIFT                       (4)

// reg_98
#define DDRC_ADD_LP_IDLE_MODE(n)                            (((n) & 0x3) << 0)
#define DDRC_ADD_LP_IDLE_MODE_MASK                          (0x3 << 0)
#define DDRC_ADD_LP_IDLE_MODE_SHIFT                         (0)
#define DDRC_ADD_LP_PD_MODE(n)                              (((n) & 0x3) << 2)
#define DDRC_ADD_LP_PD_MODE_MASK                            (0x3 << 2)
#define DDRC_ADD_LP_PD_MODE_SHIFT                           (2)
#define DDRC_ADD_LP_SREF_MODE(n)                            (((n) & 0x3) << 4)
#define DDRC_ADD_LP_SREF_MODE_MASK                          (0x3 << 4)
#define DDRC_ADD_LP_SREF_MODE_SHIFT                         (4)
#define DDRC_ADD_LP_SREF_PD_MODE(n)                         (((n) & 0x3) << 6)
#define DDRC_ADD_LP_SREF_PD_MODE_MASK                       (0x3 << 6)
#define DDRC_ADD_LP_SREF_PD_MODE_SHIFT                      (6)
#define DDRC_ADD_LP_DPD_MODE(n)                             (((n) & 0x3) << 8)
#define DDRC_ADD_LP_DPD_MODE_MASK                           (0x3 << 8)
#define DDRC_ADD_LP_DPD_MODE_SHIFT                          (8)
#define DDRC_ADD_LP1_IDLE_MODE(n)                           (((n) & 0x3) << 10)
#define DDRC_ADD_LP1_IDLE_MODE_MASK                         (0x3 << 10)
#define DDRC_ADD_LP1_IDLE_MODE_SHIFT                        (10)
#define DDRC_ADD_LP1_PD_MODE(n)                             (((n) & 0x3) << 12)
#define DDRC_ADD_LP1_PD_MODE_MASK                           (0x3 << 12)
#define DDRC_ADD_LP1_PD_MODE_SHIFT                          (12)
#define DDRC_ADD_LP1_SREF_MODE(n)                           (((n) & 0x3) << 14)
#define DDRC_ADD_LP1_SREF_MODE_MASK                         (0x3 << 14)
#define DDRC_ADD_LP1_SREF_MODE_SHIFT                        (14)
#define DDRC_ADD_LP1_SREF_PD_MODE(n)                        (((n) & 0x3) << 16)
#define DDRC_ADD_LP1_SREF_PD_MODE_MASK                      (0x3 << 16)
#define DDRC_ADD_LP1_SREF_PD_MODE_SHIFT                     (16)
#define DDRC_ADD_LP1_DPD_MODE(n)                            (((n) & 0x3) << 18)
#define DDRC_ADD_LP1_DPD_MODE_MASK                          (0x3 << 18)
#define DDRC_ADD_LP1_DPD_MODE_SHIFT                         (18)

// reg_9c
#define DDRC_ADD_LPDDR_FORCE_MWR                            (1 << 0)
#define DDRC_ADD_LPDDR_FORCE_WR                             (1 << 1)
#define DDRC_ADD_FORCE_AUTO_PRECHARGE                       (1 << 2)

// reg_a0
#define DDRC_ADD_IDLE_PERIOD(n)                             (((n) & 0xFFFFF) << 0)
#define DDRC_ADD_IDLE_PERIOD_MASK                           (0xFFFFF << 0)
#define DDRC_ADD_IDLE_PERIOD_SHIFT                          (0)

// reg_a4
#define DDRC_ADD_MGR_FSM_READY_LP_CMD(n)                    (((n) & 0x1F) << 0)
#define DDRC_ADD_MGR_FSM_READY_LP_CMD_MASK                  (0x1F << 0)
#define DDRC_ADD_MGR_FSM_READY_LP_CMD_SHIFT                 (0)
#define DDRC_ADD_MGR_FSM_SLEEP_LP_CMD(n)                    (((n) & 0x1F) << 5)
#define DDRC_ADD_MGR_FSM_SLEEP_LP_CMD_MASK                  (0x1F << 5)
#define DDRC_ADD_MGR_FSM_SLEEP_LP_CMD_SHIFT                 (5)
#define DDRC_ADD_MGR_FSM_LP_EXIT_CMD(n)                     (((n) & 0x1F) << 10)
#define DDRC_ADD_MGR_FSM_LP_EXIT_CMD_MASK                   (0x1F << 10)
#define DDRC_ADD_MGR_FSM_LP_EXIT_CMD_SHIFT                  (10)

// reg_a8
#define DDRC_ADD_REG_NOP_AS_DES                             (1 << 0)
#define DDRC_ADD_REG_CS_CONTROL_EN                          (1 << 1)
#define DDRC_ADD_REG_PDA_EN                                 (1 << 2)

// reg_ac
#define DDRC_ADD_REG_RDDATA_FIFO_BYPASS_EN                  (1 << 0)

// reg_b0
#define DDRC_ADD_VAWQOS_VN0_0_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VAWQOS_VN0_0_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VAWQOS_VN0_0_DR_SHIFT                      (0)
#define DDRC_ADD_VAWQOS_VN1_0_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VAWQOS_VN1_0_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VAWQOS_VN1_0_DR_SHIFT                      (4)
#define DDRC_ADD_VAWQOS_VN2_0_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VAWQOS_VN2_0_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VAWQOS_VN2_0_DR_SHIFT                      (8)
#define DDRC_ADD_VAWQOS_VN3_0_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VAWQOS_VN3_0_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VAWQOS_VN3_0_DR_SHIFT                      (12)
#define DDRC_ADD_VAWQOS_VN_0_DR_EN                          (1 << 16)
#define DDRC_ADD_VAWQOS_VN_0_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VAWQOS_VN_0_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VAWQOS_VN_0_HACK_SHIFT                     (17)
#define DDRC_ADD_VAWQOS_VN_0_HACK_EN                        (1 << 21)

// reg_b4
#define DDRC_ADD_VARQOS_VN0_0_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VARQOS_VN0_0_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VARQOS_VN0_0_DR_SHIFT                      (0)
#define DDRC_ADD_VARQOS_VN1_0_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VARQOS_VN1_0_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VARQOS_VN1_0_DR_SHIFT                      (4)
#define DDRC_ADD_VARQOS_VN2_0_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VARQOS_VN2_0_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VARQOS_VN2_0_DR_SHIFT                      (8)
#define DDRC_ADD_VARQOS_VN3_0_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VARQOS_VN3_0_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VARQOS_VN3_0_DR_SHIFT                      (12)
#define DDRC_ADD_VARQOS_VN_0_DR_EN                          (1 << 16)
#define DDRC_ADD_VARQOS_VN_0_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VARQOS_VN_0_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VARQOS_VN_0_HACK_SHIFT                     (17)
#define DDRC_ADD_VARQOS_VN_0_HACK_EN                        (1 << 21)

// reg_b8
#define DDRC_ADD_VAWQOS_VN0_1_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VAWQOS_VN0_1_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VAWQOS_VN0_1_DR_SHIFT                      (0)
#define DDRC_ADD_VAWQOS_VN1_1_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VAWQOS_VN1_1_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VAWQOS_VN1_1_DR_SHIFT                      (4)
#define DDRC_ADD_VAWQOS_VN2_1_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VAWQOS_VN2_1_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VAWQOS_VN2_1_DR_SHIFT                      (8)
#define DDRC_ADD_VAWQOS_VN3_1_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VAWQOS_VN3_1_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VAWQOS_VN3_1_DR_SHIFT                      (12)
#define DDRC_ADD_VAWQOS_VN_1_DR_EN                          (1 << 16)
#define DDRC_ADD_VAWQOS_VN_1_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VAWQOS_VN_1_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VAWQOS_VN_1_HACK_SHIFT                     (17)
#define DDRC_ADD_VAWQOS_VN_1_HACK_EN                        (1 << 21)

// reg_bc
#define DDRC_ADD_VARQOS_VN0_1_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VARQOS_VN0_1_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VARQOS_VN0_1_DR_SHIFT                      (0)
#define DDRC_ADD_VARQOS_VN1_1_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VARQOS_VN1_1_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VARQOS_VN1_1_DR_SHIFT                      (4)
#define DDRC_ADD_VARQOS_VN2_1_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VARQOS_VN2_1_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VARQOS_VN2_1_DR_SHIFT                      (8)
#define DDRC_ADD_VARQOS_VN3_1_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VARQOS_VN3_1_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VARQOS_VN3_1_DR_SHIFT                      (12)
#define DDRC_ADD_VARQOS_VN_1_DR_EN                          (1 << 16)
#define DDRC_ADD_VARQOS_VN_1_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VARQOS_VN_1_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VARQOS_VN_1_HACK_SHIFT                     (17)
#define DDRC_ADD_VARQOS_VN_1_HACK_EN                        (1 << 21)

// reg_c0
#define DDRC_ADD_VAWQOS_VN0_2_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VAWQOS_VN0_2_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VAWQOS_VN0_2_DR_SHIFT                      (0)
#define DDRC_ADD_VAWQOS_VN1_2_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VAWQOS_VN1_2_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VAWQOS_VN1_2_DR_SHIFT                      (4)
#define DDRC_ADD_VAWQOS_VN2_2_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VAWQOS_VN2_2_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VAWQOS_VN2_2_DR_SHIFT                      (8)
#define DDRC_ADD_VAWQOS_VN3_2_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VAWQOS_VN3_2_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VAWQOS_VN3_2_DR_SHIFT                      (12)
#define DDRC_ADD_VAWQOS_VN_2_DR_EN                          (1 << 16)
#define DDRC_ADD_VAWQOS_VN_2_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VAWQOS_VN_2_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VAWQOS_VN_2_HACK_SHIFT                     (17)
#define DDRC_ADD_VAWQOS_VN_2_HACK_EN                        (1 << 21)

// reg_c4
#define DDRC_ADD_VARQOS_VN0_2_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VARQOS_VN0_2_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VARQOS_VN0_2_DR_SHIFT                      (0)
#define DDRC_ADD_VARQOS_VN1_2_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VARQOS_VN1_2_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VARQOS_VN1_2_DR_SHIFT                      (4)
#define DDRC_ADD_VARQOS_VN2_2_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VARQOS_VN2_2_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VARQOS_VN2_2_DR_SHIFT                      (8)
#define DDRC_ADD_VARQOS_VN3_2_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VARQOS_VN3_2_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VARQOS_VN3_2_DR_SHIFT                      (12)
#define DDRC_ADD_VARQOS_VN_2_DR_EN                          (1 << 16)
#define DDRC_ADD_VARQOS_VN_2_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VARQOS_VN_2_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VARQOS_VN_2_HACK_SHIFT                     (17)
#define DDRC_ADD_VARQOS_VN_2_HACK_EN                        (1 << 21)

// reg_c8
#define DDRC_ADD_VAWQOS_VN0_3_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VAWQOS_VN0_3_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VAWQOS_VN0_3_DR_SHIFT                      (0)
#define DDRC_ADD_VAWQOS_VN1_3_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VAWQOS_VN1_3_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VAWQOS_VN1_3_DR_SHIFT                      (4)
#define DDRC_ADD_VAWQOS_VN2_3_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VAWQOS_VN2_3_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VAWQOS_VN2_3_DR_SHIFT                      (8)
#define DDRC_ADD_VAWQOS_VN3_3_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VAWQOS_VN3_3_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VAWQOS_VN3_3_DR_SHIFT                      (12)
#define DDRC_ADD_VAWQOS_VN_3_DR_EN                          (1 << 16)
#define DDRC_ADD_VAWQOS_VN_3_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VAWQOS_VN_3_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VAWQOS_VN_3_HACK_SHIFT                     (17)
#define DDRC_ADD_VAWQOS_VN_3_HACK_EN                        (1 << 21)

// reg_cc
#define DDRC_ADD_VARQOS_VN0_3_DR(n)                         (((n) & 0xF) << 0)
#define DDRC_ADD_VARQOS_VN0_3_DR_MASK                       (0xF << 0)
#define DDRC_ADD_VARQOS_VN0_3_DR_SHIFT                      (0)
#define DDRC_ADD_VARQOS_VN1_3_DR(n)                         (((n) & 0xF) << 4)
#define DDRC_ADD_VARQOS_VN1_3_DR_MASK                       (0xF << 4)
#define DDRC_ADD_VARQOS_VN1_3_DR_SHIFT                      (4)
#define DDRC_ADD_VARQOS_VN2_3_DR(n)                         (((n) & 0xF) << 8)
#define DDRC_ADD_VARQOS_VN2_3_DR_MASK                       (0xF << 8)
#define DDRC_ADD_VARQOS_VN2_3_DR_SHIFT                      (8)
#define DDRC_ADD_VARQOS_VN3_3_DR(n)                         (((n) & 0xF) << 12)
#define DDRC_ADD_VARQOS_VN3_3_DR_MASK                       (0xF << 12)
#define DDRC_ADD_VARQOS_VN3_3_DR_SHIFT                      (12)
#define DDRC_ADD_VARQOS_VN_3_DR_EN                          (1 << 16)
#define DDRC_ADD_VARQOS_VN_3_HACK(n)                        (((n) & 0xF) << 17)
#define DDRC_ADD_VARQOS_VN_3_HACK_MASK                      (0xF << 17)
#define DDRC_ADD_VARQOS_VN_3_HACK_SHIFT                     (17)
#define DDRC_ADD_VARQOS_VN_3_HACK_EN                        (1 << 21)

// reg_d0
#define DDRC_ADD_S0_QVN_TIMEOUT_PRESCALAR(n)                (((n) & 0x3) << 0)
#define DDRC_ADD_S0_QVN_TIMEOUT_PRESCALAR_MASK              (0x3 << 0)
#define DDRC_ADD_S0_QVN_TIMEOUT_PRESCALAR_SHIFT             (0)
#define DDRC_ADD_S1_QVN_TIMEOUT_PRESCALAR(n)                (((n) & 0x3) << 2)
#define DDRC_ADD_S1_QVN_TIMEOUT_PRESCALAR_MASK              (0x3 << 2)
#define DDRC_ADD_S1_QVN_TIMEOUT_PRESCALAR_SHIFT             (2)
#define DDRC_ADD_S2_QVN_TIMEOUT_PRESCALAR(n)                (((n) & 0x3) << 4)
#define DDRC_ADD_S2_QVN_TIMEOUT_PRESCALAR_MASK              (0x3 << 4)
#define DDRC_ADD_S2_QVN_TIMEOUT_PRESCALAR_SHIFT             (4)
#define DDRC_ADD_S3_QVN_TIMEOUT_PRESCALAR(n)                (((n) & 0x3) << 6)
#define DDRC_ADD_S3_QVN_TIMEOUT_PRESCALAR_MASK              (0x3 << 6)
#define DDRC_ADD_S3_QVN_TIMEOUT_PRESCALAR_SHIFT             (6)

// reg_d4
#define DDRC_ADD_CSYSREQ_CKGT                               (1 << 0)

// reg_d8
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY(n)                      (((n) & 0x3FFFF) << 0)
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY_MASK                    (0x3FFFF << 0)
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY_SHIFT                   (0)
#define DDRC_ADD_T_TR_FS_DLL_RESETB(n)                      (((n) & 0x1FF) << 18)
#define DDRC_ADD_T_TR_FS_DLL_RESETB_MASK                    (0x1FF << 18)
#define DDRC_ADD_T_TR_FS_DLL_RESETB_SHIFT                   (18)
#define DDRC_ADD_T_TR_FS_DLL_DUMMY(n)                       (((n) & 0xF) << 27)
#define DDRC_ADD_T_TR_FS_DLL_DUMMY_MASK                     (0xF << 27)
#define DDRC_ADD_T_TR_FS_DLL_DUMMY_SHIFT                    (27)
#define DDRC_ADD_TR_CK_CHANGE_RDY_SEL                       (1 << 31)

// reg_dc
#define DDRC_ADD_PSRAM_RD_MERGE_EN                          (1 << 0)
#define DDRC_ADD_PSRAM_WR_MERGE_EN                          (1 << 1)
#define DDRC_ADD_PSRAM_RD_MERGE_OUTOFORDER_EN               (1 << 2)
#define DDRC_ADD_PSRAM_WR_MERGE_OUTOFORDER_EN               (1 << 3)

// reg_e0
#define DDRC_ADD_APBERR_MASK                                (1 << 0)

// reg_e4
#define DDRC_ADD_WR_ACCELERATE_TEST                         (1 << 0)

// reg_e8
#define DDRC_ADD_T_ODT_WRLAT(n)                             (((n) & 0xF) << 0)
#define DDRC_ADD_T_ODT_WRLAT_MASK                           (0xF << 0)
#define DDRC_ADD_T_ODT_WRLAT_SHIFT                          (0)
#define DDRC_ADD_WR_ODT_EN                                  (1 << 4)
#define DDRC_ADD_T_ODTH(n)                                  (((n) & 0xF) << 5)
#define DDRC_ADD_T_ODTH_MASK                                (0xF << 5)
#define DDRC_ADD_T_ODTH_SHIFT                               (5)
#define DDRC_ADD_WRLVL_ODT_EN                               (1 << 9)
#define DDRC_ADD_T_WRLVL_EXIT(n)                            (((n) & 0xF) << 10)
#define DDRC_ADD_T_WRLVL_EXIT_MASK                          (0xF << 10)
#define DDRC_ADD_T_WRLVL_EXIT_SHIFT                         (10)

// reg_ec
#define DDRC_ADD_T_CCD_F(n)                                 (((n) & 0xF) << 0)
#define DDRC_ADD_T_CCD_F_MASK                               (0xF << 0)
#define DDRC_ADD_T_CCD_F_SHIFT                              (0)

// reg_f0
#define DDRC_ADD_WB_SPARSE_SEL                              (1 << 0)
#define DDRC_ADD_WB_COL_MATCH_SEL                           (1 << 1)
#define DDRC_ADD_WB_STRB_AND_SEL                            (1 << 2)
#define DDRC_ADD_WB_SNOOP_COL_MATCH_SEL                     (1 << 3)
#define DDRC_ADD_WB_SET_TAG_MERGE_SEL                       (1 << 4)
#define DDRC_ADD_SEQ_SPARSE_SEL                             (1 << 5)

// reg_f4
#define DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S0                    (1 << 0)
#define DDRC_ADD_RIB_DIS_INTERLEAVE_S0                      (1 << 1)
#define DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S1                    (1 << 2)
#define DDRC_ADD_RIB_DIS_INTERLEAVE_S1                      (1 << 3)
#define DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S2                    (1 << 4)
#define DDRC_ADD_RIB_DIS_INTERLEAVE_S2                      (1 << 5)
#define DDRC_ADD_RIB_DIS_OUT_OF_ORDER_S3                    (1 << 6)
#define DDRC_ADD_RIB_DIS_INTERLEAVE_S3                      (1 << 7)

// reg_f8
#define DDRC_ADD_MRS_OP_32BIT(n)                            (((n) & 0xFF) << 0)
#define DDRC_ADD_MRS_OP_32BIT_MASK                          (0xFF << 0)
#define DDRC_ADD_MRS_OP_32BIT_SHIFT                         (0)
#define DDRC_ADD_MRS_OP_32BIT_SET                           (1 << 8)

// reg_fc
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY_1(n)                    (((n) & 0x3FFFF) << 0)
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY_1_MASK                  (0x3FFFF << 0)
#define DDRC_ADD_T_TR_FS_DLL_CK_RDY_1_SHIFT                 (0)
#define DDRC_ADD_T_TR_FS_DLL_RESETB_1(n)                    (((n) & 0x1FF) << 18)
#define DDRC_ADD_T_TR_FS_DLL_RESETB_1_MASK                  (0x1FF << 18)
#define DDRC_ADD_T_TR_FS_DLL_RESETB_1_SHIFT                 (18)

#endif
