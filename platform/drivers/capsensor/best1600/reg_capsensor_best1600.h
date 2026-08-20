/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#ifndef __REG_CAPSENSOR_BEST1600_H__
#define __REG_CAPSENSOR_BEST1600_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

enum CAPSENSOR_T {
    CAP_REG_00 = 0x0,
    CAP_REG_01,
    CAP_REG_02,
    CAP_REG_03,
    CAP_REG_04,
    CAP_REG_05,
    CAP_REG_06,
    CAP_REG_07,
    CAP_REG_08,
    CAP_REG_09,
    CAP_REG_0A,
    CAP_REG_0B,
    CAP_REG_0C,
    CAP_REG_0D,
    CAP_REG_0E,
    CAP_REG_0F,

    CAP_REG_10,
    CAP_REG_11,
    CAP_REG_12,
    CAP_REG_13,
    CAP_REG_14,
    CAP_REG_15,
    CAP_REG_16,
    CAP_REG_17,
    CAP_REG_18,
    CAP_REG_19,
    CAP_REG_1A,
    CAP_REG_1B,
    CAP_REG_1C,
    CAP_REG_1D,
    CAP_REG_1E,
    CAP_REG_1F,

    CAP_REG_20,
    CAP_REG_21,
    CAP_REG_22,
    CAP_REG_23,
    CAP_REG_24,
    CAP_REG_25,
    CAP_REG_26,
    CAP_REG_27,
    CAP_REG_28,
    CAP_REG_29,
    CAP_REG_2A,
    CAP_REG_2B,
    CAP_REG_2C,
    CAP_REG_2D,
    CAP_REG_2E,
    CAP_REG_2F,

    CAP_REG_30,
    CAP_REG_31,
    CAP_REG_32,
    CAP_REG_33,
    CAP_REG_34,
    CAP_REG_35,
    CAP_REG_36,
    CAP_REG_37,
    CAP_REG_38,
    CAP_REG_39,
    CAP_REG_3A,
    CAP_REG_3B,
    CAP_REG_3C,
    CAP_REG_3D,
    CAP_REG_3E,
    CAP_REG_3F,

    CAP_REG_40,
    CAP_REG_41,
    CAP_REG_42,
    CAP_REG_43,
    CAP_REG_44,
    CAP_REG_45,
    CAP_REG_46,
    CAP_REG_47,
    CAP_REG_48,
    CAP_REG_49,
    CAP_REG_4A,
    CAP_REG_4B,
    CAP_REG_4C,
    CAP_REG_4D,
    CAP_REG_4E,
    CAP_REG_4F,

    CAP_REG_50,
    CAP_REG_51,
    CAP_REG_52,
    CAP_REG_53,
    CAP_REG_54,
    CAP_REG_55,
    CAP_REG_56,
    CAP_REG_57,
    CAP_REG_58,
    CAP_REG_59,
    CAP_REG_5A,
    CAP_REG_5B,
    CAP_REG_5C,
    CAP_REG_5D,
    CAP_REG_5E,
    CAP_REG_5F,

    CAP_REG_60,
    CAP_REG_61,
    CAP_REG_62,
    CAP_REG_63,
    CAP_REG_64,
    CAP_REG_65,
    CAP_REG_66,
    CAP_REG_67,
    CAP_REG_68,
    CAP_REG_69,
    CAP_REG_6A,
    CAP_REG_6B,
    CAP_REG_6C,
    CAP_REG_6D,
    CAP_REG_6E,
    CAP_REG_6F,

    CAP_REG_70,
    CAP_REG_71,
    CAP_REG_72,
    CAP_REG_73,
    CAP_REG_74,
    CAP_REG_75,
    CAP_REG_76,
    CAP_REG_77,
    CAP_REG_78,
    CAP_REG_79,
    CAP_REG_7A,
    CAP_REG_7B,
    CAP_REG_7C,
    CAP_REG_7D,
    CAP_REG_7E,
    CAP_REG_7F,

    CAP_REG_80,
    CAP_REG_81,
    CAP_REG_82,
    CAP_REG_83,
    CAP_REG_84,
};

// REG_01
#define FSM_EN                          (1 << 0)
#define CDC_SDM_MODE_DR                 (1 << 1)
#define CDC_SDM_MODE_REG                (1 << 2)
#define CDC_SAR_N_MODE_REG              (1 << 3)
#define CDC_SAR_P_MODE_DR               (1 << 4)
#define CDC_SAR_P_MODE_REG              (1 << 5)
#define CDC_CAL_N_MODE_DR               (1 << 6)
#define CDC_CAL_N_MODE_REG              (1 << 7)
#define CDC_CAL_P_MODE_DR               (1 << 8)
#define CDC_CAL_P_MODE_REG              (1 << 9)
#define CDC_P_MODE_DR                   (1 << 10)
#define CDC_P_MODE_REG                  (1 << 11)
#define CDC_PU_VREF0P7_REG              (1 << 12)
#define CDC_PU_LDO_REG                  (1 << 13)
#define CDC_PU_CDC_DR                   (1 << 14)
#define CDC_PU_CDC_REG                  (1 << 15)

