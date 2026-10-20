#include "net_atomic.h"

#ifdef NEED_KEEP

osMutexDef(rcu_lock);
osMutexId g_rcu_lock_mutex_id = NULL;

void sys_atomic_init(void)
{
    g_rcu_lock_mutex_id = osMutexCreate(osMutex(rcu_lock));
}

void sys_atomic_uinit(void)
{
    osMutexDelete(g_rcu_lock_mutex_id);
    g_rcu_lock_mutex_id = NULL;
}

#endif

