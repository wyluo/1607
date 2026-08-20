/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <fcntl.h>
#include "vfs_ops.h"
#include "lfs.h"
#include "lfs_flash.h"
#include "cmsis_os.h"
#include "plat_addr_map.h"

static const char *lfs_mount_path = "/data";

#ifndef LFS_READBUF_SIZE
#define LFS_READBUF_SIZE        256
#endif

#ifndef LFS_PROGBUF_SIZE
#define LFS_PROGBUF_SIZE        256
#endif

#ifndef LFS_LOOKAHEAD_SIZE
#define LFS_LOOKAHEAD_SIZE      16
#endif

#ifndef LFS_CACHE_SIZE
#define LFS_CACHE_SIZE          256
#endif

#ifndef LFS_BLOCK_SIZE
#define LFS_BLOCK_SIZE          4096
#endif

#define LFS_BLOCK_CNT           (LFS_BIN_SIZE / LFS_BLOCK_SIZE)

#define CHECK_PATH_VALID(x)     false

/// littlefs object
// static struct lfs_config    g_ops_cfg;
static lfs_t                g_lfs;



/* Relative path convert */
static char *path_convert(const char *path)
{
    int32_t len, prefix;
    char *target_path, *p;

    if (path == NULL) {
        return NULL;
    }

    len = strlen(path);
    prefix = strlen(lfs_mount_path);
    if (strncmp(lfs_mount_path, path, prefix) != 0) {
        return NULL;
    }

    len = len - prefix;
    target_path =(char *)malloc(len + 1);
    if (target_path == NULL) {
        return NULL;
    }

    memset(target_path, 0, len + 1);
    if (len > 0) {
        p = (char *)(path + prefix + 1);
        memcpy(target_path, p, len - 1);
    }

    target_path[len] = '\0';
    return target_path;
}


/// littlefs read write erase sync functions adpat for flash

static int32_t FSPREFIX(block_read)(const struct lfs_config *c, lfs_block_t block,
                             lfs_off_t off, void *dst, lfs_size_t size)
{
    uint32_t addr = c->block_size * block + off;
#if (FS_FLASH_SIZE > 0)
    return hal_flash_read((hal_partition_t)HAL_PARTITION_LITTLEFS, &addr, dst, size);
#elif (PSRAMFS_SIZE > 0)
    uint32_t psramfs_nc_addr = PSRAMFS_BASE + addr;
    osMutexWaitRw();
    my_memcpy(dst, (void *)psramfs_nc_addr, size);
    osMutexReleaseRw();
    return 0;
#else
    return 0;
#endif
}

static int32_t FSPREFIX(block_write)(const struct lfs_config *c, lfs_block_t block,
                              lfs_off_t off, const void *dst, lfs_size_t size)
{
#if (FS_FLASH_SIZE > 0)
    uint32_t addr = c->block_size * block + off;

    return hal_flash_write((hal_partition_t)HAL_PARTITION_LITTLEFS, &addr, dst, size);
#else
    return 0;
#endif
}

static int32_t FSPREFIX(block_erase)(const struct lfs_config *c, lfs_block_t block)
{
#if (FS_FLASH_SIZE > 0)
    uint32_t addr = c->block_size * block;

    return hal_flash_erase((hal_partition_t)HAL_PARTITION_LITTLEFS, addr, c->block_size);
#else
    return 0;
#endif
}

static int32_t FSPREFIX(block_sync)(const struct lfs_config *c)
{
    return 0;
}

///  vfs ops lock

osMutexDef(vfs_ops_lock);
static osMutexId g_lock = NULL;

static void ops_lock(void)
{
    osMutexWait(g_lock, osWaitForever);
}

static void ops_unlock(void)
{
    osMutexRelease(g_lock);
}

/// littlefs default config

static char native_lfs_read_buffer[LFS_READBUF_SIZE];
static char native_lfs_prog_buffer[LFS_PROGBUF_SIZE];
static char native_lfs_lookahead_buffer[LFS_LOOKAHEAD_SIZE];

static struct lfs_config default_cfg = {
    // block device operations
    .read  = FSPREFIX(block_read),
    .prog  = FSPREFIX(block_write),
    .erase = FSPREFIX(block_erase),
    .sync  = FSPREFIX(block_sync),

    // block device configuration
    .read_size = LFS_READBUF_SIZE,
    .prog_size = LFS_PROGBUF_SIZE,
    .block_size = LFS_BLOCK_SIZE,
    .block_count = LFS_BLOCK_CNT,
    .cache_size = LFS_CACHE_SIZE,
    .lookahead_size = LFS_LOOKAHEAD_SIZE,
    .block_cycles = 1000,

    // buffer
    .read_buffer = native_lfs_read_buffer,
    .prog_buffer = native_lfs_prog_buffer,
    .lookahead_buffer = native_lfs_lookahead_buffer,
};


