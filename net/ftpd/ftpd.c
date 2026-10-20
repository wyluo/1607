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

#include "ftpd.h"
#include "ftpd_user.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"

int g_FtpsockSource = 0;
/*
static const char *month_table[12] = {
    "Jan",
    "Feb",
    "Mar",
    "Apr",
    "May",
    "Jun",
    "Jul",
    "Aug",
    "Sep",
    "Oct",
    "Nov",
    "Dec"
};
*/
static void FtpInitUserDirectory(struct FTP_USER_S *pUser)
{
    if (pUser == NULL) {
        return;
    }
    struct FTP_FILE_OPS *ffops = pUser->ftpdFileOps;
    if (ffops == NULL) {
        return;
    }

    char *dir = GetUserFtpDirectory(pUser->szUsername);
    if (dir == NULL) {
        if (NULL == ffops->FtpGetcwd(pUser->szRootDir, sizeof(pUser->szRootDir))) {
            return;
        }
        if (NULL == ffops->FtpGetcwd(pUser->szCurrentDir, sizeof(pUser->szCurrentDir))) {
            return;
        }
    } else {
        strcpy(pUser->szRootDir, dir);
        strcpy(pUser->szCurrentDir, dir);
    }

    ftp_print(FTPD_INFO, "FtpInitUserDirectory. (szUsername=%s, szRootDir=%s, dir=%s)",
              pUser->szUsername, pUser->szRootDir, dir);
}

static int FTPS_Connect_DataSocket(struct FTP_USER_S *pUser)
{
    char buf[1024] = {0};
    int lSockData = INVALID_SOCKET;
    struct sockaddr_in client_addr;
    socklen_t len = sizeof(client_addr);

    /* get client address */
    getpeername(pUser->lSockCtrl, (struct sockaddr*)&client_addr, &len);
    strcpy(buf, inet_ntoa(client_addr.sin_addr));

    /* connect data socket */
    if ((lSockData = FTP_SOCK_Connect(pUser->ulDataPort, buf)) < 0) {
        return INVALID_SOCKET;
    }

    return lSockData;
}

static int FTPS_CWD_IsPathGoodDot(char *path)
{
    int i = 0;
    int dotNum = 0;
    int len = strlen(path);

    for (i = 0; i < len; i++) {
        if (path[i] == '.') {
            dotNum++;
        }
    }

    if (dotNum == 0) {
        return FTP_FAILL;
    }

    if (dotNum == 2) {
        if (path[0] == '.' && path[1] == '.') {
            if (strlen(path) == 2) {
                /*  only support cmd "cd .." if with dot */
                return FTP_SUCESS;
            }
        }
    }

    return FTP_CWD_BAD_DOT;
}

static int FTPS_CWD_CalcCurrentDir(struct FTP_USER_S *pUser)
{
    int ret;

    if (strlen(pUser->stCMD.arg) == 1) {
        /* cmd '.': current dir*/
        if (pUser->stCMD.arg[0] == '.') {
            return FTP_SUCESS;
        }

        if (pUser->stCMD.arg[0] == '/') {
            /* cmd '/': current-dir back to root-dir*/
            strcpy(pUser->szCurrentDir, pUser->szRootDir);
            return FTP_SUCESS;
        }
    }

    ret = FTPS_CWD_IsPathGoodDot(pUser->stCMD.arg);
    if (ret == FTP_SUCESS) {
        /* back to parent dir */
        if (0 != strncmp(pUser->szCurrentDir, pUser->szRootDir, strlen(pUser->szRootDir))
        || strlen(pUser->szCurrentDir) <= strlen(pUser->szRootDir)) {
            ftp_print(FTPD_DEBUG, "FtpHandlerCWD. CalcCurrentDir, NO_PERMISSION 1");
            return FTP_CWD_NO_PERMISSION;
        } else {
            for (int i = strlen(pUser->szCurrentDir) - 1; i >= strlen(pUser->szRootDir); i--) {
                if (pUser->szCurrentDir[i] == '/') {
                    pUser->szCurrentDir[i] = '\0';
                    return FTP_SUCESS;
                }
                pUser->szCurrentDir[i] = '\0';
            }

            ftp_print(FTPD_DEBUG, "FtpHandlerCWD. CalcCurrentDir, NO_PERMISSION 2");
            return FTP_CWD_NO_PERMISSION;
        }
    } else {
        if (ret == FTP_CWD_BAD_DOT) {
            return FTP_CWD_BAD_DOT;
        }
    }

    if (strlen(pUser->szCurrentDir) + strlen(pUser->stCMD.arg) >= sizeof(pUser->szCurrentDir)) {
        return FTP_CWD_INVALID_PATH;
    }

    if ((strlen(pUser->szCurrentDir) > 0)
        && (pUser->szCurrentDir[strlen(pUser->szCurrentDir) - 1] != '/')) {
            strcat(pUser->szCurrentDir, "/");
    }

    strcat(pUser->szCurrentDir, pUser->stCMD.arg);
    return FTP_SUCESS;
}

