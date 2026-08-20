/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "plat_addr_map.h"
#if defined(WFTSF_BASE) && (CHIP_WIFITSF_VER >= 2)

#include "cmsis.h"
#include "cmsis_nvic.h"
#include "system_utils.h"
#include "hal_cmu.h"
#include "hal_wifitsf.h"
#include "reg_wifitsf_v2.h"
#include "hal_trace.h"
#include "hal_timer.h"

#define HAL_WIFITSF_ENABLE_TIMEOUT_US       1000
#define HAL_WIFITSF_ENABLE_STEP_US          10

static struct WIFITSF_T * const wifitsf = (struct WIFITSF_T *)WFTSF_BASE;

#if (CHIP_WIFITSF_VER >= 2)
static HAL_WIFITSF_EVENT_CB event_cb[HAL_WIFITSF_EVENT_QTY];
static bool irq_enabled = false;
#endif

void hal_wifitsf_enable(void)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_TSF);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_TSF);

    // event0 supports 16bit pulse width, other events only support 8bit pulse width,
    // so we set "10us | 0xff" for all event
    uint32_t xtal_freq = hal_cmu_get_crystal_freq();
    wifitsf->PULSE_WIDTH = EVENT_PULSE_WIDTH(xtal_freq/100000 | 0xFF) |
                            STREAM_PULSE_WIDTH(xtal_freq/100000);

    // use event0, dma rising edge
    wifitsf->CTRL = TSF_TIMER_ENABLE | CAPTURE_TRIG0_ENABLE | CAPTURE_TRIG1_ENABLE |
        TSF_WIFI_UPDATE_ENABLE | TSF_PRESCALE(xtal_freq/1000000 - 1);

#ifndef CHIP_SUBSYS_BTH
    wifitsf->TRIG_CTRL |= TSF_CODEC_TRIG_SEL;
#endif
}

void hal_wifitsf_disable(void)
{
    wifitsf->CTRL &= ~TSF_TIMER_ENABLE;

    hal_cmu_reset_set(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_reset_set(HAL_CMU_MOD_O_TSF);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_TSF);
}

void hal_wifitsf_timer_set(uint64_t time)
{
    wifitsf->CTRL &= ~TSF_TIMER_ENABLE;
    wifitsf->TIME_LOW = time & 0xFFFFFFFF;
    wifitsf->TIME_HIGH = time >> 32;
    wifitsf->CTRL |= TSF_TIMER_ENABLE;
}

uint64_t hal_wifitsf_timer_get(void)
{
    uint32_t hi0;
    uint32_t hi1;
    uint32_t low;

    hi0 = wifitsf->TIME_HIGH;
    low = wifitsf->TIME_LOW;
    hi1 = wifitsf->TIME_HIGH;

    if (hi0 != hi1) {
        low = wifitsf->TIME_LOW;
    }

    return ((uint64_t)hi1 << 32) | low;
}

void hal_wifitsf_dma_sel_cfg(uint8_t idx, uint8_t sel)
{
#if (defined(CHIP_BEST1700) && !defined(CHIP_SUBSYS_BTH)) || defined(CHIP_BEST1607)
    /* dma sel offset is 0 in 1700 sys, 1607 */
#elif defined(CHIP_BEST1701)
    /* dma sel offset is 12 in 1701 */
    sel += 12;
#else
    /* dma sel offset is 8 in 1700 bth, 2007, 2009 */
    sel += 8;
#endif

    wifitsf->DMA_TRIG_SEL &= ~(DMA_INT0_TRIG_SEL_MASK << (idx * 8));
    wifitsf->DMA_TRIG_SEL |= DMA_INT0_TRIG_SEL(sel) << (idx * 8);
}

uint64_t hal_wifitsf_dma_time_get(void)
{
    uint32_t low = wifitsf->DMA_TIME0_LOW;
    uint32_t high = wifitsf->DMA_TIME0_HIGH;

    uint64_t wifitsf_dma_timer = high;
    wifitsf_dma_timer = (wifitsf_dma_timer << 32) | low;

    return wifitsf_dma_timer;
}

