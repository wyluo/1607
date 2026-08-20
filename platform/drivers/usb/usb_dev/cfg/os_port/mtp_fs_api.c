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
#include "fs/fs.h"
#include "mtp_fs_api.h"
#include "mtp_memory.h"

void *mtp_fs_opendir(const char *srcdir)
{
    DIR *dir = NULL;
    dir = opendir(srcdir);
    return dir;
}

int32_t mtp_fs_readdir(void *pdir, char *name, int32_t nlen, uint32_t *type)
{
    struct dirent *dir = NULL;
    dir = readdir((DIR *)pdir);
    if (dir == NULL) {
        return -1;
    }

    if (dir->d_type == DT_DIR)
        *type = MTP_DT_DIR;
    else if (dir->d_type == DT_REG)
        *type = MTP_DT_REG;
    else {
        TR_ERROR(0, "%s: %s %d", __FUNCTION__, dir->d_name, dir->d_type);
        return -1;
    }
    snprintf(name, nlen, "%s", dir->d_name);
    return 0;
}

int32_t mtp_fs_closedir(void *dir)
{
    return closedir((DIR *)dir);
}

int32_t mtp_fs_stat(const char *srcdir, uint64_t *modified, uint32_t *size)
{
    struct stat result;
    int32_t ret;
    ret = stat(srcdir, &result);
    if (ret == 0) {
        *modified = result.st_mtime;
        *size = result.st_size;
        return 0;
    }
    return -1;
}

int32_t mtp_fs_statfs(const char *srcdir, uint64_t *max_capacity, uint64_t *free)
{
    int32_t ret;
    struct statfs stat;
    ret = statfs(srcdir, &stat);
    if (ret != 0) {
        *max_capacity = 0;
        *free = 0;
        return -1;
    }
    *max_capacity = (uint64_t)stat.f_blocks * (uint64_t)stat.f_bsize;
    *free = (uint64_t)stat.f_bavail * (uint64_t)stat.f_bsize;
    return 0;
}

int32_t mtp_fs_mkdir(const char *srcdir)
{
    if (srcdir == NULL || srcdir[0] == '\0') {
        return -1;
    }
    int32_t ret = mkdir(srcdir, 0777);
    if (ret < 0) {
        struct stat result;
        ret = stat(srcdir, &result);
        if (ret == 0) {
            TR_DEBUG(0, "%s: path-ok:%s", __FUNCTION__, srcdir);
            return 0;
        }
        return -1;
    }
    TR_DEBUG(0, "%s: path-ok:%s", __FUNCTION__, srcdir);
    return 0;
}

int32_t mtp_fs_delete_dir(const char *path)
{
    char name[NAME_MAX + 1] = {'\0'};
    uint32_t type = 0;
    void *dir = NULL;
    int32_t ret;

    dir = mtp_fs_opendir(path);
    if (dir == NULL) {
        TR_ERROR(0, "%s: --FAIL-- path:%s", __FUNCTION__, path);
        return -1;
    }

    memset(name, 0x00, sizeof(name));
    while ((ret = mtp_fs_readdir(dir, name, sizeof(name), &type)) != -1) {
        if (name[0] == '\0' || strlen(name) <= 0) {
            continue;
        }
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            continue;
        }

        char ndir[NAME_MAX + NAME_MAX] = {'\0'};
        sprintf(ndir, "%s/%s", path, name);
        if (type == MTP_DT_DIR) {
            ret = mtp_fs_delete_dir(ndir);
            if (ret != 0) {
                mtp_fs_closedir(dir);
                return -1;
            }
        } else {
            ret = remove(ndir);
            if (ret != 0) {
                mtp_fs_closedir(dir);
                TR_DEBUG(0, "%s: error, rmpath:%s", __FUNCTION__, ndir);
                return -1;
            }
            TR_DEBUG(0, "%s: ok, rmpath:%s", __FUNCTION__, ndir);
        }
        type = 0;
        memset(name, 0x00, sizeof(name));
    }

    mtp_fs_closedir(dir);
    ret = remove(path);
    if (ret != 0) {
        TR_DEBUG(0, "%s: error, rmpath:%s", __FUNCTION__, path);
        return -1;
    }
    TR_DEBUG(0, "%s: ok, rmpath:%s", __FUNCTION__, path);
    return 0;
}

int32_t mtp_fs_remove(const char *path)
{
    struct stat statbuf;
    int32_t ret;
    ret = stat(path, &statbuf);
    if (ret == 0) {
        if (S_ISDIR(statbuf.st_mode)) {
            ret = mtp_fs_delete_dir(path);
        } else {
            ret = remove(path);
        }
        return ret;
    }
    return 0;
}

int32_t mtp_fs_rename(const char *oldpath, const char *newpath)
{
    bool exist;
    int32_t ret;
    exist = mtp_fs_file_exist(oldpath);
    if (exist == false) {
        TR_ERROR(0, "%s: file not exist:%s", __FUNCTION__, oldpath);
        return -1;
    }
    exist = mtp_fs_file_exist(newpath);
    if (exist == true) {
        TR_ERROR(0, "%s: file exist:%s", __FUNCTION__, newpath);
        return -1;
    }
    ret = rename(oldpath, newpath);
    if (ret != 0)
        return -1;
    return 0;
}

bool mtp_fs_file_exist(const char *path)
{
    struct stat result;
    int32_t ret;
    ret = stat(path, &result);
    if (ret == 0) {
        return true;
    }
    return false;
}

int32_t mtp_fs_fwrite(void *fp, const char *buff, uint32_t offset, uint32_t len)
{
    int32_t ret;
    ret = fseek((FILE *)fp, offset, SEEK_SET);
    if (ret != 0) {
        return -1;
    }
    ret = fwrite(buff, len, 1, (FILE *)fp);
    if (ret != 1) {
        return -1;
    }
    return len;
}

void *mtp_fs_fopen(const char *path)
{
    FILE *fp = NULL;
    fp = fopen(path, "ab+");
    if (fp == NULL) {
        AOS_FS_TRACE(0, FS_ERR_TAG"fopen wrong, path=%s", __FS_ERR_WHERE__, path);
        return NULL;
    }
    return (void *)fp;
}

void mtp_fs_fclose(void *fp)
{
    if (fp)
        fclose((FILE *)fp);
}

int32_t mtp_fs_fread(void *fp, char *buff, uint32_t offset, uint32_t len)
{
    int32_t ret;
    ret = fseek((FILE *)fp, offset, SEEK_SET);
    if (ret != 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"fseek wrong, offset=%d ret=%d len=%d", __FS_ERR_WHERE__, offset, ret, len);
        return -1;
    }
    ret = fread(buff, len, 1, (FILE *)fp);
    if (ret != 1) {
        AOS_FS_TRACE(0, FS_ERR_TAG"fread wrong, offset=%d ret=%d len=%d", __FS_ERR_WHERE__, offset, ret, len);
        return -1;
    }
    AOS_FS_TRACE(2, FS_DEBUG_TAG"offset=%d ret=%d len=%d", __FS_DEBUG_WHERE__, offset, ret, len);
    return len;
}
