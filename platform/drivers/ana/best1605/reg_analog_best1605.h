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
#ifndef __REG_ANALOG_BEST1605_H__
#define __REG_ANALOG_BEST1605_H__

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

};

// REG_01
#define REG_CODEC_EN_ADCA                   (1 << 0)
#define REG_CODEC_RESET_ADCA                (1 << 1)
#define CFG_RESET_ADCA_DR                   (1 << 2)
#define REG_CODEC_IDETA_EN                  (1 << 3)
#define REG_CODEC_ADCA_CLK_SEL              (1 << 4)
#define REG_CODEC_ADCA_CH_SEL_SHIFT         5
#define REG_CODEC_ADCA_CH_SEL_MASK          (0x3 << REG_CODEC_ADCA_CH_SEL_SHIFT)
#define REG_CODEC_ADCA_CH_SEL(n)            BITFIELD_VAL(REG_CODEC_ADCA_CH_SEL, n)
#define REG_CODEC_ADCA_DITHER_BIT_EN        (1 << 7)
#define CFG_ADCA_DITHER_CLK_INV             (1 << 8)
#define REG_CODEC_ADCA_GAIN_UPDATE          (1 << 9)
#define REG_CODEC_ADCA_GAIN_BIT_SHIFT       10
#define REG_CODEC_ADCA_GAIN_BIT_MASK        (0x7 << REG_CODEC_ADCA_GAIN_BIT_SHIFT)
#define REG_CODEC_ADCA_GAIN_BIT(n)          BITFIELD_VAL(REG_CODEC_ADCA_GAIN_BIT, n)
#define REG_CODEC_ADCA_PRE_CHARGE           (1 << 13)
#define CFG_PRE_CHARGE_ADCA_DR              (1 << 14)
#define REG_RX_ADCA_ZERO_DET_EN             (1 << 15)

// REG_02
#define REG_CODEC_ADCA_RES_2P5K_DR          (1 << 0)
#define REG_CODEC_ADCA_RES_2P5K_UPDATE      (1 << 1)
#define REG_CODEC_ADCA_RES_2P5K             (1 << 2)
#define REG_CODEC_ADCA_CAP_BIT1_SHIFT       3
#define REG_CODEC_ADCA_CAP_BIT1_MASK        (0x7F << REG_CODEC_ADCA_CAP_BIT1_SHIFT)
#define REG_CODEC_ADCA_CAP_BIT1(n)          BITFIELD_VAL(REG_CODEC_ADCA_CAP_BIT1, n)
#define REG_CODEC_ADCA_CAP_BIT2_SHIFT       10
#define REG_CODEC_ADCA_CAP_BIT2_MASK        (0x1F << REG_CODEC_ADCA_CAP_BIT2_SHIFT)
#define REG_CODEC_ADCA_CAP_BIT2(n)          BITFIELD_VAL(REG_CODEC_ADCA_CAP_BIT2, n)

// REG_03
#define REG_CODEC_ADCA_CAP_BIT3_SHIFT       0
#define REG_CODEC_ADCA_CAP_BIT3_MASK        (0x1F << REG_CODEC_ADCA_CAP_BIT3_SHIFT)
#define REG_CODEC_ADCA_CAP_BIT3(n)          BITFIELD_VAL(REG_CODEC_ADCA_CAP_BIT3, n)
#define REG_CODEC_ADCA_OP1_IBIT_SHIFT       5
#define REG_CODEC_ADCA_OP1_IBIT_MASK        (0x3 << REG_CODEC_ADCA_OP1_IBIT_SHIFT)
#define REG_CODEC_ADCA_OP1_IBIT(n)          BITFIELD_VAL(REG_CODEC_ADCA_OP1_IBIT, n)
#define REG_CODEC_ADCA_OP2_IBIT_SHIFT       7
#define REG_CODEC_ADCA_OP2_IBIT_MASK        (0x3 << REG_CODEC_ADCA_OP2_IBIT_SHIFT)
#define REG_CODEC_ADCA_OP2_IBIT(n)          BITFIELD_VAL(REG_CODEC_ADCA_OP2_IBIT, n)
#define REG_CODEC_ADCA_OP3_IBIT_SHIFT       9
#define REG_CODEC_ADCA_OP3_IBIT_MASK        (0x3 << REG_CODEC_ADCA_OP3_IBIT_SHIFT)
#define REG_CODEC_ADCA_OP3_IBIT(n)          BITFIELD_VAL(REG_CODEC_ADCA_OP3_IBIT, n)
#define REG_CODEC_ADCA_OP4_IBIT_SHIFT       11
#define REG_CODEC_ADCA_OP4_IBIT_MASK        (0x3 << REG_CODEC_ADCA_OP4_IBIT_SHIFT)
#define REG_CODEC_ADCA_OP4_IBIT(n)          BITFIELD_VAL(REG_CODEC_ADCA_OP4_IBIT, n)
#define REG_CODEC_ADCA_REG_VSEL_SHIFT       13
#define REG_CODEC_ADCA_REG_VSEL_MASK        (0x7 << REG_CODEC_ADCA_REG_VSEL_SHIFT)
#define REG_CODEC_ADCA_REG_VSEL(n)          BITFIELD_VAL(REG_CODEC_ADCA_REG_VSEL, n)

// REG_04
#define REG_CODEC_ADCA_IBSEL_OFFSET_SHIFT   0
#define REG_CODEC_ADCA_IBSEL_OFFSET_MASK    (0xF << REG_CODEC_ADCA_IBSEL_OFFSET_SHIFT)
#define REG_CODEC_ADCA_IBSEL_OFFSET(n)      BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_OFFSET, n)
#define REG_CODEC_ADCA_IBSEL_OP1_SHIFT      4
#define REG_CODEC_ADCA_IBSEL_OP1_MASK       (0xF << REG_CODEC_ADCA_IBSEL_OP1_SHIFT)
#define REG_CODEC_ADCA_IBSEL_OP1(n)         BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_OP1, n)
#define REG_CODEC_ADCA_IBSEL_OP2_SHIFT      8
#define REG_CODEC_ADCA_IBSEL_OP2_MASK       (0xF << REG_CODEC_ADCA_IBSEL_OP2_SHIFT)
#define REG_CODEC_ADCA_IBSEL_OP2(n)         BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_OP2, n)
#define REG_CODEC_ADCA_IBSEL_OP3_SHIFT      12
#define REG_CODEC_ADCA_IBSEL_OP3_MASK       (0xF << REG_CODEC_ADCA_IBSEL_OP3_SHIFT)
#define REG_CODEC_ADCA_IBSEL_OP3(n)         BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_OP3, n)

// REG_05
#define REG_CODEC_ADCA_IBSEL_OP4_SHIFT      0
#define REG_CODEC_ADCA_IBSEL_OP4_MASK       (0xF << REG_CODEC_ADCA_IBSEL_OP4_SHIFT)
#define REG_CODEC_ADCA_IBSEL_OP4(n)         BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_OP4, n)
#define REG_CODEC_ADCA_IBSEL_REG_SHIFT      4
#define REG_CODEC_ADCA_IBSEL_REG_MASK       (0xF << REG_CODEC_ADCA_IBSEL_REG_SHIFT)
#define REG_CODEC_ADCA_IBSEL_REG(n)         BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_REG, n)
#define REG_CODEC_ADCA_IBSEL_VCOMP_SHIFT    8
#define REG_CODEC_ADCA_IBSEL_VCOMP_MASK     (0xF << REG_CODEC_ADCA_IBSEL_VCOMP_SHIFT)
#define REG_CODEC_ADCA_IBSEL_VCOMP(n)       BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_VCOMP, n)
#define REG_CODEC_ADCA_IBSEL_VREF_SHIFT     12
#define REG_CODEC_ADCA_IBSEL_VREF_MASK      (0xF << REG_CODEC_ADCA_IBSEL_VREF_SHIFT)
#define REG_CODEC_ADCA_IBSEL_VREF(n)        BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_VREF, n)

// REG_06
#define REG_CODEC_ADCA_IBSEL_VREFBUF_SHIFT  0
#define REG_CODEC_ADCA_IBSEL_VREFBUF_MASK   (0xF << REG_CODEC_ADCA_IBSEL_VREFBUF_SHIFT)
#define REG_CODEC_ADCA_IBSEL_VREFBUF(n)     BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_VREFBUF, n)
#define REG_CODEC_ADCA_IBSEL_IDAC2_SHIFT    4
#define REG_CODEC_ADCA_IBSEL_IDAC2_MASK     (0xF << REG_CODEC_ADCA_IBSEL_IDAC2_SHIFT)
#define REG_CODEC_ADCA_IBSEL_IDAC2(n)       BITFIELD_VAL(REG_CODEC_ADCA_IBSEL_IDAC2, n)
#define REG_CODEC_ADCA_OFFSET_CAL_S_SHIFT   8
#define REG_CODEC_ADCA_OFFSET_CAL_S_MASK    (0x1F << REG_CODEC_ADCA_OFFSET_CAL_S_SHIFT)
#define REG_CODEC_ADCA_OFFSET_CAL_S(n)      BITFIELD_VAL(REG_CODEC_ADCA_OFFSET_CAL_S, n)
#define REG_CODEC_ADCA_OFFSET_CURRENT_EN    (1 << 13)
#define REG_CODEC_ADCA_OFFSET_CURRENT_SEL   (1 << 14)
#define REG_CODEC_ADCA_OFFSET_SW_EN         (1 << 15)

// REG_07
#define REG_CODEC_ADCA_OFFSET_BIT_SHIFT     0
#define REG_CODEC_ADCA_OFFSET_BIT_MASK      (0x3FFF << REG_CODEC_ADCA_OFFSET_BIT_SHIFT)
#define REG_CODEC_ADCA_OFFSET_BIT(n)        BITFIELD_VAL(REG_CODEC_ADCA_OFFSET_BIT, n)
#define REG_CODEC_ADCA_DVDD_SEL             (1 << 14)
#define REG_CODEC_ADCA_PU_REG               (1 << 15)