uint32_t hal_wifitsf_dma_time_get_high(void)
{
    return wifitsf->DMA_TIME0_HIGH;
}

void hal_wifitsf_set_usb_trig_threshold(uint32_t val)
{
    if (val > 0)
        wifitsf->USB_TRIG_THD = USB_TRIG_THRESHOLD(val - 1);
}

void hal_wifitsf_set_trigger_time(uint64_t time)
{
    hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_0, NULL, time);
}

static void hal_wifitsf_irq_handler(void)
{
    uint32_t i;
    uint32_t irq_status;
    irq_status = wifitsf->INT_STATUS;

    // clear irq
    wifitsf->INT_STATUS |= irq_status;

    while (irq_status) {
        i = get_lsb_pos(irq_status);
        irq_status &= ~(1 << i);

        if (i >= HAL_WIFITSF_EVENT_QTY)
            break;

        if (event_cb[i])
            event_cb[i]();
    }
}

static void hal_wifitsf_irq_register(HAL_WIFITSF_EVENT_T event, HAL_WIFITSF_EVENT_CB cb)
{
    if (cb) {
        event_cb[event] = cb;
        // clear irq
        wifitsf->INT_STATUS = TSF_EVENT0_INT_MASK << (uint32_t)event;
        __DSB();

        wifitsf->INT_MASK |= TSF_EVENT0_INT_MASK << (uint32_t)event;
        if (!irq_enabled) {
            NVIC_SetVector(WIFI_TSF_IRQn, (uint32_t)hal_wifitsf_irq_handler);
            NVIC_SetPriority(WIFI_TSF_IRQn, IRQ_PRIORITY_NORMAL);
            NVIC_EnableIRQ(WIFI_TSF_IRQn);
            irq_enabled = true;
        }
    }
}

static void hal_wifitsf_irq_unregister(HAL_WIFITSF_EVENT_T event)
{
    int i;
    if (event_cb[event]) {
        wifitsf->INT_MASK &= ~(TSF_EVENT0_INT_MASK << (uint32_t)event);
        event_cb[event] = NULL;
        for (i = 0; i < HAL_WIFITSF_EVENT_QTY; i++) {
            if (event_cb[i])
                break;
        }
        if (i >= HAL_WIFITSF_EVENT_QTY) {
            NVIC_DisableIRQ(WIFI_TSF_IRQn);
            irq_enabled = false;
        }
    }
}

int hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_T event, HAL_WIFITSF_EVENT_CB cb, uint64_t time)
{
    uint32_t lock;
    uint32_t elapsed_us = 0;

    if (event >= HAL_WIFITSF_EVENT_QTY)
        return -1;

    lock = int_lock();

    if (event <= HAL_WIFITSF_EVENT_3) {
        while (*(&wifitsf->EVENT0 + (uint32_t)event) & TSF_EVENT0_ENABLE) {
            if (elapsed_us >= HAL_WIFITSF_ENABLE_TIMEOUT_US) {
                int_unlock(lock);
                return -1;
            }
            hal_sys_timer_delay_us(HAL_WIFITSF_ENABLE_STEP_US);
            elapsed_us += HAL_WIFITSF_ENABLE_STEP_US;
        }
        *(&wifitsf->EVENT0_LOW + ((uint32_t)event * 2)) = time & 0xFFFFFFFF;
        *(&wifitsf->EVENT0_HIGH + ((uint32_t)event * 2)) = time >> 32;
        *(&wifitsf->EVENT0 + (uint32_t)event) = TSF_EVENT0_ENABLE;
#if (CHIP_WIFITSF_VER >= 4)
    } else if (event >= HAL_WIFITSF_EVENT_4 && event <= HAL_WIFITSF_EVENT_7) {
        while (*(&wifitsf->EVENT4 + (uint32_t)(event - HAL_WIFITSF_EVENT_4)) & TSF_EVENT4_ENABLE) {
            if (elapsed_us >= HAL_WIFITSF_ENABLE_TIMEOUT_US) {
                int_unlock(lock);
                return -1;
            }
            hal_sys_timer_delay_us(HAL_WIFITSF_ENABLE_STEP_US);
            elapsed_us += HAL_WIFITSF_ENABLE_STEP_US;
        }
        *(&wifitsf->EVENT4_LOW + ((uint32_t)(event - HAL_WIFITSF_EVENT_4) * 2)) = time & 0xFFFFFFFF;
        *(&wifitsf->EVENT4_HIGH + ((uint32_t)(event - HAL_WIFITSF_EVENT_4) * 2)) = time >> 32;
        *(&wifitsf->EVENT4 + (uint32_t)(event - HAL_WIFITSF_EVENT_4)) = TSF_EVENT4_ENABLE;
#endif
    }

    hal_wifitsf_irq_register(event, cb);

    int_unlock(lock);
    return 0;
}

