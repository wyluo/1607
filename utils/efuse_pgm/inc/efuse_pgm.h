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
#ifndef __EFUSE_PGM_H__
#define __EFUSE_PGM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "pmu.h"

int pmu_set_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short efuse);

#ifdef __cplusplus
}
#endif

#endif

