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

#ifndef __DISPLAY_TEST_H__
#define __DISPLAY_TEST_H__

#include "plat_types.h"
#include "hal_location.h"
#include "hal_trace.h"

#include "test_colors.h"

#define DISP_TEST_DEBUG

#ifdef DISP_TEST_DEBUG
#define DISP_DBG(...)  TR_INFO( TR_MOD(TEST), "//DISP-TEST: "  __VA_ARGS__)
#else
#define DISP_DBG(...)
#endif
#define DISP_LOG(...)  TR_INFO( TR_MOD(TEST), "//DISP-TEST: "  __VA_ARGS__)
#define DISP_ERR(...)  TR_INFO( TR_MOD(TEST), "//DISP-TEST: "  __VA_ARGS__)

/* color format for lcdc & dma2d */
#define FB_FMT_RGB16_555        10    /* BPP=16 R=5, G=5, B=5 (1 unused bit) */
#define FB_FMT_RGB16_565        11    /* BPP=16 R=6, G=6, B=5 */
#define FB_FMT_RGB24            12    /* BPP=24 */
#define FB_FMT_RGB32            13    /* BPP=32 ARGB8888 */

#define FMT2BPP(fmt)            ((fmt < 12) ? 16 : ((fmt==12) ? 24 : 32))

#ifndef FB_CONST_ALPHA
#define FB_CONST_ALPHA          0
#endif
#ifndef FB_PIXEL_ALPHA
#define FB_PIXEL_ALPHA          1
#endif

typedef struct disp_buffer {
    uint16_t width;
    uint16_t height;
    uint8_t format; /* FB_FMT_* */
    uint8_t *data;
} disp_buffer_t;

typedef struct disp_area {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
} disp_area_t;

#include "sw_utils.h"
#include "fb_test.h"
#include "lcdc_test.h"
#include "gpu_test.h"
#include "dma2d_test.h"

int disp_test_draw_pic(disp_buffer_t *dst, int x, int y, int offset, uint8_t opa);

#endif