void hal_wifitsf_disable_event(HAL_WIFITSF_EVENT_T event)
{
    if (event >= HAL_WIFITSF_EVENT_QTY)
        return;

    if (event >= HAL_WIFITSF_EVENT_0 && event <= HAL_WIFITSF_EVENT_3) {
        *(&wifitsf->EVENT0 + (uint32_t)event) &= ~TSF_EVENT0_ENABLE;
#if (CHIP_WIFITSF_VER >= 4)
    } else if (event >= HAL_WIFITSF_EVENT_4 && event <= HAL_WIFITSF_EVENT_7) {
        *(&wifitsf->EVENT4 + (uint32_t)(event - HAL_WIFITSF_EVENT_4)) &= ~TSF_EVENT4_ENABLE;
#endif
    }
    hal_wifitsf_irq_unregister(event);
}

#if (CHIP_WIFITSF_VER >= 3)
void hal_wifitsf_trigger_gpio(HAL_WIFITSF_PGPIO_T gpio, HAL_WIFITSF_PGPIO_MODE_T mode, uint32_t period, uint16_t pulse_width,
                            uint64_t time, bool start_imm)
{
    uint8_t mode_sel;
    POSSIBLY_UNUSED bool stream = false;

    if (mode == HAL_WIFITSF_PGPIO_MODE_SQUARE)
        period = period / 2;

#if (CHIP_WIFITSF_VER == 3)
    if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE)
        mode_sel = 4;
    else //if (mode == HAL_WIFITSF_PGPIO_MODE_SQUARE)
        mode_sel = 5;

    wifitsf->STREAM0_INTERVAL = period - 1;
    if (start_imm) {
        wifitsf->TRIG_CTRL = (wifitsf->TRIG_CTRL & ~EVENT_PGPIO_MODE_SEL_MASK) |
            EVENT_PGPIO_START_BYPASS | TSF_PGPIO_TRIG_EN | EVENT_PGPIO_MODE_SEL(mode_sel);
    } else {
        /* TSF_PGPIO_TRIG_EVENT_EN only needs to be set when using event1/2/3 */
        wifitsf->TRIG_CTRL = (wifitsf->TRIG_CTRL & ~(EVENT_PGPIO_MODE_SEL_MASK | EVENT_PGPIO_EVENT_SEL_MASK)) |
           TSF_PGPIO_TRIG_EVENT_EN | TSF_PGPIO_TRIG_EN | EVENT_PGPIO_MODE_SEL(mode_sel) | EVENT_PGPIO_EVENT_SEL(HAL_WIFITSF_EVENT_1);

        hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_1, NULL, time);
    }
