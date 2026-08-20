/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef __PERIPH_UART_H__
#define __PERIPH_UART_H__

#define CONFIG_UART_DMA
// #define CONFIG_UART_INT
// #define CONFIG_UART_POLL

#ifdef __cplusplus
extern "C" {
#endif

void uart_test(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* __PERIPH_UART_H__ */
