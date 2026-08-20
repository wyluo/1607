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
#ifndef __BOOT_INFO_H__
#define __BOOT_INFO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "file_header.h"
#include <hal_bootmode.h>


#define BOARD_ID_GPADC_VALUE(n)                (((n) & 0xFF) << 0)
#define BOARD_ID_GPADC_VALUE_MASK              (0xFF << 0)
#define BOARD_ID_GPADC_VALUE_SHIFT             (0)
#define BOARD_ID_DDR_TYPE                      (1 << 8)

#define DDR_ON_CHIP_BOARD_V0                   0
#define DDR_ON_CHIP_BOARD_V1                   6

#define DDR_OFF_CHIP_BOARD_V0                  0

struct sys_boot_info {
    uint32_t magic;
    uint16_t chip_id;
    uint16_t chip_revision;
    uint32_t board_id;
    uint32_t hw_boot_mode;
    uint32_t sw_boot_mode;
    uint32_t verify_sign_en;
    uint32_t rot_pub_key[MAX_KEY_LEN / 4];
    uint32_t rot_pub_key_hash[HASH_SHA512_LEN / 4];
    uint32_t chip_uuid[4];
};

void sys_boot_info_init(struct sys_boot_info *info);
void sys_boot_info_dump(struct sys_boot_info *info);

#ifdef __cplusplus
}
#endif

#endif /* __BOOT_INFO_H__ */
