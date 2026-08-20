#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_nvic.h"
#include "hal_norflash.h"
#include "crc_c.h"
#include "hwtimer_list.h"
#include "hal_trace.h"
#include "pmu.h"
#include "ota_flash.h"

static bootinfo_zone cur_bootinfo_zone = BOOTINFO_ZONE_MAX;
static bootinfo_zone cur_bootinfoBK_zone = BOOTINFO_ZONE_MAX;

int ota_set_bootinfo_zone_num(bootinfo_block block, bootinfo_zone zone)
{
    if (block >= BOOTINFO_INVALID || zone >= BOOTINFO_ZONE_MAX) {
        TRACE(0, "error %s %d, block:%d zone:%d", __func__, __LINE__, block, zone);
        return BOOTINFO_ZONE_MAX;
    }

    if (block == BOOTINFO_ORIGIN) {
        cur_bootinfo_zone = zone;
    } else if (block == BOOTINFO_BACKUP) {
        cur_bootinfoBK_zone = zone;
    }

    return ERR_OK;
}

bootinfo_zone ota_get_bootinfo_zone_num(bootinfo_block block)
{
    if (block == BOOTINFO_ORIGIN) {
        return cur_bootinfo_zone;
    } else if (block == BOOTINFO_BACKUP) {
        return cur_bootinfoBK_zone;
    } else {
        TRACE(0, "error %s %d, block:%d", __func__, __LINE__, block);
        return BOOTINFO_ZONE_MAX;
    }
}

int ota_set_bootinfo_crc32value(MiscDataInfo *info)
{
    uint32_t crc32_value = 0;
    uint8_t *flash_pointer = NULL;

    flash_pointer = (uint8_t *)(info);
    crc32_value = crc32_c(crc32_value, (uint8_t *)(flash_pointer + OTA_BOOT_INFO_HEAD_LEN), info->len);
    info->crcVal = crc32_value;

    return ERR_OK;
}

int ota_write_bootinfo_to_flash(MiscDataInfo *info, bootinfo_block block, bootinfo_zone zone)
{
    int ret = 0;
    uint32_t lock = 0;
    bootinfo_zone cur_zone = 0, next_zone = 0;
    uint32_t cur_addr = 0;
    uint32_t next_addr = 0;

    if (block >= BOOTINFO_INVALID) {
        TRACE(0, "error %s %d, zone:%d", __func__, __LINE__, block);
        return ERR_PARAMETER;
    }

    ota_set_bootinfo_crc32value(info);

    cur_zone = zone;
    next_zone = (cur_zone + 1) % (BOOT_INFO_A_B_SIZE / FLASH_SECTOR_SIZE_IN_BYTES);
    if (block == BOOTINFO_ORIGIN) {
        cur_addr = BOOT_INFO_A_ADDR + cur_zone * FLASH_SECTOR_SIZE_IN_BYTES;
        next_addr = BOOT_INFO_A_ADDR + next_zone * FLASH_SECTOR_SIZE_IN_BYTES;
    } else if (block == BOOTINFO_BACKUP) {
        cur_addr = BOOT_INFO_B_ADDR + cur_zone * FLASH_SECTOR_SIZE_IN_BYTES;
        next_addr = BOOT_INFO_B_ADDR + next_zone * FLASH_SECTOR_SIZE_IN_BYTES;
    }

    lock = int_lock();
    pmu_flash_write_config();

    //erase current sector
    ret = hal_norflash_erase(HAL_FLASH_ID_0, cur_addr, FLASH_SECTOR_SIZE_IN_BYTES);
    if (ret != HAL_NORFLASH_OK) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        goto end;
    }

    //erase next sector
    ret = hal_norflash_erase(HAL_FLASH_ID_0, next_addr, FLASH_SECTOR_SIZE_IN_BYTES);
    if (ret != HAL_NORFLASH_OK) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        goto end;
    }

    //write next sector
    ret = hal_norflash_write(HAL_FLASH_ID_0, next_addr, (uint8_t *)info, sizeof(MiscDataInfo));
    if (ret != HAL_NORFLASH_OK) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        goto end;
    }

    //update bootinfo current zone number
    ret = ota_set_bootinfo_zone_num(block, next_zone);
