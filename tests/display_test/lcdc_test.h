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

#ifndef __LCDC_TEST_LIB_H__
#define __LCDC_TEST_LIB_H__

/* Initialize LCDC */
void lcdc_test_init(void);

/* Initialize & enable a lcdc layer */
void lcdc_test_layer_init(uint8_t layerno, void *buf);

/* Un-initialize LCDC */
void lcdc_test_exit(void);

void lcdc_test_restart(void);

/* Start frames transfer */
void lcdc_test_start(void);

/* Stop frames transfer */
void lcdc_test_stop(void);

/* LCDC & DSI enter sleep */
void lcdc_test_sleep(void);

/* LCDC & DSI wakeup */
void lcdc_test_wakeup(void);

/* Use new data buffer as layer frame buffer */
void lcdc_test_buffer_set(uint8_t layerno, void *buf);

/* Get the buffer pointer of the layer */
void *lcdc_test_buffer_get(uint8_t layerno);

/* Enable layer for transfer */
void lcdc_test_layer_enable(uint8_t layerno);

/* Disable layer */
void lcdc_test_layer_disable(uint8_t layerno);

/* Set layer pitch */
void lcdc_test_pitch_set(uint8_t layerno, int pitch);

/* Enable and set const alpha mode */
void lcdc_test_const_transp_set(uint8_t layerno, int transp);

/* Enable pixel alpha mode */
void lcdc_test_pixel_transp_set(uint8_t layerno);

/* Set the brightness (0~255) of LCD panel */
void lcdc_test_set_brightness(uint8_t brightness);

/* Transfer one frame */
int lcdc_test_frame_xfer(void);

/* Transfer one compress frame */
int lcdc_test_compress_frame_xfer(void *buf, int compress_mode);

/* Wait frame transfer done */
int lcdc_test_frame_wait_done(void);

/* Writeback one frame */
int lcdc_test_frame_writeback(void *dstbuf);

/* Wait frame writeback done */
int lcdc_test_writeback_wait_done(void);

/* Get current frame count */
uint32_t lcdc_test_frame_count(void);

uint32_t lcdc_test_get_width(void);

uint32_t lcdc_test_get_height(void);

uint32_t lcdc_test_get_stride(void);

uint32_t lcdc_test_get_size(void);

uint32_t lcdc_test_get_bpp(void);

void lcdc_test_display_on(void);

void lcdc_test_display_off(void);

#endif
