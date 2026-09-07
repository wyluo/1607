/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#ifndef __REG_SYSCMU_BEST1600_H__
#define __REG_SYSCMU_BEST1600_H__

#include "plat_types.h"

struct SYSCMU_T {
    __IO uint32_t RESERVED[0x28];   //
    __IO uint32_t SYS2MCU_IRQ_SET;  // 0xA0
    __IO uint32_t SYS2MCU_IRQ_CLR; // 0xA4
    __IO uint32_t RESERVED2[0x26];   //
    __IO uint32_t SYS2BTC_IRQ_SET;  // 0x140
    __IO uint32_t SYS2BTC_IRQ_CLR; // 0x144
};

#endif