// TODO:check user and password
static int FtpUserAuthen(char *user, char *pass)
{
    ftp_print(FTPD_INFO, "FtpUserAuthen. (user=%s, pass=%s)", user, pass);

    return CheckUserAuth(user, pass);
}

static int FtpHandlerCWD(struct FTP_USER_S *pUser)
{
    int ulRet = 0;
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FtpHandlerCWD. (lSockCtrl=%u, szCurrentDir=%s, szRootDir=%s)",
        pUser->lSockCtrl,
        pUser->szCurrentDir,
        pUser->szRootDir);

    ulRet = FTPS_CWD_CalcCurrentDir(pUser);
    if (ulRet != FTP_SUCESS) {
        if (ulRet == FTP_CWD_NO_PERMISSION) {
            sprintf(szCMD, "501 CWD failed. No permission\n");
        } else if (ulRet == FTP_CWD_BAD_DOT) {
            sprintf(szCMD, "501 CWD failed. Cannot accept relative path using dot notation\n");
        } else {
            sprintf(szCMD, "501 CWD failed.\n");
        }

        ftp_print(FTPD_INFO, "FtpHandlerCWD. (szCMD=%s)", szCMD);
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        return FTP_SUCESS;
    }

    sprintf(szCMD, "250 CWD command successful. \"%s\" is current directory.\n", pUser->szCurrentDir);
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    return ulRet;

}

static int FtpHandlerOPTS(struct FTP_USER_S *pUser)
{
    char szCMD[FTP_CMD_MAXSIZE] = {0};
    if (NULL == pUser) {
        return FTP_FAILL;
    }
    if ((strcmp(pUser->stCMD.arg, "UTF8 ON") == 0) || (strcmp(pUser->stCMD.arg, "UTF-8 ON") == 0)) {
        sprintf(szCMD, "202 UTF8 mode is always enabled. No need to send this command.\n");
    } else if ((strcmp(pUser->stCMD.arg, "UTF8 OFF") == 0) || (strcmp(pUser->stCMD.arg, "UTF-8 OFF") == 0)) {
        sprintf(szCMD, "504 UTF8 mode cannot be disabled.\n");
    } else {
        sprintf(szCMD, "501 Option not understood.\n");
    }
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
    return FTP_SUCESS;
}

static int FtpdGetDirectoryInfo(struct FTP_USER_S *pUser)
{
    DIR *dirp = NULL;
    struct dirent *entry = NULL;
    char line_buffer[256], line_length;
    struct ftp_stat sbuf;
    if (pUser == NULL) {
        return FTP_FAILL;
    }
    struct FTP_FILE_OPS *ffOps = pUser->ftpdFileOps;
    if (ffOps == NULL || ffOps->FtpOpendir == NULL || ffOps->FtpReaddir == NULL || ffOps->FtpStat == NULL) {
        ftp_print(FTPD_ERROR,  "file options is NULL!!!\r\n");
        return FTP_FAILL;
    }

    dirp = ffOps->FtpOpendir(pUser->szCurrentDir);
    if (dirp == NULL) {
        line_length = sprintf(line_buffer, "500 Internal Error\r\n");
        FtpSend(pUser->lSockCtrl, line_buffer, line_length);
        return FTP_FAILL;
    }

    while (1) {
        entry = ffOps->FtpReaddir(dirp);
        if (entry == NULL) {
        break;
        }
        sprintf(line_buffer, "%s/%s", pUser->szCurrentDir, entry->d_name);
        if (ffOps->FtpStat(line_buffer, &sbuf) == 0) {
            if (sbuf.st_mode & S_IFDIR) {
                line_length = sprintf(line_buffer, "drw-r--r-- 1 admin admin %d Jan 1 2000 %s\r\n", 0, entry->d_name);
            } else {
                line_length = sprintf(line_buffer, "-rw-r--r-- 1 admin admin %d Jan 1 2000 %s\r\n", sbuf.st_size, entry->d_name);
            }
            FtpSend(pUser->lSockCtrl, line_buffer, line_length);
        } else {
            ftp_print(FTPD_ERROR, "Get directory entry error\n");
            break;
        }
    }
    ffOps->FtpClosedir(dirp);
    return FTP_SUCESS;
}