// REG_08
#define REG_CODEC_ADCA_VREF_SEL_SHIFT       0
#define REG_CODEC_ADCA_VREF_SEL_MASK        (0xF << REG_CODEC_ADCA_VREF_SEL_SHIFT)
#define REG_CODEC_ADCA_VREF_SEL(n)          BITFIELD_VAL(REG_CODEC_ADCA_VREF_SEL, n)
#define REG_CODEC_ADCA_VREFBUF_BIT_SHIFT    4
#define REG_CODEC_ADCA_VREFBUF_BIT_MASK     (0xF << REG_CODEC_ADCA_VREFBUF_BIT_SHIFT)
#define REG_CODEC_ADCA_VREFBUF_BIT(n)       BITFIELD_VAL(REG_CODEC_ADCA_VREFBUF_BIT, n)
#define ADCA_TIMER_RSTN_DLY_SHIFT           8
#define ADCA_TIMER_RSTN_DLY_MASK            (0x3F << ADCA_TIMER_RSTN_DLY_SHIFT)
#define ADCA_TIMER_RSTN_DLY(n)              BITFIELD_VAL(ADCA_TIMER_RSTN_DLY, n)
#define REG_CODEC_EN_ADCA_PSW               (1 << 14)

// REG_09
#define ADCA_OPEN_TIMER_DLY_SHIFT           0
#define ADCA_OPEN_TIMER_DLY_MASK            (0xF << ADCA_OPEN_TIMER_DLY_SHIFT)
#define ADCA_OPEN_TIMER_DLY(n)              BITFIELD_VAL(ADCA_OPEN_TIMER_DLY, n)
#define ADCA_PRE_CHARGE_TIMER_DLY_SHIFT     4
#define ADCA_PRE_CHARGE_TIMER_DLY_MASK      (0xFF << ADCA_PRE_CHARGE_TIMER_DLY_SHIFT)
#define ADCA_PRE_CHARGE_TIMER_DLY(n)        BITFIELD_VAL(ADCA_PRE_CHARGE_TIMER_DLY, n)
#define REG_CODEC_ADCA_HP_MODE              (1 << 12)
#define REG_CODEC_ADCA_LP_MODE              (1 << 13)
#define REG_CODEC_ADCA_NP_MODE              (1 << 14)
#define REG_CODEC_ADCA_OP1_HP_MODE          (1 << 15)

// REG_0A
#define REG_CODEC_ADCA_VREFBUF_CAS_SHIFT    0
#define REG_CODEC_ADCA_VREFBUF_CAS_MASK     (0x3 << REG_CODEC_ADCA_VREFBUF_CAS_SHIFT)
#define REG_CODEC_ADCA_VREFBUF_CAS(n)       BITFIELD_VAL(REG_CODEC_ADCA_VREFBUF_CAS, n)
#define REG_CODEC_ADCA_VREFBUF_LOWGAIN_SHIFT 2
#define REG_CODEC_ADCA_VREFBUF_LOWGAIN_MASK (0x7 << REG_CODEC_ADCA_VREFBUF_LOWGAIN_SHIFT)
#define REG_CODEC_ADCA_VREFBUF_LOWGAIN(n)   BITFIELD_VAL(REG_CODEC_ADCA_VREFBUF_LOWGAIN, n)
#define REG_CODEC_ADCA_VREFBUF_LP_SHIFT     5
#define REG_CODEC_ADCA_VREFBUF_LP_MASK      (0x7 << REG_CODEC_ADCA_VREFBUF_LP_SHIFT)
#define REG_CODEC_ADCA_VREFBUF_LP(n)        BITFIELD_VAL(REG_CODEC_ADCA_VREFBUF_LP, n)
#define REG_CODEC_ADCA_VREFBUF_RZ           (1 << 8)
#define REG_CODEC_ADCA_IBP25U_SEL           (1 << 9)
#define REG_CODEC_ADCA_FB_EN                (1 << 10)
#define REG_CODEC_ADCA_FF_RES_SHIFT         11
#define REG_CODEC_ADCA_FF_RES_MASK          (0x7 << REG_CODEC_ADCA_FF_RES_SHIFT)
#define REG_CODEC_ADCA_FF_RES(n)            BITFIELD_VAL(REG_CODEC_ADCA_FF_RES, n)
#define REG_CODEC_ADCA_FF_RES_EN            (1 << 14)
#define REG_CODEC_ADCA_OP1_CAP_EN           (1 << 15)


// REG_10
#define RESERVED_DIG_15_0_SHIFT             0
#define RESERVED_DIG_15_0_MASK              (0xFFFF << RESERVED_DIG_15_0_SHIFT)
#define RESERVED_DIG_15_0(n)                BITFIELD_VAL(RESERVED_DIG_15_0, n)

// REG_11
#define RESERVED_DIG_31_16_SHIFT            0
#define RESERVED_DIG_31_16_MASK             (0xFFFF << RESERVED_DIG_31_16_SHIFT)
#define RESERVED_DIG_31_16(n)               BITFIELD_VAL(RESERVED_DIG_31_16, n)

// REG_12
#define RESERVED_DIG_32                     (1 << 0)

// REG_20
#define REG_CODEC_ADC_DITHER0P5_EN          (1 << 1)
#define REG_CODEC_ADC_DITHER0P25_EN         (1 << 2)
#define REG_CODEC_ADC_DITHER1_EN            (1 << 3)
#define REG_CODEC_ADC_DITHER2_EN            (1 << 4)
#define REG_CODEC_ADC_DITHER_PHASE_SEL      (1 << 5)
#define REG_CODEC_ADC_OP1_R_SEL             (1 << 6)
#define REG_CODEC_ADC_OP2_R_SEL             (1 << 7)
#define REG_CODEC_ADC_OP3_R_SEL             (1 << 8)
#define REG_CODEC_ADC_OP4_R_SEL             (1 << 9)
#define REG_CODEC_ADC_RES_SEL_SHIFT         10
#define REG_CODEC_ADC_RES_SEL_MASK          (0x7 << REG_CODEC_ADC_RES_SEL_SHIFT)
#define REG_CODEC_ADC_RES_SEL(n)            BITFIELD_VAL(REG_CODEC_ADC_RES_SEL, n)
#define REG_BYPASS_TX_REGULATOR             (1 << 14)

// REG_22
#define CFG_TX_PEAK_OFF_ADC_EN              (1 << 0)
#define CFG_TX_PEAK_OFF_DAC_EN              (1 << 1)
#define CFG_PEAK_DET_DR                     (1 << 2)
#define CFG_TX_PEAK_OFF_ADC                 (1 << 3)
#define CFG_TX_PEAK_OFF_DAC                 (1 << 4)
#define CFG_PEAK_DET_DB_DELAY_SHIFT         5
#define CFG_PEAK_DET_DB_DELAY_MASK          (0x7 << CFG_PEAK_DET_DB_DELAY_SHIFT)
#define CFG_PEAK_DET_DB_DELAY(n)            BITFIELD_VAL(CFG_PEAK_DET_DB_DELAY, n)

// REG_23
#define REG_CODEC_CLKMUX_VREFGEN_VOSEL      (1 << 0)
#define REG_PU_LPO48MADC                    (1 << 1)
#define REG_EN_CLKADC                       (1 << 2)
#define REG_EN_CLKDAC                       (1 << 3)
#define REG_CODEC_TX_OUTPUT_LP_POL          (1 << 4)
#define REG_ZERO_DETECT_CHANGE              (1 << 9)
#define REG_CODEC_TX_EAR_GAIN_CHANGE        (1 << 10)
#define REG_CODEC_CLKMUX_VREFGEN_EN         (1 << 11)

// REG_24
#define REG_CODEC_TX_REG_LOWGAIN            (1 << 0)
#define REG_CODEC_TX_REG_LP_SHIFT           1
#define REG_CODEC_TX_REG_LP_MASK            (0x7 << REG_CODEC_TX_REG_LP_SHIFT)
#define REG_CODEC_TX_REG_LP(n)              BITFIELD_VAL(REG_CODEC_TX_REG_LP, n)
#define REG_CODEC_CLKMUX_VREFGEN_VSEL_SHIFT 4
#define REG_CODEC_CLKMUX_VREFGEN_VSEL_MASK  (0xF << REG_CODEC_CLKMUX_VREFGEN_VSEL_SHIFT)
#define REG_CODEC_CLKMUX_VREFGEN_VSEL(n)    BITFIELD_VAL(REG_CODEC_CLKMUX_VREFGEN_VSEL, n)
#define REG_PU_OSC_PLL24MADC                (1 << 8)
#define REG_PU_OSC_PLL24MDAC                (1 << 9)

// REG_25
#define REG_SCAN_MODE                       (1 << 0)
#define REG_BIST_MODE                       (1 << 1)
#define REG_JTAG_MODE                       (1 << 2)
#define REG_VO2AD_CH_SEL_SHIFT              3
#define REG_VO2AD_CH_SEL_MASK               (0x3 << REG_VO2AD_CH_SEL_SHIFT)
#define REG_VO2AD_CH_SEL(n)                 BITFIELD_VAL(REG_VO2AD_CH_SEL, n)
#define REG_CLK_26M_DIV_SHIFT               5
#define REG_CLK_26M_DIV_MASK                (0x3 << REG_CLK_26M_DIV_SHIFT)
#define REG_CLK_26M_DIV(n)                  BITFIELD_VAL(REG_CLK_26M_DIV, n)
#define REG_CODEC_DIV_EN                    (1 << 7)
#define REG_CODEC_DIV_MODE                  (1 << 8)
#define DIG_CLKMUX_RSTN_DR                  (1 << 9)
#define REG_CLKMUX_RSTN                     (1 << 10)
#define REG_CK26M_SEL_SHIFT                 13
#define REG_CK26M_SEL_MASK                  (0x3 << REG_CK26M_SEL_SHIFT)
#define REG_CK26M_SEL(n)                    BITFIELD_VAL(REG_CK26M_SEL, n)

