#include "net_defs.h"
#include "net_wait.h"
#include "net_debug.h"
#include "net_complete.h"

/**
 * complete - Signal that a condition has been met
 * @x: completion structure
 *
 * Note: The spinlock used here is actually a mutex, not a real spinlock.
 * Therefore, this function should NOT be called from any ISR.
 */
void complete(struct completion *x)
{
    unsigned long flags;

    spin_lock_irqsave(&x->lock, &flags);

    if (x->done != UINT_MAX)
        x->done++;
    wake_up(&x->wait);

    spin_unlock_irqrestore(&x->lock, flags);
}

long
wait_for_completion_killable_timeout(struct completion *x,
                                     unsigned long timeout)
{
    unsigned long flags;

    spin_lock_irqsave(&x->lock, &flags);

    if (!x->done) {
        spin_unlock_irqrestore(&x->lock, flags);

        wait_event_interruptible_timeout(x->wait, x->done, timeout);

        spin_lock_irqsave(&x->lock, &flags);
        if (!x->done) {
            /* Timeout and condition not met */
            spin_unlock_irqrestore(&x->lock, flags);
            return 0;
        }
    }

    /* Consumed under lock protection */
    if (x->done != UINT_MAX)
        x->done--;
    spin_unlock_irqrestore(&x->lock, flags);

    return 1;
}

int wait_for_completion_killable(struct completion *x)
{
    return wait_for_completion_killable_timeout(x, UINT_MAX);
}

