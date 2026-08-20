/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __TEST_COLORS_H__
#define __TEST_COLORS_H__

#define NCOLORS 12

POSSIBLY_UNUSED
static uint32_t test_colors_RGBA8888[NCOLORS] = {
    0xffffffff, //white
    0xff000000, //black
    0xffff0000, //blue
    0xff00ff00, //green
    0xff0000ff, //red
    0xff006400, //dark green
    0xff800000, //dark red
    0xff90ee90, //light green
    0xffa52a2a, //brown
    0xffadd8e6, //light blue
    0xffee82ee, //violet
    0xff00ffff, //yellow
};

POSSIBLY_UNUSED
static uint32_t test_colors_ARGB8888[NCOLORS] = {
    0xffffffff, //white
    0x000000ff, //black
    0xff0000ff, //blue
    0x00ff00ff, //green
    0x0000ffff, //red
    0x006400ff, //dark green
    0x800000ff, //dark red
    0x90ee90ff, //light green
    0xa52a2aff, //brown
    0xadd8e6ff, //light blue
    0xee82eeff, //violet
    0x00ffffff, //yellow
};

POSSIBLY_UNUSED
static uint32_t test_colors_RGB888[NCOLORS] = {
    0xffffff, //white
    0x000000, //black
    0xff0000, //blue
    0x00ff00, //green
    0x0000ff, //red
    0x006400, //dark green
    0x800000, //dark red
    0x90ee90, //light green
    0xa52a2a, //brown
    0xadd8e6, //light blue
    0xee82ee, //violet
    0x00ffff, //yellow
};

POSSIBLY_UNUSED
static uint16_t test_colors_RGB565[NCOLORS] = {
    0xffff, //white
    0x0000, //black
    0x001f, //red
    0x07e0, //green
    0xf800, //blue
    0x0011, //dark red
    0x0320, //dark green
    0x8800, //dark blue
    0x8410, //gray
    0x06bf, //gold
    0x8010, //purple
    0x07ff, //yellow
};

POSSIBLY_UNUSED
static uint32_t test_colors_YUYV[NCOLORS] = {
    0x80ff80ff, //white
    0x80008000, //black
    0x7412ff12, //blue
    0x0cb61db6, //green
    0xff366236, //red
    0x52475947, //dark green
    0x7a09c009, //dark red
    0x55d35bd3, //light green
    0x7a32bd32, //brown
    0x88d768d7, //light blue
    0xb1a0a9a0, //violet
    0x8bec00ec, //yellow
};

#endif
