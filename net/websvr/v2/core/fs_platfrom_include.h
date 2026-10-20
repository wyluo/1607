#ifndef _FS_PLATFROM_INCLUDE_
#define	_FS_PLATFROM_INCLUDE_

#ifdef WEBSVR_FILE_SYS_SUPPORT

#ifndef WEBSVR_USE_LIBC_FS
//server/fs/fs.h.
#include "fs/fs.h"

#else
#include <dirent.h>
#include <errno.h>
#include <sys/statfs.h>
#include <sys/types.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef O_CREAT
#define O_CREAT      0x01
#endif
#ifndef O_TRUNC
#define O_TRUNC      0x02
#endif

#endif /* WEBSVR_USE_LIBC_FS */

#endif /* WEBSVR_FILE_SYS_SUPPORT */

#endif /* _FS_PLATFROM_INCLUDE_ */
