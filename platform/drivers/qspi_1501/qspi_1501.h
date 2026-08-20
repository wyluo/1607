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
#ifndef QSPI_1501_H
#define QSPI_1501_H

#include "plat_types.h"
#include "hal_cmu.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*QSPI_1501_IRQ_HANDLER_T)();

void qspi_1501_send_cmd(uint8_t cmd);
void qspi_1501_send_cmd_data(uint8_t cmd, uint8_t *buffer, uint32_t len);
void qspi_1501_recv_cmd_data(uint8_t cmd,
    uint8_t *param, uint32_t param_len, uint8_t *buffer, uint32_t len);
void qspi_1501_send_cmd_qspi_data(uint8_t cmd, uint8_t *buffer, uint32_t len);
uint32_t qspi_1501_send_data(uint8_t cmd, uint8_t * buffer, uint32_t len);
void qspi_1501_set_dma_handler(QSPI_1501_IRQ_HANDLER_T handler);
int qspi_1501_init(enum HAL_FLASH_ID_T id, uint32_t src_clk, uint32_t speed);

#ifdef __cplusplus
}
#endif

#endif /* QSPI_1501_H */
