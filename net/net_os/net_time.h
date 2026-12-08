#ifndef __NET_TIME_H__
#define __NET_TIME_H__

#include "cmsis_os.h"
#include "hal_timer.h"

// Ticks to represent time elapse, currently we translate it as millisec.
#define NET_TICKS  GET_CURRENT_MS()
#define NET_HZ     1000 //OS_TICK //1600//CONFIG_SYSTICK_HZ

#if defined(__NuttX__)
#include "nuttx/clock.h"
#else
#define MSEC_PER_SEC    1000L
#define USEC_PER_MSEC   1000L
#define NSEC_PER_USEC   1000L
#define NSEC_PER_MSEC   1000000L
#define USEC_PER_SEC    1000000L
#define NSEC_PER_SEC    1000000000L
#define FSEC_PER_SEC    1000000000000000LL
#endif

#define before_nettime(t) ((long)((t) - (NET_TICKS)) < 0)
#define after_nettime(t)  ((long)((NET_TICKS) - (t)) < 0)

static inline unsigned int gettime_seconds(void)
{
    return NET_TICKS / NET_HZ;
}

static inline void msleep(unsigned int ms)
{
    osDelay(ms);
}

static inline unsigned int nettime_to_msecs(const unsigned long t)
{
    return (MSEC_PER_SEC / NET_HZ) * t;
}

static inline unsigned long msecs_to_nettime(const unsigned int m)
{
    return (m + (MSEC_PER_SEC / NET_HZ) - 1) / (MSEC_PER_SEC / NET_HZ);
}

static inline unsigned long usecs_to_nettime(const unsigned int u)
{
    return (u + (USEC_PER_SEC / NET_HZ) - 1) / (USEC_PER_SEC / NET_HZ);
}

#endif
