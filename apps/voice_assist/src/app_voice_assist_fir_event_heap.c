#include "anc_fir_lms_common.h"

#if (FIR_CHANNEL_NUM == 2)
#if defined(VOICE_ASSIST_FF_FIR_LMS_M55)
#define HEAP_BUFF_SIZE (72 * 1024)
#else
#define HEAP_BUFF_SIZE (60 * 1024)
#endif
#else
#if defined(VOICE_ASSIST_FF_FIR_LMS_M55)
#define HEAP_BUFF_SIZE (45 * 1024)
#else
#define HEAP_BUFF_SIZE (35 * 1024)
#endif
#endif

#if defined(EVENT_DETECTION_VPU_AEC)
#define VPU_AEC_BUFF_SIZE (12 * 1024)
#else
#define VPU_AEC_BUFF_SIZE (0 * 1024)
#endif

static ALIGNED(4) uint8_t event_ext_heap[HEAP_BUFF_SIZE + VPU_AEC_BUFF_SIZE];

#define EXT_HEAP_ENABLE_MULTI_HEAP
#include "ext_heap.h"

int32_t event_heap_init(void)
{
    return ext_heap_init(event_ext_heap);
}

int32_t event_heap_deinit(void)
{
    TRACE(0,"[%s]..",__func__);
    return ext_heap_deinit();
}

custom_allocator *event_allocator(void)
{
    return &ext_allocator;
}