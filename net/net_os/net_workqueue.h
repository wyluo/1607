#ifndef __NET_WORKQUEUE_H__
#define __NET_WORKQUEUE_H__

#include "cmsis_os.h"
#include "net_list.h"
#include "net_timer.h"
#include "net_mutex.h"

extern osMailQId  workqueue_queue_id;

struct workqueue_struct {
    struct dlist head;
    struct net_mutex mutex;
};

struct work_struct;
typedef void (*work_func_t)(struct work_struct *work);

struct work_mail_struct {
    struct work_struct * work_p;
    int    canceled;
};

enum workqueue_status {
    WORKQUEUE_FREE = 0,
    WORKQUEUE_INQUEUE = 1,
    WORKQUEUE_GOING = WORKQUEUE_FREE,
    WORKQUEUE_CANCELED = WORKQUEUE_FREE
};

struct work_struct {
    struct dlist list;
    work_func_t func;
    struct net_mutex lock;
    enum workqueue_status status;
    struct workqueue_struct *wq;
    struct work_mail_struct *mail_work;
};

struct delayed_work {
    struct workqueue_struct *wq;
    struct work_struct work;
    struct timer_list timer;
};

#define work_pending(work) \
    (((work)->status == WORKQUEUE_INQUEUE) ? N_TRUE : N_FALSE)


void net_workqueue_init(void);

void delayed_work_timer_cb(unsigned long arg);

bool queue_work_def(struct workqueue_struct *wq,
                    struct work_struct *work);
bool queue_delayed_work(struct workqueue_struct *wq,
                        struct delayed_work *dwork,
                        unsigned long delay);
bool cancel_work_sync(struct work_struct *work);
bool cancel_delayed_work(struct delayed_work *dwork);
bool cancel_delayed_work_sync(struct delayed_work *dwork);
bool flush_delayed_work(struct delayed_work *dwork);

void alloc_ordered_workqueue(struct workqueue_struct *wq);
void flush_workqueue(struct workqueue_struct *wq);
void destroy_workqueue(struct workqueue_struct *wq);

static inline void INIT_WORK_DEF(struct work_struct *work,
                                 work_func_t func)
{
    work->func = func;
    net_mutex_init(&work->lock);
    dlist_init(&work->list);
    work->wq = NULL;
    work->mail_work = NULL;
    work->status = WORKQUEUE_FREE;
    //printk(KERN_DEBUG, "INIT_WORK work:%p\n", work);
}

static inline void INIT_DELAYED_WORK(struct delayed_work *dwork,
                                     work_func_t func)
{
    INIT_WORK_DEF(&dwork->work, func);
    setup_timer(&dwork->timer, delayed_work_timer_cb, (unsigned long)dwork);
    //printk(KERN_DEBUG, "INIT_DELAYED_WORK work:%p\n", &dwork->work);
}

static inline void DEINIT_WORK(struct work_struct *work)
{
    net_mutex_destroy(&work->lock);
    work->func = NULL;
}

static inline void DEINIT_DELAYED_WORK(struct delayed_work *dwork)
{
    del_timer_sync(&dwork->timer);
    net_mutex_destroy(&dwork->work.lock);
    dwork->work.func = NULL;
}

#define INIT_WORK(x, y) { \
    INIT_WORK_DEF(x, y); \
}

#define queue_work(wq, work) ({ \
    bool __ret = 0; \
    __ret = queue_work_def(wq, work); \
    __ret; \
})

#define schedule_work(x, y) queue_work(x, y)

#endif

