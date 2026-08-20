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

#ifndef __BES_SPI_SHM_H__
#define __BES_SPI_SHM_H__

#if defined(__cplusplus)
extern "C" {
#endif

//#define BEST_SHARE_MEMORY_ADDRESS_POINTER     (0x400000F4)
#define BEST_SHARE_MEMORY_ADDRESS_POINTER     (0x20000000)
#define BEST_SHARE_MEMORY_IRQ_SET_ADDRESS     (0x40000098)
#define BEST_SHARE_MEMORY_IRQ_SET_BIT_SHIFT   (6) // CMU_CP2MCU_DATA2_IND_SET
#define BEST_SHARE_MEMORY_IRQ_CLR_ADDRESS     (0x4000009C)
#define BEST_SHARE_MEMORY_IRQ_SET_CLR_SHIFT   (6) // CMU_CP2MCU_DATA2_IND_CLR

typedef struct bes_api_share_memory_struct
{
    unsigned int master_tx_address;
    unsigned int master_tx_len;
    unsigned int slave_tx_address;
    unsigned int slave_tx_len;
    unsigned int crc;
} bes_spi_share_memory_struct_t;

#if defined(__cplusplus)
}
#endif

#endif /* __BES_SPI_SHM_H__ */
