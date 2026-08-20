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
#ifndef __REG_PSRAMPHY_BEST1607_H__
#define __REG_PSRAMPHY_BEST1607_H__

#include "plat_types.h"

enum PSRAMPHY_REG_T {
    PSRAMPHY_REG_00 = 0x00,
    PSRAMPHY_REG_01 = 0x01,
    PSRAMPHY_REG_02 = 0x02,
    PSRAMPHY_REG_03 = 0x03,
    PSRAMPHY_REG_04 = 0x04,
    PSRAMPHY_REG_05 = 0x05,
    PSRAMPHY_REG_06 = 0x06,
    PSRAMPHY_REG_07 = 0x07,
    PSRAMPHY_REG_08 = 0x08,
    PSRAMPHY_REG_09 = 0x09,
    PSRAMPHY_REG_0A = 0x0A,
    PSRAMPHY_REG_0B = 0x0B,
    PSRAMPHY_REG_0C = 0x0C,
    PSRAMPHY_REG_0D = 0x0D,
    PSRAMPHY_REG_0E = 0x0E,
    PSRAMPHY_REG_0F = 0x0F,
    PSRAMPHY_REG_15 = 0x15,
    PSRAMPHY_REG_16 = 0x16,
    PSRAMPHY_REG_17 = 0x17,
    PSRAMPHY_REG_18 = 0x18,
    PSRAMPHY_REG_19 = 0x19,
    PSRAMPHY_REG_1A = 0x1A,
    PSRAMPHY_REG_1B = 0x1B,
    PSRAMPHY_REG_1C = 0x1C,
    PSRAMPHY_REG_1D = 0x1D,
    PSRAMPHY_REG_1E = 0x1E,
    PSRAMPHY_REG_1F = 0x1F,
    PSRAMPHY_REG_20 = 0x20,
    PSRAMPHY_REG_21 = 0x21,
    PSRAMPHY_REG_22 = 0x22,
    PSRAMPHY_REG_23 = 0x23,
    PSRAMPHY_REG_24 = 0x24,
    PSRAMPHY_REG_25 = 0x25,
    PSRAMPHY_REG_26 = 0x26,
    PSRAMPHY_REG_27 = 0x27,
    PSRAMPHY_REG_28 = 0x28,
    PSRAMPHY_REG_29 = 0x29,
    PSRAMPHY_REG_2A = 0x2A,
    PSRAMPHY_REG_2B = 0x2B,
    PSRAMPHY_REG_2C = 0x2C,
    PSRAMPHY_REG_2D = 0x2D,
    PSRAMPHY_REG_2E = 0x2E,
    PSRAMPHY_REG_2F = 0x2F,
    PSRAMPHY_REG_35 = 0x35,
    PSRAMPHY_REG_36 = 0x36,
    PSRAMPHY_REG_37 = 0x37,
    PSRAMPHY_REG_38 = 0x38,
    PSRAMPHY_REG_39 = 0x39,
    PSRAMPHY_REG_3A = 0x3A,
    PSRAMPHY_REG_3B = 0x3B,
    PSRAMPHY_REG_3C = 0x3C,
    PSRAMPHY_REG_3D = 0x3D,
    PSRAMPHY_REG_3E = 0x3E,
    PSRAMPHY_REG_3F = 0x3F,
    PSRAMPHY_REG_40 = 0x40,
    PSRAMPHY_REG_50 = 0x50,
    PSRAMPHY_REG_51 = 0x51,
    PSRAMPHY_REG_52 = 0x52,
    PSRAMPHY_REG_53 = 0x53,
    PSRAMPHY_REG_54 = 0x54,
    PSRAMPHY_REG_60 = 0x60,
    PSRAMPHY_REG_8B = 0x8b,
};

// reg_0x00
#define REVID_SHIFT                             (0)
#define REVID_MASK                              (0xf << 0)
#define REVID(n)                                (((n) & 0xf) << 0)
#define CHIP_ID_SHIFT                           (4)
#define CHIP_ID_MASK                            (0xfff << 4)
#define CHIP_ID(n)                              (((n) & 0xfff) << 4)

