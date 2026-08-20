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
#include "string.h"
#include "fw_linux_loader.h"
#include "rpmsg_api.h"
#include "rpmsg_mbox.h"

#include <time.h>
#include <stdio.h>

#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_uart.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "fw_hdr_uImage.h"
#ifdef RPMSG_SND_CARD_SUPPORT
#include "rpmsg_dev_snd.h"
#endif
#define UIMAGE_HDR_LOAD

#ifdef FW_LOAD_KERNEL

void fw_uart1_start(void)
{
    hal_uart_putc(HAL_UART_ID_1, 'p');
    hal_uart_putc(HAL_UART_ID_1, 'r');
    hal_uart_putc(HAL_UART_ID_1, 'e');
    hal_uart_putc(HAL_UART_ID_1, 's');
    hal_uart_putc(HAL_UART_ID_1, 's');
    hal_uart_putc(HAL_UART_ID_1, ' ');
    hal_uart_putc(HAL_UART_ID_1, 'e');
    hal_uart_putc(HAL_UART_ID_1, 'n');
    hal_uart_putc(HAL_UART_ID_1, 't');
    hal_uart_putc(HAL_UART_ID_1, 'e');
    hal_uart_putc(HAL_UART_ID_1, 'r');
    hal_uart_putc(HAL_UART_ID_1, '\n');
    TRACE(1, "%s ,wait for enter...", __FUNCTION__);
    int data = hal_uart_blocked_getc(HAL_UART_ID_1);
    while (data != '\n') {
        data = hal_uart_blocked_getc(HAL_UART_ID_1);
        hal_uart_putc(HAL_UART_ID_1, data);
        TRACE(1, "uart_id_1 getchar %d ", data);
    }
}

void fw_uart1_open(void)
{
    struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE, // HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_2,
        .baud = 921600,
        .dma_rx = false,
        .dma_tx = false,
        .dma_rx_stop_on_err = false,
    };

    hal_iomux_set_uart1();
    int ret = hal_uart_open(HAL_UART_ID_1, &uart_cfg);
    TRACE(1, "%s ,uart_id_1 ret %d ", __FUNCTION__, ret);

    // fw_uart1_start();
}