// REG_30
#define REG_CODEC_TX_PEAK_NL_EN             (1 << 0)
#define REG_CODEC_TX_PEAK_NR_EN             (1 << 1)
#define REG_CODEC_TX_PEAK_PL_EN             (1 << 2)
#define REG_CODEC_TX_PEAK_PR_EN             (1 << 3)
#define REG_CODEC_TX_PEAK_DET_BIT           (1 << 4)
#define REG_IDETLEAR_EN                     (1 << 5)
#define REG_IDETREAR_EN                     (1 << 6)
#define REG_IDET2AD_CH_SEL_SHIFT            7
#define REG_IDET2AD_CH_SEL_MASK             (0x3 << REG_IDET2AD_CH_SEL_SHIFT)
#define REG_IDET2AD_CH_SEL(n)               BITFIELD_VAL(REG_IDET2AD_CH_SEL, n)
#define REG_CODEC_TX_EAR_DR_ST_L_SHIFT      9
#define REG_CODEC_TX_EAR_DR_ST_L_MASK       (0x3 << REG_CODEC_TX_EAR_DR_ST_L_SHIFT)
#define REG_CODEC_TX_EAR_DR_ST_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_DR_ST_L, n)
#define REG_CODEC_TX_EAR_OFFEN_L            (1 << 11)
#define REG_CODEC_TX_EAR_OUTPUTSEL_L_SHIFT  12
#define REG_CODEC_TX_EAR_OUTPUTSEL_L_MASK   (0x7 << REG_CODEC_TX_EAR_OUTPUTSEL_L_SHIFT)
#define REG_CODEC_TX_EAR_OUTPUTSEL_L(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_OUTPUTSEL_L, n)
#define REG_CODEC_TX_EN_LDAC_ANA            (1 << 15)

// REG_31
#define REG_CODEC_TX_EAR_OFF_BITR_SHIFT     0
#define REG_CODEC_TX_EAR_OFF_BITR_MASK      (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR, n)

// REG_32
#define REG_CODEC_TX_EAR_DR_EN_L            (1 << 0)
#define REG_CODEC_TX_EAR_OCEN_L             (1 << 1)
#define REG_CODEC_TX_EN_S1PA_L              (1 << 2)
#define REG_CODEC_TX_EN_S2PA_L              (1 << 3)
#define REG_CODEC_TX_EN_S3PA_L              (1 << 4)
#define REG_CODEC_TX_EN_S4PA_L              (1 << 5)
#define REG_CODEC_TX_EN_S5PA_L              (1 << 6)
#define REG_CODEC_TX_EAR_VCM_L_SHIFT        9
#define REG_CODEC_TX_EAR_VCM_L_MASK         (0x7 << REG_CODEC_TX_EAR_VCM_L_SHIFT)
#define REG_CODEC_TX_EAR_VCM_L(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_VCM_L, n)
#define REG_TX_REGULATOR_BIT_SHIFT          12
#define REG_TX_REGULATOR_BIT_MASK           (0xF << REG_TX_REGULATOR_BIT_SHIFT)
#define REG_TX_REGULATOR_BIT(n)             BITFIELD_VAL(REG_TX_REGULATOR_BIT, n)

// REG_33
#define REG_CODEC_TX_EAR_DR_EN_R            (1 << 0)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_UPDATE  (1 << 1)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_UPDATE  (1 << 2)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_SHIFT   3
#define REG_CODEC_TX_EAR_DRE_GAIN_L_MASK    (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L, n)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_SHIFT   8
#define REG_CODEC_TX_EAR_DRE_GAIN_R_MASK    (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R, n)
#define REG_CODEC_TX_EAR_ENBIAS             (1 << 13)
#define REG_CODEC_TX_EAR_LPBIAS             (1 << 14)
#define REG_CODEC_TX_EAR_OCEN_R             (1 << 15)

// REG_34
#define REG_CODEC_TEST_SEL_SHIFT            0
#define REG_CODEC_TEST_SEL_MASK             (0xF << REG_CODEC_TEST_SEL_SHIFT)
#define REG_CODEC_TEST_SEL(n)               BITFIELD_VAL(REG_CODEC_TEST_SEL, n)
#define REG_CODEC_TX_DAC_VREF_L_SHIFT       8
#define REG_CODEC_TX_DAC_VREF_L_MASK        (0xF << REG_CODEC_TX_DAC_VREF_L_SHIFT)
#define REG_CODEC_TX_DAC_VREF_L(n)          BITFIELD_VAL(REG_CODEC_TX_DAC_VREF_L, n)
#define REG_CODEC_TX_DAC_VREF_R_SHIFT       12
#define REG_CODEC_TX_DAC_VREF_R_MASK        (0xF << REG_CODEC_TX_DAC_VREF_R_SHIFT)
#define REG_CODEC_TX_DAC_VREF_R(n)          BITFIELD_VAL(REG_CODEC_TX_DAC_VREF_R, n)

// REG_35
#define REG_CODEC_TX_EAR_COMP1_L_SHIFT      0
#define REG_CODEC_TX_EAR_COMP1_L_MASK       (0x3F << REG_CODEC_TX_EAR_COMP1_L_SHIFT)
#define REG_CODEC_TX_EAR_COMP1_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP1_L, n)
#define REG_CODEC_TX_EAR_COMP2_L_SHIFT      8
#define REG_CODEC_TX_EAR_COMP2_L_MASK       (0xFF << REG_CODEC_TX_EAR_COMP2_L_SHIFT)
#define REG_CODEC_TX_EAR_COMP2_L(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP2_L, n)

// REG_36
#define REG_CODEC_TX_EAR_COMP1_R_SHIFT      0
#define REG_CODEC_TX_EAR_COMP1_R_MASK       (0x3F << REG_CODEC_TX_EAR_COMP1_R_SHIFT)
#define REG_CODEC_TX_EAR_COMP1_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP1_R, n)
#define REG_CODEC_TX_EAR_COMP2_R_SHIFT      8
#define REG_CODEC_TX_EAR_COMP2_R_MASK       (0xFF << REG_CODEC_TX_EAR_COMP2_R_SHIFT)
#define REG_CODEC_TX_EAR_COMP2_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_COMP2_R, n)

// REG_37
#define REG_CODEC_TX_EAR_LOWGAINL_SHIFT     0
#define REG_CODEC_TX_EAR_LOWGAINL_MASK      (0xF << REG_CODEC_TX_EAR_LOWGAINL_SHIFT)
#define REG_CODEC_TX_EAR_LOWGAINL(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_LOWGAINL, n)
#define REG_CODEC_TX_EAR_LOWGAINR_SHIFT     4
#define REG_CODEC_TX_EAR_LOWGAINR_MASK      (0xF << REG_CODEC_TX_EAR_LOWGAINR_SHIFT)
#define REG_CODEC_TX_EAR_LOWGAINR(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_LOWGAINR, n)
#define REG_CODEC_TX_ENB_RC_L_SHIFT         8
#define REG_CODEC_TX_ENB_RC_L_MASK          (0x3 << REG_CODEC_TX_ENB_RC_L_SHIFT)
#define REG_CODEC_TX_ENB_RC_L(n)            BITFIELD_VAL(REG_CODEC_TX_ENB_RC_L, n)
#define REG_CODEC_TX_ENB_RC_R_SHIFT         10
#define REG_CODEC_TX_ENB_RC_R_MASK          (0x3 << REG_CODEC_TX_ENB_RC_R_SHIFT)
#define REG_CODEC_TX_ENB_RC_R(n)            BITFIELD_VAL(REG_CODEC_TX_ENB_RC_R, n)
#define REG_CODEC_TX_EAR_LCAL               (1 << 14)
#define REG_CODEC_TX_EAR_RCAL               (1 << 15)

// REG_38
#define REG_CODEC_TX_EAR_OFF_BITL_SHIFT     0
#define REG_CODEC_TX_EAR_OFF_BITL_MASK      (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL, n)
#define REG_CODEC_TX_EAR_OFFEN_R            (1 << 14)
#define REG_CODEC_TX_EN_DACLDO              (1 << 15)

// REG_39
#define REG_CODEC_TX_OC_PATH_L              (1 << 1)
#define REG_CODEC_TX_ST1_CASN_L_SHIFT       2
#define REG_CODEC_TX_ST1_CASN_L_MASK        (0x7 << REG_CODEC_TX_ST1_CASN_L_SHIFT)
#define REG_CODEC_TX_ST1_CASN_L(n)          BITFIELD_VAL(REG_CODEC_TX_ST1_CASN_L, n)
#define REG_CODEC_TX_ST1_CASP_L_SHIFT       5
#define REG_CODEC_TX_ST1_CASP_L_MASK        (0xF << REG_CODEC_TX_ST1_CASP_L_SHIFT)
#define REG_CODEC_TX_ST1_CASP_L(n)          BITFIELD_VAL(REG_CODEC_TX_ST1_CASP_L, n)
#define REG_CODEC_TX_ST1_CASN_R_SHIFT       9
#define REG_CODEC_TX_ST1_CASN_R_MASK        (0x7 << REG_CODEC_TX_ST1_CASN_R_SHIFT)
#define REG_CODEC_TX_ST1_CASN_R(n)          BITFIELD_VAL(REG_CODEC_TX_ST1_CASN_R, n)
#define REG_CODEC_TX_ST1_CASP_R_SHIFT       12
#define REG_CODEC_TX_ST1_CASP_R_MASK        (0xF << REG_CODEC_TX_ST1_CASP_R_SHIFT)
#define REG_CODEC_TX_ST1_CASP_R(n)          BITFIELD_VAL(REG_CODEC_TX_ST1_CASP_R, n)

