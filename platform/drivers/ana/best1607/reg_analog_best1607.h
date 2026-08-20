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
#ifndef __REG_ANALOG_BEST1607_H__
#define __REG_ANALOG_BEST1607_H__

#include "plat_types.h"

enum ANA_REG_T {
    ANA_REG_01 = 0x01,
    ANA_REG_02,
    ANA_REG_03,
    ANA_REG_04,
    ANA_REG_05,
    ANA_REG_06,
    ANA_REG_07,
    ANA_REG_08,
    ANA_REG_09,
    ANA_REG_0A,
    ANA_REG_0B,
    ANA_REG_0C,
    ANA_REG_0D,
    ANA_REG_0E,
    ANA_REG_0F,
    ANA_REG_10,
    ANA_REG_11,
    ANA_REG_12,
    ANA_REG_13,
    ANA_REG_14,
    ANA_REG_15,
    ANA_REG_16,
    ANA_REG_17,
    ANA_REG_18,
    ANA_REG_19,
    ANA_REG_1A,
    ANA_REG_1B,
    ANA_REG_1C,
    ANA_REG_1D,
    ANA_REG_1E,
    ANA_REG_1F,
    ANA_REG_20,
    ANA_REG_21,
    ANA_REG_22,
    ANA_REG_23,
    ANA_REG_24,
    ANA_REG_25,
    ANA_REG_26,
    ANA_REG_27,
    ANA_REG_28,
    ANA_REG_29,
    ANA_REG_2A,
    ANA_REG_2B,
    ANA_REG_2C,
    ANA_REG_2D,
    ANA_REG_2E,
    ANA_REG_2F,
    ANA_REG_30,
    ANA_REG_31,
    ANA_REG_32,
    ANA_REG_33,
    ANA_REG_34,
    ANA_REG_35,
    ANA_REG_36,
    ANA_REG_37,
    ANA_REG_38,
    ANA_REG_39,
    ANA_REG_3A,
    ANA_REG_3B,
    ANA_REG_3C,
    ANA_REG_3D,
    ANA_REG_3E,
    ANA_REG_3F,
    ANA_REG_40,
    ANA_REG_41,
    ANA_REG_42,
    ANA_REG_43,
    ANA_REG_44,
    ANA_REG_45,
    ANA_REG_46,
    ANA_REG_47,
    ANA_REG_48,
    ANA_REG_49,
    ANA_REG_4A,
    ANA_REG_4B,
    ANA_REG_4C,
    ANA_REG_4D,
    ANA_REG_4E,
    ANA_REG_4F,
    ANA_REG_50,
    ANA_REG_51,
    ANA_REG_52,
    ANA_REG_53,
    ANA_REG_54,
    ANA_REG_55,
    ANA_REG_56,
    ANA_REG_57,
    ANA_REG_58,
    ANA_REG_59,
    ANA_REG_5A,
    ANA_REG_5B,
    ANA_REG_5C,
    ANA_REG_5D,
    ANA_REG_5E,
    ANA_REG_5F,
    ANA_REG_60,
    ANA_REG_61,
    ANA_REG_62,
    ANA_REG_63,
    ANA_REG_64,
    ANA_REG_65,
    ANA_REG_66,
    ANA_REG_67,
    ANA_REG_68,
    ANA_REG_69,
    ANA_REG_6A,
    ANA_REG_6B,
    ANA_REG_6C,
    ANA_REG_6D,
    ANA_REG_6E,
    ANA_REG_6F,
    ANA_REG_70,
    ANA_REG_71,
    ANA_REG_72,
    ANA_REG_73,
    ANA_REG_74,
    ANA_REG_75,
    ANA_REG_76,
    ANA_REG_77,
    ANA_REG_78,
    ANA_REG_79,
    ANA_REG_7A,
    ANA_REG_7B,
    ANA_REG_7C,
    ANA_REG_7D,
    ANA_REG_7E,
    ANA_REG_7F,
    ANA_REG_80,
    ANA_REG_81,
    ANA_REG_82,
    ANA_REG_83,
    ANA_REG_84,
    ANA_REG_85,
    ANA_REG_86,
    ANA_REG_87,
    ANA_REG_88,
    ANA_REG_89,
    ANA_REG_8A,
    ANA_REG_8B,
    ANA_REG_8C,
    ANA_REG_8D,
    ANA_REG_8E,
    ANA_REG_8F,
    ANA_REG_90,
    ANA_REG_91,
    ANA_REG_92,
    ANA_REG_93,
    ANA_REG_94,
    ANA_REG_95,
    ANA_REG_96,
    ANA_REG_97,
    ANA_REG_98,
    ANA_REG_99,
    ANA_REG_9A,
    ANA_REG_9B,
    ANA_REG_9C,
    ANA_REG_9D,
    ANA_REG_9E,
    ANA_REG_9F,
    ANA_REG_A0,
    ANA_REG_A1,
    ANA_REG_A2,
    ANA_REG_A3,
    ANA_REG_A4,
    ANA_REG_A5,
    ANA_REG_A6,
    ANA_REG_A7,
    ANA_REG_A8,
    ANA_REG_A9,
    ANA_REG_AA,
    ANA_REG_AB,
    ANA_REG_AC,
    ANA_REG_AD,
    ANA_REG_AE,
    ANA_REG_AF,
    ANA_REG_B0,
    ANA_REG_B1,
    ANA_REG_B2,
    ANA_REG_B3,
    ANA_REG_B4,
    ANA_REG_B5,
    ANA_REG_B6,
    ANA_REG_B7,
    ANA_REG_B8,
    ANA_REG_B9,
    ANA_REG_BA,
    ANA_REG_BB,
    ANA_REG_BC,
    ANA_REG_BD,
    ANA_REG_BE,
    ANA_REG_BF,
    ANA_REG_C0,
    ANA_REG_C1,
    ANA_REG_C2,
    ANA_REG_C3,
    ANA_REG_C4,
    ANA_REG_C5,
    ANA_REG_C6,
    ANA_REG_C7,
    ANA_REG_C8,
    ANA_REG_C9,
    ANA_REG_CA,
    ANA_REG_CB,
    ANA_REG_CC,
    ANA_REG_CD,
    ANA_REG_CE,
    ANA_REG_CF,
    ANA_REG_D0,
    ANA_REG_D1,
    ANA_REG_D2,
    ANA_REG_D3,
    ANA_REG_D4,
    ANA_REG_D5,
    ANA_REG_D6,
    ANA_REG_D7,
    ANA_REG_D8,
    ANA_REG_D9,
    ANA_REG_DA,
    ANA_REG_DB,
    ANA_REG_DC,
    ANA_REG_DD,
    ANA_REG_DE,
    ANA_REG_DF,
    ANA_REG_E0,
    ANA_REG_E1,
    ANA_REG_E2,
    ANA_REG_E3,
    ANA_REG_E4,
    ANA_REG_E5,
    ANA_REG_E6,
    ANA_REG_E7,
    ANA_REG_E8,
    ANA_REG_E9,
    ANA_REG_EA,
    ANA_REG_EB,
    ANA_REG_EC,
    ANA_REG_ED,
    ANA_REG_EE,
    ANA_REG_EF,
    ANA_REG_F0,
    ANA_REG_F1,
    ANA_REG_F2,
    ANA_REG_F3,
    ANA_REG_F4,
    ANA_REG_F5,
    ANA_REG_F6,
    ANA_REG_F7,
    ANA_REG_F8,
    ANA_REG_F9,
    ANA_REG_FA,
    ANA_REG_FB,
    ANA_REG_FC,
    ANA_REG_FD,
    ANA_REG_FE,
    ANA_REG_FF,
    ANA_REG_100,
    ANA_REG_101,
    ANA_REG_102,
    ANA_REG_103,
    ANA_REG_104,
    ANA_REG_105,
    ANA_REG_106,
    ANA_REG_107,
    ANA_REG_108,
    ANA_REG_109,
    ANA_REG_10A,
    ANA_REG_10B,
    ANA_REG_10C,
    ANA_REG_10D,
    ANA_REG_10E,
    ANA_REG_10F,
    ANA_REG_110,
    ANA_REG_111,
    ANA_REG_112,
    ANA_REG_113,
    ANA_REG_114,
    ANA_REG_115,
    ANA_REG_116,
    ANA_REG_117,
    ANA_REG_118,
    ANA_REG_119,
    ANA_REG_11A,
    ANA_REG_11B,
    ANA_REG_11C,
    ANA_REG_11D,
    ANA_REG_11E,
    ANA_REG_11F,
    ANA_REG_120,
    ANA_REG_121,
    ANA_REG_122,
    ANA_REG_123,
    ANA_REG_124,
    ANA_REG_125,
    ANA_REG_126,
    ANA_REG_127,
    ANA_REG_128,
    ANA_REG_129,
    ANA_REG_12A,
    ANA_REG_12B,
    ANA_REG_12C,
    ANA_REG_12D,
    ANA_REG_12E,
    ANA_REG_12F,
    ANA_REG_130,
    ANA_REG_131,
    ANA_REG_132,
    ANA_REG_133,
    ANA_REG_134,
    ANA_REG_135,
    ANA_REG_136,
    ANA_REG_137,
    ANA_REG_138,
    ANA_REG_139,
    ANA_REG_13A,
    ANA_REG_13B,
    ANA_REG_13C,
    ANA_REG_13D,
    ANA_REG_13E,
    ANA_REG_13F,
    ANA_REG_140,
    ANA_REG_141,
    ANA_REG_142,
    ANA_REG_143,
    ANA_REG_144,
    ANA_REG_145,
    ANA_REG_146,
    ANA_REG_147,
    ANA_REG_148,
    ANA_REG_149,
    ANA_REG_14A,
    ANA_REG_14B,
    ANA_REG_14C,
    ANA_REG_14D,
    ANA_REG_14E,
    ANA_REG_14F,
    ANA_REG_150,
    ANA_REG_151,
    ANA_REG_152,
    ANA_REG_153,
    ANA_REG_154,
    ANA_REG_155,
    ANA_REG_156,
    ANA_REG_157,
    ANA_REG_158,
    ANA_REG_159,
    ANA_REG_15A,
    ANA_REG_15B,
    ANA_REG_15C,
    ANA_REG_15D,
    ANA_REG_15E,
    ANA_REG_15F,
    ANA_REG_160,
    ANA_REG_161,
    ANA_REG_162,
    ANA_REG_163,
    ANA_REG_164,
    ANA_REG_165,
    ANA_REG_166,
    ANA_REG_167,
    ANA_REG_168,
    ANA_REG_169,
    ANA_REG_16A,
    ANA_REG_16B,
    ANA_REG_16C,
    ANA_REG_16D,
    ANA_REG_16E,
    ANA_REG_16F,
    ANA_REG_170,
    ANA_REG_171,

};

// REG_000
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)

// REG_001
#define REG_IDETLEAR_EN                     (1 << 9)
#define REG_IDETREAR_EN                     (1 << 10)

// REG_002
#define REG_CODEC_TX_EAR_DR_EN_L            (1 << 0)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE  (1 << 1)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_SHIFT   2
#define REG_CODEC_TX_EAR_DRE_GAIN_L_MASK    (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L, n)
#define REG_CODEC_TX_EAR_ENBIAS_L           (1 << 7)
#define REG_CODEC_TX_EAR_LPBIAS_L           (1 << 8)
#define REG_CODEC_TX_EAR_OCEN_L             (1 << 9)
#define REG_CODEC_TX_DAC_VREF_L_SHIFT       10
#define REG_CODEC_TX_DAC_VREF_L_MASK        (0xF << REG_CODEC_TX_DAC_VREF_L_SHIFT)
#define REG_CODEC_TX_DAC_VREF_L(n)          BITFIELD_VAL(REG_CODEC_TX_DAC_VREF_L, n)

// REG_003
#define REG_CODEC_TX_EAR_COMP1_L_SHIFT      0
#define REG_CODEC_TX_EAR_COMP1_L_MASK       (0x3F << REG_CODEC_TX_EAR_COMP1_L_SHIFT)
#define REG_CODEC_TX_EAR_COMP1_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP1_L, n)
#define REG_CODEC_TX_EAR_COMP2_L_SHIFT      8
#define REG_CODEC_TX_EAR_COMP2_L_MASK       (0xFF << REG_CODEC_TX_EAR_COMP2_L_SHIFT)
#define REG_CODEC_TX_EAR_COMP2_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP2_L, n)

// REG_004
#define REG_CODEC_TX_EAR_LOWGAINL_SHIFT     0
#define REG_CODEC_TX_EAR_LOWGAINL_MASK      (0xF << REG_CODEC_TX_EAR_LOWGAINL_SHIFT)
#define REG_CODEC_TX_EAR_LOWGAINL(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_LOWGAINL, n)
#define REG_CODEC_TX_EAR_LCAL               (1 << 4)
#define REG_OCP_DET_EN_L                    (1 << 5)
#define REG_OCP_DET_L_CLR                   (1 << 6)
#define OCP_DET_L_STATUS                    (1 << 7)
#define REG_TX_REGULATOR_BIT_L_SHIFT        11
#define REG_TX_REGULATOR_BIT_L_MASK         (0xF << REG_TX_REGULATOR_BIT_L_SHIFT)
#define REG_TX_REGULATOR_BIT_L(n)           BITFIELD_VAL(REG_TX_REGULATOR_BIT_L, n)
#define REG_BYPASS_TX_REGULATOR_L           (1 << 15)

// REG_005
#define REG_CODEC_TX_EAR_OFF_BITL_TMP_SHIFT 0
#define REG_CODEC_TX_EAR_OFF_BITL_TMP_MASK  (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_TMP_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL_TMP(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL_TMP, n)
#define REG_CODEC_TX_EAR_OFFEN_L            (1 << 14)

// REG_006
#define REG_CODEC_TX_EAR_SOFTSTART_L_SHIFT  0
#define REG_CODEC_TX_EAR_SOFTSTART_L_MASK   (0x3F << REG_CODEC_TX_EAR_SOFTSTART_L_SHIFT)
#define REG_CODEC_TX_EAR_SOFTSTART_L(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_SOFTSTART_L, n)
#define REG_CODEC_TX_EAR_OUTPUTSEL_L_SHIFT  6
#define REG_CODEC_TX_EAR_OUTPUTSEL_L_MASK   (0x7 << REG_CODEC_TX_EAR_OUTPUTSEL_L_SHIFT)
#define REG_CODEC_TX_EAR_OUTPUTSEL_L(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_OUTPUTSEL_L, n)
#define REG_CODEC_TX_EN_LDAC                (1 << 9)
#define REG_CODEC_TX_EAR_DR_ST_L_SHIFT      10
#define REG_CODEC_TX_EAR_DR_ST_L_MASK       (0x3 << REG_CODEC_TX_EAR_DR_ST_L_SHIFT)
#define REG_CODEC_TX_EAR_DR_ST_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_DR_ST_L, n)
#define REG_CODEC_TX_OUTPUT_L_LP_TMP        (1 << 12)
#define REG_CODEC_TX_ENB_RC_L_SHIFT         13
#define REG_CODEC_TX_ENB_RC_L_MASK          (0x3 << REG_CODEC_TX_ENB_RC_L_SHIFT)
#define REG_CODEC_TX_ENB_RC_L(n)            BITFIELD_VAL(REG_CODEC_TX_ENB_RC_L, n)

// REG_007
#define REG_CODEC_TX_EAR_DIS_L_SHIFT        0
#define REG_CODEC_TX_EAR_DIS_L_MASK         (0x3 << REG_CODEC_TX_EAR_DIS_L_SHIFT)
#define REG_CODEC_TX_EAR_DIS_L(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_DIS_L, n)
#define REG_CODEC_TX_EN_LCLK                (1 << 2)
#define REG_CODEC_TX_EN_EARPA_L             (1 << 3)
#define REG_CODEC_TX_EN_S1PA_L              (1 << 4)
#define REG_CODEC_TX_EN_S2PA_L              (1 << 5)
#define REG_CODEC_TX_EN_S3PA_L              (1 << 6)
#define REG_CODEC_TX_EN_S4PA_L              (1 << 7)
#define REG_CODEC_TX_EN_S5PA_L              (1 << 8)
#define REG_PU_TX_REGULATOR_L               (1 << 9)
#define REG_CODEC_DAC_CLK_EDGE_SEL_L        (1 << 10)
#define REG_CODEC_TX_EAR_GAIN_L             (1 << 11)
#define REG_CODEC_TEST_SEL_SHIFT            12
#define REG_CODEC_TEST_SEL_MASK             (0x7 << REG_CODEC_TEST_SEL_SHIFT)
#define REG_CODEC_TEST_SEL(n)               BITFIELD_VAL(REG_CODEC_TEST_SEL, n)
#define REG_CODEC_TX_VO2AD_CH_SEL_L         (1 << 15)

