#ifndef _CMSIS_PTHREAD_MUTEX_H_
#define _CMSIS_PTHREAD_MUTEX_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <time.h>

#ifndef PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_RECURSIVE     (1)
#endif

#ifndef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER   (0)
#endif

struct ctimespec {
    time_t tv_sec; /* seconds */
    long tv_nsec;  /* and nanoseconds */
};

typedef struct {
    int is_initialized;
    int recursive;
} cpthread_mutexattr_t;

typedef void* cpthread_mutex_t;

int cpthread_mutex_init(cpthread_mutex_t *mutex, const cpthread_mutexattr_t *attr);
int cpthread_mutex_destroy(cpthread_mutex_t *mutex);
int cpthread_mutex_lock(cpthread_mutex_t *mutex);
int cpthread_mutex_trylock(cpthread_mutex_t *mutex);
int cpthread_mutex_timedlock(cpthread_mutex_t* mutex, struct ctimespec* relative_time);
int cpthread_mutex_unlock(cpthread_mutex_t *mutex);

int cpthread_mutexattr_destroy(cpthread_mutexattr_t *attr);
int cpthread_mutexattr_init(cpthread_mutexattr_t *attr);
int cpthread_mutexattr_settype(cpthread_mutexattr_t *attr, int type);

#ifdef __cplusplus
}
#endif

#endif //_CMSIS_PTHREAD_MUTEX_H_
