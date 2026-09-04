/****************************************************************************
 * fs/fatfs/fatfs_vfs.c
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <assert.h>
#ifdef AOS_FS_USE_HAL_RTC_TIME
#include "pmu.h"
#endif
#include "conf/fs_config.h"
#include "conf/fs_memory.h"
#include "conf/fs_mutex.h"
#include "fs/fserrno.h"
#include "fs/fcntl.h"
#include "fs/fs.h"
#include "fs/stat.h"
#include "fs/ioctl.h"
#include "fs/statfs.h"
#include "inode/inode.h"
#include "system_utils.h"
#include "fs/fatfs_attr.h"

#define DIR DIR_
#include "ff.h"
#include "diskio.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* FAT: Log2 of sector size in unit of byte (BYTE) */

#define FATFS_BytesPerSectorShift_FIELD  108

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct fatfs_dir_s {
    struct fs_dirent_s base;
    DIR dir;
};

struct fatfs_file_s {
    int        refs;
    char       path[PATH_MAX + 3];
    FIL        f;
};

struct fatfs_mountpt_s {
    FATFS      fat;
    BYTE       pdrv;
    void      *lock;
};

struct fatfs_driver_s {
    FAR struct inode *drv;
    int ratio;
};

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

static int     fatfs_open(FAR struct file *filep, FAR const char *relpath,
                          int oflags, mode_t mode);
static int     fatfs_close(FAR struct file *filep);
static ssize_t fatfs_read(FAR struct file *filep, FAR char *buffer,
                          size_t buflen);
static ssize_t fatfs_write(FAR struct file *filep, FAR const char *buffer,
                           size_t buflen);
static off_t   fatfs_seek(FAR struct file *filep, off_t offset, int whence);
static int     fatfs_ioctl(FAR struct file *filep, int cmd,
                           unsigned long arg);

static int     fatfs_sync(FAR struct file *filep);
static int     fatfs_dup(FAR const struct file *oldp, FAR struct file *newp);
static int     fatfs_fstat(FAR const struct file *filep,
                           FAR struct stat *buf);
static int     fatfs_fchstat(FAR const struct file *filep,
                             FAR const struct stat *buf, int flags);
static int     fatfs_truncate(FAR struct file *filep, off_t length);

static int     fatfs_opendir(FAR struct inode *mountpt,
                             FAR const char *relpath,
                             FAR struct fs_dirent_s **dir);
static int     fatfs_closedir(FAR struct inode *mountpt,
                              FAR struct fs_dirent_s *dir);
static int     fatfs_readdir(FAR struct inode *mountpt,
                             FAR struct fs_dirent_s *dir,
                             FAR struct dirent *entry);
static int     fatfs_rewinddir(FAR struct inode *mountpt,
                               FAR struct fs_dirent_s *dir);

static int     fatfs_bind(FAR struct inode *driver,
                          FAR const void *data, FAR void **handle);
static int     fatfs_unbind(FAR void *handle, FAR struct inode **driver,
                            unsigned int flags);
static int     fatfs_statfs(FAR struct inode *mountpt,
                            FAR struct statfs *buf);

static int     fatfs_unlink(FAR struct inode *mountpt,
                            FAR const char *relpath);
static int     fatfs_mkdir(FAR struct inode *mountpt,
                           FAR const char *relpath, mode_t mode);
static int     fatfs_rmdir(FAR struct inode *mountpt,
                           FAR const char *relpath);
static int     fatfs_rename(FAR struct inode *mountpt,
                            FAR const char *oldrelpath,
                            FAR const char *newrelpath);
static int     fatfs_stat(FAR struct inode *mountpt,
                          FAR const char *relpath, FAR struct stat *buf);
static int     fatfs_chstat(FAR struct inode *mountpt,
                            FAR const char *relpath,
                            FAR const struct stat *buf, int flags);

/****************************************************************************
 * Private Data
 ****************************************************************************/

static void *g_lock = NULL;

/* The number of block device mounted */

static struct fatfs_driver_s g_drv[FF_VOLUMES];

/****************************************************************************
 * Public Data
 ****************************************************************************/

/* See fs_mount.c -- this structure is explicitly extern'ed there.
 * We use the old-fashioned kind of initializers so that this will compile
 * with any compiler.
 */

const struct mountpt_operations fatfs_operations = {
    fatfs_open,          /* open */
    fatfs_close,         /* close */
    fatfs_read,          /* read */
    fatfs_write,         /* write */
    fatfs_seek,          /* seek */
    fatfs_ioctl,         /* ioctl */
#ifdef CONFIG_MOUNTPT_MMAP
    NULL,                /* mmap */
#endif
    fatfs_truncate,      /* truncate */

    fatfs_sync,          /* sync */
    fatfs_dup,           /* dup */
    fatfs_fstat,         /* fstat */
    fatfs_fchstat,       /* fchstat */

    fatfs_opendir,       /* opendir */
    fatfs_closedir,      /* closedir */
    fatfs_readdir,       /* readdir */
    fatfs_rewinddir,     /* rewinddir */

    fatfs_bind,          /* bind */
    fatfs_unbind,        /* unbind */
    fatfs_statfs,        /* statfs */

    fatfs_unlink,        /* unlink */
    fatfs_mkdir,         /* mkdir */
    fatfs_rmdir,         /* rmdir */
    fatfs_rename,        /* rename */
    fatfs_stat,          /* stat */
    fatfs_chstat,         /* chstat */
};

/****************************************************************************
 * Private Functions
 ****************************************************************************/