// REG_3A
#define REG_CODEC_TX_EAR_SOFTSTART_SHIFT    0
#define REG_CODEC_TX_EAR_SOFTSTART_MASK     (0x3F << REG_CODEC_TX_EAR_SOFTSTART_SHIFT)
#define REG_CODEC_TX_EAR_SOFTSTART(n)       BITFIELD_VAL(REG_CODEC_TX_EAR_SOFTSTART, n)
#define REG_CODEC_TX_EAR_OUTPUTSEL_R_SHIFT  6
#define REG_CODEC_TX_EAR_OUTPUTSEL_R_MASK   (0x7 << REG_CODEC_TX_EAR_OUTPUTSEL_R_SHIFT)
#define REG_CODEC_TX_EAR_OUTPUTSEL_R(n)     BITFIELD_VAL(REG_CODEC_TX_EAR_OUTPUTSEL_R, n)
#define REG_CODEC_TX_EN_LDAC                (1 << 9)
#define REG_CODEC_TX_EN_RDAC                (1 << 10)
#define REG_CODEC_TX_EAR_DR_ST_R_SHIFT      11
#define REG_CODEC_TX_EAR_DR_ST_R_MASK       (0x3 << REG_CODEC_TX_EAR_DR_ST_R_SHIFT)
#define REG_CODEC_TX_EAR_DR_ST_R(n)         BITFIELD_VAL(REG_CODEC_TX_EAR_DR_ST_R, n)
#define REG_CODEC_TX_OUTPUT_L_LP            (1 << 14)
#define REG_CODEC_TX_OUTPUT_R_LP            (1 << 15)

// REG_3B
#define REG_CODEC_TX_EAR_DIS_SHIFT          0
#define REG_CODEC_TX_EAR_DIS_MASK           (0x3 << REG_CODEC_TX_EAR_DIS_SHIFT)
#define REG_CODEC_TX_EAR_DIS(n)             BITFIELD_VAL(REG_CODEC_TX_EAR_DIS, n)
#define REG_CODEC_TX_EN_RCLK                (1 << 2)
#define REG_CODEC_TX_EN_LCLK                (1 << 3)
#define REG_CODEC_TX_EN_EARPA_L             (1 << 4)
#define REG_CODEC_TX_EN_EARPA_R             (1 << 5)
#define REG_CODEC_TX_EN_S1PA_R              (1 << 6)
#define REG_CODEC_TX_EN_S2PA_R              (1 << 7)
#define REG_CODEC_TX_EN_S3PA_R              (1 << 8)
#define REG_CODEC_TX_EN_S4PA_R              (1 << 9)
#define REG_CODEC_TX_EN_S5PA_R              (1 << 10)
#define REG_PU_TX_REGULATOR                 (1 << 11)
#define REG_CODEC_DAC_CLK_EDGE_SEL          (1 << 13)
#define REG_CODEC_TX_EAR_GAIN_SHIFT         14
#define REG_CODEC_TX_EAR_GAIN_MASK          (0x3 << REG_CODEC_TX_EAR_GAIN_SHIFT)
#define REG_CODEC_TX_EAR_GAIN(n)            BITFIELD_VAL(REG_CODEC_TX_EAR_GAIN, n)

// REG_3C
#define REG_CODEC_TX_EN_LPPA                (1 << 0)
#define REG_CODEC_TX_SW_MODE                (1 << 1)
#define DRE_GAIN_SEL_L                      (1 << 2)
#define REG_CODEC_TX_EN_RDAC_ANA            (1 << 3)
#define CFG_TX_TREE_EN                      (1 << 4)
#define CFG_TX_CH0_MUTE                     (1 << 5)
#define CFG_TX_CH1_MUTE                     (1 << 6)
#define CFG_CODEC_DIN_L_RST                 (1 << 8)
#define REG_CODEC_TX_EAR_VCM_R_SHIFT        9
#define REG_CODEC_TX_EAR_VCM_R_MASK         (0x7 << REG_CODEC_TX_EAR_VCM_R_SHIFT)
#define REG_CODEC_TX_EAR_VCM_R(n)           BITFIELD_VAL(REG_CODEC_TX_EAR_VCM_R, n)
#define DRE_GAIN_SEL_R                      (1 << 12)
#define CFG_CODEC_DIN_R_RST                 (1 << 13)
#define REG_CODEC_TX_OUTPUT_L_LP_DR         (1 << 14)
#define REG_CODEC_TX_OUTPUT_R_LP_DR         (1 << 15)

// REG_3D
#define CODEC_DIN_L_HI_RSTVAL_SHIFT         0
#define CODEC_DIN_L_HI_RSTVAL_MASK          (0xFFFF << CODEC_DIN_L_HI_RSTVAL_SHIFT)
#define CODEC_DIN_L_HI_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_L_HI_RSTVAL, n)

// REG_3E
#define CODEC_DIN_L_LO_RSTVAL_SHIFT         0
#define CODEC_DIN_L_LO_RSTVAL_MASK          (0xFFFF << CODEC_DIN_L_LO_RSTVAL_SHIFT)
#define CODEC_DIN_L_LO_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_L_LO_RSTVAL, n)

// REG_3F
#define CODEC_DIN_R_HI_RSTVAL_SHIFT         0
#define CODEC_DIN_R_HI_RSTVAL_MASK          (0xFFFF << CODEC_DIN_R_HI_RSTVAL_SHIFT)
#define CODEC_DIN_R_HI_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_R_HI_RSTVAL, n)

// REG_40
#define CODEC_DIN_R_LO_RSTVAL_SHIFT         0
#define CODEC_DIN_R_LO_RSTVAL_MASK          (0xFFFF << CODEC_DIN_R_LO_RSTVAL_SHIFT)
#define CODEC_DIN_R_LO_RSTVAL(n)            BITFIELD_VAL(CODEC_DIN_R_LO_RSTVAL, n)

// REG_41
#define REG_CODEC_TX_VREF_RZ_L              (1 << 0)
#define REG_CODEC_TX_VREF_RZ_R              (1 << 1)
#define REG_CODEC_TX_OC_PATH_R              (1 << 2)
#define REG_CODEC_TX_OFF_RANGE_X2_R         (1 << 3)
#define REG_CODEC_TX_OFF_RANGE_X2_L         (1 << 4)
#define REG_CODEC_TX_EAR_GAIN_L             (1 << 5)
#define REG_CODEC_TX_EAR_GAIN_R             (1 << 6)

// REG_42
#define TX_PEAK_DET_STATUS                  (1 << 0)
#define TX_PEAK_DET_NL_STATUS               (1 << 1)
#define TX_PEAK_DET_PL_STATUS               (1 << 2)

// REG_43
#define REG_CODEC_TX_EAR_OFF_BITR_1_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITR_1_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_1_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR_1(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR_1, n)

// REG_44
#define REG_CODEC_TX_EAR_OFF_BITR_2_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITR_2_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITR_2_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITR_2(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITR_2, n)

// REG_45
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1_SHIFT 0
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_1_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_1(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R_1, n)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2_SHIFT 5
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_R_2_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_R_2(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_R_2, n)

// REG_46
#define REG_CODEC_TX_EAR_OFF_BITL_1_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITL_1_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_1_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL_1(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL_1, n)

// REG_47
#define REG_CODEC_TX_EAR_OFF_BITL_2_SHIFT   0
#define REG_CODEC_TX_EAR_OFF_BITL_2_MASK    (0x3FFF << REG_CODEC_TX_EAR_OFF_BITL_2_SHIFT)
#define REG_CODEC_TX_EAR_OFF_BITL_2(n)      BITFIELD_VAL(REG_CODEC_TX_EAR_OFF_BITL_2, n)

// REG_48
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1_SHIFT 0
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_1_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_1(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L_1, n)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2_SHIFT 5
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2_MASK  (0x1F << REG_CODEC_TX_EAR_DRE_GAIN_L_2_SHIFT)
#define REG_CODEC_TX_EAR_DRE_GAIN_L_2(n)    BITFIELD_VAL(REG_CODEC_TX_EAR_DRE_GAIN_L_2, n)
#define ANADRE_GAIN_SEL                     (1 << 10)
#define ANADRE_DC_SEL                       (1 << 11)

// REG_49
#define REG_CODEC_TX_VREFBUF_CSEL_L_SHIFT   3
#define REG_CODEC_TX_VREFBUF_CSEL_L_MASK    (0x7 << REG_CODEC_TX_VREFBUF_CSEL_L_SHIFT)
#define REG_CODEC_TX_VREFBUF_CSEL_L(n)      BITFIELD_VAL(REG_CODEC_TX_VREFBUF_CSEL_L, n)
#define REG_CODEC_TX_VREFBUF_CSEL_R_SHIFT   6
#define REG_CODEC_TX_VREFBUF_CSEL_R_MASK    (0x7 << REG_CODEC_TX_VREFBUF_CSEL_R_SHIFT)
#define REG_CODEC_TX_VREFBUF_CSEL_R(n)      BITFIELD_VAL(REG_CODEC_TX_VREFBUF_CSEL_R, n)
#define REG_CODEC_DAC_LOWGAIN_L_SHIFT       9
#define REG_CODEC_DAC_LOWGAIN_L_MASK        (0x7 << REG_CODEC_DAC_LOWGAIN_L_SHIFT)
#define REG_CODEC_DAC_LOWGAIN_L(n)          BITFIELD_VAL(REG_CODEC_DAC_LOWGAIN_L, n)
#define REG_CODEC_DAC_LOWGAIN_R_SHIFT       12
#define REG_CODEC_DAC_LOWGAIN_R_MASK        (0x7 << REG_CODEC_DAC_LOWGAIN_R_SHIFT)
#define REG_CODEC_DAC_LOWGAIN_R(n)          BITFIELD_VAL(REG_CODEC_DAC_LOWGAIN_R, n)

