/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "analog.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "pmu.h"
#include "safe_queue.h"
#include "string.h"
#include "usb_cdc.h"

#define UART_RX_STEP                    (64 * 2)

#define UART_CMD_WAKE_LOCK              HAL_CPU_WAKE_LOCK_USER_11

#define ALIGNED4                        ALIGNED(4)

enum UART_CMD_T {
    UART_CMD_TERM_CONN                  = 0,
    UART_CMD_TERM_DISCONN,
    UART_CMD_SET_LINE_CODING,
    UART_CMD_USB_RX_BREAK_START,
    UART_CMD_USB_RX_BREAK_STOP,
    UART_CMD_UART_RX_BREAK,
    UART_CMD_USB_TX_DONE,
    UART_CMD_USB_RX_DONE,
    UART_CMD_UART_TX_DONE,
    UART_CMD_UART_RX_DONE,

    UART_CMD_QTY,
};

static const struct USB_SERIAL_CFG_T cdc_cfg;

struct USB_SERIAL_LINE_CODING_T uart_line_coding = {
    .rate = 921600,
    .stop_bits = USB_SERIAL_STOP_BITS_1,
    .parity = USB_SERIAL_PARITY_NONE,
    .data_bits = 8,
};

static struct HAL_UART_CFG_T uart_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_2,
    .baud = 921600,
    .dma_rx = true,
    .dma_tx = true,
    .dma_rx_stop_on_err = false,
};

static union HAL_UART_IRQ_T uart_irq_mask;

static enum HAL_UART_ID_T uart_id = HAL_UART_ID_0;

ALIGNED4
static uint8_t usb_rx_buf[64 * 4];
ALIGNED4
static uint8_t usb_tx_buf[64 * 4];

static uint8_t uart_rx_buf[64 * 16];
static uint8_t uart_tx_buf[sizeof(usb_tx_buf)];

static struct HAL_DMA_DESC_T uart_rx_desc[(sizeof(uart_rx_buf) + (UART_RX_STEP - 1)) / UART_RX_STEP];
static struct HAL_DMA_DESC_T uart_tx_desc[(sizeof(uart_tx_buf) + (HAL_UART_DMA_TRANSFER_STEP - 1)) / HAL_UART_DMA_TRANSFER_STEP];

static uint32_t usb_rx_size;
static bool usb_sending;

static uint32_t uart_rx_rpos;
static uint32_t uart_rx_wpos;

static bool uart_rx_empty = true;
static bool uart_sending;

static bool term_connected;

static uint16_t usb_break_ms;
static HWTIMER_ID usb_rx_break_timer;

#define CMD_LIST_SIZE                   30
static uint32_t cmd_list[CMD_LIST_SIZE];
static uint32_t cmd_watermark;
static struct SAFE_QUEUE_T cmd_queue;

#define EXTRACT_CMD(d)                  ((d) & 0xFF)
#define EXTRACT_SEQ(d)                  (((d) >> 8) & 0xFF)
#define EXTRACT_ARG(d)                  (((d) >> 16) & 0xFF)
#define MAKE_QUEUE_DATA(c, s, a)        (((c) & 0xFF) | ((s) & 0xFF) << 8 | ((a) & 0xFF) << 16)
STATIC_ASSERT(UART_CMD_QTY <= 0xFF, "uart cmd num exceeds size in queue");

static void uart_start_rx(void);

static void usb_uart_enqueue_cmd(uint32_t data)
{
    int ret;
    uint32_t mark;

    ret = safe_queue_put(&cmd_queue, data);
    ASSERT(ret == 0 || safe_queue_dump(&cmd_queue), "%s: cmd queue overflow", __FUNCTION__);

    hal_cpu_wake_lock(UART_CMD_WAKE_LOCK);

    mark = safe_queue_watermark(&cmd_queue);
    if (mark > cmd_watermark) {
        cmd_watermark = mark;
        TR_INFO(0, "%s: new watermark %u", __FUNCTION__, mark);
    }
}

