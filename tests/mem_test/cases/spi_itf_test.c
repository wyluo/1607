/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#if defined(SPI_TEST)
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_spi.h"
#include "hal_analogif.h"
#include "mem_test.h"

#define SPI_WAIT_TIME (20)
#define SPI_WAIT_DLY  (2)
#define SPI_WAIT_CNT  (SPI_WAIT_TIME/SPI_WAIT_DLY)

static POSSIBLY_UNUSED const struct HAL_SPI_CFG_T spi_cfg = {
    .rate           = 1000000,
    .clk_delay_half = true,
    .clk_polarity   = true,
    .slave          = false,
    .dma_rx         = true,
    .dma_tx         = true,
    .rx_sep_line    = false,
    .ext_dss_rw     = false,
    .skip_en        = false,
    .cs             = 0,
    .tx_bits        = 8,
    .rx_bits        = 8,
    .rx_frame_bits  = 0,
    .samp_delay     = 0,
};

static uint32_t spi_dma_txcnt = 0;
static uint32_t spi_dma_rxcnt = 0;

static void spi_dma_send_handler(int error)
{
    spi_dma_txcnt++;
    TRACE(1, "send handler: error=%d, txcnt=%d", error, spi_dma_txcnt);
}

static void spi_dma_recv_handler(int error)
{
    spi_dma_rxcnt++;
    TRACE(1, "recv handler: error=%d, rxcnt=%d", error, spi_dma_rxcnt);
}

static int spi_irq_test(const struct HAL_SPI_CFG_T *cfg)
{
    int r  = 0;
    uint8_t tx_buf[] = {0x11,0x22,0x33,0x44};
    uint8_t rx_buf[] = {1,2,3,4};
    uint8_t cmd_buf[] = {0x9F,0,0,0};
    bool send_enable = false, recv_enable = false;
    volatile uint32_t spi_timeout = 0;
    uint32_t tx_len = 0, rx_len = 0 ,cmd_len = 0;
    int k = 0;

    TRACE(1, "%s: start", __func__);

#ifdef SPI_SEND
    send_enable = true;
#endif
#ifdef SPI_RECV
    recv_enable = true;
#endif
    tx_len = 4;
    cmd_len = 4;
    rx_len = cmd_len;
    (void)rx_len;

    spi_dma_txcnt = 0;
    spi_dma_rxcnt = 0;

    if (send_enable) {
        TRACE(1, "spi send: tx_buf=%x, tx_len=%d", (uint32_t)tx_buf, tx_len);
        r = hal_spi_dma_send((const void *)tx_buf, tx_len, spi_dma_send_handler);
        if (r) {
            TRACE(1, "spi send failed %d", r);
            return 1;
        }
    }
    if (recv_enable) {
        TRACE(1, "cmd_buf: %02X, %02X, %02X, %02X", cmd_buf[0], cmd_buf[1], cmd_buf[2], cmd_buf[3]);
        TRACE(1, "rx_buf : %02X, %02X, %02X, %02X", rx_buf[0], rx_buf[1], rx_buf[2], rx_buf[3]);
        TRACE(1, "spi recv: cmd_buf=%x, cmd_len=%d", (uint32_t)cmd_buf, cmd_len);
        r = hal_spi_dma_recv((const void *)cmd_buf, rx_buf, cmd_len, spi_dma_recv_handler);
        if (r) {
            TRACE(1, "spi recv failed %d", r);
            return 2;
        }
    }
    //TRACE(1, "wait dma done ...");
    spi_timeout = SPI_WAIT_CNT;
    while (1) {
        if (send_enable && recv_enable) {
            if ((spi_dma_txcnt > 0) && (spi_dma_rxcnt > 0)) {
                TRACE(1, "spi tx/rx irq done");
                k = 3;
                break;
            }
        } else {
            if (send_enable) {
                if (spi_dma_txcnt > 0) {
                    TRACE(1, "spi tx irq done");
                    k = 1;
                    break;
                }
            }
            if (recv_enable) {
                if (spi_dma_rxcnt > 0) {
                    TRACE(1, "spi rx irq done");
                    k = 2;
                    break;
                }
            }
        }

        if (spi_timeout == 0) {
            TRACE(1, "wait spi irq timeout: %d ms", SPI_WAIT_TIME);
            break;
        }
        spi_timeout--;
        hal_sys_timer_delay(MS_TO_TICKS(2));
    }

    if (recv_enable) {
        TRACE(1, "cmd_buf: %02X, %02X, %02X, %02X", cmd_buf[0], cmd_buf[1], cmd_buf[2], cmd_buf[3]);
        TRACE(1, "rx_buf : %02X, %02X, %02X, %02X", rx_buf[0], rx_buf[1], rx_buf[2], rx_buf[3]);
    }

    switch (k) {
    case 1:
        TRACE(1, "========> SPI TX IRQ TEST SUCCESS");
        break;
    case 2:
        TRACE(1, "========> SPI RX IRQ TEST SUCCESS");
        break;
    case 3:
        TRACE(1, "========> SPI TX/RX IRQ TEST SUCCESS");
        break;
    default:
        TRACE(1, "========> SPI IRQ TEST FAILED ###");
        return 3;
        break;
    }
    return 0;
}

int spi_interrupt_test(void *arguments)
{
    int err = 0;

    TRACE(1, "%s: start", __func__);

    err = hal_spi_open(&spi_cfg);
    if (err) {
        goto _end;
    }

#ifdef SPI_LOOP
    while (1)
#endif
    {
        err = spi_irq_test(&spi_cfg);
        if (err) {
            goto _end;
        }
    }

_end:
    hal_spi_close(spi_cfg.cs);
    return err;
}

MTEST_CASE_DEF(spi_irq_test_inst,
    "SPI_IRQ_TEST",
    MTEST_MODULE_SPI,
    MTEST_CASE_SPI_IRQ,
    MTEST_ERRCODE_SPI,
    spi_interrupt_test,
    NULL,
    NULL);

int spi_itf_test(void *arguments)
{
    int err = 0;
    uint32_t time;

    TRACE(1, "%s: start", __func__);

//    hal_iomux_set_spi();

    time = hal_sys_timer_get();

    err = hal_analogif_open();

    TRACE(3, "SPI test total time=%d us", TICKS_TO_US(hal_sys_timer_get() - time));

    return err;
}

MTEST_CASE_DEF(spi_itf_test_inst,
    "SPI_ITF_TEST",
    MTEST_MODULE_SPI,
    MTEST_CASE_PMU_ITF,
    MTEST_ERRCODE_SPI,
    spi_itf_test,
    NULL,
    NULL);

#endif

