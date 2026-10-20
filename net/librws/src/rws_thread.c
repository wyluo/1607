/*
*   Copyright (c) 2014 - 2019 Oleh Kulykov <info@resident.name>
*
*   Permission is hereby granted, free of charge, to any person obtaining a copy
*   of this software and associated documentation files (the "Software"), to deal
*   in the Software without restriction, including without limitation the rights
*   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
*   copies of the Software, and to permit persons to whom the Software is
*   furnished to do so, subject to the following conditions:
*
*   The above copyright notice and this permission notice shall be included in
*   all copies or substantial portions of the Software.
*
*   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
*   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
*   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
*   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
*   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
*   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
*   THE SOFTWARE.
*/


#include "librws.h"
#if defined(RWS_OS_WINDOWS)
#include <windows.h>
#elif defined(MBED_BUILD)
//bes mbed rtos
#include "rtos_redefine.h"
#include "cmsis_os.h"
//#include "rtos.h"
#elif defined(RWS_OS_CMSIS)
#include "cmsis_os.h"
#else
#include <posix/pthread.h>
#include <unistd.h>
#endif

#include "rws_thread.h"
#include "rws_memory.h"
#include "rws_common.h"

#if defined(RWS_OS_WINDOWS)
static DWORD WINAPI rws_thread_func_priv(LPVOID some_pointer)
#elif defined(MBED_BUILD)
static void rws_thread_func_priv(void *some_pointer)
#elif defined(RWS_OS_CMSIS)
static void rws_thread_func_priv(void *some_pointer)
#else
static void * rws_thread_func_priv(void * some_pointer)
#endif
{
    rws_thread t = (rws_thread)some_pointer;
    t->thread_function(t->user_object);

#if  defined(RWS_OS_WINDOWS)
    return 0;
#elif defined(MBED_BUILD)
    return;
#elif defined(RWS_OS_CMSIS)
    osThreadExit();
    return;
#else
    return NULL;
#endif
}

rws_thread rws_thread_create(rws_thread_funct thread_function, void * user_object)
{
    rws_thread t = NULL;
    int res = -1;
#if defined(RWS_OS_WINDOWS)
#elif defined(MBED_BUILD)
#elif defined(RWS_OS_CMSIS)
#else
    pthread_attr_t attr;
#endif

    if (!thread_function) {

        return NULL;
    }
    t = (rws_thread)rws_malloc_zero(sizeof(struct rws_thread_struct));
    t->user_object = user_object;
    t->thread_function = thread_function;
#if defined(RWS_OS_WINDOWS)
    t->thread = CreateThread(NULL, 0, &rws_thread_func_priv, (LPVOID)t, 0, NULL);
    assert(t->thread);
#elif defined(MBED_BUILD)
    res = mbed_pthread_create(&t->thread, osPriorityAboveNormal, RWS_STACK_SIZE, "rws_thread", rws_thread_func_priv, (void *)t);
    assert(res == 0);
#elif defined(RWS_OS_CMSIS)
    t->thread_def.pthread = (os_pthread)rws_thread_func_priv;
    t->thread_def.attr.name = "librws";
    t->thread_def.attr.stack_size = 0x4000;
    t->thread_def.attr.priority = osPriorityAboveNormal;
    t->thread = osThreadCreate(&t->thread_def, t);
    TRACE_IMM(1,"thread %p: %s stack 0x%X\n", t->thread, t->thread_def.attr.name, t->thread_def.attr.stack_size);
    assert(t->thread != NULL);
#else
    if (pthread_attr_init(&attr) == 0) {
        if (pthread_attr_setstacksize(&attr, 8 * 1024) == 0) {
            if (pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM) == 0) {
                pthread_attr_t attr;
                pthread_attr_init(&attr);
                struct sched_param sched;
                pthread_attr_getschedparam(&attr,&sched);
                sched.sched_priority = AOS_DEFAULT_APP_PRI + 1;
                pthread_attr_setschedparam(&attr,&sched);
                pthread_attr_setstacksize(&attr, 8192);
                if (pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE) == 0) {
                    res = pthread_create(&t->thread, &attr, &rws_thread_func_priv, (void *)t);
                    pthread_setname_np(t->thread, "GnWebsoc");
                }
            }
        }

        pthread_attr_destroy(&attr);
    }
    assert(res == 0);
