#ifndef __POSIX_PORTING_H__
#define __POSIX_PORTING_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <unistd.h>
#include <sys/time.h>
#include "cmsis_os.h"
#include "cmsis_pthread.h"
#include "cmsis_pthread_mutex.h"
#include "cmsis_pthread_cond.h"
#include "cmsis_pthread_key.h"
#include "hal_timer.h"

typedef cpthread_t                              PTHREAD_T;
typedef cpthread_mutex_t                        mutex_handle_t;
typedef cpthread_cond_t                         COND_HANDLE_T;
typedef cpthread_mutexattr_t                    PTHREAD_MUTEXATTR_T;

#define pthread_t                               cpthread_t
#define pthread_mutexattr_t                     cpthread_mutexattr_t
#define pthread_mutex_t                         cpthread_mutex_t
#define pthread_condattr_t                      cpthread_condattr_t
#define pthread_cond_t                          cpthread_cond_t
#define pthread_key_t                           cpthread_key_t
#define pthread_attr_t                          cpthread_attr_t

#define USE_CMSIS_COMPAT_POSIX_API              (1)

#ifdef USE_CMSIS_POSIX_API
#define THREAD_CREATE(handle, attr, func, arg) cpthread_create(handle, attr, func, arg)
#define THREAD_JOIN(handle, var) cpthread_join(handle, NULL)
#define THREAD_SELF() cpthread_self()

#define MUTEX_CREATE(handle, NULL) cpthread_mutex_init((handle), NULL)
#define MUTEX_LOCK(handle) cpthread_mutex_lock((handle))
#define MUTEX_TRYLOCK(handle) cpthread_mutex_trylock((handle))
#define MUTEX_TIMEDLOCK(handle, time) cpthread_mutex_timedlock((handle), time)
#define MUTEX_UNLOCK(handle) cpthread_mutex_unlock((handle))
#define MUTEX_DESTROY(handle) cpthread_mutex_destroy((handle))

#define COND_CREATE(handle, var) cpthread_cond_init((handle), NULL)
#define COND_SIGNAL(handle) cpthread_cond_signal((handle))
#define COND_BROADCAST(handle)  cpthread_cond_broadcast(handle)
#define COND_DESTROY(handle) cpthread_cond_destroy((handle))
#define COND_WAIT(cond, mutex) cpthread_cond_wait(cond, mutex)
#define COND_TIMEDWAIT(cond, mutex, time) cpthread_cond_timedwait(cond, mutex, time)

#define THREAD_GETSPECIFIC(a) cpthread_getspecific(a)
#define THREAD_SETSPECIFIC(a, b) cpthread_setspecific(a, b)
#define THREAD_KEY_DELETE(a) cpthread_key_delete(a)
#define THREAD_KEY_CREATE(a, b) cpthread_key_create(a, b)

#elif defined(USE_CMSIS_COMPAT_POSIX_API)
#define pthread_attr_init(attr)                     cpthread_attr_init(attr)
#define pthread_attr_destroy(attr)                  cpthread_attr_destroy(attr)
#define pthread_attr_setstacksize(attr, size)       cpthread_attr_setstacksize(attr, size)
#define pthread_attr_setdetachstate(attr, size)     0
#define pthread_create(handle, attr, func, arg)     cpthread_create(handle, attr, func, arg)
#define pthread_join(handle, var)                   cpthread_join(handle, NULL)
#define pthread_self()                              cpthread_self()

#define pthread_mutexattr_destroy(attr)             cpthread_mutexattr_destroy(attr)
#define pthread_mutexattr_init(attr)                cpthread_mutexattr_init(attr)
#define pthread_mutexattr_settype(attr, type)       cpthread_mutexattr_settype(attr, type)

#define pthread_mutex_init(handle, NULL)            cpthread_mutex_init((handle), NULL)
#define pthread_mutex_lock(handle)                  cpthread_mutex_lock((handle))
#define pthread_mutex_trylock(handle)               cpthread_mutex_trylock((handle))
#define pthread_mutex_timedlock(handle, time)       cpthread_mutex_timedlock((handle), time)

#define pthread_mutex_unlock(handle)                cpthread_mutex_unlock((handle))
#define pthread_mutex_destroy(handle)               cpthread_mutex_destroy((handle))

#define pthread_cond_init(handle, var)              cpthread_cond_init((handle), NULL)
#define pthread_cond_signal(handle)                 cpthread_cond_signal((handle))
#define pthread_cond_broadcast(handle)              cpthread_cond_broadcast(handle)
#define pthread_cond_destroy(handle)                cpthread_cond_destroy((handle))
#define pthread_cond_wait(cond, mutex)              cpthread_cond_wait(cond, mutex)
#define pthread_cond_timedwait(cond, mutex, time)   cpthread_cond_timedwait(cond, mutex, time)

#define pthread_getspecific(a)                      cpthread_getspecific(a)
#define pthread_setspecific(a, b)                   cpthread_setspecific(a, b)
#define pthread_key_delete(a)                       cpthread_key_delete(a)
#define pthread_key_create(a, b)                    cpthread_key_create(a, b)
#define pthread_setschedparam(a, b, c)              0
#define pthread_getschedparam(a, b, c)              0
#define pthread_condattr_init(attr)
#define pthread_condattr_destroy(attr)
#define pthread_condattr_setclock(a, b)             0

#define PTHREAD_ONCE_INIT 0
#define pthread_once_t                               cpthread_once_t
#define pthread_once(a, b)                           cpthread_once(a, b);
#endif

#define THREAD_RETVAL void
// pthread_once
#define PTHREAD_ONCE_INIT 0
#define THREAD_ONCE(a, b)  cpthread_once(a, b);

#define CONDATTR_INIT(attr)
// pthread_condattr_destroy
#define CONDATTR_DESTROY(attr)
#define CONDATTR_SETCLOCK(a, b) 0

#define MUTEX_CREATEIALIZER 0

// pthread_attr_init
#define THREAD_ATTR_INIT(a) 0
// pthread_attr_setdetachstate
#define THREAD_ATTR_SETDETACHSTATE(a, b) 0
// pthread_attr_destroy
#define THREAD_ATTR_DESTROY(a)
// pthread_setschedparam
#define THREAD_SETSCHEDPARAM(a, b, c) 0
// pthread_getschedparam
#define THREAD_GETSCHEDPARAM(a, b, c) 0


#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC          1
#endif
int CLOCK_GETIME(int id, struct timespec *tp);
int GETTIMEOFDAY(struct timeval* tv, void* tz);
int NANOSLEEP(const struct timespec *req, struct timespec *rem);


#ifndef usleep
#define usleep(a) osDelay(a / 1000)
#endif
#ifndef sleep
#define sleep(n) osDelay(1000 * n);
#endif
#ifndef sleepms
#define sleepms(x) osDelay((x)*1000)
#endif
#ifndef nanosleep
#define nanosleep(req, rem) NANOSLEEP(req, rem)
#endif

#ifndef SOMAXCONN
#define  SOMAXCONN 32
#endif

#ifndef NI_MAXHOST
#define NI_MAXHOST 255
#endif

int gethostname(char *name, size_t len);

int ALIGNED_MALLOC(void** memptr, size_t alignment, size_t size);

#define posix_memalign(memptr, alignment, size) ALIGNED_MALLOC(memptr, alignment, size)
#define posix_memalign_free(memptr) free(*(((void **)memptr)-1))

#ifdef __cplusplus
}
#endif

#endif /* __POSIX_PORTING_H__ */