static int FtpHandlerLIST(struct FTP_USER_S *pUser)
{
    char szCMD[FTP_CMD_MAXSIZE] = {0};
    int iSize = 0;
    char *pData = NULL;
    int ret = FTP_FAILL;
    if (NULL == pUser) {
        return FTP_FAILL;
    }
    (void)iSize;
    (void)pData;
    /* port mode */
    if (pUser->lSockPasv == INVALID_SOCKET) {
        /* open data connection */
        pUser->lSockData = FTPS_Connect_DataSocket(pUser);
        sprintf(szCMD, "150 opening ASCII mode data connection for *.\n");
    } else {
        /* pasv mode */
        pUser->lSockData = FtpSocketAccept(pUser->lSockPasv);
        if (INVALID_SOCKET == pUser->lSockData) {
            closesocket(pUser->lSockPasv);
            pUser->lSockPasv = INVALID_SOCKET;
        }
        sprintf(szCMD, "150 Opening data connection for *.\n");
    }
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    ftp_print(FTPD_INFO, "FTPS_Handler_List. (lSockCtrl=%u, lSockData=%u, ulDataPort=%u, szCurrentDir=%s)",
        pUser->lSockCtrl,
        pUser->lSockData,
        pUser->ulDataPort,
        pUser->szCurrentDir);
/*
    string *string_dir = pUser->szCurrentDir;
    string *strinfo;
    (void)util_get_directory_info(string_dir, strinfo);
    iSize = strinfo.length();
*/
    ret = FtpdGetDirectoryInfo(pUser);
    if (ret != FTP_SUCESS) {
        return ret;
    }

#if 0
    pData = (char *)malloc(iSize + 512);
    if (NULL == pData) {
        //closesocket(pUser->lSockData);
        //pUser->lSockData = INVALID_SOCKET;

        /* 200 Port command ok. */
        sprintf(szCMD, "200 Port command ok.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

        return FTP_FAILL;
    }
    memset(pData, 0, iSize + 512);

    if (iSize == 0) {
        sprintf(pData, "%s not found any file", pUser->szCurrentDir);
        iSize = strlen(pData);
    } else {
        //strcpy(pData, strinfo.c_str());
    }
    ftp_print(FTPD_INFO, "FTPS_Handler_List: size=%d. \n%s.", iSize, pData);

    if (FTP_SUCESS != FtpSend(pUser->lSockData, pData, iSize)) {
        ftp_print(FTPD_DEBUG, "FTPS_Handler_List, send file error.");
    }

    //closesocket(pUser->lSockData);
    //pUser->lSockData = INVALID_SOCKET;

    free(pData);
#endif
        /* 226 Transfer complete */
    sprintf(szCMD, "226 Transfer complete.\n");
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
    return FTP_SUCESS;

}

static int FTPS_Handler_PWD(struct FTP_USER_S *pUser)
{
    struct FTP_FILE_OPS *ffOps = NULL;
    char szCMD[FTP_CMD_MAXSIZE] = { 0 };
    char dir[FTP_FILEPATH_SIZE] = { 0 };
    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ffOps = pUser->ftpdFileOps;
    if (ffOps == NULL) {
        ftp_print(FTPD_ERROR, "file ops is null!!\r\n");
        return FTP_FAILL;
    }

    if (ffOps->FtpGetcwd != NULL && pUser->szCurrentDir == NULL) {
        ffOps->FtpGetcwd(dir, FTP_FILEPATH_SIZE);
        sprintf(szCMD, "257 \"%s\" is current directory.\r\n", dir);
    } else if (pUser->szCurrentDir != NULL) {
        sprintf(szCMD, "257 \"%s\" is current directory.\r\n", pUser->szCurrentDir);
    } else {
        sprintf(szCMD, "550 Not such file or directory.\r\n");
    }
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
    return FTP_SUCESS;
}

static int FTPS_Handler_PORT(struct FTP_USER_S *pUser)
{
    char szCMD[FTP_CMD_MAXSIZE] = {0};
    int ip1 = 0, ip2 = 0, ip3 = 0, ip4 = 0;
    int port1  = 0, port2 = 0;

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    if (0 == strlen(pUser->stCMD.arg)) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_Port. (argv=%s)", pUser->stCMD.arg);

    sscanf(pUser->stCMD.arg, "%d,%d,%d,%d,%d,%d", &ip1, &ip2, &ip3, &ip4, &port1, &port2);

    /* calc data socket port */
    pUser->ulDataPort = ((256 * port1) + port2);
    ftp_print(FTPD_INFO, "FTP port = %u\r\n", pUser->ulDataPort);
    /* 200 Port command OK. */
    sprintf(szCMD, "200 Port command OK. Consider using PORT.\n");
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    return FTP_SUCESS;
}

static int FTPS_Handler_PASS(struct FTP_USER_S *pUser)
{
    int ulRet = 0;
    int i = 0;
    char szPASS[FTP_PASSWORD_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_PASS. (argv=%s)",
        pUser->stCMD.arg);

    while (pUser->stCMD.arg[i] != '\0'
        && pUser->stCMD.arg[i] != '\r'
        && pUser->stCMD.arg[i] != '\n') {
        szPASS[i] = pUser->stCMD.arg[i];
        i++;
    }

    /* save username */
    memset(pUser->szPassword, 0, FTP_PASSWORD_SIZE);
    if (0 == strcmp(szPASS,"")) {
        strcpy(pUser->szPassword, FTP_DEFAULT_USER_PASSWD);
    } else {
        strcpy(pUser->szPassword, szPASS);
    }
    /* User Authen */
    ulRet = FtpUserAuthen(pUser->szUsername, pUser->szPassword);
    if (FTP_SUCESS != ulRet) {
        pUser->ulAccess = false;

        /* FTP client authen failed. */
        SendResponse(pUser->lSockCtrl, MSG430);
        return ulRet;
    } else {
        pUser->ulAccess = true;

        /* update current & root dir*/
        FtpInitUserDirectory(pUser);

        /* FTP client authen ok, send login code 230. */
        sprintf(szCMD, "230 User logged in.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
    }
    return ulRet;
}

static int FTPS_Handler_PASV(struct FTP_USER_S *pUser)
{
    int i = 0;
    //char szPASS[FTP_PASSWORD_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_DEBUG, "FTPS_Handler_PASV. (argv=%s)",
        pUser->stCMD.arg);

    int ip[4];
    int ipPeer[4];
    //char buff[255];
    char *response = "227 Entering Passive Mode (%d,%d,%d,%d,%d,%d)\n";
    struct Port port = {0};
    srand(time(NULL));
    port.p1 = 128 + (rand() % 64);
    port.p2 = rand() % 0xff;

    if (g_FtpsockSource == 0) {
        FTP_GetLocalIpBySocket(pUser->lSockCtrl, ip);
    } else {
        for (i = 0; i < 4; i++) {
            ip[i] = (g_FtpsockSource >> (i * 8)) & 0xff;
        }
    }

    FTP_GetPeerIpBySocket(pUser->lSockCtrl, ipPeer);

    ftp_print(FTPD_DEBUG, "FTPS_Handler_PASV. ip:%d.%d.%d.%d, ip_peer:%d.%d.%d.%d, port: %d.",
              ip[0],ip[1],ip[2],ip[3], ipPeer[0],ipPeer[1],ipPeer[2],ipPeer[3],
              256*port.p1+port.p2);

    pUser->lSockPasv = FTP_SOCK_Create(g_FtpsockSource, (256 * port.p1) + port.p2);
    pUser->ulDataPort = (256 * port.p1) + port.p2;
    sprintf(szCMD, response,ip[0],ip[1],ip[2],ip[3],port.p1,port.p2);
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    return FTP_SUCESS;
}

static int FTPS_Handler_QUIT(struct FTP_USER_S *pUser)
{
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_DEBUG, "FTPS_Handler_QUIT. (argv=%s)",
        pUser->stCMD.arg);

    /* send server closing code 221. */
    sprintf(szCMD, "221 Server closing.\n");
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    /* close socket */
    closesocket(pUser->lSockCtrl);

    return FTP_SUCESS;
}

