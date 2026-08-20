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
#include "csp_subsys.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "rx_csp_subsys_trc.h"
#include "string.h"
#include "system_subsys.h"
#include "hal_overlay_subsys.h"
#include "hal_dma.h"
#include "tool_msg.h"

#ifndef CSP_SUBSYS_FLASH_BOOT_STRUCT_ADDR
#define CSP_SUBSYS_FLASH_BOOT_STRUCT_ADDR    FLASH1_NC_BASE
#endif

extern uint32_t __csp_subsys_code_start_flash[];
extern uint32_t __csp_subsys_code_end_flash[];

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

static CSP_SUBSYS_RX_IRQ_HANDLER csp_subsys_rx_hdlr;
static CSP_SUBSYS_TX_IRQ_HANDLER csp_subsys_tx_hdlr;

#define RESET_COUNT             10

static void csp_ipc_all_chan_open(void)
{
    int ret;

#ifndef NO_CSP_SUBSYS_IPC_WHEN_OPEN
    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE1, HAL_RMT_IPC_CHAN_0, csp_subsys_rx_hdlr, csp_subsys_tx_hdlr, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
#endif

#ifdef CSP_SUBSYS_TRC_TO_MCU
    csp_subsys_trace_server_open();
#endif
}

void csp_reset_handler(uint32_t count)
{
#ifndef NO_CSP_SUBSYS_IPC_WHEN_OPEN
    hal_rmt_ipc_stop_recv(rmt_ipc_ep);
    hal_rmt_ipc_close(rmt_ipc_ep);
#endif

#ifdef CSP_SUBSYS_TRC_TO_MCU
    csp_subsys_trace_server_close();
#endif

    if (count >= RESET_COUNT) {
        hal_cmu_reset_set(HAL_CMU_AON_CSPCPU);
        csp_subsys_open(csp_subsys_rx_hdlr, csp_subsys_tx_hdlr);
        return;
    }

    csp_ipc_all_chan_open();
    TRACE(0, "csp reset count = %d", count);
}

static int subsys_loader_load_lut_table(uint32_t addr)
{
    int ret = 0;
    struct CSP_IMAGE_DESC_T *desc;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_RET_T dma_ret;
    uint32_t load_start;
    uint32_t code_start;
    uint32_t remains;
    uint32_t desc_offset;

    desc_offset = sizeof(struct boot_hdr_t) + sizeof(struct SUBSYS_IMAGE_DESC_T) + sizeof(long);
    desc = (struct CSP_IMAGE_DESC_T *)(addr + desc_offset);
    if (!desc->lut_table_addr || !desc->lut_table_size) {
        TR_INFO(0, "%s: no lut table", __func__);
        return 0;
    }

    load_start = addr + desc->csp_image_size;
    code_start = desc->lut_table_addr;
    remains = desc->lut_table_size / sizeof(uint32_t);
    if (desc->lut_table_size % sizeof(uint32_t)) {
        remains++;
    }
    TR_INFO(0, "lut_table_addr = 0x%08X, lut_table_size = %d", desc->lut_table_addr, desc->lut_table_size);

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_periph = HAL_GPDMA_MEM;
    dma_cfg.ch = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_LOW_PRIO);
    if (dma_cfg.ch == HAL_DMA_CHAN_NONE) {
        memcpy((void *)code_start, (void *)load_start, remains * sizeof(uint32_t));
    } else {
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.handler = NULL;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.src_periph = HAL_GPDMA_MEM;
        dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.type = HAL_DMA_FLOW_M2M_DMA;
        dma_cfg.try_burst = false;

        dma_cfg.dst = code_start;
        dma_cfg.src = load_start;

        while (remains > 0) {
            if (remains > HAL_DMA_MAX_DESC_XFER_SIZE) {
                dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
            } else {
                dma_cfg.src_tsize = remains;
            }
            dma_ret = hal_dma_start(&dma_cfg);
            if (dma_ret != HAL_DMA_OK) {
                TR_INFO(0, "%s: Failed to start dma: %d", __func__, dma_ret);
                ret = 1;
                break;
            }

            while (hal_dma_chan_busy(dma_cfg.ch));

            dma_cfg.dst += dma_cfg.src_tsize * 4;
            dma_cfg.src += dma_cfg.src_tsize * 4;
            remains -= dma_cfg.src_tsize;
        }

        hal_dma_free_chan(dma_cfg.ch);
    }
    return ret;
}

int csp_subsys_open(CSP_SUBSYS_RX_IRQ_HANDLER rx_hdlr, CSP_SUBSYS_TX_IRQ_HANDLER tx_hdlr)
{
    uint32_t code_start;
    POSSIBLY_UNUSED int ret;
    uint32_t entry;
    uint32_t sp;

    csp_subsys_rx_hdlr = rx_hdlr;
    csp_subsys_tx_hdlr = tx_hdlr;

    if (hal_cmu_check_csp_status()) {
        goto reopen_ipc;
    }

    sp = CSP_SUBSYS_MAILBOX_BASE;
    hal_cmu_csp_subsys_enable(sp);

#ifdef CSP_SUBSYS_FLASH_BOOT
    ret = subsys_check_boot_struct(CSP_SUBSYS_FLASH_BOOT_STRUCT_ADDR, &code_start);
    if (ret) {
        ASSERT(false, "%s: Bad subsys boot struct: %d", __func__, ret);
        return 1;
    }
#else
    uint32_t addr;
    uint32_t len;
    int check_magic;
    SUBSYS_EXEC_ADDR_CONV_CB conv_cb = NULL;

#ifdef CSP_SUBSYS_LOAD_FLASH_ADDR
    addr = CSP_SUBSYS_LOAD_FLASH_ADDR;
    len = CSP_SUBSYS_LOAD_FLASH_SIZE;
    check_magic = true;
#else
    addr = (uint32_t)__csp_subsys_code_start_flash;
    len = (uint32_t)__csp_subsys_code_end_flash - addr;
    check_magic = false;
#endif

#ifdef CP_ADDR_CPU_TO_DEV
    conv_cb = cp_addr_cpu_to_dev;
#endif

    ret = subsys_loader_load_image(addr, len, check_magic, conv_cb, &code_start);
    if (ret) {
        ASSERT(false, "%s: Failed to load subsys image: %d", __func__, ret);
        return 2;
    }

    ret = subsys_loader_load_lut_table(addr);
    if (ret) {
        ASSERT(false, "%s: Failed to load lut table: %d", __func__, ret);
        return 2;
    }
#endif

// #ifndef NO_OVERLAY
//     hal_overlay_subsys_init(addr, OVERLAY_M55, conv_cb);
// #endif

    hal_cmu_csp_reset_init();

reopen_ipc:
    csp_ipc_all_chan_open();

    hal_cmu_csp_reset_irq_enable(csp_reset_handler);

    if (!hal_cmu_check_csp_status()) {
        entry = code_start;
        hal_cmu_csp_start_cpu(sp, entry);
    }

    return 0;
}

int csp_subsys_opened(void)
{
    return hal_rmt_ipc_opened(rmt_ipc_ep);
}

int csp_subsys_close(void)
{
    TR_INFO(0, "%s", __FUNCTION__);

#ifdef CSP_SUBSYS_TRC_TO_MCU
    csp_subsys_trace_server_close();
#endif

    hal_rmt_ipc_close(rmt_ipc_ep);

    hal_cmu_csp_subsys_disable();

    hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_CP);

    return 0;
}

int csp_subsys_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int csp_subsys_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int csp_subsys_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}
