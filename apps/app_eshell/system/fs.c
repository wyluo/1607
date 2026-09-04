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

#if defined(AOS_FS_ENABLE)

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "eshell.h"
#include "plat_types.h"
#include "fs/fs.h"

typedef enum fs_cmd {
    FS_CMD_UNKNOWN = 0,
    FS_CMD_RM = 1,
    FS_CMD_MKFILE = 2,
    FS_CMD_MKDIR = 3,
    FS_CMD_LS = 4,
    FS_CMD_WRITE = 5,
    FS_CMD_READ = 6,
    FS_CMD_MOUNT = 7,
    FS_CMD_UMOUNT = 8,
    FS_CMD_STATFS = 9,
    FS_CMD_RENAME = 10,
    FS_CMD_LSOF = 11,
    FS_CMD_DF = 12
} fs_cmd_e;

#define CONFIG_HAVE_FLOAT
typedef CODE int (*esh_direntry_handler_t)(FAR const char *dirpath, FAR struct dirent *entryp, FAR void *pvarg);

#define LSFLAGS_SIZE          1
#define LSFLAGS_LONG          2
#define LSFLAGS_RECURSIVE     4
#define LSFLAGS_UID_GID       8
#define LSFLAGS_HUMANREADBLE  16

#define KB                   (1UL << 10)
#define MB                   (1UL << 20)
#define GB                   (1UL << 30)

int32_t fs_cmd_statfs(char *path)
{
    int32_t ret;
    uint64_t size = 0;
    uint64_t used = 0;
    uint64_t free;
    char sizelabel;
    char freelabel;
    char usedlabel;
    static const char labels[5] = {'B', 'K', 'M', 'G', 'T'};
    int which;

    struct statfs stat;
    memset(&stat, 0x00, sizeof(stat));
    ret = statfs(path, &stat);
    if (ret != 0) {
        eshell_putstring("%s: statfs fail, path:%s res:%d", __FUNCTION__, path, ret);
        return -1;
    }

    size = stat.f_blocks * stat.f_bsize;
    free = stat.f_bavail * stat.f_bsize;
    used = size - free;

    /* Find the label for size */
    which = 0;
    while (size >= 9999 || ((size & 0x3ff) == 0 && size != 0)) {
        which++;
        size >>= 10;
    }
    sizelabel = labels[which];

    /* Find the label for free */
    which = 0;
    while (free >= 9999 || ((free & 0x3ff) == 0 && free != 0)) {
        which++;
        free >>= 10;
    }
    freelabel = labels[which];

    /* Find the label for used */
    which = 0;
    while (used >= 9999 || ((used & 0x3ff) == 0 && used != 0)) {
        which++;
        used >>= 10;
    }
    usedlabel = labels[which];

    /* Generate usage list one line at a time */
    eshell_putstring("      Size  %u%c\n", (uint32_t)size, sizelabel);
    eshell_putstring("      Used  %u%c\n", (uint32_t)used, usedlabel, (uint32_t)free, freelabel);
    eshell_putstring(" Available  %u%c\n", (uint32_t)free, freelabel);

    return 0;
}

int32_t fs_cmd_stat(char *path)
{
    int32_t ret;
    uint32_t type;
    char buff[128] = {'\0'};
    struct stat result;
    struct tm *tm = NULL;

    memset(&result, 0x00, sizeof(result));
    ret = stat(path, &result);
    if (ret != 0) {
        eshell_putstring("%s: file not exist err, path:%s\r\n", __FUNCTION__, path);
        return DT_UNKNOWN;
    }

    if (S_ISDIR(result.st_mode))
        type = DT_DIR;
    else
        type = DT_REG;

    tm = localtime(&result.st_mtime);
    snprintf(buff, sizeof(buff) - 1, "%04d/%02d/%02d-%02d:%02d:%02d",
             tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);

    if (type == DT_DIR)
        eshell_putstring("%s: d %s %06u %s\r\n", __FUNCTION__, buff, result.st_size, path);
    else
        eshell_putstring("%s: f %s %06u %s\r\n", __FUNCTION__, buff, result.st_size, path);

    return type;
}

static inline int fs_ls_specialdir(FAR const char *dir)
{
    /* '.' and '..' directories are not listed like normal directories */
    return (strcmp(dir, ".")  == 0 || strcmp(dir, "..") == 0);
}

