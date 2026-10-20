#include "net_defs.h"
#include "cmsis_os.h"
#include "net_workqueue.h"
#include "net_atomic.h"
#include "net_debug.h"

#ifndef NET_WORKQ_TASK_SZ
// #define NET_WORKQ_TASK_SZ (0x2800)
#define NET_WORKQ_TASK_SZ (0x1000)
#endif

void net_workqueue_handler(void const *argument);
osThreadDef(net_workqueue_handler, osPriorityHigh, 1, NET_WORKQ_TASK_SZ, "net_wq");
//osThreadDef(net_workqueue_handler, osPriorityAboveNormal, 0x2800);

osMailQDef(net_workqueue_message, 128, struct work_mail_struct);
osMailQId  workqueue_queue_id = NULL;

static osThreadId net_workqueue_thread_id = NULL;

void net_workqueue_init(void)
{
    if (!net_workqueue_thread_id)
        net_workqueue_thread_id = osThreadCreate(osThread(net_workqueue_handler), NULL);

    if (net_workqueue_thread_id) {
        if (!workqueue_queue_id) {
            workqueue_queue_id = osMailCreate(osMailQ(net_workqueue_message), net_workqueue_thread_id);
            if (workqueue_queue_id)
                osSignalSet(net_workqueue_thread_id, 0x01);
        }
    }

    printk(KERN_LOUD, "net_workqueue_thread_id:%p, workqueue_queue_id:%p\n",
           net_workqueue_thread_id, workqueue_queue_id);
    //printk(KERN_LOUD, "net_workqueue stk:0x%x \n", os_thread_def_stack_net_workqueue_handler);
}

void net_workqueue_handler(void const *argument)
{
    struct work_mail_struct *mail_work = NULL;
    struct work_struct *work_p;
    osEvent event;

    osSignalWait(0x01, osWaitForever);
    while (1) {
        event = osMailGet(workqueue_queue_id, osWaitForever);
        //printk(KERN_DEBUG, "net_workqueue_handler event:0x%x\n", event.status);
        if (event.status == osEventMail) {
            mail_work = (struct work_mail_struct *)event.value.p;
            if (mail_work == NULL) {
                continue;
            }
            //printk(KERN_DEBUG, "%s mail_work:%p->work:%p(%d), canceled:%d\n", __func__,
            //       mail_work, mail_work->work_p, mail_work->work_p->status, mail_work->canceled);
            if (mail_work->canceled) {
                printk(KERN_INFO, "%s mail_work:%p has been canceled\n", __func__, mail_work);
                osMailFree(workqueue_queue_id, mail_work);
                continue;
            }
            //NET_ASSERT(mail_work->work_p);
            work_p = mail_work->work_p;
            if (work_p == NULL || work_p->func == NULL) {
                printk(KERN_ERR, "%s work_p:%p has no func?\n", __func__, work_p);
                osMailFree(workqueue_queue_id, mail_work);
                continue;
            }

            net_mutex_lock(&work_p->lock);
            if (work_p->wq) {
                net_mutex_lock(&work_p->wq->mutex);
                dlist_del_init(&work_p->list);
                net_mutex_unlock(&work_p->wq->mutex);
                work_p->wq = NULL;
            }

            work_p->mail_work = NULL;
            if (work_p->status != WORKQUEUE_INQUEUE) {//canceled
                printk(KERN_INFO, "%s work:%p has been canceled\n", __func__, work_p);
                work_p->status = WORKQUEUE_FREE;
                net_mutex_unlock(&work_p->lock);
                osMailFree(workqueue_queue_id, mail_work);
                continue;
            }
            work_p->status = WORKQUEUE_FREE;
            net_mutex_unlock(&work_p->lock);

            work_p->func(mail_work->work_p);

            osMailFree(workqueue_queue_id, mail_work);
        }
    }

    osThreadExit();
}

bool queue_work_def(struct workqueue_struct *wq,
                    struct work_struct *work)
{
    net_mutex_lock(&work->lock);
    if (work->status == WORKQUEUE_INQUEUE) {
        printk(KERN_INFO,
               "queue_work work:%p is already in queue\n", work);
        net_mutex_unlock(&work->lock);
        return N_FALSE;
    }

    //NET_ASSERT(!work->mail_work);///TODO:
    if (work->mail_work)
        osMailFree(workqueue_queue_id, work->mail_work);

    work->mail_work = (struct work_mail_struct *)
                      osMailAlloc(workqueue_queue_id, 0);
    if (work->mail_work == NULL) {
        printk(KERN_ERR, "queue_work failed to alloc a mail_work\n");
        net_mutex_unlock(&work->lock);
        return N_FALSE;
    }
    work->mail_work->canceled = 0;
    work->mail_work->work_p = work;
    dlist_init(&work->list);

