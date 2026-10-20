/***************************************************************************
 *
 * Copyright 2021-2022 BES.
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
#ifndef __FTPD_H__
#define __FTPD_H__

#include "ftpd_socket.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Commands enumeration */
enum FTP_CMD_LIST_T {
    FTP_CMD_ABOR,
    FTP_CMD_CWD,
    FTP_CMD_XCWD,
    FTP_CMD_DELE,
    FTP_CMD_OPTS,
    FTP_CMD_LIST,
    FTP_CMD_MDTM,
    FTP_CMD_MKD,
    FTP_CMD_NLST,
    FTP_CMD_PASS,
    FTP_CMD_PASV,
    FTP_CMD_PORT,
    FTP_CMD_PWD,
    FTP_CMD_XPWD,
    FTP_CMD_QUIT,
    FTP_CMD_RETR,
    FTP_CMD_RMD,
    FTP_CMD_RNFR,
    FTP_CMD_RNTO,
    FTP_CMD_SITE,
    FTP_CMD_SIZE,
    FTP_CMD_STOR,
    FTP_CMD_TYPE,
    FTP_CMD_USER,
    FTP_CMD_NOOP,
    FTP_CMD_SYST,
    FTP_CMD_FEAT,
    FTP_CMD_MAX
};

struct FTP_USER_S {
    char szUsername[FTP_USERNAME_SIZE];
    char szPassword[FTP_PASSWORD_SIZE];
    char szRootDir[FTP_FILEPATH_SIZE];
    char szCurrentDir[FTP_FILEPATH_SIZE];
    uint32_t ulAccess;
    int lSockCtrl;
    int lSockPasv;
    int lSockData;
    uint32_t ulDataPort;
    struct FTP_CMD_S stCMD;
    uint32_t fileFd;
    struct FTP_FILE_OPS *ftpdFileOps;
};

struct FTP_CMD_HANDLE_S {
    enum FTP_CMD_LIST_T ulCmdCode;
    char  szCmdStr[8];
    int (*pKeyCallbackfunc)(struct FTP_USER_S *pUser);
};

void FtpdInit(void);

#ifdef __cplusplus
}
#endif
#endif
