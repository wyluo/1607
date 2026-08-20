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

#define TO_STRING_A(s)                  # s
#define TO_STRING(s)                    TO_STRING_A(s)

#ifndef MULTI_BIN_SUPPORT
.globl __cp_subsys1_code_start_flash
.globl __cp_subsys1_code_end_flash
.section .flash_nc_rodata_cp, "a", %progbits
.balign 4

__cp_subsys1_code_start_flash:
	.incbin TO_STRING(CP_SUBSYS1_BIN_NAME)
__cp_subsys1_code_end_flash:
#else

.macro CP_SUBSYS_BIN id, bin_name
    .globl __cp_subsys1_id\id\()_code_start_flash
    .globl __cp_subsys1_id\id\()_code_end_flash
    .section .flash_nc_rodata_cp, "a", %progbits
    .balign 4

    __cp_subsys1_id\id\()_code_start_flash:
        .incbin TO_STRING(\bin_name)
    __cp_subsys1_id\id\()_code_end_flash:
.endm

CP_SUBSYS_BIN 0, CP_SUBSYS1_ID0_BIN_NAME
CP_SUBSYS_BIN 1, CP_SUBSYS1_ID1_BIN_NAME
#endif