// reg_0x01
#define REG0_PSRAM_ODT_SHIFT                    (0)
#define REG0_PSRAM_ODT_MASK                     (0x3 << 0)
#define REG0_PSRAM_ODT(n)                       (((n) & 0x3) << 0)
#define REG0_PSRAM_PLDN                         (1 << 2)
#define REG0_PSRAM_PLDN_CEB                     (1 << 3)
#define REG0_PSRAM_PLDN_DQS_SHIFT               (4)
#define REG0_PSRAM_PLDN_DQS_MASK                (0x3 << 4)
#define REG0_PSRAM_PLDN_DQS(n)                  (((n) & 0x3) << 4)
#define REG0_PSRAM_PLDN_OFF                     (1 << 6)
#define REG0_PSRAM_PLDN_RESET                   (1 << 7)
#define REG0_PSRAM_PLUP                         (1 << 8)
#define REG0_PSRAM_PLUP_CEB                     (1 << 9)
#define REG0_PSRAM_PLUP_DQS_SHIFT               (10)
#define REG0_PSRAM_PLUP_DQS_MASK                (0x3 << 10)
#define REG0_PSRAM_PLUP_DQS(n)                  (((n) & 0x3) << 10)
#define REG0_PSRAM_PLUP_RESET                   (1 << 12)

// reg_0x02
#define REG0_PSRAM_PU_RCV                       (1 << 0)
#define REG0_PSRAM_PU_SCHMMITT                  (1 << 1)
#define REG0_PSRAM_PAD_EN_SEL                   (1 << 2)
#define REG0_PSRAM_RSTB_SEL                     (1 << 3)
#define REG0_PSRAM_WR_PUSH_SEL                  (1 << 4)
#define REG0_PSRAM_PLDN_CLK_SHIFT               (5)
#define REG0_PSRAM_PLDN_CLK_MASK                (0x3 << 5)
#define REG0_PSRAM_PLDN_CLK(n)                  (((n) & 0x3) << 5)
#define REG0_PSRAM_PLUP_CLK_SHIFT               (7)
#define REG0_PSRAM_PLUP_CLK_MASK                (0x3 << 7)
#define REG0_PSRAM_PLUP_CLK(n)                  (((n) & 0x3) << 7)
#define REG0_PSRAM_DATA_RDY_SEL                 (1 << 9)
#define REG0_PSRAM_CEB_RESET_SEL                (1 << 10)

// reg_0x03
#define REG0_PSRAM_RANGE_CK_SHIFT               (0)
#define REG0_PSRAM_RANGE_CK_MASK                (0x3 << 0)
#define REG0_PSRAM_RANGE_CK(n)                  (((n) & 0x3) << 0)
#define REG0_PSRAM_RX_BIAS_SHIFT                (2)
#define REG0_PSRAM_RX_BIAS_MASK                 (0x3 << 2)
#define REG0_PSRAM_RX_BIAS(n)                   (((n) & 0x3) << 2)
#define REG0_PSRAM_RX_VREF_TUNE_SHIFT           (4)
#define REG0_PSRAM_RX_VREF_TUNE_MASK            (0x1f << 4)
#define REG0_PSRAM_RX_VREF_TUNE(n)              (((n) & 0x1f) << 4)
#define REG0_PSRAM_TX_RD_CK_DLY_SHIFT           (9)
#define REG0_PSRAM_TX_RD_CK_DLY_MASK            (0x7 << 9)
#define REG0_PSRAM_TX_RD_CK_DLY(n)              (((n) & 0x7) << 9)
#define REG0_PSRAM_TX_RD_CK_PSEL                (1 << 12)
#define REG0_PSRAM_TX_WR_CK_PSEL                (1 << 13)

// reg_0x04
#define REG0_PSRAM_TX_RD_POINTER_DLY_SHIFT      (0)
#define REG0_PSRAM_TX_RD_POINTER_DLY_MASK       (0x7 << 0)
#define REG0_PSRAM_TX_RD_POINTER_DLY(n)         (((n) & 0x7) << 0)
#define REG0_PSRAM_TX_RD_POINTER_PSEL           (1 << 3)
#define REG0_PSRAM_TXDRV_SHIFT                  (4)
#define REG0_PSRAM_TXDRV_MASK                   (0x7 << 4)
#define REG0_PSRAM_TXDRV(n)                     (((n) & 0x7) << 4)
#define REG0_PSRAM_TXDRV_CLK_SHIFT              (7)
#define REG0_PSRAM_TXDRV_CLK_MASK               (0x7 << 7)
#define REG0_PSRAM_TXDRV_CLK(n)                 (((n) & 0x7) << 7)
#define REG0_PSRAM_TXDRV_DQS_SHIFT              (10)
#define REG0_PSRAM_TXDRV_DQS_MASK               (0x7 << 10)
#define REG0_PSRAM_TXDRV_DQS(n)                 (((n) & 0x7) << 10)

