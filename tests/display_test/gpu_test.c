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

#ifdef DISPLAY_TEST_LIB

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "math.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_location.h"
#include "hal_iomux.h"
#include "vg_lite.h"
#include "gpu_port.h"
#include "gpu_common.h"
#include "gpu_conf.h"

#include "gpu_test.h"

#define PI              3.1415926f
#define DEG2RAD(d)      ((float)d*PI/180.0f)
#define RAD2DEG(r)      ((float)r*180.0f/PI)

#define GPU_TEST_DEBUG
#ifdef GPU_TEST_DEBUG
#define GPU_DBG(...)  TR_INFO( TR_MOD(TEST), "//GPU-TEST: "  __VA_ARGS__)
#else
#define GPU_DBG(...)
#endif
#define GPU_LOG(...)  TR_INFO( TR_MOD(TEST), "//GPU-TEST: "  __VA_ARGS__)

static char *error_type[] =
{
    "VG_LITE_SUCCESS",
    "VG_LITE_INVALID_ARGUMENT",
    "VG_LITE_OUT_OF_MEMORY",
    "VG_LITE_NO_CONTEXT",
    "VG_LITE_TIMEOUT",
    "VG_LITE_OUT_OF_RESOURCES",
    "VG_LITE_GENERIC_IO",
    "VG_LITE_NOT_SUPPORT",
};
#define IS_ERROR(status)         (status > 0 && status <= 7)
#define CHECK_ERROR(Function) \
    do { \
        error = (vg_lite_error_t)Function; \
        if (IS_ERROR(error)) \
        { \
            ASSERT(0, "[%s: %d] failed, error type is %s\n", \
                __func__, __LINE__, error_type[error]); \
        } \
    } while (0)


static bool gpu_inited = false;
#define CHECK_GPU_INIT \
    do { \
        if (!gpu_inited) { \
            GPU_LOG("NOT initialized!"); \
            return -1; \
        } \
    } while (0)

static int gpu_width = GPU_FB_WIDTH;
static int gpu_height = GPU_FB_HEIGHT;
static int gpu_format = VG_LITE_RGBA8888;

static vg_lite_filter_t gpu_filter = VG_LITE_FILTER_LINEAR;
static vg_lite_blend_t gpu_blend = VG_LITE_BLEND_SRC_OVER;
static float gpu_gaussian_vals[3] = { 0.2f, 0.1f, 0.1f }; //w0 + 4 * (w1 + w2) = 1.0

static vg_lite_buffer_t vg_buf;

static uint8_t gpu_opcode[128];
static uint8_t gpu_opdata[2048];

static int gpu_get_bpp(int format)
{
    switch(format) {
        case VG_LITE_A4:
            return 4;
        case VG_LITE_RGBA2222:
        case VG_LITE_BGRA2222:
        case VG_LITE_ABGR2222:
        case VG_LITE_ARGB2222:
        case VG_LITE_A8:
        case VG_LITE_L8:
            return 8;
        case VG_LITE_RGB565:
        case VG_LITE_BGR565:
        case VG_LITE_RGBA4444:
        case VG_LITE_BGRA4444:
        case VG_LITE_BGRA5551:
        case VG_LITE_ABGR4444:
        case VG_LITE_ARGB4444:
        case VG_LITE_ABGR1555:
        case VG_LITE_RGBA5551:
        case VG_LITE_ARGB1555:
        case VG_LITE_YUY2:
        case VG_LITE_YUYV:
            return 16;
        case VG_LITE_RGB888:
        case VG_LITE_BGR888:
        case VG_LITE_ABGR8565:
        case VG_LITE_BGRA5658:
        case VG_LITE_ARGB8565:
        case VG_LITE_RGBA5658:
            return 24;
        default:
        case VG_LITE_RGBA8888:
        case VG_LITE_BGRA8888:
        case VG_LITE_RGBX8888:
        case VG_LITE_BGRX8888:
        case VG_LITE_ABGR8888:
        case VG_LITE_ARGB8888:
        case VG_LITE_XBGR8888:
        case VG_LITE_XRGB8888:
            return 32;
    }
}

int gpu_test_open(int width, int height, int format, void *render_buf)
{
    int gpu_stride;

    vg_lite_error_t error = VG_LITE_SUCCESS;

    if (gpu_inited) {
        GPU_LOG("already initialized, do nothing.");
        return error;
    }

    if (width > GPU_TEST_MAX_WIDTH) {
        GPU_ERR("width must <= %d.", GPU_TEST_MAX_WIDTH);
        return -1;
    }

    if (height > GPU_TEST_MAX_HEIGHT) {
        GPU_ERR("height must <= %d.", GPU_TEST_MAX_HEIGHT);
        return -1;
    }

    if (gpu_get_bpp(format) == 0) {
        GPU_ERR("color format [%d] is not supported!", format);
        return -1;
    }

    gpu_width = width;
    gpu_height = height;
    gpu_format = format;
    gpu_stride = width * gpu_get_bpp(format) / 8;

    CHECK_ERROR(vg_lite_init(gpu_width, gpu_height));

    memset(&vg_buf, 0, sizeof(vg_buf));

    vg_buf.format = (vg_lite_buffer_format_t)gpu_format;
    vg_buf.width = (int32_t) gpu_width;
    vg_buf.height = (int32_t) gpu_height;
    vg_buf.stride = gpu_stride;
    vg_buf.memory = render_buf;
    vg_buf.address = ADDR_CPU_TO_DEV((uint32_t)render_buf);

    if (error == VG_LITE_SUCCESS) {
        gpu_inited = true;
        GPU_LOG("initialized.");
    }

    return error;
}

void gpu_test_set_compress_mode(vg_lite_compress_mode_t mode)
{
    const char *compstr[] = { "DISABLE", "NON_SAMPLE", "H_SAMPLE", "HV_SAMPLE" };
    if (vg_lite_query_feature(gcFEATURE_BIT_VG_DEC_COMPRESS) == 0) {
        GPU_LOG("GPU compress is not supported!");
        return;
    }
    if (mode == VG_LITE_DEC_HV_SAMPLE) {
        vg_buf.compress_mode = mode;
        vg_buf.tiled = VG_LITE_TILED;
    } else if (mode == VG_LITE_DEC_NON_SAMPLE || mode == VG_LITE_DEC_HSAMPLE) {
        vg_buf.compress_mode = mode;
        vg_buf.tiled = VG_LITE_LINEAR;
    } else {
        vg_buf.compress_mode = VG_LITE_DEC_DISABLE;
        vg_buf.tiled = VG_LITE_LINEAR;
    }
    GPU_LOG("Set default compress mode to %s (%d)",
            compstr[vg_buf.compress_mode], vg_buf.compress_mode);
}

void gpu_test_set_filter(vg_lite_filter_t filter)
{
    if (filter == VG_LITE_FILTER_GAUSSIAN &&
        vg_lite_query_feature(gcFEATURE_BIT_VG_GAUSSIAN_BLUR)) {
        gpu_filter = filter;
    } else if (filter == VG_LITE_FILTER_LINEAR || filter == VG_LITE_FILTER_BI_LINEAR) {
        gpu_filter = filter;
    } else {
        gpu_filter = VG_LITE_FILTER_POINT;
    }

    GPU_LOG("Set default filter to %d (0x%x)", gpu_filter, gpu_filter);
}

void gpu_test_set_blend(vg_lite_blend_t blend)
{
    gpu_blend = blend;
    GPU_LOG("Set default blend mode to %d (0x%x)", gpu_blend, gpu_blend);
}

