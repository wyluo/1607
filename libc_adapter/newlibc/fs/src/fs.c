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
#include <stdarg.h>
#include <dirent.h>
#include <malloc.h>
#include <string.h>
#include <reent.h>
#include <assert.h>
#include "vfs_ops.h"
#include "dlist.h"

#ifndef DIR_NODE_SIZE
#define DIR_NODE_SIZE       50
#endif

#ifndef FILE_NODE_SIZE
#define FILE_NODE_SIZE      50
#endif

typedef struct
{
    int             fd;
    DIR             stdDir_p;
    FS_DIR          *fsDir_p;
    struct dirent   *dirent;
    DL              nodeList;
}STD_FS_DIR;


typedef struct
{
    int         fd;
    FS_FILE     *fsFile_p;
    char        *fpath;
    DL          nodeList;
}STD_FS_FILE;

static DL                       g_DirNodeList;
static DL                       g_FileNodeList;
static STD_FS_DIR   *g_allfsDir     = NULL;
static STD_FS_FILE  *g_allfsFile    = NULL;

int mount(void)
{
    ENTER();

    int ret =  FSPREFIX(mount)();
    if (ret < 0)
    {
        assert(0);
        goto ERR;
    }


    if (g_allfsDir == NULL)
    {
        g_allfsDir = (STD_FS_DIR *)malloc(DIR_NODE_SIZE * sizeof(STD_FS_DIR));
        if (g_allfsDir == NULL)
        {
            ret = -2;
            assert(0);
            goto ERR;
        }
    }

    if (g_allfsFile == NULL)
    {
        g_allfsFile = (STD_FS_FILE *)malloc(FILE_NODE_SIZE * sizeof(STD_FS_FILE));
        if (g_allfsFile == NULL)
        {
            ret = -3;
            assert(0);
            goto ERR;
        }
    }

    DL_INIT(&g_DirNodeList);
    DL_INIT(&g_FileNodeList);

ERR:
    if (ret == -2)
        FSPREFIX(unmount)();

    if (ret == -3)
    {
        free(g_allfsDir);
        g_allfsDir = NULL;
        FSPREFIX(unmount)();
    }
    if (ret < 0)
    {
        printf("mount ret:%d\r\n",ret);
        return ret;
    }

    for (int index = 0; index < FILE_NODE_SIZE; index++) {
        STD_FS_DIR * fsDirNode = ((STD_FS_DIR *)g_allfsDir) + index;
        fsDirNode->fsDir_p = NULL;
        fsDirNode->dirent = NULL;
        fsDirNode->fd = index;
        DL_ADD_TAIL((&g_DirNodeList), (&(fsDirNode->nodeList)));
    }
    for (int index = 0; index < FILE_NODE_SIZE; index++) {
        STD_FS_FILE * fsFileNode = ((STD_FS_FILE *)g_allfsFile) + index;
        fsFileNode->fd = index;
        fsFileNode->fsFile_p = NULL;
        fsFileNode->fpath = NULL;
        DL_ADD_TAIL((&g_FileNodeList), (&(fsFileNode->nodeList)));
        // printf("g_FileNodeList:%p _P:%p _N:%p fsFileNode nodeList:%p\r\n",&g_FileNodeList,g_FileNodeList._P, g_FileNodeList._N,&(fsFileNode->nodeList));
    }
    // printf("g_allfsDir :%p g_allfsFile:%p\r\n",g_allfsDir,g_allfsFile);

    LEAVE();
    return ret;
}

#if 0
int umount(const char *target)
{
    
    return FSPREFIX(unmount)();
}

int umount2(const char *target, int flag)
{
    return FSPREFIX(unmount)();
}
#endif

int mkdir(const char *path, mode_t mode)
{
    ENTER();

    int ret = FSPREFIX(mkdir)(path);

    LEAVE();

    return ret;
}

int rmdir(const char *path)
{
    ENTER();

    int ret = FSPREFIX(rmdir)(path);

    LEAVE();

    return ret;
}

DIR *opendir(const char *dirName)
{
    ENTER();

    if (DL_ISEMPTY((&g_DirNodeList)))
        return NULL;

    FS_DIR * _fsDir_p = FSPREFIX(opendir)(dirName);
    if (_fsDir_p == NULL)
        return NULL;

    DL *dirNode = g_DirNodeList._N;
    DL_DEL(dirNode);
    STD_FS_DIR *_fs_dir = DL_NODE_ENTRY(dirNode, STD_FS_DIR, nodeList);
    _fs_dir->fsDir_p = _fsDir_p;

    DL_INIT(&(_fs_dir->nodeList));

    _fs_dir->stdDir_p.dd_fd = _fs_dir->fd;
    // todo
    LEAVE();

    return &(_fs_dir->stdDir_p);
}