end:
    pmu_flash_read_config();
    int_unlock(lock);

    return ret;
}

void ota_set_default_bootinfo_to_zoneAB(void)
{
    MiscDataInfo info;
    int ret = 0;

    info.headerMagic      = MISC_HEADER_MAGIC;
    info.len              = OTA_BOOT_INFO_BODY_LEN;
    info.curbootArea      = BOOT_AREA_A;
    info.upgMode          = UPG_MODE_NORMAL;
    info.quietUpgFlg      = NORMAL_OTA;
    info.timerRebootFlg   = NORMAL_REBOOT;
    info.bootTimes        = 0;
    info.rdMode.rdDataLen = 0;
    memset(&info.rdMode.rdData[0], 0, RD_DATA_LEN_MAX);
    memset(&info.rdMode.rdSign[0], 0, RD_SIGN_LEN_MAX);

    ota_set_bootinfo_zone_num(BOOTINFO_ORIGIN, BOOTINFO_ZONE_3);
    ota_set_bootinfo_zone_num(BOOTINFO_BACKUP, BOOTINFO_ZONE_3);
    ret = ota_set_bootinfo_to_zoneAB(&info);
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return;
    }
}

int ota_check_bootinfo(MiscDataInfo *info)
{
    uint32_t crc32_value = 0;
    uint8_t *flash_pointer = NULL;

    if (info->headerMagic != MISC_HEADER_MAGIC) {
        return ERR_PARAMETER;
    }

    flash_pointer = (uint8_t *)(info);
    crc32_value = crc32_c(crc32_value, (uint8_t *)(flash_pointer + OTA_BOOT_INFO_HEAD_LEN), info->len);
    if (crc32_value != info->crcVal) {
        TRACE(0, "%s %d, error info->crcVal:0x%x, crc32_value:0x%x", __func__, __LINE__, info->crcVal, crc32_value);
        return ERR_PARAMETER;
    }

    return ERR_OK;
}

int ota_check_bootinfo_block(bootinfo_block block)
{
    MiscDataInfo *info = NULL;
    uint32_t crc32_value = 0;
    uint8_t *flash_pointer = NULL;
    uint32_t lock = 0;

    if (block >= BOOTINFO_INVALID) {
        return ERR_PARAMETER;
    }

    lock = int_lock();
    for (bootinfo_zone num = BOOTINFO_ZONE_0; num < BOOTINFO_ZONE_MAX; num++) {
        if (block == BOOTINFO_ORIGIN) {
            info = (MiscDataInfo *)(FLASH_NC_BASE + BOOT_INFO_A_ADDR + num * FLASH_SECTOR_SIZE_IN_BYTES);
        } else if (block == BOOTINFO_BACKUP) {
            info = (MiscDataInfo *)(FLASH_NC_BASE + BOOT_INFO_B_ADDR + num * FLASH_SECTOR_SIZE_IN_BYTES);
        }

        if (info->headerMagic != MISC_HEADER_MAGIC) {
            continue;
        }

        if ((info->curbootArea >= BOOT_AREA_MAX) || (info->upgMode >= UPG_MODE_MAX)) {
            continue;
        }

        if ((info->quietUpgFlg >= UPG_TYPE_MAX) || (info->timerRebootFlg >= REBOOT_TYPE_MAX)) {
            continue;
        }

        flash_pointer = (uint8_t *)(info);
        crc32_value = crc32_c(crc32_value, (uint8_t *)(flash_pointer + OTA_BOOT_INFO_HEAD_LEN), info->len);
        if (crc32_value != info->crcVal) {
            TRACE(0, "%s %d, error info->crcVal:0x%x, crc32_value:0x%x", __func__, __LINE__, info->crcVal, crc32_value);
        } else {
            if (block == BOOTINFO_ORIGIN) {
                if (ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN) != num) {
                    ota_set_bootinfo_zone_num(BOOTINFO_ORIGIN, num);
                }
                if (ota_get_bootinfo_zone_num(BOOTINFO_BACKUP) != num) {
                    ota_set_bootinfo_zone_num(BOOTINFO_BACKUP, num);
                }
            } else if (block == BOOTINFO_BACKUP) {
                if (ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN) != num) {
                    ota_set_bootinfo_zone_num(BOOTINFO_ORIGIN, num);
                }
                if (ota_get_bootinfo_zone_num(BOOTINFO_BACKUP) != num) {
                    ota_set_bootinfo_zone_num(BOOTINFO_BACKUP, num);
                }
            }
            int_unlock(lock);

            return 0;
        }
    }
    int_unlock(lock);

    return ERR_PARAMETER;
}

