
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "cmsis_os2.h"
#include "kfifo.h"
#include "eshell.h"
#include "hal_trace.h"
#include "uart_api.h"
#include "easy_thread.h"
#include "app_user_uart_production_test.h"

#ifndef CHECK_RET_BREAK
#define eprt(fmt, args...) TRACE(0, "Err:" fmt, ##args);
#define wprt(fmt, args...) TRACE(0, "Wrn:" fmt, ##args);
#define iprt(fmt, args...) TRACE(0, fmt, ##args);
#define dprt(fmt, args...) TRACE(0, fmt, ##args);
#define CHECK_RET_BREAK(cond, fmt, args...) if(cond){ eprt(fmt, ##args); break;}
#define CHECK_RET_BREAK_I(cond, fmt, args...) if(cond){ iprt(fmt, ##args); break;}
#define CHECK_RET_RETURN(cond, ret, fmt, args...) if(cond){ eprt(fmt, ##args); return ret;}
#define CHECK_RET_RETURN_NULL(cond, fmt, args...) if(cond){ eprt(fmt, ##args); return;}
#endif

static osSemaphoreId_t uart_sem = NULL;
static easy_thread_ctx_t* thread_handle = NULL;
static struct kfifo uart_fifo;


/* Changes can be made by the user according to the actual situation. */
/* =============================== For User Start ===================================== */
#ifndef APP_UART_BUAD_RATE
#define APP_UART_BUAD_RATE              (921600)
#endif
#ifndef APP_UART_INDEX
#define APP_UART_INDEX                  (1) /* 0,1,2 */
#endif
#define UART_PROCESS_TASK_STASK_SIZE    (8 * 1024)  // thread stack
#define UART_MAX_FIFO_SIZE              (4 * 1024)  // uart fifo size
#define UART_MAX_PAYLOAD_SIZE           (1024)      // max payload size for transmit once.

static uint8_t uart_rx_dma_buffer[UART_MAX_PAYLOAD_SIZE] = {0};
static uint8_t uart_rx_fifo_buf[UART_MAX_FIFO_SIZE] = { 0 };

static void uart_process_rx_data(uint8_t* rx_data, int size)
{
    uart_hex_dump("rx", rx_data, size);
    int ret = -1;
    ret = app_user_uart_production_test_process_rx_data(rx_data, size);
    if (ret == 0) { return; }
    // To call other processing functions
}
/* =============================== For User End ===================================== */

static void uart_process_thread(void* thread_handler, void* user_data)
{
    CHECK_RET_RETURN_NULL(!thread_handler, "thread_handle == NULL\n");
    (void)user_data;
    int ret = 0;
    uint16_t length = 0;
    uint8_t rx_data_buffer[UART_MAX_PAYLOAD_SIZE] = {0};
    while (easy_thread_is_running((easy_thread_ctx_t*)thread_handler)) {
        if (osSemaphoreAcquire(uart_sem, 1000) != osOK) {
            continue;
        }
        while(easy_thread_is_running((easy_thread_ctx_t*)thread_handler)) {
            ret = kfifo_len(&uart_fifo);
            if (ret < 2) {
                break;
            }
            ret = kfifo_get(&uart_fifo, (unsigned char *)&length, sizeof(length));
            CHECK_RET_RETURN_NULL(ret != sizeof(length) || length <= 0 , "length error. %d:%d", ret, length+2);
            CHECK_RET_RETURN_NULL(length > UART_MAX_PAYLOAD_SIZE, "length more than %d", UART_MAX_PAYLOAD_SIZE);
            memset(rx_data_buffer, 0, UART_MAX_PAYLOAD_SIZE);
            ret = kfifo_get(&uart_fifo, rx_data_buffer, length);
            CHECK_RET_RETURN_NULL(ret <= 0 || ret != length, "read user data error. err=%d", ret);
            uart_process_rx_data(rx_data_buffer, length);
        }
    }
}

static void uart_rx_process(void* buf, int len)
{
    uint16_t length = (uint16_t)len;
    int ret = kfifo_available(&uart_fifo);
    CHECK_RET_RETURN_NULL(ret < len, "rx len:%d fifo:%d", len, ret);
    kfifo_put(&uart_fifo, (uint8_t *)&length, sizeof(length));
    kfifo_put(&uart_fifo, (uint8_t *)buf, len);
    if (uart_sem) {
        osSemaphoreRelease(uart_sem);
    }
}

void app_user_uart_release(void)
{
    uart_register_rx_callback(NULL);
    if (thread_handle) {
        easy_thread_close(thread_handle);
        thread_handle = NULL;
    }
    if (uart_sem) {
        osSemaphoreDelete(uart_sem);
        uart_sem = NULL;
    }
    uart_release();
}

int app_user_uart_init(void)
{
    int ret = 0;
    do {
        memset(uart_rx_fifo_buf, 0, sizeof(uart_rx_fifo_buf));
        kfifo_init(&uart_fifo, (uint8_t*)uart_rx_fifo_buf, sizeof(uart_rx_fifo_buf));
        uart_sem = osSemaphoreNew(1, 0, NULL);
        CHECK_RET_BREAK(!uart_sem, "easy_thread_open");
        easy_thread_attr_t attr = easy_thread_get_attr("uart_process_thread", UART_PROCESS_TASK_STASK_SIZE, uart_process_thread, NULL);
        thread_handle = easy_thread_open(&attr);
        easy_thread_start(thread_handle);
        CHECK_RET_BREAK(!thread_handle, "easy_thread_open");
        uart_cfg_t cfg = {
            .id = APP_UART_INDEX,
            .baud_rate = APP_UART_BUAD_RATE,
            .rx_dma_buffer = uart_rx_dma_buffer,
            .rx_dma_size = sizeof(uart_rx_dma_buffer),
        };
        ret = uart_init(&cfg);
        CHECK_RET_BREAK(ret != 0, "uart_init");
        uart_register_rx_callback(uart_rx_process);
        return 0;
    } while(0);
    app_user_uart_release();
    return -1;
}


static void do_app_uart_init(int argc, char *argv[])
{
    if (argc < 1) {
        eprt("uart_demo_init");
        return;
    }
    app_user_uart_init();
}

static void do_app_uart_release(int argc, char *argv[])
{
    app_user_uart_release();
}


static void do_app_uart_tx(int argc, char *argv[])
{
    if (argc < 2) {
        eprt("uart_demo_tx <data>");
        return;
    }
    uart_tx(argv[1], strlen(argv[1]));
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_demo_init", "uart init", do_app_uart_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_demo_release", "uart release", do_app_uart_release);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_demo_tx", "uart tx data", do_app_uart_tx);
