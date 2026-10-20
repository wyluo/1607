#ifndef _MUTEX_H_
#define _MUTEX_H_

#include "posix_porting.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    pthread_mutex_t lock;
    int is_init;
} Mutex;

static int MutexLock(Mutex* mutex) {
    if (!mutex->is_init) {
        pthread_mutex_init(&(mutex->lock), NULL);
        mutex->is_init = 1;
    }

    return pthread_mutex_lock(&(mutex->lock));
}

static int MutexUnlock(Mutex* mutex) {
    if (!mutex->is_init) {
        return -1;
    }
    return pthread_mutex_unlock(&(mutex->lock));
}

class LockGuard {
   public:
    explicit LockGuard(Mutex& mutex) : mMutex(mutex) {
        MutexLock(&mMutex);
    }

    ~LockGuard() {
        MutexUnlock(&mMutex);
    }

   private:
    Mutex& mMutex;
};

#ifdef __cplusplus
}
#endif

#endif  //_MUTEX_H_
