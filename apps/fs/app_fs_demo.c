/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifdef FS_DEMO
#include "fs/fs.h"
#include "hal_trace.h"

#define MAX_FILE_SIZE 0x50
static char read_buff[MAX_FILE_SIZE + 2];
static void norflash_fs_test(void)
{
    int32_t ret;
    char dev_path[] = "/dev/nor0";
    char mount_path[] = "/data/norflash0/";
    char file_path[] = "/data/norflash0/abc";
    struct file file_p;
    char write_buff[] = "this is the norflash data!";
    memset(&read_buff[0], 'x', sizeof(read_buff));
    // step1 mount
    ret = mount(dev_path, mount_path, "littlefs", 0, "autoformat");
    if (ret) {
        TRACE(0, "%s:mount littlefs failed!!", __func__);
        return;
    }

    // step2 write
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_write(&file_p, write_buff, sizeof(write_buff));
    if (ret < 0) {
        TRACE(0, "%s:file write failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_fsync(&file_p);
    if (ret) {
        TRACE(0, "%s:file fsync failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file write & fsync success", __func__);
    file_close(&file_p);

    // step3 read
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_read(&file_p, read_buff, MAX_FILE_SIZE);
    if (ret < 0) {
        TRACE(0, "%s:file read failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file read: %s", __func__, read_buff);
    file_close(&file_p);

    umount(mount_path);
    TRACE(0, "---------%s ends---------", __func__);
}

#ifdef NANDFLASH_SUPPORT
static void nandflash_fs_test(void)
{
    int32_t ret;
    char dev_path[] = "/dev/nandblock0";
    char mount_path[] = "/data/nandblock0/";
    char file_path[] = "/data/nandblock0/abc";
    struct file file_p;
    char write_buff[] = "this is the nandflash data!";
    memset(&read_buff[0], 'x', sizeof(read_buff));
    // step1 mount
    ret = mount(dev_path, mount_path, "littlefs", 0, "autoformat");
    if (ret) {
        TRACE(0, "%s:mount littlefs failed!!", __func__);
        return;
    }

    // step2 write
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_write(&file_p, write_buff, sizeof(write_buff));
    if (ret < 0) {
        TRACE(0, "%s:file write failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_fsync(&file_p);
    if (ret) {
        TRACE(0, "%s:file fsync failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file write & fsync success", __func__);
    file_close(&file_p);

    // step3 read
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_read(&file_p, read_buff, MAX_FILE_SIZE);
    if (ret < 0) {
        TRACE(0, "%s:file read failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file read: %s", __func__, read_buff);
    file_close(&file_p);

    umount(mount_path);
    TRACE(0, "---------%s ends---------", __func__);
}
#endif /* NANDFLASH_SUPPORT */

#ifdef EMMC_ENABLE
static void emmc_fs_test(void)
{
    int32_t ret;
    char dev_path[] = "/dev/emmc0";
    char mount_path[] = "/data/emmc0/";
    char file_path[] = "/data/emmc0/abc";
    struct file file_p;
    char write_buff[] = "this is the emmc data!";
    memset(&read_buff[0], 'x', sizeof(read_buff));
    // step1 mount
    ret = mount(dev_path, mount_path, "littlefs", 0, "autoformat");
    if (ret) {
        TRACE(0, "%s:mount littlefs failed!!", __func__);
        return;
    }

    // step2 write
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_write(&file_p, write_buff, sizeof(write_buff));
    if (ret < 0) {
        TRACE(0, "%s:file write failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_fsync(&file_p);
    if (ret) {
        TRACE(0, "%s:file fsync failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file write & fsync success", __func__);
    file_close(&file_p);

    // step3 read
    ret = file_open(&file_p, file_path, O_RDWR | O_CREAT);
    if (ret) {
        TRACE(0, "%s:file open error", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    ret = file_read(&file_p, read_buff, MAX_FILE_SIZE);
    if (ret < 0) {
        TRACE(0, "%s:file read failed", __func__);
        file_close(&file_p);
        umount(mount_path);
        return;
    }
    TRACE(0, "%s:file read: %s", __func__, read_buff);
    file_close(&file_p);

    umount(mount_path);
    TRACE(0, "---------%s ends---------", __func__);
}
#endif /* EMMC_ENABLE */

void fs_demo_test(const char* param, uint32_t len)
{
    norflash_fs_test();
#ifdef NANDFLASH_SUPPORT
    nandflash_fs_test();
#endif
#ifdef EMMC_ENABLE
    emmc_fs_test();
#endif
}

#endif