static int FTPS_Handler_RETR(struct FTP_USER_S *pUser)
{
    char szFilePath[FTP_FILEPATH_SIZE] = {0};
    char szFilename[FTP_FILEPATH_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};
    char *szData = NULL;
    //FILE* fd = NULL;
    int fd = 0;
    size_t num_read;

    if (NULL == pUser) {
        ftp_print(FTPD_ERROR, "pUser is NULL!\r\n");
        return FTP_FAILL;
    }
    struct FTP_FILE_OPS *ffOps = pUser->ftpdFileOps;

    if (ffOps == NULL || ffOps->FtpOpen == NULL || ffOps->FtpFstat == NULL) {
        ftp_print(FTPD_ERROR, "no file ops!\r\n");
        return FTP_FAILL;
    }

    strcpy(szFilename, pUser->stCMD.arg);
    sprintf(szFilePath, "%s/%s", pUser->szCurrentDir, szFilename);

    ftp_print(FTPD_INFO, "FTPS_Handler_RETR. (argv=%s, szFilePath=%s, szFilename=%s)",
        pUser->stCMD.arg, szFilePath, szFilename);

    /* open file */
    fd = ffOps->FtpOpen(szFilename, 0x00);
    if (!fd) {
        ftp_print(FTPD_ERROR, "ftp open file error\r\n");
        sprintf(szCMD, "550 Requested action not taken.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        return FTP_FAILL;
    } else {
        /* open data connection */
        pUser->lSockData = FTPS_Connect_DataSocket(pUser);
        if (pUser->lSockData == INVALID_SOCKET) {
            ftp_print(FTPD_ERROR, "ftp server data connect error\r\n");
            sprintf(szCMD, "550 data connection fail.\n");
            FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
            return FTP_FAILL;
        }

        struct ftp_stat sbuf;
        int ret = ffOps->FtpStat(szFilename, &sbuf);
        if (ret < 0) {
            ftp_print(FTPD_ERROR, "ftp file fstat error\r\n");
            sprintf(szCMD, "550 Failed to open file.");
            FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
            return ret;
        }

        sprintf(szCMD, "150 opening ASCII mode data connection for %s(%d bytes).\n", szFilename, (uint32_t)sbuf.st_size);
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        szData = (char *)malloc(FTP_DATABUF_SIZE);
        if (szData == NULL) {
            ftp_print(FTPD_ERROR, "malloc fail %d \r\n", __LINE__);
            return FTP_FAILL;
        }
        uint32_t byte_to_send = (uint32_t)sbuf.st_size;
        while (byte_to_send > 0) {
            num_read = ffOps->FtpRead(fd, szData, FTP_DATABUF_SIZE);
            if (num_read < 0) {
                ftp_print(FTPD_DEBUG, "FTPS_Handler_RETR, error in fread. (num_read=%u)", num_read);
            }

            /* send block */
            if (FTP_SUCESS != FtpSend(pUser->lSockData, szData, num_read)) {
                ftp_print(FTPD_DEBUG, "FTPS_Handler_RETR, error in send. (num_read=%u)", num_read);
                break;
            }
            byte_to_send -= num_read;
        }

        /* 226 Transfer complete */
        sprintf(szCMD, "226 Transfer complete.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        osDelay(1000);
        /* close file handle */
        ffOps->FtpClose(fd);
        free(szData);
        /* close data socket */
        closesocket(pUser->lSockData);
        pUser->lSockData = INVALID_SOCKET;
    }
    return FTP_SUCESS;
}

static int FTPS_Handler_STOR(struct FTP_USER_S *pUser)
{
    char szFilePath[FTP_FILEPATH_SIZE] = {0};
    char szFilename[FTP_FILEPATH_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};
    char *szData = NULL;
    //FILE* fd = NULL;
    int fd = 0;
    size_t num_read;
    ftp_print(FTPD_INFO, "%s %d \r\n", __func__, __LINE__);
    if (NULL == pUser) {
        return FTP_FAILL;
    }
    struct FTP_FILE_OPS *ffOps = pUser->ftpdFileOps;
    if (ffOps == NULL || ffOps->FtpOpen == NULL || ffOps->FtpWrite == NULL) {
        return FTP_FAILL;
    }
    strcpy(szFilename, pUser->stCMD.arg);
    sprintf(szFilePath, "%s/%s", pUser->szCurrentDir, szFilename);

    ftp_print(FTPD_DEBUG, "FTPS_Handler_STOR. (argv=%s, szFilePath=%s, szFilename=%s)",
        pUser->stCMD.arg, szFilePath, szFilename);

    /* open file write | create*/
    fd = ffOps->FtpOpen(szFilename, O_CREAT | O_RDWR);
    //fd = aos_open(szFilename, O_CREAT | O_RDWR);
    if (!fd) {
        sprintf(szCMD, "550 Requested action not taken.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        return FTP_FAILL;
    } else {
        /* port mode */
        if (pUser->lSockPasv == INVALID_SOCKET) {
            /* open data connection */
            pUser->lSockData = FTPS_Connect_DataSocket(pUser);

            sprintf(szCMD, "150 opening ASCII mode data connection for %s.\n", szFilename);
            FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        } else {
            /* pasv mode */
            pUser->lSockData = FtpSocketAccept(pUser->lSockPasv);
            if (INVALID_SOCKET == pUser->lSockData) {
                closesocket(pUser->lSockPasv);
                pUser->lSockPasv = INVALID_SOCKET;
            }
            sprintf(szCMD, "150 Opening data connection for %s.\n", szFilename);
            FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        }
        szData = (char *)malloc(FTP_DATABUF_SIZE);
        if (szData == NULL) {
            ftp_print(FTPD_ERROR, "malloc fail %d \r\n", __LINE__);
            return FTP_FAILL;
        }
        do {
            /* recv block */
            num_read = FtpRecv(pUser->lSockData, szData, FTP_DATABUF_SIZE);
            if (0 == num_read) {
                break;
            }

            if((num_read = ffOps->FtpWrite(fd, szData, num_read)) < 0)  {
                ftp_print(FTPD_DEBUG, "FTPS_Handler_STOR, error in fwrite. (num_read=%u)", num_read);
            }
        } while (num_read > 0);
        osDelay(2000);
        /* 226 Transfer complete */
        sprintf(szCMD, "226 Transfer complete.\n");
        FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

        /* close file handle */
        ffOps->FtpClose(fd);
        free(szData);
        szData = NULL;
        /* close data socket */
        closesocket(pUser->lSockData);
        closesocket(pUser->lSockPasv);
        pUser->lSockData = INVALID_SOCKET;
        pUser->lSockPasv = INVALID_SOCKET;
    }
    return FTP_SUCESS;
}

static int FTPS_Handler_TYPE(struct FTP_USER_S *pUser)
{
    //int i = 0;
    //char szUname[FTP_USERNAME_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    if (0 == strlen(pUser->stCMD.arg)) {
        /* 501 param invalid */
        SendResponse(pUser->lSockCtrl, MSG501);
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_TYPE. (argv=%s)",
        pUser->stCMD.arg);

    switch (pUser->stCMD.arg[0]) {
        case 'A':
        case 'a':
            sprintf(szCMD, "200 Type set to A.\n");
            return FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
        case 'I':
        case 'i':
            sprintf(szCMD, "200 Type set to I.\n");
            return FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));
    }

    SendResponse(pUser->lSockCtrl, MSG501);
    return FTP_SUCESS;
}

