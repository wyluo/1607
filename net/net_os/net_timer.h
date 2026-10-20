#ifndef __NET_TIMER_H__
#define __NET_TIMER_H__

#include "cmsis_os.h"
#include "net_defs.h"
#include "net_time.h"

struct timer_list {
    /*
     * All fields that change during normal runtime grouped to the
     * same cacheline
     */
    unsigned long expires;
    osTimerId timer_id;
    osTimerDef_t timer_def;
    unsigned char pending;
    unsigned long data;
    void (*function)(unsigned long);
#ifdef CMSIS_OS_NUTTX
    osTimerAttr_t time_attr;
#endif
#ifdef CMSIS_OS_RTX
    uint32_t timer_data[5];
#endif
};

static inline int timer_pending(const struct timer_list *timer)
{
    return timer->pending == N_TRUE;
}

extern void setup_timer(struct timer_list *timer,
                        void (*function)(unsigned long),
                        unsigned long data);

extern int mod_timer(struct timer_list *timer, uint64_t expires);
extern int add_timer(struct timer_list *timer);
extern int cancel_timer(struct timer_list *timer);
extern int del_timer(struct timer_list *timer);
extern int del_timer_sync(struct timer_list *timer);

#endif
