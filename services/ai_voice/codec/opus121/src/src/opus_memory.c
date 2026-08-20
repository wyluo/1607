#include "heap_api.h"

static heap_handle_t opus_heap_t;
void rt_system_heap_init(void *begin_addr, uint32_t size)
{
    opus_heap_t = heap_register(begin_addr,size);
}
void *rt_malloc(uint32_t size)
{
    return heap_malloc(opus_heap_t,size);
}
void *rt_realloc(void *rmem, uint32_t newsize)
{
    return heap_realloc(opus_heap_t,rmem,newsize);
}
void *rt_calloc(uint32_t count, uint32_t size)
{
    void *ptr = rt_malloc(count*size);
    if (ptr != NULL)
        memset(ptr,0,count*size);
    return ptr;
}
void rt_free(void *rmem)
{
    heap_free(opus_heap_t,rmem);
}

