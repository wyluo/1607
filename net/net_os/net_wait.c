#include "net_defs.h"
#include "net_wait.h"
#include "net_debug.h"

void init_waitqueue_head(wait_queue_head_t *wq)
{
    if (wq && wq->sem_id)
        uninit_waitqueue(wq);

#ifdef CMSIS_OS_RTX
#if (osCMSIS < 0x20000U)
    memset(wq->os_semaphore_data, 0, sizeof(wq->os_semaphore_data));
    wq->os_semaphore_name.semaphore = wq->os_semaphore_data;
#else
    memset(&wq->os_semaphore_name, 0, sizeof(osSemaphoreDef_t));
#endif
#endif
    wq->sem_id = osSemaphoreCreate(&wq->os_semaphore_name, 0);
    /* add assert, when osSemaphoreCreate fail */
    NET_ASSERT(wq->sem_id);

    printk(KERN_LOUD, "%s wq(%p)->sem_id %p \n", __func__, wq, wq->sem_id);
}

void uninit_waitqueue(wait_queue_head_t *wq)
{
    printk(KERN_LOUD, "%s wq(%p)\n", __func__, wq);

    if (wq && wq->sem_id) {
        osSemaphoreDelete(wq->sem_id);
        wq->sem_id = NULL;
    }
}

uint32_t wait_sem_timeout(wait_queue_head_t *wq,
                          uint32_t timeout)
{
    return osSemaphoreWait(wq->sem_id, timeout);
}

