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
#include "plat_addr_map.h"

#if defined(WFTSF_BASE) && (CHIP_WIFITSF_VER == 1)

#include "hal_cmu.h"
#include "hal_wifitsf.h"
#include "reg_wifitsf_v1.h"

static struct WIFITSF_T * const wifitsf = (struct WIFITSF_T *)WFTSF_BASE;

void hal_wifitsf_enable(void)
{
    hal_cmu_clock_enable(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_TSF);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_TSF);

    // use event0, dma rising edge
     wifitsf->CTRL = TIMER_CONTROL_TSF_ENABLE | DMA_TRIG_TSf_ENABLE | USB_TRIG_TSf_ENABLE | TSF_WIFI_UPDATE_ENABLE |
        TSF_PRESCALE(hal_cmu_get_crystal_freq()/1000000 - 1);

    wifitsf->INT_MASK = TSF_EVENT0_INT_MASK | TSF_USB_TRIG_INT_MASK;
}

void hal_wifitsf_disable(void)
{
    wifitsf->CTRL &= ~TIMER_CONTROL_TSF_ENABLE;

    hal_cmu_reset_set(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_reset_set(HAL_CMU_MOD_O_TSF);
    hal_cmu_clock_disable(HAL_CMU_MOD_H_WF_TSF);
    hal_cmu_clock_disable(HAL_CMU_MOD_O_TSF);
}

void hal_wifitsf_timer_set(uint64_t time)
{
    wifitsf->CTRL &= ~TIMER_CONTROL_TSF_ENABLE;
    wifitsf->TIME_LOW = time & 0xFFFFFFFF;
    wifitsf->TIME_HIGH = time >> 32;
    wifitsf->CTRL |= TIMER_CONTROL_TSF_ENABLE;
}

uint64_t hal_wifitsf_timer_get(void)
{
    uint32_t low = wifitsf->TIME_LOW;
    uint32_t high = wifitsf->TIME_HIGH;

    uint64_t wifitsf_timer = high;
    wifitsf_timer = (wifitsf_timer << 32) | low;

    return wifitsf_timer;
}

uint64_t hal_wifitsf_dma_time_get(void)
{
    uint32_t low = wifitsf->DMA_TIME_LOW;
    uint32_t high = wifitsf->DMA_TIME_HIGH;

    uint64_t wifitsf_dma_timer = high;
    wifitsf_dma_timer = (wifitsf_dma_timer << 32) | low;

    return wifitsf_dma_timer;
}

uint32_t hal_wifitsf_dma_time_get_high(void)
{
    return wifitsf->DMA_TIME_HIGH;
}

void hal_wifitsf_set_usb_tirg_shreshold(uint32_t val)
{
    if (val > 0)
        wifitsf->USB_CTRL = USB_TRIG_THRESHOLD(val - 1);
}

uint32_t hal_wifitsf_usb_time_get()
{
    return wifitsf->USB_TIME_LOW;
}

void hal_wifitsf_set_trigger_time(uint64_t time)
{
#if defined(CHIP_BEST2005)
    wifitsf->EVENT0_LOW = time & 0xFFFFFFFF;
    wifitsf->EVENT0_HIGH = time >> 32;
    wifitsf->EVENT0 = TSF_EVENT0_ENABLE;
#else
    wifitsf->EVENT0 = TSF_EVENT0_ENABLE | TSF_EVENT0((uint32_t)time);
#endif
}

#endif /* WFTSF_BASE */