// reg_0x05
#define REG0_PSRAM_TX_CEB_DLY_SHIFT             (0)
#define REG0_PSRAM_TX_CEB_DLY_MASK              (0x1f << 0)
#define REG0_PSRAM_TX_CEB_DLY(n)                (((n) & 0x1f) << 0)
#define REG0_PSRAM_TX_CLK_DLY_SHIFT             (5)
#define REG0_PSRAM_TX_CLK_DLY_MASK              (0x1f << 5)
#define REG0_PSRAM_TX_CLK_DLY(n)                (((n) & 0x1f) << 5)
#define REG0_PSRAM_TX_DQS_DLY_SHIFT             (10)
#define REG0_PSRAM_TX_DQS_DLY_MASK              (0x1f << 10)
#define REG0_PSRAM_TX_DQS_DLY(n)                (((n) & 0x1f) << 10)

// reg_0x06
#define REG0_PSRAM_TX_DM_DLY_SHIFT              (0)
#define REG0_PSRAM_TX_DM_DLY_MASK               (0x1f << 0)
#define REG0_PSRAM_TX_DM_DLY(n)                 (((n) & 0x1f) << 0)
#define REG0_PSRAM_RX_DQS_DLY_SHIFT             (5)
#define REG0_PSRAM_RX_DQS_DLY_MASK              (0x1f << 5)
#define REG0_PSRAM_RX_DQS_DLY(n)                (((n) & 0x1f) << 5)
#define REG0_PSRAM_RX_CLK_DLY_SHIFT             (10)
#define REG0_PSRAM_RX_CLK_DLY_MASK              (0x1f << 10)
#define REG0_PSRAM_RX_CLK_DLY(n)                (((n) & 0x1f) << 10)

// reg_0x07
#define REG0_PSRAM_TX_DQ_DLY_0_14_SHIFT         (0)
#define REG0_PSRAM_TX_DQ_DLY_0_14_MASK          (0x7fff << 0)
#define REG0_PSRAM_TX_DQ_DLY_0_14(n)            (((n) & 0x7fff) << 0)

// reg_0x08
#define REG0_PSRAM_TX_DQ_DLY_15_29_SHIFT        (0)
#define REG0_PSRAM_TX_DQ_DLY_15_29_MASK         (0x7fff << 0)
#define REG0_PSRAM_TX_DQ_DLY_15_29(n)           (((n) & 0x7fff) << 0)

// reg_0x09
#define REG0_PSRAM_TX_DQ_DLY_30_39_SHIFT        (0)
#define REG0_PSRAM_TX_DQ_DLY_30_39_MASK         (0x3ff << 0)
#define REG0_PSRAM_TX_DQ_DLY_30_39(n)           (((n) & 0x3ff) << 0)

// reg_0x0a
#define REG0_PSRAM_TX_CMD_DLY_0_14_SHIFT        (0)
#define REG0_PSRAM_TX_CMD_DLY_0_14_MASK         (0x7fff << 0)
#define REG0_PSRAM_TX_CMD_DLY_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x0b
#define REG0_PSRAM_TX_CMD_DLY_15_29_SHIFT       (0)
#define REG0_PSRAM_TX_CMD_DLY_15_29_MASK        (0x7fff << 0)
#define REG0_PSRAM_TX_CMD_DLY_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x0c
#define REG0_PSRAM_TX_CMD_DLY_30_39_SHIFT       (0)
#define REG0_PSRAM_TX_CMD_DLY_30_39_MASK        (0x3ff << 0)
#define REG0_PSRAM_TX_CMD_DLY_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x0d
#define REG0_PSRAM_RX_ADQ_DLY_0_14_SHIFT        (0)
#define REG0_PSRAM_RX_ADQ_DLY_0_14_MASK         (0x7fff << 0)
#define REG0_PSRAM_RX_ADQ_DLY_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x0e
#define REG0_PSRAM_RX_ADQ_DLY_15_29_SHIFT       (0)
#define REG0_PSRAM_RX_ADQ_DLY_15_29_MASK        (0x7fff << 0)
#define REG0_PSRAM_RX_ADQ_DLY_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x0f
#define REG0_PSRAM_RX_ADQ_DLY_30_39_SHIFT       (0)
#define REG0_PSRAM_RX_ADQ_DLY_30_39_MASK        (0x3ff << 0)
#define REG0_PSRAM_RX_ADQ_DLY_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x15
#define REG0_PSRAM_TX_CEB_DLY2_SHIFT            (0)
#define REG0_PSRAM_TX_CEB_DLY2_MASK             (0x1f << 0)
#define REG0_PSRAM_TX_CEB_DLY2(n)               (((n) & 0x1f) << 0)
#define REG0_PSRAM_TX_CLK_DLY2_SHIFT            (5)
#define REG0_PSRAM_TX_CLK_DLY2_MASK             (0x1f << 5)
#define REG0_PSRAM_TX_CLK_DLY2(n)               (((n) & 0x1f) << 5)
#define REG0_PSRAM_TX_DQS_DLY2_SHIFT            (10)
#define REG0_PSRAM_TX_DQS_DLY2_MASK             (0x1f << 10)
#define REG0_PSRAM_TX_DQS_DLY2(n)               (((n) & 0x1f) << 10)

