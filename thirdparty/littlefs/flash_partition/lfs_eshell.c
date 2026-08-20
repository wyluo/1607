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
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/dirent.h>
#include "sys/stat.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "lfs_adapt.h"

extern int mount_flash(void);
extern int unmount_flash(void);

void do_fs_mount(int argc, char **argv)
{
    mount_flash();
}

void do_fs_unmount(int argc, char **argv)
{
    unmount_flash();
}

static void do_fs_ls(int argc, char **argv)
{
    DIR *dir = NULL;
    const char *mount_path = "/data/";
    int prefix = strlen(mount_path);
    if (argc < 1) {
        eshell_putstring("Usage:\t ls patch/\n");
        return;
    }

    if (argc == 1) {
         dir = opendir(mount_path);
    } else {
        char *path = argv[1];
        int len = strlen(path);
        eshell_putstring("ls patch: %s\n", path);
        char *point_root_path = (char *)malloc(prefix + len + 1);
        if (point_root_path == NULL) {
            eshell_putstring("malloc fail\n");
            return;
        }
        memcpy(point_root_path, mount_path, prefix);
        memcpy(point_root_path + prefix, path, len);
        eshell_putstring("ls real patch: %s\n", point_root_path);
        dir = opendir((const char *)point_root_path);
        if (dir == NULL) {
            eshell_putstring("opendir %s failed\n", point_root_path);
            free(point_root_path);
            return;
        }
        free(point_root_path);
    }

    struct dirent *dirent = NULL;
    while ((dirent = readdir(dir)) != NULL) {
        if (dirent->d_type == 1) {
            eshell_putstring("File: %s\n", dirent->d_name);
        } else if ((dirent->d_type == 2) && \
                !((strcmp(dirent->d_name, ".") == 0) || (strcmp(dirent->d_name, "..") == 0))) {
            eshell_putstring("DIR: %s\n", dirent->d_name);
        } else if (dirent->d_type == 0) {
            break;
        }
    }
    closedir(dir);
}

static uint32_t get_lfs_free_size(void)
{
    lfs_t *lfs = lfs_get_glfs();
    struct lfs_config * config = lfs_get_config();
    lfs_ssize_t used_block = lfs_fs_size(lfs);

    eshell_putstring("\n lfs block_size = %u, total_block_count = %u \r\n", config->block_size, config->block_count);
    eshell_putstring("\n lfs used_block = %u, free_block = %u, free_byte =%u \r\n", used_block, \
                    config->block_count - used_block, (config->block_count - used_block) * config->block_size);
    return (config->block_count - used_block) * config->block_size;
}

static void do_fs_test(int argc, char **argv)
{
    if (argc < 2) {
        eshell_putstring("Usage:\t fs free/open <file>\n");
        return;
    }
    if (strcmp(argv[1], "free") == 0) {
        get_lfs_free_size();
    } else if (strcmp(argv[1], "open") == 0) {
        char *pathfile = argv[2];
        eshell_putstring("pathfile <%s>\n", pathfile);
        FILE *fd = fopen(pathfile, "r");
        if (fd == NULL) {
            eshell_putstring("open pathfile <%s> fail!!\n", pathfile);
            return;
        }
        eshell_putstring("open pathfile <%s> success!\n", pathfile);
        fclose(fd);
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "fs", "fs free/ open file- show file system free size open file test", do_fs_test);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "ls", "ls /patch - to show list file system dir", do_fs_ls);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "unmount", "file system unmount", do_fs_unmount);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_FILESYSTEM, "mount", "file system mount", do_fs_mount);
#endif