// REG_008
#define REG_CODEC_TX_EN_LPPA_L              (1 << 0)
#define REG_CODEC_TX_SW_MODE_L              (1 << 1)
#define DRE_GAIN_SEL_L                      (1 << 2)
#define REG_CODEC_TX_EN_LDAC_ANA            (1 << 3)
#define CFG_TX_TREE_EN_L                    (1 << 4)
#define CFG_TX_CH0_MUTE                     (1 << 5)
#define CFG_TX_CLK_INV                      (1 << 7)
#define CFG_CODEC_DIN_L_RST                 (1 << 8)
#define REG_CODEC_TX_EAR_VCM_L_SHIFT        9
#define REG_CODEC_TX_EAR_VCM_L_MASK         (0x7 << REG_CODEC_TX_EAR_VCM_L_SHIFT)
#define REG_CODEC_TX_EAR_VCM_L(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_VCM_L, n)
#define REG_CODEC_TX_OUTPUT_L_LP_DR         (1 << 14)

// REG_009
#define CODEC_DIN_L_HI_RSTVAL_SHIFT         0
#define CODEC_DIN_L_HI_RSTVAL_MASK          (0xFFFF << CODEC_DIN_L_HI_RSTVAL_SHIFT)
#define CODEC_DIN_L_HI_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_L_HI_RSTVAL, n)

// REG_00A
#define CODEC_DIN_L_LO_RSTVAL_SHIFT         0
#define CODEC_DIN_L_LO_RSTVAL_MASK          (0xFFFF << CODEC_DIN_L_LO_RSTVAL_SHIFT)
#define CODEC_DIN_L_LO_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_L_LO_RSTVAL, n)

// REG_00B
#define REG_CODEC_TX_VREF_RZ_L              (1 << 0)
#define REG_CODEC_TX_OC_PATH_L              (1 << 1)
#define REG_CODEC_TX_OFF_RANGE_X2_L         (1 << 2)
#define REG_CODEC_TX_OUTPUT_LP_POL_L        (1 << 6)
#define REG_CODEC_TX_EAR_GAIN_CHANGE_L      (1 << 10)
#define REG_CODEC_TX_VREFBUF_LP_L_SHIFT     11
#define REG_CODEC_TX_VREFBUF_LP_L_MASK      (0x7 << REG_CODEC_TX_VREFBUF_LP_L_SHIFT)
#define REG_CODEC_TX_VREFBUF_LP_L(n)        BITFIELD_VAL(REG_CODEC_TX_VREFBUF_LP_L, n)

// REG_00C
#define REG_CODEC_TX_EAR_OFF_BITL_1_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITL_1_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_1_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL_1(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL_1, n)

// REG_00D
#define REG_CODEC_TX_EAR_OFF_BITL_2_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITL_2_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_2_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL_2(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL_2, n)

// REG_00E
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1_SHIFT 0
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_1_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L_1, n)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2_SHIFT 5
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_2_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L_2, n)
#define REG_CODEC_TX_RLOAD500_EN_L          (1 << 10)

// REG_00F
#define ANADRE_GAIN_SEL_L                   (1 << 0)
#define ANADRE_DC_SEL_L                     (1 << 1)
#define REG_CODEC_TX_VREFBUF_CSEL_L_SHIFT   2
#define REG_CODEC_TX_VREFBUF_CSEL_L_MASK    (0x7 << REG_CODEC_TX_VREFBUF_CSEL_L_SHIFT)
#define REG_CODEC_TX_VREFBUF_CSEL_L(n)      BITFIELD_VAL(REG_CODEC_TX_VREFBUF_CSEL_L, n)
#define REG_CODEC_DAC_LOWGAIN_L_SHIFT       5
#define REG_CODEC_DAC_LOWGAIN_L_MASK        (0x7 << REG_CODEC_DAC_LOWGAIN_L_SHIFT)
#define REG_CODEC_DAC_LOWGAIN_L(n)          BITFIELD_VAL(REG_CODEC_DAC_LOWGAIN_L, n)
#define REG_CODEC_TX_OCP_SEL_L_SHIFT        8
#define REG_CODEC_TX_OCP_SEL_L_MASK         (0x3 << REG_CODEC_TX_OCP_SEL_L_SHIFT)
#define REG_CODEC_TX_OCP_SEL_L(n)           BITFIELD_VAL(REG_CODEC_TX_OCP_SEL_L, n)
#define REG_CODEC_TX_REG_LP_L_SHIFT         11
#define REG_CODEC_TX_REG_LP_L_MASK          (0x7 << REG_CODEC_TX_REG_LP_L_SHIFT)
#define REG_CODEC_TX_REG_LP_L(n)            BITFIELD_VAL(REG_CODEC_TX_REG_LP_L, n)

// REG_011
#define REG_CODEC_TX_ST2_LP_L_SHIFT         6
#define REG_CODEC_TX_ST2_LP_L_MASK          (0xF << REG_CODEC_TX_ST2_LP_L_SHIFT)
#define REG_CODEC_TX_ST2_LP_L(n)            BITFIELD_VAL(REG_CODEC_TX_ST2_LP_L, n)
#define REG_CODEC_TX_EAR_ST1_LP_L_SHIFT     10
#define REG_CODEC_TX_EAR_ST1_LP_L_MASK      (0xF << REG_CODEC_TX_EAR_ST1_LP_L_SHIFT)
#define REG_CODEC_TX_EAR_ST1_LP_L(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_ST1_LP_L, n)

// REG_012
#define REG_CODEC_TX_EAR_DR_EN_R            (1 << 0)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE  (1 << 1)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_SHIFT   2
#define REG_CODEC_TX_EAR_DRE_GAIN_R_MASK    (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R, n)
#define REG_CODEC_TX_EAR_ENBIAS_R           (1 << 7)
#define REG_CODEC_TX_EAR_LPBIAS_R           (1 << 8)
#define REG_CODEC_TX_EAR_OCEN_R             (1 << 9)
#define REG_CODEC_TX_DAC_VREF_R_SHIFT       10
#define REG_CODEC_TX_DAC_VREF_R_MASK        (0xF << REG_CODEC_TX_DAC_VREF_R_SHIFT)
#define REG_CODEC_TX_DAC_VREF_R(n)          BITFIELD_VAL(REG_CODEC_TX_DAC_VREF_R, n)
#define REG_BYPASS_TX_REGULATOR_R           (1 << 15)

// REG_013
#define REG_CODEC_TX_EAR_COMP1_R_SHIFT      0
#define REG_CODEC_TX_EAR_COMP1_R_MASK       (0x3F << REG_CODEC_TX_EAR_COMP1_R_SHIFT)
#define REG_CODEC_TX_EAR_COMP1_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP1_R, n)
#define REG_CODEC_TX_EAR_COMP2_R_SHIFT      8
#define REG_CODEC_TX_EAR_COMP2_R_MASK       (0xFF << REG_CODEC_TX_EAR_COMP2_R_SHIFT)
#define REG_CODEC_TX_EAR_COMP2_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP2_R, n)

// REG_014
#define REG_CODEC_TX_EAR_LOWGAINR_SHIFT     0
#define REG_CODEC_TX_EAR_LOWGAINR_MASK      (0xF << REG_CODEC_TX_EAR_LOWGAINR_SHIFT)
#define REG_CODEC_TX_EAR_LOWGAINR(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_LOWGAINR, n)
#define REG_CODEC_TX_EAR_RCAL               (1 << 4)
#define REG_OCP_DET_EN_R                    (1 << 5)
#define REG_OCP_DET_R_CLR                   (1 << 6)
#define OCP_DET_R_STATUS                    (1 << 7)
#define REG_TX_REGULATOR_BIT_R_SHIFT        11
#define REG_TX_REGULATOR_BIT_R_MASK         (0xF << REG_TX_REGULATOR_BIT_R_SHIFT)
#define REG_TX_REGULATOR_BIT_R(n)           BITFIELD_VAL(REG_TX_REGULATOR_BIT_R, n)

// REG_015
#define REG_CODEC_TX_EAR_OFF_BITR_TMP_SHIFT 0
#define REG_CODEC_TX_EAR_OFF_BITR_TMP_MASK  (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_TMP_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR_TMP(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR_TMP, n)
#define REG_CODEC_TX_EAR_OFFEN_R            (1 << 14)

// REG_016
#define REG_CODEC_TX_EAR_SOFTSTART_R_SHIFT  0
#define REG_CODEC_TX_EAR_SOFTSTART_R_MASK   (0x3F << REG_CODEC_TX_EAR_SOFTSTART_R_SHIFT)
#define REG_CODEC_TX_EAR_SOFTSTART_R(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_SOFTSTART_R, n)
#define REG_CODEC_TX_EAR_OUTPUTSEL_R_SHIFT  6
#define REG_CODEC_TX_EAR_OUTPUTSEL_R_MASK   (0x7 << REG_CODEC_TX_EAR_OUTPUTSEL_R_SHIFT)
#define REG_CODEC_TX_EAR_OUTPUTSEL_R(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_OUTPUTSEL_R, n)
#define REG_CODEC_TX_EN_RDAC                (1 << 9)
#define REG_CODEC_TX_EAR_DR_ST_R_SHIFT      10
#define REG_CODEC_TX_EAR_DR_ST_R_MASK       (0x3 << REG_CODEC_TX_EAR_DR_ST_R_SHIFT)
#define REG_CODEC_TX_EAR_DR_ST_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_DR_ST_R, n)
#define REG_CODEC_TX_OUTPUT_R_LP_TMP        (1 << 12)
#define REG_CODEC_TX_ENB_RC_R_SHIFT         13
#define REG_CODEC_TX_ENB_RC_R_MASK          (0x3 << REG_CODEC_TX_ENB_RC_R_SHIFT)
#define REG_CODEC_TX_ENB_RC_R(n)            BITFIELD_VAL(REG_CODEC_TX_ENB_RC_R, n)

// REG_017
#define REG_CODEC_TX_EAR_DIS_R_SHIFT        0
#define REG_CODEC_TX_EAR_DIS_R_MASK         (0x3 << REG_CODEC_TX_EAR_DIS_R_SHIFT)
#define REG_CODEC_TX_EAR_DIS_R(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_DIS_R, n)
#define REG_CODEC_TX_EN_RCLK                (1 << 2)
#define REG_CODEC_TX_EN_EARPA_R             (1 << 3)
#define REG_CODEC_TX_EN_S1PA_R              (1 << 4)
#define REG_CODEC_TX_EN_S2PA_R              (1 << 5)
#define REG_CODEC_TX_EN_S3PA_R              (1 << 6)
#define REG_CODEC_TX_EN_S4PA_R              (1 << 7)
#define REG_CODEC_TX_EN_S5PA_R              (1 << 8)
#define REG_PU_TX_REGULATOR_R               (1 << 9)
#define REG_CODEC_DAC_CLK_EDGE_SEL_R        (1 << 10)
#define REG_CODEC_TX_EAR_GAIN_R             (1 << 11)
#define REG_CODEC_TX_VO2AD_CH_SEL_R         (1 << 12)

// REG_018
#define REG_CODEC_TX_EN_LPPA_R              (1 << 0)
#define REG_CODEC_TX_SW_MODE_R              (1 << 1)
#define DRE_GAIN_SEL_R                      (1 << 2)
#define REG_CODEC_TX_EN_RDAC_ANA            (1 << 3)
#define CFG_TX_TREE_EN_R                    (1 << 4)
#define CFG_TX_CH1_MUTE                     (1 << 5)
#define CFG_CODEC_DIN_R_RST                 (1 << 8)
#define REG_CODEC_TX_EAR_VCM_R_SHIFT        9
#define REG_CODEC_TX_EAR_VCM_R_MASK         (0x7 << REG_CODEC_TX_EAR_VCM_R_SHIFT)
#define REG_CODEC_TX_EAR_VCM_R(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_VCM_R, n)
#define REG_CODEC_TX_OUTPUT_R_LP_DR         (1 << 14)

// REG_019
#define CODEC_DIN_R_HI_RSTVAL_SHIFT         0
#define CODEC_DIN_R_HI_RSTVAL_MASK          (0xFFFF << CODEC_DIN_R_HI_RSTVAL_SHIFT)
#define CODEC_DIN_R_HI_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_R_HI_RSTVAL, n)

// REG_01A
#define CODEC_DIN_R_LO_RSTVAL_SHIFT         0
#define CODEC_DIN_R_LO_RSTVAL_MASK          (0xFFFF << CODEC_DIN_R_LO_RSTVAL_SHIFT)
#define CODEC_DIN_R_LO_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_R_LO_RSTVAL, n)

// REG_01B
#define REG_CODEC_TX_EAR_OFF_BITR_1_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITR_1_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_1_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR_1(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR_1, n)
#define REG_CODEC_TX_VREF_RZ_R              (1 << 14)
#define REG_CODEC_TX_OC_PATH_R              (1 << 15)

// REG_01C
#define REG_CODEC_TX_EAR_OFF_BITR_2_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITR_2_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_2_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR_2(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR_2, n)
#define REG_CODEC_TX_OFF_RANGE_X2_R         (1 << 14)
#define REG_CODEC_TX_EAR_GAIN_CHANGE_R      (1 << 15)

// REG_01D
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1_SHIFT 0
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_1_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R_1, n)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2_SHIFT 5
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_2_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R_2, n)
#define REG_CODEC_TX_VREFBUF_LP_R_SHIFT     11
#define REG_CODEC_TX_VREFBUF_LP_R_MASK      (0x7 << REG_CODEC_TX_VREFBUF_LP_R_SHIFT)
#define REG_CODEC_TX_VREFBUF_LP_R(n)        BITFIELD_VAL(REG_CODEC_TX_VREFBUF_LP_R, n)
#define REG_CODEC_TX_RLOAD500_EN_R          (1 << 14)

// REG_01E
#define ANADRE_GAIN_SEL_R                   (1 << 0)
#define ANADRE_DC_SEL_R                     (1 << 1)
#define REG_CODEC_TX_VREFBUF_CSEL_R_SHIFT   2
#define REG_CODEC_TX_VREFBUF_CSEL_R_MASK    (0x7 << REG_CODEC_TX_VREFBUF_CSEL_R_SHIFT)
#define REG_CODEC_TX_VREFBUF_CSEL_R(n)      BITFIELD_VAL(REG_CODEC_TX_VREFBUF_CSEL_R, n)
#define REG_CODEC_DAC_LOWGAIN_R_SHIFT       5
#define REG_CODEC_DAC_LOWGAIN_R_MASK        (0x7 << REG_CODEC_DAC_LOWGAIN_R_SHIFT)
#define REG_CODEC_DAC_LOWGAIN_R(n)          BITFIELD_VAL(REG_CODEC_DAC_LOWGAIN_R, n)
#define REG_CODEC_TX_OCP_SEL_R_SHIFT        8
#define REG_CODEC_TX_OCP_SEL_R_MASK         (0x3 << REG_CODEC_TX_OCP_SEL_R_SHIFT)
#define REG_CODEC_TX_OCP_SEL_R(n)           BITFIELD_VAL(REG_CODEC_TX_OCP_SEL_R, n)
#define REG_CODEC_TX_REG_LP_R_SHIFT         11
#define REG_CODEC_TX_REG_LP_R_MASK          (0x7 << REG_CODEC_TX_REG_LP_R_SHIFT)
#define REG_CODEC_TX_REG_LP_R(n)            BITFIELD_VAL(REG_CODEC_TX_REG_LP_R, n)
#define REG_CODEC_TX_OUTPUT_LP_POL_R        (1 << 15)

