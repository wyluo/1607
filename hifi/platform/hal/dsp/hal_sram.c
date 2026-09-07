#include "hal_sram.h"
#include <xtensa/core-macros.h>
#include "plat_addr_map.h"
#if 0
#define HAL_SRAM_UNCACHE_BEGIN 0x00200000
#define HAL_SRAM_UNCACHE_END   0x00800000
#define HAL_SRAM_CACHE_FLAGS 0x20000000
#define HAL_SRAM_CACHE_BEGIN (HAL_SRAM_UNCACHE_BEGIN|HAL_SRAM_CACHE_FLAGS)
#define HAL_SRAM_CACHE_END   (HAL_SRAM_UNCACHE_END|HAL_SRAM_CACHE_FLAGS)

void* hal_sram_addr_to_uncache(void* addr){
    if(addr>=HAL_SRAM_UNCACHE_BEGIN && addr<HAL_SRAM_UNCACHE_END)
        return addr;
    if(addr>=HAL_SRAM_CACHE_BEGIN && addr<HAL_SRAM_CACHE_END)
        return (void*)((unsigned)addr&(~HAL_SRAM_CACHE_FLAGS));
    return 0;
}
void* hal_sram_addr_to_cache(void* addr){
    if(addr>=HAL_SRAM_CACHE_BEGIN && addr<HAL_SRAM_CACHE_END)
        return addr;
    if(addr>=HAL_SRAM_UNCACHE_BEGIN && addr<HAL_SRAM_UNCACHE_END)
        return (void*)((unsigned)addr|(HAL_SRAM_CACHE_FLAGS));
    return 0;
}
#endif
void* hal_sram_addr_to_uncache(void* addr){
    if(SRAM_AT_NC(addr))
        return addr;
    if(SRAM_AT_C(addr))
        return (void*)(SRAM_C_TO_NC(addr));
    return addr;
}
void* hal_sram_addr_to_cache(void* addr){
    if(SRAM_AT_C(addr))
        return addr;
    if(SRAM_AT_NC(addr))
        return (void*)(SRAM_NC_TO_C(addr));
    return addr;
}
void hal_sram_icache_invalid(void*addr,uint32_t size){
    xthal_icache_region_invalidate(addr,size);
}
void hal_sram_dcache_invalid(void*addr,uint32_t size){
    xthal_dcache_region_invalidate(addr,size);
}
void hal_sram_dcache_writeback(void*addr,uint32_t size){
    xthal_dcache_region_writeback(addr,size);
}
void hal_sram_dcache_flush(void*addr,uint32_t size){
    xthal_dcache_region_writeback_inv(addr,size);
}