static time_t fatfs_timegm_get(struct tm *gm)
{
    time_t sec;
    struct RTC_CALENDAR_FORMAT_T cur_time;
    cur_time.year = gm->tm_year + 1900;
    cur_time.month = gm->tm_mon + 1;
    cur_time.day = gm->tm_mday;
    cur_time.hour = gm->tm_hour;
    cur_time.minute = gm->tm_min;
    cur_time.second = gm->tm_sec;
    sec = rtc_calendar_to_unix(&cur_time);
    return sec;
}

static BYTE fatfs_alloc_slot(FAR struct inode *drv)
{
    BYTE i;

    if (g_lock == NULL)
        g_lock = fs_mutex_create("fatfs_g_lock");

    fs_mutex_lock(g_lock);

    for (i = 0; i < FF_VOLUMES; i++) {
        if (g_drv[i].drv == NULL) {
            g_drv[i].drv = drv;
            g_drv[i].ratio = 1;
            fs_mutex_unlock(g_lock);
            return i;
        }
    }

    fs_mutex_unlock(g_lock);
    return UCHAR_MAX;
}

static FAR struct inode *fatfs_free_slot(BYTE pdrv)
{
    FAR struct inode *drv;

    fs_mutex_lock(g_lock);
    drv = g_drv[pdrv].drv;
    g_drv[pdrv].drv = NULL;
    fs_mutex_unlock(g_lock);
    return drv;
}

static int fatfs_convert_result(FRESULT ret)
{
    switch (ret) {
        case FR_OK:
            return 0;

        case FR_DISK_ERR:
        case FR_NOT_READY:
        case FR_MKFS_ABORTED:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -EIO);
            return -EIO;

        case FR_NO_FILE:
        case FR_NO_PATH:
            return -ENOENT;

        case FR_INVALID_NAME:
        case FR_INVALID_OBJECT:
        case FR_INVALID_DRIVE:
        case FR_NOT_ENABLED:
        case FR_NO_FILESYSTEM:
        case FR_INVALID_PARAMETER:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -EINVAL);
            return -EINVAL;

        case FR_DENIED:
        case FR_WRITE_PROTECTED:
        case FR_LOCKED:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -EPERM);
            return -EPERM;

        case FR_EXIST:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -EEXIST);
            return -EEXIST;

        case FR_TIMEOUT:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -ETIMEDOUT);
            return -ETIMEDOUT;

        case FR_NOT_ENOUGH_CORE:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -ENOMEM);
            return -ENOMEM;

        case FR_TOO_MANY_OPEN_FILES:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -ENMFILE);
            return -ENMFILE;

        case FR_INT_ERR:
        default:
            AOS_FS_TRACE(0, FS_ERR_TAG"res: %d ret: %d", __FS_ERR_WHERE__, ret, -EFAULT);
            return -EFAULT;
    }
}

static int fatfs_convert_oflags(int oflags)
{
    BYTE openmode;
    if (oflags & O_RDWR)
    {
        openmode = FA_READ | FA_WRITE;
    }
    else if (oflags & O_WRONLY)
    {
        openmode = FA_WRITE;
    }
    else
    {
        openmode = FA_READ;
    }
    if (oflags & O_CREAT)
    {
        if (oflags & O_TRUNC)
        {
            openmode |= FA_CREATE_ALWAYS;
        }
        else
        {
            openmode |= FA_OPEN_ALWAYS;
        }
    }
    return openmode;
}

/****************************************************************************
 * Name: fatfs_open
 ****************************************************************************/

static int fatfs_open(FAR struct file *filep, FAR const char *relpath,
                      int oflags, mode_t mode)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret;

    fs = filep->f_inode->i_private;
    fp = fs_mm_zalloc(sizeof(*fp) - FF_MAX_SS + SS(&fs->fat));
    if (!fp) {
        return -ENOMEM;
    }

    fs_mutex_lock(fs->lock);

    fp->path[0] = '0' + fs->pdrv;
    fp->path[1] = ':';
    fp->path[2] = '\0';
    oflags = fatfs_convert_oflags(oflags);
    strlcat(fp->path, relpath, sizeof(fp->path));
    ret = fatfs_convert_result(f_open(&fp->f, fp->path, oflags));
    if (ret < 0) {
        fs_mm_free(fp);
        goto errsem;
    }

    /* In append mode, need to set the file pointer to end of the file */

    if (filep->f_oflags & O_APPEND) {
        filep->f_pos = f_size(&fp->f);
    }

    fp->refs = 1;
    filep->f_priv = fp;

errsem:
    fs_mutex_unlock(fs->lock);
    AOS_FS_TRACE(2, FS_DEBUG_TAG"ret=%d oflags=%d", __FS_ERR_WHERE__, ret, oflags);
    return ret;
}

/****************************************************************************
 * Name: fatfs_close
 ****************************************************************************/

static int fatfs_close(FAR struct file *filep)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret = FS_OK;

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    if (--fp->refs <= 0) {
        ret = fatfs_convert_result(f_close(&fp->f));
        if (ret < 0) {
            fp->refs++;
        }
    }

    fs_mutex_unlock(fs->lock);
    if (fp->refs <= 0 && ret >= 0) {
        fs_mm_free(fp);
    }

    return ret;
}

/****************************************************************************
 * Name: fatfs_read
 ****************************************************************************/

