/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __ISP_UART_DEF_H__
#define __ISP_UART_DEF_H__
#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**************************************************************************
 *
 *         Data struct defination and communication data format defination
 *
 * ***********************************************************************/
typedef enum {
    ISP_UART_CMD_PHOTO = 0x10,
    ISP_UART_CMD_VIDEO = 0x11,
    ISP_UART_CMD_STREAM = 0x12,
    /****************/
    ISP_UART_CMD_GET_VERSION = 0x80,
    ISP_UART_CMD_GET_STATE = 0x81,
    ISP_UART_CMD_DATA_RETRY,
} ISP_UART_CMD_E;

typedef struct {
    uint16_t        magic_code;
    uint16_t        pkt_len; //exclude magic_code
    uint16_t        pkt_crc;
    uint8_t         pkt_direction;
    uint8_t         pkt_cmd;
    uint8_t         payload[0];
} __attribute__((packed)) ISP_UART_COMM_PKT_T;

typedef struct UART_MESSAGE_BLOCK
{
    uint8_t cmd;
    uint8_t param_len;
    uint8_t param[66];
} UART_MESSAGE_BLOCK_T;

void isp_uart_notify_retry(uint32_t counter);
void isp_uart_send_start_photo(void);
void isp_uart_send_start_video(uint16_t time);

// mailbox
int uart_mailbox_put(UART_MESSAGE_BLOCK_T *msg_src);
int uart_mailbox_get(UART_MESSAGE_BLOCK_T** msg_p);
int uart_mailbox_free(UART_MESSAGE_BLOCK_T* msg_p);

#ifdef __cplusplus
}
#endif
#endif  //end of __ISP_UART_DEF_H__