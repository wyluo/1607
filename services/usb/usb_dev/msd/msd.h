/***************************************************************************
 * Copyright 2015-2024 BES.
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
 ***************************************************************************/
#ifndef __MSD_EMMC_H__
#define __MSD_EMMC_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct msd_block_operations msd_block_operations_t;

struct msd_block_operations {
    int  (*open)     (void);
    void (*close)    (void);
    int  (*read)     (uint32_t start_block, uint32_t block_count, uint8_t *dest);
    int  (*write)    (uint32_t start_block, uint32_t block_count, uint8_t *dest);
    void (*get_info) (uint32_t *sector_count, uint32_t *sector_size);

};

int  msd_emmc_card_open(void);
void msd_emmc_card_close(void);
int  msd_emmc_read(uint32_t start_block, uint32_t block_count, uint8_t *dest);
int  msd_emmc_write(uint32_t start_block, uint32_t block_count, uint8_t *dest);
void msd_emmc_get_info(uint32_t *sector_count, uint32_t *sector_size);

int  sdmmc_card_open(void);
void sdmmc_card_close(void);
int  sdmmc_read(uint32_t start_block, uint32_t block_count, uint8_t *dest);
int  sdmmc_write(uint32_t start_block, uint32_t block_count, uint8_t *dest);
void sdmmc_get_info(uint32_t *sector_count, uint32_t *sector_size);

int msd_block_ops_register(msd_block_operations_t *c);
void usb_msd_init(void);
void usb_msd_destory(void);

#ifdef __cplusplus
}
#endif
#endif//__MSD_EMMC_H__
