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
#ifndef __REG_MPC_ARM_H__
#define __REG_MPC_ARM_H__

#include "plat_types.h"
#include "plat_addr_map.h"

struct MPC_T {
    __IO uint32_t CTRL;                 // 0x000
    __IO uint32_t RESERVED_004[3];      // 0x004
    __I  uint32_t BLK_MAX;              // 0x010
    __I  uint32_t BLK_CFG;              // 0x014
    __IO uint32_t BLK_IDX;              // 0x018
    __IO uint32_t BLK_LUTN;             // 0x01C
    __I  uint32_t IRQ_STAT;             // 0x020
    __O  uint32_t IRQ_CLEAR;            // 0x024
    __IO uint32_t IRQ_EN;               // 0x028
    __I  uint32_t IRQ_INFO1;            // 0x02C
    __I  uint32_t IRQ_INFO2;            // 0x030
    __O  uint32_t IRQ_SET;              // 0x034
};

// MPC_CTRL
#define MPC_CTRL_SEC_CFG_LOCK               (1 << 31)
#if (defined (__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE > 0U))
#define MPC_CTRL_RESERVED_24_SHIFT          24
#define MPC_CTRL_RESERVED_24_MASK           (0x7F << MPC_CTRL_RESERVED_24_SHIFT)
#define MPC_CTRL_RESERVED_24(n)             BITFIELD_VAL(MPC_CTRL_RESERVED_24, n)
#define MPC_CTRL_GATE_PRESENT               (1 << 23)
#define MPC_CTRL_RESERVED_17_SHIFT          17
#define MPC_CTRL_RESERVED_17_MASK           (0x3F << MPC_CTRL_RESERVED_17_SHIFT)
#define MPC_CTRL_RESERVED_17(n)             BITFIELD_VAL(MPC_CTRL_RESERVED_17, n)
#define MPC_CTRL_CFG_GATE_RESP              (1 << 16)
#define MPC_CTRL_RESERVED_9_SHIFT           9
#define MPC_CTRL_RESERVED_9_MASK            (0x7F << MPC_CTRL_RESERVED_9_SHIFT)
#define MPC_CTRL_RESERVED_9(n)              BITFIELD_VAL(MPC_CTRL_RESERVED_9, n)
#endif
#define MPC_CTRL_INC_BLK_IDX                (1 << 8)
#define MPC_CTRL_GATE_ACK                   (1 << 7)
#define MPC_CTRL_GATE_REQ                   (1 << 6)
#define MPC_CTRL_RESERVED_5                 (1 << 5)
#if !(defined (__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE > 0U))
#define MPC_CTRL_ERR_RESP                   (1 << 4)
#endif
#define MPC_CTRL_RESERVED_0_SHIFT           0
#define MPC_CTRL_RESERVED_0_MASK            (0xF << MPC_CTRL_RESERVED_0_SHIFT)
#define MPC_CTRL_RESERVED_0(n)              BITFIELD_VAL(MPC_CTRL_RESERVED_0, n)

// MPC_BLK_CFG
#define MPC_BLK_CFG_INIT_ONGOING            (1 << 31)
#define MPC_BLK_CFG_RESERVED_4_SHIFT        4
#define MPC_BLK_CFG_RESERVED_4_MASK         (0x7FFFFFF << MPC_BLK_CFG_RESERVED_4_SHIFT)
#define MPC_BLK_CFG_RESERVED_4(n)           BITFIELD_VAL(MPC_BLK_CFG_RESERVED_4, n)
#define MPC_BLK_CFG_BLK_SIZE_SHIFT          0
#define MPC_BLK_CFG_BLK_SIZE_MASK           (0xF << MPC_BLK_CFG_BLK_SIZE_SHIFT)
#define MPC_BLK_CFG_BLK_SIZE(n)             BITFIELD_VAL(MPC_BLK_CFG_BLK_SIZE, n)

// MPC_IRQ_STAT
#define MPC_IRQ_STAT_RESERVED_1_SHIFT       1
#define MPC_IRQ_STAT_RESERVED_1_MASK        (0x7FFFFFFF << MPC_IRQ_STAT_RESERVED_1_SHIFT)
#define MPC_IRQ_STAT_RESERVED_1(n)          BITFIELD_VAL(MPC_IRQ_STAT_RESERVED_1, n)
#define MPC_IRQ_STAT_IRQ_STAT               (1 << 0)