static int fs_ls_handler(FAR const char *dirpath, FAR struct dirent *entryp, FAR void *pvarg)
{
    static char fullpath[512];
    static char iobuffer[512];
    static char buffer[512];
    int totallen = 0;

    unsigned int lsflags = (unsigned int)((uintptr_t)pvarg);
#ifdef CONFIG_PSEUDOFS_SOFTLINKS
    bool isdir = false;
#endif
    int ret;

    /* Check if any options will require that we stat the file */
    if ((lsflags & (LSFLAGS_SIZE | LSFLAGS_LONG | LSFLAGS_UID_GID)) != 0) {
        struct stat buf;
        memset(&buf, 0, sizeof(struct stat));

        /* stat the file */

        if (entryp != NULL) {
            snprintf(fullpath, sizeof(fullpath) - 1, "%s/%s", dirpath, entryp->d_name);
            ret = stat(fullpath, &buf);
        } else {
            /* NULL entry signifies that we are running ls on a single file */
            snprintf(fullpath, sizeof(fullpath) - 1, "%s", dirpath);
            ret = stat(fullpath, &buf);
        }

        if (ret != 0) {
            eshell_putstring("stat %s error\n", fullpath);
            return FS_ERROR;
        }

        if ((lsflags & LSFLAGS_LONG) != 0) {
            char details[] = "----------";

#ifdef CONFIG_PSEUDOFS_SOFTLINKS
            if (S_ISLNK(buf.st_mode)) {
                details[0] = 'l';  /* Takes precedence over type of the target */
                isdir = S_ISDIR(buf.st_mode);
            } else
#endif
                if (S_ISBLK(buf.st_mode)) {
                    details[0] = 'b';
                } else if (S_ISCHR(buf.st_mode)) {
                    details[0] = 'c';
                } else if (S_ISDIR(buf.st_mode)) {
                    details[0] = 'd';
                }
#ifdef CONFIG_MTD
                else if (S_ISMTD(buf.st_mode)) {
                    details[0] = 'f';
                }
#endif
#ifdef CONFIG_FS_SHMFS
                else if (S_ISSHM(buf.st_mode)) {
                    details[0] = 'h';
                }
#endif
#ifndef CONFIG_DISABLE_MQUEUE
                else if (S_ISMQ(buf.st_mode)) {
                    details[0] = 'm';
                }
#endif
#ifdef CONFIG_NET
                else if (S_ISSOCK(buf.st_mode)) {
                    details[0] = 'n';
                }
#endif
#ifdef CONFIG_FS_NAMED_SEMAPHORES
                else if (S_ISSEM(buf.st_mode)) {
                    details[0] = 's';
                }
#endif
                else if (!S_ISREG(buf.st_mode)) {
                    details[0] = '?';
                }

            if ((buf.st_mode & S_IRUSR) != 0) {
                details[1] = 'r';
            }

            if ((buf.st_mode & S_IWUSR) != 0) {
                details[2] = 'w';
            }

            if ((buf.st_mode & S_IXUSR) != 0 && (buf.st_mode & S_ISUID) != 0) {
                details[3] = 's';
            } else if ((buf.st_mode & S_ISUID) != 0) {
                details[3] = 'S';
            } else if ((buf.st_mode & S_IXUSR) != 0) {
                details[3] = 'x';
            }

            if ((buf.st_mode & S_IRGRP) != 0) {
                details[4] = 'r';
            }

            if ((buf.st_mode & S_IWGRP) != 0) {
                details[5] = 'w';
            }

            if ((buf.st_mode & S_IXGRP) != 0 && (buf.st_mode & S_ISGID) != 0) {
                details[6] = 's';
            } else if ((buf.st_mode & S_ISGID) != 0) {
                details[6] = 'S';
            } else if ((buf.st_mode & S_IXGRP) != 0) {
                details[6] = 'x';
            }

            if ((buf.st_mode & S_IROTH) != 0) {
                details[7] = 'r';
            }

            if ((buf.st_mode & S_IWOTH) != 0) {
                details[8] = 'w';
            }

            if ((buf.st_mode & S_IXOTH) != 0) {
                details[9] = 'x';
            }

            totallen += snprintf(buffer, sizeof(buffer) - 1, " %s", details);
        }

#ifdef CONFIG_SCHED_USER_IDENTITY
        if ((lsflags & LSFLAGS_UID_GID) != 0) {
            totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "%8d", buf.st_uid);
            totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "%8d", buf.st_gid);
        }
