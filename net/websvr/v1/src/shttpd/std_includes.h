/*
 * Copyright (c) 2004-2005 Sergey Lyubka <valenok@gmail.com>
 * All rights reserved
 *
 * "THE BEER-WARE LICENSE" (Revision 42):
 * Sergey Lyubka wrote this file.  As long as you retain this notice you
 * can do whatever you want with this stuff. If we meet some day, and you think
 * this stuff is worth it, you can buy me a beer in return.
 */

#ifndef STD_HEADERS_INCLUDED
#define STD_HEADERS_INCLUDED

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>

#include <stdlib.h>
#include <stdarg.h>
#include <assert.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include "debug.h"

#ifdef NET_WEBSVR_FS_SUPPORT
#ifdef IS_FS_OHOS
#include "lwip/sockets.h"
#define O_CREAT    0x80
#define O_TRUNC    0x40
#endif
#endif

#include "compat_unix.h"
#include "port.h"

#endif /* STD_HEADERS_INCLUDED */