// reg_0x16
#define REG0_PSRAM_TX_DM_DLY2_SHIFT             (0)
#define REG0_PSRAM_TX_DM_DLY2_MASK              (0x1f << 0)
#define REG0_PSRAM_TX_DM_DLY2(n)                (((n) & 0x1f) << 0)
#define REG0_PSRAM_RX_DQS_DLY2_SHIFT            (5)
#define REG0_PSRAM_RX_DQS_DLY2_MASK             (0x1f << 5)
#define REG0_PSRAM_RX_DQS_DLY2(n)               (((n) & 0x1f) << 5)
#define REG0_PSRAM_RX_CLK_DLY2_SHIFT            (10)
#define REG0_PSRAM_RX_CLK_DLY2_MASK             (0x1f << 10)
#define REG0_PSRAM_RX_CLK_DLY2(n)               (((n) & 0x1f) << 10)

// reg_0x17
#define REG0_PSRAM_TX_DQ_DLY2_0_14_SHIFT        (0)
#define REG0_PSRAM_TX_DQ_DLY2_0_14_MASK         (0x7fff << 0)
#define REG0_PSRAM_TX_DQ_DLY2_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x18
#define REG0_PSRAM_TX_DQ_DLY2_15_29_SHIFT       (0)
#define REG0_PSRAM_TX_DQ_DLY2_15_29_MASK        (0x7fff << 0)
#define REG0_PSRAM_TX_DQ_DLY2_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x19
#define REG0_PSRAM_TX_DQ_DLY2_30_39_SHIFT       (0)
#define REG0_PSRAM_TX_DQ_DLY2_30_39_MASK        (0x3ff << 0)
#define REG0_PSRAM_TX_DQ_DLY2_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x1a
#define REG0_PSRAM_TX_CMD_DLY2_0_14_SHIFT       (0)
#define REG0_PSRAM_TX_CMD_DLY2_0_14_MASK        (0x7fff << 0)
#define REG0_PSRAM_TX_CMD_DLY2_0_14(n)          (((n) & 0x7fff) << 0)

// reg_0x1b
#define REG0_PSRAM_TX_CMD_DLY2_15_29_SHIFT      (0)
#define REG0_PSRAM_TX_CMD_DLY2_15_29_MASK       (0x7fff << 0)
#define REG0_PSRAM_TX_CMD_DLY2_15_29(n)         (((n) & 0x7fff) << 0)

// reg_0x1c
#define REG0_PSRAM_TX_CMD_DLY2_30_39_SHIFT      (0)
#define REG0_PSRAM_TX_CMD_DLY2_30_39_MASK       (0x3ff << 0)
#define REG0_PSRAM_TX_CMD_DLY2_30_39(n)         (((n) & 0x3ff) << 0)

// reg_0x1d
#define REG0_PSRAM_RX_ADQ_DLY2_0_14_SHIFT       (0)
#define REG0_PSRAM_RX_ADQ_DLY2_0_14_MASK        (0x7fff << 0)
#define REG0_PSRAM_RX_ADQ_DLY2_0_14(n)          (((n) & 0x7fff) << 0)

// reg_0x1e
#define REG0_PSRAM_RX_ADQ_DLY2_15_29_SHIFT      (0)
#define REG0_PSRAM_RX_ADQ_DLY2_15_29_MASK       (0x7fff << 0)
#define REG0_PSRAM_RX_ADQ_DLY2_15_29(n)         (((n) & 0x7fff) << 0)

// reg_0x1f
#define REG0_PSRAM_RX_ADQ_DLY2_30_39_SHIFT      (0)
#define REG0_PSRAM_RX_ADQ_DLY2_30_39_MASK       (0x3ff << 0)
#define REG0_PSRAM_RX_ADQ_DLY2_30_39(n)         (((n) & 0x3ff) << 0)

// reg_0x20
#define REG0_PSRAM_PU_RCV1                      (1 << 0)
#define REG0_PSRAM_PU_SCHMMITT1                 (1 << 1)

