#include "net_mutex.h"

#ifdef NET_NUTTX_LOCAL_BH_USE_SCHED_LOCK
#include <sched.h>

/* Compatibility wrappers for Linux local_bh_* users in the imported net code.
 * NuttX has no bottom-half concept, so use scheduler locking here.
 */
void local_bh_enable(void)
{
    sched_unlock();
}

void local_bh_disable(void)
{
    sched_lock();
}

#else
#include "cmsis.h"

void local_bh_enable(void)
{
    NVIC_EnableIRQ(SVCall_IRQn);
}

void local_bh_disable(void)
{
    NVIC_DisableIRQ(SVCall_IRQn);
}
#endif

void net_mutex_init_def(struct net_mutex *mutex)
{
    NET_ASSERT(mutex);
    if (mutex->mutex_id != NULL)
        osMutexDelete(mutex->mutex_id);
#if (osCMSIS >= 0x20000U)
    memset(&mutex->mutex_attr, 0, sizeof(osMutexAttr_t));
#ifdef KERNEL_FREERTOS
    mutex->mutex_attr.attr_bits = osMutexRecursive | osMutexPrioInherit;
#else /* KERNEL_FREERTOS */
    mutex->mutex_attr.attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust;
#endif /* KERNEL_FREERTOS */

    mutex->mutex_id = osMutexNew(&mutex->mutex_attr);
#else
#ifdef __NuttX__
    mutex->mutex_id = osMutexCreate(&mutex->mutex);
#else
    osMutexDef_t osmutex_t;
    osmutex_t.mutex = (kmutex_t *)mutex->os_mutex_cb;
    memset(mutex->os_mutex_cb, 0, sizeof(mutex->os_mutex_cb));
    mutex->mutex_id = osMutexCreate(&osmutex_t);
#endif
#endif
}
