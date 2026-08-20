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

#ifndef __SPI_SLAVE_DEVICE_H__
#define __SPI_SLAVE_DEVICE_H__

#if defined(__cplusplus)
extern "C" {
#endif

//#define SPI_DEVICE_SLAVE_RECV_NG_SIGNAL
//#define SPI_DEVICE_MASTER_RECV_NG_SIGNAL

#define SPI_DEVICE_SIGNAL_RESET 0
#define SPI_DEVICE_SIGNAL_SET   1

int spi_device_open(void);
int spi_device_close(void);
void spi_device_read(unsigned char *buf, unsigned int buf_len);
void spi_device_write(unsigned char *buf, unsigned int buf_len);
void spi_device_signal_tx_indicate(char set);
void spi_device_signal_rx_ok(char set);
void spi_device_signal_rx_ng(char set);

#if defined(__cplusplus)
}
#endif

#endif /* __SPI_SLAVE_DEVICE_H__ */
