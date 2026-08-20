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

#if defined(DISPLAY_TEST_LIB) && defined(RTOS)

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "cmsis_os.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "hal_cache.h"
#include "hal_dsi.h"
#include "hal_lcdc_qspi.h"
#include "lcdc.h"
#include "graphic_conf.h"

#include "display_test.h"

#ifdef CONFIG_LCDC_QSPI
#define lcd_send_cmd_data   hal_lcdc_qspi_send_command_data
#define lcd_send_cmd        hal_lcdc_qspi_send_command
#define lcd_read_cmd_data   hal_lcdc_qspi_read_command
#endif /* CONFIG_LCDC_QSPI */

#ifdef CONFIG_LCDC_DSI
#ifdef CONFIG_LCDC_USE_DSI1
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_1;
#else
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_0;
#endif
#define lcd_send_cmd_data(...)   hal_dsi_send_cmd_data(dsi_id, ##__VA_ARGS__)
#define lcd_send_cmd(...)        hal_dsi_send_cmd(dsi_id, ##__VA_ARGS__)
#define lcd_read_cmd_data(...)   hal_dsi_read_cmd(dsi_id, ##__VA_ARGS__)
#endif /* CONFIG_LCDC_DSI */

#define FB_WIDTH            BOARD_LCDC_WIDTH
#define FB_HEIGHT           BOARD_LCDC_HEIGHT
#define FB_BPP              CONFIG_LCDC_FB_BPP
#define FB_STRIDE           (FB_WIDTH * FB_BPP/8)
#define FB_SIZE             (FB_STRIDE * FB_HEIGHT)

#ifdef CONFIG_FB_STATIC_BUFFER
#define FB_LOC __attribute__((section(".framebuffer")))
#else
#define FB_LOC PSRAM_BSS_LOC
#endif

static FB_LOC uint8_t framebuffer0[FB_SIZE] ALIGNED(64);

static uint32_t frame_count = 0; /* frame counter */
static uint32_t frame_start_time = 0;
static osSemaphoreId_t frame_done_sem = NULL;

extern int board_lcd_initialize(void);
extern void board_lcd_uninitialize(void);

void fb_test_exit(void)
{
    board_lcd_uninitialize();

    lcdcuninitialize();

    DISP_LOG("FB Test exit!");
}

static void fb_flush_done(int error)
{
    if (frame_done_sem)
        osSemaphoreRelease(frame_done_sem);

    if (error) {
        DISP_ERR("frmae %d xfer failed, ERROR %d!", frame_count, error);
        return;
    }

    DISP_LOG("frame %d xfer done, used %ums", frame_count++,
                TICKS_TO_MS(hal_sys_timer_get()-frame_start_time));
}

int fb_test_init(void)
{
    if (!frame_done_sem)
        frame_done_sem = osSemaphoreNew(1, 1, NULL);

    board_lcd_initialize();

    lcdc_initialize(framebuffer0, FB_SIZE);

    lcdc_irq_callback_register(fb_flush_done);

    memset(framebuffer0, 0, FB_SIZE);
    DISP_LOG("FB Test init OKAY!");
    return 0;
}

int fb_test_wait_sync(void)
{
    if (frame_done_sem)
        return osSemaphoreAcquire(frame_done_sem, 100);
    return 0;
}

int fb_test_update(void)
{
    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);

    DISP_LOG("frame %d xfer start", frame_count);
    frame_start_time = hal_sys_timer_get();

    return lcdc_update_area(NULL, (const uint32_t *)ADDR_CPU_TO_DEV((uint32_t)framebuffer0));
}

int fb_test_get_width(void)
{
    return FB_WIDTH;
}

int fb_test_get_height(void)
{
    return FB_HEIGHT;
}

int fb_test_get_bpp(void)
{
    return FB_BPP;
}

void *fb_test_get_fbmem(void)
{
    return (void *)framebuffer0;
}

int fb_test_get_fblen(void)
{
    return FB_SIZE;
}

#define LCD_SLEEP_OUT 0x11
#define LCD_DISPLAY_ON 0x29
#define LCD_SLEEP_IN 0x10
#define LCD_DISPLAY_OFF 0x28

void fb_test_display_off(void)
{
    hal_sys_timer_delay_us(50000);
    lcdc_exit_lowpower();
    lcd_send_cmd(LCD_DISPLAY_OFF);
    hal_sys_timer_delay_us(5000);
    lcd_send_cmd(LCD_SLEEP_IN);
    hal_sys_timer_delay_us(5000);
    lcdc_enter_lowpower();
    hal_sys_timer_delay_us(50000);
}

void fb_test_display_on(void)
{
    hal_sys_timer_delay_us(50000);
    lcdc_exit_lowpower();
    lcd_send_cmd(LCD_SLEEP_OUT);
    hal_sys_timer_delay_us(5000);
    lcd_send_cmd(LCD_DISPLAY_ON);
    hal_sys_timer_delay_us(5000);
    lcdc_enter_lowpower();
    hal_sys_timer_delay_us(50000);
}

#endif
