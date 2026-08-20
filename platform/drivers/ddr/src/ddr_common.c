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

#include "stdarg.h"
#include "stdio.h"
#include "cmsis.h"

int func_find_bubble(uint32_t v32)
{
    int i;

    if (v32 == 0) {
        return -1;
    }

    for (i = 0; i < 31; i++) {
        if (((v32 >> i) & 0x3) == 0x1) { //2b'01
            break;
        }
    }

    for( ++i; i < 31; i++) {
        if (((v32 >> i) & 0x3) == 0x2) { // 2b'10
            return 1;
        }
    }

    return 0;
}

int func_find_boundary_l(uint32_t v32)
{
    return get_msb_pos(v32);
}

int func_find_boundary_r(uint32_t v32)
{
    return get_lsb_pos(v32);
}

int func_find_boundary_r_l(uint32_t v32)
{
    int l, r;

    r = get_lsb_pos(v32);
    if (r >= 32) {
        r = 32;
        l = 32;
    } else {
        v32 >>= r;
        l = r + get_lsb_pos(~v32) - 1;
        l = l >= 32 ? 32 : l;
    }

    return l << 8 | r;
}

int func_find_boundary_l_r(uint32_t v32)
{
    int l, r, v;

    l = get_msb_pos(v32);
    if (l >= 32) {
        r = 32;
        l = 32;
    } else {
        v32 <<= (31 - l);
        v = get_msb_pos(~v32);
        v = v >= 32 ? -1 : v;
        r = l - (31 - v) + 1;
        r = r <= 0 ? 0 : r;
    }

    return l << 8 | r;
}

int func_find_center(uint32_t v32)
{
    int val, center, l, r;

    center = 0;
    val = func_find_boundary_r_l(v32);
    r = val & 0xff;
    l = (val >> 8) & 0xff;

    if (l - r < 2) {
        center = -1; // ?0
    } else {
        center = (r + l) >> 1;
    }

    return center;
}
