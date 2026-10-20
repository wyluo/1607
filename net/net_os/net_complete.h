#ifndef __NET_COMPLETE_H__
#define __NET_COMPLETE_H__
#include "net_mutex.h"
#include "jiffies.h"
#include "net_debug.h"
#include "cmsis_os.h"
#include "net_wait.h"

struct completion {
    unsigned int done;
    spinlock_t lock;
    wait_queue_head_t wait;
};

static inline void __init_completion(struct completion *x)
{
    x->done = 0;
    spin_lock_init(&x->lock);
    init_waitqueue_head(&x->wait);
}

static inline void __uninit_completion(struct completion *x)
{
    uninit_waitqueue(&x->wait);
    spin_lock_destroy(&x->lock);
}

#define init_completion(x) __init_completion(x)
#define uninit_completion(x) __uninit_completion(x)
void complete(struct completion *x);
int wait_for_completion_killable(struct completion *x);
long wait_for_completion_killable_timeout(struct completion *x,
                                          unsigned long timeout);


#endif

