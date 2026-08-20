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

#include <stdio.h>
#include <string.h>
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_psc.h"
#include "hal_cmu.h"
#include "hal_dma2d.h"
#include "hal_location.h"

#include "display_test.h"

#ifdef RTOS
static osSemaphoreId_t dma2d_sem = NULL;
#else
static bool dma2d_working = false;
#endif

static int dma2d_test_isr(int irq, void *context, void *arg)
{
    uint32_t regval = hal_dma2d_get_irqstat();

    if (hal_dma2d_irq_is_framedone(regval)) {
        hal_dma2d_spu_framedone_irqstat_clr();
#ifdef RTOS
        if (dma2d_sem)
            osSemaphoreRelease(dma2d_sem);
#else
        dma2d_working = false;
#endif
    }

    hal_dma2d_error_irqstat_clr();
    return 0;
}

static void dma2d_irq_init(void)
{
    int irq = hal_dma2d_irqn();

#ifdef RTOS
    if (!dma2d_sem)
        dma2d_sem = osSemaphoreNew(1, 0, NULL);

    if (!dma2d_sem)
        return;
#endif

    NVIC_SetVector((IRQn_Type)irq, (uint32_t)dma2d_test_isr);
    NVIC_SetPriority((IRQn_Type)irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ((IRQn_Type)irq);
    NVIC_EnableIRQ((IRQn_Type)irq);
}

static void dma2d_irq_exit(void)
{
    int irq = hal_dma2d_irqn();

    NVIC_ClearPendingIRQ((IRQn_Type)irq);
    NVIC_DisableIRQ((IRQn_Type)irq);
}

static bool dma2d_inited = false;
void dma2d_test_init(void)
{
    if (dma2d_inited)
        return;

    hal_cmu_dma2d_clock_enable(200);
    hal_dma2d_tvlayer_clock_disable();

    dma2d_irq_init();

    dma2d_inited = true;

    DISP_LOG("DMA2D Test init OKAY!");
}

void dma2d_test_exit(void)
{
    if (!dma2d_inited)
        return;

    dma2d_inited = false;

    dma2d_irq_exit();

    hal_cmu_dma2d_clock_disable();

    DISP_LOG("DMA2D Test exit!");
}

static int dma2d_start_work(void)
{
    int ret = 0;
#ifndef RTOS
    uint32_t start = hal_fast_sys_timer_get();
    dma2d_working = true;
#endif

    hal_dma2d_pnlayer_clock_enable();
    hal_dma2d_axibus_arbiter_fastmode_enable();
    hal_dma2d_start();

#ifdef RTOS
    if (dma2d_sem) {
        ret = osSemaphoreAcquire(dma2d_sem, 200);
    } else
    {
        uint32_t start = hal_fast_sys_timer_get();

        /* wait for framedone */
        while (1) {
            uint32_t regval = hal_dma2d_get_irqstat();
            if (hal_dma2d_irq_is_framedone(regval)) {
                hal_dma2d_spu_framedone_irqstat_clr();
                break;
            }
            if (FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - start) >= 200) {
                hal_dma2d_error_irqstat_clr();
                ret = -1;
                break;
            }
            osDelay(1);
        }
    }
#else
    while (dma2d_working && FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - start) < 200)
        hal_sys_timer_delay_us(10);
    if (dma2d_working)
        return -1;
    dma2d_working = false;
#endif

    hal_dma2d_pnlayer_clock_disable();
    return ret;
}

/* 1600/1502x: DMA2D uses LCDC pixel clock, do NOT enter sleep
 *             in test, avoid to break LCDC working;
 * 1700: DMA2D use its own clock, it's safe to do sleep/wakeup;
 */
static void dma2d_test_sleep(void)
{
    hal_cmu_dma2d_sleep();
}

static void dma2d_test_wakeup(void)
{
    hal_cmu_dma2d_wakeup();
}

static bool is_dma2d_fast_mem(uint32_t address)
{
   if (((address & 0xFF000000) == PSRAM_BASE) || ((address & 0xFF000000) == PSRAM_NC_BASE))
       return false;
   return true;
}

