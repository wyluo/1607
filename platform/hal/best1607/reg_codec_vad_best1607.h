/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#ifndef __REG_CODEC_VAD_BEST1607_H__
#define __REG_CODEC_VAD_BEST1607_H__

#include "plat_types.h"

/* vad reg */
struct CODEC_VAD_T {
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
};

// reg_0c
#define CODEC_CODEC_RX_OVERFLOW                  (1 << 0)
#define CODEC_CODEC_RX_UNDERFLOW                 (1 << 1)
#define CODEC_CODEC_VAD_CPU_WAKEUP               (1 << 2)

// reg_14
#define CODEC_FIFO_COUNT_CH0(n)                  (((n) & 0x7FF) << 0)
#define CODEC_FIFO_COUNT_CH0_CMASK               (0x7FF << 0)
#define CODEC_FIFO_COUNT_CH0_SHIFT               (0)
#define CODEC_STATE_RX_CH(n)                     (((n) & 0xF) << 11)
#define CODEC_STATE_RX_CH_CMASK                  (0xF << 11)
#define CODEC_STATE_RX_CH_SHIFT                  (11)

// reg_1c
#define CODEC_RX_FIFO_DATA(n)                    (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RX_FIFO_DATA_CMASK                 (0xFFFFFFFF << 0)
#define CODEC_RX_FIFO_DATA_SHIFT                 (0)

// reg_20
#define CODEC_RX_FIFO_DATA(n)                    (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RX_FIFO_DATA_CMASK                 (0xFFFFFFFF << 0)
#define CODEC_RX_FIFO_DATA_SHIFT                 (0)

// reg_74
#define CODEC_CODEC_SARADC_DC_DOUT_SYNC(n)       (((n) & 0x1FFFF) << 0)
#define CODEC_CODEC_SARADC_DC_DOUT_SYNC_CMASK    (0x1FFFF << 0)
#define CODEC_CODEC_SARADC_DC_DOUT_SYNC_SHIFT    (0)

// reg_7c
#define CODEC_RESERVED_REG(n)                    (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RESERVED_REG_CMASK                 (0xFFFFFFFF << 0)
#define CODEC_RESERVED_REG_SHIFT                 (0)

// reg_80
#define CODEC_CODEC_TEST_PORT_SEL(n)             (((n) & 0x7) << 0)
#define CODEC_CODEC_TEST_PORT_SEL_CMASK          (0x7 << 0)
#define CODEC_CODEC_TEST_PORT_SEL_SHIFT          (0)
#define CODEC_CODEC_ADC_EN_DOUT_PHASE(n)         (((n) & 0xF) << 3)
#define CODEC_CODEC_ADC_EN_DOUT_PHASE_CMASK      (0xF << 3)
#define CODEC_CODEC_ADC_EN_DOUT_PHASE_SHIFT      (3)

// reg_88
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC(n)      (((n) & 0x1FFFFF) << 0)
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC_CMASK   (0x1FFFFF << 0)
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC_SHIFT   (0)