static ssize_t fatfs_read(FAR struct file *filep, FAR char *buffer,
                          size_t buflen)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    ssize_t ret;
    UINT size;

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    if (filep->f_pos != f_tell(&fp->f)) {
        ret = fatfs_convert_result(f_lseek(&fp->f, filep->f_pos));
        if (ret < 0) {
            goto errout_with_sem;
        }
    }

    ret = fatfs_convert_result(f_read(&fp->f, buffer, buflen, &size));
    if (ret >= 0) {
        filep->f_pos += size;
        ret = size;
    }

errout_with_sem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_write
 ****************************************************************************/

static ssize_t fatfs_write(FAR struct file *filep, FAR const char *buffer,
                           size_t buflen)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    ssize_t ret;
    UINT size;

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    if (filep->f_pos != f_tell(&fp->f)) {
        ret = fatfs_convert_result(f_lseek(&fp->f, filep->f_pos));
        if (ret < 0) {
            goto errout_with_sem;
        }
    }

    /* In append mode, need to set the file pointer to end of the file */

    if ((filep->f_oflags & O_APPEND) && f_tell(&fp->f) < f_size(&fp->f)) {
        ret = fatfs_convert_result(f_lseek(&fp->f, f_size(&fp->f)));
        if (ret < 0) {
            goto errout_with_sem;
        }

        filep->f_pos = f_size(&fp->f);
    }

    ret = fatfs_convert_result(f_write(&fp->f, buffer, buflen, &size));
    if (ret >= 0) {
        filep->f_pos += size;
        ret = size;
    }

errout_with_sem:
    fs_mutex_unlock(fs->lock);
    AOS_FS_TRACE(2, FS_DEBUG_TAG"ret=%d", __FS_DEBUG_WHERE__, ret);
    return ret;
}

/****************************************************************************
 * Name: fatfs_seek
 ****************************************************************************/

static off_t fatfs_seek(FAR struct file *filep, off_t offset, int whence)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    off_t ret = 0;

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    /* Map the offset according to the whence option */

    switch (whence) {
        case SEEK_SET:
            break;

        case SEEK_CUR:
            offset += filep->f_pos;
            break;

        case SEEK_END:
            offset += f_size(&fp->f);
            break;

        default:
            fs_mutex_unlock(fs->lock);
            return -EINVAL;
    }

    if (offset >= 0) {
        filep->f_pos = offset;
    } else {
        ret = -EINVAL;
    }

    fs_mutex_unlock(fs->lock);
    AOS_FS_TRACE(2, FS_DEBUG_TAG"offset=%ld whence=%d ret=%d", __FS_DEBUG_WHERE__, offset, whence, (int)(ret < 0 ? ret : offset));
    return ret < 0 ? ret : offset;
}

/****************************************************************************
 * Name: fatfs_ioctl
 ****************************************************************************/

static int fatfs_ioctl(FAR struct file *filep, int cmd, unsigned long arg)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret = FS_OK;

    /* Recover our private data from the struct file instance */

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    if (cmd == FIOC_FILEPATH) {
        FAR char *ptr = (FAR char *)((uintptr_t)arg);
        inode_getpath(filep->f_inode, ptr, PATH_MAX);
        strcat(ptr, &fp->path[2]);
    } else {
        FAR struct inode *drv = g_drv[fs->pdrv].drv;
        if (drv->u.i_bops->ioctl) {
            ret = drv->u.i_bops->ioctl(drv, cmd, arg);
        } else {
            ret = -ENOTTY;
        }
    }

    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_sync
 *
 * Description: Synchronize the file state on disk to match internal, in-
 *   memory state.
 *
 ****************************************************************************/

static int fatfs_sync(FAR struct file *filep)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret;

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);
    ret = fatfs_convert_result(f_sync(&fp->f));
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_dup
 *
 * Description: Duplicate open file data in the new file structure.
 *
 ****************************************************************************/

static int fatfs_dup(FAR const struct file *oldp, FAR struct file *newp)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret = FS_OK;

    /* Recover our private data from the struct file instance */

    fp = oldp->f_priv;
    fs = oldp->f_inode->i_private;

    fs_mutex_lock(fs->lock);
    fp->refs++;
    newp->f_priv = fp;
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: fatfs_stat_i
 ****************************************************************************/

static int fatfs_stat_i(FAR const char *path, FAR struct stat *buf)
{
    struct tm gm;
    FILINFO fno;
    int ret;

    memset(buf, 0, sizeof(struct stat));
    buf->st_mode |= S_IRWXO | S_IRWXG | S_IRWXU;
    if (path[2] == '\0') {
        buf->st_mode |= S_IFDIR;
        return FS_OK;
    }

    ret = fatfs_convert_result(f_stat(path, &fno));
    if (ret < 0) {
        return ret;
    }

    if (fno.fattrib & AM_DIR) {
        buf->st_mode |= S_IFDIR;
    } else {
        buf->st_mode |= S_IFREG;
    }

    buf->st_size  = fno.fsize;

    memset(&gm, 0, sizeof(gm));
    gm.tm_year    = 80 + (fno.fdate >> 9);
    gm.tm_mon     = ((fno.fdate >> 5) & 0xf) - 1;
    gm.tm_mday    = fno.fdate & 0x1f;
    gm.tm_hour    = fno.ftime >> 11;
    gm.tm_min     = (fno.ftime >> 5) & 0x3f;
    gm.tm_sec     = (fno.ftime & 0x1f) << 1;
    buf->st_mtime = fatfs_timegm_get(&gm);
    buf->st_atime = buf->st_mtime;
    buf->st_ctime = buf->st_mtime;

    return ret;
}

