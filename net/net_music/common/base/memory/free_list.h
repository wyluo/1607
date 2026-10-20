

#ifndef FREE_LIST_H
#define FREE_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void* free_list_open(uint32_t elementSize, uint32_t maxFreeListLength);
void free_list_close(void* handle);
void* free_list_malloc(void* handle);
void free_list_free(void* handle, void * element);

#ifdef __cplusplus
}
#endif

#endif /* FREE_LIST_H */