static void usb_uart_enqueue_unique_cmd(enum UART_CMD_T cmd, uint8_t seq, uint8_t arg)
{
    uint32_t last;
    uint32_t cur;
    uint32_t lock;
    bool enqueue = true;

    cur = MAKE_QUEUE_DATA(cmd, seq, arg);

    lock = int_lock();
    if (safe_queue_peek(&cmd_queue, -1, &last) == 0) {
        if (last == cur) {
            enqueue = false;
        }
    }
    int_unlock(lock);

    if (enqueue) {
        usb_uart_enqueue_cmd(cur);
    } else {
        TR_INFO(0, "%s: Skip duplicate cmd %d", __FUNCTION__, cmd);
    }
}

static void usb_break_handler(uint16_t ms)
{
    if (ms) {
        usb_break_ms = ms;
        usb_uart_enqueue_unique_cmd(UART_CMD_USB_RX_BREAK_START, 0, 0);
    } else {
        usb_uart_enqueue_unique_cmd(UART_CMD_USB_RX_BREAK_STOP, 0, 0);
    }
    TR_INFO(0, "USB rx break: %u ms", ms);
}

static void usb_tx_handler(const void *data, uint32_t size, int error)
{
    //TR_INFO(0, "%s: size=%u error=%d", __func__, size, error);

    if (error) {
        TR_ERROR(0, "*** ERROR: %s: size=%u error=%d", __func__, size, error);
    }
    usb_uart_enqueue_unique_cmd(UART_CMD_USB_TX_DONE, 0, 0);
}

static void usb_rx_handler(const void *data, uint32_t size, int error)
{
    //TR_INFO(0, "%s: size=%u error=%d", __func__, size, error);

    if (error) {
        TR_ERROR(0, "*** ERROR: %s: size=%u error=%d", __func__, size, error);
    }
    usb_rx_size = size;
    usb_uart_enqueue_unique_cmd(UART_CMD_USB_RX_DONE, 0, 0);
}

static void usb_start_rx(void)
{
    int result;

    usb_rx_size = 0;
    result = usb_serial_direct_recv(usb_rx_buf, sizeof(usb_rx_buf), 0, NULL, usb_rx_handler);
    ASSERT(result == 0, "Failed to start usb serial rx: %d", result);
}

static void usb_uart_state_handler(enum USB_SERIAL_STATE_EVENT_T event)
{
    TR_INFO(0, "%s: event=%d", __func__, event);

    if (event == USB_SERIAL_STATE_TERMINAL_CONNECTED) {
        usb_uart_enqueue_unique_cmd(UART_CMD_TERM_CONN, 0, 0);
    } else if (event == USB_SERIAL_STATE_TERMINAL_DISCONNECTED ||
            event == USB_SERIAL_STATE_RESET ||
            event == USB_SERIAL_STATE_DISCONNECT) {
        usb_uart_enqueue_unique_cmd(UART_CMD_TERM_DISCONN, 0, 0);
    }
}

static int usb_uart_get_line_coding_callback(struct USB_SERIAL_LINE_CODING_T *coding)
{
    *coding = uart_line_coding;
    return 0;
}

static int usb_uart_set_line_coding_callback(const struct USB_SERIAL_LINE_CODING_T *coding)
{
    if (coding->stop_bits != USB_SERIAL_STOP_BITS_1 && coding->stop_bits != USB_SERIAL_STOP_BITS_2) {
        return 1;
    }

    if (coding->parity != USB_SERIAL_PARITY_NONE && coding->parity != USB_SERIAL_PARITY_ODD &&
            coding->parity != USB_SERIAL_PARITY_EVEN) {
        return 2;
    }

    if (coding->data_bits < 5 || coding->data_bits > 8) {
        return 3;
    }

    uart_line_coding = *coding;

    TR_INFO(0, "%s: rate=%u stop_bits=%u parity=%u data_bits=%u",
        __func__, coding->rate, (coding->stop_bits == USB_SERIAL_STOP_BITS_1) ? 1 : 2, coding->parity, coding->data_bits);

    return 0;
}

