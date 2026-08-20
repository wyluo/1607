/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __FPGA_UART_CMD_TEST_H__
#define __FPGA_UART_CMD_TEST_H__

#include <stdint.h>

#define FPGA_TEST_MSG_INIT_AS_MASTER                    0x01
#define FPGA_TEST_MSG_INIT_AS_SLAVE                     0x02
#define FPGA_TEST_MSG_INIT_AS_FREEMAN                   0x03
#define FPGA_TEST_MSG_INIT_AS_IBRT_FREEMAN              0x04

#define FPGA_UX_TEST_MSG_INIT_AS_MASTER                 0x05
#define FPGA_UX_TEST_MSG_INIT_AS_SLAVE                  0x06
#define FPGA_UX_TEST_MSG_INIT_AS_MOBILE                 0x07

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*fpga_uart_test_function_handle)(void);
typedef struct
{
    const char* string;
    fpga_uart_test_function_handle function;
} fpga_uart_handle_t;
fpga_uart_test_function_handle fpga_test_find_uart_handle(unsigned char* buf);

void fpga_uart_cmd_init(void);
uint32_t fpga_uart_cmd_callback(unsigned char *buf, uint32_t len);
int fpga_uart_cmd_handler(unsigned char *buf, unsigned int length);

int signal_send_to_main_thread(uint32_t signals);

#ifdef __cplusplus
}
#endif

#endif
