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
#ifndef __REG_ANALOG_BEST1810P_H__
#define __REG_ANALOG_BEST1810P_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

enum ANA_REG_T {
    ANA_REG_001     = 0x1,
    ANA_REG_002     = 0x2,
    ANA_REG_003     = 0x3,
    ANA_REG_005     = 0x5,
    ANA_REG_006     = 0x6,
    ANA_REG_007     = 0x7,
    ANA_REG_011     = 0x11,
    ANA_REG_014     = 0x14,
    ANA_REG_110     = 0x110,
    ANA_REG_111     = 0x111,
    ANA_REG_112     = 0x112,
    ANA_REG_115     = 0x115,
    ANA_REG_116     = 0x116,
    ANA_REG_117     = 0x117,
    ANA_REG_118     = 0x118,
    ANA_REG_120     = 0x120,
    ANA_REG_121     = 0x121,
    ANA_REG_122     = 0x122,
    ANA_REG_130     = 0x130,
    ANA_REG_131     = 0x131,
    ANA_REG_13C     = 0x13C,
};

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

// REG_014
#define REG_SEL_CAPSENSOR_OSC               (1 << 0)
#define REG_CFG_CAPSENSOR_DIV_SHIFT         1
#define REG_CFG_CAPSENSOR_DIV_MASK          (0x7FF << REG_CFG_CAPSENSOR_DIV_SHIFT)
#define REG_CFG_CAPSENSOR_DIV(n)            BITFIELD_VAL(REG_CFG_CAPSENSOR_DIV, n)
#define REG_CLK_CAPSENSOR_GATE_EN           (1 << 12)
#define REG_CLK_32K_CAPSENSOR_GATE_EN       (1 << 13)
#define SOFT_RESETN_CAPSENSOR               (1 << 14)
#define SOFT_RESETN_CAPSENSOR_REG           (1 << 15)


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
#define REG_CODEC_FLL_PU_LDO                (1 << 12)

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

// REG_13C
#define PU_OSC_CAP_SENSOR_LDO_RCOSC_MASK    (1 << 0)
#define REG_RCOSC_48M_PU_LDO                (1 << 1)
#define REG_RCOSC_48M_FTRIM_DR              (1 << 2)

#ifdef __cplusplus
}
#endif

#endif