// REG_4A
#define REG_CODEC_TX_OCP_SEL_L_SHIFT        0
#define REG_CODEC_TX_OCP_SEL_L_MASK         (0x3 << REG_CODEC_TX_OCP_SEL_L_SHIFT)
#define REG_CODEC_TX_OCP_SEL_L(n)           BITFIELD_VAL(REG_CODEC_TX_OCP_SEL_L, n)
#define REG_CODEC_TX_OCP_SEL_R_SHIFT        2
#define REG_CODEC_TX_OCP_SEL_R_MASK         (0x3 << REG_CODEC_TX_OCP_SEL_R_SHIFT)
#define REG_CODEC_TX_OCP_SEL_R(n)           BITFIELD_VAL(REG_CODEC_TX_OCP_SEL_R, n)
#define REG_CODEC_TX_CASN_L_SHIFT           4
#define REG_CODEC_TX_CASN_L_MASK            (0x7 << REG_CODEC_TX_CASN_L_SHIFT)
#define REG_CODEC_TX_CASN_L(n)              BITFIELD_VAL(REG_CODEC_TX_CASN_L, n)
#define REG_CODEC_TX_CASP_L_SHIFT           7
#define REG_CODEC_TX_CASP_L_MASK            (0x7 << REG_CODEC_TX_CASP_L_SHIFT)
#define REG_CODEC_TX_CASP_L(n)              BITFIELD_VAL(REG_CODEC_TX_CASP_L, n)
#define REG_CODEC_TX_CASN_R_SHIFT           10
#define REG_CODEC_TX_CASN_R_MASK            (0x7 << REG_CODEC_TX_CASN_R_SHIFT)
#define REG_CODEC_TX_CASN_R(n)              BITFIELD_VAL(REG_CODEC_TX_CASN_R, n)
#define REG_CODEC_TX_CASP_R_SHIFT           13
#define REG_CODEC_TX_CASP_R_MASK            (0x7 << REG_CODEC_TX_CASP_R_SHIFT)
#define REG_CODEC_TX_CASP_R(n)              BITFIELD_VAL(REG_CODEC_TX_CASP_R, n)

// REG_4B
#define REG_CODEC_TX_ST2_LP_L_SHIFT         0
#define REG_CODEC_TX_ST2_LP_L_MASK          (0xF << REG_CODEC_TX_ST2_LP_L_SHIFT)
#define REG_CODEC_TX_ST2_LP_L(n)            BITFIELD_VAL(REG_CODEC_TX_ST2_LP_L, n)
#define REG_CODEC_TX_ST2_LP_R_SHIFT         4
#define REG_CODEC_TX_ST2_LP_R_MASK          (0xF << REG_CODEC_TX_ST2_LP_R_SHIFT)
#define REG_CODEC_TX_ST2_LP_R(n)            BITFIELD_VAL(REG_CODEC_TX_ST2_LP_R, n)
#define REG_CODEC_TX_EAR_ST1_LP_L_SHIFT     8
#define REG_CODEC_TX_EAR_ST1_LP_L_MASK      (0xF << REG_CODEC_TX_EAR_ST1_LP_L_SHIFT)
#define REG_CODEC_TX_EAR_ST1_LP_L(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_ST1_LP_L, n)
#define REG_CODEC_TX_EAR_ST1_LP_R_SHIFT     12
#define REG_CODEC_TX_EAR_ST1_LP_R_MASK      (0xF << REG_CODEC_TX_EAR_ST1_LP_R_SHIFT)
#define REG_CODEC_TX_EAR_ST1_LP_R(n)        BITFIELD_VAL(REG_CODEC_TX_EAR_ST1_LP_R, n)

// REG_4C
#define REG_CODEC_TX_VREFBUF_LP_R_SHIFT     0
#define REG_CODEC_TX_VREFBUF_LP_R_MASK      (0x7 << REG_CODEC_TX_VREFBUF_LP_R_SHIFT)
#define REG_CODEC_TX_VREFBUF_LP_R(n)        BITFIELD_VAL(REG_CODEC_TX_VREFBUF_LP_R, n)
#define REG_CODEC_TX_VREFBUF_LP_L_SHIFT     3
#define REG_CODEC_TX_VREFBUF_LP_L_MASK      (0x7 << REG_CODEC_TX_VREFBUF_LP_L_SHIFT)
#define REG_CODEC_TX_VREFBUF_LP_L(n)        BITFIELD_VAL(REG_CODEC_TX_VREFBUF_LP_L, n)
#define REG_CODEC_TX_DRV2X_L                (1 << 11)
#define REG_CODEC_TX_DRV2X_R                (1 << 12)

// REG_4D
#define DAC_FIFO_FLUSH                      (1 << 6)
#define DAC_FIFO_DELAY_SHIFT                7
#define DAC_FIFO_DELAY_MASK                 (0x1F << DAC_FIFO_DELAY_SHIFT)
#define DAC_FIFO_DELAY(n)                   BITFIELD_VAL(DAC_FIFO_DELAY, n)
#define DAC_FIFO_OVERFLOW_STATUS            (1 << 12)
#define DAC_FIFO_UNDERFLOW_STATUS           (1 << 13)

// REG_81
#define REG_PD_SPI_SDO_PMU_SHIFT            0
#define REG_PD_SPI_SDO_PMU_MASK             (0x3 << REG_PD_SPI_SDO_PMU_SHIFT)
#define REG_PD_SPI_SDO_PMU(n)               BITFIELD_VAL(REG_PD_SPI_SDO_PMU, n)
#define REG_PU_CK24M_4IOPMU                 (1 << 2)
#define CFG_ADC_START                       (1 << 12)
#define CFG_REG_CLKMUX_DVDD_SEL             (1 << 13)
#define REG_BYPASS_TX_REGULATOR_MASK        (1 << 14)

// REG_82
#define REG_CLKMUX_LOWF_IN                  (1 << 13)

// REG_83
#define POWER_STATE_SHIFT                   8
#define POWER_STATE_MASK                    (0x7 << POWER_STATE_SHIFT)
#define POWER_STATE(n)                      BITFIELD_VAL(POWER_STATE, n)

// REG_84
#define REG_CODEC_EN_BIAS                   (1 << 0)
#define REG_CODEC_EN_BIAS_LP                (1 << 1)
#define REG_CODEC_EN_BIAS_LP_DR             (1 << 2)
#define DIG_PU_CLKMUX_LDO0P9                (1 << 3)
#define REG_PU_OSC                          (1 << 4)
#define REG_CLKMUX_DVDD_SEL                 (1 << 5)
#define REG_CRYSTAL_SEL                     (1 << 6)
#define REG_EXTPLL_SEL                      (1 << 7)
#define REG_CODEC_EN_VCMBUFFER              (1 << 8)
#define REG_CODEC_VCM_EN_LPF                (1 << 9)
#define REG_CODEC_BIAS_LOWV                 (1 << 10)
#define REG_CODEC_BIAS_LOWV_LP              (1 << 11)
#define REG_CODEC_BUF_LOWPOWER              (1 << 12)
#define REG_CODEC_BUF_LOWPOWER2             (1 << 13)
#define REG_CODEC_LP_VCM                    (1 << 14)
#define REG_CODEC_EN_VCM                    (1 << 15)
#define AON_REG_PU_OSC                      REG_PU_OSC

// REG_85
#define REG_CODEC_BUF_LOWVCM_SHIFT          0
#define REG_CODEC_BUF_LOWVCM_MASK           (0x7 << REG_CODEC_BUF_LOWVCM_SHIFT)
#define REG_CODEC_BUF_LOWVCM(n)             BITFIELD_VAL(REG_CODEC_BUF_LOWVCM, n)
#define REG_CODEC_BIAS_IBSEL_SHIFT          4
#define REG_CODEC_BIAS_IBSEL_MASK           (0xF << REG_CODEC_BIAS_IBSEL_SHIFT)
#define REG_CODEC_BIAS_IBSEL(n)             BITFIELD_VAL(REG_CODEC_BIAS_IBSEL, n)
#define REG_CODEC_BIAS_IBSEL_VOICE_SHIFT    8
#define REG_CODEC_BIAS_IBSEL_VOICE_MASK     (0xF << REG_CODEC_BIAS_IBSEL_VOICE_SHIFT)
#define REG_CODEC_BIAS_IBSEL_VOICE(n)       BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_VOICE, n)
#define REG_CODEC_BIAS_IBSEL_TX_SHIFT       12
#define REG_CODEC_BIAS_IBSEL_TX_MASK        (0xF << REG_CODEC_BIAS_IBSEL_TX_SHIFT)
#define REG_CODEC_BIAS_IBSEL_TX(n)          BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_TX, n)

// REG_86
#define REG_CODEC_VCM_LOW_VCM_SHIFT         0
#define REG_CODEC_VCM_LOW_VCM_MASK          (0xF << REG_CODEC_VCM_LOW_VCM_SHIFT)
#define REG_CODEC_VCM_LOW_VCM(n)            BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM, n)
#define REG_CODEC_VCM_LOW_VCM_LPF_SHIFT     4
#define REG_CODEC_VCM_LOW_VCM_LPF_MASK      (0xF << REG_CODEC_VCM_LOW_VCM_LPF_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LPF(n)        BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LPF, n)
#define REG_CODEC_VCM_LOW_VCM_LP_SHIFT      8
#define REG_CODEC_VCM_LOW_VCM_LP_MASK       (0xF << REG_CODEC_VCM_LOW_VCM_LP_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LP(n)         BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LP, n)

// REG_89
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)

// REG_8A
#define REG_POWER_TIMER1_SHIFT              0
#define REG_POWER_TIMER1_MASK               (0x3F << REG_POWER_TIMER1_SHIFT)
#define REG_POWER_TIMER1(n)                 BITFIELD_VAL(REG_POWER_TIMER1, n)
#define REG_POWER_TIMER2_SHIFT              6
#define REG_POWER_TIMER2_MASK               (0x3F << REG_POWER_TIMER2_SHIFT)
#define REG_POWER_TIMER2(n)                 BITFIELD_VAL(REG_POWER_TIMER2, n)
#define REG_POWERUP                         (1 << 12)
#define REG_ISO_EN_ANA2CORE_DR              (1 << 14)
#define REG_ISO_EN_ANA2CORE                 (1 << 15)

