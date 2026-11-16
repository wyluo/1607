#include "anc_fir_lms_common.h"
#include "hal_location.h"

#if (FIR_CHANNEL_NUM == 2)
#if defined(VOICE_ASSIST_FF_FIR_LMS_M55)
#if defined(CHIP_BEST1702)
#define HEAP_BUFF_SIZE (360 * 1024)
#else
#define HEAP_BUFF_SIZE (360 * 1024) // fir_lms heap:157K for 2048 ,used:142k
#endif
#else
#define HEAP_BUFF_SIZE (285 * 1024) // fir_lms heap:157K for 2048 ,used:142k
#endif
#else
#if defined(VOICE_ASSIST_FF_FIR_LMS_M55)
#if defined(ADAPTIVE_FF_IIR) && !defined(NO_OPTIMAL_TF)
#define HEAP_BUFF_SIZE (280 * 1024) // fir_lms heap:157K for 2048 ,used:142k
#else
#define HEAP_BUFF_SIZE (225 * 1024) // fir_lms heap:157K for 2048 ,used:142k
#endif
#else
#define HEAP_BUFF_SIZE (179 * 1024) // fir_lms heap:157K for 2048 ,used:142k
#endif
#endif

#if defined(APP_MCPP_BTH_SENS)
static ALIGNED(4) uint8_t SENSOR_HUB_BUFFER_LOCATION fir_ext_heap[HEAP_BUFF_SIZE];
#elif defined(ENABLE_FIR_HEAP_FROM_AXIRAM)
static ALIGNED(4) uint8_t RAM_EXTRA0_BSS_LOC fir_ext_heap[HEAP_BUFF_SIZE];
#else
static ALIGNED(4) uint8_t fir_ext_heap[HEAP_BUFF_SIZE];
#endif

#define EXT_HEAP_ENABLE_MULTI_HEAP
#include "ext_heap.h"

int32_t ff_fir_heap_init(void)
{
    return ext_heap_init(fir_ext_heap);
}

int32_t ff_fir_heap_deinit(void)
{
    TRACE(0,"[%s]..",__func__);
    return ext_heap_deinit();
}

custom_allocator *ff_fir_allocator(void)
{
    return &ext_allocator;
}