// REG_01F
#define REG_CODEC_TX_ST2_LP_R_SHIFT         6
#define REG_CODEC_TX_ST2_LP_R_MASK          (0xF << REG_CODEC_TX_ST2_LP_R_SHIFT)
#define REG_CODEC_TX_ST2_LP_R(n)            BITFIELD_VAL(REG_CODEC_TX_ST2_LP_R, n)
#define REG_CODEC_TX_EAR_ST1_LP_R_SHIFT     10
#define REG_CODEC_TX_EAR_ST1_LP_R_MASK      (0xF << REG_CODEC_TX_EAR_ST1_LP_R_SHIFT)
#define REG_CODEC_TX_EAR_ST1_LP_R(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_ST1_LP_R, n)

// REG_021
#define DAC_FIFO_FLUSH_L                    (1 << 6)
#define DAC_FIFO_DELAY_L_SHIFT              7
#define DAC_FIFO_DELAY_L_MASK               (0x1F << DAC_FIFO_DELAY_L_SHIFT)
#define DAC_FIFO_DELAY_L(n)                 BITFIELD_VAL(DAC_FIFO_DELAY_L, n)
#define DAC_FIFO_OVERFLOW_STATUS_L          (1 << 12)
#define DAC_FIFO_UNDERFLOW_STATUS_L         (1 << 13)

// REG_022
#define DAC_FIFO_FLUSH_R                    (1 << 6)
#define DAC_FIFO_DELAY_R_SHIFT              7
#define DAC_FIFO_DELAY_R_MASK               (0x1F << DAC_FIFO_DELAY_R_SHIFT)
#define DAC_FIFO_DELAY_R(n)                 BITFIELD_VAL(DAC_FIFO_DELAY_R, n)
#define DAC_FIFO_OVERFLOW_STATUS_R          (1 << 12)
#define DAC_FIFO_UNDERFLOW_STATUS_R         (1 << 13)

// REG_030
#define REG_SDM1B_C_SEL_IN                  (1 << 0)
#define REG_SDM1B_CSEL                      (1 << 1)
#define REG_SDM1B_EN                        (1 << 2)
#define REG_SDM1B_GM_SEL                    (1 << 3)
#define REG_SDM1B_IBIT_IN_SHIFT             4
#define REG_SDM1B_IBIT_IN_MASK              (0x3 << REG_SDM1B_IBIT_IN_SHIFT)
#define REG_SDM1B_IBIT_IN(n)                BITFIELD_VAL(REG_SDM1B_IBIT_IN, n)
#define REG_SDM1B_OFFSET_CAL_S_SHIFT        6
#define REG_SDM1B_OFFSET_CAL_S_MASK         (0x1F << REG_SDM1B_OFFSET_CAL_S_SHIFT)
#define REG_SDM1B_OFFSET_CAL_S(n)           BITFIELD_VAL(REG_SDM1B_OFFSET_CAL_S, n)
#define REG_SDM1B_OP_R_SEL_IN               (1 << 11)
#define REG_SDM1B_RSTB                      (1 << 12)
#define REG_SDM1B_VREFBUF_LOWGAIN_SHIFT     13
#define REG_SDM1B_VREFBUF_LOWGAIN_MASK      (0x7 << REG_SDM1B_VREFBUF_LOWGAIN_SHIFT)
#define REG_SDM1B_VREFBUF_LOWGAIN(n)        BITFIELD_VAL(REG_SDM1B_VREFBUF_LOWGAIN, n)

// REG_031
#define REG_SDM1B_VREFBUF_LP_SHIFT          0
#define REG_SDM1B_VREFBUF_LP_MASK           (0x7 << REG_SDM1B_VREFBUF_LP_SHIFT)
#define REG_SDM1B_VREFBUF_LP(n)             BITFIELD_VAL(REG_SDM1B_VREFBUF_LP, n)
#define REG_CLK_SDM1B_GATE_EN               (1 << 3)
#define CFG_SDM1B_CLK_INV                   (1 << 4)
#define REG_SDM1B_SOFT_RESETN               (1 << 5)

// REG_032
#define SDM1B_ENABLE                        (1 << 0)
#define SDM1B_DOWN_SEL_SHIFT                1
#define SDM1B_DOWN_SEL_MASK                 (0x7 << SDM1B_DOWN_SEL_SHIFT)
#define SDM1B_DOWN_SEL(n)                   BITFIELD_VAL(SDM1B_DOWN_SEL, n)
#define SDM1B_HBF1_BYPASS                   (1 << 4)
#define SDM1B_HBF2_BYPASS                   (1 << 5)
#define CFG_SDM1B_OUT_DECIM_SHIFT           6
#define CFG_SDM1B_OUT_DECIM_MASK            (0x7 << CFG_SDM1B_OUT_DECIM_SHIFT)
#define CFG_SDM1B_OUT_DECIM(n)              BITFIELD_VAL(CFG_SDM1B_OUT_DECIM, n)
#define CFG_SDM1B_OUT_PHASE_SHIFT           9
#define CFG_SDM1B_OUT_PHASE_MASK            (0x7 << CFG_SDM1B_OUT_PHASE_SHIFT)
#define CFG_SDM1B_OUT_PHASE(n)              BITFIELD_VAL(CFG_SDM1B_OUT_PHASE, n)

// REG_033
#define SDM1B_HBF2_COEF_01_SHIFT            0
#define SDM1B_HBF2_COEF_01_MASK             (0xFFFF << SDM1B_HBF2_COEF_01_SHIFT)
#define SDM1B_HBF2_COEF_01(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_01, n)

// REG_034
#define SDM1B_HBF2_COEF_02_SHIFT            0
#define SDM1B_HBF2_COEF_02_MASK             (0xFFFF << SDM1B_HBF2_COEF_02_SHIFT)
#define SDM1B_HBF2_COEF_02(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_02, n)

// REG_035
#define SDM1B_HBF2_COEF_03_SHIFT            0
#define SDM1B_HBF2_COEF_03_MASK             (0xFFFF << SDM1B_HBF2_COEF_03_SHIFT)
#define SDM1B_HBF2_COEF_03(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_03, n)

// REG_036
#define SDM1B_HBF2_COEF_04_SHIFT            0
#define SDM1B_HBF2_COEF_04_MASK             (0xFFFF << SDM1B_HBF2_COEF_04_SHIFT)
#define SDM1B_HBF2_COEF_04(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_04, n)

// REG_037
#define SDM1B_HBF2_COEF_05_SHIFT            0
#define SDM1B_HBF2_COEF_05_MASK             (0xFFFF << SDM1B_HBF2_COEF_05_SHIFT)
#define SDM1B_HBF2_COEF_05(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_05, n)

// REG_038
#define SDM1B_HBF2_COEF_06_SHIFT            0
#define SDM1B_HBF2_COEF_06_MASK             (0xFFFF << SDM1B_HBF2_COEF_06_SHIFT)
#define SDM1B_HBF2_COEF_06(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_06, n)

// REG_039
#define SDM1B_HBF2_COEF_07_SHIFT            0
#define SDM1B_HBF2_COEF_07_MASK             (0xFFFF << SDM1B_HBF2_COEF_07_SHIFT)
#define SDM1B_HBF2_COEF_07(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_07, n)

// REG_03A
#define SDM1B_HBF2_COEF_08_SHIFT            0
#define SDM1B_HBF2_COEF_08_MASK             (0xFFFF << SDM1B_HBF2_COEF_08_SHIFT)
#define SDM1B_HBF2_COEF_08(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_08, n)

// REG_03B
#define SDM1B_HBF2_COEF_09_SHIFT            0
#define SDM1B_HBF2_COEF_09_MASK             (0xFFFF << SDM1B_HBF2_COEF_09_SHIFT)
#define SDM1B_HBF2_COEF_09(n)               BITFIELD_VAL(SDM1B_HBF2_COEF_09, n)

// REG_03C
#define DOUT_SDM1B_15_0_SHIFT               0
#define DOUT_SDM1B_15_0_MASK                (0xFFFF << DOUT_SDM1B_15_0_SHIFT)
#define DOUT_SDM1B_15_0(n)                  BITFIELD_VAL(DOUT_SDM1B_15_0, n)

// REG_03D
#define DOUT_SDM1B_19_16_SHIFT              0
#define DOUT_SDM1B_19_16_MASK               (0xF << DOUT_SDM1B_19_16_SHIFT)
#define DOUT_SDM1B_19_16(n)                 BITFIELD_VAL(DOUT_SDM1B_19_16, n)

// REG_03E
#define SDM1B_SINC1_CAS_SHIFT               0
#define SDM1B_SINC1_CAS_MASK                (0x3 << SDM1B_SINC1_CAS_SHIFT)
#define SDM1B_SINC1_CAS(n)                  BITFIELD_VAL(SDM1B_SINC1_CAS, n)
#define SDM1B_SINC2_CAS_SHIFT               2
#define SDM1B_SINC2_CAS_MASK                (0x3 << SDM1B_SINC2_CAS_SHIFT)
#define SDM1B_SINC2_CAS(n)                  BITFIELD_VAL(SDM1B_SINC2_CAS, n)
#define SDM1B_SINC3_CAS_SHIFT               4
#define SDM1B_SINC3_CAS_MASK                (0x3 << SDM1B_SINC3_CAS_SHIFT)
#define SDM1B_SINC3_CAS(n)                  BITFIELD_VAL(SDM1B_SINC3_CAS, n)
#define SDM1B_SINC1_DSR_SHIFT               6
#define SDM1B_SINC1_DSR_MASK                (0x3 << SDM1B_SINC1_DSR_SHIFT)
#define SDM1B_SINC1_DSR(n)                  BITFIELD_VAL(SDM1B_SINC1_DSR, n)
#define SDM1B_SINC2_DSR_SHIFT               8
#define SDM1B_SINC2_DSR_MASK                (0x3 << SDM1B_SINC2_DSR_SHIFT)
#define SDM1B_SINC2_DSR(n)                  BITFIELD_VAL(SDM1B_SINC2_DSR, n)
#define SDM1B_SINC3_DSR                     (1 << 10)

// REG_03F
#define SDM1B_READ_EN                       (1 << 0)

// REG_040
#define REG_OFFSET_BIT_SHIFT                8
#define REG_OFFSET_BIT_MASK                 (0xF << REG_OFFSET_BIT_SHIFT)
#define REG_OFFSET_BIT(n)                   BITFIELD_VAL(REG_OFFSET_BIT, n)

// REG_050
#define REG_SOFT_RESETN_32K                 (1 << 0)

// REG_051
#define REG_CLK_DAC_DIG_GATE_EN             (1 << 2)
#define REG_CLK_DAC_ANA_GATE_EN             (1 << 3)

// REG_081
#define REG_CODEC_CLKMUX_PU_OSC_DR          (1 << 0)
#define REG_CODEC_CLKMUX_PU_OSC             (1 << 1)
#define REG_CODEC_CLKMUX_RSTN_DR            (1 << 2)
#define REG_CODEC_CLKMUX_RSTN               (1 << 3)
#define REG_CODEC_CLKMUX_PU_PLL24M          (1 << 4)
#define REG_CODEC_CLKMUX_PU_LPO48M          (1 << 5)
#define REG_CODEC_CLKMUX_PU_CLK_26M         (1 << 6)
#define REG_CODEC_CLKMUX_PU_I2S_MCLK        (1 << 7)
#define REG_CODEC_CLKMUX_LOWF_IN            (1 << 8)
#define REG_CODEC_CLKMUX_CKSEL_4ANA_SHIFT   9
#define REG_CODEC_CLKMUX_CKSEL_4ANA_MASK    (0x7 << REG_CODEC_CLKMUX_CKSEL_4ANA_SHIFT)
#define REG_CODEC_CLKMUX_CKSEL_4ANA(n)      BITFIELD_VAL(REG_CODEC_CLKMUX_CKSEL_4ANA, n)
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU_SHIFT 12
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU_MASK  (0x7 << REG_CODEC_CLKMUX_CKSEL_4IOPMU_SHIFT)
#define REG_CODEC_CLKMUX_CKSEL_4IOPMU(n)    BITFIELD_VAL(REG_CODEC_CLKMUX_CKSEL_4IOPMU, n)

// REG_082
#define REG_CODEC_CLKMUX_EN_CLKADC          (1 << 0)
#define REG_CODEC_CLKMUX_EN_CLKDAC          (1 << 1)
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU_SHIFT 2
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU_MASK  (0x3 << REG_CODEC_CLKMUX_PU_CK_4IOPMU_SHIFT)
#define REG_CODEC_CLKMUX_PU_CK_4IOPMU(n)    BITFIELD_VAL(REG_CODEC_CLKMUX_PU_CK_4IOPMU, n)
#define REG_CODEC_CLKMUX_CLK_26M_DIV_SHIFT  4
#define REG_CODEC_CLKMUX_CLK_26M_DIV_MASK   (0x3 << REG_CODEC_CLKMUX_CLK_26M_DIV_SHIFT)
#define REG_CODEC_CLKMUX_CLK_26M_DIV(n)     BITFIELD_VAL(REG_CODEC_CLKMUX_CLK_26M_DIV, n)

// REG_083
#define REG_IO_CODEC_BUFFER_CLK_26M_TX_EN_1 (1 << 0)
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_SHIFT 1
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_MASK (0xF << REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1_SHIFT)
#define REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1(n) BITFIELD_VAL(REG_IO_CODEC_BUFFER_CLK_26M_DRV_SEL_1, n)

// REG_084
#define REG_CODEC_VCM_EN_LPF                (1 << 12)
#define REG_CODEC_VCM_BIAS_LOWV             (1 << 13)
#define REG_CODEC_VCM_BIAS_LOWV_LP          (1 << 14)
#define REG_CODEC_VCM_PULL_DOWN             (1 << 15)

// REG_085
#define REG_CODEC_VCM_IBSEL_LP_SHIFT        0
#define REG_CODEC_VCM_IBSEL_LP_MASK         (0xF << REG_CODEC_VCM_IBSEL_LP_SHIFT)
#define REG_CODEC_VCM_IBSEL_LP(n)           BITFIELD_VAL(REG_CODEC_VCM_IBSEL_LP, n)
#define REG_CODEC_VCM_IBSEL_TX_LP_SHIFT     4
#define REG_CODEC_VCM_IBSEL_TX_LP_MASK      (0xF << REG_CODEC_VCM_IBSEL_TX_LP_SHIFT)
#define REG_CODEC_VCM_IBSEL_TX_LP(n)        BITFIELD_VAL(REG_CODEC_VCM_IBSEL_TX_LP, n)
#define REG_CODEC_VCM_BIAS_IBSEL_SHIFT      8
#define REG_CODEC_VCM_BIAS_IBSEL_MASK       (0xF << REG_CODEC_VCM_BIAS_IBSEL_SHIFT)
#define REG_CODEC_VCM_BIAS_IBSEL(n)         BITFIELD_VAL(REG_CODEC_VCM_BIAS_IBSEL, n)
#define REG_CODEC_VCM_BIAS_IBSEL_TX_SHIFT   12
#define REG_CODEC_VCM_BIAS_IBSEL_TX_MASK    (0xF << REG_CODEC_VCM_BIAS_IBSEL_TX_SHIFT)
#define REG_CODEC_VCM_BIAS_IBSEL_TX(n)      BITFIELD_VAL(REG_CODEC_VCM_BIAS_IBSEL_TX, n)