/* aon reg */
struct AON_VAD_T {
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
    __IO uint32_t REG_0D0;
    __IO uint32_t REG_0D4;
    __IO uint32_t REG_0D8;
    __IO uint32_t REG_0DC;
    __IO uint32_t REG_0E0;
    __IO uint32_t REG_0E4;
    __IO uint32_t REG_0E8;
    __IO uint32_t REG_0EC;
    __IO uint32_t REG_0F0;
    __IO uint32_t REG_0F4;
    __IO uint32_t REG_0F8;
    __IO uint32_t REG_0FC;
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
    __IO uint32_t REG_130;
    __IO uint32_t REG_134;
    __IO uint32_t REG_138;
    __IO uint32_t REG_13C;
    __IO uint32_t REG_140;
    __IO uint32_t REG_144;
    __IO uint32_t REG_148;
    __IO uint32_t REG_14C;
    __IO uint32_t REG_150;
    __IO uint32_t REG_154;
    __IO uint32_t REG_158;
    __IO uint32_t REG_15C;
    __IO uint32_t REG_160;
    __IO uint32_t REG_164;
    __IO uint32_t REG_168;
    __IO uint32_t REG_16C;
    __IO uint32_t REG_170;
    __IO uint32_t REG_174;
    __IO uint32_t REG_178;
    __IO uint32_t REG_17C;
    __IO uint32_t REG_180;
    __IO uint32_t REG_184;
    __IO uint32_t REG_188;
    __IO uint32_t REG_18C;
    __IO uint32_t REG_190;
    __IO uint32_t REG_194;
    __IO uint32_t REG_198;
    __IO uint32_t REG_19C;
    __IO uint32_t REG_1A0;
    __IO uint32_t REG_1A4;
    __IO uint32_t REG_1A8;
    __IO uint32_t REG_1AC;
    __IO uint32_t REG_1B0;
    __IO uint32_t REG_1B4;
    __IO uint32_t REG_1B8;
    __IO uint32_t REG_1BC;
    __IO uint32_t REG_1C0;
    __IO uint32_t REG_1C4;
    __IO uint32_t REG_1C8;
    __IO uint32_t REG_1CC;
    __IO uint32_t REG_1D0;
    __IO uint32_t REG_1D4;
    __IO uint32_t REG_1D8;
    __IO uint32_t REG_1DC;
    __IO uint32_t REG_1E0;
    __IO uint32_t REG_1E4;
    __IO uint32_t REG_1E8;
    __IO uint32_t REG_1EC;
    __IO uint32_t REG_1F0;
    __IO uint32_t REG_1F4;
    __IO uint32_t REG_1F8;
    __IO uint32_t REG_1FC;
    __IO uint32_t REG_200;
    __IO uint32_t REG_204;
    __IO uint32_t REG_208;
    __IO uint32_t REG_20C;
    __IO uint32_t REG_210;
    __IO uint32_t REG_214;
    __IO uint32_t REG_218;
    __IO uint32_t REG_21C;
    __IO uint32_t REG_220;
    __IO uint32_t REG_224;
    __IO uint32_t REG_228;
    __IO uint32_t REG_22C;
    __IO uint32_t REG_230;
    __IO uint32_t REG_234;
    __IO uint32_t REG_238;
    __IO uint32_t REG_23C;
    __IO uint32_t REG_240;
};

// reg_1e0
#define CODEC_CODEC_IF_EN                        (1 << 0)
#define CODEC_ADC_ENABLE                         (1 << 1)
#define CODEC_ADC_ENABLE_CH0                     (1 << 2)
#define CODEC_DMACTRL_RX                         (1 << 3)

// reg_1e4
#define CODEC_RX_FIFO_FLUSH_CH0                  (1 << 0)
#define CODEC_CODEC_RX_THRESHOLD(n)              (((n) & 0x7FF) << 1)
#define CODEC_CODEC_RX_THRESHOLD_MASK            (0x7FF << 1)
#define CODEC_CODEC_RX_THRESHOLD_SHIFT           (1)
#define CODEC_CODEC_WAKEUP_THRESHOLD(n)          (((n) & 0x7FF) << 12)
#define CODEC_CODEC_WAKEUP_THRESHOLD_MASK        (0x7FF << 12)
#define CODEC_CODEC_WAKEUP_THRESHOLD_SHIFT       (12)

// reg_1e8
#define CODEC_CODEC_RX_OVERFLOW_MSK              (1 << 0)
#define CODEC_CODEC_RX_UNDERFLOW_MSK             (1 << 1)
#define CODEC_CODEC_VAD_CPU_WAKEUP_MSK           (1 << 2)

// reg_1ec
#define CODEC_MODE_16BIT_ADC                     (1 << 0)
#define CODEC_MODE_24BIT_ADC                     (1 << 1)
#define CODEC_MODE_32BIT_ADC                     (1 << 2)
#define CODEC_MODE_HCLK_ACCESS                   (1 << 3)