static void uart_rx_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    //TR_INFO(0, "%s: xfer_size=%u dma_error=%d status=0x%04X", __func__, xfer_size, dma_error, status.reg);

    if (status.BE) {
        usb_uart_enqueue_unique_cmd(UART_CMD_UART_RX_BREAK, 0, 0);
        TR_INFO(0, "UART rx break");
    }

    if (status.RT || status.reg == 0) {
        usb_uart_enqueue_unique_cmd(UART_CMD_UART_RX_DONE, 0, 0);
    }
}

static void uart_tx_handler(uint32_t xfer_size, int dma_error)
{
    //TR_INFO(0, "%s: xfer_size=%u dma_error=%d", __func__, xfer_size, dma_error);

    if (xfer_size == 0 || dma_error) {
        TR_ERROR(0, "*** ERROR: %s: xfer_size=%u dma_error=%d", __func__, xfer_size, dma_error);
    }
    usb_uart_enqueue_unique_cmd(UART_CMD_UART_TX_DONE, 0, 0);
}

static void uart_start_rx(void)
{
    int ret;
    uint32_t desc_cnt;

    uart_rx_empty = true;
    uart_rx_rpos = 0;
    uart_rx_wpos = 0;

    desc_cnt = ARRAY_SIZE(uart_rx_desc);

    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1;
    uart_irq_mask.RT = 1;

    ret = hal_uart_dma_recv_mask_stream(uart_id, uart_rx_buf, sizeof(uart_rx_buf), uart_rx_desc, &desc_cnt, &uart_irq_mask, UART_RX_STEP);
    ASSERT(ret == 0, "Failed to start uart dma rx: %d", ret);
}

static void line_coding_to_uart_cfg(uint32_t *baud, enum HAL_UART_STOP_BITS_T *stop,
                                    enum HAL_UART_PARITY_T *parity, enum HAL_UART_DATA_BITS_T *data)
{
    uint32_t lock;

    lock = int_lock();

    *baud = uart_line_coding.rate;

    if (uart_line_coding.stop_bits == USB_SERIAL_STOP_BITS_1) {
        *stop = HAL_UART_STOP_BITS_1;
    } else if (uart_line_coding.stop_bits == USB_SERIAL_STOP_BITS_2) {
        *stop = HAL_UART_STOP_BITS_2;
    } else {
        *stop = HAL_UART_STOP_BITS_1;
        ASSERT(false, "Bad stop_bits=%u", uart_line_coding.stop_bits);
    }

    if (uart_line_coding.parity == USB_SERIAL_PARITY_NONE) {
        *parity = HAL_UART_PARITY_NONE;
    } else if (uart_line_coding.parity == USB_SERIAL_PARITY_ODD) {
        *parity = HAL_UART_PARITY_ODD;
    } else if (uart_line_coding.parity == USB_SERIAL_PARITY_EVEN) {
        *parity = HAL_UART_PARITY_EVEN;
    } else {
        ASSERT(false, "Bad parity=%u", uart_line_coding.parity);
    }

    if (uart_line_coding.data_bits < 5 || uart_line_coding.data_bits > 8) {
        ASSERT(false, "Bad data_bits=%u", uart_line_coding.data_bits);
    }
    *data = HAL_UART_DATA_BITS_5 + (uart_line_coding.data_bits - 5);

    int_unlock(lock);
}

static void usb_rx_break_timer_handler(void *param)
{
    usb_uart_enqueue_unique_cmd(UART_CMD_USB_RX_BREAK_STOP, 0, 0);
}