#endif
    return t;
}

void rws_thread_sleep(const unsigned int millisec)
{
#if defined(RWS_OS_WINDOWS)
    Sleep(millisec); // 1s = 1'000 millisec.
#elif defined(MBED_BUILD)
    osDelay(millisec);
#elif defined(RWS_OS_CMSIS)
    osDelay(millisec);
#else
    usleep(millisec * 1000); // 1s = 1'000'000 microsec.
#endif
}

#ifdef RWS_OS_CMSIS
typedef struct {
    osMutexDef_t mutex_def;
    osMutexId mutex_id;
    uint32_t  os_mutex_cb[3];
}_rws_mutex_t;
#endif
rws_mutex rws_mutex_create_recursive(void)
{
#if defined(RWS_OS_WINDOWS)
    CRITICAL_SECTION * mutex = (CRITICAL_SECTION *)rws_malloc_zero(sizeof(CRITICAL_SECTION));
    InitializeCriticalSection((LPCRITICAL_SECTION)mutex);
    return mutex;
#elif defined(MBED_BUILD)
    struct cg_mutex *mutex = CreateMutex();
    return mutex;
#elif defined(RWS_OS_CMSIS)
    _rws_mutex_t *mtx = rws_malloc_zero(sizeof(_rws_mutex_t));
#ifdef KERNEL_RHINO
    mtx->mutex_def.mutex = mtx->os_mutex_cb;
#elif defined (KERNEL_RTX5)
#endif
    mtx->mutex_id = osMutexCreate(&mtx->mutex_def);
    return mtx;
#else
    pthread_mutex_t * mutex = (pthread_mutex_t *)rws_malloc_zero(sizeof(pthread_mutex_t));
    int res = -1;
    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr) == 0) {
        if (pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) == 0) {
            res = pthread_mutex_init(mutex, &attr);
        }
        pthread_mutexattr_destroy(&attr);
    }
    // aos_assert(res == 0);
    aos_check(res == 0, EINVAL);
    return mutex;
#endif
}

void rws_mutex_lock(rws_mutex mutex)
{
#if defined(RWS_OS_WINDOWS)
    if (mutex) TryEnterCriticalSection((LPCRITICAL_SECTION)mutex);
#elif defined(MBED_BUILD)
    if (mutex) mbed_pthread_mutex_lock((struct cg_mutex*)mutex);
#elif defined(RWS_OS_CMSIS)
    _rws_mutex_t *mtx = (_rws_mutex_t *)mutex;
    if (mutex) osMutexWait(mtx->mutex_id, osWaitForever);
#else
    if (mutex) {
        pthread_mutex_lock((pthread_mutex_t *)mutex);
    }
#endif
}

void rws_mutex_unlock(rws_mutex mutex)
{
#if defined(RWS_OS_WINDOWS)
    if (mutex) LeaveCriticalSection((LPCRITICAL_SECTION)mutex);
#elif defined(MBED_BUILD)
    if (mutex) mbed_pthread_mutex_unlock((struct cg_mutex*)mutex);
#elif defined(RWS_OS_CMSIS)
    _rws_mutex_t *mtx = (_rws_mutex_t *)mutex;
    if (mutex) osMutexRelease(mtx->mutex_id);
#else
    if (mutex) {
        pthread_mutex_unlock((pthread_mutex_t *)mutex);
    }
#endif
}

void rws_mutex_delete(rws_mutex mutex)
{
    if (mutex) {
#if defined(RWS_OS_WINDOWS)
        DeleteCriticalSection((LPCRITICAL_SECTION)mutex);
#elif defined(MBED_BUILD)
        DestroyMutex(((struct cg_mutex**)&mutex));
#elif defined(RWS_OS_CMSIS)
        _rws_mutex_t *mtx = (_rws_mutex_t *)mutex;
        osMutexDelete(mtx->mutex_id);
#else
        pthread_mutex_destroy((pthread_mutex_t *)mutex);
#endif
        rws_free(mutex);
    }
}

int rws_time_get_ms(void)
{
    return osKernelGetTickCount();
}
