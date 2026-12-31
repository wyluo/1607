#pragma once
#include <stdint.h>
#define TICKS_TO_MS(t) (t)
#define MS_TO_TICKS(t) (t)
static inline uint32_t hal_sys_timer_get(void) { return 0; }
#define GET_CURRENT_MS() hal_sys_timer_get()
