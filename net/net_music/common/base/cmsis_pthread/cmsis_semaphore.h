
#ifndef _CMSIS_SEMAPHORE_H_
#define _CMSIS_SEMAPHORE_H_

#include <time.h>


typedef struct {
	volatile int __val[2];
} sem_t;

int    cmsis_sem_destroy(sem_t *);
int    cmsis_sem_getvalue(sem_t *__restrict, int *__restrict);
int    cmsis_sem_init(sem_t *, int, unsigned);
int    cmsis_sem_post(sem_t *);
int    cmsis_sem_wait(sem_t *);
int    cmsis_sem_timedwait(sem_t *__restrict, const struct timespec *__restrict);
int    cmsis_sem_trywait(sem_t *);


#define sem_destroy(a) cmsis_sem_destroy(a)
#define sem_getvalue(a, b) cmsis_sem_getvalue(a, b)
#define sem_init(a, b, c) cmsis_sem_init(a, b, c)
#define sem_post(a) cmsis_sem_post(a)
#define sem_wait(a) cmsis_sem_wait(a)
#define sem_timedwait(a, b) cmsis_sem_timedwait(a, b)
#define sem_trywait(a) cmsis_sem_trywait(a)



#endif // _CMSIS_SEMAPHORE_H_