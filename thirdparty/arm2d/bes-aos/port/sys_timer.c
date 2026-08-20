#include "plat_types.h"
#include "hal_cmu.h"
#include "hal_timer.h"

extern uint32_t SystemCoreClock;

int64_t arm_2d_helper_get_system_timestamp(void)
{
    return hal_fast_sys_timer_get();
}

uint32_t arm_2d_helper_get_reference_clock_frequency(void)
{
    SystemCoreClock = hal_cmu_get_fast_timer_freq();
    return SystemCoreClock;
}