// reg_1f0
#define CODEC_DIG_ANA_MIC_SEL                    (1 << 0)
#define CODEC_CODEC_SARADC_EN                    (1 << 1)
#define CODEC_CODEC_SARADC_IN_SIGNED             (1 << 2)
#define CODEC_CODEC_SR_SEL_SARADC(n)             (((n) & 0x7) << 3)
#define CODEC_CODEC_SR_SEL_SARADC_MASK           (0x7 << 3)
#define CODEC_CODEC_SR_SEL_SARADC_SHIFT          (3)
#define CODEC_CODEC_SARADC_INN_IIR_CNT(n)        (((n) & 0x3) << 6)
#define CODEC_CODEC_SARADC_INN_IIR_CNT_MASK      (0x3 << 6)
#define CODEC_CODEC_SARADC_INN_IIR_CNT_SHIFT     (6)
#define CODEC_CODEC_SARADC_DCF_BYPASS            (1 << 8)
#define CODEC_CODEC_SARADC_COEF_UDC(n)           (((n) & 0xFFFFF) << 9)
#define CODEC_CODEC_SARADC_COEF_UDC_MASK         (0xFFFFF << 9)
#define CODEC_CODEC_SARADC_COEF_UDC_SHIFT        (9)

// reg_1f4
#define CODEC_CODEC_SARADC_COEF0_A1(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF0_A1_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF0_A1_SHIFT        (0)

// reg_1f8
#define CODEC_CODEC_SARADC_COEF0_A2(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF0_A2_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF0_A2_SHIFT        (0)

// reg_1fc
#define CODEC_CODEC_SARADC_COEF0_B0(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF0_B0_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF0_B0_SHIFT        (0)

// reg_200
#define CODEC_CODEC_SARADC_COEF0_B1(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF0_B1_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF0_B1_SHIFT        (0)

// reg_204
#define CODEC_CODEC_SARADC_COEF0_B2(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF0_B2_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF0_B2_SHIFT        (0)

// reg_208
#define CODEC_CODEC_SARADC_COEF1_A1(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF1_A1_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF1_A1_SHIFT        (0)

// reg_20c
#define CODEC_CODEC_SARADC_COEF1_A2(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF1_A2_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF1_A2_SHIFT        (0)

// reg_210
#define CODEC_CODEC_SARADC_COEF1_B0(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF1_B0_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF1_B0_SHIFT        (0)

// reg_214
#define CODEC_CODEC_SARADC_COEF1_B1(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF1_B1_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF1_B1_SHIFT        (0)

// reg_218
#define CODEC_CODEC_SARADC_COEF1_B2(n)           (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_COEF1_B2_MASK         (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_COEF1_B2_SHIFT        (0)

// reg_220
#define CODEC_CODEC_SARADC_GAIN(n)               (((n) & 0xFFFFF) << 0)
#define CODEC_CODEC_SARADC_GAIN_MASK             (0xFFFFF << 0)
#define CODEC_CODEC_SARADC_GAIN_SHIFT            (0)
#define CODEC_CODEC_SARADC_GAIN_SEL              (1 << 20)
#define CODEC_CODEC_SARADC_GAIN_UPDATE           (1 << 21)
#define CODEC_CODEC_DOWN_SEL_SARADC(n)           (((n) & 0xF) << 22)
#define CODEC_CODEC_DOWN_SEL_SARADC_MASK         (0xF << 22)
#define CODEC_CODEC_DOWN_SEL_SARADC_SHIFT        (22)

// reg_224
#define CODEC_CODEC_SARADC_DC_DIN(n)             (((n) & 0x1FFFF) << 0)
#define CODEC_CODEC_SARADC_DC_DIN_MASK           (0x1FFFF << 0)
#define CODEC_CODEC_SARADC_DC_DIN_SHIFT          (0)
#define CODEC_CODEC_SARADC_DC_UPDATE             (1 << 17)

// reg_228
#define CODEC_CODEC_ADC_EN                       (1 << 0)
#define CODEC_CODEC_ADC_EN_CH0                   (1 << 1)

