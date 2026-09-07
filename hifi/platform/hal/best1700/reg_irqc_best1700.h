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
#ifndef __REG_IRQC_BEST1700_H__
#define __REG_IRQC_BEST1700_H__

#include "plat_types.h"

struct IRQC_T {
    __I  uint32_t CAUSE[4];             // 0x000
    __I  uint32_t STATUS[4];            // 0x010
    __IO uint32_t MASK_SET[4];          // 0x020
    __IO uint32_t MASK_CLR[4];          // 0x030
    // ENABLE is implemented as a read-clear register by mistake
    // Just avoid reading it
    __IO uint32_t ENABLE;               // 0x040
};

#endif
