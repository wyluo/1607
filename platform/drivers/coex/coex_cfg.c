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
#ifdef WIFI_BT_COEX_SUPPORT
#if (WIFI_BT_COEX_VER >= 2)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "plat_types.h"
#include "plat_addr_map.h"
#include "hal_trace.h"
#include "coex_cfg.h"
#include "atomic_cm.h"

/*--------------------------------------------------------------------
                               MACROS
--------------------------------------------------------------------*/

/*--------------------------------------------------------------------
                              VARIABLES
--------------------------------------------------------------------*/
static uint32_t g_coex_bitmap = 0x0;

/*--------------------------------------------------------------------
                          EXTERNAL PROCEDURES
--------------------------------------------------------------------*/
void coex_cfg_init(COEX_MODULE_E module)
{
    uint32_t set_value = 1 << module;

    if (atomic_set32(&g_coex_bitmap, set_value) != set_value) {
        return;
    }

    if (COEX_CFG_TRANSQ_AON_MEMORY) {
        memset((uint8_t *)COEX_CFG_TRANSQ_AON_MEMORY, 0x0, COEX_AON_MEMORY_SIZE);
    }
}

void coex_cfg_deinit(COEX_MODULE_E module)
{
    atomic_clr32(&g_coex_bitmap, (1 << module));
}
#endif /* WIFI_BT_COEX_VER */
#endif /* WIFI_BT_COEX_SUPPORT */
