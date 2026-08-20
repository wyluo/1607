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
#ifndef __REG_SHA1_H__
#define __REG_SHA1_H__

#include "plat_types.h"

struct SHA1_T {
    __IO uint32_t KEY[16];              //0x00
    __IO uint32_t SHA[5];               //0x40
    __IO uint32_t RESERVED1[43];        //0x54
    __IO uint32_t STAT_ADDR;            //0x100
    __IO uint32_t STAT_CLR_ADDR;        //0x104
    __IO uint32_t LENGTH_ADDR;          //0x108
    __IO uint32_t STAT_MASK_ADDR;       //0x10C
    __IO uint32_t RESERVED2[60];        //0x110
    __IO uint32_t MSG_ADDR[16];         //0x200
};

// reg_100
#define SHA1_CFG_START_TRIGGER           (1 << 0)
#define SHA1_CAL_DONE_STATE              (1 << 31)

// reg_104
#define SHA1_CFG_DONE_CLR                (1 << 0)

// reg_108
#define SHA1_KEY_LENGTH(n)               (((n) & 0xFF) << 0)
#define SHA1_KEY_LENGTH_MASK             (0xFF << 0)
#define SHA1_KEY_LENGTH_SHIFT            (0)
#define SHA1_MSG_LENGTH(n)               (((n) & 0xFF) << 8)
#define SHA1_MSG_LENGTH_MASK             (0xFF << 8)
#define SHA1_MSG_LENGTH_SHIFT            (8)
#define SHA1_ITERATION_TIMES(n)          (((n) & 0x3FFF) << 16)
#define SHA1_ITERATION_TIMES_MASK        (0x3FFF << 16)
#define SHA1_ITERATION_TIMES_SHIFT       (16)

// reg_10C
#define SHA1_CFG_DONE_MASK               (1 << 0)

#endif /* __REG_SHA1_H__ */