void ota_show_bootinfo(MiscDataInfo *ctrl, bootinfo_block block_num, bootinfo_zone zone_num)
{
    TRACE(0, "show block(%d)zone(%d)bootinfo:", block_num, zone_num);

    if (ctrl == NULL) {
        MiscDataInfo info;

        ota_get_bootinfo(&info, block_num, zone_num);
        TRACE(0, "headerMagic:0x%x",                info.headerMagic);
        TRACE(0, "crcVal:0x%x",                     info.crcVal);
        TRACE(0, "len:0x%x",                        info.len);
        TRACE(0, "curbootArea:0x%x",                info.curbootArea);
        TRACE(0, "upgMode:0x%x",                    info.upgMode);
        TRACE(0, "quietUpgFlg:0x%x",                info.quietUpgFlg);
        TRACE(0, "timerRebootFlg:0x%x",             info.timerRebootFlg);
        TRACE(0, "bootTimes:0x%x",                  info.bootTimes);
        TRACE(0, "rdDataLen:0x%x",                  info.rdMode.rdDataLen);
        TRACE(0, "\n");
    } else {
        TRACE(0, "headerMagic:0x%x",                ctrl->headerMagic);
        TRACE(0, "crcVal:0x%x",                     ctrl->crcVal);
        TRACE(0, "len:0x%x",                        ctrl->len);
        TRACE(0, "curbootArea:0x%x",                ctrl->curbootArea);
        TRACE(0, "upgMode:0x%x",                    ctrl->upgMode);
        TRACE(0, "quietUpgFlg:0x%x",                ctrl->quietUpgFlg);
        TRACE(0, "timerRebootFlg:0x%x",             ctrl->timerRebootFlg);
        TRACE(0, "bootTimes:0x%x",                  ctrl->bootTimes);
        TRACE(0, "rdDataLen:0x%x",                  ctrl->rdMode.rdDataLen);
        TRACE(0, "\n");
    }
}

int  ota_copy_bootinfo_block_to_another(bootinfo_block from, bootinfo_block to)
{
    int ret = -1;
    static MiscDataInfo ctrl;
    bootinfo_zone zone;

    ret = ota_get_bootinfo(&ctrl, from, ota_get_bootinfo_zone_num(from));
    if (ret) {
        TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
        return ERR_RETURN;
    }

    zone = ota_get_bootinfo_zone_num(to);
    zone = (zone + BOOT_INFO_A_B_SIZE / FLASH_SECTOR_SIZE_IN_BYTES - 1) % (BOOT_INFO_A_B_SIZE / FLASH_SECTOR_SIZE_IN_BYTES);
    ret = ota_write_bootinfo_to_flash(&ctrl, to, zone);
    if (ret) {
        TRACE(0, "error %s %d, ota_set_bootinfo return %d", __func__, __LINE__, ret);
        return ERR_RETURN;
    }

    return ret;
}