static int FTPS_Handler_USER(struct FTP_USER_S *pUser)
{
    int i = 0;
    char szUname[FTP_USERNAME_SIZE] = {0};
    char szCMD[FTP_CMD_MAXSIZE] = {0};

    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_USER. (argv=%s)",
        pUser->stCMD.arg);


    while (pUser->stCMD.arg[i] != '\0'
        && pUser->stCMD.arg[i] != '\r'
        && pUser->stCMD.arg[i] != '\n') {
        szUname[i] = pUser->stCMD.arg[i];
        i++;
    }

    /* save username */
    memset(pUser->szUsername, 0, FTP_USERNAME_SIZE);
    if (0 == strcmp(szUname,"")) {
        strcpy(pUser->szUsername, FTP_DEFAULT_USER_NAME);
    } else {
        strcpy(pUser->szUsername, szUname);
    }

    pUser->ulAccess = false;

    /* Send 331 password required */
    if (strlen(szUname) > 0) {
        sprintf(szCMD, "331 Password required for %s.\n", szUname);
    } else {
        sprintf(szCMD, "331 Password required.\n");
    }
    FtpSend(pUser->lSockCtrl, szCMD, strlen(szCMD));

    return FTP_SUCESS;
}

static int FTPS_Handler_NOOP(struct FTP_USER_S *pUser)
{
    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_NOOP. (argv=%s)",
        pUser->stCMD.arg);

    SendResponse(pUser->lSockCtrl, MSG200);

    return FTP_SUCESS;
}