// reg_0x21
#define REG1_PSRAM_ODT_SHIFT                    (0)
#define REG1_PSRAM_ODT_MASK                     (0x3 << 0)
#define REG1_PSRAM_ODT(n)                       (((n) & 0x3) << 0)
#define REG1_PSRAM_PLDN                         (1 << 2)
#define REG1_PSRAM_PLDN_CEB                     (1 << 3)
#define REG1_PSRAM_PLDN_DQS_SHIFT               (4)
#define REG1_PSRAM_PLDN_DQS_MASK                (0x3 << 4)
#define REG1_PSRAM_PLDN_DQS(n)                  (((n) & 0x3) << 4)
#define REG1_PSRAM_PLDN_OFF                     (1 << 6)
#define REG1_PSRAM_PLDN_RESET                   (1 << 7)
#define REG1_PSRAM_PLUP                         (1 << 8)
#define REG1_PSRAM_PLUP_CEB                     (1 << 9)
#define REG1_PSRAM_PLUP_DQS_SHIFT               (10)
#define REG1_PSRAM_PLUP_DQS_MASK                (0x3 << 10)
#define REG1_PSRAM_PLUP_DQS(n)                  (((n) & 0x3) << 10)
#define REG1_PSRAM_PLUP_RESET                   (1 << 12)

// reg_0x22
#define REG1_PSRAM_PU_RCV                       (1 << 0)
#define REG1_PSRAM_PU_SCHMMITT                  (1 << 1)
#define REG1_PSRAM_PAD_EN_SEL                   (1 << 2)
#define REG1_PSRAM_RSTB_SEL                     (1 << 3)
#define REG1_PSRAM_WR_PUSH_SEL                  (1 << 4)
#define REG1_PSRAM_PLDN_CLK_SHIFT               (5)
#define REG1_PSRAM_PLDN_CLK_MASK                (0x3 << 5)
#define REG1_PSRAM_PLDN_CLK(n)                  (((n) & 0x3) << 5)
#define REG1_PSRAM_PLUP_CLK_SHIFT               (7)
#define REG1_PSRAM_PLUP_CLK_MASK                (0x3 << 7)
#define REG1_PSRAM_PLUP_CLK(n)                  (((n) & 0x3) << 7)
#define REG1_PSRAM_DATA_RDY_SEL                 (1 << 9)
#define REG1_PSRAM_CEB_RESET_SEL                (1 << 10)

// reg_0x23
#define REG1_PSRAM_RANGE_CK_SHIFT               (0)
#define REG1_PSRAM_RANGE_CK_MASK                (0x3 << 0)
#define REG1_PSRAM_RANGE_CK(n)                  (((n) & 0x3) << 0)
#define REG1_PSRAM_RX_BIAS_SHIFT                (2)
#define REG1_PSRAM_RX_BIAS_MASK                 (0x3 << 2)
#define REG1_PSRAM_RX_BIAS(n)                   (((n) & 0x3) << 2)
#define REG1_PSRAM_RX_VREF_TUNE_SHIFT           (4)
#define REG1_PSRAM_RX_VREF_TUNE_MASK            (0x1f << 4)
#define REG1_PSRAM_RX_VREF_TUNE(n)              (((n) & 0x1f) << 4)
#define REG1_PSRAM_TX_RD_CK_DLY_SHIFT           (9)
#define REG1_PSRAM_TX_RD_CK_DLY_MASK            (0x7 << 9)
#define REG1_PSRAM_TX_RD_CK_DLY(n)              (((n) & 0x7) << 9)
#define REG1_PSRAM_TX_RD_CK_PSEL                (1 << 12)
#define REG1_PSRAM_TX_WR_CK_PSEL                (1 << 13)

// reg_0x24
#define REG1_PSRAM_TX_RD_POINTER_DLY_SHIFT      (0)
#define REG1_PSRAM_TX_RD_POINTER_DLY_MASK       (0x7 << 0)
#define REG1_PSRAM_TX_RD_POINTER_DLY(n)         (((n) & 0x7) << 0)
#define REG1_PSRAM_TX_RD_POINTER_PSEL           (1 << 3)
#define REG1_PSRAM_TXDRV_SHIFT                  (4)
#define REG1_PSRAM_TXDRV_MASK                   (0x7 << 4)
#define REG1_PSRAM_TXDRV(n)                     (((n) & 0x7) << 4)
#define REG1_PSRAM_TXDRV_CLK_SHIFT              (7)
#define REG1_PSRAM_TXDRV_CLK_MASK               (0x7 << 7)
#define REG1_PSRAM_TXDRV_CLK(n)                 (((n) & 0x7) << 7)
#define REG1_PSRAM_TXDRV_DQS_SHIFT              (10)
#define REG1_PSRAM_TXDRV_DQS_MASK               (0x7 << 10)
#define REG1_PSRAM_TXDRV_DQS(n)                 (((n) & 0x7) << 10)

