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
#ifndef __ISP_INPUT_DEF_H__
#define __ISP_INPUT_DEF_H__
#include "plat_types.h"

typedef struct MAIL_MESSAGE_BLOCK
{
    uint8_t cmd;
    uint8_t param_len;
    uint8_t param[66];
}MAIL_MESSAGE_BLOCK_T;

typedef enum {
    CMD_SPI_REC_DATA = 1,
    CMD_SPI_REC_START,
    CMD_SPI_REC_RETRY,
    CMD_UART_REC_DATA,
} ISP_CMD_PRO_T;

enum ISP_PROCESS_STATUS{
    ISP_PROCESS_NULL = 0,
    ISP_PROCESS_STARTED,
    ISP_PROCESS_PROCESS,
    ISP_PROCESS_STOPPED,
};

typedef enum {
    ISP_WOKRMODE_NULL = 0,
    ISP_WOKRMODE_PHOTO = 1,
    ISP_WOKRMODE_VIDEO,
} ISP_WOKRMODE_T;

int isp_mailbox_put(MAIL_MESSAGE_BLOCK_T *msg_src);
int isp_mailbox_free(MAIL_MESSAGE_BLOCK_T* msg_p);
int isp_mailbox_get(MAIL_MESSAGE_BLOCK_T** msg_p, uint32_t timeout);

int32_t isp_queue_push(uint8_t *buff, uint32_t len);
void isp_queue_pop(uint8_t *buff, uint32_t len);

typedef void (*ISP_SPI_HANDLER)(uint8_t* data, uint32_t len);
int isp_spi_init(ISP_SPI_HANDLER _handler);

typedef void (*ISP_UART_HANDLER)(uint8_t cmd, uint8_t* data, uint32_t len);
int isp_uart_init(ISP_UART_HANDLER _handler);

typedef void (*IMU_I2C_HANDLER)(uint8_t* data, uint32_t len);
int imu_i2c_init(IMU_I2C_HANDLER _handler);

#endif //end of __ISP_INPUT_DEF_H__