#include "net_timer.h"
#include "net_debug.h"

void timer_handle(void *arg)
{
    struct timer_list *timer = (struct timer_list *)arg;

    timer->pending = N_FALSE;
    if (timer->function && timer->timer_id)
        timer->function(timer->data);
    else
        printk(KERN_WARN, "timer_handle timer:%p id:%p function:%p!!",
               timer, timer->timer_id, timer->function);
}

void setup_timer(struct timer_list *timer,
                 void (*function)(unsigned long),
                 unsigned long data)
{
    if (timer->timer_id != NULL) {
        osTimerStop(timer->timer_id);
        osTimerDelete(timer->timer_id);
    }

    memset(&timer->timer_def, 0, sizeof(timer->timer_def));
    timer->timer_def.ptimer = (os_ptimer)timer_handle;

#ifdef CMSIS_OS_NUTTX
    timer->timer_def.attr = timer->time_attr;
#endif
#ifdef CMSIS_OS_RTX
    memset(timer->timer_data, 0, sizeof(timer->timer_data));
#if (osCMSIS < 0x20000U)
    timer->timer_def.ptimer = timer->timer_data;
#endif
#endif
    timer->data = data;
    timer->expires = 0;
    timer->pending = N_FALSE;
    timer->function = function;
    timer->timer_id = osTimerCreate(&timer->timer_def, osTimerOnce, (void *)timer);
    printk(KERN_LOUD, "setup_timer create timer:%p id:%p\n", timer, timer->timer_id);
    NET_ASSERT(timer->timer_id);
}

int mod_timer(struct timer_list *timer, uint64_t expires)
{
    osStatus status = 0;
    int64_t timer_exp = 0;
    int ret = 0;

    /* if you want to improve response speed, you can disable in del_timer & del_timer_sync
     * osTimerStop(timer->timer_id);
     * osTimerDelete(timer->timer_id);
     */
    if (!timer->timer_id) {
        BUG_ON(!timer->function);
        timer->timer_id = osTimerCreate(&timer->timer_def, osTimerOnce, (void *)timer);
        printk(KERN_LOUD, "mod_timer create timer:%p id:%p\n", timer, timer->timer_id);
        BUG_ON(!timer->timer_id);
    }

    if (timer_pending(timer)) {
        osTimerStop(timer->timer_id);
        ret = 1;
    }

    timer_exp = expires - NET_TICKS;

    if (WARN_ON(timer_exp < 0))
        timer_exp = 1;
    else if (timer_exp == 0)
        timer_exp = 1;

    timer->expires = timer_exp + NET_TICKS;
    timer->pending = N_FALSE;

    status = osTimerStart(timer->timer_id, nettime_to_msecs(timer_exp));
    if (status != osOK) {
        printk(KERN_ERR, "mod_timer err:%d, timer:%p id:%p, expires: %lu\n",
               status, timer, timer->timer_id, timer->expires);
        return -1;
    }
    timer->pending = N_TRUE;
    return ret;
}

int add_timer(struct timer_list *timer)
{
    osStatus status = 0;
    int64_t timer_exp = 0;

    if (!timer || !timer->timer_id)
        return -1;

    BUG_ON(timer_pending(timer));

    timer_exp = timer->expires - NET_TICKS;

    if (timer_exp <= 0) {
        printk(KERN_ERR, "add_timer err, timer has expired."
               " current: %u expires: %lu\n", NET_TICKS, timer->expires);
        return -1;
    }

    status = osTimerStart(timer->timer_id, nettime_to_msecs(timer_exp));
    if (status != osOK) {
        printk(KERN_ERR, "add_timer err:%d, timer:%p id:%p, expires: %lu\n",
               status, timer, timer->timer_id, timer->expires);
        return -1;
    }
    timer->pending = N_TRUE;
    return 0;
}

int cancel_timer(struct timer_list *timer)
{
    if (timer_pending(timer)) {
        osStatus status = osTimerStop(timer->timer_id);
        if (status == osOK) {
            timer->pending = N_FALSE;
            return 1;
        } else {
            printk(KERN_ERR, "cancel_timer err:%d, timer:%p id:%p, expires: %lu\n",
                   status, timer, timer->timer_id, timer->expires);
        }
    }
    return 0;
}

int del_timer(struct timer_list *timer)
{
    int ret = 0;

    if (timer == NULL)
        return ret;
    ret = cancel_timer(timer);
    if (timer->timer_id != NULL) {
        osTimerDelete(timer->timer_id);
        timer->timer_id = NULL;
        timer->pending = N_FALSE;
        timer->expires = 0;
    }
    return ret;
}

int del_timer_sync(struct timer_list *timer)
{
    return del_timer(timer);
}

