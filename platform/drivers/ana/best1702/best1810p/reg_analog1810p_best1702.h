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
#ifndef __REG_ANALOG1810P_BEST1702_H__
#define __REG_ANALOG1810P_BEST1702_H__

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

    ANA_REG_100 = 0x100,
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
};

// REG_000
#define REVID_SHIFT                         0
#define REVID_MASK                          (0xF << REVID_SHIFT)
#define REVID(n)                            BITFIELD_VAL(REVID, n)
#define CHIPID_SHIFT                        4
#define CHIPID_MASK                         (0xFFF << CHIPID_SHIFT)
#define CHIPID(n)                           BITFIELD_VAL(CHIPID, n)

// REG_001
#define REG_CLKMUX_FLL_SEL                  (1 << 0)
#define REG_CLKMUX_LDO_VSEL_SHIFT           1
#define REG_CLKMUX_LDO_VSEL_MASK            (0x7 << REG_CLKMUX_LDO_VSEL_SHIFT)
#define REG_CLKMUX_LDO_VSEL(n)              BITFIELD_VAL(REG_CLKMUX_LDO_VSEL, n)
#define REG_CLKMUX_LOWF_IN                  (1 << 4)
#define REG_CLKMUX_LDO_HP                   (1 << 5)
#define REG_CODEC_BIAS_IBSEL_SHIFT          6
#define REG_CODEC_BIAS_IBSEL_MASK           (0xF << REG_CODEC_BIAS_IBSEL_SHIFT)
#define REG_CODEC_BIAS_IBSEL(n)             BITFIELD_VAL(REG_CODEC_BIAS_IBSEL, n)
#define REG_CODEC_BIAS_IBSEL_TX_SHIFT       10
#define REG_CODEC_BIAS_IBSEL_TX_MASK        (0xF << REG_CODEC_BIAS_IBSEL_TX_SHIFT)
#define REG_CODEC_BIAS_IBSEL_TX(n)          BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_TX, n)
#define REG_PU_CLKMUX_LDO0P9                (1 << 14)
#define REG_CLKMUX_DVDD_SEL                 (1 << 15)

// REG_002
#define REG_CODEC_BIAS_IBSEL_VOICE_SHIFT    0
#define REG_CODEC_BIAS_IBSEL_VOICE_MASK     (0xF << REG_CODEC_BIAS_IBSEL_VOICE_SHIFT)
#define REG_CODEC_BIAS_IBSEL_VOICE(n)       BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_VOICE, n)
#define REG_CODEC_BIAS_IBSEL_LP_RSEL_SHIFT  4
#define REG_CODEC_BIAS_IBSEL_LP_RSEL_MASK   (0x3 << REG_CODEC_BIAS_IBSEL_LP_RSEL_SHIFT)
#define REG_CODEC_BIAS_IBSEL_LP_RSEL(n)     BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_LP_RSEL, n)
#define REG_CODEC_BIAS_IBSEL_RSEL_SHIFT     6
#define REG_CODEC_BIAS_IBSEL_RSEL_MASK      (0x3 << REG_CODEC_BIAS_IBSEL_RSEL_SHIFT)
#define REG_CODEC_BIAS_IBSEL_RSEL(n)        BITFIELD_VAL(REG_CODEC_BIAS_IBSEL_RSEL, n)
#define REG_CODEC_BIAS_LOWV                 (1 << 8)
#define REG_CODEC_BIAS_LOWV_LP_SHIFT        9
#define REG_CODEC_BIAS_LOWV_LP_MASK         (0x3 << REG_CODEC_BIAS_LOWV_LP_SHIFT)
#define REG_CODEC_BIAS_LOWV_LP(n)           BITFIELD_VAL(REG_CODEC_BIAS_LOWV_LP, n)
#define REG_CODEC_EN_BIAS                   (1 << 11)
#define REG_CODEC_EN_BIAS_LP                (1 << 12)
#define REG_CODEC_BUF_IBIT_SHIFT            13
#define REG_CODEC_BUF_IBIT_MASK             (0x7 << REG_CODEC_BUF_IBIT_SHIFT)
#define REG_CODEC_BUF_IBIT(n)               BITFIELD_VAL(REG_CODEC_BUF_IBIT, n)

// REG_003
#define REG_CODEC_BUF_LOWPOWER              (1 << 0)
#define REG_CODEC_BUF_LOWPOWER2             (1 << 1)
#define REG_CODEC_BUF_LOWVCM_SHIFT          2
#define REG_CODEC_BUF_LOWVCM_MASK           (0x7 << REG_CODEC_BUF_LOWVCM_SHIFT)
#define REG_CODEC_BUF_LOWVCM(n)             BITFIELD_VAL(REG_CODEC_BUF_LOWVCM, n)
#define REG_CODEC_BUF_RSEL                  (1 << 5)
#define REG_CLKMUX_RSTN                     (1 << 6)
#define REG_CODEC_EN_VCM                    (1 << 7)
#define REG_CODEC_EN_VCMBUFFER              (1 << 8)
#define REG_CODEC_LP_VCM                    (1 << 9)

// REG_004
#define REG_CODEC_VCM_LOW_VCM_SHIFT         0
#define REG_CODEC_VCM_LOW_VCM_MASK          (0xF << REG_CODEC_VCM_LOW_VCM_SHIFT)
#define REG_CODEC_VCM_LOW_VCM(n)            BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM, n)
#define REG_CODEC_VCM_LOW_VCM_LP_SHIFT      4
#define REG_CODEC_VCM_LOW_VCM_LP_MASK       (0xF << REG_CODEC_VCM_LOW_VCM_LP_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LP(n)         BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LP, n)
#define REG_CODEC_VCM_LOW_VCM_LPF_SHIFT     8
#define REG_CODEC_VCM_LOW_VCM_LPF_MASK      (0xF << REG_CODEC_VCM_LOW_VCM_LPF_SHIFT)
#define REG_CODEC_VCM_LOW_VCM_LPF(n)        BITFIELD_VAL(REG_CODEC_VCM_LOW_VCM_LPF, n)
#define REG_CODEC_VCM_EN_LPF                (1 << 12)

// REG_005
#define REG_CODEC_TEST_SEL_SHIFT            0
#define REG_CODEC_TEST_SEL_MASK             (0xF << REG_CODEC_TEST_SEL_SHIFT)
#define REG_CODEC_TEST_SEL(n)               BITFIELD_VAL(REG_CODEC_TEST_SEL, n)
#define REG_LPO_SEL                         (1 << 4)
#define REG_CRYSTAL_SEL                     (1 << 5)
#define REG_EXTPLL_SEL                      (1 << 6)
#define REG_EN_CLK_CLASSD24M                (1 << 7)
#define REG_EN_CLKDAC                       (1 << 8)
#define REG_EN_CLKADC                       (1 << 9)
#define GPIO_RX_ISO                         (1 << 10)
#define IO_CODEC_TX_EN                      (1 << 11)
#define REG_EN_48M_SDIO                     (1 << 12)

// REG_006
#define REG_PDM_DATA_TX_BUF_SEL_SHIFT       0
#define REG_PDM_DATA_TX_BUF_SEL_MASK        (0x7 << REG_PDM_DATA_TX_BUF_SEL_SHIFT)
#define REG_PDM_DATA_TX_BUF_SEL(n)          BITFIELD_VAL(REG_PDM_DATA_TX_BUF_SEL, n)
#define REG_PDM_TX_ENB                      (1 << 3)
#define REG_PDM_EN                          (1 << 4)
#define REG_PU_OSC                          (1 << 10)
#define EN_CLK_CLASSD3M                     (1 << 11)
#define CODEC_IO_DRV_SEL_SHIFT              12
#define CODEC_IO_DRV_SEL_MASK               (0xF << CODEC_IO_DRV_SEL_SHIFT)
#define CODEC_IO_DRV_SEL(n)                 BITFIELD_VAL(CODEC_IO_DRV_SEL, n)

// REG_007
#define FLL_CALIB_DONE_RAW_INTR             (1 << 3)
#define FLL_CALIB_DONE_INTR                 (1 << 4)
#define RCOSC_CALIB_DONE_INTR               (1 << 5)
#define CAP_SENSOR_INTR                     (1 << 6)

// REG_008
#define RESERVED_DIG_15_0_SHIFT             0
#define RESERVED_DIG_15_0_MASK              (0xFFFF << RESERVED_DIG_15_0_SHIFT)
#define RESERVED_DIG_15_0(n)                BITFIELD_VAL(RESERVED_DIG_15_0, n)

// REG_009
#define RESERVED_DIG_31_16_SHIFT            0
#define RESERVED_DIG_31_16_MASK             (0xFFFF << RESERVED_DIG_31_16_SHIFT)
#define RESERVED_DIG_31_16(n)               BITFIELD_VAL(RESERVED_DIG_31_16, n)

// REG_00A
#define CHIP_ADDR_I2C_SHIFT                 0
#define CHIP_ADDR_I2C_MASK                  (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                    BITFIELD_VAL(CHIP_ADDR_I2C, n)

// REG_00B
#define RESERVED_ANA_15_0_SHIFT             0
#define RESERVED_ANA_15_0_MASK              (0xFFFF << RESERVED_ANA_15_0_SHIFT)
#define RESERVED_ANA_15_0(n)                BITFIELD_VAL(RESERVED_ANA_15_0, n)

// REG_00C
#define RESERVED_ANA_31_16_SHIFT            0
#define RESERVED_ANA_31_16_MASK             (0xFFFF << RESERVED_ANA_31_16_SHIFT)
#define RESERVED_ANA_31_16(n)               BITFIELD_VAL(RESERVED_ANA_31_16, n)

// REG_00D
#define RESERVED_ANA_47_32_SHIFT            0
#define RESERVED_ANA_47_32_MASK             (0xFFFF << RESERVED_ANA_47_32_SHIFT)
#define RESERVED_ANA_47_32(n)               BITFIELD_VAL(RESERVED_ANA_47_32, n)

// REG_00E
#define RESERVED_ANA_55_48_SHIFT            0
#define RESERVED_ANA_55_48_MASK             (0xFF << RESERVED_ANA_55_48_SHIFT)
#define RESERVED_ANA_55_48(n)               BITFIELD_VAL(RESERVED_ANA_55_48, n)

// REG_00F
#define REG_CDC_MEM_ISO_EN_DR               (1 << 0)
#define REG_CDC_MEM_ISO_EN                  (1 << 1)
#define CDC_SPI2_TX_BUF_SEL_SHIFT           2
#define CDC_SPI2_TX_BUF_SEL_MASK            (0x7 << CDC_SPI2_TX_BUF_SEL_SHIFT)
#define CDC_SPI2_TX_BUF_SEL(n)              BITFIELD_VAL(CDC_SPI2_TX_BUF_SEL, n)
#define CDC_SPI_TX_BUF_SEL_SHIFT            5
#define CDC_SPI_TX_BUF_SEL_MASK             (0x7 << CDC_SPI_TX_BUF_SEL_SHIFT)
#define CDC_SPI_TX_BUF_SEL(n)               BITFIELD_VAL(CDC_SPI_TX_BUF_SEL, n)
#define REG_CLK_PDM_DIV_BYPASS              (1 << 13)
#define REG_CLK_SARADC_POL                  (1 << 14)
#define REG_CLK_PDM_POL                     (1 << 15)