void fw_load_kernel(void)
{
    uint32_t entry;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_RET_T dma_ret;
    uint32_t remains;
    uint32_t size;

    TRACE(1, "%s", __FUNCTION__);

    fw_uart1_open();

    hal_cmu_dsp_clock_enable();
    hal_cmu_dsp_reset_clear();

    /*linux kernel will copy to this section
     *
     * -----------PSRAM_BASE + SIZE_OF_PSRAM
     * |/////////|
     * |/////////| 16M(no less than the kernel image's real size)
     * |/////////|
     * |---------| offset
     * |         |
     * |         |
     * |         |
     * |---------|PSRAM_BASE
     */
#define LINUX_IMG_OFFS (16*1024*1024)

#ifdef UIMAGE_HDR_LOAD
    uint32_t flash_addr_src = LINUX_IMG_FLASH_BASE + LINUX_IMG_FLASH_OFFS;
    struct legacy_img_hdr *hdr = (struct legacy_img_hdr *)flash_addr_src;

    struct tm *ptr;
    time_t time_samp = NTOHL(hdr->ih_time);
    ptr = localtime(&time_samp);
    TRACE_NOTS(0, "\nuImage: %s", hdr->ih_name);
    TRACE_NOTS(0, " Build time: %d-%d-%d %d:%d:%d", ptr->tm_mon + 1, ptr->tm_mday, ptr->tm_year + 1900, ptr->tm_hour, ptr->tm_min, ptr->tm_sec);

    TRACE_NOTS(0, " Magic: 0x%08x ", NTOHL(hdr->ih_magic));
    TRACE_NOTS(0, " OS: %s ", os_type_to_str(hdr->ih_os));
    TRACE_NOTS(0, " ARCH: %s ", cpu_arch_to_str(hdr->ih_arch));
    TRACE_NOTS(0, " Image type: %s ", image_type_to_str(hdr->ih_type));
    TRACE_NOTS(0, " Comp type: %s ", comp_type_to_str(hdr->ih_comp));

    TRACE_NOTS(0, " Image data size: %d ", NTOHL(hdr->ih_size));
    TRACE_NOTS(0, " Laod addr: 0x%08x ", NTOHL(hdr->ih_load));
    TRACE_NOTS(0, " Entry point: 0x%08x ", NTOHL(hdr->ih_ep));
    TRACE_NOTS(0, " hdr crc: 0x%08x \n data crc: 0x%08x \n", NTOHL(hdr->ih_hcrc), NTOHL(hdr->ih_dcrc));

    if (NTOHL(hdr->ih_magic) != IH_MAGIC) {
        TRACE_NOTS(0, "uImage check fail, please check ...0x%08x/%08x \n", (flash_addr_src - 0x10), *(uint32_t *)(flash_addr_src - 0x10));
        while (1) {

        }
    }

    remains = NTOHL(hdr->ih_size);
#endif

#if PSRAMUHS_SIZE < (32*1024*1024)
#error "psram is too small to boot the linux"
#endif
    entry = PSRAMUHS_NC_BASE + PSRAMUHS_SIZE - LINUX_IMG_OFFS;

    size = remains;

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.dst_periph = HAL_GPDMA_MEM;
    dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
    dma_cfg.handler = NULL;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_periph = HAL_GPDMA_MEM;
    dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
    dma_cfg.type = HAL_DMA_FLOW_M2M_DMA;
    dma_cfg.try_burst = false;
    dma_cfg.ch = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_LOW_PRIO);
    ASSERT(dma_cfg.ch != HAL_DMA_CHAN_NONE, "%s: Failed to get dma chan", __func__);

    dma_cfg.dst = entry;

    dma_cfg.src = (uint32_t)(flash_addr_src + sizeof(struct legacy_img_hdr));

    while (remains > 0) {
        if (remains > HAL_DMA_MAX_DESC_XFER_SIZE) {
            dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
        } else {
            dma_cfg.src_tsize = remains;
        }
        dma_ret = hal_dma_start(&dma_cfg);
        ASSERT(dma_ret == HAL_DMA_OK, "%s: Failed to start dma: %d", __func__, dma_ret);

        while (hal_dma_chan_busy(dma_cfg.ch));

        dma_cfg.dst += dma_cfg.src_tsize * 4;
        dma_cfg.src += dma_cfg.src_tsize * 4;
        remains -= dma_cfg.src_tsize;
    }

    hal_dma_sync_for_device((uint32_t *)entry, size);

    hal_dma_free_chan(dma_cfg.ch);

    /*linux kernel start with arm instructions*/
    hal_cmu_dsp_init_boot_reg(entry);

    // Stop using UART and let DSP take the control
    /* hal_trace_close(); */

    /*
     * TODO:
     * still boot linux with uart enable, just disable uart's irq,
     * for currently linux kernel doesn't have pinmux and cmu drivers,
     * not easy to startup uart
     */
    TRACE_NOTS(0, "\nStart to boot linux now...\n");

    TRACE_NOTS(0, "\nFlash check addr: 0x%08x, default config 0x%08x \n", NTOHL(hdr->ih_load), flash_addr_src);

    hal_trace_flush_buffer();

    NVIC_DisableIRQ(UART1_IRQn);

    // Stop handling any IRQs
    //int_lock();

    hal_cmu_dsp_start_cpu();
}
#endif

int fw_linux_main(void)
{
#ifdef FW_LOAD_KERNEL
    fw_load_kernel();
#endif

#ifdef RPMSG_MBTEST
    rpmsg_mbox_test();
#endif

    rpmsg_dev_slave_creat(0);
    rpmsg_regulator_driver_init();
#ifdef RPMSG_SND_CARD_SUPPORT
    rpmsg_dev_snd_driver_init();
#endif
    return 0;
}