static void usb_uart_start(void)
{
    uint32_t baud;
    enum HAL_UART_STOP_BITS_T stop;
    enum HAL_UART_PARITY_T parity;
    enum HAL_UART_DATA_BITS_T data;
    int ret;

    TR_INFO(0, "usb_uart starts");

    safe_queue_init(&cmd_queue, cmd_list, CMD_LIST_SIZE);

    usb_rx_break_timer = hwtimer_alloc(usb_rx_break_timer_handler, NULL);
    ASSERT(usb_rx_break_timer, "Failed to alloc usb rx break timer");

    line_coding_to_uart_cfg(&baud, &stop, &parity, &data);

    uart_cfg.baud = baud;
    uart_cfg.stop = stop;
    uart_cfg.parity = parity;
    uart_cfg.data = data;
    ret = hal_uart_open(uart_id, &uart_cfg);
    ASSERT(ret == 0, "Failed to open uart: %d", ret);

    hal_uart_irq_set_dma_handler(uart_id, uart_rx_handler, uart_tx_handler);

    ret = usb_serial_open(&cdc_cfg);
    ASSERT(ret == 0, "Failed to open usb serial: %d", ret);

    usb_serial_flush_recv_buffer();
}

static void usb_uart_cmd_term_connected(void)
{
    if (term_connected) {
        hal_uart_stop_dma_recv(uart_id);
        hal_uart_stop_dma_send(uart_id);
        uart_sending = false;

        uart_irq_mask.reg = 0;
        hal_uart_irq_set_mask(uart_id, uart_irq_mask);
    } else {
        term_connected = true;
        usb_serial_init_xfer(USB_SERIAL_XFER_TYPE_ALL);
        usb_start_rx();
    }
    hwtimer_stop(usb_rx_break_timer);
    hal_uart_break_clear(uart_id);
    uart_start_rx();
}

static void usb_uart_cmd_term_disconnected(void)
{
    hal_uart_stop_dma_recv(uart_id);
    hal_uart_stop_dma_send(uart_id);
    uart_sending = false;

    uart_irq_mask.reg = 0;
    hal_uart_irq_set_mask(uart_id, uart_irq_mask);

    usb_serial_cancel_recv();
    usb_serial_cancel_send();
    usb_sending = false;

    hwtimer_stop(usb_rx_break_timer);

    hal_uart_break_clear(uart_id);

    usb_rx_size = 0;
    uart_rx_empty = true;
    term_connected = false;
}

static void usb_uart_cmd_set_line_coding(void)
{
    uint32_t baud;
    enum HAL_UART_STOP_BITS_T stop;
    enum HAL_UART_PARITY_T parity;
    enum HAL_UART_DATA_BITS_T data;
    int ret;

    line_coding_to_uart_cfg(&baud, &stop, &parity, &data);

    if (term_connected) {
        hal_uart_stop_dma_recv(uart_id);
        hal_uart_stop_dma_send(uart_id);
        uart_sending = false;
    }

    hal_uart_close(uart_id);

    uart_cfg.baud = baud;
    uart_cfg.stop = stop;
    uart_cfg.parity = parity;
    uart_cfg.data = data;
    ret = hal_uart_open(uart_id, &uart_cfg);
    if (ret) {
        uart_cfg.baud = 921600;
        uart_cfg.stop = HAL_UART_STOP_BITS_1;
        uart_cfg.parity = HAL_UART_PARITY_NONE;
        uart_cfg.data = HAL_UART_DATA_BITS_8;
        hal_uart_open(uart_id, &uart_cfg);
    }

    if (term_connected) {
        uart_start_rx();
    }

    TR_INFO(0, "%s: baud=%u stop_bits=%u parity=%u data_bits=%u",
        __func__, baud, stop + 1, parity, (data - HAL_UART_DATA_BITS_5 + 5));
}

static void usb_uart_cmd_usb_rx_break_start(void)
{
    enum E_HWTIMER_T ret;

    if (!term_connected) {
        return;
    }

    hal_uart_break_set(uart_id);
    if (usb_break_ms != 0xFFFF) {
        hwtimer_stop(usb_rx_break_timer);
        ret = hwtimer_start(usb_rx_break_timer, MS_TO_TICKS(usb_break_ms));
        ASSERT(ret == E_HWTIMER_OK, "Failed to start break timer: %d", ret);
    }
}