// REG_02
#define CDC_PU_N_CHAN_DR                (1 << 0)
#define CDC_PU_N_CHAN_REG               (1 << 1)
#define CDC_PU_P_CHAN_DR                (1 << 2)
#define CDC_PU_P_CHAN_REG               (1 << 3)
#define ACTIVE_CH_NUM_SHIFT             4
#define ACTIVE_CH_NUM_MASK              (0x7 << ACTIVE_CH_NUM_SHIFT)
#define ACTIVE_CH_NUM(n)                BITFIELD_VAL(ACTIVE_CH_NUM, n)
#define OPERATION_MODE_SHIFT            7
#define OPERATION_MODE_MASK             (0x3 << OPERATION_MODE_SHIFT)
#define OPERATION_MODE(n)               BITFIELD_VAL(OPERATION_MODE, n)
#define POWER_MODE_DR                   (1 << 9)
#define POWER_MODE_REG                  (1 << 10)
#define CDC_DLATCH_IBSEL_SHIFT          11
#define CDC_DLATCH_IBSEL_MASK           (0xF << CDC_DLATCH_IBSEL_SHIFT)
#define CDC_DLATCH_IBSEL(n)             BITFIELD_VAL(CDC_DLATCH_IBSEL, n)
#define CDC_RSTB                        (1 << 15)

// REG_03
#define CDC_SAR_P_BIT_IN_DR             (1 << 0)
#define CDC_BASELINE_N_BIT_IN_DR        (1 << 1)
#define CDC_BASELINE_P_BIT_IN_DR        (1 << 2)
#define NDAC_MODE_DR                    (1 << 3)
#define NDAC_MODE_REG                   (1 << 4)
#define PDAC_MODE_DR                    (1 << 5)
#define PDAC_MODE_REG                   (1 << 6)
#define CDC_N_MODE_DR                   (1 << 7)
#define CDC_N_MODE_REG                  (1 << 8)
#define CDC_LDO_VSEL_REG_SHIFT          9
#define CDC_LDO_VSEL_REG_MASK           (0x7 << CDC_LDO_VSEL_REG_SHIFT)
#define CDC_LDO_VSEL_REG(n)             BITFIELD_VAL(CDC_LDO_VSEL_REG, n)
#define CDC_LDO_ISEL_REG_SHIFT          12
#define CDC_LDO_ISEL_REG_MASK           (0xF << CDC_LDO_ISEL_REG_SHIFT)
#define CDC_LDO_ISEL_REG(n)             BITFIELD_VAL(CDC_LDO_ISEL_REG, n)

// REG_04
#define CH_IDX_1_SAMPLE_POINT_SHIFT          0
#define CH_IDX_1_SAMPLE_POINT_MASK           (0xFF << CH_IDX_1_SAMPLE_POINT_SHIFT)
#define CH_IDX_1_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_1_SAMPLE_POINT, n)
#define CH_IDX_0_SAMPLE_POINT_SHIFT          8
#define CH_IDX_0_SAMPLE_POINT_MASK           (0xFF << CH_IDX_0_SAMPLE_POINT_SHIFT)
#define CH_IDX_0_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_0_SAMPLE_POINT, n)

// REG_05
#define CH_IDX_3_SAMPLE_POINT_SHIFT          0
#define CH_IDX_3_SAMPLE_POINT_MASK           (0xFF << CH_IDX_3_SAMPLE_POINT_SHIFT)
#define CH_IDX_3_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_3_SAMPLE_POINT, n)
#define CH_IDX_2_SAMPLE_POINT_SHIFT          8
#define CH_IDX_2_SAMPLE_POINT_MASK           (0xFF << CH_IDX_2_SAMPLE_POINT_SHIFT)
#define CH_IDX_2_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_2_SAMPLE_POINT, n)

// REG_06
#define CH_IDX_5_SAMPLE_POINT_SHIFT          0
#define CH_IDX_5_SAMPLE_POINT_MASK           (0xFF << CH_IDX_5_SAMPLE_POINT_SHIFT)
#define CH_IDX_5_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_5_SAMPLE_POINT, n)
#define CH_IDX_4_SAMPLE_POINT_SHIFT          8
#define CH_IDX_4_SAMPLE_POINT_MASK           (0xFF << CH_IDX_4_SAMPLE_POINT_SHIFT)
#define CH_IDX_4_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_4_SAMPLE_POINT, n)

// REG_07
#define CH_IDX_7_SAMPLE_POINT_SHIFT          0
#define CH_IDX_7_SAMPLE_POINT_MASK           (0xFF << CH_IDX_7_SAMPLE_POINT_SHIFT)
#define CH_IDX_7_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_7_SAMPLE_POINT, n)
#define CH_IDX_6_SAMPLE_POINT_SHIFT          8
#define CH_IDX_6_SAMPLE_POINT_MASK           (0xFF << CH_IDX_6_SAMPLE_POINT_SHIFT)
#define CH_IDX_6_SAMPLE_POINT(n)             BITFIELD_VAL(CH_IDX_6_SAMPLE_POINT, n)