#elif (CHIP_WIFITSF_VER >= 4)
    if (gpio == HAL_WIFITSF_PGPIO_0) {
        if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE) {
            mode_sel = 8; // strem 0
            stream = true;
        } else if (mode == HAL_WIFITSF_PGPIO_MODE_SQUARE) {
            mode_sel = 9; // strem 0
            stream = true;
        } else //if (mode == HAL_WIFITSF_PGPIO_MODE_ONESHOT)
            mode_sel = 1; // event 1

        if (stream) {
            hal_wifitsf_trigger_stream(HAL_WIFITSF_EVENT_1, HAL_WIFITSF_STREAM_0, period, time, start_imm);
            if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE)
                wifitsf->PULSE_WIDTH = (wifitsf->PULSE_WIDTH & (~STREAM_PULSE_WIDTH_MASK)) | STREAM_PULSE_WIDTH(pulse_width);
        } else {
            hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_1, NULL, time);
            if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE)
                wifitsf->PULSE_WIDTH = (wifitsf->PULSE_WIDTH & (~EVENT_PULSE_WIDTH_MASK)) | EVENT_PULSE_WIDTH(pulse_width);
        }
        wifitsf->TRIG_CTRL = (wifitsf->TRIG_CTRL & ~EVENT_PGPIO_MODE_SEL_MASK) |
                             TSF_PGPIO_TRIG_EN | EVENT_PGPIO_MODE_SEL(mode_sel);
    } else if (gpio == HAL_WIFITSF_PGPIO_1) {
        if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE) {
            mode_sel = 10; // strem 1
            stream = true;
        } else if (mode == HAL_WIFITSF_PGPIO_MODE_SQUARE) {
            mode_sel = 11; // strem 1
            stream = true;
        } else //if (mode == HAL_WIFITSF_PGPIO_MODE_ONESHOT)
            mode_sel = 2; // event 2

        if (stream) {
            hal_wifitsf_trigger_stream(HAL_WIFITSF_EVENT_2, HAL_WIFITSF_STREAM_1, period, time, start_imm);
            if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE)
                wifitsf->PULSE_WIDTH = (wifitsf->PULSE_WIDTH & (~STREAM_PULSE_WIDTH_MASK)) | STREAM_PULSE_WIDTH(pulse_width);
        } else {
            hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_2, NULL, time);
            if (mode == HAL_WIFITSF_PGPIO_MODE_PULSE)
                wifitsf->PULSE_WIDTH = (wifitsf->PULSE_WIDTH & (~EVENT_PULSE_WIDTH_MASK)) | EVENT_PULSE_WIDTH(pulse_width);
        }
        wifitsf->TRIG_CTRL = (wifitsf->TRIG_CTRL & ~EVENT_PGPIO1_MODE_SEL_MASK) |
                             TSF_PGPIO1_TRIG_EN | EVENT_PGPIO1_MODE_SEL(mode_sel);
    }
#endif
}

#if (CHIP_WIFITSF_VER >= 4)
void hal_wifitsf_trigger_stream(HAL_WIFITSF_EVENT_T event, HAL_WIFITSF_STREAM_T stream,
                                uint32_t period, uint64_t time, bool start_imm)
{
    if (stream == HAL_WIFITSF_STREAM_0) {
        wifitsf->STREAM0_INTERVAL = period - 1;
        if (start_imm)
            wifitsf->STREAM0_CTRL = STREAM0_START_BYPASS | STREAM0_SYNC_EN;
        else
            wifitsf->STREAM0_CTRL = (wifitsf->STREAM0_CTRL & ~STREAM0_START_EVET_SEL_MASK) |
                STREAM0_START_EVET_SEL(event) | STREAM0_SYNC_EN;
        hal_wifitsf_enable_event(event, NULL, time);
    } else if (stream == HAL_WIFITSF_STREAM_1) {
        wifitsf->STREAM1_INTERVAL = period - 1;
        if (start_imm)
            wifitsf->STREAM1_CTRL = STREAM1_START_BYPASS | STREAM1_SYNC_EN;
        else
            wifitsf->STREAM1_CTRL = (wifitsf->STREAM1_CTRL & ~STREAM1_START_EVET_SEL_MASK) |
                STREAM1_START_EVET_SEL(event) | STREAM1_SYNC_EN;
        hal_wifitsf_enable_event(event, NULL, time);
    } else {
        ASSERT(false, "Unsupported stream:%d", stream);
    }
}

