/*
 * Copyright (c) 2004-2005 Sergey Lyubka <valenok@gmail.com>
 * All rights reserved
 *
 * "THE BEER-WARE LICENSE" (Revision 42):
 * Sergey Lyubka wrote this file.  As long as you retain this notice you
 * can do whatever you want with this stuff. If we meet some day, and you think
 * this stuff is worth it, you can buy me a beer in return.
 */

#include "defs.h"

#ifdef WEBSVR_FILE_SYS_SUPPORT
static const char* _open_flags_to_fopen_mode(int flags)
{
    if ((flags & O_WRONLY) && (flags & O_CREAT) && (flags & O_TRUNC)) {
        // O_WRONLY | O_CREAT | O_TRUNC -> "wb"
        return "wb";
    } else if ((flags & O_WRONLY) && (flags & O_CREAT)) {
        // O_WRONLY | O_CREAT -> "ab"
        return "ab";
    } else if (flags & O_WRONLY) {
        // O_WRONLY -> "wb" (无 O_CREAT 时假设存在文件)
        return "wb";
    } else if (flags & O_RDONLY) {
        // O_RDONLY -> "rb"
        return "rb";
    } else if ((flags & O_RDWR) && (flags & O_CREAT) && (flags & O_TRUNC)) {
        // O_RDWR | O_CREAT | O_TRUNC -> "w+b"
        return "w+b";
    } else if (flags & O_RDWR) {
        // O_RDWR -> "r+b"
        return "r+b";
    } else {
        // 默认只读模式
        return "rb";
    }
}

int _shttpd_stat(const char *path, struct stat *stp) {
    return (stat(path, stp));
}

int _shttpd_open(const char *path, int flags, int mode) {
    FILE *fp = fopen(path, _open_flags_to_fopen_mode(flags));
    if(!fp)return -1;
    return (int)fp;
}

int _shttpd_remove(const char *path) {
    return (remove(path));
}

int _shttpd_rename(const char *path1, const char *path2) {
    return (rename(path1, path2));
}

int _shttpd_mkdir(const char *path, int mode) {
    return (mkdir(path, mode));
}
#endif

char *_shttpd_getcwd(char *buffer, int maxlen) {
    return (getcwd(buffer, maxlen));
}

int _shttpd_set_non_blocking_mode(int fd) {
    int    ret = -1;
    int    flags;

    if ((flags = fcntl(fd, F_GETFL, 0)) == -1) {
        DBG(("nonblock: fcntl(F_GETFL): %d", ERRNO));
    } else if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) != 0) {
        DBG(("nonblock: fcntl(F_SETFL): %d", ERRNO));
    } else {
        ret = 0;    /* Success */
    }

    return (ret);
}

