#ifndef __NET_MUTEX_H__
#define __NET_MUTEX_H__

#include "net_defs.h"
#include "net_debug.h"

/* net_mutex remains CMSIS-backed for both legacy and NuttX builds.  The
 * NuttX path uses native spinlock/atomic support where available, but mutex
 * users still depend on the BES CMSIS-OS shim and its recursive mutex setup.
 */
#include "cmsis_os.h"

struct net_mutex {
    osMutexId mutex_id;
#if (osCMSIS >= 0x20000U)
    osMutexAttr_t mutex_attr;
#else
#ifdef CMSIS_OS_NUTTX
    osMutexDef_t mutex;
#else
    uint32_t  os_mutex_cb[3];
#endif
#endif
};

extern void local_bh_enable(void);
extern void local_bh_disable(void);
extern void net_mutex_init_def(struct net_mutex *mutex);

static inline void net_mutex_init(struct net_mutex *mutex)
{
    net_mutex_init_def((mutex));
    NET_ASSERT((mutex)->mutex_id);
}

static inline int net_mutex_lock(struct net_mutex *lock)
{
    osStatus _ret;
    NET_ASSERT((lock)->mutex_id);
    _ret = osMutexWait((lock)->mutex_id, osWaitForever);
    if (_ret) {
        printk(KERN_ERR, "%s %d, mutex lock failed(%d)\n", __func__, __LINE__, (int)_ret);
    }
    return _ret;
}

static inline int net_mutex_trylock(struct net_mutex *lock)
{
    int ret;
    NET_ASSERT(lock->mutex_id);
#ifdef CMSIS_OS_NUTTX
    ret = osMutexWait(lock->mutex_id, 1);
#else
    ret = osMutexWait(lock->mutex_id, 0);
#endif
    return ret ? 0 : 1;
}

static inline int net_mutex_unlock(struct net_mutex *lock)
{
    osStatus _ret;
    NET_ASSERT((lock)->mutex_id);
    _ret = osMutexRelease((lock)->mutex_id);
    if (_ret) {
        printk(KERN_ERR, "%s %d, mutex unlock failed(%d)\n", __func__, __LINE__, (int)_ret);
    }
    return _ret;
}

static inline void net_mutex_destroy(struct net_mutex *lock)
{
    NET_ASSERT(lock->mutex_id);
    osMutexDelete(lock->mutex_id);
    lock->mutex_id = NULL;
}

#ifdef NET_NUTTX_HAS_NATIVE_SPINLOCK
#define NET_NUTTX_LOCAL_BH_USE_SCHED_LOCK 1
#include <nuttx/spinlock.h>

static inline irqstate_t net_os_spin_lock_irqsave(spinlock_t *lock)
{
    return spin_lock_irqsave(lock);
}

static inline void net_os_spin_unlock_irqrestore(spinlock_t *lock,
                                                 irqstate_t flags)
{
    spin_unlock_irqrestore(lock, flags);
}

#ifndef spin_lock_destroy
#define spin_lock_destroy(lock) ((void)(lock))
#endif

#ifndef spin_lock_bh
/* NuttX has no Linux bottom-half API.  These local_bh_* calls are net
 * compatibility wrappers implemented in net_mutex.c with sched_lock().
 */
#define spin_lock_bh(lock) \
    do { \
        local_bh_disable(); \
        spin_lock(lock); \
    } while (0)
#endif
#ifndef spin_unlock_bh
#define spin_unlock_bh(lock) \
    do { \
        spin_unlock(lock); \
        local_bh_enable(); \
    } while (0)
#endif

#else /* !NET_NUTTX_HAS_NATIVE_SPINLOCK */

typedef struct net_mutex spinlock_t;
typedef unsigned long irqstate_t;

static inline irqstate_t net_os_spin_lock_irqsave(spinlock_t *lock)
{
    NET_ASSERT(lock->mutex_id);
    osMutexWait(lock->mutex_id, osWaitForever);
    return 0;
}

