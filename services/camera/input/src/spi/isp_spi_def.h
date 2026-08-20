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
#ifndef __ISP_SPI_DEF_H__
#define __ISP_SPI_DEF_H__
#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif
/**************************************************************************
 *
 *         Data struct defination and communication data format defination
 *
 * ***********************************************************************/
//////// BES SPI slave operation
#define MST_SPI_WR (0<<30)
#define MST_SPI_RD (1<<30)

#define MST_SPI_DUMMY_DATA (0xDEADBEEF)

#define MST_SPI_ADDR_WR(a) (((a)>>2)|MST_SPI_WR)
#define MST_SPI_ADDR_RD(a) (((a)>>2)|MST_SPI_RD)

typedef struct bes_api_share_memory_struct
{
    unsigned int master_tx_address;
    unsigned int master_tx_len;
    unsigned int slave_tx_address;
    unsigned int slave_tx_len;
    unsigned int crc;
} bes_spi_share_memory_struct_t;

typedef enum {
    SPI_ERR_NOT = (0),
    SPI_ERR_LEN,
    SPI_ERR_CRC,
} SPI_ERR_T;

typedef enum {
    SPI_OPT_READ = 1,
    SPI_OPT_OPEN,
    SPI_OPT_CLOSE,
} SPI_DEVICE_OPT_E;
typedef struct SPI_MESSAGE_BLOCK
{
    uint8_t opt;
    // uint8_t param_len;
    // uint8_t param[66];
} SPI_MESSAGE_BLOCK_T;


// Crc
unsigned long pal_crc32(unsigned long crc, const unsigned char *buf, unsigned int len);

void spi_slave_wakeup(void);
void spi_slave_reset_wakeup(void);

#ifdef __cplusplus
}
#endif


#endif // end of __ISP_SPI_DEF_H__