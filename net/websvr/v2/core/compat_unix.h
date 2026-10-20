#ifndef _COMPAT_UNIX_H_
#define _COMPAT_UNIX_H_


#include "fs_platfrom_include.h"
// #include <sys/wait.h>
// #include <sys/socket.h>
// #include <sys/select.h>
// #include <sys/mman.h>
// #include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>

#include <pwd.h>
#include <unistd.h>
// #include <dirent.h>
// #include <dlfcn.h>

#if !defined(NO_THREADS)
#include "posix_porting.h"
#define	_beginthread(a, b, c) do { pthread_t tid; \
	pthread_create(&tid, NULL, (void *(*)(void *))a, c); } while (0)
#endif /* !NO_THREADS */

#define	SSL_LIB				"libssl.so"
#define	DIRSEP				'/'
#define	IS_DIRSEP_CHAR(c)		((c) == '/')

#ifndef O_BINARY
#define	O_BINARY			0
#endif

#ifndef closesocket
#define	closesocket(a)			close(a)
#endif

#define	ERRNO				errno

#ifdef WEBSVR_FILE_SYS_SUPPORT

int _shttpd_remove(const char *path);
int _shttpd_open(const char *path, int flags, int mode);
int _shttpd_stat(const char *path, struct stat *stp);
int _shttpd_mkdir(const char *path, int mode);
#endif

int _shttpd_set_non_blocking_mode(int fd);


#endif // _COMPAT_UNIX_H_