// REG_010
#define REG_CLK_6M_CODEC_SAR_EN             (1 << 0)
#define REG_CLK_6M_SAR_EN                   (1 << 1)
#define REG_CLK_6M_SAR_CODEC_SEL            (1 << 2)
#define REG_CLK_SAR_FILTER_DIV_SHIFT        3
#define REG_CLK_SAR_FILTER_DIV_MASK         (0xF << REG_CLK_SAR_FILTER_DIV_SHIFT)
#define REG_CLK_SAR_FILTER_DIV(n)           BITFIELD_VAL(REG_CLK_SAR_FILTER_DIV, n)
#define REG_CLK_SAR_FILTER_SEL              (1 << 7)
#define REG_SOFT_RESETN_SAR                 (1 << 8)
#define REG_CLK_SARADC_ANA_SEL              (1 << 9)
#define REG_CLK_PDM_EN                      (1 << 10)
#define REG_SOFT_RESETN_PDM                 (1 << 11)
#define REG_CLK_PDM_6M_SEL                  (1 << 12)
#define REG_CLK_PDM_IN_SEL                  (1 << 13)
#define REG_CLK_SAR_SEL_PDM                 (1 << 14)
#define REG_CLK_SAR_INT_BYPASS              (1 << 15)

// REG_011
#define REG_CLK_OSC_FLL_REF_EN              (1 << 0)
#define REG_CLK_OSC_FLL_REF_DIV_SHIFT       1
#define REG_CLK_OSC_FLL_REF_DIV_MASK        (0xFF << REG_CLK_OSC_FLL_REF_DIV_SHIFT)
#define REG_CLK_OSC_FLL_REF_DIV(n)          BITFIELD_VAL(REG_CLK_OSC_FLL_REF_DIV, n)
#define REG_REF_FLL_CLK_SEL                 (1 << 9)
#define REG_FLL_CLK_CALIB_6M_DIG_EN         (1 << 10)
#define REG_SOFT_RESETN_FLL                 (1 << 11)
#define REG_CLK_PDM_DIV_SHIFT               12
#define REG_CLK_PDM_DIV_MASK                (0xF << REG_CLK_PDM_DIV_SHIFT)
#define REG_CLK_PDM_DIV(n)                  BITFIELD_VAL(REG_CLK_PDM_DIV, n)

// REG_012
#define REG_CLK_OSC_RC_REF_EN               (1 << 0)
#define REG_CLK_OSC_RC_REF_DIV_SHIFT        1
#define REG_CLK_OSC_RC_REF_DIV_MASK         (0xFF << REG_CLK_OSC_RC_REF_DIV_SHIFT)
#define REG_CLK_OSC_RC_REF_DIV(n)           BITFIELD_VAL(REG_CLK_OSC_RC_REF_DIV, n)
#define REG_REF_RC_CLK_SEL                  (1 << 9)
#define REG_RCOSC_CLK_CALIB_6M_DIG_EN       (1 << 10)
#define REG_SOFT_RESETN_RCOSC               (1 << 11)
#define REG_CLK_CI2S_CLKIN_SEL              (1 << 12)
#define REG_CLK_CI2S_SAR_SEL                (1 << 13)
#define REG_CLK_CI2S_ADC_SEL                (1 << 14)

// REG_013
#define REG_CLK_OSC_CI2S_DIV_SHIFT          0
#define REG_CLK_OSC_CI2S_DIV_MASK           (0x1FF << REG_CLK_OSC_CI2S_DIV_SHIFT)
#define REG_CLK_OSC_CI2S_DIV(n)             BITFIELD_VAL(REG_CLK_OSC_CI2S_DIV, n)
#define REG_CLK_CI2S_OSC_SEL                (1 << 9)
#define REG_CLK_CI2S_IN_BUF_POL             (1 << 10)
#define REG_CLK_CI2S_EN                     (1 << 11)
#define REG_CLK_CI2S_TX_POL                 (1 << 12)
#define REG_SOFT_RESETN_CI2S                (1 << 13)
#define REG_CLK_CI2S_OUT_EN                 (1 << 14)
#define REG_CLK_CI2S_OUT_POL                (1 << 15)

// REG_014
#define REG_SEL_CAPSENSOR_OSC               (1 << 0)
#define REG_CFG_CAPSENSOR_DIV_SHIFT         1
#define REG_CFG_CAPSENSOR_DIV_MASK          (0x7FF << REG_CFG_CAPSENSOR_DIV_SHIFT)
#define REG_CFG_CAPSENSOR_DIV(n)            BITFIELD_VAL(REG_CFG_CAPSENSOR_DIV, n)
#define REG_CLK_CAPSENSOR_GATE_EN           (1 << 12)
#define REG_CLK_32K_CAPSENSOR_GATE_EN       (1 << 13)
#define SOFT_RESETN_CAPSENSOR               (1 << 14)
#define SOFT_RESETN_CAPSENSOR_REG           (1 << 15)

// REG_015
#define REG_PU_RC_PMU_FLL_MASK              (1 << 0)
#define REG_PU_RC_PMU_RCOSC_MASK            (1 << 1)
#define REG_SINC2_BYPASS                    (1 << 2)

// REG_016
#define REG_PGA_BYPASS                      (1 << 0)
#define REG_PGA_CC_SEL                      (1 << 1)
#define REG_PGA_CFB_SEL_SHIFT               2
#define REG_PGA_CFB_SEL_MASK                (0xF << REG_PGA_CFB_SEL_SHIFT)
#define REG_PGA_CFB_SEL(n)                  BITFIELD_VAL(REG_PGA_CFB_SEL, n)
#define REG_PGA_EN                          (1 << 6)
#define REG_PGA_GAIN_SHIFT                  7
#define REG_PGA_GAIN_MASK                   (0x7 << REG_PGA_GAIN_SHIFT)
#define REG_PGA_GAIN(n)                     BITFIELD_VAL(REG_PGA_GAIN, n)
#define REG_PGA_IBIT_IN1_SHIFT              10
#define REG_PGA_IBIT_IN1_MASK               (0x7 << REG_PGA_IBIT_IN1_SHIFT)
#define REG_PGA_IBIT_IN1(n)                 BITFIELD_VAL(REG_PGA_IBIT_IN1, n)
#define REG_PGA_IBIT_IN2_SHIFT              13
#define REG_PGA_IBIT_IN2_MASK               (0x7 << REG_PGA_IBIT_IN2_SHIFT)
#define REG_PGA_IBIT_IN2(n)                 BITFIELD_VAL(REG_PGA_IBIT_IN2, n)

// REG_017
#define REG_PGA_OFFSET_CAL_EN               (1 << 0)
#define REG_PGA_PRE_CHARGE                  (1 << 1)
#define REG_PGA_PU_CHOP                     (1 << 2)
#define REG_PGA_RES_BIT_SHIFT               3
#define REG_PGA_RES_BIT_MASK                (0x3 << REG_PGA_RES_BIT_SHIFT)
#define REG_PGA_RES_BIT(n)                  BITFIELD_VAL(REG_PGA_RES_BIT, n)
#define REG_PGA_RESET                       (1 << 5)
#define REG_PGA_RFB_EN                      (1 << 6)
#define REG_PGA_RFB_HALF                    (1 << 7)
#define REG_PGA_RIN_HALF                    (1 << 8)

// REG_020
#define REG_CI2S_EN                         (1 << 0)
#define REG_CI2S_CLK_EN                     (1 << 1)
#define REG_CI2S_TX_EN                      (1 << 2)
#define REG_CI2S_TXCH_EN                    (1 << 4)
#define REG_CI2S_CLK_WORD_SIZE_SHIFT        12
#define REG_CI2S_CLK_WORD_SIZE_MASK         (0x3 << REG_CI2S_CLK_WORD_SIZE_SHIFT)
#define REG_CI2S_CLK_WORD_SIZE(n)           BITFIELD_VAL(REG_CI2S_CLK_WORD_SIZE, n)
#define REG_CI2S_MSTN_SLV_MODE              (1 << 14)
#define REG_CI2S_TDM_TX_EDGE                (1 << 15)

// REG_021
#define REG_CI2S_TDM_EN                     (1 << 0)
#define REG_CI2S_TDM_MODE                   (1 << 1)
#define REG_CI2S_TDM_WS_NEGEDGE             (1 << 2)
#define REG_CI2S_TDM_FRAME_WIDTH_SHIFT      3
#define REG_CI2S_TDM_FRAME_WIDTH_MASK       (0x7 << REG_CI2S_TDM_FRAME_WIDTH_SHIFT)
#define REG_CI2S_TDM_FRAME_WIDTH(n)         BITFIELD_VAL(REG_CI2S_TDM_FRAME_WIDTH, n)
#define REG_CI2S_TDM_WS_WIDTH_SHIFT         6
#define REG_CI2S_TDM_WS_WIDTH_MASK          (0x7 << REG_CI2S_TDM_WS_WIDTH_SHIFT)
#define REG_CI2S_TDM_WS_WIDTH(n)            BITFIELD_VAL(REG_CI2S_TDM_WS_WIDTH, n)
#define REG_CI2S_TDM_SLOT_WIDTH_SHIFT       9
#define REG_CI2S_TDM_SLOT_WIDTH_MASK        (0x3 << REG_CI2S_TDM_SLOT_WIDTH_SHIFT)
#define REG_CI2S_TDM_SLOT_WIDTH(n)          BITFIELD_VAL(REG_CI2S_TDM_SLOT_WIDTH, n)
#define REG_CI2S_TDM_DATA_OFFSET_SHIFT      11
#define REG_CI2S_TDM_DATA_OFFSET_MASK       (0x1F << REG_CI2S_TDM_DATA_OFFSET_SHIFT)
#define REG_CI2S_TDM_DATA_OFFSET(n)         BITFIELD_VAL(REG_CI2S_TDM_DATA_OFFSET, n)

