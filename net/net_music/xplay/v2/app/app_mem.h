#ifndef APP_MEM_H
#define APP_MEM_H

#include "xmem.h"

#define app_malloc(s)             xmalloc(s)
#define app_strdup(string)        xstrdup(string)
#define app_strndup(string, size) xstrndup(string, size)
#define app_calloc(n, s)          xcalloc(n, s)
#define app_free(p)               xfree(p)
#define app_realloc(p, s)         xrealloc(p, s)


#endif // APP_MEM_H