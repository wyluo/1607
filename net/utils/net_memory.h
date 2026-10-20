#ifndef _NET_MEMORY_H__
#define _NET_MEMORY_H__

#include <stdlib.h>
#include <malloc.h>
//#include "net_debug.h"
#include "string.h"

#ifdef __cplusplus
extern "C" {
#endif

struct mem_element {
    unsigned int size;
    unsigned char data[0];
};

void nts_system_heap_init(void *begin_addr, void *end_addr);
void *nts_malloc(size_t size);
void *nts_zalloc(size_t size);
void *nts_realloc(void *rmem, size_t newsize);
void *nts_calloc(size_t count, size_t size);
void nts_free(void *rmem);
unsigned int nts_size(const void *rmem);
void *nts_memdup(const void *src, size_t len);
unsigned int nts_get_free_heap_size(void);
void print_mem_dump(void *mem);

#ifdef USE_NTS_HEAP  //ifndef USE_NTS_HEAP, use OS_HEAP
#define net_malloc(size) nts_malloc(size)
#define net_zalloc(size) nts_zalloc(size)
#define net_calloc(n, size) nts_calloc(n, size)
#define net_mem_size(objp)  nts_size(objp)
#define net_free(mem) nts_free((void *)mem)
#define net_realloc(n, new_size) nts_realloc(n, new_size)
#define net_memdup(src, len) nts_memdup((void *)src, len)
#define net_get_free_heap_size() nts_get_free_heap_size()
#else
#define net_malloc(size) malloc(size)
#define net_calloc(n, size) calloc(n, size)
#define net_mem_size(objp)  malloc_usable_size(objp) //todo: rtx liteos_a/m return 0. freertos can work
#define net_free(mem) free((void *)mem)
#define net_realloc(n, new_size) realloc(n, new_size)
#if defined(KERNEL_FREERTOS)
#define net_get_free_heap_size() xPortGetFreeHeapSize()
#endif
static __inline void *net_memdup(const void *src, size_t len)
{
    void *data;
    data = malloc(len);
    if (!data)
        return NULL;
    memcpy(data, src, len);

    return data;
}
static __inline void *net_zalloc(size_t size)
{
    void *data = NULL;
    data = malloc(size);
    if (!data)
        return NULL;
    memset(data, 0, size);

    return data;
}
#endif //USE_NTS_HEAP

#define net_zfree(mem) net_free(mem)

#define kmalloc(size, flags) (\
    { \
        void *mem = NULL; \
        (void)flags; \
        mem = net_malloc(size); \
        /*printk(KERN_DEBUG, "kmalloc %s %d mem:0x%x size:%d\n", __func__, __LINE__, mem, size);*/ \
        mem; \
    } \
)

/**
 * kzalloc - allocate memory. The memory is set to zero.
 * @size: how many bytes of memory are required.
 * @flags: the type of memory to allocate (see kmalloc).
 */

#define kzalloc(size, flags) (\
    { \
        void *mem = NULL; \
        /*(void)flags;*/ \
        mem = net_zalloc(size); \
        /*printk(KERN_DEBUG, "kzalloc %s %d mem:0x%x size:%d\n", __func__, __LINE__, mem, size);*/ \
        mem; \
    } \
)

/**
 * kcalloc - allocate memory for an array. The memory is set to zero.
 * @n: number of elements.
 * @size: element size.
 * @flags: the type of memory to allocate (see kmalloc).
 */
#define kcalloc( n,  size, flags) kzalloc(n*size, flags)
#ifndef mem_calloc_skb
#define mem_calloc_skb(n, size) kzalloc(n*size, 1)
#endif

static __inline size_t ksize(const void *objp)
{
    return net_mem_size((void *)objp);
}

#define kfree(ptr) ({ \
    /* printk(KERN_DEBUG, "kfree %s %d %x \n", __func__, __LINE__, ptr); */\
    net_free((void *)ptr);\
})

#define krealloc(p, new_size, flags) ({\
    void* ret = NULL;\
    (void)flags;\
    /* printk(KERN_DEBUG, "krealloc %s %d src_mem = 0x%x new_size:%d\n", __func__, __LINE__, p, new_size); */\
    ret = net_realloc(p, new_size);\
    /* printk(KERN_DEBUG, "krealloc mem = 0x%x\n", ret); */\
    ret;\
})

#define kmemdup(src, len, flags) ({ \
    void* ret = NULL;\
    (void)flags;\
    ret = net_memdup((void *)src, len);\
    ret;\
})

#ifdef __cplusplus
}
#endif

#endif //ifndef _NET_MEMORY_H__
