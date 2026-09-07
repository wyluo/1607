/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#ifdef BTH_AS_MAIN_MCU

#include "plat_addr_map.h"

#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "reg_dma.h"
#include "system_subsys.h"
#include "system_utils.h"

POSSIBLY_UNUSED
static const uint32_t dma_ch = 5;

#ifdef DMA_CUST_SET_DMACONFIG
BOOT_TEXT_SRAM_LOC
void hal_dma_cust_set_dmaconfig(uint32_t dma_base, uint32_t clr_val, uint32_t set_val)
{
    uint32_t lock = 0;

    if (dma_base == SYS_DMA2_BASE) {
        if (clr_val == ~0UL) {
            clr_val = DMA_DMACONFIG_CLK_EN_MASK & ~DMA_DMACONFIG_CLK_EN(1 << dma_ch);
        }
        lock = iomux_lock();
    }

    ((struct DMA_T *)dma_base)->DMACONFIG = (((struct DMA_T *)dma_base)->DMACONFIG  & ~clr_val) | set_val;

    if (dma_base == SYS_DMA2_BASE) {
        iomux_unlock(lock);
    }
}
#endif

#if defined(CHIP_SUBSYS_BTH) && defined(SUBSYS_CUSTOMIZED_COPY)

static struct DMA_T * const sys_dma = (struct DMA_T *)SYS_DMA2_BASE;
static MUTEX_FLAG_T in_progress;

static void sys_dma_open(void)
{
    uint32_t lock;

    lock = iomux_lock();
    sys_dma->DMACONFIG = (sys_dma->DMACONFIG & ~(DMA_DMACONFIG_AHB1_BIGENDIAN |
        DMA_DMACONFIG_AHB2_BIGENDIAN | DMA_DMACONFIG_CLK_EN_MASK | DMA_DMACONFIG_CLK_MANUAL)) |
        DMA_DMACONFIG_EN | DMA_DMACONFIG_CROSS_1KB_EN | /* DMA_DMACONFIG_ROUND_ROBIN_PRIO | */
        DMA_DMACONFIG_CLK_EN(1 << dma_ch);
    iomux_unlock(lock);

    sys_dma->CH[dma_ch].CONTROL = DMA_CONTROL_TRANSFERSIZE(0) |
            DMA_CONTROL_SBSIZE(HAL_DMA_BSIZE_4) |
            DMA_CONTROL_DBSIZE(HAL_DMA_BSIZE_4) |
            DMA_CONTROL_SWIDTH(HAL_DMA_WIDTH_WORD) |
            DMA_CONTROL_DWIDTH(HAL_DMA_WIDTH_WORD) |
            DMA_CONTROL_SI |
            DMA_CONTROL_DI |
            0;
    sys_dma->CH[dma_ch].CONFIG = DMA_CONFIG_SRCPERIPH(0) |
                                 DMA_CONFIG_DSTPERIPH(0) |
                                 DMA_CONFIG_TRANSFERTYPE(HAL_DMA_FLOW_M2M_DMA) |
                                 0;
    sys_dma->CH[dma_ch].LLI = 0;
}

static void sys_dma_close(void)
{
    uint32_t lock;

    sys_dma->CH[dma_ch].CONFIG = 0;
    __DSB();

    lock = iomux_lock();
    sys_dma->DMACONFIG &= ~DMA_DMACONFIG_CLK_EN(1 << dma_ch);
    iomux_unlock(lock);
}

static int sys_dma_chan_busy(void)
{
    return !!(sys_dma->ENBLDCHNS & DMA_STAT_CHAN(dma_ch));
}

static void sys_dma_start(void *dst, void *src, unsigned int word_cnt)
{
    sys_dma->CH[dma_ch].SRCADDR = (uint32_t)src;
    sys_dma->CH[dma_ch].DSTADDR = (uint32_t)dst;
    sys_dma->CH[dma_ch].CONTROL = SET_BITFIELD(sys_dma->CH[dma_ch].CONTROL, DMA_CONTROL_TRANSFERSIZE, word_cnt);
    sys_dma->CH[dma_ch].CONFIG |= DMA_CONFIG_EN;
}

int subsys_customized_copy(void *dst, void *src, unsigned int size)
{
    uint32_t dst_u32 = (uint32_t)dst;
    int ret;
    uint32_t start_time;
    uint32_t xfer;

    // return 1 to use normal copy
    if (hal_cmu_dma_mem_addr_valid(dst_u32)) {
        return 1;
    }

    // now to use customized copy
    size /= 4;
    if (size == 0) {
        return 0;
    }

    start_time = hal_sys_timer_get();
    while (1) {
        ret = mutex_flag_lock(&in_progress);
        if (ret == 0) {
            break;
        }
        if (hal_sys_timer_get() - start_time > MS_TO_TICKS(300)) {
            ASSERT(false, "%s: Failed to get lock", __func__);
            return 0;
        }
        osDelay(3);
    }

    TRACE(0, "cust cp: dst=0x%08X src=0x%08X words=%u", (uint32_t)dst, (uint32_t)src, size);

    sys_dma_open();

    while (size > 0) {
        if (size > HAL_DMA_MAX_DESC_XFER_SIZE) {
            xfer = HAL_DMA_MAX_DESC_XFER_SIZE;
        } else {
            xfer = size;
        }

        sys_dma_start(dst, src, xfer);

        start_time = hal_sys_timer_get();
        while (sys_dma_chan_busy()) {
            if (hal_sys_timer_get() - start_time > MS_TO_TICKS(100)) {
                if (!sys_dma_chan_busy()) {
                    break;
                }
                ASSERT(false, "%s: dma timeout", __func__);
                goto _exit;
            }
        }

        dst += xfer * 4;
        src += xfer * 4;
        size -= xfer;
    }

_exit:
    sys_dma_close();

    mutex_flag_unlock(&in_progress);

    return 0;
}

#endif

#endif
