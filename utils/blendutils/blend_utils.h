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

#ifndef __BLEND_UTILS_H__
#define __BLEND_UTILS_H__

#include <stdint.h>

#define ENABLE_NEON 0
#define BECO 1

#define BLEND_MALLOC    malloc
#define BLEND_FREE      free

#define PI              3.1415926f
#define DEG2RAD(d)      ((float)d*PI/180.0f)
#define RAD2DEG(r)      ((float)r*180.0f/PI)


typedef enum {
    BLEND_COLOR_RGBA8888,
    BLEND_COLOR_BGRA8888,
    BLEND_COLOR_ARGB8888,
    BLEND_COLOR_ABGR8888,
    BLEND_COLOR_RGBX8888,
    BLEND_COLOR_BGRX8888,
    BLEND_COLOR_XRGB8888,
    BLEND_COLOR_XBGR8888,
    BLEND_COLOR_RGB888,
    BLEND_COLOR_BGR888,
    BLEND_COLOR_RGB565,
    BLEND_COLOR_BGR565,
} blend_color_format_t;

typedef enum {
    BLEND_NONE,
    BLEND_SRC_OVER,
    BLEND_DST_OVER,
    BLEND_SRC_IN,
    BLEND_DST_IN,
    BLEND_SRC_OUT,
    BLEND_DST_OUT,
    BLEND_MULTIPLY,
    BLEND_SCREEN,
    BLEND_DARKEN,
    BLEND_LIGHTEN,
    BLEND_ADDITIVE,
    BLEND_SUBTRACT,
} blend_mode_t;

typedef uint8_t blend_opacity_t;

typedef struct {
    int width;
    int height;
    blend_color_format_t format;
    uint8_t *data;
} blend_buffer_t;

typedef struct {
    int x;
    int y;
    int w;
    int h;
} blend_rect_t;

typedef struct {
    int   target_x;
    int   target_y;
    float scale_x;
    float scale_y;
    int   rotate;
    float sin_r;
    float cos_r;

    float m[3][3];
} blend_transform_t;

typedef struct {
    int  (*load_srcbuf)(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa);
    int  (*load_dstbuf)(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa);
    int  (*store_dstbuf)(uint8_t *buf, uint8_t *colorp, int pixels);
    void (*blend)(uint8_t *dst, uint8_t *src, int pixels);
} blend_pipeline_t;

void blend_transform_init(blend_transform_t *t);
void blend_transform_translate(blend_transform_t *t, int x, int y);
void blend_transform_scale(blend_transform_t *t, float scale_x, float scale_y);
void blend_transform_rotate(blend_transform_t *t, int rotate);

int blend_bytes_per_pixel(blend_color_format_t format);

int blend_blit_sw(blend_buffer_t *dst, blend_buffer_t *src, blend_rect_t *rect,
                  blend_transform_t *transform, blend_mode_t blend, blend_opacity_t opa);

int blend_clear_sw(blend_buffer_t *dst, uint32_t rgba);

#if ENABLE_NEON
int blend_blit_neon(blend_buffer_t *dst, blend_buffer_t *src, blend_rect_t *rect,
                    blend_transform_t *transform, blend_mode_t blend, blend_opacity_t opa);

int blend_clear_neon(blend_buffer_t *dst, uint32_t rgba);
#endif

#if BECO
int blend_blit_beco(blend_buffer_t *dst, blend_buffer_t *src, blend_rect_t *rect,
                    blend_transform_t *transform, blend_mode_t blend, blend_opacity_t opa);

int blend_clear_beco(blend_buffer_t *dst, uint32_t rgba);
#endif

#endif /* __BLEND_UTILS_H__ */