// REG_086
#define REG_CODEC_VCM_LOW_VCM_SHIFT         0
#define REG_CODEC_VCM_LOW_VCM_MASK          (0xF << REG_CODEC_VCM_LOW_VCM_SHIFT)
#define REG_CODEC_VCM_LOW_VCM(n)            BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM, n)
#define REG_CODEC_VCM_LOW_VCM_LPF_SHIFT     4
#define REG_CODEC_VCM_LOW_VCM_LPF_MASK      (0xF << REG_CODEC_VCM_LOW_VCM_LPF_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LPF(n)        BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LPF, n)
#define REG_CODEC_VCM_LOW_VCM_LP_SHIFT      8
#define REG_CODEC_VCM_LOW_VCM_LP_MASK       (0xF << REG_CODEC_VCM_LOW_VCM_LP_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LP(n)         BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LP, n)
#define REG_CODEC_VCM_EN_BIAS               (1 << 12)
#define REG_CODEC_VCM_EN_BIAS_LP            (1 << 13)
#define REG_CODEC_VCM_LP_VCM                (1 << 14)
#define REG_CODEC_VCM_EN_VCM                (1 << 15)

// REG_087
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)

// REG_088
#define REG_CLK_OSC_FLL_REF_EN              (1 << 0)
#define REG_CLK_OSC_FLL_REF_DIV_SHIFT       1
#define REG_CLK_OSC_FLL_REF_DIV_MASK        (0xFF << REG_CLK_OSC_FLL_REF_DIV_SHIFT)
#define REG_CLK_OSC_FLL_REF_DIV(n)          BITFIELD_VAL(REG_CLK_OSC_FLL_REF_DIV, n)
#define REG_REF_FLL_CLK_SEL                 (1 << 9)
#define REG_FLL_CLK_CALIB_6M_DIG_EN         (1 << 10)
#define REG_SOFT_RESETN_FLL                 (1 << 11)

// REG_089
#define REG_CLK_OSC_RC_HIGH_REF_EN          (1 << 0)
#define REG_CLK_OSC_RC_HIGH_REF_DIV_SHIFT   1
#define REG_CLK_OSC_RC_HIGH_REF_DIV_MASK    (0xFF << REG_CLK_OSC_RC_HIGH_REF_DIV_SHIFT)
#define REG_CLK_OSC_RC_HIGH_REF_DIV(n)      BITFIELD_VAL(REG_CLK_OSC_RC_HIGH_REF_DIV, n)
#define REG_REF_RC_CLK_HIGH_SEL             (1 << 9)
#define REG_RCOSC_CLK_ADC_DIG_EN            (1 << 10)
#define REG_SOFT_RESETN_RCOSC_HIGH          (1 << 11)

// REG_08A
#define REG_CLK_OSC_RC_LOW_REF_EN           (1 << 0)
#define REG_CLK_OSC_RC_LOW_REF_DIV_SHIFT    1
#define REG_CLK_OSC_RC_LOW_REF_DIV_MASK     (0xFF << REG_CLK_OSC_RC_LOW_REF_DIV_SHIFT)
#define REG_CLK_OSC_RC_LOW_REF_DIV(n)       BITFIELD_VAL(REG_CLK_OSC_RC_LOW_REF_DIV, n)
#define REG_REF_RC_CLK_LOW_SEL              (1 << 9)
#define REG_RCOSC_CLK_ADC_DIG_LOW_EN        (1 << 10)
#define REG_SOFT_RESETN_RCOSC_LOW           (1 << 11)

// REG_08B
#define REG_POWER_TIMER1_SHIFT              0
#define REG_POWER_TIMER1_MASK               (0x3F << REG_POWER_TIMER1_SHIFT)
#define REG_POWER_TIMER1(n)                 BITFIELD_VAL(REG_POWER_TIMER1, n)
#define REG_POWER_TIMER2_SHIFT              6
#define REG_POWER_TIMER2_MASK               (0x3F << REG_POWER_TIMER2_SHIFT)
#define REG_POWER_TIMER2(n)                 BITFIELD_VAL(REG_POWER_TIMER2, n)
#define REG_POWERUP                         (1 << 12)
#define REG_ISO_EN_ANA2CORE_DR              (1 << 14)
#define REG_ISO_EN_ANA2CORE                 (1 << 15)

// REG_08C
#define REG_POWER_TIMER3_SHIFT              0
#define REG_POWER_TIMER3_MASK               (0x3F << REG_POWER_TIMER3_SHIFT)
#define REG_POWER_TIMER3(n)                 BITFIELD_VAL(REG_POWER_TIMER3, n)
#define REG_POWER_TIMER4_SHIFT              6
#define REG_POWER_TIMER4_MASK               (0x3F << REG_POWER_TIMER4_SHIFT)
#define REG_POWER_TIMER4(n)                 BITFIELD_VAL(REG_POWER_TIMER4, n)
#define REG_ISO_EN_DR                       (1 << 12)
#define REG_PSW_EN_DR                       (1 << 13)
#define REG_ISO_EN                          (1 << 14)
#define REG_PSW_EN                          (1 << 15)

// REG_08D
#define REG_POWER_TIMER5_SHIFT              0
#define REG_POWER_TIMER5_MASK               (0x3F << REG_POWER_TIMER5_SHIFT)
#define REG_POWER_TIMER5(n)                 BITFIELD_VAL(REG_POWER_TIMER5, n)
#define REG_POWER_TIMER6_SHIFT              6
#define REG_POWER_TIMER6_MASK               (0x3F << REG_POWER_TIMER6_SHIFT)
#define REG_POWER_TIMER6(n)                 BITFIELD_VAL(REG_POWER_TIMER6, n)
#define REG_RESET_ASSERT_DR                 (1 << 12)
#define REG_RESET_ASSERT                    (1 << 13)
#define REG_ISO_EN_ANA_INF_DR               (1 << 14)
#define REG_ISO_EN_ANA_INF                  (1 << 15)

// REG_08E
#define REG_PU_ANA_MASK                     (1 << 6)
#define POWER_STATE_SHIFT                   8
#define POWER_STATE_MASK                    (0x7 << POWER_STATE_SHIFT)
#define POWER_STATE(n)                      BITFIELD_VAL(POWER_STATE, n)

// REG_08F
#define CFG_POL_CLK_OSC_ALN                 (1 << 0)
#define REG_CODEC_DIV_EN                    (1 << 1)
#define REG_CODEC_DIV_MODE                  (1 << 2)

// REG_090
#define REG_CLK_SAR_RC_SEL                  (1 << 6)
#define REG_CLK_SAR_OSC_EN                  (1 << 7)
#define REG_CLK_6M_CODEC_SAR_EN             (1 << 8)
#define REG_CLK_6M_SAR_CODEC_SEL            (1 << 9)
#define REG_SOFT_RESETN_SAR                 (1 << 10)
#define REG_CLK_SARADC_ANA_SEL              (1 << 11)
#define REG_CLK_SARADC_POL                  (1 << 12)
#define REG_CLK_SAR_CTRL_INV                (1 << 13)
#define REG_CLK_SAR_RC_EN                   (1 << 14)

// REG_091
#define RESERVED_ANA_15_0_SHIFT             0
#define RESERVED_ANA_15_0_MASK              (0xFFFF << RESERVED_ANA_15_0_SHIFT)
#define RESERVED_ANA_15_0(n)                BITFIELD_VAL(RESERVED_ANA_15_0, n)

// REG_092
#define RESERVED_ANA_31_16_SHIFT            0
#define RESERVED_ANA_31_16_MASK             (0xFFFF << RESERVED_ANA_31_16_SHIFT)
#define RESERVED_ANA_31_16(n)               BITFIELD_VAL(RESERVED_ANA_31_16, n)

// REG_093
#define RESERVED_ANA_39_32_SHIFT            0
#define RESERVED_ANA_39_32_MASK             (0xFF << RESERVED_ANA_39_32_SHIFT)
#define RESERVED_ANA_39_32(n)               BITFIELD_VAL(RESERVED_ANA_39_32, n)

// REG_095
#define RESERVED_ANA_LV_SHIFT               0
#define RESERVED_ANA_LV_MASK                (0x3FF << RESERVED_ANA_LV_SHIFT)
#define RESERVED_ANA_LV(n)                  BITFIELD_VAL(RESERVED_ANA_LV, n)

// REG_096
#define RESERVED_DIG_AON_SHIFT              0
#define RESERVED_DIG_AON_MASK               (0xFFFF << RESERVED_DIG_AON_SHIFT)
#define RESERVED_DIG_AON(n)                 BITFIELD_VAL(RESERVED_DIG_AON, n)

// REG_097
#define I_DIGCORE_RESERVED_SHIFT            0
#define I_DIGCORE_RESERVED_MASK             (0xF << I_DIGCORE_RESERVED_SHIFT)
#define I_DIGCORE_RESERVED(n)               BITFIELD_VAL(I_DIGCORE_RESERVED, n)
#define O_DIGCORE_RESERVED_SHIFT            4
#define O_DIGCORE_RESERVED_MASK             (0xF << O_DIGCORE_RESERVED_SHIFT)
#define O_DIGCORE_RESERVED(n)               BITFIELD_VAL(O_DIGCORE_RESERVED, n)

// REG_0A0
#define REG_RC_OSC_EN_BG_RC_CLK             (1 << 12)
#define REG_RC_OSC_RC_OSC_CLK_AGPIO_TEST_SEL (1 << 13)

// REG_0A1
#define REG_RC_OSC_BYPASS_COUNTER_RC_CLK_LOW (1 << 0)
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_LOW_SHIFT 1
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_LOW_MASK (0x7 << REG_RC_OSC_COUNTER_SEL_RC_CLK_LOW_SHIFT)
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_LOW(n) BITFIELD_VAL(REG_RC_OSC_COUNTER_SEL_RC_CLK_LOW, n)
#define REG_RC_OSC_EN_AGPIO_TEST_RC_CLK_LOW (1 << 4)
#define REG_RC_OSC_EN_BG_RC_CLK_LOW         (1 << 5)
#define REG_RC_OSC_EN_DLATCH_RC_CLK_LOW     (1 << 6)
#define REG_RC_OSC_OSC_FR_RC_CLK_LOW_SHIFT  7
#define REG_RC_OSC_OSC_FR_RC_CLK_LOW_MASK   (0x7 << REG_RC_OSC_OSC_FR_RC_CLK_LOW_SHIFT)
#define REG_RC_OSC_OSC_FR_RC_CLK_LOW(n)     BITFIELD_VAL(REG_RC_OSC_OSC_FR_RC_CLK_LOW, n)
#define REG_RC_OSC_PWR_BIT_RC_CLK_LOW_SHIFT 10
#define REG_RC_OSC_PWR_BIT_RC_CLK_LOW_MASK  (0x7 << REG_RC_OSC_PWR_BIT_RC_CLK_LOW_SHIFT)
#define REG_RC_OSC_PWR_BIT_RC_CLK_LOW(n)    BITFIELD_VAL(REG_RC_OSC_PWR_BIT_RC_CLK_LOW, n)
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_LOW_SHIFT 13
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_LOW_MASK (0x7 << REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_LOW_SHIFT)
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_LOW(n) BITFIELD_VAL(REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_LOW, n)

// REG_0A2
#define REG_RC_OSC_EN_ADC_DIG_RC_CLK_LOW    (1 << 0)
#define REG_RC_OSC_EN_CORE_DIG_RC_CLK_LOW   (1 << 1)
#define REG_RC_OSC_EN_PMU_DIG_RC_CLK_LOW    (1 << 3)
#define REG_RC_OSC_LDO_VCM_SEL_RC_CLK_LOW   (1 << 4)
#define REG_RC_OSC_PU_LDO_RC_CLK_LOW_DR     (1 << 5)
#define REG_RC_OSC_PU_LDO_RC_CLK_LOW_REG    (1 << 6)
#define REG_RC_OSC_EN_OSC_RC_CLK_LOW_DR     (1 << 8)
#define REG_RC_OSC_EN_OSC_RC_CLK_LOW_REG    (1 << 9)
#define REG_RC_CLK_LOW_CALIB_EN             (1 << 11)
#define REG_RC_CLK_LOW_CALIB_POLAR_SEL      (1 << 12)
#define REG_RC_CLK_LOW_CALIB_MODE_SHIFT     13
#define REG_RC_CLK_LOW_CALIB_MODE_MASK      (0x3 << REG_RC_CLK_LOW_CALIB_MODE_SHIFT)
#define REG_RC_CLK_LOW_CALIB_MODE(n)        BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_MODE, n)
#define REG_RC_CLK_LOW_CALIB_PU_RC_MASK     (1 << 15)

// REG_0A3
#define REG_RC_CLK_LOW_CALIB_SLOW_CNT_SHIFT 10
#define REG_RC_CLK_LOW_CALIB_SLOW_CNT_MASK  (0x3F << REG_RC_CLK_LOW_CALIB_SLOW_CNT_SHIFT)
#define REG_RC_CLK_LOW_CALIB_SLOW_CNT(n)    BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_SLOW_CNT, n)

// REG_0A4
#define REG_RC_CLK_LOW_CALIB_GOAL_CNT_15_0_SHIFT 0
#define REG_RC_CLK_LOW_CALIB_GOAL_CNT_15_0_MASK (0xFFFF << REG_RC_CLK_LOW_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_RC_CLK_LOW_CALIB_GOAL_CNT_15_0(n) BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_GOAL_CNT_15_0, n)

// REG_0A5
#define REG_RC_CLK_LOW_CALIB_GOAL_CNT_16    (1 << 0)
#define REG_RC_CLK_LOW_CALIB_REF_CNT_SHIFT  1
#define REG_RC_CLK_LOW_CALIB_REF_CNT_MASK   (0x3FF << REG_RC_CLK_LOW_CALIB_REF_CNT_SHIFT)
#define REG_RC_CLK_LOW_CALIB_REF_CNT(n)     BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_REF_CNT, n)
#define REG_RC_CLK_LOW_CALIB_SLOW_FINE_MASK (1 << 11)
#define REG_RC_CLK_LOW_CALIB_THRE_DONE_EN   (1 << 12)
#define REG_RC_CLK_LOW_CALIB_INIT_SEL       (1 << 13)

// REG_0A6
#define REG_RC_CLK_LOW_CALIB_FTRIM_SHIFT    0
#define REG_RC_CLK_LOW_CALIB_FTRIM_MASK     (0x3F << REG_RC_CLK_LOW_CALIB_FTRIM_SHIFT)
#define REG_RC_CLK_LOW_CALIB_FTRIM(n)       BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_FTRIM, n)
#define REG_RC_CLK_LOW_CALIB_FTRIM_DR       (1 << 6)
#define REG_RC_CLK_LOW_CALIB_FTRIM_FINE_SHIFT 7
#define REG_RC_CLK_LOW_CALIB_FTRIM_FINE_MASK (0x1F << REG_RC_CLK_LOW_CALIB_FTRIM_FINE_SHIFT)
#define REG_RC_CLK_LOW_CALIB_FTRIM_FINE(n)  BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_FTRIM_FINE, n)
#define REG_RC_CLK_LOW_CALIB_FTRIM_FINE_DR  (1 << 12)
#define REG_RC_CLK_LOW_CALIB_DONE_INTR_EN   (1 << 13)
#define REG_RC_CLK_LOW_CALIB_DONE_INTR_MASK (1 << 14)
#define REG_RC_CLK_LOW_CALIB_DONE_INTR_CLR  (1 << 15)

// REG_0A7
#define RC_CLK_LOW_CALIB_GOAL_CNT_15_0_SHIFT 0
#define RC_CLK_LOW_CALIB_GOAL_CNT_15_0_MASK (0xFFFF << RC_CLK_LOW_CALIB_GOAL_CNT_15_0_SHIFT)
#define RC_CLK_LOW_CALIB_GOAL_CNT_15_0(n)   BITFIELD_VAL(RC_CLK_LOW_CALIB_GOAL_CNT_15_0, n)

