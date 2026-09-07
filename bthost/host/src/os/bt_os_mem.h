#ifndef __BT_OS_MEM_H__
#define __BT_OS_MEM_H__ 
#include <stdint.h>
    
#define BT_OS_HEAP_DEBUG

typedef struct _bt_os_mem bt_os_mem_t;

#ifndef BT_OS_HEAP_DEBUG
#define bt_os_malloc(mem, size, ...) bt_os_malloc_imp(mem, size);
#define bt_os_free(mem, p) bt_os_free_imp(mem, p);
#else
#define bt_os_malloc(mem, size) bt_os_malloc_imp(mem, size, __builtin_return_address(0), __LINE__);
#define bt_os_free(mem, p) bt_os_free_imp(mem, p);
#endif

bt_os_mem_t* bt_os_mem_alloc(const char* name, uint8_t* heap, uint32_t size);

void bt_os_mem_destory(bt_os_mem_t* mem);

void* bt_os_malloc_imp(bt_os_mem_t* mem, uint32_t size, void* func, uint32_t line);

void bt_os_free_imp(bt_os_mem_t* mem, void* p);
#endif