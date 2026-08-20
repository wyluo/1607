/***************************************************************************
*
* Copyright 2015-2024 BES.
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

#ifdef UTILS_ESHELL_EN
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "uart_trace.h"
#include "uart_api.h"
#include "eshell.h"

static int uart_inited = 0;

static void uart_rx_process(void* buf, int len)
{
    uart_hex_dump("user-rx", buf, len);
}

static void do_simple_uart_release(int argc, char *argv[])
{
    uart_release();
}

static uint8_t uart_rx_dma_buffer[2048];
static void do_simple_uart_init(int argc, char *argv[])
{
    if (argc < 2) {
        eprt("argc < 2");
        return ;
    }
    if (uart_inited) { return; }
    uart_inited = 1;
    uart_cfg_t cfg = {
        .id = atoi(argv[1]),
        .baud_rate = 921600,
        .rx_dma_buffer = uart_rx_dma_buffer + 1,
        .rx_dma_size = sizeof(uart_rx_dma_buffer),
    };
    uart_init(&cfg);
    uart_register_rx_callback(uart_rx_process);
}

static void do_simple_uart_tx(int argc, char *argv[])
{
    if (argc < 2) {
        eprt("argc < 2");
        return ;
    }
    uint8_t uart_buf[128] = {0};
    int len = strlen(argv[1]);
    memcpy(uart_buf, argv[1], len);
    uart_hex_dump("user-tx", uart_buf, len);
    uart_tx(uart_buf+1, len);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_simple_init", "uart init", do_simple_uart_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_simple_tx", "uart tx test", do_simple_uart_tx);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uart_simple_release", "uart tx test", do_simple_uart_release);
#endif