int32_t FSPREFIX(mount)(void)
{
    ENTER();

    int32_t ret = -1;
    if (g_lock == NULL) {
        g_lock = osMutexCreate(osMutex(vfs_ops_lock));
    }
    ops_lock();
    ret = lfs_mount(&g_lfs, &default_cfg);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(unmount)(void)
{
    ENTER();

    int32_t ret = -1;

    ops_lock();
    ret = lfs_unmount(&g_lfs);
    ops_unlock();

    osMutexDelete(g_lock);

    LEAVE();

    return ret;
}


/// directory operate functions 

int32_t FSPREFIX(mkdir)(const char *path)
{
    ENTER();

    int32_t ret = -1;
#ifndef LFS_READONLY
    if (CHECK_PATH_VALID(path))
        return ret;

    ops_lock();
    ret = lfs_mkdir(&g_lfs, path_convert(path));
    ops_unlock();
#endif
    LEAVE();

    return ret;
}

int32_t FSPREFIX(rmdir)(const char *path)
{
    ENTER();

    int32_t ret = -1;
#ifndef LFS_READONLY
    if (CHECK_PATH_VALID(path))
        return ret;

    ops_lock();
    ret = lfs_remove(&g_lfs, path_convert(path));
    ops_unlock();
#endif
    return ret;
}

FS_DIR *FSPREFIX(opendir)(const char *path)
{
    ENTER();

    int32_t ret = -1;

    if (CHECK_PATH_VALID(path))
        return NULL;

    FS_DIR *dirp = (FS_DIR *)malloc(sizeof(FS_DIR));
    if (dirp == NULL)
        return NULL;

    memset(dirp, 0, sizeof(FS_DIR));

    dirp->_fsDir = malloc(sizeof(lfs_dir_t));
    if (dirp->_fsDir == NULL)
    {
        free(dirp);
        return NULL;
    }

    memset(dirp->_fsDir, 0, sizeof(lfs_dir_t));
    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;
    dirp->_info = NULL;

    ops_lock();
    ret = lfs_dir_open(&g_lfs, _dir, path_convert(path));
    ops_unlock();

    if (ret < 0)
    {
        free(dirp->_fsDir);
        free(dirp);
        dirp->_fsDir = NULL;
        dirp = NULL;
    }

    LEAVE();

    return (FS_DIR *)dirp;
}

int32_t FSPREFIX(closedir)(FS_DIR *dirp)
{
    ENTER();

    int32_t ret = -1;

    if (dirp == NULL)
        return ret;

    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;

    ops_lock();
    ret = lfs_dir_close(&g_lfs, _dir);
    ops_unlock();

    if (ret >= 0)
    {
        free(dirp->_fsDir);
        dirp->_fsDir = NULL;
        if (dirp->_info != NULL)
        {
            free(dirp->_info);
            dirp->_info = NULL;
        }

        free(dirp);
        dirp = NULL;
    }

    LEAVE();

    return ret;
}

int32_t FSPREFIX(readdir)(FS_DIR *dirp)
{
    ENTER();

    int32_t ret = -1;

    if (dirp == NULL)
        return ret;

    // custom while dir info changed
    if (dirp->_info == NULL)
        dirp->_info = malloc(sizeof(FS_FINFO));

    if (dirp->_info == NULL)
    {
        FSPREFIX(closedir)(dirp);
        return ret;
    }

    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;
    struct lfs_info info;

    ops_lock();
    ret = lfs_dir_read(&g_lfs, _dir, &info);
    ops_unlock();

    dirp->_info->ftype = info.type;
    dirp->_info->fsize = info.size;
    if (dirp->_info->fname != NULL)
        memcpy(dirp->_info->fname, info.name, FNAME_MAX);


    LEAVE();

    return ret;
}

int32_t FSPREFIX(rewinddir)(FS_DIR *dirp)
{
    ENTER();

    int32_t ret = -1;

    if (dirp == NULL)
        return ret;

    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;

    ops_lock();
    ret = lfs_dir_rewind(&g_lfs, _dir);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(telldir)(FS_DIR *dirp)
{
    ENTER();

    int32_t ret = -1;

    if (dirp == NULL)
        return ret;

    
    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;

    ops_lock();
    ret = lfs_dir_tell(&g_lfs, _dir);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(seekdir)(FS_DIR *dirp, int32_t loc)
{
    ENTER();

    int32_t ret = -1;

    if (dirp == NULL)
        return ret;

    
    lfs_dir_t *_dir = (lfs_dir_t *)dirp->_fsDir;

    ops_lock();
    ret = lfs_dir_seek(&g_lfs, _dir, (lfs_off_t)loc);
    ops_unlock();

    LEAVE();

    return ret;
}


static uint32_t mode_convert(uint32_t flags)
{
    uint32_t mode, res = 0;

    mode = flags & O_ACCMODE;
    if (mode == O_RDONLY) {
        res |= LFS_O_RDONLY;
    } else if (mode == O_WRONLY) {
        res |= LFS_O_WRONLY;
    } else if (mode == O_RDWR) {
        res |= LFS_O_RDWR;
    }

    if (flags & O_CREAT) {
        res |= LFS_O_CREAT;
    }
    if (flags & O_EXCL) {
        res |= LFS_O_EXCL;
    }
    if (flags & O_TRUNC) {
        res |= LFS_O_TRUNC;
    }
    if (flags & O_APPEND) {
        res |= LFS_O_CREAT | LFS_O_APPEND;
    }
    return res;
}

/// file operate functions
FS_FILE *FSPREFIX(open)(char *path, int flags)
{
    ENTER();

    int32_t ret = -1;

    if (CHECK_PATH_VALID(path))
        return NULL;

    FS_FILE *filep = (FS_FILE *)malloc(sizeof(FS_FILE));
    if (filep == NULL)
        return NULL;

    memset(filep, 0, sizeof(FS_FILE));

    filep->_fsFile = malloc(sizeof(lfs_file_t));
    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;
    filep->_info =  NULL;

    uint32_t _flags = mode_convert(flags);

    ops_lock();
    ret = lfs_file_open(&g_lfs, _file, path_convert(path), _flags);
    ops_unlock();

    if (ret < 0)
    {
        printf("%s ret:%d\r\n",__func__,ret);
        free(filep);
        filep = NULL;
    }

    LEAVE();

    return filep;
}

int32_t FSPREFIX(close)(FS_FILE *filep)
{
    ENTER();

    int32_t ret = -1;

    if (filep == NULL)
        return ret;

    if (filep->_fsFile == NULL)
        return ret;

    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;

    ops_lock();
    ret = lfs_file_close(&g_lfs, _file);
    ops_unlock();

    if (ret >= 0)
    {

        free(filep->_fsFile);
        filep->_fsFile = NULL;

        if (filep->_info != NULL)
        {
            free(filep->_info);
            filep->_info = NULL;
        }

        free(filep);
        filep = NULL;
    }

    LEAVE();

    return ret;
}

int32_t FSPREFIX(read)(FS_FILE *filep, char *buf, uint32_t len)
{
    ENTER();

    int32_t ret = -1;

    if (NULL == buf || filep == NULL)
        return ret;

    if (filep->_fsFile == NULL)
        return ret;

    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;

    ops_lock();
    ret = lfs_file_read(&g_lfs, _file, buf, len);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(write)(FS_FILE *filep, const char *buf, uint32_t len)
{
    ENTER();

    int32_t ret = -1;
#ifndef LFS_READONLY
    if (NULL == buf || filep == NULL)
        return ret;

    if (filep->_fsFile == NULL)
        return ret;

    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;

    ops_lock();
    ret = lfs_file_write(&g_lfs, _file, buf, len);
    ops_unlock();
#endif
    LEAVE();

    return ret;
}

int32_t FSPREFIX(lseek)(FS_FILE *filep, int64_t off, int32_t whence)
{
    ENTER();

    int32_t ret = -1;

    if (filep == NULL)
        return ret;
    
    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;

    ops_lock();
    ret = lfs_file_seek(&g_lfs, _file, off, whence);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(sync)(FS_FILE *filep)
{
    ENTER();

    int32_t ret = -1;

    if (filep == NULL)
        return ret;

    lfs_file_t *_file = (lfs_file_t *)filep->_fsFile;

    ops_lock();
    ret = lfs_file_sync(&g_lfs, _file);
    ops_unlock();

    LEAVE();

    return ret;
}

int32_t FSPREFIX(stat)(char *path, FS_FINFO *finfo)
{
    ENTER();

    int32_t ret = -1;

    if (CHECK_PATH_VALID(path) || finfo == NULL)
        return ret;

    struct lfs_info info;

    ops_lock();
    ret = lfs_stat(&g_lfs, path_convert(path), &info);
    ops_unlock();

    if (ret < 0)
        return ret;

    // custom while dir info changed
    finfo->ftype = info.type;
    finfo->fsize = info.size;
    finfo->fname = info.name;

    LEAVE();

    return ret;
}

int32_t FSPREFIX(remove)(const char *path)
{
    ENTER();

    int32_t ret = -1;
#ifndef LFS_READONLY
    if (CHECK_PATH_VALID(path))
        return ret;

    ops_lock();
    ret = lfs_remove(&g_lfs, path_convert(path));
    ops_unlock();
#endif
    LEAVE();

    return ret;
}

int32_t FSPREFIX(rename)(const char *oldPath, const char *newPath)
{
    ENTER();

    int32_t ret = -1;
#ifndef LFS_READONLY
    if (CHECK_PATH_VALID(oldPath) || CHECK_PATH_VALID(newPath))
        return ret;

    ops_lock();
    ret = lfs_rename(&g_lfs, path_convert(oldPath), path_convert(newPath));
    ops_unlock();
#endif
    LEAVE();

    return ret;
}
