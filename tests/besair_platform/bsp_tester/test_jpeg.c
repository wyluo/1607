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

#ifdef TEST_JPEG

#include <stdio.h>
#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_cache.h"
#include "hal_location.h"
#include "jpegutils.h"

#include "display_test.h"

#define LCDC_INFO(...)  TR_INFO( TR_MOD(TEST), "//"  __VA_ARGS__)

#define TEST_WIDTH      464
#define TEST_HEIGHT     454

static int test_width = TEST_WIDTH;
static int test_height = TEST_HEIGHT;
static int test_format = VG_LITE_RGBA8888;

static char frame_buf0[TEST_WIDTH * TEST_HEIGHT * 4] ALIGNED(64) PSRAM_NC_BSS_LOC;
static char frame_buf1[TEST_WIDTH * TEST_HEIGHT * 4] ALIGNED(64) PSRAM_NC_BSS_LOC;

static PSRAM_DATA_LOC uint8_t mjpeg_data[] = {
#include "jpegdec/mjpeg_yuv422_320x240.txt"
};
static uint32_t mjpeg_size = sizeof(mjpeg_data);

static ALIGNED(64) PSRAM_BSS_LOC uint8_t ecs_buf[320 * 240];
static ALIGNED(64) PSRAM_BSS_LOC uint8_t pix_buf[320 * 240 * 2];

static int mjpeg_find_frame(uint8_t *mjpeg_data, int mjpeg_size,
                            uint8_t **frame, uint32_t *frame_size)
{
    uint8_t *p = mjpeg_data;

    *frame = NULL;
    *frame_size = 0;

    while (p < (mjpeg_data + mjpeg_size)) {
        if (!(p[0] == 0xff && p[1] > 0 && p[1] < 0xff)) {
            p++;
            continue;
        }

        int m = p[1];
        int len = (p[2] << 8 | p[3]);

        if (m >= 0xc0 && m <= 0xcf) {
            p += len + 2;
        } else if (m >= 0xd0 && m <= 0xd7) {
            p += 2;
        } else if (m == 0xd8) {
            *frame = &p[0];
            p += 2;
        } else if (m == 0xd9) {
            p += 2;
            *frame_size = p - *frame;
            break;
        } else if (m == 0xda) {
            p += len + 2;
            while (p < (mjpeg_data + mjpeg_size)) {
                if (p[0] == 0xff) {
                    if (p[1] != 0x00 && ((p[1] & 0xf8) != 0xd0))
                        break;
                    else
                        p += 2;
                } else {
                    p++;
                }
            }
        } else if (m == 0xdb) {
            p += len + 2;
        } else if (m == 0xdd) {
            p += 6;
        } else if (m >= 0xe0 && m <= 0xff) {
            p += len + 2;
        } else {
            p += 2;
        }
    }

    if (*frame == NULL || *frame_size == 0)
        return -1;
    return 0;
}

POSSIBLY_UNUSED
static void test_draw_jpeg(void)
{
    void *buf = frame_buf0;
    uint32_t frame_start, frame_ms;
    uint32_t frames = 0;
    uint32_t start;
    uint8_t *data_p = mjpeg_data;
    uint32_t data_sz = mjpeg_size;
    struct jpeg_handle_t handle;

    memset(&handle, 0, sizeof(handle));

    handle.ecs_buf = ecs_buf;
    handle.ecs_bufsz = sizeof(ecs_buf);
    handle.pix_data = pix_buf;
    handle.pix_fmt = PIX_YUV422_YUYV;

    lcdc_test_buffer_set(0, buf);

    while (1) {
        uint8_t *jpeg_data;
        uint32_t jpeg_size;

        LCDC_INFO("----------------------------------------------------------------------");
        LCDC_INFO("#### Frame %u start.", frames);
        frame_start = hal_fast_sys_timer_get();

        lcdc_test_frame_xfer();

        if (mjpeg_find_frame(data_p, data_sz, &jpeg_data, &jpeg_size)) {
            data_p = mjpeg_data;
            data_sz = mjpeg_size;
            if (mjpeg_find_frame(data_p, data_sz, &jpeg_data, &jpeg_size))
                ASSERT(0, "Can't find jpeg picture from mjpeg data!");
        }

        data_p = jpeg_data + jpeg_size;
        data_sz = mjpeg_size - (data_p - mjpeg_data);
        LCDC_INFO("#### Find jpeg picture: offset %8u, size %8u", jpeg_data - mjpeg_data, jpeg_size);

        if (frames % 2 == 0)
            buf = frame_buf1;
        else
            buf = frame_buf0;

        LCDC_INFO("#### Frame %u jpeg decode start.", frames+1);
        start = hal_fast_sys_timer_get();

        handle.jpeg_size = jpeg_size;
        handle.jpeg_data = jpeg_data;

        if (jpeg_decode(&handle))
            ASSERT(0, "Failed to decode JPEG file.");

        LCDC_INFO("#### Frame %u jpeg decode done, %uus.", frames+1,
                    FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));

        LCDC_INFO("#### Frame %u gpu drawing start.", frames+1);
        start = hal_fast_sys_timer_get();

        gpu_test_set_buf(buf);
        gpu_test_fill_color(0);
        gpu_test_blit(handle.pix_data, handle.width, handle.height, VG_LITE_YUYV,
                      buf, test_width, test_height, test_format, 2.0f, 0);

        LCDC_INFO("#### Frame %u gpu drawing done, %uus.", frames+1,
                    FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));

        lcdc_test_frame_wait_done();

        LCDC_INFO("#### Frame %u ready for xfer, buffer %p", frames+1, buf);
        lcdc_test_buffer_set(0, buf);

        frame_ms = FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - frame_start);
        LCDC_INFO("#### Frame %u used %dms, dynamic fps %u",
                    frames, frame_ms, 1000/frame_ms);
        frames++;
        hal_sys_timer_delay(MS_TO_TICKS(100));
    }
}

void test_jpeg(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    LCDC_INFO("CPU freq: %uM", hal_sys_timer_calc_cpu_freq(5, 1)/1000/1000);

    lcdc_test_init();
    lcdc_test_layer_init(0, frame_buf0);
    lcdc_test_start();

    test_width = lcdc_test_get_width();
    test_height = lcdc_test_get_height();

    if (lcdc_test_get_bpp() == 16)
        test_format = VG_LITE_RGB565;
    else
        test_format = VG_LITE_RGBA8888;

    gpu_test_open(test_width, test_height, test_format, NULL);
    gpu_test_set_filter(VG_LITE_FILTER_LINEAR);

    jpeg_init();

    test_draw_jpeg();

    jpeg_exit();

    gpu_test_close();

    lcdc_test_stop();
    lcdc_test_exit();
}

#endif