// REG_022
#define REG_CI2S_CLK_GATE_SHIFT             0
#define REG_CI2S_CLK_GATE_MASK              (0x7 << REG_CI2S_CLK_GATE_SHIFT)
#define REG_CI2S_CLK_GATE(n)                BITFIELD_VAL(REG_CI2S_CLK_GATE, n)
#define REG_CI2S_DATA_OFFSET_SHIFT          3
#define REG_CI2S_DATA_OFFSET_MASK           (0xF << REG_CI2S_DATA_OFFSET_SHIFT)
#define REG_CI2S_DATA_OFFSET(n)             BITFIELD_VAL(REG_CI2S_DATA_OFFSET, n)
#define REG_CI2S_TX_DM_SHIFT                7
#define REG_CI2S_TX_DM_MASK                 (0x7 << REG_CI2S_TX_DM_SHIFT)
#define REG_CI2S_TX_DM(n)                   BITFIELD_VAL(REG_CI2S_TX_DM, n)
#define REG_CI2S_POP_POL                    (1 << 10)
#define REG_CI2S_RATE_SEL_SHIFT             13
#define REG_CI2S_RATE_SEL_MASK              (0x7 << REG_CI2S_RATE_SEL_SHIFT)
#define REG_CI2S_RATE_SEL(n)                BITFIELD_VAL(REG_CI2S_RATE_SEL, n)

// REG_030
#define REG_SAR_INIT_CALI_BIT_SHIFT         0
#define REG_SAR_INIT_CALI_BIT_MASK          (0x1F << REG_SAR_INIT_CALI_BIT_SHIFT)
#define REG_SAR_INIT_CALI_BIT(n)            BITFIELD_VAL(REG_SAR_INIT_CALI_BIT, n)
#define REG_SAR_CALI                        (1 << 5)
#define REG_SAR_CALI_CNT_SHIFT              6
#define REG_SAR_CALI_CNT_MASK               (0xF << REG_SAR_CALI_CNT_SHIFT)
#define REG_SAR_CALI_CNT(n)                 BITFIELD_VAL(REG_SAR_CALI_CNT, n)
#define REG_SAR_CALI_LSB_SCRN               (1 << 10)
#define REG_SAR_WEIGHT_DR                   (1 << 11)
#define REG_SAR_VREF_PULLDOWN               (1 << 12)

// REG_031
#define CLK_SARADC_CODEC_INV                (1 << 0)
#define REG_CLK_SAR_MUX                     (1 << 1)
#define REG_SAR_OFFSET_DR                   (1 << 2)
#define REG_SAR_OFFSET_P_SHIFT              3
#define REG_SAR_OFFSET_P_MASK               (0x1F << REG_SAR_OFFSET_P_SHIFT)
#define REG_SAR_OFFSET_P(n)                 BITFIELD_VAL(REG_SAR_OFFSET_P, n)
#define REG_SAR_OFFSET_N_SHIFT              8
#define REG_SAR_OFFSET_N_MASK               (0x1F << REG_SAR_OFFSET_N_SHIFT)
#define REG_SAR_OFFSET_N(n)                 BITFIELD_VAL(REG_SAR_OFFSET_N, n)
#define REG_SAR_DELAY_CMP                   (1 << 13)
#define REG_SAR_HIGH_DVDD_EN                (1 << 14)

// REG_032
#define REG_SAR_PGA_EN_IN                   (1 << 0)
#define REG_SAR_DIFF_EN_IN_DR               (1 << 1)
#define REG_SAR_DIFF_EN_IN_REG              (1 << 2)
#define REG_SAR_ADC_OFFSET_DR               (1 << 8)

// REG_033
#define REG_SAR_ADC_OFFSET_SHIFT            0
#define REG_SAR_ADC_OFFSET_MASK             (0xFFFF << REG_SAR_ADC_OFFSET_SHIFT)
#define REG_SAR_ADC_OFFSET(n)               BITFIELD_VAL(REG_SAR_ADC_OFFSET, n)

// REG_034
#define REG_SAR_VCMBUF_I_SEL                (1 << 0)
#define REG_SAR_PU_AVDD18                   (1 << 1)
#define REG_SAR_EN_VREF_LP                  (1 << 2)
#define REG_SAR_HIGH_PW_CMP_SHIFT           3
#define REG_SAR_HIGH_PW_CMP_MASK            (0x3 << REG_SAR_HIGH_PW_CMP_SHIFT)
#define REG_SAR_HIGH_PW_CMP(n)              BITFIELD_VAL(REG_SAR_HIGH_PW_CMP, n)
#define REG_SAR_DELAY_BIT_SHIFT             5
#define REG_SAR_DELAY_BIT_MASK              (0x7 << REG_SAR_DELAY_BIT_SHIFT)
#define REG_SAR_DELAY_BIT(n)                BITFIELD_VAL(REG_SAR_DELAY_BIT, n)

// REG_035
#define SAR_DOUT_SHIFT                      0
#define SAR_DOUT_MASK                       (0xFFFF << SAR_DOUT_SHIFT)
#define SAR_DOUT(n)                         BITFIELD_VAL(SAR_DOUT, n)

// REG_036
#define SAR_RAW_DATA_8_B_SHIFT              0
#define SAR_RAW_DATA_8_B_MASK               (0x1FF << SAR_RAW_DATA_8_B_SHIFT)
#define SAR_RAW_DATA_8_B(n)                 BITFIELD_VAL(SAR_RAW_DATA_8_B, n)

// REG_037
#define SAR_RAW_DATA_B_SHIFT                0
#define SAR_RAW_DATA_B_MASK                 (0x1FF << SAR_RAW_DATA_B_SHIFT)
#define SAR_RAW_DATA_B(n)                   BITFIELD_VAL(SAR_RAW_DATA_B, n)
#define CODEC_SARADC_CH_0                   (1 << 9)

// REG_038
#define CODEC_SARADC_CH_16_1_SHIFT          0
#define CODEC_SARADC_CH_16_1_MASK           (0xFFFF << CODEC_SARADC_CH_16_1_SHIFT)
#define CODEC_SARADC_CH_16_1(n)             BITFIELD_VAL(CODEC_SARADC_CH_16_1, n)

// REG_040
#define REG_SAR_OFFSET_CALI                 (1 << 0)
#define REG_SAR_OFFSET_CALI_CNT_SHIFT       1
#define REG_SAR_OFFSET_CALI_CNT_MASK        (0x7 << REG_SAR_OFFSET_CALI_CNT_SHIFT)
#define REG_SAR_OFFSET_CALI_CNT(n)          BITFIELD_VAL(REG_SAR_OFFSET_CALI_CNT, n)
#define REG_SAR_CLK_OUT_SEL                 (1 << 4)
#define REG_SAR_CLK_INT_DIV_SHIFT           5
#define REG_SAR_CLK_INT_DIV_MASK            (0x7F << REG_SAR_CLK_INT_DIV_SHIFT)
#define REG_SAR_CLK_INT_DIV(n)              BITFIELD_VAL(REG_SAR_CLK_INT_DIV, n)
#define SAR_VOUT_CALIB_INV                  (1 << 12)
#define SAR_CONV_DONE_INV                   (1 << 13)
#define REG_SAR_RESULT_SEL                  (1 << 14)
#define REG_SAR_ADC_ON                      (1 << 15)

// REG_041
#define REG_SAR_CLK_TRIM_SHIFT              8
#define REG_SAR_CLK_TRIM_MASK               (0x3 << REG_SAR_CLK_TRIM_SHIFT)
#define REG_SAR_CLK_TRIM(n)                 BITFIELD_VAL(REG_SAR_CLK_TRIM, n)
#define REG_SAR_CLK_MODE                    (1 << 10)
#define REG_SAR_EN_PREAMP                   (1 << 13)
#define REG_SAR_CLK_EN                      (1 << 14)

// REG_042
#define REG_SAR_PU_PIN_BIAS                 (1 << 0)
#define REG_SAR_PU_NIN_BIAS                 (1 << 1)
#define REG_SAR_SE_MODE                     (1 << 2)
#define REG_SAR_VREG_IBIT_SHIFT             5
#define REG_SAR_VREG_IBIT_MASK              (0x3 << REG_SAR_VREG_IBIT_SHIFT)
#define REG_SAR_VREG_IBIT(n)                BITFIELD_VAL(REG_SAR_VREG_IBIT, n)
#define REG_SAR_VREG_OUTCAP_MODE_SHIFT      7
#define REG_SAR_VREG_OUTCAP_MODE_MASK       (0x3 << REG_SAR_VREG_OUTCAP_MODE_SHIFT)
#define REG_SAR_VREG_OUTCAP_MODE(n)         BITFIELD_VAL(REG_SAR_VREG_OUTCAP_MODE, n)
#define REG_SAR_VREG_SEL_SHIFT              9
#define REG_SAR_VREG_SEL_MASK               (0xF << REG_SAR_VREG_SEL_SHIFT)
#define REG_SAR_VREG_SEL(n)                 BITFIELD_VAL(REG_SAR_VREG_SEL, n)
#define REG_SAR_PU_PIN_BIAS_DR              (1 << 13)
#define REG_SAR_PU_NIN_BIAS_DR              (1 << 14)

// REG_043
#define REG_SAR_CLK_OUT_DIV_SHIFT           0
#define REG_SAR_CLK_OUT_DIV_MASK            (0x1FFF << REG_SAR_CLK_OUT_DIV_SHIFT)
#define REG_SAR_CLK_OUT_DIV(n)              BITFIELD_VAL(REG_SAR_CLK_OUT_DIV, n)
#define REG_SAR_CLK_SEL_SHIFT               13
#define REG_SAR_CLK_SEL_MASK                (0x3 << REG_SAR_CLK_SEL_SHIFT)
#define REG_SAR_CLK_SEL(n)                  BITFIELD_VAL(REG_SAR_CLK_SEL, n)

// REG_044
#define REG_SAR_PU_VREF_DR                  (1 << 0)
#define REG_SAR_PU_VREF_REG                 (1 << 1)
#define REG_SAR_PU_VREF_IN                  (1 << 2)
#define REG_SAR_PU_DR                       (1 << 3)
#define REG_SAR_PU_REG                      (1 << 4)
#define REG_SAR_PU_PRECHARGE_DR             (1 << 5)
#define REG_SAR_PU_PRECHARGE_REG            (1 << 6)
#define REG_SAR_PU_RST_DR                   (1 << 7)
#define REG_SAR_PU_RST_REG                  (1 << 8)
#define PU_OSC_SAR                          (1 << 9)
#define REG_DET_EN                          (1 << 10)