int closedir(DIR *dir)
{
    ENTER();

    int ret = -1;

    STD_FS_DIR *_fs_dir = DL_NODE_ENTRY(dir, STD_FS_DIR, stdDir_p);

    if (_fs_dir->dirent != NULL)
    {
        free(_fs_dir->dirent);
        _fs_dir->dirent = NULL;
    }
    if (_fs_dir->fsDir_p->_info != NULL)
    {
        free(_fs_dir->fsDir_p->_info);
        _fs_dir->fsDir_p->_info = NULL;
    }

    ret = FSPREFIX(closedir)(_fs_dir->fsDir_p);
    if (ret < 0)
        return ret;

    DL_INSERT_NODE((&g_DirNodeList), (&(_fs_dir->nodeList)));

    LEAVE();

    return ret;
}

struct dirent *readdir (DIR *dirp)
{
    ENTER();

    int ret = -1;

    if (dirp == NULL)
        return NULL;

    STD_FS_DIR *_fs_dir = DL_NODE_ENTRY(dirp, STD_FS_DIR, stdDir_p);
    _fs_dir->dirent = (struct dirent *)malloc(sizeof(struct dirent));
    if (_fs_dir->dirent == NULL)
        return NULL;

    // use _fs_dir->dirent->d_name copy name
    _fs_dir->fsDir_p->_info = malloc(sizeof(OPS_DINFO));
    memset(_fs_dir->fsDir_p->_info, 0, sizeof(OPS_DINFO));
    if (_fs_dir->fsDir_p->_info == NULL)
    {
        free(_fs_dir->dirent);
        _fs_dir->dirent = NULL;
        return NULL;
    }

    _fs_dir->fsDir_p->_info->fname = _fs_dir->dirent->d_name;

    ret = FSPREFIX(readdir)(_fs_dir->fsDir_p);
    if (ret <= 0)
    {
        free(_fs_dir->dirent);
        _fs_dir->dirent = NULL;
        return NULL;
    }

    _fs_dir->dirent->d_type = _fs_dir->fsDir_p->_info->ftype;

    LEAVE();

    return _fs_dir->dirent;
}


#undef errno
extern int errno;

int _open(const char *path, int oflag, ...)
{
    ENTER();

    int ret = -1;

    if (DL_ISEMPTY((&g_FileNodeList)))
        return ret;

    DL *fileNode = g_FileNodeList._N;
    DL_DEL(fileNode);
    // printf("%s %d g_FileNodeList:%p ->_N = fileNode:%p\r\n",__FUNCTION__,__LINE__, &g_FileNodeList, fileNode);

    STD_FS_FILE *_fs_file = DL_NODE_ENTRY(fileNode, STD_FS_FILE, nodeList);
    _fs_file->fpath = malloc(strlen(path)+1);
    if (_fs_file->fpath == NULL)
        return ret;

    memset(_fs_file->fpath, 0, strlen(path) + 1);
    memcpy(_fs_file->fpath, path, strlen(path));
    va_list vaList;
    va_start(vaList, oflag);
    _fs_file->fsFile_p = FSPREFIX(open)(_fs_file->fpath, oflag);
    va_end(vaList);

    if (_fs_file->fsFile_p == NULL)
    {
        free(_fs_file->fpath);
        _fs_file->fpath = NULL;
        return ret;
    }

    DL_INIT(&(_fs_file->nodeList));

    LEAVE();

    return _fs_file->fd;
}

int __wrap__open_r (struct _reent *ptr, const char *file, int flags, int mode)
{
    int ret;

    errno = 0;
    if ((ret = _open (file, flags, mode)) == -1 && errno != 0)
        ptr->_errno = errno;

    return ret;
}

int _close(int fd)
{
    ENTER();

    int ret = -1;
    if (g_allfsFile == NULL)
    {
        assert(0);
        return ret;
    }

    STD_FS_FILE * _fs_file = ((STD_FS_FILE *)g_allfsFile) + fd;
    FS_FILE *_filep = _fs_file->fsFile_p;
    if (_filep == NULL)
        return ret;

    ret = FSPREFIX(close)(_filep);

    if (ret >= 0)
    {
        free(_fs_file->fpath);
        _fs_file->fpath = NULL;
    }

    DL_INSERT_NODE((&g_FileNodeList), (&(_fs_file->nodeList)));

    LEAVE();

    return ret;
}