bootinfo_block ota_get_valid_bootinfo_block(void)
{
    int ret = -1;
    MiscDataInfo ctrl_0, ctrl_1;

    ret = ota_check_bootinfo_block(BOOTINFO_ORIGIN);
    if (!ret) {
        ret = ota_get_bootinfo(&ctrl_0, BOOTINFO_ORIGIN, ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN));
        if (ret) {
            TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
            return ERR_RETURN;
        }
        ret = ota_get_bootinfo(&ctrl_1, BOOTINFO_BACKUP, ota_get_bootinfo_zone_num(BOOTINFO_BACKUP));
        if (ret) {
            TRACE(0, "error %s %d, ret:%d", __func__, __LINE__, ret);
            return ERR_RETURN;
        }
        if (ota_check_bootinfo(&ctrl_1)) {
            ret = ota_copy_bootinfo_block_to_another(BOOTINFO_ORIGIN, BOOTINFO_BACKUP);
            if (ret) {
                return BOOTINFO_INVALID;
            }
        } else {
            if (memcmp((unsigned char *)&ctrl_0, (unsigned char *)&ctrl_1, sizeof(MiscDataInfo))) {
                if ((ctrl_1.rdMode.rdDataLen != 0) && (ctrl_0.rdMode.rdDataLen == 0)) {
                    ret = ota_copy_bootinfo_block_to_another(BOOTINFO_BACKUP, BOOTINFO_ORIGIN);
                    if (ret) {
                        return BOOTINFO_INVALID;
                    }
                } else {
                    ret = ota_copy_bootinfo_block_to_another(BOOTINFO_ORIGIN, BOOTINFO_BACKUP);
                    if (ret) {
                        return BOOTINFO_INVALID;
                    }
                }
            }
        }
    } else {
        ret = ota_check_bootinfo_block(BOOTINFO_BACKUP);
        if (!ret) {
            ret = ota_copy_bootinfo_block_to_another(BOOTINFO_BACKUP, BOOTINFO_ORIGIN);
            if (ret) {
                return BOOTINFO_INVALID;
            }
        } else {
            //first boot or both boot info bad, set both to default.
            ota_set_default_bootinfo_to_zoneAB();
        }
    }

    return BOOTINFO_ORIGIN;
}

int ota_get_bootinfo(MiscDataInfo *info, bootinfo_block block, bootinfo_zone zone)
{
    uint32_t lock = 0;
    uint32_t start_addr = 0;
    volatile char *flashPointer = NULL;

    if (block >= BOOTINFO_INVALID) {
        TRACE(0, "error %s %d, zone:%d", __func__, __LINE__, block);
        return ERR_PARAMETER;
    }

    if (zone >= BOOTINFO_ZONE_MAX) {
        TRACE(0, "error %s %d, zone:%d", __func__, __LINE__, zone);
        return ERR_PARAMETER;
    }

    if (block == BOOTINFO_ORIGIN) {
        start_addr = BOOT_INFO_A_ADDR + zone * FLASH_SECTOR_SIZE_IN_BYTES;
    } else if (block == BOOTINFO_BACKUP) {
        start_addr = BOOT_INFO_B_ADDR + zone * FLASH_SECTOR_SIZE_IN_BYTES;
    }

    lock = int_lock();
    flashPointer = (volatile char *)(FLASH_NC_BASE + start_addr);
    memcpy((uint8_t*)info, (void *)flashPointer, sizeof(MiscDataInfo));
    int_unlock(lock);

    return ERR_OK;
}

int ota_set_bootinfo_to_zoneAB(MiscDataInfo *info)
{
    int ret = 0;

    ret = ota_write_bootinfo_to_flash(info, BOOTINFO_ORIGIN, ota_get_bootinfo_zone_num(BOOTINFO_ORIGIN));
    if (ret) {
        TRACE(0, "error %s %d, ota_set_bootinfo return %d", __func__, __LINE__, ret);
    }

    ret = ota_write_bootinfo_to_flash(info, BOOTINFO_BACKUP, ota_get_bootinfo_zone_num(BOOTINFO_BACKUP));
    if (ret) {
        TRACE(0, "error %s %d, ota_set_bootinfo return %d", __func__, __LINE__, ret);
    }

    return ret;
}

