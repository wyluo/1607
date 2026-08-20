/***************************************************************************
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
 ***************************************************************************/
#ifndef __DEVICE_EMMC_H__
#define __DEVICE_EMMC_H__
#ifdef __cplusplus
extern "C" {
#endif

int fs_device_emmc_card_erase();
int fs_device_emmc_card_close();
int fs_device_emmc_card_open();
int fs_device_emmc_card_write(unsigned int card_offset, const void *buf, unsigned int block_cnt);
int fs_device_emmc_card_read(unsigned int card_offset, void *buf, unsigned int block_cnt);
unsigned int fs_get_emmc_card_sector_count();
unsigned int fs_get_emmc_card_sector_size();

#ifdef __cplusplus
}
#endif

#endif /* __DEVICE_EMMC_H__ */