/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "hal_trace.h"
#include "ethosu_driver.h"

struct ethosu_driver *WEAK ethosu_reserve_driver(void)
{
    ASSERT(0, "[%s] This is a weak function. Try to build with ETHOSU_ARCH=u55", __func__);
    return NULL;
}

void WEAK ethosu_release_driver(struct ethosu_driver *drv)
{
    ASSERT(0, "[%s] This is a weak function. Try to build with ETHOSU_ARCH=u55", __func__);
}

int WEAK ethosu_invoke_v3(struct ethosu_driver *drv,
                     const void *custom_data_ptr,
                     const int custom_data_size,
                     uint64_t *const base_addr,
                     const size_t *base_addr_size,
                     const int num_base_addr,
                     void *user_arg)
{
    ASSERT(0, "[%s] This is a weak function. Try to build with ETHOSU_ARCH=u55", __func__);
    return 0;
}
