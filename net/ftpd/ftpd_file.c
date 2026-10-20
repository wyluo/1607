#include "ftpd_file.h"


struct FTP_FILE_OPS *g_ffOps = NULL;

void FtpdFileOpsRegister(struct FTP_FILE_OPS *ffOps)
{
    printf("%s\r\n", __func__);
    if (ffOps == NULL) {
       return;
    }
    g_ffOps = ffOps;
}

void FtpdFileOpsUnregister(struct FTP_FILE_OPS *ffOps)
{
    if (ffOps == NULL) {
        return;
    }
    ffOps->FtpOpendir = NULL;
    ffOps->FtpRewinddir = NULL;
    ffOps->FtpReaddir = NULL;
    ffOps->FtpClosedir = NULL;
    ffOps->FtpTelldir = NULL;
    ffOps->FtpSeekdir = NULL;
    ffOps->FtpGetcwd = NULL;
    ffOps->FtpOpen = NULL;
    ffOps->FtpStat = NULL;
    ffOps->FtpLseek = NULL;
    ffOps->FtpClose = NULL;
    ffOps->FtpWrite = NULL;
    ffOps->FtpRead = NULL;
    free(ffOps);
    ffOps = NULL;
}

struct FTP_FILE_OPS *GetFtpFileOps(void)
{
    printf("%s\r\n", __func__);
    if (g_ffOps == NULL) {
        return NULL;
    }
    return g_ffOps;
}
