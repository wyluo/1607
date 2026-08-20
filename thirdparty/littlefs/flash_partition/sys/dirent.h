/* libc/sys/linux/sys/dirent.h - Directory entry as returned by readdir */

/* Written 2000 by Werner Almesberger */


#ifndef _SYS_DIRENT_H
#define _SYS_DIRENT_H
#define __FILE_defined

#include <sys/types.h>
#include <bits/dirent.h>

#define MAXNAMLEN 255		/* sizeof(struct dirent.d_name)-1 */


typedef struct __dirstream DIR;

DIR *opendir(const char *);

struct dirent *readdir(DIR *);

void rewinddir(DIR *);

int closedir(DIR *);

uint32_t telldir (DIR *);
void seekdir (DIR *, off_t loc);
int mount_flash(void);
int unmount_flash(void);



#endif /* _SYS_DIRENT_H */