static void usb_uart_cmd_usb_rx_break_stop(void)
{
    hal_uart_break_clear(uart_id);
}

static void usb_uart_cmd_uart_rx_break(void)
{
    usb_serial_send_break();
    TR_INFO(0, "%s: Send break to usb", __func__);
}

static void usb_uart_process_usb_rx_uart_tx(void)
{
    uint32_t desc_cnt;
    uint32_t rx_size;
    int ret;

    rx_size = usb_rx_size;

    if (rx_size > 0 && !uart_sending) {
        memcpy(uart_tx_buf, usb_rx_buf, rx_size);
        desc_cnt = ARRAY_SIZE(uart_tx_desc);
        uart_sending = true;
        ret = hal_uart_dma_send(uart_id, uart_tx_buf, usb_rx_size, uart_tx_desc, &desc_cnt);
        if (ret) {
            TR_ERROR(0, "*** ERROR: Failed to start uart dma send: %d", ret);
            uart_sending = false;
        }
        usb_start_rx();
    }
}

static void usb_uart_process_uart_rx_usb_tx(void)
{
    uint32_t rx_size;
    uint32_t rpos, wpos;
    uint32_t len;
    int ret;

    rpos = uart_rx_rpos;
    wpos = hal_uart_get_dma_recv_addr(uart_id) - (uint32_t)uart_rx_buf;
    if ((wpos >= sizeof(uart_rx_buf)) || (wpos == rpos && uart_rx_empty)) {
        rx_size = 0;
    } else {
        if (wpos > rpos) {
            rx_size = wpos - rpos;
        } else if (wpos == rpos) {
            rx_size = sizeof(uart_rx_buf);
        } else {
            rx_size = sizeof(uart_rx_buf) + wpos - rpos;
        }
        if (rx_size > sizeof(usb_tx_buf)) {
            rx_size = sizeof(usb_tx_buf);
        } else {
            uart_rx_empty = true;
        }
    }

    if (rx_size && !usb_sending) {
        uart_rx_rpos += rx_size;
        if (uart_rx_rpos >= sizeof(uart_rx_buf)) {
            uart_rx_rpos -= sizeof(uart_rx_buf);
        }
        uart_rx_wpos = wpos;

        if (wpos > rpos) {
            len = rx_size;
        } else {
            len = sizeof(uart_rx_buf) - rpos;
            ASSERT(len <= sizeof(usb_tx_buf), "Bad len=%u: rpos=%u wpos=%u rx_size=%u tx_size=%u",
                len, rpos, wpos, sizeof(uart_rx_buf), sizeof(usb_tx_buf));
        }
        memcpy(usb_tx_buf, &uart_rx_buf[rpos], len);
        if (len < rx_size) {
            memcpy(&usb_tx_buf[len], &uart_rx_buf[0], (rx_size - len));
        }
        usb_sending = true;
        ret = usb_serial_direct_send(usb_tx_buf, rx_size, usb_tx_handler);
        if (ret) {
            TR_ERROR(0, "*** ERROR: Failed to start usb direct send: %d", ret);
            usb_sending = false;
        }
    }
}

static void usb_uart_cmd_usb_tx_done(void)
{
    usb_sending = false;
    usb_uart_process_uart_rx_usb_tx();
}

static void usb_uart_cmd_usb_rx_done(void)
{
    usb_uart_process_usb_rx_uart_tx();
}

static void usb_uart_cmd_uart_tx_done(void)
{
    uart_sending = false;
    usb_uart_process_usb_rx_uart_tx();
}

static void usb_uart_cmd_uart_rx_done(void)
{
    uint32_t wpos;

    wpos = hal_uart_get_dma_recv_addr(uart_id) - (uint32_t)uart_rx_buf;
    if (wpos != uart_rx_wpos) {
        uart_rx_empty = false;
    }

    usb_uart_process_uart_rx_usb_tx();
}