static int FTPS_Handler_SYST(struct FTP_USER_S *pUser)
{
    if (NULL == pUser) {
        return FTP_FAILL;
    }

    ftp_print(FTPD_INFO, "FTPS_Handler_SYST. (argv=%s)",
        pUser->stCMD.arg);

    SendResponse(pUser->lSockCtrl, MSG215, "BES");

    return FTP_SUCESS;
}

static int FTPS_Handler_FEAT(struct FTP_USER_S *pUser)
{
    if (NULL == pUser) {
        return FTP_FAILL;
    }
    SendResponse(pUser->lSockCtrl, MSG211);
    return FTP_SUCESS;
}

struct FTP_CMD_HANDLE_S ftpd_support_cmd[FTP_CMD_MAX] = {
    { FTP_CMD_ABOR,     "ABOR", NULL },
    { FTP_CMD_CWD,         "CWD",  FtpHandlerCWD },
    { FTP_CMD_XCWD,     "XCWD", FtpHandlerCWD },
    { FTP_CMD_DELE,     "DELE", NULL },
    { FTP_CMD_OPTS,     "OPTS", FtpHandlerOPTS },
    { FTP_CMD_LIST,     "LIST", FtpHandlerLIST },
    { FTP_CMD_MDTM,     "MDTM", NULL },
    { FTP_CMD_MKD,         "MKD",  NULL },
    { FTP_CMD_NLST,     "NLST", NULL },
    { FTP_CMD_PASS,     "PASS", FTPS_Handler_PASS },
    { FTP_CMD_PASV,       "PASV", FTPS_Handler_PASV },
    { FTP_CMD_PORT,     "PORT", FTPS_Handler_PORT },
    { FTP_CMD_PWD,         "PWD",  FTPS_Handler_PWD },
    { FTP_CMD_XPWD,     "XPWD", FTPS_Handler_PWD },
    { FTP_CMD_QUIT,     "QUIT", FTPS_Handler_QUIT },
    { FTP_CMD_RETR,     "RETR", FTPS_Handler_RETR },
    { FTP_CMD_RMD,         "RMD",  NULL },
    { FTP_CMD_RNFR,     "RNFR", NULL },
    { FTP_CMD_RNTO,     "RNTO", NULL },
    { FTP_CMD_SITE,     "SITE", NULL },
    { FTP_CMD_SIZE,     "SIZE", NULL },
    { FTP_CMD_STOR,     "STOR", FTPS_Handler_STOR },
    { FTP_CMD_TYPE,     "TYPE", FTPS_Handler_TYPE },
    { FTP_CMD_USER,     "USER", FTPS_Handler_USER },
    { FTP_CMD_NOOP,     "NOOP", FTPS_Handler_NOOP },
    { FTP_CMD_SIZE,     "SYST", FTPS_Handler_SYST },
    { FTP_CMD_FEAT,     "FEAT", FTPS_Handler_FEAT },
};