int dma2d_test_fill_color(disp_buffer_t *buf, disp_area_t *area, uint32_t color)
{
    int ret = 0;
    int pitch = 0;
    int width = 0;
    int height = 0;
    uint32_t addr;
    uint8_t flayers = 0;
    uint8_t ssrclayers = 0;
    uint32_t start = hal_fast_sys_timer_get();

    if (!buf)
        return -1;
    if (!buf->data)
        return -1;

    pitch = buf->width * FMT2BPP(buf->format)/8;

    if (area) {
        if (area->x >= buf->width || area->y >= buf->height)
            return -1;

        if (area->x + area->w > buf->width)
            width = buf->width - area->x;
        else
            width = area->w;

        if (area->y + area->h > buf->height)
            height = buf->height - area->y;
        else
            height = area->h;

        addr = (uint32_t)buf->data + area->y * pitch + area->x * FMT2BPP(buf->format)/8;
    } else {
        width = buf->width;
        height = buf->height;
        addr = (uint32_t)buf->data;
    }

    if (is_dma2d_fast_mem(addr))
        flayers += 1;

    dma2d_test_wakeup();

    hal_dma2d_reset();
    hal_dma2d_lpfc_reset();
    hal_dma2d_irq_disable();
    hal_dma2d_error_irq_enable();

    /* Set layer enable */
    hal_dma2dl_enable(DMA2D_LAYER_LBACK, false);
    hal_dma2dl_enable(DMA2D_LAYER_LFORE, true);
    hal_dma2dl_enable(DMA2D_LAYER_LOUT, true);
    hal_dma2dl_enable(DMA2D_LAYER_SPU, true);

    hal_dma2d_lpfc(DMA2D_LAYER_LFORE, DMA2D_PFCCR_AM_CONST, 0xff, buf->format);
    hal_dma2d_lpfc(DMA2D_LAYER_LOUT, 0, 0, buf->format);

    /*Setup SWAP config */
    hal_dma2d_swap_path(0);
    hal_dma2d_swap_path_enable(true);

    /*Set Blending layers */
    hal_dma2d_lblend(DMA2D_LAYER_LFORE);

    /* Setup smart panel with filled color  */
    hal_dma2d_lcolor(DMA2D_LAYER_SPU, color);

    /* Set smart panel screen size  */
    hal_dma2d_lsize(DMA2D_LAYER_SPU, width, height);

    /*set layer dma start mem address */
    hal_dma2d_lstartaddr(DMA2D_LAYER_LFORE, addr);
    hal_dma2d_lstartaddr(DMA2D_LAYER_LOUT, addr);

    /*set layer image pitch */
    hal_dma2d_lpitch(DMA2D_LAYER_LFORE, pitch);
    hal_dma2d_lpitch(DMA2D_LAYER_LOUT, pitch);

    /*set layer image size */
    hal_dma2d_lsize(DMA2D_LAYER_LFORE, 4, 4);
    hal_dma2d_lsize(DMA2D_LAYER_LOUT, width, height);

    /*config interrupt */
    hal_dma2d_spu_framedone_irq_enable(true);
    hal_dma2d_disp_avsync_trigger_disable(true);
    hal_dma2d_disp_svsync_trigger_disable(true);

    /*setup smpn and write back path work mode */
    if (buf->format == FB_FMT_RGB16_565)
        hal_dma2d_smpn_mode_set(5);
    else
        hal_dma2d_smpn_mode_set(3);

    hal_dma2d_wdma_1fpt_set();
    hal_dma2d_ol_dmaburst_length_set(8);
    hal_dma2d_sl_dmaburst_maxlength_set();
    hal_dma2d_panelpath_dmatrans_trigger_enable(DMA2D_LAYER_LFORE, true);

    /*config  dispaly module */
    hal_dma2d_disp_mem_enable(true);
    hal_dma2d_vsync_porch_set(DMA2D_ACTION_TYPE_FILL, width, flayers,
                    (1 - flayers), ssrclayers);

    hal_dma2d_bgl_vhtotal_set(width + 2, height + 2);
    hal_dma2d_bgl_hporch_set(12, 10);
    hal_dma2d_bgl_vporch_set(10, 10);

    ret = dma2d_start_work();
    if (ret == 0) {
        DISP_LOG("DMA2D fill 0x%x to [0x%08x,%ux%ux%u], %uus",
                color, addr, width, height, FMT2BPP(buf->format),
                FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    } else {
        DISP_ERR("%s failed, IRQ TIMEOUT!", __func__);
    }

    dma2d_test_sleep();
    return ret;
}

int dma2d_test_blit(disp_buffer_t *src_buf, disp_area_t *src_area,
                    disp_buffer_t *dst_buf, disp_area_t *dst_area)
{
    int ret = 0;
    int src_pitch = 0;
    int dst_pitch = 0;
    int width = 0;
    int height = 0;
    uint32_t src_addr;
    uint32_t dst_addr;
    uint8_t flayers = 0;
    uint8_t ssrclayers = 0;
    uint32_t start = hal_fast_sys_timer_get();

    if (!src_buf || !dst_buf)
        return -1;

    src_pitch = src_buf->width * FMT2BPP(src_buf->format)/8;
    dst_pitch = dst_buf->width * FMT2BPP(dst_buf->format)/8;

    if (src_area) {
        if (src_area->x >= src_buf->width || src_area->y >= src_buf->height)
            return -1;

        if (src_area->x + src_area->w > src_buf->width)
            width = src_buf->width - src_area->x;
        else
            width = src_area->w;

        if (src_area->y + src_area->h > src_buf->height)
            height = src_buf->height - src_area->y;
        else
            height = src_area->h;

        src_addr = (uint32_t)src_buf->data + src_area->y * src_pitch
                    + src_area->x * FMT2BPP(src_buf->format)/8;
    } else {
        width = src_buf->width;
        height = src_buf->height;
        src_addr = (uint32_t)src_buf->data;
    }

    if (dst_area) {
        uint16_t dst_w, dst_h;

        if (dst_area->x >= dst_buf->width || dst_area->y >= dst_buf->height)
            return -1;

        if (dst_area->x + dst_area->w > dst_buf->width)
            dst_w = dst_buf->width - dst_area->x;
        else
            dst_w = dst_area->w;

        if (dst_area->y + dst_area->h > dst_buf->height)
            dst_h = dst_buf->height - dst_area->y;
        else
            dst_h = dst_area->h;

        if (dst_w < width)
            width = dst_w;
        if (dst_h < height)
            height = dst_h;

        dst_addr = (uint32_t)dst_buf->data + dst_area->y * dst_pitch
                    + dst_area->x * FMT2BPP(dst_buf->format)/8;
    } else {
        if (dst_buf->width < width)
            width = dst_buf->width;
        if (dst_buf->height < height)
            height = dst_buf->height;
        dst_addr = (uint32_t)dst_buf->data;
    }

    if (is_dma2d_fast_mem(src_addr))
        flayers = 1;
    else
        ssrclayers += 1;
    if (is_dma2d_fast_mem(dst_addr))
        flayers += 1;

    dma2d_test_wakeup();

    hal_dma2d_reset();
    hal_dma2d_lpfc_reset();
    hal_dma2d_irq_disable();
    hal_dma2d_error_irq_enable();

    /* Set layer enable */
    hal_dma2dl_enable(DMA2D_LAYER_LBACK, false);
    hal_dma2dl_enable(DMA2D_LAYER_LFORE, true);
    hal_dma2dl_enable(DMA2D_LAYER_LOUT, true);
    hal_dma2dl_enable(DMA2D_LAYER_SPU, true);

    hal_dma2d_lpfc(DMA2D_LAYER_LFORE, DMA2D_PFCCR_AM_FLPIXEL, 0, src_buf->format);
    hal_dma2d_lpfc(DMA2D_LAYER_LOUT, 0, 0, dst_buf->format);

    /*Setup SWAP config */
    hal_dma2d_swap_path(0);
    hal_dma2d_swap_path_enable(true);

    /*Set Blending layers */
    hal_dma2d_lblend(DMA2D_LAYER_LFORE);

    /* Setup smart panel with filled color  */
    hal_dma2d_lcolor(DMA2D_LAYER_SPU, 0x000000);

    /* Set smart panel screen size  */
    hal_dma2d_lsize(DMA2D_LAYER_SPU, width, height);

    /*set layer dma start mem address */
    hal_dma2d_lstartaddr(DMA2D_LAYER_LFORE, src_addr);
    hal_dma2d_lstartaddr(DMA2D_LAYER_LOUT, dst_addr);

    /*set layer image pitch */
    hal_dma2d_lpitch(DMA2D_LAYER_LFORE, src_pitch);
    hal_dma2d_lpitch(DMA2D_LAYER_LOUT, dst_pitch);

    /*set layer image size */
    hal_dma2d_lzoom_set(DMA2D_LAYER_LFORE, width, height);
    hal_dma2d_sponscreen_set(DMA2D_LAYER_LFORE, 1, 1);
    hal_dma2d_lsize(DMA2D_LAYER_LFORE, width, height);
    hal_dma2d_lsize(DMA2D_LAYER_LOUT, width, height);

    /*config interrupt */
    hal_dma2d_spu_framedone_irq_enable(true);
    hal_dma2d_disp_avsync_trigger_disable(true);
    hal_dma2d_disp_svsync_trigger_disable(true);

    /*setup smpn and write back path work mode */
    if (dst_buf->format == FB_FMT_RGB16_565)
        hal_dma2d_smpn_mode_set(5);
    else
        hal_dma2d_smpn_mode_set(3);

    hal_dma2d_wdma_1fpt_set();
    hal_dma2d_ol_dmaburst_length_set(8);
    hal_dma2d_sl_dmaburst_maxlength_set();
    hal_dma2d_panelpath_dmatrans_trigger_enable(DMA2D_LAYER_LFORE, true);

    hal_dma2d_disp_mem_enable(true);
    hal_dma2d_vsync_porch_set(DMA2D_ACTION_TYPE_BLIT, width, flayers,
                    (2 - flayers), ssrclayers);

    hal_dma2d_bgl_vhtotal_set(width + 2, height + 2);
    hal_dma2d_bgl_hporch_set(12, 10);
    hal_dma2d_bgl_vporch_set(10, 10);

    ret = dma2d_start_work();
    if (ret == 0) {
        DISP_LOG("DMA2D blit %p->%p, %ux%ux%u, %uus",
                src_buf->data, dst_buf->data, width, height, FMT2BPP(dst_buf->format),
                FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    } else {
        DISP_ERR("%s failed, IRQ TIMEOUT!", __func__);
    }

    dma2d_test_sleep();
    return ret;
}


int dma2d_test_blend(disp_buffer_t *src_buf, disp_area_t *src_area,
                    disp_buffer_t *dst_buf, disp_area_t *dst_area,
                    uint8_t blend, uint8_t opacity)
{
    int ret = 0;
    int src_pitch = 0;
    int dst_pitch = 0;
    int width = 0;
    int height = 0;
    uint32_t src_addr;
    uint32_t dst_addr;
    uint8_t flayers = 0;
    uint8_t ssrclayers = 0;
    uint8_t mode = (blend == FB_PIXEL_ALPHA) ? DMA2D_PFCCR_AM_FLPIXEL : DMA2D_PFCCR_AM_CONST;
    uint32_t start = hal_fast_sys_timer_get();

    if (!src_buf || !dst_buf)
        return -1;

    src_pitch = src_buf->width * FMT2BPP(src_buf->format)/8;
    dst_pitch = dst_buf->width * FMT2BPP(dst_buf->format)/8;

    if (src_area) {
        if (src_area->x >= src_buf->width || src_area->y >= src_buf->height)
            return -1;

        if (src_area->x + src_area->w > src_buf->width)
            width = src_buf->width - src_area->x;
        else
            width = src_area->w;

        if (src_area->y + src_area->h > src_buf->height)
            height = src_buf->height - src_area->y;
        else
            height = src_area->h;

        src_addr = (uint32_t)src_buf->data + src_area->y * src_pitch
                    + src_area->x * FMT2BPP(src_buf->format)/8;
    } else {
        width = src_buf->width;
        height = src_buf->height;
        src_addr = (uint32_t)src_buf->data;
    }

    if (dst_area) {
        uint16_t dst_w, dst_h;

        if (dst_area->x >= dst_buf->width || dst_area->y >= dst_buf->height)
            return -1;

        if (dst_area->x + dst_area->w > dst_buf->width)
            dst_w = dst_buf->width - dst_area->x;
        else
            dst_w = dst_area->w;

        if (dst_area->y + dst_area->h > dst_buf->height)
            dst_h = dst_buf->height - dst_area->y;
        else
            dst_h = dst_area->h;

        if (dst_w < width)
            width = dst_w;
        if (dst_h < height)
            height = dst_h;

        dst_addr = (uint32_t)dst_buf->data + dst_area->y * dst_pitch
                    + dst_area->x * FMT2BPP(dst_buf->format)/8;
    } else {
        if (dst_buf->width < width)
            width = dst_buf->width;
        if (dst_buf->height < height)
            height = dst_buf->height;
        dst_addr = (uint32_t)dst_buf->data;
    }

    if (is_dma2d_fast_mem(src_addr))
        flayers = 1;
    else
        ssrclayers += 1;
    if (is_dma2d_fast_mem(dst_addr))
        flayers += 2;
    else
        ssrclayers += 1;

    dma2d_test_wakeup();

    hal_dma2d_reset();
    hal_dma2d_lpfc_reset();
    hal_dma2d_irq_disable();
    hal_dma2d_error_irq_enable();

    /* Set layer enable */
    hal_dma2dl_enable(DMA2D_LAYER_LBACK, true);
    hal_dma2dl_enable(DMA2D_LAYER_LFORE, true);
    hal_dma2dl_enable(DMA2D_LAYER_LOUT, true);
    hal_dma2dl_enable(DMA2D_LAYER_SPU, true);

    hal_dma2d_lpfc(DMA2D_LAYER_LFORE, mode, opacity, src_buf->format);
    hal_dma2d_lpfc(DMA2D_LAYER_LBACK, 0, 0, dst_buf->format);
    hal_dma2d_lpfc(DMA2D_LAYER_LOUT, 0, 0, dst_buf->format);

    /*Setup SWAP config */
    hal_dma2d_swap_path(0);
    hal_dma2d_swap_path_enable(true);

    /*Set Blending layers */
    hal_dma2d_lblend(DMA2D_LAYER_LFORE);

    /* Setup smart panel with filled color  */
    hal_dma2d_lcolor(DMA2D_LAYER_SPU, 0x000000);

    /* Set smart panel screen size  */
    hal_dma2d_lsize(DMA2D_LAYER_SPU, width, height);

    /*set layer dma start mem address */
    hal_dma2d_lstartaddr(DMA2D_LAYER_LFORE, src_addr);
    hal_dma2d_lstartaddr(DMA2D_LAYER_LBACK, dst_addr);
    hal_dma2d_lstartaddr(DMA2D_LAYER_LOUT, dst_addr);

    /*set layer image pitch */
    hal_dma2d_lpitch(DMA2D_LAYER_LFORE, src_pitch);
    hal_dma2d_lpitch(DMA2D_LAYER_LBACK, dst_pitch);
    hal_dma2d_lpitch(DMA2D_LAYER_LOUT, dst_pitch);

    /*set layer image size */
    hal_dma2d_lzoom_set(DMA2D_LAYER_LFORE, width, height);
    hal_dma2d_lzoom_set(DMA2D_LAYER_LBACK, width, height);
    hal_dma2d_sponscreen_set(DMA2D_LAYER_LFORE, 1, 1);
    hal_dma2d_sponscreen_set(DMA2D_LAYER_LBACK, 1, 1);
    hal_dma2d_lsize(DMA2D_LAYER_LFORE, width, height);
    hal_dma2d_lsize(DMA2D_LAYER_LBACK, width, height);
    hal_dma2d_lsize(DMA2D_LAYER_LOUT, width, height);

    /*config interrupt */
    hal_dma2d_spu_framedone_irq_enable(true);
    hal_dma2d_disp_avsync_trigger_disable(true);
    hal_dma2d_disp_svsync_trigger_disable(true);

    /*setup smpn and write back path work mode */
    if (dst_buf->format == FB_FMT_RGB16_565)
        hal_dma2d_smpn_mode_set(5);
    else
        hal_dma2d_smpn_mode_set(3);

    hal_dma2d_wdma_1fpt_set();
    hal_dma2d_ol_dmaburst_length_set(8);
    hal_dma2d_sl_dmaburst_maxlength_set();
    hal_dma2d_panelpath_dmatrans_trigger_enable(DMA2D_LAYER_LFORE, true);

    hal_dma2d_disp_mem_enable(true);
    hal_dma2d_vsync_porch_set(DMA2D_ACTION_TYPE_BLEND, width, flayers,
                    (3 - flayers), ssrclayers);

    hal_dma2d_bgl_vhtotal_set(width + 2, height + 2);
    hal_dma2d_bgl_hporch_set(12, 10);
    hal_dma2d_bgl_vporch_set(10, 10);

    ret = dma2d_start_work();
    if (ret == 0) {
        DISP_LOG("DMA2D blend %p->%p, %ux%ux%u, opa %u, %uus",
                src_buf->data, dst_buf->data, width, height, FMT2BPP(dst_buf->format),
                opacity, FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start));
    } else {
        DISP_ERR("%s failed, IRQ TIMEOUT!", __func__);
    }

    dma2d_test_sleep();
    return ret;
}


#endif
