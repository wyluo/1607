/***************************************************************************
 *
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
 *
 ****************************************************************************/
#if defined(UTILS_ESHELL_EN) && defined(USB_TEST_ENABLE)
#include "cmsis.h"
#include "cmsis_os.h"
#include "eshell.h"
#include "stdlib.h"
#include "string.h"
#include "hal_usb.h"
#include "usb_host.h"
#include "hal_usbhost.h"
#include "usb_utils.h"
#include "hal_timer.h"
#include "msd.h"
#ifdef AOS_FS_ENABLE
#include "fs/fs.h"
#endif
#ifdef MTP_ENABLE
#include "usb_mtp.h"
#include "mtp_storage.h"
#endif // MTP_ENABLE
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_sysfreq.h"

#ifndef SDMMC_ENABLE
#define SDMMC_ENABLE
#endif
/**********************usb msd start*********************************/
#ifdef EMMC_ENABLE
static msd_block_operations_t block_ops = {
    .open = msd_emmc_card_open,
    .close = msd_emmc_card_close,
    .read = msd_emmc_read,
    .write = msd_emmc_write,
    .get_info = msd_emmc_get_info,
};
#elif defined(SDMMC_ENABLE)
static msd_block_operations_t block_ops = {
    .open = sdmmc_card_open,
    .close = sdmmc_card_close,
    .read = sdmmc_read,
    .write = sdmmc_write,
    .get_info = sdmmc_get_info,
};
#else
#error "EMMC or SDMMC should be enabled for USB MSD!"
#endif

static void emmc_3p3_enable(bool en)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_gpio;
    cfg_hw_gpio.pin = HAL_IOMUX_PIN_P9_2;
    cfg_hw_gpio.function = HAL_IOMUX_FUNC_AS_GPIO;
    cfg_hw_gpio.volt = HAL_IOMUX_PIN_VOLTAGE_VIO;
    cfg_hw_gpio.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&cfg_hw_gpio, 1);

    if (en) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 1);
    }
    else
    {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 0);
    }
}
static void usb_msd_test(uint32_t enable)
{
    eshell_putstring("usb_msd_test\r\n");
    if (enable == 1) {
        int ret = 0;
        emmc_3p3_enable(true);
        ret = msd_block_ops_register(&block_ops);
        if (ret != 0) {
            TR_ERROR(0, "%s: msd blk_ops register err %d\n", __func__, ret);
        }
        usb_msd_init();
    } else {
        eshell_putstring("usb_msd_disable\r\n");
        usb_msd_destory();
        emmc_3p3_enable(false);
    }
}
/**********************usb msd end***********************************/

/**********************usb mtp start*********************************/
#ifdef MTP_ENABLE
static void usb_mtp_test(uint32_t enable)
{
    eshell_putstring("usb_mtp_test\r\n");
    static uint8_t first_en = 1;
    char *fs_mount_point_mem = NULL;
    fs_mount_point_mem = "data/emmc0";

    if (enable == 1) {
        int ret;
        const uint32_t fs_max_file_size = 1024 * 1024 * 1024;
        int32_t storageid[STORAGE_MAX_NUM];
        int id_index = 0;
        POSSIBLY_UNUSED struct MTP_STORAGE_NAME storagename[STORAGE_MAX_NUM];
        if (first_en) {
            ret = mount("/dev/emmc0", fs_mount_point_mem, "fatfs", 0, "autoformat");
            if (ret != 0) {
                eshell_putstring("/dev/emmc0 mount failed\r\n");
                return;
            }
            first_en = 0;
        }

        ret = mtp_callback_register();
        if (ret != 0) {
            eshell_putstring("Failed to register mtp callback\r\n");
            return;
        }
        if (fs_mount_point_mem != NULL) {
            storageid[id_index] = usb_mtp_fs_bind(fs_mount_point_mem, fs_max_file_size);
            eshell_putstring("fs_bind return storage id[%d]:%x", id_index, storageid[id_index]);
            if(storageid[id_index] <= 0) {
                eshell_putstring("Failed to bind mtp fs: %d\r\n", storageid[id_index]);
                return;
            }
            storagename[id_index].namelen = strlen(fs_mount_point_mem);
            storagename[id_index].name = (uint8_t *)fs_mount_point_mem;
            id_index++;
        }
        usb_mtp_set_storage(id_index, storageid, NULL);
        ret = usb_mtp_open(USB_MTP_API_NONBLOCKING, NULL);
        if (ret != 0) {
            eshell_putstring("Failed to open usb mtp: %d\r\n", ret);
            return;
        }
    } else {
        eshell_putstring("usb_mtp disable\r\n");
        if (fs_mount_point_mem && !first_en) {
            eshell_putstring("usb_mtp umount fs\r\n");
            umount(fs_mount_point_mem);
            first_en = 1;
        }
        usb_mtp_close();
    }
}
#endif
/**********************usb mtp end***********************************/

static void unitest_usb(int argc, char *argv[])
{
    if (argc < 4) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("   utest_usb master msd enable/disable\r\n");
        eshell_putstring("   utest_usb slave serial/mtp enable/disable\r\n");
        return;
    }

    static uint32_t enable;
    if (strncmp(argv[3], "enable", 6) == 0) {
        enable = 1;
    } else if (strncmp(argv[3], "disable", 7) == 0) {
        enable = 0;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("   utest_usb master msd enable/disable\r\n");
        eshell_putstring("   utest_usb slave serial/mtp enable/disable\r\n");
        return;
    }

    if (strncmp(argv[1], "slave", 5) == 0) {
        if (strncmp(argv[2], "msd", 6) == 0) {
            usb_msd_test(enable);
#ifdef MTP_ENABLE
        } else if (strncmp(argv[2], "mtp", 3) == 0) {
            usb_mtp_test(enable);
#endif
        } else {
            eshell_putstring("usb enum_type err, valid value: serial,mtp\r\n");
            return;
        }
    } else {
        eshell_putstring("usb mode err, valid value: master/slave\r\n");
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "utest_usb", "utest_usb mode(master/slave) enum_type(serial/msd)",
                   unitest_usb);

#endif
