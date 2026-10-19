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
#ifndef __REG_CODEC_VAD_BEST1605_H__
#define __REG_CODEC_VAD_BEST1605_H__

#include "plat_types.h"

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
    __IO uint32_t REG_090;
};

// reg_00
#define CODEC_CODEC_IF_EN                                   (1 << 0)
#define CODEC_ADC_ENABLE                                    (1 << 1)
#define CODEC_ADC_ENABLE_CH0                                (1 << 2)
#define CODEC_DMACTRL_RX                                    (1 << 3)

// reg_04
#define CODEC_RX_FIFO_FLUSH_CH0                             (1 << 0)
#define CODEC_CODEC_RX_THRESHOLD(n)                         (((n) & 0xF) << 1)
#define CODEC_CODEC_RX_THRESHOLD_MASK                       (0xF << 1)
#define CODEC_CODEC_RX_THRESHOLD_SHIFT                      (1)

// reg_0c
#define CODEC_CODEC_RX_OVERFLOW                             (1 << 0)
#define CODEC_CODEC_RX_UNDERFLOW                            (1 << 1)

// reg_10
#define CODEC_CODEC_RX_OVERFLOW_MSK                         (1 << 0)
#define CODEC_CODEC_RX_UNDERFLOW_MSK                        (1 << 1)

// reg_14
#define CODEC_FIFO_COUNT_CH0(n)                             (((n) & 0xF) << 0)
#define CODEC_FIFO_COUNT_CH0_MASK                           (0xF << 0)
#define CODEC_FIFO_COUNT_CH0_SHIFT                          (0)

// reg_1c
#define CODEC_RX_FIFO_DATA(n)                               (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RX_FIFO_DATA_MASK                             (0xFFFFFFFF << 0)
#define CODEC_RX_FIFO_DATA_SHIFT                            (0)

// reg_20
#define CODEC_RX_FIFO_DATA(n)                               (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RX_FIFO_DATA_MASK                             (0xFFFFFFFF << 0)
#define CODEC_RX_FIFO_DATA_SHIFT                            (0)

// reg_40
#define CODEC_MODE_16BIT_ADC                                (1 << 0)
#define CODEC_MODE_24BIT_ADC                                (1 << 1)
#define CODEC_MODE_32BIT_ADC                                (1 << 2)
#define CODEC_MODE_HCLK_ACCESS                              (1 << 3)

// reg_7c
#define CODEC_RESERVED_REG(n)                               (((n) & 0xFFFFFFFF) << 0)
#define CODEC_RESERVED_REG_MASK                             (0xFFFFFFFF << 0)
#define CODEC_RESERVED_REG_SHIFT                            (0)

// reg_80
#define CODEC_CODEC_ADC_EN                                  (1 << 0)
#define CODEC_CODEC_ADC_EN_CH0                              (1 << 1)
#define CODEC_CODEC_TEST_PORT_SEL(n)                        (((n) & 0x7) << 2)
#define CODEC_CODEC_TEST_PORT_SEL_MASK                      (0x7 << 2)
#define CODEC_CODEC_TEST_PORT_SEL_SHIFT                     (2)

// reg_84
#define CODEC_CODEC_ADC_SIGNED_CH0                          (1 << 0)
#define CODEC_CODEC_ADC_IN_SEL_CH0                          (1 << 1)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0(n)                     (((n) & 0x3) << 2)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0_MASK                   (0x3 << 2)
#define CODEC_CODEC_ADC_DOWN_SEL_CH0_SHIFT                  (2)
#define CODEC_CODEC_ADC_HBF3_BYPASS_CH0                     (1 << 4)
#define CODEC_CODEC_ADC_HBF2_BYPASS_CH0                     (1 << 5)
#define CODEC_CODEC_ADC_HBF1_BYPASS_CH0                     (1 << 6)
#define CODEC_CODEC_ADC_GAIN_UPDATE_CH0                     (1 << 7)
#define CODEC_CODEC_ADC_GAIN_SEL_CH0                        (1 << 8)
#define CODEC_CODEC_ADC_GAIN_CH0(n)                         (((n) & 0xFFFFF) << 9)
#define CODEC_CODEC_ADC_GAIN_CH0_MASK                       (0xFFFFF << 9)
#define CODEC_CODEC_ADC_GAIN_CH0_SHIFT                      (9)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0(n)                     (((n) & 0x3) << 29)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0_MASK                   (0x3 << 29)
#define CODEC_CODEC_ADC_HBF3_SEL_CH0_SHIFT                  (29)

// reg_88
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC(n)                 (((n) & 0x1FFFFF) << 0)
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC_MASK               (0x1FFFFF << 0)
#define CODEC_CODEC_ADC_DC_DOUT_CH0_SYNC_SHIFT              (0)

// reg_8c
#define CODEC_CODEC_ADC_DC_DIN_CH0(n)                       (((n) & 0xFFFF) << 0)
#define CODEC_CODEC_ADC_DC_DIN_CH0_MASK                     (0xFFFF << 0)
#define CODEC_CODEC_ADC_DC_DIN_CH0_SHIFT                    (0)
#define CODEC_CODEC_ADC_DC_UPDATE_CH0                       (1 << 16)
#define CODEC_CODEC_ADC_DC_SEL                              (1 << 17)
#define CODEC_CODEC_ADC_DCF_BYPASS_CH0                      (1 << 18)
#define CODEC_CODEC_ADC_UDC_CH0(n)                          (((n) & 0xF) << 19)
#define CODEC_CODEC_ADC_UDC_CH0_MASK                        (0xF << 19)
#define CODEC_CODEC_ADC_UDC_CH0_SHIFT                       (19)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0(n)                    (((n) & 0x3) << 23)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0_MASK                  (0x3 << 23)
#define CODEC_CODEC_ADC_SINC1_CAS_CH0_SHIFT                 (23)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0(n)                    (((n) & 0x3) << 25)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0_MASK                  (0x3 << 25)
#define CODEC_CODEC_ADC_SINC2_CAS_CH0_SHIFT                 (25)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0(n)                    (((n) & 0x3) << 27)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0_MASK                  (0x3 << 27)
#define CODEC_CODEC_ADC_SINC3_CAS_CH0_SHIFT                 (27)

// reg_90
#define CODEC_CODEC_PDM_ENABLE                              (1 << 0)
#define CODEC_CODEC_PDM_DATA_INV                            (1 << 1)
#define CODEC_CODEC_PDM_RATE_SEL(n)                         (((n) & 0x3) << 2)
#define CODEC_CODEC_PDM_RATE_SEL_MASK                       (0x3 << 2)
#define CODEC_CODEC_PDM_RATE_SEL_SHIFT                      (2)
#define CODEC_CODEC_PDM_ADC_SEL_CH0                         (1 << 4)
#define CODEC_CODEC_PDM_MUX_CH0                             (1 << 5)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0(n)                    (((n) & 0x3) << 6)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0_MASK                  (0x3 << 6)
#define CODEC_CODEC_PDM_CAP_PHASE_CH0_SHIFT                 (6)
#define CODEC_CODEC_PDM_RATE_SEL_UPDATE                     (1 << 8)
#define CODEC_CODEC_PDM_SOFT_FLUSH                          (1 << 9)
#define CODEC_CODEC_PDM_FLUSH_MODE                          (1 << 10)
#define CODEC_CODEC_PDM_SW_L2H_MODE                         (1 << 11)

#endif