static void usb_uart_cmd_handler(void)
{
    uint32_t data;
    enum UART_CMD_T cmd;
    uint8_t POSSIBLY_UNUSED seq;
    uint8_t POSSIBLY_UNUSED arg;

    hal_cpu_wake_unlock(UART_CMD_WAKE_LOCK);

    while (safe_queue_get(&cmd_queue, &data) == 0) {
        cmd = EXTRACT_CMD(data);
        seq = EXTRACT_SEQ(data);
        arg = EXTRACT_ARG(data);

        if (cmd < UART_CMD_USB_TX_DONE || cmd > UART_CMD_UART_RX_DONE) {
            TR_INFO(0, "%s: cmd=%d seq=%d arg=%d", __FUNCTION__, cmd, seq, arg);
        }

        switch (cmd) {
        case UART_CMD_TERM_CONN:
            usb_uart_cmd_term_connected();
            break;

        case UART_CMD_TERM_DISCONN:
            usb_uart_cmd_term_disconnected();
            break;

        case UART_CMD_SET_LINE_CODING:
            usb_uart_cmd_set_line_coding();
            break;

        case UART_CMD_USB_RX_BREAK_START:
            usb_uart_cmd_usb_rx_break_start();
            break;

        case UART_CMD_USB_RX_BREAK_STOP:
            usb_uart_cmd_usb_rx_break_stop();
            break;

        case UART_CMD_UART_RX_BREAK:
            usb_uart_cmd_uart_rx_break();
            break;

        case UART_CMD_USB_TX_DONE:
            usb_uart_cmd_usb_tx_done();
            break;

        case UART_CMD_USB_RX_DONE:
            usb_uart_cmd_usb_rx_done();
            break;

        case UART_CMD_UART_TX_DONE:
            usb_uart_cmd_uart_tx_done();
            break;

        case UART_CMD_UART_RX_DONE:
            usb_uart_cmd_uart_rx_done();
            break;

        default:
            ASSERT(false, "%s: Invalid cmd %d", __FUNCTION__, cmd);
            break;
        }
    }
}

static void usb_uart_loop(void)
{
    usb_uart_cmd_handler();
}

int MAIN_ENTRY(void)
{
    hwtimer_init();
    hal_gpdma_open();

#ifdef DEBUG
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#ifdef UART1_BASE
    uart_id = HAL_UART_ID_1;
#else
#error "USB UART conflicts with TRACE UART"
#endif
#endif
#if (DEBUG_PORT == 2)
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
    uart_id = HAL_UART_ID_0;
#endif
#if (DEBUG_PORT == 3)
    hal_iomux_set_uart2();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART2);
    uart_id = HAL_UART_ID_0;
#endif
#endif

#if !defined(SIMU) && !defined(FPGA)
    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);
#endif

    pmu_open();

#if defined(CHIP_BEST2300) || defined(CHIP_BEST2300A) || defined(CHIP_BEST2300P)
#ifdef PERIPH_PLL_FREQ
    analog_aud_freq_pll_config(PERIPH_PLL_FREQ / CODEC_CMU_DIV, CODEC_PLL_DIV);
#endif
#endif

    hal_sleep_start_stats(10000, 10000);

    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_52M);
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

    usb_uart_start();

    while (1) {
        usb_uart_loop();

#ifdef RTOS
        osDelay(2);
#else
        hal_sleep_enter_sleep();
#endif
    }

    return 0;
}

static const struct USB_SERIAL_CFG_T cdc_cfg = {
    .state_callback = usb_uart_state_handler,
    .break_callback = usb_break_handler,
    .get_line_coding_callback = usb_uart_get_line_coding_callback,
    .set_line_coding_callback = usb_uart_set_line_coding_callback,
    .mode = USB_SERIAL_API_NONBLOCKING,
};

