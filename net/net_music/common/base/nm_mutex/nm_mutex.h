#ifndef _NM_MUTEX_H_
#define _NM_MUTEX_H_

void* nm_mutex_init();
void nm_mutex_destroy(void* handle);
int nm_mutex_lock(void* handle);
int nm_mutex_trylock(void* handle);
int nm_mutex_timedlock(void* handle, uint32_t timeout_ms);
int nm_mutex_unlock(void* handle);

#define MUTEX_LOCK(handle)              \
    do {                                \
        if ((handle) == NULL) {         \
            (handle) = nm_mutex_init(); \
        }                               \
        if ((handle)) {                 \
            nm_mutex_lock((handle));    \
        }                               \
    } while (0)

#define MUTEX_TRYLOCK(handle, result)               \
    do {                                            \
        if ((handle) == NULL) {                     \
            (handle) = nm_mutex_init();             \
        }                                           \
        if ((handle)) {                             \
            (result) = nm_mutex_trylock((handle));  \
        }                                           \
    } while (0)

#define MUTEX_TIMEDLOCK(handle, timeout, result)                \
    do {                                                        \
        if ((handle) == NULL) {                                 \
            (handle) = nm_mutex_init();                         \
        }                                                       \
        if ((handle)) {                                         \
            (result) = nm_mutex_timedlock((handle), (timeout)); \
        }                                                       \
    } while (0)

#define MUTEX_UNLOCK(handle)           \
    do {                               \
        if ((handle)) {                \
            nm_mutex_unlock((handle)); \
        }                              \
    } while (0)

#define MUTEX_DESTROY(handle)           \
    do {                                \
        if ((handle)) {                 \
            nm_mutex_destroy((handle)); \
            (handle) = NULL;            \
        }                               \
    } while (0)

#endif  // _NM_MUTEX_H_
