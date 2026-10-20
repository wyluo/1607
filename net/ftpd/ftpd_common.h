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
#ifndef _FTPD_COMMON_H_
#define _FTPD_COMMON_H_

#include <sys/stat.h>
#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include "fcntl.h"
#include <sys/wait.h>
#include <pwd.h>
#include <signal.h>
#include "lwip/netdb.h"
#include "lwip/sockets.h"
#include <stdlib.h>
#include <ctype.h>
#include <sys/time.h>
#include "stdarg.h"
#include "plat_types.h"

#include "cmsis_os.h"
#include "hal_trace.h"

enum FTP_DEBUG_LEVEL {
    FTPD_BASIC = 0,
    FTPD_ERROR,
    FTPD_WARN,
    FTPD_INFO,
    FTPD_DEBUG,
};

#define FTP_DBG_LEVEL    FTPD_DEBUG

#define ftp_print(level, str, ...) \
({                                \
    if ((level) <= FTP_DBG_LEVEL) \
        printf(str, ##__VA_ARGS__); \
})

#define MSG110 "110 MARK %s = %s."
/*
        110 Restart marker reply.
        In this case, the text is exact and not left to the
        particular implementation; it must read:
        MARK yyyy = mmmm
        Where yyyy is User-process data stream marker, and mmmm
        server's equivalent marker (note the spaces between markers
        and "=").
*/
#define MSG120 "120 Service ready in nnn minutes."
#define MSG125 "125 Data connection already open; transfer starting."
#define MSG150 "150 File status okay; about to open data connection."
#define MSG150recv "150 Opening BINARY mode data connection for %s (%i bytes)."
#define MSG150stor "150 Opening BINARY mode data connection for %s."
#define MSG200 "200 Command okay."
#define MSG202 "202 Command not implemented, superfluous at this site."
#define MSG211 "211 System status, or system help reply."
#define MSG212 "212 Directory status."
#define MSG213 "213 File status."
#define MSG214 "214 %s."
/*
        214 Help message.
        On how to use the server or the meaning of a particular
        non-standard command.  This reply is useful only to the
        human user.
*/
#define MSG214SYST "214 %s system type."
/*
        215 NAME system type.
        Where NAME is an official system name from the list in the
        Assigned Numbers document.
*/
#define MSG215 "215 %s AIOT system."
#define MSG220 "220 BES FTP Server ready."
/*
        220 Service ready for new user.
*/
#define MSG221 "221 Goodbye."
/*
        221 Service closing control connection.
        Logged out if appropriate.
*/
#define MSG225 "225 Data connection open; no transfer in progress."
#define MSG226 "226 Closing data connection."
/*
        Requested file action successful (for example, file
        transfer or file abort).
*/
#define MSG227 "227 Entering Passive Mode (%i,%i,%i,%i,%i,%i)."
/*
        227 Entering Passive Mode (h1,h2,h3,h4,p1,p2).
*/
#define MSG230 "230 User logged in, proceed."
#define MSG250 "250 Requested file action okay, completed."
#define MSG257PWD "257 \"%s\" is current directory."
#define MSG257 "257 \"%s\" created."
/*
        257 "PATHNAME" created.
*/
#define MSG331 "331 User name okay, need password."
#define MSG332 "332 Need account for login."
#define MSG350 "350 Requested file action pending further information."
#define MSG421 "421 Service not available, closing control connection."
/*
        This may be a reply to any command if the service knows it
        must shut down.
*/
#define MSG425 "425 Can't open data connection."
#define MSG426 "426 Connection closed; transfer aborted."
#define MSG430 "430 paasowrd not support."
#define MSG450 "450 Requested file action not taken."
/*
        File unavailable (e.g., file busy).
*/
#define MSG451 "451 Requested action aborted: local error in processing."
#define MSG452 "452 Requested action not taken."
/*
        Insufficient storage space in system.
*/
#define MSG500 "500 Syntax error, command unrecognized."
/*
        This may include errors such as command line too long.
*/
#define MSG501 "501 Syntax error in parameters or arguments."
#define MSG502 "502 Command not implemented."
#define MSG503 "503 Bad sequence of commands."
#define MSG504 "504 Command not implemented for that parameter."
#define MSG530 "530 Not logged in."
#define MSG532 "532 Need account for storing files."
#define MSG550 "550 Requested action not taken."
/*
        File unavailable (e.g., file not found, no access).
*/
#define MSG551 "551 Requested action aborted: page type unknown."
#define MSG552 "552 Requested file action aborted."
/*
        Exceeded storage allocation (for current directory or
        dataset).
*/
#define MSG553 "553 Requested action not taken."
/*
        File name not allowed.
*/

#ifndef INVALID_SOCKET
#define INVALID_SOCKET    (uint)(~0)
#endif

#define FTP_DEFAULT_PORT 21

#define MAXSIZE 512
#define MAX_COMMAND_LINE 1024
#define MAX_COMMAND 32
#define MAX_ARG 1024
#define FTP_MAX_USER 5
#define FTP_CMD_CODE_SIZE 32
#define FTP_CMD_ARGV_SIZE 64
#define FTP_CMD_MAXSIZE 128
#define FTP_USERNAME_SIZE 32
#define FTP_PASSWORD_SIZE 32
#define FTP_FILEPATH_SIZE 256
#define FTP_DATABUF_SIZE 1024

#define FTP_DEFAULT_USER_NAME    "anonymous"
#define FTP_DEFAULT_USER_PASSWD    "anonymous@example.com"
/* error code */
enum FTP_ERR_CODE_EM {
    FTP_ERR_CONNECT_FAILED = -7,
    FTP_ERR_SOCKET = -6,
    FTP_CWD_INVALID_PATH = -5,
    FTP_CWD_BAD_DOT = -4,
    FTP_CWD_NO_PERMISSION = -3,
    FTP_ERROR_PARAM = -2,
    FTP_FAILL = -1,
    FTP_SUCESS = 0,
    FTP_ERR_CODE_MAX
};

bool get_current_directory(int buf_len, char *current_path);
#endif /* _COMMON_H_ */