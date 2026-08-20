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

#ifndef __FB_TEST_LIB_H__
#define __FB_TEST_LIB_H__

void fb_test_exit(void);

int fb_test_init(void);

int fb_test_get_width(void);

int fb_test_get_height(void);

int fb_test_get_bpp(void);

void *fb_test_get_fbmem(void);

int fb_test_get_fblen(void);

int fb_test_wait_sync(void);

int fb_test_update(void);

void fb_test_display_off(void);

void fb_test_display_on(void);

#endif
