#include "cmsis_os.h"
#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "cmsis_nvic.h"
//#include "hal_timer_raw.h"
#include "hal_uart.h"
#include "hal_cmu.h"
#include "hal_bootmode.h"
#include "hal_iomux.h"
#include "pmu.h"
#include "app_thread.h"
#include "Knowles_mic_communication.h"
#include "tgt_hardware.h"

//#define USE_UART0

#define WAIT_TRACE_TIMEOUT                      MS_TO_TICKS(200)
#define TIMEOUT_INFINITE                        ((uint32_t)-1)

static uint32_t send_timeout = MS_TO_TICKS(100);
static uint32_t recv_timeout = MS_TO_TICKS(100);

static const struct HAL_UART_CFG_T uart_cfg = {
    HAL_UART_PARITY_NONE,
    HAL_UART_STOP_BITS_2,
    HAL_UART_DATA_BITS_8,
    HAL_UART_FLOW_CONTROL_NONE, // RTC/CTS pins might be unavailable for some chip packages
    HAL_UART_FIFO_LEVEL_1_2,
    HAL_UART_FIFO_LEVEL_1_2,
#ifdef CHIP_BEST2300P
    921600,
#else
    115200,
#endif
    true,
    false,
    false,
};
#ifdef USE_UART0
static const enum HAL_UART_ID_T comm_uart = HAL_UART_ID_0;
#else
#ifdef CHIP_BEST2300P
static const enum HAL_UART_ID_T comm_uart = HAL_UART_ID_2;
#else
static const enum HAL_UART_ID_T comm_uart = HAL_UART_ID_1;
#endif
#endif
static volatile enum UART_DMA_STATE uart_dma_rx_state = UART_DMA_IDLE;
static volatile uint32_t uart_dma_rx_size = 0;
static bool uart_opened = false;
static volatile bool cancel_xfer = false;
static uint32_t POSSIBLY_UNUSED xfer_err_time = 0;
static uint32_t POSSIBLY_UNUSED xfer_err_cnt = 0;

static void POSSIBLY_UNUSED uart_break_handler(void)
{
    TRACE(0,"****** Handle break ******");

    cancel_xfer = true;
    hal_uart_stop_dma_recv(comm_uart);
    hal_uart_stop_dma_send(comm_uart);
    uart_dma_rx_state = UART_DMA_ERROR;
}

static void uart_rx_dma_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    if (status.BE) {
        uart_break_handler();
        return;
    }

    // The DMA transfer has been cancelled
    if (uart_dma_rx_state != UART_DMA_START) {
        return;
    }

    uart_dma_rx_size = xfer_size;
    if (dma_error || status.FE || status.OE || status.PE || status.BE) {
        TRACE(2,"UART-RX Error: dma_error=%d, status=0x%08x", dma_error, status.reg);
        uart_dma_rx_state = UART_DMA_ERROR;
    } else {
        TRACE(1,"UART-RX OK: rx_size=%d", uart_dma_rx_size);
        uart_dma_rx_state = UART_DMA_DONE;
    }
}

static void POSSIBLY_UNUSED uart_set_send_timeout(unsigned int timeout)
{
    send_timeout = MS_TO_TICKS(timeout);
}

static void POSSIBLY_UNUSED uart_set_recv_timeout(unsigned int timeout)
{
    recv_timeout = MS_TO_TICKS(timeout);
}

static void POSSIBLY_UNUSED uart_recv_data_state_get(enum UART_DMA_STATE *state)
{
    *state = uart_dma_rx_state;
}

static void POSSIBLY_UNUSED uart_recv_data_reset(void)
{
    union HAL_UART_IRQ_T mask;
    mask.reg = 0;
    mask.BE = 1;
    hal_uart_irq_set_mask(comm_uart, mask);
    uart_dma_rx_state = UART_DMA_IDLE;
}

static void POSSIBLY_UNUSED uart_init_transport()
{
    union HAL_UART_IRQ_T POSSIBLY_UNUSED mask;
    struct HAL_UART_CFG_T POSSIBLY_UNUSED comm_uart_cfg;

#ifdef USE_UART0
    hal_iomux_set_uart0();
#else
#ifdef CHIP_BEST2300P
    hal_iomux_init(cfg_pinmux_uart, ARRAY_SIZE(cfg_pinmux_uart));
#else
    hal_iomux_set_uart1();
#endif
#endif
    cancel_xfer = false;
}

