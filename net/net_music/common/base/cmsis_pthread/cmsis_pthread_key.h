#ifndef _CMSIS_PTHREAD_KEY_H_
#define _CMSIS_PTHREAD_KEY_H_


#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

typedef unsigned cpthread_key_t;
int cpthread_key_create(cpthread_key_t *k, void (*dtor)(void*));
int cpthread_key_delete(cpthread_key_t k);
void *cpthread_getspecific(cpthread_key_t k);
int cpthread_setspecific(cpthread_key_t k, void *data);


#ifdef __cplusplus
}
#endif

#endif //_CMSIS_PTHREAD_KEY_H_
