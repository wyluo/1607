/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifdef __XTENSA__

#include "cmsis.h"
#include "hal_location.h"
#include "system_XTENSA.h"

extern void system_subsys_init(void);

void board_init(void)
{
    system_subsys_init();
}

// -----------------------------------------------------------
// CPU ID
// -----------------------------------------------------------

uint32_t BOOT_TEXT_SRAM_DEF(get_cpu_id) (void)
{
    uint32_t cpu_id;

    asm volatile (
        " rsr.prid %0 \n\t "  : "=r"(cpu_id) \
    );

    return cpu_id;
}

#endif
