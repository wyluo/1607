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

#ifndef __BES_OTA_API_H__
#define __BES_OTA_API_H__

#ifdef __cplusplus
extern "C" {
#endif

#define OTA_BURN_PER_SIZE   0x1000

typedef struct
{
    uint32_t magicNumber;           // NORMAL_BOOT or COPY_NEW_IMAGE
    uint32_t imageSize;
    uint32_t imageCrc;
    uint32_t newImageFlashOffset;
    uint32_t boot_word;
    bool verifySignatureFlag;       // For secure boot
    uint32_t version;
    char file[50];
} FLASH_OTA_BOOT_INFO_T;

typedef struct
{
    uint8_t otaUser;
    uint32_t offset;
    uint8_t *buf;
    uint32_t len;
    bool needErase;
} OTA_RPC_FLASH_CMD_T;

enum
{
    BES_OTA_USER_INVALID            = 0,
    BES_OTA_USER_FIRMWARE           = 1,
    BES_OTA_USER_LANGUAGE_PACKAGE   = 2,
    BES_OTA_USER_COMBOFIRMWARE      = 3,
    BES_OTA_USER_BOOTUP_INFO        = 4,
    BES_OTA_USER_UPGRADE_LOG        = 5,
    BES_OTA_USER_CROSS_CHIP         = 6,
    BES_OTA_USER_MINI_FIRMWARE      = 7,
    BES_OTA_USER_NUM,
};

#define BOOT_WORD_A                 0xAAAAAAAA
#define BOOT_WORD_B                 0xBBBBBBBB
#define BOOT_WORD_C                 0xCCCCCCCC

void bes_ota_nv_write(uint8_t otaUser, uint32_t offset, uint8_t *ptr, uint32_t len, bool needErase);
void bes_ota_nv_read(uint8_t otaUser, uint32_t offset, uint8_t *ptr, uint32_t len);
void bes_ota_remove_file(uint8_t otaUser);
bool ota_update_ota_boot_info(FLASH_OTA_BOOT_INFO_T *otaBootInfo);
bool bes_ota_is_remap_enabled(void);
uint32_t bes_ota_get_remap_offset(void);


#ifdef __cplusplus
}
#endif
#endif