// MPC_IRQ_CLEAR
#define MPC_IRQ_CLEAR_RESERVED_1_SHIFT      1
#define MPC_IRQ_CLEAR_RESERVED_1_MASK       (0x7FFFFFFF << MPC_IRQ_CLEAR_RESERVED_1_SHIFT)
#define MPC_IRQ_CLEAR_RESERVED_1(n)         BITFIELD_VAL(MPC_IRQ_CLEAR_RESERVED_1, n)
#define MPC_IRQ_CLEAR_IRQ_CLEAR             (1 << 0)

// MPC_IRQ_EN
#define MPC_IRQ_EN_RESERVED_1_SHIFT         1
#define MPC_IRQ_EN_RESERVED_1_MASK          (0x7FFFFFFF << MPC_IRQ_EN_RESERVED_1_SHIFT)
#define MPC_IRQ_EN_RESERVED_1(n)            BITFIELD_VAL(MPC_IRQ_EN_RESERVED_1, n)
#define MPC_IRQ_EN_IRQ_EN                   (1 << 0)

// MPC_IRQ_INFO2
#if (defined (__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE > 0U))
#define MPC_IRQ_INFO2_AXPROT                (1 << 31)
#define MPC_IRQ_INFO2_RESERVED_25_SHIFT     25
#define MPC_IRQ_INFO2_RESERVED_25_MASK      (0x3F << MPC_IRQ_INFO2_RESERVED_25_SHIFT)
#define MPC_IRQ_INFO2_RESERVED_25(n)        BITFIELD_VAL(MPC_IRQ_INFO2_RESERVED_25, n)
#define MPC_IRQ_INFO2_ERR_MULTI             (1 << 24)
#define MPC_IRQ_INFO2_RESERVED_21_SHIFT     21
#define MPC_IRQ_INFO2_RESERVED_21_MASK      (0x7 << MPC_IRQ_INFO2_RESERVED_21_SHIFT)
#define MPC_IRQ_INFO2_RESERVED_21(n)        BITFIELD_VAL(MPC_IRQ_INFO2_RESERVED_21, n)
#define MPC_IRQ_INFO2_ERR_BOTH              (1 << 20)
#define MPC_IRQ_INFO2_RESERVED_17_SHIFT     17
#define MPC_IRQ_INFO2_RESERVED_17_MASK      (0x7 << MPC_IRQ_INFO2_RESERVED_17_SHIFT)
#define MPC_IRQ_INFO2_RESERVED_17(n)        BITFIELD_VAL(MPC_IRQ_INFO2_RESERVED_17, n)
#define MPC_IRQ_INFO2_WNR                   (1 << 16)
#define MPC_IRQ_INFO2_AXID_SHIFT            0
#define MPC_IRQ_INFO2_AXID_MASK             (0xFFFF << MPC_IRQ_INFO2_AXID_SHIFT)
#define MPC_IRQ_INFO2_AXID(n)               BITFIELD_VAL(MPC_IRQ_INFO2_AXID, n)
#else
#define MPC_IRQ_INFO2_RESERVED_18_SHIFT     18
#define MPC_IRQ_INFO2_RESERVED_18_MASK      (0x3FFF << MPC_IRQ_INFO2_RESERVED_18_SHIFT)
#define MPC_IRQ_INFO2_RESERVED_18(n)        BITFIELD_VAL(MPC_IRQ_INFO2_RESERVED_18, n)
#define MPC_IRQ_INFO2_CFG_NS                (1 << 17)
#define MPC_IRQ_INFO2_HNONSEC               (1 << 16)
#define MPC_IRQ_INFO2_HMASTER_SHIFT         0
#define MPC_IRQ_INFO2_HMASTER_MASK          (0xFFFF << MPC_IRQ_INFO2_HMASTER_SHIFT)
#define MPC_IRQ_INFO2_HMASTER(n)            BITFIELD_VAL(MPC_IRQ_INFO2_HMASTER, n)
#endif

// MPC_IRQ_SET
#define MPC_IRQ_SET_RESERVED_1_SHIFT        1
#define MPC_IRQ_SET_RESERVED_1_MASK         (0x7FFFFFFF << MPC_IRQ_SET_RESERVED_1_SHIFT)
#define MPC_IRQ_SET_RESERVED_1(n)           BITFIELD_VAL(MPC_IRQ_SET_RESERVED_1, n)
#define MPC_IRQ_SET_IRQ_SET                 (1 << 0)

#endif
