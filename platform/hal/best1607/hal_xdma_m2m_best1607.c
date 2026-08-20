/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "reg_xdma.h"
#include <string.h>
#include "hal_dma.h"
#include "hal_timer.h"
#include "hal_trace.h"

#ifdef SYS_XDMA_BASE

static struct XDMA_T * const xdma = (struct XDMA_T *)SYS_XDMA_BASE;
static HAL_DMA_IRQ_HANDLER_T handler;

static void hal_xdma_close(void)
{
    NVIC_DisableIRQ(XDMA_IRQn);
    hal_cmu_xdma_clock_disable((uint32_t)xdma);
}

static void hal_dma_handle_chan_irq(uint8_t hwch)
{
    uint32_t remains;
    bool errint;
    uint32_t status;
    uint32_t err_mask = 0;
    uint32_t total_size;
    errint = false;

    err_mask = XDMA_ENABLE_SRC_DEC_ERR_INTSIGNAL |
               XDMA_ENABLE_DST_DEC_ERR_INTSIGNAL |
               XDMA_ENABLE_SRC_SLV_ERR_INTSIGNAL |
               XDMA_ENABLE_DST_SLV_ERR_INTSIGNAL;

    status = xdma->CH[hwch].INTSTATUS_L;
    xdma->CH[hwch].INTCLEAR_L = status;

    if ((status & err_mask) != 0) {
        errint = true;
    }

    if (handler) {
        total_size = xdma->CH[hwch].BLOCK_TS + 1;
        remains = total_size - (xdma->CH[hwch].STATUS_L & XDMA_CMPLTD_BLK_TFR_SIZE_MASK);
        handler(hwch, remains, errint, NULL);
    }
}

static void hal_xdma_irq_handler(void)
{
    uint8_t hwch;

    for (hwch = 0; hwch < 6; hwch++) {
        if ((xdma->DMAC_INTSTATUS & (1 << hwch)) == 0) {
            continue;
        }
        hal_dma_handle_chan_irq(hwch);
    }
    hal_xdma_close();
}

static void hal_xdma_open(void *hdr)
{
    hal_cmu_xdma_clock_enable((uint32_t)xdma);

    xdma->DMAC_CFG = 0;
    xdma->DMAC_CFG |= XDMA_DMAC_EN;
    xdma->DMAC_COM_INTCLEAR = INT_MASK_ALL;

    if (hdr != NULL) {
        NVIC_SetVector(XDMA_IRQn, hal_xdma_irq_handler);
        NVIC_SetPriority(XDMA_IRQn, IRQ_PRIORITY_NORMAL);
        NVIC_ClearPendingIRQ(XDMA_IRQn);
        NVIC_EnableIRQ(XDMA_IRQn);
    }

    xdma->DMAC_CFG |= XDMA_INT_EN | XDMA_DMAC_REQ_SYNC(REQ_SYNC_ALL);
    xdma->DMAC_COM_INTSTATUS_ENABLE |= INT_MASK_ALL;
    xdma->DMAC_COM_INTSIGNAL_ENABLE |= INT_MASK_ALL;
}

static bool hal_xdma_chan_busy(uint8_t hwch)
{
    return !!(xdma->DMAC_CHEN_L & (1 << hwch));
}

int hal_xdma_m2m_trans(uint32_t src_addr, uint32_t dst_addr, uint32_t length, void *hdr)
{
    int hwch = 0;
    uint32_t lock;
    uint32_t reg_val;
    uint32_t irq_mask = 0;
    uint32_t tsize;

    hal_xdma_open(hdr);

    for (hwch = 0; hwch < 6; hwch++) {
        if (!hal_xdma_chan_busy(hwch)) {
            xdma->CH[hwch].INTCLEAR_L = INT_MASK_ALL;
            break;
        }
    }

    tsize = length % 8 == 0 ? (length / 8 - 1) : (length / 8);

    reg_val = xdma->CH[hwch].CFG_L;
    reg_val &= ~(XDMA_SRC_MULTBLK_TYPE_MASK | XDMA_DST_MULTBLK_TYPE_MASK);
    xdma->CH[hwch].CFG_L = reg_val;

    reg_val = xdma->CH[hwch].CFG_H;
    reg_val &= ~(XDMA_TT_FC_MASK | XDMA_HS_SEL_SRC | XDMA_HS_SEL_DST);
    reg_val |= XDMA_SRC_OSR_LMT(3) | XDMA_DST_OSR_LMT(3);
    xdma->CH[hwch].CFG_H = reg_val;

    xdma->CH[hwch].SAR_L = ADDR_CPU_TO_DEV(src_addr);
    xdma->CH[hwch].DAR_L = ADDR_CPU_TO_DEV(dst_addr);
    xdma->CH[hwch].BLOCK_TS = tsize;

    xdma->CH[hwch].CTL_L = XDMA_SRC_TR_WIDTH(3) |
                           XDMA_DST_TR_WIDTH(3) |
                           XDMA_SRC_MSIZE(3) |
                           XDMA_DST_MSIZE(3) |
                           XDMA_AR_CACHE(2) |
                           XDMA_AW_CACHE(2) |
                           0;

    xdma->CH[hwch].CTL_H = XDMA_ARLEN_EN |
                           XDMA_AWLEN_EN |
                           XDMA_ARLEN(15) |
                           XDMA_AWLEN(15) |
                           XDMA_IOC_BLKTFR |
                           0;

    if (hdr != NULL) {
        irq_mask = XDMA_ENABLE_DMA_TFR_DONE_INTSTAT |
                   XDMA_ENABLE_SRC_DEC_ERR_INTSTAT |
                   XDMA_ENABLE_DST_DEC_ERR_INTSTAT |
                   XDMA_ENABLE_SRC_SLV_ERR_INTSTAT |
                   XDMA_ENABLE_DST_SLV_ERR_INTSTAT;
        handler = hdr;
    } else {
        irq_mask = 0;
    }

    xdma->CH[hwch].INTSIGNAL_ENABLE_L = irq_mask;
    xdma->CH[hwch].INTSTATUS_ENABLE_L = irq_mask;

    lock = int_lock();
    reg_val = xdma->DMAC_CHEN_L;
    reg_val |= 1 << (hwch + 8);
    reg_val |= 1 << (hwch);
    xdma->DMAC_CHEN_L = reg_val;
    int_unlock(lock);

    if (hdr == NULL) {
        uint32_t timeout = MS_TO_FAST_TICKS(500);
        uint32_t time_start = hal_fast_sys_timer_get();
        while ((xdma->DMAC_CHEN_L & (1 << hwch))) {
            if (hal_fast_sys_timer_get() - time_start > timeout) {
                ASSERT(false, "XDMA CH[%d] FREE FAILED!!!", hwch);
            }
        }

        hal_xdma_close();
    }

    return HAL_DMA_OK;
}