int __wrap__close_r (struct _reent *ptr, int fd)
{
    int ret;

    errno = 0;
    if ((ret = _close (fd)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}


int _fstat(int fd, struct stat *buf)
{
    ENTER();

    int ret = -1;
    if (g_allfsFile == NULL)
    {
        assert(0);
        return ret;
    }
    STD_FS_FILE * _fs_file = ((STD_FS_FILE *)g_allfsFile) + fd;

    // printf("%s %d fd:%d _fs_file:%p _fs_file->fpath:%s\r\n",__FUNCTION__,__LINE__,_fs_file->fd, _fs_file, _fs_file->fpath);

    if (_fs_file->fpath == NULL)
        return ret;

    FS_FINFO _finfo;
    ret = FSPREFIX(stat)(_fs_file->fpath, &_finfo);
    if (ret < 0)
       return ret;

    buf->st_size = _finfo.fsize;

    LEAVE();

    return ret;
}

int __wrap__fstat_r (struct _reent *ptr, int fd, struct stat *pstat)
{
    int ret;

    errno = 0;
    if ((ret = _fstat (fd, pstat)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

int	_stat (const char *__restrict __path, struct stat *__restrict __sbuf )
{
    ENTER();

    int ret = -1;

    if (__path == NULL )
        return ret;

    FS_FINFO _finfo;
    ret = FSPREFIX(stat)((char *)__path, &_finfo);
    if (ret < 0)
       return ret;

    __sbuf->st_size = _finfo.fsize;

    LEAVE();

    return ret;
}


int __wrap__stat_r (struct _reent *ptr, const char *file, struct stat *pstat)
{
    int ret;

    errno = 0;
    if ((ret = _stat (file, pstat)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

off_t _lseek(int fd, off_t offset, int whence)
{
    ENTER();

    off_t ret = -1;
    if (g_allfsFile == NULL)
    {
        assert(0);
        return ret;
    }
    STD_FS_FILE * _fs_file = ((STD_FS_FILE *)g_allfsFile) + fd;
    if (_fs_file->fsFile_p == NULL )
        return ret;

    ret = FSPREFIX(lseek)(_fs_file->fsFile_p, offset, whence);

    LEAVE();

    return ret;
}

_off_t __wrap__lseek_r (struct _reent *ptr, int fd, _off_t pos, int whence)
{
    _off_t ret;

    errno = 0;
    if ((ret = _lseek (fd, pos, whence)) == (_off_t) -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

int _read(int fd, void *buf, size_t nbyte)
{
    ENTER();

    int ret = -1;
    if (g_allfsFile == NULL)
    {
        assert(0);
        return ret;
    }
    STD_FS_FILE * _fs_file = ((STD_FS_FILE *)g_allfsFile) + fd;
    if (_fs_file->fsFile_p == NULL )
        return ret;

    ret = FSPREFIX(read)(_fs_file->fsFile_p, buf, nbyte);

    LEAVE();

    return ret;
}

_ssize_t __wrap__read_r (struct _reent *ptr, int fd, void *buf, size_t cnt)
{
    _ssize_t ret;

    errno = 0;
    if ((ret = (_ssize_t)_read (fd, buf, cnt)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

int _unlink(const char *path)
{
    ENTER();

    int ret = FSPREFIX(remove)(path);

    LEAVE();

    return ret;
}

int __wrap__unlink_r (struct _reent *ptr, const char *file)
{
    int ret;

    errno = 0;
    if ((ret = _unlink (file)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

int _write(int fd, const void *buf, size_t nbyte)
{
    ENTER();

    int ret = -1;
    if (g_allfsFile == NULL)
    {
        assert(0);
        return ret;
    }
    STD_FS_FILE * _fs_file = ((STD_FS_FILE *)g_allfsFile) + fd;
    if (_fs_file->fsFile_p == NULL )
        return ret;

    ret = FSPREFIX(write)(_fs_file->fsFile_p, buf, nbyte);

    LEAVE();

    return ret;
}

_ssize_t __wrap__write_r (struct _reent *ptr, int fd, const void *buf, size_t cnt)
{
    _ssize_t ret;

    errno = 0;
    if ((ret = (_ssize_t)_write (fd, buf, cnt)) == -1 && errno != 0)
        ptr->_errno = errno;
    return ret;
}

int _rename(const char *oldName, const char *newName)
{
    ENTER();

    int ret = FSPREFIX(rename)(oldName, newName);

    LEAVE();

    return ret;
}

#define HAVE_RENAME
int __wrap__rename_r (struct _reent *ptr, const char *old, const char *new)
{
    int ret = 0;

#ifdef HAVE_RENAME
    errno = 0;
    if ((ret = _rename (old, new)) == -1 && errno != 0)
        ptr->_errno = errno;
#else
    if (_link_r (ptr, old, new) == -1)
        return -1;

    if (_unlink_r (ptr, old) == -1)
    {
      /* ??? Should we unlink new? (rhetorical question) */
      return -1;
    }
#endif
    return ret;
}

int ftruncate(int fd, off_t length)
{
    return 0;
}

int fsync(int fd)
{
    // todo
    return 0;
}