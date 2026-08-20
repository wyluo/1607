#ifndef APP_VOICE_ASSIST_FIR_HEAP_H
#define APP_VOICE_ASSIST_FIR_HEAP_H

#include <stdint.h>
#include "custom_allocator.h"

int32_t ff_fir_heap_init(void);
int32_t ff_fir_heap_deinit(void);
custom_allocator *ff_fir_allocator(void);

int32_t event_heap_init(void);
int32_t event_heap_deinit(void);
custom_allocator *event_allocator(void);

int32_t anc_aec_heap_init(void);
int32_t anc_aec_heap_deinit(void);
custom_allocator *anc_aec_allocator(void);

int32_t tt_ns_heap_init(void);
int32_t tt_ns_heap_deinit(void);
custom_allocator *tt_ns_allocator(void);
#endif