// REG_0A8
#define RC_CLK_LOW_CALIB_FTRIM_FINE_SHIFT   0
#define RC_CLK_LOW_CALIB_FTRIM_FINE_MASK    (0x1F << RC_CLK_LOW_CALIB_FTRIM_FINE_SHIFT)
#define RC_CLK_LOW_CALIB_FTRIM_FINE(n)      BITFIELD_VAL(RC_CLK_LOW_CALIB_FTRIM_FINE, n)
#define RC_CLK_LOW_CALIB_FTRIM_SHIFT        5
#define RC_CLK_LOW_CALIB_FTRIM_MASK         (0x3F << RC_CLK_LOW_CALIB_FTRIM_SHIFT)
#define RC_CLK_LOW_CALIB_FTRIM(n)           BITFIELD_VAL(RC_CLK_LOW_CALIB_FTRIM, n)
#define RC_CLK_LOW_CALIB_STATE_SHIFT        11
#define RC_CLK_LOW_CALIB_STATE_MASK         (0x3 << RC_CLK_LOW_CALIB_STATE_SHIFT)
#define RC_CLK_LOW_CALIB_STATE(n)           BITFIELD_VAL(RC_CLK_LOW_CALIB_STATE, n)
#define RC_CLK_LOW_CALIB_DONE_RAW_INTR      (1 << 13)
#define RC_CLK_LOW_CALIB_DONE_INTR          (1 << 14)
#define RC_CLK_LOW_CALIB_GOAL_CNT_16        (1 << 15)

// REG_0A9
#define REG_RC_CLK_LOW_CALIB_THRE_DONE_SHIFT 0
#define REG_RC_CLK_LOW_CALIB_THRE_DONE_MASK (0xFF << REG_RC_CLK_LOW_CALIB_THRE_DONE_SHIFT)
#define REG_RC_CLK_LOW_CALIB_THRE_DONE(n)   BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_THRE_DONE, n)

// REG_0AA
#define REG_RC_CLK_LOW_CALIB_RE_MODE        (1 << 0)
#define REG_RC_CLK_LOW_CALIB_32K_TIME_SHIFT 1
#define REG_RC_CLK_LOW_CALIB_32K_TIME_MASK  (0x7FFF << REG_RC_CLK_LOW_CALIB_32K_TIME_SHIFT)
#define REG_RC_CLK_LOW_CALIB_32K_TIME(n)    BITFIELD_VAL(REG_RC_CLK_LOW_CALIB_32K_TIME, n)

// REG_0AB
#define PU_RC_CLK_LOW_32K_CALIB_STOP_CLR    (1 << 0)
#define RC_CLK_LOW_CALIB_FTRIM_BUF_SHIFT    1
#define RC_CLK_LOW_CALIB_FTRIM_BUF_MASK     (0x3F << RC_CLK_LOW_CALIB_FTRIM_BUF_SHIFT)
#define RC_CLK_LOW_CALIB_FTRIM_BUF(n)       BITFIELD_VAL(RC_CLK_LOW_CALIB_FTRIM_BUF, n)
#define RC_CLK_LOW_CALIB_FTRIM_FINE_BUF_SHIFT 7
#define RC_CLK_LOW_CALIB_FTRIM_FINE_BUF_MASK (0x1F << RC_CLK_LOW_CALIB_FTRIM_FINE_BUF_SHIFT)
#define RC_CLK_LOW_CALIB_FTRIM_FINE_BUF(n)  BITFIELD_VAL(RC_CLK_LOW_CALIB_FTRIM_FINE_BUF, n)
#define RC_CLK_LOW_CALIB_32K_STATE_SHIFT    12
#define RC_CLK_LOW_CALIB_32K_STATE_MASK     (0x3 << RC_CLK_LOW_CALIB_32K_STATE_SHIFT)
#define RC_CLK_LOW_CALIB_32K_STATE(n)       BITFIELD_VAL(RC_CLK_LOW_CALIB_32K_STATE, n)

// REG_0AC
#define RC_32K_CALIB_DR_CLK_LOW             (1 << 0)
#define REG_RC_32K_CALIB_CLK_LOW            (1 << 1)
#define REG_32K_CALIB_BEGIN_DELAY_CLK_LOW_SHIFT 2
#define REG_32K_CALIB_BEGIN_DELAY_CLK_LOW_MASK (0xF << REG_32K_CALIB_BEGIN_DELAY_CLK_LOW_SHIFT)
#define REG_32K_CALIB_BEGIN_DELAY_CLK_LOW(n) BITFIELD_VAL(REG_32K_CALIB_BEGIN_DELAY_CLK_LOW, n)
#define REG_RC_CLK_LOW_CALIB_PU_RC_STOP_DR  (1 << 14)
#define REG_RC_CLK_LOW_CALIB_PU_RC_STOP     (1 << 15)

// REG_0AD
#define BT_PU_OSC_CLK_LOW_MASK              (1 << 0)
#define REG_PU_RC_LOW_SEL                   (1 << 1)

// REG_0B0
#define REG_RC_OSC_BYPASS_COUNTER_RC_CLK_HIGH (1 << 0)
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_HIGH_SHIFT 1
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_COUNTER_SEL_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_COUNTER_SEL_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_COUNTER_SEL_RC_CLK_HIGH, n)
#define REG_RC_OSC_EN_AGPIO_TEST_RC_CLK_HIGH (1 << 4)
#define REG_RC_OSC_EN_DLATCH_RC_CLK_HIGH    (1 << 7)
#define REG_RC_OSC_OSC_FR_RC_CLK_HIGH_SHIFT 8
#define REG_RC_OSC_OSC_FR_RC_CLK_HIGH_MASK  (0x7 << REG_RC_OSC_OSC_FR_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_OSC_FR_RC_CLK_HIGH(n)    BITFIELD_VAL(REG_RC_OSC_OSC_FR_RC_CLK_HIGH, n)
#define REG_RC_OSC_PWR_BIT_RC_CLK_HIGH_SHIFT 11
#define REG_RC_OSC_PWR_BIT_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_PWR_BIT_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_PWR_BIT_RC_CLK_HIGH(n)   BITFIELD_VAL(REG_RC_OSC_PWR_BIT_RC_CLK_HIGH, n)

// REG_0B1
#define REG_RC_OSC_EN_48M_ADC_DIG_RC_CLK_HIGH (1 << 0)
#define REG_RC_OSC_EN_48M_DIG_TO_MUX_RC_CLK_HIGH (1 << 1)
#define REG_RC_OSC_EN_BG_RC_CLK_HIGH        (1 << 3)
#define REG_RC_OSC_LDO_PWR_BIT_RC_CLK_HIGH  (1 << 7)
#define REG_RC_OSC_LDO_VCM_SEL_RC_CLK_HIGH  (1 << 8)
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH_SHIFT 10
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_LDO_VOUT_SEL_RC_CLK_HIGH, n)
#define REG_RC_OSC_LDO_R_SEL_RC_CLK_HIGH_SHIFT 13
#define REG_RC_OSC_LDO_R_SEL_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_LDO_R_SEL_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_LDO_R_SEL_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_LDO_R_SEL_RC_CLK_HIGH, n)

// REG_0B2
#define REG_RC_OSC_LDO_LOWV_RC_CLK_HIGH_SHIFT 0
#define REG_RC_OSC_LDO_LOWV_RC_CLK_HIGH_MASK (0x3 << REG_RC_OSC_LDO_LOWV_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_LDO_LOWV_RC_CLK_HIGH(n)  BITFIELD_VAL(REG_RC_OSC_LDO_LOWV_RC_CLK_HIGH, n)
#define REG_RC_OSC_LDO_LOWV_LOAD_RC_CLK_HIGH_SHIFT 2
#define REG_RC_OSC_LDO_LOWV_LOAD_RC_CLK_HIGH_MASK (0x3 << REG_RC_OSC_LDO_LOWV_LOAD_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_LDO_LOWV_LOAD_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_LDO_LOWV_LOAD_RC_CLK_HIGH, n)
#define REG_RC_OSC_LDO_IBIT_RC_CLK_HIGH_SHIFT 4
#define REG_RC_OSC_LDO_IBIT_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_LDO_IBIT_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_LDO_IBIT_RC_CLK_HIGH(n)  BITFIELD_VAL(REG_RC_OSC_LDO_IBIT_RC_CLK_HIGH, n)
#define REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH_SHIFT 7
#define REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH_MASK (0x7 << REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_FTRIM_ADJ_RC_CLK_HIGH, n)
#define REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH_SHIFT 10
#define REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH_MASK (0x3 << REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH(n)  BITFIELD_VAL(REG_RC_OSC_FREQ_DIV_RC_CLK_HIGH, n)
#define REG_RC_OSC_EN_24M_DIG_RC_CLK_HIGH_SHIFT 12
#define REG_RC_OSC_EN_24M_DIG_RC_CLK_HIGH_MASK (0x3 << REG_RC_OSC_EN_24M_DIG_RC_CLK_HIGH_SHIFT)
#define REG_RC_OSC_EN_24M_DIG_RC_CLK_HIGH(n) BITFIELD_VAL(REG_RC_OSC_EN_24M_DIG_RC_CLK_HIGH, n)

// REG_0B3
#define REG_RC_OSC_EN_CORE_DIG_RC_CLK_HIGH  (1 << 3)
#define REG_RC_OSC_PU_LDO_RC_CLK_HIGH_DR    (1 << 7)
#define REG_RC_OSC_PU_LDO_RC_CLK_HIGH_REG   (1 << 8)
#define REG_RC_OSC_EN_OSC_RC_CLK_HIGH_DR    (1 << 10)
#define REG_RC_OSC_EN_OSC_RC_CLK_HIGH_REG   (1 << 11)

// REG_0B4
#define REG_RC_CLK_HIGH_CALIB_EN            (1 << 0)
#define REG_RC_CLK_HIGH_CALIB_POLAR_SEL     (1 << 1)
#define REG_RC_CLK_HIGH_CALIB_MODE_SHIFT    2
#define REG_RC_CLK_HIGH_CALIB_MODE_MASK     (0x3 << REG_RC_CLK_HIGH_CALIB_MODE_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_MODE(n)       BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_MODE, n)
#define REG_RC_CLK_HIGH_CALIB_PU_RC_MASK    (1 << 4)
#define REG_RC_CLK_HIGH_CALIB_SLOW_CNT_SHIFT 10
#define REG_RC_CLK_HIGH_CALIB_SLOW_CNT_MASK (0x3F << REG_RC_CLK_HIGH_CALIB_SLOW_CNT_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_SLOW_CNT(n)   BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_SLOW_CNT, n)

// REG_0B5
#define REG_RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_SHIFT 0
#define REG_RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_MASK (0xFFFF << REG_RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_GOAL_CNT_15_0(n) BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_GOAL_CNT_15_0, n)

// REG_0B6
#define REG_RC_CLK_HIGH_CALIB_GOAL_CNT_16   (1 << 0)
#define REG_RC_CLK_HIGH_CALIB_REF_CNT_SHIFT 1
#define REG_RC_CLK_HIGH_CALIB_REF_CNT_MASK  (0x3FF << REG_RC_CLK_HIGH_CALIB_REF_CNT_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_REF_CNT(n)    BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_REF_CNT, n)
#define REG_RC_CLK_HIGH_CALIB_SLOW_FINE_MASK (1 << 11)
#define REG_RC_CLK_HIGH_CALIB_THRE_DONE_EN  (1 << 12)
#define REG_RC_CLK_HIGH_CALIB_INIT_SEL      (1 << 13)

// REG_0B7
#define REG_RC_CLK_HIGH_CALIB_FTRIM_SHIFT   0
#define REG_RC_CLK_HIGH_CALIB_FTRIM_MASK    (0x1F << REG_RC_CLK_HIGH_CALIB_FTRIM_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_FTRIM(n)      BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_FTRIM, n)
#define REG_RC_CLK_HIGH_CALIB_FTRIM_DR      (1 << 5)
#define REG_RC_CLK_HIGH_CALIB_FTRIM_FINE_SHIFT 6
#define REG_RC_CLK_HIGH_CALIB_FTRIM_FINE_MASK (0x3F << REG_RC_CLK_HIGH_CALIB_FTRIM_FINE_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_FTRIM_FINE(n) BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_FTRIM_FINE, n)
#define REG_RC_CLK_HIGH_CALIB_FTRIM_FINE_DR (1 << 12)
#define REG_RC_CLK_HIGH_CALIB_DONE_INTR_EN  (1 << 13)
#define REG_RC_CLK_HIGH_CALIB_DONE_INTR_MASK (1 << 14)
#define REG_RC_CLK_HIGH_CALIB_DONE_INTR_CLR (1 << 15)

// REG_0B8
#define RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_SHIFT 0
#define RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_MASK (0xFFFF << RC_CLK_HIGH_CALIB_GOAL_CNT_15_0_SHIFT)
#define RC_CLK_HIGH_CALIB_GOAL_CNT_15_0(n)  BITFIELD_VAL(RC_CLK_HIGH_CALIB_GOAL_CNT_15_0, n)

// REG_0B9
#define RC_CLK_HIGH_CALIB_FTRIM_FINE_SHIFT  0
#define RC_CLK_HIGH_CALIB_FTRIM_FINE_MASK   (0x3F << RC_CLK_HIGH_CALIB_FTRIM_FINE_SHIFT)
#define RC_CLK_HIGH_CALIB_FTRIM_FINE(n)     BITFIELD_VAL(RC_CLK_HIGH_CALIB_FTRIM_FINE, n)
#define RC_CLK_HIGH_CALIB_FTRIM_SHIFT       6
#define RC_CLK_HIGH_CALIB_FTRIM_MASK        (0x1F << RC_CLK_HIGH_CALIB_FTRIM_SHIFT)
#define RC_CLK_HIGH_CALIB_FTRIM(n)          BITFIELD_VAL(RC_CLK_HIGH_CALIB_FTRIM, n)
#define RC_CLK_HIGH_CALIB_STATE_SHIFT       11
#define RC_CLK_HIGH_CALIB_STATE_MASK        (0x3 << RC_CLK_HIGH_CALIB_STATE_SHIFT)
#define RC_CLK_HIGH_CALIB_STATE(n)          BITFIELD_VAL(RC_CLK_HIGH_CALIB_STATE, n)
#define RC_CLK_HIGH_CALIB_DONE_RAW_INTR     (1 << 13)
#define RC_CLK_HIGH_CALIB_DONE_INTR         (1 << 14)
#define RC_CLK_HIGH_CALIB_GOAL_CNT_16       (1 << 15)

// REG_0BA
#define REG_RC_CLK_HIGH_CALIB_THRE_DONE_SHIFT 0
#define REG_RC_CLK_HIGH_CALIB_THRE_DONE_MASK (0xFF << REG_RC_CLK_HIGH_CALIB_THRE_DONE_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_THRE_DONE(n)  BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_THRE_DONE, n)

// REG_0BB
#define REG_RC_CLK_HIGH_CALIB_RE_MODE       (1 << 0)
#define REG_RC_CLK_HIGH_CALIB_32K_TIME_SHIFT 1
#define REG_RC_CLK_HIGH_CALIB_32K_TIME_MASK (0x7FFF << REG_RC_CLK_HIGH_CALIB_32K_TIME_SHIFT)
#define REG_RC_CLK_HIGH_CALIB_32K_TIME(n)   BITFIELD_VAL(REG_RC_CLK_HIGH_CALIB_32K_TIME, n)

// REG_0BC
#define PU_RC_CLK_HIGH_32K_CALIB_STOP_CLR   (1 << 0)
#define RC_CLK_HIGH_CALIB_FTRIM_BUF_SHIFT   1
#define RC_CLK_HIGH_CALIB_FTRIM_BUF_MASK    (0x1F << RC_CLK_HIGH_CALIB_FTRIM_BUF_SHIFT)
#define RC_CLK_HIGH_CALIB_FTRIM_BUF(n)      BITFIELD_VAL(RC_CLK_HIGH_CALIB_FTRIM_BUF, n)
#define RC_CLK_HIGH_CALIB_FTRIM_FINE_BUF_SHIFT 6
#define RC_CLK_HIGH_CALIB_FTRIM_FINE_BUF_MASK (0x3F << RC_CLK_HIGH_CALIB_FTRIM_FINE_BUF_SHIFT)
#define RC_CLK_HIGH_CALIB_FTRIM_FINE_BUF(n) BITFIELD_VAL(RC_CLK_HIGH_CALIB_FTRIM_FINE_BUF, n)
#define RC_CLK_HIGH_CALIB_32K_STATE_SHIFT   12
#define RC_CLK_HIGH_CALIB_32K_STATE_MASK    (0x3 << RC_CLK_HIGH_CALIB_32K_STATE_SHIFT)
#define RC_CLK_HIGH_CALIB_32K_STATE(n)      BITFIELD_VAL(RC_CLK_HIGH_CALIB_32K_STATE, n)