/****************************************************************************
 * Name: fatfs_fstat
 *
 * Description:
 *   Obtain information about an open file associated with the file
 *   descriptor 'fd', and will write it to the area pointed to by 'buf'.
 *
 ****************************************************************************/

static int fatfs_fstat(FAR const struct file *filep, FAR struct stat *buf)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);

    /* Synchronize the File */

    ret = fatfs_convert_result(f_sync(&fp->f));
    if (ret < 0) {
        goto errsem;
    }

    ret = fatfs_stat_i(fp->path, buf);

errsem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_chstat_i
 ****************************************************************************/

static int fatfs_chstat_i(FAR const char *path,
                          FAR const struct stat *buf, int flags)
{
    if (flags & CH_STAT_MODE) {
        const mode_t VALID_MODE_MASK = S_IFREG | S_IFDIR |
                                       S_IRWXU | S_IRWXG | S_IRWXO;
        if (buf->st_mode & ~VALID_MODE_MASK) {
            return -EPERM;
        }
    }

    if ((flags & CH_STAT_GID) || (flags & CH_STAT_UID)) {
        return -EPERM;
    }

    if (flags & CH_STAT_MTIME) {
        struct tm gm;
        FILINFO fno;

        gmtime_r(&buf->st_mtime, &gm);
        fno.fdate = ((gm.tm_year - 80) << 9) | ((gm.tm_mon + 1) << 5) |
                    gm.tm_mday;
        fno.ftime = (gm.tm_hour << 11) | (gm.tm_min << 5) | (gm.tm_sec >> 1);
        return fatfs_convert_result(f_utime(path, &fno));
    }

    return FS_OK;
}

/****************************************************************************
 * Name: fatfs_fchstat
 ****************************************************************************/

static int fatfs_fchstat(FAR const struct file *filep,
                         FAR const struct stat *buf, int flags)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    int ret;

    /* Recover our private data from the struct file instance */

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);
    ret = fatfs_chstat_i(fp->path, buf, flags);
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_truncate
 *
 * Description:
 *   Set the length of the open, regular file associated with the file
 *   structure 'filep' to 'length'.
 *
 ****************************************************************************/

static int fatfs_truncate(FAR struct file *filep, off_t length)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_file_s *fp;
    FAR char *buffer = NULL;
    int ret = FS_OK;

    /* Recover our private data from the struct file instance */

    fp = filep->f_priv;
    fs = filep->f_inode->i_private;

    fs_mutex_lock(fs->lock);
    if (length < f_size(&fp->f)) {
        ret = fatfs_convert_result(f_lseek(&fp->f, length));
        if (ret < 0) {
            goto errsem;
        }

        ret = fatfs_convert_result(f_truncate(&fp->f));
    } else if (length > f_size(&fp->f)) {
        ret = fatfs_convert_result(f_lseek(&fp->f, f_size(&fp->f)));
        if (ret < 0) {
            goto errsem;
        }

        length -= f_size(&fp->f);
        buffer = fs_mm_zalloc(SS(&fs->fat));
        if (buffer == NULL) {
            goto errbuf;
        }

        while (length > 0) {
            UINT size;
            if (length >= SS(&fs->fat)) {
                ret = fatfs_convert_result(f_write(&fp->f, buffer,
                                                   SS(&fs->fat), &size));
            } else {
                ret = fatfs_convert_result(f_write(&fp->f, buffer,
                                                   length, &size));
            }

            if (ret < 0) {
                goto errbuf;
            }

            length -= size;
            filep->f_pos += size;
        }

        ret = fatfs_convert_result(f_truncate(&fp->f));
    }

errbuf:
    fs_mm_free(buffer);
errsem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_opendir
 *
 * Description: Open a directory for read access
 *
 ****************************************************************************/

static int fatfs_opendir(FAR struct inode *mountpt,
                         FAR const char *relpath,
                         FAR struct fs_dirent_s **dir)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    FAR struct fatfs_dir_s *fdir;
    int ret;

    /* Recover our private data from the inode instance */

    fs = mountpt->i_private;

    /* Allocate memory for the open directory */

    fdir = fs_mm_zalloc(sizeof(*fdir));
    if (fdir == NULL) {
        return -ENOMEM;
    }

    fs_mutex_lock(fs->lock);

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_opendir(&fdir->dir, strcat(path, relpath)));
    if (ret >= 0) {
        *dir = &fdir->base;
    }

    fs_mutex_unlock(fs->lock);
    if (ret < 0) {
        fs_mm_free(fdir);
    }

    return ret;
}

/****************************************************************************
 * Name: fatfs_closedir
 *
 * Description: Close a directory
 *
 ****************************************************************************/

static int fatfs_closedir(FAR struct inode *mountpt,
                          FAR struct fs_dirent_s *dir)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_dir_s *fdir;
    int ret;

    /* Recover our private data from the inode instance */

    fs = mountpt->i_private;
    fdir = (FAR struct fatfs_dir_s *)dir;

    fs_mutex_lock(fs->lock);
    ret = fatfs_convert_result(f_closedir(&fdir->dir));
    fs_mutex_unlock(fs->lock);
    if (ret >= 0) {
        fs_mm_free(fdir);
    }

    return ret;
}

/****************************************************************************
 * Name: fatfs_readdir
 *
 * Description: Read the next directory entry
 *
 ****************************************************************************/

