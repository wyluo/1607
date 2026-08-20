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

#ifndef __SPI_DEVICE_STATE_MACHINE_H__
#define __SPI_DEVICE_STATE_MACHINE_H__

#if defined(__cplusplus)
extern "C" {
#endif

// State
typedef unsigned char spi_device_state_t;
#define SPI_DEVICE_STATE_IDLE                        (0x1<<0)
#define SPI_DEVICE_STATE_RX_READ_HEAD                (0x1<<1)
#define SPI_DEVICE_STATE_RX_READ_BODY                (0x1<<2)
#define SPI_DEVICE_STATE_RX_DONE                     (0x1<<3)
#define SPI_DEVICE_STATE_TX_PACK                     (0x1<<4)
#define SPI_DEVICE_STATE_TX_WAIT_CONFIRM             (0x1<<5)
#define SPI_DEVICE_STATE_TX_CONFIRMED                (0x1<<6)

// Action
typedef unsigned int spi_device_action_t;
#define SPI_DEVICE_ACTION_TRANSMIT_ERROR              (0x1<<0)
#define SPI_DEVICE_ACTION_RX_INDICATE                 (0x1<<1)
#define SPI_DEVICE_ACTION_RX_TRANSMIT_DONE            (0x1<<2)
#define SPI_DEVICE_ACTION_TX_INDICATE                 (0x1<<4)
#define SPI_DEVICE_ACTION_TX_TRANSMIT_DONE            (0x1<<5)
#define SPI_DEVICE_ACTION_TX_OK_CONFIRMED             (0x1<<6)
#define SPI_DEVICE_ACTION_TX_NG_CONFIRMED             (0x1<<7)
#define SPI_DEVICE_ACTION_TX_TIMEOUT                  (0x1<<8)

// API
void spi_device_init_state_machine(void);
void spi_device_run_state_machine(spi_device_action_t action);

#if defined(__cplusplus)
}
#endif

#endif /* __SPI_DEVICE_STATE_MACHINE_H__ */
