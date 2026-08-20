#ifndef HAVE_DIRENT_OP
#define _REENT_ONLY
#define __FILE_defined
#define __CUSTOM_FILE_IO__

#include "lfs.h"
typedef lfs_file_t __FILE;
typedef __FILE FILE;

#include "lfs_util.h"
#include "flash.h"
#include "lfs_adapt.h"

#include <sys/dirent.h>
#include "cmsis_os.h"
#include "sys/stat.h"

typedef struct {
    struct lfs_config *config;
    lfs_t             *lfs;
    void              *lock;
} dir_manager_t;

osMutexDef(lfs_lock);
static dir_manager_t g_dir_manager;
static const char *lfs_mount_path = "/data";
static const char *lfs_prefix = ".";

static void lfs_lock(void)
{
    if (g_dir_manager.lock) {
        osMutexAcquire(g_dir_manager.lock, osWaitForever);
    }
}

static void lfs_unlock(void)
{
    if (g_dir_manager.lock) {
        osMutexRelease(g_dir_manager.lock);
    }
}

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
    int prefix2 = strlen(lfs_prefix);

    char *point_root_path = NULL;
    if (strncmp(lfs_prefix, path, prefix2) == 0) {
        point_root_path = (char *)malloc(prefix+len-prefix2+1);
        memcpy(point_root_path,lfs_mount_path,prefix);
        memcpy(point_root_path+prefix,path+prefix2,len-prefix2);
        point_root_path[prefix+len-prefix2+1] = '\0';
    }
    // TRACE_IMM(0,"point_root_path:%s",point_root_path);
    if (point_root_path != NULL)
    {
        path = point_root_path;
    }
    len = strlen(path);
    if (strncmp(lfs_mount_path, path, prefix) == 0) {
        len = len - prefix;
        target_path =(char *)malloc(len + 1);
    } else {
        target_path = NULL;
    }
    if (target_path == NULL) {
        return NULL;
    }
    memset(target_path, 0, len + 1);
    if (len > 0) {
        p = (char *)(path + prefix + 1);
        memcpy(target_path, p, len - 1);
    }

    target_path[len] = '\0';
    free(point_root_path);
    return target_path;
}

DIR *opendir(const char *name)
{
    if (name == NULL) {
        return NULL;
    }
    lfs_dir_t *dir = (lfs_dir_t *)malloc(sizeof(lfs_dir_t));
    char *real_path = path_convert(name);
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int err = lfs_dir_open(lfs, dir, real_path);
    lfs_unlock();
    free(real_path);
    if (err < 0) {
        free(dir);
        return NULL;
    }
    return (void *)dir;
}


/*
 * get next entry in a directory.
 */
struct dirent *readdir (DIR *dirp)
{
    if (dirp == NULL) {
        return NULL;
    }
    lfs_dir_t *dir = (lfs_dir_t *)dirp;
    struct lfs_info info;
    lfs_t *lfs = lfs_get_glfs();

    lfs_lock();
    int err = lfs_dir_read(lfs, dir, &info);
    lfs_unlock();

    if (err < 0) {
        printf("%s failed\n",__FUNCTION__);
        return NULL;
    }

    struct dirent *direntp = (struct dirent *)malloc(sizeof(struct dirent));
    if (direntp == NULL) {
        return NULL;
    }
    direntp->d_ino = 0;
    direntp->d_type = info.type;
    memset(direntp->d_name,0,sizeof(direntp->d_name));
    strncpy(direntp->d_name, info.name, sizeof(info.name));

    return direntp;
}

/*
 * close a directory.
 */
int closedir (DIR *dirp)
{
    if (dirp == NULL)
        return -1;

    lfs_dir_t *dir = (lfs_dir_t *)dirp;
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int rc = lfs_dir_close(lfs, dir);
    lfs_unlock();
    free((void *)dir);
    dir = NULL;
    return rc;
}

/*
 * Seek to an entry in a directory.
 */
void seekdir (DIR *dirp, long loc)
{
    if (dirp == NULL) {
        return;
    }
    lfs_dir_t *dir = (lfs_dir_t *)dirp;
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    lfs_dir_seek(lfs, dir, (lfs_off_t)loc);
    lfs_unlock();
}


void rewinddir (DIR *dirp)
{
    if (dirp == NULL) {
        return;
    }
    lfs_dir_t *dir = (lfs_dir_t *)dirp;
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    lfs_dir_rewind(lfs, dir);
    lfs_unlock();
}


uint32_t telldir (DIR *dirp)
{
    if (dirp == NULL) {
        return 0;
    }
    lfs_dir_t *dir = (lfs_dir_t *)dirp;
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    uint32_t ret = lfs_dir_tell(lfs, dir);
    lfs_unlock();

    return ret;
}

int mount_flash(void)
{
    g_dir_manager.lock = osMutexCreate(osMutex(lfs_lock));
    if (g_dir_manager.lock == NULL) {
        return -1;
    }
    lfs_lock();
    int ret = lfs_adapt_init();
    lfs_unlock();
    return ret;
}

