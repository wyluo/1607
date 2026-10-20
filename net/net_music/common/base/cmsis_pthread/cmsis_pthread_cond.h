#ifndef _CMSIS_PTHREAD_COND_H_
#define _CMSIS_PTHREAD_COND_H_


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <time.h>
#include "cmsis_pthread_mutex.h"

typedef struct {
  int      is_initialized;
  // clock_t  clock;             /* specifiy clock for timeouts */ 
} cpthread_condattr_t;  


typedef struct {
  volatile int count;      /**< The number of tasks blocked by condition */
  void* event;        /**< Event object*/
  cpthread_mutex_t mutex;  /**< Mutex locker for condition variable protection */
  volatile int value;      /**< Condition variable state value*/
} cpthread_cond_t;


int cpthread_cond_init(cpthread_cond_t *, const cpthread_condattr_t *);
int cpthread_cond_destroy(cpthread_cond_t *);
int cpthread_cond_wait(cpthread_cond_t *, cpthread_mutex_t *);
int cpthread_cond_timedwait(cpthread_cond_t *, cpthread_mutex_t *, struct ctimespec *);
int cpthread_cond_broadcast(cpthread_cond_t *);
int cpthread_cond_signal(cpthread_cond_t *);  


#ifdef __cplusplus
}
#endif

#endif //_CMSIS_PTHREAD_COND_H_