static struct FTP_CMD_HANDLE_S * FtpGetHandler(char *szCMD)
{
    uint32_t ulLoop = 0;
    uint32_t ulSize = sizeof(ftpd_support_cmd)/sizeof(struct FTP_CMD_HANDLE_S);

    for (ulLoop = 0; ulLoop < ulSize; ulLoop++) {
        if (0 == strcmp(ftpd_support_cmd[ulLoop].szCmdStr, szCMD)) {
            ftp_print(FTPD_INFO, "FtpGetHandler. (ulCmdCode=%u, szCmdStr=%s)",
                ftpd_support_cmd[ulLoop].ulCmdCode,
                ftpd_support_cmd[ulLoop].szCmdStr);
            return &ftpd_support_cmd[ulLoop];
        }
    }

    return NULL;
}

void Ftps_Instance(int sock_control)
{
    uint32_t ulRet = 0;
    char cmd[5];
    char arg[MAXSIZE];
    int rc;
    struct FTP_CMD_HANDLE_S *pstFtphandle = NULL;
    struct FTP_USER_S *pstUser = NULL;
    pstUser = (struct FTP_USER_S *)malloc(sizeof(struct FTP_USER_S));
    if (NULL == pstUser) {
        return;
    }
    memset(pstUser, 0, sizeof(struct FTP_USER_S));

    pstUser->ulAccess = false;
    pstUser->lSockCtrl = sock_control;
    pstUser->lSockData = INVALID_SOCKET;
    pstUser->lSockPasv = INVALID_SOCKET;
    pstUser->ftpdFileOps = NULL;
    pstUser->ftpdFileOps = GetFtpFileOps();
    SendResponse(sock_control, MSG220); // send the welcome answer code.
    while (1) {
        /* Accept the command, and parse, get the command and parameters. */
        rc = FTP_RecvCommand(sock_control, cmd, arg);
        if(rc != FTP_SUCESS) {
            ftp_print(FTPD_ERROR, "ftp recev command error!!\r\n");
            break;
        }

        /* copy new command */
        strcpy(pstUser->stCMD.cmd, cmd);
        strcpy(pstUser->stCMD.arg, arg);

        /* get command handler */
        pstFtphandle = FtpGetHandler(cmd);
        if (NULL == pstFtphandle) {
            ftp_print(FTPD_ERROR, "FTP getHandler failed. (cmd=%s)", cmd);
            SendResponse(sock_control, MSG202);
            continue;
        }

        /* handle command callback */
        if (NULL != pstFtphandle->pKeyCallbackfunc) {
            ulRet = pstFtphandle->pKeyCallbackfunc(pstUser);
            if (FTP_SUCESS != ulRet) {
                ftp_print(FTPD_ERROR, "FTP Handler failed. (ulRet=%u, ulCmdCode=%u)",
                            ulRet, pstFtphandle->ulCmdCode);
            }
        } else {
            ftp_print(FTPD_ERROR, "FTP Handler pKeyCallbackfunc is NULL. (ulCmdCode=%u, szCmdStr=%s)",
                        pstFtphandle->ulCmdCode, pstFtphandle->szCmdStr);
            SendResponse(sock_control, MSG202);
        }
    }
    closesocket(sock_control);
    free(pstUser);
}