// REG_8B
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

// REG_8C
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

// REG_8D
#define REG_CLK_DAC_CODEC_DIG_GATE          (1 << 0)
#define REG_CLK_ADC_6M_CODEC_GATE           (1 << 1)
#define REG_CLK_DAC_CODEC_ANA_GATE          (1 << 3)
#define REG_PU_ANA_MASK                     (1 << 6)
#define CFG_TX_CLK_INV                      (1 << 7)
#define POL_CLK_OSC_ALN                     (1 << 8)
#define REG_REF_192M_CLK_SEL                (1 << 9)
#define REG_REF_1M_CLK_SEL                  (1 << 10)

// REG_91
#define RESERVED_ANA_15_0_SHIFT             0
#define RESERVED_ANA_15_0_MASK              (0xFFFF << RESERVED_ANA_15_0_SHIFT)
#define RESERVED_ANA_15_0(n)                BITFIELD_VAL(RESERVED_ANA_15_0, n)

// REG_92
#define RESERVED_ANA_31_16_SHIFT            0
#define RESERVED_ANA_31_16_MASK             (0xFFFF << RESERVED_ANA_31_16_SHIFT)
#define RESERVED_ANA_31_16(n)               BITFIELD_VAL(RESERVED_ANA_31_16, n)

// REG_93
#define RESERVED_ANA_47_32_SHIFT            0
#define RESERVED_ANA_47_32_MASK             (0xFFFF << RESERVED_ANA_47_32_SHIFT)
#define RESERVED_ANA_47_32(n)               BITFIELD_VAL(RESERVED_ANA_47_32, n)

// REG_94
#define RESERVED_ANA_53_48_SHIFT            0
#define RESERVED_ANA_53_48_MASK             (0x3F << RESERVED_ANA_53_48_SHIFT)
#define RESERVED_ANA_53_48(n)               BITFIELD_VAL(RESERVED_ANA_53_48, n)

// REG_95
#define RESERVED_ANA_LV_SHIFT               0
#define RESERVED_ANA_LV_MASK                (0x3FF << RESERVED_ANA_LV_SHIFT)
#define RESERVED_ANA_LV(n)                  BITFIELD_VAL(RESERVED_ANA_LV, n)

// REG_96
#define RESERVED_DIG_AON_SHIFT              0
#define RESERVED_DIG_AON_MASK               (0xFFFF << RESERVED_DIG_AON_SHIFT)
#define RESERVED_DIG_AON(n)                 BITFIELD_VAL(RESERVED_DIG_AON, n)

// REG_A0
#define REG_RC_OSC_CLK_AGPIO_TEST_SEL       (1 << 0)
#define REG_RC_OSC_EN_BG_CLKRC              (1 << 1)
#define REG_RC_OSC_EN_CLK_24M_OUT_SHIFT     2
#define REG_RC_OSC_EN_CLK_24M_OUT_MASK      (0x3 << REG_RC_OSC_EN_CLK_24M_OUT_SHIFT)
#define REG_RC_OSC_EN_CLK_24M_OUT(n)        BITFIELD_VAL(REG_RC_OSC_EN_CLK_24M_OUT, n)
#define REG_RC_OSC_EN_CLK_ADC_DIG_1M        (1 << 4)
#define REG_RC_OSC_EN_CLK_TO_MUX_192M       (1 << 5)
#define REG_RC_OSC_VCM_SEL                  (1 << 6)
#define REG_RC_OSC_FTRIM_ADJ_SHIFT          7
#define REG_RC_OSC_FTRIM_ADJ_MASK           (0x7 << REG_RC_OSC_FTRIM_ADJ_SHIFT)
#define REG_RC_OSC_FTRIM_ADJ(n)             BITFIELD_VAL(REG_RC_OSC_FTRIM_ADJ, n)
#define REG_CLK_OSC_GATE_EN                 (1 << 10)
#define REG_CLK_RC_1M_GATE_EN               (1 << 11)
#define REG_CLK_RC_192M_GATE_EN             (1 << 12)
#define REG_RC_OSC_EN_CLK192M_DIV_SHIFT     13
#define REG_RC_OSC_EN_CLK192M_DIV_MASK      (0x3 << REG_RC_OSC_EN_CLK192M_DIV_SHIFT)
#define REG_RC_OSC_EN_CLK192M_DIV(n)        BITFIELD_VAL(REG_RC_OSC_EN_CLK192M_DIV, n)

// REG_A1
#define REG_RC_OSC_BYPASS_COUNTER_1M        (1 << 0)
#define REG_RC_OSC_COUNTER_SEL_1M_SHIFT     1
#define REG_RC_OSC_COUNTER_SEL_1M_MASK      (0x7 << REG_RC_OSC_COUNTER_SEL_1M_SHIFT)
#define REG_RC_OSC_COUNTER_SEL_1M(n)        BITFIELD_VAL(REG_RC_OSC_COUNTER_SEL_1M, n)
#define REG_RC_OSC_EN_AGPIO_TEST_1M         (1 << 4)
#define REG_RC_OSC_EN_BG_CLKRC1M            (1 << 5)
#define REG_RC_OSC_EN_CLK_BT1700_DIG_1M     (1 << 6)
#define REG_RC_OSC_EN_DLATCH_1M             (1 << 7)
#define REG_RC_OSC_OSC_FR_1M_SHIFT          8
#define REG_RC_OSC_OSC_FR_1M_MASK           (0x7 << REG_RC_OSC_OSC_FR_1M_SHIFT)
#define REG_RC_OSC_OSC_FR_1M(n)             BITFIELD_VAL(REG_RC_OSC_OSC_FR_1M, n)
#define REG_RC_OSC_PWR_BIT_1M_SHIFT         11
#define REG_RC_OSC_PWR_BIT_1M_MASK          (0x3 << REG_RC_OSC_PWR_BIT_1M_SHIFT)
#define REG_RC_OSC_PWR_BIT_1M(n)            BITFIELD_VAL(REG_RC_OSC_PWR_BIT_1M, n)
#define REG_RC_OSC_VOUT_SEL_1M_SHIFT        13
#define REG_RC_OSC_VOUT_SEL_1M_MASK         (0x7 << REG_RC_OSC_VOUT_SEL_1M_SHIFT)
#define REG_RC_OSC_VOUT_SEL_1M(n)           BITFIELD_VAL(REG_RC_OSC_VOUT_SEL_1M, n)

// REG_A2
#define REG_RC_OSC_BYPASS_COUNTER_192M      (1 << 0)
#define REG_RC_OSC_COUNTER_SEL_192M_SHIFT   1
#define REG_RC_OSC_COUNTER_SEL_192M_MASK    (0x7 << REG_RC_OSC_COUNTER_SEL_192M_SHIFT)
#define REG_RC_OSC_COUNTER_SEL_192M(n)      BITFIELD_VAL(REG_RC_OSC_COUNTER_SEL_192M, n)
#define REG_RC_OSC_EN_AGPIO_TEST_192M       (1 << 4)
#define REG_RC_OSC_EN_BG_CLKRC192M          (1 << 5)
#define REG_RC_OSC_EN_CLK_BT1700_DIG_192M   (1 << 6)
#define REG_RC_OSC_EN_DLATCH_192M           (1 << 7)
#define REG_RC_OSC_OSC_FR_192M_SHIFT        8
#define REG_RC_OSC_OSC_FR_192M_MASK         (0x7 << REG_RC_OSC_OSC_FR_192M_SHIFT)
#define REG_RC_OSC_OSC_FR_192M(n)           BITFIELD_VAL(REG_RC_OSC_OSC_FR_192M, n)
#define REG_RC_OSC_PWR_BIT_192M_SHIFT       11
#define REG_RC_OSC_PWR_BIT_192M_MASK        (0x3 << REG_RC_OSC_PWR_BIT_192M_SHIFT)
#define REG_RC_OSC_PWR_BIT_192M(n)          BITFIELD_VAL(REG_RC_OSC_PWR_BIT_192M, n)
#define REG_RC_OSC_VOUT_SEL_192M_SHIFT      13
#define REG_RC_OSC_VOUT_SEL_192M_MASK       (0x7 << REG_RC_OSC_VOUT_SEL_192M_SHIFT)
#define REG_RC_OSC_VOUT_SEL_192M(n)         BITFIELD_VAL(REG_RC_OSC_VOUT_SEL_192M, n)

// REG_A3
#define REG_RESERVED_RC_SHIFT               0
#define REG_RESERVED_RC_MASK                (0xFF << REG_RESERVED_RC_SHIFT)
#define REG_RESERVED_RC(n)                  BITFIELD_VAL(REG_RESERVED_RC, n)

// REG_A4
#define REG_ANA_VOICE_PU_LDO_1M             (1 << 0)
#define REG_ANA_VOICE_PU_LDO_1M_DR          (1 << 1)
#define REG_ANA_VOICE_PU_OSC_1M             (1 << 2)
#define REG_ANA_VOICE_PU_OSC_1M_DR          (1 << 3)
#define REG_ANA_VOICE_PU_1M_EN              (1 << 4)
#define REG_ANA_VOICE_PU_LDO_192M           (1 << 5)
#define REG_ANA_VOICE_PU_LDO_192M_DR        (1 << 6)
#define REG_ANA_VOICE_PU_OSC_192M           (1 << 7)
#define REG_ANA_VOICE_PU_OSC_192M_DR        (1 << 8)
#define REG_ANA_VOICE_PU_192M_EN            (1 << 9)
#define REG_SOFT_RESETN_1M                  (1 << 10)
#define REG_SOFT_RESETN_192M                (1 << 11)
#define REG_SOFT_RESETN_32K                 (1 << 12)

// REG_A5
#define REG_RC_OSC_BG_R0SEL_SHIFT           0
#define REG_RC_OSC_BG_R0SEL_MASK            (0x3F << REG_RC_OSC_BG_R0SEL_SHIFT)
#define REG_RC_OSC_BG_R0SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R0SEL, n)

