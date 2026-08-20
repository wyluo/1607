/*
 * knowles_memory.h
 *
 *  Created on: Aug 10, 2018
 */

#ifndef __KNOWLES_MEMORY_H__
#define __KNOWLES_MEMORY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "knowles_config.h"

/* Initialise the memory pool */
uint32 app_smart_mic_mempool_init();
/* Get the memory from the pool */
void* app_smart_mic_mempool_malloc(uint32 size);
/* Get the amount of free memory in the pool */
uint32 app_smart_mic_mempool_free_memory_size();
/* Reset the content of the memory  */
void app_smart_mic_mempool_free( void* mem, uint32 size );

#ifdef __cplusplus
}
#endif
#endif /* __KNOWLES_MEMORY_H__ */
