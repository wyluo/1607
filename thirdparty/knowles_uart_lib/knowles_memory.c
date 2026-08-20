/*******************************************************************************
 * @file  knowles_memory.c
 *
 * @brief This file contains handling of memory required for Knowles
 *
 * @see also knowles_memory.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/
/* TODO : Memory management needs to be done */

#include "knowles_memory.h"

#define APP_SMART_MIC_BUFFER_SIZE (1024*4)

static uint8 app_smart_mic_memory[APP_SMART_MIC_BUFFER_SIZE];
static uint32 buff_size_used;

/* Initialize the memory pool */
uint32 app_smart_mic_mempool_init()
{
    buff_size_used = 0;

    /* Initialize the memory to 0 */
    memset(app_smart_mic_memory, 0, APP_SMART_MIC_BUFFER_SIZE);

    return 0;
}

/* Get the amount of free memory in the pool */
uint32 app_smart_mic_mempool_free_memory_size()
{
    return (APP_SMART_MIC_BUFFER_SIZE - buff_size_used);
}

/* Allocate the memory from the pool */
void* app_smart_mic_mempool_malloc(uint32 size)
{
    void *buff;
    uint32 buff_size_free;

    buff_size_free = app_smart_mic_mempool_free_memory_size();

    if (size % 4) {
        size = size + (4 - size % 4);
    }
    ASSERT(size <= buff_size_free, "[%s] size = %d > free size = %d", __func__, size, buff_size_free);

    buff = app_smart_mic_memory + buff_size_used;
    buff_size_used += size;

    return buff;
}

void app_smart_mic_mempool_free( void* mem, uint32 size )
{
    memset(mem, 0, size);
}