#endif

        if ((lsflags & LSFLAGS_SIZE) != 0) {
            if (S_ISBLK(buf.st_mode)) {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "%8u(NULL) Byte", 0);
            } else {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "%12u Byte", (uint32_t)buf.st_size);
            }
        }
    }

    /* Then provide the filename that is common to normal and verbose output */

    if (entryp != NULL) {
        totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, " %s", entryp->d_name);

#ifdef CONFIG_PSEUDOFS_SOFTLINKS
        if (DIRENT_ISLINK(entryp->d_type)) {
            ssize_t len;
            len = readlink(fullpath, iobuffer, sizeof(iobuffer) - 1);
            if (len < 0) {
                eshell_putstring("readlink %s error", fullpath);
                return FS_ERROR;
            }

            if (isdir) {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "/ ->%s\n", iobuffer);
            } else {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, " ->%s\n", iobuffer);
            }
        } else
#endif
            if (DIRENT_ISDIRECTORY(entryp->d_type) &&
                !fs_ls_specialdir(entryp->d_name)) {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "/\n");
            } else {
                totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, "\n");
            }
    } else {
        /* A single file */
        totallen += snprintf(buffer + totallen, sizeof(buffer) - 1 - totallen, " %s\n", dirpath);
    }

    hal_trace_output((const unsigned char *)buffer, totallen);

    return FS_OK;
}

static int fs_ls_foreach_dir(FAR const char *cmd, const char *dirpath,
                             esh_direntry_handler_t handler, void *pvarg)
{
    DIR *dirp;
    int ret = FS_OK;

    /* Open the directory */

    dirp = opendir(dirpath);
    if (dirp == NULL) {
        /* Failed to open the directory */
        eshell_putstring("%s: Could not open %s (is procfs mounted?)\n", cmd, dirpath);
        return FS_ERROR;
    }

    /* Read each directory entry */
    for (; ;) {
        FAR struct dirent *entryp = readdir(dirp);
        if (entryp == NULL) {
            /* Finished with this directory */
            break;
        }

        /* Call the handler with this directory entry */
        if (handler(dirpath, entryp, pvarg) <  0) {
            /* The handler reported a problem */
            ret = FS_ERROR;
            break;
        }
    }
    closedir(dirp);
    return ret;
}

int fs_cmd_ls(char *fullpath)
{
    struct stat st;
    unsigned int lsflags = LSFLAGS_SIZE | LSFLAGS_LONG | LSFLAGS_UID_GID | LSFLAGS_SIZE | LSFLAGS_HUMANREADBLE;
    int ret;
    char buffer[512];

    ret = snprintf(buffer, sizeof(buffer) - 1, "\nls %s\n", fullpath);
    hal_trace_output((const unsigned char *)buffer, ret);

    /* See if it is a single file */
    if (stat(fullpath, &st) < 0) {
        eshell_putstring("%s: file not exist err, path:%s\r\n", __FUNCTION__, fullpath);
        return DT_UNKNOWN;
    } else if (!S_ISDIR(st.st_mode)) {
        /* Pass a null dirent to ls_handler to signify that this is a single
        * file
        */
        ret = fs_ls_handler(fullpath, NULL, (FAR void *)((uintptr_t)lsflags));
    } else {
        /* List the directory contents */
        ret = fs_ls_foreach_dir("ls", fullpath, fs_ls_handler, (FAR void *)((uintptr_t)lsflags));
    }
    return ret;
}

static int fs_catfile(FAR const char *filepath)
{
    static char buffer[1024];
    FILE *fd;

    /* Open the file for reading */
    fd = fopen(filepath, "r");
    if (fd == NULL) {
        if (strncmp(filepath, CONFIG_NSH_PROC_MOUNTPOINT, sizeof(CONFIG_NSH_PROC_MOUNTPOINT) - 1) == 0) {
            eshell_putstring("df: Could not open %s (is procfs mounted?)\n", filepath);
        }
        eshell_putstring("open %s error\n", filepath);
        return FS_ERROR;
    }

    /* And just dump it byte for byte into stdout */
    memset(buffer, 0x00, sizeof(buffer));
    int nbytesread = fread(buffer, 1, 1024, fd);
    if (nbytesread < 0) {
        eshell_putstring("df read error\n");
        fclose(fd);
        return -1;
    }

    hal_trace_output((const  uint8_t *)buffer, nbytesread);
    fclose(fd);
    return 0;
}