static int fatfs_readdir(FAR struct inode *mountpt,
                         FAR struct fs_dirent_s *dir,
                         FAR struct dirent *entry)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_dir_s *fdir;
    FILINFO fno;
    int ret;

    /* Recover our private data from the inode instance */

    fdir = (FAR struct fatfs_dir_s *)dir;
    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    ret = fatfs_convert_result(f_readdir(&fdir->dir, &fno));
    if (ret < 0) {
        goto errsem;
    }

    if (!fno.fname[0]) {
        ret = -ENOENT;
        goto errsem;
    }

    if (fno.fattrib & AM_DIR) {
        entry->d_type = DTYPE_DIRECTORY;
    } else {
        entry->d_type = DTYPE_FILE;
    }

    if (fno.fattrib & AM_HID) {
        AOS_FS_TRACE(1, FS_DEBUG_TAG"%s hidden file", __FS_ERR_WHERE__, entry->d_name);
    }

    strlcpy(entry->d_name, fno.fname, sizeof(entry->d_name));

errsem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_rewindir
 *
 * Description: Reset directory read to the first entry
 *
 ****************************************************************************/

static int fatfs_rewinddir(FAR struct inode *mountpt,
                           FAR struct fs_dirent_s *dir)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR struct fatfs_dir_s *fdir;
    int ret;

    fdir = (FAR struct fatfs_dir_s *)dir;
    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);
    ret = fatfs_convert_result(f_rewinddir(&fdir->dir));
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_bind
 ****************************************************************************/

static bool fatfs_match_option(FAR const char *options,
                               FAR const char *option_name)
{
    FAR const char *p;
    size_t length = strlen(option_name);

    for (p = strstr(options, option_name); p; p = strstr(p + 1, option_name)) {
        if ((p == options || *(p - 1) == ',') &&
            (p[length] == ',' || p[length] == '\0')) {
            return true;
        }
    }

    return false;
}

static int fatfs_bind(FAR struct inode *driver, FAR const void *data,
                      FAR void **handle)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR unsigned char *sector;
    struct geometry geo;
    MKFS_PARM opt;
    char path[3];
    int ret;

    /* Create an instance of the mountpt state structure */

    fs = fs_mm_zalloc(sizeof(*fs));
    if (!fs) {
        return -ENOMEM;
    }

    /* Initialize the allocated mountpt state structure. The filesystem is
     * responsible for one reference on the driver inode and does not
     * have to addref() here (but does have to release in unbind().
     */

    fs->pdrv = fatfs_alloc_slot(driver);
    if (fs->pdrv == UCHAR_MAX) {
        ret = -ENMFILE;
        goto errout_with_fs;
    }

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    if (driver->u.i_bops->open) {
        ret = driver->u.i_bops->open(driver);
        if (ret < 0) {
            AOS_FS_TRACE(0, FS_ERR_TAG"%d driver open failed", __FS_ERR_WHERE__, fs->pdrv);
            goto errout_with_pdrv;
        }

        ret = driver->u.i_bops->geometry(driver, &geo);
        if (ret < 0) {
            AOS_FS_TRACE(0, FS_ERR_TAG"Geometry failed: %d", __FS_ERR_WHERE__, ret);
            goto errout_with_open;
        }

        sector = fs_mm_zalloc(geo.geo_sectorsize);
        if (sector == NULL) {
            ret = -ENOMEM;
            goto errout_with_open;
        }

        ret = driver->u.i_bops->read(driver, sector, 0, 1);
        if (ret < 0) {
            AOS_FS_TRACE(0, FS_ERR_TAG"Read failed: %d", __FS_ERR_WHERE__, ret);
            fs_mm_free(sector);
            goto errout_with_open;
        }

        g_drv[fs->pdrv].ratio = (1 <<
                                 sector[FATFS_BytesPerSectorShift_FIELD]) /
                                geo.geo_sectorsize;

        if (g_drv[fs->pdrv].ratio != 1) {
            if (g_drv[fs->pdrv].ratio != CONFIG_FS_FATFS_SECTOR_RATIO)
                g_drv[fs->pdrv].ratio = CONFIG_FS_FATFS_SECTOR_RATIO;
        }
        fs_mm_free(sector);
    }

    AOS_FS_TRACE(0, "\n");
    AOS_FS_TRACE(0, "****fatfs driver geometry****");
    AOS_FS_TRACE(0, "      geo_nsectors : %d", (int)geo.geo_nsectors);
    AOS_FS_TRACE(0, "    geo_sectorsize : %d\n", (int)geo.geo_sectorsize);

    AOS_FS_TRACE(0, "****fatfs ioctl geometry****");
    AOS_FS_TRACE(0, "             RATIO : %d", g_drv[fs->pdrv].ratio);
    AOS_FS_TRACE(0, "  GET_SECTOR_COUNT : %d", (int)geo.geo_nsectors / g_drv[fs->pdrv].ratio);
    AOS_FS_TRACE(0, "   GET_SECTOR_SIZE : %d", (int)geo.geo_sectorsize * g_drv[fs->pdrv].ratio);
    AOS_FS_TRACE(0, "    GET_BLOCK_SIZE : %d\n", (int)geo.geo_sectorsize * g_drv[fs->pdrv].ratio);

    fs->lock = fs_mutex_create("fs_file_lock"); /* Initialize the access control semaphore */

    /* Force format the device if -o forceformat/audoformat  */

    if (data && fatfs_match_option(data, "forceformat")) {
        /* format the device if -o "forceformat"  */

        memset(&opt, 0, sizeof(opt));
        opt.fmt = FM_EXFAT | FM_SFD;
        opt.n_fat = 2;
        g_drv[fs->pdrv].ratio = CONFIG_FS_FATFS_SECTOR_RATIO;
        ret = fatfs_convert_result(f_mkfs(path, &opt, NULL, FF_MAX_SS));
        if (ret < 0) {
            if (ret == -EIO && CONFIG_FS_FATFS_SECTOR_RATIO != 1) {
                g_drv[fs->pdrv].ratio = 1;
                ret = fatfs_convert_result(f_mkfs(path, &opt,
                                                  NULL, FF_MAX_SS));
            }

            if (ret < 0) {
                AOS_FS_TRACE(0, FS_ERR_TAG"ret: %d", __FS_ERR_WHERE__, ret);
                goto errout_with_open;
            }
        }
    }

    ret = fatfs_convert_result(f_mount(&fs->fat, path, 1));
    if (ret < 0) {
        /* Auto format the device if -o "autoformat" */

        if ((ret != -EIO && ret != -EINVAL) ||
            !data || !fatfs_match_option(data, "autoformat")) {
            AOS_FS_TRACE(0, FS_ERR_TAG"ret: %d", __FS_ERR_WHERE__, ret);
            goto errout_with_open;
        }

        g_drv[fs->pdrv].ratio = CONFIG_FS_FATFS_SECTOR_RATIO;
        memset(&opt, 0, sizeof(opt));
        opt.fmt = FM_EXFAT | FM_SFD;
        opt.n_fat = 2;
        ret = fatfs_convert_result(f_mkfs(path, &opt, NULL, FF_MAX_SS));
        if (ret < 0) {
            if (ret == -EIO && CONFIG_FS_FATFS_SECTOR_RATIO != 1) {
                g_drv[fs->pdrv].ratio = 1;
                ret = fatfs_convert_result(f_mkfs(path, &opt,
                                                  NULL, FF_MAX_SS));
            }

            if (ret < 0) {
                AOS_FS_TRACE(0, FS_ERR_TAG"ret: %d", __FS_ERR_WHERE__, ret);
                goto errout_with_open;
            }
        }

        /* Try to mount the device again */

        ret = fatfs_convert_result(f_mount(&fs->fat, path, 1));
        if (ret < 0) {
            AOS_FS_TRACE(0, FS_ERR_TAG"ret: %d", __FS_ERR_WHERE__, ret);
            goto errout_with_open;
        }
    }

    *handle = fs;
    return FS_OK;

