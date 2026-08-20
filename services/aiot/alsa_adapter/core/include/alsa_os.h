#ifndef __ALSA_OS_H__
#define __ALSA_OS_H__

#ifdef KERNEL_RHINO
#include "cmsis_os.h"
#else
#include "cmsis_os2.h"
#endif

typedef osStatus_t alsa_os_status_t;
typedef osThreadFunc_t alsa_os_thread_func_t;
typedef osPriority_t alsa_os_priority_t;
typedef osThreadId_t alsa_os_thread_t;
typedef osMutexId_t alsa_os_mutex_t;
typedef osMessageQueueId_t alsa_os_mq_t;
typedef osSemaphoreId_t alsa_os_semaphore_t;
typedef osMemoryPoolId_t alsa_os_mp_t;
typedef osTimerId_t alsa_os_timer_t;
typedef osTimerType_t alsa_timer_type_t;
typedef osTimerFunc_t alsa_timer_func_t;

#ifdef __cplusplus
extern "C"
{
#endif

    alsa_os_thread_t alsa_os_thread_create(
        alsa_os_thread_func_t func,
        const char *name,
        uint32_t stack_size,
        alsa_os_priority_t priority,
        void *arg);

    alsa_os_status_t alsa_os_thread_delete(alsa_os_thread_t thread_id);

    alsa_os_mutex_t alsa_os_mutex_create(void);

    alsa_os_status_t alsa_os_mutex_wait(alsa_os_mutex_t mutex_id, uint32_t millisec);

    alsa_os_status_t alsa_os_mutex_release(alsa_os_mutex_t mutex_id);

    alsa_os_status_t alsa_os_mutex_delete(alsa_os_mutex_t mutex_id);

    alsa_os_mq_t alsa_os_mq_create(uint32_t msg_count, uint32_t msg_size);

    alsa_os_status_t alsa_os_mq_get(alsa_os_mq_t mq_id, void *msg_ptr, uint32_t millisec);

    alsa_os_status_t alsa_os_mq_put(alsa_os_mq_t mq_id, void *msg);

    alsa_os_status_t alsa_os_mq_delete(alsa_os_mq_t mq_id);

    alsa_os_semaphore_t alsa_os_semaphore_create(uint32_t max_count, uint32_t initial_count);

    alsa_os_status_t alsa_os_semaphore_acquire(alsa_os_semaphore_t semaphore_id, uint32_t timeout);

    alsa_os_status_t alsa_os_semaphore_release(alsa_os_semaphore_t semaphore_id);

    uint32_t alsa_os_semaphore_get_count(alsa_os_semaphore_t semaphore_id);

    alsa_os_status_t alsa_os_semaphore_delete(alsa_os_semaphore_t semaphore_id);

    alsa_os_mp_t alsa_os_mp_create(uint32_t block_count, uint32_t block_size);

    void *alsa_os_mp_alloc(alsa_os_mp_t mp_id, uint32_t timeout);

    alsa_os_status_t alsa_os_mp_free(alsa_os_mp_t mp_id, void *block);

    alsa_os_status_t alsa_os_mp_delete(alsa_os_mp_t mp_id);

    alsa_os_timer_t alsa_os_timer_create(const alsa_timer_func_t func, alsa_timer_type_t type, void *argument, const char *name);

    alsa_os_status_t alsa_os_timer_start(alsa_os_timer_t timer_id,  uint32_t millisec);

    uint32_t alsa_os_timer_is_running(alsa_os_timer_t timer_id);

    alsa_os_status_t alsa_os_timer_stop(alsa_os_timer_t timer_id);

    alsa_os_status_t alsa_os_timer_reset(alsa_os_timer_t timer_id, int ms);

    alsa_os_status_t alsa_os_timer_delete(alsa_os_timer_t timer_id);

#ifdef __cplusplus
}
#endif

#endif