static inline void net_os_spin_unlock_irqrestore(spinlock_t *lock,
                                                 irqstate_t cpu_sr)
{
    (void)cpu_sr;
    osMutexRelease(lock->mutex_id);
}

static inline void spin_lock_init(spinlock_t *lock)
{
    if (lock->mutex_id != NULL)
        osMutexDelete(lock->mutex_id);

#if (osCMSIS >= 0x20000U)
    memset(&lock->mutex_attr, 0, sizeof(osMutexAttr_t));
#ifdef KERNEL_FREERTOS
    lock->mutex_attr.attr_bits = osMutexRecursive | osMutexPrioInherit;
#else /* KERNEL_FREERTOS */
    lock->mutex_attr.attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust;
#endif /* KERNEL_FREERTOS */

    lock->mutex_id = osMutexNew(&lock->mutex_attr);
#else
#ifdef CMSIS_OS_NUTTX
    memset(&lock->mutex, 0, sizeof(osMutexDef_t));
    lock->mutex_id = osMutexCreate(&lock->mutex);
#else
    osMutexDef_t osmutexdef;
    memset(&osmutexdef, 0, sizeof(osmutexdef));
#ifdef osCMSIS_RTX
    osmutexdef.mutex = lock->os_mutex_cb;
    memset(lock->os_mutex_cb, 0, sizeof(lock->os_mutex_cb));
#endif
    lock->mutex_id = osMutexCreate(&osmutexdef);
#endif
#endif

    NET_ASSERT(lock->mutex_id);
}

static inline void spin_lock_destroy(spinlock_t *lock)
{
    NET_ASSERT(lock->mutex_id);
    osMutexDelete(lock->mutex_id);
    lock->mutex_id = NULL;
}

static inline int spin_lock(spinlock_t *lock)
{
    osStatus _ret;
    NET_ASSERT((lock)->mutex_id);
    _ret = osMutexWait((lock)->mutex_id, osWaitForever);
    if (_ret) {
        printk(KERN_ERR, "%s %d, mutex lock failed(%d)\n", __func__, __LINE__, (int)_ret);
    }
    return _ret;
}

static inline int spin_unlock(spinlock_t *lock)
{
    osStatus _ret;
    NET_ASSERT((lock)->mutex_id);
    _ret = osMutexRelease((lock)->mutex_id);
    if (_ret) {
        printk(KERN_ERR, "%s %d, mutex unlock failed(%d)\n", __func__, __LINE__, (int)_ret);
    }
    return _ret;
}

#define spin_lock_bh(lock) spin_lock(lock)
#define spin_unlock_bh(lock) spin_unlock(lock)

#endif /* NET_NUTTX_HAS_NATIVE_SPINLOCK */

#undef spin_lock_irqsave
/* Imported net code uses both:
 *   flags = spin_lock_irqsave(lock);
 *   spin_lock_irqsave(lock, &flags);
 * Keep that compatibility here.  The two-argument form intentionally takes
 * a flags pointer, unlike the native Linux/NuttX value-variable convention.
 */
#define spin_lock_irqsave(...)                                             \
    net_os_spin_lock_irqsave_select(__VA_ARGS__,                           \
                                    net_os_spin_lock_irqsave_2,            \
                                    net_os_spin_lock_irqsave_1,            \
                                    net_os_spin_lock_irqsave_dummy)        \
                                    (__VA_ARGS__)
#define net_os_spin_lock_irqsave_select(_1, _2, name, ...) name
#define net_os_spin_lock_irqsave_1(lock) net_os_spin_lock_irqsave(lock)
#define net_os_spin_lock_irqsave_2(lock, flags_ptr)        \
    do {                                                   \
        *(flags_ptr) = net_os_spin_lock_irqsave(lock);     \
    } while (0)

#undef spin_unlock_irqrestore
#define spin_unlock_irqrestore(lock, flags) \
    net_os_spin_unlock_irqrestore(lock, flags)

#endif /* __NET_MUTEX_H__ */