static void FTPS_UserThread(void *arg)
{
    ftp_print(FTPD_INFO, "%s\r\n", __func__);
    int lSockCtrl = *(int *)arg;
    /* run a FTP Instance */
    Ftps_Instance(lSockCtrl);
    osThreadExit();
}

osThreadId ftp_user_thread_tid;
osThreadDef(FTPS_UserThread, osPriorityNormal, 1, (12 * 1024), "FTPS_UserThread");


static void FtpRun(int socket)
{
    //char arg[64];
    ftp_print(FTPD_INFO, "%s\r\n", __func__);
    //sprintf(arg, "FTPS_User%dThread", socket);
    ftp_user_thread_tid = osThreadCreate(osThread(FTPS_UserThread), &socket);
    if (ftp_user_thread_tid == NULL) {
        ftp_print(FTPD_ERROR, "%s %d fail to create FTPS_UserThread task", __func__, __LINE__);
        return;
    }
}

static void FtpServerThread(void *arg)
{
    ftp_print(FTPD_INFO, "%s\r\n", __func__);
    int sock_control;
    int listenfd = tcp_server(NULL, FTP_DEFAULT_PORT);
    while (1) {
        if ((sock_control = FtpSocketAccept(listenfd)) < 0) {
            continue;
        }
        FtpRun(sock_control);
        osDelay(10);
    }
}

osThreadId ftp_server_thread_tid;
osThreadDef(FtpServerThread, osPriorityNormal, 1, (4 * 1024), "FtpServerThread");

void FtpdInit(void)
{
    TRACE(0,"%s enter",__func__);
    ftp_print(FTPD_INFO, "%s\r\n", __func__);
    ftp_server_thread_tid = osThreadCreate(osThread(FtpServerThread), NULL);
    if (ftp_server_thread_tid == NULL) {
        ftp_print(FTPD_ERROR, "%s %d fail to create FtpServerThread task", __func__, __LINE__);
        return;
    }
    osDelay(1000);
}