// reg_0x25
#define REG1_PSRAM_TX_CEB_DLY_SHIFT             (0)
#define REG1_PSRAM_TX_CEB_DLY_MASK              (0x1f << 0)
#define REG1_PSRAM_TX_CEB_DLY(n)                (((n) & 0x1f) << 0)
#define REG1_PSRAM_TX_CLK_DLY_SHIFT             (5)
#define REG1_PSRAM_TX_CLK_DLY_MASK              (0x1f << 5)
#define REG1_PSRAM_TX_CLK_DLY(n)                (((n) & 0x1f) << 5)
#define REG1_PSRAM_TX_DQS_DLY_SHIFT             (10)
#define REG1_PSRAM_TX_DQS_DLY_MASK              (0x1f << 10)
#define REG1_PSRAM_TX_DQS_DLY(n)                (((n) & 0x1f) << 10)

// reg_0x26
#define REG1_PSRAM_TX_DM_DLY_SHIFT              (0)
#define REG1_PSRAM_TX_DM_DLY_MASK               (0x1f << 0)
#define REG1_PSRAM_TX_DM_DLY(n)                 (((n) & 0x1f) << 0)
#define REG1_PSRAM_RX_DQS_DLY_SHIFT             (5)
#define REG1_PSRAM_RX_DQS_DLY_MASK              (0x1f << 5)
#define REG1_PSRAM_RX_DQS_DLY(n)                (((n) & 0x1f) << 5)
#define REG1_PSRAM_RX_CLK_DLY_SHIFT             (10)
#define REG1_PSRAM_RX_CLK_DLY_MASK              (0x1f << 10)
#define REG1_PSRAM_RX_CLK_DLY(n)                (((n) & 0x1f) << 10)

// reg_0x27
#define REG1_PSRAM_TX_DQ_DLY_0_14_SHIFT         (0)
#define REG1_PSRAM_TX_DQ_DLY_0_14_MASK          (0x7fff << 0)
#define REG1_PSRAM_TX_DQ_DLY_0_14(n)            (((n) & 0x7fff) << 0)

// reg_0x28
#define REG1_PSRAM_TX_DQ_DLY_15_29_SHIFT        (0)
#define REG1_PSRAM_TX_DQ_DLY_15_29_MASK         (0x7fff << 0)
#define REG1_PSRAM_TX_DQ_DLY_15_29(n)           (((n) & 0x7fff) << 0)

// reg_0x29
#define REG1_PSRAM_TX_DQ_DLY_30_39_SHIFT        (0)
#define REG1_PSRAM_TX_DQ_DLY_30_39_MASK         (0x3ff << 0)
#define REG1_PSRAM_TX_DQ_DLY_30_39(n)           (((n) & 0x3ff) << 0)

// reg_0x2a
#define REG1_PSRAM_TX_CMD_DLY_0_14_SHIFT        (0)
#define REG1_PSRAM_TX_CMD_DLY_0_14_MASK         (0x7fff << 0)
#define REG1_PSRAM_TX_CMD_DLY_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x2b
#define REG1_PSRAM_TX_CMD_DLY_15_29_SHIFT       (0)
#define REG1_PSRAM_TX_CMD_DLY_15_29_MASK        (0x7fff << 0)
#define REG1_PSRAM_TX_CMD_DLY_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x2c
#define REG1_PSRAM_TX_CMD_DLY_30_39_SHIFT       (0)
#define REG1_PSRAM_TX_CMD_DLY_30_39_MASK        (0x3ff << 0)
#define REG1_PSRAM_TX_CMD_DLY_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x2d
#define REG1_PSRAM_RX_ADQ_DLY_0_14_SHIFT        (0)
#define REG1_PSRAM_RX_ADQ_DLY_0_14_MASK         (0x7fff << 0)
#define REG1_PSRAM_RX_ADQ_DLY_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x2e
#define REG1_PSRAM_RX_ADQ_DLY_15_29_SHIFT       (0)
#define REG1_PSRAM_RX_ADQ_DLY_15_29_MASK        (0x7fff << 0)
#define REG1_PSRAM_RX_ADQ_DLY_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x2f
#define REG1_PSRAM_RX_ADQ_DLY_30_39_SHIFT       (0)
#define REG1_PSRAM_RX_ADQ_DLY_30_39_MASK        (0x3ff << 0)
#define REG1_PSRAM_RX_ADQ_DLY_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x35
#define REG1_PSRAM_TX_CEB_DLY2_SHIFT            (0)
#define REG1_PSRAM_TX_CEB_DLY2_MASK             (0x1f << 0)
#define REG1_PSRAM_TX_CEB_DLY2(n)               (((n) & 0x1f) << 0)
#define REG1_PSRAM_TX_CLK_DLY2_SHIFT            (5)
#define REG1_PSRAM_TX_CLK_DLY2_MASK             (0x1f << 5)
#define REG1_PSRAM_TX_CLK_DLY2(n)               (((n) & 0x1f) << 5)
#define REG1_PSRAM_TX_DQS_DLY2_SHIFT            (10)
#define REG1_PSRAM_TX_DQS_DLY2_MASK             (0x1f << 10)
#define REG1_PSRAM_TX_DQS_DLY2(n)               (((n) & 0x1f) << 10)

