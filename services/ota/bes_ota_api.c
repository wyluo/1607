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
#include "cmsis_os.h"
#include "hal_trace.h"
#include "string.h"
#include "ota_config.h"
#include "app_flash_api.h"
#include "bes_ota_api.h"
#include "hal_location.h"
#include "cmsis.h"

static uint8_t otaBuf[OTA_BURN_PER_SIZE] = {0};

WEAK int32_t ota_fs_read_data(const char *file, void *buffr, int32_t offset, int32_t length)
{
    return 0;
}

WEAK int32_t ota_fs_write_data(const char *file, void *buffr, int32_t offset, int32_t length)
{
    return 0;
}

WEAK int32_t ota_fs_remove(const char *file)
{
    return 0;
}


POSSIBLY_UNUSED static void app_update_magic_number_of_user_image(uint32_t newMagicNumber, uint8_t otaUser)
{
    uint32_t offset = 0;
    uint8_t *buf = otaBuf;
    memset(buf, 0, OTA_BURN_PER_SIZE);

    bes_ota_nv_read(otaUser, offset, buf, OTA_BURN_PER_SIZE);

    *(uint32_t *)buf = newMagicNumber;

    bes_ota_nv_write(otaUser, offset, buf, OTA_BURN_PER_SIZE, true);

    TRACE(0,"%s flash_offset:0x%x, data:0x%x",
            __func__, offset, *(uint32_t *)buf);
}

static uint32_t ota_current_boot_word_get()
{
    FLASH_OTA_BOOT_INFO_T otaBootInfo = {0};

    bes_ota_nv_read(BES_OTA_USER_BOOTUP_INFO, 0, 
                    (uint8_t*)&otaBootInfo, sizeof(otaBootInfo));
    return otaBootInfo.boot_word;
}

static bool update_ota_boot_info(uint8_t otaUser, FLASH_OTA_BOOT_INFO_T *otaBootInfo)
{
    DUMP8("%x ",(uint8_t*)otaBootInfo, sizeof(otaBootInfo));

    if (bes_ota_is_remap_enabled()) {
        TRACE(0,"%s boot_word 0x%x", __func__, ota_current_boot_word_get());
        if (ota_current_boot_word_get() == BOOT_WORD_B) {
            otaBootInfo->boot_word = BOOT_WORD_A;
        } else {
            otaBootInfo->boot_word = BOOT_WORD_B;
            otaBootInfo->newImageFlashOffset = bes_ota_get_remap_offset();
        }
    }
    TRACE(0,"%s new boot_word 0x%x 0x%x", __func__, otaBootInfo->boot_word, otaBootInfo->newImageFlashOffset);

    bes_ota_nv_write(otaUser, 0, (uint8_t *)otaBootInfo,
                    sizeof(FLASH_OTA_BOOT_INFO_T), true);

    app_flash_flush_pending_op(ota_get_user_flash_module(otaUser),
                                NORFLASH_API_ALL);

    return true;
}

void bes_ota_nv_write(uint8_t otaUser,
                       uint32_t offset,
                       uint8_t *ptr,
                       uint32_t len,
                       bool needErase)
{
    // TRACE(0,"[%s] user %d %d",__func__, otaUser, len);

    OTA_STORAGE_TYPE_E storageType = ota_get_user_store_type(otaUser);

    if (OTA_STORE_IN_EMMC == storageType) {
        ota_fs_write_data(ota_get_user_file_path(otaUser), (char *)ptr, offset, len);
    } else {
        enum NORFLASH_API_MODULE_ID_T mod = ota_get_user_flash_module(otaUser);
        if (needErase) {
            uint32_t opLen = 0;
            while (opLen < len) {
                app_flash_sector_erase(mod, offset+opLen);
                opLen = opLen + OTA_BURN_PER_SIZE;
            }
        }
        if (ptr) {
            app_flash_program(mod, offset, ptr, len, false);
        }
        if (!offset) {
            app_flash_flush_pending_op(mod, NORFLASH_API_ALL);
        }
    }
}

void bes_ota_nv_read(uint8_t otaUser,
                    uint32_t offset,
                    uint8_t *ptr,
                    uint32_t len)
{
    // TRACE(0,"[%s] user %d %d %d",__func__, otaUser,offset,len);

    OTA_STORAGE_TYPE_E storageType = ota_get_user_store_type(otaUser);

    if (OTA_STORE_IN_EMMC == storageType) {
        ota_fs_read_data(ota_get_user_file_path(otaUser), (char *)ptr, offset, len);
    } else {
        enum NORFLASH_API_MODULE_ID_T mod = ota_get_user_flash_module(otaUser);
        app_flash_read(mod, offset, ptr, len);
    }
}

void bes_ota_remove_file(uint8_t otaUser)
{
    TRACE(0,"[%s] user %d",__func__, otaUser);

    OTA_STORAGE_TYPE_E storageType = ota_get_user_store_type(otaUser);

    if (OTA_STORE_IN_EMMC == storageType) {
        ota_fs_remove(ota_get_user_file_path(otaUser));
    }
}

bool ota_update_ota_boot_info(FLASH_OTA_BOOT_INFO_T *otaBootInfo)
{
    return update_ota_boot_info(BES_OTA_USER_BOOTUP_INFO, otaBootInfo);
}

bool bes_ota_is_remap_enabled(void)
{
#ifdef FLASH_REMAP
    return true;
#else
    return false;
#endif
}

uint32_t bes_ota_get_remap_offset(void)
{
#ifdef FLASH_REMAP
    return ((uint32_t)OTA_REMAP_OFFSET);
#else
    return ((uint32_t)0x0);
#endif

}