errout_with_open:
    fs_mutex_destroy(&fs->lock);
    if (driver->u.i_bops->close) {
        driver->u.i_bops->close(driver);
    }

errout_with_pdrv:
    fatfs_free_slot(fs->pdrv);
errout_with_fs:
    fs_mm_free(fs);
    return ret;
}

/****************************************************************************
 * Name: fatfs_unbind
 *
 * Description: This implements the filesystem portion of the umount
 *  operation.
 *
 ****************************************************************************/

static int fatfs_unbind(FAR void *handle, FAR struct inode **driver,
                        unsigned int flags)
{
    FAR struct fatfs_mountpt_s *fs = handle;
    char path[3];
    int ret;

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_unmount(path));

    /* We hold a reference to the driver but should not but
     * mucking with inodes in this context. So, we will just return
     * our contained reference to the driver inode and let the
     * umount logic dispose of it.
     */

    *driver = fatfs_free_slot(fs->pdrv);
    if ((*driver)->u.i_bops->close) {
        (*driver)->u.i_bops->close(*driver);
    }

    /* Release the mountpoint private data */

    fs_mutex_destroy(&fs->lock);
    fs_mm_free(fs);
    return ret;
}

/****************************************************************************
 * Name: fatfs_statfs
 *
 * Description: Return filesystem statistics
 *
 ****************************************************************************/

static int fatfs_statfs(FAR struct inode *mountpt, FAR struct statfs *buf)
{
    FAR struct fatfs_mountpt_s *fs;
    FAR FATFS *fat;
    DWORD nclst;
    char path[3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    /* Return something for the file system description */

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_getfree(path, &nclst, &fat));
    if (ret < 0) {
        goto errsem;
    }

    buf->f_type    = FATFS_SUPER_MAGIC;
    buf->f_namelen = FF_MAX_LFN;
    buf->f_bsize   = fat->csize * SS(fat);
    buf->f_blocks  = fat->n_fatent - 2;
    buf->f_bfree   = nclst;
    buf->f_bavail  = nclst;

errsem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_unlink
 *
 * Description: Remove a file
 *
 ****************************************************************************/

static int fatfs_unlink(FAR struct inode *mountpt, FAR const char *relpath)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);
    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_unlink(strcat(path, relpath)));
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: fatfs_mkdir
 *
 * Description: Create a directory
 *
 ****************************************************************************/

static int fatfs_mkdir(FAR struct inode *mountpt, FAR const char *relpath,
                       mode_t mode)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);
    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_mkdir(strcat(path, relpath)));
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: fatfs_rmdir
 *
 * Description: Remove a directory
 *
 ****************************************************************************/

static int fatfs_rmdir(FAR struct inode *mountpt, FAR const char *relpath)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    FILINFO fno;
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_convert_result(f_stat(strcat(path, relpath), &fno));
    if (ret < 0) {
        goto errout_with_sem;
    }

    if (fno.fattrib & AM_DIR) {
        ret = fatfs_convert_result(f_rmdir(path));
    } else {
        ret = -ENOTDIR;
    }