#if (CHIP_WIFITSF_VER >= 5)

void hal_wifitsf_select_wifi_update(int vif_index)
{
    uint32_t val;
    wifitsf->CTRL |= TSF_WIFI_UPDATE_ENABLE;
    val = *(volatile uint32_t *)0x72B01040;
    val &= ~(0x3 << 24);
    val |= vif_index << 24;
    *(volatile uint32_t *)0x72B01040 = val;
}

void hal_wifitsf_enable_dma_int(HAL_WIFITSF_DMA_INT_TRIG_REQ_T req, HAL_WIFITSF_DMA_INT_TRIG_SRC_T src, bool rising_edge, uint32_t cfg, HAL_WIFITSF_EVENT_CB cb)
{
    uint32_t val, lock;

    lock = int_lock();

    hal_wifitsf_irq_register(HAL_WIFITSF_DMA_INT_TRIG_REQ_TO_EVENT(req), cb);

    if (src == HAL_WIFITSF_DMA_INT_TRIG_SRC_DMA) {
        hal_wifitsf_dma_sel_cfg(req, cfg);
    } else if (src == HAL_WIFITSF_DMA_INT_TRIG_SRC_USB) {
        hal_wifitsf_set_usb_trig_threshold(cfg);
    }

    val = wifitsf->CTRL;
    if (rising_edge)
        val &= ~(CAPTURE_TRIG0_EDGE_SEL << req);
    else
        val |= CAPTURE_TRIG0_EDGE_SEL << req;
    val &= ~(CAPTURE_TRIG0_SRC_SEL_MASK << (req * 2));
    val |= CAPTURE_TRIG0_SRC_SEL(src) << (req * 2);
    val |= CAPTURE_TRIG0_ENABLE << req;
    wifitsf->CTRL = val;
    int_unlock(lock);
}

void hal_wifitsf_enable_isp_trigger(HAL_WIFITSF_ISP_TRIG_REQ_T req, HAL_WIFITSF_EVENT_CB cb)
{
    uint32_t lock;

    lock = int_lock();
    hal_wifitsf_irq_register(HAL_WIFITSF_ISP_TRIG_REQ_TO_EVENT(req), cb);
    wifitsf->ISP_PICO_ISP_TRIG_EN |= 1 << req;
    int_unlock(lock);
}

void hal_wifitsf_disable_isp_trigger(HAL_WIFITSF_ISP_TRIG_REQ_T req)
{
    uint32_t lock;

    lock = int_lock();
    wifitsf->ISP_PICO_ISP_TRIG_EN &= ~(1 << req);
    hal_wifitsf_irq_unregister(HAL_WIFITSF_ISP_TRIG_REQ_TO_EVENT(req));
    int_unlock(lock);
}

uint64_t hal_wifitsf_get_isp_trigger_time(HAL_WIFITSF_ISP_TRIG_REQ_T req)
{
    uint32_t low = 0, high = 0;
    uint64_t trigger_time;

    if (req <= HAL_WIFITSF_ISP_TRIG2_REQ) {
        low = *(volatile uint32_t *)(&wifitsf->ISP_VIN0_TRIG_TSF_LOW + ((req - HAL_WIFITSF_ISP_TRIG0_REQ) * 4));
        high = *(volatile uint32_t *)(&wifitsf->ISP_VIN0_TRIG_TSF_HIGH + ((req - HAL_WIFITSF_ISP_TRIG0_REQ) * 4));
    } else if (req <= HAL_WIFITSF_PICO_ISP_TRIG2_REQ) {
        low = *(volatile uint32_t *)(&wifitsf->PICO_ISP_VIN0_TRIG_TSF_LOW + ((req - HAL_WIFITSF_PICO_ISP_TRIG0_REQ) * 4));
        high = *(volatile uint32_t *)(&wifitsf->PICO_ISP_VIN0_TRIG_TSF_HIGH + ((req - HAL_WIFITSF_PICO_ISP_TRIG0_REQ) * 4));
    }

    trigger_time = high;
    trigger_time = (trigger_time << 32) | low;

    return trigger_time;
}

