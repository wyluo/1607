#ifndef _NET_ATOMIC_H__
#define _NET_ATOMIC_H__
#include "net_defs.h"
#include "net_debug.h"
#include "hal_chipid.h"

#if !defined(NET_NUTTX_HAS_NATIVE_ATOMIC) || defined(NEED_KEEP)
#include "cmsis_os.h"
#include "cmsis.h"
#endif

#ifdef __INLINE
#undef __INLINE
#define __INLINE __attribute__((__always_inline__)) inline
#endif

#ifdef NET_NUTTX_HAS_NATIVE_ATOMIC
#include <nuttx/atomic.h>

/* In this branch atomic32_t is typedefed to NuttX atomic_t and atomic64_t
 * comes from <nuttx/atomic.h>; neither uses the legacy .counter layout.
 */

#undef atomic_set
#undef atomic_read
#undef atomic_add
#undef atomic_sub
#undef atomic_add_return
#undef atomic_sub_return
#undef atomic_sub_and_test
#undef atomic64_set
#undef atomic64_read
#undef atomic64_add_return
#undef atomic_xchg

static inline int net_os_atomic_add_return(int i, volatile atomic32_t *v)
{
    return atomic_fetch_add_4((volatile atomic_t *)v, i,
                              __ATOMIC_ACQ_REL) + i;
}

static inline int net_os_atomic_sub_return(int i, volatile atomic32_t *v)
{
    return atomic_fetch_sub_4((volatile atomic_t *)v, i,
                              __ATOMIC_ACQ_REL) - i;
}

static inline int64_t net_os_atomic64_add_return(int64_t i, volatile atomic64_t *v)
{
    return atomic_fetch_add_8(v, i,
                              __ATOMIC_ACQ_REL) + i;
}

#define atomic_set(v, i) \
    atomic_store_4((volatile atomic_t *)(v), (i), __ATOMIC_RELAXED)
#define atomic_read(v) \
    ((int)atomic_load_4((volatile atomic_t *)(v), __ATOMIC_RELAXED))
#define atomic_add(i, v) \
    ((void)atomic_fetch_add_4((volatile atomic_t *)(v), (i), __ATOMIC_ACQ_REL))
#define atomic_sub(i, v) \
    ((void)atomic_fetch_sub_4((volatile atomic_t *)(v), (i), __ATOMIC_ACQ_REL))
#define atomic_add_return(i, v) net_os_atomic_add_return((i), (v))
#define atomic_sub_return(i, v) net_os_atomic_sub_return((i), (v))
#define atomic64_set(v, i) \
    atomic_store_8((volatile atomic64_t *)(v), (i), __ATOMIC_RELAXED)
#define atomic64_read(v) \
    atomic_load_8((volatile atomic64_t *)(v), __ATOMIC_RELAXED)
#define atomic64_add_return(i, v) net_os_atomic64_add_return((i), (v))
#define atomic_xchg(v, i) \
    ((int)atomic_exchange_4((volatile atomic_t *)(v), (i), __ATOMIC_ACQ_REL))

/**
 * atomic_inc_if_less - Atomically increment the counter if it is below max.
 *
 * Compares the current value of @v with @max and increments it by 1 only if it
 * is strictly less than @max. The check and the increment form one atomic
 * read-modify-write, so concurrent callers cannot push the counter past @max.
 * This is typically used to implement a bounded counter that must never exceed
 * a pre-defined upper limit.
 *
 * @v: Pointer to the atomic counter.
 * @max: Exclusive upper bound; the increment happens only when the current
 *       value is < @max.
 *
 * Return: true if the counter was incremented; false if the current value was
 * already >= @max and the counter was left unchanged.
 */
static inline bool atomic_inc_if_less(atomic32_t *v, uint32_t max)
{
    uint32_t c;

    do {
        c = atomic_load_4((volatile atomic_t *)v, __ATOMIC_RELAXED);
        if (c >= max)
            return false;
    } while (!atomic_compare_exchange_4((volatile atomic_t *)v, &c, c + 1, false, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED));

    return true;
}
#else

static __INLINE void atomic_set(atomic32_t *at, int val)
{
    uint32_t ret;
    do {
        __LDREXW((volatile uint32_t *)&at->counter);
    } while ((ret = __STREXW(val, (volatile uint32_t *)&at->counter)));
}

