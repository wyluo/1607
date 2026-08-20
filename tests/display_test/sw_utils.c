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
#include "hal_timer.h"

#include "display_test.h"

enum {
    IDX_R = 0,
    IDX_G = 1,
    IDX_B = 2,
    IDX_A = 3,
};

#define SW_FILL     0
#define SW_BLIT     1
#define SW_BLEND    2

/* D = S */
static void sw_copy(uint8_t *dst, uint8_t *src, int pixels, uint8_t opa)
{
    memcpy(dst, src, pixels*4);
}

/*  S * Sa + D * (1.0f - Sa) */
static inline void _sw_blend(uint8_t *dst, uint8_t *src, uint8_t opa)
{
    uint8_t Sr = src[IDX_R];
    uint8_t Sg = src[IDX_G];
    uint8_t Sb = src[IDX_B];
    uint8_t Sa = src[IDX_A];

    uint8_t Dr = dst[IDX_R];
    uint8_t Dg = dst[IDX_G];
    uint8_t Db = dst[IDX_B];
    uint8_t Da = dst[IDX_A];

    uint8_t Ra;

    if (opa > 0)
        Sa = 255 - opa;

    Ra = Sa + Da - (Sa * Da) / 255;
    if (Ra == 0)
        Ra = 1;

    dst[IDX_R] = (Sr * Sa + Dr * (255 - Sa)) / Ra;
    dst[IDX_G] = (Sg * Sa + Dg * (255 - Sa)) / Ra;
    dst[IDX_B] = (Sb * Sa + Db * (255 - Sa)) / Ra;
    dst[IDX_A] = Ra;
}
static void sw_blend(uint8_t *dst, uint8_t *src, int pixels, uint8_t opa)
{
    for (int i = 0; i < pixels; i++) {
        _sw_blend(dst, src, opa);
        src += 4;
        dst += 4;
    }
}

static int loadbuf_rgba8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_R] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_B] = (c >> 16) & 0xff;
        buf[IDX_A] = (c >> 24) & 0xff;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_rgb888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 3);
        buf[IDX_R] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_B] = (c >> 16) & 0xff;
        buf[IDX_A] = 0xff;
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int loadbuf_rgb565(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 2);
        buf[IDX_B] = ((c >> 0) & 0x1f) << 3;
        buf[IDX_G] = ((c >> 5) & 0x3f) << 2;
        buf[IDX_R] = ((c >> 11) & 0x1f) << 3;
        buf[IDX_A] = 0xff;
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