uint32_t hal_wifitsf_get_isp_trigger_frac_time(HAL_WIFITSF_ISP_TRIG_REQ_T req)
{
    if (req <= HAL_WIFITSF_ISP_TRIG2_REQ) {
        return *(volatile uint32_t *)(&wifitsf->ISP_VIN0_TRIG_TSF_FRAC + ((req - HAL_WIFITSF_ISP_TRIG0_REQ) * 4));
    } else if (req <= HAL_WIFITSF_PICO_ISP_TRIG2_REQ) {
        return *(volatile uint32_t *)(&wifitsf->PICO_ISP_VIN0_TRIG_TSF_FRAC + ((req - HAL_WIFITSF_PICO_ISP_TRIG0_REQ) * 4));
    } else {
        return 0;
    }
}

uint16_t hal_wifitsf_get_isp_trigger_frame_cnt(HAL_WIFITSF_ISP_TRIG_REQ_T req)
{
    if (req <= HAL_WIFITSF_ISP_TRIG2_REQ) {
        return (*(volatile uint32_t *)(&wifitsf->ISP_VIN0_TRIG_FRAME_CNT + ((req - HAL_WIFITSF_ISP_TRIG0_REQ) * 4))) & 0xFFF;
    } else if (req <= HAL_WIFITSF_PICO_ISP_TRIG2_REQ) {
        return (*(volatile uint32_t *)(&wifitsf->PICO_ISP_VIN0_TRIG_FRAME_CNT + ((req - HAL_WIFITSF_PICO_ISP_TRIG0_REQ) * 4))) & 0xFFF;
    } else {
        return 0;
    }
}

void hal_wifitsf_enable_tof_trigger(HAL_WIFITSF_TOF_TRIG_REQ_T req, HAL_WIFITSF_EVENT_CB cb)
{
    uint32_t lock = int_lock();

    hal_wifitsf_irq_register(HAL_WIFITSF_TOF_TRIG_REQ_TO_EVENT(req), cb);
    wifitsf->ISP_PICO_ISP_TRIG_EN |= TOF_VIN0_TRIG_TSF_EN << req;

    int_unlock(lock);
}

void hal_wifitsf_disable_tof_trigger(HAL_WIFITSF_TOF_TRIG_REQ_T req)
{
    uint32_t lock = int_lock();

    hal_wifitsf_irq_unregister(HAL_WIFITSF_TOF_TRIG_REQ_TO_EVENT(req));
    wifitsf->ISP_PICO_ISP_TRIG_EN &= ~(TOF_VIN0_TRIG_TSF_EN << req);

    int_unlock(lock);
}

uint64_t hal_wifitsf_get_tof_trigger_time(HAL_WIFITSF_TOF_TRIG_REQ_T req)
{
    uint32_t low = 0, high = 0;
    uint64_t trigger_time;

    if (req <= HAL_WIFITSF_TOF_TRIG2_REQ) {
        low = *(volatile uint32_t *)(&wifitsf->TOF_VIN0_TRIG_TSF_LOW + ((req - HAL_WIFITSF_TOF_TRIG0_REQ) * 4));
        high = *(volatile uint32_t *)(&wifitsf->TOF_VIN0_TRIG_TSF_HIGH + ((req - HAL_WIFITSF_TOF_TRIG0_REQ) * 4));
    }

    trigger_time = high;
    trigger_time = (trigger_time << 32) | low;

    return trigger_time;
}

uint32_t hal_wifitsf_get_tof_trigger_frac_time(HAL_WIFITSF_TOF_TRIG_REQ_T req)
{
    if (req <= HAL_WIFITSF_TOF_TRIG2_REQ) {
        return *(volatile uint32_t *)(&wifitsf->TOF_VIN0_TRIG_TSF_FRAC + ((req - HAL_WIFITSF_TOF_TRIG0_REQ) * 4));
    } else {
        return 0;
    }
}