// REG_045
#define REG_SAR_PU_START_DLY_CNT_SHIFT      0
#define REG_SAR_PU_START_DLY_CNT_MASK       (0x7F << REG_SAR_PU_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_START_DLY_CNT(n)         BITFIELD_VAL(REG_SAR_PU_START_DLY_CNT, n)
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT_SHIFT 7
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT_MASK (0x7F << REG_SAR_PU_PRECHARGE_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_PRECHARGE_START_DLY_CNT(n) BITFIELD_VAL(REG_SAR_PU_PRECHARGE_START_DLY_CNT, n)

// REG_046
#define REG_SAR_PU_RST_START_DLY_CNT_SHIFT  0
#define REG_SAR_PU_RST_START_DLY_CNT_MASK   (0x7F << REG_SAR_PU_RST_START_DLY_CNT_SHIFT)
#define REG_SAR_PU_RST_START_DLY_CNT(n)     BITFIELD_VAL(REG_SAR_PU_RST_START_DLY_CNT, n)
#define REG_SAR_PU_RST_LAST_CNT_SHIFT       7
#define REG_SAR_PU_RST_LAST_CNT_MASK        (0x7F << REG_SAR_PU_RST_LAST_CNT_SHIFT)
#define REG_SAR_PU_RST_LAST_CNT(n)          BITFIELD_VAL(REG_SAR_PU_RST_LAST_CNT, n)

// REG_047
#define REG_SAR_PU_PRECHARGE_LAST_CNT_SHIFT 0
#define REG_SAR_PU_PRECHARGE_LAST_CNT_MASK  (0x1FF << REG_SAR_PU_PRECHARGE_LAST_CNT_SHIFT)
#define REG_SAR_PU_PRECHARGE_LAST_CNT(n)    BITFIELD_VAL(REG_SAR_PU_PRECHARGE_LAST_CNT, n)

// REG_048
#define SAR_BIT00_WEIGHT_SHIFT              0
#define SAR_BIT00_WEIGHT_MASK               (0x3FFF << SAR_BIT00_WEIGHT_SHIFT)
#define SAR_BIT00_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT00_WEIGHT, n)

// REG_049
#define SAR_BIT01_WEIGHT_SHIFT              0
#define SAR_BIT01_WEIGHT_MASK               (0x3FFF << SAR_BIT01_WEIGHT_SHIFT)
#define SAR_BIT01_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT01_WEIGHT, n)

// REG_04A
#define SAR_BIT02_WEIGHT_SHIFT              0
#define SAR_BIT02_WEIGHT_MASK               (0x3FFF << SAR_BIT02_WEIGHT_SHIFT)
#define SAR_BIT02_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT02_WEIGHT, n)

// REG_04B
#define SAR_BIT03_WEIGHT_SHIFT              0
#define SAR_BIT03_WEIGHT_MASK               (0x3FFF << SAR_BIT03_WEIGHT_SHIFT)
#define SAR_BIT03_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT03_WEIGHT, n)

// REG_04C
#define SAR_BIT04_WEIGHT_SHIFT              0
#define SAR_BIT04_WEIGHT_MASK               (0x3FFF << SAR_BIT04_WEIGHT_SHIFT)
#define SAR_BIT04_WEIGHT(n)                 BITFIELD_VAL(SAR_BIT04_WEIGHT, n)

// REG_04D
#define SAR_P_BIT05_WEIGHT_SHIFT            0
#define SAR_P_BIT05_WEIGHT_MASK             (0x3FFF << SAR_P_BIT05_WEIGHT_SHIFT)
#define SAR_P_BIT05_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT05_WEIGHT, n)

// REG_04E
#define SAR_P_BIT06_WEIGHT_SHIFT            0
#define SAR_P_BIT06_WEIGHT_MASK             (0x3FFF << SAR_P_BIT06_WEIGHT_SHIFT)
#define SAR_P_BIT06_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT06_WEIGHT, n)

// REG_04F
#define SAR_P_BIT07_WEIGHT_SHIFT            0
#define SAR_P_BIT07_WEIGHT_MASK             (0x3FFF << SAR_P_BIT07_WEIGHT_SHIFT)
#define SAR_P_BIT07_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT07_WEIGHT, n)

// REG_050
#define SAR_P_BIT08_WEIGHT_SHIFT            0
#define SAR_P_BIT08_WEIGHT_MASK             (0x3FFF << SAR_P_BIT08_WEIGHT_SHIFT)
#define SAR_P_BIT08_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT08_WEIGHT, n)

// REG_051
#define SAR_P_BIT09_WEIGHT_SHIFT            0
#define SAR_P_BIT09_WEIGHT_MASK             (0x3FFF << SAR_P_BIT09_WEIGHT_SHIFT)
#define SAR_P_BIT09_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT09_WEIGHT, n)

// REG_052
#define SAR_P_BIT10_WEIGHT_SHIFT            0
#define SAR_P_BIT10_WEIGHT_MASK             (0x3FFF << SAR_P_BIT10_WEIGHT_SHIFT)
#define SAR_P_BIT10_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT10_WEIGHT, n)

// REG_053
#define SAR_P_BIT11_WEIGHT_SHIFT            0
#define SAR_P_BIT11_WEIGHT_MASK             (0x3FFF << SAR_P_BIT11_WEIGHT_SHIFT)
#define SAR_P_BIT11_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT11_WEIGHT, n)

// REG_054
#define SAR_P_BIT12_WEIGHT_SHIFT            0
#define SAR_P_BIT12_WEIGHT_MASK             (0x3FFF << SAR_P_BIT12_WEIGHT_SHIFT)
#define SAR_P_BIT12_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT12_WEIGHT, n)

// REG_055
#define SAR_P_BIT13_WEIGHT_SHIFT            0
#define SAR_P_BIT13_WEIGHT_MASK             (0x3FFF << SAR_P_BIT13_WEIGHT_SHIFT)
#define SAR_P_BIT13_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT13_WEIGHT, n)

// REG_056
#define SAR_P_BIT14_WEIGHT_SHIFT            0
#define SAR_P_BIT14_WEIGHT_MASK             (0x3FFF << SAR_P_BIT14_WEIGHT_SHIFT)
#define SAR_P_BIT14_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT14_WEIGHT, n)

// REG_057
#define SAR_P_BIT15_WEIGHT_SHIFT            0
#define SAR_P_BIT15_WEIGHT_MASK             (0x3FFF << SAR_P_BIT15_WEIGHT_SHIFT)
#define SAR_P_BIT15_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT15_WEIGHT, n)

// REG_058
#define SAR_P_BIT16_WEIGHT_SHIFT            0
#define SAR_P_BIT16_WEIGHT_MASK             (0x3FFF << SAR_P_BIT16_WEIGHT_SHIFT)
#define SAR_P_BIT16_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT16_WEIGHT, n)

// REG_059
#define SAR_P_BIT17_WEIGHT_SHIFT            0
#define SAR_P_BIT17_WEIGHT_MASK             (0x3FFF << SAR_P_BIT17_WEIGHT_SHIFT)
#define SAR_P_BIT17_WEIGHT(n)               BITFIELD_VAL(SAR_P_BIT17_WEIGHT, n)

// REG_05A
#define SAR_N_BIT05_WEIGHT_SHIFT            0
#define SAR_N_BIT05_WEIGHT_MASK             (0x3FFF << SAR_N_BIT05_WEIGHT_SHIFT)
#define SAR_N_BIT05_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT05_WEIGHT, n)

// REG_05B
#define SAR_N_BIT06_WEIGHT_SHIFT            0
#define SAR_N_BIT06_WEIGHT_MASK             (0x3FFF << SAR_N_BIT06_WEIGHT_SHIFT)
#define SAR_N_BIT06_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT06_WEIGHT, n)

// REG_05C
#define SAR_N_BIT07_WEIGHT_SHIFT            0
#define SAR_N_BIT07_WEIGHT_MASK             (0x3FFF << SAR_N_BIT07_WEIGHT_SHIFT)
#define SAR_N_BIT07_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT07_WEIGHT, n)

// REG_05D
#define SAR_N_BIT08_WEIGHT_SHIFT            0
#define SAR_N_BIT08_WEIGHT_MASK             (0x3FFF << SAR_N_BIT08_WEIGHT_SHIFT)
#define SAR_N_BIT08_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT08_WEIGHT, n)

// REG_05E
#define SAR_N_BIT09_WEIGHT_SHIFT            0
#define SAR_N_BIT09_WEIGHT_MASK             (0x3FFF << SAR_N_BIT09_WEIGHT_SHIFT)
#define SAR_N_BIT09_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT09_WEIGHT, n)

// REG_05F
#define SAR_N_BIT10_WEIGHT_SHIFT            0
#define SAR_N_BIT10_WEIGHT_MASK             (0x3FFF << SAR_N_BIT10_WEIGHT_SHIFT)
#define SAR_N_BIT10_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT10_WEIGHT, n)

// REG_060
#define SAR_N_BIT11_WEIGHT_SHIFT            0
#define SAR_N_BIT11_WEIGHT_MASK             (0x3FFF << SAR_N_BIT11_WEIGHT_SHIFT)
#define SAR_N_BIT11_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT11_WEIGHT, n)

// REG_061
#define SAR_N_BIT12_WEIGHT_SHIFT            0
#define SAR_N_BIT12_WEIGHT_MASK             (0x3FFF << SAR_N_BIT12_WEIGHT_SHIFT)
#define SAR_N_BIT12_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT12_WEIGHT, n)

// REG_062
#define SAR_N_BIT13_WEIGHT_SHIFT            0
#define SAR_N_BIT13_WEIGHT_MASK             (0x3FFF << SAR_N_BIT13_WEIGHT_SHIFT)
#define SAR_N_BIT13_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT13_WEIGHT, n)

// REG_063
#define SAR_N_BIT14_WEIGHT_SHIFT            0
#define SAR_N_BIT14_WEIGHT_MASK             (0x3FFF << SAR_N_BIT14_WEIGHT_SHIFT)
#define SAR_N_BIT14_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT14_WEIGHT, n)

// REG_064
#define SAR_N_BIT15_WEIGHT_SHIFT            0
#define SAR_N_BIT15_WEIGHT_MASK             (0x3FFF << SAR_N_BIT15_WEIGHT_SHIFT)
#define SAR_N_BIT15_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT15_WEIGHT, n)

// REG_065
#define SAR_N_BIT16_WEIGHT_SHIFT            0
#define SAR_N_BIT16_WEIGHT_MASK             (0x3FFF << SAR_N_BIT16_WEIGHT_SHIFT)
#define SAR_N_BIT16_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT16_WEIGHT, n)

// REG_066
#define SAR_N_BIT17_WEIGHT_SHIFT            0
#define SAR_N_BIT17_WEIGHT_MASK             (0x3FFF << SAR_N_BIT17_WEIGHT_SHIFT)
#define SAR_N_BIT17_WEIGHT(n)               BITFIELD_VAL(SAR_N_BIT17_WEIGHT, n)

// REG_067
#define REG_SAR_TRIG_ENABLE                 (1 << 0)
#define REG_SAR_TRIG_POL_RATE               (1 << 1)
#define REG_SAR_TRIG_DET_CLR                (1 << 2)
#define REG_SAR_TRIG_HPF_BYPASS             (1 << 3)
#define REG_SAR_TRIG_LPF_BYPASS             (1 << 4)
#define REG_SAR_TRIG_U_DC_SHIFT             5
#define REG_SAR_TRIG_U_DC_MASK              (0xF << REG_SAR_TRIG_U_DC_SHIFT)
#define REG_SAR_TRIG_U_DC(n)                BITFIELD_VAL(REG_SAR_TRIG_U_DC, n)

// REG_068
#define REG_SAR_TRIG_COEF_A1_SHIFT          0
#define REG_SAR_TRIG_COEF_A1_MASK           (0x7F << REG_SAR_TRIG_COEF_A1_SHIFT)
#define REG_SAR_TRIG_COEF_A1(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_A1, n)
#define REG_SAR_TRIG_COEF_B0_SHIFT          7
#define REG_SAR_TRIG_COEF_B0_MASK           (0x7F << REG_SAR_TRIG_COEF_B0_SHIFT)
#define REG_SAR_TRIG_COEF_B0(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_B0, n)

// REG_069
#define REG_SAR_TRIG_COEF_B1_SHIFT          0
#define REG_SAR_TRIG_COEF_B1_MASK           (0x7F << REG_SAR_TRIG_COEF_B1_SHIFT)
#define REG_SAR_TRIG_COEF_B1(n)             BITFIELD_VAL(REG_SAR_TRIG_COEF_B1, n)

// REG_06A
#define REG_SAR_TRIG_TH_SHIFT               0
#define REG_SAR_TRIG_TH_MASK                (0xFFFF << REG_SAR_TRIG_TH_SHIFT)
#define REG_SAR_TRIG_TH(n)                  BITFIELD_VAL(REG_SAR_TRIG_TH, n)

// REG_06B
#define CFG_SAR_DET_DELAY_SHIFT             0
#define CFG_SAR_DET_DELAY_MASK              (0xFFF << CFG_SAR_DET_DELAY_SHIFT)
#define CFG_SAR_DET_DELAY(n)                BITFIELD_VAL(CFG_SAR_DET_DELAY, n)
#define SAR_SWITCH2OSC_EN                   (1 << 12)
#define SEL_SARCLK_DIV2                     (1 << 13)
#define REG_SAR_TO_SIGN                     (1 << 14)
#define REG_SAR_CLOSE_ON_DET                (1 << 15)

// REG_06C
#define REG_SAR_DET_DLY_TIMER_SHIFT         0
#define REG_SAR_DET_DLY_TIMER_MASK          (0xFF << REG_SAR_DET_DLY_TIMER_SHIFT)
#define REG_SAR_DET_DLY_TIMER(n)            BITFIELD_VAL(REG_SAR_DET_DLY_TIMER, n)

// REG_06D
#define REG_SAR_ADC_OFFSET_IN_SHIFT         0
#define REG_SAR_ADC_OFFSET_IN_MASK          (0xFFFF << REG_SAR_ADC_OFFSET_IN_SHIFT)
#define REG_SAR_ADC_OFFSET_IN(n)            BITFIELD_VAL(REG_SAR_ADC_OFFSET_IN, n)

// REG_06E
#define REG_SAR_OFFSET_P_OUT_SHIFT          0
#define REG_SAR_OFFSET_P_OUT_MASK           (0x1F << REG_SAR_OFFSET_P_OUT_SHIFT)
#define REG_SAR_OFFSET_P_OUT(n)             BITFIELD_VAL(REG_SAR_OFFSET_P_OUT, n)
#define REG_SAR_OFFSET_N_OUT_SHIFT          5
#define REG_SAR_OFFSET_N_OUT_MASK           (0x1F << REG_SAR_OFFSET_N_OUT_SHIFT)
#define REG_SAR_OFFSET_N_OUT(n)             BITFIELD_VAL(REG_SAR_OFFSET_N_OUT, n)

// REG_06F
#define SAR_P_BIT05_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT05_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT05_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT05_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT05_WEIGHT_OUT, n)

// REG_070
#define SAR_P_BIT06_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT06_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT06_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT06_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT06_WEIGHT_OUT, n)

// REG_071
#define SAR_P_BIT07_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT07_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT07_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT07_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT07_WEIGHT_OUT, n)

// REG_072
#define SAR_P_BIT08_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT08_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT08_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT08_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT08_WEIGHT_OUT, n)

// REG_073
#define SAR_P_BIT09_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT09_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT09_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT09_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT09_WEIGHT_OUT, n)

// REG_074
#define SAR_P_BIT10_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT10_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT10_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT10_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT10_WEIGHT_OUT, n)

// REG_075
#define SAR_P_BIT11_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT11_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT11_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT11_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT11_WEIGHT_OUT, n)

// REG_076
#define SAR_P_BIT12_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT12_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT12_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT12_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT12_WEIGHT_OUT, n)

// REG_077
#define SAR_P_BIT13_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT13_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT13_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT13_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT13_WEIGHT_OUT, n)

// REG_078
#define SAR_P_BIT14_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT14_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT14_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT14_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT14_WEIGHT_OUT, n)

// REG_079
#define SAR_P_BIT15_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT15_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT15_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT15_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT15_WEIGHT_OUT, n)

// REG_07A
#define SAR_P_BIT16_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT16_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT16_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT16_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT16_WEIGHT_OUT, n)

// REG_07B
#define SAR_P_BIT17_WEIGHT_OUT_SHIFT        0
#define SAR_P_BIT17_WEIGHT_OUT_MASK         (0x3FFF << SAR_P_BIT17_WEIGHT_OUT_SHIFT)
#define SAR_P_BIT17_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_P_BIT17_WEIGHT_OUT, n)

// REG_07C
#define SAR_N_BIT05_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT05_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT05_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT05_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT05_WEIGHT_OUT, n)

// REG_07D
#define SAR_N_BIT06_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT06_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT06_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT06_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT06_WEIGHT_OUT, n)

// REG_07E
#define SAR_N_BIT07_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT07_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT07_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT07_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT07_WEIGHT_OUT, n)

// REG_07F
#define SAR_N_BIT08_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT08_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT08_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT08_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT08_WEIGHT_OUT, n)

// REG_080
#define SAR_N_BIT09_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT09_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT09_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT09_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT09_WEIGHT_OUT, n)

// REG_081
#define SAR_N_BIT10_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT10_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT10_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT10_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT10_WEIGHT_OUT, n)

// REG_082
#define SAR_N_BIT11_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT11_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT11_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT11_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT11_WEIGHT_OUT, n)

// REG_083
#define SAR_N_BIT12_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT12_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT12_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT12_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT12_WEIGHT_OUT, n)

// REG_084
#define SAR_N_BIT13_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT13_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT13_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT13_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT13_WEIGHT_OUT, n)

// REG_085
#define SAR_N_BIT14_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT14_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT14_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT14_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT14_WEIGHT_OUT, n)

// REG_086
#define SAR_N_BIT15_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT15_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT15_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT15_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT15_WEIGHT_OUT, n)

// REG_087
#define SAR_N_BIT16_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT16_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT16_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT16_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT16_WEIGHT_OUT, n)

// REG_088
#define SAR_N_BIT17_WEIGHT_OUT_SHIFT        0
#define SAR_N_BIT17_WEIGHT_OUT_MASK         (0x3FFF << SAR_N_BIT17_WEIGHT_OUT_SHIFT)
#define SAR_N_BIT17_WEIGHT_OUT(n)           BITFIELD_VAL(SAR_N_BIT17_WEIGHT_OUT, n)

// REG_089
#define REG_ADCE_OPEN                       (1 << 0)
#define REG_SAR_LP_MODE_DR                  (1 << 1)
#define REG_SAR_LP_MODE                     (1 << 2)
#define REG_R_DET_ACTIVE                    (1 << 3)
#define REG_R_DET_SAR_PU_CH0                (1 << 4)
#define REG_R_DET_SAR_PU_CH1                (1 << 5)

// REG_090
#define REG_SARADC_IN_SIGNED                (1 << 0)
#define REG_SARADC_DOWN_SEL_SHIFT           1
#define REG_SARADC_DOWN_SEL_MASK            (0xF << REG_SARADC_DOWN_SEL_SHIFT)
#define REG_SARADC_DOWN_SEL(n)              BITFIELD_VAL(REG_SARADC_DOWN_SEL, n)
#define REG_SARADC_INN_IIR_CNT_SHIFT        7
#define REG_SARADC_INN_IIR_CNT_MASK         (0x3 << REG_SARADC_INN_IIR_CNT_SHIFT)
#define REG_SARADC_INN_IIR_CNT(n)           BITFIELD_VAL(REG_SARADC_INN_IIR_CNT, n)
#define REG_SARADC_DCF_BYPASS               (1 << 9)
#define REG_SARADC_EN                       (1 << 10)
#define REG_SARADC_DBG_EN                   (1 << 11)

// REG_091
#define REG_SARADC_COEF_UDC_15_0_SHIFT      0
#define REG_SARADC_COEF_UDC_15_0_MASK       (0xFFFF << REG_SARADC_COEF_UDC_15_0_SHIFT)
#define REG_SARADC_COEF_UDC_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF_UDC_15_0, n)

// REG_092
#define REG_SARADC_COEF_UDC_19_16_SHIFT     0
#define REG_SARADC_COEF_UDC_19_16_MASK      (0xF << REG_SARADC_COEF_UDC_19_16_SHIFT)
#define REG_SARADC_COEF_UDC_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF_UDC_19_16, n)

// REG_093
#define REG_SARADC_COEF0_A1_15_0_SHIFT      0
#define REG_SARADC_COEF0_A1_15_0_MASK       (0xFFFF << REG_SARADC_COEF0_A1_15_0_SHIFT)
#define REG_SARADC_COEF0_A1_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF0_A1_15_0, n)

// REG_094
#define REG_SARADC_COEF0_A1_19_16_SHIFT     0
#define REG_SARADC_COEF0_A1_19_16_MASK      (0xF << REG_SARADC_COEF0_A1_19_16_SHIFT)
#define REG_SARADC_COEF0_A1_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF0_A1_19_16, n)

// REG_095
#define REG_SARADC_COEF0_A2_15_0_SHIFT      0
#define REG_SARADC_COEF0_A2_15_0_MASK       (0xFFFF << REG_SARADC_COEF0_A2_15_0_SHIFT)
#define REG_SARADC_COEF0_A2_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF0_A2_15_0, n)

// REG_096
#define REG_SARADC_COEF0_A2_19_16_SHIFT     0
#define REG_SARADC_COEF0_A2_19_16_MASK      (0xF << REG_SARADC_COEF0_A2_19_16_SHIFT)
#define REG_SARADC_COEF0_A2_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF0_A2_19_16, n)

// REG_097
#define REG_SARADC_COEF0_B0_15_0_SHIFT      0
#define REG_SARADC_COEF0_B0_15_0_MASK       (0xFFFF << REG_SARADC_COEF0_B0_15_0_SHIFT)
#define REG_SARADC_COEF0_B0_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF0_B0_15_0, n)

// REG_098
#define REG_SARADC_COEF0_B0_19_16_SHIFT     0
#define REG_SARADC_COEF0_B0_19_16_MASK      (0xF << REG_SARADC_COEF0_B0_19_16_SHIFT)
#define REG_SARADC_COEF0_B0_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF0_B0_19_16, n)

// REG_099
#define REG_SARADC_COEF0_B1_15_0_SHIFT      0
#define REG_SARADC_COEF0_B1_15_0_MASK       (0xFFFF << REG_SARADC_COEF0_B1_15_0_SHIFT)
#define REG_SARADC_COEF0_B1_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF0_B1_15_0, n)

// REG_09A
#define REG_SARADC_COEF0_B1_19_16_SHIFT     0
#define REG_SARADC_COEF0_B1_19_16_MASK      (0xF << REG_SARADC_COEF0_B1_19_16_SHIFT)
#define REG_SARADC_COEF0_B1_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF0_B1_19_16, n)

// REG_09B
#define REG_SARADC_COEF0_B2_15_0_SHIFT      0
#define REG_SARADC_COEF0_B2_15_0_MASK       (0xFFFF << REG_SARADC_COEF0_B2_15_0_SHIFT)
#define REG_SARADC_COEF0_B2_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF0_B2_15_0, n)

// REG_09C
#define REG_SARADC_COEF0_B2_19_16_SHIFT     0
#define REG_SARADC_COEF0_B2_19_16_MASK      (0xF << REG_SARADC_COEF0_B2_19_16_SHIFT)
#define REG_SARADC_COEF0_B2_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF0_B2_19_16, n)

// REG_09D
#define REG_SARADC_COEF1_A1_15_0_SHIFT      0
#define REG_SARADC_COEF1_A1_15_0_MASK       (0xFFFF << REG_SARADC_COEF1_A1_15_0_SHIFT)
#define REG_SARADC_COEF1_A1_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF1_A1_15_0, n)

// REG_09E
#define REG_SARADC_COEF1_A1_19_16_SHIFT     0
#define REG_SARADC_COEF1_A1_19_16_MASK      (0xF << REG_SARADC_COEF1_A1_19_16_SHIFT)
#define REG_SARADC_COEF1_A1_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF1_A1_19_16, n)

// REG_09F
#define REG_SARADC_COEF1_A2_15_0_SHIFT      0
#define REG_SARADC_COEF1_A2_15_0_MASK       (0xFFFF << REG_SARADC_COEF1_A2_15_0_SHIFT)
#define REG_SARADC_COEF1_A2_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF1_A2_15_0, n)

// REG_100
#define REG_SARADC_COEF1_A2_19_16_SHIFT     0
#define REG_SARADC_COEF1_A2_19_16_MASK      (0xF << REG_SARADC_COEF1_A2_19_16_SHIFT)
#define REG_SARADC_COEF1_A2_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF1_A2_19_16, n)

// REG_101
#define REG_SARADC_COEF1_B0_15_0_SHIFT      0
#define REG_SARADC_COEF1_B0_15_0_MASK       (0xFFFF << REG_SARADC_COEF1_B0_15_0_SHIFT)
#define REG_SARADC_COEF1_B0_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF1_B0_15_0, n)

// REG_102
#define REG_SARADC_COEF1_B0_19_16_SHIFT     0
#define REG_SARADC_COEF1_B0_19_16_MASK      (0xF << REG_SARADC_COEF1_B0_19_16_SHIFT)
#define REG_SARADC_COEF1_B0_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF1_B0_19_16, n)

// REG_103
#define REG_SARADC_COEF1_B1_15_0_SHIFT      0
#define REG_SARADC_COEF1_B1_15_0_MASK       (0xFFFF << REG_SARADC_COEF1_B1_15_0_SHIFT)
#define REG_SARADC_COEF1_B1_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF1_B1_15_0, n)

// REG_104
#define REG_SARADC_COEF1_B1_19_16_SHIFT     0
#define REG_SARADC_COEF1_B1_19_16_MASK      (0xF << REG_SARADC_COEF1_B1_19_16_SHIFT)
#define REG_SARADC_COEF1_B1_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF1_B1_19_16, n)

// REG_105
#define REG_SARADC_COEF1_B2_15_0_SHIFT      0
#define REG_SARADC_COEF1_B2_15_0_MASK       (0xFFFF << REG_SARADC_COEF1_B2_15_0_SHIFT)
#define REG_SARADC_COEF1_B2_15_0(n)         BITFIELD_VAL(REG_SARADC_COEF1_B2_15_0, n)

// REG_106
#define REG_SARADC_COEF1_B2_19_16_SHIFT     0
#define REG_SARADC_COEF1_B2_19_16_MASK      (0xF << REG_SARADC_COEF1_B2_19_16_SHIFT)
#define REG_SARADC_COEF1_B2_19_16(n)        BITFIELD_VAL(REG_SARADC_COEF1_B2_19_16, n)

// REG_107
#define REG_SARADC_GAIN_15_0_SHIFT          0
#define REG_SARADC_GAIN_15_0_MASK           (0xFFFF << REG_SARADC_GAIN_15_0_SHIFT)
#define REG_SARADC_GAIN_15_0(n)             BITFIELD_VAL(REG_SARADC_GAIN_15_0, n)

// REG_108
#define REG_SARADC_GAIN_19_16_SHIFT         0
#define REG_SARADC_GAIN_19_16_MASK          (0xF << REG_SARADC_GAIN_19_16_SHIFT)
#define REG_SARADC_GAIN_19_16(n)            BITFIELD_VAL(REG_SARADC_GAIN_19_16, n)
#define REG_SARADC_GAIN_SEL                 (1 << 4)
#define REG_SARADC_GAIN_UPDATE              (1 << 5)

// REG_109
#define REG_SARADC_DC_DIN_SHIFT             0
#define REG_SARADC_DC_DIN_MASK              (0xFFFF << REG_SARADC_DC_DIN_SHIFT)
#define REG_SARADC_DC_DIN(n)                BITFIELD_VAL(REG_SARADC_DC_DIN, n)

// REG_10A
#define REG_SARADC_DC_UPDATE                (1 << 0)

// REG_10B
#define SARADC_OUT_15_0_SHIFT               0
#define SARADC_OUT_15_0_MASK                (0xFFFF << SARADC_OUT_15_0_SHIFT)
#define SARADC_OUT_15_0(n)                  BITFIELD_VAL(SARADC_OUT_15_0, n)

// REG_10C
#define SARADC_OUT_19_16_SHIFT              0
#define SARADC_OUT_19_16_MASK               (0xF << SARADC_OUT_19_16_SHIFT)
#define SARADC_OUT_19_16(n)                 BITFIELD_VAL(SARADC_OUT_19_16, n)

// REG_10D
#define DEBUG_SARADC_SHIFT                  0
#define DEBUG_SARADC_MASK                   (0x3FFF << DEBUG_SARADC_SHIFT)
#define DEBUG_SARADC(n)                     BITFIELD_VAL(DEBUG_SARADC, n)

// REG_10E
#define SAR_TRIG_DOUT_ABS_SHIFT             0
#define SAR_TRIG_DOUT_ABS_MASK              (0xFFFF << SAR_TRIG_DOUT_ABS_SHIFT)
#define SAR_TRIG_DOUT_ABS(n)                BITFIELD_VAL(SAR_TRIG_DOUT_ABS, n)

// REG_110
#define REG_FLL_48M_DIG_SWRC_SHIFT          0
#define REG_FLL_48M_DIG_SWRC_MASK           (0x7 << REG_FLL_48M_DIG_SWRC_SHIFT)
#define REG_FLL_48M_DIG_SWRC(n)             BITFIELD_VAL(REG_FLL_48M_DIG_SWRC, n)
#define REG_FLL_48M_EN_CLK_CODEC_48M_DIG    (1 << 3)
#define REG_FLL_48M_FTRIM_DR                (1 << 4)
#define REG_FLL_48M_AMP_SWRC_SHIFT          5
#define REG_FLL_48M_AMP_SWRC_MASK           (0x3 << REG_FLL_48M_AMP_SWRC_SHIFT)
#define REG_FLL_48M_AMP_SWRC(n)             BITFIELD_VAL(REG_FLL_48M_AMP_SWRC, n)
#define REG_RCOSC_48M_EN_CLK_CALIB_6M_DIG   (1 << 7)
#define REG_FLL_48M_OSC_FR_SHIFT            8
#define REG_FLL_48M_OSC_FR_MASK             (0x7 << REG_FLL_48M_OSC_FR_SHIFT)
#define REG_FLL_48M_OSC_FR(n)               BITFIELD_VAL(REG_FLL_48M_OSC_FR, n)
#define REG_FLL_48M_VSEL_AMP_SHIFT          11
#define REG_FLL_48M_VSEL_AMP_MASK           (0x7 << REG_FLL_48M_VSEL_AMP_SHIFT)
#define REG_FLL_48M_VSEL_AMP(n)             BITFIELD_VAL(REG_FLL_48M_VSEL_AMP, n)
#define REG_FLL_48M_EN_CLK_CALIB_6M_DIG     (1 << 14)

// REG_111
#define REG_FLL_48M_VSEL_LDO_SHIFT          0
#define REG_FLL_48M_VSEL_LDO_MASK           (0x7 << REG_FLL_48M_VSEL_LDO_SHIFT)
#define REG_FLL_48M_VSEL_LDO(n)             BITFIELD_VAL(REG_FLL_48M_VSEL_LDO, n)
#define REG_PU_FLL_48M                      (1 << 3)
#define REG_FLL_48M_AMP_IBIT_SEL_SHIFT      4
#define REG_FLL_48M_AMP_IBIT_SEL_MASK       (0x3 << REG_FLL_48M_AMP_IBIT_SEL_SHIFT)
#define REG_FLL_48M_AMP_IBIT_SEL(n)         BITFIELD_VAL(REG_FLL_48M_AMP_IBIT_SEL, n)
#define REG_FLL_48M_LP_LDO_SHIFT            6
#define REG_FLL_48M_LP_LDO_MASK             (0x3 << REG_FLL_48M_LP_LDO_SHIFT)
#define REG_FLL_48M_LP_LDO(n)               BITFIELD_VAL(REG_FLL_48M_LP_LDO, n)
#define REG_FLL_48M_VCO_SWRC_SHIFT          8
#define REG_FLL_48M_VCO_SWRC_MASK           (0x3 << REG_FLL_48M_VCO_SWRC_SHIFT)
#define REG_FLL_48M_VCO_SWRC(n)             BITFIELD_VAL(REG_FLL_48M_VCO_SWRC, n)
#define REG_FLL_48M_BYPASS_COUNTER          (1 << 10)
#define REG_FLL_48M_EN_CLK_INF_DIG          (1 << 11)
#define REG_FLL_48M_FREQ_SEL_SHIFT          12
#define REG_FLL_48M_FREQ_SEL_MASK           (0x3 << REG_FLL_48M_FREQ_SEL_SHIFT)
#define REG_FLL_48M_FREQ_SEL(n)             BITFIELD_VAL(REG_FLL_48M_FREQ_SEL, n)
#define REG_FLL_48M_EN_COUNTER_DLATCH       (1 << 15)

// REG_112
#define REG_FLL_48M_PU_LDO                  (1 << 0)
#define REG_FLL_PU_LDO_CNT_SHIFT            1
#define REG_FLL_PU_LDO_CNT_MASK             (0x7FF << REG_FLL_PU_LDO_CNT_SHIFT)
#define REG_FLL_PU_LDO_CNT(n)               BITFIELD_VAL(REG_FLL_PU_LDO_CNT, n)
#define REG_FLL_48M_EN_CLK_AGPIO_TEST       (1 << 14)

// REG_113
#define REG_FLL_PU_AMP_CNT_SHIFT            0
#define REG_FLL_PU_AMP_CNT_MASK             (0x7FF << REG_FLL_PU_AMP_CNT_SHIFT)
#define REG_FLL_PU_AMP_CNT(n)               BITFIELD_VAL(REG_FLL_PU_AMP_CNT, n)

// REG_114
#define REG_FLL_PU_PRE_CNT_SHIFT            0
#define REG_FLL_PU_PRE_CNT_MASK             (0x7FF << REG_FLL_PU_PRE_CNT_SHIFT)
#define REG_FLL_PU_PRE_CNT(n)               BITFIELD_VAL(REG_FLL_PU_PRE_CNT, n)

// REG_115
#define REG_FLL_CALIB_EN                    (1 << 0)
#define REG_FLL_CALIB_POLAR_SEL             (1 << 1)
#define REG_FLL_CALIB_MODE_SHIFT            2
#define REG_FLL_CALIB_MODE_MASK             (0x3 << REG_FLL_CALIB_MODE_SHIFT)
#define REG_FLL_CALIB_MODE(n)               BITFIELD_VAL(REG_FLL_CALIB_MODE, n)
#define REG_FLL_CALIB_CLK_REF_DIV_SHIFT     4
#define REG_FLL_CALIB_CLK_REF_DIV_MASK      (0x3F << REG_FLL_CALIB_CLK_REF_DIV_SHIFT)
#define REG_FLL_CALIB_CLK_REF_DIV(n)        BITFIELD_VAL(REG_FLL_CALIB_CLK_REF_DIV, n)
#define REG_FLL_CALIB_SLOW_CNT_SHIFT        10
#define REG_FLL_CALIB_SLOW_CNT_MASK         (0x3F << REG_FLL_CALIB_SLOW_CNT_SHIFT)
#define REG_FLL_CALIB_SLOW_CNT(n)           BITFIELD_VAL(REG_FLL_CALIB_SLOW_CNT, n)

// REG_116
#define REG_FLL_CALIB_GOAL_CNT_15_0_SHIFT   0
#define REG_FLL_CALIB_GOAL_CNT_15_0_MASK    (0xFFFF << REG_FLL_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_FLL_CALIB_GOAL_CNT_15_0(n)      BITFIELD_VAL(REG_FLL_CALIB_GOAL_CNT_15_0, n)

// REG_117
#define REG_FLL_CALIB_GOAL_CNT_16           (1 << 0)
#define REG_FLL_CALIB_REF_CNT_SHIFT         1
#define REG_FLL_CALIB_REF_CNT_MASK          (0x3FF << REG_FLL_CALIB_REF_CNT_SHIFT)
#define REG_FLL_CALIB_REF_CNT(n)            BITFIELD_VAL(REG_FLL_CALIB_REF_CNT, n)
#define REG_FLL_CALIB_SLOW_FINE_MASK        (1 << 11)
#define REG_FLL_CALIB_THRE_DONE_EN          (1 << 12)
#define REG_FLL_CALIB_INIT_SEL              (1 << 13)

// REG_118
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

// REG_119
#define REG_FLL_CALIB_THRE_DONE_SHIFT       0
#define REG_FLL_CALIB_THRE_DONE_MASK        (0xFF << REG_FLL_CALIB_THRE_DONE_SHIFT)
#define REG_FLL_CALIB_THRE_DONE(n)          BITFIELD_VAL(REG_FLL_CALIB_THRE_DONE, n)

// REG_11A
#define DIG_FLL_48M_FREQ_TRIM_SHIFT         0
#define DIG_FLL_48M_FREQ_TRIM_MASK          (0x3F << DIG_FLL_48M_FREQ_TRIM_SHIFT)
#define DIG_FLL_48M_FREQ_TRIM(n)            BITFIELD_VAL(DIG_FLL_48M_FREQ_TRIM, n)

// REG_11B
#define FLL_PU_RC_32K_CALIB_STOP_CLR        (1 << 0)
#define REG_FLL_PU_RC                       (1 << 1)
#define REG_FLL_CALIB_RE_MODE               (1 << 2)
#define FLL_32K_CALIB_DR                    (1 << 3)
#define REG_FLL_32K_CALIB                   (1 << 4)
#define REG_FLL_32K_CALIB_BEGIN_DELAY_SHIFT 5
#define REG_FLL_32K_CALIB_BEGIN_DELAY_MASK  (0xF << REG_FLL_32K_CALIB_BEGIN_DELAY_SHIFT)
#define REG_FLL_32K_CALIB_BEGIN_DELAY(n)    BITFIELD_VAL(REG_FLL_32K_CALIB_BEGIN_DELAY, n)
#define FLL_CALIB_32K_STATE_SHIFT           9
#define FLL_CALIB_32K_STATE_MASK            (0x3 << FLL_CALIB_32K_STATE_SHIFT)
#define FLL_CALIB_32K_STATE(n)              BITFIELD_VAL(FLL_CALIB_32K_STATE, n)

// REG_11C
#define REG_FLL_CALIB_32K_TIME_SHIFT        0
#define REG_FLL_CALIB_32K_TIME_MASK         (0x7FFF << REG_FLL_CALIB_32K_TIME_SHIFT)
#define REG_FLL_CALIB_32K_TIME(n)           BITFIELD_VAL(REG_FLL_CALIB_32K_TIME, n)

// REG_11D
#define FLL_CALIB_GOAL_CNT_15_0_SHIFT       0
#define FLL_CALIB_GOAL_CNT_15_0_MASK        (0xFFFF << FLL_CALIB_GOAL_CNT_15_0_SHIFT)
#define FLL_CALIB_GOAL_CNT_15_0(n)          BITFIELD_VAL(FLL_CALIB_GOAL_CNT_15_0, n)

// REG_11E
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

// REG_11F
#define FLL_CALIB_FTRIM_FINE_SHIFT          0
#define FLL_CALIB_FTRIM_FINE_MASK           (0x1F << FLL_CALIB_FTRIM_FINE_SHIFT)
#define FLL_CALIB_FTRIM_FINE(n)             BITFIELD_VAL(FLL_CALIB_FTRIM_FINE, n)
#define FLL_CALIB_FTRIM_FINE_BUF_SHIFT      5
#define FLL_CALIB_FTRIM_FINE_BUF_MASK       (0x1F << FLL_CALIB_FTRIM_FINE_BUF_SHIFT)
#define FLL_CALIB_FTRIM_FINE_BUF(n)         BITFIELD_VAL(FLL_CALIB_FTRIM_FINE_BUF, n)
#define PU_FLL_CALIB_OSC                    (1 << 10)
#define PU_FLL_CALIB_RC                     (1 << 11)

// REG_120
#define PU_OSC_CAP_SENSOR_LDO_FLL_MASK      (1 << 0)
#define REG_FLL_PU_DIG_CNT_SHIFT            2
#define REG_FLL_PU_DIG_CNT_MASK             (0xFF << REG_FLL_PU_DIG_CNT_SHIFT)
#define REG_FLL_PU_DIG_CNT(n)               BITFIELD_VAL(REG_FLL_PU_DIG_CNT, n)
#define REG_FLL_48M_PU_DIG_DR               (1 << 10)
#define REG_FLL_48M_PU_DIG                  (1 << 11)
#define REG_FLL_48M_PU_VCO_DR               (1 << 12)
#define REG_FLL_48M_PU_VCO                  (1 << 13)
#define REG_FLL_PU_RC_MASK                  (1 << 14)
#define REG_FLL_PU_OSC_MASK                 (1 << 15)

// REG_121
#define REG_FLL_48M_PU_AMP_DR               (1 << 0)
#define REG_FLL_48M_PU_AMP                  (1 << 1)
#define REG_FLL_PRECHARGE_CNT_SHIFT         2
#define REG_FLL_PRECHARGE_CNT_MASK          (0xFF << REG_FLL_PRECHARGE_CNT_SHIFT)
#define REG_FLL_PRECHARGE_CNT(n)            BITFIELD_VAL(REG_FLL_PRECHARGE_CNT, n)
#define REG_FLL_48M_PRECHARGE_DR            (1 << 10)
#define REG_FLL_48M_PRECHARGE               (1 << 11)

// REG_122
#define REG_FLL_48M_VCO_SPD_SHIFT           0
#define REG_FLL_48M_VCO_SPD_MASK            (0x7 << REG_FLL_48M_VCO_SPD_SHIFT)
#define REG_FLL_48M_VCO_SPD(n)              BITFIELD_VAL(REG_FLL_48M_VCO_SPD, n)
#define REG_FLL_48M_COUNTER_SEL_SHIFT       3
#define REG_FLL_48M_COUNTER_SEL_MASK        (0x7 << REG_FLL_48M_COUNTER_SEL_SHIFT)
#define REG_FLL_48M_COUNTER_SEL(n)          BITFIELD_VAL(REG_FLL_48M_COUNTER_SEL, n)

// REG_130
#define REG_RCOSC_EN_CLK_INF_DIG            (1 << 0)
#define REG_RCOSC_48M_EN_OSC                (1 << 1)
#define REG_RCOSC_48M_COUNTER_SEL_SHIFT     2
#define REG_RCOSC_48M_COUNTER_SEL_MASK      (0x7 << REG_RCOSC_48M_COUNTER_SEL_SHIFT)
#define REG_RCOSC_48M_COUNTER_SEL(n)        BITFIELD_VAL(REG_RCOSC_48M_COUNTER_SEL, n)
#define REG_RCOSC_48M_EN_CLK_DLATCH         (1 << 5)
#define REG_RCOSC_48M_PWR_BIT_SHIFT         6
#define REG_RCOSC_48M_PWR_BIT_MASK          (0x3 << REG_RCOSC_48M_PWR_BIT_SHIFT)
#define REG_RCOSC_48M_PWR_BIT(n)            BITFIELD_VAL(REG_RCOSC_48M_PWR_BIT, n)
#define REG_PU_RCOSC_48M                    (1 << 8)
#define REG_RCOSC_48M_EN_AGPIO_TEST         (1 << 9)
#define REG_RCOSC_48M_EN_CLK_CALIB_DIG      (1 << 10)
#define REG_RCOSC_48M_VSEL_LDO_SHIFT        11
#define REG_RCOSC_48M_VSEL_LDO_MASK         (0x7 << REG_RCOSC_48M_VSEL_LDO_SHIFT)
#define REG_RCOSC_48M_VSEL_LDO(n)           BITFIELD_VAL(REG_RCOSC_48M_VSEL_LDO, n)

// REG_131
#define REG_RCOSC_48M_LP_LDO_SHIFT          0
#define REG_RCOSC_48M_LP_LDO_MASK           (0x3 << REG_RCOSC_48M_LP_LDO_SHIFT)
#define REG_RCOSC_48M_LP_LDO(n)             BITFIELD_VAL(REG_RCOSC_48M_LP_LDO, n)
#define REG_RCOSC_48M_EN_CLK48M_TO_MUX      (1 << 3)
#define REG_RCOSC_48M_OSC_FR_SHIFT          4
#define REG_RCOSC_48M_OSC_FR_MASK           (0x3 << REG_RCOSC_48M_OSC_FR_SHIFT)
#define REG_RCOSC_48M_OSC_FR(n)             BITFIELD_VAL(REG_RCOSC_48M_OSC_FR, n)
#define REG_RCOSC_48M_FREQ_SEL_SHIFT        6
#define REG_RCOSC_48M_FREQ_SEL_MASK         (0x7 << REG_RCOSC_48M_FREQ_SEL_SHIFT)
#define REG_RCOSC_48M_FREQ_SEL(n)           BITFIELD_VAL(REG_RCOSC_48M_FREQ_SEL, n)
#define REG_RCOSC_48M_BYPASS_COUNTER        (1 << 9)
#define REG_RCOSC_48M_PWM_SEL_SHIFT         10
#define REG_RCOSC_48M_PWM_SEL_MASK          (0x7 << REG_RCOSC_48M_PWM_SEL_SHIFT)
#define REG_RCOSC_48M_PWM_SEL(n)            BITFIELD_VAL(REG_RCOSC_48M_PWM_SEL, n)

// REG_132
#define RC_CALIB_FTRIM_BUF3_SHIFT           1
#define RC_CALIB_FTRIM_BUF3_MASK            (0x3F << RC_CALIB_FTRIM_BUF3_SHIFT)
#define RC_CALIB_FTRIM_BUF3(n)              BITFIELD_VAL(RC_CALIB_FTRIM_BUF3, n)
#define DIG_RCOSC_48M_FTRIM_FINE_SHIFT      7
#define DIG_RCOSC_48M_FTRIM_FINE_MASK       (0x1F << DIG_RCOSC_48M_FTRIM_FINE_SHIFT)
#define DIG_RCOSC_48M_FTRIM_FINE(n)         BITFIELD_VAL(DIG_RCOSC_48M_FTRIM_FINE, n)
#define PU_RCOSC_CALIB_OSC                  (1 << 12)
#define PU_RCOSC_CALIB_RC                   (1 << 13)

// REG_133
#define DIG_RCOSC_48M_FTRIM_SHIFT           0
#define DIG_RCOSC_48M_FTRIM_MASK            (0x3F << DIG_RCOSC_48M_FTRIM_SHIFT)
#define DIG_RCOSC_48M_FTRIM(n)              BITFIELD_VAL(DIG_RCOSC_48M_FTRIM, n)

// REG_134
#define REG_RCOSC_CALIB_EN                  (1 << 0)
#define REG_RCOSC_CALIB_POLAR_SEL           (1 << 1)
#define REG_RCOSC_CALIB_MODE_SHIFT          2
#define REG_RCOSC_CALIB_MODE_MASK           (0x3 << REG_RCOSC_CALIB_MODE_SHIFT)
#define REG_RCOSC_CALIB_MODE(n)             BITFIELD_VAL(REG_RCOSC_CALIB_MODE, n)
#define REG_RCOSC_CALIB_CLK_REF_DIV_SHIFT   4
#define REG_RCOSC_CALIB_CLK_REF_DIV_MASK    (0x3F << REG_RCOSC_CALIB_CLK_REF_DIV_SHIFT)
#define REG_RCOSC_CALIB_CLK_REF_DIV(n)      BITFIELD_VAL(REG_RCOSC_CALIB_CLK_REF_DIV, n)
#define REG_RCOSC_CALIB_SLOW_CNT_SHIFT      10
#define REG_RCOSC_CALIB_SLOW_CNT_MASK       (0x3F << REG_RCOSC_CALIB_SLOW_CNT_SHIFT)
#define REG_RCOSC_CALIB_SLOW_CNT(n)         BITFIELD_VAL(REG_RCOSC_CALIB_SLOW_CNT, n)

// REG_135
#define REG_RCOSC_CALIB_GOAL_CNT_15_0_SHIFT 0
#define REG_RCOSC_CALIB_GOAL_CNT_15_0_MASK  (0xFFFF << REG_RCOSC_CALIB_GOAL_CNT_15_0_SHIFT)
#define REG_RCOSC_CALIB_GOAL_CNT_15_0(n)    BITFIELD_VAL(REG_RCOSC_CALIB_GOAL_CNT_15_0, n)

// REG_136
#define REG_RCOSC_CALIB_GOAL_CNT_16         (1 << 0)
#define REG_RCOSC_CALIB_REF_CNT_SHIFT       1
#define REG_RCOSC_CALIB_REF_CNT_MASK        (0x3FF << REG_RCOSC_CALIB_REF_CNT_SHIFT)
#define REG_RCOSC_CALIB_REF_CNT(n)          BITFIELD_VAL(REG_RCOSC_CALIB_REF_CNT, n)
#define REG_RCOSC_CALIB_SLOW_FINE_MASK      (1 << 11)
#define REG_RCOSC_CALIB_THRE_DONE_EN        (1 << 12)
#define REG_RCOSC_CALIB_INIT_SEL            (1 << 13)
#define REG_RCOSC_PU_RC_MASK                (1 << 14)
#define REG_RCOSC_PU_OSC_MASK               (1 << 15)

// REG_137
#define REG_RCOSC_CALIB_FTRIM_DR            (1 << 0)
#define REG_RCOSC_CALIB_FTRIM_SHIFT         1
#define REG_RCOSC_CALIB_FTRIM_MASK          (0x3F << REG_RCOSC_CALIB_FTRIM_SHIFT)
#define REG_RCOSC_CALIB_FTRIM(n)            BITFIELD_VAL(REG_RCOSC_CALIB_FTRIM, n)
#define REG_RCOSC_CALIB_FTRIM_FINE_DR       (1 << 7)
#define REG_RCOSC_CALIB_FTRIM_FINE_SHIFT    8
#define REG_RCOSC_CALIB_FTRIM_FINE_MASK     (0x1F << REG_RCOSC_CALIB_FTRIM_FINE_SHIFT)
#define REG_RCOSC_CALIB_FTRIM_FINE(n)       BITFIELD_VAL(REG_RCOSC_CALIB_FTRIM_FINE, n)
#define REG_RCOSC_CALIB_DONE_INTR_EN        (1 << 13)
#define REG_RCOSC_CALIB_DONE_INTR_MASK      (1 << 14)
#define REG_RCOSC_CALIB_DONE_INTR_CLR       (1 << 15)

// REG_138
#define REG_RCOSC_CALIB_THRE_DONE_SHIFT     0
#define REG_RCOSC_CALIB_THRE_DONE_MASK      (0xFF << REG_RCOSC_CALIB_THRE_DONE_SHIFT)
#define REG_RCOSC_CALIB_THRE_DONE(n)        BITFIELD_VAL(REG_RCOSC_CALIB_THRE_DONE, n)

// REG_139
#define RCOSC_CALIB_GOAL_CNT_15_0_SHIFT     0
#define RCOSC_CALIB_GOAL_CNT_15_0_MASK      (0xFFFF << RCOSC_CALIB_GOAL_CNT_15_0_SHIFT)
#define RCOSC_CALIB_GOAL_CNT_15_0(n)        BITFIELD_VAL(RCOSC_CALIB_GOAL_CNT_15_0, n)

// REG_13A
#define RCOSC_CALIB_GOAL_CNT_16             (1 << 15)

// REG_13B
#define RCOSC_CALIB_FTRIM_SHIFT             5
#define RCOSC_CALIB_FTRIM_MASK              (0x3F << RCOSC_CALIB_FTRIM_SHIFT)
#define RCOSC_CALIB_FTRIM(n)                BITFIELD_VAL(RCOSC_CALIB_FTRIM, n)
#define RCOSC_CALIB_STATE_SHIFT             11
#define RCOSC_CALIB_STATE_MASK              (0x3 << RCOSC_CALIB_STATE_SHIFT)
#define RCOSC_CALIB_STATE(n)                BITFIELD_VAL(RCOSC_CALIB_STATE, n)
#define RCOSC_CALIB_DONE_RAW_INTR           (1 << 13)

// REG_13C
#define PU_OSC_CAP_SENSOR_LDO_RCOSC_MASK    (1 << 0)
#define REG_RCOSC_48M_PU_LDO                (1 << 1)
#define REG_RCOSC_48M_FTRIM_DR              (1 << 2)

// REG_13D
#define REG_RCOSC_CALIB_32K_TIME_SHIFT      0
#define REG_RCOSC_CALIB_32K_TIME_MASK       (0x7FFF << REG_RCOSC_CALIB_32K_TIME_SHIFT)
#define REG_RCOSC_CALIB_32K_TIME(n)         BITFIELD_VAL(REG_RCOSC_CALIB_32K_TIME, n)

// REG_13E
#define REG_RCOSC_32K_CALIB_BEGIN_DELAY_SHIFT 0
#define REG_RCOSC_32K_CALIB_BEGIN_DELAY_MASK (0xF << REG_RCOSC_32K_CALIB_BEGIN_DELAY_SHIFT)
#define REG_RCOSC_32K_CALIB_BEGIN_DELAY(n)  BITFIELD_VAL(REG_RCOSC_32K_CALIB_BEGIN_DELAY, n)
#define RCOSC_CALIB_32K_STATE_SHIFT         4
#define RCOSC_CALIB_32K_STATE_MASK          (0x3 << RCOSC_CALIB_32K_STATE_SHIFT)
#define RCOSC_CALIB_32K_STATE(n)            BITFIELD_VAL(RCOSC_CALIB_32K_STATE, n)
#define RCOSC_CALIB_FTRIM_BUF_SHIFT         6
#define RCOSC_CALIB_FTRIM_BUF_MASK          (0x3F << RCOSC_CALIB_FTRIM_BUF_SHIFT)
#define RCOSC_CALIB_FTRIM_BUF(n)            BITFIELD_VAL(RCOSC_CALIB_FTRIM_BUF, n)

// REG_13F
#define RCOSC_PU_RC_32K_CALIB_STOP_CLR      (1 << 0)
#define REG_RCOSC_PU_RC                     (1 << 1)
#define REG_RCOSC_CALIB_RE_MODE             (1 << 2)
#define RCOSC_32K_CALIB_DR                  (1 << 3)
#define REG_RCOSC_32K_CALIB                 (1 << 4)

#endif