// reg_0x36
#define REG1_PSRAM_TX_DM_DLY2_SHIFT             (0)
#define REG1_PSRAM_TX_DM_DLY2_MASK              (0x1f << 0)
#define REG1_PSRAM_TX_DM_DLY2(n)                (((n) & 0x1f) << 0)
#define REG1_PSRAM_RX_DQS_DLY2_SHIFT            (5)
#define REG1_PSRAM_RX_DQS_DLY2_MASK             (0x1f << 5)
#define REG1_PSRAM_RX_DQS_DLY2(n)               (((n) & 0x1f) << 5)
#define REG1_PSRAM_RX_CLK_DLY2_SHIFT            (10)
#define REG1_PSRAM_RX_CLK_DLY2_MASK             (0x1f << 10)
#define REG1_PSRAM_RX_CLK_DLY2(n)               (((n) & 0x1f) << 10)

// reg_0x37
#define REG1_PSRAM_TX_DQ_DLY2_0_14_SHIFT        (0)
#define REG1_PSRAM_TX_DQ_DLY2_0_14_MASK         (0x7fff << 0)
#define REG1_PSRAM_TX_DQ_DLY2_0_14(n)           (((n) & 0x7fff) << 0)

// reg_0x38
#define REG1_PSRAM_TX_DQ_DLY2_15_29_SHIFT       (0)
#define REG1_PSRAM_TX_DQ_DLY2_15_29_MASK        (0x7fff << 0)
#define REG1_PSRAM_TX_DQ_DLY2_15_29(n)          (((n) & 0x7fff) << 0)

// reg_0x39
#define REG1_PSRAM_TX_DQ_DLY2_30_39_SHIFT       (0)
#define REG1_PSRAM_TX_DQ_DLY2_30_39_MASK        (0x3ff << 0)
#define REG1_PSRAM_TX_DQ_DLY2_30_39(n)          (((n) & 0x3ff) << 0)

// reg_0x3a
#define REG1_PSRAM_TX_CMD_DLY2_0_14_SHIFT       (0)
#define REG1_PSRAM_TX_CMD_DLY2_0_14_MASK        (0x7fff << 0)
#define REG1_PSRAM_TX_CMD_DLY2_0_14(n)          (((n) & 0x7fff) << 0)

// reg_0x3b
#define REG1_PSRAM_TX_CMD_DLY2_15_29_SHIFT      (0)
#define REG1_PSRAM_TX_CMD_DLY2_15_29_MASK       (0x7fff << 0)
#define REG1_PSRAM_TX_CMD_DLY2_15_29(n)         (((n) & 0x7fff) << 0)

// reg_0x3c
#define REG1_PSRAM_TX_CMD_DLY2_30_39_SHIFT      (0)
#define REG1_PSRAM_TX_CMD_DLY2_30_39_MASK       (0x3ff << 0)
#define REG1_PSRAM_TX_CMD_DLY2_30_39(n)         (((n) & 0x3ff) << 0)

// reg_0x3d
#define REG1_PSRAM_RX_ADQ_DLY2_0_14_SHIFT       (0)
#define REG1_PSRAM_RX_ADQ_DLY2_0_14_MASK        (0x7fff << 0)
#define REG1_PSRAM_RX_ADQ_DLY2_0_14(n)          (((n) & 0x7fff) << 0)

// reg_0x3e
#define REG1_PSRAM_RX_ADQ_DLY2_15_29_SHIFT      (0)
#define REG1_PSRAM_RX_ADQ_DLY2_15_29_MASK       (0x7fff << 0)
#define REG1_PSRAM_RX_ADQ_DLY2_15_29(n)         (((n) & 0x7fff) << 0)

// reg_0x3f
#define REG1_PSRAM_RX_ADQ_DLY2_30_39_SHIFT      (0)
#define REG1_PSRAM_RX_ADQ_DLY2_30_39_MASK       (0x3ff << 0)
#define REG1_PSRAM_RX_ADQ_DLY2_30_39(n)         (((n) & 0x3ff) << 0)

