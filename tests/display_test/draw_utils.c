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

#ifdef DISPLAY_TEST_LIB

#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "display_test.h"

#if 1
/* Picture RGB888 */
#define PIC_WIDTH   368
#define PIC_HEIGHT  448
#define PIC_FORMAT  FB_FMT_RGB32
static const uint8_t pic_data[] = {
#include "resource/RGB888_unpacked_368x448.txt"
};
#else
/* Picture RGB565 */
#define PIC_WIDTH   360
#define PIC_HEIGHT  360
#define PIC_FORMAT  FB_FMT_RGB16_565
static const uint16_t pic_data[] = {
#include "resource/RGB565_unpacked_360x360.txt"
};
#endif

int disp_test_draw_pic(disp_buffer_t *dst, int x, int y, int offset, uint8_t opa)
{
    int ret = 0;
    int total_h = 0;
    disp_buffer_t src;
    disp_area_t src_area;
    disp_area_t dst_area;

    if (!dst)
        return -1;

    offset = offset % PIC_HEIGHT;

    src.width = PIC_WIDTH;
    src.height = PIC_HEIGHT;
    src.format = PIC_FORMAT;
    src.data = (uint8_t *)pic_data;

    src_area.x = 0;
    src_area.y = offset;
    src_area.w = PIC_WIDTH;
    src_area.h = PIC_HEIGHT-offset;

    dst_area.x = x;
    dst_area.y = y;
    dst_area.w = dst->width - x*2;
    dst_area.h = dst->height - y;

    while (total_h < dst_area.h) {
        if (opa > 0)
            ret = disp_sw_blit(&src, &src_area, dst, &dst_area);
        else
            ret = disp_sw_blend(&src, &src_area, dst, &dst_area, FB_CONST_ALPHA, opa);
        if (ret)
            break;

        total_h += src_area.h;
        dst_area.y += src_area.h;

        src_area.y = 0;
        src_area.h = PIC_HEIGHT;
    }
    return ret;
}

#endif