uint16_t hal_wifitsf_get_tof_trigger_frame_cnt(HAL_WIFITSF_TOF_TRIG_REQ_T req)
{
    if (req <= HAL_WIFITSF_TOF_TRIG2_REQ) {
        return (*(volatile uint32_t *)(&wifitsf->TOF_VIN0_TRIG_FRAME_CNT + ((req - HAL_WIFITSF_TOF_TRIG0_REQ) * 4))) & 0xFFF;
    } else {
        return 0;
    }
}

void hal_wifitsf_enable_gpio_gyro_trigger(HAL_WIFITSF_GPIO_GYRO_TRIG_SEL_T sel, HAL_WIFITSF_EVENT_CB cb)
{
    uint32_t val, lock;

    lock = int_lock();

    hal_wifitsf_irq_register(HAL_WIFITSF_GPIO_GYRO_INT, cb);
    val = wifitsf->ISP_PICO_ISP_TRIG_EN;
    val &= ~GPIO_GYRO_TRIG_SEL_MASK;
    val |= GPIO_GYRO_TRIG_SEL(sel);
    val |= GPIO_GYRO_TRIG_TSF_EN;
    wifitsf->ISP_PICO_ISP_TRIG_EN = val;

    int_unlock(lock);
}

void hal_wifitsf_disable_gpio_gyro_trigger(void)
{
    uint32_t lock = int_lock();

    hal_wifitsf_irq_unregister(HAL_WIFITSF_GPIO_GYRO_INT);
    wifitsf->ISP_PICO_ISP_TRIG_EN &= ~GPIO_GYRO_TRIG_TSF_EN;

    int_unlock(lock);
}

HAL_WIFITSF_GPIO_GYRO_TIME_T hal_wifitsf_get_gpio_gyro_tag(void)
{
    uint32_t val = *(volatile uint32_t *)&wifitsf->GPIO_GYRO_TRIG_FRAME_CNT;
    if (val & (1 << 16))
        return HAL_WIFITSF_GPIO_GYRO_TIME_1;
    else
        return HAL_WIFITSF_GPIO_GYRO_TIME_0;
}

uint64_t hal_wifitsf_get_gpio_gyro_trigger_time(HAL_WIFITSF_GPIO_GYRO_TIME_T req)
{
    uint32_t low = 0, high = 0;
    uint64_t trigger_time;

    if (req <= HAL_WIFITSF_GPIO_GYRO_TIME_1) {
        low = *(volatile uint32_t *)(&wifitsf->GPIO_GYRO_TRIG_TSF_LOW_0 + ((req - HAL_WIFITSF_GPIO_GYRO_TIME_0) * 4));
        high = *(volatile uint32_t *)(&wifitsf->GPIO_GYRO_TRIG_TSF_HIGH_0 + ((req - HAL_WIFITSF_GPIO_GYRO_TIME_0) * 4));
    }

    trigger_time = high;
    trigger_time = (trigger_time << 32) | low;

    return trigger_time;
}

uint32_t hal_wifitsf_get_gpio_gyro_trigger_frac_time(HAL_WIFITSF_GPIO_GYRO_TIME_T req)
{
    if (req <= HAL_WIFITSF_GPIO_GYRO_TIME_1) {
        return *(volatile uint32_t *)(&wifitsf->GPIO_GYRO_TRIG_TSF_FRAC_0 + ((req - HAL_WIFITSF_GPIO_GYRO_TIME_0) * 4));
    } else {
        return 0;
    }
}

uint16_t hal_wifitsf_get_gpio_gyro_trigger_frame_cnt(void)
{
    return (uint16_t)(wifitsf->GPIO_GYRO_TRIG_FRAME_CNT & 0xFFF);
}

#endif /*CHIP_WIFITSF_VER >= 5*/
#endif /*CHIP_WIFITSF_VER >= 4*/
#endif /*CHIP_WIFITSF_VER >= 3*/

#endif /* WFTSF_BASE */