errout_with_sem:
    fs_mutex_unlock(fs->lock);
    return ret;
}

/****************************************************************************
 * Name: fatfs_rename
 *
 * Description: Rename a file or directory
 *
 ****************************************************************************/

static int fatfs_rename(FAR struct inode *mountpt,
                        FAR const char *oldrelpath,
                        FAR const char *newrelpath)
{
    FAR struct fatfs_mountpt_s *fs;
    char oldpath[strlen(oldrelpath) + 3];
    char newpath[strlen(newrelpath) + 3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    oldpath[0] = '0' + fs->pdrv;
    oldpath[1] = ':';
    oldpath[2] = '\0';
    newpath[0] = '0' + fs->pdrv;
    newpath[1] = ':';
    newpath[2] = '\0';
    ret = fatfs_convert_result(f_rename(strcat(oldpath, oldrelpath),
                                        strcat(newpath, newrelpath)));
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: fatfs_stat
 *
 * Description: Return information about a file or directory
 *
 ****************************************************************************/

static int fatfs_stat(FAR struct inode *mountpt, FAR const char *relpath,
                      FAR struct stat *buf)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_stat_i(strcat(path, relpath), buf);
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: fatfs_chstat
 ****************************************************************************/

static int fatfs_chstat(FAR struct inode *mountpt, FAR const char *relpath,
                        FAR const struct stat *buf, int flags)
{
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];
    int ret;

    /* Get the mountpoint private data from the inode structure */

    fs = mountpt->i_private;

    fs_mutex_lock(fs->lock);

    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = fatfs_chstat_i(strcat(path, relpath), buf, flags);
    fs_mutex_unlock(fs->lock);

    return ret;
}

/****************************************************************************
 * Name: disk_status
 *
 * Description:
 *   Get drive status.
 *
 * Input Parameters:
 *   pdrv - Physical drive nmuber to identify the drive.
 *
 * Returned Value:
 *   The status of disk is returned.
 *
 ****************************************************************************/

DSTATUS disk_status(BYTE pdrv)
{
    DEBUGASSERT(pdrv < FF_VOLUMES);
    if (g_drv[pdrv].drv) {
        return FS_OK;
    }

    return STA_NOINIT;
}

/****************************************************************************
 * Name: disk_initialize
 *
 * Description:
 *   Initialize a drive
 *
 * Input Parameters:
 *   pdrv - Physical drive nmuber to identify the drive.
 *
 * Returned Value:
 *   The status of disk is returned.
 *
 ****************************************************************************/

DSTATUS disk_initialize(BYTE pdrv)
{
    return disk_status(pdrv);
}

/****************************************************************************
 * Name: disk_read
 *
 * Description:
 *   Read Sector(s)
 *
 * Input Parameters:
 *   pdrv   - Physical drive nmuber to identify the drive.
 *   buff   - Data buffer to store read data.
 *   sector - Start sector in LBA
 *   count  - Number of sectors to read
 *
 * Returned Value:
 *   RES_OK if the read was successfully; A other value (REX_*) is returned
 *   on any failure.
 *
 ****************************************************************************/

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    FAR struct inode *drv;
    ssize_t size;

    DEBUGASSERT(pdrv < FF_VOLUMES);
    drv = g_drv[pdrv].drv;
    count *= g_drv[pdrv].ratio;
    size = drv->u.i_bops->read(drv, buff, sector * g_drv[pdrv].ratio, count);
    if (size != count) {
        AOS_FS_TRACE(0, FS_ERR_TAG"Read failed, size: %d", __FS_ERR_WHERE__, size);
        return RES_ERROR;
    }

    return RES_OK;
}

/****************************************************************************
 * Name: disk_write
 *
 * Description:
 *   Write Sector(s)
 *
 * Input Parameters:
 *   pdrv   - Physical drive nmuber to identify the drive.
 *   buff   - Data to be written
 *   sector - Start sector in LBA
 *   count  - Number of sectors to write
 *
 * Returned Value:
 *   RES_OK if the write was successfully; A other value (REX_*) is returned
 *   on any failure.
 *
 ****************************************************************************/

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    FAR struct inode *drv;
    ssize_t size;

    DEBUGASSERT(pdrv < FF_VOLUMES);
    drv = g_drv[pdrv].drv;
    count *= g_drv[pdrv].ratio;
    size = drv->u.i_bops->write(drv, buff, sector * g_drv[pdrv].ratio, count);
    if (size != count) {
        AOS_FS_TRACE(0, FS_ERR_TAG"Write failed, size: %d", __FS_ERR_WHERE__, size);
        return RES_ERROR;
    }
    AOS_FS_TRACE(2, FS_DEBUG_TAG"sectorCount:%d", __FS_ERR_WHERE__, size);
    return RES_OK;
}