// reg_0x40
#define REG1_PSRAM_PU_RCV1                      (1 << 0)
#define REG1_PSRAM_PU_SCHMMITT1                 (1 << 1)

// reg_0x50
#define REG_PSRAM_DLL_SHIFT                     (0)
#define REG_PSRAM_DLL_MASK                      (0xff << 0)
#define REG_PSRAM_DLL(n)                        (((n) & 0xff) << 0)
#define REG_PSRAM_DLL_DLY_INI_SHIFT             (8)
#define REG_PSRAM_DLL_DLY_INI_MASK              (0xff << 8)
#define REG_PSRAM_DLL_DLY_INI(n)                (((n) & 0xff) << 8)

// reg_0x51
#define PSRAM_DLL_DLY_IN_SHIFT                  (0)
#define PSRAM_DLL_DLY_IN_MASK                   (0x3f << 0)
#define PSRAM_DLL_DLY_IN(n)                     (((n) & 0x3f) << 0)
#define PSRAM_DLL_LOCK                          (1 << 6)
#define PSRAM_DLL_ALL_ZERO                      (1 << 7)
#define PSRAM_DLL_ALL_ONE                       (1 << 8)

// reg_0x52
#define REG_PSRAM_PSRAM_ITUNE_SHIFT             (0)
#define REG_PSRAM_PSRAM_ITUNE_MASK              (0x7 << 0)
#define REG_PSRAM_PSRAM_ITUNE(n)                (((n) & 0x7) << 0)
#define REG_PSRAM_LDO_RES_SHIFT                 (3)
#define REG_PSRAM_LDO_RES_MASK                  (0xf << 3)
#define REG_PSRAM_LDO_RES(n)                    (((n) & 0xf) << 3)
#define REG_PSRAM_SWRC_SHIFT                    (7)
#define REG_PSRAM_SWRC_MASK                     (0x3 << 7)
#define REG_PSRAM_SWRC(n)                       (((n) & 0x3) << 7)
#define REG_PSRAM_SWRC2_SHIFT                   (9)
#define REG_PSRAM_SWRC2_MASK                    (0x3 << 9)
#define REG_PSRAM_SWRC2(n)                      (((n) & 0x3) << 9)
#define REG_PSRAM_DLL_RANGE_SHIFT               (11)
#define REG_PSRAM_DLL_RANGE_MASK                (0x3 << 11)
#define REG_PSRAM_DLL_RANGE(n)                  (((n) & 0x3) << 11)
#define REG_PSRAM_DLL_RANGE1_SHIFT              (13)
#define REG_PSRAM_DLL_RANGE1_MASK               (0x3 << 13)
#define REG_PSRAM_DLL_RANGE1(n)                 (((n) & 0x3) << 13)

// reg_0x53
#define PSRAM_RESERVED_0_SHIFT                  (0)
#define PSRAM_RESERVED_0_MASK                   (0xffff << 0)
#define PSRAM_RESERVED_0(n)                     (((n) & 0xffff) << 0)

// reg_0x54
#define PSRAM_RESERVED_1_SHIFT                  (0)
#define PSRAM_RESERVED_1_MASK                   (0xffff << 0)
#define PSRAM_RESERVED_1(n)                     (((n) & 0xffff) << 0)

// reg_0x60
#define REG_CHIP_ADDR_I2C_SHIFT                 (0)
#define REG_CHIP_ADDR_I2C_MASK                  (0x7f << 0)
#define REG_CHIP_ADDR_I2C(n)                    (((n) & 0x7f) << 0)

//reg_0x8b
#define REG_BT_BG_RSTB                          (1 << 0)
#define REG_BT_BG_PU                            (1 << 1)
#define REG_BT_BG_PRECHARGR                     (1 << 2)
#define REG_BT_BG_RSTB_DR                       (1 << 3)
#define REG_BT_BG_PU_DR                         (1 << 4)
#define REG_BT_BG_PRECHARGR_DR                  (1 << 5)
#define REG_BT_BG_PU_CONTROL                    (1 << 6)
#define REG_BT_BG_PU_CLK_EN                     (1 << 7)
#define REG_BT_BG_CLK_CNT_SHIFT                 (1 << 8)
#define REG_BT_BG_CLK_CNT_MASK                  (0xff << 8)
#define REG_BT_BG_CLK_CNT(n)                    (((n) & 0xff) << 8)

#endif /* __REG_PSRAMPHY_BEST1607_H__ */