void hal_dma_boot_memcpy(uint32_t src_addr, uint32_t dst_addr, uint32_t length)
{
    uint8_t hwch = 0;
    uint32_t lock;
    uint32_t reg_val;
    uint32_t tsize;

    hal_cmu_xdma_clock_enable((uint32_t)xdma);

    xdma->DMAC_CFG = 0;
    xdma->DMAC_CFG |= XDMA_DMAC_EN;
    xdma->DMAC_COM_INTCLEAR = INT_MASK_ALL;

    xdma->DMAC_CFG |= XDMA_INT_EN | XDMA_DMAC_REQ_SYNC(REQ_SYNC_ALL);
    xdma->DMAC_COM_INTSTATUS_ENABLE |= INT_MASK_ALL;
    xdma->DMAC_COM_INTSIGNAL_ENABLE |= INT_MASK_ALL;

    tsize = (length % 8 == 0) ? (length / 8 - 1) : (length / 8);

    reg_val = xdma->CH[hwch].CFG_L;
    reg_val &= ~(XDMA_SRC_MULTBLK_TYPE_MASK | XDMA_DST_MULTBLK_TYPE_MASK);
    xdma->CH[hwch].CFG_L = reg_val;

    reg_val = xdma->CH[hwch].CFG_H;
    reg_val &= ~(XDMA_TT_FC_MASK | XDMA_HS_SEL_SRC | XDMA_HS_SEL_DST);
    reg_val |= XDMA_SRC_OSR_LMT(3) | XDMA_DST_OSR_LMT(3);
    xdma->CH[hwch].CFG_H = reg_val;

    xdma->CH[hwch].SAR_L = ADDR_CPU_TO_DEV(src_addr);
    xdma->CH[hwch].DAR_L = ADDR_CPU_TO_DEV(dst_addr);
    xdma->CH[hwch].BLOCK_TS = tsize;

    xdma->CH[hwch].CTL_L = XDMA_SRC_TR_WIDTH(3) |
                              XDMA_DST_TR_WIDTH(3) |
                              XDMA_SRC_MSIZE(3) |
                              XDMA_DST_MSIZE(3) |
                              XDMA_AR_CACHE(2) |
                              XDMA_AW_CACHE(2) |
                              0;

    xdma->CH[hwch].CTL_H = XDMA_ARLEN_EN |
                              XDMA_AWLEN_EN |
                              XDMA_ARLEN(15) |
                              XDMA_AWLEN(15) |
                              XDMA_IOC_BLKTFR |
                              0;

    xdma->CH[hwch].INTSIGNAL_ENABLE_L = 0;
    xdma->CH[hwch].INTSTATUS_ENABLE_L = 0;

    lock = int_lock();
    reg_val = xdma->DMAC_CHEN_L;
    reg_val |= 1 << (hwch + 8);
    reg_val |= 1 << (hwch);
    xdma->DMAC_CHEN_L = reg_val;
    int_unlock(lock);

    uint32_t timeout = MS_TO_FAST_TICKS(500);
    uint32_t time_start = hal_fast_sys_timer_get();
    while ((xdma->DMAC_CHEN_L & (1 << hwch))) {
        if (hal_fast_sys_timer_get() - time_start > timeout) {
            ASSERT(false, "XDMA CH[%d] FREE FAILED!!!", hwch);
        }
    }

    hal_cmu_xdma_clock_disable((uint32_t)xdma);

    return;
}

#endif