/****************************************************************************
 * Name: disk_ioctl
 *
 * Description:
 *   Control disk.
 *
 * Input Parameters:
 *   pdrv   - Physical drive nmuber to identify the drive.
 *   cmd    - Control code
 *   buff   - Buffer to send/receive control data
 *   count  - Number of sectors to write
 *
 * Returned Value:
 *   The status of disk is returned.
 *
 ****************************************************************************/

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    FAR struct inode *drv;
    int ret = -ENOTTY;

    DEBUGASSERT(pdrv < FF_VOLUMES);
    drv = g_drv[pdrv].drv;
    LBA_t *sec = (LBA_t*)buff;
    uint32_t block[2];

    switch (cmd) {
        case CTRL_SYNC: {
            if (drv->u.i_bops->ioctl) {
                ret = drv->u.i_bops->ioctl(drv, BIOC_FLUSH, 0);
            }

            if (ret == -ENOTTY) {
                ret = 0;
            }
        }
        break;

        case GET_SECTOR_COUNT:
        case GET_SECTOR_SIZE:
        case GET_BLOCK_SIZE: {
            struct geometry geo;

            ret = drv->u.i_bops->geometry(drv, &geo);
            if (ret < 0) {
                AOS_FS_TRACE(0, FS_ERR_TAG"geometry error, ret: %d", __FS_ERR_WHERE__, ret);
                break;
            }

            if (cmd == GET_SECTOR_COUNT) {
                *(FAR LBA_t *)buff = geo.geo_nsectors / g_drv[pdrv].ratio;
            } else if (cmd == GET_SECTOR_SIZE) {
                *(FAR WORD *)buff = geo.geo_sectorsize * g_drv[pdrv].ratio;
            } else if (cmd == GET_BLOCK_SIZE) {
                *(FAR DWORD *)buff = geo.geo_sectorsize * g_drv[pdrv].ratio;
            }
        }
        break;

        case CTRL_TRIM : {
            block[0] = (uint32_t)sec[0] * g_drv[pdrv].ratio;
            block[1] = (uint32_t)sec[1] * g_drv[pdrv].ratio + g_drv[pdrv].ratio - 1;
            AOS_FS_TRACE(1, "%s:%d trim[%u,%u] trim[%u,%u] radio=%d", __FUNCTION__, __LINE__,
                (uint32_t)sec[0], (uint32_t)sec[1], block[0], block[1],  g_drv[pdrv].ratio);
            if (drv->u.i_bops->ioctl) {
                ret = drv->u.i_bops->ioctl(drv, BIOC_BLKTRIM, (unsigned long)(&block[0]));
            }
            if (ret == -ENOTTY) {
                ret = 0;
            }
        }
        break;

        default:
        break;
    };

    return ret < 0 ? RES_ERROR : RES_OK;
}

#if FF_FS_NORTC == 0
/****************************************************************************
 * Name: get_fattime
 *
 * Description:
 *   get time
 *
 ****************************************************************************/

DWORD get_fattime(void)
{
    struct tm gm;
    WORD fdate;
    WORD ftime;

#ifndef AOS_FS_USE_HAL_RTC_TIME
    time_t now;
    now = time(NULL);
    gmtime_r(&now, &gm);
#else
    struct RTC_CALENDAR_FORMAT_T cur_time;
    extern int pmu_rtc_calendar_get(struct RTC_CALENDAR_FORMAT_T *calendar_get);
    pmu_rtc_calendar_get(&cur_time);
    gm.tm_year = cur_time.year - 1900;
    gm.tm_mon = cur_time.month - 1;
    gm.tm_mday = cur_time.day;
    gm.tm_hour = cur_time.hour;
    gm.tm_min = cur_time.minute;
    gm.tm_sec = cur_time.second;
#endif
    fdate = ((gm.tm_year - 80) << 9) | ((gm.tm_mon + 1) << 5) | gm.tm_mday;
    ftime = (gm.tm_hour << 11) | (gm.tm_min << 5) | (gm.tm_sec >> 1);
    return (fdate << 16) | ftime;
}
#endif

#if FF_USE_LFN == 3
/****************************************************************************
 * Name: ff_memalloc
 *
 * Description:
 *   Allocate a memory block
 *
 ****************************************************************************/

void *ff_memalloc(UINT msize)
{
    return fs_mm_zalloc(msize);
}

/****************************************************************************
 * Name: ff_memfree
 *
 * Description:
 *   Free a memory block
 *
 ****************************************************************************/

void ff_memfree(void *mblock)
{
    fs_mm_free(mblock);
}
#endif

int fatfs_chmod(struct inode *mountpt, const char *relpath, fatfs_attrib_t attrib, fatfs_attrib_t mask)
{
    int ret = FS_ERROR;
#if FF_USE_CHMOD && !FF_FS_READONLY
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(relpath) + 3];

    /* Get the mountpoint private data from the inode structure */
    fs = mountpt->i_private;
    fs_mutex_lock(fs->lock);
    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = f_chmod(strcat(path, relpath), attrib, mask);
    fs_mutex_unlock(fs->lock);
#endif
    return ret;
}

int fatfs_setlabel(struct inode *mountpt, char *volume)
{
    int ret = FS_ERROR;
#if FF_USE_LABEL
#if !FF_FS_READONLY
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(volume) + 3];

    /* Get the mountpoint private data from the inode structure */
    fs = mountpt->i_private;
    fs_mutex_lock(fs->lock);
    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = f_setlabel(strcat(path, volume));
    fs_mutex_unlock(fs->lock);
#endif
#endif
    return ret;
}

int fatfs_getlabel(struct inode *mountpt, char *volume, uint32_t *volumeid)
{
    int ret = FS_ERROR;
#if FF_USE_LABEL
#if !FF_FS_READONLY
    FAR struct fatfs_mountpt_s *fs;
    char path[strlen(volume) + 3];

    /* Get the mountpoint private data from the inode structure */
    fs = mountpt->i_private;
    fs_mutex_lock(fs->lock);
    path[0] = '0' + fs->pdrv;
    path[1] = ':';
    path[2] = '\0';
    ret = f_getlabel(path, volume, volumeid);
    fs_mutex_unlock(fs->lock);
#endif
#endif
    return ret;
}