// REG_0BD
#define RC_32K_CALIB_DR_CLK_HIGH            (1 << 0)
#define REG_RC_32K_CALIB_CLK_HIGH           (1 << 1)
#define REG_32K_CALIB_BEGIN_DELAY_CLK_HIGH_SHIFT 2
#define REG_32K_CALIB_BEGIN_DELAY_CLK_HIGH_MASK (0xF << REG_32K_CALIB_BEGIN_DELAY_CLK_HIGH_SHIFT)
#define REG_32K_CALIB_BEGIN_DELAY_CLK_HIGH(n) BITFIELD_VAL(REG_32K_CALIB_BEGIN_DELAY_CLK_HIGH, n)
#define REG_RC_CLK_HIGH_CALIB_PU_RC_STOP_DR (1 << 14)
#define REG_RC_CLK_HIGH_CALIB_PU_RC_STOP    (1 << 15)

// REG_0BE
#define BT_PU_OSC_CLK_HIGH_MASK             (1 << 0)

// REG_0C0
#define REG_FLL_DIG_SWRC_SHIFT              0
#define REG_FLL_DIG_SWRC_MASK               (0x7 << REG_FLL_DIG_SWRC_SHIFT)
#define REG_FLL_DIG_SWRC(n)                 BITFIELD_VAL(REG_FLL_DIG_SWRC, n)
#define REG_FLL_FTRIM_DR                    (1 << 4)
#define REG_FLL_AMP_SWRC_SHIFT              5
#define REG_FLL_AMP_SWRC_MASK               (0x3 << REG_FLL_AMP_SWRC_SHIFT)
#define REG_FLL_AMP_SWRC(n)                 BITFIELD_VAL(REG_FLL_AMP_SWRC, n)
#define REG_FLL_OSC_FR_SHIFT                8
#define REG_FLL_OSC_FR_MASK                 (0x7 << REG_FLL_OSC_FR_SHIFT)
#define REG_FLL_OSC_FR(n)                   BITFIELD_VAL(REG_FLL_OSC_FR, n)
#define REG_FLL_EN_CLK_AGPIO_TEST           (1 << 15)

// REG_0C1
#define REG_FLL_AMP_IBIT_SEL_SHIFT          4
#define REG_FLL_AMP_IBIT_SEL_MASK           (0x3 << REG_FLL_AMP_IBIT_SEL_SHIFT)
#define REG_FLL_AMP_IBIT_SEL(n)             BITFIELD_VAL(REG_FLL_AMP_IBIT_SEL, n)
#define REG_FLL_VCO_SWRC_SHIFT              8
#define REG_FLL_VCO_SWRC_MASK               (0x3 << REG_FLL_VCO_SWRC_SHIFT)
#define REG_FLL_VCO_SWRC(n)                 BITFIELD_VAL(REG_FLL_VCO_SWRC, n)
#define REG_FLL_BYPASS_COUNTER              (1 << 10)
#define REG_FLL_EN_CLK_48M_CALIB_DIG        (1 << 11)
#define REG_FLL_FREQ_SEL_SHIFT              12
#define REG_FLL_FREQ_SEL_MASK               (0x3 << REG_FLL_FREQ_SEL_SHIFT)
#define REG_FLL_FREQ_SEL(n)                 BITFIELD_VAL(REG_FLL_FREQ_SEL, n)
#define REG_FLL_EN_COUNTER_DLATCH           (1 << 15)

// REG_0C2
#define REG_FLL_CLK_AGPIO_TEST_SEL          (1 << 14)
#define REG_FLL_EN_CLK_48M_TO_MUX           (1 << 15)

// REG_0C3
#define REG_FLL_EN_CLK_CORE_DIG             (1 << 11)

// REG_0C4
#define BT_PU_OSC_CLK_FLL_MASK              (1 << 0)

// REG_0C5
#define REG_FLL_CALIB_EN                    (1 << 0)
#define REG_FLL_CALIB_POLAR_SEL             (1 << 1)
#define REG_FLL_CALIB_MODE_SHIFT            2
#define REG_FLL_CALIB_MODE_MASK             (0x3 << REG_FLL_CALIB_MODE_SHIFT)
#define REG_FLL_CALIB_MODE(n)               BITFIELD_VAL(REG_FLL_CALIB_MODE, n)
#define REG_FLL_CALIB_SLOW_CNT_SHIFT        10
#define REG_FLL_CALIB_SLOW_CNT_MASK         (0x3F << REG_FLL_CALIB_SLOW_CNT_SHIFT)
#define REG_FLL_CALIB_SLOW_CNT(n)           BITFIELD_VAL(REG_FLL_CALIB_SLOW_CNT, n)

// REG_0C6
#define REG_FLL_CALIB_GOAL_CNT_15_0_SHIFT   0
#define REG_FLL_CALIB_GOAL_CNT_15_0_MASK    (0xFFFF << REG_FLL_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_FLL_CALIB_GOAL_CNT_15_0(n)      BITFIELD_VAL(REG_FLL_CALIB_GOAL_CNT_15_0, n)

// REG_0C7
#define REG_FLL_CALIB_GOAL_CNT_16           (1 << 0)
#define REG_FLL_CALIB_REF_CNT_SHIFT         1
#define REG_FLL_CALIB_REF_CNT_MASK          (0x3FF << REG_FLL_CALIB_REF_CNT_SHIFT)
#define REG_FLL_CALIB_REF_CNT(n)            BITFIELD_VAL(REG_FLL_CALIB_REF_CNT, n)
#define REG_FLL_CALIB_SLOW_FINE_MASK        (1 << 11)
#define REG_FLL_CALIB_THRE_DONE_EN          (1 << 12)
#define REG_FLL_CALIB_INIT_SEL              (1 << 13)

// REG_0C8
#define REG_FLL_CALIB_FTRIM_DR              (1 << 0)
#define REG_FLL_CALIB_FTRIM_SHIFT           1
#define REG_FLL_CALIB_FTRIM_MASK            (0x3F << REG_FLL_CALIB_FTRIM_SHIFT)
#define REG_FLL_CALIB_FTRIM(n)              BITFIELD_VAL(REG_FLL_CALIB_FTRIM, n)
#define REG_FLL_CALIB_FTRIM_FINE_DR         (1 << 7)
#define REG_FLL_CALIB_FTRIM_FINE_SHIFT      8
#define REG_FLL_CALIB_FTRIM_FINE_MASK       (0x1F << REG_FLL_CALIB_FTRIM_FINE_SHIFT)
#define REG_FLL_CALIB_FTRIM_FINE(n)         BITFIELD_VAL(REG_FLL_CALIB_FTRIM_FINE, n)
#define REG_FLL_CALIB_DONE_INTR_EN          (1 << 13)
#define REG_FLL_CALIB_DONE_INTR_MASK        (1 << 14)
#define REG_FLL_CALIB_DONE_INTR_CLR         (1 << 15)

// REG_0C9
#define REG_FLL_CALIB_THRE_DONE_SHIFT       0
#define REG_FLL_CALIB_THRE_DONE_MASK        (0xFF << REG_FLL_CALIB_THRE_DONE_SHIFT)
#define REG_FLL_CALIB_THRE_DONE(n)          BITFIELD_VAL(REG_FLL_CALIB_THRE_DONE, n)

// REG_0CA
#define REG_FLL_FREQ_TRIM_SHIFT             0
#define REG_FLL_FREQ_TRIM_MASK              (0x3F << REG_FLL_FREQ_TRIM_SHIFT)
#define REG_FLL_FREQ_TRIM(n)                BITFIELD_VAL(REG_FLL_FREQ_TRIM, n)

// REG_0CB
#define PU_FLL_32K_CALIB_STOP_CLR           (1 << 0)
#define REG_FLL_PU_RC_MASK                  (1 << 1)
#define REG_FLL_CALIB_RE_MODE               (1 << 2)
#define RC_32K_CALIB_DR_FLL                 (1 << 3)
#define REG_RC_32K_CALIB_FLL                (1 << 4)
#define REG_32K_CALIB_BEGIN_DELAY_FLL_SHIFT 5
#define REG_32K_CALIB_BEGIN_DELAY_FLL_MASK  (0xF << REG_32K_CALIB_BEGIN_DELAY_FLL_SHIFT)
#define REG_32K_CALIB_BEGIN_DELAY_FLL(n)    BITFIELD_VAL(REG_32K_CALIB_BEGIN_DELAY_FLL, n)
#define FLL_CALIB_32K_STATE_SHIFT           9
#define FLL_CALIB_32K_STATE_MASK            (0x3 << FLL_CALIB_32K_STATE_SHIFT)
#define FLL_CALIB_32K_STATE(n)              BITFIELD_VAL(FLL_CALIB_32K_STATE, n)
#define REG_FLL_PU_LDO                      (1 << 11)
#define REG_FLL_PU_LDO_DR                   (1 << 12)
#define REG_FLL_CALIB_PU_RC_STOP_DR         (1 << 14)
#define REG_FLL_CALIB_PU_RC_STOP            (1 << 15)

// REG_0CC
#define REG_FLL_CALIB_32K_TIME_SHIFT        0
#define REG_FLL_CALIB_32K_TIME_MASK         (0x7FFF << REG_FLL_CALIB_32K_TIME_SHIFT)
#define REG_FLL_CALIB_32K_TIME(n)           BITFIELD_VAL(REG_FLL_CALIB_32K_TIME, n)

// REG_0CD
#define FLL_CALIB_GOAL_CNT_15_0_SHIFT       0
#define FLL_CALIB_GOAL_CNT_15_0_MASK        (0xFFFF << FLL_CALIB_GOAL_CNT_15_0_SHIFT)
#define FLL_CALIB_GOAL_CNT_15_0(n)          BITFIELD_VAL(FLL_CALIB_GOAL_CNT_15_0, n)

// REG_0CE
#define FLL_CALIB_GOAL_CNT_16               (1 << 0)
#define FLL_CALIB_STATE_SHIFT               1
#define FLL_CALIB_STATE_MASK                (0x3 << FLL_CALIB_STATE_SHIFT)
#define FLL_CALIB_STATE(n)                  BITFIELD_VAL(FLL_CALIB_STATE, n)
#define FLL_CALIB_FTRIM_SHIFT               3
#define FLL_CALIB_FTRIM_MASK                (0x3F << FLL_CALIB_FTRIM_SHIFT)
#define FLL_CALIB_FTRIM(n)                  BITFIELD_VAL(FLL_CALIB_FTRIM, n)
#define FLL_CALIB_FTRIM_BUF_SHIFT           9
#define FLL_CALIB_FTRIM_BUF_MASK            (0x3F << FLL_CALIB_FTRIM_BUF_SHIFT)
#define FLL_CALIB_FTRIM_BUF(n)              BITFIELD_VAL(FLL_CALIB_FTRIM_BUF, n)

// REG_0CF
#define FLL_CALIB_FTRIM_FINE_SHIFT          0
#define FLL_CALIB_FTRIM_FINE_MASK           (0x1F << FLL_CALIB_FTRIM_FINE_SHIFT)
#define FLL_CALIB_FTRIM_FINE(n)             BITFIELD_VAL(FLL_CALIB_FTRIM_FINE, n)
#define FLL_CALIB_FTRIM_FINE_BUF_SHIFT      5
#define FLL_CALIB_FTRIM_FINE_BUF_MASK       (0x1F << FLL_CALIB_FTRIM_FINE_BUF_SHIFT)
#define FLL_CALIB_FTRIM_FINE_BUF(n)         BITFIELD_VAL(FLL_CALIB_FTRIM_FINE_BUF, n)
#define FLL_CALIB_DONE_RAW_INTR             (1 << 10)
#define FLL_CALIB_DONE_INTR                 (1 << 11)

// REG_0D0
#define REG_FLL_PU_DIG_DR                   (1 << 10)
#define REG_FLL_PU_DIG                      (1 << 11)
#define REG_FLL_PU_VCO_DR                   (1 << 12)
#define REG_FLL_PU_VCO                      (1 << 13)

// REG_0D1
#define REG_FLL_PU_AMP_DR                   (1 << 0)
#define REG_FLL_PU_AMP                      (1 << 1)
#define REG_FLL_PRECHARGE_CNT_SHIFT         2
#define REG_FLL_PRECHARGE_CNT_MASK          (0x7 << REG_FLL_PRECHARGE_CNT_SHIFT)
#define REG_FLL_PRECHARGE_CNT(n)            BITFIELD_VAL(REG_FLL_PRECHARGE_CNT, n)
#define REG_FLL_PRECHARGE_SEL               (1 << 5)
#define REG_FLL_PRECHARGE                   (1 << 11)

// REG_0D2
#define REG_FLL_VCO_SPD_SHIFT               0
#define REG_FLL_VCO_SPD_MASK                (0x7 << REG_FLL_VCO_SPD_SHIFT)
#define REG_FLL_VCO_SPD(n)                  BITFIELD_VAL(REG_FLL_VCO_SPD, n)
#define REG_FLL_COUNTER_SEL_SHIFT           3
#define REG_FLL_COUNTER_SEL_MASK            (0x7 << REG_FLL_COUNTER_SEL_SHIFT)
#define REG_FLL_COUNTER_SEL(n)              BITFIELD_VAL(REG_FLL_COUNTER_SEL, n)
#define REG_FLL_LDO_PWR_BIT                 (1 << 6)
#define REG_FLL_RC_CLK_SEL                  (1 << 7)
#define REG_FLL_EN_CLK_24M_OUT_SHIFT        8
#define REG_FLL_EN_CLK_24M_OUT_MASK         (0x3 << REG_FLL_EN_CLK_24M_OUT_SHIFT)
#define REG_FLL_EN_CLK_24M_OUT(n)           BITFIELD_VAL(REG_FLL_EN_CLK_24M_OUT, n)

// REG_0D3
#define REG_FLL_LDO_LOWV_SHIFT              0
#define REG_FLL_LDO_LOWV_MASK               (0x3 << REG_FLL_LDO_LOWV_SHIFT)
#define REG_FLL_LDO_LOWV(n)                 BITFIELD_VAL(REG_FLL_LDO_LOWV, n)
#define REG_FLL_LDO_LOWV_LOAD_SHIFT         2
#define REG_FLL_LDO_LOWV_LOAD_MASK          (0x3 << REG_FLL_LDO_LOWV_LOAD_SHIFT)
#define REG_FLL_LDO_LOWV_LOAD(n)            BITFIELD_VAL(REG_FLL_LDO_LOWV_LOAD, n)
#define REG_FLL_LDO_R_SEL_SHIFT             4
#define REG_FLL_LDO_R_SEL_MASK              (0x7 << REG_FLL_LDO_R_SEL_SHIFT)
#define REG_FLL_LDO_R_SEL(n)                BITFIELD_VAL(REG_FLL_LDO_R_SEL, n)
#define REG_FLL_LDO_VOUT_SEL_SHIFT          7
#define REG_FLL_LDO_VOUT_SEL_MASK           (0x7 << REG_FLL_LDO_VOUT_SEL_SHIFT)
#define REG_FLL_LDO_VOUT_SEL(n)             BITFIELD_VAL(REG_FLL_LDO_VOUT_SEL, n)
#define REG_FLL_LDO_IBIT_SHIFT              10
#define REG_FLL_LDO_IBIT_MASK               (0x7 << REG_FLL_LDO_IBIT_SHIFT)
#define REG_FLL_LDO_IBIT(n)                 BITFIELD_VAL(REG_FLL_LDO_IBIT, n)
#define PU_RC_CALIB_RC_FLL_MASK             (1 << 13)

// REG_0E0
#define REG_RC_OSC_BG_R0SEL_SHIFT           0
#define REG_RC_OSC_BG_R0SEL_MASK            (0x3F << REG_RC_OSC_BG_R0SEL_SHIFT)
#define REG_RC_OSC_BG_R0SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R0SEL, n)