// REG_A6
#define REG_RC_OSC_BG_R1SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R1SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R1SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R1SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R1SEL_BASE, n)
#define REG_RC_OSC_BG_R1SEL_SHIFT           6
#define REG_RC_OSC_BG_R1SEL_MASK            (0x3F << REG_RC_OSC_BG_R1SEL_SHIFT)
#define REG_RC_OSC_BG_R1SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R1SEL, n)

// REG_A7
#define REG_RC_OSC_BG_R2SEL_BASE_SHIFT      0
#define REG_RC_OSC_BG_R2SEL_BASE_MASK       (0x3F << REG_RC_OSC_BG_R2SEL_BASE_SHIFT)
#define REG_RC_OSC_BG_R2SEL_BASE(n)         BITFIELD_VAL(REG_RC_OSC_BG_R2SEL_BASE, n)
#define REG_RC_OSC_BG_R2SEL_SHIFT           6
#define REG_RC_OSC_BG_R2SEL_MASK            (0x3F << REG_RC_OSC_BG_R2SEL_SHIFT)
#define REG_RC_OSC_BG_R2SEL(n)              BITFIELD_VAL(REG_RC_OSC_BG_R2SEL, n)

// REG_A8
#define REG_RC_1M_CALIB_EN                  (1 << 0)
#define REG_RC_1M_CALIB_POLAR_SEL           (1 << 1)
#define REG_RC_1M_CALIB_MODE_SHIFT          2
#define REG_RC_1M_CALIB_MODE_MASK           (0x3 << REG_RC_1M_CALIB_MODE_SHIFT)
#define REG_RC_1M_CALIB_MODE(n)             BITFIELD_VAL(REG_RC_1M_CALIB_MODE, n)
#define REG_RC_1M_CALIB_SLOW_CNT_SHIFT      10
#define REG_RC_1M_CALIB_SLOW_CNT_MASK       (0x3F << REG_RC_1M_CALIB_SLOW_CNT_SHIFT)
#define REG_RC_1M_CALIB_SLOW_CNT(n)         BITFIELD_VAL(REG_RC_1M_CALIB_SLOW_CNT, n)

// REG_A9
#define REG_RC_1M_CALIB_GOAL_CNT_15_0_SHIFT 0
#define REG_RC_1M_CALIB_GOAL_CNT_15_0_MASK  (0xFFFF << REG_RC_1M_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_RC_1M_CALIB_GOAL_CNT_15_0(n)    BITFIELD_VAL(REG_RC_1M_CALIB_GOAL_CNT_15_0, n)

// REG_AA
#define REG_RC_1M_CALIB_GOAL_CNT_16         (1 << 0)
#define REG_RC_1M_CALIB_REF_CNT_SHIFT       1
#define REG_RC_1M_CALIB_REF_CNT_MASK        (0x3FF << REG_RC_1M_CALIB_REF_CNT_SHIFT)
#define REG_RC_1M_CALIB_REF_CNT(n)          BITFIELD_VAL(REG_RC_1M_CALIB_REF_CNT, n)
#define REG_RC_1M_CALIB_SLOW_FINE_MASK      (1 << 11)
#define REG_RC_1M_CALIB_THRE_DONE_EN        (1 << 12)
#define REG_RC_1M_CALIB_INIT_SEL            (1 << 13)

// REG_AB
#define REG_RC_1M_CALIB_FTRIM_SHIFT         0
#define REG_RC_1M_CALIB_FTRIM_MASK          (0x3F << REG_RC_1M_CALIB_FTRIM_SHIFT)
#define REG_RC_1M_CALIB_FTRIM(n)            BITFIELD_VAL(REG_RC_1M_CALIB_FTRIM, n)
#define REG_RC_1M_CALIB_FTRIM_DR            (1 << 6)
#define REG_RC_1M_CALIB_FTRIM_FINE_SHIFT    7
#define REG_RC_1M_CALIB_FTRIM_FINE_MASK     (0x1F << REG_RC_1M_CALIB_FTRIM_FINE_SHIFT)
#define REG_RC_1M_CALIB_FTRIM_FINE(n)       BITFIELD_VAL(REG_RC_1M_CALIB_FTRIM_FINE, n)
#define REG_RC_1M_CALIB_FTRIM_FINE_DR       (1 << 12)
#define REG_RC_1M_CALIB_DONE_INTR_EN        (1 << 13)
#define REG_RC_1M_CALIB_DONE_INTR_MASK      (1 << 14)
#define REG_RC_1M_CALIB_DONE_INTR_CLR       (1 << 15)

// REG_AC
#define RC_1M_CALIB_GOAL_CNT_15_0_SHIFT     0
#define RC_1M_CALIB_GOAL_CNT_15_0_MASK      (0xFFFF << RC_1M_CALIB_GOAL_CNT_15_0_SHIFT)
#define RC_1M_CALIB_GOAL_CNT_15_0(n)        BITFIELD_VAL(RC_1M_CALIB_GOAL_CNT_15_0, n)

// REG_AD
#define RC_1M_CALIB_FTRIM_FINE_SHIFT        0
#define RC_1M_CALIB_FTRIM_FINE_MASK         (0x1F << RC_1M_CALIB_FTRIM_FINE_SHIFT)
#define RC_1M_CALIB_FTRIM_FINE(n)           BITFIELD_VAL(RC_1M_CALIB_FTRIM_FINE, n)
#define RC_1M_CALIB_FTRIM_SHIFT             5
#define RC_1M_CALIB_FTRIM_MASK              (0x3F << RC_1M_CALIB_FTRIM_SHIFT)
#define RC_1M_CALIB_FTRIM(n)                BITFIELD_VAL(RC_1M_CALIB_FTRIM, n)
#define RC_1M_CALIB_STATE_SHIFT             11
#define RC_1M_CALIB_STATE_MASK              (0x3 << RC_1M_CALIB_STATE_SHIFT)
#define RC_1M_CALIB_STATE(n)                BITFIELD_VAL(RC_1M_CALIB_STATE, n)
#define RC_1M_CALIB_DONE_RAW_INTR           (1 << 13)
#define RC_1M_CALIB_DONE_INTR               (1 << 14)
#define RC_1M_CALIB_GOAL_CNT_16             (1 << 15)

// REG_AE
#define REG_RC_1M_CALIB_THRE_DONE_SHIFT     0
#define REG_RC_1M_CALIB_THRE_DONE_MASK      (0xFF << REG_RC_1M_CALIB_THRE_DONE_SHIFT)
#define REG_RC_1M_CALIB_THRE_DONE(n)        BITFIELD_VAL(REG_RC_1M_CALIB_THRE_DONE, n)
#define REG_RC_1M_CALIB_CLK_REF_DIV_SHIFT   8
#define REG_RC_1M_CALIB_CLK_REF_DIV_MASK    (0xFF << REG_RC_1M_CALIB_CLK_REF_DIV_SHIFT)
#define REG_RC_1M_CALIB_CLK_REF_DIV(n)      BITFIELD_VAL(REG_RC_1M_CALIB_CLK_REF_DIV, n)

// REG_AF
#define REG_RC_192M_CALIB_EN                (1 << 0)
#define REG_RC_192M_CALIB_POLAR_SEL         (1 << 1)
#define REG_RC_192M_CALIB_MODE_SHIFT        2
#define REG_RC_192M_CALIB_MODE_MASK         (0x3 << REG_RC_192M_CALIB_MODE_SHIFT)
#define REG_RC_192M_CALIB_MODE(n)           BITFIELD_VAL(REG_RC_192M_CALIB_MODE, n)
#define REG_RC_192M_CALIB_SLOW_CNT_SHIFT    10
#define REG_RC_192M_CALIB_SLOW_CNT_MASK     (0x3F << REG_RC_192M_CALIB_SLOW_CNT_SHIFT)
#define REG_RC_192M_CALIB_SLOW_CNT(n)       BITFIELD_VAL(REG_RC_192M_CALIB_SLOW_CNT, n)

// REG_B0
#define REG_RC_192M_CALIB_GOAL_CNT_15_0_SHIFT 0
#define REG_RC_192M_CALIB_GOAL_CNT_15_0_MASK (0xFFFF << REG_RC_192M_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_RC_192M_CALIB_GOAL_CNT_15_0(n)  BITFIELD_VAL(REG_RC_192M_CALIB_GOAL_CNT_15_0, n)

// REG_B1
#define REG_RC_192M_CALIB_GOAL_CNT_16       (1 << 0)
#define REG_RC_192M_CALIB_REF_CNT_SHIFT     1
#define REG_RC_192M_CALIB_REF_CNT_MASK      (0x3FF << REG_RC_192M_CALIB_REF_CNT_SHIFT)
#define REG_RC_192M_CALIB_REF_CNT(n)        BITFIELD_VAL(REG_RC_192M_CALIB_REF_CNT, n)
#define REG_RC_192M_CALIB_SLOW_FINE_MASK    (1 << 11)
#define REG_RC_192M_CALIB_THRE_DONE_EN      (1 << 12)
#define REG_RC_192M_CALIB_INIT_SEL          (1 << 13)

// REG_B2
#define REG_RC_192M_CALIB_FTRIM_SHIFT       0
#define REG_RC_192M_CALIB_FTRIM_MASK        (0x1F << REG_RC_192M_CALIB_FTRIM_SHIFT)
#define REG_RC_192M_CALIB_FTRIM(n)          BITFIELD_VAL(REG_RC_192M_CALIB_FTRIM, n)
#define REG_RC_192M_CALIB_FTRIM_DR          (1 << 5)
#define REG_RC_192M_CALIB_FTRIM_FINE_SHIFT  6
#define REG_RC_192M_CALIB_FTRIM_FINE_MASK   (0x3F << REG_RC_192M_CALIB_FTRIM_FINE_SHIFT)
#define REG_RC_192M_CALIB_FTRIM_FINE(n)     BITFIELD_VAL(REG_RC_192M_CALIB_FTRIM_FINE, n)
#define REG_RC_192M_CALIB_FTRIM_FINE_DR     (1 << 12)
#define REG_RC_192M_CALIB_DONE_INTR_EN      (1 << 13)
#define REG_RC_192M_CALIB_DONE_INTR_MASK    (1 << 14)
#define REG_RC_192M_CALIB_DONE_INTR_CLR     (1 << 15)