static void uart_configure_transport(unsigned int bps,unsigned char stop_bits)
{
    union HAL_UART_IRQ_T mask;
    struct HAL_UART_CFG_T comm_uart_cfg;

    uart_opened = false;
    memcpy(&comm_uart_cfg, &uart_cfg, sizeof(comm_uart_cfg));
    comm_uart_cfg.baud=bps;
    comm_uart_cfg.stop=(enum HAL_UART_STOP_BITS_T)(stop_bits-1);
    hal_uart_open(comm_uart, &comm_uart_cfg);
    mask.reg = 0;
    mask.BE = 1;
    mask.FE = 1;
    mask.OE = 1;
    mask.PE = 1;
    hal_uart_irq_set_dma_handler(comm_uart, uart_rx_dma_handler, NULL);
    hal_uart_irq_set_mask(comm_uart, mask);
    uart_opened = true;

    cancel_xfer = false;

    hal_uart_flush(comm_uart,0);
}

static int uart_send_data(unsigned char *buf, unsigned int len)
{
    uint32_t start;
    uint32_t sent = 0;

    start = hal_sys_timer_get();
    while (sent < len) {
        while (!cancel_xfer && !hal_uart_writable(comm_uart) &&
                hal_sys_timer_get() - start < send_timeout);
        if (cancel_xfer) {
            break;
        }
        if (hal_uart_writable(comm_uart)) {
            hal_uart_putc(comm_uart, buf[sent++]);
        } else {
            break;
        }
    }

    if (sent != len) {
        return 1;
    }

    return 0;
}

static int uart_recv_data_dma(unsigned char *buf,unsigned int expect_len,unsigned int *rlen)
{
    int ret;
    union HAL_UART_IRQ_T mask;
    uint32_t start;
    struct HAL_DMA_DESC_T dma_desc[17];
    uint32_t desc_cnt = ARRAY_SIZE(dma_desc);

    if (uart_dma_rx_state != UART_DMA_IDLE) {
        ret = -3;
        goto _exit;
    }

    uart_dma_rx_state = UART_DMA_START;
    uart_dma_rx_size = 0;

    ret = hal_uart_dma_recv(comm_uart, buf, expect_len, &dma_desc[0], &desc_cnt);
    if (ret) {
        uart_dma_rx_state = UART_DMA_ERROR;
        goto _exit;
    }

    mask.reg = 0;
    mask.BE = 1;
    mask.FE = 1;
    mask.OE = 1;
    mask.PE = 1;
    //mask.RT = 1;
    hal_uart_irq_set_mask(comm_uart, mask);

    start = hal_sys_timer_get();
    while (uart_dma_rx_state == UART_DMA_START && !cancel_xfer &&
            (recv_timeout == TIMEOUT_INFINITE || hal_sys_timer_get() - start < recv_timeout));

    if (cancel_xfer) {
        ret = -14;
        goto _exit;
    }
    if (uart_dma_rx_state == UART_DMA_START) {
        hal_uart_stop_dma_recv(comm_uart);
        ret = -15;
        goto _exit;
    }
    if (uart_dma_rx_state != UART_DMA_DONE) {
        ret = -2;
        goto _exit;
    }

    ret = 0;
    *rlen = uart_dma_rx_size;

_exit:
    mask.reg = 0;
    mask.BE = 1;
    hal_uart_irq_set_mask(comm_uart, mask);
    //TRACE(0,"RX");
    //DUMP8("%02x ",buf,uart_dma_rx_size);
    uart_dma_rx_state = UART_DMA_IDLE;

//_no_state_exit:
    return ret;

}

static void uart_cancel_transfer(void)
{
    hal_uart_flush(comm_uart,0);
}

void smart_mic_uart_init_transport()
{
    uart_init_transport();
}

void smart_mic_uart_configure_transport(unsigned int bps,unsigned char stop_bits)
{
    uart_configure_transport(bps,stop_bits);
}

int smart_mic_send_data(unsigned char *buf, unsigned int len)
{
    if (cancel_xfer) {
        TRACE(1,"%s cancel_xfer", __func__);
        return -1;
    }
    return uart_send_data(buf, len);
}

int smart_mic_recv_data(unsigned char *buf, unsigned int len,unsigned int *rlen)
{
    if (cancel_xfer) {
        TRACE(1,"%s cancel_xfer", __func__);
        return -1;
    }
    return uart_recv_data_dma(buf, len, rlen);
}

void smart_mic_cancel_input(void)
{
    uart_cancel_transfer();
}



