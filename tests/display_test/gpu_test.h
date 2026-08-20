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

#ifndef __GPU_TEST_LIB_H__
#define __GPU_TEST_LIB_H__

#include "vg_lite.h"

#define GPU_TEST_MAX_WIDTH      1024
#define GPU_TEST_MAX_HEIGHT     1024


/***************************** Basic functions ********************************/

/* Open GPU test library,
 * 1. Initialize vglite driver;
 * 2. Initialize a default render buffer for test;
 */
int gpu_test_open(int width, int height, int format, void *render_buf);

/* Close GPU test library */
int gpu_test_close(void);

/* Get width of the default render buffer */
int gpu_test_get_width(void);

/* Get height of the default render buffer */
int gpu_test_get_height(void);

/* Get color format of the default render buffer */
int gpu_test_get_format(void);

/* Get bpp (bits per pixel) of the default render buffer */
int gpu_test_get_bpp(void);

/* Set new size of the default render buffer */
int gpu_test_set_size(int width, int height);

/* Set new color format of the default render buffer */
int gpu_test_set_format(int format);

/* Set compress mode of the default render buffer */
void gpu_test_set_compress_mode(vg_lite_compress_mode_t mode);

/* Set the default filter */
void gpu_test_set_filter(vg_lite_filter_t filter);

/* Set the default blend mode */
void gpu_test_set_blend(vg_lite_blend_t blend);

/* Enable a scissor for test */
void gpu_test_enable_scissor(int x, int y, int w, int h);

/* Disable the current scissor */
void gpu_test_disable_scissor(void);

/* Get the pointer of the default render buffer */
void *gpu_test_get_buf(void);

/* Set a new data buffer to the default render buffer */
int gpu_test_set_buf(void *render_buf);

/*************************** Drawing on the default render buffer ***********************/

/* Fill buffer by color */
int gpu_test_fill_color(uint32_t color);

/* Clear a rectangle in buffer by color */
int gpu_test_clear_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);

/* Draw lines by stroke path */
int gpu_test_draw_stroke_line(uint32_t start_x, uint32_t start_y, uint32_t end_x,
                    uint32_t end_y, uint32_t line_weight, uint32_t color);
int gpu_test_draw_stroke_lines(vg_lite_point_t *points, int point_num, int offs_x, int offs_y,
                    uint32_t line_weight, uint32_t color);

/* Draw lines by a small rectangle */
int gpu_test_draw_rect_line(uint32_t start_x, uint32_t start_y, uint32_t end_x,
                    uint32_t end_y, uint32_t line_weight, uint32_t color);
int gpu_test_draw_rect_lines(vg_lite_point_t *points, int point_num, int offs_x, int offs_y,
                    uint32_t line_weight, uint32_t color);

/* Draw rectangle to current render buffer */
int gpu_test_draw_rect(int x, int y, int w, int h, uint32_t rotate, uint32_t color);

/* Draw rectangle with linear gradient */
int gpu_test_draw_linear_gradient(int x, int y, int w, int h, uint32_t rotate,
                           uint32_t color1, uint32_t color2);

/* Draw rectangle with raidal gradient */
int gpu_test_draw_radial_gradient(int x, int y, int w, int h, uint32_t rotate,
                           uint32_t color1, uint32_t color2);

/* Draw circle by arc path to current render buffer */
int gpu_test_draw_arc_circle(int center_x, int center_y, int radius,
                uint32_t start_angle, uint32_t end_angle, uint32_t color);

/* Draw ring by arc path to current render buffer */
int gpu_test_draw_arc_ring(int center_x, int center_y, int radius, uint32_t weight,
                uint32_t start_angle, uint32_t end_angle, uint32_t color);

/* Draw circle by cubic path to current render buffer */
int gpu_test_draw_cubic_circle(int center_x, int center_y, int radius,
                uint32_t start_angle, uint32_t end_angle, uint32_t color);

/* Draw ring by cubic path to current render buffer */
int gpu_test_draw_cubic_ring(int center_x, int center_y, int radius, uint32_t weight,
                uint32_t start_angle, uint32_t end_angle, uint32_t color);

/* Draw a tiger picture */
int gpu_test_draw_tiger(int x, int y, float scale, uint32_t rotate);

/* Draw a pacman */
int gpu_test_draw_pacman(int index, int x, int y, uint32_t rotate, uint32_t color);

/* Draw a small ICON buffer to current render buffer, by vg_lite_blit() */
int gpu_test_blit_icon(uint8_t *icon_data, int icon_w, int icon_h, int icon_format,
                        int target_x, int target_y, float scale);

/* Draw a small ICON buffer to current render buffer, by vg_lite_draw_pattern() */
int gpu_test_draw_icon(uint8_t *icon_data, int icon_w, int icon_h, int icon_format,
                        int target_x, int target_y, float scale);

/* Draw a index8 image to current render buffer */
int gpu_test_draw_index8(uint8_t *img_data, int img_w, int img_h, uint32_t *color_table,
                         int color_count, float scale, uint32_t rotate);

/* Draw a ETC2 PKM image to currenct render buffer */
int gpu_test_draw_etc2pkm(uint8_t *pkm_data, float scale, uint32_t rotate);

/* Draw a A4/A8 image to currenct render buffer */
int gpu_test_draw_a4_img(uint8_t *a4_data, int img_w, int img_h,
                         int x, int y, float scale, int rotate, uint32_t color);
int gpu_test_draw_a8_img(uint8_t *a8_data, int img_w, int img_h,
                         int x, int y, float scale, int rotate, uint32_t color);

/* Draw 'xian' to current render buffer */
int gpu_test_draw_text_xian(int x, int y, float scale, int rotate, uint32_t color);


/************************** Blit functions *******************************/

/* Blit buffer data to another buffer, with more parameters */
int gpu_test_blit(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  float scale, int rotate);

/* Blit buffer data in a rectangle to another buffer, with more parameters */
int gpu_test_blit_rect(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  uint32_t *rect, /* rect[0] = x, rect[1] = y, rect[2] = w, rect[3] = h */
                  float scale, int rotate);

/* Copy the default render buffer to another buffer (such as, fbmem) with same parameters. */
int gpu_test_blit_to(void *dst);

/* Decompress the compressed render buffer to another buffer with same size/format. */
int gpu_test_blit_decomp(void *dst);

/************************** Blend functions **************************/

/* Blend buffer data to another buffer, with rectangle shape */
int gpu_test_draw_pattern_rect(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  float scale, int rotate);

/* Blend buffer data to another buffer, with circle shape */
int gpu_test_draw_pattern_circle(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format, float scale);


#endif
