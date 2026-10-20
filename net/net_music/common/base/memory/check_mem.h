#ifndef _CHECK_MEM_H_
#define _CHECK_MEM_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdint.h>

typedef struct {
    uint32_t start_mem;
    int cost_mem;
} memcheck_t;

int memcheck_get_sys_used_size(uint32_t* used_size);
int memcheck_get_sys_pool_size(uint32_t* mem_pool_size);
int memcheck_start(void **handle);
int memcheck_end(void **handle, int *cost);
int memcheck_start2(memcheck_t *check);
int memcheck_end2(memcheck_t *check);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif // _CHECK_MEM_H_