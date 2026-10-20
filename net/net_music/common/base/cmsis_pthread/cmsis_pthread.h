#ifndef _CMSIS_cpthread_H_
#define _CMSIS_cpthread_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <time.h>



typedef struct {
    char* name;
    size_t stacksize;
    uint8_t detached;
} cpthread_attr_t;


typedef void* cpthread_t;

// typedef void* cpthread_cond_t ;


cpthread_t cpthread_self(void);
int cpthread_create(cpthread_t *id, cpthread_attr_t *attr, void *(*routine)(void *), void *param);
int cpthread_detach(cpthread_t id);
void cpthread_exit(void *id);
int cpthread_join(cpthread_t, void **);
int cpthread_cancel(cpthread_t id);

int cpthread_attr_init(cpthread_attr_t* attr);
int cpthread_attr_setstacksize(cpthread_attr_t *attr, size_t size);
int cpthread_attr_destroy(cpthread_attr_t* attr);

typedef int cpthread_once_t;
int cpthread_once(cpthread_once_t *onceControl, void (*initRoutine)(void));

#ifdef __cplusplus
}
#endif

#endif /* _CMSIS_cpthread_H_ */