static __INLINE int atomic_read(volatile atomic32_t *v)
{
    return (*(volatile int *)&(v)->counter);
}

static  __INLINE void atomic_add(int i, volatile atomic32_t *v)
{
    uint32_t ret;
    int result;

busy:
    result = __LDREXW((volatile uint32_t *)&v->counter);
    result += i;
    ret = __STREXW(result, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
}

static __INLINE void atomic_sub(int i, volatile atomic32_t *v)
{
    uint32_t ret;
    int result;

busy:
    result = __LDREXW((volatile uint32_t *)&v->counter);
    result -= i;
    ret = __STREXW(result, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
}

static __INLINE int atomic_add_return(int i, volatile atomic32_t *v)
{
    uint32_t ret;
    int result;

busy:
    result = __LDREXW((volatile uint32_t *)&v->counter);
    result += i;
    ret = __STREXW(result, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
    return result;
}

static __INLINE int atomic_sub_return(int i, atomic32_t *v)
{
    uint32_t ret;
    int result;

busy:
    result = __LDREXW((volatile uint32_t *)&v->counter);
    result -= i;
    ret = __STREXW(result, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
    return result;
}

/**
 * atomic_inc_if_less - Atomically increment the counter if it is below max.
 *
 * Compares the current value of @v with @max and increments it by 1 only if it
 * is strictly less than @max. The check and the increment form one atomic
 * read-modify-write (LDREXW/STREXW exclusive access), so concurrent callers
 * cannot push the counter past @max. This is typically used to implement a
 * bounded counter that must never exceed a pre-defined upper limit.
 *
 * @v: Pointer to the atomic counter.
 * @max: Exclusive upper bound; the increment happens only when the current
 *       value is < @max.
 *
 * Return: true if the counter was incremented; false if the current value was
 * already >= @max and the counter was left unchanged.
 */
static __INLINE bool atomic_inc_if_less(atomic32_t *v, uint32_t max)
{
    uint32_t res, add, ret;

    do {
        ret = (__LDREXW((volatile uint32_t *)&v->counter));
        if (ret >= max) {
            __CLREX();
            return false;
        }
        add = ret + 1;
        res = __STREXW(add, (volatile uint32_t *)&v->counter);
    } while (res != 0);

    return true;
}

#define atomic64_read(v)	(*(volatile uint64_t *)&(v)->counter)
static inline void atomic64_set(atomic64_t *v, uint64_t i)
{
    uint32_t ret;

busy:
    __LDREXW((volatile uint32_t *)&v->counter);
    ret = __STREXW((uint32_t)i, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
    __LDREXW((volatile uint32_t *)&v->counter + 1);
    ret = __STREXW((uint32_t)(i >> 32), (volatile uint32_t *)&v->counter + 1);
    if (ret != 0)
        goto busy;
}

static inline int64_t atomic64_add_return(int64_t i, atomic64_t *v)
{
    uint64_t tmp;

    tmp = atomic64_read(v);
    tmp += i;
    atomic64_set(v, tmp);
    return (int64_t)tmp;
}

static inline int atomic_xchg(volatile atomic32_t *v, int i)
{
    uint32_t ret;
    int result;

busy:
    result = __LDREXW((volatile uint32_t *)&v->counter);
    ret = __STREXW(i, (volatile uint32_t *)&v->counter);
    if (ret != 0)
        goto busy;
    return result;
}

#endif

#define atomic_sub_and_test(i, v) (atomic_sub_return((i), (v)) == 0)

#ifdef NEED_KEEP
extern osMutexId g_rcu_lock_mutex_id;

static __INLINE void rcu_read_lock(void)
{
    osMutexWait(g_rcu_lock_mutex_id, osWaitForever);
}

static __INLINE void rcu_read_unlock(void)
{
    osMutexRelease(g_rcu_lock_mutex_id);
}
#else
#define rcu_read_lock()
#define rcu_read_unlock()
#endif

#define rtnl_lock()
#define rtnl_unlock()

extern void sys_atomic_init(void);
extern void sys_atomic_uinit(void);
#endif
