#ifndef __MEM_POOL_HEADER__
#define __MEM_POOL_HEADER__

#ifdef __cplusplus
"C" {
#endif

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

// #define MPOOL_DISABLE
#define MPOOL_TACKING_SUPPORT

#ifdef MPOOL_DISABLE
/* Use the stdc lib for memory allocation. */
#define mpool_dump(F)
#define mpool_dump_used(F,O)
#define mpool_diagnostic(F)
#define mpool_open()        NULL
#define mpool_close(h)

#define m_malloc(h, s)       malloc(s)
#define m_strdup(h, s)       strdup(s)
#define m_strndup(h, s)      strndup(s)
#define m_calloc(h, n,s)     calloc(n, s)
#define m_free(h, p)         free(p)
#define m_realloc(h, p, s)   realloc((p), (s))

#else	/* MPOOL_DISABLE */

/* For debug */
#ifdef MPOOL_TACKING_SUPPORT
#ifndef MPOOL_TACKING_FILES
#define MPOOL_TACKING_FILES         512
#endif // MPOOL_TACKING_FILES

#endif // MPOOL_TACKING_SUPPORT

/**************************************************************************/
void* mpool_open();
void  mpool_close(void* handle);

void* mpool_malloc(void* handle, uint32_t size, const char * __file, int __line);
char* mpool_strdup(void* handle, const char* string, const char * __file, int __line);
char* mpool_strndup(void* handle, const char* string, int size, const char * __file, int __line);
void* mpool_calloc(void* handle, uint32_t nmemb, uint32_t size, const char * __file, int __line);
void* mpool_realloc(void* handle, void * ptr, uint32_t size, const char * __file, int __line);
void  mpool_free(void* handle, void * ptr, const char * __file, int __line);

#define m_malloc(h, s)               mpool_malloc(h, (s), __FILE__, __LINE__)
#define m_strdup(h, string)          mpool_strdup(h, (string), __FILE__, __LINE__)
#define m_strndup(h, string, size)   mpool_strndup(h, string, size, __FILE__, __LINE__)
#define m_calloc(h, n, s)            mpool_calloc(h, (n), (s), __FILE__, __LINE__)
#define m_free(h, p)                 mpool_free(h, (p), __FILE__, __LINE__)
#define m_realloc(h, p, s)           mpool_realloc(h, (p), (s), __FILE__, __LINE__)

void  mpool_dump(void* handle);
void  mpool_dump_used(void* handle, char* file_offset);
void  mpool_diagnostic(void* handle);

#endif	/* end of #ifdef CONFIG_MEM_HELPER_DISABLE */

#ifdef __cplusplus
}
#endif

#endif	/* end of #ifndef __MEM_POOL_HEADER__ */