int unmount_flash(void)
{
    lfs_lock();
    int ret = lfs_adapt_deinit();
    lfs_unlock();
    return ret;
}

int mode_flags (const char *mode)
{
    int ret;

    switch (mode[0])
    {
        case 'r':           /* open for reading */
            ret = LFS_O_RDONLY;
            break;

        case 'w':           /* open for writing */
            ret = LFS_O_WRONLY;
            break;

        case 'a':           /* open for appending */
            ret = LFS_O_CREAT | LFS_O_APPEND;
            break;

        default:            /* illegal mode */
            return (0);
    }
    while (*++mode)
    {
        switch (*mode)
        {
            case '+':
                ret = LFS_O_RDWR | LFS_O_CREAT ;
                break;

            case 'b':
                // ret |= O_BINARY;
                break;

            case 't':
                // ret |= O_BO_TEXTINARY;
                break;

            case 'x':              /* test file is exist ? */
                ret |= LFS_O_EXCL;
                break;
            default:
                break;
        }
    }
    return ret;
}

WEAK int __wrap_fseek (FILE *fp, long offset,int whence)
{
    if (fp == NULL) {
        return -1;
    }
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int err = lfs_file_seek(lfs, fp, offset, whence);
    lfs_unlock();
    if (err != LFS_ERR_OK)
        return err;

    return err;
}


WEAK long ftell (FILE * fp)
{
    if (fp == NULL) {
        return -1;
    }
    return fp->pos;
}

int stat(const char *path, struct stat *st)
{
    struct lfs_info s;
    char *real_path = path_convert(path);
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int err = lfs_stat(lfs, real_path, &s);
    lfs_unlock();
    free(real_path);
    if ((err == 0) && (st != NULL)) {
        st->st_size = s.size;
        st->st_mode = S_IRWXU | S_IRWXG | S_IRWXO |
                      ((s.type == LFS_TYPE_DIR ? S_IFDIR : S_IFREG));
    }

    return err;
}


// int fstat(const char *path, struct stat *st)
// {
//     return stat(path,st);
// }

int access(const char *path)
{
    return stat(path,NULL);
}

int remove(const char *path)
{
    char *real_path = path_convert(path);
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int ret = lfs_remove(lfs, real_path);
    lfs_unlock();
    free(real_path);
    return ret;
}

int rename(const char *oldpath, const char *newpath)
{
    const char *oldname = NULL;
    const char *newname = NULL;

    oldname = oldpath;
    if (!oldname) {
        return -1;
    }

    newname = newpath;
    if (!newname) {
        return -1;
    }
    char *real_path_old = path_convert(oldname);
    char *real_path_new = path_convert(newname);
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int ret = lfs_rename(lfs, real_path_old, real_path_new);
    lfs_unlock();
    free(real_path_old);
    free(real_path_new);
    return ret;
}

int mkdir(const char *path,mode_t mode)
{
    if (path == NULL)
        return -1;
    char *real_path = path_convert(path);
    lfs_t *lfs = lfs_get_glfs();
    lfs_lock();
    int ret = lfs_mkdir(lfs,real_path);
    lfs_unlock();
    free(real_path);
    return ret;
}

int lfs_vfs_rmdir (const char *path)
{
    return 0;
}

int feof(FILE *stream)
{
    lfs_t *lfs = lfs_get_glfs();
    // TRACE_IMM(0,"stream->pos:%d  lfs_file_size:%d\n",stream->pos,lfs_file_size(lfs, stream));
    return stream->pos >= lfs_file_size(lfs, stream);
}

int __wrap_fgetc (FILE * fp)
{
    if (fp == NULL)      /* sanity check */
        return EOF;
    unsigned char buf[1] = {0};
    lfs_t *lfs = lfs_get_glfs();
    size_t err = lfs_file_read(lfs, fp, buf, 1);
    if (err < 0)
        return EOF;
    int ch = (int)buf[0];
    return ch;
}

char *  fgets (char *buf, int n, FILE * fp)
{
    if (fp == NULL)      /* sanity check */
        return NULL;
    if (feof(fp))      /* sanity check */
        return NULL;
    int c = EOF;
    char *cs = buf;
    while( (--n > 0) && ((c = fgetc(fp)) != EOF) )
    {
        *cs++ = c;
        if ((c == 10) || (c == 13))
            break;
    }
    *cs ='\0';

    return (c == EOF && cs == buf) ? NULL : buf;
}

int __wrap_fflush (FILE *fp)
{
    if (fp == NULL) {
        return -1;
    }
    lfs_lock();
    lfs_t *lfs = lfs_get_glfs();
    size_t err = lfs_file_sync(lfs, fp);
    lfs_unlock();
    return err;
}

#endif /* ! HAVE_DIRENT_OP */