static int storebuf_rgba8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_R];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_B] << 16;
        c |= buf[IDX_A] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_rgb888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_R];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_B] << 16;
        memcpy(colorp, &c, 3);
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int storebuf_rgb565(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = (buf[IDX_R] >> 3) & 0x1f;
        c |= ((buf[IDX_G] >> 2) & 0x3f) << 5;
        c |= ((buf[IDX_B] >> 3) & 0x1f) << 11;
        memcpy(colorp, &c, 2);
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

/************************************************************************************/

typedef struct {
    int  (*load_srcbuf)(uint8_t *buf, uint8_t *colorp, int pixels);
    int  (*load_dstbuf)(uint8_t *buf, uint8_t *colorp, int pixels);
    int  (*store_dstbuf)(uint8_t *buf, uint8_t *colorp, int pixels);
    void (*process)(uint8_t *dst, uint8_t *src, int pixels, uint8_t opa);
} sw_pipeline_t;

struct pipeline_func {
    int index;
    void *func;
};

static struct pipeline_func loadbuf_func_list[] = {
    { FB_FMT_RGB32, loadbuf_rgba8888 },
    { FB_FMT_RGB24, loadbuf_rgb888 },
    { FB_FMT_RGB16_565, loadbuf_rgb565 },
};

static struct pipeline_func storebuf_func_list[] = {
    { FB_FMT_RGB32, storebuf_rgba8888 },
    { FB_FMT_RGB24, storebuf_rgb888 },
    { FB_FMT_RGB16_565, storebuf_rgb565 },
};

static struct pipeline_func process_func_list[] = {
    { SW_FILL, sw_copy },
    { SW_BLIT, sw_copy },
    { SW_BLEND, sw_blend },
};

static int sw_pipeline_init(sw_pipeline_t *pipe,
                               uint8_t src_format,
                               uint8_t dst_format,
                               uint8_t process_type)
{
    if (!pipe)
        return -1;

    pipe->load_srcbuf = NULL;
    pipe->load_dstbuf = NULL;
    pipe->store_dstbuf = NULL;
    pipe->process = NULL;

    for (int i = 0; i < sizeof(loadbuf_func_list)/sizeof(struct pipeline_func); i++) {
        if (src_format == loadbuf_func_list[i].index) {
            pipe->load_srcbuf = loadbuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(loadbuf_func_list)/sizeof(struct pipeline_func); i++) {
        if (dst_format == loadbuf_func_list[i].index) {
            pipe->load_dstbuf = loadbuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(storebuf_func_list)/sizeof(struct pipeline_func); i++) {
        if (dst_format == storebuf_func_list[i].index) {
            pipe->store_dstbuf = storebuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(process_func_list)/sizeof(struct pipeline_func); i++) {
        if (process_type == process_func_list[i].index) {
            pipe->process = process_func_list[i].func;
            break;
        }
    }

    if (!pipe->load_srcbuf || !pipe->load_dstbuf || !pipe->store_dstbuf || !pipe->process)
        return -1;
    return 0;
}

int disp_sw_fill_color(disp_buffer_t *dst, disp_area_t *area, uint32_t color)
{
    int pitch = 0;
    int bpp = 0;
    int width = 0;
    int height = 0;
    uint8_t *dst_row = NULL;
    sw_pipeline_t pipe;
    uint32_t start = hal_sys_timer_get();

    if (!dst)
        return -1;
    if (!dst->data)
        return -1;

    bpp = FMT2BPP(dst->format)/8;
    pitch = dst->width * bpp;

    if (area) {
        if (area->x >= dst->width || area->y >= dst->height)
            return -1;

        if (area->x + area->w > dst->width)
            width = dst->width - area->x;
        else
            width = area->w;

        if (area->y + area->h > dst->height)
            height = dst->height - area->y;
        else
            height = area->h;

        dst_row = dst->data + area->y * pitch + area->x * bpp;
    } else {
        width = dst->width;
        height = dst->height;
        dst_row = dst->data;
    }

    if (width == 0 || height == 0)
        return 0;

    if (sw_pipeline_init(&pipe, FB_FMT_RGB32, dst->format, SW_FILL) != 0)
        return -1;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            uint8_t *p = dst_row + x * bpp;
            pipe.store_dstbuf((uint8_t *)&color, p, 1);
        }
        dst_row += pitch;
    }
    DISP_LOG("SW fill 0x%x to %p, %ux%ux%u, %uus",
                color, dst->data, width, height, FMT2BPP(dst->format),
                TICKS_TO_US(hal_sys_timer_get() - start));
    return 0;
}

int disp_sw_blit(disp_buffer_t *src, disp_area_t *src_area,
                    disp_buffer_t *dst, disp_area_t *dst_area)
{
    int ret = 0;
    int src_bpp = 0;
    int dst_bpp = 0;
    int src_pitch = 0;
    int dst_pitch = 0;
    int width = 0;
    int height = 0;
    uint8_t *src_row;
    uint8_t *dst_row;
    uint8_t *src_buf = NULL;
    uint8_t *dst_buf = NULL;
    sw_pipeline_t pipe;
    uint32_t start = hal_sys_timer_get();

    if (!src || !dst)
        return -1;

    src_bpp = FMT2BPP(src->format)/8;
    src_pitch = src->width * src_bpp;
    dst_bpp = FMT2BPP(dst->format)/8;
    dst_pitch = dst->width * dst_bpp;

    if (src_area) {
        if (src_area->x >= src->width || src_area->y >= src->height)
            return -1;

        if (src_area->x + src_area->w > src->width)
            width = src->width - src_area->x;
        else
            width = src_area->w;

        if (src_area->y + src_area->h > src->height)
            height = src->height - src_area->y;
        else
            height = src_area->h;

        src_row = src->data + src_area->y * src_pitch
                    + src_area->x * src_bpp;
    } else {
        width = src->width;
        height = src->height;
        src_row = src->data;
    }

    if (dst_area) {
        uint16_t dst_w, dst_h;

        if (dst_area->x >= dst->width || dst_area->y >= dst->height)
            return -1;

        if (dst_area->x + dst_area->w > dst->width)
            dst_w = dst->width - dst_area->x;
        else
            dst_w = dst_area->w;

        if (dst_area->y + dst_area->h > dst->height)
            dst_h = dst->height - dst_area->y;
        else
            dst_h = dst_area->h;

        if (dst_w < width)
            width = dst_w;
        if (dst_h < height)
            height = dst_h;

        dst_row = dst->data + dst_area->y * dst_pitch
                    + dst_area->x * dst_bpp;
    } else {
        if (dst->width < width)
            width = dst->width;
        if (dst->height < height)
            height = dst->height;
        dst_row = dst->data;
    }

    if (width == 0 || height == 0)
        return 0;

    src_buf = malloc(width * 4);
    if (!src_buf) {
        ret = -1;
        goto exit;
    }

    dst_buf = malloc(width * 4);
    if (!dst_buf) {
        ret = -1;
        goto exit;
    }

    if (sw_pipeline_init(&pipe, src->format, dst->format, SW_BLIT) != 0) {
        ret = -1;
        goto exit;
    }

    for (int y = 0; y < height; y++) {
        if (dst->format == src->format) {
            memcpy(dst_row, src_row, width*src_bpp);
        } else {
            pipe.load_srcbuf(src_buf, src_row, width);
            pipe.process(dst_buf, src_buf, width, 0);
            pipe.store_dstbuf(dst_buf, dst_row, width);
        }

        src_row += src_pitch;
        dst_row += dst_pitch;
    }

    if (ret == 0) {
        DISP_LOG("SW blit %p->%p, %ux%ux%u, %uus",
                src->data, dst->data, width, height, FMT2BPP(dst->format),
                TICKS_TO_US(hal_sys_timer_get() - start));
    } else {
        DISP_ERR("%s failed!", __func__);
    }

exit:
    if (src_buf)
        free(src_buf);
    if (dst_buf)
        free(dst_buf);
    return ret;
}

int disp_sw_blend(disp_buffer_t *src, disp_area_t *src_area,
                    disp_buffer_t *dst, disp_area_t *dst_area,
                    uint8_t blend, uint8_t opa)
{
    int ret = 0;
    int src_bpp = 0;
    int dst_bpp = 0;
    int src_pitch = 0;
    int dst_pitch = 0;
    int width = 0;
    int height = 0;
    uint8_t *src_row;
    uint8_t *dst_row;
    uint8_t *src_buf = NULL;
    uint8_t *dst_buf = NULL;
    sw_pipeline_t pipe;
    uint32_t start = hal_sys_timer_get();

    if (!src || !dst)
        return -1;

    src_bpp = FMT2BPP(src->format)/8;
    src_pitch = src->width * src_bpp;
    dst_bpp = FMT2BPP(dst->format)/8;
    dst_pitch = dst->width * dst_bpp;

    if (src_area) {
        if (src_area->x >= src->width || src_area->y >= src->height)
            return -1;

        if (src_area->x + src_area->w > src->width)
            width = src->width - src_area->x;
        else
            width = src_area->w;

        if (src_area->y + src_area->h > src->height)
            height = src->height - src_area->y;
        else
            height = src_area->h;

        src_row = src->data + src_area->y * src_pitch
                    + src_area->x * src_bpp;
    } else {
        width = src->width;
        height = src->height;
        src_row = src->data;
    }

    if (dst_area) {
        uint16_t dst_w, dst_h;

        if (dst_area->x >= dst->width || dst_area->y >= dst->height)
            return -1;

        if (dst_area->x + dst_area->w > dst->width)
            dst_w = dst->width - dst_area->x;
        else
            dst_w = dst_area->w;

        if (dst_area->y + dst_area->h > dst->height)
            dst_h = dst->height - dst_area->y;
        else
            dst_h = dst_area->h;

        if (dst_w < width)
            width = dst_w;
        if (dst_h < height)
            height = dst_h;

        dst_row = dst->data + dst_area->y * dst_pitch
                    + dst_area->x * dst_bpp;
    } else {
        if (dst->width < width)
            width = dst->width;
        if (dst->height < height)
            height = dst->height;
        dst_row = dst->data;
    }

    if (width == 0 || height == 0)
        return 0;

    src_buf = malloc(width * 4);
    if (!src_buf) {
        ret = -1;
        goto exit;
    }

    dst_buf = malloc(width * 4);
    if (!dst_buf) {
        ret = -1;
        goto exit;
    }

    if (sw_pipeline_init(&pipe, src->format, dst->format, SW_BLEND) != 0) {
        ret = -1;
        goto exit;
    }

    if (blend == FB_CONST_ALPHA) {
        if (opa == 0)
            opa = 1;
    } else {
        opa = 0;
    }

    for (int y = 0; y < height; y++) {
        pipe.load_srcbuf(src_buf, src_row, width);
        pipe.load_dstbuf(dst_buf, dst_row, width);
        pipe.process(dst_buf, src_buf, width, opa);
        pipe.store_dstbuf(dst_buf, dst_row, width);

        src_row += src_pitch;
        dst_row += dst_pitch;
    }

    if (ret == 0) {
        DISP_LOG("SW blend %p->%p, %ux%ux%u, opa %u,%uus",
                src->data, dst->data, width, height, FMT2BPP(dst->format),
                opa, TICKS_TO_US(hal_sys_timer_get() - start));
    } else {
        DISP_ERR("%s failed!", __func__);
    }

exit:
    if (src_buf)
        free(src_buf);
    if (dst_buf)
        free(dst_buf);
    return ret;
}

#endif