// REG_0E1
#define REG_RC_OSC_BG_R1SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R1SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R1SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R1SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R1SEL_BASE, n)
#define REG_RC_OSC_BG_R1SEL_SHIFT           6
#define REG_RC_OSC_BG_R1SEL_MASK            (0x3F << REG_RC_OSC_BG_R1SEL_SHIFT)
#define REG_RC_OSC_BG_R1SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R1SEL, n)

// REG_0E2
#define REG_RC_OSC_BG_R2SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R2SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R2SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R2SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R2SEL_BASE, n)
#define REG_RC_OSC_BG_R2SEL_SHIFT           6
#define REG_RC_OSC_BG_R2SEL_MASK            (0x3F << REG_RC_OSC_BG_R2SEL_SHIFT)
#define REG_RC_OSC_BG_R2SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R2SEL, n)

// REG_100
#define REG_SAR_INIT_CALI_BIT_SHIFT         0
#define REG_SAR_INIT_CALI_BIT_MASK          (0x1F << REG_SAR_INIT_CALI_BIT_SHIFT)
#define REG_SAR_INIT_CALI_BIT(n)            BITFIELD_VAL(REG_SAR_INIT_CALI_BIT, n)
#define REG_SAR_CALI                        (1 << 5)
#define REG_SAR_CALI_CNT_SHIFT              6
#define REG_SAR_CALI_CNT_MASK               (0xF << REG_SAR_CALI_CNT_SHIFT)
#define REG_SAR_CALI_CNT(n)                 BITFIELD_VAL(REG_SAR_CALI_CNT, n)
#define REG_SAR_CALI_LSB_SCRN               (1 << 10)
#define REG_SAR_WEIGHT_DR                   (1 << 11)
#define REG_CODEC_SAR_VREF_PULLDOWN         (1 << 12)
#define REG_CODEC_SAR_VREF_LOWGAIN_SHIFT    13
#define REG_CODEC_SAR_VREF_LOWGAIN_MASK     (0x3 << REG_CODEC_SAR_VREF_LOWGAIN_SHIFT)
#define REG_CODEC_SAR_VREF_LOWGAIN(n)       BITFIELD_VAL(REG_CODEC_SAR_VREF_LOWGAIN, n)

// REG_101
#define CLK_SARADC_CODEC_INV                (1 << 0)
#define REG_SAR_OFFSET_DR                   (1 << 2)
#define REG_SAR_OFFSET_P_SHIFT              3
#define REG_SAR_OFFSET_P_MASK               (0x1F << REG_SAR_OFFSET_P_SHIFT)
#define REG_SAR_OFFSET_P(n)                 BITFIELD_VAL(REG_SAR_OFFSET_P, n)
#define REG_SAR_OFFSET_N_SHIFT              8
#define REG_SAR_OFFSET_N_MASK               (0x1F << REG_SAR_OFFSET_N_SHIFT)
#define REG_SAR_OFFSET_N(n)                 BITFIELD_VAL(REG_SAR_OFFSET_N, n)
#define REG_CODEC_SAR_DVDD_IBIT             (1 << 15)

// REG_102
#define REG_SAR_DIFF_EN_IN_DR               (1 << 1)
#define REG_SAR_DIFF_EN_IN_REG              (1 << 2)
#define REG_CODEC_SAR_PGA_BYPASS            (1 << 3)
#define REG_CODEC_SAR_PGA_OP_CC_SEL         (1 << 4)
#define REG_CODEC_SAR_PGA_SHORT_INPUT       (1 << 5)
#define REG_CODEC_SAR_PGA_RIN_HALF          (1 << 7)
#define REG_CODEC_SAR_PU_CHOP               (1 << 9)
#define REG_CODEC_SAR_PGA_PU_CHOP           (1 << 10)
#define REG_CODEC_SAR_PGA_OP_RES_BIT_SHIFT  11
#define REG_CODEC_SAR_PGA_OP_RES_BIT_MASK   (0x3 << REG_CODEC_SAR_PGA_OP_RES_BIT_SHIFT)
#define REG_CODEC_SAR_PGA_OP_RES_BIT(n)     BITFIELD_VAL(REG_CODEC_SAR_PGA_OP_RES_BIT, n)
#define REG_CODEC_SAR_PGA_RST               (1 << 13)
#define REG_CODEC_SAR_VREF_PU_CHOP          (1 << 14)
#define REG_SAR_ADC_OFFSET_DR               (1 << 15)

// REG_103
#define REG_SAR_ADC_OFFSET_SHIFT            0
#define REG_SAR_ADC_OFFSET_MASK             (0xFFFF << REG_SAR_ADC_OFFSET_SHIFT)
#define REG_SAR_ADC_OFFSET(n)               BITFIELD_VAL(REG_SAR_ADC_OFFSET, n)

// REG_104
#define REG_CODEC_SAR_ADC_DELAY_BIT_SHIFT   5
#define REG_CODEC_SAR_ADC_DELAY_BIT_MASK    (0xF << REG_CODEC_SAR_ADC_DELAY_BIT_SHIFT)
#define REG_CODEC_SAR_ADC_DELAY_BIT(n)      BITFIELD_VAL(REG_CODEC_SAR_ADC_DELAY_BIT, n)
#define REG_CODEC_SAR_PGA_CFB_SEL_SHIFT     9
#define REG_CODEC_SAR_PGA_CFB_SEL_MASK      (0xF << REG_CODEC_SAR_PGA_CFB_SEL_SHIFT)
#define REG_CODEC_SAR_PGA_CFB_SEL(n)        BITFIELD_VAL(REG_CODEC_SAR_PGA_CFB_SEL, n)
#define REG_CODEC_SAR_PGA_GAIN_SHIFT        13
#define REG_CODEC_SAR_PGA_GAIN_MASK         (0x7 << REG_CODEC_SAR_PGA_GAIN_SHIFT)
#define REG_CODEC_SAR_PGA_GAIN(n)           BITFIELD_VAL(REG_CODEC_SAR_PGA_GAIN, n)

// REG_105
#define REG_SAR_DOUT_SHIFT                  0
#define REG_SAR_DOUT_MASK                   (0xFFFF << REG_SAR_DOUT_SHIFT)
#define REG_SAR_DOUT(n)                     BITFIELD_VAL(REG_SAR_DOUT, n)

// REG_106
#define CODEC_SAR_RAWDATA_8_B_SHIFT         0
#define CODEC_SAR_RAWDATA_8_B_MASK          (0x1FF << CODEC_SAR_RAWDATA_8_B_SHIFT)
#define CODEC_SAR_RAWDATA_8_B(n)            BITFIELD_VAL(CODEC_SAR_RAWDATA_8_B, n)

// REG_107
#define CODEC_SAR_RAWDATA_B_SHIFT           0
#define CODEC_SAR_RAWDATA_B_MASK            (0x1FF << CODEC_SAR_RAWDATA_B_SHIFT)
#define CODEC_SAR_RAWDATA_B(n)              BITFIELD_VAL(CODEC_SAR_RAWDATA_B, n)
#define CODEC_SARADC_CH_0                   (1 << 9)

// REG_108
#define CODEC_SARADC_CH_16_1_SHIFT          0
#define CODEC_SARADC_CH_16_1_MASK           (0xFFFF << CODEC_SARADC_CH_16_1_SHIFT)
#define CODEC_SARADC_CH_16_1(n)             BITFIELD_VAL(CODEC_SARADC_CH_16_1, n)

// REG_109
#define REG_SAR_OFFSET_CALI                 (1 << 0)
#define REG_SAR_OFFSET_CALI_CNT_SHIFT       1
#define REG_SAR_OFFSET_CALI_CNT_MASK        (0x7 << REG_SAR_OFFSET_CALI_CNT_SHIFT)
#define REG_SAR_OFFSET_CALI_CNT(n)          BITFIELD_VAL(REG_SAR_OFFSET_CALI_CNT, n)
#define REG_SAR_CLK_INT_DIV_SHIFT           5
#define REG_SAR_CLK_INT_DIV_MASK            (0x7F << REG_SAR_CLK_INT_DIV_SHIFT)
#define REG_SAR_CLK_INT_DIV(n)              BITFIELD_VAL(REG_SAR_CLK_INT_DIV, n)
#define SAR_VOUT_CALIB_INV                  (1 << 12)
#define SAR_CONV_DONE_INV                   (1 << 13)
#define REG_SAR_RESULT_SEL                  (1 << 14)
#define REG_SAR_ADC_ON                      (1 << 15)

// REG_10A
#define REG_CODEC_SAR_ADC_HPW_CMP           (1 << 0)
#define REG_CODEC_SAR_ADC_IBIT_CMP          (1 << 1)
#define REG_CODEC_SAR_ADC_RSTN              (1 << 2)
#define REG_CODEC_SAR_ADC_CLK_TRIM_SHIFT    8
#define REG_CODEC_SAR_ADC_CLK_TRIM_MASK     (0x3 << REG_CODEC_SAR_ADC_CLK_TRIM_SHIFT)
#define REG_CODEC_SAR_ADC_CLK_TRIM(n)       BITFIELD_VAL(REG_CODEC_SAR_ADC_CLK_TRIM, n)
#define REG_CODEC_SAR_ADC_CLK_MODE          (1 << 10)

// REG_10B
#define REG_SAR_PU_PIN_BIAS                 (1 << 0)
#define REG_SAR_PU_NIN_BIAS                 (1 << 1)
#define REG_CODEC_SAR_ADC_SE_MODE           (1 << 2)
#define REG_SAR_PU_PIN_BIAS_DR              (1 << 13)
#define REG_SAR_PU_NIN_BIAS_DR              (1 << 14)

// REG_10C
#define REG_SAR_CLK_OUT_DIV_SHIFT           0
#define REG_SAR_CLK_OUT_DIV_MASK            (0x1FFF << REG_SAR_CLK_OUT_DIV_SHIFT)
#define REG_SAR_CLK_OUT_DIV(n)              BITFIELD_VAL(REG_SAR_CLK_OUT_DIV, n)

// REG_10D
#define REG_SAR_PU_VREF_DR                  (1 << 0)
#define REG_SAR_PU_VREF_REG                 (1 << 1)
#define REG_SAR_PU_VREF_IN                  (1 << 2)
#define REG_SAR_PU_DR                       (1 << 3)
#define REG_SAR_PU_REG                      (1 << 4)
#define REG_SAR_PU_PRECHARGE_DR             (1 << 5)
#define REG_SAR_PU_PRECHARGE_REG            (1 << 6)
#define REG_SAR_PU_RST_DR                   (1 << 7)
#define REG_SAR_PU_RST_REG                  (1 << 8)
#define REG_DET_EN                          (1 << 10)
#define REG_CODEC_SAR_EN_DOUT               (1 << 12)

