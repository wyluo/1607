#ifndef __HAL_SRAM_H__
#define __HAL_SRAM_H__
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void* hal_sram_addr_to_uncache(void* addr);
void* hal_sram_addr_to_cache(void* addr);

void hal_sram_icache_invalid(void*addr,uint32_t size);
void hal_sram_dcache_writeback(void*addr,uint32_t size);
void hal_sram_dcache_invalid(void*addr,uint32_t size);
void hal_sram_dcache_flush(void*addr,uint32_t size);


#ifdef __cplusplus
}
#endif

#endif //__HAL_SRAM_H__