// reg_22c
#define CODEC_CODEC_ADC_SIGNED_CH0               (1 << 0)
#define CODEC_CODEC_ADC_IN_SEL_CH0               (1 << 1)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0(n)          (((n) & 0x3) << 2)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0_MASK        (0x3 << 2)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0_SHIFT       (2)
#define CODEC_CODEC_ADC_HBF3_BYPASS_CH0          (1 << 4)
#define CODEC_CODEC_ADC_HBF2_BYPASS_CH0          (1 << 5)
#define CODEC_CODEC_ADC_HBF1_BYPASS_CH0          (1 << 6)
#define CODEC_CODEC_ADC_GAIN_UPDATE_CH0          (1 << 7)
#define CODEC_CODEC_ADC_GAIN_SEL_CH0             (1 << 8)
#define CODEC_CODEC_ADC_GAIN_CH0(n)              (((n) & 0xFFFFF) << 9)
#define CODEC_CODEC_ADC_GAIN_CH0_MASK            (0xFFFFF << 9)
#define CODEC_CODEC_ADC_GAIN_CH0_SHIFT           (9)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0(n)          (((n) & 0x3) << 29)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0_MASK        (0x3 << 29)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0_SHIFT       (29)

// reg_230
#define CODEC_CODEC_ADC_DC_DIN_CH0(n)            (((n) & 0xFFFF) << 0)
#define CODEC_CODEC_ADC_DC_DIN_CH0_MASK          (0xFFFF << 0)
#define CODEC_CODEC_ADC_DC_DIN_CH0_SHIFT         (0)
#define CODEC_CODEC_ADC_DC_UPDATE_CH0            (1 << 16)
#define CODEC_CODEC_ADC_DC_SEL                   (1 << 17)
#define CODEC_CODEC_ADC_DCF_BYPASS_CH0           (1 << 18)
#define CODEC_CODEC_ADC_UDC_CH0(n)               (((n) & 0xF) << 19)
#define CODEC_CODEC_ADC_UDC_CH0_MASK             (0xF << 19)
#define CODEC_CODEC_ADC_UDC_CH0_SHIFT            (19)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0(n)         (((n) & 0x3) << 23)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0_MASK       (0x3 << 23)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0_SHIFT      (23)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0(n)         (((n) & 0x3) << 25)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0_MASK       (0x3 << 25)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0_SHIFT      (25)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0(n)         (((n) & 0x3) << 27)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0_MASK       (0x3 << 27)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0_SHIFT      (27)

// reg_234
#define CODEC_CODEC_PDM_ENABLE                   (1 << 0)
#define CODEC_CODEC_PDM_DATA_INV                 (1 << 1)
#define CODEC_CODEC_PDM_RATE_SEL(n)              (((n) & 0x3) << 2)
#define CODEC_CODEC_PDM_RATE_SEL_MASK            (0x3 << 2)
#define CODEC_CODEC_PDM_RATE_SEL_SHIFT           (2)
#define CODEC_CODEC_PDM_ADC_SEL_CH0              (1 << 4)
#define CODEC_CODEC_PDM_MUX_CH0                  (1 << 5)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0(n)         (((n) & 0x3) << 6)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0_MASK       (0x3 << 6)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0_SHIFT      (6)
#define CODEC_CODEC_PDM_RATE_SEL_UPDATE          (1 << 8)
#define CODEC_CODEC_PDM_SOFT_FLUSH               (1 << 9)
#define CODEC_CODEC_PDM_FLUSH_MODE               (1 << 10)
#define CODEC_CODEC_PDM_SW_L2H_MODE(n)           (((n) & 0x3) << 11)
#define CODEC_CODEC_PDM_SW_L2H_MODE_MASK         (0x3 << 11)
#define CODEC_CODEC_PDM_SW_L2H_MODE_SHIFT        (11)

// reg_238
#define CODEC_CODEC_RESAMPLE_ADC_ENABLE          (1 << 0)
#define CODEC_CODEC_RESAMPLE_ADC_PHASE_UPDATE    (1 << 1)

// reg_240
#define CODEC_CODEC_RESAMPLE_ADC_PHASE_INC(n)    (((n) & 0xFFFFFFFF) << 0)
#define CODEC_CODEC_RESAMPLE_ADC_PHASE_INC_MASK  (0xFFFFFFFF << 0)
#define CODEC_CODEC_RESAMPLE_ADC_PHASE_INC_SHIFT (0)

#endif