// REG_B3
#define RC_192M_CALIB_GOAL_CNT_15_0_SHIFT   0
#define RC_192M_CALIB_GOAL_CNT_15_0_MASK    (0xFFFF << RC_192M_CALIB_GOAL_CNT_15_0_SHIFT)
#define RC_192M_CALIB_GOAL_CNT_15_0(n)      BITFIELD_VAL(RC_192M_CALIB_GOAL_CNT_15_0, n)

// REG_B4
#define RC_192M_CALIB_FTRIM_FINE_SHIFT      0
#define RC_192M_CALIB_FTRIM_FINE_MASK       (0x3F << RC_192M_CALIB_FTRIM_FINE_SHIFT)
#define RC_192M_CALIB_FTRIM_FINE(n)         BITFIELD_VAL(RC_192M_CALIB_FTRIM_FINE, n)
#define RC_192M_CALIB_FTRIM_SHIFT           6
#define RC_192M_CALIB_FTRIM_MASK            (0x1F << RC_192M_CALIB_FTRIM_SHIFT)
#define RC_192M_CALIB_FTRIM(n)              BITFIELD_VAL(RC_192M_CALIB_FTRIM, n)
#define RC_192M_CALIB_STATE_SHIFT           11
#define RC_192M_CALIB_STATE_MASK            (0x3 << RC_192M_CALIB_STATE_SHIFT)
#define RC_192M_CALIB_STATE(n)              BITFIELD_VAL(RC_192M_CALIB_STATE, n)
#define RC_192M_CALIB_DONE_RAW_INTR         (1 << 13)
#define RC_192M_CALIB_DONE_INTR             (1 << 14)
#define RC_192M_CALIB_GOAL_CNT_16           (1 << 15)

// REG_B5
#define REG_RC_192M_CALIB_THRE_DONE_SHIFT   0
#define REG_RC_192M_CALIB_THRE_DONE_MASK    (0xFF << REG_RC_192M_CALIB_THRE_DONE_SHIFT)
#define REG_RC_192M_CALIB_THRE_DONE(n)      BITFIELD_VAL(REG_RC_192M_CALIB_THRE_DONE, n)
#define REG_RC_192M_CALIB_CLK_REF_DIV_SHIFT 8
#define REG_RC_192M_CALIB_CLK_REF_DIV_MASK  (0xFF << REG_RC_192M_CALIB_CLK_REF_DIV_SHIFT)
#define REG_RC_192M_CALIB_CLK_REF_DIV(n)    BITFIELD_VAL(REG_RC_192M_CALIB_CLK_REF_DIV, n)

// REG_B6
#define REG_RC_OSC_EN_CLK_PMU_DIG_1M        (1 << 0)
#define REG_RC_OSC_IBIT_LDO_192M_SHIFT      1
#define REG_RC_OSC_IBIT_LDO_192M_MASK       (0x7 << REG_RC_OSC_IBIT_LDO_192M_SHIFT)
#define REG_RC_OSC_IBIT_LDO_192M(n)         BITFIELD_VAL(REG_RC_OSC_IBIT_LDO_192M, n)
#define REG_RC_OSC_LOWV_LDO_192M_SHIFT      4
#define REG_RC_OSC_LOWV_LDO_192M_MASK       (0x3 << REG_RC_OSC_LOWV_LDO_192M_SHIFT)
#define REG_RC_OSC_LOWV_LDO_192M(n)         BITFIELD_VAL(REG_RC_OSC_LOWV_LDO_192M, n)
#define REG_RC_OSC_LOWV_LOAD_LDO_192M_SHIFT 6
#define REG_RC_OSC_LOWV_LOAD_LDO_192M_MASK  (0x3 << REG_RC_OSC_LOWV_LOAD_LDO_192M_SHIFT)
#define REG_RC_OSC_LOWV_LOAD_LDO_192M(n)    BITFIELD_VAL(REG_RC_OSC_LOWV_LOAD_LDO_192M, n)
#define REG_RC_OSC_VCM_SEL_LDO_192M         (1 << 9)
#define REG_RC_OSC_PWR_BIT_LDO_192M         (1 << 10)
#define REG_RC_OSC_R_SEL_LDO_192M_SHIFT     11
#define REG_RC_OSC_R_SEL_LDO_192M_MASK      (0x7 << REG_RC_OSC_R_SEL_LDO_192M_SHIFT)
#define REG_RC_OSC_R_SEL_LDO_192M(n)        BITFIELD_VAL(REG_RC_OSC_R_SEL_LDO_192M, n)

// REG_B7
#define REG_PU_RC_CALIB_OSC_1M_MASK         (1 << 0)
#define REG_PU_RC_CALIB_OSC_192M_MASK       (1 << 1)
#define CFG_BT_TRIG_PU_OSC                  (1 << 11)
#define REG_VOICE_PU_LDO_DR                 (1 << 12)
#define REG_VOICE_PU_LDO                    (1 << 13)
#define REG_VOICE_PU_OSC_DR                 (1 << 14)
#define REG_VOICE_PU_OSC                    (1 << 15)

// REG_B8
#define REG_RC_192M_CALIB_RE_MODE           (1 << 0)
#define REG_RC_192M_CALIB_32K_TIME_SHIFT    1
#define REG_RC_192M_CALIB_32K_TIME_MASK     (0x7FFF << REG_RC_192M_CALIB_32K_TIME_SHIFT)
#define REG_RC_192M_CALIB_32K_TIME(n)       BITFIELD_VAL(REG_RC_192M_CALIB_32K_TIME, n)

// REG_B9
#define PU_RC_192M_32K_CALIB_STOP_CLR       (1 << 0)
#define RC_192M_CALIB_FTRIM_BUF_SHIFT       1
#define RC_192M_CALIB_FTRIM_BUF_MASK        (0x1F << RC_192M_CALIB_FTRIM_BUF_SHIFT)
#define RC_192M_CALIB_FTRIM_BUF(n)          BITFIELD_VAL(RC_192M_CALIB_FTRIM_BUF, n)
#define RC_192M_CALIB_FTRIM_FINE_BUF_SHIFT  6
#define RC_192M_CALIB_FTRIM_FINE_BUF_MASK   (0x3F << RC_192M_CALIB_FTRIM_FINE_BUF_SHIFT)
#define RC_192M_CALIB_FTRIM_FINE_BUF(n)     BITFIELD_VAL(RC_192M_CALIB_FTRIM_FINE_BUF, n)
#define RC_192M_CALIB_32K_STATE_SHIFT       12
#define RC_192M_CALIB_32K_STATE_MASK        (0x3 << RC_192M_CALIB_32K_STATE_SHIFT)
#define RC_192M_CALIB_32K_STATE(n)          BITFIELD_VAL(RC_192M_CALIB_32K_STATE, n)

// REG_BA
#define RC_32K_CALIB_DR_192M                (1 << 0)
#define REG_RC_32K_CALIB_192M               (1 << 1)
#define REG_32K_CALIB_BEGIN_DELAY_192M_SHIFT 2
#define REG_32K_CALIB_BEGIN_DELAY_192M_MASK (0xF << REG_32K_CALIB_BEGIN_DELAY_192M_SHIFT)
#define REG_32K_CALIB_BEGIN_DELAY_192M(n)   BITFIELD_VAL(REG_32K_CALIB_BEGIN_DELAY_192M, n)

// REG_BB
#define REG_RC_1M_CALIB_RE_MODE             (1 << 0)
#define REG_RC_1M_CALIB_32K_TIME_SHIFT      1
#define REG_RC_1M_CALIB_32K_TIME_MASK       (0x7FFF << REG_RC_1M_CALIB_32K_TIME_SHIFT)
#define REG_RC_1M_CALIB_32K_TIME(n)         BITFIELD_VAL(REG_RC_1M_CALIB_32K_TIME, n)

// REG_BC
#define PU_RC_1M_32K_CALIB_STOP_CLR         (1 << 0)
#define RC_1M_CALIB_FTRIM_BUF_SHIFT         1
#define RC_1M_CALIB_FTRIM_BUF_MASK          (0x3F << RC_1M_CALIB_FTRIM_BUF_SHIFT)
#define RC_1M_CALIB_FTRIM_BUF(n)            BITFIELD_VAL(RC_1M_CALIB_FTRIM_BUF, n)
#define RC_1M_CALIB_FTRIM_FINE_BUF_SHIFT    7
#define RC_1M_CALIB_FTRIM_FINE_BUF_MASK     (0x1F << RC_1M_CALIB_FTRIM_FINE_BUF_SHIFT)
#define RC_1M_CALIB_FTRIM_FINE_BUF(n)       BITFIELD_VAL(RC_1M_CALIB_FTRIM_FINE_BUF, n)
#define RC_1M_CALIB_32K_STATE_SHIFT         12
#define RC_1M_CALIB_32K_STATE_MASK          (0x3 << RC_1M_CALIB_32K_STATE_SHIFT)
#define RC_1M_CALIB_32K_STATE(n)            BITFIELD_VAL(RC_1M_CALIB_32K_STATE, n)

// REG_BD
#define RC_32K_CALIB_DR_1M                  (1 << 0)
#define REG_RC_32K_CALIB_1M                 (1 << 1)
#define REG_32K_CALIB_BEGIN_DELAY_1M_SHIFT  2
#define REG_32K_CALIB_BEGIN_DELAY_1M_MASK   (0xF << REG_32K_CALIB_BEGIN_DELAY_1M_SHIFT)
#define REG_32K_CALIB_BEGIN_DELAY_1M(n)     BITFIELD_VAL(REG_32K_CALIB_BEGIN_DELAY_1M, n)

#endif