    //NET_ASSERT(work->wq == NULL);

    work->wq = wq;
    net_mutex_lock(&wq->mutex);
    dlist_add(&wq->head, &work->list);
    net_mutex_unlock(&wq->mutex);

    //printk(KERN_DEBUG, "queue_work work:%p mail_work:%p wq:%p\n",
    //       work, work->mail_work, wq);

    osStatus ret = osMailPut(workqueue_queue_id, work->mail_work);
    if (ret == osOK) {
        work->status = WORKQUEUE_INQUEUE;
        net_mutex_unlock(&work->lock);
        return N_TRUE;
    } else {
        net_mutex_lock(&wq->mutex);
        dlist_del_init(&work->list);
        net_mutex_unlock(&wq->mutex);
        work->wq = NULL;
        work->status = WORKQUEUE_FREE;
        osMailFree(workqueue_queue_id, work->mail_work);
        work->mail_work = NULL;
        net_mutex_unlock(&work->lock);
        printk(KERN_ERR, "queue_work work:%p failed, ret:0x%x\n", work, ret);
        return N_FALSE;
    }
}

void delayed_work_timer_cb(unsigned long arg)
{
   struct delayed_work *dwork = (struct delayed_work *)arg;

   ASSERT(dwork, "dwork is NULL\n");

   queue_work(dwork->wq, &dwork->work);
}

bool queue_delayed_work(struct workqueue_struct *wq,
                        struct delayed_work *dwork,
                        unsigned long delay)
{
    //printk(KERN_DEBUG, "queue_delayed_work dwork:%p->work:%p(%d) delay:%d\n",
    //       dwork, &dwork->work, dwork->work.status, delay);
    if (dwork->work.mail_work) {
        if (dwork->work.status == WORKQUEUE_INQUEUE) {
            printk(KERN_WARN,
                   "queue_delayed_work work:%p is already in queue.\n", &dwork->work);
            //return N_FALSE;
        }
    }

    dwork->wq = wq;

    if (delay > 0) {
        if (mod_timer(&dwork->timer, NET_TICKS + delay) >= 0)
            return N_TRUE;
        else
            return N_FALSE;
    } else {
        return queue_work(wq, &dwork->work);
    }
}

bool cancel_work_sync(struct work_struct *work)
{
    //printk(KERN_DEBUG, "cancel_work_sync work:%p mail_work:%p\n",
    //       work, work->mail_work);

    net_mutex_lock(&work->lock);
    if (work->mail_work != NULL) {
        work->mail_work->canceled = 1;
        work->mail_work = NULL;
    }

    if (work->wq) {
        net_mutex_lock(&work->wq->mutex);
        dlist_del_init(&work->list);
        net_mutex_unlock(&work->wq->mutex);
        work->wq = NULL;
    }

    work->status = WORKQUEUE_FREE;
    net_mutex_unlock(&work->lock);
    return N_TRUE;
}

bool cancel_delayed_work(struct delayed_work *dwork)
{
    bool ret = N_FALSE;

    if (cancel_timer(&dwork->timer))
        ret = N_TRUE;

    if (dwork->work.status == WORKQUEUE_INQUEUE) {
        ret = N_FALSE;
        if (cancel_work_sync(&dwork->work))
            ret = N_TRUE;
    }
    return ret;
}

bool cancel_delayed_work_sync(struct delayed_work *dwork)
{
    return cancel_delayed_work(dwork);
}

bool flush_delayed_work(struct delayed_work *dwork)
{
    return N_TRUE;
}

void alloc_ordered_workqueue(struct workqueue_struct *wq)
{
    dlist_init(&wq->head);
    net_mutex_init(&wq->mutex);
}

void flush_workqueue(struct workqueue_struct *wq)
{

}

void destroy_workqueue(struct workqueue_struct *wq)
{
    struct work_struct *work, *temp;

    net_mutex_lock(&wq->mutex);
    dlist_for_each_entry_safe(work, temp, &wq->head, struct work_struct, list) {
        net_mutex_lock(&work->lock);
        if (work->mail_work != NULL) {
            work->mail_work->canceled = 1;
            // mail_work will be freed in net_workqueue_handler
            //osMailFree(workqueue_queue_id, work->mail_work);
            work->mail_work = NULL;
        }
        NET_ASSERT(work->wq);
        dlist_del_init(&work->list);
        work->wq = NULL;
        work->status = WORKQUEUE_FREE;
        net_mutex_unlock(&work->lock);
    }
    net_mutex_unlock(&wq->mutex);

    net_mutex_destroy(&wq->mutex);
}

