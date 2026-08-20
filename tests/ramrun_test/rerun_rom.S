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
#ifdef RERUN_ROM
#include "plat_addr_map.h"

    .syntax unified

    .text
    .align    2
    .thumb_func
    .globl    rerun_rom
    .type    rerun_rom, %function
/* void rerun_rom(void) */
rerun_rom:

	movs r0, #ROM_BASE
	ldr r0, [r0]
	mov sp, r0
	movs r0, #4
	ldr r0, [r0]
	bx r0

    .pool
    .size    rerun_rom, . - rerun_rom

    .end
#endif
