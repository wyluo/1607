#include "cmsis_os2.h"
#include "cmsis_os.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "kfifo.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define UART_DMA_BUFSIZE 512
#define UART_FRAME_BUFSIZE 512
#define UART_FIFO_BUFSIZE 512
#define PRINTF_BUF_LEN 87

static struct HAL_UART_CFG_T uart_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_4, ///< other fifo_level may works
    .clk_div = HAL_UART_CLK_DIV_DEFAULT,
    .baud = 9600,
    .dma_rx = true,
    .dma_tx = true,
    .dma_rx_stop_on_err = false,
};

static enum HAL_UART_ID_T uart_id = HAL_UART_ID_1; ///< @see enum HAL_UART_ID_T
static struct kfifo uart_fifo;
static char uart_fifo_buf[UART_FIFO_BUFSIZE];
static char uart_dma_buf[UART_DMA_BUFSIZE];
static char temp_buf[PRINTF_BUF_LEN];

static osThreadId mcu_msg_tid;
static osSemaphoreId_t uart_sem;

void uart_tx_handle(const void *buf, int len)
{
    if (!uart_cfg.dma_tx) {
        int i;
        for (i = 0; i < len; i++) {
            hal_uart_blocked_putc(uart_id, *((char *)buf + i));
        }
    } else {
        hal_uart_dma_send(uart_id, (const unsigned char *)buf, len, NULL, NULL);
    }
}

static void uart_rx_handle(void)
{
    unsigned int ret;
    int len = 0, count = 0;
    char buf[UART_FRAME_BUFSIZE];

    memset(buf, 0, UART_FRAME_BUFSIZE);

    ret = kfifo_get(&uart_fifo, (unsigned char *)&len, sizeof(int));
    if (ret != sizeof(int) || len <= 0) {
        TRACE(0, "kfifo_get len error\r\n");
        return;
    }

    len = MIN(len, sizeof(buf) - 1);
    ret = kfifo_get(&uart_fifo, (unsigned char *)buf, len);
    if (ret <= 0 || ret > len) {
        TRACE(0, "kfifo_get data error\r\n");
        return;
    }
    TRACE(0,"RX LEN =%d", len);
#if 1
    count = len / PRINTF_BUF_LEN;
    for (int i = 0; i< count; i++) {
        memcpy(temp_buf, buf + i * PRINTF_BUF_LEN , PRINTF_BUF_LEN);
        TRACE(0, "rx: %s", temp_buf);
    }
    TRACE(0, "rx: %s", buf + count * PRINTF_BUF_LEN);
#else
    TRACE(0, "rx: %s", buf);
#endif
}

static void uart_rx_start(void)
{
    struct HAL_DMA_DESC_T dma_desc_rx;
    unsigned int desc_cnt = 1;
    union HAL_UART_IRQ_T mask;

    mask.reg = 0;
    mask.BE = 0;
    mask.FE = 0;
    mask.OE = 0;
    mask.PE = 0;
    mask.RT = 1;

    hal_uart_dma_recv_mask(uart_id, (uint8_t *)uart_dma_buf, UART_DMA_BUFSIZE, &dma_desc_rx, &desc_cnt, &mask);
}

static void uart_dma_rx_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    if (dma_error != 0 || xfer_size == 0) {
        TRACE(0, "dma error: %d, xfer_size: %d\r\n", dma_error, xfer_size);
        return;
    }
    // printf("dma rxlen: %d\r\n", xfer_size);
    kfifo_put(&uart_fifo, (unsigned char *)&xfer_size, sizeof(xfer_size));
    kfifo_put(&uart_fifo, (unsigned char *)uart_dma_buf, xfer_size);
    osSemaphoreRelease(uart_sem);
    uart_rx_start();
}


static void hal_set_uart_iomux(enum HAL_UART_ID_T uart_id)
{
    if (uart_id == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
    } else if (uart_id == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
    } else {
        hal_iomux_set_uart2();
    }
}

static void bes_recv_mcu_msg_task(const void *arg) {
    while (1) {
        osSemaphoreAcquire(uart_sem, osWaitForever);
        uart_rx_handle();
    }

    osThreadExit();
}

osThreadDef(bes_recv_mcu_msg_task, osPriorityAboveNormal, 1, (4*1024), "mcu_msg");

void msg_uart_init(void)
{
    TRACE(0, "%s \r\n",__func__);
    hal_set_uart_iomux(uart_id);
    hal_uart_open(uart_id, &uart_cfg);
    hal_uart_irq_set_dma_handler(uart_id, uart_dma_rx_handler, NULL);

    memset(uart_fifo_buf, 0, UART_FIFO_BUFSIZE);
    memset(uart_dma_buf, 0, UART_DMA_BUFSIZE);

    kfifo_init(&uart_fifo, (unsigned char *)uart_fifo_buf, UART_FIFO_BUFSIZE);

    uart_sem = osSemaphoreNew(1, 0, NULL);
    uart_rx_start();

    mcu_msg_tid = osThreadCreate(osThread(bes_recv_mcu_msg_task), NULL);
    ASSERT(mcu_msg_tid != NULL, "Failed to create mcu msg console Thread");
}
