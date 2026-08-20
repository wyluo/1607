#include "anc_fir_lms_common.h"

#define HEAP_BUFF_SIZE (35 * 1024 * FIR_CHANNEL_NUM)
#define EXT_HEAP_ENABLE_MULTI_HEAP

#include "ext_heap.h"
static uint8_t fir_aec_heap[HEAP_BUFF_SIZE];

int32_t anc_aec_heap_init(void)
{
    return ext_heap_init(fir_aec_heap);
}

int32_t anc_aec_heap_deinit(void)
{
    TRACE(0,"[%s]..",__func__);
    return ext_heap_deinit();
}

custom_allocator *anc_aec_allocator(void)
{
    return &ext_allocator;
}