void gpu_test_enable_scissor(int x, int y, int w, int h)
{
    vg_lite_set_scissor(x, y, x+w, y+h);
    vg_lite_enable_scissor();
}

void gpu_test_disable_scissor(void)
{
    vg_lite_disable_scissor();
}

int gpu_test_get_width(void)
{
    return gpu_width;
}

int gpu_test_get_height(void)
{
    return gpu_height;
}

int gpu_test_get_format(void)
{
    return gpu_format;
}

int gpu_test_get_bpp(void)
{
    return gpu_get_bpp(gpu_format);
}

int gpu_test_set_size(int width, int height)
{
    int gpu_stride;

    CHECK_GPU_INIT;

    if (width > GPU_TEST_MAX_WIDTH) {
        GPU_ERR("width must <= %d.", GPU_TEST_MAX_WIDTH);
        return -1;
    }

    if (height > GPU_TEST_MAX_HEIGHT) {
        GPU_ERR("height must <= %d.", GPU_TEST_MAX_HEIGHT);
        return -1;
    }

    gpu_width = width;
    gpu_height = height;
    gpu_stride = width * gpu_get_bpp(gpu_format) / 8;

    vg_buf.width = (int32_t) gpu_width;
    vg_buf.height = (int32_t) gpu_height;
    vg_buf.stride = gpu_stride;
    return 0;
}

int gpu_test_set_format(int format)
{
    int gpu_stride;

    CHECK_GPU_INIT;

    if (gpu_get_bpp(format) == 0) {
        GPU_ERR("color format [%d] is not supported!", format);
        return -1;
    }

    gpu_format = format;
    gpu_stride = gpu_width * gpu_get_bpp(gpu_format) / 8;

    vg_buf.format = (vg_lite_buffer_format_t)format;
    vg_buf.stride = gpu_stride;
    return 0;
}

void *gpu_test_get_buf(void)
{
    return (void *)vg_buf.memory;
}

int gpu_test_set_buf(void *render_buf)
{
    CHECK_GPU_INIT;

    vg_buf.memory = render_buf;
    vg_buf.address = ADDR_CPU_TO_DEV((uint32_t)render_buf);

    GPU_LOG("use %p as render buf", render_buf);
    return 0;
}

int gpu_test_close(void)
{
    CHECK_GPU_INIT;

    vg_lite_close();

    gpu_inited = false;

    GPU_LOG("closed.");
    return 0;
}

int gpu_test_fill_color(uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;

    CHECK_GPU_INIT;

    CHECK_ERROR(vg_lite_clear(&vg_buf, NULL, color));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("fill color 0x%08x to %p, used %uus",
            color, vg_buf.memory,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}


int gpu_test_clear_rect(uint32_t x, uint32_t y,
                    uint32_t w, uint32_t h, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_rectangle_t rect;

    CHECK_GPU_INIT;

    rect.x = x;
    rect.y = y;
    rect.width = w;
    rect.height = h;

    CHECK_ERROR(vg_lite_clear(&vg_buf, &rect, color));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("clear rect [%d,%d,%d,%d, 0x%08x] used %uus",
            x, y, w, h, color,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

POSSIBLY_UNUSED
static int _draw_line_rect(uint32_t start_x, uint32_t start_y,
                           uint32_t end_x, uint32_t end_y,
                           uint32_t line_weight, uint32_t color)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;
    float x1 = start_x * 1.0f;
    float y1 = start_y * 1.0f;
    float x2 = end_x * 1.0f;
    float y2 = end_y * 1.0f;
    uint8_t *opcode = gpu_opcode;
    float *opdata = (float *)gpu_opdata;;
    int i = 0, j = 0;
    float rx1, ry1, rx2, ry2;
    float rx3, ry3, rx4, ry4;
    float cx1, cy1, cx2, cy2;
    float w = line_weight / 2.0f;
    float d = sqrtf(powf(y1-y2, 2) + powf(x1-x2, 2));

    rx1 = x1 - w * (y1 - y2) / d;
    ry1 = y1 - w * (x2 - x1) / d;
    rx2 = x2 - w * (y1 - y2) / d;
    ry2 = y2 - w * (x2 - x1) / d;
    rx3 = x2 + w * (y1 - y2) / d;
    ry3 = y2 + w * (x2 - x1) / d;
    rx4 = x1 + w * (y1 - y2) / d;
    ry4 = y1 + w * (x2 - x1) / d;

    cx1 = x1 + (w/d) * (x1-x2);
    cy1 = y1 + (w/d) * (y1-y2);
    cx2 = x2 + (w/d) * (x2-x1);
    cy2 = y2 + (w/d) * (y2-y1);

    opcode[i++] = VLC_OP_MOVE;
    opdata[j++] = rx1;
    opdata[j++] = ry1;

    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = rx2;
    opdata[j++] = ry2;

    opcode[i++] = VLC_OP_QUAD;
    opdata[j++] = cx2;
    opdata[j++] = cy2;
    opdata[j++] = rx3;
    opdata[j++] = ry3;

    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = rx4;
    opdata[j++] = ry4;

    opcode[i++] = VLC_OP_QUAD;
    opdata[j++] = cx1;
    opdata[j++] = cy1;
    opdata[j++] = rx1;
    opdata[j++] = ry1;

    opcode[i++] = VLC_OP_END;

    vg_lite_identity(&matrix);

    vg_lite_init_path(&path, VG_LITE_FP32, VG_LITE_HIGH, 0, NULL, 0, 0, 0, 0);
    CHECK_ERROR(vg_lite_append_path(&path, opcode, opdata, i));

    /* Fix bounding_box for VLC_OP_QUAD control point */
    path.bounding_box[0] = 0;
    path.bounding_box[1] = 0;
    path.bounding_box[2] = gpu_width;
    path.bounding_box[3] = gpu_height;

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix,
                gpu_blend, color));
    vg_lite_clear_path(&path);
    return error;
}

POSSIBLY_UNUSED
static int _draw_line_stroke(uint32_t start_x, uint32_t start_y,
                                uint32_t end_x, uint32_t end_y,
                                uint32_t line_weight, uint32_t color)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    uint8_t opcode[] = {
        VLC_OP_MOVE,
        VLC_OP_LINE,
        VLC_OP_END,
    };
    float opdata[] = {
        start_x, start_y,
        end_x, end_y,
    };
    vg_lite_path_t path;
    vg_lite_float_t dash[2] = {0, 0};

    vg_lite_identity(&matrix);

    CHECK_ERROR(vg_lite_init_path(&path, VG_LITE_FP32, VG_LITE_HIGH, 0, NULL,
                                0, 0, 0, 0));
    CHECK_ERROR(vg_lite_append_path(&path, opcode, opdata, sizeof(opcode)));
    CHECK_ERROR(vg_lite_set_stroke(&path, VG_LITE_CAP_ROUND, VG_LITE_JOIN_ROUND,
                            line_weight, 8, dash, 2, 8, color));
    CHECK_ERROR(vg_lite_update_stroke(&path));
    CHECK_ERROR(vg_lite_set_path_type(&path, VG_LITE_DRAW_STROKE_PATH));

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path, VG_LITE_FILL_EVEN_ODD, &matrix,
                            gpu_blend, color));
    vg_lite_clear_path(&path);
    return error;
}