// REG_10E
#define REG_SAR_PU_START_DLY_CNT_SHIFT      0
#define REG_SAR_PU_START_DLY_CNT_MASK       (0x7F << REG_SAR_PU_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_START_DLY_CNT(n)         BITFIELD_VAL(REG_SAR_PU_START_DLY_CNT, n)
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT_SHIFT 7
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT_MASK (0x7F << REG_SAR_PU_PRECHARGE_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT(n) BITFIELD_VAL(REG_SAR_PU_PRECHARGE_START_DLY_CNT, n)

// REG_10F
#define REG_SAR_PU_RST_START_DLY_CNT_SHIFT  0
#define REG_SAR_PU_RST_START_DLY_CNT_MASK   (0x7F << REG_SAR_PU_RST_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_RST_START_DLY_CNT(n)     BITFIELD_VAL(REG_SAR_PU_RST_START_DLY_CNT, n)
#define REG_SAR_PU_RST_LAST_CNT_SHIFT       7
#define REG_SAR_PU_RST_LAST_CNT_MASK        (0x7F << REG_SAR_PU_RST_LAST_CNT_SHIFT)
#define REG_SAR_PU_RST_LAST_CNT(n)          BITFIELD_VAL(REG_SAR_PU_RST_LAST_CNT, n)

// REG_110
#define REG_SAR_PU_PRECHARGE_LAST_CNT_SHIFT 0
#define REG_SAR_PU_PRECHARGE_LAST_CNT_MASK  (0x1FF << REG_SAR_PU_PRECHARGE_LAST_CNT_SHIFT)
#define REG_SAR_PU_PRECHARGE_LAST_CNT(n)    BITFIELD_VAL(REG_SAR_PU_PRECHARGE_LAST_CNT, n)

// REG_111
#define SAR_BIT00_WEIGHT_SHIFT              0
#define SAR_BIT00_WEIGHT_MASK               (0x3FFF << SAR_BIT00_WEIGHT_SHIFT)
#define SAR_BIT00_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT00_WEIGHT, n)

// REG_112
#define SAR_BIT01_WEIGHT_SHIFT              0
#define SAR_BIT01_WEIGHT_MASK               (0x3FFF << SAR_BIT01_WEIGHT_SHIFT)
#define SAR_BIT01_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT01_WEIGHT, n)

// REG_113
#define SAR_BIT02_WEIGHT_SHIFT              0
#define SAR_BIT02_WEIGHT_MASK               (0x3FFF << SAR_BIT02_WEIGHT_SHIFT)
#define SAR_BIT02_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT02_WEIGHT, n)

// REG_114
#define SAR_BIT03_WEIGHT_SHIFT              0
#define SAR_BIT03_WEIGHT_MASK               (0x3FFF << SAR_BIT03_WEIGHT_SHIFT)
#define SAR_BIT03_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT03_WEIGHT, n)

// REG_115
#define SAR_BIT04_WEIGHT_SHIFT              0
#define SAR_BIT04_WEIGHT_MASK               (0x3FFF << SAR_BIT04_WEIGHT_SHIFT)
#define SAR_BIT04_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT04_WEIGHT, n)

// REG_116
#define SAR_P_BIT05_WEIGHT_SHIFT            0
#define SAR_P_BIT05_WEIGHT_MASK             (0x3FFF << SAR_P_BIT05_WEIGHT_SHIFT)
#define SAR_P_BIT05_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT05_WEIGHT, n)

// REG_117
#define SAR_P_BIT06_WEIGHT_SHIFT            0
#define SAR_P_BIT06_WEIGHT_MASK             (0x3FFF << SAR_P_BIT06_WEIGHT_SHIFT)
#define SAR_P_BIT06_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT06_WEIGHT, n)

// REG_118
#define SAR_P_BIT07_WEIGHT_SHIFT            0
#define SAR_P_BIT07_WEIGHT_MASK             (0x3FFF << SAR_P_BIT07_WEIGHT_SHIFT)
#define SAR_P_BIT07_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT07_WEIGHT, n)

// REG_119
#define SAR_P_BIT08_WEIGHT_SHIFT            0
#define SAR_P_BIT08_WEIGHT_MASK             (0x3FFF << SAR_P_BIT08_WEIGHT_SHIFT)
#define SAR_P_BIT08_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT08_WEIGHT, n)

// REG_11A
#define SAR_P_BIT09_WEIGHT_SHIFT            0
#define SAR_P_BIT09_WEIGHT_MASK             (0x3FFF << SAR_P_BIT09_WEIGHT_SHIFT)
#define SAR_P_BIT09_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT09_WEIGHT, n)

// REG_11B
#define SAR_P_BIT10_WEIGHT_SHIFT            0
#define SAR_P_BIT10_WEIGHT_MASK             (0x3FFF << SAR_P_BIT10_WEIGHT_SHIFT)
#define SAR_P_BIT10_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT10_WEIGHT, n)

// REG_11C
#define SAR_P_BIT11_WEIGHT_SHIFT            0
#define SAR_P_BIT11_WEIGHT_MASK             (0x3FFF << SAR_P_BIT11_WEIGHT_SHIFT)
#define SAR_P_BIT11_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT11_WEIGHT, n)

// REG_11D
#define SAR_P_BIT12_WEIGHT_SHIFT            0
#define SAR_P_BIT12_WEIGHT_MASK             (0x3FFF << SAR_P_BIT12_WEIGHT_SHIFT)
#define SAR_P_BIT12_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT12_WEIGHT, n)

// REG_11E
#define SAR_P_BIT13_WEIGHT_SHIFT            0
#define SAR_P_BIT13_WEIGHT_MASK             (0x3FFF << SAR_P_BIT13_WEIGHT_SHIFT)
#define SAR_P_BIT13_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT13_WEIGHT, n)

// REG_11F
#define SAR_P_BIT14_WEIGHT_SHIFT            0
#define SAR_P_BIT14_WEIGHT_MASK             (0x3FFF << SAR_P_BIT14_WEIGHT_SHIFT)
#define SAR_P_BIT14_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT14_WEIGHT, n)

// REG_120
#define SAR_P_BIT15_WEIGHT_SHIFT            0
#define SAR_P_BIT15_WEIGHT_MASK             (0x3FFF << SAR_P_BIT15_WEIGHT_SHIFT)
#define SAR_P_BIT15_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT15_WEIGHT, n)

// REG_121
#define SAR_P_BIT16_WEIGHT_SHIFT            0
#define SAR_P_BIT16_WEIGHT_MASK             (0x3FFF << SAR_P_BIT16_WEIGHT_SHIFT)
#define SAR_P_BIT16_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT16_WEIGHT, n)

// REG_122
#define SAR_P_BIT17_WEIGHT_SHIFT            0
#define SAR_P_BIT17_WEIGHT_MASK             (0x3FFF << SAR_P_BIT17_WEIGHT_SHIFT)
#define SAR_P_BIT17_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT17_WEIGHT, n)

// REG_123
#define SAR_N_BIT05_WEIGHT_SHIFT            0
#define SAR_N_BIT05_WEIGHT_MASK             (0x3FFF << SAR_N_BIT05_WEIGHT_SHIFT)
#define SAR_N_BIT05_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT05_WEIGHT, n)

// REG_124
#define SAR_N_BIT06_WEIGHT_SHIFT            0
#define SAR_N_BIT06_WEIGHT_MASK             (0x3FFF << SAR_N_BIT06_WEIGHT_SHIFT)
#define SAR_N_BIT06_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT06_WEIGHT, n)

// REG_125
#define SAR_N_BIT07_WEIGHT_SHIFT            0
#define SAR_N_BIT07_WEIGHT_MASK             (0x3FFF << SAR_N_BIT07_WEIGHT_SHIFT)
#define SAR_N_BIT07_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT07_WEIGHT, n)

// REG_126
#define SAR_N_BIT08_WEIGHT_SHIFT            0
#define SAR_N_BIT08_WEIGHT_MASK             (0x3FFF << SAR_N_BIT08_WEIGHT_SHIFT)
#define SAR_N_BIT08_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT08_WEIGHT, n)

// REG_127
#define SAR_N_BIT09_WEIGHT_SHIFT            0
#define SAR_N_BIT09_WEIGHT_MASK             (0x3FFF << SAR_N_BIT09_WEIGHT_SHIFT)
#define SAR_N_BIT09_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT09_WEIGHT, n)

// REG_128
#define SAR_N_BIT10_WEIGHT_SHIFT            0
#define SAR_N_BIT10_WEIGHT_MASK             (0x3FFF << SAR_N_BIT10_WEIGHT_SHIFT)
#define SAR_N_BIT10_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT10_WEIGHT, n)

// REG_129
#define SAR_N_BIT11_WEIGHT_SHIFT            0
#define SAR_N_BIT11_WEIGHT_MASK             (0x3FFF << SAR_N_BIT11_WEIGHT_SHIFT)
#define SAR_N_BIT11_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT11_WEIGHT, n)

// REG_12A
#define SAR_N_BIT12_WEIGHT_SHIFT            0
#define SAR_N_BIT12_WEIGHT_MASK             (0x3FFF << SAR_N_BIT12_WEIGHT_SHIFT)
#define SAR_N_BIT12_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT12_WEIGHT, n)

// REG_12B
#define SAR_N_BIT13_WEIGHT_SHIFT            0
#define SAR_N_BIT13_WEIGHT_MASK             (0x3FFF << SAR_N_BIT13_WEIGHT_SHIFT)
#define SAR_N_BIT13_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT13_WEIGHT, n)

// REG_12C
#define SAR_N_BIT14_WEIGHT_SHIFT            0
#define SAR_N_BIT14_WEIGHT_MASK             (0x3FFF << SAR_N_BIT14_WEIGHT_SHIFT)
#define SAR_N_BIT14_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT14_WEIGHT, n)

// REG_12D
#define SAR_N_BIT15_WEIGHT_SHIFT            0
#define SAR_N_BIT15_WEIGHT_MASK             (0x3FFF << SAR_N_BIT15_WEIGHT_SHIFT)
#define SAR_N_BIT15_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT15_WEIGHT, n)

// REG_12E
#define SAR_N_BIT16_WEIGHT_SHIFT            0
#define SAR_N_BIT16_WEIGHT_MASK             (0x3FFF << SAR_N_BIT16_WEIGHT_SHIFT)
#define SAR_N_BIT16_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT16_WEIGHT, n)

// REG_12F
#define SAR_N_BIT17_WEIGHT_SHIFT            0
#define SAR_N_BIT17_WEIGHT_MASK             (0x3FFF << SAR_N_BIT17_WEIGHT_SHIFT)
#define SAR_N_BIT17_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT17_WEIGHT, n)

// REG_130
#define REG_SAR_TRIG_ENABLE                 (1 << 0)
#define REG_SAR_TRIG_POL_RATE               (1 << 1)
#define REG_SAR_TRIG_DET_CLR                (1 << 2)
#define REG_SAR_TRIG_HPF_BYPASS             (1 << 3)
#define REG_SAR_TRIG_LPF_BYPASS             (1 << 4)
#define REG_SAR_TRIG_U_DC_SHIFT             5
#define REG_SAR_TRIG_U_DC_MASK              (0xF << REG_SAR_TRIG_U_DC_SHIFT)
#define REG_SAR_TRIG_U_DC(n)                BITFIELD_VAL(REG_SAR_TRIG_U_DC, n)

// REG_131
#define REG_SAR_TRIG_COEF_A1_SHIFT          0
#define REG_SAR_TRIG_COEF_A1_MASK           (0x7F << REG_SAR_TRIG_COEF_A1_SHIFT)
#define REG_SAR_TRIG_COEF_A1(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_A1, n)
#define REG_SAR_TRIG_COEF_B0_SHIFT          7
#define REG_SAR_TRIG_COEF_B0_MASK           (0x7F << REG_SAR_TRIG_COEF_B0_SHIFT)
#define REG_SAR_TRIG_COEF_B0(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_B0, n)

// REG_132
#define REG_SAR_TRIG_COEF_B1_SHIFT          0
#define REG_SAR_TRIG_COEF_B1_MASK           (0x7F << REG_SAR_TRIG_COEF_B1_SHIFT)
#define REG_SAR_TRIG_COEF_B1(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_B1, n)

// REG_133
#define REG_SAR_TRIG_TH_SHIFT               0
#define REG_SAR_TRIG_TH_MASK                (0xFFFF << REG_SAR_TRIG_TH_SHIFT)
#define REG_SAR_TRIG_TH(n)                  BITFIELD_VAL(REG_SAR_TRIG_TH, n)

// REG_134
#define REG_SAR_TO_SIGN                     (1 << 14)
#define REG_SAR_CLOSE_ON_DET                (1 << 15)

// REG_135
#define REG_SAR_DET_DLY_TIMER_SHIFT         0
#define REG_SAR_DET_DLY_TIMER_MASK          (0xFF << REG_SAR_DET_DLY_TIMER_SHIFT)
#define REG_SAR_DET_DLY_TIMER(n)            BITFIELD_VAL(REG_SAR_DET_DLY_TIMER, n)
#define REG_SAR_DET_DLY_EN                  (1 << 8)
#define REG_SAR_DET_CLR_DLY_MODE            (1 << 9)
#define DIG_VOICE_DET_DR                    (1 << 10)
#define REG_VOICE_DET                       (1 << 11)

// REG_136
#define REG_SAR_ADC_OFFSET_IN_SHIFT         0
#define REG_SAR_ADC_OFFSET_IN_MASK          (0xFFFF << REG_SAR_ADC_OFFSET_IN_SHIFT)
#define REG_SAR_ADC_OFFSET_IN(n)            BITFIELD_VAL(REG_SAR_ADC_OFFSET_IN, n)

// REG_137
#define REG_SAR_OFFSET_P_OUT_SHIFT          0
#define REG_SAR_OFFSET_P_OUT_MASK           (0x1F << REG_SAR_OFFSET_P_OUT_SHIFT)
#define REG_SAR_OFFSET_P_OUT(n)             BITFIELD_VAL(REG_SAR_OFFSET_P_OUT, n)
#define REG_SAR_OFFSET_N_OUT_SHIFT          5
#define REG_SAR_OFFSET_N_OUT_MASK           (0x1F << REG_SAR_OFFSET_N_OUT_SHIFT)
#define REG_SAR_OFFSET_N_OUT(n)             BITFIELD_VAL(REG_SAR_OFFSET_N_OUT, n)

// REG_138
#define SAR_P_BIT05_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT05_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT05_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT05_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT05_WEIGHT_OUT, n)

// REG_139
#define SAR_P_BIT06_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT06_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT06_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT06_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT06_WEIGHT_OUT, n)

// REG_13A
#define SAR_P_BIT07_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT07_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT07_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT07_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT07_WEIGHT_OUT, n)

// REG_13B
#define SAR_P_BIT08_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT08_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT08_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT08_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT08_WEIGHT_OUT, n)

// REG_13C
#define SAR_P_BIT09_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT09_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT09_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT09_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT09_WEIGHT_OUT, n)

// REG_13D
#define SAR_P_BIT10_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT10_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT10_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT10_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT10_WEIGHT_OUT, n)

// REG_13E
#define SAR_P_BIT11_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT11_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT11_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT11_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT11_WEIGHT_OUT, n)

// REG_13F
#define SAR_P_BIT12_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT12_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT12_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT12_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT12_WEIGHT_OUT, n)

// REG_140
#define SAR_P_BIT13_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT13_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT13_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT13_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT13_WEIGHT_OUT, n)

// REG_141
#define SAR_P_BIT14_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT14_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT14_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT14_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT14_WEIGHT_OUT, n)

// REG_142
#define SAR_P_BIT15_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT15_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT15_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT15_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT15_WEIGHT_OUT, n)

// REG_143
#define SAR_P_BIT16_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT16_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT16_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT16_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT16_WEIGHT_OUT, n)

// REG_144
#define SAR_P_BIT17_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT17_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT17_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT17_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT17_WEIGHT_OUT, n)

// REG_145
#define SAR_N_BIT05_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT05_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT05_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT05_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT05_WEIGHT_OUT, n)

// REG_146
#define SAR_N_BIT06_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT06_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT06_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT06_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT06_WEIGHT_OUT, n)

// REG_147
#define SAR_N_BIT07_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT07_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT07_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT07_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT07_WEIGHT_OUT, n)

// REG_148
#define SAR_N_BIT08_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT08_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT08_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT08_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT08_WEIGHT_OUT, n)

// REG_149
#define SAR_N_BIT09_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT09_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT09_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT09_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT09_WEIGHT_OUT, n)

// REG_14A
#define SAR_N_BIT10_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT10_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT10_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT10_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT10_WEIGHT_OUT, n)

// REG_14B
#define SAR_N_BIT11_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT11_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT11_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT11_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT11_WEIGHT_OUT, n)

// REG_14C
#define SAR_N_BIT12_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT12_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT12_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT12_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT12_WEIGHT_OUT, n)

// REG_14D
#define SAR_N_BIT13_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT13_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT13_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT13_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT13_WEIGHT_OUT, n)

// REG_14E
#define SAR_N_BIT14_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT14_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT14_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT14_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT14_WEIGHT_OUT, n)

// REG_14F
#define SAR_N_BIT15_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT15_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT15_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT15_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT15_WEIGHT_OUT, n)

// REG_150
#define SAR_N_BIT16_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT16_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT16_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT16_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT16_WEIGHT_OUT, n)

// REG_151
#define SAR_N_BIT17_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT17_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT17_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT17_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT17_WEIGHT_OUT, n)

// REG_152
#define REG_ADCE_OPEN                       (1 << 0)
#define REG_SAR_LP_MODE_DR                  (1 << 1)
#define REG_SAR_LP_MODE                     (1 << 2)
#define REG_R_DET_ACTIVE                    (1 << 3)
#define REG_R_DET_SAR_PU_CH0                (1 << 4)
#define REG_R_DET_SAR_PU_CH1                (1 << 5)

// REG_16B
#define REG_CLK_SAR_INT_BYPASS              (1 << 6)

// REG_16E
#define SAR_TRIG_DOUT_ABS_SHIFT             0
#define SAR_TRIG_DOUT_ABS_MASK              (0xFFFF << SAR_TRIG_DOUT_ABS_SHIFT)
#define SAR_TRIG_DOUT_ABS(n)                BITFIELD_VAL(SAR_TRIG_DOUT_ABS, n)

// REG_170
#define REG_CODEC_SAR_VREF_SEL_SHIFT        0
#define REG_CODEC_SAR_VREF_SEL_MASK         (0xF << REG_CODEC_SAR_VREF_SEL_SHIFT)
#define REG_CODEC_SAR_VREF_SEL(n)           BITFIELD_VAL(REG_CODEC_SAR_VREF_SEL, n)
#define REG_CODEC_SAR_VREF_OUTCAP_MODE_SHIFT 4
#define REG_CODEC_SAR_VREF_OUTCAP_MODE_MASK (0x3 << REG_CODEC_SAR_VREF_OUTCAP_MODE_SHIFT)
#define REG_CODEC_SAR_VREF_OUTCAP_MODE(n)   BITFIELD_VAL(REG_CODEC_SAR_VREF_OUTCAP_MODE, n)
#define REG_CODEC_SAR_VREF_IBIT_SHIFT       6
#define REG_CODEC_SAR_VREF_IBIT_MASK        (0x3 << REG_CODEC_SAR_VREF_IBIT_SHIFT)
#define REG_CODEC_SAR_VREF_IBIT(n)          BITFIELD_VAL(REG_CODEC_SAR_VREF_IBIT, n)
#define REG_CODEC_SAR_DVDD_OUTCAP_SHIFT     8
#define REG_CODEC_SAR_DVDD_OUTCAP_MASK      (0x3 << REG_CODEC_SAR_DVDD_OUTCAP_SHIFT)
#define REG_CODEC_SAR_DVDD_OUTCAP(n)        BITFIELD_VAL(REG_CODEC_SAR_DVDD_OUTCAP, n)
#define REG_CODEC_SAR_DVDD_VSEL_SHIFT       10
#define REG_CODEC_SAR_DVDD_VSEL_MASK        (0x7 << REG_CODEC_SAR_DVDD_VSEL_SHIFT)
#define REG_CODEC_SAR_DVDD_VSEL(n)          BITFIELD_VAL(REG_CODEC_SAR_DVDD_VSEL, n)

// REG_171
#define REG_CODEC_SAR_PGA_OP_IBIT1_SHIFT    0
#define REG_CODEC_SAR_PGA_OP_IBIT1_MASK     (0x7 << REG_CODEC_SAR_PGA_OP_IBIT1_SHIFT)
#define REG_CODEC_SAR_PGA_OP_IBIT1(n)       BITFIELD_VAL(REG_CODEC_SAR_PGA_OP_IBIT1, n)
#define REG_CODEC_SAR_PGA_OP_IBIT2_SHIFT    3
#define REG_CODEC_SAR_PGA_OP_IBIT2_MASK     (0x7 << REG_CODEC_SAR_PGA_OP_IBIT2_SHIFT)
#define REG_CODEC_SAR_PGA_OP_IBIT2(n)       BITFIELD_VAL(REG_CODEC_SAR_PGA_OP_IBIT2, n)
#define REG_CODEC_SAR_VREF_VCM_IBIT         (1 << 8)
#define REG_CODEC_SAR_PU_PGA_DR             (1 << 9)
#define REG_CODEC_SAR_PU_PGA                (1 << 10)
#define REG_CODEC_SAR_AUTOCALI_MODE         (1 << 11)

#endif


