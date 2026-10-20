#ifndef _x_mem_h_
#define _x_mem_h_

#include "mpool.h"

#define USE_XMEM
#ifdef USE_XMEM

#define xmalloc(s)              m_malloc(xmem_handle(), s)
#define xstrdup(string)         m_strdup(xmem_handle(), string)
#define xstrndup(string, size)  m_strndup(xmem_handle(), string, size)
#define xcalloc(n, s)           m_calloc(xmem_handle(), n, s)
#define xfree(p)                m_free(xmem_handle(), p)
#define xrealloc(p, s)          m_realloc(xmem_handle(), p, s)

#else

#define xmalloc(s)       malloc(s)
#define xstrdup(s)       strdup(s)
#define xstrndup(s)      strndup(s)
#define xcalloc(n,s)     calloc(n, s)
#define xfree(p)         free(p)
#define xrealloc(p, s)   realloc((p), (s))

#endif

void* xmem_handle();
int xmem_init();
void xmem_release();

#endif // _x_mem_h_