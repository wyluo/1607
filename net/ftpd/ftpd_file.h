#ifndef __FTPD_FILE_H__
#define __FTPD_FILE_H__
#include "ftpd_common.h"

#if (KERNEL == RHINO)
struct ftp_stat {
    uint16_t st_mode;    /* mode of file */
    uint32_t st_size;    /* bytes of file */
    time_t   st_actime;  /* time of last access */
    time_t   st_modtime; /* time of last modification */
};
#endif

typedef int file_atomic_t;
#ifdef __TURBOC__
#define    SFIFO_MAX_BUFFER_SIZE    0x7fff
#else /* Kludge: Assume 32 bit platform */
#define    SFIFO_MAX_BUFFER_SIZE    0x7fffffff
#endif

struct FILESYSTEM_T {
    char *buffer;
    int size;            /* Number of bytes */
    file_atomic_t readpos;        /* Read position */
    file_atomic_t writepos;    /* Write position */
};

#define SFIFO_SIZEMASK(x)    ((x)->size - 1)

#define file_used(x)    (((x)->writepos - (x)->readpos) & SFIFO_SIZEMASK(x))
#define file_space(x)    ((x)->size - 1 - file_used(x))


struct dirent {
    ino_t d_ino;
    off_t d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[256];
};

typedef struct __dirstream DIR;

struct FTP_FILE_OPS {
    /*dir ops*/
    DIR *(*FtpOpendir)(const char *name);
    struct dirent *(*FtpReaddir)(DIR *);
    void (*FtpRewinddir)(DIR *);
    int (*FtpClosedir)(DIR *);
    uint32_t (*FtpTelldir)(DIR *);
    void (*FtpSeekdir)(DIR *, off_t );
    char *(*FtpGetcwd)(char *, size_t );
    /*file ops*/
    int (*FtpOpen)(char *filename, int flags);
    int (*FtpFstat)(int fd, struct ftp_stat *st);
    int (*FtpStat)(const char *path, struct ftp_stat *st);
    int (*FtpClose)(int fd);
    off_t (*FtpLseek)(int fd, off_t offset, int whence);
    ssize_t (*FtpRead)(int fp, void *buf, size_t nbytes);
    ssize_t (*FtpWrite)(int fp, const void *buf, size_t nbytes);
};

struct FTP_FILE_OPS *GetFtpFileOps(void);
void FtpdFileOpsRegister(struct FTP_FILE_OPS *ffOps);
void FtpdFileOpsUnregister(struct FTP_FILE_OPS *ffOps);

#endif