int fs_cmd_df(void)
{
    fs_catfile(CONFIG_NSH_PROC_MOUNTPOINT "/fs/usage");
    fs_catfile(CONFIG_NSH_PROC_MOUNTPOINT "/fs/blocks");
    return 0;
}

static int fs_cmd_lsof(void)
{
    bes_aos_lsof();
    return 0;
}

static int fs_read_data(char *path, uint32_t offset, char *buff, uint32_t total_len)
{
    FILE *fp = NULL;
    fp = fopen(path, "ab+");
    if (fp == NULL) {
        eshell_putstring("%s: fopen fail, path:%s\r\n", __FUNCTION__, path);
        return -1;
    }

    int32_t ret;
    ret = fseek(fp, offset, SEEK_SET);
    if (ret != 0) {
        fclose(fp);
        eshell_putstring("%s: fseek fail, path:%s res:%d errno:%d\r\n",
                         __FUNCTION__, path, ret);
        return -1;
    }

    ret = fread(buff, 1, total_len, fp);
    if (ret < 0) {
        eshell_putstring("%s: fread fail, path:%s res:%d errno:%d\r\n",
                         __FUNCTION__, path, ret);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return ret;
}

static int fs_write_data(char *path, uint32_t offset, char *buff, uint32_t total_len)
{
    FILE *fp = NULL;
    fp = fopen(path, "ab+");
    if (fp == NULL) {
        eshell_putstring("%s: fopen fail, path:%s\r\n", __FUNCTION__, path);
        return -1;
    }

    int32_t ret;
    ret = fseek(fp, offset, SEEK_SET);
    if (ret != 0) {
        fclose(fp);
        eshell_putstring("%s: fseek fail, path:%s res:%d\r\n", __FUNCTION__, path, ret);
        return -1;
    }

    ret = fwrite(buff, 1, total_len, fp);
    if (ret < 0) {
        eshell_putstring("%s: fwrite fail, path:%s res:%d\r\n", __FUNCTION__, path, ret);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    return ret;
}

static int fs_cmd_read(char *path, uint32_t offset, char *buff, uint32_t total_len)
{
    uint32_t read_len = 0;
    uint32_t single_size = 1024;
    uint32_t srclen = total_len;

    memset(buff, 0x00, total_len);
    while (total_len > 0) {
        int32_t res = 0;
        int32_t tmp = 0;
        tmp = total_len > single_size ? single_size : total_len;
        res = fs_read_data(path, offset + read_len, buff + read_len, tmp);
        if (res <= 0) {
            break;
        }
        total_len -= res;
        read_len += res;
    }

    if (read_len == srclen)
        eshell_putstring("%s: fread pass, path:%s len:%d\r\n", __FUNCTION__, path, read_len);
    else
        eshell_putstring("%s: fread fail, path:%s len:%d\r\n", __FUNCTION__, path, read_len);
    return read_len;
}

static int fs_cmd_write(char *path, uint32_t offset, char *buff, uint32_t total_len)
{
    uint32_t write_len = 0;
    uint32_t single_size = 1024;
    uint32_t srclen = total_len;

    while (total_len > 0) {
        int32_t res = 0;
        int32_t tmp = 0;
        tmp = total_len > single_size ? single_size : total_len;
        res = fs_write_data(path, offset + write_len, buff + write_len, tmp);
        if (res <= 0) {
            break;
        }
        total_len -= res;
        write_len += res;
    }

    if (write_len == srclen)
        eshell_putstring("fwrite pass, path:%s len:%d\r\n", path, write_len);
    else
        eshell_putstring("fwrite pass, path:%s len:%d\r\n", path, write_len);
    return write_len;
}

static void fs_cmd_mkdir(char *path)
{
    if (path == NULL || path[0] == '\0') {
        eshell_putstring("%s: mkdir fail, param err\r\n", __FUNCTION__);
        return;
    }

    int res;
    res = mkdir(path, 0777);
    if (res != 0) {
        eshell_putstring("%s: mkdir fail, path:%s\r\n", __FUNCTION__, path);
        return;
    }

    fs_cmd_stat(path);
    eshell_putstring("%s: mkdir pass, path:%s\r\n", __FUNCTION__, path);
}

static int fs_cmd_mkfile(char *path)
{
    if (path == NULL || path[0] == '\0') {
        eshell_putstring("%s: mkfile fail, param err\r\n", __FUNCTION__);
        return -1;
    }

    int32_t ret;
    struct stat result;
    memset(&result, 0x00, sizeof(result));
    ret = stat(path, &result);
    if (ret == 0) {
        fs_cmd_stat(path);
        eshell_putstring("%s: mkfile pass, path:%s\r\n", __FUNCTION__, path);
        return 0;
    }

    FILE *fp = NULL;
    fp = fopen(path, "ab+");
    if (fp == NULL) {
        eshell_putstring("%s: fopen fail, path:%s\r\n", __FUNCTION__, path);
        return -1;
    }

    fclose(fp);
    fs_cmd_stat(path);
    eshell_putstring("%s: mkfile pass, path:%s\r\n", __FUNCTION__, path);
    return 0;
}

static void fs_cmd_remove(char *path)
{
    if (path == NULL || path[0] == '\0') {
        eshell_putstring("%s: remove fail, param err\r\n", __FUNCTION__);
        return;
    }

    int res;
    res = remove(path);
    if (res != 0) {
        eshell_putstring("%s: remove fail, path:%s res:%d\r\n", __FUNCTION__, path, res);
        return;
    }

    eshell_putstring("%s: remove pass, path:%s\r\n", __FUNCTION__, path);
}

static void fs_cmd_rename(char *path, char *dst)
{
    if (path == NULL || path[0] == '\0') {
        eshell_putstring("%s: rename fail, param err\r\n", __FUNCTION__);
        return;
    }

    if (dst == NULL || dst[0] == '\0') {
        eshell_putstring("%s: rename fail, param err\r\n", __FUNCTION__);
        return;
    }

    int res;
    res = rename(path, dst);
    if (res != 0) {
        eshell_putstring("%s: rename fail, path:%s->%s res:%d\r\n",
                         __FUNCTION__, path, dst, res);
        return;
    }

    eshell_putstring("%s: rename pass, path:%s->%s\r\n", __FUNCTION__, path, dst);
}

/****************************************************************************
 * Name: fs_cmd_mount
 *
 * Description:
 *   fs_cmd_mount() attaches the filesystem specified by the 'source' block device
 *   name into the root file system at the path specified by 'target.'
 *
 * Example:
 *   mount(NULL, "/data/ram0", "rpmsgfs", 0, "fs=/data/ram0,cpu=m55c0,timeout=1000");
 *   mount("/dev/ram0", "/data/ram0", "littlefs", 0, "autoformat");
 *   mount("/dev/ram0", "/data/ram0", "littlefs", 0, "forceformat");
 *   mount(NULL,        "/data/tmp",  "tmpfs", 0, NULL);
 *   mount(NULL,        "/data/zip",  "zipfs", 0, "/data/emmc0/1.zip");
 ****************************************************************************/

static int fs_cmd_mount(char *source, char *target, char *filesystemtype, char *opt)
{
    int ret;
    if (strcmp(filesystemtype, "rpmsgfs") == 0)
        ret = mount(NULL, target, "rpmsgfs", 0, opt);
    else if (strcmp(filesystemtype, "tmpfs") == 0)
        ret = mount(NULL, target, "tmpfs", 0, NULL);
    else if (strcmp(filesystemtype, "zipfs") == 0)
        ret = mount(NULL, target, "zipfs", 0, opt);
    else
        ret = mount(source, target, filesystemtype, 0, opt);
    ASSERT(ret == 0, "mount error");
    return 0;
}

static int fs_cmd_umount(char *target)
{
    int ret;
    ret = umount(target);
    ASSERT(ret == 0, "umount error");
    return 0;
}

static void fs_cmd_tools_usage(void)
{
    eshell_putstring("Usage: Basic file system command set.\r\n");
    eshell_putstring("             fs    rm path - rm dir or path\r\n");
    eshell_putstring("                touch path - create a new file\r\n");
    eshell_putstring("                mkdir path - create a new dir\r\n");
    eshell_putstring("                   ls path - show dir or file info\r\n");
    eshell_putstring("                 lsof      - show all open files\r\n");
    eshell_putstring("                write path addr offset size - Specify file write\r\n");
    eshell_putstring("                 read path addr offset size - Specify file read \r\n");
    eshell_putstring("               rename path1 path2 - rename file or dir\r\n");
    eshell_putstring("               statfs path - file system info\r\n");
    eshell_putstring("                   df      - show space info\r\n");
    eshell_putstring("                mount source[NULL] target filesystemtype opt - mount fs\r\n");
    eshell_putstring("               umount target umount fs\r\n");
}

static int32_t fs_cmd_type(char *cmd)
{
    if (cmd == NULL || strlen(cmd) == 0) {
        return FS_CMD_UNKNOWN;
    }

    if (strncmp(cmd, "mkdir", strlen("mkdir")) == 0)
        return FS_CMD_MKDIR;
    else if (strncmp(cmd, "touch", strlen("touch")) == 0)
        return FS_CMD_MKFILE;
    else if (strncmp(cmd, "rm", strlen("rm")) == 0)
        return FS_CMD_RM;
    else if (strncmp(cmd, "lsof", strlen("lsof")) == 0)
        return FS_CMD_LSOF;
    else if (strncmp(cmd, "ls", strlen("ls")) == 0)
        return FS_CMD_LS;
    else if (strncmp(cmd, "write", strlen("write")) == 0)
        return FS_CMD_WRITE;
    else if (strncmp(cmd, "read", strlen("read")) == 0)
        return FS_CMD_READ;
    else if (strncmp(cmd, "mount", strlen("mount")) == 0)
        return FS_CMD_MOUNT;
    else if (strncmp(cmd, "umount", strlen("umount")) == 0)
        return FS_CMD_UMOUNT;
    else if (strncmp(cmd, "rename", strlen("rename")) == 0)
        return FS_CMD_RENAME;
    else if (strncmp(cmd, "statfs", strlen("statfs")) == 0)
        return FS_CMD_STATFS;
    else if (strncmp(cmd, "df", strlen("df")) == 0)
        return FS_CMD_DF;

    return FS_CMD_UNKNOWN;
}

static void fs_cmd_tools(int argc, char *argv[])
{
    if (argc <= 1) {
        fs_cmd_tools_usage();
        return;
    }

    char *cmd = argv[1];
    int32_t type = fs_cmd_type(cmd);
    switch (type) {
            char *path;
            uint64_t off;
            uint32_t len;
            char *buff;
            char *dst;
            uint32_t addr;

        case FS_CMD_MKDIR:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_mkdir(path);
            break;

        case FS_CMD_MKFILE:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_mkfile(path);
            break;

        case FS_CMD_RM:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_remove(path);
            break;

        case FS_CMD_LS:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_ls(path);
            break;

        case FS_CMD_READ:
            if (argc != 6) {
                goto err;
            }
            path = argv[2];
            addr = strtol(argv[3], NULL, 16);
            buff = (char *)addr;
            off = atoll(argv[4]);
            len = atoi(argv[5]);
            fs_cmd_read(path, off, buff, len);
            break;

        case FS_CMD_WRITE:
            if (argc != 6) {
                goto err;
            }
            path = argv[2];
            addr = strtol(argv[3], NULL, 16);
            buff = (char *)addr;
            off = atoll(argv[4]);
            len = atoi(argv[5]);
            fs_cmd_write(path, off, buff, len);
            break;

        case FS_CMD_MOUNT:
            if (argc != 6) {
                goto err;
            }
            fs_cmd_mount(argv[2], argv[3], argv[4], argv[5]);
            break;

        case FS_CMD_UMOUNT:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_umount(path);
            break;

        case FS_CMD_RENAME:
            if (argc != 4) {
                goto err;
            }
            path = argv[2];
            dst = argv[3];
            fs_cmd_rename(path, dst);
            break;

        case FS_CMD_STATFS:
            if (argc != 3) {
                goto err;
            }
            path = argv[2];
            fs_cmd_statfs(path);
            break;

        case FS_CMD_LSOF:
            if (argc != 2) {
                goto err;
            }
            fs_cmd_lsof();
            break;

        case FS_CMD_DF:
            if (argc != 2) {
                goto err;
            }
            fs_cmd_df();
            break;

        default:
            fs_cmd_tools_usage();
            break;
    }

    return;
err:
    fs_cmd_tools_usage();
    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "fs", "Basic file system command set",
                   fs_cmd_tools);

#endif