int gpu_test_draw_stroke_line(uint32_t start_x, uint32_t start_y,
                              uint32_t end_x, uint32_t end_y,
                              uint32_t line_weight, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;

    CHECK_GPU_INIT;

    CHECK_ERROR(_draw_line_stroke(start_x, start_y, end_x, end_y, line_weight, color));

    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw stoke line [%d,%d]->[%d,%d], %u, 0x%08x, used %uus",
            start_x, start_y, end_x, end_y, line_weight, color,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_stroke_lines(vg_lite_point_t *points, int point_num, int offs_x, int offs_y,
                        uint32_t line_weight, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;

    CHECK_GPU_INIT;

    for (int i = 0; i < point_num-1; i++) {
        int x1 = points[i].x + offs_x;
        int y1 = points[i].y + offs_y;
        int x2 = points[i+1].x + offs_x;
        int y2 = points[i+1].y + offs_y;

        CHECK_ERROR(_draw_line_stroke(x1, y1, x2, y2, line_weight, color));
    }

    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw %d stoke lines used %uus", point_num-1,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_rect_line(uint32_t start_x, uint32_t start_y,
                              uint32_t end_x, uint32_t end_y,
                              uint32_t line_weight, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;

    CHECK_GPU_INIT;

    CHECK_ERROR(_draw_line_rect(start_x, start_y, end_x, end_y, line_weight, color));

    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw rect line [%d,%d]->[%d,%d], %u, 0x%08x, used %uus",
            start_x, start_y, end_x, end_y, line_weight, color,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_rect_lines(vg_lite_point_t *points, int point_num, int offs_x, int offs_y,
                        uint32_t line_weight, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;

    CHECK_GPU_INIT;

    for (int i = 0; i < point_num-1; i++) {
        int x1 = points[i].x + offs_x;
        int y1 = points[i].y + offs_y;
        int x2 = points[i+1].x + offs_x;
        int y2 = points[i+1].y + offs_y;

        CHECK_ERROR(_draw_line_rect(x1, y1, x2, y2, line_weight, color));
    }

    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw %d rect lines used %uus", point_num-1,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_rect(int x, int y, int w, int h, uint32_t rotate, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    int32_t path_data[] = {
        VLC_OP_MOVE, -w/2, -h/2,
        VLC_OP_LINE, w/2, -h/2,
        VLC_OP_LINE, w/2, h/2,
        VLC_OP_LINE, -w/2, h/2,
        VLC_OP_LINE, -w/2, -h/2,
        VLC_OP_END,
    };
    vg_lite_path_t path = {
        { -w/2, -h/2, w/2, h/2 }, // border
        VG_LITE_HIGH,        // quality
        VG_LITE_S32,
        { 0 },
        sizeof(path_data),
        path_data,
        1,
    };

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);
    vg_lite_translate(x+w/2, y+h/2, &matrix);

    rotate = rotate % 360;
    vg_lite_rotate((float)rotate, &matrix);

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix, gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw rect [%dx%d, rotate %d, 0x%08x] used %uus",
            w, h, rotate, color,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static void rotate_point(int angle, int *x, int *y)
{
    float fx = (float)*x;
    float fy = (float)*y;
    float sv = sinf(DEG2RAD(angle));
    float cv = cosf(DEG2RAD(angle));
    float tx = fx * cv - fy * sv;
    float ty = fy * cv + fx * sv;
    *x = (int)roundf(tx);
    *y = (int)roundf(ty);
}

static int gpu_test_init_arc_circle_path(vg_lite_path_t *path, int radius, uint32_t start_angle,
                                         uint32_t end_angle)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    int i = 0, j = 0;
    int x, y;
    uint8_t *opcode = gpu_opcode;
    float *opdata = (float *)gpu_opdata;

    start_angle = start_angle % 360;
    end_angle = end_angle % 360;

    if (end_angle <= start_angle)
        end_angle += 360;

    if (end_angle - start_angle == 360) {
        start_angle = 0;
        end_angle = 360;
    }

    /* start point */
    x = -radius;
    y = 0;
    rotate_point(start_angle, &x, &y);
    opcode[i++] = VLC_OP_MOVE;
    opdata[j++] = 0;
    opdata[j++] = 0;
    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = x;
    opdata[j++] = y;

    /* draw the circle */
    for (uint32_t angle = start_angle; angle < end_angle; ) {
        if (end_angle - angle >= 90)
            angle += 90;
        else
            angle = end_angle;

        x = -radius;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_SCWARC;
        opdata[j++] = radius;
        opdata[j++] = radius;
        opdata[j++] = 0;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* line back to center point */
    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = 0;
    opdata[j++] = 0;

    opcode[i++] = VLC_OP_END;

    vg_lite_init_path(path, VG_LITE_FP32, VG_LITE_HIGH, 0, NULL, 0, 0, 0, 0);
    CHECK_ERROR(vg_lite_append_path(path, opcode, opdata, i));
    return error;
}

int gpu_test_draw_arc_circle(int center_x, int center_y, int radius, uint32_t start_angle,
                             uint32_t end_angle, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;

    CHECK_GPU_INIT;

    gpu_test_init_arc_circle_path(&path, radius, start_angle, end_angle);

    vg_lite_identity(&matrix);
    vg_lite_translate(center_x, center_y, &matrix);

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix,
                gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_path(&path);
    GPU_LOG("draw arc circle [%d,%d, %d, %u~%u] used %uus",
            center_x, center_y, radius, start_angle, end_angle,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static int gpu_test_init_arc_ring_path(vg_lite_path_t *path, int radius, uint32_t weight,
                                uint32_t start_angle, uint32_t end_angle)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    int i = 0, j = 0;
    int x, y;
    int r_outer = radius + weight/2;
    int r_inner = radius - weight/2;
    uint8_t *opcode = gpu_opcode;
    float *opdata = (float *)gpu_opdata;

    start_angle = start_angle % 360;
    end_angle = end_angle % 360;

    if (end_angle <= start_angle)
        end_angle += 360;

    /* start outer point */
    x = -r_outer;
    y = 0;
    rotate_point(start_angle, &x, &y);
    opcode[i++] = VLC_OP_MOVE;
    opdata[j++] = x;
    opdata[j++] = y;

    /* middle and end outer point */
    for (uint32_t angle = start_angle; angle < end_angle; ) {
        if (end_angle - angle >= 90)
            angle += 90;
        else
            angle = end_angle;

        x = -r_outer;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_SCWARC;
        opdata[j++] = r_outer;
        opdata[j++] = r_outer;
        opdata[j++] = 0;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* end inner point */
    x = -r_inner;
    y = 0;
    rotate_point(end_angle, &x, &y);
    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = x;
    opdata[j++] = y;

    /* middle and start inner point */
    for (uint32_t angle = end_angle; angle > start_angle; ) {
        if (angle - start_angle >= 90)
            angle -= 90;
        else
            angle = start_angle;

        x = -r_inner;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_SCCWARC;
        opdata[j++] = r_inner;
        opdata[j++] = r_inner;
        opdata[j++] = 0;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* line back to outer start point */
    x = -r_outer;
    y = 0;
    rotate_point(start_angle, &x, &y);
    opcode[i++] = VLC_OP_LINE;
    opdata[j++] = x;
    opdata[j++] = y;

    opcode[i++] = VLC_OP_END;
    vg_lite_init_path(path, VG_LITE_FP32, VG_LITE_HIGH, 0, NULL,
                                    -r_outer, -r_outer, r_outer, r_outer);
    CHECK_ERROR(vg_lite_append_path(path, opcode, opdata, i));
    return error;
}

int gpu_test_draw_arc_ring(int center_x, int center_y, int radius, uint32_t weight,
                           uint32_t start_angle, uint32_t end_angle, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;

    if (radius < 0 || weight < 0 || radius - weight < 0)
        return -1;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    vg_lite_translate((float)center_x, (float)center_y, &matrix);

    CHECK_ERROR(gpu_test_init_arc_ring_path(&path, radius, weight, start_angle, end_angle));

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix,
                gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_path(&path);
    GPU_LOG("draw arc ring [%d,%d, %d, %d, %u->%u] used %uus",
            center_x, center_y, radius, weight, start_angle, end_angle,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

#define CUBIC_MAGIC 0.5522847f
static float get_cubic_magic(int a)
{
    a = a % 360;
    if (a == 90)
        return CUBIC_MAGIC;
    if (a == 0)
        return 0;
    return (4.0f/3.0f) * tanf(PI/(2.0f*(360.0f/a)));
}

static int gpu_test_init_cubic_circle_path(vg_lite_path_t *path, int radius,
                                        uint32_t start_angle, uint32_t end_angle)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    int i = 0, j = 0;
    int x, y;
    int cx1, cy1, cx2, cy2; /* control points */
    int n = (int)((float)radius * get_cubic_magic(90));
    uint8_t *opcode = gpu_opcode;
    int32_t *opdata = (int32_t *)gpu_opdata;

    start_angle = start_angle % 360;
    end_angle = end_angle % 360;

    if (end_angle <= start_angle)
        end_angle += 360;

    if (end_angle - start_angle == 360) {
        start_angle = 0;
        end_angle = 360;
    }

    /* start point */
    x = -radius;
    y = 0;
    rotate_point(start_angle, &x, &y);
    if (end_angle - start_angle == 360) {
        opcode[i++] = VLC_OP_MOVE;
        opdata[j++] = x;
        opdata[j++] = y;
    } else {
        opcode[i++] = VLC_OP_MOVE;
        opdata[j++] = 0;
        opdata[j++] = 0;
        opcode[i++] = VLC_OP_LINE;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* middle and end point */
    for (uint32_t angle = start_angle; angle < end_angle; ) {
        if (end_angle - angle >= 90) {
            cx1 = -radius;
            cy1 = -n;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -radius;
            cy2 = n;
            rotate_point(angle+90, &cx2, &cy2);
            angle += 90;
        } else {
            int a = end_angle - angle;
            int m = (int)((float)radius * get_cubic_magic(a));
            cx1 = -radius;
            cy1 = -m;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -radius;
            cy2 = m;
            rotate_point(end_angle, &cx2, &cy2);
            angle = end_angle;
        }

        x = -radius;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_CUBIC;
        opdata[j++] = cx1;
        opdata[j++] = cy1;
        opdata[j++] = cx2;
        opdata[j++] = cy2;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* end line */
    if (end_angle - start_angle < 360) {
        opcode[i++] = VLC_OP_LINE;
        opdata[j++] = 0;
        opdata[j++] = 0;
    }

    opcode[i++] = VLC_OP_END;

    vg_lite_init_path(path, VG_LITE_S32, VG_LITE_HIGH, 0, NULL, 0, 0, 0, 0);
    CHECK_ERROR(vg_lite_append_path(path, opcode, opdata, i));

    /* Bigger bouding box for VLC_OP_CUBIC */
    path->bounding_box[0] = -radius*2;
    path->bounding_box[1] = -radius*2;
    path->bounding_box[2] = radius*2;
    path->bounding_box[3] = radius*2;
    return error;
}

int gpu_test_draw_cubic_circle(int center_x, int center_y, int radius, uint32_t start_angle,
                               uint32_t end_angle, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;

    CHECK_GPU_INIT;

    gpu_test_init_cubic_circle_path(&path, radius, start_angle, end_angle);

    vg_lite_identity(&matrix);
    vg_lite_translate(center_x, center_y, &matrix);

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix,
                gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_path(&path);
    GPU_LOG("draw cubic circle [%d,%d, %d, %u~%u] used %uus",
            center_x, center_y, radius, start_angle, end_angle,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static int gpu_test_init_cubic_ring_path(vg_lite_path_t *path, int radius, uint32_t weight,
                                        uint32_t start_angle, uint32_t end_angle)
{
    vg_lite_error_t error = VG_LITE_SUCCESS;
    int i = 0, j = 0;
    int x, y;
    int r_outer = radius + weight/2;
    int r_inner = radius - weight/2;
    int cx1, cy1, cx2, cy2; /* control points */
    uint8_t *opcode = gpu_opcode;
    int32_t *opdata = (int32_t *)gpu_opdata;

    start_angle = start_angle % 360;
    end_angle = end_angle % 360;

    if (end_angle <= start_angle)
        end_angle += 360;

    /* start outer point */
    x = -r_outer;
    y = 0;
    rotate_point(start_angle, &x, &y);
    opcode[i++] = VLC_OP_MOVE;
    opdata[j++] = x;
    opdata[j++] = y;

    /* middle and end outer point */
    for (uint32_t angle = start_angle; angle < end_angle; ) {
        if (end_angle - angle >= 90) {
            int n = (int)((float)r_outer * get_cubic_magic(90));
            cx1 = -r_outer;
            cy1 = -n;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -r_outer;
            cy2 = n;
            rotate_point(angle+90, &cx2, &cy2);
            angle += 90;
        } else {
            int a = end_angle - angle;
            int n = (int)((float)r_outer * get_cubic_magic(a));
            cx1 = -r_outer;
            cy1 = -n;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -r_outer;
            cy2 = n;
            rotate_point(end_angle, &cx2, &cy2);
            angle = end_angle;
        }

        x = -r_outer;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_CUBIC;
        opdata[j++] = cx1;
        opdata[j++] = cy1;
        opdata[j++] = cx2;
        opdata[j++] = cy2;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* end inner point */
    x = -r_inner;
    y = 0;
    rotate_point(end_angle, &x, &y);
    cx1 = -radius;
    cy1 = 0;
    rotate_point(end_angle+5, &cx1, &cy1);
    opcode[i++] = VLC_OP_QUAD;
    opdata[j++] = cx1;
    opdata[j++] = cy1;
    opdata[j++] = x;
    opdata[j++] = y;

    /* middle and start inner point */
    for (uint32_t angle = end_angle; angle > start_angle; ) {
        if (angle - start_angle >= 90) {
            int n = (int)((float)r_inner * get_cubic_magic(90));
            cx1 = -r_inner;
            cy1 = n;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -r_inner;
            cy2 = -n;
            rotate_point(angle-90, &cx2, &cy2);
            angle -= 90;
        } else {
            int a = angle - start_angle;
            int n = (int)((float)r_inner * get_cubic_magic(a));
            cx1 = -r_inner;
            cy1 = n;
            rotate_point(angle, &cx1, &cy1);
            cx2 = -r_inner;
            cy2 = -n;
            rotate_point(start_angle, &cx2, &cy2);
            angle = start_angle;
        }

        x = -r_inner;
        y = 0;
        rotate_point(angle, &x, &y);
        opcode[i++] = VLC_OP_CUBIC;
        opdata[j++] = cx1;
        opdata[j++] = cy1;
        opdata[j++] = cx2;
        opdata[j++] = cy2;
        opdata[j++] = x;
        opdata[j++] = y;
    }

    /* line back to outer start point */
    x = -r_outer;
    y = 0;
    rotate_point(start_angle, &x, &y);
    cx1 = -radius;
    cy1 = 0;
    rotate_point(start_angle-5, &cx1, &cy1);
    opcode[i++] = VLC_OP_QUAD;
    opdata[j++] = cx1;
    opdata[j++] = cy1;
    opdata[j++] = x;
    opdata[j++] = y;

    opcode[i++] = VLC_OP_END;

    vg_lite_init_path(path, VG_LITE_S32, VG_LITE_HIGH, 0, NULL, 0, 0, 0, 0);
    CHECK_ERROR(vg_lite_append_path(path, opcode, opdata, i));

    /* Bigger bounding box for VLC_OP_CUBIC */
    path->bounding_box[0] = -r_outer*2;
    path->bounding_box[1] = -r_outer*2;
    path->bounding_box[2] = r_outer*2;
    path->bounding_box[3] = r_outer*2;
    return error;
}

int gpu_test_draw_cubic_ring(int center_x, int center_y, int radius, uint32_t weight,
                               uint32_t start_angle, uint32_t end_angle, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;

    if (radius < 0 || weight < 0 || radius - weight/2 < 0)
        return -1;

    CHECK_GPU_INIT;

    gpu_test_init_cubic_ring_path(&path, radius, weight, start_angle, end_angle);

    vg_lite_identity(&matrix);
    vg_lite_translate(center_x, center_y, &matrix);

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path,
                VG_LITE_FILL_EVEN_ODD, &matrix,
                gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_path(&path);
    GPU_LOG("draw cubic ring [%d,%d, %d, %u~%u] used %uus",
            center_x, center_y, radius, start_angle, end_angle,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

#include "gpu_tiger.h"

int gpu_test_draw_tiger(int x, int y, float scale, uint32_t rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    vg_lite_translate(x, y,  &matrix);

    vg_lite_scale(scale, scale, &matrix);

    rotate = rotate % 360;
    vg_lite_rotate((float)rotate, &matrix);

    for (int i = 0; i < tiger_path_count; i++) {
        CHECK_ERROR(vg_lite_draw(&vg_buf, &tiger_path[i], VG_LITE_FILL_EVEN_ODD,
                        &matrix, gpu_blend, color_data[i]));
    }
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw tiger, scale %u%%, rotate %d, used %uus",
            (uint32_t)(scale * 100.0f), rotate,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static char pacman_path_data[] = {
    2, -50, -100, // moveto
    4, 50, -100,  // lineto
    4, 100, -50,
    4, 0, 0,
    4, 100, 50,
    4, 50, 100,
    4, -50, 100,
    4, -100, 50,
    4, -100, -50,
    0, // end
};

static vg_lite_path_t pacman_path = {
    {
     -100, -100,   // left, top
     100, 100      // right, bottom
    },
    VG_LITE_HIGH,  // quality
    VG_LITE_S8,    // -128 to 127 coordinate range
    { 0 },         // uploaded
    sizeof(pacman_path_data),
    pacman_path_data,
    1
};

int gpu_test_draw_pacman(int index, int x, int y, uint32_t rotate, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    vg_lite_translate(x, y, &matrix);

    vg_lite_scale(1.5, 1.5, &matrix);

    rotate = rotate % 360;
    vg_lite_rotate((float)rotate, &matrix);

    index = index % 100;
    if (index < 50) {
        pacman_path_data[8] = -50 + index;
        pacman_path_data[14] = 50 - index;
    } else {
        pacman_path_data[8] = -(index % 50);
        pacman_path_data[14] = index % 50;
    }

    CHECK_ERROR(vg_lite_draw(&vg_buf, &pacman_path, VG_LITE_FILL_EVEN_ODD,
                        &matrix, gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw pacman used %uus", FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_blit_icon(uint8_t *icon_data, int icon_w, int icon_h, int icon_format,
                        int target_x, int target_y, float scale)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t buf;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);
    vg_lite_translate(target_x, target_y, &matrix);
    vg_lite_scale(scale, scale, &matrix);

    memcpy(&buf, &vg_buf, sizeof(vg_lite_buffer_t));

    buf.format = (vg_lite_buffer_format_t)icon_format;
    buf.width = icon_w;
    buf.height = icon_h;
    buf.stride = icon_w * gpu_get_bpp(buf.format) / 8;
    buf.memory = icon_data;
    buf.address = ADDR_CPU_TO_DEV((uint32_t)icon_data);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&vg_buf, &buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("blit %dx%d icon %p->%p used %uus",
            icon_w, icon_h, icon_data, vg_buf.memory,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_icon(uint8_t *icon_data, int icon_w, int icon_h, int icon_format,
                        int target_x, int target_y, float scale)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix0, matrix1;
    vg_lite_buffer_t buf;
    int32_t path_data[] = {
        2, -1, 0, //move to
        4, 200, 0,  //line to
        4, 200, 199,   //line to
        4, -1, 199,  //line to
        0,
    };
    vg_lite_path_t path = {
        {0, 0, 200, 200},
        VG_LITE_HIGH,
        VG_LITE_S32,
        {0},
        sizeof(path_data),
        path_data,
        1};
    float sw, sh;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix0);
    vg_lite_identity(&matrix1);

    sw = (float)icon_w * scale;
    sh = (float)icon_h * scale;

    vg_lite_translate(target_x, target_y, &matrix0);
    vg_lite_translate(target_x, target_y, &matrix1);

    vg_lite_scale(sw/200.0f, sh/200.0f, &matrix0);
    vg_lite_scale(scale, scale, &matrix1);

    memset(&buf, 0, sizeof(vg_lite_buffer_t));

    buf.format = (vg_lite_buffer_format_t)icon_format;
    buf.width = icon_w;
    buf.height = icon_h;
    buf.stride = icon_w * gpu_get_bpp(icon_format) / 8;
    buf.memory = icon_data;
    buf.address = ADDR_CPU_TO_DEV((uint32_t)icon_data);

    CHECK_ERROR(vg_lite_draw_pattern(&vg_buf, &path, VG_LITE_FILL_EVEN_ODD,
                        &matrix0, &buf, &matrix1, gpu_blend,
                        VG_LITE_PATTERN_COLOR, 0, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw_pattern %dx%d icon %p->%p used %uus",
            icon_w, icon_h, icon_data, vg_buf.memory,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_blit_to(void *dst)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t dst_buf;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    memcpy(&dst_buf, &vg_buf, sizeof(vg_lite_buffer_t));
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&dst_buf, &vg_buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("blit %p->%p used %uus", vg_buf.memory, dst,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_blit_decomp(void *dst)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t dst_buf;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    memcpy(&dst_buf, &vg_buf, sizeof(vg_lite_buffer_t));
    dst_buf.compress_mode = VG_LITE_DEC_DISABLE;
    dst_buf.tiled = VG_LITE_LINEAR;
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    CHECK_ERROR(vg_lite_blit(&dst_buf, &vg_buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("Decompress %p->%p used %uus", vg_buf.memory, dst,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static int circle_coords_calc(float center_x, float center_y, float radius, float angle,
                         float *out_x, float *out_y)
{
    float x, y;

    x = center_x - radius * cosf(angle * PI / 180.0f);
    y = center_y - radius * sinf(angle * PI / 180.0f);

    if (out_x)
        *out_x = x;
    if (out_y)
        *out_y = y;
    return 0;
}

static void correct_rotate_position(float *x, float *y, float w, float h, float angle)
{
    float center_x = *x + w / 2.0f;
    float center_y = *y + h / 2.0f;
    float radius = sqrtf(w * w + h * h) / 2.0f;
    circle_coords_calc(center_x, center_y, radius, 45.0+angle, x, y);
}

int gpu_test_blit(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  float scale, int rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t src_buf;
    vg_lite_buffer_t dst_buf;
    float sw, sh;
    float tx, ty;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    sw = (float)src_width * scale;
    sh = (float)src_height * scale;

    tx = ((float)dst_width - sw) / 2.0f;
    ty = ((float)dst_height - sh) / 2.0f;

    if (rotate > 0)
        correct_rotate_position(&tx, &ty, sw, sh, rotate);

    vg_lite_translate(tx, ty, &matrix);

    vg_lite_scale(scale, scale, &matrix);

    if (rotate > 0)
        vg_lite_rotate((float)rotate, &matrix);

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));

    src_buf.format = (vg_lite_buffer_format_t)src_format;
    src_buf.width = src_width;
    src_buf.height = src_height;
    src_buf.stride = src_width * gpu_get_bpp(src_format) / 8;
    src_buf.memory = src;
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)src);

    memset(&dst_buf, 0, sizeof(vg_lite_buffer_t));

    dst_buf.format = (vg_lite_buffer_format_t)dst_format;
    dst_buf.width = dst_width;
    dst_buf.height = dst_height;
    dst_buf.stride = dst_width * gpu_get_bpp(dst_format) / 8;
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&dst_buf, &src_buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("blit, scale %d%%, rotate %d, [%p,%d]->[%p,%d] used %uus",
            (uint32_t)(scale*100), rotate,
            src, src_format, dst, dst_format,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_blit_rect(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  uint32_t *rect, float scale, int rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t src_buf;
    vg_lite_buffer_t dst_buf;
    vg_lite_rectangle_t r = {0, 0, 10, 10};
    float tx = 0.0f;
    float ty = 0.0f;

    CHECK_GPU_INIT;

    vg_lite_identity(&matrix);

    tx = (dst_width - rect[2]) / 2.0f;
    ty = (dst_height - rect[3]) / 2.0f;

    if (rotate > 0)
        correct_rotate_position(&tx, &ty, rect[2], rect[3], rotate);

    vg_lite_translate(tx, ty, &matrix);

    vg_lite_scale(scale, scale, &matrix);

    if (rotate > 0)
        vg_lite_rotate((float)rotate, &matrix);

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));

    src_buf.format = (vg_lite_buffer_format_t)src_format;
    src_buf.width = src_width;
    src_buf.height = src_height;
    src_buf.stride = src_width * gpu_get_bpp(src_format) / 8;
    src_buf.memory = src;
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)src);

    memset(&dst_buf, 0, sizeof(vg_lite_buffer_t));

    dst_buf.format = (vg_lite_buffer_format_t)dst_format;
    dst_buf.width = dst_width;
    dst_buf.height = dst_height;
    dst_buf.stride = dst_width * gpu_get_bpp(dst_format) / 8;
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    if (rect) {
        r.x = rect[0];
        r.y = rect[1];
        r.width = rect[2];
        r.height = rect[3];
    }

    CHECK_ERROR(vg_lite_blit_rect(&dst_buf, &src_buf, &r, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("blit with rect[%d, %d, %d, %d] %p->%p used %uus",
            rect[1], rect[1], rect[2], rect[3],
            src, dst, FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}


int gpu_test_draw_pattern_rect(void *src, int src_width, int src_height, int src_format,
                  void *dst, int dst_width, int dst_height, int dst_format,
                  float scale, int rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix0, matrix1;
    vg_lite_buffer_t src_buf;
    vg_lite_buffer_t dst_buf;
    int8_t rect_path_data[] = {
        VLC_OP_MOVE, -50, -50,
        VLC_OP_LINE, 50, -50,
        VLC_OP_LINE, 50, 50,
        VLC_OP_LINE, -50, 50,
        VLC_OP_LINE, -50, -50,
        VLC_OP_END,
    };
    vg_lite_path_t path = {
        { -50, -50, 50, 50 },
        VG_LITE_HIGH,
        VG_LITE_S8,
        { 0 },
        sizeof(rect_path_data),
        rect_path_data,
        1,
    };
    float tx, ty;

    CHECK_GPU_INIT;

    /* rect path matrix */
    tx = (float)dst_width / 2.0f;
    ty = (float)dst_height / 2.0f;
    vg_lite_identity(&matrix0);
    vg_lite_translate(tx, ty, &matrix0);
    vg_lite_scale(scale, scale, &matrix0);
    vg_lite_rotate((float)rotate, &matrix0);

    /* source buffer matrix */
    tx = (float)(dst_width - src_width) / 2.0f;
    ty = (float)(dst_height - src_height) / 2.0f;
    vg_lite_identity(&matrix1);
    vg_lite_translate(tx, ty, &matrix1);

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));

    src_buf.format = (vg_lite_buffer_format_t)src_format;
    src_buf.width = src_width;
    src_buf.height = src_height;
    src_buf.stride = src_width * gpu_get_bpp(src_format) / 8;
    src_buf.memory = src;
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)src);

    memset(&dst_buf, 0, sizeof(vg_lite_buffer_t));

    dst_buf.format = (vg_lite_buffer_format_t)dst_format;
    dst_buf.width = dst_width;
    dst_buf.height = dst_height;
    dst_buf.stride = dst_width * gpu_get_bpp(dst_format) / 8;
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    CHECK_ERROR(vg_lite_draw_pattern(&dst_buf, &path, VG_LITE_FILL_EVEN_ODD,
                        &matrix0, &src_buf, &matrix1, gpu_blend,
                        VG_LITE_PATTERN_COLOR, 0, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw pattern rect %p->%p used %uus",
            src, dst, FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_pattern_circle(void *src, int src_width, int src_height, int src_format,
                      void *dst, int dst_width, int dst_height, int dst_format, float scale)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix0, matrix1;
    vg_lite_buffer_t src_buf;
    vg_lite_buffer_t dst_buf;
    vg_lite_path_t path;
    float tx, ty;

    CHECK_GPU_INIT;

    gpu_test_init_arc_circle_path(&path, 50, 0, 360);

    /* circle path matrix */
    vg_lite_identity(&matrix0);
    vg_lite_translate((float)dst_width/2.0f, (float)dst_height/2.0f, &matrix0);
    vg_lite_scale(scale, scale, &matrix0);

    /* source buffer matrix */
    tx = (float)(dst_width - src_width) / 2.0f;
    ty = (float)(dst_height - src_height) / 2.0f;
    vg_lite_identity(&matrix1);
    vg_lite_translate(tx, ty, &matrix1);

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));

    src_buf.format = (vg_lite_buffer_format_t)src_format;
    src_buf.width = src_width;
    src_buf.height = src_height;
    src_buf.stride = src_width * gpu_get_bpp(src_format) / 8;
    src_buf.memory = src;
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)src);

    memset(&dst_buf, 0, sizeof(vg_lite_buffer_t));

    dst_buf.format = (vg_lite_buffer_format_t)dst_format;
    dst_buf.width = dst_width;
    dst_buf.height = dst_height;
    dst_buf.stride = dst_width * gpu_get_bpp(dst_format) / 8;
    dst_buf.memory = dst;
    dst_buf.address = ADDR_CPU_TO_DEV((uint32_t)dst);

    CHECK_ERROR(vg_lite_draw_pattern(&dst_buf, &path, VG_LITE_FILL_EVEN_ODD,
                        &matrix0, &src_buf, &matrix1, gpu_blend,
                        VG_LITE_PATTERN_COLOR, 0, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_path(&path);
    GPU_LOG("draw pattern circle %p->%p used %uus",
            src, dst, FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_linear_gradient(int x, int y, int w, int h, uint32_t rotate,
                           uint32_t color1, uint32_t color2)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_linear_gradient_t grad;
    uint32_t colors[] = {color1, color2};
    uint32_t stops[] = {0, w};
    vg_lite_matrix_t matrix;
    vg_lite_matrix_t *grad_matrix;
    float tx = 0.0f;
    float ty = 0.0f;
    int32_t path_data[] = {
        VLC_OP_MOVE, 0, 0,
        VLC_OP_LINE, w, 0,
        VLC_OP_LINE, w, h,
        VLC_OP_LINE, 0, h,
        VLC_OP_LINE, 0, 0,
        VLC_OP_END,
    };
    vg_lite_path_t path = {
        { 0, 0, w, h },
        VG_LITE_HIGH,
        VG_LITE_S32,
        { 0 },
        sizeof(path_data),
        path_data,
        1,
    };

    CHECK_GPU_INIT;

    tx = (vg_buf.width - w) / 2.0f;
    ty = (vg_buf.height - h) / 2.0f;

    if (rotate)
        correct_rotate_position(&tx, &ty, w, h, rotate);

    memset(&grad, 0, sizeof(grad));
    CHECK_ERROR(vg_lite_init_grad(&grad));

    vg_lite_set_grad(&grad, sizeof(colors)/sizeof(uint32_t), colors, stops);
    vg_lite_update_grad(&grad);

    vg_lite_identity(&matrix);
    vg_lite_translate(tx, ty, &matrix);

    rotate = rotate % 360;
    vg_lite_rotate((float)rotate, &matrix);

    grad_matrix = vg_lite_get_grad_matrix(&grad);
    vg_lite_identity(grad_matrix);
    vg_lite_translate(tx, ty, grad_matrix);
    vg_lite_rotate((float)rotate, grad_matrix);

    CHECK_ERROR(vg_lite_draw_gradient(&vg_buf, &path, VG_LITE_FILL_EVEN_ODD,
                                      &matrix, &grad, gpu_blend));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_grad(&grad);

    GPU_LOG("draw linear gradient rect [%dx%d, rotate %d, 0x%08x, 0x%08x] used %uus",
            w, h, rotate, color1, color2,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static vg_lite_radial_gradient_t radial_grad;
static vg_lite_radial_gradient_parameter_t radial_grad_param;
static vg_lite_color_ramp_t radial_grad_ramps[3];

int gpu_test_draw_radial_gradient(int x, int y, int w, int h, uint32_t rotate,
                           uint32_t color1, uint32_t color2)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_radial_gradient_t *grad = &radial_grad;
    vg_lite_matrix_t matrix;
    vg_lite_matrix_t *grad_matrix;
    float tx = 0.0f;
    float ty = 0.0f;
    int32_t path_data[] = {
        VLC_OP_MOVE, 0, 0,
        VLC_OP_LINE, w, 0,
        VLC_OP_LINE, w, h,
        VLC_OP_LINE, 0, h,
        VLC_OP_LINE, 0, 0,
        VLC_OP_END,
    };
    vg_lite_path_t path = {
        { 0, 0, w, h },
        VG_LITE_HIGH,
        VG_LITE_S32,
        { 0 },
        sizeof(path_data),
        path_data,
        1,
    };

    CHECK_GPU_INIT;

    if(!vg_lite_query_feature(gcFEATURE_BIT_VG_RADIAL_GRADIENT)) {
        GPU_LOG("radial gradient is not supported!");
        return VG_LITE_NOT_SUPPORT;
    }

    radial_grad_param.cx = w / 2;
    radial_grad_param.cy = h / 2;
    radial_grad_param.r = w / 2;
    radial_grad_param.fx = w / 2 - 40;
    radial_grad_param.fy = h / 2 - 40;

    radial_grad_ramps[0].stop = 0.0f;
    radial_grad_ramps[0].red = ((color1 >> 0) & 0xff) / 255.0f;
    radial_grad_ramps[0].green = ((color1 >> 8) & 0xff) / 255.0f;
    radial_grad_ramps[0].blue = ((color1 >> 16) & 0xff) / 255.0f;
    radial_grad_ramps[0].alpha = ((color1 >> 24) & 0xff) / 255.0f;

    radial_grad_ramps[1].stop = 0.5f;
    radial_grad_ramps[1].red = ((color2 >> 0) & 0xff) / 255.0f;
    radial_grad_ramps[1].green = ((color2 >> 8) & 0xff) / 255.0f;
    radial_grad_ramps[1].blue = ((color2 >> 16) & 0xff) / 255.0f;
    radial_grad_ramps[1].alpha = ((color2 >> 24) & 0xff) / 255.0f;

    radial_grad_ramps[2].stop = 1.0f;
    radial_grad_ramps[2].red = ((color1 >> 0) & 0xff) / 255.0f;
    radial_grad_ramps[2].green = ((color1 >> 8) & 0xff) / 255.0f;
    radial_grad_ramps[2].blue = ((color1 >> 16) & 0xff) / 255.0f;
    radial_grad_ramps[2].alpha = ((color1 >> 24) & 0xff) / 255.0f;

    tx = (vg_buf.width - w) / 2.0f;
    ty = (vg_buf.height - h) / 2.0f;

    if (rotate)
        correct_rotate_position(&tx, &ty, w, h, rotate);

    memset(grad, 0, sizeof(radial_grad));
    CHECK_ERROR(vg_lite_set_radial_grad(grad, (sizeof(radial_grad_ramps) / sizeof(radial_grad_ramps[0])),
                    radial_grad_ramps, radial_grad_param, VG_LITE_GRADIENT_SPREAD_FILL, 1));
    CHECK_ERROR(vg_lite_update_radial_grad(grad));

    vg_lite_identity(&matrix);
    vg_lite_translate(tx, ty, &matrix);

    rotate = rotate % 360;
    vg_lite_rotate((float)rotate, &matrix);

    grad_matrix = vg_lite_get_radial_grad_matrix(grad);
    vg_lite_identity(grad_matrix);
    vg_lite_translate(tx, ty, grad_matrix);
    vg_lite_rotate((float)rotate, grad_matrix);

    CHECK_ERROR(vg_lite_draw_radial_gradient(&vg_buf, &path, VG_LITE_FILL_EVEN_ODD,
                                      &matrix, grad, 0, gpu_blend, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    vg_lite_clear_radial_grad(grad);

    GPU_LOG("draw radial gradient rect [%dx%d, rotate %d, 0x%08x, 0x%08x] used %uus",
            w, h, rotate, color1, color2,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

static uint32_t index8_colors[256];
int gpu_test_draw_index8(uint8_t *img_data, int img_w, int img_h, uint32_t *color_table,
                    int color_count, float scale, uint32_t rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t src_buf;
    float sw, sh;
    float tx, ty;

    CHECK_GPU_INIT;

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));
    src_buf.width = img_w;
    src_buf.height = img_h;
    src_buf.format = VG_LITE_INDEX_8;
    src_buf.stride = img_w;
    src_buf.memory = (void *)img_data;
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)img_data);

    memset(index8_colors, 0, sizeof(index8_colors));
    memcpy(index8_colors, color_table, color_count*sizeof(uint32_t));

    sw = (float)img_w * scale;
    sh = (float)img_h * scale;

    tx = ((float)gpu_width - sw) / 2.0f;
    ty = ((float)gpu_height - sh) / 2.0f;

    if (rotate > 0)
        correct_rotate_position(&tx, &ty, sw, sh, rotate);

    vg_lite_identity(&matrix);
    vg_lite_translate(tx, ty, &matrix);
    vg_lite_scale(scale, scale, &matrix);

    if (rotate > 0)
        vg_lite_rotate((float)rotate, &matrix);

    CHECK_ERROR(vg_lite_set_CLUT(2, index8_colors));
    CHECK_ERROR(vg_lite_set_CLUT(4, index8_colors));
    CHECK_ERROR(vg_lite_set_CLUT(16, index8_colors));
    CHECK_ERROR(vg_lite_set_CLUT(256, index8_colors));

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&vg_buf, &src_buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw index8 %p->%p used %uus", src_buf.memory, vg_buf.memory,
                        FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

#define ETC2_PKM_HEADER_TOTAL_SIZE          16
#define ETC2_PKM_HEADER_MAGIC_OFFS          0
#define ETC2_PKM_HEADER_FORMAT_OFFS         6
#define ETC2_PKM_HEADER_ENC_WIDTH_OFFS      8
#define ETC2_PKM_HEADER_ENC_HEIGHT_OFFS     10
#define ETC2_PKM_HEADER_WIDTH_OFFS          12
#define ETC2_PKM_HEADER_HEIGHT_OFFS         14

static uint16_t etc2_pkm_get_width(uint8_t *pkm_hdr)
{
    uint16_t w = 0;
    uint8_t *p = pkm_hdr + ETC2_PKM_HEADER_WIDTH_OFFS;
    w |= *p << 8;
    w |= *(p+1);
    return w;
}

static uint16_t etc2_pkm_get_height(uint8_t *pkm_hdr)
{
    uint16_t h = 0;
    uint8_t *p = pkm_hdr + ETC2_PKM_HEADER_HEIGHT_OFFS;
    h |= *p << 8;
    h |= *(p+1);
    return h;
}

int gpu_test_draw_etc2pkm(uint8_t *pkm_data, float scale, uint32_t rotate)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t src_buf;
    float sw, sh;
    float tx, ty;

    CHECK_GPU_INIT;

    if (!vg_lite_query_feature(gcFEATURE_BIT_VG_RGBA8_ETC2_EAC)) {
        GPU_LOG("ETC2 is not supported!");
        return VG_LITE_NOT_SUPPORT;
    }

    memset(&src_buf, 0, sizeof(vg_lite_buffer_t));
    src_buf.width = etc2_pkm_get_width(pkm_data);
    src_buf.height = etc2_pkm_get_height(pkm_data);
    src_buf.stride = src_buf.width;
    src_buf.format = VG_LITE_RGBA8888_ETC2_EAC;
    src_buf.tiled = VG_LITE_TILED;
    src_buf.memory = (void *)(pkm_data + ETC2_PKM_HEADER_TOTAL_SIZE);
    src_buf.address = ADDR_CPU_TO_DEV((uint32_t)src_buf.memory);

    sw = (float)src_buf.width * scale;
    sh = (float)src_buf.height * scale;

    tx = ((float)gpu_width - sw) / 2.0f;
    ty = ((float)gpu_height - sh) / 2.0f;

    if (rotate > 0)
        correct_rotate_position(&tx, &ty, sw, sh, rotate);

    vg_lite_identity(&matrix);
    vg_lite_translate(tx, ty, &matrix);
    vg_lite_scale(scale, scale, &matrix);

    if (rotate > 0)
        vg_lite_rotate((float)rotate, &matrix);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&vg_buf, &src_buf, &matrix, gpu_blend, 0, gpu_filter));
    CHECK_ERROR(vg_lite_finish());

    GPU_LOG("draw etc2 pkm %p->%p used %uus", src_buf.memory, vg_buf.memory,
                        FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}


#include "test_font.h"

int gpu_test_draw_text_xian(int x, int y, float scale, int rotate, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_path_t path;

    scale = scale * 0.01f;
    rotate += 180;

    memset(&path, 0, sizeof(path));
    vg_lite_init_path(&path, VG_LITE_S16, VG_LITE_MEDIUM, sizeof(font_xian_path_data),
                (void *)font_xian_path_data, -300, -300, 10000, 10000);

    vg_lite_identity(&matrix);
    vg_lite_translate(x, y, &matrix);
    vg_lite_scale(scale, scale, &matrix);
    vg_lite_rotate(rotate, &matrix);

    CHECK_ERROR(vg_lite_draw(&vg_buf, &path, VG_LITE_FILL_EVEN_ODD, &matrix,
                    gpu_blend, color));
    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw text, scale %u%%, rotate %d, used %uus",
            (uint32_t)(scale * 10000.0f), rotate-180,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_a4_img(uint8_t *a4_data, int img_w, int img_h,
                        int x, int y, float scale, int rotate, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t buf;

    memset(&buf, 0, sizeof(buf));
    buf.width = img_w;
    buf.height = img_h;
    buf.stride = img_w/2;
    buf.format = VG_LITE_A4;
    buf.image_mode = VG_LITE_MULTIPLY_IMAGE_MODE;
    buf.transparency_mode = VG_LITE_IMAGE_TRANSPARENT;
    buf.memory = (void *)a4_data;
    buf.address = ADDR_CPU_TO_DEV((uint32_t)buf.memory);

    vg_lite_identity(&matrix);
    vg_lite_translate(x, y, &matrix);
    vg_lite_scale(scale, scale, &matrix);
    vg_lite_rotate(rotate, &matrix);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&vg_buf, &buf, &matrix, gpu_blend, color, VG_LITE_FILTER_BI_LINEAR));
    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw a4 image, scale %u%%, rotate %d, used %uus",
            (uint32_t)(scale*100.0f), rotate,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}

int gpu_test_draw_a8_img(uint8_t *a8_data, int img_w, int img_h,
                         int x, int y, float scale, int rotate, uint32_t color)
{
    uint32_t start = hal_fast_sys_timer_get();
    vg_lite_error_t error = VG_LITE_SUCCESS;
    vg_lite_matrix_t matrix;
    vg_lite_buffer_t buf;

    memset(&buf, 0, sizeof(buf));
    buf.width = img_w;
    buf.height = img_h;
    buf.stride = img_w;
    buf.format = VG_LITE_A8;
    buf.image_mode = VG_LITE_MULTIPLY_IMAGE_MODE;
    buf.transparency_mode = VG_LITE_IMAGE_TRANSPARENT;
    buf.memory = (void *)a8_data;
    buf.address = ADDR_CPU_TO_DEV((uint32_t)buf.memory);

    vg_lite_identity(&matrix);
    vg_lite_translate(x, y, &matrix);
    vg_lite_scale(scale, scale, &matrix);
    vg_lite_rotate(rotate, &matrix);

    if (gpu_filter == VG_LITE_FILTER_GAUSSIAN)
        vg_lite_gaussian_filter(gpu_gaussian_vals[0], gpu_gaussian_vals[1], gpu_gaussian_vals[2]);

    CHECK_ERROR(vg_lite_blit(&vg_buf, &buf, &matrix, gpu_blend, color, VG_LITE_FILTER_BI_LINEAR));
    CHECK_ERROR(vg_lite_finish());
    GPU_LOG("draw a8 image, scale %u%%, rotate %d, used %uus",
            (uint32_t)(scale*100.0f), rotate,
            FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    return error;
}


#endif