// REG_08
#define CDC_BASELINE_N_OUT_CH0_R_REG_SHIFT   0
#define CDC_BASELINE_N_OUT_CH0_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH0_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH0_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH0_R_REG, n)
#define CDC_BASELINE_N_OUT_CH1_R_REG_SHIFT   8
#define CDC_BASELINE_N_OUT_CH1_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH1_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH1_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH1_R_REG, n)

// REG_09
#define CDC_BASELINE_N_OUT_CH2_R_REG_SHIFT   0
#define CDC_BASELINE_N_OUT_CH2_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH2_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH2_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH2_R_REG, n)
#define CDC_BASELINE_N_OUT_CH3_R_REG_SHIFT   8
#define CDC_BASELINE_N_OUT_CH3_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH3_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH3_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH3_R_REG, n)

// REG_0A
#define CDC_BASELINE_N_OUT_CH4_R_REG_SHIFT   0
#define CDC_BASELINE_N_OUT_CH4_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH4_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH4_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH4_R_REG, n)
#define CDC_BASELINE_N_OUT_CH5_R_REG_SHIFT   8
#define CDC_BASELINE_N_OUT_CH5_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH5_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH5_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH5_R_REG, n)

// REG_0B
#define CDC_BASELINE_N_OUT_CH6_R_REG_SHIFT   0
#define CDC_BASELINE_N_OUT_CH6_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH6_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH6_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH6_R_REG, n)
#define CDC_BASELINE_N_OUT_CH7_R_REG_SHIFT   8
#define CDC_BASELINE_N_OUT_CH7_R_REG_MASK    (0xFF << CDC_BASELINE_N_OUT_CH7_R_REG_SHIFT)
#define CDC_BASELINE_N_OUT_CH7_R_REG(n)      BITFIELD_VAL(CDC_BASELINE_N_OUT_CH7_R_REG, n)

// REG_0C
#define CDC_BASELINE_P_OUT_CH0_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH0_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH0_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH0_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH0_REG, n)

// REG_0D
#define CDC_BASELINE_P_OUT_CH1_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH1_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH1_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH1_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH1_REG, n)

// REG_0E
#define CDC_BASELINE_P_OUT_CH2_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH2_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH2_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH2_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH2_REG, n)

// REG_0F
#define CDC_BASELINE_P_OUT_CH3_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH3_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH3_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH3_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH3_REG, n)

// REG_10
#define CDC_BASELINE_P_OUT_CH4_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH4_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH4_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH4_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH4_REG, n)

// REG_11
#define CDC_BASELINE_P_OUT_CH5_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH5_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH5_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH5_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH5_REG, n)

// REG_12
#define CDC_BASELINE_P_OUT_CH6_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH6_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH6_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH6_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH6_REG, n)

// REG_13
#define CDC_BASELINE_P_OUT_CH7_REG_SHIFT     0
#define CDC_BASELINE_P_OUT_CH7_REG_MASK      (0x3FF << CDC_BASELINE_P_OUT_CH7_REG_SHIFT)
#define CDC_BASELINE_P_OUT_CH7_REG(n)        BITFIELD_VAL(CDC_BASELINE_P_OUT_CH7_REG, n)

// REG_3E
#define FIFO_DATA_NUM_TH_SHIFT               0
#define FIFO_DATA_NUM_TH_MASK                (0xFF << FIFO_DATA_NUM_TH_SHIFT)
#define FIFO_DATA_NUM_TH(n)                  BITFIELD_VAL(FIFO_DATA_NUM_TH, n)
#define CHIP_ADDR_I2C_SHIFT                  8
#define CHIP_ADDR_I2C_MASK                   (0x7F << CHIP_ADDR_I2C_SHIFT)
#define CHIP_ADDR_I2C(n)                     BITFIELD_VAL(CHIP_ADDR_I2C, n)

// REG_54
#define FIFO_WR_CLK_DR                       (1 << 0)
#define FIFO_RD_CLK_DR                       (1 << 1)
#define FIFO_RD_DEBUG_REG                    (1 << 2)
#define FIFO_RD_DEBUG_DR                     (1 << 3)
#define FIFO_CLK_DR                          (1 << 4)

// REG_80
#define FIFO_TAG_EN                          (1 << 0)
#define CDC_CAL_BASELINE_DONE_ALL_DR         (1 << 1)
#define CDC_CAL_BASELINE_DONE_ALL_REG        (1 << 2)
#define CDC_SAR_DONE_ALL_DR                  (1 << 3)
#define CDC_SAR_DONE_ALL_REG                 (1 << 4)
#define ADDR_DR                              (1 << 5)
#define ADDR_REG_SHIFT                       6
#define ADDR_REG_MASK                        (0x7F << ADDR_REG_SHIFT)
#define ADDR_REG(n)                          BITFIELD_VAL(ADDR_REG, n)


#ifdef __cplusplus
}
#endif

#endif // __REG_CAPSENSOR_BEST1600_H__
