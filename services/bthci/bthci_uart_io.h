/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __BTHCI_UART_IO_H__
#define __BTHCI_UART_IO_H__

#ifdef __cplusplus
extern "C" {
#endif

void bthci_uart_rx_start(void);

void bthci_uart_rx_stop(void);

void bthci_uart_register_io(void);

#ifdef __cplusplus
}
#endif

#endif